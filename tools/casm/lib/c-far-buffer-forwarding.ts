import type { Stmt } from "./c-ast.ts";
import { planArrayDecay } from "./c-array-decay.ts";
import { createFarParameterOffsetCache, planFarParameterCachePush, type FarParameterCacheRegister } from "./c-far-parameter-cache.ts";
import { farPointerWordAddress, type FarPointerParameter, type FarPointerTarget } from "./c-far-pointer.ts";
import { planSplitFarPointerPush, type FarPointerSplitLocal } from "./c-split-far-pointer.ts";
import { sameFarPointerTarget } from "./c-far-return.ts";
import type { StackArray } from "./stack-layout.ts";

export interface FarBufferForwardingMatch {
  readonly callee: string;
  readonly destination: string;
  readonly source: string;
  readonly buffer: string;
}

/** Recognize precisely two ordinary calls using the same private automatic
 * array as a staging buffer. A frontend checks callee semantics, actual
 * pointer/array declarations, and proof of frame/register imports.
 */
export function matchFarBufferForwarding(stmts: readonly Stmt[]): FarBufferForwardingMatch {
  const fail=()=>{throw new Error("far buffer forwarding requires two matching typed string-copy calls via one stack array");};
  const [first,second]=stmts;
  if(stmts.length!==2||first?.kind!=="call"||second?.kind!=="call"||
     Object.keys(first.hints).length||Object.keys(second.hints).length||
     first.value.name!==second.value.name||first.value.args.length!==2||second.value.args.length!==2)
    return fail();
  const [buffer,source]=first.value.args,[destination,forwarded]=second.value.args;
  if(buffer.kind!=="name"||source.kind!=="name"||destination.kind!=="name"||forwarded.kind!=="name"||
     buffer.name!==forwarded.name||new Set([buffer.name,source.name,destination.name,first.value.name]).size!==4)
    return fail();
  return Object.freeze({callee:first.value.name,destination:destination.name,source:source.name,buffer:buffer.name});
}

export interface FarBufferCopyCallee {
  readonly name: string;
  /** Resolved in-image linked far entry; relocation belongs to the caller. */
  readonly segment: number;
  readonly offset: number;
  readonly imageOffset: number;
  readonly convention: "far-caller";
  readonly parameters: readonly [FarPointerTarget,FarPointerTarget];
  /** The callee copies through and including the first NUL. */
  readonly effect: "nul-terminated-byte-copy";
  readonly preserves: readonly string[];
  readonly directionFlag: "requires-clear-preserves-clear";
}

export interface FarBufferForwardingOptions {
  readonly frameBytes: number;
  readonly savedRegisters: readonly FarParameterCacheRegister[];
  readonly destinationOffsetRegister: FarParameterCacheRegister;
  /** The preceding raw code established both halves of the split source,
   * and the original parameter's unchanged offset in its saved register.
   */
  readonly rawImports: "split-source-and-cached-destination";
  /** NUL-inclusive source length fits the buffer and destination. Frame and
   * buffer are ordinary nonvolatile storage disjoint from both strings;
   * source/destination themselves may overlap because of staging.
   * All three spans stay in their respective 16-bit offsets.
   */
  readonly memoryModel: "bounded-nul-disjoint-staging-nonwrapping";
  /** Buffer address denotes a real SS-relative, live automatic array. */
  readonly bufferSegment: "ss";
  readonly directionFlag: "clear";
  readonly destinationSegmentPush: "via-ax" | "memory";
  readonly liveAcross: readonly string[];
}

const preserved=["bp","sp","si","di","ds","ss"] as const;
const clobbered=["ax","bx","cx","dx","es","flags"] as const;

export interface FarBufferForwardingPlan {
  readonly lines: readonly string[];
  readonly preserves: typeof preserved;
  readonly clobbers: typeof clobbered;
  readonly frameReads: readonly number[];
  readonly buffer: StackArray;
  readonly requiresDirectionFlag: "clear";
  readonly leavesDirectionFlag: "clear";
  readonly argumentBytes: 8;
  /** Each invocation has a segment immediate which must retain the
   * independently established executable relocation site. */
  readonly callSegmentRelocations: readonly { readonly lineIndex:number; readonly segment:number }[];
}
const id=(s:string)=>typeof s==="string"&&/^[A-Za-z_]\w*$/.test(s);
const unsignedWord=(n:number)=>Number.isInteger(n)&&n>=0&&n<=0xffff;
const hex=(x:number)=>"0x"+x.toString(16).toUpperCase().padStart(4,"0");

function byteTarget(t:FarPointerTarget):boolean {
  return !!t&&t.kind==="integer"&&t.elementSize===1&&["uint8","int8"].includes(t.type);
}

/**
 * Lower two ordinary C string-copy calls via one typed private BP array.
 *
 * The source is an explicitly imported split far pointer. The destination
 * is an unchanged argument pair whose offset has already been imported
 * into a distinct saved address register. The planner does NOT invent
 * these values or initialize either cache from an unproven raw boundary.
 * Both calls preserve the saved offset registers. SS, not DS, is used for
 * the local buffer, so no shared-data/stack-segment identity is assumed.
 *
 * Caller proves all three NUL-inclusive extents fit, that staging storage
 * and frame/arguments/code are disjoint from the strings, that the strings
 * are ordinary nonvolatile storage, and that DF is clear. Overlap between
 * source and destination is allowed only across the two *separate* calls.
 * No runtime checks, host memory access or address normalization occurs.
 */
export function planFarBufferForwarding(destination:FarPointerParameter,source:FarPointerSplitLocal,
    buffer:StackArray,callee:FarBufferCopyCallee,options:FarBufferForwardingOptions):FarBufferForwardingPlan {
  if(!destination||!source||!buffer||!callee||!options||
     !id(destination.name)||!id(source.name)||!id(buffer.name)||!id(callee.name)||
     new Set([destination.name,source.name,buffer.name,callee.name]).size!==4)
    throw new Error("far buffer forwarding requires independent named typed operands");
  if(!byteTarget(destination.target)||!byteTarget(source.target)||
     !sameFarPointerTarget(destination.target,source.target)||
     callee.parameters?.length!==2||callee.parameters.some(t=>!sameFarPointerTarget(t,destination.target)))
    throw new Error("far buffer forwarding requires matching byte-pointer types");
  if(callee.convention!=="far-caller"||callee.effect!=="nul-terminated-byte-copy"||
     callee.directionFlag!=="requires-clear-preserves-clear"||
     !Array.isArray(callee.preserves)||preserved.some(r=>!callee.preserves.includes(r))||
     !unsignedWord(callee.segment)||!unsignedWord(callee.offset)||
     !Number.isInteger(callee.imageOffset)||callee.imageOffset!==16*callee.segment+callee.offset||
     callee.imageOffset>0xfffff)
    throw new Error("far buffer forwarding requires a resolved typed callee with caller cleanup and preserved frame/offset state");
  if(options.rawImports!=="split-source-and-cached-destination"||
     options.memoryModel!=="bounded-nul-disjoint-staging-nonwrapping"||
     options.bufferSegment!=="ss"||options.directionFlag!=="clear")
    throw new Error("far buffer forwarding requires explicit raw pointer imports, disjoint staging extents, SS and clear DF");
  if(!Array.isArray(options.savedRegisters)||options.savedRegisters.length!==2||
     new Set(options.savedRegisters).size!==2||!options.savedRegisters.includes("si")||
     !options.savedRegisters.includes("di")||source.offsetRegister===options.destinationOffsetRegister||
     !options.savedRegisters.includes(source.offsetRegister)||
     !options.savedRegisters.includes(options.destinationOffsetRegister))
    throw new Error("far buffer forwarding requires distinct saved source and destination offset registers");
  if(options.destinationSegmentPush!=="via-ax"&&options.destinationSegmentPush!=="memory")
    throw new Error("invalid far buffer forwarding destination segment encoding");
  if(!Array.isArray(options.liveAcross)||
     options.liveAcross.some(r=>![...preserved,...clobbered].includes(r as never)))
    throw new Error("invalid far buffer forwarding live-across resource");
  if(options.liveAcross.some(r=>(clobbered as readonly string[]).includes(r)))
    throw new Error("far buffer forwarding would clobber a live value");

  // Independently validate each typed allocation. This also rejects a
  // genuinely malformed imported pointer before selecting any encoding.
  const sourcePush=planSplitFarPointerPush(source,callee.parameters[1]);
  const cached=createFarParameterOffsetCache(destination,options.destinationOffsetRegister,
    options.savedRegisters,[source.offsetRegister],true);
  const destPush=planFarParameterCachePush(cached,callee.parameters[0]);
  const bufferPush=planArrayDecay({kind:"stack",array:buffer,frameBytes:options.frameBytes},
    {kind:"far",target:callee.parameters[0]});
  if(source.segmentWord< -options.frameBytes||source.segmentWord+2>0||
     source.segmentWord<buffer.bpOffset+buffer.count*buffer.elementSize&&
     buffer.bpOffset<source.segmentWord+2)
    throw new Error("far buffer forwarding requires disjoint split-pointer and array frame allocation");
  const forwardedDest=options.destinationSegmentPush==="via-ax"?
    [`    mov ax, word ${farPointerWordAddress(destination.segmentWord)}`,"    push ax",`    push ${cached.offsetRegister}`]:
    [...destPush.lines];
  const call=`    call word ${hex(callee.segment)}:word ${hex(callee.offset)}`;
  const lines=[...sourcePush.lines,...bufferPush.lines];
  const callSegmentRelocations=[{lineIndex:lines.length,segment:callee.segment}];
  lines.push(call,"    add sp, byte 8",...bufferPush.lines,...forwardedDest);
  callSegmentRelocations.push({lineIndex:lines.length,segment:callee.segment});
  lines.push(call,"    add sp, byte 8");
  return Object.freeze({lines:Object.freeze(lines),preserves:Object.freeze(preserved),clobbers:Object.freeze(clobbered),
    frameReads:Object.freeze([source.segmentWord,destination.segmentWord]),buffer:Object.freeze({...buffer}),
    requiresDirectionFlag:"clear",leavesDirectionFlag:"clear",argumentBytes:8,
    callSegmentRelocations:Object.freeze(callSegmentRelocations.map(r=>Object.freeze(r)))});
}
