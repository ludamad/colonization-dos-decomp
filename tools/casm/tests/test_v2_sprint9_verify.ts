// Independent physical-MIR checks for Sprint 9. A selector's intrinsic or
// cleanup marker is not trusted to establish a register, flag, or stack fact.
import assert from "node:assert/strict";
import { callLayout } from "../lib/call-layout.ts";
import { frameContract, type Reg16, type SegReg } from "../lib/segmented-ir.ts";
import { makePtrType, UINT8_TYPE, UINT16_TYPE, VOID_TYPE, type MirFunction, type MirInst, type MirOperand } from "../lib/v2/ir.ts";
import type { FragmentCall, FragmentContract, FragmentStackInst } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { verifyMir } from "../lib/v2/verify.ts";
import { verifyCrtStringBlocks } from "../lib/v2/crt_string_ops.ts";

let groups=0;
function test(name:string,fn:()=>void) { fn();groups++;console.log(`  PASS ${name}`); }
const r=(reg:Reg16):MirOperand=>({kind:"reg16",reg});
const b=(reg:"al"|"cl"):MirOperand=>({kind:"reg8",reg});
const s=(reg:SegReg):MirOperand=>({kind:"sreg",reg});
const imm=(value:number):MirOperand=>({kind:"imm",value});
const bp=(disp:number,width:1|2=2):MirOperand=>({kind:"mem",base:"bp",disp,width});
const inst=(op:MirInst["op"],...operands:MirOperand[]):MirInst=>({op,operands});
const tag=(typedIntrinsic:NonNullable<MirInst["typedIntrinsic"]>,op:MirInst["op"],...operands:MirOperand[]):MirInst=>({...inst(op,...operands),typedIntrinsic});
const move=(reg:Reg16,value:number)=>inst("mov",r(reg),imm(value));
const callTarget={kind:"far",seg:0x1234,off:0x5678} as const;
const ownedPush=(operand:MirOperand,owner=1,partial=false):FragmentStackInst=>({...inst("push",operand),fragmentStackRole:"argument",fragmentStackOwner:owner,...(partial?{byteArgumentPush:true}:{})});
const invoke=(callee:FragmentCall,defer=false):FragmentStackInst=>({...inst("call",callee.target),callLayout:callee.layout,callReturnBytes:callee.returnBytes,
  fragmentStackRole:"call",fragmentStackOwner:1,...(defer?{callDeferredCleanup:true}:{})});
const fragment=(overrides:Partial<FragmentContract>={}):FragmentContract=>({name:"caller",mode:"func-fragment",regBindings:[],scratchRegs:["ax","bx","cx","dx","si","di"],
  frameBindings:[{name:"local",bpOffset:-2,width:2,mode:"inout"}],allowReturn:true,
  returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,localBytes:2,returnBytes:0},
  memoryContract:"ordinary",flagsContract:"dead",dfContract:"establish-clear",dsContract:"direct",...overrides});
const frag=(code:MirInst[],overrides:Partial<FragmentContract>={})=>verifyFragmentMir([{label:"entry",insts:code}],fragment(overrides));
const whole=(code:MirInst[],framed=false):MirFunction=>({backend:"v2",name:"caller",returnType:VOID_TYPE,
  callLayout:callLayout("caller",0,[],"far-caller"),frameContract:frameContract([]),useBpFrame:framed,localStackBytes:framed?2:0,
  blocks:[{label:"entry",insts:code}]});
const prologue=[inst("push",r("bp")),inst("mov",r("bp"),r("sp")),inst("sub",r("sp"),imm(2))];
const epilogue=[inst("leave"),inst("retf")];
const clear=inst("cld");

const mixed:FragmentCall={name:"mixed",target:callTarget,returnBytes:0,
  layout:callLayout("mixed",4,["ax","dx"],"far-callee",[2,2,2,4]),paramTypes:[UINT16_TYPE,UINT16_TYPE,UINT8_TYPE,makePtrType(UINT16_TYPE,true)]};
test("mixed callee cleanup treats PUSH SS as an owned far pointer argument",()=>{
  const code=[inst("lea",r("ax"),bp(-2)),ownedPush(s("ss")),ownedPush(r("ax")),
    inst("mov",b("cl"),bp(-2,1)),ownedPush(r("cx"),1,true),inst("sub",r("ax"),r("ax")),inst("cwd"),invoke(mixed),...epilogue];
  frag(code,{calls:[mixed],dfContract:"preserve"});
  assert.throws(()=>frag(code.map((i,j)=>j===1?ownedPush(s("ss"),2):i),{calls:[mixed],dfContract:"preserve"}),/missing call stack arguments/);
  assert.throws(()=>frag(code.filter(i=>i.op!=="cwd"),{calls:[mixed],dfContract:"preserve"}),/undefined register lane.*d[lh]/);
  const m:MirInst={...invoke(mixed),callStackArgBytes:[1,4],callRegisterBytes:[2,2]};
  verifyMir(whole([...prologue,...code.slice(0,7),m,...epilogue],true));
  assert.throws(()=>verifyMir(whole([...prologue,...code.slice(0,7),{...m,callStackArgBytes:[2,4]},...epilogue],true)),/cannot supply a word/);
});

const caller:FragmentCall={name:"cdecl",target:callTarget,returnBytes:0,
  layout:callLayout("cdecl",1,[],"far-caller"),paramTypes:[UINT16_TYPE]};
test("deferred caller cleanup reaches LEAVE with only consumed argument words",()=>{
  const code=[ownedPush(bp(-2)),invoke(caller,true),...epilogue];
  frag(code,{calls:[caller],dfContract:"preserve"});
  const m={...invoke(caller,true),callStackArgBytes:[2] as const};
  verifyMir(whole([...prologue,inst("push",bp(-2)),m,...epilogue],true));
  verifyMir({...whole([],true),blocks:[{label:"entry",insts:[...prologue,inst("push",bp(-2)),m,inst("jmp",{kind:"label",label:"tail"})]},
    {label:"tail",insts:epilogue}]});
  for(const unsafe of [inst("mov",r("cx"),bp(-2)),inst("push",imm(1)),inst("add",r("sp"),imm(2)),inst("pop",r("ax"))]) {
    assert.throws(()=>frag([ownedPush(bp(-2)),invoke(caller,true),unsafe,...epilogue],{calls:[caller],dfContract:"preserve"}),/stack-independent terminal LEAVE/);
    assert.throws(()=>verifyMir(whole([...prologue,inst("push",bp(-2)),m,unsafe,...epilogue],true)),/stack-independent terminal LEAVE/);
  }
  assert.throws(()=>frag([inst("push",imm(7)),...code],{calls:[caller],dfContract:"preserve"}),/unrelated stack words/);
  assert.throws(()=>verifyMir(whole([inst("push",imm(7)),m,...epilogue])),/active BP frame/);
  assert.throws(()=>verifyMir(whole([...prologue,m,...epilogue],true)),/missing pushed|active BP frame/);
});

test("typed carry instructions require exact independent carry setup and word operands",()=>{
  const start=[move("ax",0xffff),move("bx",1),move("cx",1),inst("shr",r("cx"),imm(1))];
  for(const op of ["adc","sbb","rcl","rcr"] as const) {
    const value=tag(`${op}16`,op,r("ax"),op==="adc"||op==="sbb"?r("bx"):imm(1));
    const code=[...start,value];
    frag(code,{dfContract:"preserve"});verifyMir(whole([...code,inst("retf")]));
    for(const bad of [[...start.slice(0,-1),value],[...start,({...value,operands:[b("al"),imm(1)]})],[...start.slice(0,-1),inst("shr",r("ax"),imm(1)),value]]) {
      assert.throws(()=>frag(bad,{dfContract:"preserve"}),/typed carry|typed intrinsic/);
      assert.throws(()=>verifyMir(whole([...bad,inst("retf")])),/typed carry|typed intrinsic/);
    }
  }
});

test("typed exchange requires a writable DS word and initialized exchange register",()=>{
  const address:MirOperand={kind:"mem",disp:0x2200,width:2};
  const x=tag("xchg16","xchg",address,r("ax"));
  frag([move("ax",7),x],{dfContract:"preserve"});verifyMir(whole([move("ax",7),x,inst("retf")]));
  assert.throws(()=>frag([x],{dfContract:"preserve"}),/undefined register lane.*a[lh]/);
  assert.throws(()=>verifyMir(whole([x,inst("retf")])),/undefined register lane.*a[lh]/);
  for(const bad of [tag("xchg16","xchg",r("ax"),r("bx")),tag("xchg16","xchg",bp(-2),r("ax")),tag("xchg16","xchg",{...address,seg:"es"},r("ax"))]) {
    assert.throws(()=>frag([move("ax",7),move("bx",9),bad],{dfContract:"preserve"}),/typed intrinsic/);
    assert.throws(()=>verifyMir(whole([move("ax",7),move("bx",9),bad,inst("retf")])),/typed intrinsic/);
  }
});

test("typed strings require known DF and restore clear after STD",()=>{
  const std=tag("std","std");const scan:MirInst={...tag("repne-scasb","scasb"),encoding:{rep:"repne"}};
  const init=[move("ax",0),move("cx",2),move("di",0x2000),move("si",0x3000)];
  const strings=[scan,tag("lodsb","lodsb"),tag("stosb","stosb"),tag("stosw","stosw")];
  const full=[...init,std,...strings,clear];
  frag(full);
  verifyMir({...whole([],true),frameContract:frameContract(["di","si"]),blocks:[{label:"entry",insts:[...prologue,inst("push",r("di")),inst("push",r("si")),...full,inst("pop",r("si")),inst("pop",r("di")),...epilogue]}]});
  assert.throws(()=>frag([...init,...strings,clear]),/undefined flag DF/);
  assert.throws(()=>frag([...init,std,...strings]),/DF is not definitely clear/);
  const wrap=(body:MirInst[])=>whole([...prologue,inst("push",r("di")),inst("push",r("si")),...body,inst("pop",r("si")),inst("pop",r("di")),...epilogue],true);
  assert.throws(()=>verifyMir(wrap([...init,...strings,clear])),/established DF/);
  assert.throws(()=>verifyMir(wrap([...init,std,...strings])),/restore clear DF/);
  for(const bad of [{...scan,encoding:{rep:"rep" as const}}, {...scan,operands:[r("di")]}, {...tag("lodsb","lodsb"),encoding:{rep:"rep" as const}}]) {
    assert.throws(()=>frag([...init,clear,bad]),/typed intrinsic|invalid REP|invalid segmented string operands/);
    assert.throws(()=>verifyMir(wrap([...init,clear,bad])),/typed intrinsic/);
  }
  assert.throws(()=>frag(full,{memoryContract:"unspecified"}),/ordinary memory/);
});

test("typed implicit string accesses cannot alias partially initialized argument slots",()=>{
  const byteCall:FragmentCall={...caller,layout:callLayout("byte",1,[],"far-caller"),paramTypes:[UINT8_TYPE]};
  const store=tag("stosb","stosb");
  const init=[clear,move("di",0x2000),inst("mov",b("al"),imm(7))];
  assert.throws(()=>frag([...init,ownedPush(r("ax"),1,true),store,invoke(byteCall),inst("add",r("sp"),imm(2))],{calls:[byteCall]}),
    /unverifiable string access while byte argument padding is live/);
  const push:MirInst={...inst("push",r("ax")),byteArgumentPush:true};
  const m:MirInst={...invoke(byteCall),callStackArgBytes:[1]};
  assert.throws(()=>verifyMir(whole([...prologue,inst("push",r("di")),...init,push,store,m,inst("add",r("sp"),imm(2)),
    inst("pop",r("di")),...epilogue],true)),/unverifiable string access while byte argument padding is live/);
});

test("typed interrupt vectors require every register input and define AX only",()=>{
  const init=[move("ax",0x200),move("bx",0),move("cx",0),move("dx",0)];
  for(const [dosService,vector] of [["int21",0x21],["int10",0x10],["int16",0x16],["int1a",0x1a],["int33",0x33]] as const) {
    const i:MirInst={...inst("int",imm(vector)),dosService};
    const readAx=inst("mov",r("cx"),r("ax"));
    frag([...init,i,readAx],{dfContract:"preserve"});verifyMir(whole([...init,i,readAx,inst("retf")]));
    assert.throws(()=>frag([...init.slice(0,-1),i],{dfContract:"preserve"}),/undefined register lane.*d[lh]/);
    assert.throws(()=>verifyMir(whole([...init.slice(0,-1),i,inst("retf")])),/undefined register lane.*d[lh]/);
    const readBx=inst("mov",r("cx"),r("bx"));
    assert.throws(()=>frag([...init,i,readBx],{dfContract:"preserve"}),/undefined register lane.*b[lh]/);
    assert.throws(()=>verifyMir(whole([...init,i,readBx,inst("retf")])),/undefined register lane.*b[lh]/);
    const wrong={...i,operands:[imm(0x22)]};
    assert.throws(()=>frag([...init,wrong],{dfContract:"preserve"}),/service\/vector/);
    assert.throws(()=>verifyMir(whole([...init,wrong,inst("retf")])),/matching vector/);
  }
});

test("CRT verifier rejects general typed metadata rather than inheriting new permissions",()=>{
  assert.throws(()=>verifyCrtStringBlocks([{label:"entry",insts:[tag("std","std"),clear,inst("ret")]}],callLayout("crt",0,[],"near-caller")),/not valid in a CRT string plan/);
});
console.log(`${groups} Sprint 9 independent MIR verifier groups passed`);
