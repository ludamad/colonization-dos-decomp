// Isolated regression tests for Category A: LIR & Allocator soundness bugs
// (docs/casm_v2_compiler_audit.md — Backend C1, C2, C3, C7, C8, C12, H13, H14).
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import {
  INT16_TYPE, UINT16_TYPE, UINT32_TYPE, INT32_TYPE, VOID_TYPE,
  makePtrType, type V2ExternFuncDecl,
} from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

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

// A1 (Backend C1): tempUses queried mid-pass before termUses & later blocks
test("A1: uint32_t shift-pair >> 16 used directly in return preserves high word (0)", () => {
  const f = compileV2(
    `uint32_t f(uint32_t x) { return x >> 16; }`,
    { defaultRegDir: "r" },
  );
  for (const x of [0x12345678, 0xffff0001, 0x0000abcd]) {
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [x & 0xffff, (x >>> 16) & 0xffff],
    });
    assert.equal(res.ax, (x >>> 16) & 0xffff, `ax for 0x${x.toString(16)}\n${f.asm}`);
    assert.equal(res.dx, 0, `dx for 0x${x.toString(16)}\n${f.asm}`);
  }
});

test("A1b: signed int32_t shift-pair >> 16 used across block boundary preserves sign-extended high word", () => {
  const f = compileV2(
    `int32_t f(int32_t x, int16_t flag) {
       int32_t y = x >> 16;
       if (flag) y += 1;
       return y;
     }`,
    { defaultRegDir: "r" },
  );
  for (const [x, flag, expLo, expHi] of [
    [-0x00020000, 0, 0xfffe, 0xffff],
    [-0x00020000, 1, 0xffff, 0xffff],
    [0x00050000, 0, 0x0005, 0x0000],
  ]) {
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [x & 0xffff, (x >>> 16) & 0xffff, flag],
    });
    assert.equal(res.ax, expLo, f.asm);
    assert.equal(res.dx, expHi, f.asm);
  }
});

// A2 (Backend C2): Allocator/Selector fold desync on 32-bit frame RMW & ES displacement
test("A2: 32-bit frame-local RMW under heavy register pressure with spilled RHS", () => {
  const f = compileV2(
    `uint32_t f(uint32_t a, uint32_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t k) {
       uint32_t rhs = b + (uint32_t)k;
       a += rhs;
       return a + (uint32_t)c + (uint32_t)d + (uint32_t)e;
     }`,
    { defaultRegDir: "r" },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0xfff0, 0x0001, 0x0020, 0x0002, 3, 4, 5, 6],
  });
  // a=0x1fff0, b=0x20020, k=6 => rhs=0x20026 => a=0x40016 + 3 + 4 + 5 = 0x40022
  assert.equal(((res.dx << 16) | res.ax) >>> 0, 0x00040022, f.asm);
});

test("A2b: ES displacement fold when bx/si/di are occupied by live vars (base not in BASE_REGS)", () => {
  const f = compileV2(
    `uint16_t f(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t base) {
       /* @casm loc=bx */ uint16_t a = p1;
       /* @casm loc=si */ uint16_t b = p2;
       /* @casm loc=di */ uint16_t c = p3;
       dos_set_es(dos_get_ds());
       uint16_t v = dos_es_load16((uint16_t)(base + 4));
       return v + a + b + c;
     }`,
    { defaultRegDir: "r" },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [10, 20, 30, 0x0200],
    dsWords: new Map([[0x0204, 100]]),
  });
  assert.equal(res.ax, 160, f.asm);
});

// A3 (Backend C3): runShiftCse missing 7 LIR op kinds + stale blockEndShifts across 3+ blocks
test("A3: runShiftCse substitutes into sext16to32/alu-pair/mul-wide without dangling vregs", () => {
  const f = compileV2(
    `int32_t f(int16_t i) {
       int16_t a = i << 1;
       int32_t b = (int32_t)(int16_t)(i << 1);
       return (int32_t)a + b;
     }`,
    { defaultRegDir: "r" },
  );
  for (const i of [5, -7, 100]) {
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [i & 0xffff],
    });
    const got = ((res.dx << 16) | res.ax) | 0;
    assert.equal(got, 4 * i, f.asm);
  }
});

test("A3b: runShiftCse across 3 chained single-predecessor blocks updates blockEndShifts", () => {
  const f = compileV2(
    `int16_t f(int16_t i, int16_t c1, int16_t c2, int16_t *a) {
       int16_t r = a[i];
       if (c1) {
         r += a[i];
         if (c2) {
           r += a[i];
         }
       }
       return r;
     }`,
    { defaultRegDir: "r" },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [2, 1, 1, 0x0300],
    dsWords: new Map([[0x0304, 17]]),
  });
  assert.equal(res.ax, 51, f.asm);
});

// A4 (Backend C7 & C8): compareWide sinking global load + lowZero stale block / indirect store
test("A4: compareWide does not sink global load into conditional low block when value is used after", () => {
  const f = compileV2(
    `uint32_t f(uint32_t other, int16_t *out) {
       uint32_t v = g_wide;
       *out = (v < other) ? 1 : 0;
       return v;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_wide", type: UINT32_TYPE, address: 0x0240 }],
    },
  );
  // High words differ (0x0002 vs 0x0001) so low compare block is skipped!
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x1111, 0x0001, 0x0250],
    dsWords: new Map([[0x0240, 0xabcd], [0x0242, 0x0002]]),
  });
  assert.equal(res.ax, 0xabcd, f.asm);
  assert.equal(res.dx, 0x0002, f.asm);
  assert.equal(res.ds[0x0250] | (res.ds[0x0251] << 8), 0, f.asm);
});

test("A4b: compareWide lowZero does not use stale pre-split block or ignore indirect store to addrTaken var", () => {
  const f1 = compileV2(
    `int16_t f(uint32_t a, uint32_t z, int16_t *out) {
       uint32_t b = 0x00010000UL;
       *out = (a == z);
       b = z;
       return (a <= b) ? 1 : 0;
     }`,
    { defaultRegDir: "r" },
  );
  // a = 0x00010002, z = 0x00010005 => b becomes 0x00010005 => a <= b MUST be 1!
  const r1 = runX86_16({
    bytes: f1.bytes,
    convention: "near-caller",
    stackArgs: [0x0002, 0x0001, 0x0005, 0x0001, 0x0260],
  });
  assert.equal(r1.ax, 1, f1.asm);

  const f2 = compileV2(
    `int16_t g(uint32_t a) {
       uint32_t b = 0x00010000UL;
       uint32_t *p = &b;
       *p = 0x00010005UL;
       return (a <= b) ? 1 : 0;
     }`,
    { defaultRegDir: "r" },
  );
  // Must NOT optimize `a.lo <= b.lo` to `a.lo == b.lo` (`jne`), because `*p` mutated `b`!
  assert.match(f2.asm, /cmp\s+ax,\s*\[bp-4\][\s\S]*ja\s+\./, f2.asm);
});

// A5 (Backend C12, H13, H14): addrTaken hiVarId, elideSext across call, wide=dx:si across call
test("A5: address-taken 32-bit local does not alias stale high word across indirect store", () => {
  const f = compileV2(
    `uint16_t f(void) {
       uint32_t x = 0x12340000UL;
       uint32_t *p = &x;
       uint16_t hi = (uint16_t)(x >> 16);
       *p = 0x99990000UL;
       return hi;
     }`,
    { defaultRegDir: "r" },
  );
  const res = runX86_16({ bytes: f.bytes, convention: "near-caller" });
  assert.equal(res.ax, 0x1234, f.asm);
});

test("A5b: elideSext respects addrTaken mutation by intervening call", () => {
  const mutateDecl: V2ExternFuncDecl = {
    name: "mutate",
    asmTarget: "0x0040",
    convention: "near-caller",
    params: [{ name: "p", type: makePtrType(INT16_TYPE, false, "ds") }],
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int32_t f(int16_t a) {
       int16_t *p = &g_slot;
       g_slot = a;
       return (int32_t)g_slot * (int32_t)mutate(p);
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_slot", type: INT16_TYPE, address: 0x0270 }],
      externs: [mutateDecl],
    },
  );
  // mutate(p) sets *p = 99 and returns 10; pre-call g_slot was 3 => product must be 30!
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [3],
    externs: [{
      address: 0x0040,
      convention: "near-caller",
      stackBytes: 2,
      fn: (ctx) => {
        const ptr = ctx.readStack16(0);
        ctx.writeDs16(ptr, 99);
        return 10;
      },
    }],
  });
  assert.equal(((res.dx << 16) | res.ax) | 0, 30, f.asm);

  // Also test local address-taken `a` directly:
  const mutateLocalDecl: V2ExternFuncDecl = {
    name: "mutate_local",
    asmTarget: "0x0044",
    convention: "near-caller",
    params: [{ name: "p", type: makePtrType(INT16_TYPE, false, "ss") }],
    returnType: INT16_TYPE,
  };
  const fLocal = compileV2(
    `int32_t f(int16_t a) {
       return (int32_t)a * (int32_t)mutate_local(&a);
     }`,
    { defaultRegDir: "r", externs: [mutateLocalDecl] },
  );
  // Must NOT elide sext16to32 across mutate_local(&a); `a` must be captured before the call
  assert.match(fLocal.asm, /cwd[\s\S]*call|mov\s+si,\s*\[bp\+4\][\s\S]*call|mov\s+di,\s*\[bp\+4\][\s\S]*call/, fLocal.asm);
});

test("A5c: explicit wide=dx:ax rejects non-callee-saved pair when live across call", () => {
  const pingDecl: V2ExternFuncDecl = {
    name: "ping",
    asmTarget: "0x0050",
    convention: "near-caller",
    params: [],
    returnType: VOID_TYPE,
  };
  assert.throws(
    () => compileV2(
      `uint32_t f(uint32_t a) {
         /* @casm wide=dx:ax */ uint32_t w = a;
         ping();
         return w;
       }`,
      { defaultRegDir: "r", externs: [pingDecl] },
    ),
    (err: unknown) => err instanceof V2CompileError && err.diagnostic.pass === "allocate",
  );
});

console.log(`test_v2_audit_backend_lir_alloc: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
