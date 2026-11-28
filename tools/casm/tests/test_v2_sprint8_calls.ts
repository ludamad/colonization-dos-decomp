// Sprint 8 call ABI: exact machine bytes plus independent simulated calls.
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { callLayout } from "../lib/call-layout.ts";
import { compileV2Fragment, type FragmentCall, type FragmentContract } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import { INT16_TYPE, UINT16_TYPE, UINT8_TYPE, VOID_TYPE, makePtrType, makeStructType, type V2Type, type V2ExternFuncDecl } from "../lib/v2/ir.ts";
import { lanesOfReg } from "../lib/v2/x86_table.ts";
import { runX86_16, type SimCallOptions, type ExternStub } from "./v2_x86_sim.ts";

let passed=0, failed=0, vectors=0;
function test(name:string, fn:()=>void):void {
  try { fn(); passed++; console.log("  PASS "+name); }
  catch (e) { failed++; console.error("  FAIL "+name,e); }
}
const near=makePtrType(UINT16_TYPE,false,"ds"), far=makePtrType(VOID_TYPE,false,"far"), record=makeStructType("Record");
const globals=[{name:"g",address:0x1234,type:UINT16_TYPE},{name:"h",address:0x5678,type:UINT16_TYPE}];
const arrays=[{name:"records",address:0x2000,elemType:record,elemStride:6,count:128}];
const structs=[{name:"Record",size:6,fields:[{name:"field",offset:4,type:UINT16_TYPE}]}];
function callee(name:string,off:number,types:readonly V2Type[],regs:readonly string[]=[],returns:0|2=0):FragmentCall {
  return {name,target:{kind:"far",seg:0x1000,off},layout:callLayout(name,types.length,regs,"far-caller",types.map(t=>t===far?4:2)),
    returnBytes:returns,paramTypes:types,returnType:returns?UINT16_TYPE:VOID_TYPE};
}
const take=callee("take",0x100,[UINT16_TYPE]), two=callee("two",0x180,[UINT16_TYPE,UINT16_TYPE]),
  wide=callee("wide",0x200,[far]), oneReg=callee("oneReg",0x280,[near],["bx"]),
  twoReg=callee("twoReg",0x300,[near,near],["bx","ax"]), mixed=callee("mixed",0x380,[near,near,UINT16_TYPE,far],["bx","ax"]),
  retval=callee("retval",0x400,[],[],2), inner=callee("inner",0x480,[UINT16_TYPE],[],2), scalar=callee("scalar",0x500,[UINT16_TYPE],["bx"]);
const calls=[take,two,wide,oneReg,twoReg,mixed,retval,inner,scalar];
function contract(overrides:Partial<FragmentContract>={}):FragmentContract {
  return {name:"sprint8_calls",mode:"func-fragment",regBindings:[],frameBindings:[
    {name:"x",bpOffset:-2,width:2,mode:"inout",type:UINT16_TYPE},
    {name:"b",bpOffset:-3,width:1,mode:"inout",type:UINT8_TYPE},
  ],globals,arrays,structs,calls,scratchRegs:["ax","bx","cx","dx","si","di"],flagsContract:"dead",dfContract:"preserve",memoryContract:"ordinary",dsContract:"direct",defaultRegDir:"rm",
    returnContract:{framed:true,savedRegs:["si","di"],kind:"retf",stackBytes:0,returnBytes:2,localBytes:4},...overrides};
}
function rawBinding(name:string,reg:"ax"|"bx"|"cx"|"dx"|"si"|"di",type:V2Type):Partial<FragmentContract> {
  return {regBindings:[{name,reg,width:2,mode:"inout",type}],rawRegisterImports:[name],rawEntryInputs:lanesOfReg(reg),rawLiveOut:{fallthrough:[]},
    scratchRegs:(["ax","bx","cx","dx","si","di"] as const).filter(r=>r!==reg)};
}
const hx=(f:{bytes:Uint8Array})=>Buffer.from(f.bytes).toString("hex");
function callHex(c:FragmentCall):string {
  assert.equal(c.target.kind,"far");
  if(c.target.kind!=="far")throw new Error("expected immediate far target");
  return Buffer.from([0x9a,c.target.off&255,c.target.off>>>8,0,0x10]).toString("hex");
}
function stub(c:FragmentCall,fn:ExternStub["fn"]):ExternStub {
  assert.equal(c.target.kind,"far");
  if(c.target.kind!=="far")throw new Error("expected immediate far target");
  return {address:c.target.off,convention:c.layout.convention,stackBytes:c.layout.stackBytes,fn};
}
function sim(source:string,c:FragmentContract,opts:Omit<SimCallOptions,"bytes"|"convention">={},setup="",trailer="") {
  // Exact byte assertions use immediate FAR; execute equivalent same-CS calls.
  const f=compileV2Fragment(source,{...c,calls:c.calls?.map(call=>({...call,target:{kind:"label" as const,label:call.name},sameSegmentFar:true}))});
  let body=f.asm;
  for(const call of c.calls??[])if(call.target.kind==="far")body=body.replaceAll("call "+call.name,"call "+call.target.off);
  const bytes=assemble(["enter 4,0","push si","push di",setup,body,trailer,"pop di","pop si","leave","retf"].join("\n")).bytes;
  vectors++;
  return runX86_16({bytes,convention:"far-caller",...opts});
}
const compile=(source:string,c=contract())=>compileV2Fragment(source,c);
const stackWords=(s:Parameters<ExternStub["fn"]>[0],n:number)=>Array.from({length:n},(_,i)=>s.readStack16(i*2));

test("typed and explicit indexed word stack operands use direct PUSH memory on BX/SI/DI",()=>{
  for(const [reg,modrm] of [["bx",0x77],["si",0x74],["di",0x75]] as const){
    const c=contract(rawBinding("p",reg,near));
    for(const [index,disp] of [[3,6],[-2,-4],[144,288]] as const){
      const ins=disp>127?Buffer.from([0xff,modrm+0x40,disp&255,disp>>>8]):Buffer.from([0xff,modrm,disp&255]);
      for(const [src,cfg] of [[`take(p[${index}]);`,c], [`take(dos_ds_load16((uint16_t)(p${disp<0?"-":"+"}${Math.abs(disp)})));`,contract(rawBinding("p",reg,UINT16_TYPE))]] as const){
        const f=compile(src,cfg);
        assert.equal(hx(f),ins.toString("hex")+callHex(take)+"83c402",f.asm);
        for(const base of [0x1234,0xfffe]){
          let seen=0;
          sim(src,cfg,{dsWords:new Map([[(base+disp)&65535,0x5a31]]),externs:[stub(take,s=>{seen++;assert.equal(s.readStack16(0),0x5a31);})]},`mov ${reg},${base}`);
          assert.equal(seen,1);
        }
      }
    }
  }
});

test("multiple indexed memory arguments retain physical RTL order without AX staging",()=>{
  const c=contract(rawBinding("p","bx",near)),source="two(p[1],p[2]);";
  const f=compile(source,c);
  assert.equal(hx(f),"ff7704ff7702"+callHex(two)+"83c404",f.asm);
  sim(source,c,{regArgs:{bx:0x2400},dsWords:new Map([[0x2402,0x2468],[0x2404,0xabcd]]),externs:[stub(two,s=>assert.deepEqual(stackWords(s,2),[0x2468,0xabcd]))]});
});

test("assignment expression passes the just-stored AX value, evaluates once",()=>{
  const c=contract(),source="two(x=h+5,g);";
  const f=compile(source,c);
  assert.equal(hx(f),"ff363412a178560505008946fe50"+callHex(two)+"83c404",f.asm);
  for(const [before,h] of [[0,0],[0xbeef,7],[0xabcd,0xfffe],[0xffff,0x8000]]){
    const expected=(h+5)&65535;
    const run=sim(source,c,{dsWords:new Map([[0x5678,h],[0x1234,before]]),externs:[stub(two,s=>assert.deepEqual(stackWords(s,2),[expected,before]))]},`mov word [bp-2],${before}`,"mov dx,[bp-2]");
    assert.equal(run.dx,expected);
  }
  const unwriteable=contract({frameBindings:[{name:"x",bpOffset:-2,width:2,mode:"in",type:UINT16_TYPE}]});
  assert.throws(()=>compile(source,unwriteable));
  assert.throws(()=>compile("two(missing=h+5,g);",c));
});

test("assignment-expression nested call stages the returned value, not a stale frame word",()=>{
  const c=contract(),source="two(x=inner(h),g);";
  const f=compile(source,c);
  assert(hx(f).endsWith("8946fe50"+callHex(two)+"83c404"),f.asm);
  for(const h of [0,1,0x7fff,0xffff]){
    const events:string[]=[], expected=(h*3+7)&65535;
    const run=sim(source,c,{dsWords:new Map([[0x5678,h],[0x1234,0x5555]]),externs:[
      stub(inner,s=>{events.push("inner");assert.equal(s.readStack16(0),h);return expected;}),
      stub(two,s=>{events.push("two");assert.deepEqual(stackWords(s,2),[expected,0x5555]);}),
    ]},"mov word [bp-2],0x7777","mov dx,[bp-2]");
    assert.deepEqual(events,["inner","two"]);assert.equal(run.dx,expected);
  }
});

test("call-result register move direction retains established 8B/89 contract",()=>{
  const c=contract(rawBinding("result","bx",UINT16_TYPE));
  for(const [form,tail] of [["dir-r","8bd8"],["dir-rm","89c3"]] as const){
    const src=`/* @casm form=${form} */ result=retval();`;
    for(const defaultRegDir of ["r","rm"] as const){
      const cfg={...c,defaultRegDir};
      assert.equal(hx(compile(src,cfg)),callHex(retval)+tail);
      for(const value of [0,1,0x8000,0xffff]){
        const run=sim(src,cfg,{regArgs:{bx:0x5555},externs:[stub(retval,()=>value)]});assert.equal(run.regs.bx,value);
      }
    }
  }
});

test("computed DS constructor offsets are evaluated into AX before segment/offset pushes",()=>{
  const c=contract();
  for(const [expr,compute,prefix] of [["(uint16_t)(x+6)",(x:number)=>x+6,"8b46fe050600"],["(uint16_t)(x*6+0x1234)",(x:number)=>x*6+0x1234,"8b46fe6bc006053412"]] as const){
    const src=`wide(dos_make_far_ptr(dos_get_ds(),${expr}));`;
    const f=compile(src,c);
    assert.equal(hx(f),prefix+"1e50"+callHex(wide)+"83c404",f.asm);
    assert.match(f.asm,/\b(?:add|imul|shl|lea)\b/);
    for(const x of [0,1,0x7fff,0xffff,0xfffa])sim(src,c,{externs:[stub(wide,s=>assert.deepEqual(stackWords(s,2),[compute(x)&65535,0x2000]))]},`mov word [bp-2],${x}`);
  }
  assert.throws(()=>compile("wide(dos_make_far_ptr(dos_get_ds()));",c));
  const nested="wide(dos_make_far_ptr(dos_get_ds(),inner(g)));";
  assert(hx(compile(nested,c)).endsWith("1e50"+callHex(wide)+"83c404"));
  for(const input of [0,1,0x7fff,0xffff])sim(nested,c,{dsWords:new Map([[0x1234,input]]),externs:[
    stub(inner,s=>{assert.equal(s.readStack16(0),input);return (input*2)&65535;}),
    stub(wide,s=>assert.deepEqual(stackWords(s,2),[(input*2)&65535,0x2000])),
  ]});
  // DS/SS are preserved by the ABI, but ES may change across an inner call.
  assert.throws(()=>compile("wide(dos_make_far_ptr(dos_get_es(),inner(g)));",c));
});

test("far cast of DS indexed field address preserves exact offset and segment",()=>{
  const c=contract(rawBinding("p","bx",near)),src="wide((void __far *)&records[x].field);";
  const f=compile(src,c);
  assert.equal(hx(f),"6b76fe068d8404201e50"+callHex(wide)+"83c404",f.asm);
  for(const x of [0,1,63,127])sim(src,c,{externs:[stub(wide,s=>assert.deepEqual(stackWords(s,2),[0x2004+6*x,0x2000]))]},`mov word [bp-2],${x}`);
});

test("computed near-pointer arithmetic widens with scaling, wraparound and DS provenance",()=>{
  const c=contract(rawBinding("p","bx",near));
  for(const [expr,prefix,compute] of [
    ["p+x","8b76fed1e68d00",(p:number,x:number)=>p+x*2],
    ["p-x","8b46fef7d889c6d1e68d00",(p:number,x:number)=>p-x*2],
    ["p+3","8d4706",(p:number,_x:number)=>p+6],
  ] as const){
    const src=`wide((void __far *)(${expr}));`;
    assert.equal(hx(compile(src,c)),prefix+"1e50"+callHex(wide)+"83c404");
    for(const [p,x] of [[0,0],[0x4567,3],[0xfffe,2],[0,0xffff]])sim(src,c,{regArgs:{bx:p},externs:[stub(wide,s=>{
      assert.deepEqual(stackWords(s,2),[compute(p,x)&65535,0x2000]);
    })]},`mov word [bp-2],${x}`);
  }
});

test("form=lea handles single and multiple typed DS register address arguments",()=>{
  const c=contract();
  for(const [src,callee,expected] of [
    ["/* @casm form=lea */ oneReg(&g);",oneReg,"8d1e3412"],
    ["oneReg(/* @casm form=lea */ &g);",oneReg,"8d1e3412"],
    ["/* @casm form=lea */ twoReg(&g,&h);",twoReg,"8d1e34128d067856"],
    ["twoReg(/* @casm form=lea */ &g,/* @casm form=lea */ &h);",twoReg,"8d1e34128d067856"],
  ] as const){
    assert.equal(hx(compile(src,c)),expected+callHex(callee));
    sim(src,c,{externs:[stub(callee,s=>{assert.equal(s.regs.bx,0x1234);if(callee===twoReg)assert.equal(s.regs.ax,0x5678);})]});
  }
  assert.throws(()=>compile("/* @casm form=lea */ scalar(5);",c));
  assert.throws(()=>compile("/* @casm form=lea */ twoReg(&g);",c));
});

test("mixed far call prepares outgoing stack arguments before direct address-register loads",()=>{
  const c=contract(),src="/* @casm form=lea */ mixed(&g,&h,5,(void __far *)&h);";
  const f=compile(src,c);
  assert.equal(hx(f),"8d0678561e506a058d1e34128d067856"+callHex(mixed)+"83c406",f.asm);
  sim(src,c,{externs:[stub(mixed,s=>{
    assert.equal(s.regs.bx,0x1234);assert.equal(s.regs.ax,0x5678);assert.deepEqual(stackWords(s,3),[5,0x5678,0x2000]);
  })]});
  const removed=f.mir.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="push"&&i.operands[0]?.kind==="sreg"))}));
  assert.throws(()=>verifyFragmentMir(removed,c));
});

function ext(call:FragmentCall):V2ExternFuncDecl {
  assert.equal(call.target.kind,"far");
  if(call.target.kind!=="far")throw new Error("expected direct target");
  return {name:call.name,asmTarget:"0x"+call.target.off.toString(16),params:call.paramTypes!.map((type,i)=>({name:"arg"+i,type})),
    regArgs:call.layout.registers as readonly ("ax"|"bx"|"cx"|"dx")[],returnType:INT16_TYPE,convention:"far-caller",sameSegmentFar:true};
}
const whole=(source:string,externs:FragmentCall[])=>compileV2(source,{defaultRegDir:"r",globals,arrays,structs,externs:externs.map(ext)});
function wholeSim(f:{bytes:Uint8Array},opts:Omit<SimCallOptions,"bytes"|"convention">) {
  vectors++;return runX86_16({bytes:f.bytes,convention:"near-caller",...opts});
}

test("whole-body computed constructor and indexed far-cast retain DS stack provenance",()=>{
  for(const [source,offset] of [
    ["int f(uint16_t x){return wide(dos_make_far_ptr(dos_get_ds(),(uint16_t)(x+6)));}",(x:number)=>x+6],
    ["int f(uint16_t x){return wide(dos_make_far_ptr(dos_get_ds(),(uint16_t)(x*6+0x2004)));}",(x:number)=>x*6+0x2004],
    ["int f(uint16_t x){return wide((void __far *)&records[x].field);}",(x:number)=>x*6+0x2004],
    ["int f(uint16_t x){return wide(dos_make_far_ptr(dos_get_ds(),x?x+6:0));}",(x:number)=>x?x+6:0],
  ] as const){
    const f=whole(source,[wide]);
    assert(hx(f).includes("1e500ee8"),f.asm);
    for(const x of [0,1,63,127]){
      const result=wholeSim(f,{stackArgs:[x],externs:[stub(wide,s=>{assert.deepEqual(stackWords(s,2),[offset(x)&65535,0x2000]);return 37;})]});
      assert.equal(result.ax,37);
    }
  }
  assert.throws(()=>whole("int f(void){return wide(dos_make_far_ptr(dos_get_ds()));}",[wide]));
});

test("whole-body call-level LEA supports multiple register addresses and mixed outgoing stack words",()=>{
  const one=whole("int f(void){return /* @casm form=lea */ oneReg(&g);}",[oneReg]);
  assert(hx(one).includes("8d1e34120ee8"),one.asm);
  assert.equal(wholeSim(one,{externs:[stub(oneReg,s=>{assert.equal(s.regs.bx,0x1234);return 51;})]}).ax,51);
  const two=whole("int f(void){return /* @casm form=lea */ twoReg(&g,&h);}",[twoReg]);
  assert(hx(two).includes("8d1e34128d0678560ee8"),two.asm);
  assert.equal(wholeSim(two,{externs:[stub(twoReg,s=>{assert.equal(s.regs.bx,0x1234);assert.equal(s.regs.ax,0x5678);return 51;})]}).ax,51);
  const source="int f(uint16_t x){return /* @casm form=lea */ mixed(&g,&h,x,(void __far *)&h);}";
  const f=whole(source,[mixed]);
  assert(hx(f).includes("8d1e34128d0678560ee8"),f.asm);
  assert(f.asm.indexOf("push ds")<f.asm.indexOf("lea bx"),f.asm);
  for(const x of [0,1,0x7fff,0xffff])assert.equal(wholeSim(f,{stackArgs:[x],externs:[stub(mixed,s=>{
    assert.equal(s.regs.bx,0x1234);assert.equal(s.regs.ax,0x5678);assert.deepEqual(stackWords(s,3),[x,0x5678,0x2000]);return 52;
  })]}).ax,52);
  assert.throws(()=>whole("int f(void){return /* @casm form=lea */ scalar(5);}",[scalar]));
});

console.log(`Sprint 8 calls and far offsets: ${passed} passed, ${failed} failed, ${vectors} simulator vectors`);
if(failed)process.exitCode=1;
