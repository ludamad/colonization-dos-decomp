import { stackArrayAddress, type StackArray, type StackElementType } from "./stack-layout.ts";
import type { FarPointerTarget } from "./c-far-pointer.ts";
import { sameFarPointerTarget } from "./c-far-return.ts";
import { widenNearPointer, farWords, resolveSegmentAccess, type PointerValue } from "./segmented-ir.ts";

export type DecayElementType = StackElementType | "int32" | "uint32";
export type DecayArraySource =
  | {readonly kind: "stack"; readonly array: StackArray; readonly frameBytes: number}
  | {readonly kind: "data"; readonly name: string; readonly type: DecayElementType;
     readonly elementSize: 1 | 2 | 4; readonly count: number; readonly address: number};
export type DecayPointerTarget =
  | {readonly kind: "near"; readonly type: DecayElementType}
  | {readonly kind: "far"; readonly target: FarPointerTarget};
export interface ArrayDecayOptions {
  /** Stack address preparation uses AX before pushing either kind of pointer. */
  readonly liveAX?: boolean;
  /** Required for a one-word stack offset interpreted as a near DS pointer. */
  readonly stackNearDataSegment?: "same";
}
export interface ArrayDecayPlan {
  readonly lines: readonly string[];
  readonly stackBytes: 2 | 4;
  readonly clobbers: readonly ("ax")[];
  readonly sourceSegment: "ds" | "ss";
  readonly requiresSharedDataStack: boolean;
}

function elementSize(type: DecayElementType): number {
  switch (type) {
    case "int8": case "uint8": return 1;
    case "int16": case "uint16": return 2;
    case "int32": case "uint32": return 4;
    default: throw new Error("array decay requires a supported integer element type");
  }
}
function hex(value: number): string {
  return "0x" + value.toString(16).toUpperCase().padStart(4, "0");
}

/**
 * Plan stack pushes for decay of an existing typed array to a compatible
 * pointer parameter. Source array metadata identifies the actual object,
 * not a scalar value that happens to hold an address.
 *
 * Stack arrays have SS-relative storage. A far pointer must retain SS;
 * a near pointer needs a separately established shared DS/SS data model.
 * Static arrays reside in DS, so no scratch register or segment
 * assumption is required for either width. The caller proves that DS/SS
 * designate the active data/frame segments and handles argument order and
 * cleanup according to its callee ABI.
 */
export function planArrayDecay(source: DecayArraySource, target: DecayPointerTarget,
                              options: ArrayDecayOptions = {}): ArrayDecayPlan {
  if (source.kind !== "stack" && source.kind !== "data")
    throw new Error("array decay requires known stack or data array storage");
  if (target.kind !== "near" && target.kind !== "far")
    throw new Error("array decay requires a typed pointer target");
  const array = source.kind === "stack" ? source.array : source;
  const size = elementSize(array.type);
  if (!/^[A-Za-z_]\w*$/.test(array.name) || array.elementSize !== size ||
      !Number.isSafeInteger(array.count) || array.count < 1 ||
      !Number.isSafeInteger(array.count * size))
    throw new Error("array decay requires valid typed array bounds");
  const far = target.kind === "far";
  const typeMatches = target.kind === "far" ?
    sameFarPointerTarget({kind:"integer",type:array.type,elementSize:array.elementSize}, target.target) :
    size <= 2 && elementSize(target.type) === size && target.type === array.type;
  if (!typeMatches)
    throw new Error("array decay requires matching integer pointee type");

  const lines: string[] = [];
  let requiresSharedDataStack = false;
  // Carry C array storage provenance into pointer widening, rather than
  // choosing a segment register merely from the destination encoding.
  const segmentWord = (pointer: Extract<PointerValue,{kind:"near16"}>): string => {
    const segment=farWords(widenNearPointer(pointer).location).segment;
    if(segment.kind!=="segment-register")throw new Error("array decay requires a concrete segment register");
    return segment.register;
  };
  if (source.kind === "stack") {
    const frameSize = source.frameBytes, offset = source.array.bpOffset;
    if (size > 2 || !Number.isInteger(frameSize) || frameSize < 1 || frameSize > 0x7ffe ||
        !Number.isInteger(offset) || offset >= 0 || offset < -frameSize ||
        offset + array.count * size > 0)
      throw new Error("stack array decay requires object inside the allocated BP frame");
    if (options.liveAX)
      throw new Error("stack array decay would overwrite live AX");
    if (!far && options.stackNearDataSegment !== "same")
      throw new Error("near stack array decay requires established shared DS/SS segment");
    if(!far&&resolveSegmentAccess("ss",{base:"bx",displacement:0},undefined,
        {ssEqualsDs:options.stackNearDataSegment==="same",elideSsOnDs:true}).prefix!==null)
      throw new Error("near stack array decay requires established shared DS/SS segment");
    requiresSharedDataStack = !far;
    // LEA computes the offset only. A far argument pushes SS before that
    // offset. A near argument pushes the offset alone under shared DS/SS.
    lines.push(`    lea ax, ${stackArrayAddress(source.array)}`);
    if (far) lines.push(`    push ${segmentWord({kind:"near16",pointee:array.type,provenance:"ss",location:{kind:"register",register:"ax"}})}`);
    lines.push("    push ax");
  } else {
    if (!Number.isInteger(source.address) || source.address < 0 ||
        source.address + array.count * size > 0x10000)
      throw new Error("data array decay requires object within DS");
    if (far) lines.push(`    push ${segmentWord({kind:"near16",pointee:array.type,provenance:"ds",location:{kind:"immediate",value:source.address}})}`);
    // Always use the complete address word, including offsets <= 127.
    lines.push(`    push word ${hex(source.address)}`);
  }
  return Object.freeze({
    lines:Object.freeze(lines),
    stackBytes:far?4:2,
    clobbers:Object.freeze(source.kind==="stack"?["ax"] as const:[]),
    sourceSegment:source.kind==="stack"?"ss":"ds",
    requiresSharedDataStack,
  });
}
