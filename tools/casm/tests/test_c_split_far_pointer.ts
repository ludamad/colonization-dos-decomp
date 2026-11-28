import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { parseSplitFarPointerLocal, createSplitFarPointerLocal, planSplitFarPointerStore,
  planSplitFarPointerNullTest, planSplitFarPointerAccess, planSplitFarPointerReturn, planSplitFarPointerPush,
  splitFarRegisterFacts, intersectSplitFarRegisterFacts, planSplitFarPointerPairNullTest, planSplitFarPointerProvenReturn,
  planSplitFarPointerSegmentAccess,
  type FarPointerSplitLocal } from "../lib/c-split-far-pointer.ts";
import { applyEsEffect, DEFAULT_CALL_EFFECT, UNKNOWN_ES, joinEs } from "../lib/segmented-ir.ts";

function exact(lines: readonly string[], expected: string): void {
  const binary=assemble(lines.join("\n"),"synthetic-split-far-pointer");
  assert.equal(Buffer.from(binary.bytes).toString("hex"),expected.replaceAll(" ",""));
  assert.deepEqual(binary.offsetErrors,[]);
  assert.deepEqual(binary.spanMismatches,[]);
}

const byteDecl=parseSplitFarPointerLocal("uint8_t far *item @split=si")!;
assert.deepEqual(byteDecl,{kind:"far-pointer",name:"item",target:{kind:"integer",type:"uint8",elementSize:1},
  nativeDeclaration:"uint8_t *item",offsetRegister:"si"});
const wordDecl=parseSplitFarPointerLocal("int16_t __far *word @split=di")!;
assert.equal(wordDecl.nativeDeclaration,"int16_t *word");
for(const invalid of ["uint8_t far *p @split=ax","uint8_t *p @split=si","uint8_t far *p @split=es",
  "uint8_t far *p @split=si @split=di","uint8_t far *p @split=si\n"])
  assert.equal(parseSplitFarPointerLocal(invalid),undefined);
const b=createSplitFarPointerLocal(byteDecl,-2,["si"]);
const w=createSplitFarPointerLocal(wordDecl,-130,["si","di"],["si"]);
assert.deepEqual(b,{...byteDecl,storage:"split-local",stackBytes:2,stackSlots:1,bpOffset:-2,segmentWord:-2});
for(const offset of [0,-1,2,-32770,Infinity])assert.throws(()=>createSplitFarPointerLocal(byteDecl,offset,["si"]),/aligned negative/);
assert.throws(()=>createSplitFarPointerLocal(byteDecl,-2,[]),/callee-preserved/);
assert.throws(()=>createSplitFarPointerLocal(byteDecl,-2,["si"],["si"]),/conflicts/);

// Independently derived x86 encodings: 8B/89 MOV with register or BP
// mod/rm, 0B OR, 8E MOV segment, 26 ES override, FF /6 push memory.
const init=planSplitFarPointerStore(b,b.target);
assert.deepEqual(init.reads,["ax","dx"]);
assert.deepEqual(init.clobbers,["si"]);
assert.deepEqual(init.frameWrites,[-2]);
exact(init.lines,"8bf0 8956fe");
exact(planSplitFarPointerStore(w,w.target).lines,"8bf8 89967eff");
const nullTest=planSplitFarPointerNullTest(b);
assert.deepEqual(nullTest.clobbers,["ax"]);
assert.deepEqual(nullTest.reads,["si"]);
assert.equal(nullTest.flags,"zero-test");
exact(nullTest.lines,"8bc6 0b46fe");
exact(planSplitFarPointerNullTest(w,"dx").lines,"8bd7 0b967eff");
const indexed=planSplitFarPointerAccess(b,0);
assert.equal(indexed.operand,"byte [es:si]");
assert.deepEqual(indexed.clobbers,["es"]);
exact([...indexed.lines,`    mov ${indexed.operand}, 0xA5`],"8e46fe 26c604a5");
const wordIndex=planSplitFarPointerAccess(w,63);
assert.equal(wordIndex.operand,"word [es:di+0x007E]");
exact([...wordIndex.lines,`    mov ax, ${wordIndex.operand}`],"8e867eff 268b457e");
const wide=planSplitFarPointerAccess(w,64);
exact([...wide.lines,`    mov ax, ${wide.operand}`],"8e867eff 268b858000");
const neg=planSplitFarPointerAccess(b,-1);
exact([...neg.lines,`    mov al, ${neg.operand}`],"8e46fe 268a44ff");
exact(planSplitFarPointerReturn(b,b.target).lines,"8bc6 8b56fe");
exact(planSplitFarPointerReturn(w,w.target).lines,"8bc7 8b967eff");
exact(planSplitFarPointerPush(b,b.target).lines,"ff76fe 56");
exact(planSplitFarPointerPush(w,w.target).lines,"ffb67eff 57");
const loadedES=planSplitFarPointerSegmentAccess(b,0,undefined,"reload",UNKNOWN_ES,"version1");
exact(loadedES.plan.lines,"8e46fe");
const reusedES=planSplitFarPointerSegmentAccess(b,2,undefined,"reuse",loadedES.proof,"version1");
assert.deepEqual(reusedES.plan.clobbers,[]);
assert.deepEqual(reusedES.plan.frameReads,[]);
exact([...reusedES.plan.lines,`    mov ${reusedES.plan.operand}, 0x7F`],"26c644027f");
const afterSharedWrite=applyEsEffect(loadedES.proof,{writes:[],memory:"shared"});
assert.equal(afterSharedWrite.kind,"holds");
assert.equal(joinEs(afterSharedWrite,loadedES.proof).kind,"holds");
for(const proof of [UNKNOWN_ES,applyEsEffect(loadedES.proof,DEFAULT_CALL_EFFECT),
    applyEsEffect(loadedES.proof,{writes:[],memory:"all"}),joinEs(loadedES.proof,UNKNOWN_ES)])
  assert.throws(()=>planSplitFarPointerSegmentAccess(b,2,undefined,"reuse",proof,"version1"),/requires proven ES identity/);
assert.throws(()=>planSplitFarPointerSegmentAccess(b,0,undefined,"reuse",loadedES.proof,"version2"),/requires proven ES identity/);
assert.throws(()=>planSplitFarPointerSegmentAccess(w,0,undefined,"reuse",loadedES.proof,"version1"),/requires proven ES identity/);
const proof=splitFarRegisterFacts(b);
const pairTest=planSplitFarPointerPairNullTest(b,proof);
exact(pairTest.plan.lines,"0bd0");
exact(planSplitFarPointerPairNullTest(b,proof,"rm").plan.lines,"09c2");
assert.deepEqual(pairTest.facts,{pointer:"item",offsetAX:true,segmentDX:false});
assert.deepEqual(intersectSplitFarRegisterFacts(proof,pairTest.facts),pairTest.facts);
assert.equal(intersectSplitFarRegisterFacts(proof,splitFarRegisterFacts(w)),undefined);
assert.equal(intersectSplitFarRegisterFacts(proof,undefined),undefined);
exact(planSplitFarPointerProvenReturn(b,b.target,pairTest.facts,"offset-ax").lines,"8b56fe");
exact(planSplitFarPointerProvenReturn(b,b.target,proof,"pair").lines,"");
assert.throws(()=>planSplitFarPointerPairNullTest(b,pairTest.facts),/requires proven/);
assert.throws(()=>planSplitFarPointerProvenReturn(b,b.target,pairTest.facts,"pair"),/requires proven/);
assert.throws(()=>planSplitFarPointerProvenReturn(w,w.target,proof,"offset-ax"),/requires proven/);

// Combined synthetic call-result body: allocate the segment word, save the
// offset register, store returned pointer, test null, write one byte, return
// DX:AX unchanged, and restore the caller's preserved register.
const target=planSplitFarPointerAccess(b,2);
const returned=planSplitFarPointerReturn(b,b.target);
exact(["    enter 2, 0","    push si",...init.lines,...nullTest.lines,"    jz .done",
  ...target.lines,`    mov ${target.operand}, 0x3C`,".done:",...returned.lines,"    pop si","    leave","    retf"],
  "c8020000 56 8bf0 8956fe 8bc6 0b46fe 7408 8e46fe 26c644023c 8bc6 8b56fe 5e c9 cb");

for(const operation of [()=>planSplitFarPointerStore(b,w.target),()=>planSplitFarPointerReturn(b,w.target),
    ()=>planSplitFarPointerPush(b,w.target)])assert.throws(operation,/compatible pointee/);
for(const index of [-32769,32768,0.5])assert.throws(()=>planSplitFarPointerAccess(b,index),/displacement out of range/);
assert.throws(()=>planSplitFarPointerAccess(w,64,"byte"),/byte displacement out of range/);
const dword=createSplitFarPointerLocal(parseSplitFarPointerLocal("uint32_t far *wide @split=si")!,-2,["si"]);
assert.throws(()=>planSplitFarPointerAccess(dword,0),/8- or 16-bit/);
for(const invalid of [{...b,segmentWord:-1},{...b,storage:"local"},{...b,stackBytes:4},{...b,offsetRegister:"ax"}]) {
  assert.throws(()=>planSplitFarPointerReturn(invalid as FarPointerSplitLocal,b.target),/invalid split/);
}
console.log("    19 independent split far pointer byte fixtures, effect metadata, proof intersections and invalid allocations verified");
