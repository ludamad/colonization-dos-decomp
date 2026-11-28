/** Small semantic/ABI contract for segmented 16-bit C lowering.
 *
 * Orthogonal axes: pointer representation, pointee provenance, storage
 * location, and register/memory effects. This module emits no x86 opcodes.
 */
export type Reg16 = "ax" | "bx" | "cx" | "dx" | "si" | "di" | "bp" | "sp";
export type SegReg = "ds" | "ss" | "cs" | "es";
export type Register = Reg16 | SegReg;
export type EffectRegister = Register | "flags";
export type OffsetAliasReg = "bx" | "si" | "di";
export type AddressBase = "direct" | "bx" | "bp" | "si" | "di" | "bx+si" | "bx+di" | "bp+si" | "bp+di";
export type MemoryScope = "shared" | "private-frame";

export interface EffectiveAddress {
  readonly base: AddressBase;
  readonly displacement: number;
}

export interface Dependencies {
  readonly registers: readonly Register[];
  readonly readsShared: boolean;
  readonly readsPrivateFrame: boolean;
}
export interface SegmentKey {
  /** Identity includes the semantic value/version, not just its storage slot. */
  readonly identity: string;
  readonly dependencies: Dependencies;
}
export interface FarSegment { readonly kind: "far-segment"; readonly key: SegmentKey; }
export type ConcreteProvenance = "ds" | "ss" | "cs" | FarSegment;
export type Provenance = ConcreteProvenance | "null" | "unknown";
export type NearProvenance = "ds" | "ss" | "cs" | "null" | "unknown";

export type WordLocation =
  | { readonly kind: "register"; readonly register: Reg16 }
  | { readonly kind: "segment-register"; readonly register: SegReg }
  | { readonly kind: "immediate"; readonly value: number }
  | MemoryWord;
export interface MemoryWord {
  readonly kind: "memory";
  readonly address: EffectiveAddress;
  /** Segment of the storage word itself, not of the pointer stored there. */
  readonly provenance: ConcreteProvenance;
  /** private-frame means proved nonescaping, not simply BP-relative. */
  readonly scope: MemoryScope;
}
export type FarLocation =
  | { readonly kind: "contiguous"; readonly offsetWord: MemoryWord }
  | { readonly kind: "split"; readonly offset: WordLocation; readonly segment: WordLocation };
export type PointerValue =
  | { readonly kind: "near16"; readonly pointee: string; readonly provenance: NearProvenance; readonly location: WordLocation }
  | { readonly kind: "far32"; readonly pointee: string; readonly provenance: Provenance; readonly location: FarLocation };

const REGS = new Set<Register>(["ax","bx","cx","dx","si","di","bp","sp","ds","ss","cs","es"]);
const SEGREGS = new Set<SegReg>(["ds","ss","cs","es"]);
const BASES = new Set<AddressBase>(["direct","bx","bp","si","di","bx+si","bx+di","bp+si","bp+di"]);
function word(value: number): boolean { return Number.isInteger(value)&&value>=0&&value<=0xFFFF; }
function label(value: string): boolean { return typeof value==="string"&&value.length>0&&!/[\x00-\x1F]/.test(value); }
function checkAddress(a: EffectiveAddress, bytes=1): void {
  if(!a||!BASES.has(a.base)||!Number.isInteger(a.displacement)) throw new Error("invalid 16-bit effective address");
  const min=a.base==="direct"?0:-32768;
  const max=a.base.startsWith("bp")?32767:65535;
  if(a.displacement<min||a.displacement+bytes-1>max)throw new Error("segmented location exceeds displacement range");
}

export function hardwareDefaultSegment(address: EffectiveAddress): "ds" | "ss" {
  checkAddress(address);
  return address.base.startsWith("bp")?"ss":"ds";
}

function normalizedDeps(deps: Dependencies): Dependencies {
  if(!deps||!Array.isArray(deps.registers)||[...deps.registers].some(r=>!REGS.has(r))||
      typeof deps.readsShared!=="boolean"||typeof deps.readsPrivateFrame!=="boolean")
    throw new Error("invalid segmented dependency set");
  return Object.freeze({registers:Object.freeze([...new Set(deps.registers)].sort()),
    readsShared:deps.readsShared,readsPrivateFrame:deps.readsPrivateFrame});
}
function key(identity: string,deps: Dependencies): SegmentKey {
  if(!label(identity))throw new Error("segment proof requires semantic identity");
  return Object.freeze({identity,dependencies:normalizedDeps(deps)});
}
function validKey(k: SegmentKey): void { key(k?.identity,k?.dependencies); }
export function sameSegmentKey(a: SegmentKey,b: SegmentKey): boolean {
  validKey(a);validKey(b);
  const aa=normalizedDeps(a.dependencies),bb=normalizedDeps(b.dependencies);
  return a.identity===b.identity&&aa.registers.join(",")===bb.registers.join(",")&&
    aa.readsShared===bb.readsShared&&aa.readsPrivateFrame===bb.readsPrivateFrame;
}
export function fixedSegmentKey(segment: "ds"|"ss"|"cs"): SegmentKey {
  if(segment!=="ds"&&segment!=="ss"&&segment!=="cs")throw new Error("invalid fixed segment source");
  return key(`fixed:${segment}`,{registers:[segment],readsShared:false,readsPrivateFrame:false});
}
export function literalSegmentKey(value: number,kind: "absolute"|"load-relative"="absolute"): SegmentKey {
  if(!word(value)||(kind!=="absolute"&&kind!=="load-relative"))throw new Error("invalid constant segment source");
  return key(`literal:${kind}:${value}`,{registers:[],readsShared:false,readsPrivateFrame:false});
}

function validateConcrete(provenance: ConcreteProvenance): void {
  if(provenance==="ds"||provenance==="ss"||provenance==="cs")return;
  if(typeof provenance!=="object"||!provenance||provenance.kind!=="far-segment")throw new Error("memory storage requires concrete provenance");
  validKey(provenance.key);
}
function validateMemory(loc: MemoryWord,bytes=2): void {
  checkAddress(loc.address,bytes);validateConcrete(loc.provenance);
  if(loc.scope!=="shared"&&loc.scope!=="private-frame")throw new Error("invalid memory scope");
  if(loc.scope==="private-frame"&&(loc.provenance!=="ss"||loc.address.base!=="bp"))
    throw new Error("private-frame storage requires proved SS:BP location");
}
export function validateWordLocation(loc: WordLocation): void {
  if(!loc)throw new Error("missing word location");
  switch(loc.kind) {
    case "register": if(!REGS.has(loc.register)||SEGREGS.has(loc.register as SegReg))throw new Error("invalid word register");return;
    case "segment-register": if(!SEGREGS.has(loc.register))throw new Error("invalid segment register");return;
    case "immediate": if(!word(loc.value))throw new Error("invalid immediate word");return;
    case "memory": validateMemory(loc);return;
    default: throw new Error("unknown word location");
  }
}
function provenanceIdentity(p: ConcreteProvenance): string {
  return typeof p==="string"?p:JSON.stringify([p.key.identity,normalizedDeps(p.key.dependencies)]);
}
function locationIdentity(loc: WordLocation): string {
  switch(loc.kind) {
    case "register":case "segment-register":return `${loc.kind}:${loc.register}`;
    case "immediate":return `immediate:${loc.value}`;
    case "memory":return JSON.stringify([loc.kind,loc.address.base,loc.address.displacement,provenanceIdentity(loc.provenance),loc.scope]);
  }
}
function dependenciesOf(loc: WordLocation): Dependencies {
  validateWordLocation(loc);
  if(loc.kind==="immediate")return normalizedDeps({registers:[],readsShared:false,readsPrivateFrame:false});
  if(loc.kind==="register"||loc.kind==="segment-register")return normalizedDeps({registers:[loc.register],readsShared:false,readsPrivateFrame:false});
  const regs=loc.address.base==="direct"?[]:loc.address.base.split("+") as Register[];
  if(typeof loc.provenance==="string")regs.push(loc.provenance);
  else regs.push("es",...loc.provenance.key.dependencies.registers);
  return normalizedDeps({registers:regs,
    readsShared:loc.scope==="shared"||(typeof loc.provenance!=="string"&&loc.provenance.key.dependencies.readsShared),
    readsPrivateFrame:loc.scope==="private-frame"||(typeof loc.provenance!=="string"&&loc.provenance.key.dependencies.readsPrivateFrame)});
}
export function segmentKeyFromWord(loc: WordLocation,version: string): SegmentKey {
  validateWordLocation(loc);
  if(!label(version))throw new Error("dynamic segment requires an explicit value version");
  return key(JSON.stringify(["word",locationIdentity(loc),version]),dependenciesOf(loc));
}

export function farWords(location: FarLocation): Readonly<{offset:WordLocation;segment:WordLocation}> {
  if(!location)throw new Error("missing far-pointer storage");
  if(location.kind==="contiguous") {
    const lo=location.offsetWord;
    if(lo?.kind!=="memory")throw new Error("contiguous far storage requires a memory slot");
    validateMemory(lo,4);
    const hi: MemoryWord=Object.freeze({...lo,address:Object.freeze({...lo.address,displacement:lo.address.displacement+2})});
    return Object.freeze({offset:lo,segment:hi});
  }
  if(location.kind!=="split")throw new Error("unknown far-pointer storage");
  const {offset,segment}=location;
  validateWordLocation(offset);validateWordLocation(segment);
  // Equal literal values are legitimate (including NULL). Two overlapping
  // writable storage words cannot model independent pointer halves.
  if(offset.kind!=="immediate"&&segment.kind!=="immediate") {
    const same=locationIdentity(offset)===locationIdentity(segment);
    const overlap=offset.kind==="memory"&&segment.kind==="memory"&&offset.address.base===segment.address.base&&
      provenanceIdentity(offset.provenance)===provenanceIdentity(segment.provenance)&&Math.abs(offset.address.displacement-segment.address.displacement)<2;
    if(same||overlap)throw new Error("far pointer halves overlap");
  }
  return Object.freeze({offset,segment});
}
export function validatePointerValue(pointer: PointerValue): void {
  if(!pointer||!label(pointer.pointee))throw new Error("pointer requires a pointee type identity");
  const prov=pointer.provenance;
  if(pointer.kind==="near16") {
    if(prov!=="ds"&&prov!=="ss"&&prov!=="cs"&&prov!=="null"&&prov!=="unknown")throw new Error("near pointer cannot carry far segment provenance");
    validateWordLocation(pointer.location);
    if(prov==="null"&&(pointer.location.kind!=="immediate"||pointer.location.value!==0))throw new Error("null pointer requires explicit zero representation");
  } else if(pointer.kind==="far32") {
    if(prov!=="null"&&prov!=="unknown")validateConcrete(prov);
    const {offset,segment}=farWords(pointer.location);
    if(prov==="null"&&(offset.kind!=="immediate"||offset.value!==0||segment.kind!=="immediate"||segment.value!==0))
      throw new Error("far null pointer requires both zero words");
  } else throw new Error("unknown pointer representation");
}

/** Preserve the source provenance while constructing a segmented value.
 * Prefix/segment-register substitutions for an explicitly equal SS/DS
 * memory model are a later encoding choice, not a semantic rewrite. */
export function widenNearPointer(pointer: Extract<PointerValue,{kind:"near16"}>): Extract<PointerValue,{kind:"far32"}> {
  validatePointerValue(pointer);
  if(pointer.kind!=="near16"||pointer.provenance==="unknown")throw new Error("near widening requires concrete segment provenance");
  const segment:WordLocation=pointer.provenance==="null"?{kind:"immediate",value:0}:
    {kind:"segment-register",register:pointer.provenance};
  const value:Extract<PointerValue,{kind:"far32"}>={kind:"far32",pointee:pointer.pointee,provenance:pointer.provenance,
    location:{kind:"split",offset:pointer.location,segment}};
  validatePointerValue(value);
  return Object.freeze({...value,location:Object.freeze(value.location)});
}

export type EsProof = {readonly kind:"unknown"} | {readonly kind:"holds";readonly key:SegmentKey};
export const UNKNOWN_ES: EsProof = Object.freeze({kind:"unknown"});
export function holdsEs(keyValue: SegmentKey): EsProof {
  return Object.freeze({kind:"holds",key:key(keyValue.identity,keyValue.dependencies)});
}
export function joinEs(a: EsProof,b: EsProof): EsProof {
  return a.kind==="holds"&&b.kind==="holds"&&sameSegmentKey(a.key,b.key)?holdsEs(a.key):UNKNOWN_ES;
}
export interface AccessPolicy {
  /** Equality of segments is a separate, explicit model fact; the policy
   * must also choose whether to elide the byte-level prefix. */
  readonly ssEqualsDs?: boolean;
  readonly elideDsOnSs?: boolean;
  readonly elideSsOnDs?: boolean;
}
export type SegmentAccess = {readonly prefix: SegReg | null;readonly loadEs?: SegmentKey};
export function resolveSegmentAccess(provenance: Provenance,address: EffectiveAddress,
                                     es: EsProof=UNKNOWN_ES,policy: AccessPolicy={}): SegmentAccess {
  const hw=hardwareDefaultSegment(address);
  if(provenance==="null"||provenance==="unknown")throw new Error("dereference requires concrete segment provenance");
  validateConcrete(provenance);
  if(typeof provenance==="string") {
    const elide=provenance===hw||policy.ssEqualsDs===true&&(
      provenance==="ds"&&hw==="ss"&&policy.elideDsOnSs===true||provenance==="ss"&&hw==="ds"&&policy.elideSsOnDs===true);
    return Object.freeze({prefix:elide?null:provenance});
  }
  const active=es.kind==="holds"&&sameSegmentKey(es.key,provenance.key);
  return Object.freeze({prefix:"es",...(!active?{loadEs:provenance.key}:{})});
}

export interface AbiEffect {
  readonly writes: readonly EffectRegister[];
  readonly memory: "none" | "shared" | "all";
}
export const DEFAULT_CALL_EFFECT: AbiEffect=Object.freeze({writes:Object.freeze(["ax","bx","cx","dx","es","flags"] as const),memory:"shared"});
function validateEffect(effect: AbiEffect): void {
  if(!effect||!Array.isArray(effect.writes)||[...effect.writes].some(r=>r!=="flags"&&!REGS.has(r))||
      effect.memory!=="none"&&effect.memory!=="shared"&&effect.memory!=="all")throw new Error("invalid ABI effect");
}
function dependencyClobbered(dep: Dependencies,effect: AbiEffect): boolean {
  return dep.registers.some(r=>effect.writes.includes(r))||dep.readsShared&&effect.memory!=="none"||dep.readsPrivateFrame&&effect.memory==="all";
}
export function applyEsEffect(es: EsProof,effect: AbiEffect): EsProof {
  validateEffect(effect);
  if(es.kind==="unknown")return UNKNOWN_ES;
  validKey(es.key);
  return effect.writes.includes("es")||dependencyClobbered(es.key.dependencies,effect)?UNKNOWN_ES:holdsEs(es.key);
}
export interface FrameContract {readonly saves:readonly ("si"|"di")[];readonly restores:readonly ("si"|"di")[];}
export function frameContract(saves: readonly ("si"|"di")[]): FrameContract {
  if(!Array.isArray(saves)||[...saves].some(reg=>reg!=="si"&&reg!=="di")||new Set(saves).size!==saves.length)throw new Error("invalid ordered SI/DI frame saves");
  return Object.freeze({saves:Object.freeze([...saves]),restores:Object.freeze([...saves].reverse())});
}
export interface OffsetAlias {
  readonly register: OffsetAliasReg;
  readonly pointer: PointerValue;
  readonly liveAcrossCall: boolean;
}
/** Check actual storage at the call boundary. A legalizer that spills must
 * change the live location to the explicit spill slot; no boolean spill
 * exemption can hide a live caller-clobbered register. */
export function validateOffsetAlias(alias: OffsetAlias,frame: FrameContract,
                                    callEffect: AbiEffect=DEFAULT_CALL_EFFECT): void {
  if(!alias||!frame||!Array.isArray(frame.restores))throw new Error("pointer alias requires a frame contract");
  validatePointerValue(alias.pointer);validateEffect(callEffect);
  const checked=frameContract(frame.saves);
  if(frame.restores.join(",")!==checked.restores.join(","))throw new Error("frame restores must reverse saves");
  if(alias.register!=="bx"&&alias.register!=="si"&&alias.register!=="di")throw new Error("pointer alias requires BX/SI/DI");
  if(alias.register!=="bx"&&!checked.saves.includes(alias.register))throw new Error(`pointer alias ${alias.register.toUpperCase()} requires a saved register`);
  if(typeof alias.liveAcrossCall!=="boolean")throw new Error("pointer alias requires known call lifetime");
  const words=alias.pointer.kind==="near16"?{offset:alias.pointer.location}:farWords(alias.pointer.location);
  if(words.offset.kind!=="register"||words.offset.register!==alias.register)throw new Error("alias offset is not resident in declared register");
  if(alias.liveAcrossCall) {
    if(dependencyClobbered(dependenciesOf(words.offset),callEffect)||
       "segment" in words&&dependencyClobbered(dependenciesOf(words.segment),callEffect))throw new Error("live pointer alias storage clobbered across call");
    // Even a near pointer's offset is not sufficient if its segment ceases
    // to be the same segment. Dynamic far provenance must remain provable.
    const p=alias.pointer.provenance;
    if(typeof p==="object"?dependencyClobbered(p.key.dependencies,callEffect):
      p!=="unknown"&&p!=="null"&&callEffect.writes.includes(p))throw new Error("live pointer alias provenance clobbered across call");
  }
}
