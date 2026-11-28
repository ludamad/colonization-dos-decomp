import assert from "node:assert/strict";
import {
  DEFAULT_CALL_EFFECT, UNKNOWN_ES, applyEsEffect, farWords, fixedSegmentKey,
  frameContract, hardwareDefaultSegment, holdsEs, joinEs, literalSegmentKey,
  resolveSegmentAccess, sameSegmentKey, segmentKeyFromWord, validateOffsetAlias,
  validatePointerValue, validateWordLocation, widenNearPointer,
  type AddressBase, type AbiEffect, type MemoryWord, type PointerValue,
  type Reg16, type SegReg, type WordLocation, type ConcreteProvenance,
} from "../lib/segmented-ir.ts";

const reg=(register:Reg16):WordLocation=>({kind:"register",register});
const seg=(register:SegReg):WordLocation=>({kind:"segment-register",register});
const imm=(value:number):WordLocation=>({kind:"immediate",value});
const mem=(base:AddressBase,displacement:number,provenance:ConcreteProvenance,scope:MemoryWord["scope"]="shared"):MemoryWord=>
  ({kind:"memory",address:{base,displacement},provenance,scope});
const near=(location:WordLocation,provenance:"ds"|"ss"|"cs"|"null"|"unknown"="ds"):Extract<PointerValue,{kind:"near16"}>=>
  ({kind:"near16",pointee:"uint16_t",provenance,location});
const effect=(writes:AbiEffect["writes"],memory:AbiEffect["memory"]="none"):AbiEffect=>({writes,memory});

// Independent hardware table. Equal DS/SS is a model fact, not a change
// in the provenance of a near or far pointer.
const defaults:Record<AddressBase,"ds"|"ss">={"direct":"ds","bx":"ds","si":"ds","di":"ds","bx+si":"ds","bx+di":"ds",
  "bp":"ss","bp+si":"ss","bp+di":"ss"};
let accesses=0;
for(const [base,defaultSeg] of Object.entries(defaults)) {
  const address={base:base as AddressBase,displacement:16};
  assert.equal(hardwareDefaultSegment(address),defaultSeg);
  for(const provenance of ["ds","ss","cs"] as const) {
    const expected=provenance===defaultSeg?null:provenance;
    assert.deepEqual(resolveSegmentAccess(provenance,address),{prefix:expected});
    // Neither a tie-breaking option alone nor an equality fact alone
    // authorizes erasing the original prefix.
    assert.deepEqual(resolveSegmentAccess(provenance,address,UNKNOWN_ES,{elideDsOnSs:true,elideSsOnDs:true}),{prefix:expected});
    assert.deepEqual(resolveSegmentAccess(provenance,address,UNKNOWN_ES,{ssEqualsDs:true}),{prefix:expected});
    assert.deepEqual(resolveSegmentAccess(provenance,address,UNKNOWN_ES,{ssEqualsDs:true,elideDsOnSs:true,elideSsOnDs:true}),
      {prefix:provenance==="cs"?"cs":null});
    accesses+=4;
  }
  for(const p of ["null","unknown"] as const)assert.throws(()=>resolveSegmentAccess(p,address),/concrete segment provenance/);
}
assert.throws(()=>hardwareDefaultSegment({base:"bp",displacement:32768}),/displacement range/);
assert.throws(()=>hardwareDefaultSegment({base:"direct",displacement:-1}),/displacement range/);

// Contiguous storage is little-endian offset then segment, preserving the
// provenance of the slot itself. Split storage is representation-independent.
for(const lo of [mem("bp",-32768,"ss","private-frame"),mem("bp",-4,"ss","private-frame"),
  mem("bp",32764,"ss"),mem("direct",65532,"ds")]) {
  assert.deepEqual(farWords({kind:"contiguous",offsetWord:lo}),{
    offset:lo,segment:{...lo,address:{...lo.address,displacement:lo.address.displacement+2}},
  });
}
for(const lo of [mem("bp",32765,"ss"),mem("direct",65533,"ds")])
  assert.throws(()=>farWords({kind:"contiguous",offsetWord:lo}),/displacement range/);
assert.deepEqual(farWords({kind:"split",offset:reg("si"),segment:mem("bp",-8,"ss","private-frame")}),
  {offset:reg("si"),segment:mem("bp",-8,"ss","private-frame")});
assert.deepEqual(farWords({kind:"split",offset:imm(0),segment:imm(0)}),{offset:imm(0),segment:imm(0)});
assert.throws(()=>farWords({kind:"split",offset:reg("ax"),segment:reg("ax")}),/overlap/);
assert.throws(()=>farWords({kind:"split",offset:mem("bp",-4,"ss"),segment:mem("bp",-3,"ss")}),/overlap/);
assert.throws(()=>validateWordLocation(mem("direct",0,"ds","private-frame")),/SS:BP/);
assert.throws(()=>validateWordLocation(imm(65536)),/immediate word/);
for(const p of ["ds","ss","cs"] as const) {
  const narrow=near(reg("bx"),p),wide=widenNearPointer(narrow);
  assert.deepEqual(wide,{kind:"far32",pointee:"uint16_t",provenance:p,location:{kind:"split",offset:reg("bx"),segment:seg(p)}});
}
assert.deepEqual(widenNearPointer(near(imm(0),"null")),{kind:"far32",pointee:"uint16_t",provenance:"null",location:{kind:"split",offset:imm(0),segment:imm(0)}});
assert.throws(()=>widenNearPointer(near(reg("bx"),"unknown")),/concrete segment provenance/);
assert.throws(()=>validatePointerValue(near(imm(1),"null")),/zero representation/);

// ES proofs include semantic value identity AND register/backing memory
// dependencies. Two reads of the same physical slot after distinct writes
// are not the same proof just because the address matches.
const stack=mem("bp",-6,"ss","private-frame");
const shared=mem("bx",12,"ds");
const stk1=segmentKeyFromWord(stack,"value-v1");
const stk1Again=segmentKeyFromWord({...stack,address:{...stack.address}},"value-v1");
const stk2=segmentKeyFromWord(stack,"value-v2");
const glob=segmentKeyFromWord(shared,"global-v1");
const dx=segmentKeyFromWord(reg("dx"),"dx-v1");
const ss=fixedSegmentKey("ss"),ds=fixedSegmentKey("ds");
assert.equal(sameSegmentKey(stk1,stk1Again),true);
assert.equal(sameSegmentKey(stk1,stk2),false);
assert.equal(sameSegmentKey(ss,ds),false);
assert.equal(sameSegmentKey(literalSegmentKey(0x111),literalSegmentKey(0x111,"load-relative")),false);
assert.deepEqual(stk1.dependencies,{registers:["bp","ss"],readsShared:false,readsPrivateFrame:true});
assert.deepEqual(glob.dependencies,{registers:["bx","ds"],readsShared:true,readsPrivateFrame:false});
assert.deepEqual(joinEs(holdsEs(stk1),holdsEs(stk1Again)),holdsEs(stk1));
for(const other of [holdsEs(stk2),holdsEs(glob),UNKNOWN_ES])assert.deepEqual(joinEs(holdsEs(stk1),other),UNKNOWN_ES);
assert.deepEqual(joinEs(UNKNOWN_ES,holdsEs(stk1)),UNKNOWN_ES);
for(const base of ["bp","bx"] as const) {
  const addr={base,displacement:0};
  const prov={kind:"far-segment",key:stk1} as const;
  assert.deepEqual(resolveSegmentAccess(prov,addr),{prefix:"es",loadEs:stk1});
  assert.deepEqual(resolveSegmentAccess(prov,addr,holdsEs(stk1Again)),{prefix:"es"});
  assert.deepEqual(resolveSegmentAccess(prov,addr,holdsEs(stk2)),{prefix:"es",loadEs:stk1});
}
const proof=holdsEs(stk1);
for(const writes of [["es"],["bp"],["ss"]] as const)assert.deepEqual(applyEsEffect(proof,effect(writes)),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(proof,effect(["ax"],"shared")),proof);
assert.deepEqual(applyEsEffect(proof,effect([],"all")),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(proof,DEFAULT_CALL_EFFECT),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(holdsEs(glob),effect(["ax"],"shared")),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(holdsEs(glob),effect(["bx"])),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(holdsEs(glob),effect(["si"])),holdsEs(glob));
assert.deepEqual(applyEsEffect(holdsEs(dx),effect(["dx"])),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(holdsEs(ds),effect(["ds"])),UNKNOWN_ES);
assert.deepEqual(applyEsEffect(holdsEs(ds),effect(["flags"],"all")),holdsEs(ds));

// ABI effects are checked against physical locations, not just pointer
// names. SI/DI are preserved only if saved by the enclosing function;
// BX and ES are not presumed live through a standard call.
const empty=frameContract([]),si=frameContract(["si"]),both=frameContract(["di","si"]);
assert.deepEqual(both.restores,["si","di"]);
assert.throws(()=>frameContract(["si","si"]),/ordered/);
for(const register of ["si","di"] as const) {
  assert.throws(()=>validateOffsetAlias({register,pointer:near(reg(register)),liveAcrossCall:false},empty),/requires a saved register/);
  validateOffsetAlias({register,pointer:near(reg(register)),liveAcrossCall:true},both);
}
validateOffsetAlias({register:"bx",pointer:near(reg("bx")),liveAcrossCall:false},empty);
assert.throws(()=>validateOffsetAlias({register:"bx",pointer:near(reg("bx")),liveAcrossCall:true},empty),/clobbered across call/);
validateOffsetAlias({register:"bx",pointer:near(reg("bx")),liveAcrossCall:true},empty,effect(["ax","cx","dx","es","flags"],"shared"));
assert.throws(()=>validateOffsetAlias({register:"si",pointer:near(reg("si"),"ss"),liveAcrossCall:true},si,effect(["ss"])),/provenance clobbered/);
assert.throws(()=>validateOffsetAlias({register:"si",pointer:near(reg("bx")),liveAcrossCall:false},si),/not resident/);
assert.throws(()=>validateOffsetAlias({register:"si",pointer:near(reg("si")),liveAcrossCall:false},{saves:["si","di"],restores:["si","di"]}),/reverse saves/);
const far=(offset:WordLocation,segment:WordLocation,k:ReturnType<typeof segmentKeyFromWord>):PointerValue=>
  ({kind:"far32",pointee:"struct Record",provenance:{kind:"far-segment",key:k},location:{kind:"split",offset,segment}});
validateOffsetAlias({register:"si",pointer:far(reg("si"),stack,stk1),liveAcrossCall:true},si);
assert.throws(()=>validateOffsetAlias({register:"si",pointer:far(reg("si"),seg("es"),segmentKeyFromWord(seg("es"),"es-v1")),liveAcrossCall:true},si),/clobbered across call/);
assert.throws(()=>validateOffsetAlias({register:"si",pointer:far(reg("si"),shared,glob),liveAcrossCall:true},si,effect([],"shared")),/clobbered across call/);
validateOffsetAlias({register:"si",pointer:far(reg("si"),shared,glob),liveAcrossCall:true},si,effect([],"none"));
assert.throws(()=>validateOffsetAlias({register:"si",pointer:far(reg("si"),stack,stk1),liveAcrossCall:true},si,effect([],"all")),/clobbered across call/);
console.log(`    segmented IR: ${accesses} independent segment-override cases, contiguous/split storage, widening, ES joins and call-lifetime contracts passed`);
