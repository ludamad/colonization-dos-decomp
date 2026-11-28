import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { callLayout, stackParameterOffset } from "../lib/call-layout.ts";
import { parseWideParameter, createWideParameter, layoutWideParameter, validWideParameter,
  planWideParameterLoad, planWideParameterPush, type WideParameter, type WideParameterLoadOrder } from "../lib/c-wide-parameter.ts";

const signed=parseWideParameter("int32_t count")!,unsigned=parseWideParameter("uint32_t bits")!;
assert.deepEqual(signed,{kind:"wide-integer",name:"count",type:"int32"});
assert.deepEqual(unsigned,{kind:"wide-integer",name:"bits",type:"uint32"});
for(const declaration of ["int16_t word","int32_t *pointer","uint32_t far *p","uint32_t p[4]","uint32_t 1st","uint32_t bit\n","uint32_t","long x"])
  assert.equal(parseWideParameter(declaration),undefined);

// Hand-derived MOV r16,r/m16 and PUSH r/m16 encodings: BP-based
// addressing, with signed disp8 and disp16 tested independently.
const cases=[
  {offset:4,load:"8B46048B5606",reverse:"8B56068B4604",push:"FF7606FF7604"},
  {offset:6,load:"8B46068B5608",reverse:"8B56088B4606",push:"FF7608FF7606"},
  {offset:126,load:"8B467E8B968000",reverse:"8B9680008B467E",push:"FFB68000FF767E"},
  {offset:128,load:"8B8680008B968200",reverse:"8B9682008B868000",push:"FFB68200FFB68000"},
  {offset:0x7FFC,load:"8B86FC7F8B96FE7F",reverse:"8B96FE7F8B86FC7F",push:"FFB6FE7FFFB6FC7F"},
];
function exact(lines:readonly string[],expected:string) {
  const assembled=assemble(lines.join("\n"),"synthetic-wide-parameter");
  assert.equal(Buffer.from(assembled.bytes).toString("hex").toUpperCase(),expected);
  assert.deepEqual(assembled.offsetErrors,[]);
  assert.deepEqual(assembled.spanMismatches,[]);
}
for(const fixture of cases) for(const declaration of [signed,unsigned]) {
  const parameter=createWideParameter(declaration,fixture.offset);
  assert(validWideParameter(parameter));
  assert.equal(parameter.lowWord,fixture.offset);
  assert.equal(parameter.highWord,fixture.offset+2);
  for(const type of ["int32","uint32"]) {
    const load=planWideParameterLoad(parameter,type);
    assert.deepEqual(load.clobbers,["ax","dx"]);
    exact(load.lines,fixture.load);
    exact(planWideParameterLoad(parameter,type,"high-low").lines,fixture.reverse);
    const push=planWideParameterPush(parameter,type);
    assert.deepEqual(push.clobbers,[]);
    assert.equal(push.stackBytes,4);
    exact(push.lines,fixture.push);
  }
}

// Prefix register arguments never consume a stack slot. The source-order
// stack arguments include a four-byte pointer slot and a second wide slot.
for(const convention of ["near-caller","near-callee","far-caller","far-callee"]) {
  const layout=callLayout("synthetic",7,["ax","dx"],convention,[2,2,4,2,4,4,2]);
  const base=convention.startsWith("near")?4:6;
  assert.equal(layout.stackBytes,16);
  assert.equal(layout.cleanup,convention.endsWith("callee")?"callee":"caller");
  assert.deepEqual(Array.from({length:7},(_,i)=>stackParameterOffset(layout,i)),[undefined,undefined,base,base+4,base+6,base+10,base+14]);
  assert.deepEqual(layoutWideParameter(signed,layout,2),createWideParameter(signed,base));
  assert.deepEqual(layoutWideParameter(unsigned,layout,5),createWideParameter(unsigned,base+10));
  for(const index of [-1,0,1,3,6,7,2.5])
    assert.throws(()=>layoutWideParameter(signed,layout,index),/four-byte stack slot/);
}
assert.throws(()=>callLayout("bad",2,["ax"],"near-caller",[4,2]),/not argument registers/);
for(const offset of [-4,0,2,5,0x7FFE,0x8000,1.5,NaN,Infinity])
  assert.throws(()=>createWideParameter(signed,offset),/displacement/);
const valid=createWideParameter(signed,6);
for(const invalid of [{...valid,lowWord:8},{...valid,highWord:6},{...valid,bpOffset:5,lowWord:5,highWord:7},
  {...valid,stackBytes:2},{...valid,stackSlots:1},{...valid,type:"uint16"},{...valid,kind:"far-pointer"},
  {...valid,name:"p[0]"},{...valid,bpOffset:0x7FFE,lowWord:0x7FFE,highWord:0x8000}]) {
  assert.equal(validWideParameter(invalid as WideParameter),false);
  assert.throws(()=>planWideParameterLoad(invalid as WideParameter,"int32"),/contiguous/);
  assert.throws(()=>planWideParameterPush(invalid as WideParameter,"int32"),/contiguous/);
}
for(const type of ["int16","uint8","uint32_t","int32[1]","far-pointer"]){
  assert.throws(()=>planWideParameterLoad(valid,type),/32-bit integer destination/);
  assert.throws(()=>planWideParameterPush(valid,type),/32-bit integer destination/);
}
assert.throws(()=>planWideParameterLoad(valid,"int32","bad" as WideParameterLoadOrder),/load order/);
console.log("wide parameter: 60 exact MOV/PUSH fixtures, four mixed call conventions, slot and type validation passed");

import { FuncContext, CompileCtx } from "../lib/context.ts";
import { parameterLayout } from "../lib/stack-layout.ts";
import { layoutSegmentedParameters } from "../lib/c-far-pointer.ts";
const declarations=["uint16_t a","uint16_t b","int32_t left","uint16_t gap","uint8_t far *ptr","uint32_t right","int8_t flag"];
const parsed=parameterLayout("mixed",declarations);
assert.deepEqual(parsed.names,["a","b","left","gap","ptr","right","flag"]);
assert.deepEqual([...parsed.wideParameters], [["left",parseWideParameter(declarations[2])],["right",parseWideParameter(declarations[5])]]);
assert.equal(parsed.scalars.get("flag")?.bpOffset,24);
for(const convention of ["near-caller","near-callee","far-caller","far-callee"]) {
  const base=convention.startsWith("near")?4:6;
  const ctx=new CompileCtx(0);
  ctx.registerSignature("mixed",declarations,"uint32_t");
  assert.deepEqual(ctx.funcParamTypes.get("mixed"),["uint16","uint16","int32","uint16",undefined,"uint32","int8"]);
  const regs=ctx.registerArgs("mixed",parsed.names,"ax, dx",convention);
  const layout=ctx.funcCallLayouts.get("mixed")!;
  assert.deepEqual(layout.stackParameterBytes,[4,2,4,4,2]);
  const fn=new FuncContext("mixed",declarations,[],0,"",true,[],regs,["b"],[],"uint32",layout);
  assert.deepEqual(fn.wideParameters().map(p=>[p.name,p.lowWord,p.highWord]),[["left",base,base+2],["right",base+10,base+12]]);
  assert.deepEqual(fn.farPointers().map(p=>[p.name,p.offsetWord,p.segmentWord]),[["ptr",base+6,base+8]]);
  assert.equal(fn.stackScalar("gap")?.bpOffset,base+4);
  assert.equal(fn.stackScalar("flag")?.bpOffset,base+14);
  assert.equal(fn.resolve("a"),"ax");
  assert.equal(fn.resolve("b"),"word [bp-0x02]");
  assert.equal(fn.returnStackBytes,convention.endsWith("callee")?16:0);
  assert.throws(()=>fn.resolve("left"),/explicit low\/high word/);
  assert.throws(()=>fn.subst("push right"),/explicit low\/high word/);
  assert.equal(fn.subst("mov ax, [bp+0x06]"),"mov ax, [bp+0x06]");
  assert.throws(()=>new FuncContext("mixed",declarations,[],0,"",false,[],regs,[],[],"uint32",layout),/BP frame/);
  const pairLayout=layoutSegmentedParameters("mixed",declarations,{returnKind:layout.returnKind,registers:regs});
  assert.equal(pairLayout.stackBytes,16);
  assert.deepEqual(pairLayout.parameters.map(p=>[p.kind,p.bpOffset]),[["wide-integer",base],["word",base+4],["far-pointer",base+6],["wide-integer",base+10],["word",base+14]]);
  ctx.registerSignature("mixed",parsed.names,"uint32_t");
  assert.equal(ctx.funcParamTypes.get("mixed")?.[2],"int32");
  for(const replacement of ["uint32_t left","uint16_t left","uint8_t far *left","uint8_t *left","struct Record *left"]) {
    const incompatible=declarations.map((p,i)=>i===2?replacement:p);
    assert.throws(()=>ctx.registerSignature("mixed",incompatible,"uint32_t"),/conflicting/);
  }
}
for(const bad of [["int32_t p","p"],["p","uint32_t p"],["int32_t p","uint8_t far *p"],["uint8_t far *p","int32_t p"]])
  assert.throws(()=>parameterLayout("bad",bad),/duplicate/);
assert.throws(()=>new FuncContext("bad",["int32_t value"],[],0,"",true,[],["ax"]),/not argument registers/);
assert.throws(()=>new FuncContext("bad",["int32_t value"],[],0,"",false),/BP frame/);

import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/call-named.ts";
import { parse } from "../lib/parser.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
const rawFixture=`
<func-stub>
  <name>synthetic</name>
  <addr>0x0000</addr>
  <params>uint16_t lead, int32_t wide, uint8_t far *ptr, uint16_t tail</params>
  <reg-args>ax</reg-args>
  <call-convention>far-callee</call-convention>
  <return-type>int32_t</return-type>
</func-stub>
<func>
  <name>synthetic</name>
  <addr>0x0000</addr>
  <params>lead, wide, ptr, tail</params>
  mov ax, [bp+0x06]
  mov dx, [bp+0x08]
  leave
  retf 10
</func>
`;
const ctx=new CompileCtx(0), ast=parse(rawFixture);
prePhaseNodes(ast,ctx);
exact(emitNodes(ast,ctx),"558BEC8B46068B5608C9CA0A00");
for(const artifact of ctx.artifacts.filter(a=>a.name==="synthetic")) {
  assert.deepEqual(artifact.wideParameters,[createWideParameter(parseWideParameter("int32_t wide")!,6)]);
  assert.equal(artifact.returnStackBytes,10);
}
console.log("wide metadata: mixed far/near frames, stub inheritance, exact return bytes, type conflicts and artifact records passed");
