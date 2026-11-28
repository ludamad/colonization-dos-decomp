import assert from "node:assert/strict";
import { parseC } from "../lib/c-parse.ts";
import { classifyNearVectorSlot, parseNearPointerVectorDeclaration, validateNearVectorOperation, type NearVectorBinding, type NearVectorBindings } from "../lib/c-near-pointer-vector-types.ts";
import type { Stmt } from "../lib/c-ast.ts";

const vector = parseNearPointerVectorDeclaration("uint8_t **p")!;
assert.deepEqual(vector, {kind: "near-pointer-vector", name: "p", pointee: "uint8", pointerBytes: 2,
  elementBytes: 2, lane: "ds-near-offset", byteOrder: "little-endian"});
for (const type of ["int8", "uint8", "int16", "uint16", "int32", "uint32"]) {
  const parsed = parseNearPointerVectorDeclaration(`${type}_t * * item`)!;
  assert.equal(parsed.pointee, type);
  assert.equal(parsed.elementBytes, 2);
  assert.equal(parsed.pointerBytes, 2);
}
for (const ordinary of ["uint8_t *ptr", "uint8_t n", "uint8_t far *p"]) {
  assert.equal(parseNearPointerVectorDeclaration(ordinary), undefined);
}
for (const unsupported of ["uint8_t ***p", "uint8_t far **p", "uint8_t * far *p", "uint8_t **far p",
  "uint8_t * const *p", "const uint8_t **p", "struct Record **p", "void **p", "uint8_t **p[2]", "uint8_t **"]) {
  assert.throws(() => parseNearPointerVectorDeclaration(unsupported), /unsupported nested pointer/);
}
const bindings: NearVectorBindings = new Map<string, NearVectorBinding>([
  ["p", vector],
  ["a", {kind: "near-scalar-pointer", pointee: "uint8", lane: "ds-near-offset"}],
  ["b", {kind: "near-scalar-pointer", pointee: "uint16", lane: "ds-near-offset"}],
]);
const parse = (source: string): Stmt => parseC(source, 1, "synthetic-pointer-vector", new Map())[0];
const validate = (source: string) => {
  const stmt = parse(source);
  return validateNearVectorOperation(stmt.kind === "if" ? stmt.condition : stmt, bindings);
};
const cases = [
  ["a = *p;", "load", 0], ["a = p[-1];", "load", -1], ["*p = a;", "store", 0],
  ["p[2] = 0;", "store-null", 2], ["if (*p != 0) {}", "compare-null", 0],
  ["if (0 == p[3]) {}", "compare-null", 3], ["++p;", "advance", 0], ["p++;", "advance", 0],
] as const;
for (const [source, kind, index] of cases) {
  const op = validate(source);
  assert.equal(op.kind, kind);
  if (op.kind === "advance") continue;
  assert.equal(op.slot.index, index);
  assert.equal(op.slot.value.pointee, "uint8");

}
const compare = validate("if (0 == p[3]) {}");
assert(compare.kind === "compare-null");
assert.equal(compare.relation, "==");
const read = parse("a = p[1];");
assert(read.kind === "assign");
assert.equal(classifyNearVectorSlot(read.value, bindings)?.value.lane, "ds-near-offset");
assert.equal(classifyNearVectorSlot({kind: "index", name: "a", index: {kind: "number", value: 0}}, bindings), undefined);
for (const unsupported of ["b = *p;", "scalar = *p;", "*p = b;", "*p = 1;", "*p = p;", "*p = p[0];",
  "p[dynamic] = a;", "p[32768] = a;", "p[-16385] = a;", "if (*p < 0) {}", "if (*p == a) {}",
  "--p;", "p += 2;", "*p++ = a;", "return *p;", "call(*p);"]) {
  assert.throws(() => validate(unsupported), /near pointer vector|inline C:/, unsupported);
}
console.log(`near pointer vector typing: ${cases.length} accepted AST forms, independent declaration and operation rejections`);
