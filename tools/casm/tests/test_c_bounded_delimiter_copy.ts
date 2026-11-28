import assert from "node:assert/strict";
import {parseC} from "../lib/c-parse.ts";
import {assemble} from "../lib/assemble.ts";
import {matchBoundedDelimiterCopyLoop,planBoundedDelimiterCopyLoop,
  type BoundedDelimiterCopyBindings,type BoundedDelimiterCopyOptions} from "../lib/c-bounded-delimiter-copy.ts";

const source=`saved=count; uint8_t byte;
do { byte=*src++; *dst++=byte; --count; } while(count!=0 && byte!=10);
record->current=src;`;
const parse=(s:string)=>parseC(s,1,"bounded-copy.c",new Map());
const match=matchBoundedDelimiterCopyLoop(parse(source));
assert(match);
assert.deepEqual(match,{source:"src",destination:"dst",count:"count",originalCount:"saved",declaresOriginalCount:false,
  byteLocal:"byte",delimiter:10,record:"record",pointerField:"current"});
assert(matchBoundedDelimiterCopyLoop(parse(source.replace("saved=count","uint16_t saved=count")))?.declaresOriginalCount);
assert(matchBoundedDelimiterCopyLoop(parse(source.replace("count!=0 && byte!=10","byte!=10 && count"))));
const layout={size:132,fields:new Map([["current",{offset:"0x00",fieldSize:2,type:"uint8*"}]])};
const bindings:BoundedDelimiterCopyBindings={
  source:{name:"src",kind:"near-pointer",type:"uint8",elementSize:1,register:"si",initialized:true},
  destination:{name:"dst",kind:"near-pointer",type:"uint8",elementSize:1,register:"di",initialized:true},
  count:{name:"count",kind:"word",type:"uint16",register:"cx",initialized:true},
  originalCount:{name:"saved",kind:"word",type:"uint16",register:"ax",writable:true},
  record:{name:"record",kind:"near-struct-pointer",register:"bx",initialized:true,layout}};
const options:BoundedDelimiterCopyOptions={directionFlag:"clear",esEqualsDS:true,countNonzero:true,
  extents:"bounded-disjoint",byteLocalDeadAfter:true,flagsExport:"delimiter-equal",labelPrefix:".copy",padding:"nop"};
const variants=[
  {delimiter:10,offset:0,pad:"nop",expected:"b40a5190acaa3ac4e0fa588937"},
  {delimiter:0,offset:4,pad:"none",expected:"b40051acaa3ac4e0fa58897704"},
  {delimiter:255,offset:128,pad:"nop",expected:"b4ff5190acaa3ac4e0fa5889b78000"},
] as const;

// Independent byte decoder models exactly the scheduled instructions. DS,
// ES and SS are modeled as disjoint extents even though ES=DS; the source
// and destination arrays have distinct addresses within that segment.
function execute(bytes:Uint8Array,input:Uint8Array,count:number,offset:number) {
  const regs={ax:0xdead,bx:0x200,cx:count,dx:0xbeef,si:0x1000,di:0x8000,sp:0x7000};
  const savedSP=regs.sp, ds=new Map<number,number>(), stack=new Map<number,number>();
  const srcStart=regs.si,dstStart=regs.di,recordAddress=regs.bx+offset;
  for(let i=0;i<input.length;++i) ds.set(srcStart+i,input[i]);
  for(let i=-1;i<=count;++i)ds.set(dstStart+i,0xa5);
  let pc=0,zf=false,reads=0,writes=0,recordWrites=0;
  const next=()=>{assert(pc<bytes.length);return bytes[pc++];};
  while(pc<bytes.length) {
    const op=next();
    if(op===0xb4)regs.ax=(regs.ax&255)|(next()<<8);
    else if(op===0x51){regs.sp-=2;stack.set(regs.sp,regs.cx);}
    else if(op===0x90){}
    else if(op===0xac){assert(regs.si<srcStart+count);regs.ax=(regs.ax&0xff00)|ds.get(regs.si)!;++regs.si;++reads;}
    else if(op===0xaa){assert(regs.di<dstStart+count);ds.set(regs.di,regs.ax&255);++regs.di;++writes;}
    else if(op===0x3a){assert.equal(next(),0xc4);zf=(regs.ax&255)===(regs.ax>>8);}
    else if(op===0xe0){const rel=(next()<<24)>>24;--regs.cx;if(regs.cx!==0&&!zf)pc+=rel;}
    else if(op===0x58){regs.ax=stack.get(regs.sp)!;regs.sp+=2;}
    else if(op===0x89){const m=next();assert.equal((m>>3)&7,6);assert.equal(m&7,7);
      const mod=m>>6;const disp=mod===0?0:mod===1?(next()<<24)>>24:(next()|(next()<<8));
      assert.equal(regs.bx+disp,recordAddress);ds.set(recordAddress,regs.si&255);ds.set(recordAddress+1,regs.si>>8);++recordWrites;}
    else assert.fail(`unexpected opcode ${op.toString(16)}`);
  }
  assert.equal(regs.sp,savedSP);assert.equal(regs.ax,count);assert.equal(regs.dx,0xbeef);assert.equal(regs.bx,0x200);
  assert.equal(reads,writes);assert.equal(recordWrites,1);assert.equal(ds.get(dstStart-1),0xa5);assert.equal(ds.get(dstStart+count),0xa5);
  assert.equal((ds.get(recordAddress+1)!<<8)|ds.get(recordAddress)!,regs.si);
  return {regs,zf,reads,bytes:Array.from({length:count},(_,i)=>ds.get(dstStart+i)!)};
}
let cases=0;
for(const v of variants) {
  const m=matchBoundedDelimiterCopyLoop(parse(source.replace("byte!=10",`byte!=${v.delimiter}`)));assert(m);
  const plan=planBoundedDelimiterCopyLoop(m,{...bindings,record:{...bindings.record,layout:{...layout,
    fields:new Map([["current",{offset:v.offset.toString(16),fieldSize:2,type:"uint8*"}]])}}},{...options,padding:v.pad});
  assert.deepEqual(plan.resultRegisters,{originalCount:"ax",remainingCount:"cx",source:"si",destination:"di"});
  assert.equal(plan.flags,"zf-is-delimiter-equality");assert.equal(plan.stackDelta,0);assert.equal(plan.temporaryStackBytes,2);
  const code=assemble(plan.lines.join("\n"),"bounded-delimiter-copy-fixture").bytes;
  assert.equal(Buffer.from(code).toString("hex"),v.expected);
  for(let count=1;count<=96;++count)for(let at=0;at<=count;++at){
    const input=new Uint8Array(count).fill((v.delimiter+1)&255);if(at<count)input[at]=v.delimiter;
    const expected=at<count?at+1:count,out=execute(code,input,count,v.offset);
    assert.equal(out.reads,expected);assert.equal(out.regs.cx,count-expected);
    assert.equal(out.regs.si,0x1000+expected);assert.equal(out.regs.di,0x8000+expected);
    assert.equal(out.zf,at<count);assert.deepEqual(out.bytes.slice(0,expected),Array.from(input.slice(0,expected)));
    assert(out.bytes.slice(expected).every(byte=>byte===0xa5));++cases;
  }
}
for(const change of [source.replace("--count","++count"),source.replace("*src++","*src--"),source.replace("*dst++","*dst--"),
  source.replace("&&","||"),source.replace("byte!=10","byte!=256"),source.replace("record->current=src","record->current=dst"),
  source.replace("uint8_t byte","int8_t byte"),source.replace("*dst++=byte","*dst++=0"),source+" ++count;"])
  assert.equal(matchBoundedDelimiterCopyLoop(parse(change)),undefined);
for(const invalid of [{...options,countNonzero:false},{...options,esEqualsDS:false},{...options,byteLocalDeadAfter:false},
  {...options,directionFlag:"set"},{...options,extents:"overlap"},{...options,flagsExport:"dead"},
  {...options,padding:"invalid"},{...options,labelPrefix:"bad label"},{...options,liveAcross:["ax"]},{...options,liveAcross:["flags"]}])
  assert.throws(()=>planBoundedDelimiterCopyLoop(match,bindings,invalid as BoundedDelimiterCopyOptions),/bounded delimiter copy requires/);
for(const invalid of [{...bindings,source:{...bindings.source,register:"di"}},
  {...bindings,count:{...bindings.count,type:"int16"}},{...bindings,originalCount:{...bindings.originalCount,register:"cx"}},
  {...bindings,record:{...bindings.record,register:"si"}},
  {...bindings,record:{...bindings.record,layout:{size:1,fields:layout.fields}}}])
  assert.throws(()=>planBoundedDelimiterCopyLoop(match,invalid as BoundedDelimiterCopyBindings,options),/bounded delimiter copy requires/);
console.log(`bounded delimiter copy: ${variants.length} exact byte schedules, ${cases} CPU loop cases, invalid semantic/storage/proof rejects`);
