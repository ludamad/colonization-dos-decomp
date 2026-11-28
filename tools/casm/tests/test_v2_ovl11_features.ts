// Tests for compiler features unlocked while graduating ovl_11:
// - Direct byte-load-into-target-register-low-lane folding & same-block
//   proven-zero high-byte elision (elidableZextHighZeros)
// - order=rtl nested calls with pure arguments
// - add(imm, base_reg) + load-ind/store-ind folding into [base+disp]
// - order=rtl local-var slicing, deferred `mov si/di, reg` save-before-call,
//   and trailing direct `push word [base+disp]` in multi-instruction RTL slices
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { INT16_TYPE, UINT8_TYPE, VOID_TYPE, makePtrType, type V2ExternFuncDecl } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed = 0;
let vectors = 0;
function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log("  PASS " + name);
}

const farTargetA = { seg: 0x181f, off: 0x030c };
const farTargetB = { seg: 0x181f, off: 0x035c };

test("folds byte zext into CX low lane and elides redundant high-byte clear", () => {
  const f = compileV2(
    `int16_t f(uint8_t *p) {
       /* @casm loc=bx */ uint8_t *ptr = p;
       /* @casm loc=ax */ int16_t acc = 10;
       /* @casm loc=cx */ int16_t term = ptr[2];
       acc += term;
       term = ptr[5];
       acc += term;
       return acc;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov\s+cl,\s*\[bx\+2\]/, f.asm);
  assert.match(f.asm, /mov\s+cl,\s*\[bx\+5\]/, f.asm);
  const subChMatches = f.asm.match(/sub(?:\.r)?\s+ch,\s*ch/g) ?? [];
  assert.equal(subChMatches.length, 1, `expected single sub ch, ch, got ${subChMatches.length}:\n${f.asm}`);

  vectors++;
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x100],
    dsInit: new Map([[0x102, 0x7f], [0x105, 0xfe]]),
  });
  assert.equal(res.ax, (10 + 0x7f + 0xfe) & 0xffff);
});

test("order=rtl evaluates nested calls with pure args after trailing stack args", () => {
  const getWord: V2ExternFuncDecl = {
    name: "get_word",
    params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT16_TYPE }],
    returnType: INT16_TYPE,
    convention: "far-caller",
    farTarget: farTargetA,
  };
  const clamp: V2ExternFuncDecl = {
    name: "clamp",
    params: [{ name: "v", type: INT16_TYPE }, { name: "lo", type: INT16_TYPE }, { name: "hi", type: INT16_TYPE }],
    returnType: INT16_TYPE,
    convention: "far-caller",
    farTarget: farTargetB,
  };
  const f = compileV2(
    `int16_t f(int16_t a, int16_t b) {
       return (/* @casm form=far order=rtl */ clamp(/* @casm form=far */ get_word(a, b), 0, 100));
     }`,
    { defaultRegDir: "r", externs: [getWord, clamp] },
  );
  const push100 = f.asm.indexOf("push byte 100");
  const push0 = f.asm.indexOf("push byte 0");
  const callGet = f.asm.indexOf("call word 0x181F : word 0x30C");
  const callClamp = f.asm.indexOf("call word 0x181F : word 0x35C");
  assert(push100 >= 0 && push0 > push100 && callGet > push0 && callClamp > callGet, f.asm);
});

test("folds add(imm, base_reg) + indirect load/store into [base+disp]", () => {
  const f = compileV2(
    `int16_t f(int16_t idx, int16_t delta) {
       /* @casm loc=bx */ int16_t off = idx << 1;
       /* @casm loc=ax */ int16_t val = *(int16_t *)((uint8_t *)table + off) + delta;
       *(int16_t *)((uint8_t *)table + off) = val;
       return val;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "table", address: 0x0200, elemType: INT16_TYPE, elemStride: 2 }],
    },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[bx\+512\]/, f.asm);
  assert.match(f.asm, /mov\s+\[bx\+512\],\s*ax/, f.asm);

  vectors++;
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [3, 12],
    dsWords: new Map([[0x206, 288]]),
  });
  assert.equal(res.ax, 300);
  assert.equal(res.ds[0x206] | (res.ds[0x207] << 8), 300);
});

test("order=rtl slices local offset computation, defers mov si, bx, and folds trailing push [bx+disp]", () => {
  const clamp: V2ExternFuncDecl = {
    name: "clamp",
    params: [{ name: "v", type: INT16_TYPE }, { name: "lo", type: INT16_TYPE }, { name: "hi", type: INT16_TYPE }],
    returnType: INT16_TYPE,
    convention: "far-caller",
    farTarget: farTargetB,
  };
  const f1 = compileV2(
    `/* @casm save=si */
     void f(int16_t idx, int16_t delta) {
       /* @casm loc=bx */ int16_t off = idx;
       off <<= 1;
       /* @casm loc=si */ int16_t saved = off;
       /* @casm loc=ax */ int16_t res = (/* @casm form=far order=rtl */ clamp(
         *(int16_t *)((uint8_t *)table + off) + delta, 0, 100));
       *(int16_t *)((uint8_t *)table + saved) = res;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "table", address: 0x0200, elemType: INT16_TYPE, elemStride: 2 }],
      externs: [clamp],
    },
  );
  const push100 = f1.asm.indexOf("push byte 100");
  const loadIdx = f1.asm.indexOf("mov ax, [bx+512]");
  const pushAx = f1.asm.indexOf("push ax");
  const movSiBx = f1.asm.search(/mov(?:\.r)?\s+si,\s*bx/);
  const callIdx = f1.asm.indexOf("call word 0x181F : word 0x35C");
  assert(push100 >= 0 && loadIdx > push100 && pushAx > loadIdx && movSiBx > pushAx && callIdx > movSiBx, f1.asm);

  const sink: V2ExternFuncDecl = {
    name: "sink",
    params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT16_TYPE }],
    returnType: VOID_TYPE,
    convention: "far-caller",
    farTarget: farTargetA,
  };
  const f2 = compileV2(
    `void f(int16_t a, int16_t idx) {
       /* @casm loc=bx */ int16_t off = idx;
       off <<= 1;
       (/* @casm form=far order=rtl */ sink(a, ((int16_t *)off)[16]));
     }`,
    { defaultRegDir: "r", externs: [sink] },
  );
  assert.match(f2.asm, /push\s+word\s+\[bx\+32\]/, f2.asm);
});

test("fixes stack-array RMW (`arr[i] += v`) into SS:[bp+si-disp] and simulates accurately", () => {
  const f = compileV2(
    `/* @casm save=si */
     int16_t f(int16_t idx, int16_t delta) {
       int16_t totals[4];
       totals[0] = 10;
       totals[1] = 20;
       totals[2] = 30;
       totals[3] = 40;
       /* @casm loc=si */ int16_t i = idx;
       /* @casm loc=ax */ int16_t d = delta;
       totals[i] += d;
       return totals[i];
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /add\s+\[bp\+si-\d+\],\s*ax/, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+bx,\s*\[bp-\d+\]/, f.asm);

  for (const [idx, delta, expected] of [
    [0, 5, 15],
    [1, -7, 13],
    [2, 100, 130],
    [3, -40, 0],
  ] as const) {
    vectors++;
    const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [idx, delta & 0xffff] });
    assert.equal(res.ax, expected, `totals[${idx}]+=${delta}`);
  }
});

test("folds promoted 8-bit bitnot, self-base byte zext, and trunc-mask-zext", () => {
  const fNot = compileV2(
    `int16_t f(int8_t *p, int16_t i) {
       /* @casm loc=bx */ int8_t *ptr = p;
       /* @casm loc=al */ int8_t inv = ~ptr[0];
       /* @casm loc=ax */ int16_t out = inv;
       /* @casm form=inc */ ++out;
       return out;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(fNot.asm, /not\s+al\s*\n\s*cbw\s*\n\s*inc\s+ax/, fNot.asm);
  for (const [byteVal, expected] of [
    [0xff, 1],
    [0xfe, 2],
    [0x80, 128],
    [0x00, 0],
    [0x05, (-5) & 0xffff],
  ] as const) {
    vectors++;
    const res = runX86_16({
      bytes: fNot.bytes,
      convention: "near-caller",
      stackArgs: [0x100, 0],
      dsInit: new Map([[0x100, byteVal]]),
    });
    assert.equal(res.ax, expected, `abs(${byteVal})`);
  }

  const fSelfBase = compileV2(
    `int16_t f(int16_t idx) {
       /* @casm loc=bx */ int16_t off = idx;
       /* @casm loc=bx */ int16_t val = table[off];
       return val;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "table", address: 0x0200, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(fSelfBase.asm, /mov\s+bl,\s*\[bx\+512\]\s*\n\s*sub(?:\.r)?\s+bh,\s*bh/, fSelfBase.asm);

  const fMask = compileV2(
    `int16_t f(int16_t mission) {
       /* @casm loc=cx */ int16_t n = (uint8_t)mission & 15;
       return n;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(fMask.asm, /mov\s+cl,\s*\[bp\+4\]\s*\n\s*and\s+cx,\s*15/, fMask.asm);
  vectors++;
  const maskRes = runX86_16({ bytes: fMask.bytes, convention: "near-caller", stackArgs: [0x5a37] });
  assert.equal(maskRes.ax, 7);
});

console.log(`v2 ovl_11 features: ${passed} suites, ${vectors} sim vectors passed`);
