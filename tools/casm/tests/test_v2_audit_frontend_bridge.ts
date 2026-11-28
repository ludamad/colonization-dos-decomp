// Isolated regression tests for Category D: Frontend, HIR & Surface Bridge
// (docs/casm_v2_compiler_audit.md — Frontend/Verifier C4, C5, H6, H9, H10, H11, M12, M13, M14).
import assert from "node:assert/strict";
import { parse } from "../lib/parser.ts";
import { CompileCtx } from "../lib/context.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
import { assemble } from "../lib/assemble.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { parseV2Function, parseFunctionPointerType } from "../lib/v2/frontend.ts";
import { UINT8_TYPE, UINT16_TYPE, makePtrType } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/struct.ts";
import "../tags/enum.ts";
import "../tags/c.ts";

let passed = 0;
let failed = 0;
function test(name: string, fn: () => void): void {
  try {
    fn();
    passed++;
    console.log("  PASS " + name);
  } catch (err) {
    failed++;
    console.log("  FAIL " + name + ": " + (err instanceof Error ? err.message.split("\n")[0] : String(err)));
  }
}

function assembleSource(src: string): { asm: string; bytes: Uint8Array } {
  const ast = parse(src, "audit.c");
  const ctx = new CompileCtx(0);
  ctx.moduleRelative = true;
  prePhaseNodes(ast, ctx);
  const asm = emitNodes(ast, ctx).join("\n") + "\n";
  return { asm, bytes: assemble(asm).bytes };
}

// D1 (C4): Frameless @casm-func (no-prologue) + save-regs + frame=bp must be rejected
test("D1: no-prologue + save-regs + /* @casm frame=bp */ throws instead of corrupting stack", () => {
  assert.throws(() => assembleSource(`
bits 16
org 0
/* @casm-func addr=0x0000 no-prologue save-regs=si */
uint16_t bad_frame(uint16_t a) {
  /* @casm frame=bp save=si */
  /* @casm loc=si */ uint16_t s = a;
  return s + 1;
}
`));
});

// D2 (C5): Standard C89 types (unsigned int, char) & const * / far * in @casm-struct and @casm-mem
test("D2: @casm-struct preserves unsigned int and signed char signedness (no silent fallback)", () => {
  const { bytes, asm } = assembleSource(`
bits 16
org 0
/* @casm-struct size=4 */
struct AuditRec {
  /* @casm-field offset=0 size=2 */ unsigned int u;
  /* @casm-field offset=2 size=1 */ char c;
};
/* @casm-func addr=0x0000 cc=near-caller */
int16_t check_rec(struct AuditRec *r) {
  int16_t res = 0;
  if (r->u > 0x7fff) res += 1;
  if (r->c < 0) res += 2;
  return res;
}
`);
  const sim = runX86_16({
    bytes,
    convention: "near-caller",
    stackArgs: [0x0200],
    dsWords: new Map([[0x0200, 0x8001], [0x0202, 0x00ff]]),
  });
  assert.equal(sim.ax, 3, asm);
});

test("D2b: @casm-mem with address-space=far accepts standard C 'struct Foo far *' and 'const uint8_t *'", () => {
  const { asm } = assembleSource(`
bits 16
org 0
/* @casm-struct size=2 */
struct Item {
  /* @casm-field offset=0 size=2 */ uint16_t val;
};
/* @casm-mem addr=0x0200 address-space=far */
extern struct Item far *g_item;
/* @casm-mem addr=0x0204 */
extern const uint8_t *g_cstr;
/* @casm-func addr=0x0000 cc=near-caller */
uint16_t read_both(void) {
  return g_item->val + (uint16_t)*g_cstr;
}
`);
  assert.match(asm, /les\s+/, asm);
});

// D3 (H6, H9, H10, H11): pointer conversion / fn-ptr / ternary; 16-bit shift by 32-bit RHS;
// unsized struct array field T data[]; scoped findDereferences
test("D3a: ternary supports cond ? fn1 : fn2 and cond ? ptr : 0", () => {
  const f1 = compileV2(
    `int16_t *f(int16_t c, int16_t *p) { return c ? p : 0; }`,
    { defaultRegDir: "r" },
  );
  const r0 = runX86_16({ bytes: f1.bytes, convention: "near-caller", stackArgs: [0, 0x1234] });
  const r1 = runX86_16({ bytes: f1.bytes, convention: "near-caller", stackArgs: [1, 0x1234] });
  assert.equal(r0.ax, 0, f1.asm);
  assert.equal(r1.ax, 0x1234, f1.asm);

  const f2 = compileV2(
    `int16_t g(int16_t c, int16_t (*a)(void), int16_t (*b)(void)) {
       int16_t (*fp)(void) = c ? a : b;
       return fp();
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f2.asm, /call\s+/, f2.asm);
});

test("D3b: mismatched fn-ptr compare, fn-ptr relational compare, and non-null pointer mismatch rejected", () => {
  assert.throws(
    () => compileV2(`int16_t f(void (*a)(int16_t), void (*b)(void)) { return a == b; }`),
    (err: unknown) => err instanceof V2CompileError && err.diagnostic.pass === "hir",
  );
  assert.throws(
    () => compileV2(`int16_t f(void (*a)(int16_t), void *b) { return a < b; }`),
    (err: unknown) => err instanceof V2CompileError && err.diagnostic.pass === "hir",
  );
});

test("D3c: 16-bit shift by 32-bit RHS compiles and computes correctly", () => {
  const f = compileV2(
    `int16_t f(int16_t x, int32_t s) { return (x << 1L) + (x >> s); }`,
    { defaultRegDir: "r" },
  );
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [8, 1, 0] });
  assert.equal(r.ax, 20, f.asm);
});

test("D3d: unsized struct array field 'uint8_t data[]' decays to pointer", () => {
  const f = compileV2(
    `uint8_t f(struct Packet *p, uint16_t i) { return p->data[i]; }`,
    {
      defaultRegDir: "r",
      structs: [{
        name: "Packet",
        size: 2,
        fields: [
          { name: "len", offset: 0, type: UINT16_TYPE },
          { name: "data", offset: 2, type: UINT8_TYPE, elemStride: 1 },
        ],
      }],
    },
  );
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x0200, 3],
    dsWords: new Map([[0x0204, 0x7766]]), // offset 2+3 = 5 -> high byte 0x77
  });
  assert.equal(r.ax & 0xff, 0x77, f.asm);
});

// D4 (M12, M14): function pointers returning pointers + c-surface edge cases
test("D4a: frontend parses function pointer returning pointer (void *(*cb)(int16_t))", () => {
  const ty = parseFunctionPointerType("uint8_t *(*)(int16_t)");
  assert(ty && ty.kind === "ptr" && ty.signature);
  assert.equal(ty.signature.returnType.kind, "ptr");

  const unit = parseV2Function(
    `void *f(void *(*cb)(int16_t), int16_t x) { return cb(x); }`,
    "fnptr_ret.c",
  );
  assert.equal(unit.func.name, "f");
});

test("D4b: c-surface handles /* comment */ in @casm-struct, no-space far*, and rejects no-prologue=false", () => {
  const { asm } = assembleSource(`
bits 16
org 0
/* @casm-struct size=2 */
struct WithComment {
  /* ordinary block comment inside struct */
  /* @casm-field offset=0 size=2 */ uint16_t x;
};
/* @casm-mem addr=0x0200 */
extern void (far*g_cb)(void);
/* @casm-func addr=0x0000 cc=near-caller */
uint16_t read_x(struct WithComment *p) { return p->x; }
`);
  assert.match(asm, /mov\s+ax,\s*\[/, asm);

  assert.throws(() => assembleSource(`
bits 16
org 0
/* @casm-func addr=0x0000 no-prologue=false */
void f(void) {}
`));
});

test("D4c: @casm-func rejects undeclared comment-only locals and pins explicitly declared locals", () => {
  assert.throws(
    () => assembleSource(`
bits 16
org 0
/* @casm-func addr=0x0000 cc=near-caller locals="int16_t result" */
int16_t bad(int16_t x) {
  result = x + 1;
  return result;
}
`),
    /without a C declaration/,
  );

  const { asm } = assembleSource(`
bits 16
org 0
/* @casm-func addr=0x0000 cc=near-caller locals="int16_t result, int16_t pad_04" */
int16_t good(int16_t x) {
  int16_t result;
  result = x + 1;
  return result;
}
`);
  assert.match(asm, /\[bp-2\]/, asm);
});

console.log(`test_v2_audit_frontend_bridge: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
