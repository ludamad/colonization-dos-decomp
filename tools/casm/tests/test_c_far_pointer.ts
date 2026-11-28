import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { layoutSegmentedParameters, parseFarPointerParameter, planFarPointerLoad,
         type FarPointerOffsetRegister, type FarPointerParameter } from "../lib/c-far-pointer.ts";

const example = ["int16_t count", "uint8_t far *source", "struct Item __far *destination", "uint16_t *index", "enum Mode how"];
const far = layoutSegmentedParameters("synthetic", example);
assert.equal(far.returnKind,"far");
assert.equal(far.stackBytes,14);
assert.equal(far.stackSlots,7);
assert.deepEqual(far.parameters.map(p=>[p.name,p.bpOffset,p.stackBytes,p.stackSlots]),
  [["count",6,2,1],["source",8,4,2],["destination",12,4,2],["index",16,2,1],["how",18,2,1]]);
const src = far.parameters[1] as FarPointerParameter;
const dst = far.parameters[2] as FarPointerParameter;
assert.deepEqual(src.target,{kind:"integer",type:"uint8",elementSize:1});
assert.deepEqual(dst.target,{kind:"struct",structName:"Item"});
assert.deepEqual([src.offsetWord,src.segmentWord,dst.offsetWord,dst.segmentWord],[8,10,12,14]);
assert.deepEqual(src.pushOrder,["segment","offset"]);
assert.equal(src.nativeDeclaration,"uint8_t *source");
assert.equal(dst.nativeDeclaration,"struct Item *destination");
const near = layoutSegmentedParameters("synthetic", example, {returnKind:"near"});
assert.equal(near.stackBytes,far.stackBytes);
assert.equal(near.stackSlots,far.stackSlots);
assert.deepEqual(near.parameters.map(p=>p.bpOffset),[4,6,10,14,16]);
assert.deepEqual(layoutSegmentedParameters("empty",[]).parameters,[]);

for (const type of ["int8","uint8","int16","uint16","int32","uint32"]) {
  const p = layoutSegmentedParameters("generic",[`${type}_t far *p`]).parameters[0] as FarPointerParameter;
  assert.equal(p.stackBytes,4);
  assert.equal(p.stackSlots,2);
  assert.deepEqual(p.target,{kind:"integer",type,elementSize:Number(type.match(/\d+$/)![0])/8});
  assert.equal(p.nativeDeclaration,`${type}_t *p`);
}

// A stack fixture stores independently chosen words low byte first. The
// same offsets must identify the original values in both return layouts.
for (const layout of [far,near]) {
  const buffer = new Uint8Array(32);
  const view = new DataView(buffer.buffer);
  const pointer = layout.parameters[1] as FarPointerParameter;
  const base = layout.returnKind === "near" ? 6 : 8;
  buffer.set([0x34,0x12,0xCD,0xAB],base);
  assert.equal(view.getUint16(pointer.offsetWord,true),0x1234);
  assert.equal(view.getUint16(pointer.segmentWord,true),0xABCD);
}

// Hand-derived LES opcode C4, BP-relative ModR/M and displacement bytes,
// independent of the lowering helper. Include the signed disp8 boundary.
const fixtures = [
  {prefix:0, offset:6, bx:"C45E06",si:"C47606",di:"C47E06"},
  {prefix:60, offset:126, bx:"C45E7E",si:"C4767E",di:"C47E7E"},
  {prefix:61, offset:128, bx:"C49E8000",si:"C4B68000",di:"C4BE8000"},
  {prefix:16379, offset:0x7FFC, bx:"C49EFC7F",si:"C4B6FC7F",di:"C4BEFC7F"},
];
for (const f of fixtures) {
  const declarations = Array.from({length:f.prefix},(_,i)=>`word${i}`);
  const layout = layoutSegmentedParameters("synthetic",[...declarations,"uint16_t far *p"]);
  const p = layout.parameters.at(-1) as FarPointerParameter;
  assert.equal(p.offsetWord,f.offset);
  for (const register of ["bx","si","di"] as const) {
    const plan = planFarPointerLoad(p,register);
    assert.deepEqual(plan.clobbers,[register,"es"]);
    assert.equal(plan.segmentRegister,"es");
    assert.deepEqual(plan.target,p.target);
    const asm = assemble(plan.lines.join("\n"),"synthetic-far-load");
    assert.equal(Buffer.from(asm.bytes).toString("hex").toUpperCase(),f[register]);
    assert.deepEqual(asm.offsetErrors,[]);
    assert.deepEqual(asm.spanMismatches,[]);
  }
}
assert.deepEqual(planFarPointerLoad(src),planFarPointerLoad(src,"bx"));
assert.equal(parseFarPointerParameter("int16_t *ordinary"),undefined);
for (const bad of ["void far *p","int16_t huge *p","int16_t far **p","int16_t far *p[]","int16_t far *p @bp+6","uint16_t *far p","uint64_t direct","struct Thing byvalue","uint16_t far *p\n"]) {
  assert.throws(()=>layoutSegmentedParameters("unsupported",[bad]), /unsupported|invalid/);
}
assert.throws(()=>layoutSegmentedParameters("duplicate",["p","uint8_t far *p"]),/duplicate/);
assert.throws(()=>layoutSegmentedParameters("duplicate",["p","p"]),/duplicate/);
const mixed=layoutSegmentedParameters("registers",example,{registers:["ax"],returnKind:"near"});
assert.deepEqual(mixed.parameters.map(p=>[p.name,p.bpOffset]),[["source",4],["destination",8],["index",12],["how",14]]);
assert.equal(mixed.stackBytes,12);
assert.equal(mixed.stackSlots,6);
assert.equal(Buffer.from(assemble(planFarPointerLoad(mixed.parameters[0] as FarPointerParameter,"bx").lines.join("\n"),"mixed-near-pointer").bytes).toString("hex"),"c45e04");
assert.equal(Buffer.from(assemble(planFarPointerLoad(mixed.parameters[1] as FarPointerParameter,"si").lines.join("\n"),"mixed-near-pointer").bytes).toString("hex"),"c47608");
assert.throws(()=>layoutSegmentedParameters("registers",example,{registers:["ax","dx"]}),/not argument registers/);
assert.throws(()=>layoutSegmentedParameters("registers",["uint8_t byteArg","uint8_t far *p"],{registers:["ax"]}),/typed byte register/);
assert.throws(()=>layoutSegmentedParameters("registers",["word","uint8_t far *word"],{registers:["ax"]}),/duplicate/);
assert.throws(()=>layoutSegmentedParameters("overflow",[...Array.from({length:16380},(_,i)=>`w${i}`),"uint8_t far *p"]),/range/);
for (const register of ["ax","cx","sp","bp","es"])
  assert.throws(()=>planFarPointerLoad(src,register as FarPointerOffsetRegister),/offset register/);
for (const malformed of [
  {...src,offsetWord:5,bpOffset:5,segmentWord:7}, {...src,segmentWord:src.offsetWord},
  {...src,stackSlots:1}, {...src,offsetWord:0x7FFE,bpOffset:0x7FFE,segmentWord:0x8000},
  {...src,bpOffset:src.bpOffset+2}, far.parameters[0],
]) assert.throws(()=>planFarPointerLoad(malformed as FarPointerParameter),/contiguous/);
console.log("segmented parameter layout: 12 independent LES encoding fixtures, near/far frame metadata, stack word ordering, range and unsupported-layout checks passed");
