// Independent machine-byte tests for Sprint 9: simulate real emitted 16-bit
// instructions, not compiler IR. Expected arithmetic uses JS integer oracles.
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { assemble } from "../lib/assemble.ts";
import { callLayout } from "../lib/call-layout.ts";
import { compileV2Fragment, type FragmentCall, type FragmentContract } from "../lib/v2/fragment.ts";
import { UINT8_TYPE, UINT16_TYPE, VOID_TYPE, makePtrType, type V2ExternFuncDecl } from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions, type SimInterruptRegisters, type SimInterruptVector } from "./v2_x86_sim.ts";

let passed=0, failed=0, vectors=0;
function test(name:string, fn:()=>void):void {
  try { fn(); passed++; console.log("  PASS "+name); }
  catch (e) { failed++; console.error("  FAIL "+name,e); }
}
const u16=(x:number)=>x&0xffff;
const compile=(source:string,externs:V2ExternFuncDecl[]=[])=>compileV2(source,{defaultRegDir:"r",externs});
function sim(f:{bytes:Uint8Array},opts:Omit<SimCallOptions,"bytes"|"convention">={}) {
  vectors++;
  return runX86_16({...opts,bytes:f.bytes,convention:"near-caller"});
}
const words = [0,1,0x7fff,0x8000,0xfffe,0xffff];
const bytes = [0,1,0x7f,0x80,0xff];
const instruction = (s:string) => assemble(s+"\n").bytes;
const frame = (name:string,bpOffset:number,width:1|2=2,mode:"in"|"inout"="in") =>
  ({name,bpOffset,width,mode,type:width===1?UINT8_TYPE:UINT16_TYPE});
function fragmentContract(overrides:Partial<FragmentContract>={}):FragmentContract {
  return {name:"sprint9_sim",mode:"func-fragment",allowReturn:true,regBindings:[],flagsContract:"dead",dfContract:"preserve",memoryContract:"ordinary",dsContract:"direct",defaultRegDir:"r",
    scratchRegs:["ax","bx","cx","dx","si","di"],returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2,localBytes:0},...overrides};
}
function fragment(source:string,c:FragmentContract,setup="") {
  const f=compileV2Fragment(source,c);
  assert.deepEqual(f.relocations,[]);
  const prefix=[`enter ${c.returnContract!.localBytes??0},0`,...c.returnContract!.savedRegs.map(r=>`push ${r}`),setup].join("\n");
  return {...f,bytes:Buffer.concat([instruction(prefix),f.bytes])};
}
function fragmentSim(f:{bytes:Uint8Array},opts:Omit<SimCallOptions,"bytes"|"convention">={}) {
  vectors++;return runX86_16({...opts,bytes:f.bytes,convention:"far-caller"});
}

// An independent sanity check of direct far call traps with both cleanup
// conventions and actual stack words (including the SS far pointer segment).
test("immediate far calls and leave both restore the return stack",()=>{
  for(const cleanup of ["far-caller","far-callee"] as const){
    const code=Buffer.concat([instruction("enter 2,0\nmov word [bp-2],0x1234\nlea ax,[bp-2]\npush ss\npush ax\nsub ax,ax\ncwd"),
      Buffer.from([0x9a,0x00,0x01,0x28,0x0c]),instruction("leave\nret")]);
    const r=sim({bytes:code},{externs:[{address:0x100,convention:cleanup,stackBytes:4,fn:s=>{
      assert.equal(s.regs.ax,0);assert.equal(s.regs.dx,0);assert.equal(s.readStack16(0),u16(s.regs.bp-2));
      assert.equal(s.readStack16(2),0x3000);return 0x1234;
    }}]});
    assert.equal(r.ax,0x1234);
  }
});

test("whole mixed far-callee stacks byte and word arguments, zeroes AX:DX, and balances SP",()=>{
  const worker:V2ExternFuncDecl={name:"worker",params:[{name:"a",type:UINT16_TYPE},{name:"b",type:UINT16_TYPE},
    {name:"x",type:UINT16_TYPE},{name:"y",type:UINT8_TYPE}],returnType:UINT16_TYPE,regArgs:["ax","dx"],convention:"far-callee",farTarget:{seg:0x0c28,off:0x100}};
  const f=compile("uint16_t f(uint16_t x,uint8_t y){return /* @casm form=sub-zero */ worker(0,0,x,y);}",[worker]);
  assert.match(f.asm,/sub(?:\.r|\.rm)? ax, ax\s+cwd/);assert.doesNotMatch(f.asm,/add sp,/);
  for(const x of words) for(const y of bytes){
    let calls=0;
    const r=sim(f,{stackArgs:[x,y],externs:[{address:0x100,convention:"far-callee",stackBytes:4,fn:s=>{
      calls++;assert.equal(s.regs.ax,0);assert.equal(s.regs.dx,0);assert.equal(s.readStack16(0),x);
      assert.equal(s.readStack16(2)&255,y);return u16(x*3+y);
    }}]});
    assert.equal(calls,1);assert.equal(r.ax,u16(x*3+y));
  }
});

test("whole tail cdecl reset-sp retains result and safely discards argument words at leave",()=>{
  const worker:V2ExternFuncDecl={name:"worker",params:[{name:"x",type:UINT16_TYPE}],returnType:UINT16_TYPE,
    convention:"far-caller",farTarget:{seg:0x0c28,off:0x100}};
  const f=compile("/* @casm frame=enter ret=leave */ uint16_t f(uint16_t x){return /* @casm form=reset-sp */ worker(x);}",[worker]);
  assert.match(f.asm,/leave/);assert.doesNotMatch(f.asm,/add sp,/);
  for(const x of words){
    const r=sim(f,{stackArgs:[x],externs:[{address:0x100,convention:"far-caller",stackBytes:2,fn:s=>{
      assert.equal(s.readStack16(0),x);return u16(x+12);
    }}]});assert.equal(r.ax,u16(x+12));
  }
});

test("narrow unsigned relational conditions and hinted compound ternary have correct edge behavior",()=>{
  for(const [op,predicate] of [["<",(a:number,b:number)=>a<b],["<=",(a:number,b:number)=>a<=b],
      [">",(a:number,b:number)=>a>b],[">=",(a:number,b:number)=>a>=b]] as const){
    const f=compile(`uint16_t f(uint8_t a,uint8_t b){return (a${op}b) ? 17 : 23;}`);
    assert.match(f.asm,/cmp [abcd][lh],/);
    assert.match(f.asm,/\bj(?:b|be|a|ae)\b/);
    assert.doesNotMatch(f.asm,/(?:xor|sub) ah, ah|mov ah, 0/);
    for(const a of bytes)for(const b of bytes)assert.equal(sim(f,{stackArgs:[a,b]}).ax,predicate(a,b)?17:23);
  }
  for(const form of ["or","test"]){
    const f=compile(`uint16_t f(uint16_t x,uint16_t y){return ((/* @casm form=${form} */ x!=0) && y!=0) ? 17 : 23;}`);
    assert.match(f.asm,new RegExp(`\\b${form}(?:\\.r|\\.rm)? `));
    for(const x of words)for(const y of words)assert.equal(sim(f,{stackArgs:[x,y]}).ax,x&&y?17:23);
  }
});

test("explicit carry arithmetic and single-bit rotates match unsigned integer oracles",()=>{
  for(const name of ["adc","sbb"] as const){
    const f=compile(`uint16_t f(uint16_t a,uint16_t b,uint16_t carry){return casm_${name}16(a,b,carry);}`);
    assert.match(f.asm,new RegExp(`\\b${name}(?:\\.r|\\.rm)? `));
    for(const a of words)for(const b of words)for(const carry of [0,1,2,0xffff]){
      const expected=u16(name==="adc"?a+b+(carry&1):a-b-(carry&1));
      assert.equal(sim(f,{stackArgs:[a,b,carry]}).ax,expected);
    }
  }
  for(const name of ["rcl","rcr"] as const){
    const f=compile(`uint16_t f(uint16_t a,uint16_t carry){return casm_${name}16(a,carry);}`);
    assert.match(f.asm,new RegExp(`\\b${name}(?:\\.r|\\.rm)? `));
    for(const a of words)for(const carry of [0,1,2,0xffff]){
      const expected=u16(name==="rcl"?(a<<1)|(carry&1):(a>>>1)|((carry&1)<<15));
      assert.equal(sim(f,{stackArgs:[a,carry]}).ax,expected);
    }
  }
});

test("typed XCHG exchanges memory atomically and returns original value",()=>{
  const f=compile("uint16_t f(uint16_t *p,uint16_t value){return casm_xchg16(p,value);}");
  assert.match(f.asm,/\bxchg\b/);
  for(const addr of [0,0x1234,0xffff])for(const old of words)for(const value of words){
    const r=sim(f,{stackArgs:[addr,value],dsWords:new Map([[addr,old]])});
    assert.equal(r.ax,old);assert.equal(r.ds[addr]|r.ds[u16(addr+1)]<<8,value);
  }
});

test("typed REPNE SCASB returns remaining CX and updated DI in either direction",()=>{
  for(const reverse of [false,true]){
    const f=compile(`uint32_t f(uint16_t start,uint16_t n,uint8_t v){${reverse?"dos_set_direction_flag();":"dos_clear_direction_flag();"}uint32_t r=casm_repne_scasb(start,n,v);${reverse?"dos_clear_direction_flag();":""}return r;}`);
    assert.match(f.asm,/repne\s+scasb/);
    if(reverse)assert.match(f.asm,/\bstd\b/);
    for(const start of [0x1200,0xfffe,1])for(const n of [0,1,3,8])for(const match of [-1,0,2,7]){
      const data=new Map<number,number>();for(let i=0;i<n;i++)data.set(u16(start+(reverse?-i:i)),i===match?0x80:0x7f);
      const iterations=match>=0&&match<n?match+1:n;
      const r=sim(f,{stackArgs:[start,n,0x80],dsInit:data});
      assert.equal(r.ax,u16(start+(reverse?-iterations:iterations)));assert.equal(r.dx,n-iterations);assert.equal(r.flags.df,false);
    }
  }
});

test("typed LODSB and STOSB/STOSW update pointers, preserving unrelated memory",()=>{
  for(const reverse of [false,true]){
    const setup=reverse?"dos_set_direction_flag();":"dos_clear_direction_flag();",restore=reverse?"dos_clear_direction_flag();":"";
    const load=compile(`uint32_t f(uint16_t start){${setup}uint32_t r=casm_lodsb(start);${restore}return r;}`);
    assert.match(load.asm,/\blodsb\b/);
    for(const start of [0,0x2345,0xffff])for(const value of bytes){
      const r=sim(load,{stackArgs:[start],dsInit:new Map([[start,value]])});
      assert.equal(r.ax,value);assert.equal(r.dx,u16(start+(reverse?-1:1)));assert.equal(r.flags.df,false);
    }
    for(const width of [1,2]){
      const suffix=width===1?"b":"w",type=width===1?"uint8_t":"uint16_t";
      const store=compile(`uint16_t f(uint16_t start,${type} v){${setup}uint16_t r=casm_stos${suffix}(start,v);${restore}return r;}`);
      assert.match(store.asm,new RegExp(`\\bstos${suffix}\\b`));
      for(const start of [0,0x2345,0xffff])for(const value of width===1?bytes:words){
        const initial=new Map([[u16(start-1),0xaa],[start,0x11],[u16(start+1),0x22],[u16(start+2),0xbb]]);
        const r=sim(store,{stackArgs:[start,value],dsInit:initial});
        assert.equal(r.ax,u16(start+(reverse?-width:width)));assert.equal(r.ds[start],value&255);
        assert.equal(r.ds[u16(start+1)],width===1?0x22:value>>>8);assert.equal(r.ds[u16(start-1)],0xaa);
        assert.equal(r.ds[u16(start+2)],0xbb);assert.equal(r.flags.df,false);
      }
    }
  }
});

test("typed string memory operations distinguish DS source from explicit ES destination",()=>{
  const scan=compile("uint32_t f(uint16_t start,uint16_t n, uint8_t v){dos_set_es(0x5000);dos_clear_direction_flag();return casm_repne_scasb(start,n,v);}");
  const store=compile("uint16_t f(uint16_t start,uint16_t v){dos_set_es(0x5000);dos_clear_direction_flag();return casm_stosw(start,v);}");
  const load=compile("uint32_t f(uint16_t start){dos_set_es(0x5000);dos_clear_direction_flag();return casm_lodsb(start);}");
  for(const start of [0,0x2345,0xffff]){
    const dsInit=new Map([[start,0x77],[u16(start+1),0x66]]),esInit=new Map([[start,0x12],[u16(start+1),0x77]]),farSegs=new Map([[0x5000,esInit]]);
    const a=sim(scan,{stackArgs:[start,3,0x77],dsInit,farSegs});assert.equal(a.ax,u16(start+2));assert.equal(a.dx,1);
    const b=sim(load,{stackArgs:[start],dsInit,farSegs});assert.equal(b.ax,0x77);assert.equal(b.dx,u16(start+1));
    const c=sim(store,{stackArgs:[start,0x1234],dsInit,farSegs});assert.equal(c.ax,u16(start+2));
    assert.equal(c.ds[start],0x77);assert.equal(c.ds[u16(start+1)],0x66);assert.equal(c.farSegs.get(0x5000)![start],0x34);
    assert.equal(c.farSegs.get(0x5000)![u16(start+1)],0x12);
  }
});

test("typed DOS/BIOS interrupt registers arrive exactly, return AX, and clobber other volatile state",()=>{
  const vectorsAllowed=[0x10,0x16,0x1a,0x21,0x33] as const;
  for(const vector of vectorsAllowed){
    const f=compile(`uint16_t f(uint16_t a,uint16_t b,uint16_t c,uint16_t d){return dos_int86_ax(${vector},a,b,c,d);}`);
    assert(Buffer.from(f.bytes).includes(Buffer.from([0xcd,vector])));
    for(const a of words){
      const b=u16(a+0x4481),c=u16(a^0x951a),d=u16(a-0x71bc);let calls=0;
      const r=sim(f,{stackArgs:[a,b,c,d],interrupts:{[vector]:(regs:SimInterruptRegisters)=>{
        calls++;assert.deepEqual(regs,{ax:a,bx:b,cx:c,dx:d});return u16(a+b+c+d);
      }}});
      assert.equal(r.ax,u16(a+b+c+d));assert.equal(calls,1);
    }
  }
  // The interpreter is deliberately not a real DOS/BIOS executor. Unsupported
  // vectors, unmocked calls, and invalid callback return widths stay errors.
  assert.throws(()=>sim({bytes:Uint8Array.from([0xcd,0x21,0xc3])}),/unsupported simulated interrupt/);
  assert.throws(()=>sim({bytes:Uint8Array.from([0xcd,0x80,0xc3])},{interrupts:{[0x80 as SimInterruptVector]:()=>1}}),/unsupported simulated interrupt/);
  assert.throws(()=>sim({bytes:Uint8Array.from([0xcd,0x10,0xc3])},{interrupts:{[0x10]:()=>0x10000}}),/16-bit AX value/);
});

test("typed interrupt preserves compiler-managed live scalar values across volatile clobbers",()=>{
  const f=compile("uint16_t f(uint16_t keep,uint16_t input){/* @casm loc=bx */ uint16_t saved=keep;return saved+dos_int86_ax(0x21,input,0xabcd,0x1234,0xfffe);}");
  for(const keep of words)for(const input of words){
    const r=sim(f,{stackArgs:[keep,input],interrupts:{0x21:regs=>{
      assert.deepEqual(regs,{ax:input,bx:0xabcd,cx:0x1234,dx:0xfffe});return u16(input*3+17);
    }}});
    assert.equal(r.ax,u16(keep+input*3+17));
  }
});

test("fragment mixed register and stack call passes a real SS far pointer to callee-cleaned external",()=>{
  const pointer=makePtrType(VOID_TYPE,false,"far"),worker:FragmentCall={name:"worker",target:{kind:"far",seg:0xc28,off:0x100},
    layout:callLayout("worker",4,["ax","dx"],"far-callee",[2,2,2,4]),paramTypes:[UINT16_TYPE,UINT16_TYPE,UINT8_TYPE,pointer],returnBytes:2,returnType:UINT16_TYPE};
  const c=fragmentContract({calls:[worker],frameBindings:[frame("x",-2,2,"inout"),frame("b",6,1)],returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2,localBytes:2}});
  const f=fragment("return /* @casm form=sub-zero */ worker(0,0,(uint8_t)b,(void __far *)&x);",c,"mov word [bp-2],0xcafe");
  assert.match(f.asm,/sub(?:\.r|\.rm)? ax, ax\s+cwd/);assert.doesNotMatch(f.asm,/add sp,/);assert.match(f.asm,/push ss/);
  for(const b of bytes){
    const r=fragmentSim(f,{stackArgs:[b],externs:[{address:0x100,convention:"far-callee",stackBytes:6,fn:s=>{
      assert.equal(s.regs.ax,0);assert.equal(s.regs.dx,0);assert.equal(s.readStack16(0)&255,b);
      const address=s.readStack16(2);
      assert.equal(address,u16(s.regs.bp-2));assert.equal(s.readStack16(4),0x3000);
      // Follow the passed offset in actual simulated SS, not a source-level
      // oracle; this verifies that the LEA points to our initialized local.
      assert.equal(s.readStack16(address-s.regs.sp),0xcafe);return b+1;
    }}]});assert.equal(r.ax,b+1);
  }
});

test("fragment caller-cleaned terminal call defers its stack cleanup to LEAVE",()=>{
  const worker:FragmentCall={name:"worker",target:{kind:"far",seg:0xc28,off:0x100},layout:callLayout("worker",1,[],"far-caller"),paramTypes:[UINT16_TYPE],returnBytes:2,returnType:UINT16_TYPE};
  const c=fragmentContract({calls:[worker],frameBindings:[frame("x",6)]});
  const f=fragment("return /* @casm form=reset-sp */ worker(x);",c);
  assert.match(f.asm,/leave/);assert.doesNotMatch(f.asm,/add sp,/);
  for(const x of words){
    const r=fragmentSim(f,{stackArgs:[x],externs:[{address:0x100,convention:"far-caller",stackBytes:2,fn:s=>{
      assert.equal(s.readStack16(0),x);return u16(x*3);
    }}]});assert.equal(r.ax,u16(x*3));
  }
});

test("fragment carry/rotate intrinsics use actual processor CF and return correct words",()=>{
  const c=fragmentContract({frameBindings:[frame("a",6),frame("b",8),frame("carry",10)]});
  for(const name of ["adc","sbb","rcl","rcr"] as const){
    const binary=name==="adc"||name==="sbb";
    const f=fragment(`return casm_${name}16(a,${binary?"b,":""}carry);`,c);
    for(const a of words)for(const b of binary?words:[0])for(const carry of [0,1,2,0xffff]){
      const expected=u16(name==="adc"?a+b+(carry&1):name==="sbb"?a-b-(carry&1):name==="rcl"?(a<<1)|(carry&1):(a>>>1)|((carry&1)<<15));
      assert.equal(fragmentSim(f,{stackArgs:[a,b,carry]}).ax,expected);
    }
  }
});

test("fragment typed string intrinsics execute forward and reverse with explicit direction setup",()=>{
  const c=fragmentContract({dfContract:"establish-clear",frameBindings:[frame("start",6),frame("n",8),frame("v",10,1)],returnContract:{framed:true,savedRegs:["si","di"],kind:"retf",stackBytes:0,returnBytes:4,localBytes:0}});
  const storeContract=fragmentContract({...c,returnContract:{...c.returnContract!,returnBytes:2}});
  for(const reverse of [false,true]){
    // Establish clear on exit while testing the exact DF state at the string
    // instruction; store scan results in a 32-bit C temporary before CLD.
    const setup=reverse?"dos_set_direction_flag();":"dos_clear_direction_flag();";
    const scan=fragment(`${setup} uint32_t found=casm_repne_scasb(start,n,v); dos_clear_direction_flag(); return found;`,c);
    const load=fragment(`${setup} uint32_t found=casm_lodsb(start); dos_clear_direction_flag(); return found;`,c);
    const stores=[fragment(`${setup} uint16_t result=casm_stosb(start,v); dos_clear_direction_flag(); return result;`,storeContract),
      fragment(`${setup} uint16_t result=casm_stosw(start,n); dos_clear_direction_flag(); return result;`,storeContract)];
    for(const start of [0,0x4321,0xffff])for(const v of bytes){
      const step=reverse?-1:1,dsInit=new Map([[start,v],[u16(start+step),0x42]]);
      const r=fragmentSim(scan,{stackArgs:[start,2,v],dsInit});assert.equal(r.ax,u16(start+step));assert.equal(r.dx,1);assert.equal(r.flags.df,false);
      const l=fragmentSim(load,{stackArgs:[start,2,v],dsInit});assert.equal(l.ax,v);assert.equal(l.dx,u16(start+step));assert.equal(l.flags.df,false);
      for(const [i,store] of stores.entries()){
        const width=i+1,val=width===1?v:0xab00|v;const s=fragmentSim(store,{stackArgs:[start,val,v]});
        assert.equal(s.ax,u16(start+step*width));assert.equal(s.ds[start],v);assert.equal(s.ds[u16(start+1)],width===2?0xab:0);assert.equal(s.flags.df,false);
      }
    }
  }
});

test("fragment typed exchange and interrupt use real memory and fixed input registers",()=>{
  const c=fragmentContract({globals:[{name:"value",address:0x1400,type:UINT16_TYPE}],frameBindings:[frame("a",6),frame("b",8),frame("c",10),frame("d",12)]});
  const exchange=fragment("return casm_xchg16(&value,a);",c);
  for(const a of words)for(const b of words){
    const s=fragmentSim(exchange,{stackArgs:[a],dsWords:new Map([[0x1400,b]])});assert.equal(s.ax,b);assert.equal(s.ds[0x1400]|s.ds[0x1401]<<8,a);
  }
  for(const vector of [0x10,0x16,0x1a,0x21,0x33] as const){
    const f=fragment(`return dos_int86_ax(${vector},a,b,c,d);`,c);
    for(const a of words){
      const b=u16(a+1),c=u16(a+2),d=u16(a+3);
      const s=fragmentSim(f,{stackArgs:[a,b,c,d],interrupts:{[vector]:(regs:SimInterruptRegisters)=>{
        assert.deepEqual(regs,{ax:a,bx:b,cx:c,dx:d});return u16(a+b+c+d);
      }}});assert.equal(s.ax,u16(a+b+c+d));
    }
  }
});

console.log(`Sprint 9 x86-16: ${passed} passed, ${failed} failed, ${vectors} simulator vectors`);
if(failed)process.exitCode=1;
