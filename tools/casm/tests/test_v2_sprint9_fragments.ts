import assert from "node:assert/strict";
import { compileV2Fragment, type FragmentCall, type FragmentContract } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { callLayout } from "../lib/call-layout.ts";
import { assemble } from "../lib/assemble.ts";
import { UINT8_TYPE, UINT16_TYPE, VOID_TYPE, makePtrType, type V2Type } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";
let passed=0, failed=0;
function test(name:string, fn:()=>void) { try {fn();passed++;console.log("  PASS "+name);} catch(e){failed++;console.error("  FAIL "+name,e);} }
const far=makePtrType(VOID_TYPE,false,"far"), word=UINT16_TYPE;
function call(name:string,off:number,paramTypes:readonly V2Type[],registers:readonly string[],cleanup:"caller"|"callee",returns:0|2):FragmentCall {
  return {name,target:{kind:"far",seg:0x1000,off},layout:callLayout(name,paramTypes.length,registers,`far-${cleanup}`,paramTypes.map(t=>t===far?4:2)),paramTypes,returnType:returns?word:VOID_TYPE,returnBytes:returns};
}
const base:FragmentContract={name:"sprint9_fragment",mode:"func-fragment",regBindings:[],frameBindings:[
  {name:"x",bpOffset:-2,width:2,mode:"inout",type:word}, {name:"b",bpOffset:-3,width:1,mode:"inout",type:UINT8_TYPE},
  {name:"offset",bpOffset:6,width:2,mode:"in",type:word},{name:"count",bpOffset:8,width:2,mode:"in",type:word}
],globals:[{name:"g",address:0x2000,type:word}],calls:[call("mixed",0x200,[word,word,word,UINT8_TYPE,far],["ax","dx","bx"],"callee",2),call("close",0x300,[word],[],"caller",2),call("accept",0x400,[far],[],"callee",0)],
  scratchRegs:["ax","bx","cx","dx","si","di"],flagsContract:"dead",memoryContract:"ordinary",dfContract:"preserve",dsContract:"direct",defaultRegDir:"r",allowReturn:true,
  returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2,localBytes:4}};
const compile=(src:string,over:Partial<FragmentContract>={})=>compileV2Fragment(src,{...base,...over});
const hx=(r:ReturnType<typeof compile>)=>Buffer.from(r.bytes).toString("hex");
const ops=(r:ReturnType<typeof compile>)=>r.mir.flatMap(b=>b.insts);
test("mixed far-callee pointer, byte lane and register zero pair",()=>{
  const r=compile("return /* @casm form=sub-zero */ mixed(0,0,x,b,(void __far *)&x);");
  assert.match(r.asm,/lea ax, \[bp-2\]/); assert.match(r.asm,/push ss\s+push ax\s+mov cl, \[bp-3\]\s+push cx/);
  assert(hx(r).includes("2bc0999a00020010"),r.asm); assert(!r.asm.includes("add sp"));
  const explicit=compile("return mixed(1,2,x,/* @casm loc=cl */ b,(void __far *)&x);");
  assert.match(explicit.asm,/mov cl, \[bp-3\]\s+push cx/);
  assert.throws(()=>compile("return /* @casm form=sub-zero */ mixed(0,1,x,b,(void __far *)&x);"));
  assert.throws(()=>verifyFragmentMir(r.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cwd")})),base));
});
test("callee-cleaned SS far pointer with owned preservation",()=>{
  const c:FragmentContract={...base,regBindings:[{name:"live",width:2,reg:"ax",mode:"inout",type:word}],scratchRegs:["bx","cx","dx"]};
  const r=compileV2Fragment("accept((void __far *)&x); return live;",c);
  assert.match(r.asm,/push ax\s+lea .*\[bp-2\]\s+push ss\s+push .*\s+call.*\s+pop ax/); assert(!r.asm.includes("add sp"));
  assert.throws(()=>verifyFragmentMir(r.mir.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="push"&&i.operands[0]?.kind==="sreg"))})),c));
});
test("SS far-pointer staging under full caller-register pressure reuses a call save",()=>{
  const regs=["ax","bx","cx","dx"] as const;
  const c:FragmentContract={...base,regBindings:regs.map(reg=>({name:`live_${reg}`,reg,width:2,mode:"inout",type:word})),scratchRegs:[],
    calls:[...base.calls!,call("accept_word",0x500,[word,far],[],"callee",0),
      call("accept_all",0x600,[word,word,word,word,far],[],"callee",0)]};
  for(const withWord of [false,true]) {
    // AX is still needed by the pending left-hand argument in the second
    // case, so BP-relative LEA must borrow already-saved BX instead.
    const source=withWord?"accept_word(live_ax,(void __far *)&x); return live_ax;":"accept((void __far *)&x); return live_ax;";
    const r=compileV2Fragment(source,c);
    assert.match(r.asm,withWord?/lea bx, \[bp-2\]\s+push ss\s+push bx\s+push ax/:/lea ax, \[bp-2\]\s+push ss\s+push ax/);
    assert.equal(hx(r),withWord?"505351528d5efe1653509a000500105a595b58c9cb":"505351528d46fe16509a000400105a595b58c9cb",r.asm);
    const bytes=assemble(`enter 4,0\nmov word [bp-2],0xcafe\n${r.asm}`).bytes;
    for(const ax of [0,1,0x8000,0xffff]) {
      const entry={ax,bx:0x1234,cx:0xabcd,dx:0x4567};
      const run=runX86_16({bytes,convention:"far-caller",regArgs:entry,externs:[{address:withWord?0x500:0x400,
        convention:"far-callee",stackBytes:withWord?6:4,fn:s=>{
          const offset=withWord?2:0;
          if(withWord)assert.equal(s.readStack16(0),ax);
          const p=s.readStack16(offset);
          assert.equal(p,(s.regs.bp-2)&0xffff); assert.equal(s.readStack16(offset+2),0x3000);
          assert.equal(s.readStack16(p-s.regs.sp),0xcafe);
        }}]});
      for(const reg of regs)assert.equal(run.regs[reg],entry[reg]);
    }
  }
  assert.throws(()=>compileV2Fragment("accept_all(live_ax,live_bx,live_cx,live_dx,(void __far *)&x); return live_ax;",c),
    /SS far-pointer argument requires an unspilled address register/);
});
test("deferred cleanup terminal LEAVE and rejected frame access",()=>{
  const r=compile("/* @casm form=reset-sp */ close(x); return 7;");
  assert.equal(hx(r),"ff76fe9a00030010b80700c9cb",r.asm); assert.equal(ops(r).find(i=>i.op==="call")?.callDeferredCleanup,true);
  assert.throws(()=>compile("/* @casm form=reset-sp */ close(x); return x;"));
  assert.throws(()=>compile("/* @casm form=reset-sp */ close(x); x=5; return 7;"));
  assert.throws(()=>verifyFragmentMir(r.mir.map(b=>({...b,insts:b.insts.map(i=>i.op==="call"?{...i,callDeferredCleanup:undefined}:i)})),base));
  assert.equal(hx(compile("return /* @casm form=reset-sp */ close(x);")),"ff76fe9a00030010c9cb");
});
test("typed carry/rotate and exchange, including malformed MIR",()=>{
  for(const name of ["adc","sbb","rcl","rcr"] as const) {
    const src=`return casm_${name}16(x,${name==="adc"||name==="sbb"?"count,":""}offset);`;
    const r=compile(src),i=ops(r).findIndex(i=>i.typedIntrinsic===`${name}16`);
    assert(i>0,r.asm); assert.equal(ops(r)[i-1].op,"shr"); assert.equal(ops(r)[i].op,name);
    assert.throws(()=>verifyFragmentMir(r.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="shr")})),base));
    assert.throws(()=>compile(src,{flagsContract:"preserve"}));
  }
  assert(ops(compile("return casm_xchg16(&g,x);")).some(i=>i.typedIntrinsic==="xchg16"));
  assert.throws(()=>compile("return casm_xchg16(&b,x);")); assert.throws(()=>compile("return casm_xchg16(&x,count);"));
  assert.throws(()=>compile("return casm_adc16(x,count);"));
});
test("typed interrupt vector and clobbers",()=>{
  for(const vector of [0x10,0x16,0x1a,0x21,0x33]) {
    const r=compile(`return dos_int86_ax(${vector},x,offset,count,0);`);
    assert(ops(r).some(i=>i.op==="int"&&i.dosService===`int${vector.toString(16)}`));
    assert(hx(r).includes("cd"+vector.toString(16)),r.asm);
  }
  assert.throws(()=>compile("return dos_int86_ax(0x80,x,offset,count,0);"));
  assert.throws(()=>compile("return dos_int86_ax(x,x,offset,count,0);"));
  assert.throws(()=>compile("return dos_int86_ax(0x21,x,offset,count,0);",{scratchRegs:["ax","bx","cx"]}));
});
test("typed direction and string results",()=>{
  const c:Partial<FragmentContract>={dfContract:"establish-clear",returnContract:{...base.returnContract!,savedRegs:["si","di"],returnBytes:4}};
  for(const [expr,tag,hex] of [["casm_repne_scasb(offset,count,b)","repne-scasb","f2ae"],["casm_lodsb(offset)","lodsb","ac"]] as const) {
    const src=`dos_set_direction_flag(); uint32_t result=${expr}; dos_clear_direction_flag(); return result;`;
    const r=compile(src,c);
    assert(hx(r).includes("fd")&&hx(r).includes(hex)&&hx(r).includes("fc"),r.asm);
    assert(ops(r).some(i=>i.typedIntrinsic===tag)); assert.throws(()=>compile(src.replace("dos_clear_direction_flag();",""),c));
  }
  for(const [name,hex] of [["casm_stosb","aa"],["casm_stosw","ab"]] as const) {
    const src=`dos_clear_direction_flag(); return ${name}(offset,b);`;
    const r=compile(src,{dfContract:"establish-clear"}); assert(hx(r).includes(hex),r.asm);
    assert.throws(()=>compile(src.replace("dos_clear_direction_flag();",""),{dfContract:"establish-clear"}));
  }
});
console.log(`Sprint 9 fragments: ${passed} passed, ${failed} failed`); if(failed)process.exitCode=1;
