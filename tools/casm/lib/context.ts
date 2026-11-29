import { parseFunctionPointerDeclaration } from "./v2/frontend.ts";
import { typesEqual, type V2Type } from "./v2/ir.ts";
import type { NearPointerVectorDeclaration } from "./c-near-pointer-vector-types.ts";
import type { FarParameterCache, FarParameterCacheRegister } from "./c-far-parameter-cache.ts";
import type { WideLocal } from "./c-wide-local.ts";
// Compilation context threaded through codegen.
import { localLayout, parameterLayout, frameStorageDeclaration, stackArrayAddress, type IndexCacheSlot, type NearPointer, type NearPointerElementType, type NearStructPointer, type StackArray, type StackLayout, type StackScalar, type StackElementType } from "./stack-layout.ts";
import { callLayout as buildCallLayout, stackParameterOffset, sameCallLayout, type CallLayout } from "./call-layout.ts";

import { layoutSegmentedParameters, type FarPointerDeclaration, type FarPointerParameter, type FarPointerLocal, type FarPointerStackPair } from "./c-far-pointer.ts";
import { type WideParameter, type WideIntegerType } from "./c-wide-parameter.ts";
import type { FarPointerSplitLocal } from "./c-split-far-pointer.ts";

import { parseFarPointerReturn, sameFarPointerTarget, type FarPointerReturnDeclaration } from "./c-far-return.ts";
import type { ASTNode, TagNode } from "./ast.ts";
import type { RawWideExportConsumer } from "./c-raw-wide-consumer.ts";
import type { RawGotoTarget } from "./c-raw-goto-targets.ts";
import type { RawScaledIndexFact } from "./c-raw-scaled-index.ts";
import type { RegionWideRegisterBinding } from "./c-region-wide-registers.ts";
import { createWideDSCounterAlias, planNativeWideDSCounterProjection, type WideDSCounterAliasDeclaration, type WideDSCounterAlias, type CanonicalDSStorage, type NativeWideDSCounterProjection } from "./c-wide-ds-counter-alias.ts";

export type ReturnType = StackElementType | "int32" | "uint32" | "void";

export interface StructPairReturnField {
  readonly name: string;
  readonly type: "int16" | "uint16";
  readonly offset: 0 | 2;
  readonly register: "ax" | "dx";
}

export interface StructPairReturnDeclaration {
  readonly kind: "struct-pair";
  readonly structName: string;
  readonly nativeType: string;
  readonly abi: "dx:ax";
  // Resolved in the complete declaration pass, not while reading a
  // potentially forward-referenced struct declaration.
  readonly fields?: readonly [StructPairReturnField, StructPairReturnField];
}

export function explicitReturnAbi(name:string,children:ASTNode[]):string|undefined {
  const declarations = children.filter((node):node is TagNode=>node.kind==="tag"&&node.name==="return-abi");
  if (!declarations.length) return undefined;
  const types = children.filter((node):node is TagNode=>node.kind==="tag"&&node.name==="return-type");
  if (declarations.length!==1 || declarations[0].children.length!==1 || declarations[0].children[0].kind!=="line" ||
      types.length!==1 || types[0].children.length!==1 || types[0].children[0].kind!=="line")
    throw new Error(`${name}: <return-abi> requires one scalar value and one explicit <return-type>`);
  return declarations[0].children[0].text.trim();
}

export interface FuncMeta {
  name: string;
  imageOffset: number;      // from addr attr (image offset, not linear)
  linearAddr: number;       // imageOffset + loadBase
  size: number;             // declared expected byte count (0 = unknown)
  params: string[];
  locals: string[];
  notes: string;
  refs: Array<{ name: string; addr: string }>;
}

export interface ArtifactRecord {
  kind: string;
  [key: string]: unknown;
}

/** A bounded source-emission owner, not a callable function or an ABI. */
export interface CodeRegionRegisterBinding {
  readonly name: string;
  readonly type: "uint8" | "uint16";
  readonly register: "al" | "bl" | "cl" | "dl" | "ax" | "bx" | "cx" | "dx" | "si" | "di";
  readonly mode: "in" | "out" | "inout";
}

/** A typed unsigned long occupies both explicitly mapped word lanes. */
export type CodeRegionWideRegisterBinding = RegionWideRegisterBinding;

export interface CodeRegionContext {
  readonly name: string;
  readonly imageOffset: number;
  readonly byteSize: number;
  readonly segment: number | null;
  readonly dsContract: "direct" | "unknown";
  /** Explicit permission to clobber AX (including AL/AH) within a C island.
   * This is not a saved-register declaration or an imported value. */
  readonly scratchRegs: readonly "ax"[];
  /** Region C islands preserve arithmetic flags unless the source asserts they are dead. */
  readonly flagsContract: "preserve" | "dead";
  /** DF is separate from arithmetic flags: preserve by default, require clear on entry, or prove explicit clear on exit. */
  readonly dfContract: "preserve" | "clear" | "establish-clear";
  /** An explicit ordinary-memory contract permits proven nonvolatile RMW. */
  readonly memoryContract: "unspecified" | "ordinary";
  /** Typed register values at the one-island boundary, never a call ABI. */
  readonly regBindings: readonly CodeRegionRegisterBinding[];
  readonly wideBindings: readonly CodeRegionWideRegisterBinding[];
}

export interface EnumDefinition {
  name: string;
  values: Array<{name: string; value: number}>;
  note: string;
}

export interface FarStructPointer {
  name: string;
  addr: number;
  structName: string;
}

export class FuncContext {
  readonly name: string;
  readonly params: string[];
  readonly locals: string[];
  readonly returns: string;  // return variable name, or "" for void
  readonly framed: boolean;
  readonly savedRegs: string[];
  readonly incomingRegs: Map<string, string>;
  readonly spilledArgs: Array<{name: string; register: string; bpOffset: number}>;
  readonly registerLocals: Map<string, string>;
  readonly rawRegisterLocals: Map<string, string>;
  readonly functionPointers = new Map<string,V2Type>();
  readonly returnType?: ReturnType;
  readonly farPointerReturn?: FarPointerReturnDeclaration;
  readonly structPairReturn?: StructPairReturnDeclaration;
  readonly callLayout: CallLayout;
  private readonly _explicitCallLayout: boolean;
  private _localBytesOverride: number;
  private _layout: StackLayout;
  private _farPointers = new Map<string,FarPointerParameter>();
  readonly farParameterCacheHints = new Map<string,FarParameterCacheRegister>();
  readonly farParameterCaches = new Map<string,FarParameterCache>();
  private _wideParameters = new Map<string,WideParameter>();
  private _paramPointers: Map<string, NearPointer>;
  private _paramVectors: Map<string,NearPointerVectorDeclaration>;
  private _paramStructPointers: Map<string, NearStructPointer>;
  private _regStructPointers = new Map<string, NearStructPointer>();
  private _registerWordScalars = new Map<string, StackScalar>();
  private _rawNearPointers = new Map<string, NearPointer>();
  private _rawNearStructPointers = new Map<string, NearStructPointer>();
  private _rawWordScalars = new Map<string, StackScalar>();
  private _paramScalars: Map<string, StackScalar>;
  private _ifCounter = 0;
  // Set only by the function emitter for a directly first C body node.
  // Consumed by that C handler; never inferred across raw instructions.
  entryC = false;
  // Opt-in v2 compact codegen flags (`compact=v2`) for migrated resident routines.
  compactV2 = false;
  // Raw register imports are available only at explicit direct C boundaries.
  rawRegisterEntryC = false;
  // Raw successor proves these caller-saved words are overwritten before
  // observation. Undefined means an independently compiled island.
  rawCallDeadRegs?: ReadonlySet<string>;
  // Raw-preceded direct C island may explicitly import typed frame locals.
  rawFrameEntryC = false;
  // First executable C island of a framed function: no raw predecessor
  // can have exposed its private frame slots.
  privateFrameEntryC = false;
  // A direct C island physically between meaningful raw instructions.
  rawByteLaneExportBoundary = false;
  // Direct following raw consumer; reset after each C island.
  rawWideExportConsumer?: RawWideExportConsumer;
  // An immediately following direct equality transfer consumes the ZF export.
  rawDelimiterFlagConsumer?: "jz"|"jnz";
  // Actual raw tail status-flag dependency; unknown is not a dead proof.
  rawFlagsConsumer: "live"|"dead"|"unknown" = "unknown";
  // Direct function-local raw labels, with lexical facts for this island.
  rawGotoTargets: ReadonlyMap<string,RawGotoTarget> = new Map();
  // A direct preceding raw basic block may establish a BX frame-word cache.
  rawBXFrameWordOffset?: number;
  // Register scale facts proved on every raw predecessor of this island.
  rawScaledIndexFacts: readonly RawScaledIndexFact[] = [];
  // Strict whole-body ownership: no other meaningful raw or tag node.
  completeCBody = false;

  constructor(name: string, params: string[], locals: string[], localBytesOverride = 0, returns = "", framed = true, savedRegs: string[] = [], incomingRegs: string[] = [], spillArgs: string[] = [], registerLocals: string[] = [], returnType?: ReturnType, explicitCallLayout?: CallLayout, farPointerReturn?: FarPointerReturnDeclaration, rawRegisterLocals: string[] = [], structPairReturn?: StructPairReturnDeclaration, allowWideArrays = false) {
    this.name = name;
    for (const decl of [...params,...locals]) {
      const fp = parseFunctionPointerDeclaration(decl);
      if (fp) this.functionPointers.set(fp.name,fp.type);
    }
    params = params.map(frameStorageDeclaration); locals = locals.map(frameStorageDeclaration);
    const paramLayout = parameterLayout(name, params);
    this.params = paramLayout.names;
    this._paramPointers = paramLayout.pointers;
    this._paramVectors=paramLayout.vectors;
    this._paramStructPointers = paramLayout.structPointers;
    this._paramScalars = paramLayout.scalars;
    this._layout = localLayout(name, locals, this.params, savedRegs, allowWideArrays);
    this.locals = this._layout.names;
    this.returns = returns;
    if(returnType && farPointerReturn) throw new Error(`${name}: conflicting scalar and far-pointer return declarations`);
    if(structPairReturn && (returnType || farPointerReturn || returns))
      throw new Error(`${name}: struct-pair return conflicts with scalar or far-pointer return declarations`);
    this.returnType = returnType;
    this.farPointerReturn = farPointerReturn;
    this.structPairReturn = structPairReturn;
    this.framed = framed;
    this.savedRegs = savedRegs;
    this._explicitCallLayout = explicitCallLayout !== undefined || paramLayout.farPointers.size !== 0 || paramLayout.wideParameters.size !== 0;
    const widths=this.params.map(p=>paramLayout.farPointers.has(p)||paramLayout.wideParameters.has(p)?4 as const:2 as const);
    this.callLayout = buildCallLayout(name,this.params.length,incomingRegs,explicitCallLayout?.convention,widths);
    if(paramLayout.farPointers.size || paramLayout.wideParameters.size) {
      for(const parameter of layoutSegmentedParameters(name,params,{returnKind:this.callLayout.returnKind,registers:incomingRegs}).parameters)
        if(parameter.kind==="far-pointer") this._farPointers.set(parameter.name,parameter);
        else if(parameter.kind==="wide-integer") this._wideParameters.set(parameter.name,parameter);
    }
    if (explicitCallLayout && !sameCallLayout(explicitCallLayout,this.callLayout))
      throw new Error(`${name}: parameter declaration conflicts with registered call layout`);
    if (this._explicitCallLayout && this.callLayout.stackParamCount && !framed)
      throw new Error(`${name}: explicit calling convention with stack parameters requires a BP frame`);
    this.incomingRegs = new Map(this.params.slice(0, incomingRegs.length).map((p, i) => [p, incomingRegs[i]]));
    if(incomingRegs.some(r=>this.splitRegisterReserved(r)))throw new Error(`${name}: split far pointer offset register conflicts with incoming argument register`);
    if ([...this.incomingRegs.keys()].some(p => this._paramScalars.get(p)?.elementSize === 1))
      throw new Error(`${name}: typed byte register parameters not yet supported`);
    if (this._explicitCallLayout) for (const [i,p] of this.params.entries()) {
      const scalar=this._paramScalars.get(p);
      if (!scalar) continue;
      const offset=stackParameterOffset(this.callLayout,i);
      if (offset!==undefined) scalar.bpOffset=offset;
      else {delete scalar.bpOffset;scalar.register=this.incomingRegs.get(p);}
    }
    this._localBytesOverride = localBytesOverride;
    if (localBytesOverride && this._layout.arrays.size)
      throw new Error(`${name}: anonymous local bytes cannot be combined with stack-array allocations`);
    if(this._layout.wideLocals.size && (!framed || localBytesOverride))
      throw new Error(`${name}: wide locals require explicit framed storage`);
    if(this._layout.farPointers.size && (!framed || localBytesOverride))
      throw new Error(`${name}: far-pointer locals require explicit framed storage`);
    if (spillArgs.length && !framed) throw new Error(`${name}: register argument spills require a BP frame`);
    this.spilledArgs = spillArgs.map((arg, i) => {
      const register = this.incomingRegs.get(arg);
      if (!register || !["ax", "dx", "bx", "cx"].includes(register) || this.locals.includes(arg))
        throw new Error(`${name}: <spill-args> must name distinct register parameters, not locals`);
      // Spills are PUSHes immediately after ENTER, not part of the frame's
      // allocated local byte count. Subsequent saved SI/DI pushes sit below
      // these spilled argument slots. LEAVE discards the slots at exit.
      const bpOffset = -(this.localBytes() + (i + 1) * 2);
      if (bpOffset < -32768) throw new Error(`${name}: spilled argument exceeds BP displacement range`);
      this.incomingRegs.delete(arg);
      if (this._explicitCallLayout) {
        const scalar=this._paramScalars.get(arg);
        if (scalar) {scalar.bpOffset=bpOffset;delete scalar.register;}
      }
      return { name: arg, register, bpOffset };
    });
    this.registerLocals = new Map();
    for (const declaration of registerLocals) {
      const match = /^(?:struct\s+([A-Za-z_]\w*)\s*\*\s*|(int16|uint16)_t\s+)?([A-Za-z_]\w*)\s*=\s*(si|di)$/.exec(declaration);
      if (!match) throw new Error(`${name}: <reg-locals> requires name=si or name=di, optionally with a typed word scalar or struct pointer`);
      const [, structName, wordType, local, register] = match;
      if (this.params.includes(local) || this.locals.includes(local) || this.registerLocals.has(local) || this._layout.indexCacheSlots.has(local))
        throw new Error(`${name}: register local '${local}' conflicts with another frame variable`);
      if (this.registerLocalsHasRegister(register) || this.splitRegisterReserved(register) || [...this.incomingRegs.values()].includes(register))
        throw new Error(`${name}: register local requires a unique register`);
      if (!savedRegs.includes(register))
        throw new Error(`${name}: register local '${local}' requires ${register.toUpperCase()} in <save-regs>`);
      this.registerLocals.set(local, register);
      if (structName) this._regStructPointers.set(local,{name:local,structName});
      if (wordType) this._registerWordScalars.set(local,{name:local,type:wordType as "int16"|"uint16",elementSize:2,register});
    }
    this.rawRegisterLocals = new Map();
    for (const declaration of rawRegisterLocals) {
      const match = /^([A-Za-z_]\w*)\s*=\s*(ax|bx|cx|dx)$/.exec(declaration);
      const typed = /^(?:struct\s+([A-Za-z_]\w*)|(int8|uint8|int16|uint16)_t)\s*\*\s*([A-Za-z_]\w*)\s*=\s*(ax|bx|cx|dx|si|di)$/.exec(declaration);
      const word = /^(int16|uint16)_t\s+([A-Za-z_]\w*)\s*=\s*(ax|bx|cx|dx|si|di)$/.exec(declaration);
      if (!match&&!typed&&!word) throw new Error(`${name}: <raw-reg-locals> requires name=ax, bx, cx or dx, or a typed near pointer or word scalar in ax, bx, cx, dx, si or di`);
      const local=match?.[1]??typed?.[3]??word![2],register=match?.[2]??typed?.[4]??word![3];
      if (this.params.includes(local) || this.locals.includes(local) || this.registerLocals.has(local) ||
          this.rawRegisterLocals.has(local) || this._layout.indexCacheSlots.has(local))
        throw new Error(`${name}: raw register local '${local}' conflicts with another frame variable`);
      if (this.splitRegisterReserved(register)||[...this.rawRegisterLocals.values(), ...this.registerLocals.values(), ...this.incomingRegs.values()].includes(register))
        throw new Error(`${name}: raw register local requires a unique register`);
      if(typed&&(register==="si"||register==="di")&&!savedRegs.includes(register))
        throw new Error(`${name}: typed raw near pointer '${local}' requires ${register.toUpperCase()} in <save-regs>`);
      this.rawRegisterLocals.set(local, register);
      // Unlike generated register locals (and typed pointer imports), raw
      // word imports describe the value at an explicit mixed-body boundary.
      // Any SI/DI preservation not declared in save-regs remains raw-owned.
      if(word)this._rawWordScalars.set(local,{name:local,type:word[1] as "int16"|"uint16",elementSize:2,register});
      if(typed?.[1])this._rawNearStructPointers.set(local,{name:local,structName:typed[1]});
      if(typed?.[2]) {
        const type=typed[2] as NearPointerElementType;
        this._rawNearPointers.set(local,{name:local,type,elementSize:type.endsWith("8")?1:2});
      }
    }
  }

  nextIfId(): number { return this._ifCounter++; }

  private registerLocalsHasRegister(register: string): boolean { return [...this.registerLocals.values()].includes(register); }

  get returnStackBytes(): number { return this.callLayout.cleanup==="callee" ? this.callLayout.stackBytes : 0; }

  // Resolve a name to a bp-relative operand, or return as-is.
  resolve(tok: string): string {
    const spill = this.spilledArgs.find(s => s.name === tok);
    if (spill) return `word [bp-0x${(-spill.bpOffset).toString(16).padStart(2, "0").toUpperCase()}]`;
    if (this._layout.wideLocals.has(tok)) throw new Error(`${this.name}: wide integer local '${tok}' requires explicit low/high word access`);
    if (this._wideParameters.has(tok)) throw new Error(`${this.name}: wide integer parameter '${tok}' requires explicit low/high word access`);
    if (this._farPointers.has(tok)) throw new Error(`${this.name}: far-pointer parameter '${tok}' requires explicit offset/segment access`);
    if (this._layout.farPointers.has(tok)) throw new Error(`${this.name}: far-pointer local '${tok}' requires explicit offset/segment access`);
    const pi = this.params.indexOf(tok);
    if (pi >= 0) {
      const offset=this._explicitCallLayout ? stackParameterOffset(this.callLayout,pi) : 6+pi*2;
      if(offset===undefined)return this.incomingRegs.get(tok) ?? tok;
      return `${this._paramScalars.get(tok)?.elementSize === 1 ? "byte" : "word"} [bp+0x${offset.toString(16).padStart(2, "0").toUpperCase()}]`;
    }
    const offset = this._layout.scalars.get(tok);
    if (offset !== undefined) return `${this.stackScalar(tok)?.elementSize === 1 ? "byte" : "word"} [bp-0x${(-offset).toString(16).padStart(2, "0").toUpperCase()}]`;
    return tok;
  }

  stackArray(name: string): StackArray | undefined { return this._layout.arrays.get(name); }

  stackArrays(): StackArray[] { return [...this._layout.arrays.values()]; }

  stackScalar(name: string): StackScalar | undefined { return this._layout.typedScalars.get(name) ?? this._paramScalars.get(name) ?? this.registerWordScalar(name) ?? this.rawWordScalar(name); }

  registerWordScalar(name: string): StackScalar | undefined { return this._registerWordScalars.get(name); }
  registerWordScalars(): StackScalar[] { return [...this._registerWordScalars.values()]; }

  rawWordScalar(name: string): StackScalar | undefined { return this._rawWordScalars.get(name); }
  rawWordScalars(): StackScalar[] { return [...this._rawWordScalars.values()]; }

  stackScalars(): StackScalar[] { return [...this._layout.typedScalars.values()]; }
  parameterScalars(): StackScalar[] { return [...this._paramScalars.values()]; }

  farPointer(name: string): FarPointerStackPair | FarPointerSplitLocal | undefined { return this._farPointers.get(name)??this._layout.farPointers.get(name); }

  wideParameter(name: string): WideParameter | undefined { return this._wideParameters.get(name); }

  wideParameters(): WideParameter[] { return [...this._wideParameters.values()]; }

  wideLocal(name:string): WideLocal | undefined { return this._layout.wideLocals.get(name); }

  wideLocals(): WideLocal[] { return [...this._layout.wideLocals.values()]; }

  farPointers(): FarPointerParameter[] { return [...this._farPointers.values()]; }

  farPointerLocals(): (FarPointerLocal|FarPointerSplitLocal)[] { return [...this._layout.farPointers.values()]; }

  splitRegisterReserved(register:string): boolean {
    return [...this._layout.farPointers.values()].some(p=>p.storage==="split-local"&&p.offsetRegister===register)||
      [...this.farParameterCaches.values()].some(p=>p.offsetRegister===register);
  }

  nearPointerVectors(): NearPointerVectorDeclaration[] { return [...this._paramVectors.values()]; }

  nearPointer(name: string): NearPointer | undefined {
    return this._paramPointers.get(name) ?? this._layout.pointers.get(name) ?? this._rawNearPointers.get(name);
  }

  nearPointers(): NearPointer[] { return [...this._paramPointers.values(), ...this._layout.pointers.values(), ...this._rawNearPointers.values()]; }

  rawNearPointers(): NearPointer[] { return [...this._rawNearPointers.values()]; }
  rawNearStructPointers(): NearStructPointer[] { return [...this._rawNearStructPointers.values()]; }

  // AX, CX and DX carry a typed near pointer value but are not 16-bit
  // addressing registers. A value import is not a dereference alias.
  rawPointerValueOnly(name: string): boolean {
    return (this._rawNearPointers.has(name)||this._rawNearStructPointers.has(name)) &&
      ["ax","cx","dx"].includes(this.rawRegisterLocals.get(name)!);
  }

  nearStructPointer(name: string): NearStructPointer | undefined {
    return this._paramStructPointers.get(name) ?? this._layout.structPointers.get(name) ?? this._regStructPointers.get(name) ?? this._rawNearStructPointers.get(name);
  }

  nearStructPointers(): NearStructPointer[] { return [...this._paramStructPointers.values(), ...this._layout.structPointers.values(), ...this._regStructPointers.values(), ...this._rawNearStructPointers.values()]; }

  // Compiler scratch storage is intentionally not resolved as a C name.
  indexCacheSlot(name: string): IndexCacheSlot | undefined { return this._layout.indexCacheSlots.get(name); }

  indexCacheSlots(): IndexCacheSlot[] { return [...this._layout.indexCacheSlots.values()]; }

  arrayAddress(name: string): string {
    const array = this.stackArray(name);
    if (!array) throw new Error(`${this.name}: unknown stack array '${name}'`);
    return stackArrayAddress(array);
  }

  arrayOperand(name: string, index: number | "si" | "di"): string {
    const array = this.stackArray(name);
    if (!array) throw new Error(`${this.name}: unknown stack array '${name}'`);
    return `${array.elementSize === 1 ? "byte" : "word"} ${stackArrayAddress(array, index)}`;
  }

  // Substitute all param/local names in a full line of text.
  // Also absorbs a preceding "word " or "byte " qualifier to avoid doubling
  // (e.g., "mov ax, word colony_id" → "mov ax, word [bp+0x06]", not "word word [bp+0x06]").
  // Preserves the original qualifier (e.g., "byte new_value" → "byte [bp+0x0A]").
  subst(line: string): string {
    const names = [...this.params, ...this.locals];
    for (const n of names) {
      if((this.farPointer(n)||this.wideParameter(n)||this.wideLocal(n)) && !new RegExp(`\\b${n}\\b`).test(line.split(";")[0])) continue;
      const resolved = this.resolve(n);
      if (resolved === n) continue;  // not a param/local
      // Extract just the memory ref without "word " prefix
      const memRef = resolved.replace(/^(?:word|byte) /, "");
      // Match optional "word " or "byte " before the name — preserve original qualifier
      line = line.replace(new RegExp(`(word |byte )\\b${n}\\b`, "g"), (_match, qualifier) => qualifier + memRef);
      // Then replace any remaining bare occurrences (with full "word [bp+...]")
      line = line.replace(new RegExp(`\\b${n}\\b`, "g"), resolved);
    }
    return line;
  }

  localBytes(): number {
    return this._localBytesOverride || this._layout.bytes;
  }
}

export class CompileCtx {
  loadBase: number;
  // DS segment base linear address (e.g. 0x237E0). Set by <ds-base> tag.
  // Used by writeArtifacts to compute linear addresses for DS-relative <mem> entries.
  dsBase: number = 0;
  func: FuncContext | null = null;
  // During region emission, func is an empty frameless storage adapter for
  // the C lowerer. codeRegion is the real owner, never a callable entry.
  codeRegion: CodeRegionContext | null = null;
  readonly codeRegionDeclarations = new Map<string, CodeRegionContext>();
  artifacts: ArtifactRecord[] = [];
  semanticScopes: Array<{ tag: string; name: string }> = [];

  // C enumerators are integer constants, not memory symbols. Their value
  // determines exactly the same lowering as an equivalent literal.
  enumIndex: Map<string, EnumDefinition> = new Map();
  enumConstants: Map<string, number> = new Map();

  // Top-level `static inline` C helper functions expanded hygienically by CASM v2.
  inlineFuncs: Map<string, { name: string; source: string; fileName: string }> = new Map();

  // In-memory function index: name → imageOffset.
  // Populated in pre-phase by <func> tags; consumed by <call-named>.
  funcIndex: Map<string, number> = new Map();

  // Known arity from explicit <params> declarations. An absent declaration
  // is unknown (many unrecovered functions still use raw stack operands).
  funcParamCounts: Map<string, number> = new Map();
  funcParamFunctionPointers = new Map<string,Array<V2Type | undefined>>();
  funcParamTypes: Map<string, Array<StackElementType | WideIntegerType | undefined>> = new Map();
  funcParamEnumTypes: Map<string, Array<string | undefined>> = new Map();
  funcParamNearVectorTypes = new Map<string,Array<NearPointerElementType|undefined>>();
  funcParamNearPointerTypes = new Map<string,Array<NearPointerElementType | undefined>>();
  funcParamFarPointers: Map<string, Array<FarPointerDeclaration | undefined>> = new Map();
  funcParamStructTypes: Map<string, Array<string | undefined>> = new Map();
  funcReturnTypes: Map<string, ReturnType> = new Map();
  // Pointers are distinct from scalar DX:AX return values.
  funcFarPointerReturns: Map<string, FarPointerReturnDeclaration> = new Map();
  funcNearPointerReturns: Map<string, NearPointerElementType> = new Map();
  funcNearStructPointerReturns: Map<string, string> = new Map();
  funcStructPairReturns: Map<string, StructPairReturnDeclaration> = new Map();

  // Declared argument registers, indexed by callee, in C parameter order.
  funcRegisterArgs: Map<string, string[]> = new Map();
  // Explicit nonlegacy near/far caller/callee layout, indexed by symbol.
  funcCallLayouts: Map<string, CallLayout> = new Map();
  private funcExplicitConventions = new Map<string,string>();

  // Far-call index: name → "seg:off" string.
  // Populated by <func-stub> when <addr> contains a colon (seg:off format).
  // Used by <call-named> to emit direct far calls instead of push-cs/near-call.
  farIndex: Map<string, string> = new Map();

  // A flat, module-relative image has no fixed selector for its own CS.
  // Local numeric declarations name offsets in this payload; colon-form
  // declarations still identify external fixed far targets.
  moduleRelative = false;

  // Segment index: name → segment paragraph.
  // Populated by <func> when <seg> is present.
  // Used by <call-named> to compute far-call seg:off from funcIndex image offsets.
  segIndex: Map<string, number> = new Map();

  // Linear address index: linearAddr → name.
  // Populated by <func-stub> (and <func>) tags.  Used to build funcs.tsv.
  // Keyed by address: later registrations win, so routine <func> tags (processed
  // after stubs) automatically override any stub at the same address.
  linearIndex: Map<number, string> = new Map();

  // Function size index: linearAddr → byte count.
  // Populated when <size> is known (assembled <func> bodies via ENDSPAN, or explicit
  // <size> in <func-stub>).  Used to emit the 3rd column in funcs.tsv so that
  // trace_read.py can detect addresses past a function's end (overlay misattribution).
  linearSizeIndex: Map<number, number> = new Map();

  // Struct type index: name → { size, base, fields }
  // Populated in pre-phase by <struct> tags.
  // base: DS-relative base address of the array (e.g., 0x3144 for Unit)
  // fields: name → { offset (hex string), fieldSize (1=byte, 2=word), type }
  structIndex: Map<string, {
    size: number;
    base?: number;
    fields: Map<string, { offset: string; fieldSize: number; type: string }>;
    declaredFieldCount?: number;
    declaredLayoutExact?: boolean;
  }> = new Map();

  // Named memory address index: name → { addr?, savOffset?, type, note }
  // Populated by <mem> tags; allows asm to reference addresses by name.
  memIndex: Map<string, { addr?: number; savOffset?: string; type: string; note: string; addressSpace?: "far" }> = new Map();

  // Aggregate views are non-owning. Never add them to memIndex or trace
  // names: the two canonical uint16 cells remain the only storage owners.
  readonly wideDSCounterViews = new Map<string, WideDSCounterAlias>();
  readonly wideDSCounterViewDeclarations = new Map<string,WideDSCounterAliasDeclaration>();
  readonly wideDSCounterNative = new Map<string,NativeWideDSCounterProjection>();
  readonly wideDSCounterNames = new Set<string>();

  registerWideDSCounterView(declaration:WideDSCounterAliasDeclaration):void {
    if(this.wideDSCounterViewDeclarations.has(declaration.name))
      throw new Error(`duplicate wide DS counter view '${declaration.name}'`);
    this.wideDSCounterViewDeclarations.set(declaration.name,declaration);
  }

  validateWideDSCounterViews():void {
    if(!this.wideDSCounterViewDeclarations.size)return;
    // Include sized struct storage, even though it does not belong to the
    // primitive <mem> table. Reject known third-object overlaps.
    const canonical=new Map<string,CanonicalDSStorage>();
    for(const [name,entry] of this.memIndex) {
      const array=/^([A-Za-z_]\w*)\[(\d+)\]$/.exec(entry.type);
      const struct=array?this.structIndex.get(array[1]):this.structIndex.get(entry.type);
      const bytes=struct?struct.size*(array?Number(array[2]):1):undefined;
      canonical.set(name,{...entry,...(bytes&&Number.isSafeInteger(bytes)?{byteSize:bytes}:{})});
    }
    for(const [name,struct] of this.structIndex) {
      const count=(struct as typeof struct&{count?:number}).count;
      if(struct.base!==undefined&&count&&struct.size>0)
        canonical.set(`@struct:${name}`,{addr:struct.base,type:name,byteSize:struct.size*count});
    }
    const reserved=new Set([...this.funcIndex.keys(),...this.farIndex.keys(),...this.funcParamCounts.keys(),
      ...this.enumConstants.keys(),...this.enumIndex.keys(),...this.structIndex.keys(),...this.codeRegionDeclarations.keys()]);
    // Native direct-name macros must not replace a member name or an
    // independently declared function, enum or other storage symbol.
    const fieldNames=new Set([...this.structIndex.values()].flatMap(s=>[...s.fields.keys()]));
    for(const name of fieldNames)reserved.add(name);
    for(const name of ["offsetof","uint8_t","uint16_t","uint32_t","int8_t","int16_t","int32_t",
      "UINT8_C","UINT16_C","UINT32_C","INT8_C","INT16_C","INT32_C","UINT8_MAX","UINT16_MAX","UINT32_MAX",
      "INT8_MIN","INT16_MIN","INT32_MIN","INT8_MAX","INT16_MAX","INT32_MAX","NULL","size_t"])
      reserved.add(name);
    for(const declaration of this.wideDSCounterViewDeclarations.values()) {
      if(reserved.has(declaration.lowWord)||reserved.has(declaration.highWord))
        throw new Error("wide DS counter canonical names conflict with native projection symbols");
      const view=createWideDSCounterAlias(declaration,canonical,this.wideDSCounterViews,reserved);
      this.wideDSCounterViews.set(view.name,view);
      for(const name of [view.name,...view.canonicalWords.map(word=>word.name)])this.wideDSCounterNames.add(name);
    }
    const projectedReserved=new Set([...reserved,...this.memIndex.keys(),...this.wideDSCounterNames]);
    for(const view of this.wideDSCounterViews.values()) {
      const symbol=`casm_native_ds_view_${view.name}`;
      const projection=planNativeWideDSCounterProjection(view,symbol,projectedReserved);
      this.wideDSCounterNative.set(view.name,projection);
      for(const suffix of ["","_type","_words","_wide","_lo","_hi","_layout","_representation_ok"])
        projectedReserved.add(symbol+suffix);
    }
  }

  checkWideDSCounterCanonicalStorage(name:string,entry:CanonicalDSStorage):void {
    if(!this.wideDSCounterNames.has(name))return;
    for(const view of this.wideDSCounterViews.values())for(const word of view.canonicalWords)
      if(word.name===name&&(entry.addr!==word.addr||entry.type!==word.type||entry.addressSpace!==undefined))
        throw new Error(`wide DS counter canonical storage '${name}' was redeclared inconsistently`);
  }

  checkWideDSCounterLocalName(name:string):void {
    if(this.wideDSCounterNames.has(name)||this.wideDSCounterViews.size&&name.startsWith("casm_native_ds_view_"))
      throw new Error(`wide DS counter native projection name '${name}' cannot be shadowed`);
  }

  // All emitted asm lines, accumulated here.
  output: string[] = [];

  constructor(loadBase: number) {
    this.loadBase = loadBase;
  }

  currentCodeSegment(): number | undefined {
    if (this.codeRegion) return this.codeRegion.segment ?? undefined;
    return this.func ? this.segIndex.get(this.func.name) : undefined;
  }

  validateCodeRegions(): void {
    const globalSymbol = (name: string): boolean =>
      this.funcIndex.has(name) || this.farIndex.has(name) || this.funcParamCounts.has(name) ||
          this.funcCallLayouts.has(name) || this.funcReturnTypes.has(name) || this.funcNearPointerReturns.has(name) ||
          this.funcNearStructPointerReturns.has(name) || this.funcFarPointerReturns.has(name) || this.funcStructPairReturns.has(name) ||
          this.memIndex.has(name) || this.wideDSCounterViews.has(name) || this.enumConstants.has(name) || this.structIndex.has(name) || this.enumIndex.has(name);
    for (const [name, region] of this.codeRegionDeclarations) {
      if (globalSymbol(name))
        throw new Error(`<code-region>: '${name}' conflicts with an existing symbol`);
      for (const binding of [...region.regBindings, ...region.wideBindings])
        if (globalSymbol(binding.name) || this.codeRegionDeclarations.has(binding.name))
          throw new Error(`${name}: register binding '${binding.name}' conflicts with an existing symbol`);
    }
  }

  nearStructPointerSize(name: string): number | undefined {
    const pointer = this.func?.nearStructPointer(name);
    if (!pointer) return undefined;
    const size = this.structIndex.get(pointer.structName)?.size;
    if (!size || size < 1 || size > 0x7FFF) throw new Error(`unknown or unsupported size for struct '${pointer.structName}'`);
    return size;
  }

  farStructPointer(name: string): FarStructPointer | undefined {
    const entry = this.memIndex.get(name);
    if (entry?.addressSpace !== "far" || entry.addr === undefined) return undefined;
    const match = /^([A-Za-z_]\w*)\*$/.exec(entry.type);
    if (!match) throw new Error(`invalid far struct pointer '${name}'`);
    return {name,addr:entry.addr,structName:match[1]};
  }

  registerInlineFunc(name: string, source: string, fileName: string): void {
    const existing = this.inlineFuncs.get(name);
    if (existing) {
      if (existing.source.trim() === source.trim()) return;
      throw new Error(`duplicate static inline function '${name}'`);
    }
    this.inlineFuncs.set(name, { name, source, fileName });
  }

  registerEnum(def: EnumDefinition): void {
    if (this.enumIndex.has(def.name)) throw new Error(`duplicate enum '${def.name}'`);
    const seen = new Set<string>();
    for (const item of def.values) {
      if (seen.has(item.name) || this.enumConstants.has(item.name))
        throw new Error(`duplicate enum constant '${item.name}'`);
      seen.add(item.name);
    }
    this.enumIndex.set(def.name, def);
    for (const item of def.values) this.enumConstants.set(item.name, item.value);
  }

  validateEnumNames(requireDeclaredTypes = true): void {
    // Check after the declaration pass, so include order is irrelevant.
    for (const [name] of this.enumConstants) {
      if (this.memIndex.has(name) || this.structIndex.has(name) || this.funcIndex.has(name) || this.farIndex.has(name))
        throw new Error(`enum constant '${name}' conflicts with a global symbol`);
    }
    for (const [name] of this.enumIndex) {
      if (this.structIndex.has(name)) throw new Error(`enum '${name}' conflicts with a struct tag`);
    }
    if (requireDeclaredTypes) for (const [func, types] of this.funcParamEnumTypes) {
      for (const type of types) if (type && !this.enumIndex.has(type))
        throw new Error(`${func}: unknown enum parameter type '${type}'`);
    }
    if (requireDeclaredTypes) for (const [func, types] of this.funcParamStructTypes) {
      for (const type of types) if (type && !this.structIndex.has(type))
        throw new Error(`${func}: unknown struct parameter type '${type}'`);
    }
    if (requireDeclaredTypes) for (const [func, pointers] of this.funcParamFarPointers) {
      for (const pointer of pointers) if (pointer?.target.kind==="struct"&&!this.structIndex.has(pointer.target.structName))
        throw new Error(`${func}: unknown struct parameter type '${pointer.target.structName}'`);
    }
    if (requireDeclaredTypes) for (const [func, type] of this.funcNearStructPointerReturns) {
      if (!this.structIndex.has(type)) throw new Error(`${func}: unknown struct return type '${type}'`);
    }
    if (requireDeclaredTypes) for (const [func, pointer] of this.funcFarPointerReturns) {
      if (pointer.target.kind==="struct" && !this.structIndex.has(pointer.target.structName))
        throw new Error(`${func}: unknown struct return type '${pointer.target.structName}'`);
    }
    if (requireDeclaredTypes) for (const [func, declaration] of this.funcStructPairReturns) {
      const struct = this.structIndex.get(declaration.structName);
      if (!struct) throw new Error(`${func}: unknown struct return type '${declaration.structName}'`);
      const diagnostic = `${func}: struct-pair return requires exactly two 16-bit scalar fields at offsets 0 and 2 in a four-byte struct`;
      if (struct.size !== 4 || struct.fields.size !== 2 || struct.declaredLayoutExact === false ||
          (struct.declaredFieldCount !== undefined && struct.declaredFieldCount !== 2))
        throw new Error(diagnostic);
      const fields: StructPairReturnField[] = [];
      for (const [name, field] of struct.fields) {
        const offset = /^(?:0[xX])?[0-9A-Fa-f]+$/.test(field.offset) ? parseInt(field.offset,16) : -1;
        if ((offset !== 0 && offset !== 2) || field.fieldSize !== 2 ||
            (field.type !== "int16" && field.type !== "uint16") || !/^[A-Za-z_]\w*$/.test(name))
          throw new Error(diagnostic);
        fields.push({name,type:field.type,offset,register:offset===0?"ax":"dx"});
      }
      fields.sort((a,b)=>a.offset-b.offset);
      if (fields[0].offset !== 0 || fields[1].offset !== 2) throw new Error(diagnostic);
      this.funcStructPairReturns.set(func,{...declaration,fields:[fields[0],fields[1]]});
    }
    if (requireDeclaredTypes) for (const [name,entry] of this.memIndex) {
      if (entry.addressSpace !== "far") continue;
      // Byte-pointee far globals retain the same four-byte DS pair ABI,
      // but are only accepted by lowerers that explicitly support them.
      if (entry.type === "uint8*" || entry.type === "int8*" || entry.type === "uint8_t*" || entry.type === "int8_t*") continue;
      const pointer = this.farStructPointer(name);
      if (!pointer || !this.structIndex.has(pointer.structName))
        throw new Error(`unknown far struct pointer type for '${name}'`);
    }
  }

  // Substitute named memory globals in a line of asm.
  // Replaces [mem_name] with [0xADDR] using memIndex.
  // Only matches when the entire bracket content is the mem name (no register offsets).
  substMem(line: string): string {
    if (this.memIndex.size === 0) return line;
    return line.replace(/\[(\w+)\]/g, (_match, name) => {
      const entry = this.memIndex.get(name);
      if (entry?.addr !== undefined) {
        return `[0x${entry.addr.toString(16).toUpperCase()}]`;
      }
      return _match;
    });
  }

  registerArgs(name: string, params: string[] | undefined, declaration: string | undefined, convention?: string): string[] {
    const previous = this.funcRegisterArgs.get(name);
    const priorLayout=this.funcCallLayouts.get(name);
    const previousConvention=this.funcExplicitConventions.get(name);
    if (previousConvention && convention && previousConvention!==convention)
      throw new Error(`${name}: conflicting <call-convention> declarations`);
    const farPointers=this.funcParamFarPointers.get(name);
    const types=this.funcParamTypes.get(name);
    const hasWide=types?.some(type=>type==="int32"||type==="uint32");
    const hasPairs=!!farPointers||!!hasWide;
    if(hasPairs && params && new Set(params).size!==params.length)
      throw new Error(`${name}: duplicate parameter in multiword frame`);
    if (declaration===undefined && convention===undefined && !priorLayout && !hasPairs) return previous ?? [];
    const regs = declaration===undefined ? previous ?? [] : declaration.split(",").map(r => r.trim()).filter(Boolean);
    if (previous && previous.join(",") !== regs.join(","))
      throw new Error(`${name}: conflicting <reg-args> declarations`);
    if (!params && (convention!==undefined || declaration!==undefined)) throw new Error(`${name}: explicit calling convention/register arguments require <params>`);
    const arity=params?.length ?? (priorLayout ? priorLayout.stackParamCount+priorLayout.registers.length : regs.length);
    const layout=buildCallLayout(name,arity,regs,convention??previousConvention,hasPairs ? Array.from({length:arity},(_,i)=>farPointers?.[i]||types?.[i]==="int32"||types?.[i]==="uint32"?4 as const:2 as const) : undefined);
    if (priorLayout&&!sameCallLayout(priorLayout,layout) &&
        !(hasPairs && (!priorLayout.stackParameterBytes || (!previousConvention && convention!==undefined)) &&
          (!previousConvention || priorLayout.convention===layout.convention) &&
          priorLayout.stackParamCount===layout.stackParamCount && priorLayout.registers.join(",")===layout.registers.join(",")))
      throw new Error(`${name}: conflicting <call-convention> declarations`);
    if(convention!==undefined)this.funcExplicitConventions.set(name,convention);
    if(convention!==undefined||priorLayout||hasPairs)this.funcCallLayouts.set(name,layout);
    if(regs.length||declaration!==undefined)this.funcRegisterArgs.set(name, regs);
    return regs;
  }

  registerSignature(name: string, parameters: string[] | undefined, returnDeclaration: string | undefined, returnAbi?: string): void {
    const pairStruct = /^struct\s+([A-Za-z_]\w*)$/.exec(returnDeclaration??"")?.[1];
    if (returnAbi !== undefined && (returnAbi !== "dx:ax" || !pairStruct))
      throw new Error(`${name}: <return-abi> requires dx:ax and a struct return type`);
    if (pairStruct && returnAbi !== "dx:ax") throw new Error(`${name}: struct-pair return requires explicit <return-abi>dx:ax</return-abi>`);
    if (returnDeclaration !== undefined) {
      const pointer = parseFarPointerReturn(returnDeclaration);
      const priorPointer = this.funcFarPointerReturns.get(name);
      const priorScalar = this.funcReturnTypes.get(name);
      const priorNear = this.funcNearPointerReturns.get(name);
      const priorNearStruct=this.funcNearStructPointerReturns.get(name);
      const priorPair=this.funcStructPairReturns.get(name);
      const nearStruct=/^struct\s+([A-Za-z_]\w*)\s*\*$/.exec(returnDeclaration)?.[1];
      const near = /^(int8|uint8|int16|uint16|int32|uint32)_t\s*\*$/.exec(returnDeclaration)?.[1] as NearPointerElementType|undefined;
      if (pairStruct) {
        if(priorScalar||priorPointer||priorNear||priorNearStruct||priorPair&&priorPair.structName!==pairStruct)
          throw new Error(`${name}: conflicting <return-type> declarations`);
        if(!priorPair)this.funcStructPairReturns.set(name,{kind:"struct-pair",structName:pairStruct,nativeType:`struct ${pairStruct}`,abi:"dx:ax"});
      } else if (priorPair) {
        throw new Error(`${name}: conflicting <return-type> declarations`);
      } else if (pointer) {
        if (priorScalar || priorNear || priorNearStruct || (priorPointer && !sameFarPointerTarget(priorPointer.target,pointer.target)))
          throw new Error(`${name}: conflicting <return-type> declarations`);
        this.funcFarPointerReturns.set(name,pointer);
      } else if(near) {
        if(priorScalar||priorPointer||priorNearStruct||priorNear&&priorNear!==near)throw new Error(`${name}: conflicting <return-type> declarations`);
        this.funcNearPointerReturns.set(name,near);
      } else if(nearStruct) {
        if(priorScalar||priorPointer||priorNear||priorNearStruct&&priorNearStruct!==nearStruct)throw new Error(`${name}: conflicting <return-type> declarations`);
        this.funcNearStructPointerReturns.set(name,nearStruct);
      } else {
        const m = /^(int8|uint8|int16|uint16|int32|uint32)_t$/.exec(returnDeclaration);
        const type: ReturnType | undefined = returnDeclaration === "void" ? "void" : m?.[1] as ReturnType | undefined;
        if (!type) throw new Error(`${name}: unsupported <return-type> '${returnDeclaration}'`);
        if (priorPointer || priorNear || priorNearStruct || (priorScalar && priorScalar !== type)) throw new Error(`${name}: conflicting <return-type> declarations`);
        this.funcReturnTypes.set(name,type);
      }
    }
    const priorVectors=this.funcParamNearVectorTypes.get(name);
    if (!parameters) {
      if(priorVectors)throw new Error(`${name}: near pointer vector ABI requires explicit matching parameters`);
      return;
    }
    const signatures = parameters.map(p=>parseFunctionPointerDeclaration(p)?.type);
    const priorSignatures = this.funcParamFunctionPointers.get(name);
    if (priorSignatures && (priorSignatures.length !== signatures.length || signatures.some((t,i)=>t && priorSignatures[i] && !typesEqual(t,priorSignatures[i]!))))
      throw new Error(`${name}: conflicting function-pointer parameter declarations`);
    if (signatures.some(Boolean) || priorSignatures) this.funcParamFunctionPointers.set(name,signatures.map((t,i)=>t??priorSignatures?.[i]));
    const layout = parameterLayout(name,parameters);
    const vectors=layout.names.map(p=>layout.vectors.get(p)?.pointee);
    if(priorVectors&&(priorVectors.length!==vectors.length||priorVectors.some((v,i)=>v!==vectors[i]))||
       vectors.some(Boolean)&&!priorVectors&&this.funcParamCounts.has(name))
      throw new Error(`${name}: conflicting near pointer vector parameter declarations`);
    if(vectors.some(Boolean))this.funcParamNearVectorTypes.set(name,vectors);
    const types = layout.names.map(p => layout.scalars.get(p)?.type ?? layout.wideParameters.get(p)?.type);
    const enumTypes = layout.names.map(p => layout.scalars.get(p)?.enumName);
    const structTypes = layout.names.map(p => layout.structPointers.get(p)?.structName);
    const farPointers=layout.names.map(p=>layout.farPointers.get(p));
    const priorFar=this.funcParamFarPointers.get(name);
    const nearPointers=layout.names.map(p=>layout.pointers.get(p)?.type);
    const priorNearPointers=this.funcParamNearPointerTypes.get(name);
    const prior = this.funcParamTypes.get(name);
    const priorEnum = this.funcParamEnumTypes.get(name);
    const priorStruct = this.funcParamStructTypes.get(name);
    if (priorFar && (priorFar.length!==farPointers.length||layout.names.some((p,i)=>priorFar[i]&&
      (layout.scalars.has(p)||layout.wideParameters.has(p)||layout.pointers.has(p)||layout.structPointers.has(p)||
       (farPointers[i]&&JSON.stringify(farPointers[i]!.target)!==JSON.stringify(priorFar[i]!.target))))))
      throw new Error(`${name}: conflicting far-pointer parameter declarations`);
    if(farPointers.some((p,i)=>p&&(prior?.[i]||priorStruct?.[i]||priorEnum?.[i]||priorNearPointers?.[i])))
      throw new Error(`${name}: conflicting far-pointer parameter declarations`);
    if (prior && (prior.length !== types.length || layout.names.some((p,i)=>(layout.pointers.has(p) || structTypes[i]) && prior[i])))
      throw new Error(`${name}: conflicting typed parameter declarations`);
    if (prior && types.some((type,i)=>type && prior[i] && prior[i] !== type))
      throw new Error(`${name}: conflicting typed parameter declarations`);
    if (priorEnum && enumTypes.some((type,i)=>type && priorEnum[i] && priorEnum[i] !== type))
      throw new Error(`${name}: conflicting enum parameter declarations`);
    if (priorStruct && (priorStruct.length !== structTypes.length || layout.names.some((p,i)=>priorStruct[i] && (layout.scalars.has(p) || layout.wideParameters.has(p) || layout.pointers.has(p) || (structTypes[i] && priorStruct[i] !== structTypes[i])))))
      throw new Error(`${name}: conflicting struct-pointer parameter declarations`);
    if (priorNearPointers && (priorNearPointers.length !== nearPointers.length || layout.names.some((p,i)=>
      priorNearPointers[i] && (layout.scalars.has(p) || layout.wideParameters.has(p) || layout.structPointers.has(p) ||
        (nearPointers[i] && priorNearPointers[i] !== nearPointers[i])))))
      throw new Error(`${name}: conflicting near-pointer parameter declarations`);
    if(farPointers.some(Boolean)||priorFar) this.funcParamFarPointers.set(name,farPointers.map((p,i)=>p??priorFar?.[i]));
    if(nearPointers.some(Boolean)||priorNearPointers) this.funcParamNearPointerTypes.set(name,nearPointers.map((p,i)=>p??priorNearPointers?.[i]));
    if (types.some(Boolean) || prior) this.funcParamTypes.set(name,types.map((type,i)=>type ?? prior?.[i]));
    if (enumTypes.some(Boolean) || priorEnum) this.funcParamEnumTypes.set(name,enumTypes.map((type,i)=>type ?? priorEnum?.[i]));
    if (structTypes.some(Boolean) || priorStruct) this.funcParamStructTypes.set(name,structTypes.map((type,i)=>type ?? priorStruct?.[i]));
  }

  emit(lines: string[]): void {
    for (const l of lines) this.output.push(l);
  }

  recordArtifact(r: ArtifactRecord): void {
    this.artifacts.push(r);
  }

  pushSemanticScope(tag: string, name: string): void {
    this.semanticScopes.push({ tag, name });
  }

  popSemanticScope(): void {
    this.semanticScopes.pop();
  }

  currentSemanticScope(): { tag: string; name: string } | null {
    return this.semanticScopes[this.semanticScopes.length - 1] ?? null;
  }
}
