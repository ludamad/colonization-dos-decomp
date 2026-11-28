// Sprint 7 exact machine-code and independent simulator oracles.
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import { compileV2Fragment, type FragmentContract, type V2FragmentResult } from "../lib/v2/fragment.ts";
import { INT8_TYPE, INT16_TYPE, UINT8_TYPE, UINT16_TYPE, makePtrType, type GeneralReg, type V2Type } from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions } from "./v2_x86_sim.ts";
const contract = (overrides: Partial<FragmentContract> = {}): FragmentContract => ({name:"sprint7-arithmetic", mode:"func-fragment", regBindings:[], flagsContract:"dead", dfContract:"preserve", memoryContract:"ordinary", scratchRegs:["ax","bx","cx","dx"], defaultRegDir:"r", returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2}, ...overrides});
type Mode = "in" | "inout" | "out";
const w = (name:string, reg:GeneralReg, mode:Mode="inout", type:V2Type=UINT16_TYPE) => ({name,reg,mode,width:2 as const,type,signed:type===INT16_TYPE});
const b = (name:string, reg:GeneralReg, mode:Mode="inout", type:V2Type=UINT8_TYPE) => ({name,reg,mode,width:1 as const,type,signed:type===INT8_TYPE});
const hex = (bytes:Uint8Array) => Buffer.from(bytes).toString("hex");
const asm = (s:string) => assemble(s+"\n", "<sprint7 harness>").bytes;
const u16 = (n:number) => n&65535, u8 = (n:number) => n&255;
let passed=0, failed=0, vectors=0;
function test(name:string, fn:()=>void) { try {fn();passed++;console.log(`  PASS ${name}`);} catch(e){failed++;console.error(`  FAIL ${name}`,e);} }
function execute(f:V2FragmentResult, opts:Omit<SimCallOptions,"bytes"|"convention">={},prefix="",suffix="retf") {
  assert.deepEqual(f.relocations,[]); vectors++; return runX86_16({...opts,convention:"far-caller",bytes:Buffer.concat([asm(prefix),f.bytes,asm(suffix)])});
}
const regCode={ax:0,cx:1,dx:2,bx:3,si:6,di:7} as const;
const domains=[0,1,5,0x7fff,0x8000,0xff80,0xffff];
test("direct three-operand IMUL from BP memory or AX into all six word registers",()=>{
  for(const dst of Object.keys(regCode) as (keyof typeof regCode)[]) for(const factor of [-129,-128,-1,4,28,127,128,316]) {
    const small=factor>=-128&&factor<=127, im=small?[u8(factor)]:[u8(factor),u8(factor>>8)], op=small?0x6b:0x69;
    const saved=dst==="si"||dst==="di"?[dst]:[];
    const c=contract({regBindings:[w("result",dst,"out",INT16_TYPE)],frameBindings:[{name:"idx",bpOffset:-40,width:2,signed:true,mode:"in",type:INT16_TYPE}],returnContract:{framed:true,savedRegs:saved,kind:"retf",stackBytes:0}});
    const f=compileV2Fragment(`/* @casm form=imul */ result=idx*${factor};`,c);
    assert.equal(hex(f.bytes),hex(Uint8Array.from([op,0x46|(regCode[dst]<<3),0xd8,...im])),f.asm);
    for(const idx of domains){const pre=`push bp\nmov bp,sp\nsub sp,40\nmov word [bp-40],${idx}\n`+saved.map(r=>`push ${r}`).join("\n");const post=`mov ax,${dst}\n`+saved.map(r=>`pop ${r}\n`).join("")+"leave\nretf";assert.equal(execute(f,{},pre,post).ax,u16(idx*factor));}
    const arg=dst==="ax"?"result":"idx";
    const r=compileV2Fragment(`/* @casm form=imul */ result=${arg}*${factor};`,{...c,frameBindings:[],regBindings:[w("result",dst,dst==="ax"?"inout":"out",INT16_TYPE),...(dst==="ax"?[]:[w("idx","ax","in",INT16_TYPE)])]});
    assert.equal(hex(r.bytes),hex(Uint8Array.from([op,0xc0|(regCode[dst]<<3),...im])),r.asm);
    for(const idx of domains){const run=execute(r,{regArgs:{ax:idx}},saved.map(x=>`push ${x}\n`).join(""),`mov dx,${dst}\n`+saved.map(x=>`pop ${x}\n`).join("")+"retf"); assert.equal(run.dx,u16(idx*factor));if(dst!=="ax")assert.equal(run.ax,idx);}
  }
});
test("form=imul array index, including power-of-two stride",()=>{
  const c=contract({regBindings:[w("idx","ax","in"),w("out","dx","out")],scratchRegs:["bx"],arrays:[{name:"items",address:0x3456,elemType:UINT16_TYPE,elemStride:2,count:32}]});
  const f=compileV2Fragment("/* @casm form=imul */ out=items[idx];",c);
  assert.equal(hex(f.bytes),"6bd8028b975634",f.asm);
  for(const idx of [0,1,9,31]){const run=execute(f,{regArgs:{ax:idx},dsWords:new Map([[0x3456+idx*2,0x4321+idx]])});assert.equal(run.dx,0x4321+idx);assert.equal(run.ax,idx);}
});
const alu=[
  ["+=",0x05,(a:number,b:number)=>a+b],["-=",0x2d,(a:number,b:number)=>a-b],
  ["&=",0x25,(a:number,b:number)=>a&b],["|=",0x0d,(a:number,b:number)=>a|b],["^=",0x35,(a:number,b:number)=>a^b],
] as const;
const whole=(body:string)=>compileV2(`/* @casm frame=none save=none */ uint16_t f(/* @casm loc=ax */ uint16_t a){${body}}`,{convention:"near-caller",regArgs:["ax"]});
test("form=imm16 selects accumulator ALU opcodes in both backends",()=>{
  const c=contract({regBindings:[w("a","ax")]});
  for(const [operator,opcode,calc] of alu)for(const n of [-128,-7,-1,1,8,127]){
    const src=`/* @casm form=imm16 */ a ${operator} ${n};`, expected=hex(Uint8Array.from([opcode,u8(n),u8(n>>8)]));
    const f=compileV2Fragment(src,c), wholeBody=whole(`${src} return a;`);
    assert.equal(hex(f.bytes),expected,f.asm);assert.equal(hex(wholeBody.bytes),expected+"c3",wholeBody.asm);
    for(const a of domains){assert.equal(execute(f,{regArgs:{ax:a}}).ax,u16(calc(a,n)));vectors++;assert.equal(runX86_16({bytes:wholeBody.bytes,convention:"near-caller",regArgs:{ax:a}}).ax,u16(calc(a,n)));}
  }
  const bx=compileV2Fragment("/* @casm form=imm16 */ a+=8;",contract({regBindings:[w("a","bx")]}));assert.equal(hex(bx.bytes),"81c30800");
});
test("form=imm16 forces CMP including zero and nondestructive TEST AX,imm16",()=>{
  const c=contract({regBindings:[w("a","ax"),w("result","dx","out")]});
  for(const n of [-128,-7,0,8,127])for(const isTest of [false,true]){
    if(isTest&&n===0)continue; // always false, subject to C constant folding
    const cond=isTest?`(a & ${n}) != 0`:`a == (uint16_t)${n}`,expected=hex(Uint8Array.from([isTest?0xa9:0x3d,u8(n),u8(n>>8)]));
    const f=compileV2Fragment(`if(/* @casm form=imm16 */ ${cond}){result=1;}else{result=0;}`,c), wb=whole(`if(/* @casm form=imm16 */ ${cond})return 1;return 0;`);
    assert(hex(f.bytes).startsWith(expected),f.asm);assert(hex(wb.bytes).startsWith(expected),wb.asm);
    for(const a of [...domains,u16(n)]){const want=Number(isTest?(a&n)!==0:a===u16(n));const run=execute(f,{regArgs:{ax:a}});assert.equal(run.ax,a);assert.equal(run.dx,want);vectors++;assert.equal(runX86_16({bytes:wb.bytes,convention:"near-caller",regArgs:{ax:a}}).ax,want);}
  }
});
test("8/16-bit reg-reg direction matrix preserves unrelated high-byte lanes",()=>{
  for(const width of [1,2] as const){const bind=width===1?b:w;const c=contract({regBindings:[bind("a",width===1?"dl":"dx"),bind("s",width===1?"al":"ax","in")]});
    const ops=[["=",0x88,(_a:number,b:number)=>b],["+=",0x00,(a:number,b:number)=>a+b],["-=",0x28,(a:number,b:number)=>a-b],["&=",0x20,(a:number,b:number)=>a&b],["|=",0x08,(a:number,b:number)=>a|b],["^=",0x30,(a:number,b:number)=>a^b]] as const;
    for(const form of ["dir-r","dir-rm"] as const)for(const [op,base,calc] of ops){const f=compileV2Fragment(`/* @casm form=${form} */ a ${op} s;`,c),expected=hex(Uint8Array.from([base+width-1+(form==="dir-r"?2:0),form==="dir-r"?0xd0:0xc2]));assert.equal(hex(f.bytes),expected,f.asm);
      for(const [a,s] of [[0,1],[0x55fe,0xab03],[0x8000,0xffff],[0xffff,0xffff]]){const run=execute(f,{regArgs:{ax:s,dx:a}});assert.equal(run.ax,s);assert.equal(run.dx,width===1?(a&0xff00)|u8(calc(a,s)):u16(calc(a,s)));}}
    for(const form of ["dir-r","dir-rm"] as const){const cmp=compileV2Fragment(`if(/* @casm form=${form} */ a==s){out=1;}else{out=0;}`,{...c,regBindings:[...c.regBindings,w("out","cx","out")]});const expected=hex(Uint8Array.from([0x38+width-1+(form==="dir-r"?2:0),form==="dir-r"?0xd0:0xc2]));assert(hex(cmp.bytes).startsWith(expected),cmp.asm);for(const [a,s] of [[0x1201,0x3401],[7,7],[7,8]]){const run=execute(cmp,{regArgs:{dx:a,ax:s}});assert.equal(run.regs.cx,Number(width===1?u8(a)===u8(s):a===s));assert.equal(run.dx,a);assert.equal(run.ax,s);}}
  }
});
test("wide ADC/SBB carry instructions honor both directions",()=>{
  const c=contract({wideBindings:[{name:"a",loReg:"ax",hiReg:"dx",mode:"inout"},{name:"s",loReg:"bx",hiReg:"cx",mode:"in"}]});
  for(const plus of [true,false])for(const form of ["dir-r","dir-rm"] as const){const f=compileV2Fragment(`/* @casm form=${form} */ a ${plus?"+=":"-="} s;`,c);assert.equal(hex(f.bytes),plus?(form==="dir-r"?"03c313d1":"01d811ca"):(form==="dir-r"?"2bc31bd1":"29d819ca"),f.asm);
    for(const [a,s] of [[0,1],[0xffff,1],[0xffff0000,1],[0xffffffff,1],[0x1234ffff,0x76540001]]){const run=execute(f,{regArgs:{ax:u16(a),dx:a>>>16,bx:u16(s),cx:s>>>16}});assert.equal(((run.dx<<16)|run.ax)>>>0,(plus?a+s:a-s)>>>0);assert.equal(run.regs.bx,u16(s));assert.equal(run.regs.cx,s>>>16);}}
});
test("lexical loc=dl, byte-lane casts and direct DS/BP RMW",()=>{
  const c=contract({regBindings:[w("src","ax","in")],frameBindings:[{name:"target",bpOffset:-0x5c,width:1,mode:"inout",type:UINT8_TYPE}],globals:[{name:"data",address:0x53a6,type:UINT8_TYPE}],scratchRegs:["ax","bx","cx","dx"]});
  const src="/* @casm loc=dl */ uint8_t v=data;v-=4;v<<=1;/* @casm form=dir-r */ v+=(uint8_t)src;target+=v;", f=compileV2Fragment(src,c);assert.equal(hex(f.bytes),"8a16a65380ea04d0e202d00056a4",f.asm);
  for(const [a,v,t] of [[0x5501,0,0xff],[0x987f,0xff,0xab],[0x1234,4,0x80]]){const run=execute(f,{regArgs:{ax:a,dx:0x7d00},dsInit:new Map([[0x53a6,v]])},`push bp\nmov bp,sp\nsub sp,92\nmov word [bp-92],${0xab00|t}`,"mov cx,[bp-92]\nleave\nretf");assert.equal(run.ax,a);assert.equal(run.dx,0x7d00|u8(2*(v-4)+a));assert.equal(run.regs.cx,0xab00|u8(t+2*(v-4)+a));}
});
test("all four explicit low-byte lexical lanes preserve a live high-byte binding",()=>{
  for(const reg of ["ax","bx","cx","dx"] as const){
    const lane=(reg[0]+"l") as GeneralReg, high=(reg[0]+"h") as GeneralReg;
    const c=contract({regBindings:[b("high",high,"in")],globals:[{name:"source",address:0x1234,type:UINT8_TYPE},{name:"sink",address:0x3456,type:UINT8_TYPE}]});
    const f=compileV2Fragment(`/* @casm loc=${lane} */ uint8_t v=source; v+=1; sink=v;`,c);
    assert.equal(hex(f.bytes),hex(asm(`mov ${lane},[0x1234]\nadd ${lane},1\nmov [0x3456],${lane}`)),f.asm);
    for(const n of [0,0x7f,0xff]){const run=execute(f,{regArgs:{[reg]:0x9a00},dsWords:new Map([[0x1234,0x7700|n],[0x3456,0x5500]])});assert.equal(run.regs[reg],0x9a00|u8(n+1));assert.equal(run.ds[0x3456],u8(n+1));assert.equal(run.ds[0x3457],0x55);assert.equal(run.ds[0x1235],0x77);}
  }
});
test("indexed byte memory RMW reads the low lane without changing its parent register",()=>{
  const c=contract({regBindings:[w("value","ax","in"),w("base","bx","in",makePtrType(UINT8_TYPE,false,"ds"))]});
  const f=compileV2Fragment("base[0xde]+=(uint8_t)value;",c);assert.equal(hex(f.bytes),"0087de00",f.asm);
  for(const [v,n] of [[0xaaaa,0x77],[0xff01,0xff],[0x987f,0x80]]){const run=execute(f,{regArgs:{ax:v,bx:0x4100},dsWords:new Map([[0x41de,0x5500|n]])});assert.equal(run.ax,v);assert.equal(run.regs.bx,0x4100);assert.equal(run.ds[0x41de],u8(v+n));assert.equal(run.ds[0x41df],0x55);}
});
test("right-shift assignment truncation happens in the original byte lane",()=>{
  for(const signed of [true,false]){const c=contract({regBindings:[b("v","dl","inout",signed?INT8_TYPE:UINT8_TYPE),w("src","ax","in")]});const f=compileV2Fragment("v=v>>1;",c);assert.equal(hex(f.bytes),signed?"d0fa":"d0ea",f.asm);
    const fromAx=compileV2Fragment(`v=(${signed?"int8_t":"uint8_t"})src>>1;`,c);assert.equal(hex(fromAx.bytes),signed?"8ad0d0fa":"8ad0d0ea",fromAx.asm);
    for(let n=0;n<256;n+=17){const expect=u8((signed?(n<<24)>>24:n)>>1);const run=execute(f,{regArgs:{dx:0x7d00|n}});assert.equal(run.dx,0x7d00|expect);const cast=execute(fromAx,{regArgs:{ax:0xab00|n,dx:0x7d00}});assert.equal(cast.dx,0x7d00|expect);assert.equal(cast.ax,0xab00|n);}
  }
});
test("signed indexed byte load widens with CBW and preserves the base",()=>{
 const c=contract({regBindings:[w("result","ax"),w("base","bx","in",makePtrType(INT8_TYPE,false,"ds"))],frameBindings:[{name:"delta",bpOffset:6,width:2,mode:"in",signed:true,type:INT16_TYPE}]});const f=compileV2Fragment("result=(int16_t)base[0xde];result+=delta;",c);assert.equal(hex(f.bytes),"8a87de0098034606",f.asm);
 for(const v of [0,1,127,128,255])for(const delta of [0,1,65535]){const run=execute(f,{regArgs:{bx:0x4100},stackArgs:[delta],dsInit:new Map([[0x41de,v]])},"push bp\nmov bp,sp","leave\nretf");assert.equal(run.ax,u16(((v<<24)>>24)+delta));assert.equal(run.regs.bx,0x4100);}
});
test("reject illegal hints and in-only destination writes",()=>{
 const c=contract({regBindings:[w("a","ax"),w("s","bx","in"),b("v","dl")]});assert.throws(()=>compileV2Fragment("/* @casm form=dir-r */ a=1;",c));assert.throws(()=>compileV2Fragment("/* @casm form=imul */ s=a*316;",c));assert.throws(()=>compileV2Fragment("/* @casm form=imm16 */ v+=1;",c));assert.throws(()=>whole("/* @casm form=imm8 */ a+=128; return a;"));
});
console.log(`Sprint 7 arithmetic: ${passed} passed, ${failed} failed, ${vectors} simulated vectors`);
if(failed)process.exitCode=1;
