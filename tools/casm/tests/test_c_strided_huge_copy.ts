import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { parseC } from "../lib/c-parse.ts";
import { matchStridedHugeCopy, planStridedHugeCopy,
  type StridedCopyWord, type StridedHugeCopyOptions, type StridedHugeCopySide } from "../lib/c-strided-huge-copy.ts";
import type { FarPointerParameter } from "../lib/c-far-pointer.ts";

const pointer=(name:string,bpOffset:number):FarPointerParameter=>({kind:"far-pointer",name,
  target:{kind:"integer",type:"uint8",elementSize:1},nativeDeclaration:`uint8_t *${name}`,
  stackBytes:4,stackSlots:2,bpOffset,offsetWord:bpOffset,segmentWord:bpOffset+2,pushOrder:["segment","offset"]});
const word=(name:string,bpOffset:number):StridedCopyWord=>({name,bpOffset,type:"uint16"});
const destination:StridedHugeCopySide={pointer:pointer("dst",6),stride:word("dst_stride",18),gap:word("dst_gap",-2)};
const source:StridedHugeCopySide={pointer:pointer("src",10),stride:word("src_stride",20),gap:word("src_gap",-4)};
const width=word("width",16),rows=word("rows",14);
const options:StridedHugeCopyOptions={
  memoryModel:"disjoint-nonvolatile-20bit-nonwrapping",indexing:"huge-linear",
  storage:"valid-extents-disjoint-from-frame-stack-code",initialOffsets:"low-half",
  rowDomain:"width-le-strides-le-0x8000",gapRelation:"stride-minus-width",
  directionFlag:"clear",preservation:"frame-saved",savedRegisters:["si","di"],
  liveAcross:["bp","sp","ds","ss"],labelPrefix:".rows"
};
const plan=planStridedHugeCopy(destination,source,width,rows,options);

// Synthetic BP layout independent of any real routine: two far parameter
// pairs, two counts, two strides, and two locals containing the row gaps.
const binary=assemble(plan.lines.join("\n"),"synthetic-strided-copy");
const expected=`
1e c47e06 c5760a 8b460e 0bc0 7502 eb64
8b5610 8b5efc d1ea 7330
0bd2 7404 8bca f3a5 a4
03f3 790c 81ee0080 8cd9 81c10008 8ed9
037efe 790c 81ef0080 8cc1 81c10008 8ec1
48 75d3 eb2b 90
7428 8bca f3a5
03f3 790c 81ee0080 8cd9 81c10008 8ed9
037efe 790c 81ef0080 8cc1 81c10008 8ec1
48 75d8 1f`.replace(/\s/g,"");
assert.equal(Buffer.from(binary.bytes).toString("hex"),expected);
assert.deepEqual(binary.offsetErrors,[]);
assert.deepEqual(binary.spanMismatches,[]);
assert.equal(binary.bytes.length,117);
assert.deepEqual(plan.clobbers,["ax","bx","cx","dx","si","di","es","flags"]);
assert.deepEqual(plan.preserves,["bp","sp","ds","ss"]);
assert.equal(plan.maxRows,65535);
assert.equal(plan.maxWidth,32768);
assert.equal(plan.requiresDirectionFlag,"clear");
const cld=planStridedHugeCopy(destination,source,width,rows,{...options,directionFlag:"establish-clear"});
assert.equal(cld.lines[0],"    cld");
assert.equal(cld.requiresDirectionFlag,"any");
const noPad=planStridedHugeCopy(destination,source,width,rows,{...options,parityPadding:"none"});
assert.equal(assemble(noPad.lines.join("\n"),"no-parity-padding").bytes.length,116);

// Word displacements beyond the signed-byte addressing form remain legal.
const wide=planStridedHugeCopy({...destination,gap:word("dst_gap",-0x180)},
  {...source,gap:word("src_gap",-0x182)},word("width",0x190),word("rows",0x192),options);
assert.deepEqual(assemble(wide.lines.join("\n"),"word-bp-displacements").offsetErrors,[]);

assert.throws(()=>planStridedHugeCopy(destination,source,width,{...rows,bpOffset:6},options),/independent frame storage/);
assert.throws(()=>planStridedHugeCopy(destination,{...source,gap:destination.gap},width,rows,options),/independent frame storage/);
assert.throws(()=>planStridedHugeCopy(destination,{...source,pointer:{...source.pointer,segmentWord:10}},width,rows,options),/contiguous typed far byte pointers/);
assert.throws(()=>planStridedHugeCopy(destination,{...source,pointer:{...source.pointer,target:{kind:"integer",type:"int8",elementSize:1}}},width,rows,options),/matching byte/);
assert.throws(()=>planStridedHugeCopy(destination,source,{...width,type:"int16"} as never,rows,options),/unsigned BP-relative/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,{...rows,bpOffset:2},options),/unsigned BP-relative/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,memoryModel:"may-overlap"} as never),/disjoint/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,storage:"frame-alias"} as never),/disjoint/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,indexing:"far-wrap"} as never),/huge-linear/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,initialOffsets:"arbitrary"} as never),/low-half/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,rowDomain:"all-word-values"} as never),/width <= strides/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,gapRelation:"unknown"} as never),/stride-minus-width/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,savedRegisters:["si"]}),/frame-saved/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,liveAcross:["di"]}),/clobber a live value/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,liveAcross:["unrecognized"]}),/invalid.*resource/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,directionFlag:"unknown"} as never),/clear direction/);
assert.throws(()=>planStridedHugeCopy(destination,source,width,rows,{...options,labelPrefix:".bad\n"}),/local label/);

const body=`
uint16_t row=0;
while(row<rows) {
  uint16_t column=0;
  while(column<width) {
    dst[(uint32_t)row*dst_stride+column]=src[(uint32_t)row*src_stride+column];
    ++column;
  }
  ++row;
}
`;
const match=(text:string)=>matchStridedHugeCopy(parseC(text,1,"synthetic-strided-loop",new Map()));
assert.deepEqual(match(body),{row:"row",column:"column",rows:"rows",width:"width",
  source:"src",destination:"dst",sourceStride:"src_stride",destinationStride:"dst_stride"});
for(const malformed of [
  body.replace("(uint32_t)row*src_stride","row*src_stride"),
  body.replace("src_stride+column","src_stride+row"),
  body.replace("++column","--column"),
  body.replace("++row;","++row; ++width;"),
  body.replace("row<rows","row<=rows"),
  body.replace("column<width","column<rows"),
  body.replace("src[(uint32_t)row*src_stride+column]","dst[(uint32_t)row*src_stride+column]"),
  body+"return dst;"
]) assert.throws(()=>match(malformed),/complete uint16_t row\/column loops/);

// Independent address-model verification. For each valid start pair, width
// and stride, prove that copying the word pairs plus remainder, then doing
// the target's low-half segment transfer, equals advancing by one true row.
// Read/write accesses start within a 16-bit offset, including odd widths
// and the largest legal stride; zero width performs no access.
const offsets=[0,1,15,16,0x3fff,0x7ffe,0x7fff];
const lengths=[0,1,2,3,4,0x7ffe,0x7fff,0x8000];
let checks=0;
for(const start of offsets)for(const w of lengths)for(const st of lengths) {
  if(w>st)continue;
  let offset=start,segment=0x1000;
  for(let row=0;row<8;++row) {
    const rowAddress=0x10000+start+row*st;
    assert.equal(segment*16+offset,rowAddress);
    if(!w)break;
    let cursor=offset;
    const wordCount=w>>>1;
    if(wordCount) {
      assert.ok(cursor+2*wordCount<=0x10000);
      cursor+=2*wordCount;
    }
    if(w&1){assert.ok(cursor<0x10000);++cursor;}
    assert.equal(segment*16+cursor,rowAddress+w);
    cursor+=st-w;
    assert.ok(cursor<=0xffff);
    if(cursor&0x8000){cursor-=0x8000;segment+=0x0800;}
    offset=cursor;
    assert.ok(offset>=0&&offset<0x8000);
    assert.equal(segment*16+offset,rowAddress+st);
    ++checks;
  }
}
assert.ok(checks>1000);
// Exercise two independently normalized cursors together, including the
// widths that split the word and byte paths differently. The flat reference
// copies rows directly; the segmented model copies word-pairs and a tail.
let random=0x2587f6d3;
function next(){random^=random<<13;random^=random>>>17;random^=random<<5;return random>>>0;}
const memory=new Uint8Array(1<<20),reference=new Uint8Array(memory.length);
type Address={segment:number;offset:number};
const linear=(a:Address)=>16*a.segment+a.offset;
function segmentedCopy(destination:Address,source:Address,w:number,n:number,ds:number,ss:number){
  if(!w||!n)return;
  let d={...destination},s={...source};
  const advance=(a:Address,gap:number)=>{
    a.offset+=gap;
    if(a.offset&0x8000){a.offset-=0x8000;a.segment=(a.segment+0x0800)&0xffff;}
  };
  do {
    for(let words=w>>>1;words;--words) {
      memory[linear(d)]=memory[linear(s)];
      memory[linear(d)+1]=memory[linear(s)+1];
      d.offset+=2;s.offset+=2;
    }
    if(w&1){memory[linear(d)]=memory[linear(s)];++d.offset;++s.offset;}
    advance(d,ds-w);advance(s,ss-w);
  } while(--n);
}
let cases=0;
function verify(sourceOffset:number,destinationOffset:number,w:number,n:number,ss:number,ds:number){
  const s={segment:0x1000,offset:sourceOffset},d={segment:0x8000,offset:destinationOffset};
  const srcEnd=linear(s)+(n?((n-1)*ss+w):0),dstEnd=linear(d)+(n?((n-1)*ds+w):0);
  assert.ok(srcEnd<=linear(d)&&dstEnd<memory.length);
  memory.fill(0xa5);
  for(let i=linear(s);i<srcEnd;++i)memory[i]=next()&255;
  reference.set(memory);
  for(let r=0;r<n;++r)
    reference.set(memory.subarray(linear(s)+r*ss,linear(s)+r*ss+w),linear(d)+r*ds);
  segmentedCopy(d,s,w,n,ds,ss);
  assert.ok(Buffer.from(memory.buffer).equals(Buffer.from(reference.buffer)));
  ++cases;
}
for(const w of lengths) {
  verify(0x7fff,1,w,8,0x8000,Math.max(w,0x4321));
  verify(1,0x7fff,w,8,Math.max(w,0x3456),0x8000);
  verify(0,0,w,0,w,w);
}
verify(0x7fff,0,1,65535,1,1);
verify(0,0,0,65535,0,0);
for(let i=0;i<128;++i) {
  const w=next()%0x8001;
  verify(next()&0x7fff,next()&0x7fff,w,next()%9,
    w+next()%(0x8001-w),w+next()%(0x8001-w));
}
console.log(`    strided huge copy: independent 117-byte fixture, syntax/contract checks, ${checks} row-address checks and ${cases} whole-memory model comparisons`);
