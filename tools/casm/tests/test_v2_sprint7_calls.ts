// Sprint 7: physical call-slot and segmented-address regressions. Exact bytes
// come from independent x86-16 encodings, and simulator callbacks inspect
// the actual stack ABI (not just the generated assembly text).
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { callLayout } from "../lib/call-layout.ts";
import { compileV2Fragment, type FragmentCall, type FragmentContract, type V2FragmentResult } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT8_TYPE, INT16_TYPE, INT32_TYPE, UINT8_TYPE, UINT16_TYPE, VOID_TYPE,
  makePtrType, makeStructType, type V2Type,
} from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions, type ExternStub } from "./v2_x86_sim.ts";

let passed = 0, failed = 0;
function test(name: string, body: () => void): void {
  try { body(); console.log("  PASS " + name); passed++; }
  catch (e) { console.error("  FAIL " + name, e); failed++; }
}

const farVoid = makePtrType(VOID_TYPE, false, "far");
const farRecord = makePtrType(makeStructType("Record"), false, "far");
const word = (name: string, reg: "ax"|"bx"|"cx"|"dx"|"si"|"di", mode: "in"|"out"|"inout" = "inout") =>
  ({ name, reg, mode, width: 2 as const, type: UINT16_TYPE });
const stackWidths = (types: readonly V2Type[]) => types.map(t => t.kind === "ptr" && t.provenance === "far" || t === INT32_TYPE ? 4 as const : 2 as const);
function callee(name: string, off: number, paramTypes: readonly V2Type[], returnBytes: 0|2 = 0): FragmentCall {
  return {name, target: {kind:"far", seg:0x1000, off}, layout:callLayout(name,paramTypes.length,[],"far-caller",stackWidths(paramTypes)),
    paramTypes, returnBytes, returnType:returnBytes===0?VOID_TYPE:INT16_TYPE};
}
const far = callee("farp",0x100,[farVoid]);
const signedWide = callee("widep",0x180,[INT32_TYPE]);
const byte = callee("bytep",0x200,[UINT8_TYPE]);
const signedByte = callee("sbytep",0x280,[INT8_TYPE]);
const signedWord = callee("wordp",0x300,[INT16_TYPE]);
const multiple = callee("multiple",0x380,[UINT16_TYPE, UINT16_TYPE]);
const inner = callee("inner",0x400,[UINT16_TYPE],2);
function contract(overrides: Partial<FragmentContract> = {}): FragmentContract {
  return { name:"sprint7_calls", mode:"func-fragment",
    regBindings:[], frameBindings:[
      {name:"x",bpOffset:-2,width:2,mode:"inout",type:INT16_TYPE,signed:true},
      {name:"p",bpOffset:-6,width:4,mode:"inout",type:farRecord},
      {name:"b",bpOffset:-7,width:1,mode:"inout",type:UINT8_TYPE},
      {name:"sb",bpOffset:-8,width:1,mode:"inout",type:INT8_TYPE,signed:true}],
    frameArrays:[{name:"buf",bpOffset:-0x58,count:80,elemType:UINT8_TYPE,elemStride:1}],
    globals:[{name:"g",address:0x83a4,type:UINT16_TYPE},{name:"g2",address:0x83a2,type:UINT16_TYPE}],
    structs:[{name:"Record",size:16,fields:[{name:"next",offset:12,type:farRecord}]}],
    calls:[far,signedWide,byte,signedByte,signedWord,multiple,inner],
    scratchRegs:["ax","bx","cx","dx","si","di"], flagsContract:"dead",dfContract:"preserve",
    memoryContract:"ordinary",dsContract:"direct",
    returnContract:{framed:true,savedRegs:["si","di"],kind:"retf",stackBytes:0,returnBytes:2,localBytes:88}, ...overrides };
}
const hex = (f: V2FragmentResult) => Buffer.from(f.bytes).toString("hex");
const directCallHex = (off: number) => "9a" + (off&255).toString(16).padStart(2,"0") + (off>>>8).toString(16).padStart(2,"0") + "0010";
function sim(source: string, c: FragmentContract, opts: Omit<SimCallOptions,"bytes"|"convention"> = {},
  setup = "", trailer = ""): ReturnType<typeof runX86_16> {
  // The simulator traps external offset targets. Model same-segment far
  // calls using the equivalent PUSH CS / near CALL, while separate tests
  // assert the immediate far CALL machine encoding itself.
  const calls = c.calls?.map(call=>({...call,target:{kind:"label" as const,label:call.name},sameSegmentFar:true}));
  const f = compileV2Fragment(source,{...c,calls});
  let body = f.asm;
  for (const call of c.calls??[]) {
    assert.equal(call.target.kind,"far");
    if (call.target.kind==="far")
      body = body.replaceAll("call "+call.name,"call "+call.target.off);
  }
  const bytes = assemble(["enter 88, 0","push si","push di",setup,body,trailer,"pop di","pop si","leave","retf"].join("\n")).bytes;
  return runX86_16({bytes,convention:"far-caller",...opts});
}
function stub(call: FragmentCall, fn: ExternStub["fn"]): ExternStub {
  assert.equal(call.target.kind,"far");
  if (call.target.kind !== "far") throw Error("expected direct far call");
  return {address:call.target.off,convention:call.layout.convention,stackBytes:call.layout.stackBytes,fn};
}
function expectArg(source: string, expectedSetup: string, expected: readonly number[], c=contract(),
  setup="", opts: Omit<SimCallOptions,"bytes"|"convention"|"externs">={}, which=far): void {
  const direct = compileV2Fragment(source,c);
  assert.equal(hex(direct), expectedSetup+directCallHex((which.target as {off:number}).off)+("83c4"+which.layout.stackBytes.toString(16).padStart(2,"0")),direct.asm);
  let called = 0;
  sim(source,c,{...opts,externs:[stub(which,s=>{
    called++;
    for (let i=0;i<expected.length;i++) assert.equal(s.readStack16(2*i),expected[i]);
  })]},setup);
  assert.equal(called,1);
}

test("explicit far casts preserve stack and DS provenance",()=>{
  const c=contract();
  for (const [source, prefix, delta] of [
    ["farp((void __far *)&x);","8d46fe1650",-2],
    ["farp((void __far *)buf);","8d46a81650",-88],
  ] as const) {
    const f=compileV2Fragment(source,c);
    assert.equal(hex(f),prefix+directCallHex(0x100)+"83c404",f.asm);
    sim(source,c,{externs:[stub(far,s=>{
      assert.equal(s.readStack16(0),(s.regs.bp+delta)&65535);
      assert.equal(s.readStack16(2),0x3000);
    })]});
  }
  expectArg("farp((void __far *)&g);","1e68a483",[0x83a4,0x2000]);
  expectArg("/* @casm form=lea */ farp((void __far *)&g);","8d06a4831e50",[0x83a4,0x2000]);
});

test("frame and assembled far-pointer arguments push offset below segment",()=>{
  expectArg("farp(p);","ff76fcff76fa",[0x5678,0x5000],contract(),"mov word [bp-6],0x5678\nmov word [bp-4],0x5000");
  const c=contract({regBindings:[word("offset","bx","inout")],rawRegisterImports:["offset"],
    rawEntryInputs:["bl","bh"],rawLiveOut:{fallthrough:[]},scratchRegs:["ax","cx","dx","si","di"]});
  for (const [seg,selector,setup,prefix] of [["ds",0x2000,"","1e53"],["es",0x5000,"mov ax,0x5000\nmov es,ax","0653"]] as const) {
    const src="farp(dos_make_far_ptr(dos_get_"+seg+"(),offset));";
    const f=compileV2Fragment(src,c);
    assert(hex(f).includes(prefix+directCallHex(0x100)), f.asm);
    sim(src,c,{regArgs:{bx:0x89ab},externs:[stub(far,s=>{
      assert.equal(s.readStack16(0),0x89ab);
      assert.equal(s.readStack16(2),selector);
    })]},setup);
  }
});

test("typed near DS-pointer in AX widens with its actual segment",()=>{
  const c=contract({regBindings:[{...word("ptr","ax"),type:makePtrType(UINT16_TYPE,false,"ds")}],
    rawRegisterImports:["ptr"],rawEntryInputs:["al","ah"],rawLiveOut:{fallthrough:[]},scratchRegs:["bx","cx","dx","si","di"]});
  expectArg("farp((void __far *)ptr);","1e50",[0x789a,0x2000],c,"",{regArgs:{ax:0x789a}});
  // DS is ABI-stable during the offset expression in Sprint 8; ES is
  // not, so a nested call cannot be evaluated as a deferred ES argument.
  for(const source of ["farp(dos_make_far_ptr(dos_get_ds()));","farp(dos_make_far_ptr(dos_get_es(),inner(g)));"])
    assert.throws(()=>compileV2Fragment(source,c),/exact argument count|scalar word segment and offset/);
});

test("far-pointer member is passed as an adjacent ES word pair",()=>{
  const c=contract(), source="farp(p->next);";
  const f=compileV2Fragment(source,c);
  assert.equal(hex(f),"c45efa26ff770e26ff770c"+directCallHex(0x100)+"83c404",f.asm);
  sim(source,c,{farSegs:new Map([[0x5000,new Map([[0x10c,0x78],[0x10d,0x56],[0x10e,0x00],[0x10f,0x60]])]]),
    externs:[stub(far,s=>{assert.equal(s.readStack16(0),0x5678);assert.equal(s.readStack16(2),0x6000);})]},
    "mov word [bp-6],0x100\nmov word [bp-4],0x5000");
});

test("signed word-to-long argument uses CWD, not a zero high word",()=>{
  for (const x of [0,1,0x7fff,0x8000,0xffff])
    expectArg("widep((int32_t)x);","8b46fe995250",[x,x&0x8000?0xffff:0],contract(),`mov word [bp-2],${x}`,{},signedWide);
});

test("prototyped byte stack slots leave AH untouched; true word args still extend",()=>{
  const c=contract();
  for (const [which,src,disp] of [[byte,"bytep(b);","f9"],[signedByte,"sbytep(sb);","f8"]] as const) {
    const f=compileV2Fragment(src,c);
    assert.equal(hex(f),"8a46"+disp+"50"+directCallHex((which.target as {off:number}).off)+"83c402",f.asm);
    for (const b of [0,0x7f,0x80,0xff]) {
      sim(src,c,{regArgs:{ax:0xa500},externs:[stub(which,s=>{
        assert.equal(s.readStack16(0),0xa500|b,"AH is padding and must not be materialized");
      })]},`mov byte [bp${disp==="f9"?"-7":"-8"}],${b}`);
    }
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,calls:c.calls!.map(call=>call===which?{...call,paramTypes:[INT16_TYPE]}:call)}));
    const unmarked=f.mir.map(block=>({...block,insts:block.insts.map(i=>i.byteArgumentPush?{...i,byteArgumentPush:undefined}:i)}));
    assert.throws(()=>verifyFragmentMir(unmarked,c));
  }
  const promoted=compileV2Fragment("wordp(sb);",c);
  assert.match(promoted.asm,/cbw/);
  sim("wordp(sb);",c,{externs:[stub(signedWord,s=>assert.equal(s.readStack16(0),0xff80))]},"mov byte [bp-8],0x80");
});

test("indexed byte arguments preserve the high byte and mixed widths preserve stack slots",()=>{
  const c=contract({regBindings:[word("base","bx","inout")],scratchRegs:["ax","cx","dx","si","di"]});
  const indexed="bytep(dos_ds_load8((uint16_t)(base+4)));";
  const f=compileV2Fragment(indexed,c);
  // BX is a live import; a save/restore can surround the call, but the byte
  // load and push must be adjacent, with no high-byte materialization.
  assert(hex(f).includes("8a470450"+directCallHex(0x200)),f.asm);
  const run=sim(indexed,c,{regArgs:{ax:0x7e00,bx:0x410},dsInit:new Map([[0x414,0xa2]]),
    externs:[stub(byte,s=>assert.equal(s.readStack16(0),0x7ea2))]});
  assert.equal(run.regs.bx,0x410);
  const mixed=callee("mixed",0x480,[INT8_TYPE,INT32_TYPE,farVoid,UINT16_TYPE]);
  const cm=contract({calls:[mixed]});
  const source="mixed(sb,(int32_t)x,(void __far *)&g,g2);";
  for(const x of [0,1,0x8000,0xffff]){
    sim(source,cm,{dsWords:new Map([[0x83a2,0x789a]]),externs:[stub(mixed,s=>{
      assert.equal(s.readStack16(0)&255,0x80);
      assert.deepEqual([2,4,6,8,10].map(o=>s.readStack16(o)),[x,x&0x8000?65535:0,0x83a4,0x2000,0x789a]);
    })]},"mov byte [bp-8],0x80\nmov word [bp-2],"+x);
  }
});

test("direct and nested memory arguments remain right-to-left",()=>{
  const c=contract(), direct=compileV2Fragment("multiple(g,g2);",c);
  assert.equal(hex(direct),"ff36a283ff36a483"+directCallHex(0x380)+"83c404",direct.asm);
  sim("multiple(g,g2);",c,{dsWords:new Map([[0x83a4,11],[0x83a2,19]]),externs:[stub(multiple,s=>{
    assert.deepEqual([s.readStack16(0),s.readStack16(2)],[11,19]);
  })]});
  const seen:number[]=[];
  sim("multiple(inner(g),inner(g2));",c,{dsWords:new Map([[0x83a4,11],[0x83a2,19]]),externs:[
    stub(inner,s=>{const n=s.readStack16(0);seen.push(n);return n+10;}),
    stub(multiple,s=>{assert.deepEqual([s.readStack16(0),s.readStack16(2)],[21,29]);})
  ]});
  assert.deepEqual(seen,[19,11]);
});

test("conditional stack argument evaluates only the selected arm and preserves earlier pushes",()=>{
  const c=contract(), src="multiple(x ? inner(g) : inner(g2), g);";
  for (const flag of [0,1]) {
    let calls=0;
    sim(src,c,{dsWords:new Map([[0x83a4,11],[0x83a2,19]]),externs:[
      stub(inner,s=>{calls++;assert.equal(s.readStack16(0),flag?11:19);return 37;}),
      stub(multiple,s=>assert.deepEqual([s.readStack16(0),s.readStack16(2)],[37,11])),
    ]},`mov word [bp-2],${flag}`);
    assert.equal(calls,1);
  }
});

test("padded outer argument survives nested conditional calls and caller cleanup",()=>{
  const outer=callee("outer",0x500,[UINT16_TYPE,UINT8_TYPE]);
  const c=contract({calls:[outer,inner]});
  const src="outer(x ? inner(g) : inner(g2), b);";
  const f=compileV2Fragment(src,c);
  assert(f.mir.flatMap(block=>block.insts).some(i=>i.byteArgumentPush));
  for(const x of [0,1]){
    let innerCalls=0;
    sim(src,c,{regArgs:{ax:0x9900},dsWords:new Map([[0x83a4,33],[0x83a2,77]]),externs:[
      stub(inner,s=>{innerCalls++;assert.equal(s.readStack16(0),x?33:77);return 42;}),
      stub(outer,s=>{assert.equal(s.readStack16(0),42);assert.equal(s.readStack16(2),0x99f0);}),
    ]},"mov byte [bp-7],0xf0\nmov word [bp-2],"+x);
    assert.equal(innerCalls,1);
  }
});

test("chained LES uses ES override and captures the loaded segment in AX",()=>{
  const c=contract({regBindings:[word("offset","bx"),word("segment","ax")],scratchRegs:["cx","dx","si","di"]});
  const source="offset=dos_load_es_offset(p);offset=dos_load_es_offset(p->next);segment=dos_get_es();";
  const f=compileV2Fragment(source,c);
  assert.equal(hex(f),"c45efa26c45f0c8cc0",f.asm);
  const run=sim(source,c,{farSegs:new Map([[0x5000,new Map([[0x10c,0x78],[0x10d,0x56],[0x10e,0x00],[0x10f,0x60]])]])},
    "mov word [bp-6],0x100\nmov word [bp-4],0x5000");
  assert.equal(run.regs.bx,0x5678);assert.equal(run.ax,0x6000);
  assert.throws(()=>verifyFragmentMir(f.mir,{...c,frameBindings:c.frameBindings!.filter(b=>b.name!=="p")}));
});

test("LES can target SI or DI with the same four-byte typed frame source",()=>{
  for (const [reg,modrm] of [["si","76"],["di","7e"]] as const) {
    const c=contract({regBindings:[word("offset",reg),word("segment","ax")],scratchRegs:["bx","cx","dx"]});
    const source="offset=dos_load_es_offset(p);segment=dos_get_es();";
    assert.equal(hex(compileV2Fragment(source,c)),"c4"+modrm+"fa8cc0");
    const run=sim(source,c,{},"mov word [bp-6],0x4321\nmov word [bp-4],0x5000","mov dx,"+reg);
    assert.equal(run.ax,0x5000);assert.equal(run.dx,0x4321);
  }
});

test("ES register-source RMW, byte mask, and indexed load use exact EA",()=>{
  const c=contract({regBindings:[word("offset","bx"),word("v","ax"),word("second","cx"),word("index","si")],scratchRegs:["dx","di"]});
  const source=`offset=dos_load_es_offset(p);
    dos_es_store16((uint16_t)(offset+0x14),(uint16_t)(dos_es_load16((uint16_t)(offset+0x14)) + v));
    dos_es_store16((uint16_t)(offset+0x26),(uint16_t)(dos_es_load16((uint16_t)(offset+0x26)) + second));
    dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load8((uint16_t)offset) & 0xfe));
    second=dos_es_load16((uint16_t)(offset+index+0x152));`;
  const f=compileV2Fragment(source,c);
  assert.equal(hex(f),"c45efa2601471426014f26268027fe268b885201",f.asm);
  const mem=new Map([[0xff,0xa5],[0x100,0xff],[0x101,0x5a],[0x114,0xff],[0x115,0xff],[0x126,0xff],[0x127,0x7f],
    [0x254,0x34],[0x255,0x12]]);
  const run=sim(source,c,{regArgs:{ax:2,cx:3},farSegs:new Map([[0x5000,mem]])},
    "mov word [bp-6],0x100\nmov word [bp-4],0x5000\nmov si,2");
  const out=run.farSegs.get(0x5000)!;
  assert.deepEqual([...out.slice(0xff,0x102)],[0xa5,0xfe,0x5a]);
  assert.deepEqual([...out.slice(0x114,0x116)],[1,0]);
  assert.deepEqual([...out.slice(0x126,0x128)],[2,0x80]);
  assert.equal(run.regs.cx,0x1234);assert.equal(run.ax,2);
  assert.throws(()=>verifyFragmentMir(f.mir,{...c,memoryContract:"unspecified"}));
  assert.throws(()=>compileV2Fragment(source.replace("offset+index+0x152","offset+v+0x152"),c),/indexed address/);
  // A changed load EA must never fold to the destination RMW.
  const different=compileV2Fragment("dos_es_store16((uint16_t)(offset+2),(uint16_t)(dos_es_load16((uint16_t)offset)+v));",c);
  assert(!different.mir.flatMap(b=>b.insts).some(i=>i.op==="add"&&i.operands[0]?.kind==="mem"));
});

test("typed far RMW accepts segment reuse only with a proven matching pointer",()=>{
  const c=contract({regBindings:[word("offset","bx"),word("v","ax")],scratchRegs:["cx","dx","si","di"],
    structs:[{name:"Record",size:40,fields:[{name:"count",offset:0x14,type:UINT16_TYPE},{name:"mask",offset:0,type:UINT8_TYPE}]}]});
  for(const [expr,hexExpected,delta,data,expected] of [
    ["p->count += v;","26014714",0x14,[0xff,0xff],[2,0]],
    ["p->mask &= 0xfe;","268027fe",0,[0xff,0x5a],[0xfe,0x5a]]
  ] as const) {
    const source="offset=dos_load_es_offset(p); /* @casm seg=reuse */ "+expr;
    assert.equal(hex(compileV2Fragment(source,c)),"c45efa"+hexExpected);
    const run=sim(source,c,{regArgs:{ax:3},farSegs:new Map([[0x5000,new Map([[0x100+delta,data[0]],[0x101+delta,data[1]]])]])},
      "mov word [bp-6],0x100\nmov word [bp-4],0x5000");
    assert.deepEqual([...run.farSegs.get(0x5000)!.slice(0x100+delta,0x102+delta)],expected);
    assert.throws(()=>compileV2Fragment("/* @casm seg=reuse */ "+expr,c),/reuse is not proven/);
    assert.throws(()=>compileV2Fragment(source.replace("/*","dos_set_es(0x6000); /*"),c),/reuse is not proven/);
  }
});

function whole(source: string, type: V2Type) {
  return compileV2(source,{defaultRegDir:"r",globals:[{name:"g",address:512,type:UINT8_TYPE}],
    externs:[{name:"worker",asmTarget:"0x100",params:[{name:"arg",type}],returnType:INT16_TYPE,
      convention:"far-caller",sameSegmentFar:true}]});
}
test("whole body prototyped byte arguments skip dead AH padding for indexed, frame, global sources",()=>{
  for(const [source,type,args,dsInit,expectedHex] of [
    ["int f(uint8_t *p){return worker(p[5]);}",UINT8_TYPE,[0x200],new Map([[0x205,0x80]]),"558bec8b5e048a4705500ee8f2008be55dc3"],
    ["int f(int8_t *p){return worker(p[5]);}",INT8_TYPE,[0x200],new Map([[0x205,0x80]]),"558bec8b5e048a4705500ee8f2008be55dc3"],
    ["int f(uint8_t x){return worker(x);}",UINT8_TYPE,[0xcd80],new Map<number,number>(),"558bec8a4604500ee8f5008be55dc3"],
    ["int f(void){return worker(g);}",UINT8_TYPE,[],new Map([[512,0x80]]),"558beca00002500ee8f5008be55dc3"],
  ] as const){
    const f=whole(source,type);
    assert.equal(Buffer.from(f.bytes).toString("hex"),expectedHex,f.asm);
    for(const high of [0,0x5a00,0xff00]) {
      const run=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:args,dsInit,regArgs:{ax:high},externs:[
        {address:0x100,convention:"far-caller",stackBytes:2,fn:s=>{assert.equal(s.readStack16(0),high|0x80);return 42;}}
      ]});
      assert.equal(run.ax,42);
    }
  }
  const f=whole("int f(int8_t *p){return worker(p[5]);}",INT16_TYPE);
  assert.match(f.asm,/cbw/);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x200],dsInit:new Map([[0x205,0x80]]),externs:[
    {address:0x100,convention:"far-caller",stackBytes:2,fn:s=>s.readStack16(0)}
  ]}).ax,0xff80);
});

test("whole body typed far and signed-wide arguments retain exact physical slot order",()=>{
  for(const [source,type,args,expectedHex] of [
    ["int f(void){uint8_t a[80]; return worker((void far*)a);}",farVoid,[],"558bec83ec508d46b016500ee8f1008be55dc3"],
    ["int f(void){return worker((void far*)&g);}",farVoid,[],"558bec1e6800020ee8f5008be55dc3"],
    ["int f(void far *p){return worker(p);}",farVoid,[0x89ab,0x5000],"558becff7606ff76040ee8f3008be55dc3"],
    ["int f(int16_t far *p){return worker((void far*)p);}",farVoid,[0x89ab,0x5000],"558becff7606ff76040ee8f3008be55dc3"],
    ["int f(int x){return worker((int32_t)x);}",INT32_TYPE,[0x8000],"558bec8b46049952500ee8f3008be55dc3"],
  ] as const){
    const f=whole(source,type);
    assert.equal(Buffer.from(f.bytes).toString("hex"),expectedHex,f.asm);
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:args,externs:[
      {address:0x100,convention:"far-caller",stackBytes:4,fn:s=>{
        const expected = source.includes("a[80]") ? [(s.regs.bp-80)&65535,0x3000] :
          source.includes("&g") ? [512,0x2000] : type === INT32_TYPE ? [0x8000,0xffff] : [0x89ab,0x5000];
        assert.deepEqual([s.readStack16(0),s.readStack16(2)],expected);return 21;
      }}
    ]}).ax,21);
  }
});

test("unprototyped C89 byte arguments receive default word promotion",()=>{
  const f=compileV2("int f(int8_t *p){return worker(p[5]);}",{defaultRegDir:"r",externs:[
    {name:"worker",asmTarget:"0x100",params:[],unprototyped:true,returnType:INT16_TYPE,
      convention:"far-caller",sameSegmentFar:true}
  ]});
  assert.match(f.asm,/cbw/);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x200],dsInit:new Map([[0x205,0x80]]),externs:[
    {address:0x100,convention:"far-caller",stackBytes:2,fn:s=>s.readStack16(0)}
  ]}).ax,0xff80);
  const untyped={...signedByte,paramTypes:undefined,unprototyped:true};
  const c=contract({calls:[untyped]});
  const ff=compileV2Fragment("sbytep(sb);",c);
  assert.match(ff.asm,/cbw/);
  assert(!ff.mir.flatMap(b=>b.insts).some(i=>i.byteArgumentPush));
  sim("sbytep(sb);",c,{externs:[stub(untyped,s=>assert.equal(s.readStack16(0),0xff80))]},"mov byte [bp-8],0x80");
});

console.log(`Sprint 7 calls and segments: ${passed} passed, ${failed} failed`);
if(failed) process.exitCode=1;
