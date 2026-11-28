import { parseWideParameter, createWideParameter, type WideParameter } from "./c-wide-parameter.ts";
import { parameterLayout } from "./stack-layout.ts";
import { callLayout } from "./call-layout.ts";

export type FarPointerTarget =
  | { readonly kind: "integer"; readonly type: "int8" | "uint8" | "int16" | "uint16" | "int32" | "uint32"; readonly elementSize: 1 | 2 | 4 }
  | { readonly kind: "struct"; readonly structName: string };

export interface FarPointerDeclaration {
  readonly name: string;
  readonly target: FarPointerTarget;
  readonly kind: "far-pointer";
  // Target ABI qualifier belongs to the frame metadata, not the host C
  // declaration. In a native C typechecking wrapper this is an ordinary pointer.
  readonly nativeDeclaration: string;
}

export interface FarPointerParameter extends FarPointerDeclaration {
  readonly stackBytes: 4;
  readonly stackSlots: 2;
  readonly bpOffset: number;
  readonly offsetWord: number;
  readonly segmentWord: number;
  // The stack grows downward: a caller pushes segment first, then offset.
  readonly pushOrder: readonly ["segment", "offset"];
}

export interface FarPointerLocal extends FarPointerDeclaration {
  readonly storage: "local";
  readonly stackBytes: 4;
  readonly stackSlots: 2;
  readonly bpOffset: number;
  readonly offsetWord: number;
  readonly segmentWord: number;
}

export type FarPointerStackPair = FarPointerParameter | FarPointerLocal;

export function validFarPointerStackPair(pair: FarPointerStackPair): boolean {
  const offset=pair?.offsetWord;
  return pair?.kind==="far-pointer" && pair.stackBytes===4 && pair.stackSlots===2 &&
    Number.isInteger(offset) && offset%2===0 && pair.bpOffset===offset && pair.segmentWord===offset+2 &&
    ("storage" in pair ? pair.storage==="local"&&offset>=-0x8000&&offset<=-4 : offset>=4&&offset<=0x7FFC);
}

export function farPointerWordAddress(offset: number, digits=2): string {
  return `[bp${offset<0?"-":"+"}0x${Math.abs(offset).toString(16).toUpperCase().padStart(digits,"0")}]`;
}

export interface WordParameter {
  readonly kind: "word";
  readonly name: string;
  readonly declaration: string;
  readonly bpOffset: number;
  readonly stackBytes: 2;
  readonly stackSlots: 1;
}

export interface SegmentedParameterLayout {
  readonly returnKind: "near" | "far";
  /** Stack-resident parameters only, in source order. */
  readonly parameters: readonly (WordParameter | FarPointerParameter | WideParameter)[];
  readonly stackBytes: number;
  readonly stackSlots: number;
}

export interface SegmentedLayoutOptions {
  readonly returnKind?: "near" | "far";
  // Leading source-order word arguments use these distinct registers.
  // Far pointer pairs must remain entirely on the stack.
  readonly registers?: readonly string[];
}

export function parseFarPointerParameter(declaration: string): FarPointerDeclaration | undefined {
  if (typeof declaration !== "string") throw new Error("parameter declaration must be a string");
  const match = /^(?:(int8|uint8|int16|uint16|int32|uint32)_t|struct\s+([A-Za-z_]\w*))\s+(?:far|__far)\s*\*\s*([A-Za-z_]\w*)$/.exec(declaration);
  if (!match || match[0] !== declaration) return undefined;
  const [, integer, structName, name] = match;
  const target: FarPointerTarget = structName ? {kind:"struct",structName} : {
    kind:"integer",type:integer as Extract<FarPointerTarget,{kind:"integer"}>["type"],
    elementSize:integer.endsWith("32") ? 4 : integer.endsWith("16") ? 2 : 1,
  };
  return Object.freeze({kind:"far-pointer",name,target:Object.freeze(target),
    nativeDeclaration:`${structName ? `struct ${structName}` : `${integer}_t`} *${name}`});
}

// 16-bit segmented stack ABI: saved BP then the return address (IP, or
// IP:CS), then each source-order argument. A far pointer occupies two
// little-endian words at increasing addresses: offset then segment. The
// pointee type has no bearing on the physical size of that pointer slot.
export function layoutSegmentedParameters(functionName: string, declarations: readonly string[],
                                          options: SegmentedLayoutOptions = {}): SegmentedParameterLayout {
  const returnKind = options.returnKind ?? "far";
  if (returnKind !== "far" && returnKind !== "near") throw new Error(`${functionName}: invalid return kind`);
  const registers = options.registers ?? [];
  callLayout(functionName,declarations.length,registers,`${returnKind}-caller`);
  const base = returnKind === "far" ? 6 : 4;
  let cursor = base;
  const names = new Set<string>();
  const parameters: (WordParameter | FarPointerParameter | WideParameter)[] = [];
  for (const [index,declaration] of declarations.entries()) {
    const pointer = parseFarPointerParameter(declaration);
    const wide = parseWideParameter(declaration);
    let name: string;
    let parameter: WordParameter | FarPointerParameter | WideParameter;
    if (pointer) {
      if (index < registers.length)
        throw new Error(`${functionName}: far-pointer parameters require stack slots, not argument registers`);
      name = pointer.name;
      parameter = {...pointer,stackBytes:4,stackSlots:2,bpOffset:cursor,offsetWord:cursor,segmentWord:cursor+2,
        pushOrder:Object.freeze(["segment","offset"] as const)};
    } else if (wide) {
      if (index < registers.length)
        throw new Error(`${functionName}: wide integer parameters require stack slots, not argument registers`);
      name=wide.name;
      parameter=createWideParameter(wide,cursor);
    } else {
      // Preserve the existing narrow frame declaration vocabulary, while
      // rejecting any unsupported far syntax instead of assigning one word.
      if (/\b(?:far|__far|huge|__huge)\b/.test(declaration))
        throw new Error(`${functionName}: unsupported far-pointer parameter '${declaration}'`);
      const parsed = parameterLayout(functionName, [declaration]);
      name = parsed.names[0];
      if (index < registers.length && parsed.scalars.get(name)?.elementSize === 1)
        throw new Error(`${functionName}: typed byte register parameters not yet supported`);
      parameter = {kind:"word",name,declaration,bpOffset:cursor,stackBytes:2,stackSlots:1};
    }
    if (names.has(name)) throw new Error(`${functionName}: duplicate parameter '${name}'`);
    names.add(name);
    if (index < registers.length) continue;
    cursor += parameter.stackBytes;
    // Keep every byte of each argument within a signed BP displacement.
    // Do not silently wrap the segment half of a pair at the frame limit.
    if (cursor > 0x8000) throw new Error(`${functionName}: parameter frame exceeds signed BP displacement range`);
    parameters.push(Object.freeze(parameter));
  }
  return Object.freeze({returnKind,parameters:Object.freeze(parameters),stackBytes:cursor-base,stackSlots:(cursor-base)/2});
}

export type FarPointerOffsetRegister = "bx" | "si" | "di";

export interface FarPointerLoadPlan {
  readonly lines: readonly string[];
  readonly offsetRegister: FarPointerOffsetRegister;
  readonly segmentRegister: "es";
  readonly clobbers: readonly [FarPointerOffsetRegister,"es"];
  readonly target: FarPointerTarget;
}

// Only ES is changed, so the compiler's usual DS and BP frame remain
// usable. BX/SI/DI are 16-bit addressable offset registers without BP's
// SS default. The caller owns register liveness and ES lifetime; no
// dereference, pointer arithmetic, or implicit segment preservation occurs.
export function planFarPointerLoad(parameter: FarPointerStackPair,
                                   register: FarPointerOffsetRegister = "bx"): FarPointerLoadPlan {
  if (register !== "bx" && register !== "si" && register !== "di")
    throw new Error("far pointer load requires BX, SI or DI offset register");
  const offset = parameter?.offsetWord;
  if (!validFarPointerStackPair(parameter))
    throw new Error("far pointer load requires a contiguous offset/segment stack pair");
  return Object.freeze({lines:Object.freeze([`    les ${register}, ${farPointerWordAddress(offset)}`]),offsetRegister:register,
    segmentRegister:"es",clobbers:Object.freeze([register,"es"] as const),target:parameter.target});
}
