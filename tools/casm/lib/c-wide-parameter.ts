import { stackParameterOffset, type CallLayout } from "./call-layout.ts";

export type WideIntegerType = "int32" | "uint32";

export interface WideParameterDeclaration {
  readonly kind: "wide-integer";
  readonly name: string;
  readonly type: WideIntegerType;
}

export interface WideParameter extends WideParameterDeclaration {
  readonly stackBytes: 4;
  readonly stackSlots: 2;
  readonly bpOffset: number;
  readonly lowWord: number;
  readonly highWord: number;
}

function isWideInteger(type: unknown): type is WideIntegerType {
  return type === "int32" || type === "uint32";
}

function validDeclaration(declaration: WideParameterDeclaration): boolean {
  return declaration?.kind === "wide-integer" && isWideInteger(declaration.type) &&
    typeof declaration.name === "string" && /^[A-Za-z_]\w*$/.test(declaration.name);
}

export function parseWideParameter(declaration: string): WideParameterDeclaration | undefined {
  if (typeof declaration !== "string") throw new Error("parameter declaration must be a string");
  const match = /^(int32|uint32)_t\s+([A-Za-z_]\w*)$/.exec(declaration);
  if (!match || match[0] !== declaration) return undefined;
  return Object.freeze({kind:"wide-integer",type:match[1] as WideIntegerType,name:match[2]});
}

function validOffset(offset: number): boolean {
  return Number.isInteger(offset) && offset % 2 === 0 && offset >= 4 && offset <= 0x7FFC;
}

export function createWideParameter(declaration: WideParameterDeclaration, bpOffset: number): WideParameter {
  if (!validDeclaration(declaration)) throw new Error("wide parameter requires a typed 32-bit integer declaration");
  if (!validOffset(bpOffset)) throw new Error("wide parameter exceeds aligned signed BP displacement range");
  return Object.freeze({...declaration,stackBytes:4,stackSlots:2,bpOffset,lowWord:bpOffset,highWord:bpOffset+2});
}

// A wide integer occupies two consecutive words even in mixed ABIs. The
// register prefix and near/far return size are already handled by CallLayout.
export function layoutWideParameter(declaration: WideParameterDeclaration, layout: CallLayout,
                                    parameterIndex: number): WideParameter {
  const offset = stackParameterOffset(layout,parameterIndex);
  if (offset === undefined || layout.stackParameterBytes?.[parameterIndex-layout.registers.length] !== 4)
    throw new Error("wide parameter requires a declared four-byte stack slot");
  return createWideParameter(declaration,offset);
}

export function validWideParameter(parameter: WideParameter): boolean {
  return validDeclaration(parameter) && parameter.stackBytes === 4 && parameter.stackSlots === 2 &&
    validOffset(parameter.bpOffset) && parameter.lowWord === parameter.bpOffset && parameter.highWord === parameter.bpOffset+2;
}

function pairAddress(offset: number, digits=2): string {
  return `[bp+0x${offset.toString(16).toUpperCase().padStart(digits,"0")}]`;
}

function checkPair(parameter: WideParameter, type: string): asserts type is WideIntegerType {
  if (!validWideParameter(parameter)) throw new Error("wide parameter requires a contiguous low/high word stack pair");
  // Both target integer types have the same 32-bit representation. Narrow
  // conversions, widening a word, and pointer reinterpretation are separate.
  if (!isWideInteger(type)) throw new Error("wide parameter requires a 32-bit integer destination");
}

export type WideParameterLoadOrder = "low-high" | "high-low";

export interface WideParameterLoadPlan {
  readonly lines: readonly string[];
  readonly clobbers: readonly ["ax", "dx"];
  readonly resultType: WideIntegerType;
}

// Materialize the target's DX:AX result. No segment register changes and no
// stack mutation; the caller proves the result registers are available.
export function planWideParameterLoad(parameter: WideParameter, resultType: string,
                                      order: WideParameterLoadOrder = "low-high"): WideParameterLoadPlan {
  checkPair(parameter,resultType);
  if (order !== "low-high" && order !== "high-low") throw new Error("invalid wide parameter load order");
  const lines = [`    mov ax, ${pairAddress(parameter.lowWord)}`,`    mov dx, ${pairAddress(parameter.highWord)}`];
  if (order === "high-low") lines.reverse();
  return Object.freeze({lines:Object.freeze(lines),clobbers:Object.freeze(["ax","dx"] as const),resultType});
}

export interface WideParameterPushPlan {
  readonly lines: readonly string[];
  readonly stackBytes: 4;
  readonly clobbers: readonly [];
  readonly destinationType: WideIntegerType;
}

// For a downward-growing stack, high-first push leaves the little-endian
// representation at the new SP and avoids clobbering any register argument.
export function planWideParameterPush(parameter: WideParameter, destinationType: string): WideParameterPushPlan {
  checkPair(parameter,destinationType);
  return Object.freeze({lines:Object.freeze([
    `    push word ${pairAddress(parameter.highWord,4)}`,
    `    push word ${pairAddress(parameter.lowWord,4)}`,
  ]),stackBytes:4,clobbers:Object.freeze([] as const),destinationType});
}
