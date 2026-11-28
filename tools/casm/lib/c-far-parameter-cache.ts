import { validFarPointerStackPair, farPointerWordAddress, type FarPointerParameter, type FarPointerTarget } from "./c-far-pointer.ts";
import { sameFarPointerTarget } from "./c-far-return.ts";
import { effectiveAddress16, type DisplacementEncoding16 } from "./c-effective-address.ts";
import { frameContract, holdsEs, resolveSegmentAccess, sameSegmentKey, segmentKeyFromWord, validateOffsetAlias,
  type EsProof, type OffsetAlias, type SegmentKey, type MemoryWord, type AbiEffect, type Register } from "./segmented-ir.ts";

export type FarParameterCacheRegister = "si"|"di";
export interface FarParameterCache {
  readonly parameter: FarPointerParameter;
  readonly offsetRegister:FarParameterCacheRegister;
  readonly segmentLocation:MemoryWord;
  readonly segmentKey:SegmentKey;
  readonly alias:OffsetAlias;
  readonly saves:readonly FarParameterCacheRegister[];
}
export interface FarParameterCachePlan {
  readonly lines:readonly string[];
  readonly reads:readonly Register[];
  readonly effect:AbiEffect;
  /** BP-relative words read by this plan (all positive parameter slots). */
  readonly frameReads:readonly number[];
}

/** An immutable pointer parameter is a by-value C pointer object. Its
 * address must not escape; no assignment or arithmetic may change the
 * parameter pair. The cache changes only its compiler storage view, not
 * its host pointer representation or the pointee's mutability. */
export function createFarParameterOffsetCache(parameter:FarPointerParameter,register:FarParameterCacheRegister,
    savedRegisters:readonly FarParameterCacheRegister[],occupiedRegisters:readonly string[]=[],immutable:boolean=false):FarParameterCache {
  if(!parameter||"storage" in parameter||!validFarPointerStackPair(parameter)||
      !sameFarPointerTarget(parameter.target,parameter.target))throw new Error("far parameter cache requires a typed positive BP offset/segment pair");
  if(!immutable)throw new Error("far parameter cache requires proved immutable nonescaping pointer parameter");
  if(register!=="si"&&register!=="di")throw new Error("far parameter cache requires SI or DI");
  if(occupiedRegisters.includes(register))throw new Error("far parameter cache offset register conflicts with existing allocation");
  const frame=frameContract(savedRegisters);
  const segmentLocation:MemoryWord=Object.freeze({kind:"memory",address:Object.freeze({base:"bp",displacement:parameter.segmentWord}),
    provenance:"ss",scope:"private-frame"});
  const segmentKey=segmentKeyFromWord(segmentLocation,`immutable-parameter:${parameter.name}`);
  const alias:OffsetAlias=Object.freeze({register,liveAcrossCall:true,pointer:Object.freeze({kind:"far32",
    pointee:parameter.target.kind==="integer"?parameter.target.type:`struct ${parameter.target.structName}`,
    provenance:Object.freeze({kind:"far-segment",key:segmentKey}),location:Object.freeze({kind:"split",
      offset:Object.freeze({kind:"register",register}),segment:segmentLocation})})});
  validateOffsetAlias(alias,frame);
  return Object.freeze({parameter,offsetRegister:register,segmentLocation,segmentKey,alias,saves:frame.saves});
}
function validate(cache:FarParameterCache):void {
  if(!cache||!cache.parameter||"storage" in cache.parameter||!validFarPointerStackPair(cache.parameter)||
      !sameFarPointerTarget(cache.parameter.target,cache.parameter.target)||
      cache.offsetRegister!==cache.alias?.register||cache.segmentLocation?.address.displacement!==cache.parameter.segmentWord||
      cache.segmentLocation.address.base!=="bp"||cache.segmentLocation.provenance!=="ss"||cache.segmentLocation.scope!=="private-frame")
    throw new Error("invalid immutable far parameter cache allocation");
  const expected=segmentKeyFromWord(cache.segmentLocation,`immutable-parameter:${cache.parameter.name}`);
  const p=cache.alias.pointer;
  if(!sameSegmentKey(expected,cache.segmentKey)||p.kind!=="far32"||typeof p.provenance!=="object"||
      !sameSegmentKey(expected,p.provenance.key)||p.location.kind!=="split"||p.location.segment.kind!=="memory"||
      p.location.segment.address.base!=="bp"||p.location.segment.address.displacement!==cache.parameter.segmentWord||
      p.location.segment.provenance!=="ss"||p.location.segment.scope!=="private-frame")
    throw new Error("invalid immutable far parameter cache segment identity");
  validateOffsetAlias(cache.alias,frameContract(cache.saves));
}
function plan(lines:string[],reads:Register[],writes:AbiEffect["writes"],frameReads:number[]):FarParameterCachePlan {
  return Object.freeze({lines:Object.freeze(lines),reads:Object.freeze(reads),effect:Object.freeze({writes:Object.freeze([...writes]),memory:"none"}),frameReads:Object.freeze(frameReads)});
}

/** Establish the offset alias once, after the frame has saved SI or DI. */
export function planFarParameterCacheInit(cache:FarParameterCache):FarParameterCachePlan {
  validate(cache);
  return plan([`    mov ${cache.offsetRegister}, ${farPointerWordAddress(cache.parameter.offsetWord)}`],
    ["bp","ss"],[cache.offsetRegister],[cache.parameter.offsetWord]);
}
export interface FarParameterCacheAccessPlan extends FarParameterCachePlan {
  readonly operand:string;
  readonly offsetRegister:FarParameterCacheRegister;
  readonly segmentProof:EsProof;
}
/** Access the cached pointer without rewriting its offset register. The
 * unchanged segment word remains in the original, positive SS:BP slot. */
export function planFarParameterCacheAccess(cache:FarParameterCache,index:number,encoding:DisplacementEncoding16|undefined,
    mode:"reload"|"reuse",es:EsProof):FarParameterCacheAccessPlan {
  validate(cache);
  const target=cache.parameter.target;
  if(target.kind!=="integer"||target.elementSize>2)throw new Error("far parameter cache access requires 8- or 16-bit integer pointee");
  if(mode!=="reload"&&mode!=="reuse")throw new Error("invalid far parameter cache segment mode");
  const displacement=index*target.elementSize;
  if(!Number.isInteger(index)||!Number.isInteger(displacement)||displacement < -32768||displacement > 32767)
    throw new Error("far parameter cache indexed displacement out of range");
  const address={base:cache.offsetRegister,displacement} as const;
  const segment=resolveSegmentAccess({kind:"far-segment",key:cache.segmentKey},address,es);
  if(mode==="reuse"&&segment.loadEs)throw new Error("segment=reuse requires proven ES identity for immutable far parameter");
  const load=mode==="reload" ? [`    mov es, ${farPointerWordAddress(cache.parameter.segmentWord)}`] : [];
  const base=plan(load,mode==="reload"?[cache.offsetRegister,"bp","ss"]:[cache.offsetRegister,"es"],
    mode==="reload"?["es"]:[],mode==="reload"?[cache.parameter.segmentWord]:[]);
  return Object.freeze({...base,operand:effectiveAddress16({...address,segment:"es",width:target.elementSize as 1|2,encoding}),
    offsetRegister:cache.offsetRegister,segmentProof:holdsEs(cache.segmentKey)});
}
export function planFarParameterCacheReturn(cache:FarParameterCache,target:FarPointerTarget):FarParameterCachePlan {
  validate(cache);
  if(!sameFarPointerTarget(cache.parameter.target,target))throw new Error("far parameter cache return requires compatible pointee type");
  return plan([`    mov.r ax, ${cache.offsetRegister}`,`    mov dx, ${farPointerWordAddress(cache.parameter.segmentWord)}`],
    [cache.offsetRegister,"bp","ss"],["ax","dx"],[cache.parameter.segmentWord]);
}
export function planFarParameterCachePush(cache:FarParameterCache,target:FarPointerTarget):FarParameterCachePlan {
  validate(cache);
  if(!sameFarPointerTarget(cache.parameter.target,target))throw new Error("far parameter cache argument requires compatible pointee type");
  return plan([`    push word ${farPointerWordAddress(cache.parameter.segmentWord)}`,`    push ${cache.offsetRegister}`],
    [cache.offsetRegister,"bp","ss","sp"],["sp"],[cache.parameter.segmentWord]);
}
