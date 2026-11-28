import assert from "node:assert/strict";
import { FuncContext, CompileCtx } from "../lib/context.ts";
import { callLayout, stackParameterOffset } from "../lib/call-layout.ts";
import { parameterLayout } from "../lib/stack-layout.ts";

const params=["uint16_t count","uint8_t far *source","struct Item __far *dest","int8_t flag","word"];
const expectedWidths=[2,4,4,2,2];
const parsed=parameterLayout("fixture",params);
assert.deepEqual(parsed.names,["count","source","dest","flag","word"]);
assert.equal(parsed.scalars.get("flag")?.bpOffset,16);
for (const c of ["near-caller","near-callee","far-caller","far-callee"]) {
  const ctx=new CompileCtx(0);
  ctx.registerSignature("fixture",params,"uint16_t");
  ctx.registerArgs("fixture",parsed.names,undefined,c);
  const call=ctx.funcCallLayouts.get("fixture")!;
  const base=c.startsWith("near") ? 4 : 6;
  assert.equal(call.stackBytes,14);
  assert.equal(call.stackParamCount,5);
  assert.deepEqual(call.stackParameterBytes,expectedWidths);
  assert.deepEqual(params.map((_,i)=>stackParameterOffset(call,i)),[base,base+2,base+6,base+10,base+12]);
  const f=new FuncContext("fixture",params,[],0,"",true,[],[],[],[],"uint16",call);
  const source=f.farPointer("source"),dest=f.farPointer("dest");
  assert(source&&"offsetWord" in source);
  assert(dest&&"offsetWord" in dest);
  assert.equal(source.offsetWord,base+2);
  assert.equal(source.segmentWord,base+4);
  assert.equal(dest.offsetWord,base+6);
  assert.equal(dest.segmentWord,base+8);
  assert.equal(f.stackScalar("flag")?.bpOffset,base+10);
  assert.equal(f.returnStackBytes,c.endsWith("callee")?14:0);
  assert.equal(f.resolve("flag"),`byte [bp+0x${(base+10).toString(16).toUpperCase().padStart(2,"0")}]`);
  assert.equal(f.resolve("word"),`word [bp+0x${(base+12).toString(16).toUpperCase().padStart(2,"0")}]`);
  assert.throws(()=>f.resolve("source"),/explicit offset\/segment/);
  assert.throws(()=>f.subst("push source"),/explicit offset\/segment/);
  assert.equal(f.subst("les bx, [bp+0x08]"),"les bx, [bp+0x08]");
}
const mixedParams=["uint16_t x","int16_t y","uint8_t far *data","int16_t stride","uint8_t far *mask","uint16_t count"];
for (const convention of ["near-caller","near-callee","far-caller","far-callee"]) {
  const base=convention.startsWith("near")?4:6;
  const ctx=new CompileCtx(0);
  ctx.registerSignature("mixed",mixedParams,"uint16_t");
  const regs=ctx.registerArgs("mixed",parameterLayout("mixed",mixedParams).names,"ax, dx",convention);
  const layout=ctx.funcCallLayouts.get("mixed")!;
  assert.deepEqual(layout.stackParameterBytes,[4,2,4,2]);
  assert.equal(layout.stackBytes,12);
  assert.equal(layout.stackParamCount,4);
  assert.deepEqual(mixedParams.map((_,i)=>stackParameterOffset(layout,i)),[undefined,undefined,base,base+4,base+6,base+10]);
  const fn=new FuncContext("mixed",mixedParams,[],0,"",true,[],regs,["y"],[],"uint16",layout);
  assert.equal(fn.resolve("x"),"ax");
  assert.equal(fn.resolve("y"),"word [bp-0x02]");
  assert.equal(fn.stackScalar("x")?.register,"ax");
  assert.equal(fn.stackScalar("x")?.bpOffset,undefined);
  assert.equal(fn.stackScalar("y")?.register,undefined);
  assert.equal(fn.stackScalar("y")?.bpOffset,-2);
  assert.equal(fn.stackScalar("stride")?.bpOffset,base+4);
  assert.equal(fn.stackScalar("count")?.bpOffset,base+10);
  assert.deepEqual(fn.farPointers().map(p=>[p.name,p.offsetWord,p.segmentWord]),[["data",base,base+2],["mask",base+6,base+8]]);
  assert.equal(fn.returnStackBytes,convention.endsWith("callee")?12:0);
  assert.throws(()=>new FuncContext("mixed",mixedParams,[],0,"",false,[],regs,[],[],"uint16",layout),/BP frame/);
}
assert.throws(()=>callLayout("bad",3,["ax","dx"],"far-callee",[2,4,2]),/not argument registers/);
assert.throws(()=>callLayout("bad",3,["ax"],undefined,[2,4,2]),/reg-args/);
const legacy=callLayout("legacy",2,[]);
assert.equal(legacy.stackParameterBytes,undefined);
assert.equal(legacy.stackBytes,4);
assert.equal(stackParameterOffset(legacy,1),8);
assert.throws(()=>new FuncContext("bad",params,[],0,"",false),/BP frame/);
assert.throws(()=>new FuncContext("bad",params,[],0,"",true,[],["ax"]),/reg-args|stack-only/);
assert.throws(()=>callLayout("bad",2,["ax"],"far-caller",[4,2]),/not argument registers/);
const defaultCtx=new CompileCtx(0);
defaultCtx.registerSignature("fixture",params,undefined);
defaultCtx.registerArgs("fixture",parsed.names,undefined);
assert.equal(defaultCtx.funcCallLayouts.get("fixture")?.stackBytes,14);
assert.throws(()=>defaultCtx.registerSignature("fixture",["count","uint16_t *source","dest","flag","word"],undefined),/far-pointer/);
assert.throws(()=>defaultCtx.registerSignature("fixture",["count","uint16_t far *source","dest","flag","word"],undefined),/far-pointer/);
console.log("far-pointer ABI integration: exact near/far frame positions, argument widths, cleanup and invalid layouts passed");

import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/call-named.ts";
import { parse } from "../lib/parser.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
const fixture = `
<func-stub>
  <name>target</name>
  <addr>0x2345:0x6789</addr>
  <params>int16_t count, uint8_t far *data, uint16_t tail</params>
  <call-convention>far-callee</call-convention>
</func-stub>
<func>
  <name>caller</name>
  <addr>0x100</addr>
  <params>uint8_t far *src, uint16_t tail</params>
  <call-named>
    <name>target</name>
    push tail
    push word [bp+0x08]
    push word [bp+0x06]
    push 7
  </call-named>
  leave
  retf
</func>
`;
const compileFixture=(source:string)=>{
  const ast=parse(source);
  const ctx=new CompileCtx(0);
  prePhaseNodes(ast,ctx);
  return { ctx, asm:emitNodes(ast,ctx).join("\n") };
};
const built=compileFixture(fixture);
assert.match(built.asm,/push word \[bp\+0x0A\]\s*(?:;[^\n]*\n\s*)?push word \[bp\+0x08\]\s*(?:;[^\n]*\n\s*)?push word \[bp\+0x06\]\s*(?:;[^\n]*\n\s*)?push 7\s*call word 0x2345:word 0x6789/);
assert.doesNotMatch(built.asm,/add sp/);
assert.equal(built.ctx.funcCallLayouts.get("target")?.stackBytes,8);
assert.equal(built.ctx.funcCallLayouts.get("caller")?.stackBytes,6);
assert.deepEqual((built.ctx.artifacts.find(a=>a.name==="caller")?.farPointers as Array<{offsetWord:number;segmentWord:number}>).map(p=>[p.offsetWord,p.segmentWord]),[[6,8]]);
assert.throws(()=>compileFixture(fixture.replace(/    push tail[\s\S]*?    push 7/,"    <args>1, 2, 3</args>")),/explicit offset\/segment stack preparation/);
assert.throws(()=>compileFixture(fixture.replace(/    push tail[\s\S]*?    push 7/,"    <count>1</count>\n    <data>2</data>\n    <tail>3</tail>")),/explicit offset\/segment stack preparation/);
console.log("far-pointer function and stub metadata, prepared-stack call, and automatic-call rejection passed");

// Independent byte fixture: AX carries the first word, DX the second. The
// far-pair's offset is the first stack word; the callee pops only 6 bytes.
import { assemble } from "../lib/assemble.ts";
const mixedFixture=compileFixture(`
<func-stub>
  <name>mixed_target</name>
  <addr>0x0000</addr>
  <params>uint16_t x, int16_t y, uint8_t far *p, int16_t tail</params>
  <reg-args>ax, dx</reg-args>
  <call-convention>far-callee</call-convention>
</func-stub>
<func>
  <name>mixed_target</name>
  <addr>0x0000</addr>
  <params>x, y, p, tail</params>
  les bx, [bp+0x06]
  mov ax, tail
  leave
  retf 6
</func>
`);
assert.equal(Buffer.from(assemble(mixedFixture.asm,"mixed-frame").bytes).toString("hex"),"558becc45e068b460ac9ca0600");
for (const record of mixedFixture.ctx.artifacts.filter(a=>a.name==="mixed_target")) {
  assert.equal(record.returnStackBytes,6);
  assert.deepEqual((record.farPointers as Array<{offsetWord:number;segmentWord:number}>).map(p=>[p.offsetWord,p.segmentWord]),[[6,8]]);
  assert.deepEqual(record.registerArgs,["ax","dx"]);
}
