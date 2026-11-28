import type {Expr,Stmt} from "./c-ast.ts";
import type {EffectRegister} from "./segmented-ir.ts";
import {effectiveAddress16} from "./c-effective-address.ts";

export interface WideSubtractCapFramePair {
  readonly kind:"frame-pair";
  /** Independently typed unsigned 16-bit low/high words, in this order. */
  readonly lowOffset:number;
  readonly highOffset:number;
}
export interface WideSubtractCapRegisterPair {
  readonly kind:"register-pair";
  readonly low:"ax";
  readonly high:"dx";
}
export type WideSubtractCapPair=WideSubtractCapFramePair|WideSubtractCapRegisterPair;
export type WideSubtractCapDestination="ax"|"bx"|"cx"|"si"|"di";
export interface WideSubtractCapOptions {
  readonly signedConversion:"twos-complement-wrap";
  readonly labelPrefix:string;
  readonly liveAcross?:readonly EffectRegister[];
  readonly moveEncoding?:"reg"|"rm";
}
export interface WideSubtractCapPlan {
  readonly lines:readonly string[];
  readonly resultRegister:WideSubtractCapDestination;
  readonly clobbers:readonly EffectRegister[];
  readonly preserves:readonly EffectRegister[];
  readonly cap:number;
  readonly result:"signed-wrap-cap-then-narrow";
}
export interface WideSubtractCapMatch {
  readonly left:{readonly low:string;readonly high:string};
  readonly right:{readonly low:string;readonly high:string};
  readonly destination:string;
  readonly cap:number;
  readonly virtualNames:readonly [string,string,string];
}
const resources:readonly EffectRegister[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","cs","flags"];
const destinations:readonly WideSubtractCapDestination[]=["ax","bx","cx","si","di"];
const inRange=(n:number,min:number,max:number)=>Number.isInteger(n)&&n>=min&&n<=max;
const typedCast=(e:Expr|undefined,type:"uint16_t"|"uint32_t"|"int32_t")=>e?.kind==="cast"&&e.type===type?e.value:undefined;
const named=(e:Expr|undefined)=>e?.kind==="name"?e.name:undefined;
const number=(e:Expr|undefined)=>e?.kind==="number"?e.value:undefined;
const capValue=(e:Expr|undefined):number|undefined=>{
  const direct=number(e);
  if(direct!==undefined)return inRange(direct,0,65535)?direct:undefined;
  const cast=number(typedCast(e,"uint16_t"));
  return cast!==undefined&&inRange(cast,-32768,65535)?cast&65535:undefined;
};
const hex=(n:number)=>`0x${n.toString(16).toUpperCase().padStart(4,"0")}`;

function pairExpression(e:Expr):{low:string;high:string}|undefined {
  if(e.kind!=="binary"||e.op!=="|"||e.left.kind!=="binary"||e.left.op!=="<<"||number(e.left.right)!==16)
    return undefined;
  const high=named(typedCast(e.left.left,"uint32_t")),low=named(typedCast(e.right,"uint32_t"));
  return high&&low&&high!==low?{high,low}:undefined;
}

/** Match only the explicit unsigned reconstructed-pair subtraction followed
 * by target two's-complement conversion, unsigned narrowing and an upper
 * cap on the signed value. In particular, the negative case is *not*
 * clamped to zero: the low 16 bits remain the result. The frontend owns
 * type and storage checks for all four unsigned input words and the result
 * variable, and must validate and consume the initial encoding hints. */
export function matchWideSubtractCap(stmts:readonly Stmt[]):WideSubtractCapMatch {
  const fail=():never=>{throw new Error("wide subtract cap requires explicit unsigned pair subtraction, signed conversion and conditional narrowing cap");};
  const [bits,remaining,selected,branch,ret]=stmts;
  if(stmts.length!==5||bits?.kind!=="assign"||!bits.declare||bits.declType!=="uint32_t"||bits.target||bits.indirect||bits.indirectPost||
     bits.value.kind!=="binary"||bits.value.op!=="-"||
     remaining?.kind!=="assign"||!remaining.declare||remaining.declType!=="int32_t"||remaining.target||remaining.indirect||remaining.indirectPost||
     named(typedCast(remaining.value,"int32_t"))!==bits.dest||Object.keys(remaining.hints).length||
     selected?.kind!=="assign"||!selected.declare||selected.declType!=="uint16_t"||selected.target||selected.indirect||selected.indirectPost||
     named(typedCast(selected.value,"uint16_t"))!==remaining.dest||Object.keys(selected.hints).length||
     branch?.kind!=="if"||branch.alternative||branch.body.length!==1||Object.keys(branch.hints).length||
     branch.condition.kind!=="compare"||branch.condition.op!==">"||branch.condition.namedTruth||
     named(branch.condition.left)!==remaining.dest||Object.keys(branch.condition.hints).length||
     ret?.kind!=="assign"||ret.declare||ret.target||ret.indirect||ret.indirectPost||named(ret.value)!==selected.dest||Object.keys(ret.hints).length)
    return fail();
  const cap=capValue(branch.condition.right),clamp=branch.body[0];
  if(cap===undefined||!inRange(cap,0,65535)||clamp.kind!=="assign"||clamp.declare||clamp.target||clamp.indirect||clamp.indirectPost||
     clamp.dest!==selected.dest||capValue(clamp.value)!==cap||Object.keys(clamp.hints).length)return fail();
  const left=pairExpression(bits.value.left),right=pairExpression(bits.value.right);
  if(!left||!right||new Set([left.low,left.high,right.low,right.high,bits.dest,remaining.dest,selected.dest,ret.dest]).size!==8)
    return fail();
  return Object.freeze({left:Object.freeze(left),right:Object.freeze(right),destination:ret.dest,cap,
    virtualNames:Object.freeze([bits.dest,remaining.dest,selected.dest] as const)});
}

function framePair(pair:WideSubtractCapFramePair):boolean {
  return pair?.kind==="frame-pair"&&inRange(pair.lowOffset,-32768,32764)&&pair.lowOffset%2===0&&
    pair.highOffset===pair.lowOffset+2&&(pair.lowOffset>=4||pair.highOffset<=-2);
}
const operand=(offset:number)=>effectiveAddress16({base:"bp",width:2,displacement:offset});

/** Lower a 32-bit subtraction with modulo-2^32 word arithmetic, then
 * interpret it using the explicit target signed conversion policy. Because
 * the cap fits in a nonnegative unsigned word, a negative high word always
 * bypasses the upper clamp, a positive high word always selects the cap,
 * and only a zero high word requires unsigned low-word comparison. The
 * final selected value is narrowed to 16 bits, not sign-saturated.
 * Caller proves the typed input pairs' ordinary initialized storage, frame
 * extent, and that AX/DX and arithmetic flags are available (unless the
 * input pair is already in those registers). This sequence reads no shared
 * memory, calls no helper, mutates no frame slot, preserves BP/SP and all
 * segment registers, and never interprets a pointer as an integer pair.
 */
export function planWideSubtractCap(left:WideSubtractCapPair,right:WideSubtractCapFramePair,
    cap:number,destination:WideSubtractCapDestination,options:WideSubtractCapOptions):WideSubtractCapPlan {
  if(options?.signedConversion!=="twos-complement-wrap")throw new Error("wide subtract cap requires explicit target signed conversion policy");
  if(typeof options.labelPrefix!=="string"||!/^\.[A-Za-z_]\w*$/.test(options.labelPrefix)||options.labelPrefix.trim()!==options.labelPrefix)
    throw new Error("wide subtract cap requires a local label prefix");
  if(!inRange(cap,0,65535))throw new Error("wide subtract cap must be a nonnegative word-domain upper bound");
  if(!destinations.includes(destination))throw new Error("wide subtract cap requires a supported destination register");
  if(!framePair(right))throw new Error("wide subtract cap requires a contiguous typed right frame pair");
  if(left?.kind==="frame-pair") {
    if(!framePair(left))throw new Error("wide subtract cap requires a contiguous typed left frame pair");
    if(left.lowOffset<right.lowOffset+4&&right.lowOffset<left.lowOffset+4)
      throw new Error("wide subtract cap frame pairs must not overlap");
  } else if(left?.kind!=="register-pair"||left.low!=="ax"||left.high!=="dx")
    throw new Error("wide subtract cap register input requires original DX:AX pair");
  const move=options.moveEncoding??"reg";
  if(move!=="reg"&&move!=="rm"||destination==="ax"&&options.moveEncoding!==undefined)
    throw new Error("invalid or unused wide subtract cap result move encoding");
  const clobbers:EffectRegister[]=["ax","dx","flags",...(destination==="ax"?[]:[destination])];
  if(options.liveAcross!==undefined&&(!Array.isArray(options.liveAcross)||[...options.liveAcross].some(r=>!resources.includes(r))))
    throw new Error("invalid wide subtract cap live resource");
  if(options.liveAcross?.some(r=>clobbers.includes(r)))throw new Error("wide subtract cap would overwrite live register or flags");
  const set=options.labelPrefix+"_set",done=options.labelPrefix+"_done";
  const lines=[...(left.kind==="frame-pair"?[`    mov ax, ${operand(left.lowOffset)}`,`    mov dx, ${operand(left.highOffset)}`]:[]),
    `    sub ax, ${operand(right.lowOffset)}`,`    sbb dx, ${operand(right.highOffset)}`,"    or.r dx, dx",
    `    jl ${done}`,`    jg ${set}`,`    cmp ax, ${hex(cap)}`,`    jbe ${done}`,`${set}:`,`    mov ax, ${hex(cap)}`,`${done}:`,
    ...(destination==="ax"?[]:[`    ${move==="reg"?"mov.r":"mov"} ${destination}, ax`])];
  return Object.freeze({lines:Object.freeze(lines),resultRegister:destination,clobbers:Object.freeze(clobbers),
    preserves:Object.freeze(resources.filter(r=>!clobbers.includes(r))),cap,result:"signed-wrap-cap-then-narrow"});
}
