// Tests for compiler bug fixes and idioms unlocked while graduating ovl_29:
// - dos_int_ax(vector, ax) typed AX-only BIOS/DOS interrupt intrinsic
// - stack-array indexed comparison folding (`cmp byte [bp+si-N], imm`)
// - stack-array register arguments (`lea reg, [bp-N]` instead of `mov`)
// - prologue spilled-register reuse in memory stores, pushes, and compares
// - order=rtl nested zero-arg calls (16-bit and 32-bit) & wide null tests
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { INT16_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE, VOID_TYPE, makePtrType, type V2ExternFuncDecl } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed = 0;
let vectors = 0;
function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log("  PASS " + name);
}

const farTarget = { seg: 0x0c28, off: 0x0100 };

test("dos_int_ax emits AX-only setup and verified interrupt instruction", () => {
  const f = compileV2("uint16_t f(void) { return dos_int_ax(0x10, 3); }", { defaultRegDir: "r" });
  assert.match(f.asm, /mov\s+ax,\s*3/, f.asm);
  assert.match(f.asm, /int\s+0x10|int\s+16/, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+(?:bx|cx|dx),/, f.asm);
  const intInst = f.mir.blocks.flatMap(b => b.insts).find(i => i.op === "int")!;
  assert.equal(intInst.dosService, "int10-ax");
  assert.throws(() => compileV2("uint16_t f(void) { return dos_int_ax(0x80, 3); }", { defaultRegDir: "r" }), /literal interrupt vector/);
  assert.throws(() => compileV2("uint16_t f(void) { return dos_int_ax(0x10); }", { defaultRegDir: "r" }), /wrong number of arguments/);

  vectors++;
  const sim = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    interrupts: {
      0x10: (regs) => {
        assert.equal(regs.ax, 3);
        return 0x0042;
      },
    },
  });
  assert.equal(sim.ax, 0x0042);
});

test("folds stack-array indexed comparison into SS:[bp+si-disp] and simulates accurately", () => {
  const f = compileV2(
    `/* @casm save=si */
     int16_t f(int16_t idx, int8_t val) {
       int8_t buf[8];
       buf[0] = 10;
       buf[1] = val;
       /* @casm loc=si */ int16_t i = idx;
       if (buf[i] >= 32) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+byte\s+\[bp\+si-\d+\],\s*32/, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+bx,\s*\[bp-\d+\]/, f.asm);

  for (const [idx, val, expected] of [
    [0, 50, 0],
    [1, 31, 0],
    [1, 32, 1],
    [1, 127, 1],
    [1, -1, 0],
    [1, -128, 0],
  ] as const) {
    vectors++;
    const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [idx, val & 0xff] });
    assert.equal(res.ax, expected, `buf[${idx}]=${val}`);
  }
});

test("loads local stack arrays into register arguments with LEA, not MOV", () => {
  const callee: V2ExternFuncDecl = {
    name: "sink",
    params: [
      { name: "a", type: makePtrType(UINT8_TYPE, false, "ds") },
      { name: "b", type: makePtrType(UINT8_TYPE, false, "ds") },
    ],
    returnType: VOID_TYPE,
    regArgs: ["bx", "dx"],
    convention: "far-caller",
    farTarget,
  };
  const f = compileV2(
    `void f(void) {
      uint8_t left[8];
      uint8_t right[8];
      sink(left, right);
    }`,
    { defaultRegDir: "r", externs: [callee] },
  );
  assert.match(f.asm, /lea\s+bx,\s*\[bp-\d+\]/, f.asm);
  assert.match(f.asm, /lea\s+dx,\s*\[bp-\d+\]/, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+(?:bx|dx),\s*\[bp-\d+\]/, f.asm);
});

test("order=rtl evaluates nested zero-arg 16-bit and 32-bit calls after trailing pure stack args", () => {
  const probe16: V2ExternFuncDecl = {
    name: "probe16",
    params: [],
    returnType: UINT16_TYPE,
    convention: "far-caller",
    farTarget,
  };
  const probe32: V2ExternFuncDecl = {
    name: "probe32",
    params: [],
    returnType: UINT32_TYPE,
    convention: "far-caller",
    farTarget,
  };
  const fmt: V2ExternFuncDecl = {
    name: "fmt16",
    params: [{ name: "v", type: UINT16_TYPE }, { name: "r", type: INT16_TYPE }],
    returnType: VOID_TYPE,
    convention: "far-caller",
    farTarget: { seg: 0x0d1d, off: 0x08fa },
  };
  const report: V2ExternFuncDecl = {
    name: "report32",
    params: [{ name: "code", type: INT16_TYPE }, { name: "mem", type: UINT32_TYPE }, { name: "buf", type: makePtrType(UINT8_TYPE, false, "ds") }],
    returnType: VOID_TYPE,
    convention: "far-callee",
    farTarget: { seg: 0x0c28, off: 0x0200 },
  };

  const f16 = compileV2(
    `void f(void) { (/* @casm form=far order=rtl */ fmt16(probe16(), 10)); }`,
    { defaultRegDir: "r", externs: [probe16, fmt] },
  );
  const pushIdx16 = f16.asm.indexOf("push byte 10");
  const callIdx16 = f16.asm.indexOf("call word 0xC28 : word 0x100");
  assert(pushIdx16 >= 0 && callIdx16 > pushIdx16, f16.asm);

  const f32 = compileV2(
    `void f(int16_t code) {
      uint8_t buf[8];
      (/* @casm order=rtl */ report32(code, probe32(), buf));
    }`,
    { defaultRegDir: "r", externs: [probe32, report] },
  );
  const leaIdx = f32.asm.indexOf("lea ax, [bp-8]");
  const callIdx32 = f32.asm.indexOf("call word 0xC28 : word 0x100");
  assert(leaIdx >= 0 && callIdx32 > leaIdx, f32.asm);
});

test("order=rtl on wide global null check loads high word first", () => {
  const f = compileV2(
    `int16_t f(void) {
      if (/* @casm order=rtl */ g_wide != 0) return 1;
      return 0;
    }`,
    { defaultRegDir: "r", globals: [{ name: "g_wide", address: 0x2472, type: UINT32_TYPE }] },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[9332\]\s*\n\s*or\s+ax,\s*\[9330\]/, f.asm);
});

console.log(`ovl_29 compiler feature tests: ${passed} passed, ${vectors} sim vectors, 0 failed`);
