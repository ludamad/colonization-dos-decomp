// Shared typed IR definitions for CASM v2:
//   AST  ->  HIR (typed C CFG)  ->  LIR (legalized 16/8-bit ops + allocation)  ->  MIR (typed x86-16)
//
// Design invariants:
// - HIR contains zero x86 registers, zero instruction encodings, zero stack offsets.
// - LIR legalizes value operations and separates pre-allocation (virtual) from post-allocation (physical).
// - MIR represents machine instructions as structured typed data, never assembly strings.

import { integerInfo, type CIntegerType } from "../c-types.ts";
import type { CallConvention, CallLayout } from "../call-layout.ts";
import type { FrameContract, Reg16, SegReg } from "../segmented-ir.ts";
import type { NodeId, SourceSpan } from "./diagnostics.ts";
import type { RegLane } from "./x86_table.ts";

// ── Target C Types ───────────────────────────────────────────────────────────

export type ScalarIntType = CIntegerType;

export type V2Type =
  | { readonly kind: "void" }
  | { readonly kind: "int"; readonly intType: CIntegerType }
  | { readonly kind: "struct"; readonly name: string }
  | {
      readonly kind: "ptr";
      readonly pointee: V2Type;
      readonly constPointee: boolean;
      readonly provenance: "ds" | "ss" | "far";
      readonly signature?: { readonly returnType: V2Type; readonly params: readonly V2Type[]; readonly calleeCleanup?: boolean };
    };

export const VOID_TYPE: V2Type = Object.freeze({ kind: "void" });
export const INT8_TYPE: V2Type = Object.freeze({ kind: "int", intType: "signed-char" });
export const UINT8_TYPE: V2Type = Object.freeze({ kind: "int", intType: "unsigned-char" });
export const INT16_TYPE: V2Type = Object.freeze({ kind: "int", intType: "int" });
export const UINT16_TYPE: V2Type = Object.freeze({ kind: "int", intType: "unsigned-int" });
export const INT32_TYPE: V2Type = Object.freeze({ kind: "int", intType: "long" });
export const UINT32_TYPE: V2Type = Object.freeze({ kind: "int", intType: "unsigned-long" });

export function makePtrType(
  pointee: V2Type,
  constPointee = false,
  provenance: "ds" | "ss" | "far" = "ds",
): Extract<V2Type, { kind: "ptr" }> {
  return Object.freeze({ kind: "ptr", pointee, constPointee, provenance });
}

/** A prototyped, stack-argument C function pointer (near or far; cdecl or pascal/callee-cleaned). */
export function makeFunctionPtrType(
  returnType: V2Type,
  params: readonly V2Type[],
  far = false,
  calleeCleanup = false,
): Extract<V2Type, {kind:"ptr"}> {
  return {
    ...makePtrType(VOID_TYPE, false, far ? "far" : "ds"),
    signature: calleeCleanup ? { returnType, params, calleeCleanup: true } : { returnType, params },
  };
}

export function makeStructType(name: string): Extract<V2Type, { kind: "struct" }> {
  return Object.freeze({ kind: "struct", name });
}

export function isScalarIntC(t: CIntegerType): t is ScalarIntType {
  return t !== "long" && t !== "unsigned-long";
}

export function isWideIntType(type: V2Type): boolean {
  return type.kind === "int" && (type.intType === "long" || type.intType === "unsigned-long");
}

export function isFarPtrType(type: V2Type): boolean {
  return type.kind === "ptr" && type.provenance === "far";
}

export function typeWidthBytes(type: V2Type): 0 | 1 | 2 | 4 {
  if (type.kind === "void" || type.kind === "struct") return 0;
  if (type.kind === "ptr") return type.provenance === "far" ? 4 : 2;
  const bits = integerInfo(type.intType).bits;
  return bits === 8 ? 1 : bits === 16 ? 2 : 4;
}

export function isSignedType(type: V2Type): boolean {
  if (type.kind === "int") return integerInfo(type.intType).signed;
  return false; // pointers are unsigned offsets
}

export function typesEqual(a: V2Type, b: V2Type): boolean {
  if (a.kind !== b.kind) return false;
  if (a.kind === "void") return true;
  if (a.kind === "int" && b.kind === "int") return a.intType === b.intType;
  if (a.kind === "struct" && b.kind === "struct") return a.name === b.name;
  if (a.kind === "ptr" && b.kind === "ptr") {
    return (
      a.provenance === b.provenance &&
      a.constPointee === b.constPointee &&
      typesEqual(a.pointee, b.pointee) &&
      (!a.signature && !b.signature || !!a.signature && !!b.signature &&
        Boolean(a.signature.calleeCleanup) === Boolean(b.signature.calleeCleanup) &&
        typesEqual(a.signature.returnType,b.signature.returnType) && a.signature.params.length === b.signature.params.length &&
        a.signature.params.every((t,i)=>typesEqual(t,b.signature!.params[i])))
    );
  }
  return false;
}

export function formatType(type: V2Type): string {
  if (type.kind === "void") return "void";
  if (type.kind === "int") return type.intType;
  if (type.kind === "struct") return `struct ${type.name}`;
  const farStr = type.provenance === "far" ? "far " : "";
  return `${type.constPointee ? "const " : ""}${formatType(type.pointee)} ${farStr}*`;
}

// ── External Environment / ABI Declarations ──────────────────────────────────

export interface V2StructFieldDecl {
  readonly name: string;
  readonly offset: number;
  readonly type: V2Type;
  /** If set, this field is an inline fixed-size array inside the struct (e.g. uint8[6]). */
  readonly arrayCount?: number;
  /** Byte stride per element for inline struct array fields (defaults to element scalar/struct size). */
  readonly elemStride?: number;
}

export interface V2StructDecl {
  readonly name: string;
  readonly size: number;
  readonly fields: readonly V2StructFieldDecl[];
}

export interface V2ArrayDecl {
  readonly name: string;
  readonly address: number; // DS offset 0..0xFFFF
  readonly elemType: V2Type;
  readonly elemStride: number; // bytes per element (may be struct size)
  readonly count?: number;
}

export interface V2GlobalDecl {
  readonly name: string;
  readonly address: number; // DS offset 0..0xFFFF
  readonly type: V2Type;
  readonly volatile?: boolean;
}

export interface V2ExternFuncDecl {
  readonly name: string;
  readonly returnType: V2Type;
  readonly params: readonly { readonly name: string; readonly type: V2Type }[];
  readonly convention: CallConvention;
  readonly regArgs?: readonly ("ax" | "dx" | "bx" | "cx")[];
  /** Target label or address for call emission (defaults to function name). */
  readonly asmTarget?: string;
  /** Optional far target segment:offset for direct `call word SEG : word OFF`. */
  readonly farTarget?: { readonly seg: number; readonly off: number };
  /** Emit Borland intra-segment far call (`push cs; call near target`). */
  readonly sameSegmentFar?: boolean;
  /** C89 unprototyped declaration `int f()` (no `<params>` metadata); accepts 16-bit promoted args. */
  readonly unprototyped?: boolean;
}

export interface V2InlineFuncDecl {
  readonly name: string;
  readonly source: string;
  readonly fileName?: string;
}

export interface V2CompileOptions {
  readonly fileName?: string;
  readonly convention?: CallConvention;
  readonly regArgs?: readonly ("ax" | "dx" | "bx" | "cx")[];
  readonly globals?: readonly V2GlobalDecl[];
  readonly arrays?: readonly V2ArrayDecl[];
  readonly structs?: readonly V2StructDecl[];
  readonly enums?: ReadonlyMap<string, number>;
  readonly externs?: readonly V2ExternFuncDecl[];
  /** Hygienic AST-level `static inline` helper definitions expanded before HIR. */
  readonly inlineFuncs?: readonly V2InlineFuncDecl[];
  /** Prefer compact pair zero tests. The resident bridge retains legacy layouts. */
  readonly compactWideZero?: boolean;
  /** Reuse an unchanged ES/base pair within a basic block. */
  readonly reuseFarBase?: boolean;
  /** Fold nonvolatile word arguments directly into right-to-left memory pushes. */
  readonly compactWordArgs?: boolean;
  /** Strip all @casm hints after parsing so hint-stripped semantic equivalence can be tested. */
  readonly stripHints?: boolean;
  /** Skip standalone single-function assembly (e.g. when linking extern labels in a multi-function unit). */
  readonly skipAssemble?: boolean;
  /** Default ModRM direction bit for reg-reg mov/alu/cmp ("rm" = d=0 NASM default, "r" = d=1 Borland C default). */
  readonly defaultRegDir?: "rm" | "r";
  /** Authoritative external frame layout (from `<func>` metadata) so allocator & bridge share one frame contract. */
  readonly externalFrame?: {
    readonly localBytes: number;
    readonly pinnedLocals?: ReadonlyMap<string, { readonly bpOffset: number; readonly width: 1 | 2; readonly bytes?: number }>;
  };
}

// ── Source Origin ────────────────────────────────────────────────────────────

export interface Origin {
  readonly nodeId: NodeId;
  readonly span: SourceSpan;
}

// ── AST (Frontend output, node-IDed, hint-attached via HintTable) ────────────

export interface AstParam {
  readonly id: NodeId;
  readonly span: SourceSpan;
  readonly name: string;
  readonly type: V2Type;
}

export interface AstFunction {
  readonly id: NodeId;
  readonly span: SourceSpan;
  readonly name: string;
  readonly returnType: V2Type;
  readonly params: readonly AstParam[];
  readonly body: readonly AstStmt[];
}

export type AstUnaryOp = "-" | "~" | "!";
export type AstBinaryOp =
  | "+"
  | "-"
  | "*"
  | "/"
  | "%"
  | "&"
  | "|"
  | "^"
  | "<<"
  | ">>"
  | "=="
  | "!="
  | "<"
  | "<="
  | ">"
  | ">="
  | "&&"
  | "||";

export type AstCompoundOp = "+=" | "-=" | "*=" | "&=" | "|=" | "^=" | "<<=" | ">>=";

export type AstExpr =
  | {
      readonly kind: "int-lit";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly value: number;
      readonly intType: CIntegerType;
    }
  | { readonly kind: "var"; readonly id: NodeId; readonly span: SourceSpan; readonly name: string }
  | {
      readonly kind: "unary";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly op: AstUnaryOp;
      readonly operand: AstExpr;
    }
  | {
      readonly kind: "binary";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly op: AstBinaryOp;
      readonly left: AstExpr;
      readonly right: AstExpr;
    }
  | {
      readonly kind: "ternary";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly condition: AstExpr;
      readonly thenExpr: AstExpr;
      readonly elseExpr: AstExpr;
    }
  | {
      readonly kind: "cast";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly targetType: V2Type;
      readonly operand: AstExpr;
    }
  | { readonly kind: "deref"; readonly id: NodeId; readonly span: SourceSpan; readonly pointer: AstExpr }
  | {
      readonly kind: "post-deref";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly pointerName: string;
      readonly op: "inc" | "dec";
    }
  | {
      readonly kind: "addr-of";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly target: AstLValue;
    }
  | {
      readonly kind: "index";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly base: AstExpr;
      readonly index: AstExpr;
    }
  | {
      readonly kind: "member";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly base: AstExpr;
      readonly field: string;
      readonly viaPointer: boolean;
    }
  | {
      readonly kind: "call";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly callee: string;
      readonly target?: AstExpr;
      readonly args: readonly AstExpr[];
    }
  | {
      readonly kind: "assign-expr";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly target: AstLValue;
      readonly value: AstExpr;
    }
  | {
      readonly kind: "compound-expr";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly op: AstCompoundOp;
      readonly target: AstLValue;
      readonly value: AstExpr;
    }
  | {
      readonly kind: "update-expr";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly op: "inc" | "dec";
      readonly prefix: boolean;
      readonly target: AstLValue;
    };

export type AstLValue =
  | { readonly kind: "var"; readonly id: NodeId; readonly span: SourceSpan; readonly name: string }
  | { readonly kind: "deref"; readonly id: NodeId; readonly span: SourceSpan; readonly pointer: AstExpr }
  | {
      readonly kind: "post-deref";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly pointerName: string;
      readonly op: "inc" | "dec";
    }
  | {
      readonly kind: "index";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly base: AstExpr;
      readonly index: AstExpr;
    }
  | {
      readonly kind: "member";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly base: AstExpr;
      readonly field: string;
      readonly viaPointer: boolean;
    };

export interface AstSwitchCase {
  readonly value?: number; // undefined = default (or unresolved constant expr in `expr`)
  readonly expr?: AstExpr; // optional constant expression (e.g. enum identifier or negated constant)
  readonly body: readonly AstStmt[];
  readonly span: SourceSpan;
}

export type AstStmt =
  | { readonly kind: "block"; readonly id: NodeId; readonly span: SourceSpan; readonly body: readonly AstStmt[] }
  | {
      readonly kind: "decl";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly name: string;
      readonly type: V2Type;
      readonly init?: AstExpr;
      readonly arrayCount?: number;
    }
  | {
      readonly kind: "assign";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly target: AstLValue;
      readonly value: AstExpr;
    }
  | {
      readonly kind: "compound";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly target: AstLValue;
      readonly op: AstCompoundOp;
      readonly value: AstExpr;
    }
  | {
      readonly kind: "update";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly target: AstLValue;
      readonly op: "inc" | "dec";
      readonly prefix: boolean;
    }
  | { readonly kind: "expr-stmt"; readonly id: NodeId; readonly span: SourceSpan; readonly expr: AstExpr }
  | { readonly kind: "label"; readonly id: NodeId; readonly span: SourceSpan; readonly name: string }
  | { readonly kind: "goto"; readonly id: NodeId; readonly span: SourceSpan; readonly target: string }
  | {
      readonly kind: "if";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly condition: AstExpr;
      readonly thenBody: readonly AstStmt[];
      readonly elseBody?: readonly AstStmt[];
    }
  | {
      readonly kind: "while";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly condition: AstExpr;
      readonly body: readonly AstStmt[];
    }
  | {
      readonly kind: "do-while";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly body: readonly AstStmt[];
      readonly condition: AstExpr;
    }
  | {
      readonly kind: "for";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly init?: AstStmt;
      readonly condition?: AstExpr;
      readonly step?: AstStmt;
      readonly body: readonly AstStmt[];
    }
  | {
      readonly kind: "switch";
      readonly id: NodeId;
      readonly span: SourceSpan;
      readonly value: AstExpr;
      readonly cases: readonly AstSwitchCase[];
    }
  | { readonly kind: "break"; readonly id: NodeId; readonly span: SourceSpan }
  | { readonly kind: "continue"; readonly id: NodeId; readonly span: SourceSpan }
  | { readonly kind: "return"; readonly id: NodeId; readonly span: SourceSpan; readonly value?: AstExpr };

// ── HIR (Typed C Semantics, Control Flow & Effects — NO x86) ─────────────────

export type VReg = number;
export type HirVarId = number;
export type BlockId = number;

export type CmpOp = "==" | "!=" | "<" | "<=" | ">" | ">=";
export type HirArithOp = "+" | "-" | "*" | "/" | "%" | "&" | "|" | "^" | "<<" | ">>";
export type HirBinOp = HirArithOp | CmpOp;

export interface HirVar {
  readonly id: HirVarId;
  readonly name: string;
  readonly type: V2Type;
  readonly isParam: boolean;
  readonly paramIndex?: number;
  readonly declNodeId: NodeId;
  readonly span: SourceSpan;
  /** Non-zero for local stack arrays (`uint16_t buf[N]`). */
  readonly arrayBytes?: number;
}

export type HirInst =
  | { readonly kind: "const"; readonly dst: VReg; readonly type: V2Type; readonly value: number; readonly origin: Origin }
  | { readonly kind: "var-read"; readonly dst: VReg; readonly varId: HirVarId; readonly type: V2Type; readonly origin: Origin }
  | {
      readonly kind: "var-write";
      readonly varId: HirVarId;
      readonly src: VReg;
      readonly type: V2Type;
      /** Optional hint-bearing node for the statement/update that wrote this variable. */
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "global-read";
      readonly dst: VReg;
      readonly globalName: string;
      readonly address: number;
      readonly type: V2Type;
      readonly volatile: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "global-write";
      readonly globalName: string;
      readonly address: number;
      readonly src: VReg;
      readonly type: V2Type;
      readonly volatile: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "unary";
      readonly op: "neg" | "bitnot" | "lognot";
      readonly dst: VReg;
      readonly src: VReg;
      readonly type: V2Type;
      readonly origin: Origin;
    }
  | {
      readonly kind: "binary";
      readonly op: HirBinOp;
      readonly dst: VReg;
      readonly left: VReg;
      readonly right: VReg;
      /** Type of the operands after C89 usual arithmetic conversions. */
      readonly operandType: V2Type;
      /** Result type (int for comparisons; operandType for arithmetic). */
      readonly type: V2Type;
      readonly origin: Origin;
    }
  | {
      readonly kind: "cast";
      readonly dst: VReg;
      readonly src: VReg;
      readonly fromType: V2Type;
      readonly toType: V2Type;
      readonly origin: Origin;
    }
  | {
      readonly kind: "ptr-add";
      readonly dst: VReg;
      readonly base: VReg;
      readonly index: VReg;
      readonly elemSize: number;
      readonly sub: boolean;
      readonly type: V2Type;
      readonly origin: Origin;
    }
  | {
      readonly kind: "load";
      readonly dst: VReg;
      readonly addr: VReg;
      readonly type: V2Type;
      readonly volatile: boolean;
      readonly isFar?: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "store";
      readonly addr: VReg;
      readonly src: VReg;
      readonly type: V2Type;
      readonly volatile: boolean;
      readonly isFar?: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "call";
      readonly dst?: VReg;
      readonly callee: string;
      readonly asmTarget: string;
      readonly indirect?: { readonly value: VReg; readonly slot: boolean; readonly segment?: "ds" | "ss" };
      readonly farTarget?: { readonly seg: number; readonly off: number };
      readonly sameSegmentFar?: boolean;
      readonly args: readonly VReg[];
      readonly argTypes: readonly V2Type[];
      readonly argNodeIds?: readonly NodeId[];
      readonly returnType: V2Type;
      readonly callLayout: CallLayout;
      readonly origin: Origin;
    }
  | {
      readonly kind: "intrinsic";
      readonly name:
        | "casm_in8"
        | "casm_out8"
        | "casm_cli"
        | "casm_sti"
        | "casm_atomic_xchg8"
        | "casm_memcpy_bytes"
        | "casm_memcpy_words"
        | "casm_memset_bytes"
        | "casm_memset_words"
        | "casm_strlen_far"
        | "dos_far_read32"
        | "dos_cs_load8"
        | "dos_cs_load16"
        | "dos_es_load8"
        | "dos_es_load16"
        | "dos_es_store8"
        | "dos_es_store16"
        | "dos_ss_load8"
        | "dos_ss_load16"
        | "dos_ss_store8"
        | "dos_ss_store16"
        | "dos_set_es"
        | "dos_set_ds"
        | "dos_push_ds"
        | "dos_pop_ds"
        | "dos_stack_push16"
        | "dos_stack_pop16"
        | "dos_ds_from_es"
        | "dos_lds_ptr"
        | "dos_lds_es"
        | "dos_lds_ds"
        | "dos_ds_load16"
        | "dos_get_ds"
        | "dos_get_ss"
        | "dos_get_es"
        | "dos_get_cs"
        | "dos_make_far_ptr"
        | "dos_get_version"
        | "dos_relocated_address"
        | "dos_clear_direction_flag"
        | "dos_set_direction_flag"
        | "casm_repne_scasb"
        | "casm_lodsb"
        | "casm_lodsb8"
        | "casm_stosb"
        | "casm_stosw"
        | "casm_outsb"
        | "casm_rep_outsb"
        | "casm_insb"
        | "casm_shr_round8"
        | "casm_adc16"
        | "casm_sbb16"
        | "casm_rcl16"
        | "casm_rcr16"
        | "casm_xchg16"
        | "casm_xchg_al_ah"
        | "dos_int86_ax"
        | "dos_int_ax"
        | "dos_alloc_paragraphs"
        | "dos_free_block"
        | "dos_resize_block"
        | "dos_query_max_conventional_bytes"
        | "casm_make16"
        | "casm_make32";
      readonly dst?: VReg;
      readonly args: readonly VReg[];
      readonly returnType: V2Type;
      readonly origin: Origin;
    };

export type HirBranchCond =
  | {
      readonly kind: "cmp";
      readonly op: CmpOp;
      readonly left: VReg;
      readonly right: VReg;
      readonly operandType: V2Type;
      readonly compareNodeId?: NodeId;
    }
  | {
      readonly kind: "truth";
      readonly value: VReg;
      readonly operandType: V2Type;
      readonly compareNodeId?: NodeId;
    };

export type HirTerm =
  | { readonly kind: "jump"; readonly target: BlockId; readonly origin: Origin }
  | {
      readonly kind: "branch";
      readonly cond: HirBranchCond;
      readonly trueTarget: BlockId;
      readonly falseTarget: BlockId;
      readonly controlNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "switch";
      readonly value: VReg;
      readonly valueType: V2Type;
      readonly cases: readonly { readonly value: number; readonly target: BlockId }[];
      readonly defaultTarget: BlockId;
      readonly controlNodeId?: NodeId;
      readonly origin: Origin;
    }
  | { readonly kind: "return"; readonly value?: VReg; readonly origin: Origin };

export interface HirBlock {
  readonly id: BlockId;
  readonly label: string;
  readonly insts: readonly HirInst[];
  readonly term: HirTerm;
}

export interface HirLoopMeta {
  readonly controlNodeId: NodeId;
  readonly kind: "while" | "do-while" | "for";
  readonly preheaderId: BlockId;
  readonly condBlockIds: readonly BlockId[];
  readonly headerId: BlockId;
  readonly bodyEntryId: BlockId;
  readonly latchId: BlockId;
  readonly exitId: BlockId;
}

export interface HirIfMeta {
  readonly controlNodeId: NodeId;
  readonly condBlockId: BlockId;
  readonly thenEntryId: BlockId;
  readonly elseEntryId: BlockId;
  readonly mergeId: BlockId;
}

export interface HirFunction {
  readonly nodeId: NodeId;
  readonly span: SourceSpan;
  readonly name: string;
  readonly returnType: V2Type;
  readonly callLayout: CallLayout;
  readonly vars: readonly HirVar[];
  readonly vregTypes: ReadonlyMap<VReg, V2Type>;
  readonly entryBlock: BlockId;
  readonly blocks: readonly HirBlock[];
  readonly loops: readonly HirLoopMeta[];
  readonly ifs: readonly HirIfMeta[];
}

// ── LIR (Legalized 8/16-bit Operations + Physical Locations) ─────────────────

export type Reg8 = "al" | "cl" | "dl" | "bl" | "ah" | "ch" | "dh" | "bh";
export type GeneralReg = Reg16 | Reg8;

export type LirVal =
  | { readonly kind: "vreg"; readonly id: VReg; readonly width: 1 | 2; readonly signed: boolean }
  | { readonly kind: "var"; readonly varId: HirVarId; readonly width: 1 | 2; readonly signed: boolean }
  | { readonly kind: "imm"; readonly value: number; readonly width: 1 | 2; readonly signed: boolean };

export type LirInst =
  | {
      readonly kind: "mov";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly src: LirVal;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "alu";
      readonly op: "+" | "-" | "&" | "|" | "^";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly left: LirVal;
      readonly right: LirVal;
      readonly evalOrder: "ltr" | "rtl";
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "unary";
      readonly op: "neg" | "bitnot";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly src: LirVal;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "shift";
      readonly op: "shl" | "shr" | "sar";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly value: LirVal;
      readonly count: LirVal;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "mul";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly left: LirVal;
      readonly right: LirVal;
      readonly signed: boolean;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "divmod";
      readonly op: "div" | "mod";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly left: LirVal;
      readonly right: LirVal;
      readonly signed: boolean;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "alu-pair";
      readonly op: "add" | "sub";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly leftLo: LirVal;
      readonly leftHi: LirVal;
      readonly rightLo: LirVal;
      readonly rightHi: LirVal;
      readonly origin: Origin;
    }
  | {
      readonly kind: "shift-pair";
      readonly op: "shl" | "shr" | "sar";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly srcLo: LirVal;
      readonly srcHi: LirVal;
      readonly count: number;
      readonly origin: Origin;
    }
  | {
      readonly kind: "sext16to32";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly src: LirVal;
      readonly origin: Origin;
    }
  | {
      readonly kind: "load-far";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly off: Exclude<LirVal, { kind: "imm" }>;
      readonly seg: Exclude<LirVal, { kind: "imm" }>;
      readonly disp: number;
      readonly width: 1 | 2;
      readonly segKeyId: string;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "store-far";
      readonly off: Exclude<LirVal, { kind: "imm" }>;
      readonly seg: Exclude<LirVal, { kind: "imm" }>;
      readonly disp: number;
      readonly src: LirVal;
      readonly width: 1 | 2;
      readonly segKeyId: string;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "intrinsic";
      readonly name:
        | "casm_in8"
        | "casm_out8"
        | "casm_cli"
        | "casm_sti"
        | "casm_atomic_xchg8"
        | "casm_memcpy_bytes"
        | "casm_memcpy_words"
        | "casm_memset_bytes"
        | "casm_memset_words"
        | "casm_strlen_far"
        | "dos_far_read32"
        | "dos_cs_load8"
        | "dos_cs_load16"
        | "dos_es_load8"
        | "dos_es_load16"
        | "dos_es_store8"
        | "dos_es_store16"
        | "dos_ss_load8"
        | "dos_ss_load16"
        | "dos_ss_store8"
        | "dos_ss_store16"
        | "dos_set_es"
        | "dos_set_ds"
        | "dos_push_ds"
        | "dos_pop_ds"
        | "dos_stack_push16"
        | "dos_stack_pop16"
        | "dos_ds_from_es"
        | "dos_lds_ptr"
        | "dos_lds_es"
        | "dos_lds_ds"
        | "dos_ds_load16"
        | "dos_get_ds"
        | "dos_get_ss"
        | "dos_get_es"
        | "dos_get_cs"
        | "dos_make_far_ptr"
        | "dos_get_version"
        | "dos_relocated_address"
        | "dos_clear_direction_flag"
        | "dos_set_direction_flag"
        | "casm_repne_scasb"
        | "casm_lodsb"
        | "casm_lodsb8"
        | "casm_stosb"
        | "casm_stosw"
        | "casm_outsb"
        | "casm_rep_outsb"
        | "casm_insb"
        | "casm_shr_round8"
        | "casm_adc16"
        | "casm_sbb16"
        | "casm_rcl16"
        | "casm_rcr16"
        | "casm_xchg16"
        | "casm_xchg_al_ah"
        | "dos_int86_ax"
        | "dos_int_ax"
        | "dos_alloc_paragraphs"
        | "dos_free_block"
        | "dos_resize_block"
        | "dos_query_max_conventional_bytes"
        | "casm_make16"
        | "casm_make32";
      readonly dst?: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi?: Exclude<LirVal, { kind: "imm" }>;
      readonly args: readonly LirVal[];
      readonly origin: Origin;
    }
  | {
      readonly kind: "extend";
      readonly mode: "sext" | "zext" | "trunc";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly src: LirVal;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "cmp-val";
      readonly op: CmpOp;
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly left: LirVal;
      readonly right: LirVal;
      readonly signed: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "load-global";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly address: number;
      readonly width: 1 | 2;
      readonly volatile: boolean;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "store-global";
      readonly address: number;
      readonly src: LirVal;
      readonly width: 1 | 2;
      readonly volatile: boolean;
      readonly hintNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "load-ind";
      readonly dst: Exclude<LirVal, { kind: "imm" }>;
      readonly addr: Exclude<LirVal, { kind: "imm" }>;
      readonly disp: number;
      readonly width: 1 | 2;
      readonly volatile: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "store-ind";
      readonly addr: Exclude<LirVal, { kind: "imm" }>;
      readonly disp: number;
      readonly src: LirVal;
      readonly width: 1 | 2;
      readonly volatile: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "call";
      readonly dst?: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi?: Exclude<LirVal, { kind: "imm" }>;
      readonly returnBytes?: 0 | 1 | 2 | 4;
      readonly callee: string;
      readonly asmTarget: string;
      readonly indirect?: { readonly value: LirVal; readonly slot: boolean; readonly segment?: "ds" | "ss"; readonly frameHi?: LirVal };
      readonly farTarget?: { readonly seg: number; readonly off: number };
      readonly sameSegmentFar?: boolean;
      readonly stage?: "before-push" | "after-push";
      readonly args: readonly LirVal[];
      readonly registerArgTypes?: readonly V2Type[];
      readonly registerArgNodeIds?: readonly NodeId[];
      readonly argNodeIds?: readonly (NodeId | undefined)[];
      readonly stackArgBytes?: readonly (1 | 2 | 4)[];
      readonly callLayout: CallLayout;
      readonly origin: Origin;
    }
  | {
      readonly kind: "near-to-far";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly src: LirVal;
      readonly seg: "ds" | "ss";
      readonly origin: Origin;
    }
  | {
      readonly kind: "mul-wide";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly leftLo: LirVal;
      readonly leftHi: LirVal;
      readonly rightLo: LirVal;
      readonly rightHi: LirVal;
      readonly signed: boolean;
      /** True when both inputs are proven sign/zero-extended 16-bit values (single 16x16->32 imul/mul). */
      readonly widening16?: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "divmod-wide";
      readonly op: "div" | "mod";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly leftLo: LirVal;
      readonly leftHi: LirVal;
      readonly rightLo: LirVal;
      readonly rightHi: LirVal;
      readonly signed: boolean;
      readonly origin: Origin;
    }
  | {
      readonly kind: "shift-pair-var";
      readonly op: "shl" | "shr" | "sar";
      readonly dstLo: Exclude<LirVal, { kind: "imm" }>;
      readonly dstHi: Exclude<LirVal, { kind: "imm" }>;
      readonly srcLo: LirVal;
      readonly srcHi: LirVal;
      readonly count: LirVal;
      readonly origin: Origin;
    };

export type LirTerm =
  | {
      readonly kind: "jump";
      readonly target: BlockId;
      readonly controlNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "branch-cmp";
      /** Compiler-generated second high-word predicate of a wide comparison. */
      readonly reuseWideFlags?: boolean;
      /** Compiler-generated range predicate reusing exact SUB flags (SF/OF/ZF) from a dec-chain step. */
      readonly reuseSubCompare?: boolean;
      readonly op: CmpOp;
      readonly left: LirVal;
      readonly right: LirVal;
      readonly signed: boolean;
      readonly trueTarget: BlockId;
      readonly falseTarget: BlockId;
      /** Which target should be laid out immediately after this block when possible. */
      readonly fallthrough: "true" | "false";
      readonly controlNodeId?: NodeId;
      readonly compareNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "branch-test";
      readonly op: "==" | "!=";
      readonly left: LirVal;
      readonly mask: LirVal;
      readonly trueTarget: BlockId;
      readonly falseTarget: BlockId;
      readonly fallthrough: "true" | "false";
      readonly controlNodeId?: NodeId;
      readonly compareNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "switch-table";
      readonly value: LirVal;
      readonly minVal: number;
      readonly caseTargets: readonly BlockId[]; // indexed by (value - minVal)
      readonly defaultTarget: BlockId;
      readonly controlNodeId?: NodeId;
      readonly origin: Origin;
    }
  | {
      readonly kind: "return";
      readonly value?: LirVal;
      readonly valueHi?: LirVal;
      readonly origin: Origin;
    };

export interface LirBlock {
  readonly id: BlockId;
  readonly label: string;
  readonly insts: readonly LirInst[];
  readonly term: LirTerm;
}

export interface LirFunction {
  readonly nodeId: NodeId;
  readonly span: SourceSpan;
  readonly name: string;
  readonly returnType: V2Type;
  readonly callLayout: CallLayout;
  readonly vars: readonly HirVar[];
  /** Maps any 4-byte HIR variable (32-bit int or far pointer) to its legalized 16-bit (lo, hi) pair. */
  readonly wideVars?: ReadonlyMap<HirVarId, { readonly loVarId: HirVarId; readonly hiVarId: HirVarId;
    readonly declNodeId: NodeId; readonly farPointer?: boolean }>;
  /** Physical emission order of basic blocks (already reflects loop= and polarity= hints). */
  readonly blockOrder: readonly BlockId[];
  readonly blocks: ReadonlyMap<BlockId, LirBlock>;
}

// ── Allocated LIR (Physical Storage Assigned) ────────────────────────────────

export type PhysicalLoc =
  | { readonly kind: "reg16"; readonly reg: Reg16 }
  | { readonly kind: "reg8"; readonly reg: Reg8 }
  | { readonly kind: "stack"; readonly bpOffset: number; readonly width: 1 | 2 };

export interface AllocatedLirFunction {
  readonly lir: LirFunction;
  readonly useBpFrame: boolean;
  readonly frameKind?: "bp" | "bp-r" | "enter" | "none";
  readonly frameContract: FrameContract;
  readonly localStackBytes: number;
  /** Physical location assigned to each HIR variable. */
  readonly varLocs: ReadonlyMap<HirVarId, PhysicalLoc>;
  /** Initial incoming location of each parameter (stack [bp+N] or ABI register). */
  readonly paramInLocs: ReadonlyMap<HirVarId, PhysicalLoc>;
  /** Physical location assigned to each virtual register. */
  readonly vregLocs: ReadonlyMap<VReg, PhysicalLoc>;
  /** Live variable/vreg keys at block entry/exit for verification & selection. */
  readonly liveIn: ReadonlyMap<BlockId, ReadonlySet<string>>;
  readonly liveOut: ReadonlyMap<BlockId, ReadonlySet<string>>;
  /** Live physical register lanes immediately AFTER each instruction index in each block. */
  readonly livePhysAfter: ReadonlyMap<BlockId, readonly ReadonlySet<RegLane>[]>;
  /** Live physical register lanes at each block terminator (before control transfer). */
  readonly livePhysAtTerm: ReadonlyMap<BlockId, ReadonlySet<RegLane>>;
}

// ── MIR (Typed x86-16 Machine Instructions — NO assembly strings) ────────────

export type ConditionCode =
  | "e"
  | "ne"
  | "l"
  | "le"
  | "g"
  | "ge"
  | "b"
  | "be"
  | "a"
  | "ae"
  | "s"
  | "ns"
  | "o"
  | "no";

export interface MirMemOperand {
  readonly kind: "mem";
  readonly width: 1 | 2;
  readonly base?: "bx" | "bp" | "si" | "di";
  readonly index?: "si" | "di";
  readonly disp: number;
  readonly dispWidth?: 1 | 2;
  /** Optional local label displacement (emitted as `word .label-0` for CS-relative tables). */
  readonly dispLabel?: string;
  readonly seg?: SegReg;
}

export type MirOperand =
  | { readonly kind: "reg16"; readonly reg: Reg16 }
  | { readonly kind: "reg8"; readonly reg: Reg8 }
  | { readonly kind: "sreg"; readonly reg: SegReg }
  | { readonly kind: "imm"; readonly value: number; readonly width?: 1 | 2 }
  | MirMemOperand
  | { readonly kind: "label"; readonly label: string }
  | { readonly kind: "far"; readonly seg: number; readonly off: number };

export type MirOpcode =
  | "mov"
  | "add"
  | "sub"
  | "adc"
  | "sbb"
  | "and"
  | "or"
  | "xor"
  | "cmp"
  | "test"
  | "inc"
  | "dec"
  | "neg"
  | "not"
  | "shl"
  | "shr"
  | "sar"
  | "rol"
  | "ror"
  | "rcl"
  | "rcr"
  | "mul"
  | "imul"
  | "div"
  | "idiv"
  | "xchg"
  | "lea"
  | "les"
  | "lds"
  | "push"
  | "pop"
  | "pushf"
  | "popf"
  | "cbw"
  | "cwd"
  | "enter"
  | "leave"
  | "nop"
  | "clc"
  | "stc"
  | "cmc"
  | "cld"
  | "std"
  | "cli"
  | "sti"
  | "movsb"
  | "movsw"
  | "stosb"
  | "stosw"
  | "lodsb"
  | "lodsw"
  | "scasb"
  | "scasw"
  | "cmpsb"
  | "cmpsw"
  | "outsb"
  | "outsw"
  | "insb"
  | "insw"
  | "in"
  | "out"
  | "int"
  | "call"
  | "jmp"
  | "jcc"
  | "loop"
  | "loopz"
  | "loopnz"
  | "jcxz"
  | "ret"
  | "retf"
  | "iret";

export interface MirEncoding {
  /** Select d=1 (`.r` in assemble.ts) vs d=0 encoding for reg-reg mov/alu. */
  readonly dir?: "r" | "rm";
  /** Force signed 8-bit (`byte`) or 16-bit (`word`) immediate encoding. */
  readonly immWidth?: 1 | 2;
  /** Explicit short (rel8) vs near (rel16) branch encoding. */
  readonly branchWidth?: "short" | "near";
  /** Optional REP/REPNE prefix for string operations. */
  readonly rep?: "rep" | "repne";
  /** Optional explicit segment override prefix on string/direct ops. */
  readonly segOverride?: SegReg;
  /** True for indirect far transfers (`call far [m]` / `jmp far [m]`). */
  readonly farIndirect?: boolean;
  /** Force ModRM encoding instead of short accumulator/register form (e.g. `mov ax, word [disp]`). */
  readonly forceModRm?: boolean;
}

export interface MirInst {
  readonly op: MirOpcode;
  readonly operands: readonly MirOperand[];
  readonly cc?: ConditionCode;
  readonly encoding?: MirEncoding;
  /** Optional explicit call ABI metadata (for verifier). */
  readonly callLayout?: CallLayout;
  /** Caller-cleaned argument words may remain until the verified BP-frame exit. */
  readonly callDeferredCleanup?: true;
  /** Whole-function MIR: near CALL following a pushed CS to enter a far ABI. */
  readonly callPushedCs?: true;
  /** Physical register argument widths (byte arguments define only the low lane). */
  readonly callRegisterBytes?: readonly (1 | 2)[];
  /** Source value width, excluding ABI stack padding, of each stack parameter. */
  readonly callStackArgBytes?: readonly (1 | 2 | 4)[];
  /** A word PUSH whose low byte is the value and high byte is ABI padding. */
  readonly byteArgumentPush?: true;
  /** A word MOV between byte-addressable registers copying only the low byte; high byte is padding. */
  readonly byteCopyParent?: true;
  /** A word INC used for a byte result; the high byte and arithmetic flags are not C values. */
  readonly byteIncParent?: true;
  /** String op explicitly emitted without `cld` under DOS C ABI (`DF=0` invariant). */
  readonly abiClearDf?: true;
  /** Link-time segment literal whose immediate word receives the DOS loader fixup. */
  readonly relocatedSegment?: number;
  /** Memory access explicitly emitted by `dos_ds_load16(imm)` inside a borrowed DS scope. */
  readonly explicitDsAccess?: true;
  /** Declared return value byte width for `call` instructions (0=void, 1=AL, 2=AX, 4=DX:AX). */
  readonly callReturnBytes?: 0 | 1 | 2 | 4;
  /** Verified service-specific interrupt contract, never a generic INT escape. */
  readonly dosService?: "get-version" | "alloc-paragraphs" | "free-block" | "resize-block" | "query-max-paragraphs" | "int21" | "int10" | "int16" | "int1a" | "int33" | "int21-ax" | "int10-ax" | "int16-ax" | "int1a-ax" | "int33-ax";
  /** Exact physical instruction implementing a typed C primitive. */
  readonly typedIntrinsic?: "repne-scasb" | "lodsb" | "stosb" | "stosw" | "outsb" | "rep-outsb" | "insb" | "shr-round8" | "adc16" | "sbb16" | "rcl16" | "rcr16" | "xchg16" | "std";
  readonly origin?: Origin;
}

export interface MirBlock {
  readonly label: string;
  readonly insts: readonly MirInst[];
}

export interface MirDataTable {
  readonly label: string;
  readonly targetLabels: readonly string[];
}

export interface MirFunction {
  readonly backend: "v2";
  readonly name: string;
  readonly returnType: V2Type;
  readonly callLayout: CallLayout;
  readonly useBpFrame: boolean;
  readonly frameContract: FrameContract;
  readonly localStackBytes: number;
  readonly blocks: readonly MirBlock[];
  readonly dataTables?: readonly MirDataTable[];
}
