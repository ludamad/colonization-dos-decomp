import assert from "node:assert/strict";
import {assemble} from "../lib/assemble.ts";
import {parseC} from "../lib/c-parse.ts";
import {planWideSubtractCap,matchWideSubtractCap,type WideSubtractCapOptions,type WideSubtractCapFramePair} from "../lib/c-wide-subtract-cap.ts";

const frame=(lowOffset:number):WideSubtractCapFramePair=>({kind:"frame-pair",lowOffset,highOffset:lowOffset+2});
const pair={kind:"register-pair",low:"ax",high:"dx"} as const;
const opts:WideSubtractCapOptions={signedConversion:"twos-complement-wrap",labelPrefix:".cap"};
const fixtures=[
  // Independent synthetic frame offsets and cap; signed high-word branches
  // bypass/select cap, zero high falls through to unsigned low comparison.
  {left:frame(-8),right:frame(-24),cap:0x4567,destination:"di" as const,hex:"8B46F88B56FA2B46E81B56EA0BD27C0A7F053D67457603B867458BF8"},
  {left:pair,right:frame(6),cap:0,destination:"bx" as const,hex:"2B46061B56080BD27C0A7F053D00007603B800008BD8"},
  // Two observed generic transfer cap schedules; not hardcoded into planner.
  {left:frame(-4),right:frame(-12),cap:0xf000,destination:"si" as const,hex:"8B46FC8B56FE2B46F41B56F60BD27C0A7F053D00F07603B800F08BF0"},
  {left:pair,right:frame(-12),cap:0x100,destination:"si" as const,hex:"2B46F41B56F60BD27C0A7F053D00017603B800018BF0"},
];
for(const f of fixtures) {
  const p=planWideSubtractCap(f.left,f.right,f.cap,f.destination,opts);
  const b=assemble(p.lines.join("\n"),"synthetic-wide-subtract-cap");
  assert.equal(Buffer.from(b.bytes).toString("hex").toUpperCase(),f.hex,p.lines.join("\n"));
  assert.deepEqual(b.offsetErrors,[]);assert.deepEqual(b.spanMismatches,[]);
  assert.deepEqual(p.clobbers,["ax","dx","flags",f.destination]);
  for(const reg of ["bp","sp","ds","es","ss","cs"] as const)assert(p.preserves.includes(reg));
  assert.equal(p.result,"signed-wrap-cap-then-narrow");
  assert.equal(p.resultRegister,f.destination);assert.equal(p.cap,f.cap);
  assert(Object.isFrozen(p)&&Object.isFrozen(p.lines)&&Object.isFrozen(p.clobbers));
}
const noMove=planWideSubtractCap(pair,frame(-130),65535,"ax",opts);
assert.equal(Buffer.from(assemble(noMove.lines.join("\n"),"cap-in-ax").bytes).toString("hex"),"2b867eff1b56800bd27c0a7f053dffff7603b8ffff");
assert.deepEqual(noMove.clobbers,["ax","dx","flags"]);
const rm=planWideSubtractCap(pair,frame(-12),0x100,"si",{...opts,moveEncoding:"rm"});
assert.equal(Buffer.from(assemble(rm.lines.join("\n"),"alternate-move").bytes).toString("hex"),"2b46f41b56f60bd27c0a7f053d00017603b8000189c6");

const body=`uint32_t bits=(((uint32_t)hi<<16)|(uint32_t)lo)-(((uint32_t)subhi<<16)|(uint32_t)sublo);
int32_t remaining=(int32_t)bits;
uint16_t selected=(uint16_t)remaining;
if(remaining>(uint16_t)-4096){selected=(uint16_t)-4096;}
chunk=selected;`;
const parse=(s:string)=>parseC(s,1,"synthetic-cap",new Map());
assert.deepEqual(matchWideSubtractCap(parse(body)),{left:{high:"hi",low:"lo"},right:{high:"subhi",low:"sublo"},destination:"chunk",cap:0xf000,virtualNames:["bits","remaining","selected"]});
for(const invalid of [body.replace("uint32_t bits","int32_t bits"),body.replace("<<16","<<15"),
  body.replace("(uint32_t)sublo","sublo"),body.replace("(int32_t)bits","(uint16_t)bits"),
  body.replace("(uint16_t)remaining","0"),body.replace("remaining>(uint16_t)-4096","remaining<(uint16_t)-4096"),
  body.replace("selected=(uint16_t)-4096","selected=0"),body.replace("(uint16_t)-4096){","-1){"),
  body.replace("chunk=selected","chunk=remaining"),body.replace("subhi","hi"),
  body.replace("selected=(uint16_t)-4096;","selected=(uint16_t)-4096; ++lo;")])
  assert.throws(()=>matchWideSubtractCap(parse(invalid)),/wide subtract cap/);
assert.throws(()=>planWideSubtractCap(frame(-4),frame(-6),256,"si",opts),/overlap/);
assert.throws(()=>planWideSubtractCap(frame(-2),frame(-6),256,"si",opts),/contiguous typed left/);
assert.throws(()=>planWideSubtractCap(pair,{...frame(-8),highOffset:-4},256,"si",opts),/contiguous typed right/);
assert.throws(()=>planWideSubtractCap(pair,frame(0),256,"si",opts),/contiguous typed right/);
assert.throws(()=>planWideSubtractCap(pair,frame(-8),65536,"si",opts),/upper bound/);
assert.throws(()=>planWideSubtractCap(pair,frame(-8),-1,"si",opts),/upper bound/);
assert.throws(()=>planWideSubtractCap(pair,frame(-8),256,"dx" as never,opts),/destination/);
assert.throws(()=>planWideSubtractCap({...pair,low:"bx"} as never,frame(-8),256,"si",opts),/DX:AX/);
assert.throws(()=>planWideSubtractCap(pair,frame(-8),256,"si",{...opts,signedConversion:"unspecified"} as never),/signed conversion/);
for(const reg of ["ax","dx","si","flags"] as const)
  assert.throws(()=>planWideSubtractCap(pair,frame(-8),256,"si",{...opts,liveAcross:[reg]}),/live register or flags/);

// Independent mathematical oracle: target word subtraction and borrow,
// signed interpretation of the result pair, and unsigned narrowing. Compare
// against exact integer subtraction modulo 2^32 and a signed-wide cap.
function check(a:number,b:number,cap:number) {
  const alo=a&65535,ahi=a>>>16,blo=b&65535,bhi=b>>>16;
  const low=(alo-blo)&65535,borrow=alo<blo?1:0,high=(ahi-bhi-borrow)&65535;
  const signedHigh=high>=32768?high-65536:high;
  const actual=signedHigh<0?low:signedHigh>0||low>cap?cap:low;
  const bits=BigInt.asUintN(32,BigInt(a)-BigInt(b)),signed=BigInt.asIntN(32,bits);
  const expected=Number(BigInt.asUintN(16,signed>BigInt(cap)?BigInt(cap):signed));
  assert.equal(actual,expected);
}
const edges=[0,1,255,256,65534,65535,65536,65537,0x7fff_ffff,0x8000_0000,0x8000_0001,0xffff_ffff];
let cases=0;
for(const cap of [0,1,0x100,0xf000,65535])for(const a of edges)for(const b of edges){check(a,b,cap);cases++;}
for(let low=0;low<=65535;++low)for(const high of [0,1,32767,32768,65535]) {
  const a=high*65536+low,b=(low^0x7fff)*65536+((low+1)&65535);
  check(a,b,0xf000);check(b,a,0x100);cases+=2;
}
// Explicitly confirm negative values narrow instead of lower-clamping.
check(0,1,0x100);check(0,65535,0x100);
console.log(`wide subtract cap: six independent exact schedules, ${cases+2} signed/narrowing arithmetic cases and semantic/ABI rejections`);
