// Typed, word-aligned automatic storage in the Borland BP frame. The
// declaration vocabulary and 32-bit integer representation are shared with
// stack parameters, but a local's pair is wholly below BP.
import { parseWideParameter, type WideIntegerType, type WideParameterDeclaration } from "./c-wide-parameter.ts";

export interface WideLocal extends WideParameterDeclaration {
  readonly storage: "local";
  readonly stackBytes: 4;
  readonly stackSlots: 2;
  readonly bpOffset: number;
  readonly lowWord: number;
  readonly highWord: number;
}

export type WideLocalWordOrder = "low-high" | "high-low";
export const parseWideLocal = parseWideParameter;

function validType(type: unknown): type is WideIntegerType {
  return type === "int32" || type === "uint32";
}
function validDeclaration(declaration: WideParameterDeclaration): boolean {
  return declaration?.kind === "wide-integer" && validType(declaration.type) &&
    typeof declaration.name === "string" && /^[A-Za-z_]\w*$/.test(declaration.name);
}
function validOffset(offset: number): boolean {
  // Match existing automatic storage extent limits (0x7FFE bytes), and
  // keep the high word at BP-2 or lower to avoid saved BP / return data.
  return Number.isInteger(offset) && offset % 2 === 0 && offset >= -0x7FFE && offset <= -4;
}
export function createWideLocal(declaration: WideParameterDeclaration, bpOffset: number): WideLocal {
  if (!validDeclaration(declaration)) throw new Error("wide local requires a typed 32-bit integer declaration");
  if (!validOffset(bpOffset)) throw new Error("wide local exceeds aligned automatic BP frame range");
  return Object.freeze({...declaration,storage:"local",stackBytes:4,stackSlots:2,
    bpOffset,lowWord:bpOffset,highWord:bpOffset+2});
}

// Local declarations appear nearest BP first. Allocate a disjoint pair
// below the previous rounded frame extent; the caller claims those four
// bytes in its overlap registry and enforces variable-name uniqueness.
export function allocateWideLocal(declaration: WideParameterDeclaration, frameBytes: number): {
  readonly local: WideLocal; readonly frameBytes: number;
} {
  if (!Number.isInteger(frameBytes) || frameBytes%2 !== 0 || frameBytes < 0 || frameBytes > 0x7FFA)
    throw new Error("wide local exceeds aligned automatic BP frame range");
  const next = frameBytes+4;
  return Object.freeze({local:createWideLocal(declaration,-next),frameBytes:next});
}
export function validWideLocal(local: WideLocal): boolean {
  return validDeclaration(local) && local.storage === "local" && local.stackBytes === 4 && local.stackSlots === 2 &&
    validOffset(local.bpOffset) && local.lowWord === local.bpOffset && local.highWord === local.bpOffset+2;
}
function address(offset: number, digits=2): string {
  return `[bp-0x${(-offset).toString(16).toUpperCase().padStart(digits,"0")}]`;
}
function validate(local: WideLocal, type: string, order: WideLocalWordOrder): asserts type is WideIntegerType {
  if (!validWideLocal(local)) throw new Error("wide local requires a contiguous low/high word stack pair");
  if (!validType(type)) throw new Error("wide local requires a 32-bit integer source or destination");
  if (order !== "low-high" && order !== "high-low") throw new Error("invalid wide local word order");
}
function ordered(lines: string[], order: WideLocalWordOrder): readonly string[] {
  return Object.freeze(order === "high-low" ? lines.reverse() : lines);
}

// Loads require the caller to prove both result registers are free and the
// local is initialized. Stores require the source already in DX:AX. Both
// preserve flags, BP, SP, and segment registers. Signedness changes retain
// the full representation under the target's fixed-width conversion policy.
export function planWideLocalLoad(local: WideLocal, resultType: string, order: WideLocalWordOrder = "low-high") {
  validate(local,resultType,order);
  return Object.freeze({lines:ordered([`    mov ax, ${address(local.lowWord)}`,`    mov dx, ${address(local.highWord)}`],order),
    clobbers:Object.freeze(["ax","dx"] as const),resultType});
}
export function planWideLocalStore(local: WideLocal, sourceType: string, order: WideLocalWordOrder = "low-high") {
  validate(local,sourceType,order);
  return Object.freeze({lines:ordered([`    mov word ${address(local.lowWord)}, ax`,`    mov word ${address(local.highWord)}, dx`],order),
    clobbers:Object.freeze([] as const),destinationType:local.type});
}
export function planWideLocalPush(local: WideLocal, destinationType: string) {
  validate(local,destinationType,"high-low");
  return Object.freeze({lines:Object.freeze([
    `    push word ${address(local.highWord,4)}`,`    push word ${address(local.lowWord,4)}`,
  ]),stackBytes:4 as const,clobbers:Object.freeze([] as const),destinationType});
}
