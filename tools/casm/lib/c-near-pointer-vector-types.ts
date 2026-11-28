import type { Condition, Expr, Stmt } from "./c-ast.ts";
import type { FixedWidthInteger } from "./c-types.ts";

export interface NearPointerVectorDeclaration {
  readonly kind: "near-pointer-vector";
  readonly name: string;
  readonly pointee: FixedWidthInteger;
  readonly pointerBytes: 2;
  readonly elementBytes: 2;
  readonly lane: "ds-near-offset";
  readonly byteOrder: "little-endian";
}

/** Reject unimplemented nested-pointer declarators rather than allowing them
 * to fall through to a scalar or far-pointer declaration. Non-nested input is
 * intentionally left to the existing declaration parser. Both pointer levels
 * must be ordinary unqualified near pointers to a fixed-width scalar. */
export function parseNearPointerVectorDeclaration(declaration: string): NearPointerVectorDeclaration | undefined {
  if ((declaration.match(/\*/g) ?? []).length < 2) return undefined;
  const matched = /^(int8|uint8|int16|uint16|int32|uint32)_t\s*\*\s*\*\s*([A-Za-z_]\w*)$/.exec(declaration.trim());
  if (!matched) throw new Error("unsupported nested pointer declaration: expected two near pointer levels to a fixed-width scalar");
  return {kind: "near-pointer-vector", name: matched[2], pointee: matched[1] as FixedWidthInteger,
    pointerBytes: 2, elementBytes: 2, lane: "ds-near-offset", byteOrder: "little-endian"};
}

export interface NearScalarPointerBinding {
  readonly kind: "near-scalar-pointer";
  readonly pointee: FixedWidthInteger;
  readonly lane: "ds-near-offset";
}
export type NearVectorBinding = NearPointerVectorDeclaration | NearScalarPointerBinding;
export type NearVectorBindings = ReadonlyMap<string, NearVectorBinding>;
export interface NearVectorSlot {
  readonly vector: NearPointerVectorDeclaration;
  readonly index: number;
  readonly value: NearScalarPointerBinding;
}

function literalIndex(expr: Expr): number {
  const index = expr.kind === "number" ? expr.value :
    expr.kind === "neg" && expr.value.kind === "number" ? -expr.value.value : NaN;
  if (!Number.isSafeInteger(index) || index < -16384 || index > 32767)
    throw new Error("near pointer vector index requires a target-representable constant displacement");
  return index;
}

/** Classify p[i] or *p after the parser's named dereference normalization.
 * This produces one near pointer scalar, not the ultimate scalar pointee.
 * Memory bounds and physical range remain separate lowering obligations. */
export function classifyNearVectorSlot(expr: Expr, bindings: NearVectorBindings): NearVectorSlot | undefined {
  if (expr.kind !== "index") return undefined;
  const vector = bindings.get(expr.name);
  if (vector?.kind !== "near-pointer-vector") return undefined;
  return {vector, index: literalIndex(expr.index), value: {kind: "near-scalar-pointer", pointee: vector.pointee, lane: vector.lane}};
}

export type TypedNearVectorOperation =
  | {readonly kind: "load"; readonly slot: NearVectorSlot; readonly destination: string}
  | {readonly kind: "store"; readonly slot: NearVectorSlot; readonly source: string}
  | {readonly kind: "store-null"; readonly slot: NearVectorSlot}
  | {readonly kind: "compare-null"; readonly slot: NearVectorSlot; readonly relation: "==" | "!="}
  | {readonly kind: "advance"; readonly vector: NearPointerVectorDeclaration};

function nullConstant(expr: Expr): boolean { return expr.kind === "number" && expr.value === 0; }
function compatible(name: string, slot: NearVectorSlot, bindings: NearVectorBindings): void {
  const binding = bindings.get(name);
  if (binding?.kind !== "near-scalar-pointer" || binding.pointee !== slot.value.pointee || binding.lane !== slot.value.lane)
    throw new Error("near pointer vector slot requires a compatible near pointer value");
}

/** Validate an isolated operation already identified by the caller as involving
 * a vector. Unsupported syntax throws; it must not use scalar fallback paths.
 * The caller supplies complete type bindings, including typed local declarations.
 * This intentionally excludes evaluated post-increment dereferences, compound
 * assignment, pointer arithmetic/ordering, nested dereferences, dynamic indices,
 * call/return ABI, and unrelated statements. */
export function validateNearVectorOperation(node: Stmt | Condition, bindings: NearVectorBindings): TypedNearVectorOperation {
  if (node.kind === "compare") {
    const lhs = classifyNearVectorSlot(node.left, bindings);
    const rhs = classifyNearVectorSlot(node.right, bindings);
    const slot = lhs ?? rhs;
    if (!slot || (node.op !== "==" && node.op !== "!=") || !nullConstant(lhs ? node.right : node.left))
      throw new Error("near pointer vector comparison requires equality or inequality to null");
    return {kind: "compare-null", slot, relation: node.op};
  }
  if (node.kind === "inc") {
    const vector = bindings.get(node.dest);
    if (vector?.kind !== "near-pointer-vector" || node.target || node.op !== "inc")
      throw new Error("near pointer vector update requires a standalone cursor increment");
    return {kind: "advance", vector};
  }
  if (node.kind === "assign" && !node.indirectPost) {
    const target = node.target ?? (node.indirect ? {kind: "index", name: node.dest, index: {kind: "number", value: 0}} as const : undefined);
    const write = target && classifyNearVectorSlot(target, bindings);
    if (write) {
      if (nullConstant(node.value)) return {kind: "store-null", slot: write};
      if (node.value.kind !== "name") throw new Error("near pointer vector store requires compatible named pointer or null");
      compatible(node.value.name, write, bindings);
      return {kind: "store", slot: write, source: node.value.name};
    }
    const read = classifyNearVectorSlot(node.value, bindings);
    if (read && !target) {
      compatible(node.dest, read, bindings);
      return {kind: "load", slot: read, destination: node.dest};
    }
  }
  throw new Error("unsupported near pointer vector operation");
}
