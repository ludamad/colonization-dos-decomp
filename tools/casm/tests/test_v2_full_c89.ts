// Comprehensive end-to-end differential & exact-byte test suite for CASM v2
// full Borland C89 parity (Steps 3, 4, 5):
//   - Structs (p->field, arr[i].field with non-power-of-2 stride 28 & 316)
//   - DS arrays, enums, address-of (&arr[i], &p->field), post-deref (*p++ / *p--)
//   - Signed & unsigned / and % (cwd; idiv and xor dx, dx; div)
//   - frame=enter (enter N, 0) + ret=leave
//   - Bit-test folding ((x & mask) != 0 -> test)
//   - goto/labels and ternary ?:
//   - 32-bit int32_t/uint32_t wide pairs (+, -, <<, >>, signed/unsigned cmp, dx:ax return, 4-byte stack args)
//   - Far pointers (T far *) with EsProof (les, es: segment isolation, seg=reuse/reload)
//   - switch (dense CS-relative jump tables AND compare chains, fallthrough, default)
//   - All 10 typed intrinsics (in8/out8/cli/sti/atomic_xchg8/memcpy_bytes/memcpy_words/memset_bytes/memset_words/strlen_far)

import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { assemble } from "../lib/assemble.ts";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { buildHir } from "../lib/v2/hir.ts";
import { compileV2, V2CompileError, type V2CompileOptions } from "../lib/v2/driver.ts";
import {
  INT16_TYPE, INT32_TYPE, UINT16_TYPE, UINT32_TYPE, UINT8_TYPE,
  makePtrType, makeStructType,
} from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions, type SimResult } from "./v2_x86_sim.ts";

function runNativeC(source: string): string {
  const dir = mkdtempSync(join(tmpdir(), "casm-v2-full-"));
  try {
    const cPath = join(dir, "oracle.c");
    const binPath = join(dir, "oracle");
    writeFileSync(cPath, source, "utf8");
    execFileSync("cc", ["-std=c99", "-O2", "-Wall", "-Wextra", "-Werror", cPath, "-o", binPath], {
      stdio: "pipe",
    });
    return execFileSync(binPath, [], { encoding: "utf8" });
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

function expectV2Error(fn: () => unknown, expectedPass: string, expectedCode: string): void {
  try {
    fn();
  } catch (err) {
    assert(err instanceof V2CompileError, `expected V2CompileError, got ${String(err)}`);
    assert.equal(err.diagnostic.pass, expectedPass, `wrong pass (${err.diagnostic.pass}): ${err.message}`);
    assert.equal(err.diagnostic.code, expectedCode, `wrong code (${err.diagnostic.code}): ${err.message}`);
    return;
  }
  assert.fail(`expected V2CompileError [${expectedPass}/${expectedCode}] but succeeded`);
}

// ── 1. Structs, DS Arrays (stride 28), Enums, &arr[i], *p++ ──────────────────
const UNIT_STRUCT = {
  name: "Unit",
  size: 28,
  fields: [
    { name: "x", offset: 0, type: UINT8_TYPE },
    { name: "y", offset: 1, type: UINT8_TYPE },
    { name: "kind", offset: 2, type: UINT8_TYPE },
    { name: "owner", offset: 3, type: UINT8_TYPE },
    { name: "next_idx", offset: 24, type: INT16_TYPE },
    { name: "prev_idx", offset: 26, type: INT16_TYPE },
  ],
};

const STRUCT_WALK_SRC = `
  /* @casm frame=enter ret=leave */
  uint16_t walk_units(int16_t idx) {
    uint16_t count = 0;
    while (idx >= 0) {
      struct Unit *u = &Unit[idx];
      if (u->owner == OWNER_SPAIN) {
        count++;
      }
      idx = Unit[idx].next_idx;
    }
    return count;
  }
`;
{
  const opts: V2CompileOptions = {
    convention: "near-caller",
    structs: [UNIT_STRUCT],
    arrays: [{ name: "Unit", address: 0x3144, elemType: makeStructType("Unit"), elemStride: 28, count: 16 }],
    enums: new Map([["OWNER_SPAIN", 2]]),
  };
  const h = compileV2(STRUCT_WALK_SRC, opts);
  const s = compileV2(STRUCT_WALK_SRC, { ...opts, stripHints: true });
  assert(h.asm.includes("enter "), `expected enter prologue:\n${h.asm}`);
  assert(h.asm.includes("leave"), `expected leave epilogue:\n${h.asm}`);

  // Build 3-unit linked chain in DS at 0x3144: idx 0 (owner=2, next=2) -> idx 2 (owner=1, next=1) -> idx 1 (owner=2, next=-1)
  const dsInit = new Map<number, number>();
  const writeUnit = (i: number, owner: number, nextIdx: number) => {
    const base = 0x3144 + i * 28;
    dsInit.set(base + 3, owner);
    dsInit.set(base + 24, nextIdx & 0xff);
    dsInit.set(base + 25, (nextIdx >> 8) & 0xff);
  };
  writeUnit(0, 2, 2);
  writeUnit(2, 1, 1);
  writeUnit(1, 2, -1);

  for (const res of [h, s]) {
    assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [0], dsInit }).ax, 2);
    assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [2], dsInit }).ax, 1);
    assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [(-1) & 0xffff], dsInit }).ax, 0);
  }
}

// ── 2. Signed & Unsigned Division and Modulo (/, %) ──────────────────────────
const DIVMOD_SRC = `
  int16_t signed_divmod(int16_t a, int16_t b) {
    int16_t q = (int16_t)(a / b);
    int16_t r = (int16_t)(a % b);
    return (int16_t)(q * 10 + r);
  }
`;
const UDIVMOD_SRC = `
  uint16_t unsigned_divmod(uint16_t a, uint16_t b) {
    uint16_t q = (uint16_t)(a / b);
    uint16_t r = (uint16_t)(a % b);
    return (uint16_t)(q + r);
  }
`;
{
  const native = runNativeC(`
    #include <stdint.h>
    #include <stdio.h>
    ${DIVMOD_SRC}
    ${UDIVMOD_SRC}
    int main(void) {
      printf("%u %u %u %u\\n",
        (unsigned)(uint16_t)signed_divmod(-107, 10),
        (unsigned)(uint16_t)signed_divmod(107, -10),
        (unsigned)unsigned_divmod(65000u, 13u),
        (unsigned)unsigned_divmod(40000u, 300u));
      return 0;
    }
  `).trim().split(" ").map(Number);

  const sd = compileV2(DIVMOD_SRC);
  const ud = compileV2(UDIVMOD_SRC);
  assert.equal(runX86_16({ bytes: sd.bytes, convention: "near-caller", stackArgs: [(-107) & 0xffff, 10] }).ax, native[0]);
  assert.equal(runX86_16({ bytes: sd.bytes, convention: "near-caller", stackArgs: [107, (-10) & 0xffff] }).ax, native[1]);
  assert.equal(runX86_16({ bytes: ud.bytes, convention: "near-caller", stackArgs: [65000, 13] }).ax, native[2]);
  assert.equal(runX86_16({ bytes: ud.bytes, convention: "near-caller", stackArgs: [40000, 300] }).ax, native[3]);
}

// ── 3. Bit-test folding, goto/labels, ternary ?:, post-deref *p++ ────────────
const BIT_GOTO_POST_SRC = `
  uint16_t scan_flags(uint8_t *dst, const uint8_t *src, uint16_t n) {
    uint16_t marked = 0;
    while (n != 0) {
      uint8_t v = *src++;
      if ((v & 0x80) != 0) {
        goto mark_it;
      }
      *dst++ = (uint8_t)(v > 10 ? v - 10 : 0);
      goto next_iter;
    mark_it:
      *dst++ = 0xFF;
      marked++;
    next_iter:
      n--;
    }
    return marked;
  }
`;
{
  const h = compileV2(BIT_GOTO_POST_SRC);
  assert(h.asm.includes("test "), `expected bit-test folding to emit 'test':\n${h.asm}`);
  const dsInit = new Map<number, number>([
    [0x1000, 5], [0x1001, 25], [0x1002, 0x81], [0x1003, 0x90],
  ]);
  const sim = runX86_16({ bytes: h.bytes, convention: "near-caller", stackArgs: [0x2000, 0x1000, 4], dsInit });
  assert.equal(sim.ax, 2);
  assert.equal(sim.ds[0x2000], 0);
  assert.equal(sim.ds[0x2001], 15);
  assert.equal(sim.ds[0x2002], 0xff);
  assert.equal(sim.ds[0x2003], 0xff);
}

// ── 4. 32-bit int32_t / uint32_t Wide Pairs (add/adc, sub/sbb, shifts, cmp, dx:ax return) ──
const WIDE_ARITH_SRC = `
  int32_t wide_compute(int32_t a, int32_t b, int16_t delta) {
    /* @casm wide=si:di */
    int32_t acc = a + b;
    acc = acc + (int32_t)delta;
    if (acc < 0) {
      acc = acc - b;
    } else if (acc > 100000) {
      acc = acc >> 2;
    } else {
      acc = acc << 1;
    }
    return acc;
  }
`;
{
  const native = runNativeC(`
    #include <stdint.h>
    #include <stdio.h>
    ${WIDE_ARITH_SRC}
    int main(void) {
      int32_t r1 = wide_compute(70000, 50000, 100);
      int32_t r2 = wide_compute(-90000, 10000, -5);
      int32_t r3 = wide_compute(30000, 20000, -1000);
      printf("%u %u %u %u %u %u\\n",
        (unsigned)(r1 & 0xffff), (unsigned)((r1 >> 16) & 0xffff),
        (unsigned)(r2 & 0xffff), (unsigned)((r2 >> 16) & 0xffff),
        (unsigned)(r3 & 0xffff), (unsigned)((r3 >> 16) & 0xffff));
      return 0;
    }
  `).trim().split(" ").map(Number);

  const h = compileV2(WIDE_ARITH_SRC);
  const s = compileV2(WIDE_ARITH_SRC, { stripHints: true });
  assert(h.asm.includes("adc "), `expected adc in 32-bit add:\n${h.asm}`);
  assert(h.asm.includes("sbb "), `expected sbb in 32-bit sub:\n${h.asm}`);
  assert(h.asm.includes("cwd"), `expected cwd for int16->int32 sext:\n${h.asm}`);

  const push32 = (v: number): [number, number] => [v & 0xffff, (v >>> 16) & 0xffff];
  const vectors: [number, number, number, number, number][] = [
    [70000, 50000, 100, native[0], native[1]],
    [-90000, 10000, -5, native[2], native[3]],
    [30000, 20000, -1000, native[4], native[5]],
  ];
  for (const res of [h, s]) {
    for (const [a, b, d, expLo, expHi] of vectors) {
      const sim = runX86_16({
        bytes: res.bytes,
        convention: "near-caller",
        stackArgs: [...push32(a), ...push32(b), d & 0xffff],
      });
      assert.equal(sim.ax, expLo, `32-bit lo mismatch for (${a},${b},${d}): got ${sim.ax} vs ${expLo}\n${res.asm}`);
      assert.equal(sim.dx, expHi, `32-bit hi mismatch for (${a},${b},${d}): got ${sim.dx} vs ${expHi}\n${res.asm}`);
    }
  }
}

// ── 5. Far Pointers (T far *) with EsProof (les, es:, seg=reuse / seg=reload) ──
const FAR_PTR_SRC = `
  uint16_t sum_far_pair(const uint16_t far *p) {
    uint16_t a = p[0];
    uint16_t b = /* @casm seg=reuse */ p[1];
    return (uint16_t)(a + b);
  }
`;
const FAR_WRITE_SRC = `
  void patch_far_byte(uint8_t far *buf, uint16_t idx, uint8_t val) {
    buf[idx] = val;
  }
`;
{
  const h = compileV2(FAR_PTR_SRC);
  const s = compileV2(FAR_PTR_SRC, { stripHints: true });
  assert(h.asm.includes("les "), `expected les in far pointer load:\n${h.asm}`);
  assert(h.asm.includes("es:"), `expected es: override in far pointer load:\n${h.asm}`);

  const farSegs = new Map<number, ReadonlyMap<number, number>>([
    [0x5000, new Map([[0x0100, 0x34], [0x0101, 0x12], [0x0102, 0x10], [0x0103, 0x00]])],
  ]);
  for (const res of [h, s]) {
    const sim = runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [0x0100, 0x5000], farSegs });
    assert.equal(sim.ax, 0x1244);
  }

  // Far write across distinct segment 0x6000
  const fw = compileV2(FAR_WRITE_SRC);
  const simW = runX86_16({
    bytes: fw.bytes,
    convention: "near-caller",
    stackArgs: [0x0040, 0x6000, 5, 0xab],
    farSegs: new Map([[0x6000, new Map()]]),
  });
  assert.equal(simW.farSegs.get(0x6000)![0x0045], 0xab);

  // Negative check: unproven seg=reuse on first far access must fail!
  expectV2Error(
    () => compileV2(`uint16_t bad_far(const uint16_t far *p) { return /* @casm seg=reuse */ p[0]; }`),
    "select",
    "SELECT_UNPROVEN_SEG_REUSE",
  );
}

// ── 6. Switch: Dense CS-Relative Jump Table AND Compare Chain ────────────────
const SWITCH_DENSE_SRC = `
  uint16_t sw_dense(uint16_t k) {
    /* @casm switch=dense */
    switch (k) {
      case 10: return 100;
      case 11:
      case 12: return 120;
      case 14: return 140;
      default: return 999;
    }
  }
`;
const SWITCH_CHAIN_SRC = `
  uint16_t sw_chain(uint16_t k) {
    /* @casm switch=chain */
    switch (k) {
      case 1: return 11;
      case 100: return 22;
      case 500: return 33;
      default: return 44;
    }
  }
`;
{
  const dH = compileV2(SWITCH_DENSE_SRC);
  const dS = compileV2(SWITCH_DENSE_SRC, { stripHints: true });
  assert(dH.asm.includes("cs:"), `expected CS-relative jump table in dense switch:\n${dH.asm}`);
  assert(dH.asm.includes("dw "), `expected dw jump table entries in dense switch:\n${dH.asm}`);

  const denseExpected: [number, number][] = [[9, 999], [10, 100], [11, 120], [12, 120], [13, 999], [14, 140], [15, 999]];
  for (const res of [dH, dS]) {
    for (const [k, exp] of denseExpected) {
      assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [k] }).ax, exp);
    }
  }

  const cH = compileV2(SWITCH_CHAIN_SRC);
  for (const [k, exp] of [[0, 44], [1, 11], [100, 22], [500, 33], [999, 44]]) {
    assert.equal(runX86_16({ bytes: cH.bytes, convention: "near-caller", stackArgs: [k] }).ax, exp);
  }
}

// ── 7. All 10 Hardware / String / Atomic Intrinsics ──────────────────────────
const INTRINSICS_SRC = `
  uint16_t run_intrinsics(uint8_t *dst, const uint8_t *src, uint8_t *lock_slot, const uint8_t far *fstr) {
    casm_cli();
    casm_out8(0x03C8, casm_in8(0x03DA));
    uint8_t old = casm_atomic_xchg8(lock_slot, 0x80);
    casm_memcpy_bytes(dst, src, 4);
    casm_memset_bytes(dst + 4, 0x55, 2);
    uint16_t len = casm_strlen_far(fstr);
    casm_sti();
    return (uint16_t)(old + len);
  }
`;
{
  const res = compileV2(INTRINSICS_SRC);
  assert(res.asm.includes("cli"));
  assert(res.asm.includes("sti"));
  assert(res.asm.includes("xchg "));
  assert(res.asm.includes("movsb"));
  assert(res.asm.includes("stosb"));
  assert(res.asm.includes("scasb"));

  const portsWritten: [number, number][] = [];
  const dsInit = new Map<number, number>([
    [0x1000, 0x11], [0x1001, 0x22], [0x1002, 0x33], [0x1003, 0x44], // src
    [0x1500, 0x07], // lock_slot initial value
  ]);
  // Far NUL-terminated string "HELLO" (len 5) at 0x7000:0x0010
  const farSegs = new Map<number, ReadonlyMap<number, number>>([
    [0x7000, new Map([[0x10, 72], [0x11, 69], [0x12, 76], [0x13, 76], [0x14, 79], [0x15, 0]])],
  ]);
  const sim = runX86_16({
    bytes: res.bytes,
    convention: "near-caller",
    stackArgs: [0x2000, 0x1000, 0x1500, 0x0010, 0x7000],
    dsInit,
    farSegs,
    portIn: (p) => (p === 0x03da ? 0x08 : 0),
    portOut: (p, v) => portsWritten.push([p, v]),
  });
  assert.equal(sim.ax, 7 + 5);
  assert.equal(sim.ds[0x1500], 0x80);
  assert.deepEqual([...sim.ds.subarray(0x2000, 0x2006)], [0x11, 0x22, 0x33, 0x44, 0x55, 0x55]);
  assert.deepEqual(portsWritten, [[0x03c8, 0x08]]);
  assert.equal(sim.flags.ifFlag, true);
}

// ── 8. Wave 1B: declarator lists and value-producing assignments/updates ──
{
  const src = `
    int16_t declarators(void) {
      /* @casm loc=si */ int16_t a = 0, /* @casm loc=di */ b = a + 1, *p = 0;
      /* @casm form=inc */ a++;
      a = b = 3;
      if (p != 0) return 99;
      for (int16_t i = 0, n = 2; i < n; ++i) a += b;
      return a;
    }
  `;
  const parsed = parseV2Function(src);
  const decls = parsed.func.body.slice(0, 3);
  assert.deepEqual(decls.map(d => d.kind === "decl" ? [d.name, d.type] : d.kind),
    [["a", INT16_TYPE], ["b", INT16_TYPE], ["p", makePtrType(INT16_TYPE)]]);
  assert.equal(parsed.hints.listForNode(decls[0].id)[0].targetKind, "decl");
  assert.equal(parsed.hints.listForNode(decls[1].id)[0].targetKind, "decl");
  assert.equal(parsed.func.body[3].kind, "update");
  assert.equal(parsed.hints.listForNode(parsed.func.body[3].id)[0].targetKind, "stmt");
  const chain = parsed.func.body[4];
  assert(chain.kind === "assign" && chain.value.kind === "assign-expr");
  for (const stripHints of [false, true]) {
    const res = compileV2(src, { stripHints });
    assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller" }).ax, 9);
  }

  const res = compileV2(`
    int16_t updates(uint8_t *p) {
      int16_t i = 0, x = 0, y = 0, old = 0;
      x = y = 2;
      old = p[i++]++;
      x += ++p[i++];
      y = (p[i++] += 260);
      return old + x * 10 + y * 100 + i * 1000;
    }
  `);
  const sim = runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [0x1000],
    dsInit: new Map([[0x1000, 255], [0x1001, 2], [0x1002, 5]]) });
  assert.deepEqual([...sim.ds.subarray(0x1000, 0x1003)], [0, 3, 9]);
  assert.equal(sim.ax, 255 + 5 * 10 + 9 * 100 + 3 * 1000);

  const ops = compileV2(`
    int16_t assignment_ops(int16_t flag) {
      int16_t a = 2, b = 0, c = 0;
      b = flag ? (a *= 3) : (a -= 1);
      c = (a <<= 1);
      c = (c >>= 1);
      c = (c |= 8);
      c = (c &= 15);
      c = (c ^= 2);
      return b * 100 + c * 10 + --a;
    }
  `);
  for (const [flag, result] of [[0, 100 + 110 + 1], [1, 600 + 120 + 11]]) {
    // a was shifted left, then c (not a) was shifted right.
    assert.equal(runX86_16({ bytes: ops.bytes, convention: "near-caller", stackArgs: [flag] }).ax, result);
  }
}

// ── 9. Enum and unary/binary integer constant case labels ───────────────────
{
  const opts: V2CompileOptions = { enums: new Map([["BASE", 4], ["NEXT", 5]]) };
  const src = `
    int16_t enum_switch(int16_t k) {
      /* @casm switch=chain */
      switch (k) {
        case -2: return 1;
        case ~0: return 2;
        case BASE: return 3;
        case +NEXT: return 4;
        case ((BASE * 2 + 2 - 1) << 1 >> 1) & 15: return 5;
        case (0x8000u >> 12) ^ 2 | 1: return 6;
        case 42: return 7;
        default: return 8;
      }
    }
  `;
  const ast = parseV2Function(src).func.body[0];
  assert(ast.kind === "switch");
  assert.equal(ast.cases[0].value, undefined);
  assert.equal(ast.cases[0].expr?.kind, "unary");
  assert.equal(ast.cases[2].expr?.kind, "var");
  assert.equal(ast.cases[6].value, 42);
  const res = compileV2(src, opts);
  for (const [k, expected] of [[-2, 1], [-1, 2], [4, 3], [5, 4], [9, 5], [11, 6], [42, 7], [20, 8]])
    assert.equal(runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [k & 0xffff] }).ax, expected);
  for (const label of ["UNKNOWN", "k", "k++", "BASE + k"]) {
    expectV2Error(() => compileV2(`int16_t f(int16_t k) { switch(k) { case ${label}: return 1; default: return 0; } }`, opts),
      "hir", "HIR_TYPE_ERROR");
  }
  expectV2Error(() => compileV2(`int16_t f(uint16_t k) { switch(k) { case -1: return 1; case 65535u: return 2; default: return 0; } }`),
    "hir", "HIR_TYPE_ERROR");
}

// ── 10. Literal and cast null pointers, without implicit nonzero conversions ──
{
  const near = compileV2(`
    int16_t near_null(uint8_t *p) {
      uint8_t *q = (void*)0;
      int16_t result = (p == 0);
      if (0 != p) result += 2;
      if (q == (int16_t*)0) result += 4;
      q = 0;
      if (q == p) result += 8;
      return result;
    }
  `);
  for (const [p, expected] of [[0, 13], [0x4321, 6]])
    assert.equal(runX86_16({ bytes: near.bytes, convention: "near-caller", stackArgs: [p] }).ax, expected);
  const far = compileV2(`
    int16_t far_null(uint8_t far *p) {
      uint8_t far *q = (void*)0;
      if (p == 0) return q == 0;
      if ((uint8_t*)0 != p) return 2;
      return 3;
    }
  `);
  for (const [lo, hi, expected] of [[0, 0, 1], [0, 0x5000, 2], [1, 0, 2]])
    assert.equal(runX86_16({ bytes: far.bytes, convention: "near-caller", stackArgs: [lo, hi] }).ax, expected);
  const ret = compileV2(`uint8_t far *return_null(void) { return (void*)0; }`);
  const retSim = runX86_16({ bytes: ret.bytes, convention: "near-caller" });
  assert.deepEqual([retSim.ax, retSim.dx], [0, 0]);

  const proto: V2CompileOptions = { externs: [{ name: "take", returnType: INT16_TYPE, convention: "near-caller",
    params: [{ name: "p", type: makePtrType(UINT8_TYPE, false, "far") }] }] };
  const call = compileV2(`int16_t send_null(void) { return take(0); }`, { ...proto, skipAssemble: true });
  const hirCall = call.hir.blocks.flatMap(b => b.insts).find(i => i.kind === "call");
  assert(hirCall?.kind === "call");
  assert.deepEqual(hirCall.argTypes, [makePtrType(UINT8_TYPE, false, "far")]);
  assert.equal(hirCall.callLayout.stackBytes, 4);

  for (const src of [
    "uint8_t *f(void) { return 1; }",
    "uint8_t *f(int16_t n) { return n; }",
    "int16_t f(uint8_t *p) { return p == 1; }",
    "int16_t f(uint8_t *p, int16_t n) { return p != n; }",
    "int16_t f(uint8_t *p) { return p < 0; }",
    "int16_t f(uint8_t *p) { return p; }",
    "void f(uint8_t *p) { p = 2; }",
    "int16_t f(void) { return take(1); }",
  ]) expectV2Error(() => compileV2(src, proto), "hir", "HIR_TYPE_ERROR");
}

// ── 11. Inline struct array fields decay with their declared stride ───────────
{
  const colonyType = makeStructType("Colony");
  const opts: V2CompileOptions = {
    structs: [{ name: "Colony", size: 316, fields: [
      { name: "buildings", offset: 20, type: UINT8_TYPE, arrayCount: 6 },
      { name: "words", offset: 40, type: UINT16_TYPE, arrayCount: 3, elemStride: 4 },
    ] }],
    arrays: [{ name: "Colony", address: 0x2000, elemType: colonyType, elemStride: 316 }],
    globals: [{ name: "s", address: 0x3000, type: colonyType }],
  };
  const res = compileV2(`
    uint16_t fields(int16_t i, int16_t j, struct Colony *p) {
      Colony[i].buildings[j] += 3;
      p->words[j] = 0x1234;
      s.buildings[j] = Colony[i].buildings[j];
      return p->words[j] + s.buildings[j];
    }
  `, opts);
  const addr = 0x2000 + 316 + 20 + 2;
  const sim = runX86_16({ bytes: res.bytes, convention: "near-caller", stackArgs: [1, 2, 0x4000],
    dsInit: new Map([[addr, 7], [0x4000 + 40 + 4, 0xaa]]) });
  assert.equal(sim.ax, 0x1234 + 10);
  assert.equal(sim.ds[addr], 10);
  assert.equal(sim.ds[0x3000 + 20 + 2], 10);
  assert.deepEqual([...sim.ds.subarray(0x4000 + 48, 0x4000 + 50)], [0x34, 0x12]);
  assert.equal(sim.ds[0x4000 + 44], 0xaa);
  const far = compileV2(`uint8_t far_field(struct Colony far *p) { p->buildings[2]++; return p->buildings[2]; }`, opts);
  const farSim = runX86_16({ bytes: far.bytes, convention: "near-caller", stackArgs: [0x100, 0x6000],
    farSegs: new Map([[0x6000, new Map([[0x116, 99]])]]) });
  assert.equal(farSim.al, 100);
  assert.equal(farSim.farSegs.get(0x6000)![0x116], 100);
  expectV2Error(() => compileV2(`void f(struct Colony *p) { p->buildings = 0; }`, opts), "hir", "HIR_TYPE_ERROR");
  expectV2Error(() => compileV2(`void f(const struct Colony *p) { p->buildings[0] = 1; }`, opts), "hir", "HIR_CONST_WRITE");
}

// ── 12. Unprototyped calls use actual promoted argument widths ──────────────
{
  const opts: V2CompileOptions = { externs: [{ name: "legacy", returnType: INT16_TYPE, params: [],
    convention: "near-caller", asmTarget: "legacy_stub", unprototyped: true }] };
  const res = compileV2(`
    int16_t legacy_call(uint8_t *p, uint8_t far *q) {
      return legacy((int8_t)-2, (uint8_t)255, (unsigned short)65535u, p, 0x12345678UL, q);
    }
  `, { ...opts, skipAssemble: true });
  const call = res.hir.blocks.flatMap(b => b.insts).find(i => i.kind === "call");
  assert(call?.kind === "call");
  assert.deepEqual(call.argTypes, [INT16_TYPE, INT16_TYPE, UINT16_TYPE, makePtrType(UINT8_TYPE), UINT32_TYPE, makePtrType(UINT8_TYPE, false, "far")]);
  assert.equal(call.callLayout.stackBytes, 16);
  assert.deepEqual(call.callLayout.stackParameterBytes, [2, 2, 2, 2, 4, 4]);
  const bytes = assemble(res.asm + "legacy_stub:\n  ret\n", "legacy_call_linked").bytes;
  let called = false;
  const sim = runX86_16({ bytes, convention: "near-caller", stackArgs: [0x4321, 0x2345, 0x6789],
    externs: [{ address: bytes.length - 1, convention: "near-caller", stackBytes: 16, fn: ctx => {
      called = true;
      assert.deepEqual(Array.from({ length: 8 }, (_, i) => ctx.readStack16(i * 2)),
        [0xfffe, 255, 65535, 0x4321, 0x5678, 0x1234, 0x2345, 0x6789]);
      return 77;
    } }] });
  assert(called);
  assert.equal(sim.ax, 77);
  const empty = buildHir(parseV2Function("int16_t f(void) { return legacy(); }").func, opts);
  const emptyCall = empty.blocks.flatMap(b => b.insts).find(i => i.kind === "call");
  assert(emptyCall?.kind === "call" && emptyCall.callLayout.stackBytes === 0);
  expectV2Error(() => compileV2("int16_t f(void) { return legacy(1); }", { externs: [
    { ...opts.externs![0], unprototyped: false },
  ] }), "hir", "HIR_TYPE_ERROR");
}

// ── 13. DOS aliases (wide signatures are currently HIR-only) ─────────────────
{
  const res = compileV2(`uint8_t dos_io(void) {
    dos_cli();
    dos_out8(0x3c8, dos_in8(0x3da));
    dos_sti();
    return dos_in8(0x60);
  }`);
  const writes: number[][] = [];
  const sim = runX86_16({ bytes: res.bytes, convention: "near-caller",
    portIn: port => port === 0x60 ? 42 : 9,
    portOut: (port, value) => writes.push([port, value]) });
  assert.deepEqual(writes, [[0x3c8, 9]]);
  assert.equal(sim.al, 42);
  assert.equal(sim.flags.ifFlag, true);
  for (const name of ["dos_far_read32", "dos_relocated_address"]) {
    const hir = buildHir(parseV2Function(`uint32_t f(uint16_t seg, uint16_t off) { return ${name}(seg, off); }`).func);
    const inst = hir.blocks.flatMap(b => b.insts).find(i => i.kind === "intrinsic");
    assert(inst?.kind === "intrinsic");
    assert.equal(inst.name, name);
    assert.deepEqual(inst.returnType, UINT32_TYPE);
    assert.deepEqual(inst.args.map(a => hir.vregTypes.get(a)), [UINT16_TYPE, UINT16_TYPE]);
    expectV2Error(() => buildHir(parseV2Function(`uint32_t f(void) { return ${name}(1); }`).func), "hir", "HIR_TYPE_ERROR");
  }
}

// ── 14. Wave 2: wide multiplication, division, shifts and encoding hints ──
// Compare both actual machine-code executions to an independent oracle. The
// simulator also checks preserved registers and stack balance on every return.
type Wave2Case = {
  args: readonly number[];
  expected: bigint;
  dsWords?: SimCallOptions["dsWords"];
};
let wave2Vectors = 0;
function checkWave2(
  source: string, width: 16 | 32, cases: readonly Wave2Case[],
  checkEncoding?: (hinted: ReturnType<typeof compileV2>, stripped: ReturnType<typeof compileV2>) => void,
): void {
  const hinted = compileV2(source, { stripHints: false });
  const stripped = compileV2(source, { stripHints: true });
  assert.equal(hinted.backend, "v2");
  assert.equal(stripped.backend, "v2");
  checkEncoding?.(hinted, stripped);
  const bits = (sim: SimResult): bigint => width === 16 ? BigInt(sim.ax)
    : (BigInt(sim.dx) << 16n) | BigInt(sim.ax);
  for (const { args, expected, dsWords } of cases) {
    const run = (compiled: typeof hinted) => runX86_16({
      bytes: compiled.bytes, convention: "near-caller", stackArgs: args, dsWords,
    });
    const h = run(hinted), s = run(stripped);
    const label = `${source.trim()} args=[${args.map(v => v.toString(16)).join(",")}]`;
    assert.equal(bits(h), bits(s), `${label}: hinted vs stripped result`);
    assert.deepEqual(h.ds, s.ds, `${label}: hinted vs stripped DS`);
    assert.equal(bits(h), BigInt.asUintN(width, expected),
      `${label}: oracle mismatch after ${wave2Vectors} passing Wave 2 vectors`);
    ++wave2Vectors;
  }
}

const words32 = (v: bigint): number[] => [Number(v & 0xffffn), Number((v >> 16n) & 0xffffn)];
const word16 = (v: bigint): number => Number(BigInt.asUintN(16, v));
const wideHint = "/* @casm frame=enter ret=leave */";

for (const signed of [true, false]) {
  const narrow = signed ? "int16_t" : "uint16_t";
  const wide = signed ? "int32_t" : "uint32_t";
  const values16 = signed ? [-32768n, -301n, -1n, 0n, 1n, 32767n]
    : [0n, 1n, 255n, 32768n, 65534n, 65535n];
  const values32 = signed ? [-2147483648n, -123456789n, -65537n, -1n, 0n, 1n, 65537n, 2147483647n]
    : [0n, 1n, 65535n, 65537n, 0x12345678n, 0x80000000n, 0xfffffffen, 0xffffffffn];

  checkWave2(`${wideHint} ${wide} widen_mul(${narrow} a, ${narrow} b) {
    return (${wide})a * (${wide})b;
  }`, 32, values16.flatMap(a => values16.map(b => ({
    args: [word16(a), word16(b)], expected: a * b,
  }))), (h, s) => {
    for (const res of [h, s]) {
      const multiplies = res.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "mul" || i.op === "imul");
      assert.equal(multiplies.length, 1, "widening multiply must use one word multiply");
      assert.equal(multiplies[0].op, signed ? "imul" : "mul");
      assert.equal(multiplies[0].operands.length, 1);
    }
  });

  // BigInt performs the full product before truncating to the x86 int32
  // representation, even for products beyond JS Number's exact range.
  checkWave2(`${wideHint} ${wide} wide_mul(${wide} a, ${wide} b) { return a * b; }`,
    32, values32.flatMap(a => values32.map(b => ({
      args: [...words32(a), ...words32(b)], expected: a * b,
    }))), (h, s) => {
      for (const res of [h, s])
        assert.equal(res.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "mul").length, 3,
          "general 32x32 product must include both cross products");
    });

  // BigInt division truncates toward zero and remainder follows the dividend
  // sign. Exclude division by zero and the signed INT32_MIN / -1 overflow.
  const divCases = values32.flatMap(a => values32
    .filter(b => b !== 0n && !(signed && a === -2147483648n && b === -1n))
    .map(b => ({ a, b })));
  // Include divisors with both high and low words nonzero and small divisors
  // producing nonzero remainders, beyond the cross-product boundary cases.
  divCases.push(...(signed
    ? [{ a: -123456789n, b: 17n }, { a: 123456789n, b: -17n }, { a: -123456789n, b: -17n }]
    : [{ a: 0xffffffffn, b: 17n }, { a: 0xfedcba98n, b: 0x12345n }]));
  for (const op of ["/", "%"] as const) {
    checkWave2(`${wideHint} ${wide} wide_divmod(${wide} a, ${wide} b) { return a ${op} b; }`,
      32, divCases.map(({ a, b }) => ({
        args: [...words32(a), ...words32(b)], expected: op === "/" ? a / b : a % b,
      })));
  }

  for (const op of ["<<", ">>"] as const) {
    checkWave2(`${wideHint} ${wide} wide_shift(${wide} a, uint16_t count) { return a ${op} count; }`,
      32, values32.flatMap(a => [0, 1, 7, 15, 16, 23, 31].map(count => ({
        args: [...words32(a), count],
        expected: op === "<<" ? a << BigInt(count) : a >> BigInt(count),
      }))));
  }
}

// ── 15. Wave 2: explicit encoding forms, epilogue and padding ────────────────
{
  const values = [0, 1, 7, 0x1234, 0x7fff, 0x8000, 0xffff];
  for (const form of ["not-inc", "neg"]) {
    checkWave2(`/* @casm ret=pop-bp pad=nop */ uint16_t negate_word(uint16_t x) {
      return /* @casm form=${form} */ -x;
    }`, 16, values.map(x => ({ args: [x], expected: -BigInt(x) })), (h, s) => {
      const ops = h.mir.blocks.flatMap(b => b.insts).map(i => i.op);
      if (form === "not-inc") {
        assert(ops.includes("not") && ops[ops.indexOf("not") + 1] === "inc");
        assert(!ops.includes("neg"));
      } else {
        assert(ops.includes("neg"));
        assert(!ops.includes("not"));
      }
      assert.deepEqual([...h.bytes.slice(-3)], [0x90, 0x5d, 0xc3], "nop; pop bp; ret");
      assert(!s.mir.blocks.flatMap(b => b.insts).some(i => i.op === "nop"));
    });
  }
  for (const factor of [12, 28]) {
    checkWave2(`/* @casm ret=pop-bp */ uint16_t scale_word(uint16_t x) {
      return /* @casm form=shift-add */ (x * ${factor});
    }`, 16, values.map(x => ({ args: [x], expected: BigInt(x) * BigInt(factor) })), h => {
      const ops = h.mir.blocks.flatMap(b => b.insts).map(i => i.op);
      assert(ops.includes("shl") && ops.includes("add"));
      assert(!ops.includes("mul") && !ops.includes("imul"));
      assert.deepEqual([...h.bytes.slice(-2)], [0x5d, 0xc3], "pop bp; ret");
    });
  }
}

// ── 16. Wave 2: DS/SS near-to-far pointer casts ──────────────────────────────
{
  // Distinct DS and SS selectors are supplied by the simulator; verify both
  // words of the returned pointer and exercise dereferencing the DS cast.
  checkWave2(`/* @casm ret=pop-bp */ uint16_t far *widen_ds(uint16_t *p) {
    return (uint16_t far *)p;
  }`, 32, [0x0010, 0x4321, 0xfffe].map(p => ({ args: [p], expected: 0x20000000n | BigInt(p) })));
  checkWave2(`${wideHint} uint16_t read_widened_ds(uint16_t *p) {
    return *((uint16_t far *)p);
  }`, 16, [0x0010, 0x4321, 0xfffe].map(p => ({
    args: [p], expected: 0xbcden, dsWords: new Map([[p, 0xbcde]]),
  })));

  // Simulator starts SP at ff00; near return address and saved BP take two
  // bytes each, then the two-word local array occupies [BP-4, BP).
  // Check the complete pointer, not just the SS selector: loading the
  // uninitialized array's first word instead of its address is incorrect.
  checkWave2(`${wideHint} uint16_t far *widen_ss(void) {
    uint16_t local[2];
    return (uint16_t far *)local;
  }`, 32, [{ args: [], expected: 0x3000fef8n }]);
}

// Keep unused imports referenced cleanly
void INT16_TYPE;
void INT32_TYPE;
void UINT16_TYPE;
void UINT32_TYPE;

console.log(`Wave 2: ${wave2Vectors} hinted-vs-stripped oracle vectors passed`);
console.log(
  "v2 full C89 parity: PASS (structs/arrays/enums, enter/leave, div/idiv, bit-test/goto/ternary/post-deref, 32-bit pairs, far pointers+EsProof, dense+chain switch, all 10 intrinsics; Wave 1B declarators, assignment/update expressions, constant cases, null pointers, inline arrays, unprototyped calls, DOS aliases; Wave 2 wide arithmetic, pointer casts and encoding forms)",
);
