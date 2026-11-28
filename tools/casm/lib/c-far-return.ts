import { parseFarPointerParameter, validFarPointerStackPair, farPointerWordAddress, type FarPointerStackPair, type FarPointerTarget } from "./c-far-pointer.ts";

export interface FarPointerReturnDeclaration {
  readonly kind: "far-pointer";
  readonly nativeType: string;
  readonly target: FarPointerTarget;
}

export function parseFarPointerReturn(declaration: string): FarPointerReturnDeclaration | undefined {
  if (typeof declaration !== "string") throw new Error("return declaration must be a string");
  // Reuse the parameter vocabulary. A return type has no declarator name;
  // the native wrapper sees an ordinary C pointer, not a uint32_t value.
  if (declaration !== declaration.trim() || !declaration.endsWith("*")) return undefined;
  const p = parseFarPointerParameter(`${declaration}__return_value`);
  if (!p) return undefined;
  return Object.freeze({kind:"far-pointer",target:p.target,
    nativeType:p.nativeDeclaration.slice(0,-"__return_value".length)});
}

function validTarget(target: FarPointerTarget): boolean {
  if (target?.kind === "struct") return typeof target.structName === "string" && /^[A-Za-z_]\w*$/.test(target.structName);
  if (target?.kind !== "integer") return false;
  switch (target.type) {
    case "int8": case "uint8": return target.elementSize === 1;
    case "int16": case "uint16": return target.elementSize === 2;
    case "int32": case "uint32": return target.elementSize === 4;
    default: return false;
  }
}

export function sameFarPointerTarget(a: FarPointerTarget, b: FarPointerTarget): boolean {
  if (!validTarget(a) || !validTarget(b)) return false;
  return a.kind === "integer" ? b.kind === "integer" && a.type === b.type :
    b.kind === "struct" && a.structName === b.structName;
}

export interface FarPointerReturnPlan {
  readonly kind: "far-pointer";
  readonly lines: readonly string[];
  readonly offsetRegister: "ax";
  readonly segmentRegister: "dx";
  readonly clobbers: readonly ["ax", "dx"];
  readonly target: FarPointerTarget;
}

// Forward an existing typed argument verbatim under the segmented ABI.
// No integer conversion, dereference, normalization, or segment-register
// load occurs. BP (and its implicit SS segment) must remain live until both
// words have been read; the caller handles the epilogue.
export function planFarPointerReturn(parameter: FarPointerStackPair,
                                     returnTarget: FarPointerTarget): FarPointerReturnPlan {
  const offset = parameter?.offsetWord;
  if (!validFarPointerStackPair(parameter))
    throw new Error("far pointer return requires a contiguous offset/segment stack pair");
  if (!sameFarPointerTarget(parameter.target, returnTarget))
    throw new Error("far pointer return requires a compatible pointee type");
  return Object.freeze({kind:"far-pointer",lines:Object.freeze([
    `    mov ax, ${farPointerWordAddress(offset)}`,
    `    mov dx, ${farPointerWordAddress(parameter.segmentWord)}`,
  ]),offsetRegister:"ax",segmentRegister:"dx",clobbers:Object.freeze(["ax","dx"] as const),
  target:Object.freeze({...returnTarget})});
}
