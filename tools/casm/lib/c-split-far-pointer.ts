import { parseFarPointerParameter, farPointerWordAddress, type FarPointerDeclaration, type FarPointerTarget, type FarPointerStackPair } from "./c-far-pointer.ts";
import { sameFarPointerTarget } from "./c-far-return.ts";
import { effectiveAddress16, type DisplacementEncoding16 } from "./c-effective-address.ts";
import { holdsEs, resolveSegmentAccess, segmentKeyFromWord, type EsProof } from "./segmented-ir.ts";

export type SplitFarOffsetRegister = "si" | "di";
export type SplitFarRegister = "ax" | "dx" | "si" | "di" | "es";

// A normal C far pointer value with a target allocation choice. The offset
// is in a callee-preserved address register; the segment owns one BP word.
// It is not represented as two independent C variables or raw registers.
export interface SplitFarPointerDeclaration extends FarPointerDeclaration {
  readonly offsetRegister: SplitFarOffsetRegister;
}
export interface FarPointerSplitLocal extends SplitFarPointerDeclaration {
  readonly storage: "split-local";
  readonly stackBytes: 2;
  readonly stackSlots: 1;
  readonly bpOffset: number;
  readonly segmentWord: number;
}

export function isSplitFarPointerLocal(pointer: FarPointerStackPair | FarPointerSplitLocal): pointer is FarPointerSplitLocal {
  return "storage" in pointer && pointer.storage==="split-local";
}

export function parseSplitFarPointerLocal(declaration: string): SplitFarPointerDeclaration | undefined {
  const match = /^(.*?)\s+@split=(si|di)$/.exec(declaration);
  if (!match || match[0] !== declaration) return undefined;
  const pointer = parseFarPointerParameter(match[1]);
  return pointer && Object.freeze({...pointer,offsetRegister:match[2] as SplitFarOffsetRegister});
}

function validSegmentWord(word: number): boolean {
  return Number.isInteger(word) && word % 2 === 0 && word >= -0x8000 && word <= -2;
}

export function createSplitFarPointerLocal(declaration: SplitFarPointerDeclaration, segmentWord: number,
                                        savedRegisters: readonly string[], occupiedRegisters: readonly string[] = []): FarPointerSplitLocal {
  if (!validSegmentWord(segmentWord)) throw new Error("split far pointer requires an aligned negative BP segment slot");
  if (!declaration || declaration.kind !== "far-pointer" ||
      !sameFarPointerTarget(declaration.target,declaration.target) || !/^[A-Za-z_]\w*$/.test(declaration.name) ||
      !["si","di"].includes(declaration.offsetRegister))
    throw new Error("split far pointer requires a typed pointer and SI or DI offset allocation");
  if (!savedRegisters.includes(declaration.offsetRegister))
    throw new Error("split far pointer requires its offset register to be callee-preserved in the frame");
  if (occupiedRegisters.includes(declaration.offsetRegister))
    throw new Error("split far pointer offset register conflicts with existing allocation");
  return Object.freeze({...declaration,storage:"split-local",stackBytes:2,stackSlots:1,bpOffset:segmentWord,segmentWord});
}

function validate(pointer: FarPointerSplitLocal): void {
  if (!pointer || pointer.storage !== "split-local" || pointer.kind !== "far-pointer" ||
      pointer.stackBytes !== 2 || pointer.stackSlots !== 1 || !validSegmentWord(pointer.segmentWord) ||
      pointer.bpOffset !== pointer.segmentWord || !["si","di"].includes(pointer.offsetRegister) ||
      !sameFarPointerTarget(pointer.target,pointer.target))
    throw new Error("invalid split far pointer allocation");
}

export interface SplitFarPointerPlan {
  readonly lines: readonly string[];
  readonly reads: readonly SplitFarRegister[];
  /** Registers physically written; the integrating allocator owns liveness. */
  readonly clobbers: readonly SplitFarRegister[];
  readonly frameReads: readonly number[];
  readonly frameWrites: readonly number[];
  readonly flags: "preserved" | "zero-test";
}
function plan(lines: string[], reads: SplitFarRegister[], clobbers: SplitFarRegister[], frameReads: number[],
              frameWrites: number[], flags: SplitFarPointerPlan["flags"] = "preserved"): SplitFarPointerPlan {
  return Object.freeze({lines:Object.freeze(lines),reads:Object.freeze(reads),clobbers:Object.freeze(clobbers),
    frameReads:Object.freeze(frameReads),frameWrites:Object.freeze(frameWrites),flags});
}

// Assign a typed pointer result from the established DX:AX ABI. The only
// modified register is the pointer's own offset allocation.
export function planSplitFarPointerStore(pointer: FarPointerSplitLocal, sourceTarget: FarPointerTarget): SplitFarPointerPlan {
  validate(pointer);
  if (!sameFarPointerTarget(pointer.target,sourceTarget)) throw new Error("split far pointer store requires compatible pointee type");
  return plan([`    mov.r ${pointer.offsetRegister}, ax`,`    mov ${farPointerWordAddress(pointer.segmentWord)}, dx`],
    ["ax","dx"],[pointer.offsetRegister],[],[pointer.segmentWord]);
}

// Null compares both words; do not normalize or equate aliasing segmented
// addresses. Offset and segment storage remain unchanged. The selected
// scratch register must be dead or replaceable at this point in C.
export function planSplitFarPointerNullTest(pointer: FarPointerSplitLocal, scratch: "ax" | "dx" = "ax"): SplitFarPointerPlan {
  validate(pointer);
  if (scratch!=="ax"&&scratch!=="dx") throw new Error("split far pointer null test requires AX or DX scratch");
  return plan([`    mov.r ${scratch}, ${pointer.offsetRegister}`,`    or ${scratch}, ${farPointerWordAddress(pointer.segmentWord)}`],
    [pointer.offsetRegister],[scratch],[pointer.segmentWord],[],"zero-test");
}

// A direct ES load uses the pointer's existing offset register. No LES or
// copy into BX is needed; the pointer stays available for later operations.
export interface SplitFarPointerAccessPlan extends SplitFarPointerPlan {
  readonly offsetRegister: SplitFarOffsetRegister;
  readonly segmentRegister: "es";
  readonly operand: string;
}
export function planSplitFarPointerAccess(pointer: FarPointerSplitLocal, index: number,
                                         encoding?: DisplacementEncoding16): SplitFarPointerAccessPlan {
  validate(pointer);
  if (pointer.target.kind !== "integer" || pointer.target.elementSize > 2)
    throw new Error("split far pointer indexed access requires 8- or 16-bit integer pointee");
  const displacement=index*pointer.target.elementSize;
  if (!Number.isInteger(index)||!Number.isInteger(displacement)||displacement < -32768||displacement > 32767)
    throw new Error("split far pointer indexed access displacement out of range");
  const operand=effectiveAddress16({base:pointer.offsetRegister,segment:"es",width:pointer.target.elementSize as 1|2,displacement,encoding});
  const base=plan([`    mov es, ${farPointerWordAddress(pointer.segmentWord)}`],
    [pointer.offsetRegister],["es"],[pointer.segmentWord],[]);
  return Object.freeze({...base,offsetRegister:pointer.offsetRegister,segmentRegister:"es",operand});
}

/** Checked ES reuse is a separate allocation/encoding choice. The segment
 * slot is nonescaping compiler-owned frame storage; the caller advances
 * its semantic version whenever the pointer's segment is written. */
export function planSplitFarPointerSegmentAccess(pointer: FarPointerSplitLocal, index: number,
    encoding: DisplacementEncoding16|undefined, mode:"reload"|"reuse", proof:EsProof, version:string):
    {plan:SplitFarPointerAccessPlan; proof:EsProof} {
  const access=planSplitFarPointerAccess(pointer,index,encoding);
  const key=segmentKeyFromWord({kind:"memory",address:{base:"bp",displacement:pointer.segmentWord},
    provenance:"ss",scope:"private-frame"},version);
  if(mode!=="reload"&&mode!=="reuse")throw new Error("invalid split far pointer segment mode");
  const resolved=resolveSegmentAccess({kind:"far-segment",key},
    {base:pointer.offsetRegister,displacement:index*(pointer.target.kind==="integer"?pointer.target.elementSize:1)},proof);
  if(mode==="reuse"&&resolved.loadEs)throw new Error("segment=reuse requires proven ES identity for current split far pointer segment");
  const planned=mode==="reuse"?Object.freeze({...access,lines:Object.freeze([]),clobbers:Object.freeze([]),frameReads:Object.freeze([])}):access;
  return {plan:planned,proof:holdsEs(key)};
}

export function planSplitFarPointerReturn(pointer: FarPointerSplitLocal, destinationTarget: FarPointerTarget): SplitFarPointerPlan {
  validate(pointer);
  if (!sameFarPointerTarget(pointer.target,destinationTarget)) throw new Error("split far pointer return requires compatible pointee type");
  return plan([`    mov.r ax, ${pointer.offsetRegister}`,`    mov dx, ${farPointerWordAddress(pointer.segmentWord)}`],
    [pointer.offsetRegister],["ax","dx"],[pointer.segmentWord],[]);
}

export function planSplitFarPointerPush(pointer: FarPointerSplitLocal, destinationTarget: FarPointerTarget): SplitFarPointerPlan {
  validate(pointer);
  if (!sameFarPointerTarget(pointer.target,destinationTarget)) throw new Error("split far pointer argument requires compatible pointee type");
  return plan([`    push word ${farPointerWordAddress(pointer.segmentWord)}`,`    push ${pointer.offsetRegister}`],
    [pointer.offsetRegister],[],[pointer.segmentWord],[]);
}

// Proof of value identity, produced only after a typed pair is installed in
// its split local. It tracks each physical half independently: null tests
// may change the segment scratch register while still preserving AX.
export interface SplitFarRegisterFacts {
  readonly pointer: string;
  readonly offsetAX: boolean;
  readonly segmentDX: boolean;
}
export function splitFarRegisterFacts(pointer: FarPointerSplitLocal): SplitFarRegisterFacts {
  validate(pointer);
  return Object.freeze({pointer:pointer.name,offsetAX:true,segmentDX:true});
}
export function intersectSplitFarRegisterFacts(a: SplitFarRegisterFacts | undefined,b: SplitFarRegisterFacts | undefined): SplitFarRegisterFacts | undefined {
  if(!a||!b||a.pointer!==b.pointer)return undefined;
  const offsetAX=a.offsetAX&&b.offsetAX,segmentDX=a.segmentDX&&b.segmentDX;
  return offsetAX||segmentDX?Object.freeze({pointer:a.pointer,offsetAX,segmentDX}):undefined;
}
export function planSplitFarPointerPairNullTest(pointer: FarPointerSplitLocal, facts: SplitFarRegisterFacts | undefined, encoding:"reg"|"rm"="reg"):
    {plan: SplitFarPointerPlan; facts: SplitFarRegisterFacts} {
  validate(pointer);
  if(facts?.pointer!==pointer.name||!facts.offsetAX||!facts.segmentDX)
    throw new Error("split far pointer pair null test requires proven AX offset and DX segment");
  if(encoding!=="reg"&&encoding!=="rm")throw new Error("invalid split far pointer OR encoding");
  return {plan:plan([`    ${encoding==="reg"?"or.r":"or"} dx, ax`],["ax","dx"],["dx"],[],[],"zero-test"),
    facts:Object.freeze({pointer:pointer.name,offsetAX:true,segmentDX:false})};
}
export function planSplitFarPointerProvenReturn(pointer: FarPointerSplitLocal, destinationTarget: FarPointerTarget,
    facts:SplitFarRegisterFacts|undefined, mode:"offset-ax"|"pair"): SplitFarPointerPlan {
  validate(pointer);
  if(mode!=="offset-ax"&&mode!=="pair")throw new Error("invalid split far pointer return mode");
  if(!sameFarPointerTarget(pointer.target,destinationTarget))throw new Error("split far pointer return requires compatible pointee type");
  if(facts?.pointer!==pointer.name||!facts.offsetAX||mode==="pair"&&!facts.segmentDX)
    throw new Error("split far pointer return requires proven requested AX/DX result values");
  return mode==="pair"?plan([], ["ax","dx"],[],[],[]):
    plan([`    mov dx, ${farPointerWordAddress(pointer.segmentWord)}`],["ax"],["dx"],[pointer.segmentWord],[]);
}
