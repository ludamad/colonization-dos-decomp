import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { layoutSegmentedParameters, type FarPointerParameter, type FarPointerTarget } from "../lib/c-far-pointer.ts";
import { parseFarPointerReturn, planFarPointerReturn, sameFarPointerTarget } from "../lib/c-far-return.ts";

for (const type of ["int8","uint8","int16","uint16","int32","uint32"]) {
  for (const qualifier of ["far","__far"]) {
    const ret = parseFarPointerReturn(`${type}_t ${qualifier} *`)!;
    assert.equal(ret.kind,"far-pointer");
    assert.equal(ret.nativeType,`${type}_t *`);
    assert.deepEqual(ret.target,{kind:"integer",type,elementSize:Number(type.match(/\d+$/)![0])/8});
  }
}
assert.deepEqual(parseFarPointerReturn("struct Record __far*"),{
  kind:"far-pointer",nativeType:"struct Record *",target:{kind:"struct",structName:"Record"},
});
for (const declaration of ["uint32_t","uint8_t *","void far *","uint8_t huge *","uint8_t far **",
  "uint8_t far *value","uint8_t *far","struct Record far *[]","uint8_t far *\n"])
  assert.equal(parseFarPointerReturn(declaration),undefined);

// Independent hand-derived MOV r16,r/m16 encodings: opcode 8B, r=0/2,
// BP ModR/M, signed displacement. Include the boundary where only DX
// needs disp16 and another where both registers need disp16.
const fixtures = [
  {frame:"near",prefix:0,offset:4,bytes:"8B46048B5606"},
  {frame:"far",prefix:0,offset:6,bytes:"8B46068B5608"},
  {frame:"far",prefix:59,offset:124,bytes:"8B467C8B567E"},
  {frame:"far",prefix:60,offset:126,bytes:"8B467E8B968000"},
  {frame:"far",prefix:61,offset:128,bytes:"8B8680008B968200"},
  {frame:"far",prefix:16379,offset:0x7FFC,bytes:"8B86FC7F8B96FE7F"},
] as const;
const desired = parseFarPointerReturn("struct Record far *")!;
for (const f of fixtures) {
  const decls = [...Array.from({length:f.prefix},(_,i)=>`word${i}`),"struct Record far *source"];
  const p = layoutSegmentedParameters("synthetic",decls,{returnKind:f.frame}).parameters.at(-1) as FarPointerParameter;
  assert.equal(p.offsetWord,f.offset);
  const plan = planFarPointerReturn(p,desired.target);
  assert.equal(plan.kind,"far-pointer");
  assert.equal(plan.offsetRegister,"ax");
  assert.equal(plan.segmentRegister,"dx");
  assert.deepEqual(plan.clobbers,["ax","dx"]);
  assert.deepEqual(plan.target,desired.target);
  const asm = assemble(plan.lines.join("\n"),"synthetic-far-return");
  assert.equal(Buffer.from(asm.bytes).toString("hex").toUpperCase(),f.bytes);
  assert.deepEqual(asm.offsetErrors,[]);
  assert.deepEqual(asm.spanMismatches,[]);
}

const p = layoutSegmentedParameters("synthetic",["uint32_t far *source"]).parameters[0] as FarPointerParameter;
const t = parseFarPointerReturn("uint32_t __far *")!.target;
assert.equal(sameFarPointerTarget(p.target,t),true);
assert.equal(planFarPointerReturn(p,t).kind,"far-pointer");
for (const bad of [parseFarPointerReturn("int32_t far *")!.target, parseFarPointerReturn("uint16_t far *")!.target,
  parseFarPointerReturn("struct Record far *")!.target, {kind:"integer",type:"uint32",elementSize:2} as FarPointerTarget,
  "uint32" as unknown as FarPointerTarget]) {
  assert.equal(sameFarPointerTarget(p.target,bad),false);
  assert.throws(()=>planFarPointerReturn(p,bad),/compatible pointee/);
}
for (const bad of [{...p,offsetWord:5,bpOffset:5,segmentWord:7},{...p,segmentWord:p.offsetWord},
  {...p,stackSlots:1},{...p,stackBytes:2},{...p,bpOffset:8},
  {...p,offsetWord:0x7FFE,bpOffset:0x7FFE,segmentWord:0x8000},
  layoutSegmentedParameters("synthetic",["word"]).parameters[0]])
  assert.throws(()=>planFarPointerReturn(bad as FarPointerParameter,t),/contiguous/);
assert.equal(sameFarPointerTarget(desired.target,parseFarPointerReturn("struct Other far *")!.target),false);
console.log("typed far pointer return: six independent MOV byte fixtures, native pointer types and incompatible/invalid return checks passed");
