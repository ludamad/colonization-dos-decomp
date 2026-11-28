// Isolated regression tests for Category B: Selector soundness & fold safety
// (docs/casm_v2_compiler_audit.md — Backend C4, C5, C6, C9, C10, C11, H15-H17, M18-M21).
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT16_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE, INT32_TYPE, VOID_TYPE,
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

// B1 (Backend C4): memoryFolds 2-use wide-compare load when reusedWideFlags fails (mem-mem / load-ind)
test("B1: 32-bit wide relational compare on pointer and global-vs-stack operand", () => {
  const f1 = compileV2(
    `int16_t f(int32_t *p, int32_t x) { return (*p < x) ? 1 : 0; }`,
    { defaultRegDir: "r" },
  );
  for (const [pv, xv, exp] of [
    [0x00010002, 0x00010005, 1],
    [0x00010005, 0x00010002, 0],
    [0x00010005, 0x00020000, 1],
    [0x00020000, 0x0001ffff, 0],
  ]) {
    const r = runX86_16({
      bytes: f1.bytes,
      convention: "near-caller",
      stackArgs: [0x0200, xv & 0xffff, (xv >>> 16) & 0xffff],
      dsWords: new Map([[0x0200, pv & 0xffff], [0x0202, (pv >>> 16) & 0xffff]]),
    });
    assert.equal(r.ax, exp, f1.asm);
  }

  const f2 = compileV2(
    `int16_t h(int32_t x) { return (g_val < x) ? 1 : 0; }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_val", type: INT32_TYPE, address: 0x0210 }],
    },
  );
  for (const [gv, xv, exp] of [
    [0x00010002, 0x00010005, 1],
    [0x00010005, 0x00010002, 0],
    [-1, 0, 1],
    [0, -1, 0],
  ]) {
    const r = runX86_16({
      bytes: f2.bytes,
      convention: "near-caller",
      stackArgs: [xv & 0xffff, (xv >>> 16) & 0xffff],
      dsWords: new Map([[0x0210, gv & 0xffff], [0x0212, (gv >>> 16) & 0xffff]]),
    });
    assert.equal(r.ax, exp, f2.asm);
  }
});

// B2 (Backend C5): stack-array indexedAddressAdds u===2 unfolded store-ind + 32-bit index clobber
test("B2: stack-array non-RMW compound update arr[i] <<= 2 writes back to [bp+si-N]", () => {
  const f = compileV2(
    `uint16_t f(uint16_t i) {
       uint16_t arr[4];
       arr[0] = 1; arr[1] = 2; arr[2] = 3; arr[3] = 4;
       arr[i] <<= 2;
       return arr[i];
     }`,
    { defaultRegDir: "r" },
  );
  const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [2] });
  assert.equal(res.ax, 12, f.asm);
});

test("B2b: 32-bit stack-array element load does not clobber index reg before high word", () => {
  const f = compileV2(
    `uint32_t g(uint16_t i) {
       uint32_t arr[4];
       arr[0] = 0x11110001UL;
       arr[1] = 0x22220002UL;
       arr[2] = 0x33330003UL;
       arr[3] = 0x44440004UL;
       return arr[i];
     }`,
    { defaultRegDir: "r" },
  );
  for (const [idx, exp] of [[0, 0x11110001], [1, 0x22220002], [2, 0x33330003], [3, 0x44440004]]) {
    const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [idx] });
    assert.equal(((res.dx << 16) | res.ax) >>> 0, exp, `idx=${idx}\n${f.asm}`);
  }
});

// B3 (Backend C6): Missing isStackArrayVal in RTL load-ind and stores/comparisons/returns
test("B3: passing 2+ uint8_t stack-array elements to callee uses [bp-N], not deref of contents", () => {
  const sinkDecl: V2ExternFuncDecl = {
    name: "sink2",
    asmTarget: "0x0040",
    convention: "near-caller",
    params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT16_TYPE }],
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(void) {
       uint8_t arr[8];
       arr[2] = 0x12;
       arr[3] = 0x34;
       return sink2(arr[2], arr[3]);
     }`,
    { defaultRegDir: "r", externs: [sinkDecl] },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    externs: [{
      address: 0x0040,
      convention: "near-caller",
      stackBytes: 4,
      fn: (ctx) => {
        const a = ctx.readStack16(0);
        const b = ctx.readStack16(2);
        return (a * 256 + b) & 0xffff;
      },
    }],
  });
  assert.equal(res.ax, 0x1234, f.asm);
});

test("B3b: stack array address stored to global / compared / returned uses LEA, not contents", () => {
  const f = compileV2(
    `uint16_t f(void) {
       uint8_t buf[8];
       buf[0] = 0xaa;
       buf[1] = 0xbb;
       g_ptr = (uint16_t)buf;
       uint8_t *p = &buf[0];
       if (p != buf) return 0;
       return (uint16_t)buf - g_ptr + 7;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_ptr", type: UINT16_TYPE, address: 0x0220 }],
    },
  );
  const res = runX86_16({ bytes: f.bytes, convention: "near-caller" });
  assert.equal(res.ax, 7, f.asm);
  assert.notEqual(res.ds[0x0220] | (res.ds[0x0221] << 8), 0xbbaa, f.asm);
});

// B4 (Backend C9, C10, C11): foldedFarCompare, deferredRegArgSetup + deferredEsLoadArgs,
// deferredSextRegArgs, explicitEsNeededAtEntry with casm_stosb
test("B4a: global far pointer byte deref with form=cmp-zero does not clobber special fold", () => {
  const f = compileV2(
    `int16_t f(void) {
       return (/* @casm form=cmp-zero */ (*g_fp == 0)) ? 1 : 2;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_fp", type: makePtrType(UINT8_TYPE, false, "far"), address: 0x0230 }],
    },
  );
  const r0 = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    dsWords: new Map([[0x0230, 0x0240], [0x0232, 0x2000], [0x0240, 0x0000]]),
  });
  assert.equal(r0.ax, 1, f.asm);
  const r1 = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    dsWords: new Map([[0x0230, 0x0240], [0x0232, 0x2000], [0x0240, 0x0042]]),
  });
  assert.equal(r1.ax, 2, f.asm);
});

test("B4b: deferredRegArgSetup does not reorder dos_set_es past stack-arg dos_es_load16", () => {
  const calleeDecl: V2ExternFuncDecl = {
    name: "far_mix",
    farTarget: { seg: 0x1000, off: 0x0060 },
    convention: "far-callee",
    regArgs: ["ax"],
    params: [{ name: "a", type: UINT16_TYPE }, { name: "b", type: UINT16_TYPE }],
    returnType: UINT16_TYPE,
  };
  const f = compileV2(
    `uint16_t f(uint16_t seg2, uint16_t si_off, uint16_t bx_off) {
       /* @casm loc=si */ uint16_t s = si_off;
       /* @casm loc=bx */ uint16_t b = bx_off;
       dos_set_es(seg2);
       /* @casm loc=ax */ uint16_t a = dos_es_load16(s);
       return far_mix(a, dos_es_load16(b));
     }`,
    { defaultRegDir: "r", externs: [calleeDecl] },
  );
  assert.match(f.asm, /mov\s+es,[\s\S]*push\s+word\s+\[es:bx\][\s\S]*call/, f.asm);
});

test("B4c: deferredSextRegArgs preserves live local hi variable used after call", () => {
  const calleeDecl: V2ExternFuncDecl = {
    name: "far_w",
    farTarget: { seg: 0x1000, off: 0x0070 },
    convention: "far-callee",
    regArgs: ["ax", "dx"],
    params: [{ name: "lo", type: INT16_TYPE }, { name: "hi", type: INT16_TYPE }, { name: "z", type: INT16_TYPE }],
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t x) {
       int32_t w = (int32_t)x;
       int16_t hi = (int16_t)(w >> 16);
       far_w((int16_t)w, hi, 0);
       return hi;
     }`,
    { defaultRegDir: "r", externs: [calleeDecl] },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0xfffb], // -5
    externs: [{
      address: 0x0070,
      convention: "far-callee",
      stackBytes: 2,
      fn: (ctx) => {
        ctx.regs.ax = 0x1234;
        ctx.regs.dx = 0x5678;
      },
    }],
  });
  assert.equal(res.ax, 0xffff, f.asm);
});

test("B4d: explicitEsNeededAtEntry preserves ES across load-far before casm_stosb", () => {
  const f = compileV2(
    `void f(uint16_t seg, uint8_t far *p, uint16_t dst, int16_t c) {
       dos_clear_direction_flag();
       dos_set_es(seg);
       if (c) {
         uint8_t v = *p;
         casm_stosb(dst, v);
       }
     }`,
    { defaultRegDir: "r" },
  );
  // Must save/restore ES around the far load `*p` so casm_stosb writes to `seg`, not `p`'s segment!
  assert.match(f.asm, /push\s+es[\s\S]*pop\s+es[\s\S]*stosb/, f.asm);
});

// B5 (Backend H15): RTL cachedBase in si/di invalidated by nested call
test("B5: RTL cachedBase in si is invalidated when nested call mutates global pointer", () => {
  const mutDecl: V2ExternFuncDecl = {
    name: "mut_gptr",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: [],
    returnType: INT16_TYPE,
  };
  const sink3Decl: V2ExternFuncDecl = {
    name: "sink3",
    asmTarget: "0x0084",
    convention: "near-caller",
    params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT16_TYPE }, { name: "c", type: INT16_TYPE }],
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(void) {
       return (/* @casm order=rtl */ sink3(g_p[0], mut_gptr(), 0));
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_p", type: makePtrType(INT16_TYPE, false, "ds"), address: 0x0260 }],
      externs: [mutDecl, sink3Decl],
    },
  );
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    dsWords: new Map([
      [0x0260, 0x0300],
      [0x0300, 10], [0x0302, 20],
      [0x0320, 99], [0x0322, 88],
    ]),
    externs: [
      { address: 0x0080, convention: "near-caller", stackBytes: 0, fn: (ctx) => { ctx.writeDs16(0x0260, 0x0320); return 5; } },
      { address: 0x0084, convention: "near-caller", stackBytes: 6, fn: (ctx) => (ctx.readStack16(0) + ctx.readStack16(2) + ctx.readStack16(4)) & 0xffff },
    ],
  });
  assert.equal(res.ax, 99 + 5 + 0, f.asm);
});

console.log(`test_v2_audit_backend_select: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
