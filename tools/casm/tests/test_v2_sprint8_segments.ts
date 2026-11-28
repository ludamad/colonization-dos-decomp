// Sprint 8: independent byte-level oracles for mixed string instructions,
// segmented byte RMW, and explicit ES effects in whole C89 bodies.
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { callLayout } from "../lib/call-layout.ts";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { compileV2Fragment, type FragmentContract } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { buildFuncFragmentContract, compileCasmV2FuncFragment } from "../lib/v2/func_fragment_bridge.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import { verifyMir } from "../lib/v2/verify.ts";
import { UINT8_TYPE, UINT16_TYPE, VOID_TYPE, makePtrType, makeStructType, type MirInst } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed=0, failed=0, vectors=0;
function test(name:string, run:()=>void):void {
  try { run(); passed++; console.log(`  PASS ${name}`); }
  catch(e) { failed++; console.error(`  FAIL ${name}`,e); }
}
const hex=(bytes:Uint8Array)=>Buffer.from(bytes).toString("hex");
const word=(name:string,reg:"ax"|"bx"|"cx"|"dx"|"si"|"di",mode:"in"|"out"|"inout"="inout")=>
  ({name,reg,width:2 as const,type:UINT16_TYPE,mode});
const u16=(x:number)=>x&65535;
function contract(overrides:Partial<FragmentContract>={}):FragmentContract {
  return {name:"sprint8_segment",mode:"func-fragment",regBindings:[],scratchRegs:[],
    flagsContract:"dead",dfContract:"clear",memoryContract:"ordinary",dsContract:"direct",defaultRegDir:"r",
    returnContract:{framed:true,savedRegs:["si","di"],kind:"retf",stackBytes:0,returnBytes:0,localBytes:0},...overrides};
}
const sourceImage=(entries:ReadonlyMap<number,number>):Uint8Array=>{
  const b=new Uint8Array(65536);for(const [k,v] of entries)b[u16(k)]=v;return b;
};
function repContract(copy:boolean,df:FragmentContract["dfContract"]="clear",width:1|2=2):FragmentContract {
  return contract({dfContract:df,regBindings:[word("dst","di"),word("count","cx"),
    copy?word("src","si"):width===2?word("fill","ax","in"):{name:"fill",reg:"al",width:1,type:UINT8_TYPE,mode:"in"},
    ...(copy?[word("acc","ax","in")]:[word("src","si","in")]),word("keep","bx","in")]});
}

test("mixed-function REP string intrinsics preserve physical registers and copy/fill exactly",()=>{
  for(const copy of [false,true])for(const width of [1,2] as const)for(const established of [false,true]) {
    const suffix=width===1?"bytes":"words",op=copy?(width===1?"a4":"a5"):(width===1?"aa":"ab");
    const body=`casm_mem${copy?"cpy":"set"}_${suffix}(dst,${copy?"src":"fill"},count);`;
    const source=(established?"dos_clear_direction_flag(); ":"")+body;
    const c=repContract(copy,established?"establish-clear":"clear",width);
    const f=compileV2Fragment(source,c);
    assert.equal(hex(f.bytes),(established?"fc":"")+"f3"+op,f.asm);
    verifyFragmentMir(f.mir,c);
    for(const n of [0,1,3,9])for(const dst of [0x0100,0xfffe,0xffff])for(const src of [0x0200,0xfffd]) {
      // The harness, not the fragment, establishes initial ES and saves the
      // callee-preserved physical registers before observing updated cursors.
      const asm=["push si","push di","push ax","mov ax,0x5000","mov es,ax","pop ax",
        `mov di,${dst}`,`mov si,${src}`,established?"std":"cld",f.asm,
        "mov dx,di","mov bx,si","pop di","pop si","retf"].join("\n");
      const ds=new Map<number,number>(),es=new Map<number,number>();
      for(let j=-2;j<=width*9+2;j++) {ds.set(u16(src+j),u16(0x31+j*13)&255);es.set(u16(dst+j),u16(0x99-j*9)&255);}
      const oracle=sourceImage(es),expectedDs=sourceImage(ds);
      for(let k=0;k<width*n;k++)oracle[u16(dst+k)]=copy?expectedDs[u16(src+k)]:(k%width===0?0x56:0x78);
      const r=runX86_16({bytes:assemble(asm).bytes,convention:"far-caller",regArgs:{ax:0x7856,bx:0xa55a,cx:n},dsInit:ds,farSegs:new Map([[0x5000,es]])});
      assert.deepEqual(r.farSegs.get(0x5000),oracle,"REP touched memory outside the forward range");
      assert.deepEqual(r.ds,expectedDs,"REP modified DS source");
      assert.equal(r.ax,0x7856);assert.equal(r.dx,u16(dst+width*n));assert.equal(r.regs.bx,copy?u16(src+width*n):src);
      assert.equal(r.regs.cx,0);assert.equal(r.flags.df,false);vectors++;
    }
    const rep=f.mir.flatMap(b=>b.insts).find(i=>i.encoding?.rep);
    assert(rep&&rep.operands.length===0);
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,dfContract:"preserve"}));
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,memoryContract:"unspecified"}));
    if(established)assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cld")})),c));
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,regBindings:c.regBindings.map(b=>b.name==="dst"?{...b,mode:"in"}:b)}));
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,regBindings:c.regBindings.map(b=>b.name==="count"?{...b,mode:"out"}:b)}));
    if(copy) {
      assert.throws(()=>verifyFragmentMir(f.mir,{...c,regBindings:c.regBindings.map(b=>b.name==="src"?{...b,mode:"in"}:b)}));
      assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.map(i=>i===rep?{...i,encoding:{...i.encoding,rep:"repne" as const}}:i)})),c));
    }
  }
});

test("whole explicit ES survives temporary typed LES and a different selector on each branch",()=>{
  const opts={defaultRegDir:"r" as const};
  const whole=compileV2("uint16_t f(uint16_t sel,uint16_t off,uint16_t far *p){dos_set_es(sel); uint16_t x=*p; dos_es_store16(off,x); return dos_get_es();}",opts);
  assert.equal(hex(whole.bytes),"558bec8e460406c45e08268b07078b5e062689078cc05dc3",whole.asm);
  const ambient=compileV2("uint16_t f(uint16_t off,uint16_t far *p){uint16_t x=*p;return x+dos_es_load16(off);}",opts);
  assert.equal(hex(ambient.bytes),"558bec06c45e06268b07078b5e04268b1703c25dc3",ambient.asm);
  const joined=compileV2("uint16_t f(uint16_t a,uint16_t b,uint16_t off,uint16_t flag){if(flag)dos_set_es(a);else dos_set_es(b);return dos_es_load16(off);}",opts);
  for(const selector of [0x5000,0x6000])for(const dest of [0x9fed,0xffff])for(const value of [0,0x1280,0xffff]) {
    const other=selector===0x5000?0x6000:0x5000;
    const data=new Map([[u16(dest-1),0xd1],[dest,0x22],[u16(dest+1),0x33],[u16(dest+2),0xe4]]),
      src=new Map([[0x4356,value&255],[0x4357,value>>>8]]);
    const farSegs=new Map([[selector,data],[other,src]]);
    const out=runX86_16({bytes:whole.bytes,convention:"near-caller",stackArgs:[selector,dest,0x4356,other],dsInit:data,farSegs});
    const oracle=sourceImage(data);oracle[dest]=value&255;oracle[u16(dest+1)]=value>>>8;
    assert.equal(out.ax,selector);assert.deepEqual(out.farSegs.get(selector),oracle);assert.deepEqual(out.farSegs.get(other),sourceImage(src));
    assert.deepEqual(out.ds,sourceImage(data));vectors++;
    const a=runX86_16({bytes:ambient.bytes,convention:"near-caller",stackArgs:[dest,0x4356,other],dsInit:data,farSegs});
    assert.equal(a.ax,u16(value+0x3322));assert.deepEqual(a.ds,sourceImage(data));vectors++;
    for(const flag of [0,1]) {
      const r=runX86_16({bytes:joined.bytes,convention:"near-caller",stackArgs:[selector,other,0x4356,flag],farSegs});
      assert.equal(r.ax,flag?0:value);vectors++;
    }
  }
  // The saved ambient ES does not prove reuse of the unrelated typed pointer.
  assert.throws(()=>compileV2("uint16_t f(uint16_t sel,uint16_t far *p){dos_set_es(sel); uint16_t x=*p; return x+/* @casm seg=reuse */ p[1]+dos_get_es();}",opts));
});

test("mixed CASM bridge grants DF establishment from an explicit C operation",()=>{
  const ctx=new CompileCtx(0x9f00);
  ctx.func=new FuncContext("fixture",[],[],0,"",true,["si","di"],[],[],[],"int16",
    callLayout("fixture",0,[],"far-caller"),undefined,["uint16_t dst=di","uint16_t src=si","uint16_t count=cx"]);
  const source="dos_clear_direction_flag(); casm_memcpy_words(dst,src,count);";
  const c=buildFuncFragmentContract(ctx,"fixture.casm",1,source);
  assert.equal(c.dfContract,"establish-clear");
  const lines=compileCasmV2FuncFragment(source,ctx,"fixture.casm",1);
  const code=assemble(lines.join("\n")).bytes;
  assert.equal(hex(code),"fcf3a5");
  // A raw boundary without an explicit clear must not silently assert DF=0.
  assert.throws(()=>compileCasmV2FuncFragment("casm_memcpy_words(dst,src,count);",ctx,"fixture.casm",1));
  const run=runX86_16({bytes:assemble(["push bp","mov bp,sp","push si","push di","mov si,0x1230","mov di,0x1240","std",...lines,
    "mov ax,si","mov dx,di","pop di","pop si","pop bp","retf"].join("\n")).bytes,convention:"far-caller",
    regArgs:{cx:2},dsWords:new Map([[0x1230,0x4321],[0x1232,0x8765],[0x1240,0xabcd],[0x1244,0x55aa]])});
  assert.equal(run.ax,0x1234);assert.equal(run.dx,0x1244);assert.equal(run.regs.cx,0);
  assert.deepEqual([...run.ds.slice(0x1240,0x1246)],[0x21,0x43,0x65,0x87,0xaa,0x55]);assert.equal(run.flags.df,false);vectors++;
});

test("byte register-mask ES RMW uses AL directly after LES and preserves AH and unrelated memory",()=>{
  const c=contract({dfContract:"preserve",regBindings:[{name:"mask",reg:"al",width:1,type:UINT8_TYPE,mode:"inout"},
    {name:"keepHigh",reg:"ah",width:1,type:UINT8_TYPE,mode:"in"},word("off","bx"),word("unrelated","cx","in")],
    frameBindings:[{name:"b",bpOffset:6,width:1,type:UINT8_TYPE,mode:"in"},{name:"p",bpOffset:-4,width:4,type:makePtrType(UINT8_TYPE,false,"far"),mode:"in"}],
    returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:0,localBytes:4},scratchRegs:["dx"]});
  for(const negated of [false,true]) {
    const source= `mask=b; off=dos_load_es_offset(p); ${negated?"mask=~mask;":""} dos_es_store8(off,(uint8_t)(dos_es_load8(off)${negated?"&":"|"}mask));`;
    const f=compileV2Fragment(source,c),expected="8a4606c45efc"+(negated?"f6d0262007":"260807");
    assert.equal(hex(f.bytes),expected,f.asm);
    for(const mask of [0,1,0x80,0x5a,0xff])for(const before of [0,1,0x80,0xa5,0xff])for(const offset of [0x1234,0xffff]) {
      const es=new Map([[u16(offset-1),0xa1],[offset,before],[u16(offset+1),0xb2]]);
      const oracle=sourceImage(es);oracle[offset]=negated?before&~mask:before|mask;
      const ds=new Map([[u16(offset-1),0x51],[offset,0x63],[u16(offset+1),0x71]]);
      const bytes=assemble(["enter 4,0",`mov word [bp-4],${offset}`,"mov word [bp-2],0x5000",f.asm,"leave","retf"].join("\n")).bytes;
      const run=runX86_16({bytes,convention:"far-caller",stackArgs:[mask],regArgs:{ax:0xa500,cx:0x5432},dsInit:ds,farSegs:new Map([[0x5000,es]])});
      assert.deepEqual(run.ds,sourceImage(ds));assert.deepEqual(run.farSegs.get(0x5000),oracle);
      assert.equal(run.ax,0xa500|(negated?mask^255:mask));assert.equal(run.regs.bx,offset);assert.equal(run.regs.cx,0x5432);vectors++;
    }
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,memoryContract:"unspecified"}));
    assert.throws(()=>compileV2Fragment(source,{...c,flagsContract:"preserve"}));
  }
  const changed=compileV2Fragment("mask=b; off=dos_load_es_offset(p); dos_es_store8((uint16_t)(off+1),(uint8_t)(dos_es_load8(off)|mask));",c);
  assert(!changed.mir.flatMap(b=>b.insts).some(i=>i.op==="or"&&i.operands[0]?.kind==="mem"),"changed address must not fold to RMW");
});

test("typed far byte fields reuse ES and use the original low-byte lane",()=>{
  const c=contract({dfContract:"preserve",regBindings:[word("a","ax","in"),word("off","bx")],scratchRegs:["cx","dx"],
    frameBindings:[{name:"p",bpOffset:-4,width:4,type:makePtrType(makeStructType("MaskRecord"),false,"far"),mode:"in"}],
    structs:[{name:"MaskRecord",size:4,fields:[{name:"mask",offset:0,type:UINT8_TYPE}]}],
    returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:0,localBytes:4}});
  const prefix="off=dos_load_es_offset(p); ",or="/* @casm seg=reuse */ p->mask |= (uint8_t)a;";
  const f=compileV2Fragment(prefix+or,c);
  assert.equal(hex(f.bytes),"c45efc260807",f.asm);
  assert.throws(()=>compileV2Fragment(or,c),/reuse is not proven/);
  assert.throws(()=>compileV2Fragment(prefix+"dos_set_es(0x6000); "+or,c),/reuse is not proven/);
  // A complemented source expression is not an assignment: keep AX intact.
  const and=compileV2Fragment(prefix+"/* @casm seg=reuse */ p->mask &= (uint8_t)~a;",c);
  for(const a of [0x1234,0x80ff,0x7f00,0xff98])for(const before of [0,0xa5,0xff]) {
    const ds=new Map([[0x200,0x7a],[0x201,0x6b]]),es=new Map([[0x1ff,0x55],[0x200,before],[0x201,0xaa]]);
    for(const [fragment,result] of [[f,before|a&255],[and,before&~a&255]] as const){
      const bytes=assemble(["enter 4,0","mov word [bp-4],0x200","mov word [bp-2],0x5000",fragment.asm,"leave","retf"].join("\n")).bytes;
      const r=runX86_16({bytes,convention:"far-caller",regArgs:{ax:a},dsInit:ds,farSegs:new Map([[0x5000,es]])});
      const oracle=sourceImage(es);oracle[0x200]=result;
      assert.equal(r.ax,a);assert.equal(r.regs.bx,0x200);assert.deepEqual(r.ds,sourceImage(ds));assert.deepEqual(r.farSegs.get(0x5000),oracle);vectors++;
    }
  }
});

test("whole-body explicit ES loads/stores target the selected segment, not DS",()=>{
  for(const width of [1,2] as const) {
    const t=width===1?"uint8_t":"uint16_t",bits=width*8;
    const src=`/* @casm frame=none save=none */ ${t} f(/* @casm loc=dx */ uint16_t selector, /* @casm loc=bx */ uint16_t offset, /* @casm loc=${width===1?"al":"ax"} */ ${t} value){dos_set_es(selector); dos_es_store${bits}(offset,value); return dos_es_load${bits}(offset);}`;
    const f=compileV2(src,{regArgs:["dx","bx","ax"],defaultRegDir:"r"});
    assert.equal(hex(f.bytes),width===1?"8ec2268807268a07c3":"8ec2268907268b07c3",f.asm);
    verifyMir(f.mir);
    for(const selector of [0x5000,0x6000])for(const offset of [0x1234,0xffff])for(const value of [0,0x1234,0xa580,0xffff]) {
      const data=new Map([[u16(offset-1),0x11],[offset,0x22],[u16(offset+1),0x33],[u16(offset+2),0x44]]);
      const oracle=sourceImage(data);oracle[offset]=value&255;if(width===2)oracle[u16(offset+1)]=value>>>8;
      const run=runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{ax:value,bx:offset,dx:selector},dsInit:data,
        farSegs:new Map([[0x5000,data],[0x6000,data]])});
      assert.equal(width===1?run.al:run.ax,width===1?value&255:value);
      assert.deepEqual(run.ds,sourceImage(data));assert.deepEqual(run.farSegs.get(selector),oracle);
      assert.deepEqual(run.farSegs.get(selector===0x5000?0x6000:0x5000),sourceImage(data));vectors++;
    }
  }
});

test("whole explicit ES supports moffs and computed offset arithmetic",()=>{
  const opts={defaultRegDir:"r" as const};
  const byte=compileV2("uint8_t f(uint16_t selector,uint8_t value){dos_set_es(selector);dos_es_store8(0x4567,value);return dos_es_load8(0x4567);}",opts);
  assert.equal(hex(byte.bytes),"558bec8e46048a460626a2674526a067455dc3",byte.asm);
  const word=compileV2("uint16_t f(uint16_t value){dos_set_es(0x5000);dos_es_store16(0x4567,value);return dos_es_load16(0x4567);}",opts);
  assert.equal(hex(word.bytes),"558becb800508ec08b460426a3674526a167455dc3",word.asm);
  for(const value of [0,0x38,0xa580,0xffff])for(const width of [1,2]) {
    const data=new Map([[0x4566,0x5a],[0x4567,0x12],[0x4568,0x34],[0x4569,0x6b]]),expected=sourceImage(data);
    expected[0x4567]=value&255;if(width===2)expected[0x4568]=value>>>8;
    const run=runX86_16({bytes:width===1?byte.bytes:word.bytes,convention:"near-caller",stackArgs:width===1?[0x5000,value]:[value],
      dsInit:data,farSegs:new Map([[0x5000,data]])});
    assert.equal(width===1?run.al:run.ax,width===1?value&255:value);assert.deepEqual(run.ds,sourceImage(data));
    assert.deepEqual(run.farSegs.get(0x5000),expected);vectors++;
  }
  const load=compileV2("uint16_t f(uint16_t seg,uint16_t base,uint16_t index){dos_set_es(seg);return dos_es_load16((uint16_t)(base+index*2+4));}",opts);
  assert.match(load.asm,/\[es:[^\]]+\]/);
  for(const base of [0x0100,0x7ffd,0xfffc,0xffff])for(const index of [0,1,0x7fff,0xffff]) {
    const address=u16(base+index*2+4),data=new Map([[address,0xef],[u16(address+1),0xbe]]);
    const run=runX86_16({bytes:load.bytes,convention:"near-caller",stackArgs:[0x5000,base,index],farSegs:new Map([[0x5000,data]])});
    assert.equal(run.ax,0xbeef);assert.deepEqual(run.farSegs.get(0x5000),sourceImage(data));vectors++;
  }
});

test("whole explicit ES selector proof is path-sensitive and clobbered by calls",()=>{
  const opts={externs:[{name:"worker",asmTarget:"0x100",params:[],returnType:VOID_TYPE,convention:"far-caller" as const,sameSegmentFar:true}]};
  for(const body of ["dos_set_es(sel); worker(); return dos_es_load16(off);",
    "worker(); if (off) dos_set_es(sel); return dos_es_load16(off);"])
    assert.throws(()=>compileV2(`uint16_t f(uint16_t sel,uint16_t off){${body}}`,opts));
  const f=compileV2("uint16_t f(uint16_t sel,uint16_t off){dos_set_es(sel); worker(); dos_set_es(sel); return dos_es_load16(off);}",opts);
  const removeSetter=(i:MirInst)=>!(i.op==="mov"&&i.operands[0]?.kind==="sreg"&&i.operands[0].reg==="es");
  assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(removeSetter)}))}));
  for(const selector of [0x5000,0x6000]) {
    const run=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[selector,0x1234],externs:[{address:0x100,convention:"far-caller",stackBytes:0,fn:()=>{}}],
      farSegs:new Map([[0x5000,new Map([[0x1234,0x12],[0x1235,0x34]])],[0x6000,new Map([[0x1234,0x56],[0x1235,0x78]])]])});
    assert.equal(run.ax,selector===0x5000?0x3412:0x7856);vectors++;
  }
});

console.log(`Sprint 8 segments and REP: ${passed} passed, ${failed} failed, ${vectors} simulated vectors`);
if(failed)process.exitCode=1;
