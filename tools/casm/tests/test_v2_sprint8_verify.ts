// Sprint 8 independent physical-MIR proofs. These adversarial fixtures do
// not rely on selector metadata or on the C frontend to reject forged code.
import assert from "node:assert/strict";
import { callLayout } from "../lib/call-layout.ts";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { frameContract, type Reg16, type SegReg } from "../lib/segmented-ir.ts";
import { buildFuncFragmentContract } from "../lib/v2/func_fragment_bridge.ts";
import type { FragmentCall, FragmentContract, FragmentStackInst } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { UINT8_TYPE, UINT16_TYPE, VOID_TYPE, type MirBlock, type MirFunction, type MirInst, type MirOperand } from "../lib/v2/ir.ts";
import { verifyMir } from "../lib/v2/verify.ts";

let tests=0;
function test(name: string, fn: () => void) { fn(); tests++; console.log(`  PASS ${name}`); }
const r=(reg:Reg16):MirOperand=>({kind:"reg16",reg});
const s=(reg:SegReg):MirOperand=>({kind:"sreg",reg});
const imm=(value:number):MirOperand=>({kind:"imm",value});
const label=(label:string):MirOperand=>({kind:"label",label});
const inst=(op:MirInst["op"],...operands:MirOperand[]):MirInst=>({op,operands});
const rep=(op:"movsb"|"movsw"|"stosw"|"lodsw"):MirInst=>({op,operands:[],encoding:{rep:"rep"}});
function fragment(overrides:Partial<FragmentContract>={}):FragmentContract {
  return {name:"ordinary_string",mode:"func-fragment",flagsContract:"dead",dfContract:"clear",dsContract:"direct",memoryContract:"ordinary",
    regBindings:[
      {name:"dst",reg:"di",width:2,mode:"inout",type:UINT16_TYPE},
      {name:"src",reg:"si",width:2,mode:"inout",type:UINT16_TYPE},
      {name:"count",reg:"cx",width:2,mode:"inout",type:UINT16_TYPE},
      {name:"fill",reg:"ax",width:2,mode:"inout",type:UINT16_TYPE}],
    scratchRegs:["bx","dx"],...overrides};
}
function run(instructions:readonly MirInst[], overrides:Partial<FragmentContract>={}) {
  verifyFragmentMir([{label:"entry",insts:instructions}],fragment(overrides));
}

test("ordinary mixed REP copies cannot inherit special segmented-domain permissions",()=>{
  for(const op of ["movsb","movsw","stosw"] as const) run([rep(op)]);
  assert.throws(()=>run([rep("movsw")],{dsContract:"unknown"}),/forbidden fragment opcode/);
  for(const op of ["movsb","movsw","stosw"] as const)
    assert.throws(()=>run([rep(op)],{memoryContract:"unspecified"}),/ordinary|forbidden fragment opcode/);
  assert.throws(()=>run([rep("lodsw")]),/forbidden fragment opcode/);
  assert.throws(()=>run([inst("movsw")]),/forbidden fragment opcode/);
  assert.throws(()=>run([{...rep("movsw"),encoding:{rep:"repne"}}]),/forbidden fragment opcode|invalid REP/);
  assert.throws(()=>run([{...rep("stosw"),encoding:{rep:"repne"}}]),/requires ordinary memory and REP/);
  assert.throws(()=>run([{...rep("movsw"),operands:[r("si")]}]),/invalid segmented string operands/);
  assert.throws(()=>run([{...rep("movsw"),encoding:{rep:"rep",segOverride:"ss"}}]),/unsupported fragment encoding/);
  assert.throws(()=>run([inst("mov",s("ds"),r("ax")),rep("movsw")]),/DS|undeclared register/);
});

test("string operation must read defined SI, DI, CX and writable live cursors",()=>{
  for(const reg of ["si","di","cx"] as const) {
    const regs=fragment().regBindings;
    assert.throws(()=>run([rep("movsw")],{regBindings:regs.map(b=>b.reg===reg?{...b,mode:"in"}:b)}),/in-only/);
    assert.throws(()=>run([rep("movsw")],{regBindings:regs.map(b=>b.reg===reg?{...b,mode:"out"}:b)}),/undefined register lane/);
  }
  assert.throws(()=>run([rep("stosw")],{regBindings:fragment().regBindings.map(b=>b.reg==="ax"?{...b,mode:"out"}:b)}),/undefined register lane/);
});

test("DF must be definitely clear along every path and every mixed exit",()=>{
  assert.throws(()=>run([rep("movsw")],{dfContract:"preserve"}),/undefined flag DF/);
  assert.throws(()=>run([rep("stosw")],{dfContract:"establish-clear"}),/undefined flag DF/);
  run([inst("cld"),rep("movsw")],{dfContract:"establish-clear"});
  assert.throws(()=>run([inst("cld"),rep("movsw"),inst("std")],{dfContract:"establish-clear"}),/DF is not definitely clear/);
  const head:MirBlock={label:"entry",insts:[inst("cmp",r("ax"),imm(0)),{op:"jcc",cc:"e",operands:[label("alternate")]}]};
  const first:MirBlock={label:"first",insts:[inst("cld"),inst("jmp",label("join"))]};
  const alt:MirBlock={label:"alternate",insts:[]};
  const join:MirBlock={label:"join",insts:[rep("movsb")]};
  const c=fragment({dfContract:"establish-clear"});
  assert.throws(()=>verifyFragmentMir([head,first,alt,join],c),/undefined flag DF/);
  verifyFragmentMir([head,first,{...alt,insts:[inst("cld")]},join],c);
});

test("POPF cannot falsely retain an intervening CLD proof",()=>{
  const c={dfContract:"establish-clear" as const};
  assert.throws(()=>run([inst("pushf"),inst("cld"),inst("popf"),rep("movsw")],c),/undefined flag DF/);
  assert.throws(()=>run([inst("pushf"),inst("cld"),inst("popf")],c),/DF is not definitely clear/);
  run([inst("cld"),inst("pushf"),inst("std"),inst("popf"),rep("movsw")],c);
  const head:MirBlock={label:"entry",insts:[inst("cmp",r("ax"),imm(0)),{op:"jcc",cc:"e",operands:[label("dirty")]}]};
  const clean:MirBlock={label:"clean",insts:[inst("cld"),inst("pushf"),inst("jmp",label("join"))]};
  const dirty:MirBlock={label:"dirty",insts:[inst("std"),inst("pushf")]};
  const join:MirBlock={label:"join",insts:[inst("popf"),rep("movsw")]};
  assert.throws(()=>verifyFragmentMir([head,clean,dirty,join],fragment(c)),/undefined flag DF/);
  verifyFragmentMir([head,clean,dirty,{...join,insts:[inst("popf"),inst("cld"),rep("movsw")]}],fragment(c));
});

const callee:FragmentCall={name:"callee",layout:callLayout("callee",0,[],"far-caller"),target:{kind:"far",seg:0x1234,off:0x5678},returnBytes:0};
const call:MirInst={...inst("call",callee.target),callLayout:callee.layout,callReturnBytes:0};
test("mixed string operation cannot use ES clobbered by a call",()=>{
  assert.throws(()=>run([call,inst("mov",r("cx"),imm(2)),rep("movsw")],{calls:[callee]}),/undefined register lane.*es/);
  run([call,inst("mov",r("ax"),imm(0x4000)),inst("mov",s("es"),r("ax")),inst("mov",r("cx"),imm(2)),rep("movsw")],{calls:[callee]});
});

test("implicit string addresses cannot read or overwrite a live partial argument slot",()=>{
  const byteCallee:FragmentCall={...callee,layout:callLayout("byte_callee",1,[],"far-caller"),paramTypes:[UINT8_TYPE]};
  const padding:FragmentStackInst={...inst("push",r("ax")),byteArgumentPush:true,fragmentStackRole:"argument",fragmentStackOwner:1};
  const invoke:FragmentStackInst={...call,callLayout:byteCallee.layout,fragmentStackRole:"call",fragmentStackOwner:1};
  assert.throws(()=>run([padding,rep("movsw"),invoke,inst("add",r("sp"),imm(2))],{calls:[byteCallee]}),/unverifiable string access while byte argument padding is live/);
});

function whole(instructions:readonly MirInst[]):MirFunction {
  return {backend:"v2",name:"selector",returnType:VOID_TYPE,callLayout:callLayout("selector",0,[],"far-caller"),
    useBpFrame:false,frameContract:frameContract([]),localStackBytes:0,blocks:[{label:"entry",insts:[...instructions,inst("retf")]}]};
}
const esRead:MirInst=inst("mov",r("ax"),{kind:"mem",seg:"es",disp:0x1234,width:2});
test("whole MIR explicit ES setter must be valid and reestablish ES after clobber",()=>{
  assert.throws(()=>verifyMir(whole([inst("mov",s("es"),imm(0x1234)),esRead])),/invalid segment MOV operands/);
  assert.throws(()=>verifyMir(whole([inst("mov",s("es"),s("ds")),esRead])),/invalid segment MOV operands/);
  assert.throws(()=>verifyMir(whole([inst("mov",s("ss"),r("ax"))])),/invalid segment MOV operands/);
  assert.throws(()=>verifyMir(whole([call,esRead])),/undefined register lane es/);
  assert.throws(()=>verifyMir(whole([call,inst("mov",s("es"),r("ax")),esRead])),/undefined register lane al/);
  verifyMir(whole([call,inst("mov",r("ax"),imm(0x5000)),inst("mov",s("es"),r("ax")),esRead]));
});

test("real mixed bridge opts in only to an explicit unshadowed CLD plus string intrinsic",()=>{
  const ctx=new CompileCtx(0x9f00);
  ctx.func=new FuncContext("caller",[],["uint16_t temp"],0,"",true);
  ctx.segIndex.set("caller",0);
  const make=(source:string)=>buildFuncFragmentContract(ctx,"sprint8-verify.casm",1,source);
  assert.equal(make("dos_clear_direction_flag(); casm_memcpy_words(dst,src,count);").dfContract,"establish-clear");
  assert.equal(make("dos_clear_direction_flag(); casm_memset_words(dst,word,count);").dfContract,"establish-clear");
  assert.equal(make("/* dos_clear_direction_flag(); */ casm_memcpy_words(dst,src,count);").dfContract,"preserve");
  assert.equal(make("casm_memcpy_words(dst,src,count);").dfContract,"preserve");
  assert.equal(make("dos_clear_direction_flag(); temp=0;").dfContract,"preserve");
  ctx.func=new FuncContext("caller",[],["uint16_t dos_clear_direction_flag"],0,"",true);
  assert.equal(make("dos_clear_direction_flag(); casm_memcpy_words(dst,src,count);").dfContract,"preserve");
});
console.log(`${tests} Sprint 8 independent string/segment verifier test groups passed`);
