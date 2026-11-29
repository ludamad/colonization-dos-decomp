// Differential execution of selected MIR as assembled x86-16 bytes, against
// independent byte-array reference semantics and the original load image.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { existsSync, readFileSync, readdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { assemble } from "../lib/assemble.ts";
import { compileCrtStringOp, recognizeCrtStringOp, verifyCrtStringBlocks, type CrtStringCompilation,
  type CrtStringDomain, type CrtStringKind } from "../lib/v2/crt_string_ops.ts";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { runX86_16 } from "./v2_x86_sim.ts";
import { callLayout, type CallConvention } from "../lib/call-layout.ts";
import type { MirInst } from "../lib/v2/ir.ts";

const root = fileURLToPath(new URL("../../..", import.meta.url));
const directory = resolve(root,"src/routines");
const domain: CrtStringDomain = {
  entryDfClear:true, nonvolatile:true, validExtents:true, indexing:"segment",
  scanReadable:true, disjoint:true,
};
const imagePath = [resolve(root,"out/VICEROY.bin"),resolve(root,"tools/image_cache/viceroy_image.bin")].find(existsSync);
assert(imagePath,"missing original VICEROY load image");
const image = readFileSync(imagePath);
assert.equal(image.length,123493);
assert.equal(createHash("sha256").update(image).digest("hex"),"cf1ffb2204272407e48af452b0260aea55b3286cc6018e3bee572df348583adf");
console.log("Original image:",imagePath);

interface Item {
  name:string; source:string; convention:CallConvention; compiled:CrtStringCompilation;
  domain:CrtStringDomain;
}
const items: Item[]=[];
let exact=0, sourceCount=0, assemblyOnly=0;
const fixtureBodies: {item:Item; body:string; params:string; returnType:string}[]=[];
let originalBoundedAppend: Uint8Array | undefined;
function add(name:string,source:string,proof:CrtStringDomain,convention:CallConvention="far-caller"):Item {
  const compiled=compileCrtStringOp(source,{domain:proof,convention});
  assert(compiled, name+" not recognized");
  const item={name,source,convention,compiled,domain:proof};
  items.push(item);return item;
}
const family=/^crt_(?:str(?!eam)|far_|mem|file_error_check)/;
const routineSources=readdirSync(directory).filter(f=>family.test(f)&&f.endsWith(".casm")).sort()
  .map(file=>readFileSync(resolve(directory,file),"utf8"));
for(const [file,name] of [
  ["crt_lmul.casm","crt_lmul"],
  ["crt_dos_delete_and_find.casm","crt_signed_long_divide"],
  ["crt_atol.casm","crt_atol"],
]){
  const functions=readFileSync(resolve(directory,file),"utf8").match(/<func>[\s\S]*?<\/func>/g)??[];
  const matches=functions.filter(text=>text.includes(`<name>${name}</name>`));
  assert.equal(matches.length,1,`expected one ${name} in ${file}`);
  routineSources.push(matches[0]);
}
for(const text of routineSources){
  const tag=(name:string)=>new RegExp(`<${name}>\\s*([\\s\\S]*?)\\s*<\\/${name}>`).exec(text)?.[1];
  const name=tag("name")!;
  const rawBody=tag("c");
  const body=rawBody?.replace(/^\s*\/\*\s*@casm-backend\s+v2\s*\*\//, "");
  if(!body || !rawBody?.trimStart().startsWith("/* @casm-backend v2 */")){
    // A newly lifted partial island is not a complete string routine.
    // This one still has an independent, exact framed semantic twin below.
    assert.equal(name,"crt_far_stricmp");
    console.log(`  ${name}: mixed body (not a complete AST input)`);assemblyOnly++;continue;
  }
  const source=`${tag("return-type")} arbitrary_name(${tag("params")}) { ${body} }`;
  const shape=recognizeCrtStringOp(parseV2Function(source).func,{domain});
  assert(shape,name+" not recognized structurally");
  const proof:CrtStringDomain={...domain,indexing:shape.far&&(shape.kind==="memcpy"||shape.kind==="memset")?"huge-linear":"segment"};
  const item=add(name,source,proof,(tag("call-convention")??"far-caller") as CallConvention);
  fixtureBodies.push({item,body,params:tag("params")!,returnType:tag("return-type")!});
  sourceCount++;
  const addr=Number(tag("addr")),size=Number(tag("size"));
  const original=image.subarray(addr,addr+size);
  const match=original.equals(Buffer.from(item.compiled.bytes));
  if(match)exact++;
  console.log(`  ${name}: ${item.compiled.kind}${item.compiled.huge?"/huge":item.compiled.far?"/far":"/near"} ${match?"EXACT":`different (${item.compiled.bytes.length}/${size} bytes)`}`);
  if(!match && process.env.CRT_SHOW_DIFF){
    console.log(" original",original.toString("hex"),"\n emitted ",Buffer.from(item.compiled.bytes).toString("hex"),"\n",item.compiled.asm);
  }
  assert(match,name+" byte identity regression");
  assert(rawBody!.trimStart().startsWith("/* @casm-backend v2 */"),name+" not migrated");
  if(item.compiled.kind==="strncat")originalBoundedAppend=original;
}

// Exercise the actual <func>/<c> bridge, not merely the standalone selector.
// Give every routine an unrelated name, and compile the same AST with and
// without legacy lowering comments. Identical bytes imply the oracle vectors
// below cover both bridge variants as well, including the lifted strncat
// destination-end contract.
const work=mkdtempSync(resolve(tmpdir(),"crt-v2-bridge-"));
try {
  for(const strip of [false,true]) {
    let addr=0;
    const input=fixtureBodies.map(({item,body,params,returnType},i)=>{
      const text=`<func>
<name>anonymous_fixture_${i}</name>
<addr>0x${addr.toString(16)}</addr>
<size>${item.compiled.bytes.length}</size>
<params>${params}</params>
<return-type>${returnType}</return-type>
<call-convention>${item.convention}</call-convention>
<c>
/* @casm-backend v2 */
${strip?body.replace(/\/\/[^\r\n]*|\/\*[\s\S]*?\*\//g,""):body}
</c>
</func>`;
      addr+=item.compiled.bytes.length;
      return text;
    }).join("\n");
    const path=resolve(work,"fixture.casm"), output=resolve(work,"fixture.bin"), artifacts=resolve(work,strip?"stripped":"hinted");
    writeFileSync(path,input);
    execFileSync(process.execPath,["--experimental-strip-types",resolve(root,"tools/casm/casm.ts"),path,"-o",output,"--artifacts",artifacts,"--quiet"],{cwd:work,stdio:"pipe"});
    assert.deepEqual(readFileSync(output),Buffer.concat(fixtureBodies.map(({item})=>Buffer.from(item.compiled.bytes))),"bridge emitted different CRT bytes");
    const fragments=JSON.parse(readFileSync(resolve(artifacts,"index.json"),"utf8"))["casm-c-fragment"];
    assert.equal(fragments.length,fixtureBodies.length);
    for(const [i,fragment] of fragments.entries()){
      assert.equal(fragment.func,`anonymous_fixture_${i}`);
      assert.equal(fragment.backend,"v2");
      assert.equal(fragment.compat,"byte-exact-lowering");
    }
  }
} finally { rmSync(work,{recursive:true,force:true}); }
console.log(`  bridge: ${fixtureBodies.length} renamed idioms, with and without hints, identical MIR bytes and v2 artifacts`);

// Independently demonstrate why exact strncat requires its destination-end
// contract: REPNE with CX=0
// leaves DEC DI's ZF set, causing the old copy length to underflow.
assert(originalBoundedAppend);
const legacyZero=runX86_16({bytes:originalBoundedAppend,convention:"far-caller",stackArgs:[0,0x301,0],dsInit:new Map([[0,0],[0x301,65],[0x302,0]])});
assert.equal(legacyZero.ds[0],65,"expected original strncat's zero-count divergence");

// Synthetic twins not present as complete C bodies, and alternate ABI/domain
// choices. Source names bear no relation to the selected operation.
function variant(kind:CrtStringKind,far:boolean,name:string, proof=domain, convention:CallConvention="far-caller"){
  const base=items.find(x=>x.compiled.kind===kind&&!x.compiled.far)!;
  return add(name,far?base.source.replace(/uint8_t\s*\*/g,"uint8_t far *"):base.source,proof,convention);
}
const farIcmp=variant("stricmp",true,"synthetic_far_icmp");
variant("strnicmp",true,"synthetic_far_nicmp");
variant("strncat",true,"synthetic_far_ncat");
const guardedNcat=variant("strncat",false,"near_guarded_ncat",{...domain,destinationEnd:"may-be-zero"});
assert(!Buffer.from(guardedNcat.compiled.bytes).equals(originalBoundedAppend));
const exactNcat=variant("strncat",false,"near_nonzero_end_ncat",{...domain,destinationEnd:"nonzero"});
assert.deepEqual(Buffer.from(exactNcat.compiled.bytes),originalBoundedAppend);
variant("strlwr",true,"synthetic_far_lower");
variant("memcpy",true,"synthetic_far_segment_copy");
variant("memset",true,"synthetic_far_segment_fill");
const overlapNear=variant("memcpy",false,"near_forward_overlap",{...domain,disjoint:false},"near-caller");
const overlapFar=variant("memcpy",true,"far_forward_overlap",{...domain,disjoint:false},"far-callee");
variant("strlen",false,"near_callee_length",domain,"near-callee");

// Assembly-only _fstricmp has a preceding padding byte; independently compare
// its semantic twin at the actual framed entry (exclude that byte).
const farIcmpText=readFileSync(resolve(directory,"crt_far_stricmp.casm"),"utf8");
const farIcmpAddr=Number(/<addr>(.*?)<\/addr>/.exec(farIcmpText)![1]);
const farIcmpSize=Number(/<size>(.*?)<\/size>/.exec(farIcmpText)![1]);
const farIcmpMatch=image.subarray(farIcmpAddr+1,farIcmpAddr+farIcmpSize).equals(Buffer.from(farIcmp.compiled.bytes));
console.log("  crt_far_stricmp semantic twin, excluding leading padding:",farIcmpMatch?"EXACT":"different");
assert(farIcmpMatch,"far case-insensitive comparison entry byte identity regression");

type Pointer={seg:number;off:number};
type Vector={a:number[]; b?:number[]; n?:number; ch?:number; value?:number; off?:number; sourceOff?:number; alias?:boolean};
const DS=0x2000, A=0x4000, B=0x6000;
const nul=(a:number[])=>{const i=a.indexOf(0);assert(i>=0,"unbounded oracle missing NUL");return i;};
const lower=(x:number)=>x>=65&&x<=90?x+32:x;
const upper=(x:number)=>x>=97&&x<=122?x-32:x;
let vectors=0, divideExceptions=0;
const longBits=(value:bigint)=>BigInt.asUintN(32,value);
const longWords=(value:bigint):[number,number]=>{
  const bits=longBits(value);
  return [Number(bits&0xffffn),Number(bits>>16n)];
};
function checkLongResult(result:{ax:number;dx:number},expected:bigint,message:string){
  const [lo,hi]=longWords(expected);
  assert.equal(result.ax,lo,message+" AX");
  assert.equal(result.dx,hi,message+" DX");
}

// A caller independently observes DS and both words of a long return value.
// The simulator also checks the callee's preserved registers and stack balance.
function abiProbe(item:Item,args:number[],dsInit?:ReadonlyMap<number,number>,farSegs?:ReadonlyMap<number,ReadonlyMap<number,number>>){
  const near=item.convention.startsWith("near");
  const cleanup=item.convention.endsWith("callee");
  const wrapper=[
    "wrapper:","push bp","mov bp,sp",
    ...args.map((_,i)=>`push word [bp+${4+2*(args.length-1-i)}]`),
    ...(near?[]:["push cs"]), "call callee",
    ...(cleanup?[]:[`add sp,${args.length*2}`]),
    "mov bx,ds","pop bp","ret","callee:",
    ...Array.from(item.compiled.bytes,x=>"db "+x)
  ].join("\n");
  return runX86_16({bytes:assemble(wrapper,"crt_abi_probe").bytes,convention:"near-caller",stackArgs:args,dsInit,farSegs});
}

function executeLong(item:Item,left:bigint,right:bigint){
  const args=[...longWords(left),...longWords(right)];
  const expected=item.compiled.kind==="lmul"?left*right:left/right;
  const message=`${item.name} ${left}, ${right}`;
  const dsInit=new Map([[0,0x12],[0x1234,0x56],[0xffff,0xa5]]);
  const expectedMemory=new Uint8Array(65536);
  for(const [addr,value] of dsInit)expectedMemory[addr]=value;
  const direct=runX86_16({bytes:item.compiled.bytes,convention:item.convention,stackArgs:args,dsInit});
  const wrapped=abiProbe(item,args,dsInit);
  for(const result of [direct,wrapped]){
    checkLongResult(result,expected,message);
    assert.deepEqual(result.ds,expectedMemory,message+" DS contents");
    assert.equal(result.flags.df,false,message+" DF");
  }
  assert.equal(wrapped.regs.bx,DS,message+" DS not preserved");
  vectors++;
}

function execute(item:Item,v:Vector){
  const {kind,far,huge,bytes}=item.compiled;
  const pa:Pointer={seg:far?A:DS,off:v.off??0x101};
  const pb:Pointer={seg:far?(v.alias?A:B):DS,off:v.sourceOff??0x301};
  const initial=new Map<number,Map<number,number>>();
  const expected=new Map<number,Map<number,number>>();
  function position(p:Pointer,i:number):[number,number]{
    const offset=p.off+i;
    return [p.seg+(huge?Math.floor(offset/65536)*0x1000:0),offset&65535];
  }
  function put(map:Map<number,Map<number,number>>,p:Pointer,i:number,val:number){
    const [seg,off]=position(p,i);
    if(!map.has(seg))map.set(seg,new Map());
    map.get(seg)!.set(off,val&255);
  }
  function get(map:Map<number,Map<number,number>>,p:Pointer,i:number){
    const [seg,off]=position(p,i);
    return map.get(seg)?.get(off)??0;
  }
  // Initialize whole tested windows including a guard past every legitimate
  // write, and ensure even zero-count far inputs name an allocated segment.
  for(const [p,values] of [[pa,v.a],[pb,v.b??[]]] as const){
    const extent=Math.max(values.length,p===pa?((v.n??0)+v.a.length+3):0,1);
    for(let i=0;i<extent;i++){
      if(!huge && p.off+i>65535)break;
      put(initial,p,i,values[i]??0x7e);
    }
  }
  for(const [seg,bytes] of initial)expected.set(seg,new Map(bytes));
  const read=(p:Pointer,i:number)=>get(expected,p,i);
  const write=(p:Pointer,i:number,x:number)=>put(expected,p,i,x);
  const argv=(p:Pointer)=>far?[p.off,p.seg]:[p.off];
  const args=argv(pa);
  let expAx=pa.off,expDx=far?pa.seg:undefined as number|undefined;
  const n=v.n??0;
  switch(kind){
    case "atol": {
      // Only space/tab are skipped by this CRT contract, and at most one
      // sign is consumed. BigInt parses the decimal magnitude exactly even
      // when the target's unsigned accumulator wraps more than once.
      const text=String.fromCharCode(...v.a.slice(0,nul(v.a)));
      const [,sign,digits]=/^[ \t]*([+-]?)([0-9]*)/.exec(text)!;
      const magnitude=BigInt(digits||"0");
      [expAx,expDx]=longWords(sign==="-"?-magnitude:magnitude);
      break;
    }
    case "strlen":expAx=nul(v.a);expDx=undefined;break;
    case "strchr":case "strrchr":{
      args.push(v.ch??0);
      const str=v.a.slice(0,nul(v.a)+1), wanted=(v.ch??0)&255;
      const i=kind==="strchr"?str.indexOf(wanted):str.lastIndexOf(wanted);
      expAx=i<0?0:pa.off+i;expDx=far?(i<0?0:pa.seg):undefined;break;
    }
    case "strupr":case "strlwr":
      for(let i=0;i<nul(v.a);i++)write(pa,i,(kind==="strupr"?upper:lower)(v.a[i]));
      break;
    case "memcpy":
      args.push(...argv(pb),n);
      for(let i=0;i<n;i++)write(pa,i,read(pb,i));  // forward loop, including aliases
      break;
    case "memset":
      args.push(v.value??0,n);
      for(let i=0;i<n;i++)write(pa,i,v.value??0);
      break;
    case "strcpy":case "strcat":case "strncpy":case "strncat":{
      args.push(...argv(pb));
      const limited=kind==="strncpy"||kind==="strncat";
      if(limited)args.push(n);
      const start=kind==="strcat"||kind==="strncat"?nul(v.a):0;
      const src=v.b!;
      const stop=src.indexOf(0);
      if(kind==="strncpy"){
        for(let i=0;i<n;i++)write(pa,i,stop>=0&&i>=stop?0:src[i]);
      }else{
        const amount=limited?Math.min(n,stop<0?n:stop):nul(src);
        for(let i=0;i<amount;i++)write(pa,start+i,src[i]);
        write(pa,start+amount,0);
      }
      break;
    }
    case "strcmp":case "strncmp":case "stricmp":case "strnicmp":{
      args.push(...argv(pb));
      const limited=kind==="strncmp"||kind==="strnicmp",folded=kind==="stricmp"||kind==="strnicmp";
      if(limited)args.push(n);
      expAx=0;expDx=undefined;
      for(let i=0;i<(limited?n:Math.max(v.a.length,v.b!.length));i++){
        let a=read(pa,i),b=read(pb,i);
        if(folded){a=lower(a);b=lower(b);}
        if(a!==b){expAx=a<b?65535:1;break;}
        if(a===0)break;
      }
      break;
    }
  }
  const farSegs=new Map([...initial].filter(([seg])=>seg!==DS));
  // A segment reached only by writes still needs to be present in the sim.
  for(const seg of expected.keys())if(seg!==DS&&!farSegs.has(seg))farSegs.set(seg,new Map());
  const result=runX86_16({bytes,convention:item.convention,stackArgs:args,dsInit:initial.get(DS),farSegs});
  const message=item.name+" "+JSON.stringify(v);
  assert.equal(result.ax,expAx&65535,message+" AX");
  if(expDx!==undefined)assert.equal(result.dx,expDx,message+" DX");
  assert.equal(result.flags.df,false,message+" DF");
  for(const [seg,values] of expected){
    const actual=seg===DS?result.ds:result.farSegs.get(seg)!;
    assert(actual,message+" segment missing");
    const expectedMemory=new Uint8Array(65536);
    for(const [off,value] of values)expectedMemory[off]=value;
    assert.deepEqual(actual,expectedMemory,message+" memory "+seg.toString(16));
  }
  // Execute the same bytes in a caller that observes DS after the call. The
  // callee gets exactly the same stack layout, and AX/DX are left intact.
  const observed=abiProbe(item,args,initial.get(DS),farSegs);
  assert.equal(observed.regs.bx,DS,message+" DS not preserved");
  assert.equal(observed.ax,expAx&65535,message+" wrapped AX");
  if(expDx!==undefined)assert.equal(observed.dx,expDx,message+" wrapped DX");
  assert.equal(observed.flags.df,false,message+" wrapped DF");
  vectors++;
}

const strings=[[0],[65,0],[97,98,0],[65,98,90,122,91,96,123,128,255,0],[97,98,97,0]];
for(const item of items){
  const {kind,huge}=item.compiled;
  if(item===overlapNear||item===overlapFar){
    for(const [off,sourceOff] of [[0x402,0x401],[0x401,0x402],[0x401,0x401]])
      execute(item,{a:[11,12,13,14,15],b:[21,22,23,24,25],n:5,off,sourceOff,alias:true});
    continue;
  }
  switch(kind){
    case "lmul": {
      // Small products, both high-word paths, signed bit patterns, and
      // modulo-2^32 overflow, with exact arithmetic outside JavaScript Number.
      const factors=[0n,1n,-1n,2n,-2n,0x7fffn,0x8000n,0xffffn,0x10000n,
        0x10001n,0x12345678n,0x7fffffffn,-0x80000000n,0xffffffffn];
      for(const a of factors)for(const b of factors)executeLong(item,a,b);
      console.log(`  ${item.name}: ${factors.length**2} long multiplication oracle vectors`);
      break;
    }
    case "ldiv": {
      // Sign combinations, truncation toward zero, narrow and wide divisor
      // paths, and divisors smaller/larger than the magnitude of the dividend.
      const values=[0n,1n,-1n,2n,-2n,7n,-7n,0xffffn,-0xffffn,0x10000n,-0x10000n,
        0x10001n,-0x10001n,0x12345678n,-0x12345678n,0x7fffffffn,-0x80000000n];
      const start=vectors;
      for(const a of values)for(const b of values){
        // Signed C division has no defined result for these two cases.
        if(b===0n || (a===-0x80000000n && b===-1n))continue;
        executeLong(item,a,b);
      }
      // This pair is outside the signed C result domain. Check the legacy
      // machine-code result separately: its magnitude quotient wraps to the
      // INT32_MIN bit pattern, rather than raising a hardware DIV exception.
      executeLong(item,-0x80000000n,-1n);
      // Division by zero reaches a hardware DIV exception in this lowering.
      for(const a of [0n,1n,-1n,0x7fffffffn,-0x80000000n]){
        assert.throws(()=>runX86_16({bytes:item.compiled.bytes,convention:item.convention,
          stackArgs:[...longWords(a),0,0]}),/divide by zero/);
        divideExceptions++;
      }
      console.log(`  ${item.name}: ${vectors-start} long division oracle vectors (including legacy overflow), ${divideExceptions} divide-by-zero exceptions`);
      break;
    }
    case "atol": {
      const start=vectors;
      for(const text of ["","0","-0","+0","42","-42","+42","0000012","  \t-123",
        "\t  +007","   ","\t","+","-"," - ","++12","--12","+-12","-+12","+ 9",
        "\n42","\r42","\v42","12x34","12 34","12.5","0x10","abc","9\0ignored",
        "2147483647","2147483648","-2147483648","-2147483649","4294967295",
        "4294967296","-4294967297","18446744073709551616","-99999999999999999999999999"]){
        execute(item,{a:[...Array.from(text,c=>c.charCodeAt(0)),0]});
      }
      execute(item,{a:[49,50,255,51,0],off:0xfffb});
      console.log(`  ${item.name}: ${vectors-start} decimal conversion oracle vectors`);
      break;
    }
    case "strlen":case "strupr":case "strlwr":
      for(const a of strings)execute(item,{a});break;
    case "strchr":case "strrchr":
      for(const a of strings)for(const ch of [0,65,97,255,0x161,120])execute(item,{a,ch});break;
    case "strcmp":case "stricmp":case "strncmp":case "strnicmp":
      for(const [a,b] of [
        [[0],[0]],[[0],[65,0]],[[65,0],[0]],[[65,0],[65,0]],
        [[65,0],[97,0]],[[97,98,0],[97,99,0]],[[97,99,0],[97,98,0]],
        [[255,0],[128,0]],[[91,0],[123,0]],[[65,98,90,0],[97,66,122,0]]
      ]){
        for(const n of kind==="strncmp"||kind==="strnicmp"?[0,1,2,5]:[0])execute(item,{a,b,n});
      }
      execute(item,{a:[65,0],b:[65,0],alias:true,off:0x400,sourceOff:0x400,n:2});
      if(kind==="strncmp"||kind==="strnicmp"){
        // Count exhaustion without a NUL; decisive mismatch after an equal
        // prefix at the final byte of either segment, in both directions.
        for(const [a,b] of [[[128,255],[128,255]],[[128,255],[128,254]],[[128,254],[128,255]]]){
          execute(item,{a,b,n:2,off:0xfffe});
          execute(item,{a,b,n:2,sourceOff:0xfffe});
        }
      }
      break;
    case "strcpy":case "strcat":case "strncpy":case "strncat":
      for(const b of strings)for(const off of [0x100,0x101]){
        for(const n of kind==="strncpy"||kind==="strncat"?[0,1,2,5,12]:[0])
          execute(item,{a:[88,89,0],b,n,off});
      }
      if(kind==="strncat"){
        // Exercise both flag outcomes and the nonwrapping segment boundary.
        execute(item,{a:[0],b:[65,66,0],n:0,off:1});
        execute(item,{a:[65,0],b:[65,66,0],n:0,off:0});
        execute(item,{a:[0],b:[65,66,0],n:0,off:0xffff});
        // Only the guarded variants admit a destination terminator at zero.
        if(item.compiled.far || item.domain.destinationEnd==="may-be-zero"){
          execute(item,{a:[0],b:[0],n:0,off:0});
          execute(item,{a:[0],b:[65,66,0],n:0,off:0});
        }
      }
      if(kind==="strncpy"||kind==="strncat")execute(item,{a:[0],b:[1,2,3],n:3});
      break;
    case "memcpy":case "memset":
      for(const off of [0x100,0x101])for(const n of [0,1,2,3,8,9])
        execute(item,{a:[0,1,2],b:[11,22,33,44,55,66,77,88,99],n,off,value:0x12ef});
      if(huge)for(const [off,sourceOff] of [[0xfffe,0x300],[0x300,0xfffd],[0xfffd,0xfffe],[0,0xfffe],[0xffff,0xffff]])
        execute(item,{a:[3,4,5],b:[11,22,33,44,55,66,77,88,99],n:9,off,sourceOff,value:0xff80});
      break;
  }
}

// Negative structural/domain guards and alpha-renaming. No routine name
// should make a different C loop match the idiom.
let rejects=0;
const lengthItem=items.find(x=>x.compiled.kind==="strlen"&&!x.compiled.far)!;
const lengthAst=parseV2Function(lengthItem.source).func;
for(const proof of [
  {...domain,entryDfClear:false},{...domain,nonvolatile:false},{...domain,validExtents:false},
  {...domain,scanReadable:false},{...domain,indexing:"huge-linear" as const}
]){assert.equal(recognizeCrtStringOp(lengthAst,{domain:proof}),undefined);rejects++;}
for(const source of [
  "uint16_t crt_strlen(uint8_t *p){uint16_t i=0;while(p[i]!=0){i+=2;}return i;}",
  "uint16_t crt_strlen(uint16_t *p){uint16_t i=0;while(p[i]!=0){++i;}return i;}",
  "uint16_t crt_strlen(uint8_t *p){uint16_t i=0;while(p[i]!=0){++i;}return i+1;}",
  "uint16_t crt_strlen(uint8_t *p){uint16_t i=0;while(p[i]!=0){++i;side_effect();}return i;}",
  "uint8_t *crt_memset(const uint8_t *d,int16_t v,uint16_t n){uint16_t i=0;while(i<n){d[i]=(uint8_t)v;++i;}return d;}"
]){assert.equal(compileCrtStringOp(source,{domain}),undefined);rejects++;}
const strcpy=items.find(x=>x.compiled.kind==="strcpy")!;
assert.equal(compileCrtStringOp(strcpy.source,{domain:{...domain,disjoint:false}}),undefined);rejects++;
assert.equal(recognizeCrtStringOp(lengthAst,{domain,regArgs:["ax"]}),undefined);rejects++;
assert.equal(compileCrtStringOp("uint16_t entirely_unrelated(const uint8_t *buf){uint16_t counter=0;while(buf[counter]!=0){++counter;}return counter;}",{domain})?.kind,"strlen");

// Deliberately corrupt ABI-sensitive MIR to check the independent structural
// validator rejects bad frame/segment/direction paths even without execution.
const reverse=items.find(x=>x.compiled.kind==="strrchr"&&x.compiled.far)!;
const layout=callLayout("fixture",2,[],"far-caller",[4,2]);
const corrupt=(match:(i:MirInst)=>boolean,change:(i:MirInst)=>MirInst)=>{
  let changed=false;
  const blocks=reverse.compiled.blocks.map(block=>({...block,insts:block.insts.map(inst=>{
    if(!changed&&match(inst)){changed=true;return change(inst);}
    return inst;
  })}));
  assert(changed);
  assert.throws(()=>verifyCrtStringBlocks(blocks,layout),/CRT MIR:/);
};
corrupt(i=>i.op==="cld",()=>({op:"nop",operands:[]}));
corrupt(i=>i.op==="pop"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="di",()=>({op:"pop",operands:[{kind:"reg16",reg:"bx"}]}));
corrupt(i=>i.op==="retf",()=>({op:"ret",operands:[]}));
corrupt(i=>i.op==="mov"&&i.operands[1]?.kind==="mem",i=>({...i,encoding:{dir:"r"}}));
const savedDsItem=items.find(x=>x.compiled.kind==="strupr"&&x.compiled.far)!;
const dsLayout=callLayout("fixture",1,[],"far-caller",[4]);
// The original saves DS in CX; a partial scratch-register overwrite must
// not be treated as a complete restoration of DS.
const dsBlocks=savedDsItem.compiled.blocks.map(block=>({...block,insts:block.insts.flatMap(inst=>
  inst.op==="mov"&&inst.operands[0]?.kind==="sreg"&&inst.operands[0].reg==="ds"
    ? [{op:"mov",operands:[{kind:"reg8",reg:"ch"},{kind:"imm",value:0}]} as MirInst,inst] : [inst])}));
assert.throws(()=>verifyCrtStringBlocks(dsBlocks,dsLayout),/CRT MIR:/);
assert.equal(exact,29);
assert.equal(sourceCount,29);

const routineCount=sourceCount+assemblyOnly;
const exactEntries=exact+Number(farIcmpMatch);
console.log(`CRT string ops: PASS (${items.length} compiled variants, ${vectors} independent oracle vectors + ${vectors} ABI probes = ${2*vectors} successful x86-16 executions, ${divideExceptions} divide exceptions, ${rejects} rejection checks, ${sourceCount} lifted bodies, ${assemblyOnly} assembly-only; ${exact}/${sourceCount} exact structured-body matches, ${exact}/${routineCount} full tagged routine matches, ${exactEntries}/${routineCount} exact framed entries including the assembly-only semantic twin)`);
