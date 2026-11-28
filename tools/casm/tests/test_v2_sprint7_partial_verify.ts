// Sprint 7: independently verify the proof for a PUSH whose high byte is
// ABI padding. These fixtures intentionally construct physical MIR; the
// compiler cannot make a forged annotation valid by adding its own metadata.
import assert from "node:assert/strict";
import { prePhaseNodes } from "../lib/codegen.ts";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { parse } from "../lib/parser.ts";
import { buildFuncFragmentContract } from "../lib/v2/func_fragment_bridge.ts";
import "../tags/func-stub.ts";
import { callLayout } from "../lib/call-layout.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import type { FragmentCall, FragmentContract, FragmentStackInst } from "../lib/v2/fragment.ts";
import { INT8_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE, type MirBlock, type MirInst, type MirOperand, typeWidthBytes, type V2Type } from "../lib/v2/ir.ts";

let tests = 0;
function test(name: string, fn: () => void): void {
  fn(); tests++; console.log(`  PASS ${name}`);
}
const ax = {kind:"reg16", reg:"ax"} as const;
const al = {kind:"reg8", reg:"al"} as const;
const sp = {kind:"reg16", reg:"sp"} as const;
const cx = {kind:"reg16", reg:"cx"} as const;
const imm = (value: number): MirOperand => ({kind:"imm", value});
const bp = (disp: number, width: 1|2=2): MirOperand => ({kind:"mem",base:"bp",disp,width});
const inst = (op: MirInst["op"], ...operands: MirOperand[]): MirInst => ({op,operands});
function callee(paramTypes: readonly V2Type[], opts: Partial<FragmentCall> = {}): FragmentCall {
  return {name:"outer",layout:callLayout("outer",paramTypes.length,[],"far-caller",paramTypes.map(t=>t===UINT32_TYPE?4:2)),
    target:{kind:"far",seg:0x1234,off:0x5678},returnBytes:0,paramTypes,...opts};
}
function contract(calls: readonly FragmentCall[], overrides: Partial<FragmentContract>={}): FragmentContract {
  return {name:"padding",mode:"func-fragment",regBindings:[],scratchRegs:["ax","bx","cx","dx"],
    frameBindings:[{name:"local",bpOffset:-2,width:2,mode:"inout"}],allowReturn:true,
    returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,localBytes:2,returnBytes:0},
    memoryContract:"ordinary",flagsContract:"dead",dfContract:"preserve",calls,...overrides};
}
const setLow = inst("mov",al,imm(0xfa));
const fullPush = (value: number, owner=1): FragmentStackInst => ({...inst("push",imm(value)),fragmentStackRole:"argument",fragmentStackOwner:owner});
const partialPush = (owner=1): FragmentStackInst => ({...inst("push",ax),byteArgumentPush:true,fragmentStackRole:"argument",fragmentStackOwner:owner});
const invoke = (call: FragmentCall, owner=1): FragmentStackInst => ({...inst("call",call.target),callLayout:call.layout,callReturnBytes:call.returnBytes,
  fragmentStackRole:"call",fragmentStackOwner:owner});
const cleanup = (bytes: number): MirInst => inst("add",sp,imm(bytes));
const run = (calls: readonly FragmentCall[], instructions: readonly MirInst[], overrides?: Partial<FragmentContract>) =>
  verifyFragmentMir([{label:"entry",insts:instructions}],contract(calls,overrides));
const byteCallee = callee([UINT8_TYPE]);
const wordCallee = callee([UINT16_TYPE]);

test("partial push permits an undefined high lane only in a typed byte stack slot", () => {
  run([byteCallee],[setLow,partialPush(),invoke(byteCallee),cleanup(2)]);
  const signed = callee([INT8_TYPE]);
  run([signed],[setLow,partialPush(),invoke(signed),cleanup(2)]);
  assert.throws(()=>run([byteCallee],[partialPush(),invoke(byteCallee),cleanup(2)]),/undefined register lane.*al/);
  assert.throws(()=>run([byteCallee],[setLow,inst("push",ax),invoke(byteCallee),cleanup(2)]),/undefined register lane.*ah/);
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),inst("mov",cx,ax),invoke(byteCallee),cleanup(2)]),/undefined register lane.*ah/);
});
test("byte argument proof is checked against the declared ABI", () => {
  const bad = [wordCallee,{...byteCallee,paramTypes:undefined},{...byteCallee,unprototyped:true}];
  for(const call of bad) assert.throws(()=>run([call],[setLow,partialPush(),invoke(call),cleanup(2)]),/cannot supply a word or unprototyped parameter/);
  assert.throws(()=>run([byteCallee,wordCallee],[setLow,partialPush(),invoke(byteCallee),cleanup(2)]),/cannot supply a word/);
  assert.throws(()=>run([byteCallee],[setLow,partialPush(2),invoke(byteCallee),cleanup(2)]),/missing call stack arguments/);
  const mixed = callee([UINT8_TYPE,UINT32_TYPE,INT8_TYPE]);
  run([mixed],[setLow,partialPush(),fullPush(0x2468),fullPush(0x1357),partialPush(),invoke(mixed),cleanup(8)]);
  assert.throws(()=>run([mixed],[setLow,fullPush(1),partialPush(),fullPush(2),partialPush(),invoke(mixed),cleanup(8)]),/cannot supply a word/);
});
test("forged byte tags cannot annotate memory, stack staging or code-region pushes", () => {
  assert.throws(()=>run([byteCallee],[{...partialPush(),operands:[bp(-2)]},invoke(byteCallee),cleanup(2)]),/owned word argument push/);
  assert.throws(()=>run([byteCallee],[setLow,{...partialPush(),fragmentStackRole:"staging"} as FragmentStackInst,invoke(byteCallee),cleanup(2)]),/owned word argument push/);
  const region:FragmentContract={...contract([]),mode:"code-region",returnContract:undefined};
  assert.throws(()=>verifyFragmentMir([{label:"entry",insts:[setLow,{...partialPush(),fragmentStackRole:undefined,fragmentStackOwner:undefined} as FragmentStackInst]}],region),/owned word argument push/);
});
test("partial stack slot survives nested call and permits disjoint BP reads", () => {
  const inner = callee([UINT16_TYPE],{name:"inner",target:{kind:"far",seg:0x1234,off:0x2222}});
  // Rightmost outer argument remains below the inner call's own full word.
  const outer = callee([UINT16_TYPE,UINT8_TYPE]);
  run([inner,outer],[setLow,partialPush(1),inst("mov",cx,bp(-2)),fullPush(0x789a,2),invoke(inner,2),cleanup(2),fullPush(0xbeef,1),invoke(outer,1),cleanup(4)]);
});
test("partial slot cannot be popped, prematurely discarded, or escape a fragment", () => {
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),inst("pop",cx)]),/cannot be popped as a word/);
  const pop: FragmentStackInst={...inst("pop",cx),fragmentStackRole:"cleanup"};
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),invoke(byteCallee),pop]),/cannot be popped as a word/);
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),cleanup(2)]),/invalid caller stack cleanup/);
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),invoke(byteCallee)],{stackDelta:-2}),/padding may not escape/);
  const calleeClean = callee([UINT8_TYPE],{layout:callLayout("outer",1,[],"far-callee")});
  run([calleeClean],[setLow,partialPush(),invoke(calleeClean)]);
});
test("known and unverifiable BP aliases into padding are rejected", () => {
  const overlap:Partial<FragmentContract>={frameBindings:[{name:"bad",bpOffset:-4,width:2,mode:"inout"}]};
  for(const read of [inst("mov",cx,bp(-4)),inst("mov",{kind:"reg8",reg:"cl"},bp(-3,1)),inst("lea",cx,bp(-3))])
    assert.throws(()=>run([byteCallee],[setLow,partialPush(),read,invoke(byteCallee),cleanup(2)],overlap),/aliases byte argument padding/);
  const unknown:Partial<FragmentContract>={...overlap,returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:0}};
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),inst("mov",cx,bp(-4)),invoke(byteCallee),cleanup(2)],unknown),/unverifiable SS access/);
  const wideOverlap:Partial<FragmentContract>={frameBindings:[{name:"ptr",bpOffset:-6,width:4,mode:"inout"}],
    returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:0,localBytes:2}};
  assert.throws(()=>run([byteCallee],[setLow,partialPush(),inst("les",{kind:"reg16",reg:"bx"},bp(-6)),invoke(byteCallee),cleanup(2)],wideOverlap),/aliases byte argument padding/);
});
test("control-flow joins preserve a possibly partial slot", () => {
  const entry:MirBlock={label:"entry",insts:[setLow,inst("cmp",al,imm(0)),{op:"jcc",cc:"e",operands:[{kind:"label",label:"whole"}]}]};
  const p:MirBlock={label:"part",insts:[partialPush(),inst("jmp",{kind:"label",label:"join"})]};
  const w:MirBlock={label:"whole",insts:[fullPush(0xffff)]};
  const tail:MirBlock={label:"join",insts:[invoke(byteCallee),cleanup(2)]};
  verifyFragmentMir([entry,p,w,tail],contract([byteCallee]));
  assert.throws(()=>verifyFragmentMir([entry,p,w,{...tail,insts:[invoke(wordCallee),cleanup(2)]}],contract([wordCallee])),/cannot supply a word/);
});
test("real typed CASM stub preserves source widths independently of physical stack widths", () => {
  const ctx = new CompileCtx(0x9f00);
  ctx.func = new FuncContext("caller",[],["uint8_t local"],0,"",true);
  ctx.segIndex.set("caller",0);
  prePhaseNodes(parse(`<func-stub>
    <name>typed_worker</name>
    <addr>0x1234:0x5678</addr>
    <params>int16_t selector, int8_t flag, int32_t count, uint8_t far *buffer</params>
    <reg-args>dx</reg-args>
    <call-convention>far-caller</call-convention>
    <return-type>void</return-type>
  </func-stub>`,"sprint7-typed.casm"),ctx);
  const c = buildFuncFragmentContract(ctx), call = c.calls!.find(x=>x.name==="typed_worker")!;
  assert.deepEqual(call.paramTypes!.map(typeWidthBytes),[2,1,4,4]);
  assert.deepEqual(call.layout.stackParameterBytes,[2,4,4]);
  assert.equal(call.layout.stackBytes,10);
  const body = [setLow,fullPush(0x2000),fullPush(0xabcd),fullPush(0xffff),fullPush(0x1234),partialPush(),
    inst("mov",{kind:"reg16",reg:"dx"},imm(3)),invoke(call),cleanup(10)];
  verifyFragmentMir([{label:"entry",insts:body}],c);
  assert.throws(()=>verifyFragmentMir([{label:"entry",insts:[setLow,partialPush(),fullPush(1),fullPush(2),fullPush(3),fullPush(4),
    inst("mov",{kind:"reg16",reg:"dx"},imm(3)),invoke(call),cleanup(10)]}],c),/cannot supply a word/);
});
console.log(`${tests} Sprint 7 fragment ABI padding verifier tests passed`);
