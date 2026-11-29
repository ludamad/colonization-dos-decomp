// Typed C semantics and control-flow lowering. No storage allocation or hint
// interpretation belongs here.
import { convertInteger, integerInfo, integerPromotion, usualArithmeticType, type TypedInteger } from "../c-types.ts";
import { callLayout } from "../call-layout.ts";
import { analyzeRegisterFlow, type FlowNode } from "../definite-assignment.ts";
import type { HintTable } from "./hints.ts";
import { failV2, type NodeId, type SourceSpan } from "./diagnostics.ts";
import {
  INT8_TYPE, INT16_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE, VOID_TYPE, formatType, makePtrType, isFarPtrType, typesEqual, typeWidthBytes,
  type AstExpr, type AstFunction, type AstLValue, type AstStmt, type BlockId,
  type CmpOp, type HirBinOp, type HirBlock, type HirBranchCond, type HirFunction,
  type HirIfMeta, type HirInst, type HirLoopMeta, type HirTerm, type HirVar,
  type HirVarId, type Origin, type V2CompileOptions, type V2ExternFuncDecl,
  type V2GlobalDecl, type V2ArrayDecl, type V2StructDecl, type V2Type, type VReg,
} from "./ir.ts";

// Unmarked legacy CASM bodies are existing byte-preservation contracts.
// The bridge can retain their established layout without adding a hint key.
export interface WholeBodyOptions extends V2CompileOptions {
  readonly preserveLegacyBodyEncoding?: boolean;
}
const legacyBodies = new WeakSet<HirFunction>();
const ifFallthroughs = new WeakMap<HirFunction, ReadonlyMap<NodeId, "true" | "false">>();
export const preferredIfFallthrough = (hir: HirFunction, control: NodeId): "true" | "false" =>
  ifFallthroughs.get(hir)?.get(control) ?? "true";
export const preservesLegacyBodyEncoding = (hir: HirFunction): boolean => legacyBodies.has(hir);

type SourceNode = { readonly id: NodeId; readonly span: SourceSpan };
type Value = { reg: VReg; type: V2Type; elemStride?: number; nullConstant?: boolean };
type PtrType = Extract<V2Type, { kind: "ptr" }>;
type Place =
  | { kind: "local"; variable: HirVar; type: V2Type }
  | { kind: "global"; global: V2GlobalDecl; type: V2Type }
  | { kind: "memory"; addr: Value; type: V2Type; constPointee: boolean; arrayStride?: number };
type DraftBlock = {
  id: BlockId; label: string; insts: HirInst[]; term?: HirTerm;
  // Declarations clear definite assignment every time execution enters their
  // scope, even if the same variable was initialized on a previous iteration.
  clears: { index: number; variable: HirVar }[];
};
const comparisons = new Set<string>(["==", "!=", "<", "<=", ">", ">="]);
function isComparison(op: string): op is CmpOp { return comparisons.has(op); }
const inverseComparison: Record<CmpOp, CmpOp> = { "==": "!=", "!=": "==", "<": ">=", "<=": ">", ">": "<=", ">=": "<" };
function origin(node: SourceNode): Origin { return { nodeId: node.id, span: node.span }; }
function samePointerRepresentation(a: PtrType, b: PtrType): boolean {
  // Borland's near data model shares the stack and data offset space.
  return a.provenance === b.provenance || (!isFarPtrType(a) && !isFarPtrType(b));
}
function compatiblePointer(a: PtrType, b: PtrType, relational = false): boolean {
  if (!samePointerRepresentation(a, b)) return false;
  if (a.signature || b.signature) {
    if (relational || !a.signature || !b.signature) return false;
    return typesEqual(a, b);
  }
  if (relational && (a.pointee.kind === "void" || b.pointee.kind === "void")) return false;
  return typesEqual(a.pointee, b.pointee) || (!relational && (a.pointee.kind === "void" || b.pointee.kind === "void"));
}
function error(node: SourceNode, code: string, message: string): never {
  return failV2({ pass: "hir", code, message, nodeId: node.id, span: node.span });
}

type IntrinsicName = Extract<HirInst, { kind: "intrinsic" }>["name"];
type IntrinsicSignature = {
  name: IntrinsicName;
  params: readonly V2Type[];
  returnType: V2Type;
  flexiblePointers?: boolean;
};
const memoryIntrinsics = new Map<string, IntrinsicSignature>();
function memoryIntrinsic(name: IntrinsicName, params: readonly V2Type[], returnType: V2Type, flexiblePointers = false): void {
  memoryIntrinsics.set(name, { name, params, returnType, flexiblePointers });
}
memoryIntrinsic("casm_in8", [UINT16_TYPE], UINT8_TYPE);
memoryIntrinsic("casm_out8", [UINT16_TYPE, UINT8_TYPE], VOID_TYPE);
memoryIntrinsic("casm_cli", [], VOID_TYPE);
memoryIntrinsic("casm_sti", [], VOID_TYPE);
memoryIntrinsic("casm_atomic_xchg8", [makePtrType(UINT8_TYPE), UINT8_TYPE], UINT8_TYPE);
memoryIntrinsic("casm_memcpy_bytes", [makePtrType(UINT8_TYPE), makePtrType(UINT8_TYPE, true), UINT16_TYPE], VOID_TYPE, true);
memoryIntrinsic("casm_memcpy_words", [makePtrType(UINT16_TYPE), makePtrType(UINT16_TYPE, true), UINT16_TYPE], VOID_TYPE, true);
memoryIntrinsic("casm_memset_bytes", [makePtrType(UINT8_TYPE), UINT8_TYPE, UINT16_TYPE], VOID_TYPE, true);
memoryIntrinsic("casm_memset_words", [makePtrType(UINT16_TYPE), UINT16_TYPE, UINT16_TYPE], VOID_TYPE, true);
memoryIntrinsic("casm_strlen_far", [makePtrType(UINT8_TYPE, true, "far")], UINT16_TYPE);

for (const name of ["cli", "sti", "in8", "out8"]) {
  memoryIntrinsics.set(`dos_${name}`, memoryIntrinsics.get(`casm_${name}`)!);
}
memoryIntrinsic("dos_far_read32", [UINT16_TYPE, UINT16_TYPE], UINT32_TYPE);
memoryIntrinsic("dos_cs_load8", [UINT16_TYPE], UINT8_TYPE);
memoryIntrinsic("dos_cs_load16", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_es_load8", [UINT16_TYPE], UINT8_TYPE);
memoryIntrinsic("dos_es_load16", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_es_store8", [UINT16_TYPE, UINT8_TYPE], VOID_TYPE);
memoryIntrinsic("dos_es_store16", [UINT16_TYPE, UINT16_TYPE], VOID_TYPE);
memoryIntrinsic("dos_ss_load8", [UINT16_TYPE], UINT8_TYPE);
memoryIntrinsic("dos_ss_load16", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_ss_store8", [UINT16_TYPE, UINT8_TYPE], VOID_TYPE);
memoryIntrinsic("dos_ss_store16", [UINT16_TYPE, UINT16_TYPE], VOID_TYPE);
memoryIntrinsic("dos_set_es", [UINT16_TYPE], VOID_TYPE);
memoryIntrinsic("dos_set_ds", [UINT16_TYPE], VOID_TYPE);
memoryIntrinsic("dos_push_ds", [], VOID_TYPE);
memoryIntrinsic("dos_pop_ds", [], VOID_TYPE);
memoryIntrinsic("dos_stack_push16", [UINT16_TYPE], VOID_TYPE);
memoryIntrinsic("dos_stack_pop16", [], UINT16_TYPE);
memoryIntrinsic("dos_ds_from_es", [], VOID_TYPE);
memoryIntrinsic("dos_lds_ptr", [makePtrType(VOID_TYPE, false, "far")], UINT16_TYPE);
memoryIntrinsic("dos_lds_es", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_lds_ds", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_ds_load16", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_get_ds", [], UINT16_TYPE);
memoryIntrinsic("dos_get_ss", [], UINT16_TYPE);
memoryIntrinsic("dos_get_es", [], UINT16_TYPE);
memoryIntrinsic("dos_get_cs", [], UINT16_TYPE);
memoryIntrinsic("dos_make_far_ptr", [UINT16_TYPE, UINT16_TYPE], makePtrType(VOID_TYPE, false, "far"));
memoryIntrinsic("dos_get_version", [], UINT16_TYPE);
memoryIntrinsic("dos_relocated_address", [UINT16_TYPE, UINT16_TYPE], UINT32_TYPE);
// Individual machine operations: explicit word offsets and typed scalar
// arguments make every register input and result part of the C expression.
memoryIntrinsic("dos_set_direction_flag", [], VOID_TYPE);
memoryIntrinsic("dos_clear_direction_flag", [], VOID_TYPE);
memoryIntrinsic("casm_repne_scasb", [UINT16_TYPE, UINT16_TYPE, UINT8_TYPE], UINT32_TYPE);
memoryIntrinsic("casm_lodsb", [UINT16_TYPE], UINT32_TYPE);
memoryIntrinsic("casm_lodsb8", [UINT16_TYPE], UINT32_TYPE);
memoryIntrinsic("casm_stosb", [UINT16_TYPE, UINT8_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_stosw", [UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_outsb", [UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_rep_outsb", [UINT16_TYPE, UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_insb", [UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
// Round an unsigned byte right shift with the last bit shifted out.
// Count must be in 1..8 (the range defining the carry bit on x86).
memoryIntrinsic("casm_shr_round8", [UINT8_TYPE, UINT16_TYPE], UINT8_TYPE);
memoryIntrinsic("casm_adc16", [UINT16_TYPE, UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_sbb16", [UINT16_TYPE, UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_rcl16", [UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_rcr16", [UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_xchg16", [makePtrType(UINT16_TYPE), UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_xchg_al_ah", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_int86_ax", [UINT8_TYPE, UINT16_TYPE, UINT16_TYPE, UINT16_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_int_ax", [UINT8_TYPE, UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_alloc_paragraphs", [UINT16_TYPE], UINT16_TYPE);
memoryIntrinsic("dos_free_block", [makePtrType(VOID_TYPE, false, "far")], INT16_TYPE);
memoryIntrinsic("dos_resize_block", [makePtrType(VOID_TYPE, false, "far"), UINT16_TYPE], INT16_TYPE);
memoryIntrinsic("dos_query_max_conventional_bytes", [], UINT32_TYPE);
memoryIntrinsic("casm_make16", [UINT8_TYPE, UINT8_TYPE], UINT16_TYPE);
memoryIntrinsic("casm_make32", [UINT16_TYPE, UINT16_TYPE], UINT32_TYPE);
const sprint9IntrinsicNames: ReadonlySet<string> = new Set([
  "dos_set_direction_flag", "dos_clear_direction_flag", "casm_repne_scasb",
  "casm_lodsb", "casm_lodsb8", "casm_stosb", "casm_stosw",
  "casm_outsb", "casm_rep_outsb", "casm_insb",
  "casm_shr_round8", "casm_adc16", "casm_sbb16",
  "casm_rcl16", "casm_rcr16", "casm_xchg16", "casm_xchg_al_ah", "dos_int86_ax", "dos_int_ax",
  "dos_alloc_paragraphs", "dos_free_block", "dos_resize_block", "dos_query_max_conventional_bytes",
  "casm_make16", "casm_make32",
  "dos_ss_load8", "dos_ss_load16", "dos_ss_store8", "dos_ss_store16",
  "dos_push_ds", "dos_pop_ds", "dos_stack_push16", "dos_stack_pop16", "dos_ds_from_es", "dos_lds_ptr", "dos_lds_es", "dos_lds_ds",
]);
function rejectIntrinsicShadow(node: SourceNode, name: string): void {
  if (sprint9IntrinsicNames.has(name))
    error(node, "HIR_DUPLICATE_DECL", "declaration shadows typed intrinsic '" + name + "'");
}

class Builder {
  private readonly vars: HirVar[] = [];
  private readonly vregTypes = new Map<VReg, V2Type>();
  private readonly blocks: DraftBlock[] = [];
  private readonly scopes: Map<string, HirVarId>[] = [new Map()];
  private readonly globals = new Map<string, V2GlobalDecl>();
  private readonly arrays = new Map<string, V2ArrayDecl>();
  private readonly structs = new Map<string, V2StructDecl>();
  private readonly enums = new Map<string, number>();
  private readonly labels = new Map<string, DraftBlock>();
  private readonly switchLabelAnchors: { id: BlockId; after: BlockId }[] = [];
  private readonly externs = new Map<string, V2ExternFuncDecl>();
  private readonly loops: HirLoopMeta[] = [];
  private readonly ifs: HirIfMeta[] = [];
  private readonly ifFallthrough = new Map<NodeId, "true" | "false">();
  private readonly loopTargets: { breakTo: DraftBlock; continueTo?: DraftBlock }[] = [];
  private readonly layout: ReturnType<typeof callLayout>;
  private readonly func: AstFunction;
  private activeBlock!: DraftBlock;
  // IDs are reserved for forward references; activation records lexical
  // region order independently of the ID used by control-flow edges.
  private readonly sourceOrder = new Set<BlockId>();
  private get current(): DraftBlock { return this.activeBlock; }
  private set current(block: DraftBlock) {
    this.activeBlock = block;
    this.sourceOrder.add(block.id);
  }

  private readonly options?: WholeBodyOptions;
  private readonly hints?: HintTable;
  constructor(func: AstFunction, options?: WholeBodyOptions, hints?: HintTable) {
    this.func = func;
    this.options = options;
    this.hints = hints;
    rejectIntrinsicShadow(func, func.name);
    this.layout = this.makeLayout(func, func.name, func.params, options?.regArgs ?? [], options?.convention ?? "near-caller");
    for (const g of options?.globals ?? []) {
      rejectIntrinsicShadow(func, g.name);
      if (this.globals.has(g.name)) error(func, "HIR_DUPLICATE_DECL", `duplicate global '${g.name}'`);
      this.globals.set(g.name, g);
    }
    for (const struct of options?.structs ?? []) {
      if (this.structs.has(struct.name)) error(func, "HIR_DUPLICATE_DECL", `duplicate struct '${struct.name}'`);
      this.structs.set(struct.name, struct);
    }
    for (const array of options?.arrays ?? []) {
      rejectIntrinsicShadow(func, array.name);
      if (this.arrays.has(array.name) || this.globals.has(array.name)) error(func, "HIR_DUPLICATE_DECL", `duplicate array '${array.name}'`);
      this.arrays.set(array.name, array);
    }
    for (const [name, value] of options?.enums ?? []) {
      rejectIntrinsicShadow(func, name);
      if (this.globals.has(name) || this.arrays.has(name)) error(func, "HIR_DUPLICATE_DECL", `duplicate enum constant '${name}'`);
      this.enums.set(name, value);
    }
    for (const e of options?.externs ?? []) {
      rejectIntrinsicShadow(func, e.name);
      if (this.externs.has(e.name) || this.globals.has(e.name) || this.arrays.has(e.name) || this.enums.has(e.name)) error(func, "HIR_DUPLICATE_DECL", `duplicate external '${e.name}'`);
      this.externs.set(e.name, e);
    }
    if (this.globals.has(func.name) || this.arrays.has(func.name) || this.enums.has(func.name)) error(func, "HIR_DUPLICATE_DECL", `duplicate function '${func.name}'`);
    this.current = this.block("entry");
    func.params.forEach((p, i) => this.declareVariable(p, p.name, p.type, i));
    this.collectLabels(func.body);
  }

  private collectLabels(body: readonly AstStmt[], insideSwitch = false): void {
    for (const stmt of body) {
      switch (stmt.kind) {
        case "label":
          if (this.labels.has(stmt.name)) error(stmt, "HIR_DUPLICATE_LABEL", `duplicate label '${stmt.name}'`);
          this.labels.set(stmt.name, this.block(`${insideSwitch ? "case_label" : "label"}_${stmt.name}`));
          break;
        case "block": case "while": case "do-while": case "for": this.collectLabels(stmt.body, insideSwitch); break;
        case "if": this.collectLabels(stmt.thenBody, insideSwitch); this.collectLabels(stmt.elseBody ?? [], insideSwitch); break;
        case "switch": for (const c of stmt.cases) this.collectLabels(c.body, true); break;
      }
    }
  }

  private makeLayout(node: SourceNode, name: string, params: readonly { type: V2Type }[], args: readonly string[], convention: V2ExternFuncDecl["convention"]) {
    const widths = params.map(p => typeWidthBytes(p.type) === 4 ? 4 as const : 2 as const);
    try { return callLayout(name, params.length, args, convention, widths.includes(4) ? widths : undefined); }
    catch (e) { return error(node, "HIR_TYPE_ERROR", String(e)); }
  }
  private block(label: string): DraftBlock {
    const id = this.blocks.length;
    const block: DraftBlock = { id, label: id === 0 ? label : `${label}_${id}`, insts: [], clears: [] };
    this.blocks.push(block); return block;
  }
  private emit(inst: HirInst): void { this.current.insts.push(inst); }
  private reg(type: V2Type): Value {
    const reg = this.vregTypes.size + 1;
    this.vregTypes.set(reg, type); return { reg, type };
  }
  private jump(target: DraftBlock, node: SourceNode): void {
    if (!this.current.term) this.current.term = { kind: "jump", target: target.id, origin: origin(node) };
  }
  private branch(cond: HirBranchCond, yes: DraftBlock, no: DraftBlock, node: SourceNode, controlNodeId?: NodeId): void {
    this.current.term = { kind: "branch", cond, trueTarget: yes.id, falseTarget: no.id, controlNodeId, origin: origin(node) };
  }
  private scoped(action: () => void): void {
    this.scopes.push(new Map());
    try { action(); } finally { this.scopes.pop(); }
  }
  private declareVariable(node: SourceNode, name: string, type: V2Type, paramIndex?: number, arrayBytes?: number): HirVar {
    rejectIntrinsicShadow(node, name);
    const scope = this.scopes[this.scopes.length - 1];
    if (scope.has(name)) error(node, "HIR_DUPLICATE_DECL", `duplicate declaration '${name}'`);
    if (type.kind === "void") error(node, "HIR_TYPE_ERROR", `variable '${name}' cannot have void type`);
    const variable: HirVar = {
      id: this.vars.length + 1, name, type, isParam: paramIndex !== undefined, paramIndex,
      declNodeId: node.id, span: node.span, ...(arrayBytes === undefined ? {} : { arrayBytes }),
    };
    this.vars.push(variable); scope.set(name, variable.id);
    return variable;
  }
  private lookup(name: string): HirVar | undefined {
    for (let i = this.scopes.length - 1; i >= 0; i--) {
      const id = this.scopes[i].get(name);
      if (id !== undefined) return this.vars[id - 1];
    }
    return undefined;
  }
  private temporary(node: SourceNode, type: V2Type = INT16_TYPE): HirVar {
    const variable: HirVar = { id: this.vars.length + 1, name: `$logic${this.vars.length + 1}`, type, isParam: false, declNodeId: 0, span: node.span };
    this.vars.push(variable); return variable;
  }
  private constant(value: number, type: V2Type, node: SourceNode): Value {
    const result = this.reg(type);
    this.emit({ kind: "const", dst: result.reg, type, value: type.kind === "int" ? Number(convertInteger(value, type.intType)) : value, origin: origin(node) });
    return result;
  }
  private convert(value: Value, target: V2Type, node: SourceNode, explicit = false): Value {
    if (typesEqual(value.type, target)) return value;
    // Materialize a null with the destination pointer representation,
    // particularly 0000:0000 for a far pointer (not DS:0000).
    if (target.kind === "ptr" && value.nullConstant)
      return this.constant(0, target, node);
    const from = value.type;
    if (from.kind === "ptr" && target.kind === "ptr" && (from.signature || target.signature) && !typesEqual(from,target))
      return error(node,"HIR_TYPE_ERROR","incompatible function pointer types");
    const valid = (from.kind === "int" && target.kind === "int") ||
      (from.kind === "ptr" && target.kind === "ptr" &&
        (samePointerRepresentation(from, target) || target.provenance === "far") &&
        (explicit || ((typesEqual(from.pointee, target.pointee) || from.pointee.kind === "void" || target.pointee.kind === "void") &&
          (!from.constPointee || target.constPointee)))) ||
      (explicit && ((from.kind === "ptr" && target.kind === "int") || (from.kind === "int" && target.kind === "ptr")));
    if (!valid) error(node, "HIR_TYPE_ERROR", `cannot convert ${formatType(from)} to ${formatType(target)}`);
    const result = this.reg(target);
    this.emit({ kind: "cast", dst: result.reg, src: value.reg, fromType: from, toType: target, origin: origin(node) });
    return result;
  }
  private promote(value: Value, node: SourceNode): Value {
    if (value.type.kind !== "int") return error(node, "HIR_TYPE_ERROR", "integer operand required");
    const promoted = integerPromotion(value.type.intType);
    return this.convert(value, { kind: "int", intType: promoted }, node);
  }
  private elementSize(type: V2Type, node: SourceNode): number {
    const size = type.kind === "struct" ? this.structs.get(type.name)?.size : typeWidthBytes(type);
    if (!size || !Number.isSafeInteger(size) || size < 0) return error(node, "HIR_TYPE_ERROR", `unknown or unsized type ${formatType(type)}`);
    return size;
  }
  private pointerAdd(base: Value, index: Value, sub: boolean, node: SourceNode): Value {
    if (base.type.kind !== "ptr") return error(node, "HIR_DEREF_NON_PTR", "pointer operand required");
    const elemSize = base.elemStride ?? this.elementSize(base.type.pointee, node);
    index = this.promote(index, node);
    const result = this.reg(base.type);
    this.emit({ kind: "ptr-add", dst: result.reg, base: base.reg, index: index.reg, elemSize, sub, type: result.type, origin: origin(node) });
    return { ...result, elemStride: base.elemStride };
  }
  private place(expr: AstLValue): Place {
    if (expr.kind === "var") {
      const variable = this.lookup(expr.name);
      if (variable) return { kind: "local", variable, type: variable.type };
      const global = this.globals.get(expr.name);
      if (global) return { kind: "global", global, type: global.type };
      if (this.enums.has(expr.name) || this.arrays.has(expr.name)) return error(expr, "HIR_TYPE_ERROR", `'${expr.name}' is not a modifiable lvalue`);
      return error(expr, "HIR_UNDECLARED", `undeclared identifier '${expr.name}'`);
    }
    let addr: Value;
    let arrayStride: number | undefined;
    if (expr.kind === "deref") addr = this.value(expr.pointer);
    else if (expr.kind === "post-deref") {
      const pointer = this.place({ kind: "var", name: expr.pointerName, id: expr.id, span: expr.span });
      this.writable(pointer, expr);
      addr = this.read(pointer, expr);
      const next = this.pointerAdd(addr, this.constant(1, INT16_TYPE, expr), expr.op === "dec", expr);
      this.write(pointer, next, expr);
    } else if (expr.kind === "member") {
      let base: Value;
      if (expr.viaPointer) base = this.value(expr.base);
      else {
        const object = this.place(this.asLValue(expr.base));
        if (object.type.kind !== "struct") return error(expr, "HIR_TYPE_ERROR", "member access requires a struct");
        base = this.address(object, expr.base);
      }
      if (base.type.kind !== "ptr" || base.type.pointee.kind !== "struct")
        return error(expr, "HIR_TYPE_ERROR", "member access requires a struct");
      const struct = this.structs.get(base.type.pointee.name);
      const field = struct?.fields.find(f => f.name === expr.field);
      if (!field) return error(expr, "HIR_TYPE_ERROR", `unknown field '${expr.field}' of ${formatType(base.type.pointee)}`);
      // A packed wide field is two adjacent 16-bit words in one segment,
      // not a wrapping pair or a numeric near pointer. The dynamic base
      // must designate a valid object, as for every typed C dereference.
      if (isFarPtrType(base.type) && typeWidthBytes(field.type) === 4 &&
          (!Number.isSafeInteger(field.offset) || field.offset < 0 ||
           field.offset + 4 > 65536 || field.offset + 4 > struct!.size))
        return error(expr, "HIR_TYPE_ERROR", "wide far field extends outside its segment/object");
      if (field.arrayCount !== undefined || field.elemStride !== undefined)
        arrayStride = field.elemStride ?? this.elementSize(field.type, expr);
      const offset = this.constant(field.offset, UINT16_TYPE, expr);
      addr = this.reg(makePtrType(field.type, base.type.constPointee, base.type.provenance));
      this.emit({ kind: "ptr-add", dst: addr.reg, base: base.reg, index: offset.reg, elemSize: 1, sub: false, type: addr.type, origin: origin(expr) });
    } else {
      const base = this.value(expr.base), index = this.value(expr.index);
      if (base.type.kind === "ptr") addr = this.pointerAdd(base, index, false, expr);
      else if (index.type.kind === "ptr") addr = this.pointerAdd(index, base, false, expr);
      else return error(expr, "HIR_DEREF_NON_PTR", "indexing requires a pointer");
    }
    if (addr.type.kind !== "ptr") return error(expr, "HIR_DEREF_NON_PTR", "dereference requires a pointer");
    if (addr.type.pointee.kind === "void") return error(expr, "HIR_TYPE_ERROR", "cannot dereference void pointer");
    return { kind: "memory", addr, type: addr.type.pointee, constPointee: addr.type.constPointee, arrayStride };
  }
  private asLValue(expr: AstExpr): AstLValue {
    switch (expr.kind) {
      case "var": case "deref": case "index": case "member": case "post-deref": return expr;
      default: return error(expr, "HIR_TYPE_ERROR", "addressable struct lvalue required");
    }
  }
  private address(place: Place, node: SourceNode): Value {
    switch (place.kind) {
      case "global": return this.constant(place.global.address, makePtrType(place.type), node);
      case "memory": return place.addr;
      case "local": {
        if (place.variable.arrayBytes !== undefined) return this.read(place, node);
        const ptrType = makePtrType(place.type, false, "ss");
        const result = this.reg(ptrType);
        this.emit({ kind: "var-read", varId: place.variable.id, dst: result.reg, type: ptrType, origin: origin(node) });
        return result;
      }
    }
  }
  private read(place: Place, node: SourceNode): Value {
    if (place.kind === "memory" && place.arrayStride !== undefined)
      return { ...place.addr, elemStride: place.arrayStride };
    if (place.type.kind === "void") return error(node, "HIR_VOID_VALUE", "void expression used as a value");
    if (place.type.kind === "struct") return error(node, "HIR_UNSUPPORTED", "struct values require member access");
    const result = this.reg(place.type);
    const common = { dst: result.reg, type: place.type, origin: origin(node) };
    switch (place.kind) {
      case "local": this.emit({ kind: "var-read", varId: place.variable.id, ...common }); break;
      case "global": this.emit({ kind: "global-read", globalName: place.global.name, address: place.global.address, volatile: place.global.volatile ?? false, ...common }); break;
      case "memory": this.emit({ kind: "load", addr: place.addr.reg, volatile: false, isFar: isFarPtrType(place.addr.type), ...common }); break;
    }
    return result;
  }
  private writable(place: Place, node: SourceNode): void {
    if ((place.kind === "local" && place.variable.arrayBytes !== undefined) ||
        (place.kind === "memory" && place.arrayStride !== undefined)) error(node, "HIR_TYPE_ERROR", "cannot assign to an array");
    if (place.kind === "memory" && place.constPointee) error(node, "HIR_CONST_WRITE", "cannot write through a pointer to const");
    if (place.type.kind === "struct") error(node, "HIR_UNSUPPORTED", "whole struct assignment is not supported");
  }
  private write(place: Place, value: Value, node: SourceNode, hintNodeId?: NodeId): Value {
    this.writable(place, node);
    value = this.convert(value, place.type, node);
    const common = { src: value.reg, type: place.type, origin: origin(node) };
    switch (place.kind) {
      case "local": this.emit({ kind: "var-write", varId: place.variable.id, hintNodeId, ...common }); break;
      case "global": this.emit({ kind: "global-write", globalName: place.global.name, address: place.global.address, volatile: place.global.volatile ?? false, ...common }); break;
      case "memory": this.emit({ kind: "store", addr: place.addr.reg, volatile: false, isFar: isFarPtrType(place.addr.type), ...common }); break;
    }
    // Assignment results are values, not integer/null pointer constants.
    return { reg: value.reg, type: value.type, elemStride: value.elemStride };
  }
  private local(variable: HirVar): Place { return { kind: "local", variable, type: variable.type }; }

  private operands(op: HirBinOp, left: Value, right: Value, node: SourceNode): { left: Value; right: Value; operandType: V2Type } {
    if (op === "==" || op === "!=") {
      if (left.type.kind === "ptr" && right.nullConstant) right = this.convert(right, left.type, node);
      else if (right.type.kind === "ptr" && left.nullConstant) left = this.convert(left, right.type, node);
    }
    if (left.type.kind === "ptr" && right.type.kind === "ptr" && isComparison(op) &&
        compatiblePointer(left.type, right.type, op !== "==" && op !== "!=")) {
      return { left, right, operandType: left.type };
    }
    if (left.type.kind !== "int" || right.type.kind !== "int") return error(node, "HIR_TYPE_ERROR", `invalid operands to '${op}'`);
    const synth = { id: 0, span: node.span };
    if (op === "<<" || op === ">>") {
      left = this.promote(left, synth); right = this.promote(right, synth);
      if (typeWidthBytes(left.type) <= 2 && typeWidthBytes(right.type) === 4) {
        right = this.convert(right, UINT16_TYPE, synth, true);
      }
      return { left, right, operandType: left.type };
    }
    // C89 promotes unsigned char to signed int, but for two uint8_t
    // operands the ordering is identical to unsigned byte comparison.
    // Opted-out legacy bodies retain their historical instruction shape.
    if (!this.options?.preserveLegacyBodyEncoding && isComparison(op) &&
        op !== "==" && op !== "!=" &&
        ((typesEqual(left.type, UINT8_TYPE) && typesEqual(right.type, UINT8_TYPE)) ||
         (typesEqual(left.type, INT8_TYPE) && typesEqual(right.type, INT8_TYPE))))
      return { left, right, operandType: left.type };
    const common = usualArithmeticType(left.type.intType, right.type.intType);
    const operandType: V2Type = { kind: "int", intType: common };
    return { left: this.convert(left, operandType, synth), right: this.convert(right, operandType, synth), operandType };
  }
  private binary(op: HirBinOp, left: Value, right: Value, node: SourceNode): Value {
    if ((op === "+" || op === "-") && left.type.kind === "ptr" && right.type.kind === "int") return this.pointerAdd(left, right, op === "-", node);
    if (op === "+" && left.type.kind === "int" && right.type.kind === "ptr") return this.pointerAdd(right, left, false, node);
    const operands = this.operands(op, left, right, node);
    const type = isComparison(op) ? INT16_TYPE : operands.operandType;
    const result = this.reg(type);
    this.emit({ kind: "binary", op, dst: result.reg, left: operands.left.reg, right: operands.right.reg, operandType: operands.operandType, type, origin: origin(node) });
    return result;
  }
  private intrinsic(expr: Extract<AstExpr, { kind: "call" }>, signature: IntrinsicSignature): Value | undefined {
    if (expr.args.length !== signature.params.length)
      return error(expr, "HIR_TYPE_ERROR", `wrong number of arguments to '${expr.callee}'`);
    if (signature.name === "dos_int86_ax" || signature.name === "dos_int_ax") {
      const vector = expr.args[0];
      if (vector.kind !== "int-lit" || ![0x10, 0x16, 0x1a, 0x21, 0x33].includes(vector.value))
        return error(vector, "HIR_TYPE_ERROR", `${signature.name} requires a literal interrupt vector 0x10, 0x16, 0x1a, 0x21, or 0x33`);
    }
    const args = expr.args.map((arg, i) => {
      const actual = this.value(arg);
      if (signature.name === "casm_xchg16" && i === 0 &&
          (actual.type.kind !== "ptr" || actual.type.provenance !== "ds" ||
           actual.type.constPointee || !typesEqual(actual.type.pointee, UINT16_TYPE)))
        return error(arg, "HIR_TYPE_ERROR", "casm_xchg16 requires a writable DS near uint16_t pointer");
      // Existing REP MOVS is DS:SI -> ES:DI, with either DS or a typed
      // far destination. Its ABI has no scoped far source representation.
      // Do not confuse a four-word source pair with a destination pair.
      if (actual.type.kind === "ptr" &&
          (signature.name.startsWith("casm_memcpy") || signature.name.startsWith("casm_memset")) &&
          (actual.type.provenance === "ss" || i === 1 && signature.name.startsWith("casm_memcpy") && isFarPtrType(actual.type)))
        return error(arg, "HIR_TYPE_ERROR", "REP copy/fill requires a DS near source and DS near or far destination");
      let expected = signature.params[i];
      if (signature.flexiblePointers && expected.kind === "ptr" && actual.type.kind === "ptr")
        expected = makePtrType(expected.pointee, expected.constPointee, actual.type.provenance);
      return this.convert(actual, expected, arg);
    });
    const result = signature.returnType.kind === "void" ? undefined : this.reg(signature.returnType);
    this.emit({ kind: "intrinsic", name: signature.name, dst: result?.reg, args: args.map(a => a.reg), returnType: signature.returnType, origin: origin(expr) });
    return result;
  }
  private call(expr: Extract<AstExpr, { kind: "call" }>): Value | undefined {
    const targetExpr = expr.target ?? (this.lookup(expr.callee) || this.globals.has(expr.callee) ?
      {kind:"var" as const,name:expr.callee,id:expr.id,span:expr.span} : undefined);
    if (targetExpr) {
      const place = this.place(this.asLValue(targetExpr));
      const t = place.type;
      if (t.kind !== "ptr" || !t.signature) return error(expr,"HIR_TYPE_ERROR",`'${expr.callee}' is not callable`);
      if (expr.args.length !== t.signature.params.length) return error(expr,"HIR_TYPE_ERROR","wrong number of function pointer arguments");
      let target: Value, slot = true;
      let segment: "ds" | "ss" | undefined;
      if (place.kind === "local" && t.provenance !== "far") { target = this.read(place,expr); slot = false; }
      else {
        // Check definite assignment before taking the address of a far local.
        if (place.kind === "local") this.read(place,expr);
        target = this.address(place,expr);
        if (target.type.kind !== "ptr" || target.type.provenance === "far") return error(expr,"HIR_UNSUPPORTED","function pointer slot must be near data");
        segment = target.type.provenance;
      }
      const args = expr.args.map((arg,i)=>this.convert(this.value(arg),t.signature!.params[i],arg));
      const conv = t.provenance === "far"
        ? (t.signature.calleeCleanup ? "far-callee" : "far-caller")
        : (t.signature.calleeCleanup ? "near-callee" : "near-caller");
      const layout = this.makeLayout(expr,expr.callee,t.signature.params.map(type=>({type})),[],conv);
      const result = t.signature.returnType.kind === "void" ? undefined : this.reg(t.signature.returnType);
      this.emit({kind:"call",dst:result?.reg,callee:expr.callee,asmTarget:expr.callee,indirect:{value:target.reg,slot,segment},args:args.map(a=>a.reg),argTypes:args.map(a=>a.type),returnType:t.signature.returnType,callLayout:layout,origin:origin(expr)});
      return result;
    }
    if (this.lookup(expr.callee) || this.globals.has(expr.callee) || this.arrays.has(expr.callee) || this.enums.has(expr.callee)) return error(expr, "HIR_TYPE_ERROR", `'${expr.callee}' is not callable`);
    const intrinsic = memoryIntrinsics.get(expr.callee);
    if (intrinsic) return this.intrinsic(expr, intrinsic);
    const self = expr.callee === this.func.name;
    const decl = self ? this.func : this.externs.get(expr.callee);
    if (!decl) return error(expr, "HIR_UNDECLARED", `undeclared function '${expr.callee}'`);
    const external = self ? undefined : this.externs.get(expr.callee)!;
    if (!external?.unprototyped && decl.params.length !== expr.args.length)
      return error(expr, "HIR_TYPE_ERROR", `wrong number of arguments to '${expr.callee}'`);
    const args = expr.args.map((arg, i) => {
      const value = this.value(arg);
      if (!external?.unprototyped) return this.convert(value, decl.params[i].type, arg);
      return value.type.kind === "int" ? this.promote(value, arg) : value;
    });
    const layout = external ? this.makeLayout(expr, external.name, external.unprototyped ? args : external.params,
      external.regArgs ?? [], external.convention) : this.layout;
    const result = decl.returnType.kind === "void" ? undefined : this.reg(decl.returnType);
    this.emit({ kind: "call", dst: result?.reg, callee: expr.callee, asmTarget: external?.asmTarget ?? expr.callee, ...(external?.farTarget ? { farTarget: external.farTarget } : {}), ...((external?.sameSegmentFar || (self && this.layout.returnKind === "far")) ? { sameSegmentFar: true } : {}), args: args.map(a => a.reg), argTypes: args.map(a => a.type), argNodeIds: expr.args.map(a => a.id), returnType: decl.returnType, callLayout: layout, origin: origin(expr) });
    return result;
  }
  private value(expr: AstExpr): Value {
    const value = this.expression(expr);
    if (!value) return error(expr, "HIR_VOID_VALUE", "void expression used as a value");
    return value;
  }
  private expression(expr: AstExpr): Value | undefined {
    switch (expr.kind) {
      case "int-lit": return { ...this.constant(expr.value, { kind: "int", intType: expr.intType }, expr),
        ...(expr.value === 0 ? { nullConstant: true } : {}) };
      case "var": {
        if (!this.lookup(expr.name)) {
          const array = this.arrays.get(expr.name);
          if (array) return { ...this.constant(array.address, makePtrType(array.elemType), expr), elemStride: array.elemStride };
          const value = this.enums.get(expr.name);
          if (value !== undefined) return this.constant(value, INT16_TYPE, expr);
        }
        return this.read(this.place(expr), expr);
      }
      case "deref": case "index": case "member": case "post-deref": return this.read(this.place(expr), expr);
      case "addr-of": return this.address(this.place(expr.target), expr);
      case "ternary": return this.ternary(expr);
      case "call": return this.call(expr);
      case "cast": {
        if (expr.targetType.kind === "void") { this.expression(expr.operand); return undefined; }
        const operand = this.value(expr.operand);
        const result = this.convert(operand, expr.targetType, expr, true);
        const preservesNull = operand.nullConstant && (
          expr.targetType.kind === "int" ||
          (expr.targetType.kind === "ptr" && !expr.targetType.signature)
        );
        return preservesNull ? { ...result, nullConstant: true } : result;
      }
      case "assign-expr": case "compound-expr": case "update-expr": return this.assignment(expr);
      case "unary": {
        if ((expr.op === "-" || expr.op === "~") && expr.operand.kind === "int-lit") {
          const promoted = integerPromotion(expr.operand.intType);
          const val = convertInteger(expr.operand.value, promoted);
          const folded = convertInteger(expr.op === "-" ? -val : ~val, promoted);
          return {
            ...this.constant(Number(folded), { kind: "int", intType: promoted }, expr),
            ...(folded === 0n ? { nullConstant: true } : {}),
          };
        }
        let operand = this.value(expr.operand);
        if (expr.op !== "!") operand = this.promote(operand, expr);
        const type = expr.op === "!" ? INT16_TYPE : operand.type;
        const result = this.reg(type);
        this.emit({ kind: "unary", op: expr.op === "-" ? "neg" : expr.op === "~" ? "bitnot" : "lognot", dst: result.reg, src: operand.reg, type, origin: origin(expr) });
        return result;
      }
      case "binary":
        if (expr.op === "&&" || expr.op === "||") return this.logicalValue(expr);
        return this.binary(expr.op, this.value(expr.left), this.value(expr.right), expr);
    }
  }
  private ternary(expr: Extract<AstExpr, { kind: "ternary" }>): Value {
    const yes = this.block("ternary_then"), no = this.block("ternary_else"), merge = this.block("ternary_merge");
    this.condition(expr.condition, yes, no);
    this.current = yes;
    const left = this.value(expr.thenExpr), leftEnd = this.current;
    this.current = no;
    const right = this.value(expr.elseExpr), rightEnd = this.current;
    let type: V2Type;
    if (left.type.kind === "int" && right.type.kind === "int") {
      type = { kind: "int", intType: usualArithmeticType(left.type.intType, right.type.intType) };
    } else if (left.type.kind === "ptr" && right.nullConstant) {
      type = left.type;
    } else if (right.type.kind === "ptr" && left.nullConstant) {
      type = right.type;
    } else if (left.type.kind === "ptr" && right.type.kind === "ptr" && (left.type.signature || right.type.signature)) {
      if (!left.type.signature || !right.type.signature || !typesEqual(left.type, right.type)) {
        return error(expr, "HIR_TYPE_ERROR", "incompatible conditional expression operands");
      }
      type = left.type;
    } else if (left.type.kind === "ptr" && right.type.kind === "ptr" &&
      (typesEqual(left.type.pointee, right.type.pointee) || left.type.pointee.kind === "void" || right.type.pointee.kind === "void") &&
      (samePointerRepresentation(left.type, right.type) || left.type.provenance === "far" || right.type.provenance === "far")) {
      const pointee = (left.type.pointee.kind === "void" || right.type.pointee.kind === "void") ? VOID_TYPE : left.type.pointee;
      type = makePtrType(pointee, left.type.constPointee || right.type.constPointee,
        left.type.provenance === "far" || right.type.provenance === "far" ? "far" : left.type.provenance);
    } else return error(expr, "HIR_TYPE_ERROR", "incompatible conditional expression operands");
    const temporary = this.local(this.temporary(expr, type));
    const armHint = (arm: AstExpr): NodeId | undefined =>
      !this.options?.preserveLegacyBodyEncoding &&
      this.hints?.peek("select", arm.id, "form") === "sub-zero" ? arm.id : undefined;
    this.current = leftEnd; this.write(temporary, left, expr, armHint(expr.thenExpr)); this.jump(merge, expr);
    this.current = rightEnd; this.write(temporary, right, expr, armHint(expr.elseExpr)); this.jump(merge, expr);
    this.current = merge;
    return this.read(temporary, expr);
  }
  private logicalValue(expr: AstExpr): Value {
    const temporary = this.local(this.temporary(expr));
    const yes = this.block("logic_true"), no = this.block("logic_false"), merge = this.block("logic_merge");
    this.condition(expr, yes, no);
    this.current = yes; this.write(temporary, this.constant(1, INT16_TYPE, expr), expr); this.jump(merge, expr);
    this.current = no; this.write(temporary, this.constant(0, INT16_TYPE, expr), expr); this.jump(merge, expr);
    this.current = merge;
    return this.read(temporary, expr);
  }
  private condition(expr: AstExpr, yes: DraftBlock, no: DraftBlock, controlNodeId?: NodeId, inverted = false): void {
    if (expr.kind === "unary" && expr.op === "!") {
      this.condition(expr.operand, yes, no, controlNodeId, !inverted); return;
    }
    if (expr.kind === "binary" && (expr.op === "&&" || expr.op === "||")) {
      const rhs = this.block("logic_rhs");
      const trueTarget = inverted ? no : yes, falseTarget = inverted ? yes : no;
      if (expr.op === "&&") this.condition(expr.left, rhs, falseTarget, controlNodeId);
      else this.condition(expr.left, trueTarget, rhs, controlNodeId);
      this.current = rhs; this.condition(expr.right, trueTarget, falseTarget, controlNodeId);
      return;
    }
    if (expr.kind === "binary" && isComparison(expr.op)) {
      const { left, right, operandType } = this.operands(expr.op, this.value(expr.left), this.value(expr.right), expr);
      this.branch({ kind: "cmp", op: inverted ? inverseComparison[expr.op] : expr.op, left: left.reg, right: right.reg, operandType, compareNodeId: expr.id }, yes, no, expr, controlNodeId);
      return;
    }
    // Literal truth is known at compile time; keeping only its actual edge
    // also allows definite-assignment to ignore a short-circuited RHS.
    if (expr.kind === "int-lit") {
      const truth = (expr.value !== 0) !== inverted;
      this.jump(truth ? yes : no, expr); return;
    }
    const value = this.value(expr);
    this.branch({ kind: "truth", value: value.reg, operandType: value.type, compareNodeId: expr.id }, inverted ? no : yes, inverted ? yes : no, expr, controlNodeId);
  }

  private assignment(node: Extract<AstExpr | AstStmt, { kind: "assign" | "compound" | "update" | "assign-expr" | "compound-expr" | "update-expr" }>): Value {
    // Resolve the lvalue once, including any side effects in its address.
    const place = this.place(node.target);
    this.writable(place, node);
    if (node.kind === "assign" || node.kind === "assign-expr")
      return this.write(place, this.value(node.value), node, node.id);
    const old = this.read(place, node.target);
    const compound = node.kind === "compound" || node.kind === "compound-expr";
    const right = compound ? this.value(node.value) : this.constant(1, INT16_TYPE, node);
    const op = compound ? node.op.slice(0, -1) as HirBinOp : node.op === "inc" ? "+" : "-";
    const updated = this.write(place, this.binary(op, old, right, node), node, node.id);
    return !compound && !node.prefix ? old : updated;
  }

  private statements(body: readonly AstStmt[]): void {
    for (const stmt of body) {
      // Still bind and type-check unreachable statements, without connecting
      // them to a terminated path.
      if (this.current.term && stmt.kind !== "label") this.current = this.block("unreachable");
      this.statement(stmt);
    }
  }
  private statement(stmt: AstStmt): void {
    switch (stmt.kind) {
      case "block": this.scoped(() => this.statements(stmt.body)); break;
      case "decl": {
        const arrayBytes = stmt.arrayCount === undefined ? undefined : stmt.arrayCount * this.elementSize(stmt.type, stmt);
        if (arrayBytes !== undefined && (!Number.isSafeInteger(arrayBytes) || arrayBytes <= 0))
          return error(stmt, "HIR_TYPE_ERROR", "invalid array size");
        const variable = this.declareVariable(stmt, stmt.name,
          arrayBytes === undefined ? stmt.type : makePtrType(stmt.type, false, "ss"), undefined, arrayBytes);
        this.current.clears.push({ index: this.current.insts.length, variable });
        if (stmt.init) this.write(this.local(variable), this.value(stmt.init), stmt, stmt.id);
        break;
      }
      case "assign": case "compound": case "update": this.assignment(stmt); break;
      case "expr-stmt": this.expression(stmt.expr); break;
      case "label": {
        const target = this.labels.get(stmt.name)!;
        if (target.label.startsWith("case_label_")) this.switchLabelAnchors.push({ id: target.id, after: this.current.id });
        this.jump(target, stmt); this.current = target; break;
      }
      case "goto": {
        const target = this.labels.get(stmt.target);
        if (!target) return error(stmt, "HIR_UNKNOWN_LABEL", `unknown label '${stmt.target}'`);
        this.jump(target, stmt); break;
      }
      case "switch": this.scoped(() => this.lowerSwitch(stmt)); break;
      case "return": {
        if (!stmt.value && this.func.returnType.kind !== "void") return error(stmt, "HIR_MISSING_RETURN", "non-void function must return a value");
        if (stmt.value && this.func.returnType.kind === "void") return error(stmt, "HIR_TYPE_ERROR", "void function cannot return a value");
        const value = stmt.value ? this.convert(this.value(stmt.value), this.func.returnType, stmt).reg : undefined;
        this.current.term = { kind: "return", value, origin: origin(stmt) }; break;
      }
      case "break": case "continue": {
        const loop = this.loopTargets[this.loopTargets.length - 1];
        const target = stmt.kind === "break" ? loop?.breakTo : loop?.continueTo;
        if (!target) return error(stmt, "HIR_LOOP_CTRL", `${stmt.kind} outside loop or switch`);
        this.jump(target, stmt); break;
      }
      case "if": this.lowerIf(stmt); break;
      case "while": case "do-while": case "for": this.scoped(() => this.lowerLoop(stmt)); break;
    }
  }
  // Evaluate case labels without emitting HIR or reading runtime state.
  // Work in target integer types, including unsigned shifts and complement.
  private caseConstant(expr: AstExpr): TypedInteger {
    const bad = (): never => error(expr, "HIR_TYPE_ERROR", "case requires an integer constant expression");
    switch (expr.kind) {
      case "int-lit": return { type: expr.intType, value: BigInt(expr.value) };
      case "var": {
        const value = this.enums.get(expr.name);
        if (this.lookup(expr.name) || value === undefined)
          return error(expr, "HIR_TYPE_ERROR", `'${expr.name}' is not an enum constant`);
        return { type: "int", value: convertInteger(value, "int") };
      }
      case "unary": {
        const operand = this.caseConstant(expr.operand), type = integerPromotion(operand.type);
        const value = convertInteger(operand.value, type);
        if (expr.op === "-") return { type, value: convertInteger(-value, type) };
        if (expr.op === "~") return { type, value: convertInteger(~value, type) };
        return bad();
      }
      case "binary": {
        const left = this.caseConstant(expr.left), right = this.caseConstant(expr.right);
        const shift = expr.op === "<<" || expr.op === ">>";
        const type = shift ? integerPromotion(left.type) : usualArithmeticType(left.type, right.type);
        const a = convertInteger(left.value, type), b = convertInteger(right.value, shift ? integerPromotion(right.type) : type);
        if (shift && (b < 0n || b >= BigInt(integerInfo(type).bits))) return bad();
        let value: bigint;
        switch (expr.op) {
          case "+": value = a + b; break;
          case "-": value = a - b; break;
          case "*": value = a * b; break;
          case "<<": value = a << b; break;
          case ">>": value = a >> b; break;
          case "&": value = a & b; break;
          case "^": value = a ^ b; break;
          case "|": value = a | b; break;
          default: return bad();
        }
        return { type, value: convertInteger(value, type) };
      }
      default: return bad();
    }
  }
  private lowerSwitch(stmt: Extract<AstStmt, { kind: "switch" }>): void {
    const value = this.promote(this.value(stmt.value), stmt.value);
    const valueType = value.type;
    if (valueType.kind !== "int") return error(stmt, "HIR_TYPE_ERROR", "switch requires an integer");
    const dispatch = this.current;
    const exit = this.block("switch_exit");
    const targets = stmt.cases.map(c => c.body.length ? this.block("switch_case") : undefined);
    // Adjacent empty cases are labels for the next actual statement, not
    // executable jump blocks. Share their destination before LIR layout.
    for (let i = targets.length - 1; i >= 0; i--) targets[i] ??= targets[i + 1] ?? exit;
    const cases: { value: number; target: BlockId }[] = [];
    const seen = new Set<number>();
    let defaultTarget = exit.id;
    let hasDefault = false;
    stmt.cases.forEach((c, i) => {
      const caseValue = c.expr ? this.caseConstant(c.expr).value : c.value;
      if (caseValue === undefined) {
        if (hasDefault) error(stmt, "HIR_TYPE_ERROR", "duplicate default label");
        hasDefault = true;
        defaultTarget = targets[i]!.id;
      } else {
        const converted = Number(convertInteger(caseValue, valueType.intType));
        if (seen.has(converted)) error(stmt, "HIR_TYPE_ERROR", `duplicate case value ${caseValue}`);
        seen.add(converted);
        cases.push({ value: converted, target: targets[i]!.id });
      }
    });
    dispatch.term = { kind: "switch", value: value.reg, valueType, cases, defaultTarget, controlNodeId: stmt.id, origin: origin(stmt) };
    this.loopTargets.push({ breakTo: exit, continueTo: this.loopTargets[this.loopTargets.length - 1]?.continueTo });
    stmt.cases.forEach((c, i) => {
      if (!c.body.length) return;
      this.current = targets[i]!;
      this.statements(c.body);
      this.jump(targets[i + 1] ?? exit, stmt);
    });
    this.loopTargets.pop();
    this.current = exit;
  }
  private lowerIf(stmt: Extract<AstStmt, { kind: "if" }>): void {
    const condBlock = this.current;
    const thenBlock = this.block("if_then"), merge = this.block("if_merge");
    const hasElse = stmt.elseBody !== undefined && stmt.elseBody.length > 0;
    const elseBlock = hasElse ? this.block("if_else") : merge;
    this.ifFallthrough.set(stmt.id, !hasElse && stmt.thenBody.length === 1 && stmt.thenBody[0].kind === "goto"
      ? "false" : "true");
    this.ifs.push({ controlNodeId: stmt.id, condBlockId: condBlock.id, thenEntryId: thenBlock.id, elseEntryId: elseBlock.id, mergeId: merge.id });
    this.condition(stmt.condition, thenBlock, elseBlock, stmt.id);
    this.current = thenBlock; this.scoped(() => this.statements(stmt.thenBody)); this.jump(merge, stmt);
    if (hasElse) {
      this.current = elseBlock; this.scoped(() => this.statements(stmt.elseBody!)); this.jump(merge, stmt);
    }
    this.current = merge;
  }
  private lowerLoop(stmt: Extract<AstStmt, { kind: "while" | "do-while" | "for" }>): void {
    if (stmt.kind === "for" && stmt.init) {
      if (stmt.init.kind === "block") this.statements(stmt.init.body);
      else this.statement(stmt.init);
    }
    const preheader = this.block("loop_preheader"), header = this.block("loop_header");
    const body = stmt.kind === "do-while" ? header : this.block("loop_body");
    const latch = this.block("loop_latch"), exit = this.block("loop_exit");
    this.jump(preheader, stmt); this.current = preheader; this.jump(header, stmt);
    const condBlockIds: BlockId[] = [];
    const lowerCondition = (start: DraftBlock, yes: DraftBlock) => {
      this.current = start;
      const firstNew = this.blocks.length;
      condBlockIds.push(start.id);
      if (stmt.condition) this.condition(stmt.condition, yes, exit, stmt.id);
      else this.jump(yes, stmt);
      condBlockIds.push(...this.blocks.slice(firstNew).map(b => b.id));
    };
    this.loops.push({ controlNodeId: stmt.id, kind: stmt.kind, preheaderId: preheader.id, headerId: header.id, bodyEntryId: body.id, latchId: latch.id, exitId: exit.id, condBlockIds });
    if (stmt.kind !== "do-while") lowerCondition(header, body);
    this.current = body;
    this.loopTargets.push({ breakTo: exit, continueTo: latch });
    this.scoped(() => this.statements(stmt.body));
    this.loopTargets.pop();
    this.jump(latch, stmt);
    if (stmt.kind === "do-while") lowerCondition(latch, header);
    else {
      this.current = latch;
      if (stmt.kind === "for" && stmt.step) this.statement(stmt.step);
      this.jump(header, stmt);
    }
    this.current = exit;
  }

  private successors(term: HirTerm): BlockId[] {
    switch (term.kind) {
      case "jump": return [term.target];
      case "branch": return [term.trueTarget, term.falseTarget];
      case "switch": return [...term.cases.map(c => c.target), term.defaultTarget];
      case "return": return [];
    }
  }
  private checkAssignment(blocks: readonly HirBlock[]): void {
    const nodes: FlowNode[] = [], origins: Origin[] = [];
    const entries = new Map<BlockId, number>();
    const ends: { index: number; targets: BlockId[] }[] = [];
    const add = (o: Origin, reads: string[] = [], writes: string[] = [], clears: string[] = []) => {
      const index = nodes.length;
      nodes.push({ line: o.span.line, reads: new Set(reads), writes: new Set(writes), clears: new Set(clears), successors: [index + 1] });
      origins.push(o); return index;
    };
    for (const block of blocks) {
      entries.set(block.id, nodes.length);
      const clears = this.blocks[block.id].clears;
      let nextClear = 0;
      for (let i = 0; i <= block.insts.length; i++) {
        while (nextClear < clears.length && clears[nextClear].index === i) {
          const v = clears[nextClear++].variable;
          // Stack array addresses exist at declaration, without an initializer store.
          add({ nodeId: v.declNodeId, span: v.span }, [], v.arrayBytes !== undefined ? [String(v.id)] : [], [String(v.id)]);
        }
        const inst = block.insts[i];
        if (!inst) continue;
        if (inst.kind === "var-read") {
          const isAddrOf = !typesEqual(inst.type, this.vars[inst.varId - 1].type);
          add(inst.origin, isAddrOf ? [] : [String(inst.varId)], isAddrOf ? [String(inst.varId)] : []);
        } else {
          add(inst.origin, [], inst.kind === "var-write" ? [String(inst.varId)] : []);
        }
      }
      ends.push({ index: add(block.term.origin), targets: this.successors(block.term) });
    }
    for (const end of ends) nodes[end.index].successors = end.targets.map(id => entries.get(id)!);
    const tracked = new Set(this.vars.filter(v => !v.isParam &&
      this.hints?.consume("hir", v.declNodeId, "init") !== "uninit").map(v => String(v.id)));
    const result = analyzeRegisterFlow(nodes, entries.get(0)!, tracked);
    if (result.error) {
      const { name, line } = result.error;
      const variable = this.vars[Number(name) - 1];
      const index = nodes.findIndex(n => n.line === line && n.reads.has(name));
      const o = origins[index] ?? { nodeId: variable.declNodeId, span: variable.span };
      error({ id: o.nodeId, span: o.span }, "HIR_UNINITIALIZED_READ", `read of uninitialized variable '${variable.name}'`);
    }
  }

  build(): HirFunction {
    this.statements(this.func.body);
    // Finalize disconnected blocks too, so every block is structurally valid.
    for (const block of this.blocks) block.term ??= { kind: "return", origin: origin(this.func) };
    const blocks: HirBlock[] = this.blocks.map(b => ({ id: b.id, label: b.label, insts: b.insts, term: b.term! }));
    const reachable = new Set<BlockId>([0]);
    const queue = [0];
    for (let i = 0; i < queue.length; i++) {
      for (const next of this.successors(blocks[queue[i]].term)) {
        if (!reachable.has(next)) { reachable.add(next); queue.push(next); }
      }
    }
    this.checkAssignment(blocks);
    if (this.func.returnType.kind !== "void") {
      for (const id of reachable) {
        const term = blocks[id].term;
        if (term.kind === "return" && term.value === undefined) error(this.func, "HIR_MISSING_RETURN", `non-void function '${this.func.name}' can fall through without a return value`);
      }
    }
    // Labels nested in switch cases belong to that case's lexical region.
    // Keep their stable IDs for CFG edges but supply them in source order.
    // Structured regions already carry dedicated loop/switch/if scheduling
    // metadata. The source-order contract matters for ordinary labels which
    // otherwise get allocated before the regions that precede them.
    const sourceLayout = !this.options?.preserveLegacyBodyEncoding &&
      blocks.some(b => b.label.startsWith("label_"));
    const ordered = sourceLayout ? [...this.sourceOrder].map(id => blocks[id]) : [...blocks];
    for (const label of sourceLayout ? [] : this.switchLabelAnchors) {
      const index = ordered.findIndex(b => b.id === label.id);
      const [block] = ordered.splice(index, 1);
      ordered.splice(ordered.findIndex(b => b.id === label.after) + 1, 0, block);
    }
    const result: HirFunction = { nodeId: this.func.id, span: this.func.span, name: this.func.name, returnType: this.func.returnType, callLayout: this.layout,
      vars: this.vars, vregTypes: this.vregTypes, entryBlock: 0, blocks: ordered, loops: this.loops, ifs: this.ifs };
    if (this.options?.preserveLegacyBodyEncoding) legacyBodies.add(result);
    ifFallthroughs.set(result, this.ifFallthrough);
    return result;
  }
}

export function buildHir(func: AstFunction, options?: WholeBodyOptions, hints?: HintTable): HirFunction {
  return new Builder(func, options, hints).build();
}
