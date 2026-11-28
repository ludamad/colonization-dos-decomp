import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { parseWideLocal, createWideLocal, allocateWideLocal, validWideLocal, planWideLocalLoad, planWideLocalStore, planWideLocalPush,
  type WideLocal, type WideLocalWordOrder } from "../lib/c-wide-local.ts";
const signed=parseWideLocal("int32_t count")!,unsigned=parseWideLocal("uint32_t bits")!;
assert.deepEqual(signed,{kind:"wide-integer",name:"count",type:"int32"});
assert.deepEqual(unsigned,{kind:"wide-integer",name:"bits",type:"uint32"});
for(const bad of ["uint16_t word","uint32_t far *ptr","int32_t *ptr","uint32_t x[2]","uint32_t x @bp-4","uint32_t x=0","uint32_t x\n"])
  assert.equal(parseWideLocal(bad),undefined);

// Independent expected opcodes: MOV load 8B, MOV store 89, PUSH FF /6.
// BP addressing uses signed disp8 down to -128, then disp16. In the
// high-word-only disp8 boundary case, the low word requires disp16.
const fixtures=[
  {offset:-4,load:["8B46FC","8B56FE"],store:["8946FC","8956FE"],push:"FF76FEFF76FC"},
  {offset:-6,load:["8B46FA","8B56FC"],store:["8946FA","8956FC"],push:"FF76FCFF76FA"},
  {offset:-128,load:["8B4680","8B5682"],store:["894680","895682"],push:"FF7682FF7680"},
  {offset:-130,load:["8B867EFF","8B5680"],store:["89867EFF","895680"],push:"FF7680FFB67EFF"},
  {offset:-132,load:["8B867CFF","8B967EFF"],store:["89867CFF","89967EFF"],push:"FFB67EFFFFB67CFF"},
  {offset:-0x7FFE,load:["8B860280","8B960480"],store:["89860280","89960480"],push:"FFB60480FFB60280"},
];
function exact(lines:readonly string[],expected:string) {
  const assembled=assemble(lines.join("\n"),"synthetic-wide-local");
  assert.equal(Buffer.from(assembled.bytes).toString("hex").toUpperCase(),expected);
  assert.deepEqual(assembled.offsetErrors,[]);
  assert.deepEqual(assembled.spanMismatches,[]);
}
for(const f of fixtures) for(const declaration of [signed,unsigned]) {
  const local=createWideLocal(declaration,f.offset);
  assert(validWideLocal(local));
  assert.deepEqual(allocateWideLocal(declaration,-f.offset-4),{local,frameBytes:-f.offset});
  assert.equal(local.lowWord,f.offset);
  assert.equal(local.highWord,f.offset+2);
  for(const type of ["uint32","int32"]) {
    assert.deepEqual(planWideLocalLoad(local,type).clobbers,["ax","dx"]);
    assert.deepEqual(planWideLocalStore(local,type).clobbers,[]);
    for(const order of ["low-high","high-low"] as const) {
      const permutation=(words:string[])=> (order==="low-high"?words:[...words].reverse()).join("");
      exact(planWideLocalLoad(local,type,order).lines,permutation(f.load));
      exact(planWideLocalStore(local,type,order).lines,permutation(f.store));
    }
    const push=planWideLocalPush(local,type);
    assert.equal(push.stackBytes,4);
    assert.deepEqual(push.clobbers,[]);
    exact(push.lines,f.push);
  }
}
const first=allocateWideLocal(signed,2),second=allocateWideLocal(unsigned,first.frameBytes);
assert.deepEqual([first.local.lowWord,first.local.highWord,second.local.lowWord,second.local.highWord],[-6,-4,-10,-8]);
for(const frame of [-2,1,NaN,Infinity,0x7FFC,0x7FFE,0x8000])
  assert.throws(()=>allocateWideLocal(signed,frame),/frame range/);
for(const offset of [-0x8000,-3,-2,0,4,NaN,Infinity])
  assert.throws(()=>createWideLocal(signed,offset),/frame range/);
const local=createWideLocal(signed,-4);
for(const bad of [{...local,lowWord:-2},{...local,highWord:0},{...local,bpOffset:6,lowWord:6,highWord:8},
  {...local,stackBytes:2},{...local,stackSlots:1},{...local,storage:"parameter"},{...local,kind:"far-pointer"},{...local,type:"uint16"}]) {
  assert.equal(validWideLocal(bad as WideLocal),false);
  assert.throws(()=>planWideLocalLoad(bad as WideLocal,"uint32"),/contiguous/);
  assert.throws(()=>planWideLocalStore(bad as WideLocal,"uint32"),/contiguous/);
}
for(const type of ["int8","uint16","uint32_t","uint32[2]","far-pointer"]) {
  assert.throws(()=>planWideLocalLoad(local,type),/32-bit integer/);
  assert.throws(()=>planWideLocalStore(local,type),/32-bit integer/);
  assert.throws(()=>planWideLocalPush(local,type),/32-bit integer/);
}
assert.throws(()=>planWideLocalStore(local,"uint32","bad" as WideLocalWordOrder),/word order/);
console.log("wide local: 120 exact MOV/PUSH fixtures, frame allocation and type validation passed");

import { localLayout } from "../lib/stack-layout.ts";
import { FuncContext, CompileCtx } from "../lib/context.ts";
import "../tags/func.ts";
import { parse } from "../lib/parser.ts";
import { prePhaseNodes,emitNodes } from "../lib/codegen.ts";
const declarations=["uint8_t flag @bp-1","int32_t count","uint16_t words[2]","uint32_t bits","uint8_t far *ptr","tail"];
const layout=localLayout("fixture",declarations,[]);
assert.equal(layout.bytes,20);
assert.deepEqual(layout.names,["flag","count","words","bits","ptr","tail"]);
assert.deepEqual([...layout.wideLocals.values()],[createWideLocal(signed,-6),createWideLocal(unsigned,-14)]);
assert.equal(layout.arrays.get("words")?.bpOffset,-10);
assert.equal(layout.scalars.get("tail"),-20);
assert.equal(layout.farPointers.get("ptr")?.bpOffset,-18);
const fn=new FuncContext("fixture",[],declarations);
assert.equal(fn.localBytes(),20);
assert.deepEqual(fn.wideLocals(),[createWideLocal(signed,-6),createWideLocal(unsigned,-14)]);
assert.throws(()=>fn.resolve("count"),/explicit low\/high/);
assert.throws(()=>fn.subst("push bits"),/explicit low\/high/);
assert.equal(fn.subst("mov ax, [bp-0x06]"),"mov ax, [bp-0x06]");
for(const decls of [["int32_t count","count"],["count","int32_t count"],["int32_t count","uint32_t count"],["int32_t count","uint8_t count @bp-1"]])
  assert.throws(()=>localLayout("duplicate",decls,[]),/duplicate/);
assert.throws(()=>localLayout("duplicate",["int32_t count"],["count"]),/duplicate/);
assert.throws(()=>localLayout("overlap",["int32_t count","uint8_t alias @bp-3"],[]),/overlap/);
assert.throws(()=>localLayout("overflow",["uint8_t pad[32764]","int32_t count"],[]),/frame range/);
assert.throws(()=>new FuncContext("no_frame",[],["int32_t count"],0,"",false),/framed storage/);
assert.throws(()=>new FuncContext("override",[],["int32_t count"],2),/framed storage/);
const ast=parse(`<func>
  <name>fixture</name>
  <addr>0x0000</addr>
  <locals>int32_t count</locals>
  mov word [bp-0x04], ax
  mov word [bp-0x02], dx
  leave
  retf
</func>`);
const ctx=new CompileCtx(0);prePhaseNodes(ast,ctx);
exact(emitNodes(ast,ctx),"C80400008946FC8956FEC9CB");
assert.deepEqual(ctx.artifacts.find(a=>a.name==="fixture")?.wideLocals,[createWideLocal(signed,-4)]);
console.log("wide local metadata: packed/array/pointer mixed layout, frame constraints, artifacts and exact frame bytes passed");
