import { parseFunctionPointerDeclaration } from "./v2/frontend.ts";
import { typeWidthBytes } from "./v2/ir.ts";
import { parseNearPointerVectorDeclaration, type NearPointerVectorDeclaration } from "./c-near-pointer-vector-types.ts";
import { allocateWideLocal, parseWideLocal, type WideLocal } from "./c-wide-local.ts";
import { parseWideParameter, type WideParameterDeclaration } from "./c-wide-parameter.ts";
import { parseFarPointerParameter, type FarPointerDeclaration, type FarPointerLocal } from "./c-far-pointer.ts";
import { createSplitFarPointerLocal, parseSplitFarPointerLocal, type FarPointerSplitLocal } from "./c-split-far-pointer.ts";
// Borland 16-bit BP-relative local frame metadata. Local declarations appear
// nearest BP first, as in the historical word-slot list. An array's element
// zero is at its low address; remaining elements advance toward BP.

export type StackElementType = "int8" | "uint8" | "int16" | "uint16";

export interface StackArray {
  name: string;
  type: NearPointerElementType;
  elementSize: 1 | 2 | 4;
  count: number;
  bpOffset: number;
}

export type NearPointerElementType = StackElementType | "int32" | "uint32";

export interface NearPointer {
  name: string;
  type: NearPointerElementType;
  elementSize: 1 | 2 | 4;
}

// Near record pointers retain the declared tag name; unlike primitive
// pointers, they are not a 1- or 2-byte element array.
export interface NearStructPointer {
  name: string;
  structName: string;
}

export interface StackScalar {
  name: string;
  type: StackElementType;
  elementSize: 1 | 2;
  bpOffset?: number;
  register?: string;
  enumName?: string;
}

export interface IndexCacheSlot {
  name: string;
  bpOffset: number;
  operand: string;
}

export interface StackLayout {
  names: string[];
  scalars: Map<string, number>;
  typedScalars: Map<string, StackScalar>;
  arrays: Map<string, StackArray>;
  pointers: Map<string, NearPointer>;
  structPointers: Map<string, NearStructPointer>;
  farPointers: Map<string, FarPointerLocal | FarPointerSplitLocal>;
  wideLocals: Map<string, WideLocal>;
  indexCacheSlots: Map<string, IndexCacheSlot>;
  bytes: number;
}

function pointerDeclaration(declaration: string): NearPointer | undefined {
  const match = /^(int8|uint8|int16|uint16|int32|uint32)_t\s*\*\s*([A-Za-z_]\w*)$/.exec(declaration);
  if (!match) return undefined;
  const type = match[1] as NearPointerElementType;
  return { name: match[2], type, elementSize: type.endsWith("8") ? 1 : type.endsWith("16") ? 2 : 4 };
}

function structPointerDeclaration(declaration: string): NearStructPointer | undefined {
  // Prefer the C tag spelling, since array variables often use the same
  // name as a struct tag (e.g. struct Unit Unit[]).
  const match = /^struct\s+([A-Za-z_]\w*)\s*\*\s*([A-Za-z_]\w*)$/.exec(declaration);
  if (!match) return undefined;
  return {name:match[2], structName:match[1]};
}

// Raw legacy declarations name one word, while a recognized C declaration
// carries an explicit type and storage shape. Do not silently treat an
// unsupported type (for example uint64_t count) as the entire raw name of a
// single two-byte slot. Keep the historical single-hex-token local spelling
// unchanged; it is not a typed declaration or a numeric frame-size option.
function legacyFrameName(declaration: string, local = false): boolean {
  return /^[A-Za-z_]\w*$/.test(declaration) || local && /^0[xX][0-9a-fA-F]+$/.test(declaration);
}

/** Function-pointer slots have the same physical layout as word/dword scalars.
 * The typed signature is retained by FuncContext, not by the frame allocator. */
export function frameStorageDeclaration(declaration: string): string {
  const fp = typeof declaration === "string" ? parseFunctionPointerDeclaration(declaration) : undefined;
  return fp ? `uint${typeWidthBytes(fp.type)*8}_t ${fp.name}` : declaration;
}

/** Split the frame's comma-delimited metadata, allowing callback prototypes. */
export function splitFrameDeclarations(source: string): string[] {
  const out: string[] = []; let depth = 0, start = 0;
  for (let i=0;i<source.length;i++) {
    if (source[i] === "(") depth++;
    else if (source[i] === ")") depth--;
    else if (source[i] === "," && depth === 0) { out.push(source.slice(start,i).trim()); start=i+1; }
  }
  out.push(source.slice(start).trim()); return out.filter(Boolean);
}

export function parameterLayout(functionName: string, declarations: string[]): {
  names: string[]; vectors: Map<string, NearPointerVectorDeclaration>; pointers: Map<string, NearPointer>; structPointers: Map<string, NearStructPointer>; scalars: Map<string, StackScalar>; farPointers: Map<string, FarPointerDeclaration>; wideParameters: Map<string, WideParameterDeclaration>;
} {
  const names: string[] = [];
  const vectors = new Map<string, NearPointerVectorDeclaration>();
  const pointers = new Map<string, NearPointer>();
  const structPointers = new Map<string, NearStructPointer>();
  const scalars = new Map<string, StackScalar>();
  const farPointers = new Map<string, FarPointerDeclaration>();
  const wideParameters = new Map<string, WideParameterDeclaration>();
  let bpOffset = 6;
  for (const [index, rawDeclaration] of declarations.entries()) {
    const declaration = frameStorageDeclaration(rawDeclaration);
    if (typeof declaration !== "string") throw new Error(`${functionName}: invalid parameter declaration at index ${index}`);
    const vector = parseNearPointerVectorDeclaration(declaration);
    if (vector) {
      if(names.includes(vector.name))throw new Error(`${functionName}: duplicate typed parameter '${vector.name}'`);
      names.push(vector.name);vectors.set(vector.name,vector);bpOffset+=2;continue;
    }
    const farPointer = parseFarPointerParameter(declaration);
    if (farPointer) {
      if (names.includes(farPointer.name)) throw new Error(`${functionName}: duplicate typed parameter '${farPointer.name}'`);
      names.push(farPointer.name);
      farPointers.set(farPointer.name,farPointer);
      bpOffset += 4;
      continue;
    }
    const wide = parseWideParameter(declaration);
    if (wide) {
      if (names.includes(wide.name)) throw new Error(`${functionName}: duplicate typed parameter '${wide.name}'`);
      names.push(wide.name);
      wideParameters.set(wide.name,wide);
      bpOffset += 4;
      continue;
    }
    const offset=bpOffset;
    bpOffset += 2;
    const pointer = pointerDeclaration(declaration);
    const structPointer = structPointerDeclaration(declaration);
    const typed = /^(int8|uint8|int16|uint16)_t\s+([A-Za-z_]\w*)$/.exec(declaration);
    const enumeration = /^enum\s+([A-Za-z_]\w*)\s+([A-Za-z_]\w*)$/.exec(declaration);
    if (/^enum\b/.test(declaration) && !enumeration) throw new Error(`${functionName}: invalid enum parameter '${declaration}'`);
    if (!pointer && !structPointer && declaration.includes("*")) throw new Error(`${functionName}: invalid near-pointer parameter '${declaration}'`);
    if (/^struct\b/.test(declaration) && !structPointer) throw new Error(`${functionName}: invalid near struct-pointer parameter '${declaration}'`);
    if (!pointer && !structPointer && !typed && !enumeration && !legacyFrameName(declaration))
      throw new Error(`${functionName}: unsupported parameter declaration '${declaration}'; expected a legacy identifier or supported typed scalar or near pointer`);
    const name = pointer?.name ?? structPointer?.name ?? typed?.[2] ?? enumeration?.[2] ?? declaration;
    if ((pointer || structPointer || typed || enumeration || pointers.has(name) || structPointers.has(name) || scalars.has(name) || farPointers.has(name) || wideParameters.has(name) || vectors.has(name)) && names.includes(name))
      throw new Error(`${functionName}: duplicate typed parameter '${name}'`);
    names.push(name);
    if (pointer) pointers.set(name, pointer);
    if (structPointer) structPointers.set(name,structPointer);
    if (typed) {
      const type = typed[1] as StackElementType;
      // The observed byte arguments occupy ordinary word stack slots;
      // only their low byte is part of the typed value.
      scalars.set(name,{name,type,elementSize:type.endsWith("8") ? 1 : 2,bpOffset:offset});
    }
    if (enumeration) scalars.set(name,{name,type:"int16",elementSize:2,bpOffset:offset,enumName:enumeration[1]});
  }
  return { names, vectors, pointers, structPointers, scalars, farPointers, wideParameters };
}

export function localLayout(functionName: string, declarations: string[], params: string[], savedRegisters: readonly string[] = [], allowWideArrays = false): StackLayout {
  const names: string[] = [];
  const scalars = new Map<string, number>();
  const typedScalars = new Map<string, StackScalar>();
  const arrays = new Map<string, StackArray>();
  const pointers = new Map<string, NearPointer>();
  const structPointers = new Map<string, NearStructPointer>();
  const farPointers = new Map<string, FarPointerLocal | FarPointerSplitLocal>();
  const wideLocals = new Map<string, WideLocal>();
  const claimed: Array<{name:string; start:number; end:number}> = [];
  const indexCacheSlots = new Map<string, IndexCacheSlot>();
  const claim = (name:string, bpOffset:number, size:number) => {
    const end = bpOffset + size;
    const conflict = claimed.find(c => bpOffset < c.end && end > c.start);
    if (conflict) throw new Error(`${functionName}: local '${name}' overlaps '${conflict.name}' in BP frame`);
    claimed.push({name,start:bpOffset,end});
  };
  let bytes = 0;
  for (const rawDeclaration of declarations) {
    const declaration = frameStorageDeclaration(rawDeclaration);
    if (typeof declaration !== "string") throw new Error(`${functionName}: invalid local declaration`);
    const cache = /^@cache\s+([A-Za-z_]\w*)$/.exec(declaration);
    if (cache) {
      const name = cache[1];
      if (params.includes(name) || names.includes(name) || indexCacheSlots.has(name))
        throw new Error(`${functionName}: compiler cache slot '${name}' conflicts with another frame variable`);
      bytes += 2;
      claim(name,-bytes,2);
      indexCacheSlots.set(name,{name,bpOffset:-bytes,operand:`word [bp${signedHex(-bytes)}]`});
      continue;
    }
    // An explicit byte offset describes a packed high/low byte in an
    // observed frame, rather than forcing every char to BP-even storage.
    // Subsequent implicit allocations start below the rounded frame extent.
    const packed = /^(int8|uint8)_t\s+([A-Za-z_]\w*)\s*@\s*bp\s*-\s*(0[xX][0-9a-fA-F]+|[0-9]+)$/.exec(declaration);
    if (packed) {
      const type = packed[1] as "int8"|"uint8";
      const name = packed[2];
      const offset = Number(packed[3]);
      if (!Number.isSafeInteger(offset) || offset < 1 || offset > 0x7FFE)
        throw new Error(`${functionName}: explicit byte local '${name}' outside BP frame range`);
      if (params.includes(name) || names.includes(name)) throw new Error(`${functionName}: duplicate typed scalar local '${name}'`);
      claim(name,-offset,1);
      bytes = Math.max(bytes,(offset+1)&~1);
      names.push(name);
      scalars.set(name,-offset);
      typedScalars.set(name,{name,type,elementSize:1,bpOffset:-offset});
      continue;
    }
    if(parseNearPointerVectorDeclaration(declaration))throw new Error(`${functionName}: near pointer vector locals are not supported by the parameter-only profile`);
    const splitPointer=parseSplitFarPointerLocal(declaration);
    if(splitPointer) {
      const {name}=splitPointer;
      if(params.includes(name)||names.includes(name))throw new Error(`${functionName}: duplicate far-pointer local '${name}'`);
      bytes+=2;
      if(bytes>0x7FFE)throw new Error(`${functionName}: far-pointer local frame exceeds signed BP displacement range`);
      const occupied=[...farPointers.values()].flatMap(p=>p.storage==="split-local"?[p.offsetRegister]:[]);
      const pointer=createSplitFarPointerLocal(splitPointer,-bytes,savedRegisters,occupied);
      names.push(name);claim(name,-bytes,2);
      farPointers.set(name,pointer);
      continue;
    }
    if (declaration.includes("@split")) throw new Error(`${functionName}: split far pointer declaration requires a typed far pointer and @split=si or @split=di`);
    if (declaration.includes("@")) throw new Error(`${functionName}: explicit local offsets require int8_t or uint8_t name @bp-offset`);
    const farPointer=parseFarPointerParameter(declaration);
    if(farPointer) {
      const {name}=farPointer;
      if(params.includes(name)||names.includes(name))throw new Error(`${functionName}: duplicate far-pointer local '${name}'`);
      bytes+=4;
      if(bytes>0x7FFE)throw new Error(`${functionName}: far-pointer local frame exceeds signed BP displacement range`);
      names.push(name);claim(name,-bytes,4);
      farPointers.set(name,Object.freeze({...farPointer,storage:"local",stackBytes:4,stackSlots:2,
        bpOffset:-bytes,offsetWord:-bytes,segmentWord:-bytes+2}));
      continue;
    }
    const wide=parseWideLocal(declaration);
    if(wide) {
      const {name}=wide;
      if(params.includes(name)||names.includes(name))throw new Error(`${functionName}: duplicate wide local '${name}'`);
      const allocation=allocateWideLocal(wide,bytes);
      bytes=allocation.frameBytes;
      names.push(name);claim(name,allocation.local.bpOffset,4);
      wideLocals.set(name,allocation.local);
      continue;
    }
    const parsed = /^(int8|uint8|int16|uint16|int32|uint32)_t\s+([A-Za-z_]\w*)\s*\[([0-9]+)\]$/.exec(declaration);
    if (parsed && (allowWideArrays || !parsed[1].endsWith("32"))) {
      const type = parsed[1] as NearPointerElementType;
      const name = parsed[2];
      const count = Number(parsed[3]);
      const elementSize = type.endsWith("8") ? 1 : type.endsWith("16") ? 2 : 4;
      const size = count * elementSize;
      if (!Number.isSafeInteger(size) || size <= 0 || size > 0x7FFE)
        throw new Error(`${functionName}: invalid local stack-array extent '${declaration}'`);
      if (params.includes(name) || names.includes(name))
        throw new Error(`${functionName}: duplicate stack-array name '${name}'`);
      // Preserve word alignment between local allocations. For odd byte
      // arrays the high-address padding byte lies above the final element.
      bytes += (size + 1) & ~1;
      if (bytes > 0x7FFE) throw new Error(`${functionName}: local array frame exceeds signed BP displacement range`);
      names.push(name);
      claim(name,-bytes,size);
      arrays.set(name, { name, type, elementSize, count, bpOffset: -bytes });
    } else {
      const pointer = pointerDeclaration(declaration);
      const structPointer = structPointerDeclaration(declaration);
      if (pointer || structPointer) {
        const name = (pointer ?? structPointer!).name;
        if (params.includes(name) || names.includes(name))
          throw new Error(`${functionName}: duplicate near-pointer local '${name}'`);
        bytes += 2;
        names.push(name);
        claim(name,-bytes,2);
        scalars.set(name, -bytes);
        if (pointer) pointers.set(name, pointer);
        else structPointers.set(name,structPointer!);
        continue;
      }
      const typed = /^(int8|uint8|int16|uint16)_t\s+([A-Za-z_]\w*)$/.exec(declaration);
      const enumeration = /^enum\s+([A-Za-z_]\w*)\s+([A-Za-z_]\w*)$/.exec(declaration);
      if (/^enum\b/.test(declaration) && !enumeration) throw new Error(`${functionName}: invalid enum local '${declaration}'`);
      if (typed || enumeration) {
        const name = typed?.[2] ?? enumeration![2];
        const type: StackElementType = typed ? typed[1] as StackElementType : "int16";
        if (params.includes(name) || names.includes(name))
          throw new Error(`${functionName}: duplicate typed scalar local '${name}'`);
        // Borland allocates a word-aligned local slot even for the scalar
        // char variables observed at BP-2; only its low-address byte is C
        // storage. The remaining padding is not part of the C value.
        bytes += 2;
        names.push(name);
        claim(name,-bytes,type.endsWith("8") ? 1 : 2);
        scalars.set(name, -bytes);
        typedScalars.set(name, { name, type, elementSize: type.endsWith("8") ? 1 : 2, bpOffset: -bytes,
          ...(enumeration ? {enumName:enumeration[1]} : {}) });
        continue;
      }
      if (/[\[\]]/.test(declaration))
        throw new Error(`${functionName}: invalid stack-array declaration '${declaration}'; expected int8_t, uint8_t, int16_t or uint16_t name[N] (int32_t and uint32_t arrays require a complete v2 C body)`);
      if (declaration.includes("*")) throw new Error(`${functionName}: invalid near-pointer local '${declaration}'`);
      if (/^struct\b/.test(declaration)) throw new Error(`${functionName}: invalid near struct-pointer local '${declaration}'`);
      if (!legacyFrameName(declaration,true))
        throw new Error(`${functionName}: unsupported local declaration '${declaration}'; expected a legacy identifier or supported typed declaration`);
      if (arrays.has(declaration) || pointers.has(declaration) || structPointers.has(declaration) || farPointers.has(declaration) || wideLocals.has(declaration) || typedScalars.has(declaration)) throw new Error(`${functionName}: duplicate typed local name '${declaration}'`);
      bytes += 2;
      names.push(declaration);
      claim(declaration,-bytes,2);
      // Retain the legacy first-name lookup for historical declarations.
      if (!scalars.has(declaration)) scalars.set(declaration, -bytes);
    }
  }
  for (const name of names) if (indexCacheSlots.has(name))
    throw new Error(`${functionName}: compiler cache slot '${name}' conflicts with another frame variable`);
  if ((arrays.size || pointers.size || structPointers.size || farPointers.size || wideLocals.size || typedScalars.size || indexCacheSlots.size) && bytes > 0x7FFE) throw new Error(`${functionName}: typed local frame exceeds signed BP displacement range`);
  return { names, scalars, typedScalars, arrays, pointers, structPointers, farPointers, wideLocals, indexCacheSlots, bytes };
}

function signedHex(offset: number): string {
  return `${offset < 0 ? "-" : "+"}0x${Math.abs(offset).toString(16).padStart(2, "0").toUpperCase()}`;
}

export function stackArrayAddress(array: StackArray, index: number | "si" | "di" = 0): string {
  if (typeof index === "number") {
    if (!Number.isInteger(index) || index < 0 || index >= array.count)
      throw new Error(`constant stack-array index out of bounds for '${array.name}'`);
    return `[bp${signedHex(array.bpOffset + index * array.elementSize)}]`;
  }
  // On the 8086, only SI/DI may pair with BP, never BX. The caller must
  // scale the dynamic index to bytes before using this address.
  if (index !== "si" && index !== "di") throw new Error(`invalid BP array index register '${index}'`);
  return `[bp+${index}${signedHex(array.bpOffset)}]`;
}
