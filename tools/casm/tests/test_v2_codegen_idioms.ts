// Isolated tests for Category F: Codegen idioms (Clusters #10, #11, #12, #14, #23)
// - F1: Borrow-to-bool & branchless ternary (mem LHS, sbb+inc, cmc+sbb+and, sbb+and+add)
// - F2: Cross-block elidableZextHighZeros forward dataflow (AH=0 across loops/branches)
// - F3: 2-reg indexed [bx+si+disp] compare & byte-RMW
// - F4: Global far-ptr indexed [es:bx+si+disp]
// - F5: Cross-block SF (jns) & 16-bit shared-flag (cmp; jge; jl) reuse
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { compileCasmV2Tag } from "../lib/v2/casm_bridge.ts";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { localLayout } from "../lib/stack-layout.ts";
import { assemble } from "../lib/assemble.ts";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { selectMir } from "../lib/v2/select.ts";
import { verifyMir } from "../lib/v2/verify.ts";
import { emitAndAssemble } from "../lib/v2/emit.ts";
import {
  INT8_TYPE, INT16_TYPE, INT32_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE, makePtrType, makeStructType, type V2Type,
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

// F1 (Cluster #11): Borrow-to-bool & branchless ternary
test("F1a: mem LHS borrow-to-bool ((uint16_t)x < 1) emits cmp [bp+4], 1; sbb ax, ax; neg ax", () => {
  const f = compileV2(
    `int16_t f(uint16_t x) { return (/* @casm form=imm16 */ x < 1); }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+word\s+\[bp\+4\],\s*(?:word\s+)?1[\s\S]*sbb\.r\s+ax,\s*ax[\s\S]*neg\s+ax/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0] }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [5] }).ax, 0);
});

test("F1b: branchless (-(x >= 1) & K) emits cmp; cmc; sbb; and", () => {
  const f = compileV2(
    `int16_t f(uint16_t x) {
       /* @casm loc=ax */ uint16_t v = x;
       return (-(int16_t)(/* @casm form=imm16 */ v >= 1)) & 0x20;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+ax,\s*1[\s\S]*cmc[\s\S]*sbb\.r\s+ax,\s*ax[\s\S]*and\s+ax,\s*(?:byte\s+)?32/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0] }).ax, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [3] }).ax, 0x20);
});

// F2 (Cluster #10): Cross-block AH=0 zero-extension elision across blocks/loops
test("F2: cross-block elidableZextHighZeros elides redundant sub ah, ah when AH is known 0 on all predecessors", () => {
  const f = compileV2(
    `uint16_t f(uint8_t *arr, uint16_t n) {
       /* @casm loc=ax */ uint16_t v = arr[0];
       /* @casm loc=cx */ uint16_t sum = v;
       /* @casm loc=si */ uint16_t i = 1;
       while (i < n) {
         /* @casm loc=ax */ uint16_t elem = arr[i];
         sum += elem;
         i++;
       }
       return sum;
     }`,
    { defaultRegDir: "r" },
  );
  const subAhMatches = f.asm.match(/sub(?:\.r)?\s+ah,\s*ah/g) ?? [];
  assert.equal(subAhMatches.length, 1, `expected only 1 sub ah, ah (elided inside loop), got ${subAhMatches.length}:\n${f.asm}`);
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x0200, 4],
    dsWords: new Map([[0x0200, 0x0201], [0x0202, 0x0403]]),
  });
  assert.equal(r.ax, 1 + 2 + 3 + 4, f.asm);
});

// F3 (Cluster #12): 2-reg indexed [bx+si+disp] compare & byte-RMW
test("F3: [bx+si+disp] folds directly into cmp byte and or/and/add byte RMW", () => {
  const f = compileV2(
    `uint16_t f(uint8_t *base_arg, uint16_t idx_arg) {
       /* @casm loc=bx */ uint8_t *b = base_arg;
       /* @casm loc=si */ uint16_t i = idx_arg;
       if ((b + i)[4] == 0) {
         (b + i)[4] |= 0x80;
         return 1;
       }
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+byte\s+\[bx\+si\+4\],\s*0/, f.asm);
  assert.match(f.asm, /or\s+byte\s+\[bx\+si\+4\],\s*(?:128|-128)/, f.asm);
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x0200, 2],
    dsWords: new Map([[0x0206, 0x0000]]),
  });
  assert.equal(r.ax, 1, f.asm);
  assert.equal(r.ds[0x0206], 0x80, f.asm);
});

// F4 (Cluster #14): Global far-ptr indexed [es:bx+si+disp]
test("F4: global far-ptr indexed load folds into les bx, [global]; mov ax, [es:bx+si+disp]", () => {
  const f = compileV2(
    `uint16_t f(uint16_t idx_arg) {
       /* @casm loc=si */ uint16_t i = idx_arg;
       return *(uint16_t far *)(g_table + i + 6);
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_table", type: makePtrType(UINT8_TYPE, false, "far"), address: 0x083e }],
    },
  );
  assert.match(f.asm, /les\s+bx,\s*\[2110\][\s\S]*mov\s+ax,\s*\[es:bx\+si\+6\]/, f.asm);
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [4],
    dsWords: new Map([[0x083e, 0x0300], [0x0840, 0x2000], [0x030a, 0x4321]]),
  });
  assert.equal(r.ax, 0x4321, f.asm);
});

// F5 (Cluster #23): Cross-block SF (jns) & 16-bit shared-flag (cmp; jge; jl) reuse
test("F5: 16-bit shared-flag consecutive compares reuse flags without redundant cmp", () => {
  const f = compileV2(
    `int16_t f(int16_t x) {
       if (x >= 4) return 10;
       if (x < 4) return 20;
       return 30;
     }`,
    { defaultRegDir: "r" },
  );
  const cmps = f.asm.match(/\bcmp\b/g) ?? [];
  assert.equal(cmps.length, 1, `expected 1 cmp reusing flags, got ${cmps.length}:\n${f.asm}`);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [4] }).ax, 10);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [3] }).ax, 20);
});

// F6a (Tier A1): narrow `and al, imm8` on 16-bit `sbb ax, ax` borrow-mask (ovl_17 L2056, ovl_19 L1359)
test("F6a: 16-bit borrow mask with 0xFF00|imm8 emits cmp; sbb ax, ax; and al, imm8; add ax, K", () => {
  const f = compileV2(
    `int16_t f(uint16_t x) {
       return ((-(int16_t)(/* @casm form=imm16 */ x < 1)) & -12) + 13;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+word\s+\[bp\+4\],\s*(?:word\s+)?1[\s\S]*sbb\.r\s+ax,\s*ax[\s\S]*and\s+al,\s*(?:244|-12)[\s\S]*add\s+ax,\s*(?:byte\s+)?13/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0] }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [1] }).ax, 13);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [5] }).ax, 13);
});

// F6b (Tier A2): 8-bit borrow-mask `sbb al, al; and al, imm8` (ovl_07 L2798)
test("F6b: 8-bit borrow mask emits cmp; cmc; sbb al, al; and al, 13", () => {
  const f = compileV2(
    `uint8_t f(uint16_t x) {
       return ((uint8_t)(-(int16_t)(/* @casm form=imm16 */ x >= 1))) & 0xd;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+word\s+\[bp\+4\],\s*(?:word\s+)?1[\s\S]*cmc[\s\S]*sbb\.r\s+al,\s*al[\s\S]*and\s+al,\s*13/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0] }).ax & 0xff, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [1] }).ax & 0xff, 0xd);
});

// F6c (Tier A4): mixed 16->8-bit switch (ovl_19 L1270 & L2157) via shared-flag + 8-bit dec-chain
test("F6c: mixed 16->8 switch emits cmp ax, 90; je; ja; sub al, 27; je; sub al, 61; je", () => {
  const f = compileV2(
    `int16_t f(uint16_t key_arg) {
       /* @casm loc=ax */ uint16_t k = key_arg;
       if (k == 90) goto hit90;
       if (k > 90) goto miss;
       /* @casm switch=dec-chain */ switch ((uint8_t)k) {
         case 27: return 2;
         case 88: return 3;
       }
     miss:
       return 0;
     hit90:
       return 1;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+ax,\s*90[\s\S]*je[\s\S]*ja[\s\S]*sub\s+al,\s*27[\s\S]*je[\s\S]*sub\s+al,\s*61[\s\S]*je/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [90] }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [27] }).ax, 2);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [88] }).ax, 3);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [100] }).ax, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [50] }).ax, 0);
});

// F7a: 8-bit register `/* @casm form=dec */ --r8` and `/* @casm form=inc */ ++r8` (ovl_19 L322, L715, L962, L1733)
test("F7a: 8-bit register form=dec and form=inc emit dec al and inc bl cleanly", () => {
  const f = compileV2(
    `int16_t f(uint8_t a) {
       /* @casm loc=al */ uint8_t x = a;
       if ((/* @casm form=dec */ --x) != (uint8_t)0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /dec\s+al\n\s*je/, f.asm);
  assert.doesNotMatch(f.asm, /\bcmp\b/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [1] }).ax, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [2] }).ax, 1);

  const g = compileV2(
    `uint16_t g(uint16_t a) {
       /* @casm loc=bl */ uint8_t b = (uint8_t)a;
       /* @casm form=inc */ ++b;
       return (uint16_t)b;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(g.asm, /inc\s+bl/, g.asm);
  assert.equal(runX86_16({ bytes: g.bytes, convention: "near-caller", stackArgs: [0xff] }).ax, 0);
  assert.equal(runX86_16({ bytes: g.bytes, convention: "near-caller", stackArgs: [5] }).ax, 6);
});

// F7b: 1-operand `imul word [global]` fold (ovl_30 L575, ovl_17 L1237)
test("F7b: 16-bit multiply by global emits 1-op imul word [global]", () => {
  const f = compileV2(
    `int16_t f(int16_t x) {
       /* @casm loc=ax */ int16_t v = x;
       return v * g_scale;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_scale", type: INT16_TYPE, address: 0x5ad4 }],
    },
  );
  assert.match(f.asm, /imul\s+word\s+\[23252\]/, f.asm);
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [7],
    dsWords: new Map([[0x5ad4, 16]]),
  });
  assert.equal(r.ax, 112);
});

test("F7c: 3-operand imul reg16, word [global], imm folds global load directly", () => {
  const f = compileV2(
    `int16_t f(void) {
       /* @casm loc=bx */ int16_t off = /* @casm form=imul */ g_count * 28;
       return off;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_count", type: INT16_TYPE, address: 0x539c }],
    },
  );
  assert.match(f.asm, /imul\s+bx,\s*(?:word\s+)?\[21404\],\s*(?:byte\s+)?28/, f.asm);
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    dsWords: new Map([[0x539c, 5]]),
  });
  assert.equal(r.ax, 140);
});

// F8a: direct `test byte [es:bx+disp], imm` via dos_es_load8 (ovl_10 L1498)
test("F8a: dos_es_load8 bit test folds directly into test byte [es:bx+disp], imm", () => {
  const f = compileV2(
    `int16_t f(uint16_t seg_arg, uint16_t off_arg) {
       /* @casm loc=bx */ uint16_t b = off_arg;
       dos_set_es(seg_arg);
       if ((dos_es_load8((uint16_t)(b + 10)) & 4) != 0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /test\s+byte\s+\[es:bx\+10\],\s*4/, f.asm);
  const r1 = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x2000, 0x0200], dsWords: new Map([[0x020a, 0x0004]]) });
  const r0 = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x2000, 0x0200], dsWords: new Map([[0x020a, 0x0002]]) });
  assert.equal(r1.ax, 1, f.asm);
  assert.equal(r0.ax, 0, f.asm);
});

// F8b (Tier A3): known-zero high-byte register substitution `cmp [mem], ah` and `mov [bp-N], ah`
test("F8b: form=dir-rm on byte zero compare/store substitutes proven-zero high-byte register ah", () => {
  const f = compileV2(
    `int16_t f(uint8_t *p) {
       /* @casm loc=stack */ uint8_t flag;
       /* @casm loc=ax */ uint16_t idx = p[0];
       /* @casm loc=bx */ uint16_t base = /* @casm form=imul */ idx * 52;
       /* @casm form=dir-rm */ flag = 0;
       /* @casm form=dir-rm */ if (g_ai[base] == 0) return (int16_t)flag;
       return 1;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_ai", address: 0x543f, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /mov\s+\[bp-\d+\],\s*ah/, f.asm);
  assert.match(f.asm, /cmp\s+\[bx\+21567\],\s*ah/, f.asm);
  const r0 = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x0100], dsWords: new Map([[0x0100, 0x0002], [0x543f + 104, 0x0000]]) });
  const r1 = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x0100], dsWords: new Map([[0x0100, 0x0002], [0x543f + 104, 0x0007]]) });
  assert.equal(r0.ax, 0, f.asm);
  assert.equal(r1.ax, 1, f.asm);
});

// F7d: 1-op `imul word [global]` for 32-bit widening multiply (`(int32_t)a * (int32_t)b`)
test("F7d: widening 16x16->32 multiply by global emits mov ax, [a]; imul word [b]", () => {
  const f = compileV2(
    `int32_t f(void) {
       return (int32_t)g_rows * (int32_t)g_cols;
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_rows", address: 0x853c, type: INT16_TYPE },
        { name: "g_cols", address: 0x853a, type: INT16_TYPE },
      ],
    },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[34108\][\s\S]*imul\s+word\s+\[34106\]/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", dsWords: new Map([[0x853c, 72], [0x853a, 58]]) });
  assert.equal(((r.dx << 16) | r.ax), 72 * 58);
});

// F9a: `/* @casm loc=cx */ int16_t *p = &x` folds directly into `lea cx, [bp-N]`
test("F9a: loc=cx address-of local folds directly into lea cx, [bp-N] without mov cx, ax", () => {
  const f = compileV2(
    `void f(void) {
       /* @casm loc=stack */ int16_t x = 0;
       /* @casm loc=stack */ int16_t y = 0;
       /* @casm loc=cx */ int16_t *xp = &x;
       /* @casm loc=ax */ int16_t *yp = &y;
       g(xp, yp);
     }`,
    {
      defaultRegDir: "r",
      externs: [{
        name: "g",
        asmTarget: "0x0080",
        convention: "near-caller",
        params: [{ name: "a", type: makePtrType(INT16_TYPE) }, { name: "b", type: makePtrType(INT16_TYPE) }],
        returnType: { kind: "void" },
      }],
    },
  );
  assert.match(f.asm, /lea\s+cx,\s*\[bp-2\]/, f.asm);
  assert.doesNotMatch(f.asm, /mov\.r\s+cx,\s*ax/, f.asm);
});

// F9c: explicit-ES far-pointer step folds into `les bx, [es:bx+6]`
test("F9c: explicit-ES far-pointer step folds into les bx, [es:bx+6]", () => {
  const f = compileV2(
    `uint16_t f(uint16_t seg_arg, uint16_t off_arg) {
       /* @casm loc=bx */ uint16_t cur = off_arg;
       dos_set_es(seg_arg);
       {
         uint16_t next_seg = dos_es_load16((uint16_t)(cur + 8));
         cur = dos_es_load16((uint16_t)(cur + 6));
         dos_set_es(next_seg);
       }
       return cur;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /les\s+bx,\s*\[es:bx\+6\]/, f.asm);
});

// F10a: 1-byte load-ind bitwise folding (`xor al, [bx+disp]`, ovl_07 evaluate_movement_destination)
test("F10a: 1-byte indexed load folds directly into xor al, [bx+disp]", () => {
  const f = compileV2(
    `uint8_t f(int16_t a, int16_t b) {
       /* @casm loc=al */ uint8_t v = g_own[a];
       /* @casm loc=bx */ int16_t off = b;
       v ^= g_own[off];
       return v;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_own", address: 0x3147, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /xor\s+al,\s*\[bx\+12615\]/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [2, 5], dsWords: new Map([[0x3149, 0x0013], [0x314c, 0x0007]]) });
  assert.equal(r.ax & 0xff, 0x13 ^ 0x07, f.asm);
});

// F10a2: 2-byte load-ind bitwise folding (`or ax, [si+4]`, ovl_31 allocate/release_block_descriptor)
test("F10a2: 2-byte indexed load folds directly into or ax, [si+4]", () => {
  const f = compileV2(
    `uint16_t f(uint16_t *p) {
       /* @casm loc=si */ uint16_t *s = p;
       /* @casm loc=ax */ uint16_t lo = s[0];
       return lo | s[2];
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /or\s+ax,\s*\[si\+4\]/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x0200], dsWords: new Map([[0x0200, 0x00a0], [0x0204, 0x0005]]) });
  assert.equal(r.ax, 0x00a5, f.asm);
});

// F10b: form=dir-rm known-zero high-byte substitution across straight-line branches (ovl_07 execute_unit_movement)
test("F10b: form=dir-rm substitutes proven-zero ch across straight-line branch", () => {
  const f = compileV2(
    `int16_t f(uint8_t *p, int16_t cond) {
       /* @casm loc=cx */ uint16_t idx = p[0];
       /* @casm loc=bx */ uint16_t base = /* @casm form=imul */ idx * 52;
       if (cond == 0) return -1;
       /* @casm form=dir-rm */ if (g_ai[base] == 0) return 0;
       return 1;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_ai", address: 0x543f, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /cmp\s+\[bx\+21567\],\s*ch/, f.asm);
});

// F10c: form=share-tail on branch-test (ovl_07 execute_unit_movement)
test("F10c: form=share-tail on branch-test shares jnz target cleanly", () => {
  const f = compileV2(
    `int16_t f(int16_t mode) {
       if (mode == 0) {
         /* @casm form=share-tail */ if ((g_flags & 0x80) != 0) goto hit;
         goto miss;
       }
       if ((g_flags & 0x40) != 0) goto hit;
     miss:
       return 0;
     hit:
       return 1;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_flags", address: 0x5383, type: UINT8_TYPE }],
    },
  );
  assert.match(f.asm, /test\s+byte\s+\[21379\],\s*128/, f.asm);
  assert.match(f.asm, /test\s+byte\s+\[21379\],\s*64/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0], dsWords: new Map([[0x5383, 0x0080]]) }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0], dsWords: new Map([[0x5383, 0x0040]]) }).ax, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [1], dsWords: new Map([[0x5383, 0x0040]]) }).ax, 1);
});

// F11: 2-reg indexed [bx+si+disp] byte load+zext inside order=rtl call slice (ovl_19 score_local_path & find_coarse_path)
test("F11: order=rtl slice folds [bx+si+disp] byte load + zext directly into mov cl/al, [bx+si+disp]; sub ch/ah, ch/ah", () => {
  const f = compileV2(
    `void f(int16_t row, int16_t col) {
       /* @casm loc=bx */ int16_t b = col;
       /* @casm loc=si */ int16_t s = row;
       (/* @casm order=rtl */ draw_tile(0, (uint16_t)g_grid[b + s], 15));
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_grid", address: 0xa270, elemType: UINT8_TYPE, elemStride: 1 }],
      externs: [{
        name: "draw_tile",
        asmTarget: "0x0090",
        convention: "near-caller",
        params: [
          { name: "a", type: INT16_TYPE },
          { name: "b", type: UINT16_TYPE },
          { name: "c", type: INT16_TYPE },
        ],
        returnType: { kind: "void" },
      }],
    },
  );
  assert.match(f.asm, /push\s+(?:byte\s+)?15[\s\S]*mov\s+[ac]l,\s*\[bx\+si-23952\][\s\S]*sub(?:\.r)?\s+[ac]h,\s*[ac]h[\s\S]*push\s+[ac]x/, f.asm);
});

// F12: variable shift with count already in CL does not save/restore CX when CL is live after the shift
test("F12: variable shift with live count already in CL omits redundant push/pop cx", () => {
  const f = compileV2(
    `int16_t f(int16_t a, int16_t b, uint8_t sh) {
       /* @casm loc=cl */ uint8_t shift = sh;
       int16_t x = a >> shift;
       int16_t y = b >> shift;
       return x + y;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /push\s+cx/, f.asm);
  assert.match(f.asm, /sar\s+\w+,\s*cl[\s\S]*sar\s+\w+,\s*cl/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [32, 16, 2] });
  assert.equal(r.ax, 12, f.asm);
});

// F14a: borrow-mask & branchless bool fold accept 1-byte load-ind (`cmp byte [bx+disp], 1; sbb ax, ax [; neg ax]`)
test("F14a: borrow-mask and branchless bool fold 1-byte indexed load-ind directly into cmp byte [bx+disp], 1", () => {
  const f1 = compileV2(
    `int16_t f(int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       return -(int16_t)(g_bytes[b] < 1);
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3149, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f1.asm, /cmp\s+byte\s+\[bx\+12617\],\s*1[\s\S]*sbb(?:\.r)?\s+ax,\s*ax/, f1.asm);
  const f2 = compileV2(
    `int16_t f(int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       return (int16_t)(g_bytes[b] < 1);
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3149, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f2.asm, /cmp\s+byte\s+\[bx\+12617\],\s*1[\s\S]*sbb(?:\.r)?\s+ax,\s*ax[\s\S]*neg\s+ax/, f2.asm);
});

// F14b: zext + `& imm8` with form=imm16 emits `mov al, [bx+disp]; and ax, 15` (omitting dead sub ah, ah)
test("F14b: zext + & imm8 with form=imm16 emits mov al, mem; and ax, imm without dead sub ah, ah", () => {
  const f = compileV2(
    `uint16_t f(int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       return (/* @casm form=imm16 */ ((uint16_t)g_bytes[b] & 15));
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3147, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /mov\s+al,\s*\[bx\+12615\][\s\S]*and\s+ax,\s*15/, f.asm);
  assert.doesNotMatch(f.asm, /sub(?:\.r)?\s+ah,\s*ah/, f.asm);
});

// F14c: form=share-tail on branch-cmp preserves 1-byte compare narrowing (`cmp byte [bx+disp], 0`)
test("F14c: form=share-tail on branch-cmp narrows byte compare to cmp byte [bx+disp], 0", () => {
  const f = compileV2(
    `int16_t f(int16_t mode, int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       if (mode == 0) {
         /* @casm form=share-tail */ if (g_bytes[b] == 0) goto hit;
         goto miss;
       }
       if (g_bytes[b + 1] == 0) goto hit;
     miss:
       return 0;
     hit:
       return 1;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3147, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /cmp\s+byte\s+\[bx\+12615\],\s*0/, f.asm);
});

// F14d: ordered signed byte-compare narrowing (`cmp [bx+disp], al; jle`) without cbw promotion
test("F14d: ordered signed byte comparison narrows to 8-bit cmp without cbw promotion", () => {
  const f = compileV2(
    `int16_t f(int16_t off, int8_t limit) {
       /* @casm loc=bx */ int16_t b = off;
       /* @casm loc=al */ int8_t lim = limit;
       if (g_sbytes[b] <= lim) return 0;
       return 1;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_sbytes", address: 0x001f, elemType: INT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /cmp\s+\[bx\+31\],\s*al[\s\S]*j(?:le|g)/, f.asm);
  assert.doesNotMatch(f.asm, /\bcbw\b/, f.asm);
});

// F14e: form=inc on uint8_t indexed memory emits `inc byte [bx+disp]`
test("F14e: form=inc on uint8_t indexed element narrows to inc byte [bx+disp]", () => {
  const f = compileV2(
    `void f(int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       /* @casm form=inc */ ++g_bytes[b];
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x315a, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /inc\s+byte\s+\[bx\+12634\]/, f.asm);
});

// F16b: form=wide-copy emits `mov cx, ax` (8B C8) for 8-bit copy while strictly keeping CH undefined until cleared
test("F16b: form=wide-copy emits mov r16, r16 with byteCopyParent lane verification", () => {
  const f = compileV2(
    `int16_t f(void) {
       /* @casm loc=al */ uint8_t h = (uint8_t)/* @casm seg=es */ g_font[0];
       /* @casm loc=cl form=wide-copy */ uint8_t hcopy = h;
       h >>= 1;
       /* @casm loc=ax */ int16_t y = -(int16_t)((uint16_t)h - 20);
       return y + (uint16_t)hcopy;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_font", address: 0x268a, type: makePtrType(UINT8_TYPE, false, "far") }],
    },
  );
  assert.match(f.asm, /mov\s+al,\s*\[es:bx\][\s\S]*mov(?:\.r)?\s+cx,\s*ax[\s\S]*shr\s+al,\s*1/, f.asm);
});

// F23a: `[load-byte, zext, alu("&", imm<=127)]` with `form=imm8` emits 3-byte `and cx, byte 15`
test("F23a: load-byte + zext + and imm8 folds to mov cl, [mem]; and cx, byte imm", () => {
  const f = compileV2(
    `int16_t f(int16_t off) {
       /* @casm loc=bx */ int16_t b = off;
       /* @casm loc=cx */ int16_t n = /* @casm form=imm8 */ ((uint16_t)g_bytes[b] & 15);
       return n;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3146, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /mov\s+cl,\s*\[bx\+12614\][\s\S]*and\s+cx,\s*byte\s+15/, f.asm);
});

// F23b: `form=dir-rm` on stack-array byte zero store uses zeroed high byte register
test("F23b: stack-array byte zero store with form=dir-rm reuses zeroed AH", () => {
  const f = compileV2(
    `int16_t f(int16_t off) {
       uint8_t buf[8];
       /* @casm loc=bx */ int16_t b = off;
       /* @casm loc=ax */ int16_t v = g_bytes[b];
       /* @casm form=dir-rm */ buf[0] = 0;
       return v + (int16_t)buf[0];
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3146, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /sub(?:\.r)?\s+ah,\s*ah[\s\S]*mov\s+\[bp-\d+\],\s*ah/, f.asm);
});

// F24a: explicit `flags=reuse` reuses prior compare flags without emitting a duplicate cmp
test("F24a: explicit flags=reuse reuses compare flags cleanly under verifyMir", () => {
  const f = compileV2(
    `int16_t f(int16_t a, int16_t b) {
       if (a < b) return -1;
       /* @casm flags=reuse */ if (a > b) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  const cmps = f.asm.match(/\bcmp\b/g) ?? [];
  assert.equal(cmps.length, 1, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [3, 5] }).ax, 0xffff);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [7, 5] }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [5, 5] }).ax, 0);
});

// F24b: `casm_make32(hi, lo)` packs two 16-bit words without shift/OR temps
test("F24b: casm_make32 packs hi and lo directly into dx:ax", () => {
  const f = compileV2(
    `uint32_t f(uint16_t hi, uint16_t lo) {
       return casm_make32(hi, lo);
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /\bshl\b|\bor\b/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1234, 0x5678] });
  assert.equal(r.dx, 0x1234, f.asm);
  assert.equal(r.ax, 0x5678, f.asm);
});

// F24c: DOS memory HAL intrinsics lower to verified INT 21h AH=48h/49h/4Ah sequences
test("F24c: DOS memory HAL intrinsics emit exact INT 21h AH=48h/49h/4Ah sequences", () => {
  const q = compileV2(
    `uint32_t f(void) { return dos_query_max_conventional_bytes(); }`,
    { defaultRegDir: "r" },
  );
  assert.match(q.asm, /mov\s+ah,\s*72[\s\S]*mov\s+bx,\s*-1[\s\S]*int\s+33[\s\S]*shl\s+ax,\s*4/, q.asm);
  const a = compileV2(
    `uint16_t f(uint16_t p) {
       uint16_t seg = dos_alloc_paragraphs(p);
       if (seg == 0) return 0;
       return seg;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(a.asm, /mov\s+ah,\s*72[\s\S]*int\s+33[\s\S]*j(?:b|ae)\s+/, a.asm);
  const fr = compileV2(
    `int16_t f(uint8_t far *blk) { return dos_free_block(blk); }`,
    { defaultRegDir: "r" },
  );
  assert.match(fr.asm, /les\s+ax,\s*\[bp\+\d+\][\s\S]*mov\s+ah,\s*73[\s\S]*int\s+33[\s\S]*rcr\s+al,\s*1[\s\S]*cbw/, fr.asm);
  const rz = compileV2(
    `int16_t f(uint8_t far *blk, uint16_t p) { return dos_resize_block(blk, p); }`,
    { defaultRegDir: "r" },
  );
  assert.match(rz.asm, /mov\s+ah,\s*74[\s\S]*int\s+33[\s\S]*rcr\s+al,\s*1[\s\S]*cbw/, rz.asm);
});

// F26a: runtime-mask memory/register TEST folds `(g_flags & mask) != 0` into `test [addr], reg`
test("F26a: runtime-mask branch-test folds global load into test [addr], reg", () => {
  const f = compileV2(
    `int16_t f(uint16_t m) {
       /* @casm loc=ax */ uint16_t mask = m;
       if ((g_flags & mask) == 0) return 0;
       return 1;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_flags", address: 0x5382, type: UINT16_TYPE }],
    },
  );
  assert.match(f.asm, /test\s+\[21378\],\s*ax/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x4000], dsWords: new Map([[0x5382, 0x4001]]) }).ax, 1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x8000], dsWords: new Map([[0x5382, 0x4001]]) }).ax, 0);
});

// F26b: 1-byte indexed subtraction folds directly into `sub al, [bx+disp]`
test("F26b: 1-byte indexed load folds into sub al, [bx+disp]", () => {
  const f = compileV2(
    `uint8_t f(int16_t off, uint8_t v) {
       /* @casm loc=bx */ int16_t b = off;
       /* @casm loc=al */ uint8_t x = v;
       x -= g_bytes[b];
       return x;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_bytes", address: 0x3144, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /sub\s+al,\s*\[bx\+12612\]/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [2, 30], dsWords: new Map([[0x3146, 0x000a]]) }).ax & 0xff, 20);
});

// F27a: expanded wide= register pairs (e.g. wide=si:cx)
test("F27a: wide=si:cx allocates hi=si, lo=cx without frame spill", () => {
  const f = compileV2(
    `uint32_t f(uint16_t hi, uint16_t lo) {
       /* @casm wide=si:cx */ uint32_t v = casm_make32(hi, lo);
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov(?:\.r)?\s+cx,\s*/, f.asm);
  assert.match(f.asm, /mov(?:\.r)?\s+si,\s*/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1122, 0x3344] });
  assert.equal(r.dx, 0x1122, f.asm);
  assert.equal(r.ax, 0x3344, f.asm);
});

// F27b: load-far folds directly into `test byte [es:bx+disp], imm`
test("F27b: load-far folds into test byte [es:bx], imm", () => {
  const f = compileV2(
    `int16_t f(uint8_t far *p) {
       if ((*p & 16) != 0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /les\s+bx,\s*\[bp\+4\][\s\S]*test\s+byte\s+\[es:bx\],\s*16/, f.asm);
});

// F27d: `form=or` on unsigned byte compare-with-zero emits `or al, al` without widening
test("F27d: unsigned byte form=or compare emits or al, al directly", () => {
  const f = compileV2(
    `int16_t f(uint8_t v) {
       /* @casm loc=al */ uint8_t b = v;
       if (/* @casm form=or */ b != 0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /or(?:\.r)?\s+al,\s*al/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0] }).ax, 0);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [5] }).ax, 1);
});

// F28a: high-byte DS global mask `(((uint16_t)g_hi << 8) & 0x0100)` emits `mov ah, [addr]; and ax, 256`
test("F28a: high-byte DS global mask emits mov ah, [addr]; and ax, imm without writing al", () => {
  const f = compileV2(
    `uint16_t f(void) {
       return (uint16_t)(((uint16_t)g_hi << 8) & 0x0100U);
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_hi", address: 0x5383, type: UINT8_TYPE }],
    },
  );
  assert.match(f.asm, /mov\s+ah,\s*\[21379\][\s\S]*and\s+ax,\s*256/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", dsWords: new Map([[0x5382, 0x01ff]]) }).ax, 0x0100);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", dsWords: new Map([[0x5382, 0x02ff]]) }).ax, 0x0000);
});

// F28b: unsigned 8-bit divide emits 8-bit `div cl` preserving dx
test("F28b: unsigned 8-bit divide emits mov al; sub ah, ah; div r8", () => {
  const f = compileV2(
    `uint16_t f(uint8_t num, uint8_t den) {
       /* @casm loc=cl */ uint8_t d = den;
       return (uint16_t)num / (uint16_t)d;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /sub(?:\.r)?\s+ah,\s*ah[\s\S]*div\s+cl/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [25, 3] }).ax, 8);
});

// F29a: `form=no-cld` omits `cld` before `rep movsw`
test("F29a: form=no-cld omits cld on casm_memcpy_words", () => {
  const f = compileV2(
    `void f(uint16_t *dst, uint16_t *src, uint16_t n) {
       /* @casm form=no-cld */ casm_memcpy_words(dst, src, n);
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /rep\s+movsw/, f.asm);
  assert.doesNotMatch(f.asm, /\bcld\b/, f.asm);
});

// F29b: non-RTL call with `dos_get_es()` stack argument pushes ES directly
test("F29b: non-RTL call folds dos_get_es() into push es", () => {
  const f = compileV2(
    `void f(uint16_t seg, uint16_t off) {
       dos_set_es(seg);
       sink(off, dos_get_es());
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [{
        name: "sink",
        convention: "near-caller",
        returnType: { kind: "void" },
        params: [{ name: "a", type: UINT16_TYPE }, { name: "b", type: UINT16_TYPE }],
      }],
    },
  );
  assert.match(f.asm, /push\s+es[\s\S]*call\s+sink/, f.asm);
});

// F29c: 1-byte indexed load folds into `mul byte [bx+disp]`
test("F29c: 1-byte load folds directly into mul byte [bx+disp]", () => {
  const f = compileV2(
    `uint16_t f(uint8_t a, int16_t idx) {
       /* @casm loc=bx */ int16_t i = idx;
       return (uint16_t)a * (uint16_t)g_tbl[i];
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_tbl", address: 0x2000, elemType: UINT8_TYPE, elemStride: 1 }],
    },
  );
  assert.match(f.asm, /mul\s+byte\s+\[bx\+8192\]/, f.asm);
});

// F29d: promoted 8-bit immediate shift narrows to `shl al, imm`
test("F29d: uint8_t <<= imm narrows to 8-bit shl r8, imm", () => {
  const f = compileV2(
    `uint8_t f(uint8_t x) {
       /* @casm loc=al */ uint8_t b = x;
       b = (uint8_t)(b << 3);
       return b;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /shl\s+al,\s*3/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [5] }).ax & 0xff, 40);
});

// F29e: wide register-pair subtraction `si:cx -= dx:ax` emits in-place `sub cx, ax; sbb si, dx` without stack spill
test("F29e: wide register-pair subtraction avoids stack spill", () => {
  const f = compileV2(
    `int32_t f(int32_t a, int32_t b) {
       /* @casm wide=si:cx */ int32_t x = a;
       /* @casm wide=dx:ax */ int32_t y = b;
       x -= y;
       return x;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /sub(?:\.r)?\s+cx,\s*ax[\s\S]*sbb(?:\.r)?\s+si,\s*dx/, f.asm);
  assert.doesNotMatch(f.asm, /sub\s+sp,/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [10, 2, 3, 1] });
  assert.equal(r.ax, 7, f.asm);
  assert.equal(r.dx, 1, f.asm);
});

// F30a: explicit form=reuse-zero elides proven-zero high-byte clear across branch merge
test("F30a: form=reuse-zero elides proven AH=0 clear across straight-line branch merge", () => {
  const f = compileV2(
    `uint16_t f(int16_t cond, uint8_t a, uint8_t b) {
       /* @casm loc=ax */ uint16_t v = a;
       if (cond != 0) goto reload;
       return v;
     reload:
       /* @casm loc=ax form=reuse-zero */ uint16_t w = b;
       return w;
     }`,
    { defaultRegDir: "r" },
  );
  // Only one sub ah, ah (for `v`), none after `reload:`
  const subs = f.asm.match(/sub(?:\.r)?\s+ah,\s*ah/g) ?? [];
  assert.equal(subs.length, 1, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [1, 7, 42] }).ax, 42);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0, 7, 42] }).ax, 7);
});

// F30b: explicit form=div8 lowers signed int8_t division to cbw; idiv r8; cbw
test("F30b: form=div8 lowers signed byte division to cbw; idiv cl; cbw", () => {
  const f = compileV2(
    `int16_t f(int8_t a, int8_t b) {
       /* @casm loc=al */ int8_t num = a;
       /* @casm loc=cl */ int8_t den = b;
       /* @casm loc=ax */ int16_t q = (/* @casm form=div8 */ (int16_t)num / (int16_t)den);
       return q;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cbw[\s\S]*idiv\s+cl[\s\S]*cbw/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [(-19) & 0xffff, 6] }).ax, (-3) & 0xffff);
});

// F30c: casm_make32 aliases two pinned 16-bit locals directly into a wide register pair
test("F30c: casm_make32 aliases pinned locals without redundant register moves", () => {
  const f = compileV2(
    `int32_t f(int16_t lo_arg, int16_t hi_arg) {
       /* @casm loc=ax */ int16_t lo = lo_arg;
       /* @casm loc=dx */ int16_t hi = hi_arg;
       /* @casm wide=dx:ax */ int32_t pair = casm_make32(hi, lo);
       return pair;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /mov(?:\.r)?\s+dx,\s*dx|mov(?:\.r)?\s+ax,\s*ax/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1234, 0x5678] });
  assert.equal(r.ax, 0x1234);
  assert.equal(r.dx, 0x5678);
});

// F31a: casm_make16 packs matching hi/lo 8-bit register halves with zero emitted instructions
test("F31a: casm_make16 packs BH:BL into BX with zero extra instructions", () => {
  const f = compileV2(
    `uint16_t f(uint8_t lo_arg, uint8_t hi_arg) {
       /* @casm loc=bl */ uint8_t lo = lo_arg;
       /* @casm loc=bh */ uint8_t hi = hi_arg;
       /* @casm loc=bx */ uint16_t w = casm_make16(hi, lo);
       return w;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /shl|or/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x34, 0x12] });
  assert.equal(r.ax, 0x1234, f.asm);
});

// F31b: dos_ss_load8 emits SS-override byte load (mov dl, [ss:bx])
test("F31b: dos_ss_load8 emits ss segment override byte load", () => {
  const f = compileV2(
    `uint8_t f(uint16_t off) {
       /* @casm loc=bx */ uint16_t p = off;
       /* @casm loc=dl */ uint8_t b = dos_ss_load8(p);
       return b;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov(?:\.r)?\s+dl,\s*byte\s+\[ss:bx\]|mov(?:\.r)?\s+dl,\s*\[ss:bx\]/, f.asm);
});

// F31c: casm_outsb / casm_rep_outsb / casm_insb / casm_lodsb8 with form=no-cld
test("F31c: form=no-cld allows casm_outsb, casm_rep_outsb, casm_insb, and casm_lodsb8 without cld or mov ah, 0", () => {
  const f1 = compileV2(
    `uint16_t f(uint16_t port, uint16_t off, uint16_t cnt) {
       uint16_t p = (/* @casm form=no-cld */ casm_outsb(port, off));
       return (/* @casm form=no-cld */ casm_rep_outsb(port, p, cnt));
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f1.asm, /\bcld\b/, f1.asm);
  assert.match(f1.asm, /\boutsb\b[\s\S]*\brep\s+outsb\b/, f1.asm);

  const f2 = compileV2(
    `uint16_t f(uint16_t seg, uint16_t port, uint16_t off) {
       dos_set_es(seg);
       return (/* @casm form=no-cld */ casm_insb(port, off));
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f2.asm, /\bcld\b/, f2.asm);
  assert.match(f2.asm, /\binsb\b/, f2.asm);

  const f3 = compileV2(
    `uint8_t f(uint16_t off) {
       /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(off));
       return (uint8_t)r;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f3.asm, /\bcld\b|mov\s+ah,\s*0/, f3.asm);
  assert.match(f3.asm, /\blodsb\b/, f3.asm);
});

// F31d: dos_ss_load8 with offset addition folds directly into `test byte [ss:bx+disp], imm`
test("F31d: dos_ss_load8(bx+disp) & imm folds directly into test byte [ss:bx+disp], imm", () => {
  const f = compileV2(
    `int16_t f(uint16_t idx) {
       /* @casm loc=bx */ uint16_t off = idx;
       if ((dos_ss_load8((uint16_t)(off + 0x27ed)) & 4) != 0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /test\s+byte\s+\[ss:bx\+10221\],\s*4/, f.asm);
});

// F31e: stack-byte immediate shift RMW for count > 1 emits `shr byte [bp-N], 4`
test("F31e: stack-byte immediate shift RMW for count > 1 emits shr byte [bp-N], 4", () => {
  const f = compileV2(
    `uint8_t f(uint8_t x) {
       /* @casm loc=stack */ uint8_t v = x;
       v = (uint8_t)(v >> 4);
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /shr\s+byte\s+\[bp-/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0xA5] }).ax & 0xff, 0x0A, f.asm);
});

// F31f: 2-byte indexed load feeding imul folds directly into 1-op `imul word [bx+si+disp]`
test("F31f: 2-byte indexed load feeding mul folds directly into imul word [bx+si+disp]", () => {
  const f = compileV2(
    `int16_t f(uint8_t *base, int16_t off, int16_t factor) {
       /* @casm loc=bx */ uint8_t *p = base;
       /* @casm loc=si */ int16_t idx = off;
       /* @casm loc=ax */ int16_t a = factor;
       return (int16_t)(a * *(int16_t *)(p + idx + 4));
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /imul\s+word\s+\[bx\+si\+4\]/, f.asm);
});

// F31g: dos_es_load8 feeding unsigned borrow-mask folds directly into `cmp byte [es:bx+disp], 1; sbb`
test("F31g: dos_es_load8 borrow-mask folds directly into cmp byte [es:bx+disp], 1; sbb", () => {
  const f = compileV2(
    `int16_t f(uint16_t seg, uint16_t off) {
       dos_set_es(seg);
       /* @casm loc=bx */ uint16_t p = off;
       /* @casm loc=bx */ int16_t mask = -(int16_t)(dos_es_load8((uint16_t)(p + 0x20)) < 1);
       return mask;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+byte\s+\[es:bx\+32\],\s*1[\s\S]*sbb(?:\.r)?\s+bx,\s*bx/, f.asm);
});

// F31h: `[load-byte, zext, and imm16 (form=imm16)]` elides dead `sub ah, ah`
test("F31h: load-byte + zext + and imm16 (form=imm16) omits dead sub ah, ah", () => {
  const f = compileV2(
    `uint16_t f(uint8_t *base) {
       /* @casm loc=bx */ uint8_t *p = base;
       /* @casm loc=ax */ uint16_t v = (/* @casm form=imm16 */ (uint16_t)(*(uint8_t *)(p + 4)) & 0x0f);
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /sub(?:\.r)?\s+ah,\s*ah/, f.asm);
  assert.match(f.asm, /mov\s+al,\s*(?:byte\s+)?\[bx\+4\][\s\S]*and\s+ax,\s*15/, f.asm);
});

// F32a: `[load-global(w=2), dos_set_es]` folds directly into `mov es, [addr]`
test("F32a: load-global + dos_set_es folds directly into mov es, [addr]", () => {
  const f = compileV2(
    `uint8_t f(uint16_t off) {
       dos_set_es(g_seg);
       return dos_es_load8(off);
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_seg", address: 0x2000, type: UINT16_TYPE }],
    },
  );
  assert.match(f.asm, /mov\s+es,\s*(?:word\s+)?\[8192\]/, f.asm);
});

// F32b: dos_push_ds + dos_lds_ptr + dos_pop_ds and dos_lds_es + dos_lds_ds + multi-exit DGROUP restore verify cleanly
test("F32b: dos_push_ds/dos_lds_ptr/dos_pop_ds and dos_lds_es/dos_lds_ds verify under scoped_ds", () => {
  const f1 = compileV2(
    `uint16_t f(uint8_t __far *p) {
       dos_push_ds();
       /* @casm loc=si */ uint16_t off = dos_lds_ptr(p);
       /* @casm loc=ax */ uint16_t v = dos_ds_load16(off);
       dos_pop_ds();
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f1.asm, /push\s+ds[\s\S]*lds\s+si,\s*\[bp\+4\][\s\S]*pop\s+ds/, f1.asm);

  const f2 = compileV2(
    `int16_t f(uint16_t seg, uint16_t head, int16_t target) {
       dos_set_es(seg);
       /* @casm loc=si */ uint16_t cur = head;
       /* @casm loc=bx */ uint16_t node = dos_lds_es((uint16_t)(cur + 0x38));
       while (node != 0) {
         if ((int16_t)dos_ds_load16(node) == target) {
           dos_set_ds(0x1b5a);
           return 1;
         }
         node = dos_lds_ds((uint16_t)(node + 0x16));
       }
       dos_set_ds(0x1b5a);
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f2.asm, /lds\s+bx,\s*\[es:si\+56\][\s\S]*lds\s+bx,\s*\[bx\+22\]/, f2.asm);
});

// F32c: casm_xchg_al_ah emits `xchg al, ah`
test("F32c: casm_xchg_al_ah emits xchg al, ah", () => {
  const f = compileV2(
    `uint16_t f(uint16_t v) {
       return casm_xchg_al_ah(v);
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /xchg\s+(?:al,\s*ah|ah,\s*al)/, f.asm);
  assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x86, 0xc4])), f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1234] }).ax, 0x3412, f.asm);
});

// F32d: order=rtl slice folds `[load-global(w=2), alu +]` and `[load-global(w=1), zext]` directly
test("F32d: order=rtl slice folds global add and byte zext directly", () => {
  const f = compileV2(
    `void f(int16_t x) {
       (/* @casm order=rtl */ sink((int16_t)(x + g_off), (uint16_t)g_byte));
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      globals: [
        { name: "g_off", address: 0x2000, type: INT16_TYPE },
        { name: "g_byte", address: 0x2002, type: UINT8_TYPE },
      ],
      externs: [{
        name: "sink",
        asmTarget: "0x0090",
        convention: "near-caller",
        params: [
          { name: "a", type: INT16_TYPE },
          { name: "b", type: UINT16_TYPE },
        ],
        returnType: { kind: "void" },
      }],
    },
  );
  assert.match(f.asm, /add\s+\w+,\s*\[8192\]/, f.asm);
  assert.match(f.asm, /mov\s+[abcd]l,\s*(?:byte\s+)?\[8194\]/, f.asm);
});

// F33a: signed int8_t vs int8_t comparison preserves 8-bit compare without widening
test("F33a: signed int8_t vs int8_t comparison emits byte cmp without cbw", () => {
  const f = compileV2(
    `int16_t f(int8_t *a, int8_t *b) {
       if (*a < *b) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /\bcbw\b/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x100, 0x101], dsWords: new Map([[0x100, 0x01FE]]) }).ax, 1, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x100, 0x101], dsWords: new Map([[0x100, 0xFE01]]) }).ax, 0, f.asm);
});

// F33b: branch-test folds [bx+si+disp] indexed byte load directly into `test byte [bx+si+disp], imm`
test("F33b: branch-test folds bx+si indexed load directly into test byte [bx+si+disp], imm", () => {
  const f = compileV2(
    `int16_t f(uint8_t *base_arg, uint16_t idx_arg) {
       /* @casm loc=bx */ uint8_t *b = base_arg;
       /* @casm loc=si */ uint16_t s = idx_arg;
       if (((b + s)[0xA1] & 1) != 0) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /test\s+byte\s+\[bx\+si\+161\],\s*1/, f.asm);
});

// F33c: casm_lodsb8 prefers AX/SI without redundant mov dx, si
test("F33c: casm_lodsb8 allocates AX/SI without staging through DX", () => {
  const f = compileV2(
    `uint8_t f(uint16_t off) {
       /* @casm loc=si */ uint16_t src = off;
       uint32_t pair = (/* @casm form=no-cld */ casm_lodsb8(src));
       src = (uint16_t)(pair >> 16);
       return (uint8_t)pair;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /\blodsb\b/, f.asm);
  assert.doesNotMatch(f.asm, /mov(?:\.r)?\s+dx,\s*si/, f.asm);
});

// F33d: order=rtl pushes dos_get_ss() directly via `push ss`, and dos_ds_load16(imm) folds inside borrowed DS
test("F33d: push ss via dos_get_ss in order=rtl and dos_ds_load16(imm) compare in borrowed DS", () => {
  const f = compileV2(
    `int16_t f(uint8_t __far *p) {
       /* @casm loc=ax */ int16_t out = 0;
       dos_push_ds();
       /* @casm loc=si */ uint16_t off = dos_lds_ptr(p);
       if (dos_ds_load16(0x080A) != 0) out = (int16_t)off;
       dos_pop_ds();
       return out;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+word\s+\[2058\],\s*0/, f.asm);

  const f2 = compileV2(
    `void f(uint16_t off) {
       (/* @casm order=rtl */ sink(off, dos_get_ss()));
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [{
        name: "sink",
        asmTarget: "0x0090",
        convention: "near-caller",
        params: [
          { name: "off", type: UINT16_TYPE },
          { name: "seg", type: UINT16_TYPE },
        ],
        returnType: { kind: "void" },
      }],
    },
  );
  assert.match(f2.asm, /\bpush\s+ss\b/, f2.asm);
});

// F34a: form=byte-shift emits `mov ah, al; sub al, al` for 16-bit << 8
test("F34a: form=byte-shift lowers 16-bit << 8 to mov ah, al; sub al, al", () => {
  const f = compileV2(
    `uint16_t f(uint16_t v) {
       return (/* @casm form=byte-shift */ (v << 8));
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov(?:\.r)?\s+ah,\s*al[\s\S]*sub(?:\.r)?\s+al,\s*al/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x005A] }).ax, 0x5A00, f.asm);
});

// F34b: sub r8, K + borrow-mask (val >= 256 - K) reuses sub CF without redundant cmp/cmc
test("F34b: sub r8, K followed by >= (256-K) borrow-mask emits sub; sbb without cmp/cmc", () => {
  const f = compileV2(
    `uint8_t f(uint8_t x) {
       /* @casm loc=al */ uint8_t v = x;
       v -= 4;
       /* @casm loc=cl */ uint8_t m = (uint8_t)(-(int16_t)(v >= (uint8_t)252));
       m = (uint8_t)(~m);
       v &= m;
       v += 4;
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /\bcmp\b|\bcmc\b/, f.asm);
  assert.match(f.asm, /sub\s+al,\s*4[\s\S]*sbb(?:\.r)?\s+cl,\s*cl[\s\S]*not\s+cl[\s\S]*and(?:\.r)?\s+al,\s*cl[\s\S]*add\s+al,\s*4/, f.asm);
  for (const x of [0, 1, 3, 4, 5, 10, 255]) {
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax & 0xFF, Math.max(4, x), `x=${x}\n${f.asm}`);
  }
});

// F34c: dos_set_es(dos_get_ds()) emits `push ds; pop es` and verifies inside DS-borrow region
test("F34c: dos_set_es(dos_get_ds()) emits push ds; pop es inside borrowed DS", () => {
  const f = compileV2(
    `uint16_t f(uint16_t seg, uint16_t off) {
       dos_set_ds(seg);
       dos_set_es(dos_get_ds());
       /* @casm loc=ax */ uint16_t v = dos_es_load16(off);
       dos_set_ds(0x1b5a);
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /push\s+ds[\s\S]*pop\s+es/, f.asm);
});

// F35a: switch=dec-chain with dec ax reuses signed flags (jge/jle) instead of jns/js+je
test("F35a: dec-chain range switch reuses signed OF/SF/ZF flags from dec ax", () => {
  const f = compileV2(
    `int16_t f(int16_t x) {
       /* @casm switch=dec-chain */ switch (x) {
         case 1: case 2: case 3: return 10;
         case 4: return 20;
         default: return 0;
       }
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /\bdec\s+ax[\s\S]*\bj[gl]e?\b/, f.asm);
  assert.doesNotMatch(f.asm, /\bjns\b|\bjs\b/, f.asm);
  for (const [x, exp] of [[0, 0], [1, 10], [2, 10], [3, 10], [4, 20], [5, 0], [-1, 0]]) {
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, exp, `x=${x}\n${f.asm}`);
  }
});

// F35b: stackArray + si/di folds directly into `lea dst, [bp+si/di+disp]`
test("F35b: stack array + si/di folds directly into lea dst, [bp+si/di+disp]", () => {
  const f = compileV2(
    `uint16_t f(uint16_t idx) {
       uint8_t buf[64];
       /* @casm loc=di */ uint16_t i = idx;
       /* @casm loc=ax */ uint8_t *p = buf + i;
       return (uint16_t)p;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /lea\s+ax,\s*\[bp\+di-64\]/, f.asm);
});

// F35c: [extend(trunc, 2->1, reg16), store-ind(w=1)] emits direct `mov byte [mem], low8(reg)`
test("F35c: trunc + byte store-ind emits direct low-byte register store", () => {
  const f = compileV2(
    `uint16_t f(uint8_t *dst, uint16_t v) {
       /* @casm loc=si */ uint8_t *p = dst;
       /* @casm loc=cx */ uint16_t c = v;
       p[4] = (uint8_t)c;
       return c;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov\s+(?:byte\s+)?\[si\+4\],\s*cl/, f.asm);
  assert.doesNotMatch(f.asm, /mov(?:\.r)?\s+al,\s*cl/, f.asm);
});

// F35d: per-stack-arg form=imm16 forces 3-byte `push word 0` even with small imm
test("F35d: per-stack-arg form=imm16 emits 3-byte push word 0", () => {
  const f = compileV2(
    `void f(void) {
       sink(0x1b22, (/* @casm form=imm16 */ 0));
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [{
        name: "sink",
        asmTarget: "0x0090",
        convention: "near-caller",
        params: [
          { name: "a", type: UINT16_TYPE },
          { name: "b", type: UINT16_TYPE },
        ],
        returnType: { kind: "void" },
      }],
    },
  );
  assert.match(f.asm, /push\s+word\s+0/, f.asm);
});

// F35e: foldedFarCompare folds 8-bit load-far with non-zero imm8 directly into `cmp byte [es:bx], imm8`
test("F35e: 8-bit load-far non-zero imm8 compare folds into cmp byte [es:bx], 32", () => {
  const f = compileV2(
    `int16_t f(uint8_t __far *p) {
       if (*p == 32) return 1;
       return 0;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /cmp\s+byte\s+\[es:bx\],\s*32/, f.asm);
});

// F36a: [dos_get_ss/ds/es/cs, store-global] folds directly into `mov word [addr], sreg`
test("F36a: dos_get_ss stored to global folds directly into mov word [addr], ss", () => {
  const f = compileV2(
    `void f(void) {
       g_seg = dos_get_ss();
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_seg", address: 0x23f4, type: UINT16_TYPE }],
    },
  );
  assert.match(f.asm, /mov\s+(?:word\s+)?\[9204\],\s*ss/, f.asm);
});

// F36b: [load-global(w=2), divmod] folds directly into `cwd; idiv word [addr]`
test("F36b: load-global feeding divmod folds directly into idiv word [addr]", () => {
  const f = compileV2(
    `int16_t f(int16_t x) {
       return (x + 1) % g_count;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_count", address: 0xa5aa, type: INT16_TYPE }],
    },
  );
  assert.match(f.asm, /cwd[\s\S]*idiv\s+word\s+\[42410\]/, f.asm);
});

// F36c: order=rtl call with `(uint8_t __far *)inner()` pushes trailing args, calls inner, then pushes ds + ax
test("F36c: order=rtl near-to-far nested call pushes trailing args before inner call then push ds; push ax", () => {
  const f = compileV2(
    `void f(uint16_t a, uint16_t b) {
       (/* @casm order=rtl */ outer(a, (uint8_t __far *)inner(), b));
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [
        {
          name: "inner",
          asmTarget: "0x0080",
          convention: "near-caller",
          params: [],
          returnType: makePtrType(UINT8_TYPE),
        },
        {
          name: "outer",
          asmTarget: "0x0090",
          convention: "near-caller",
          params: [
            { name: "x", type: UINT16_TYPE },
            { name: "p", type: makePtrType(UINT8_TYPE, false, "far") },
            { name: "y", type: UINT16_TYPE },
          ],
          returnType: { kind: "void" },
        },
      ],
    },
  );
  assert.match(f.asm, /push\s+(?:word\s+)?\[bp\+6\][\s\S]*call\s+0x0080[\s\S]*push\s+ds[\s\S]*push\s+ax[\s\S]*push\s+(?:word\s+)?\[bp\+4\][\s\S]*call\s+0x0090/, f.asm);
});

// F36d: form=imm8 on reg16 += 0x8000 lowers to high-byte ALU `add ah, 0x80`
test("F36d: form=imm8 on 16-bit high-byte immediate emits add ah, 0x80", () => {
  const f = compileV2(
    `uint16_t f(uint16_t x) {
       /* @casm loc=ax */ uint16_t v = x;
       /* @casm form=imm8 */ v += 0x8000U;
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /add\s+ah,\s*(?:128|-128)/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1234] }).ax, 0x9234, f.asm);
});

// F37a: diamondHoistedCallArgs hoists trailing order=rtl pushes before ternary branch
test("F37a: diamondHoistedCallArgs pushes trailing order=rtl args before ternary branch", () => {
  const f = compileV2(
    `void f(int16_t nation, int16_t father) {
       /* @casm loc=ax */ int16_t coord = nation - 24;
       (/* @casm order=rtl */ create_unit(father == 14 ? 17 : 15, nation, coord, coord));
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [
        {
          name: "create_unit",
          asmTarget: "0x095c",
          convention: "near-caller",
          params: [
            { name: "kind", type: INT16_TYPE },
            { name: "n", type: INT16_TYPE },
            { name: "x", type: INT16_TYPE },
            { name: "y", type: INT16_TYPE },
          ],
          returnType: { kind: "void" },
        },
      ],
    },
  );
  assert.match(f.asm, /push\s+ax[\s\S]*push\s+ax[\s\S]*push\s+(?:word\s+)?\[bp\+4\][\s\S]*cmp\s+word\s+\[bp\+6\],\s*14[\s\S]*mov\s+ax,\s*17[\s\S]*mov\s+ax,\s*15[\s\S]*push\s+ax[\s\S]*call\s+0x095c/, f.asm);
});

// F37b: stage=after-push slides private BP-relative frame store past outgoing pushes
test("F37b: stage=after-push slides mov [bp-N], reg16 past outgoing pushes", () => {
  const f = compileV2(
    `void f(int16_t x) {
       /* @casm loc=stack */ int16_t saved;
       saved = x;
       (/* @casm stage=after-push */ sink(1, 2));
       sink(saved, 0);
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      externs: [
        {
          name: "sink",
          asmTarget: "0x0100",
          convention: "near-caller",
          params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT16_TYPE }],
          returnType: { kind: "void" },
        },
      ],
    },
  );
  assert.match(f.asm, /push\s+byte\s+2[\s\S]*push\s+byte\s+1[\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*call\s+0x0100/, f.asm);
});

// F37g: 32-bit shl by 8..15 uses byte-shuffle (mov dh, dl; mov dl, ah; mov ah, al; sub al, al)
test("F37g: 32-bit shl by 8 emits byte-shuffle instead of 8 single-bit shifts", () => {
  const f = compileV2(
    `uint32_t f(uint32_t x) {
       return x << 8;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov(?:\.r)?\s+dh,\s*dl[\s\S]*mov(?:\.r)?\s+dl,\s*ah[\s\S]*mov(?:\.r)?\s+ah,\s*al[\s\S]*sub(?:\.r)?\s+al,\s*al/, f.asm);
  const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x3456, 0x0012] });
  assert.equal(res.ax, 0x5600, f.asm);
  assert.equal(res.dx, 0x1234, f.asm);
});

// F37j: hi-first order=rtl dos_make_far_ptr stores high word before low word
test("F37j: order=rtl dos_make_far_ptr stores segment before offset", () => {
  const f = compileV2(
    `uint16_t f(void) {
       /* @casm wide=stack */ uint8_t __far *p;
       /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
       (/* @casm order=rtl */ (p = (uint8_t __far *)dos_make_far_ptr(zero, zero)));
       return (uint16_t)(uint32_t)p;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /sub(?:\.r)?\s+ax,\s*ax[\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*mov\s+\[bp-4\],\s*ax/, f.asm);
});

// F38a: a four-use indexed address belongs to the whole wide RMW.
test("F38a: indexed 32-bit RMW emits memory add/adc and sub/sbb", () => {
  for (const [index, op, lowOp, highOp] of [
    ["si", "+", "add", "adc"], ["di", "-", "sub", "sbb"],
  ] as const) {
    for (const pinned of [false, true]) {
      const f = compileV2(
        `void f(uint8_t *base, uint16_t idx, uint32_t amount) {
           /* @casm loc=bx */ uint8_t *b = base;
           /* @casm loc=${index} */ uint16_t i = idx;
           ${pinned ? "/* @casm wide=dx:ax */ uint32_t delta = amount;" : ""}
           *(uint32_t *)(b + i + 4) ${op}= ${pinned ? "delta" : "amount"};
         }`,
        { defaultRegDir: "r" },
      );
      assert.match(f.asm, new RegExp(`\\b${lowOp}\\s+\\[bx\\+${index}\\+4\\],\\s*[a-d]x`), f.asm);
      assert.match(f.asm, new RegExp(`\\b${highOp}\\s+\\[bx\\+${index}\\+6\\],\\s*[a-d]x`), f.asm);
      assert.doesNotMatch(f.asm, /\b(?:add|lea)(?:\.r)?\s+bx,/, f.asm);
      for (const old of [0, 0xffff, 0x12340000, 0xffffffff]) {
        const delta = 0x00010003;
        const res = runX86_16({
          bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 2, delta & 0xffff, delta >>> 16],
          dsWords: new Map([[0x404, 0xdead], [0x406, old & 0xffff], [0x408, old >>> 16], [0x40a, 0xbeef]]),
        });
        const expected = (op === "+" ? old + delta : old - delta) >>> 0;
        assert.equal(new DataView(res.ds.buffer).getUint32(0x406, true), expected, f.asm);
        assert.equal(new DataView(res.ds.buffer).getUint16(0x404, true), 0xdead, f.asm);
        assert.equal(new DataView(res.ds.buffer).getUint16(0x40a, true), 0xbeef, f.asm);
      }
    }
  }
});

// F38b: unsigned and signed byte promotions have the same truncated NEG.
test("F38b: promoted 8-bit negation emits neg al without a word extension", () => {
  for (const type of ["uint8_t", "int8_t"]) {
    const f = compileV2(
      `${type} f(${type} x) {
         /* @casm loc=al */ ${type} v = x;
         return (${type})-v;
       }`,
      { defaultRegDir: "r" },
    );
    assert.match(f.asm, /\bneg\s+al\b/, f.asm);
    assert.doesNotMatch(f.asm, /\bneg\s+ax\b|\bcbw\b|\bsub(?:\.r)?\s+ah,\s*ah/, f.asm);
    assert.ok(f.bytes.some((byte, i) => byte === 0xf6 && f.bytes[i + 1] === 0xd8), f.asm);
    for (let x = 0; x < 256; x++) {
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).al, (-x) & 255, f.asm);
    }
  }
});

// F38c: both additions disappear, along with the explicit ES load.
test("F38c: explicit ES base/index/displacement load folds into all five word ALUs", () => {
  const operators = [
    ["+", "add", (a: number, b: number) => a + b],
    ["-", "sub", (a: number, b: number) => a - b],
    ["&", "and", (a: number, b: number) => a & b],
    ["|", "or", (a: number, b: number) => a | b],
    ["^", "xor", (a: number, b: number) => a ^ b],
  ] as const;
  for (const [symbol, instruction, compute] of operators) {
    const f = compileV2(
      `uint16_t f(uint16_t base, uint16_t idx, uint16_t x) {
         dos_set_es(0x5000);
         /* @casm loc=bx */ uint16_t b = base;
         /* @casm loc=si */ uint16_t i = idx;
         /* @casm loc=ax */ uint16_t v = x;
         return v ${symbol} dos_es_load16(b + i + 4);
       }`,
      { defaultRegDir: "r" },
    );
    assert.match(f.asm, new RegExp(`\\b${instruction}\\s+ax,\\s*\\[es:bx\\+si\\+4\\]`), f.asm);
    assert.doesNotMatch(f.asm, /\bmov(?:\.r)?\s+\w+,\s*\[es:/, f.asm);
    const res = runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 2, 0xf123],
      farSegs: new Map([[0x5000, new Map([[0x406, 0x34], [0x407, 0x12]])]]),
    });
    assert.equal(res.ax, compute(0xf123, 0x1234) & 0xffff, f.asm);
  }
});

// F38d: LES pairs and explicit ES offsets can feed either multiply encoding.
test("F38d: far word loads fold into implicit and immediate memory multiply", () => {
  const globals = [{ name: "g", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") }];
  const cases = [
    [`uint16_t f(uint16_t x) {
        /* @casm loc=ax */ uint16_t v = x;
        return v * (/* @casm seg=es */ g[2]);
      }`, /mul\s+word\s+\[es:bx\+4\]/, [3], 3],
    [`uint16_t f(void) {
        return (/* @casm seg=es */ g[2]) * 7;
      }`, /imul\s+ax,\s*\[es:bx\+4\],\s*7/, [], 7],
    [`int16_t f(uint16_t off, int16_t x) {
        dos_set_es(0x5000);
        /* @casm loc=bx */ uint16_t b = off;
        /* @casm loc=ax */ int16_t v = x;
        return v * (int16_t)dos_es_load16(b + 4);
      }`, /imul\s+word\s+\[es:bx\+4\]/, [0x400, 3], 3],
  ] as const;
  for (const [source, encoding, stackArgs, factor] of cases) {
    const f = compileV2(source, { defaultRegDir: "r", globals });
    assert.match(f.asm, encoding, f.asm);
    assert.doesNotMatch(f.asm, /\bmov(?:\.r)?\s+\w+,\s*\[es:/, f.asm);
    for (const n of [0, 42, 0xfffd]) {
      const res = runX86_16({
        bytes: f.bytes, convention: "near-caller", stackArgs,
        dsWords: new Map([[0x300, 0x400], [0x302, 0x5000]]),
        farSegs: new Map([[0x5000, new Map([[0x404, n & 255], [0x405, n >>> 8]])]]),
      });
      assert.equal(res.ax, (n * factor) & 0xffff, f.asm);
    }
  }
});

// F38e: the preselected pointer pair is still eligible for a branch compare.
test("F38e: explicit far pair loads fold into word branch compares", () => {
  const globals = [{ name: "g", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") }];
  const cases = [
    [`uint16_t f(uint16_t x) {
        if ((/* @casm seg=es */ g[2]) == 42) return 1;
        return 0;
      }`, /cmp\s+word\s+\[es:bx\+4\],\s*42/, (x: number) => x === 42, 0],
    [`uint16_t f(uint16_t x) {
        /* @casm loc=ax */ uint16_t v = x;
        if (v < (/* @casm seg=es */ g[2])) return 1;
        return 0;
      }`, /cmp\s+ax,\s*\[es:bx\+4\]/, (x: number) => 42 < x, 42],
    [`uint16_t f(uint16_t x) {
        /* @casm loc=bx */ uint16_t v = x;
        if ((/* @casm seg=ds */ g[2]) < v) return 1;
        return 0;
      }`, /cmp\s+\[(?:si|di)\+4\],\s*bx/, (x: number) => x < 42, 42],
  ] as const;
  for (const [source, encoding, predicate, arg] of cases) {
    const f = compileV2(source, { defaultRegDir: "r", globals });
    assert.match(f.asm, encoding, f.asm);
    assert.doesNotMatch(f.asm, /\bmov(?:\.r)?\s+\w+,\s*\[es:/, f.asm);
    for (const n of [0, 41, 42, 43, 0xffff]) {
      const res = runX86_16({
        bytes: f.bytes, convention: "near-caller", stackArgs: [arg],
        dsWords: new Map([[0x300, 0x400], [0x302, 0x5000]]),
        farSegs: new Map([[0x5000, new Map([[0x404, n & 255], [0x405, n >>> 8]])]]),
      });
      assert.equal(res.ax, Number(predicate(n)), f.asm);
    }
  }
});

// F38f: callee-cleanup calls compute register arguments after outgoing pushes.
test("F38f: defer far-field and pure register setup past mixed stack arguments", () => {
  const params = ["a", "b", "c"].map(name => ({ name, type: INT16_TYPE }));
  const outer = { name: "outer", asmTarget: "0x0100", convention: "near-callee" as const,
    regArgs: ["ax", "dx"] as const, params, returnType: INT16_TYPE };
  const inner = { name: "inner", asmTarget: "0x0080", convention: "near-caller" as const,
    params: [{ name: "x", type: INT16_TYPE }], returnType: INT16_TYPE };
  const far = compileV2(
    `int16_t f(uint16_t __far *sprite, int16_t n) {
       return /* @casm order=rtl */ outer(n, sprite[1], 7);
     }`, { defaultRegDir: "r", externs: [outer] });
  assert.match(far.asm, /push byte 7[\s\S]*les bx, \[bp\+4\][\s\S]*mov dx, \[es:bx\+2\][\s\S]*call 0x0100/, far.asm);
  assert.equal(runX86_16({
    bytes: far.bytes, convention: "near-caller", stackArgs: [0x200, 0x4000, 11],
    farSegs: new Map([[0x4000, new Map([[0x202, 21], [0x203, 0]])]]),
    externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2, fn: s => {
      assert.equal(s.regs.ax, 11);
      assert.equal(s.regs.dx, 21);
      return s.readStack16(0);
    } }],
  }).ax, 7);
  const options = { defaultRegDir: "r" as const, externs: [outer, inner] };
  const nested = compileV2(
    `int16_t f(int16_t x) { return /* @casm order=rtl */ outer(x+3, x+4, inner(x)); }`, options);
  assert.match(nested.asm, /call 0x0080[\s\S]*push ax[\s\S]*add ax, 3[\s\S]*add dx, 4[\s\S]*call 0x0100/, nested.asm);
  assert.doesNotMatch(nested.asm, /push (?:si|di)/, nested.asm);
  assert.equal(runX86_16({
    bytes: nested.bytes, convention: "near-caller", stackArgs: [10],
    externs: [
      { address: 0x80, convention: "near-caller", stackBytes: 2, fn: s => 2 * s.readStack16(0) },
      { address: 0x100, convention: "near-callee", stackBytes: 2, fn: s => {
        assert.equal(s.regs.ax, 13); assert.equal(s.regs.dx, 14); return s.readStack16(0);
      } },
    ],
  }).ax, 20);
  // Memory read must remain before the nested call, even if its arithmetic
  // consumer can be deferred. The call deliberately changes the global.
  const barrier = compileV2(
    `int16_t f(int16_t x) { return /* @casm order=rtl */ outer(g+3, x+4, inner(x)); }`,
    { ...options, globals: [{ name: "g", type: INT16_TYPE, address: 0x220 }] });
  assert.match(barrier.asm, /mov [a-z]+, \[544\][\s\S]*call 0x0080/, barrier.asm);
  assert.equal(runX86_16({
    bytes: barrier.bytes, convention: "near-caller", stackArgs: [10], dsWords: new Map([[0x220, 30]]),
    externs: [
      { address: 0x80, convention: "near-caller", stackBytes: 2, fn: s => { s.writeDs16(0x220, 50); return 20; } },
      { address: 0x100, convention: "near-callee", stackBytes: 2, fn: s => s.regs.ax },
    ],
  }).ax, 33);
});

// F38g: keep NEG in the nested-call slice, with a far read to its right.
test("F38g: order=rtl pushes far arguments before a nested negated call", () => {
  const f = compileV2(
    `int16_t f(uint16_t __far *p, int16_t x) {
       return /* @casm order=rtl */ outer(-inner(x), p[1], 7);
     }`,
    { defaultRegDir: "r", externs: [
      { name: "inner", asmTarget: "0x0080", convention: "near-caller",
        params: [{ name: "x", type: INT16_TYPE }], returnType: INT16_TYPE },
      { name: "outer", asmTarget: "0x0100", convention: "near-caller",
        params: ["a", "b", "c"].map(name => ({ name, type: INT16_TYPE })), returnType: INT16_TYPE },
    ] });
  assert.match(f.asm, /push byte 7[\s\S]*push word \[es:bx\+2\][\s\S]*call 0x0080[\s\S]*neg ax[\s\S]*push ax[\s\S]*call 0x0100/, f.asm);
  assert.equal(runX86_16({
    bytes: f.bytes, convention: "near-caller", stackArgs: [0x200, 0x4000, 5],
    farSegs: new Map([[0x4000, new Map([[0x202, 9], [0x203, 0]])]]),
    externs: [
      { address: 0x80, convention: "near-caller", stackBytes: 2, fn: s => s.readStack16(0) + 1 },
      { address: 0x100, convention: "near-caller", stackBytes: 6, fn: s => {
        assert.equal(s.readStack16(0), 0xfffa);
        assert.equal(s.readStack16(2), 9);
        assert.equal(s.readStack16(4), 7);
        return 42;
      } },
    ],
  }).ax, 42);
  const store = compileV2(
    `int16_t f(uint16_t __far *p, int16_t x) {
       return /* @casm order=rtl */ outer(-inner(x), (p[1]=7), p[1]);
     }`, { defaultRegDir: "r", externs: [
      { name: "inner", asmTarget: "0x0080", convention: "near-caller",
        params: [{ name: "x", type: INT16_TYPE }], returnType: INT16_TYPE },
      { name: "outer", asmTarget: "0x0100", convention: "near-caller",
        params: ["a", "b", "c"].map(name => ({ name, type: INT16_TYPE })), returnType: INT16_TYPE },
    ] });
  // A preceding store is a barrier for the far-read slice.
  assert.match(store.asm, /call 0x0080[\s\S]*mov word \[es:bx\+2\], 7[\s\S]*push word \[es:bx\+2\]/, store.asm);
});

// F38h: the dying AX word becomes two independently live byte lanes.
test("F38h: xchg byte unpack atomically defines AL and AH without shifts", () => {
  const f = compileV2(
    `uint16_t f(uint16_t x) {
       /* @casm loc=ax */ uint16_t pair = casm_xchg_al_ah(x);
       /* @casm loc=al */ uint8_t low = (uint8_t)pair;
       /* @casm loc=ah */ uint8_t high = (uint8_t)(pair >> 8);
       return (uint16_t)(low + 2 * high);
     }`, { defaultRegDir: "r" });
  assert.match(f.asm, /xchg (?:al, ah|ah, al)/, f.asm);
  assert.doesNotMatch(f.asm, /\bshr\b/, f.asm);
  for (const x of [0, 0x1234, 0xff00, 0x00ff, 0xffff]) {
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax,
      (x >> 8) + 2 * (x & 0xff), f.asm);
  }
  const mixed = compileV2(
    `uint16_t f(uint16_t x) {
       /* @casm loc=ax */ uint16_t pair = casm_xchg_al_ah(x);
       /* @casm loc=al */ uint8_t low = (uint8_t)pair;
       /* @casm loc=ah */ uint8_t high = (uint8_t)(pair >> 8);
       return /* @casm order=rtl */ sink(low, high, 7);
     }`, { defaultRegDir: "r", externs: [{
      name: "sink", asmTarget: "0x0100", convention: "near-callee", regArgs: ["ax", "dx"],
      params: [{ name: "lo", type: UINT8_TYPE }, { name: "hi", type: UINT8_TYPE }, { name: "n", type: UINT16_TYPE }],
      returnType: UINT16_TYPE,
    }] });
  assert.equal(runX86_16({
    bytes: mixed.bytes, convention: "near-caller", stackArgs: [0x1234],
    externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2,
      fn: s => (s.regs.ax & 0xff) + 2 * (s.regs.dx & 0xff) + s.readStack16(0) }],
  }).ax, 0x12 + 2 * 0x34 + 7);
});

// F38i: two different source argument orders name the same physical ABI.
test("F38i: shared non-fallthrough call tails ignore stub register ordering", () => {
  const stub = (name: string, regArgs: readonly ("ax" | "dx")[]) => ({
    name, regArgs, asmTarget: "0x0100", convention: "near-caller" as const,
    params: ["a", "b", "c"].map(name => ({ name, type: INT16_TYPE })), returnType: INT16_TYPE,
  });
  const f = compileV2(
    `int16_t f(int16_t x) {
       int16_t r;
       if (x == 1) { r = /* @casm form=shared-call */ left(1, 2, 3); goto done; }
       if (x == 2) { r = /* @casm form=shared-call */ right(4, 5, 6); goto done; }
       r = 9;
     done: return r + 1;
     }`, { defaultRegDir: "r", externs: [stub("left", ["ax", "dx"]), stub("right", ["dx", "ax"])] });
  assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1, f.asm);
  assert.match(f.asm, /jmp short \.shared_call_/, f.asm);
  assert.match(f.asm, /\.shared_call_\d+:[\s\S]*call 0x0100[\s\S]*jmp short \.label_done_/, f.asm);
  for (const [x, expected] of [[0, 10], [1, 124], [2, 547]]) {
    assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [x],
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 2,
        fn: s => 100 * s.regs.ax + 10 * s.regs.dx + s.readStack16(0) }],
    }).ax, expected, f.asm);
  }
});

// F38j: indexed [bx+si+disp] load-ind folds directly into 16-bit register ALU (`sub cx, [bx+si+disp]`)
test("F38j: indexed [bx+si+disp] word load folds directly into register sub", () => {
  const f = compileV2(
    `int16_t f(uint8_t *base, int16_t idx, int16_t acc) {
       /* @casm loc=bx */ uint8_t *p = base;
       /* @casm loc=si */ uint16_t off = (uint16_t)(idx << 1);
       /* @casm loc=cx */ int16_t v = acc;
       v -= *(int16_t *)(p + off + 0x9a);
       return v;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /sub\s+cx,\s*(?:word\s+)?\[bx\+si\+154\]/, f.asm);
});

// F39a: unsigned variable byte shift and carry rounding with CX live.
test("F39a: variable byte SHR uses a saved word count; rounded SHR preserves CF through POP", () => {
  for (const rounded of [false, true]) {
    const f = compileV2(
      `uint8_t f(uint8_t x, uint16_t n) {
         /* @casm loc=al */ uint8_t a = x;
         /* @casm loc=cx */ uint16_t c = n + 1;
         ${rounded ? "a = casm_shr_round8(a, n);" : "a >>= n;"}
         return a + (uint8_t)c;
       }`, { defaultRegDir: "r" },
    );
    assert.match(f.asm, /push cx\s+mov cx, \[bp\+6\]\s+shr al, cl\s+pop cx/);
    assert.doesNotMatch(f.asm, /sar ax|sub(?:\.r)? ah, ah/);
    if (rounded) assert.match(f.asm, /pop cx\s+adc al, 0/);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0xd2, 0xe8])));
    for (const x of [0, 1, 3, 127, 128, 255]) {
      for (let n = rounded ? 1 : 0; n <= (rounded ? 8 : 15); n++) {
        const expected = ((x >>> n) + (rounded ? (x >>> (n - 1)) & 1 : 0) + n + 1) & 255;
        assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, n] }).al, expected, f.asm);
      }
    }
  }
  const cast = compileV2("uint8_t f(uint16_t x, uint16_t n) { return (uint8_t)((uint8_t)x >> n); }",
    { defaultRegDir: "r" });
  assert.match(cast.asm, /shr al, cl/);
  assert.equal(runX86_16({ bytes: cast.bytes, convention: "near-caller", stackArgs: [0xff80, 2] }).al, 32);
  const byteCount = compileV2("uint8_t f(uint8_t x, uint8_t n) { return x >> n; }",
    { defaultRegDir: "r" });
  assert.match(byteCount.asm, /shr al, cl/);
  assert.equal(runX86_16({ bytes: byteCount.bytes, convention: "near-caller", stackArgs: [128, 3] }).al, 16);
  assert.throws(() => compileV2("uint8_t f(uint8_t x) { return casm_shr_round8(x, 0); }"),
    /count must be in 1\.\.8/);
});

// F39b: saturation uses the subtract's carry; STOSB preserves result ZF.
test("F39b: saturating SUB and flag reuse across STOSB", () => {
  for (const registerRhs of [false, true]) {
    const f = compileV2(
      `uint8_t f(uint8_t x, uint8_t y) {
         /* @casm loc=al */ uint8_t a = x;
         ${registerRhs ? "/* @casm loc=dl */ uint8_t b = y;" : ""}
         if (a < ${registerRhs ? "b" : "y"}) a = 0;
         else a -= ${registerRhs ? "b" : "y"};
         return a;
       }`, { defaultRegDir: "r" },
    );
    assert.match(f.asm, /sub(?:\.r)? al, (?:dl|\[bp\+6\])\s+jae [^\n]+\s+[^\n]+:\s+xor al, al/);
    assert.doesNotMatch(f.asm, /\bcmp\b/);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x73, 0x02])));
    for (const a of [0, 1, 127, 128, 255]) for (const b of [0, 1, 127, 128, 255])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a, b] }).al, Math.max(0, a - b));
  }
  for (const [op, result] of [
    ["-", (x: number) => (x - 1) & 255],
    ["+", (x: number) => (x + 1) & 255],
    ["^", (x: number) => x ^ 1],
    ["|", (x: number) => x | 1],
  ] as const) for (const predicate of ["==", "!="]) {
    const f = compileV2(
      `uint8_t f(uint8_t x, uint16_t p) {
         /* @casm loc=al */ uint8_t a = x;
         /* @casm loc=di */ uint16_t q = p;
         dos_set_es(dos_get_ds()); dos_clear_direction_flag();
         a ${op}= 1; q = casm_stosb(q, a);
         if (a ${predicate} 0) return 7;
         return a;
       }`, { defaultRegDir: "r" },
    );
    assert.match(f.asm, /stosb\s+j(?:e|ne|z|nz) /);
    assert.doesNotMatch(f.asm, /cmp al, 0/);
    for (const x of [0, 1, 128, 255]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, 0x400] });
      const v = result(x);
      assert.equal(r.al, (predicate === "==" ? v === 0 : v !== 0) ? 7 : v, f.asm);
      assert.equal(r.ds[0x400], v);
    }
  }
  const overwritten = compileV2(`uint8_t f(uint8_t x, uint16_t p) {
    /* @casm loc=al */ uint8_t a = x;
    /* @casm loc=di */ uint16_t q = p;
    dos_set_es(dos_get_ds()); dos_clear_direction_flag();
    a -= 1; q = casm_stosb(q, a); a = 2;
    if (a == 0) return 7;
    return a;
  }`, { defaultRegDir: "r" });
  assert.match(overwritten.asm, /stosb\s+mov al, 2\s+cmp al, 0/);
  assert.equal(runX86_16({ bytes: overwritten.bytes, convention: "near-caller", stackArgs: [1, 0x400] }).al, 2);
});

// F39c: a wide assignment is one C argument, not two independent words.
test("F39c: RTL far-pointer assignment loads DX:AX, writes both frame words, then pushes the pair", () => {
  const farPtr = makePtrType(UINT8_TYPE, false, "far");
  const f = compileV2(
    `uint32_t f(uint8_t __far *x) {
       /* @casm wide=stack */ uint8_t __far *src;
       (/* @casm order=rtl */ sink(src = x));
       return (uint32_t)src;
     }`,
    { defaultRegDir: "r", externs: [{
      name: "sink", asmTarget: "0x0100", convention: "near-callee",
      params: [{ name: "p", type: farPtr }], returnType: { kind: "void" },
    }] },
  );
  assert.match(f.asm, /mov ax, \[bp\+4\]\s+mov dx, \[bp\+6\]\s+mov \[bp-4\], ax\s+mov \[bp-2\], dx\s+push dx\s+push ax\s+call /);
  for (const [lo, hi] of [[0, 0], [0x1234, 0xabcd], [0xffff, 0x8000]]) {
    let calls = 0;
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [lo, hi], externs: [{
      address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
        calls++;
        assert.equal(ctx.readStack16(0), lo);
        assert.equal(ctx.readStack16(2), hi);
      },
    }] });
    assert.equal(calls, 1);
    assert.equal(r.ax, lo);
    assert.equal(r.dx, hi);
  }
});

// F39d: a boolean 0/1 and a negated boolean 0/-1 have distinct semantics.
test("F39d: byte borrow booleans/masks and pinned CL load-shift-zext", () => {
  for (const [expr, expected, tail] of [
    ["(uint8_t)(a < 1)", (x: number) => Number(x === 0), /sbb\.r al, al\s+neg al/],
    ["(uint8_t)(a != 0)", (x: number) => Number(x !== 0), /sbb\.r al, al\s+inc al/],
    ["-(uint8_t)(a < 1)", (x: number) => x === 0 ? 255 : 0, /sbb\.r al, al\s+pop bp/],
  ] as const) {
    const f = compileV2(`uint8_t f(uint8_t x) { /* @casm loc=al */ uint8_t a=x; return ${expr}; }`,
      { defaultRegDir: "r" });
    assert.match(f.asm, /cmp al, 1/);
    assert.match(f.asm, tail);
    if (expr === "(uint8_t)(a < 1)")
      assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x1a, 0xc0, 0xf6, 0xd8])));
    for (const x of [0, 1, 2, 127, 128, 255])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).al, expected(x));
  }
  const f = compileV2(`uint16_t f(uint8_t *p) {
    /* @casm loc=cx */ uint16_t a = *p >> 1; return a;
  }`, { defaultRegDir: "r" });
  assert.match(f.asm, /mov cl, \[bx\]\s+shr cl, 1\s+sub\.r ch, ch/);
  for (const x of [0, 1, 127, 128, 255])
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400],
      dsInit: new Map([[0x400, x]]) }).ax, x >>> 1);
  const byte = compileV2(`uint8_t f(uint8_t *p) {
    /* @casm loc=cl */ uint8_t a = *p >> 1; return a;
  }`, { defaultRegDir: "r" });
  assert.match(byte.asm, /mov cl, \[bx\]\s+shr cl, 1/);
  assert.equal(runX86_16({ bytes: byte.bytes, convention: "near-caller", stackArgs: [0x400],
    dsInit: new Map([[0x400, 255]]) }).al, 127);
});

// F39e: stage=after-push cannot override an outgoing argument dependency.
test("F39e: after-push must not delay a SI/DI transfer past pushes reading its new value", () => {
  for (const loc of ["si", "di"]) {
    const f = compileV2(
      `uint16_t f(uint16_t x, uint16_t y) {
         /* @casm loc=${loc} */ uint16_t a = x;
         /* @casm loc=ax */ uint16_t b = y;
         a = b;
         (/* @casm stage=after-push */ sink(a, a));
         return a;
       }`,
      { defaultRegDir: "r", externs: [{
        name: "sink", asmTarget: "0x0100", convention: "near-callee",
        params: [{ name: "a", type: UINT16_TYPE }, { name: "b", type: UINT16_TYPE }], returnType: { kind: "void" },
      }] },
    );
    assert.match(f.asm, new RegExp(`mov\\.r ${loc}, ax\\s+push ${loc}\\s+push ${loc}\\s+call`));
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x1234, 0xabcd], externs: [{
      address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
        assert.deepEqual([ctx.readStack16(0), ctx.readStack16(2)], [0xabcd, 0xabcd]);
        assert.equal(ctx.regs[loc as "si" | "di"], 0xabcd);
      },
    }] });
    assert.equal(r.ax, 0xabcd);

    // An independent push sequence is still a legal slide target.
    const independent = compileV2(
      `uint16_t f(uint16_t x, uint16_t y) {
         /* @casm loc=${loc} */ uint16_t a = x;
         /* @casm loc=ax */ uint16_t b = y;
         a = b;
         (/* @casm stage=after-push */ sink(x, y));
         return a;
       }`,
      { defaultRegDir: "r", externs: [{
        name: "sink", asmTarget: "0x0100", convention: "near-callee",
        params: [{ name: "a", type: UINT16_TYPE }, { name: "b", type: UINT16_TYPE }], returnType: { kind: "void" },
      }] },
    );
    assert.match(independent.asm, new RegExp(`push word \\[bp\\+6\\]\\s+push word \\[bp\\+4\\]\\s+mov\\.r ${loc}, ax\\s+call`));
    assert.equal(runX86_16({ bytes: independent.bytes, convention: "near-caller", stackArgs: [0x1234, 0xabcd], externs: [{
      address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
        assert.deepEqual([ctx.readStack16(0), ctx.readStack16(2)], [0x1234, 0xabcd]);
        assert.equal(ctx.regs[loc as "si" | "di"], 0xabcd);
      },
    }] }).ax, 0xabcd);
  }
});

// F40e: an adjacent far word read is consumed by the outgoing stack push.
test("F40e: nested RTL and ordinary calls push a far word directly from a split pair", () => {
  const options = { defaultRegDir: "r" as const, externs: [
    { name: "inner", asmTarget: "0x0080", convention: "near-caller" as const,
      params: [{ name: "x", type: UINT16_TYPE }], returnType: UINT16_TYPE },
    { name: "outer", asmTarget: "0x0100", convention: "near-caller" as const,
      params: ["x", "y"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE },
  ] };
  for (const rtl of [false, true]) for (const index of [0, 1]) {
    const expr = rtl ? `/* @casm order=rtl */ outer(inner(p[${index}]), 7)` : `inner(p[${index}])`;
    const source = `uint16_t f(uint16_t pair_segment, uint16_t pair_offset) {
         /* @casm wide=stack */ uint16_t __far *p =
           (uint16_t __far *)casm_make32(pair_segment, pair_offset);
         return ${expr};
       }`;
    const f = compileV2(source, options);
    if (!rtl && index === 0) {
      const legacy = compileV2(source, { ...options, preserveLegacyBodyEncoding: true });
      assert.match(legacy.asm, /les bx, \[bp-4\]\n  mov ax, \[es:bx\]\n  push ax/, legacy.asm);
      assert.equal(f.bytes.length, legacy.bytes.length - 1, f.asm);
    }
    assert.match(f.asm, /les bx, \[bp-4\]\n  push word \[es:bx(?:\+2)?\]\n  call 0x0080/, f.asm);
    const hex = Buffer.from(f.bytes).toString("hex");
    assert.ok(hex.includes(index === 0 ? "c45efc26ff37e8" : "c45efc26ff7702e8"), f.asm);
    assert.doesNotMatch(f.asm, /mov ax, \[es:bx/, f.asm);
    const r = runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [0x4000, 0x200],
      farSegs: new Map([[0x4000, new Map([[0x200, 0x34], [0x201, 0x12], [0x202, 0xcd], [0x203, 0xab]])]]),
      externs: [
        { address: 0x80, convention: "near-caller", stackBytes: 2, fn: s => {
          assert.equal(s.readStack16(0), index === 0 ? 0x1234 : 0xabcd);
          return 42;
        } },
        { address: 0x100, convention: "near-caller", stackBytes: 4, fn: s => {
          assert.equal(s.readStack16(0), 42);
          assert.equal(s.readStack16(2), 7);
          return 49;
        } },
      ],
    });
    assert.equal(r.ax, rtl ? 49 : 42, f.asm);
  }
});

// F40f: thread the private default edge, including holes in the dense table.
test("F40f: dense switch skips an empty default trampoline", () => {
  const longCase = Array.from({ length: 45 }, (_, i) => `x += ${i + 1};`).join("");
  const source = `uint16_t f(uint16_t x) {
    /* @casm switch=dense form=switch-head branch=near */ switch (x) {
      case 1: return 11;
      case 3: ${longCase} return x;
      case 4: goto done;
      default: x = x; goto done;
    }
    done: return 99;
  }`;
  const baseline = compileV2(source, { defaultRegDir: "r" });
  const dispatch = [...baseline.lir.blocks.values()].find(b => b.term.kind === "switch-table")!;
  assert.equal(dispatch.term.kind, "switch-table");
  const trampoline = baseline.lir.blocks.get(dispatch.term.defaultTarget)!;
  assert.equal(trampoline.term.kind, "jump");
  const target = baseline.lir.blocks.get(trampoline.term.target)!.label;
  // LIR construction normally threads empty jumps already. Keep this block
  // through that pass with a self-copy, then remove the no-op to exercise the
  // selector's late empty-block case without changing allocation or meaning.
  assert.equal(trampoline.insts.length, 1);
  const blocks = new Map(baseline.lir.blocks);
  blocks.set(trampoline.id, { ...trampoline, insts: [] });
  const hints = parseV2Function(source).hints;
  hints.consume("lir", dispatch.term.controlNodeId!, "switch");
  const mir = selectMir({ ...baseline.allocated, lir: { ...baseline.lir, blocks } }, hints, "r", true);
  verifyMir(mir);
  hints.assertAllConsumed();
  const f = emitAndAssemble(mir);
  assert.ok(baseline.asm.includes(`.${trampoline.label}:\n  jmp near .${target}`), baseline.asm);
  assert.ok(f.asm.includes(`jmp near .${target}\n.sw_dispatch_`), f.asm);
  assert.ok(!f.asm.includes(trampoline.label), f.asm);
  assert.equal(mir.dataTables![0].targetLabels[1], target); // case 2 is a default hole
  assert.equal(f.bytes.length, baseline.bytes.length - 3, f.asm);
  const paddedHints = parseV2Function(source).hints;
  paddedHints.consume("lir", dispatch.term.controlNodeId!, "switch");
  paddedHints.attach("stmt", trampoline.term.origin.nodeId,
    [{ key: "pad", value: "nop", span: trampoline.term.origin.span }]);
  const padded = selectMir({ ...baseline.allocated, lir: { ...baseline.lir, blocks } }, paddedHints, "r", true);
  verifyMir(padded);
  paddedHints.assertAllConsumed();
  assert.ok(padded.blocks.some(b => b.label === trampoline.label), "padded default must remain");
  for (const [x, expected] of [[0, 99], [1, 11], [2, 99], [3, 1038], [4, 99], [5, 99], [65535, 99]]) {
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, expected, f.asm);
  }
});

// F40a: explicit displacement width survives MIR, assembly and execution.
test("F40a: force LEA disp16 even for zero displacement", () => {
  for (const [form, offset, encoding] of [
    ["lea", 0, "8d3f"],
    ["imm16", 0, "8dbf0000"],
    ["lea-imm16", 0, "8dbf0000"],
    ["lea-imm16", 2, "8dbf0200"],
  ] as const) {
    const f = compileV2(
      `uint8_t *f(uint8_t *p) {
         /* @casm loc=bx */ uint8_t *b = p;
         /* @casm loc=di */ uint8_t *d = /* @casm form=${form} */ (b+${offset});
         return d;
       }`, { defaultRegDir: "r" });
    const lea = f.mir.blocks.flatMap(b => b.insts).find(i => i.op === "lea");
    assert.equal(lea?.operands[1]?.kind, "mem", f.asm);
    if (lea?.operands[1]?.kind === "mem")
      assert.equal(lea.operands[1].dispWidth, form === "lea" ? undefined : 2, f.asm);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from(encoding, "hex")), f.asm);
    if (form !== "lea") assert.match(f.asm, /lea di, \[bx\+word [02]\]/, f.asm);
    for (const p of [0, 0x1234, 0xffff])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [p] }).ax,
        (p + offset) & 0xffff);
  }
});

// F40b: different targets retain distinct calls, but share caller cleanup.
test("F40b: cross-callee shared-call merges cleanup without merging callees", () => {
  for (const [frame, nargs] of [["", 2], ["/* @casm save=si */", 1], ["/* @casm frame=enter ret=leave */", 2]] as const) {
    const params = Array.from({ length: nargs }, (_, i) => ({ name: "p" + i, type: INT16_TYPE }));
    const f = compileV2(
      `${frame} int16_t f(int16_t x) {
         if (x) return /* @casm form=shared-call */ left(x${nargs === 2 ? ", 1" : ""});
         return /* @casm form=shared-call */ right(x${nargs === 2 ? ", 2" : ""});
       }`, { defaultRegDir: "r", convention: "far-caller", externs: [
        { name: "left", asmTarget: "0x0100", convention: "near-caller", params, returnType: INT16_TYPE },
        { name: "right", asmTarget: "0x0200", convention: "near-caller", params, returnType: INT16_TYPE },
      ] });
    assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 2, f.asm);
    assert.equal((f.asm.match(/add sp, /g) ?? []).length, 1, f.asm);
    assert.match(f.asm, new RegExp("call 0x0100\\n  jmp short \\.shared_cleanup_\\d+[\\s\\S]*call 0x0200\\n\\.shared_cleanup_\\d+:\\n  add sp, " + 2*nargs), f.asm);
    for (const x of [0, 3]) {
      const res = runX86_16({ bytes: f.bytes, convention: "far-caller", stackArgs: [x], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 2*nargs, fn: s => {
          assert.equal(s.readStack16(0), x);
          if (nargs === 2) assert.equal(s.readStack16(2), 1);
          return 42;
        } },
        { address: 0x200, convention: "near-caller", stackBytes: 2*nargs, fn: s => {
          assert.equal(s.readStack16(0), x);
          if (nargs === 2) assert.equal(s.readStack16(2), 2);
          return 77;
        } },
      ] });
      assert.equal(res.ax, x ? 42 : 77);
    }
  }

  const params = ["a", "b"].map(name => ({ name, type: INT16_TYPE }));
  const externs = [
    { name: "left", asmTarget: "0x0100", convention: "near-caller" as const, params, returnType: INT16_TYPE },
    { name: "right", asmTarget: "0x0200", convention: "near-caller" as const, params, returnType: INT16_TYPE },
  ];
  const mixed = compileV2(`int16_t f(int16_t x) {
      int16_t r;
      if (x == 1) { r = /* @casm form=shared-call */ left(x, 1); goto done; }
      if (x == 2) { r = /* @casm form=shared-call */ left(x, 2); goto done; }
      r = /* @casm form=shared-call */ right(x, 3);
    done: return r + 1;
  }`, { defaultRegDir: "r", convention: "far-caller", externs });
  assert.equal(mixed.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 2, mixed.asm);
  assert.equal((mixed.asm.match(/add sp, 4/g) ?? []).length, 1, mixed.asm);
  assert.match(mixed.asm, /\.shared_call_\d+:[\s\S]*\.shared_cleanup_\d+:/, mixed.asm);
  for (const x of [0, 1, 2]) {
    assert.equal(runX86_16({
      bytes: mixed.bytes, convention: "far-caller", stackArgs: [x], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 4,
          fn: s => 10 * s.readStack16(0) + s.readStack16(2) },
        { address: 0x200, convention: "near-caller", stackBytes: 4,
          fn: s => 100 + s.readStack16(0) + s.readStack16(2) },
      ],
    }).ax, x ? 11*x + 1 : 104);
  }
});

// F40c: preserve AX while assigning and pushing a CX-resident far offset.
test("F40c: RTL CX assignment pushes CX and permits after-push AX save", () => {
  for (const global of [false, true]) {
    const f = compileV2(
      `void f(${global ? "" : "uint8_t *p, "}int16_t n) {
         /* @casm loc=cx */ uint8_t *col_name;
         /* @casm loc=ax */ int16_t a = n;
         /* @casm loc=si */ int16_t s = a;
         (/* @casm order=rtl stage=after-push */ sink((uint8_t __far *)(col_name = p + 2)));
         use_saved(s);
       }`, { defaultRegDir: "r", globals: global ? [{ name: "p", address: 0x222, type: makePtrType(UINT8_TYPE) }] : [],
        externs: [
          { name: "sink", asmTarget: "0x0100", convention: "near-caller", params: [
            { name: "name", type: makePtrType(UINT8_TYPE, false, "far") }], returnType: { kind: "void" } },
          { name: "use_saved", asmTarget: "0x0200", convention: "near-caller",
            params: [{ name: "v", type: INT16_TYPE }], returnType: { kind: "void" } },
        ] });
    assert.match(f.asm, /mov cx, \[(?:bp\+4|546)\]\n  inc cx\n  inc cx\n  push ds\n  push cx\n  mov\.r si, ax\n  call 0x0100/, f.asm);
    assert.doesNotMatch(f.asm, /mov(?:\.r)? ax, cx/, f.asm);
    for (const p of [0x1234, 0xffff]) runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: global ? [91] : [p, 91],
      dsWords: new Map([[0x222, p]]),
      externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 4, fn: s => {
          assert.equal(s.readStack16(0), (p + 2) & 0xffff);
          assert.equal(s.readStack16(2), 0x2000);
          assert.equal(s.regs.si, 91);
          assert.equal(s.regs.ax, 91);
        } },
        { address: 0x200, convention: "near-caller", stackBytes: 2, fn: s => {
          assert.equal(s.readStack16(0), 91);
        } },
      ],
    });
  }
});

// F40d: absorb two-word sign-extension producers into the nested call slice.
test("F40d: nested callee-cleaned long helper follows outer divisor pushes", () => {
  for (const divisor of ["100L", "(long)d"]) {
    const params = [{ name: "a", type: INT32_TYPE }, { name: "b", type: INT32_TYPE }];
    const f = compileV2(
      `long f(int16_t a, int16_t b, int16_t d) {
         return /* @casm order=rtl */ divide(mul((long)a, (long)b), ${divisor});
       }`, { defaultRegDir: "r", externs: [
        { name: "mul", asmTarget: "0x0100", convention: "far-callee", sameSegmentFar: true, params, returnType: INT32_TYPE },
        { name: "divide", asmTarget: "0x0200", convention: "far-callee", sameSegmentFar: true, params, returnType: INT32_TYPE },
      ] });
    if (divisor === "100L") assert.match(f.asm, /push byte 0\n  push byte 100[\s\S]*mov ax, \[bp\+4\]/, f.asm);
    else assert.match(f.asm, /mov ax, \[bp\+8\]\n  cwd\n  push dx\n  push ax[\s\S]*mov ax, \[bp\+4\]/, f.asm);
    assert.match(f.asm, /call 0x0100\n  push dx\n  push ax\n  push cs\n  call 0x0200/, f.asm);
    // The simulator models a stub's DX return/clobber as 0x5d5d.
    const seen: string[] = [];
    const res = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0xfffd, 17, 0xfff9],
      externs: [
        { address: 0x100, convention: "far-callee", stackBytes: 8, fn: s => {
          seen.push("mul");
          assert.deepEqual([0, 2, 4, 6].map(i => s.readStack16(i)), [0xfffd, 0xffff, 17, 0]);
          return 0xffcd;
        } },
        { address: 0x200, convention: "far-callee", stackBytes: 8, fn: s => {
          seen.push("divide");
          assert.deepEqual([0, 2, 4, 6].map(i => s.readStack16(i)),
            [0xffcd, 0x5d5d, divisor === "100L" ? 100 : 0xfff9, divisor === "100L" ? 0 : 0xffff]);
          return 123;
        } },
      ] });
    assert.deepEqual(seen, ["mul", "divide"]);
    assert.equal(res.ax, 123);
    assert.equal(res.dx, 0x5d5d);
  }
});

// F40g: dos_stack_push16 / dos_stack_pop16 balance across loops cleanly
test("F40g: dos_stack_push16 and dos_stack_pop16 preserve CX across a countdown loop", () => {
  const f = compileV2(
    `uint16_t f(uint16_t n) {
       /* @casm loc=cx */ uint16_t count = n;
       /* @casm loc=ax */ uint16_t acc = 0;
       dos_stack_push16(count);
       /* @casm loop=bottom-test */ do {
         /* @casm form=inc */ ++acc;
       } while ((/* @casm form=dec */ --count) != 0);
       count = dos_stack_pop16();
       return (uint16_t)(acc + count);
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /push\s+cx[\s\S]*loop\s+[\s\S]*pop\s+cx/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [7] }).ax, 14, f.asm);
});

// F41a: independent word globals are pushed before a ternary diamond.
test("F41a: RTL diamond hoists a word global but not an aliased write or volatile read", () => {
  for (const [arm, volatile] of [["17", false], ["(g = 17)", false], ["17", true]] as const) {
    const f = compileV2(
      `uint16_t f(uint16_t x) {
        return (/* @casm order=rtl */ worker(x == 14 ? ${arm} : 15, g));
      }`, {
        defaultRegDir: "r",
        globals: [{ name: "g", address: 0x300, type: UINT16_TYPE, volatile }],
        externs: [{ name: "worker", asmTarget: "0x100", convention: "near-caller",
          params: [{ name: "a", type: UINT16_TYPE }, { name: "b", type: UINT16_TYPE }],
          returnType: UINT16_TYPE }],
      });
    if (arm === "17" && !volatile) {
      assert.match(f.asm, /push word \[768\]\n  cmp word \[bp\+4\], 14/, f.asm);
      assert.equal((f.asm.match(/\[768\]/g) ?? []).length, 1, f.asm);
      assert.equal(f.allocated.localStackBytes, 0, f.asm);
      const load = [...f.lir.blocks.values()].flatMap(b => b.insts).find(i => i.kind === "load-global");
      assert.ok(load?.kind === "load-global" && load.dst.kind === "vreg");
      assert.equal(f.allocated.vregLocs.has(load.dst.id), false);
    } else {
      assert.doesNotMatch(f.asm, /push word \[768\][\s\S]*cmp word \[bp\+4\], 14/, f.asm);
    }
    for (const x of [14, 15]) {
      const result = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x],
        dsWords: new Map([[0x300, 93]]),
        externs: [{ address: 0x100, convention: "near-caller", stackBytes: 4, fn: ctx => {
          assert.equal(ctx.readStack16(0), x === 14 ? 17 : 15);
          assert.equal(ctx.readStack16(2), x === 14 && arm !== "17" ? 17 : 93);
          return 42;
        } }],
      });
      assert.equal(result.ax, 42);
    }
  }
});

test("F41b: global, ES and far branch loads don't spill with four live pinned registers", () => {
  const cases = [
    ["uint16_t x", "", "g", /cmp ax, \[768\]/],
    ["uint16_t x", "dos_set_es(0x5000);", "dos_es_load16(b)", /cmp ax, \[es:bx\]/],
    ["uint16_t x", "dos_set_es(0x5000);", "dos_es_load16(b+4)", /cmp ax, \[es:bx\+4\]/],
    ["uint16_t x", "dos_set_es(0x5000);", "dos_es_load16(c+4)", /cmp ax, \[es:bx\+4\]/],
    ["uint16_t x, uint16_t __far *p", "", "p[2]", /cmp ax, \[es:bx\+4\]/],
  ] as const;
  for (const [params, setup, rhs, encoding] of cases) {
    const f = compileV2(`/* @casm save=none */ uint16_t f(${params}) {
      /* @casm loc=ax */ uint16_t a = x;
      /* @casm loc=bx */ uint16_t b = x + 1;
      /* @casm loc=cx */ uint16_t c = x + 2;
      /* @casm loc=dx */ uint16_t d = x + 3;
      ${setup}
      if (a < ${rhs}) return a+b+c+d;
      return b+c+d;
    }`, { defaultRegDir: "r", globals: [{ name: "g", address: 0x300, type: UINT16_TYPE }] });
    assert.equal(f.allocated.localStackBytes, 0, f.asm);
    assert.match(f.asm, encoding, f.asm);
    for (const x of [1, 42, 43, 0xfffe]) {
      const off = (rhs === "p[2]" ? 0x404 : rhs === "dos_es_load16(c+4)" ? x + 6 : rhs === "dos_es_load16(b+4)" ? x + 5 : x + 1) & 0xffff;
      const result = runX86_16({ bytes: f.bytes, convention: "near-caller",
        stackArgs: rhs === "p[2]" ? [x, 0x400, 0x5000] : [x],
        dsWords: new Map([[0x300, 42]]),
        farSegs: new Map([[0x5000, new Map([[off, 42], [off + 1, 0]])]]),
      });
      assert.equal(result.ax, ((x < 42 ? 4 : 3) * x + 6) & 0xffff, f.asm);
    }
  }
});

test("F41c: frame-word AND with an unchanged high byte emits a four-byte byte AND", () => {
  const source = `int16_t f(int16_t x) {
      /* @casm loc=stack */ int16_t slot = x;
      slot &= (int16_t)0xFF5F;
      return slot;
    }`;
  const f = compileV2(source, { defaultRegDir: "r",
    externalFrame: { localBytes: 22, pinnedLocals: new Map([["slot", { bpOffset: -22, width: 2 }]]) } });
  assert.match(f.asm, /and byte \[bp-22\], 95/, f.asm);
  assert.equal(Buffer.from(f.bytes).includes(Buffer.from([0x80, 0x66, 0xea, 0x5f])), true, f.asm);
  for (const x of [0, 0x00ff, 0xff00, 0x1234, 0xffff]) {
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, x & 0xff5f, f.asm);
  }
  const wordMask = compileV2(source.replace("0xFF5F", "0xFE5F"), { defaultRegDir: "r" });
  assert.match(wordMask.asm, /and word \[bp-2\]/, wordMask.asm);
  const hinted = compileV2(source.replace("slot &=", "/* @casm form=imm16 */ slot &="), { defaultRegDir: "r" });
  assert.match(hinted.asm, /and word \[bp-2\]/, hinted.asm);
});

test("F41d: unsigned word division clears DX with the selected register direction", () => {
  const source = "uint16_t f(uint16_t x, uint16_t y) { return x/y; }";
  for (const dir of ["r", "rm"] as const) {
    const f = compileV2(source, { defaultRegDir: dir });
    assert.match(f.asm, dir === "r" ? /sub\.r dx, dx\n  div/ : /xor dx, dx\n  div/, f.asm);
    assert.equal(Buffer.from(f.bytes).includes(Buffer.from(dir === "r" ? [0x2b, 0xd2] : [0x31, 0xd2])), true);
    for (const [x, y] of [[0xffff, 3], [0x8000, 2], [37, 11], [0, 9]]) {
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, y] }).ax,
        Math.floor(x/y), f.asm);
    }
  }
  const signed = compileV2(source.replaceAll("uint16_t", "int16_t"), { defaultRegDir: "r" });
  assert.match(signed.asm, /cwd\n  idiv/, signed.asm);
});

test("F41e: wide global arithmetic folds both loads into the register pair without a spill", () => {
  for (const [expr, op, high] of [
    ["a+g", "add", "adc"], ["a-g", "sub", "sbb"], ["g+a", "add", "adc"], ["g-a", "sub", "sbb"],
  ] as const) {
    const f = compileV2(`/* @casm save=none */ uint32_t f(uint32_t x) {
      /* @casm wide=dx:ax */ uint32_t a = x;
      return ${expr};
    }`, { defaultRegDir: "r", globals: [{ name: "g", address: 0x400, type: UINT32_TYPE }] });
    assert.equal(f.allocated.localStackBytes, 0, f.asm);
    if (expr !== "g-a") assert.match(f.asm, new RegExp(`${op} ax, \\[1024\\]\\n  ${high} dx, \\[1026\\]`), f.asm);
    for (const [x, g] of [[0xffff, 1], [0x10000, 1], [0, 0xffffffff], [0xfedcba98, 0x12345678]]) {
      const result = runX86_16({ bytes: f.bytes, convention: "near-caller",
        stackArgs: [x & 0xffff, x >>> 16], dsWords: new Map([[0x400, g & 0xffff], [0x402, g >>> 16]]) });
      const expected = expr === "g-a" ? g - x : op === "add" ? x + g : x - g;
      assert.equal((result.dx * 65536 + result.ax) >>> 0, expected >>> 0, f.asm);
    }
  }
  for (const op of ["+=", "-="] as const) {
    const f = compileV2(`/* @casm save=none */ uint32_t f(uint32_t x, uint16_t u, uint16_t v) {
      /* @casm wide=dx:ax */ uint32_t a = x;
      /* @casm loc=bx */ uint16_t b = u;
      /* @casm loc=cx */ uint16_t c = v;
      a ${op} g;
      out1 = b;
      out2 = c;
      return a;
    }`, { defaultRegDir: "r", globals: [
      { name: "g", address: 0x400, type: UINT32_TYPE },
      { name: "out1", address: 0x300, type: UINT16_TYPE },
      { name: "out2", address: 0x302, type: UINT16_TYPE },
    ] });
    assert.equal(f.allocated.localStackBytes, 0, f.asm);
    assert.match(f.asm, op === "+=" ? /add ax, \[1024\]\n  adc dx, \[1026\]/ : /sub ax, \[1024\]\n  sbb dx, \[1026\]/, f.asm);
    const res = runX86_16({ bytes: f.bytes, convention: "near-caller",
      stackArgs: [0xffff, 0x1234, 0xaaaa, 0xbbbb],
      dsWords: new Map([[0x400, 1], [0x402, 0]]) });
    assert.equal((res.dx * 65536 + res.ax) >>> 0, op === "+=" ? 0x12350000 : 0x1234fffe);
    assert.deepEqual([...res.ds.slice(0x300, 0x304)], [0xaa, 0xaa, 0xbb, 0xbb]);
  }
});

// F43a: a trailing global far-pair word goes straight to the stack, and an
// explicit-ES byte inc/dec fold does not reserve a callee-saved temporary.
test("F43a: RTL global far-pair word pushes directly; ES byte inc/dec needs no SI", () => {
  const options = { defaultRegDir: "r" as const,
    globals: [{ name: "gp", address: 0x200, type: makePtrType(UINT16_TYPE, false, "far") }],
    externs: [{ name: "outer", asmTarget: "0x0100", convention: "near-caller" as const,
      params: ["x", "y"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE }] };
  for (const [args, disp] of [["a, /* @casm seg=es */ gp[2]", 4], ["/* @casm seg=es */ gp[1], a", 2]] as const) {
    const source = `uint16_t f(uint16_t a) { return /* @casm order=rtl */ outer(${args}); }`;
    const f = compileV2(source, options);
    const legacy = compileV2(source, { ...options, preserveLegacyBodyEncoding: true });
    assert.match(f.asm, new RegExp(`les bx, \\[512\\]\\n  push word \\[es:bx\\+${disp}\\]`), f.asm);
    assert.doesNotMatch(f.asm, /mov ax, \[es:bx/, f.asm);
    assert.match(legacy.asm, /les bx, \[512\]\n  mov ax, \[es:bx\+\d\]\n(?:  push word \[bp\+4\]\n)?  push ax/, legacy.asm);
    assert.equal(f.bytes.length, legacy.bytes.length - 1, f.asm);
    assert.ok(Buffer.from(f.bytes).toString("hex").includes(`c41e000226ff770${disp}`), f.asm);
    const r = runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [0x55],
      dsWords: new Map([[0x200, 0x100], [0x202, 0x4000]]),
      farSegs: new Map([[0x4000, new Map([[0x102, 0x34], [0x103, 0x12], [0x104, 0xcd], [0x105, 0xab]])]]),
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 4, fn: ctx => {
        const far = disp === 4 ? 0xabcd : 0x1234;
        assert.deepEqual([ctx.readStack16(0), ctx.readStack16(2)], disp === 4 ? [0x55, far] : [far, 0x55]);
        return 77;
      } }],
    });
    assert.equal(r.ax, 77);
  }
  for (const [form, op, hex] of [["inc", "+", "26fe4703"], ["dec", "-", "26fe4f03"]] as const) {
    const f = compileV2(
      `void f(uint16_t off) {
         /* @casm loc=bx */ uint16_t b = off;
         dos_es_store8((uint16_t)(b + 3), (uint8_t)(/* @casm form=${form} */ (dos_es_load8((uint16_t)(b + 3)) ${op} 1)));
       }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`mov bx, \\[bp\\+4\\]\\n  ${form} byte \\[es:bx\\+3\\]`), f.asm);
    assert.doesNotMatch(f.asm, /\bsi\b/, f.asm);
    assert.ok(Buffer.from(f.bytes).toString("hex").includes(hex), f.asm);
    for (const x of [0, 1, 127, 255]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400],
        dsInit: new Map([[0x402, 0x11], [0x403, x], [0x404, 0x22]]) });
      assert.deepEqual([r.ds[0x402], r.ds[0x403], r.ds[0x404]], [0x11, (x + (form === "inc" ? 1 : -1)) & 255, 0x22]);
    }
  }
});

// F43b: a subset of a >= 3-site shared-call group shares a nested sub-prefix.
test("F43b: shared-call hoists a sub-prefix shared by two of three sites", () => {
  const params = ["a", "b"].map(name => ({ name, type: INT16_TYPE }));
  const options = { defaultRegDir: "r" as const, convention: "far-caller" as const,
    globals: [{ name: "gv", address: 0x300, type: INT16_TYPE }],
    externs: [{ name: "g", asmTarget: "0x0100", convention: "near-caller" as const, params, returnType: INT16_TYPE }] };
  const arms = { add: "g(7, x + 5)", sub: "g(7, x - 9)", mem: "g(7, gv)" } as const;
  for (const [order, pad, anchorInSubset] of [
    [["add", "sub", "mem"], "", false],
    [["mem", "sub", "add"], "", true],
    [["add", "sub", "mem"], "first", false],
    [["add", "sub", "mem"], "second", false],
  ] as const) {
    const ret = (i: number) => {
      const body = `return /* @casm form=shared-call */ ${arms[order[i]]};`;
      return (pad === "first" && i === 0) || (pad === "second" && i === 1) ? `{ /* @casm pad=nop */ ${body} }` : body;
    };
    const f = compileV2(`int16_t f(int16_t x) {
        if (x == 1) ${ret(0)}
        if (x == 2) ${ret(1)}
        ${ret(2)}
      }`, options);
    assert.equal((f.asm.match(/push ax\n/g) ?? []).length, 2, f.asm); // sub-prefix + shared `mov ax, 7; push ax`
    assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1, f.asm);
    assert.match(f.asm, anchorInSubset
      ? /jmp short \.shared_call_prefix_\d+\n[\s\S]*\.shared_call_prefix_\d+:\n  push ax\n\.shared_call_\d+:\n  mov ax, 7/
      : /jmp short \.shared_call_prefix_\d+\n[\s\S]*\.shared_call_prefix_\d+:\n  push ax\n  jmp short \.shared_call_\d+\n[\s\S]*push word \[768\]\n\.shared_call_\d+:/, f.asm);
    if (pad) assert.match(f.asm, /jmp short \.shared_call(?:_prefix)?_\d+\n\.shared_call_pad_\d+:\n  nop\n/, f.asm);
    assert.equal((f.asm.match(/\bnop\b/g) ?? []).length, pad ? 1 : 0, f.asm);
    for (const x of [0, 1, 2, 3, 0xfff0]) {
      const r = runX86_16({ bytes: f.bytes, convention: "far-caller", stackArgs: [x],
        dsWords: new Map([[0x300, 1000]]),
        externs: [{ address: 0x100, convention: "near-caller", stackBytes: 4, fn: ctx => {
          assert.equal(ctx.readStack16(0), 7);
          return ctx.readStack16(2);
        } }] });
      const arm = x === 1 ? order[0] : x === 2 ? order[1] : order[2];
      assert.equal(r.ax, arm === "add" ? (x + 5) & 0xffff : arm === "sub" ? (x - 9) & 0xffff : 1000, f.asm);
    }
  }
});

// F43c: the high-byte clear of a single-use byte zext is dead under `and ax, 0x00nn`.
test("F43c: zext feeding a high-byte-zero AND mask elides sub ah, ah", () => {
  const f = compileV2(`uint16_t f(uint8_t x) { return (uint16_t)((uint8_t)(x >> 1)) & 0xFE; }`, { defaultRegDir: "r" });
  assert.match(f.asm, /mov al, \[bp\+4\]\n  shr al, 1\n  and ax, 254\n/, f.asm);
  assert.doesNotMatch(f.asm, /(?:sub|xor)(?:\.r)? ah, ah/, f.asm);
  assert.ok(Buffer.from(f.bytes).toString("hex").includes("8a4604d0e825fe00"), f.asm);
  for (let x = 0; x < 256; x += 17)
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0xff00 | x] }).ax, (x >> 1) & 0xfe);
  // A mask with a nonzero high byte still needs the cleared high byte.
  const wide = compileV2(`uint16_t f(uint8_t x) { return x & 0x13F; }`, { defaultRegDir: "r" });
  assert.match(wide.asm, /sub(?:\.r)? ah, ah\n  and ax, 319/, wide.asm);
  assert.equal(runX86_16({ bytes: wide.bytes, convention: "near-caller", stackArgs: [0xff] }).ax, 0x3f);
});

// F43d: `sub r8, K` provides the borrow for `-(x < K)`, so no CMP is emitted.
test("F43d: byte borrow mask before x -= K emits sub r8, K; sbb r8, r8", () => {
  for (const [k, branch] of [[1, false], [3, true]] as const) {
    const f = compileV2(
      `uint16_t f(uint8_t x) {
         /* @casm loc=cl */ uint8_t c = x;
         /* @casm loc=dl */ uint8_t m = (uint8_t)-(int16_t)(c < ${k});
         c -= ${k};
         ${branch ? "if (c == 0) return 5;" : ""}
         return (uint16_t)((m << 8) | c);
       }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`mov cl, \\[bp\\+4\\]\\n  sub cl, ${k}\\n  sbb(?:\\.r)? dl, dl\\n`), f.asm);
    assert.doesNotMatch(f.asm, new RegExp(`cmp cl, ${k}\\b`), f.asm);
    // SBB is the last flag writer: a later zero test must still compare.
    if (branch) assert.match(f.asm, /sbb(?:\.r)? dl, dl\n  cmp cl, 0\n/, f.asm);
    assert.ok(Buffer.from(f.bytes).toString("hex").includes(`80e90${k}1ad2`), f.asm);
    for (const x of [0, 1, 2, 3, 4, 128, 255]) {
      const c = (x - k) & 255, m = x < k ? 0xff : 0;
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax,
        branch && c === 0 ? 5 : (m << 8) | c, f.asm);
    }
  }
});

// F43e: form=shared-call-anchor explicitly picks the sub-prefix or non-fallthrough anchor site.
test("F43e: shared-call-anchor pins sub-prefix and jump-only call anchors to an earlier arm", () => {
  const params = ["a", "b"].map(name => ({ name, type: INT16_TYPE }));
  const options = { defaultRegDir: "r" as const, convention: "far-caller" as const,
    globals: [{ name: "gv", address: 0x300, type: INT16_TYPE }],
    externs: [{ name: "g", asmTarget: "0x0100", convention: "near-caller" as const, params, returnType: INT16_TYPE }] };
  const f = compileV2(`int16_t f(int16_t x) {
      /* @casm loc=ax */ int16_t r;
      if (x == 1) { r = /* @casm form=shared-call-anchor */ g(7, x + 5); goto done; }
      if (x == 2) { r = /* @casm form=shared-call */ g(7, x - 9); goto done; }
      r = /* @casm form=shared-call */ g(7, gv);
    done:
      return r;
    }`, options);
  assert.match(f.asm, /\.shared_call_prefix_\d+:\n  push ax\n  jmp short \.shared_call_\d+\n[\s\S]*jmp short \.shared_call_prefix_\d+\n[\s\S]*push word \[768\]\n\.shared_call_\d+:/, f.asm);
  for (const x of [0, 1, 2, 3]) {
    const r = runX86_16({ bytes: f.bytes, convention: "far-caller", stackArgs: [x],
      dsWords: new Map([[0x300, 1000]]),
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 4, fn: ctx => {
        assert.equal(ctx.readStack16(0), 7);
        return ctx.readStack16(2);
      } }] });
    assert.equal(r.ax, x === 1 ? 6 : x === 2 ? (2 - 9) & 0xffff : 1000, f.asm);
  }
});

// F44a: liveness follows the explicit post-push copy, not source order.
test("F44a: after-push permits a saved register to be reused after its old stack argument", () => {
  for (const loc of ["si", "di"] as const) {
    for (const [indirect, rtl] of [[false, false], [true, false], [true, true]] as const) {
      const f = compileV2(
        `uint16_t f(${indirect ? "uint16_t *" : "uint16_t"} x, uint16_t y) {
          /* @casm loc=${loc} */ ${indirect ? "uint16_t *" : "uint16_t"} old = x;
          /* @casm loc=ax */ uint16_t source = y;
          /* @casm loc=${loc} */ uint16_t next = source;
          (/* @casm stage=after-push ${rtl ? "order=rtl" : ""} */ sink(${indirect ? "old[1]" : "old"}, 7));
          return next;
        }`, { defaultRegDir: "r", externs: [{
          name: "sink", asmTarget: "0x0100", convention: "near-callee",
          params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: { kind: "void" },
        }] });
      if (indirect && !rtl) {
        assert.match(f.asm, new RegExp(`mov (?:dx|cx|bx), \\[${loc}\\+2\\][\\s\\S]*push byte 7\\s+push (?:dx|cx|bx)\\s+mov\\.r ${loc}, ax\\s+call`), f.asm);
      } else {
        assert.match(f.asm, new RegExp(`push byte 7\\s+push ${indirect ? `word \\[${loc}\\+2\\]` : loc}\\s+mov\\.r ${loc}, ax\\s+call`), f.asm);
      }
      assert.equal(runX86_16({
        bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0xabcd],
        dsWords: new Map([[0x402, 0x1234]]),
        externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
          assert.deepEqual([ctx.readStack16(0), ctx.readStack16(2)], [indirect ? 0x1234 : 0x400, 7]);
          assert.equal(ctx.regs[loc], 0xabcd);
        } }],
      }).ax, 0xabcd);
    }
  }
  // A genuine overlapping lifetime must still be rejected.
  assert.throws(() => compileV2(
    `uint16_t f(uint16_t x, uint16_t y) {
      /* @casm loc=si */ uint16_t old = x;
      /* @casm loc=ax */ uint16_t source = y;
      /* @casm loc=si */ uint16_t next = source;
      (/* @casm stage=after-push */ sink(old, 7));
      return next + old;
    }`, { externs: [{
      name: "sink", asmTarget: "0x0100", convention: "near-callee",
      params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: { kind: "void" },
    }] }), /ALLOC_REG_CONFLICT/);
});

// F44b: a byte-to-word extension can select CL directly inside an RTL slice.
test("F44b: RTL byte loads feed a pinned CX extension without a byte-register copy", () => {
  const f = compileV2(
    `uint16_t f(uint8_t *p, uint16_t x) {
      /* @casm loc=si */ uint8_t *base = p;
      /* @casm loc=ax */ uint16_t a = x;
      return /* @casm order=rtl */ sink((/* @casm loc=cx */ (uint16_t)base[2]) + a, 7);
    }`, { defaultRegDir: "r", externs: [{
      name: "sink", asmTarget: "0x0100", convention: "near-callee",
      params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE,
    }] });
  assert.match(f.asm, /mov cl, \[si\+2\]\n  sub\.r ch, ch\n  add\.r (?:ax, cx|cx, ax)\n  push (?:ax|cx)/, f.asm);
  assert.doesNotMatch(f.asm, /mov(?:\.r)? cl, [abcd][lh]/, f.asm);
  for (const byte of [0, 127, 255]) {
    assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0xfffe],
      dsInit: new Map([[0x402, byte]]),
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
        assert.equal(ctx.readStack16(2), 7);
        return ctx.readStack16(0);
      } }],
    }).ax, (0xfffe + byte) & 0xffff);
  }
});

// F44c: explicit shared-call anchor placement, with the default unchanged.
test("F44c: first or here anchors a jumping shared-call arm", () => {
  for (const [firstHint, secondHint, earliest] of [
    ["", "", false], ["", " anchor=first", true], [" anchor=here", "", true],
    ["", " anchor=here", false],
  ] as const) {
    const f = compileV2(
      `uint16_t f(uint16_t x) {
        uint16_t r;
        if (x == 1) { r = /* @casm form=shared-call${firstHint} */ sink(1, 2); goto done; }
        if (x == 2) { r = /* @casm form=shared-call${secondHint} */ sink(3, 4); goto done; }
        r = 9;
      done: return r+1;
      }`, { defaultRegDir: "r", externs: [{
        name: "sink", asmTarget: "0x0100", convention: "near-callee",
        params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE,
      }] });
    assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1);
    assert.equal(f.asm.indexOf("call 0x0100") < f.asm.indexOf("cmp word [bp+4], 2"), earliest, f.asm);
    for (const [x, expected] of [[0, 10], [1, 13], [2, 35]]) {
      assert.equal(runX86_16({
        bytes: f.bytes, convention: "near-caller", stackArgs: [x],
        externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4,
          fn: ctx => 10 * ctx.readStack16(0) + ctx.readStack16(2) }],
      }).ax, expected, f.asm);
    }
  }
});

// F44d: consume a cached ES:base word before deferred register setup.
test("F44d: deferred mixed callee setup pushes a cached far word directly", () => {
  for (const hint of ["", "seg=reuse", "pad=nop"]) {
    const f = compileV2(
      `uint16_t f(uint16_t n) {
        uint16_t v = g[0];
        return /* @casm order=rtl */ sink(n+3, g[2], ${hint ? `(/* @casm ${hint} */ g[1])` : "g[1]"});
      }`, { defaultRegDir: "r",
        globals: [{ name: "g", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") }],
        externs: [{ name: "sink", asmTarget: "0x0100", convention: "near-callee",
          regArgs: ["ax", "dx"], params: ["a", "b", "c"].map(name => ({ name, type: UINT16_TYPE })),
          returnType: UINT16_TYPE }],
      });
    if (hint !== "pad=nop") {
      assert.match(f.asm, /les bx, \[768\]\n  mov ax, \[es:bx\]\n  push word \[es:bx\+2\][\s\S]*add ax, 3[\s\S]*mov dx, \[es:bx\+4\][\s\S]*call 0x0100/, f.asm);
      assert.doesNotMatch(f.asm, /mov(?:\.r)? \w+, \[es:bx\+2\]/);
    } else {
      assert.match(f.asm, /nop[\s\S]*mov ax, \[es:bx\+2\]\n  push ax/, f.asm);
    }
    assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [11],
      dsWords: new Map([[0x300, 0x400], [0x302, 0x5000]]),
      farSegs: new Map([[0x5000, new Map([[0x400, 1], [0x401, 0], [0x402, 21], [0x403, 0], [0x404, 42], [0x405, 0]])]]),
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2, fn: ctx => {
        assert.equal(ctx.regs.ax, 14);
        assert.equal(ctx.regs.dx, 42);
        return ctx.readStack16(0);
      } }],
    }).ax, 21);
  }
});

// F44e: nested long calls with a bounded divisor, private store, or clamp.
test("F44e: outer long divisor pushes precede a nested callee-cleaned call with store or clamp", () => {
  const params = ["a", "b"].map(name => ({ name, type: INT32_TYPE }));
  for (const numerator of ["a", "(n=a)"]) for (const multiplier of ["b", "(b>0?b:1)"]) {
    const f = compileV2(
      `long f(int16_t a, int16_t b, int16_t d) {
        /* @casm loc=stack */ int16_t n;
        return (/* @casm order=rtl */ divide(mul((long)${numerator}, (long)${multiplier}), (uint32_t)(uint8_t)d + 1)) ${numerator === "a" ? "" : "+ n"};
      }`, { defaultRegDir: "r", externs: [
        { name: "mul", asmTarget: "0x0100", convention: "far-callee", sameSegmentFar: true, params, returnType: INT32_TYPE },
        { name: "divide", asmTarget: "0x0200", convention: "far-callee", sameSegmentFar: true, params, returnType: INT32_TYPE },
      ] });
    assert.match(f.asm, /push byte 0[\s\S]*add \w+, 1\n  push \w+[\s\S]*call 0x0100\n  push dx\n  push ax\n  push cs\n  call 0x0200/, f.asm);
    assert.doesNotMatch(f.asm, /adc /, f.asm);
    if (numerator !== "a" && multiplier === "b")
      assert.match(f.asm, /push byte 0[\s\S]*mov \[bp-2\], \w+[\s\S]*call 0x0100/, f.asm);
    for (const [b, d] of [[17, 0], [-7, 255], [0, 0x1234]]) {
      const effectiveB = multiplier === "b" ? b : b > 0 ? b : 1;
      const seen: string[] = [];
      const result = runX86_16({
        bytes: f.bytes, convention: "near-caller", stackArgs: [0xfffd, b & 0xffff, d],
        externs: [
          { address: 0x100, convention: "far-callee", stackBytes: 8, fn: ctx => {
            seen.push("mul");
            assert.deepEqual([0, 2, 4, 6].map(i => ctx.readStack16(i)),
              [0xfffd, 0xffff, effectiveB & 0xffff, effectiveB < 0 ? 0xffff : 0]);
            return 123;
          } },
          { address: 0x200, convention: "far-callee", stackBytes: 8, fn: ctx => {
            seen.push("divide");
            assert.deepEqual([0, 2, 4, 6].map(i => ctx.readStack16(i)), [123, 0x5d5d, (d & 255)+1, 0]);
            return 456;
          } },
        ],
      });
      assert.deepEqual(seen, ["mul", "divide"]);
      assert.equal(result.ax, numerator === "a" ? 456 : 453, f.asm);
    }
  }
});

test("F42a: explicit RTL evaluates independent nested calls after trailing stack arguments", () => {
  const params = (...names: string[]) => names.map(name => ({ name, type: UINT16_TYPE }));
  for (const regs of [[], ["ax"], ["ax", "dx"]] as const) {
    const f = compileV2(
      `uint16_t f(uint16_t a, uint16_t b, uint16_t c) {
        return /* @casm order=rtl */ outer(inner1(a), inner2(b), c);
      }`, { defaultRegDir: "r", externs: [
        { name: "outer", asmTarget: "0x0100", convention: "near-callee", regArgs: regs,
          params: params("a", "b", "c"), returnType: UINT16_TYPE },
        { name: "inner1", asmTarget: "0x0200", convention: "near-caller",
          params: params("a"), returnType: UINT16_TYPE },
        { name: "inner2", asmTarget: "0x0300", convention: "near-callee",
          params: params("b"), returnType: UINT16_TYPE },
      ] });
    assert.match(f.asm, /push word \[bp\+8\][\s\S]*call 0x0300[\s\S]*call 0x0200[\s\S]*call 0x0100/, f.asm);
    if (!regs.length) assert.match(f.asm, /call 0x0300\n  push ax[\s\S]*call 0x0200\n  (?:pop cx|add sp, 2)\n  push ax/, f.asm);
    const seen: string[] = [];
    const result = runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [11, 22, 33],
      externs: [
        { address: 0x200, convention: "near-caller", stackBytes: 2, fn: ctx => {
          seen.push("inner1"); assert.equal(ctx.readStack16(0), 11); return 111;
        } },
        { address: 0x300, convention: "near-callee", stackBytes: 2, fn: ctx => {
          seen.push("inner2"); assert.equal(ctx.readStack16(0), 22); return 222;
        } },
        { address: 0x100, convention: "near-callee", stackBytes: 2 * (3 - regs.length), fn: ctx => {
          seen.push("outer");
          const args = [0, 1, 2].map(i => i < regs.length
            ? ctx.regs[regs[i]!] : ctx.readStack16(2 * (i - regs.length)));
          assert.deepEqual(args, [111, 222, 33]);
          return 366;
        } },
      ],
    });
    assert.deepEqual(seen, ["inner2", "inner1", "outer"]);
    assert.equal(result.ax, 366);
  }
  const mixed = compileV2(`uint16_t f(uint16_t a, uint16_t b, uint16_t c) {
    return /* @casm order=rtl */ outer(inner1(a), b+1, c);
  }`, { defaultRegDir: "r", externs: [
    { name: "outer", asmTarget: "0x0100", convention: "near-callee", regArgs: ["ax", "dx"],
      params: params("a", "b", "c"), returnType: UINT16_TYPE },
    { name: "inner1", asmTarget: "0x0200", convention: "near-callee",
      params: params("a"), returnType: UINT16_TYPE },
  ] });
  assert.match(mixed.asm, /push word \[bp\+8\][\s\S]*call 0x0200[\s\S]*call 0x0100/, mixed.asm);
  assert.equal(runX86_16({ bytes: mixed.bytes, convention: "near-caller", stackArgs: [11, 22, 33],
    externs: [
      { address: 0x200, convention: "near-callee", stackBytes: 2, fn: ctx => ctx.readStack16(0) * 2 },
      { address: 0x100, convention: "near-callee", stackBytes: 2, fn: ctx => {
        assert.equal(ctx.regs.ax, 22); assert.equal(ctx.regs.dx, 23);
        return ctx.readStack16(0);
      } },
    ],
  }).ax, 33);
});

test("F42b: byte far loads borrow their parent base and ES store hints emit direct INC/DEC", () => {
  for (const loc of ["bl", "bh"]) {
    const f = compileV2(`uint16_t f(uint8_t __far *p) {
      /* @casm loc=${loc} */ uint8_t b = p[18]; return b;
    }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`les bx, \\[bp\\+4\\]\\n  mov ${loc}, \\[es:bx\\+18\\]`), f.asm);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x200, 0x5000],
      farSegs: new Map([[0x5000, new Map([[0x212, 0xa5]])]]) }).ax, 0xa5);
  }
  const sibling = compileV2(`uint16_t f(uint8_t __far *p, uint8_t x) {
    /* @casm loc=bh */ uint8_t hi = x;
    /* @casm loc=bl */ uint8_t lo = p[18];
    return (uint16_t)hi * 256 + lo;
  }`, { defaultRegDir: "r" });
  assert.doesNotMatch(sibling.asm, /les bx,/);
  assert.equal(runX86_16({ bytes: sibling.bytes, convention: "near-caller", stackArgs: [0x200, 0x5000, 0x83],
    farSegs: new Map([[0x5000, new Map([[0x212, 0xa5]])]]) }).ax, 0x83a5);
  const frameOffset = compileV2(`uint16_t f(uint16_t off) {
    dos_set_es(0x5000);
    /* @casm form=inc */ dos_es_store16(off, dos_es_load16(off)+1);
    return dos_es_load16(off);
  }`, { defaultRegDir: "r" });
  assert.match(frameOffset.asm, /inc word \[es:(?:bx|si|di)\]/, frameOffset.asm);
  assert.equal(runX86_16({ bytes: frameOffset.bytes, convention: "near-caller", stackArgs: [0x200],
    farSegs: new Map([[0x5000, new Map([[0x200, 0xff], [0x201, 0]])]]) }).ax, 0x100);
  for (const [form, op, modrm] of [["inc", "+", 0x07], ["dec", "-", 0x0f]] as const) {
    for (const disp of [0, 18]) {
      const addr = disp ? `off+${disp}` : "off";
      const f = compileV2(`uint16_t f(uint16_t x) {
        /* @casm loc=bx */ uint16_t off = x;
        dos_set_es(0x5000);
        /* @casm form=${form} */ dos_es_store16(${addr}, dos_es_load16(${addr}) ${op} 1);
        return dos_es_load16(${addr});
      }`, { defaultRegDir: "r" });
      assert.match(f.asm, new RegExp(`${form} word \\[es:bx${disp ? "\\+" + disp : ""}\\]`), f.asm);
      const encoding = disp ? [0x26, 0xff, modrm | 0x40, disp] : [0x26, 0xff, modrm];
      assert.ok(Buffer.from(f.bytes).includes(Buffer.from(encoding)), f.asm);
      for (const old of [0, 1, 0xffff]) {
        const offset = 0x200 + disp;
        const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x200],
          farSegs: new Map([[0x5000, new Map([[offset, old & 255], [offset + 1, old >>> 8]])]]) });
        assert.equal(r.ax, (old + (op === "+" ? 1 : -1)) & 0xffff);
      }
    }
  }
});

test("F42c: RTL address-of-local push precedes a private post-increment capture", () => {
  for (const [op, update] of [["++", "inc"], ["--", "dec"]] as const) {
    const f = compileV2(`uint16_t f(uint16_t x) {
      /* @casm loc=si */ uint16_t i = x;
      uint16_t local = 37;
      return (/* @casm order=rtl */ sink(i${op}, &local)) + i;
    }`, { defaultRegDir: "r", externs: [
      { name: "sink", asmTarget: "0x0100", convention: "near-callee",
        params: [{ name: "i", type: UINT16_TYPE }, { name: "p", type: makePtrType(UINT16_TYPE, false, "near") }],
        returnType: UINT16_TYPE },
    ] });
    assert.match(f.asm, new RegExp(`lea ax, \\[bp-2\\]\\n  push ax\\n  mov\\.r ax, si\\n  ${update} si\\n  push ax`), f.asm);
    for (const x of [0, 11, 0xffff]) {
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x],
        externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
          assert.equal(ctx.readStack16(0), x);
          const ptr = ctx.readStack16(2);
          assert.equal(ptr, ctx.regs.bp - 2);
          assert.equal(ctx.readStack16(ptr - ctx.regs.sp), 37);
          return 10;
        } }],
      }).ax, (10 + x + (op === "++" ? 1 : -1)) & 0xffff, f.asm);
    }
  }
});

// F45a: terminal table dispatch has no fallthrough to its alignment bytes.
test("F45a: unreachable terminal switch padding verifies, but reachable padding does not", () => {
  const f = compileV2(
    `uint16_t f(uint16_t x) {
       goto dispatch;
       a: return 11;
       b: return 22;
       c: return 33;
       d: return 99;
       dispatch:
       /* @casm switch=dense form=switch-head branch=near pad=nop */
       switch (x) {
         case 1: goto a;
         case 2: goto b;
         case 3: goto c;
         default: goto d;
       }
     }`, { defaultRegDir: "r" });
  const pad = f.mir.blocks.at(-1)!;
  assert.match(pad.label, /^switch_table_pad_/);
  assert.deepEqual(pad.insts.map(i => i.op), ["nop"]);
  assert.match(f.asm, /jmp word \[cs:bx[^\n]*\n\.switch_table_pad_\d+:\n  nop\n\.sw_tbl_/);
  verifyMir(f.mir);
  // Table entries are real CFG edges, not merely data references.
  assert.throws(() => verifyMir({ ...f.mir, dataTables: f.mir.dataTables!.map(t =>
    ({ ...t, targetLabels: [pad.label, ...t.targetLabels.slice(1)] })) }), /VERIFY_FALLOFF_END/);
  assert.throws(() => verifyMir({ ...f.mir, blocks: [...f.mir.blocks.slice(0, -1),
    { ...pad, insts: [{ ...pad.insts[0], op: "cld" }] }] }), /VERIFY_FALLOFF_END/);
  for (const [x, expected] of [[0, 99], [1, 11], [2, 22], [3, 33], [4, 99], [65535, 99]])
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, expected);
});

// F45b: push the snapshot, then update the private frame slot in place.
test("F45b: RTL post-increment/decrement pushes the old frame word directly", () => {
  for (const [op, mnemonic, delta] of [["++", "inc", 1], ["--", "dec", -1]] as const) {
    const f = compileV2(
      `uint16_t f(uint16_t x) {
         /* @casm loc=stack */ uint16_t n = x;
         return (/* @casm order=rtl */ sink(n${op}, 7)) + n;
       }`, { defaultRegDir: "r", externs: [{
        name: "sink", asmTarget: "0x0100", convention: "near-callee",
        params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE,
      }] });
    assert.match(f.asm, new RegExp(`push byte 7\\s+push word \\[bp-2\\]\\s+${mnemonic} word \\[bp-2\\]\\s+call`), f.asm);
    for (const x of [0, 123, 65535]) {
      const result = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x],
        externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: ctx => {
          assert.equal(ctx.readStack16(0), x);
          assert.equal(ctx.readStack16(2), 7);
          return x;
        } }],
      });
      assert.equal(result.ax, (2 * x + delta) & 0xffff);
    }
  }
});

test("F42d: word AND preserving the high byte narrows to the low register lane", () => {
  for (const reg of ["ax", "bx", "cx", "dx"]) {
    const source = `uint16_t f(uint16_t x) {
      /* @casm loc=${reg} */ uint16_t v=x; v &= 0xFF5F; return v;
    }`;
    const f = compileV2(source, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`and ${reg[0]}l, 95`), f.asm);
    if (reg === "ax") assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x24, 0x5f])), f.asm);
    const hinted = compileV2(source.replace("v &=", "/* @casm form=imm16 */ v &="), { defaultRegDir: "r" });
    assert.match(hinted.asm, new RegExp(`and ${reg},`), hinted.asm);
    const differentHigh = compileV2(source.replace("0xFF5F", "0xFE5F"), { defaultRegDir: "r" });
    assert.match(differentHigh.asm, new RegExp(`and ${reg},`), differentHigh.asm);
    for (const x of [0, 0x00ff, 0xff00, 0xabcd, 0xffff]) {
      for (const c of [f, hinted]) assert.equal(runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [x] }).ax,
        x & 0xff5f, c.asm);
    }
  }
});

test("F42e: shared call forms retain the compact AX:DX zero pair", () => {
  for (const hint of ["shared-call", "shared-call-anchor"]) {
    const f = compileV2(`uint16_t f(uint16_t flag) {
      if (flag) return /* @casm form=${hint} */ sink((uint16_t)0L, (uint16_t)(0L >> 16), 3);
      return /* @casm form=shared-call */ sink((uint16_t)0L, (uint16_t)(0L >> 16), 5);
    }`, { defaultRegDir: "r", externs: [{
      name: "sink", asmTarget: "0x0100", convention: "near-callee", regArgs: ["ax", "dx"],
      params: ["lo", "hi", "n"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE,
    }] });
    assert.match(f.asm, /sub\.r ax, ax\n  cwd\n  call 0x0100/, f.asm);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x2b, 0xc0, 0x99])), f.asm);
    assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1);
    for (const flag of [0, 1]) assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [flag],
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2, fn: ctx => {
        assert.equal(ctx.regs.ax, 0); assert.equal(ctx.regs.dx, 0);
        return ctx.readStack16(0);
      } }],
    }).ax, flag ? 3 : 5);
  }
});

test("F42f: unsigned word remainder clears DX using the requested register direction", () => {
  const source = "uint16_t f(uint16_t x, uint16_t y) { return x%y; }";
  for (const dir of ["r", "rm"] as const) {
    const f = compileV2(source, { defaultRegDir: dir });
    assert.match(f.asm, dir === "r" ? /sub\.r dx, dx\n  div/ : /xor dx, dx\n  div/, f.asm);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from(dir === "r" ? [0x2b, 0xd2] : [0x31, 0xd2])));
    for (const [x, y] of [[0xffff, 3], [0x8000, 7], [37, 11], [0, 9]]) {
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, y] }).ax, x % y, f.asm);
    }
  }
  const signed = compileV2(source.replaceAll("uint16_t", "int16_t"), { defaultRegDir: "r" });
  assert.match(signed.asm, /cwd\n  idiv/, signed.asm);
});

test("F42g: far-word bitwise RMW folds global pairs and cached bases directly", () => {
  const globals = [
    { name: "g", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") },
    { name: "mask", address: 0x200, type: UINT16_TYPE },
  ];
  for (const [op, mnemonic, compute] of [
    ["|", "or", (a: number, b: number) => a | b],
    ["&", "and", (a: number, b: number) => a & b],
    ["^", "xor", (a: number, b: number) => a ^ b],
  ] as const) {
    const global = compileV2(`void f(uint16_t x) {
      /* @casm loc=ax */ uint16_t v=x; g[2] ${op}= v;
    }`, { defaultRegDir: "r", globals });
    const cached = compileV2(`uint16_t f(uint16_t __far *p) {
      uint16_t old=p[0]; p[2] ${op}= mask; return old;
    }`, { defaultRegDir: "r", globals });
    assert.match(global.asm, new RegExp(`les bx, \\[768\\]\\n  ${mnemonic} \\[es:bx\\+4\\], ax`), global.asm);
    assert.match(cached.asm, new RegExp(`les bx, \\[bp\\+4\\][\\s\\S]*${mnemonic} \\[es:bx\\+4\\], [a-z]+`), cached.asm);
    assert.equal((cached.asm.match(/les /g) ?? []).length, 1, cached.asm);
    for (const f of [global, cached]) {
      assert.doesNotMatch(f.asm, /mov\s+\w+, \[es:bx\+4\]|mov\s+\[es:bx\+4\],/, f.asm);
      for (const [old, mask] of [[0, 0xffff], [0xff00, 0xabcd], [0x1234, 0x5f5f]]) {
        const r = runX86_16({ bytes: f.bytes, convention: "near-caller",
          stackArgs: f === global ? [mask] : [0x400, 0x5000],
          dsWords: new Map([[0x300, 0x400], [0x302, 0x5000], [0x200, mask]]),
          farSegs: new Map([[0x5000, new Map([[0x400, 42], [0x401, 0], [0x403, 0x5a],
            [0x404, old & 255], [0x405, old >>> 8], [0x406, 0x6b]])]]),
        });
        const mem = r.farSegs.get(0x5000)!;
        assert.equal(mem[0x404] | mem[0x405] << 8, compute(old, mask));
        assert.equal(mem[0x403], 0x5a); assert.equal(mem[0x406], 0x6b);
        if (f === cached) assert.equal(r.ax, 42);
      }
    }
  }
});

// F45c: an immediate arm's form hint survives the merge-value assignment.
test("F45c: either ternary arm can request sub-zero", () => {
  for (const zeroElse of [true, false]) {
    const zero = "(/* @casm form=sub-zero */ 0)";
    const f = compileV2(
      `uint16_t f(uint16_t cond, uint16_t x) {
        return cond ? ${zeroElse ? "x" : zero} : ${zeroElse ? zero : "x"};
      }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`\\.ternary_${zeroElse ? "else" : "then"}_\\d+:\\n  sub\\.r ax, ax`), f.asm);
    assert.doesNotMatch(f.asm, /mov ax, 0/);
    for (const cond of [0, 1, 65535])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [cond, 0x1234] }).ax,
        Boolean(cond) === zeroElse ? 0x1234 : 0);
  }
});

// F45d: a live private copy can move after pushes, unless a push reads it.
test("F45d: defer live saved-register and private frame copies past independent pushes", () => {
  for (const loc of ["si", "di", "stack"]) for (const stackArg of ["7", "n", "n+7"])
  for (const regArg of ["x", "x+1"]) {
    const dependent = stackArg !== "7";
    const computed = stackArg === "n+7";
    const f = compileV2(
      `uint16_t f(uint16_t x, uint16_t y) {
         /* @casm loc=${loc} */ uint16_t n = x;
         return (${regArg === "x+1" ? "/* @casm order=rtl */ " : ""}sink(${regArg}, y, ${stackArg})) + n;
       }`, { defaultRegDir: "r", externs: [{
        name: "sink", asmTarget: "0x0100", convention: "near-callee", regArgs: ["ax", "dx"],
        params: ["a", "b", "c"].map(name => ({ name, type: UINT16_TYPE })), returnType: UINT16_TYPE,
      }] });
    const copy = loc === "stack" ? "mov [bp-2]," : `mov ${loc}, [bp+4]`;
    const copyAt = f.asm.indexOf(copy);
    assert.ok(copyAt >= 0, f.asm);
    const push = computed ? "push ax" : dependent ? (loc === "stack" ? "push word [bp-2]" : `push ${loc}`) : "push byte 7";
    const pushAt = f.asm.lastIndexOf(push);
    assert.ok(pushAt >= 0, f.asm);
    assert.equal(copyAt < pushAt, dependent, f.asm);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [21, 13],
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2, fn: ctx => {
        assert.equal(ctx.regs.ax, regArg === "x" ? 21 : 22);
        assert.equal(ctx.regs.dx, 13);
        assert.equal(ctx.readStack16(0), computed ? 28 : dependent ? 21 : 7);
        return 4;
      } }],
    }).ax, 25);
  }
});

// F45e: the far word itself is the ALU operand, including cached ES:base.
test("F45e: far word ALU folding and explicit SI/DI base locations", () => {
  const globals = [{ name: "g", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") }];
  const ops = [
    ["+", "add", (a: number, b: number) => a + b],
    ["-", "sub", (a: number, b: number) => a - b],
    ["|", "or", (a: number, b: number) => a | b],
    ["&", "and", (a: number, b: number) => a & b],
    ["^", "xor", (a: number, b: number) => a ^ b],
  ] as const;
  const farSegs = new Map([[0x5000, new Map([[0x400, 3], [0x401, 0], [0x404, 0x34], [0x405, 0x12]])]]);
  const dsWords = new Map([[0x300, 0x400], [0x302, 0x5000]]);
  for (const [op, mnemonic, calculate] of ops) {
    const f = compileV2(
      `uint16_t f(uint16_t x) {
         /* @casm loc=cx */ uint16_t v = x;
         v += g[0];
         v ${op}= g[2];
         return v;
       }`, { defaultRegDir: "r", globals });
    assert.match(f.asm, new RegExp(`les bx, \\[768\\]\\n  add cx, \\[es:bx\\]\\n  ${mnemonic} cx, \\[es:bx\\+4\\]`), f.asm);
    assert.doesNotMatch(f.asm, /mov \w+, \[es:/);
    for (const x of [0, 0x1234, 65535])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x], dsWords, farSegs }).ax,
        calculate((x + 3) & 0xffff, 0x1234) & 0xffff);
  }
  // A noncommutative left-side load cannot be used as the ALU's RHS.
  const reversed = compileV2(
    `uint16_t f(uint16_t x) {
       /* @casm loc=cx */ uint16_t v = x;
       v = g[2] - v;
       return v;
     }`, { defaultRegDir: "r", globals });
  assert.match(reversed.asm, /mov \w+, \[es:bx\+4\]/, reversed.asm);
  assert.equal(runX86_16({ bytes: reversed.bytes, convention: "near-caller", stackArgs: [3], dsWords, farSegs }).ax, 0x1231);
  const parameter = compileV2(
    `uint16_t f(uint16_t __far *p, uint16_t x) {
       /* @casm loc=cx */ uint16_t v = x;
       v = (/* @casm loc=di */ p)[2] + v;
       return v;
     }`, { defaultRegDir: "r" });
  assert.match(parameter.asm, /les di, \[bp\+4\][\s\S]*add cx, \[es:di\+4\]/, parameter.asm);
  assert.equal(runX86_16({ bytes: parameter.bytes, convention: "near-caller",
    stackArgs: [0x400, 0x5000, 2], farSegs }).ax, 0x1236);
  // Hinted loads keep their distinct instruction and padding.
  const padded = compileV2(
    `uint16_t f(uint16_t x) {
       /* @casm loc=cx */ uint16_t v = x;
       v += (/* @casm pad=nop */ g[2]);
       return v;
     }`, { defaultRegDir: "r", globals });
  assert.match(padded.asm, /nop[\s\S]*mov \w+, \[es:bx\+4\]/, padded.asm);
  for (const loc of ["si", "di"]) for (const onDecl of [false, true]) {
    const f = compileV2(
      `uint16_t f(${onDecl ? `/* @casm loc=${loc} */ ` : ""}uint16_t __far *p) {
         return ${onDecl ? "p" : `(/* @casm loc=${loc} */ p)`}[2];
       }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`les ${loc}, \\[bp\\+4\\]\\s+mov ax, \\[es:${loc}\\+4\\]`), f.asm);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000], farSegs }).ax, 0x1234);
  }
});

// F46: nested RTL argument scheduling, shared cleanup and smaller idioms.
const f46Extern = (name: string, address: number, count: number, regArgs: ("ax" | "dx")[] = []) => ({
  name, asmTarget: "0x" + address.toString(16), convention: "near-caller" as const,
  params: Array.from({ length: count }, (_, i) => ({ name: "a" + i, type: UINT16_TYPE })),
  returnType: UINT16_TYPE, regArgs,
});

test("F46a: two-deep nested RTL call pushes trailing argument first", () => {
  const f = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
    return /* @casm order=rtl */ outer(inner1(inner2(a)), b);
  }`, { defaultRegDir: "r", externs: [
    f46Extern("inner2", 0x100, 1), f46Extern("inner1", 0x200, 1), f46Extern("outer", 0x300, 2),
  ] });
  assert.match(f.asm, /push word \[bp\+6\][\s\S]*push word \[bp\+4\][\s\S]*call 0x100[\s\S]*call 0x200[\s\S]*call 0x300/, f.asm);
  const calls: number[] = [];
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [4, 9], externs: [
    { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
      calls.push(1); assert.equal(c.readStack16(0), 4); return 5;
    } },
    { address: 0x200, convention: "near-caller", stackBytes: 2, fn: c => {
      calls.push(2); assert.equal(c.readStack16(0), 5); return 6;
    } },
    { address: 0x300, convention: "near-caller", stackBytes: 4, fn: c => {
      calls.push(3); assert.equal(c.readStack16(0), 6); assert.equal(c.readStack16(2), 9); return 15;
    } },
  ] });
  assert.deepEqual(calls, [1, 2, 3]);
  assert.equal(r.ax, 15);
});

test("F46b: RTL slices include nested-result local/far assignments and far constant stores", () => {
  const externs = [f46Extern("inner", 0x100, 1), f46Extern("outer", 0x200, 2)];
  const local = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
    /* @casm loc=stack */ uint16_t x;
    return (/* @casm order=rtl */ outer(x = inner(a), b)) + x;
  }`, { defaultRegDir: "r", externs });
  assert.match(local.asm, /push word \[bp\+6\][\s\S]*call 0x100[\s\S]*mov \[bp-2\], ax[\s\S]*call 0x200/, local.asm);
  const inner = { address: 0x100, convention: "near-caller" as const, stackBytes: 2,
    fn: (c: { readStack16: (off: number) => number }) => { assert.equal(c.readStack16(0), 4); return 12; } };
  const outer = (expected: number) => ({ address: 0x200, convention: "near-caller" as const, stackBytes: 4,
    fn: (c: { readStack16: (off: number) => number }) => {
      assert.equal(c.readStack16(0), expected); assert.equal(c.readStack16(2), 9); return 20;
    } });
  assert.equal(runX86_16({ bytes: local.bytes, convention: "near-caller", stackArgs: [4, 9],
    externs: [inner, outer(12)] }).ax, 32);
  for (const rhs of ["inner(a)", "0"]) {
    const f = compileV2(`uint16_t f(struct P __far *p, uint16_t a, uint16_t b) {
      return /* @casm order=rtl */ outer(p->field = ${rhs}, b);
    }`, { defaultRegDir: "r", externs, structs: [
      { name: "P", size: 6, fields: [{ name: "field", offset: 4, type: UINT16_TYPE }] },
    ] });
    assert.match(f.asm, /push word \[bp\+10\][\s\S]*mov (?:word )?\[es:\w+\+4\], [\s\S]*call 0x200/, f.asm);
    if (rhs !== "0") assert.match(f.asm, /push word \[bp\+10\][\s\S]*call 0x100[\s\S]*mov \[es:/, f.asm);
    const expected = rhs === "0" ? 0 : 12;
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000, 4, 9],
      farSegs: new Map([[0x5000, new Map([[0x404, 0xff], [0x405, 0xff]])]]),
      externs: [inner, outer(expected)] });
    assert.equal(r.ax, 20);
    assert.equal(r.farSegs.get(0x5000)![0x404], expected);
    assert.equal(r.farSegs.get(0x5000)![0x405], 0);
  }
  // A constant store itself can be the rightmost argument of a nested call.
  const combined = compileV2(`uint16_t f(uint16_t a) {
    return /* @casm order=rtl */ outer(inner(a), p[2] = 0);
  }`, { defaultRegDir: "r", externs,
    globals: [{ name: "p", address: 0x300, type: makePtrType(UINT16_TYPE, false, "far") }] });
  assert.match(combined.asm, /les bx, \[768\][\s\S]*mov word \[es:bx\+4\], 0[\s\S]*push byte 0[\s\S]*call 0x100/, combined.asm);
  const combinedResult = runX86_16({ bytes: combined.bytes, convention: "near-caller", stackArgs: [4],
    dsWords: new Map([[0x300, 0x400], [0x302, 0x5000]]),
    farSegs: new Map([[0x5000, new Map([[0x404, 0xff], [0x405, 0xff]])]]),
    externs: [inner, { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => {
      assert.equal(c.readStack16(0), 12); assert.equal(c.readStack16(2), 0); return 20;
    } }] });
  assert.equal(combinedResult.farSegs.get(0x5000)![0x404], 0);
  assert.equal(combinedResult.farSegs.get(0x5000)![0x405], 0);
});

test("F46c: shared calls can retain ADD SP or share a frame reset across unequal call sizes", () => {
  const externs = [f46Extern("left", 0x100, 1), f46Extern("right", 0x200, 2)];
  for (const reset of [false, true]) {
    const form = reset ? "shared-call-reset-sp" : "shared-call-keep-sp";
    const f = compileV2(`uint16_t f(uint16_t x) {
      ${reset ? "/* @casm loc=stack */ uint16_t y = x;" : ""}
      if (x) return /* @casm form=${form} */ ${reset ? "left(y)" : "right(x, 1)"};
      return /* @casm form=${form} */ right(${reset ? "y" : "x"}, 2);
    }`, { defaultRegDir: "r", externs });
    assert.equal((f.asm.match(/mov(?:\.r)? sp, bp/g) ?? []).length, reset ? 1 : 0, f.asm);
    assert.equal((f.asm.match(/add sp, 4/g) ?? []).length, reset ? 0 : 1, f.asm);
    if (reset) assert.match(f.asm, /call 0x100[\s\S]*jmp short \.shared_cleanup_\d+[\s\S]*call 0x200[\s\S]*mov\.r sp, bp/, f.asm);
    for (const x of [0, 9]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
          assert.equal(c.readStack16(0), x); return 11;
        } },
        { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => {
          assert.equal(c.readStack16(0), x); return 20 + c.readStack16(2);
        } },
      ] });
      assert.equal(r.ax, x ? reset ? 11 : 21 : 22);
    }
  }
  const continuation = compileV2(`uint16_t f(uint16_t x) {
    /* @casm loc=stack */ uint16_t y = x;
    uint16_t r;
    if (x) { r = /* @casm form=shared-call-reset-sp */ left(y); goto done; }
    r = /* @casm form=shared-call-reset-sp */ right(y, 2);
    done: return r + y;
  }`, { defaultRegDir: "r", externs });
  assert.equal((continuation.asm.match(/mov(?:\.r)? sp, bp/g) ?? []).length, 1, continuation.asm);
  for (const x of [0, 9]) {
    assert.equal(runX86_16({ bytes: continuation.bytes, convention: "near-caller", stackArgs: [x], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: () => 11 },
      { address: 0x200, convention: "near-caller", stackBytes: 4, fn: () => 22 },
    ] }).ax, (x ? 11 : 22) + x);
  }
});

test("F46d: explicitly unroll one to three MOVSW operations without CX or REP", () => {
  for (const count of [1, 2, 3]) for (const form of ["unroll", "unroll-no-cld"]) {
    const f = compileV2(`void f(uint16_t *dst, uint16_t *src) {
      /* @casm form=${form} */ casm_memcpy_words(dst, src, ${count});
    }`, { defaultRegDir: "r" });
    assert.equal((f.asm.match(/\bmovsw\b/g) ?? []).length, count);
    assert.doesNotMatch(f.asm, /\brep\b|mov cx,/);
    assert.equal(/\bcld\b/.test(f.asm), form === "unroll");
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x500],
      dsWords: new Map([[0x500, 0x1234], [0x502, 0x5678], [0x504, 0xabcd]]) });
    assert.deepEqual([...r.ds.slice(0x400, 0x406)], [0x34, 0x12, 0x78, 0x56, 0xcd, 0xab].map((n, i) => i < count * 2 ? n : 0));
  }
  assert.throws(() => compileV2(`void f(uint16_t *d, uint16_t *s) {
    /* @casm form=unroll */ casm_memcpy_words(d, s, 4);
  }`), /SELECT_ILLEGAL_FORM/);
});

test("F46e: relocated address is a wide expression with a distinct segment immediate", () => {
  for (const [seg, off] of [[0x181f, 0xf6], [0, 0], [0, 0xf6], [0x181f, 0]]) {
    const f = compileV2(`uint16_t f(void) {
      if (dos_relocated_address(${seg}, ${off}) != 0) return 1;
      return 0;
    }`, { defaultRegDir: "r" });
    const marked = f.mir.blocks.flatMap(b => b.insts).filter(i => i.relocatedSegment !== undefined);
    assert.equal(marked.length, 1, f.asm);
    assert.equal(marked[0].relocatedSegment, seg);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller" }).ax, seg || off ? 1 : 0);
    // Simulate the DOS loader relocating only the segment immediate.
    const loaded = f.bytes.slice();
    const at = loaded.findIndex((b, i) => b === 0xba && loaded[i + 1] === (seg & 255) && loaded[i + 2] === (seg >>> 8));
    assert.ok(at >= 0, f.asm);
    const relocated = (seg + 0x1000) & 0xffff;
    loaded[at + 1] = relocated & 255; loaded[at + 2] = relocated >>> 8;
    assert.equal(runX86_16({ bytes: loaded, convention: "near-caller" }).ax, 1);
  }
  // The modern CASM bridge records the actual immediate, not an assumed
  // DX:AX return pair. The legacy byte-exact fragment contract is unchanged.
  const ctx = new CompileCtx(0);
  ctx.func = new FuncContext("fixture", [], [], 0, "", true, [], [], [], [], "uint16");
  const body = "if (dos_relocated_address(0x181f, 0xf6) != 0) return 1; return 0;";
  const lines = compileCasmV2Tag("/* @casm-backend v2 */\n" + body, ctx, "fixture", 1);
  const fragment = assemble(lines.join("\n") + "\n", "fixture").bytes;
  const record = ctx.artifacts.at(-1)!.relocatedAddressWords;
  assert.deepEqual(record, [{ fragmentOffset: 1, linkSegment: 0x181f }]);
  assert.equal(fragment[1] | fragment[2] << 8, 0x181f);
  assert.throws(() => compileCasmV2Tag(body, ctx, "fixture", 1), /sole complete uint32_t return body/);
});

test("F46f: RTL stack push precedes a register-argument diamond; zero register form is consumed", () => {
  const f = compileV2(`uint16_t f(uint16_t x, uint16_t b) {
    return /* @casm order=rtl */ sink(x ? 3 : 4, /* @casm form=sub-zero */ 0, b);
  }`, { defaultRegDir: "r", externs: [f46Extern("sink", 0x100, 3, ["ax", "dx"])] });
  assert.match(f.asm, /push word \[bp\+6\][\s\S]*cmp word \[bp\+4\], 0[\s\S]*sub\.r dx, dx[\s\S]*call 0x100/, f.asm);
  for (const x of [0, 1]) {
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, 9], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
        assert.equal(c.regs.ax, x ? 3 : 4); assert.equal(c.regs.dx, 0);
        assert.equal(c.readStack16(0), 9); return 17;
      } },
    ] });
    assert.equal(r.ax, 17);
  }
});

test("F46g: zero-extended word addition uses the proven-zero high register for carry", () => {
  for (const addend of [1, 127]) {
    const f = compileV2(`uint32_t f(uint16_t x) { return (uint32_t)x + ${addend}; }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`sub\\.r dx, dx\\n  add ax, ${addend}\\n  adc\\.r dx, dx`), f.asm);
    assert.doesNotMatch(f.asm, /adc dx, 0/);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x2b, 0xd2, 0x05, addend, 0, 0x13, 0xd2])),
      "expected exact seven-byte SUB/ADD/ADC sequence");
    for (const x of [0, 1, 0xfffe, 0xffff]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] });
      assert.equal(r.dx * 65536 + r.ax, x + addend);
    }
  }
});

// F47: preserve segment proofs, schedule complete RTL slices, and fold
// frame-pair and carry idioms without changing the legacy body encoding.
test("F47a: segment getter intrinsics retain private far-base proofs", () => {
  const farSegs = new Map([[0x5000, new Map([[0x404, 0x34], [0x405, 0x12]])]]);
  for (const [seg, selector] of [["ss", 0x3000], ["ds", 0x2000], ["cs", 0x1000]] as const) {
    const f = compileV2(`uint16_t f(uint16_t __far *p) {
      p[0] = 7;
      uint16_t s = dos_get_${seg}();
      return p[2] + s;
    }`, { defaultRegDir: "r" });
    assert.equal((f.asm.match(/\bles\b/g) ?? []).length, 1, f.asm);
    assert.match(f.asm, new RegExp(`mov word \\[es:bx\\], 7\\n  mov ax, ${seg}\\n  add ax, \\[es:bx\\+4\\]`), f.asm);
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000], farSegs });
    assert.equal(r.ax, selector + 0x1234);
    assert.equal(r.farSegs.get(0x5000)![0x400], 7);
  }
  // After a clobbering call, a typed access establishes ES again.
  // Reading that segment does not destroy the established far-base proof.
  const established = compileV2(`uint16_t f(uint16_t __far *p) {
    touch(); p[0] = 7; return dos_get_es() + p[2];
  }`, { defaultRegDir: "r", externs: [f46Extern("touch", 0x100, 0)] });
  assert.equal((established.asm.match(/\bles\b/g) ?? []).length, 1, established.asm);
  assert.match(established.asm, /mov ax, es\n  add ax, \[es:bx\+4\]/, established.asm);
  assert.equal(runX86_16({ bytes: established.bytes, convention: "near-caller",
    stackArgs: [0x400, 0x5000], farSegs,
    externs: [{ address: 0x100, convention: "near-caller", stackBytes: 0, fn: () => 0 }],
  }).ax, 0x6234);
  // An explicitly observed ambient ES must still survive typed far access.
  const es = compileV2(`uint16_t f(uint16_t __far *p) {
    p[0] = 7; return dos_get_es() + p[2];
  }`, { defaultRegDir: "r" });
  assert.equal(runX86_16({ bytes: es.bytes, convention: "near-caller",
    stackArgs: [0x400, 0x5000], farSegs }).ax, 0x3234);
});

test("F47b: nested RTL call consumes a stack-local far pointer after the outer trailing push", () => {
  const externs = [
    { ...f46Extern("inner", 0x100, 1), params: [{ name: "p", type: makePtrType(UINT8_TYPE, false, "far") }] },
    f46Extern("outer", 0x200, 2),
  ];
  for (const [decl, address, size] of [["uint8_t buf[8]", "buf", 8], ["uint8_t buf", "&buf", 2]] as const) {
    const f = compileV2(`uint16_t f(uint16_t a) {
      ${decl};
      return /* @casm order=rtl */ outer(inner((uint8_t __far *)${address}), a);
    }`, { defaultRegDir: "r", externs });
    assert.match(f.asm, new RegExp(`push word \\[bp\\+4\\]\\n  lea ax, \\[bp-${size}\\]\\n  push ss\\n  push ax\\n  call 0x100`), f.asm);
    assert.equal((f.asm.match(/\blea\b/g) ?? []).length, 1, f.asm);
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [29], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => {
        assert.equal(c.readStack16(0), c.regs.bp - size);
        assert.equal(c.readStack16(2), 0x3000);
        assert.equal(c.readStack16(4), 29);
        return 11;
      } },
      { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => {
        assert.equal(c.readStack16(0), 11);
        assert.equal(c.readStack16(2), 29);
        return 40;
      } },
    ] });
    assert.equal(r.ax, 40);
  }
});

test("F47c: SI/DI frame far-pair base hints select one LES", () => {
  const farSegs = new Map([[0x5000, new Map([[0x404, 0x34], [0x405, 0x12]])]]);
  for (const loc of ["si", "di"]) for (const source of [
    `uint16_t f(/* @casm loc=${loc} */ uint16_t __far *p) { return p[2]; }`,
    `uint16_t f(uint16_t __far *p) { return (/* @casm loc=${loc} */ p)[2]; }`,
    `uint16_t f(uint16_t __far *p) {
      /* @casm wide=stack */ uint16_t __far *q = p;
      return (/* @casm loc=${loc} */ q)[2];
    }`,
  ]) {
    const f = compileV2(source, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`les ${loc}, \\[bp[+-]4\\]\\n  mov ax, \\[es:${loc}\\+4\\]`), f.asm);
    assert.doesNotMatch(f.asm, /mov es,/);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0xc4, loc === "si" ? 0x76 : 0x7e,
      source.includes("q = p") ? 0xfc : 4])), f.asm);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller",
      stackArgs: [0x400, 0x5000], farSegs }).ax, 0x1234);
  }
});

test("F47d: fresh resident far bases push a word directly with register or frame segments", () => {
  const farSegs = new Map([[0x5000, new Map([[0x404, 0x34], [0x405, 0x12]])]]);
  for (const [wide, base, segment, mixed] of [
    ["ax:bx", "bx", "ax", false], ["cx:si", "si", "cx", true], ["stack:di", "di", "\\[bp-2\\]", false],
  ] as const) {
    const f = compileV2(`uint16_t f(uint16_t off, uint16_t seg, uint16_t x) {
      /* @casm wide=${wide} */ uint16_t __far *p = dos_make_far_ptr(seg, off);
      return /* @casm order=rtl */ sink(${mixed ? "x+3" : "x"}, p[2]);
    }`, { defaultRegDir: "r", externs: [{ ...f46Extern("sink", 0x100, 2, mixed ? ["ax"] : []),
      convention: mixed ? "near-callee" : "near-caller" }] });
    assert.match(f.asm, new RegExp(`mov es, ${segment}\\n  push word \\[es:${base}\\+4\\]`), f.asm);
    assert.doesNotMatch(f.asm, /mov \w+, \[es:/);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000, 29], farSegs,
      externs: [{ address: 0x100, convention: mixed ? "near-callee" : "near-caller", stackBytes: mixed ? 2 : 4, fn: c => {
        assert.equal(mixed ? c.regs.ax : c.readStack16(0), mixed ? 32 : 29);
        return c.readStack16(mixed ? 0 : 2);
      } }],
    }).ax, 0x1234);
  }
});

test("F47e: RTL slices keep an embedded private post-update with its address expression", () => {
  for (const [op, update] of [["++", "inc"], ["--", "dec"]] as const) {
    const ptr = makePtrType(UINT16_TYPE, false, "near");
    const f = compileV2(`uint16_t f(uint16_t x, uint16_t *buf) {
      /* @casm loc=si */ uint16_t i = x;
      uint16_t local = 37;
      return (/* @casm order=rtl */ sink(buf + (i${op} * 13), &local)) + i;
    }`, { defaultRegDir: "r", externs: [{ ...f46Extern("sink", 0x100, 2),
      params: [{ name: "p", type: ptr }, { name: "local", type: ptr }] }] });
    assert.match(f.asm, new RegExp(`lea ax, \\[bp-2\\]\\n  push ax\\n  mov\\.r ax, si\\n  ${update} si\\n  imul ax, ax, 13`), f.asm);
    for (const x of [0, 11, 65535]) {
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x, 0x400], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => {
          assert.equal(c.readStack16(0), (0x400 + x * 26) & 0xffff);
          assert.equal(c.readStack16(2), c.regs.bp - 2);
          assert.equal(c.readStack16(c.readStack16(2) - c.regs.sp), 37);
          return 10;
        } },
      ] }).ax, (10 + x + (op === "++" ? 1 : -1)) & 0xffff);
    }
  }
});

test("F47f: dense switch near hint belongs to the range check, not entry dispatch jump", () => {
  // A sparse 70-word dense table puts the default beyond short range.
  for (const defaultRegDir of ["r", "rm"] as const) for (const lastCase of [3, 70]) {
    const f = compileV2(`uint16_t f(uint16_t x) {
      /* @casm switch=dense branch=near */ switch (x) {
        case 1: return 11; case 2: return 22; case ${lastCase}: return 33; default: return 99;
      }
    }`, { defaultRegDir });
    assert.match(f.asm, /cmp (?:ax|bx), \d+\n  j(?:be|b) \.sw_dispatch_\d+\n\.sw_range_near_\d+:\n  jmp near /, f.asm);
    const bytes = Buffer.from(f.bytes);
    const at = bytes.indexOf(Buffer.from([defaultRegDir === "r" ? 0x76 : 0x72, 3, 0xe9]));
    assert.ok(at >= 0, f.asm);
    if (lastCase === 70) assert.ok(bytes.readInt16LE(at + 3) > 127, f.asm);
    for (const [x, expected] of [[0, 99], [1, 11], [2, 22], [lastCase, 33], [lastCase + 1, 99], [65535, 99]])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, expected);
  }
});

test("F47g: private wide frame negation and low-bit shift branches use the carry idioms", () => {
  const neg = compileV2(`int32_t f(int32_t a) {
    /* @casm wide=stack */ int32_t x = a; x = -x; return x;
  }`, { defaultRegDir: "r" });
  assert.match(neg.asm, /neg word \[bp-4\]\n  adc word \[bp-2\], 0\n  neg word \[bp-2\]/, neg.asm);
  for (const x of [0, 1, 0x10000, 0x12345678, 0x7fffffff, 0x80000000, 0xffffffff]) {
    const r = runX86_16({ bytes: neg.bytes, convention: "near-caller", stackArgs: [x & 0xffff, x >>> 16] });
    assert.equal(r.dx * 65536 + r.ax, (-x) >>> 0);
  }
  for (const not of ["!", ""]) {
    const f = compileV2(`uint16_t f(uint16_t a) {
      /* @casm loc=si */ uint16_t x = a;
      uint16_t bit = x & 1; x >>= 1;
      if (${not}bit) goto done;
      return x+3;
      done: return x;
    }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`shr si, 1\\n  ${not ? "jae" : "jb"} \\.label_done_`), f.asm);
    assert.doesNotMatch(f.asm, /\b(?:and|cmp|test)\b/);
    for (const a of [0, 1, 2, 3, 0x8000, 0xffff])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a] }).ax,
        (a >>> 1) + ((not ? !(a & 1) : !!(a & 1)) ? 0 : 3));
  }
  // A bit consumed after the shift cannot be eliminated.
  const live = compileV2(`uint16_t f(uint16_t a) {
    /* @casm loc=si */ uint16_t x = a;
    uint16_t bit = x & 1; x >>= 1;
    if (bit) goto done;
    return x;
    done: return x + bit;
  }`, { defaultRegDir: "r" });
  assert.match(live.asm, /and /, live.asm);
  assert.equal(runX86_16({ bytes: live.bytes, convention: "near-caller", stackArgs: [7] }).ax, 4);
});

// F48: nested RTL ownership, zero lanes, and shared cleanup.
test("F48a: RTL far-returning calls keep both result words and optional far stores in one slice", () => {
  const far = makePtrType(UINT8_TYPE, false, "far");
  for (const abi of ["stack", "register", "mixed-callee"] as const) for (const assign of [false, true]) for (const nested of [false, true]) {
    const registerArg = abi !== "stack";
    const convention = abi === "mixed-callee" ? "near-callee" as const : "near-caller" as const;
    const args = `${nested ? "length(a)+1" : "a"}, ${abi === "mixed-callee" ? "b+2" : "2"}`;
    const rhs = `alloc(${args})`;
    const f = compileV2(`uint16_t f(${assign ? "struct P __far *p, " : ""}uint16_t a, uint16_t b) {
      return /* @casm order=rtl */ outer(${assign ? "p->field = " : ""}${rhs}, b);
    }`, { defaultRegDir: "r", externs: [
      f46Extern("length", 0x100, 1),
      { ...f46Extern("alloc", 0x200, 2, registerArg ? ["ax"] : []), convention, returnType: far },
      { ...f46Extern("outer", 0x300, 2), params: [{ name: "p", type: far }, { name: "b", type: UINT16_TYPE }] },
    ], structs: [{ name: "P", size: 8, fields: [{ name: "field", offset: 4, type: far }] }] });
    const trailing = `push word [bp+${assign ? 10 : 6}]`;
    assert.ok(f.asm.indexOf(trailing) >= 0 && f.asm.indexOf(trailing) < f.asm.indexOf(`call 0x${nested ? "100" : "200"}`), f.asm);
    assert.match(f.asm, /push dx\s+push ax\s+call 0x300/, f.asm);
    if (assign) assert.match(f.asm, /call 0x200[\s\S]*mov \[es:\w+\+4\], ax\s+mov \[es:\w+\+6\], dx\s+push dx/, f.asm);
    const calls: string[] = [];
    // The simulator's extern stub returns AX and clobbers DX to 0x5d5d.
    // Treat that defined DX value as the returned pointer segment.
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller",
      stackArgs: assign ? [0x400, 0x5000, 4, 9] : [4, 9],
      farSegs: new Map([[0x5000, new Map([[0x404, 0xff], [0x405, 0xff], [0x406, 0xff], [0x407, 0xff]])]]),
      externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
          calls.push("length"); assert.equal(c.readStack16(0), 4); return 5;
        } },
        { address: 0x200, convention, stackBytes: registerArg ? 2 : 4, fn: c => {
          calls.push("alloc");
          assert.equal(registerArg ? c.regs.ax : c.readStack16(0), nested ? 6 : 4);
          assert.equal(c.readStack16(registerArg ? 0 : 2), abi === "mixed-callee" ? 11 : 2);
          return 0x1234;
        } },
        { address: 0x300, convention: "near-caller", stackBytes: 6, fn: c => {
          calls.push("outer");
          assert.deepEqual([c.readStack16(0), c.readStack16(2), c.readStack16(4)], [0x1234, 0x5d5d, 9]);
          return 42;
        } },
      ] });
    assert.deepEqual(calls, nested ? ["length", "alloc", "outer"] : ["alloc", "outer"]);
    assert.equal(r.ax, 42);
    if (assign) assert.deepEqual([...r.farSegs.get(0x5000)!.slice(0x404, 0x408)], [0x34, 0x12, 0x5d, 0x5d]);
  }
});

test("F48b: dir-rm anchor=first selects the earliest known-zero high byte without changing the default", () => {
  for (const attachment of ["default", "stmt", "expr"]) for (const compare of [false, true]) {
    const first = attachment !== "default";
    const hint = `/* @casm form=dir-rm${first ? " anchor=first" : ""} */`;
    const expr = compare ? "g == 0" : "buf[0] = 0";
    const hinted = attachment === "expr" ? `(${hint} ${expr})` : expr;
    const stmtHint = attachment === "expr" ? "" : hint;
    const f = compileV2(`uint16_t f(uint8_t *p, uint8_t *q) {
      /* @casm loc=ax */ uint16_t v = *p;
      /* @casm loc=cx */ uint16_t z = *q;
      ${compare ? `${stmtHint} if (${hinted}) return v+z; return v+z+1;` :
        `uint8_t buf[8]; ${stmtHint} ${hinted}; return v+z+buf[0];`}
    }`, { defaultRegDir: "r", globals: [{ name: "g", type: UINT8_TYPE, address: 0x300 }] });
    const high = first ? "ah" : "ch";
    assert.match(f.asm, new RegExp(compare ? `cmp \\[768\\], ${high}` : `mov \\[bp-\\d+\\], ${high}`), f.asm);
    for (const g of [0, 1]) assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x500],
      dsInit: new Map([[0x400, 17], [0x500, 29], [0x300, g]]),
    }).ax, 46 + (compare ? g : 0));
  }
});

test("F48c: an RTL nested call owns its own RTL producers inside an outer RTL slice", () => {
  for (const nested of [false, true]) {
    const f = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
      return /* @casm order=rtl */ outer(/* @casm order=rtl */ inner(${nested ? "length(a)" : "a"}+1, ${nested ? "length(b)" : "b"}+2), 7);
    }`, { defaultRegDir: "r", externs: [
      f46Extern("length", 0x100, 1), f46Extern("inner", 0x200, 2), f46Extern("outer", 0x300, 2),
    ] });
    assert.match(f.asm, /push byte 7[\s\S]*\[bp\+6\][\s\S]*add ax, 2\s+push ax[\s\S]*\[bp\+4\][\s\S]*add ax, 1\s+push ax\s+call 0x200/, f.asm);
    const seen: number[] = [];
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [4, 9], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
        const a = c.readStack16(0); seen.push(a); return a * 2;
      } },
      { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => {
        assert.equal(c.readStack16(0), nested ? 9 : 5);
        assert.equal(c.readStack16(2), nested ? 20 : 11);
        return 33;
      } },
      { address: 0x300, convention: "near-caller", stackBytes: 4, fn: c => {
        assert.deepEqual([c.readStack16(0), c.readStack16(2)], [33, 7]); return 40;
      } },
    ] }).ax, 40);
    assert.deepEqual(seen, nested ? [9, 4] : []);
  }
});

test("F48d: distinct full shared-call groups use one common cleanup and continuation", () => {
  const f = compileV2(`uint16_t f(uint16_t x) {
    uint16_t r;
    if (x == 1) { r = /* @casm form=shared-call anchor=here */ left(x,1); goto done; }
    if (x == 2) { r = /* @casm form=shared-call */ left(x,2); goto done; }
    if (x == 3) { r = /* @casm form=shared-call anchor=here */ right(3,x); goto done; }
    r = /* @casm form=shared-call */ right(4,x);
    done: return r+1;
  }`, { defaultRegDir: "r", externs: [f46Extern("left", 0x100, 2), f46Extern("right", 0x200, 2)] });
  assert.equal((f.asm.match(/\.shared_call_\d+:/g) ?? []).length, 2, f.asm);
  assert.equal((f.asm.match(/\.shared_cleanup_\d+:/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/add sp, 4/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/call 0x100/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/call 0x200/g) ?? []).length, 1, f.asm);
  for (const x of [0, 1, 2, 3, 4, 500]) assert.equal(runX86_16({
    bytes: f.bytes, convention: "near-caller", stackArgs: [x], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => 10*c.readStack16(0)+c.readStack16(2) },
      { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => 100+10*c.readStack16(0)+c.readStack16(2) },
    ],
  }).ax, x === 1 || x === 2 ? 11*x+1 : 101+10*(x === 3 ? 3 : 4)+x);
});

test("F48e: dead narrow shift clears and proven word-zero high lanes are elided", () => {
  const globals = [{ name: "g", type: UINT8_TYPE, address: 0x300 }];
  // The wide result is dead on both edges, but make sure the clear
  // remains when one edge subsequently returns the whole word.
  for (const keep of [false, true]) {
    const f = compileV2(`uint16_t f(uint8_t *p) {
      /* @casm loc=ax */ uint16_t a = *p >> 1;
      if ((uint8_t)a == g) return ${keep ? "a" : "1"}; return 0;
    }`, { defaultRegDir: "r", globals });
    if (!keep) assert.match(f.asm, /shr al, 1\s+cmp al, \[768\]/, f.asm);
    else assert.match(f.asm, /shr al, 1\s+sub(?:\.r)? ah, ah/, f.asm);
    for (const byte of [0, 1, 127, 128, 255]) for (const g of [0, byte >> 1, 255])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400],
        dsInit: new Map([[0x400, byte], [0x300, g]]) }).ax, (byte >> 1) === g ? (keep ? byte >> 1 : 1) : 0);
  }
  for (const zero of ["sub", "xor"]) for (const clobber of [false, true]) {
    const f = compileV2(`uint16_t f(uint16_t x) {
      /* @casm loc=ax */ uint16_t a;
      /* @casm form=${zero}-zero */ a = 0;
      if (x) { g = 0x34; ${clobber ? "a = x; g = (uint8_t)a;" : ""} } else g = 2;
      a = g;
      return a & 0x1234;
    }`, { defaultRegDir: "r", globals });
    assert.match(f.asm, new RegExp(`${zero}(?:\\.r)? ax, ax`), f.asm);
    if (!clobber) assert.match(f.asm, /mov al, \[768\]\s+and ax, 4660/, f.asm);
    else assert.match(f.asm, /mov al, \[768\]\s+sub(?:\.r)? ah, ah\s+and ax, 4660/, f.asm);
    for (const x of [0, 1, 0x1234, 0xffff]) assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [x],
    }).ax, (x ? clobber ? x & 255 : 0x34 : 2) & 0x1234);
  }
});

test("F48f: RTL near-to-far of a computed CX-bound offset pushes the segment and CX directly", () => {
  const far = makePtrType(UINT8_TYPE, false, "far");
  const f = compileV2(`uint16_t f(uint16_t i, uint8_t *p) {
    /* @casm loc=cx */ uint8_t *offset;
    return /* @casm order=rtl */ sink((uint8_t __far *)(offset = p + i*13), 7);
  }`, { defaultRegDir: "r", externs: [
    { ...f46Extern("sink", 0x100, 2), params: [{ name: "p", type: far }, { name: "n", type: UINT16_TYPE }] },
  ] });
  assert.match(f.asm, /push byte 7[\s\S]*imul (?:ax|cx), \[bp\+4\], 13[\s\S]*add(?:\.r)? cx, \w+\s+push ds\s+push cx\s+call 0x100/, f.asm);
  assert.doesNotMatch(f.asm, /mov(?:\.r)? ax, cx/);
  for (const i of [0, 11, 65535]) assert.equal(runX86_16({
    bytes: f.bytes, convention: "near-caller", stackArgs: [i, 0x400], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 6, fn: c => {
        assert.deepEqual([c.readStack16(0), c.readStack16(2), c.readStack16(4)], [(0x400+i*13)&0xffff, 0x2000, 7]);
        return 42;
      } },
    ],
  }).ax, 42);
});


test("F49a: AX high with SI/DI low and CX shift-add accumulator", () => {
  for (const low of ["si", "di"]) {
    const f = compileV2(`uint32_t f(uint32_t x) {
      /* @casm wide=ax:${low} */ uint32_t v=x; v+=3; return v;
    }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp("add " + low + ", 3"));
    for (const x of [0, 0xffff, 0xffffffff]) {
      const r = runX86_16({ bytes:f.bytes, convention:"near-caller", stackArgs:[x&65535,x>>>16] });
      assert.equal(r.dx*65536+r.ax, (x+3)>>>0);
    }
  }
  for (const k of [3,5,6,10,12,28]) {
    const f = compileV2(`uint16_t f(uint16_t x) {
      /* @casm loc=cx form=shift-add */ uint16_t v=x*${k}; return v;
    }`, { defaultRegDir:"r" });
    assert.match(f.asm, /shl cx,/);
    for (const x of [0,1,12345,65535])
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x]}).ax,(x*k)&65535);
  }
});

test("F49b: LEAVE owns the stack reset in shared return tails", () => {
  for (const frame of ["ret=leave", "frame=enter"]) {
    const f=compileV2(`/* @casm ${frame} */ uint16_t f(uint16_t x) {
      /* @casm loc=stack */ uint16_t keep = x;
      if(keep) return /* @casm form=shared-call-reset-sp */ left(keep);
      return /* @casm form=shared-call-reset-sp */ right(keep,2);
    }`, {defaultRegDir:"r",externs:[f46Extern("left",0x100,1),f46Extern("right",0x200,2)]});
    assert.match(f.asm,/leave\s+ret/);
    assert.doesNotMatch(f.asm,/mov(?:\.r)? sp, bp/);
    for(const x of [0,9]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x],externs:[
      {address:0x100,convention:"near-caller",stackBytes:2,fn:c=>c.readStack16(0)+1},
      {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
    ]}).ax,x?10:2);
  }
});

test("F49c: RTL near assignment and independent computed diamond argument", () => {
  const externs=[f46Extern("inner",0x100,1),f46Extern("sink",0x200,2)];
  const f=compileV2(`uint16_t f(uint16_t *p,uint16_t x) {
    return /* @casm order=rtl */ sink(*p=inner(x),7);
  }`,{defaultRegDir:"r",externs});
  assert.match(f.asm,/push byte 7[\s\S]*call 0x100[\s\S]*mov \[\w+\], ax/);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,9],externs:[
    {address:0x100,convention:"near-caller",stackBytes:2,fn:c=>c.readStack16(0)+1},
    {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
  ]});
  assert.equal(r.ax,17);assert.equal(r.ds[0x400],10);
  const plain=compileV2(`uint16_t f(uint16_t *p,uint16_t x) {
    return /* @casm order=rtl */ sink(*p=x+1,7);
  }`,{defaultRegDir:"r",externs});
  assert.match(plain.asm,/push byte 7[\s\S]*add \w+, 1[\s\S]*mov \[\w+\], \w+/);
  const pr=runX86_16({bytes:plain.bytes,convention:"near-caller",stackArgs:[0x400,9],externs:[
    {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
  ]});
  assert.equal(pr.ax,17);assert.equal(pr.ds[0x400],10);
  const d=compileV2(`uint16_t f(uint16_t x) {
    return /* @casm order=rtl */ sink(x?1:2,(g+3)<<1);
  }`,{defaultRegDir:"r",externs,globals:[{name:"g",address:0x400,type:UINT16_TYPE}]});
  assert.match(d.asm,/shl \w+, 1\s+push \w+[\s\S]*cmp /);
  for(const x of [0,1]) assert.equal(runX86_16({bytes:d.bytes,convention:"near-caller",stackArgs:[x],dsWords:new Map([[0x400,7]]),externs:[
    {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
  ]}).ax,x?21:22);
});

test("F49d: deferred ES copy, dead BX far base and CWD constant", () => {
  for(const loc of ["si","di"]){
    const f=compileV2(`uint16_t f(uint16_t x) {
      dos_set_es(0x5000);
      /* @casm loc=${loc} */ uint16_t saved=dos_get_es();
      (/* @casm stage=after-push */ sink(x));
      return saved;
    }`,{defaultRegDir:"r",externs:[f46Extern("sink",0x100,1)]});
    assert.match(f.asm,new RegExp("push word \\[bp\\+4\\]\\s+mov "+loc+", es\\s+call"));
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[9],externs:[
      {address:0x100,convention:"near-caller",stackBytes:2,fn:c=>{assert.equal(c.readStack16(0),9);return 0;}},
    ]}).ax,0x5000);
  }
  for (const dependent of [false,true]) {
    const f=compileV2(`uint16_t f(uint16_t x) {
      dos_set_es(0x5000);
      /* @casm loc=di */ uint16_t saved=dos_get_es();
      (/* @casm stage=after-push */ sink(${dependent?"saved":"x+1"}));
      return saved;
    }`,{defaultRegDir:"r",externs:[f46Extern("sink",0x100,1)]});
    const copy=f.asm.indexOf("mov di, es");
    const push=f.asm.lastIndexOf("push ",f.asm.indexOf("call 0x100"));
    assert.ok(copy>=0 && push>=0 && (push<copy)===!dependent,f.asm);
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[9],externs:[
      {address:0x100,convention:"near-caller",stackBytes:2,fn:c=>{
        assert.equal(c.readStack16(0),dependent?0x5000:10);return 0;
      }},
    ]}).ax,0x5000);
  }
  const p=compileV2(`uint16_t f(uint16_t __far *p) {
    /* @casm loc=bx */ uint16_t x=p[2]; return x;
  }`,{defaultRegDir:"r"});
  assert.match(p.asm,/les bx, \[bp\+4\][\s\S]*mov bx, \[es:bx\+4\]/);
  assert.equal(runX86_16({bytes:p.bytes,convention:"near-caller",stackArgs:[0x400,0x5000],farSegs:new Map([[0x5000,new Map([[0x404,0x34],[0x405,0x12]])]])}).ax,0x1234);
  for(const n of [0,1,32767,-1,-32768]){
    const f=compileV2(`int32_t f(void){ return (/* @casm form=cwd */ ${n}L); }`,{defaultRegDir:"r"});
    assert.match(f.asm,/mov ax, [^\n]+\s+cwd/);
    const r=runX86_16({bytes:f.bytes,convention:"near-caller"});
    assert.equal(r.dx*65536+r.ax,n>>>0);
  }
});

test("F49e: nested far long indexed argument and explicit ES ordering", () => {
  const externs=[{...f46Extern("inner",0x100,1),params:[{name:"a",type:UINT32_TYPE}]},f46Extern("sink",0x200,2)];
  const f=compileV2(`uint16_t f(uint32_t __far *p,uint16_t i) {
    return /* @casm order=rtl */ sink(inner(p[i]),7);
  }`,{defaultRegDir:"r",externs});
  assert.match(f.asm,/push byte 7[\s\S]*\[es:[^\]]+\][\s\S]*call 0x100/);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,1],
    farSegs:new Map([[0x5000,new Map([[0x404,4],[0x405,0],[0x406,8],[0x407,0]])]]),externs:[
      {address:0x100,convention:"near-caller",stackBytes:4,fn:c=>{assert.deepEqual([c.readStack16(0),c.readStack16(2)],[4,8]);return 12;}},
      {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
    ]}).ax,19);
  const e=compileV2(`uint16_t f(uint16_t p) {
    dos_set_es(0x5000);
    return /* @casm order=rtl */ sink(dos_es_load16(p),dos_es_load16(p+2));
  }`,{defaultRegDir:"r",externs});
  assert.match(e.asm,/mov es, \w+[\s\S]*\[es:/);
  assert.equal(runX86_16({bytes:e.bytes,convention:"near-caller",stackArgs:[0x400],
    farSegs:new Map([[0x5000,new Map([[0x400,3],[0x401,0],[0x402,5],[0x403,0]])]]),externs:[
      {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>10*c.readStack16(0)+c.readStack16(2)},
    ]}).ax,35);
});

test("F49f: addressed frame negation, DX:CX carry and narrow masks", () => {
  const f=compileV2(`int32_t f(int32_t a) {
    /* @casm wide=stack */ int32_t x=a; int32_t *p=&x; x=-x; return x;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/neg word \[bp-4\]\s+adc word \[bp-2\], 0\s+neg word \[bp-2\]/);
  for(const x of [0,1,0x12345678,0xffffffff]){
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16]});
    assert.equal(r.dx*65536+r.ax,(-x)>>>0);
  }
  for(const lo of ["ax","bx","cx","si","di"]){
    const c=compileV2(`uint32_t f(uint16_t x){
      /* @casm wide=dx:${lo} */ uint32_t v=(uint32_t)x+1; return v;
    }`,{defaultRegDir:"r"});
    assert.match(c.asm,new RegExp("sub\\.r dx, dx\\s+add "+lo+", 1\\s+adc\\.r dx, dx"));
    for(const x of [0,65535]){
      const r=runX86_16({bytes:c.bytes,convention:"near-caller",stackArgs:[x]});
      assert.equal(r.dx*65536+r.ax,x+1);
    }
  }
  for(const loc of ["ax","bx","cx","dx"]){
    const m=compileV2(`uint16_t f(uint8_t *p){
      /* @casm loc=${loc} */ uint16_t x=p[1];
      x = /* @casm form=imm16 */ x&15; return x;
    }`,{defaultRegDir:"r"});
    assert.doesNotMatch(m.asm,new RegExp("(?:sub|xor)(?:\\.r)? "+loc[0]+"h, "+loc[0]+"h"));
    assert.equal(runX86_16({bytes:m.bytes,convention:"near-caller",stackArgs:[0x400],dsInit:new Map([[0x401,0xf7]])}).ax,7);
  }
});

test("F49g: one-armed AL clamp and stage-after-push wide frame assignment", () => {
  for(const type of ["int8_t","uint8_t"]){
    const f=compileV2(`uint8_t f(${type} a){
      /* @casm loc=al */ ${type} x=a; if(x>9)x=9; return x;
    }`,{defaultRegDir:"r"});
    assert.match(f.asm,/cmp al, 9\s+j(?:le|be) [^\n]+\s+[^\n]*\s*mov al, 9/);
    assert.doesNotMatch(f.asm,/jmp /);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([type==="int8_t" ? 0x7e : 0x76,2,0xb0,9])),f.asm);
    for(const x of [0,8,9,10,127,255]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x]}).al,
      (type==="int8_t" && x>=128)?x:Math.min(x,9));
  }
  const f=compileV2(`uint32_t f(uint32_t a){
    /* @casm wide=stack */ uint32_t v;
    (/* @casm order=rtl stage=after-push */ sink(v=a+1));
    return v;
  }`,{defaultRegDir:"r",externs:[{...f46Extern("sink",0x100,1),params:[{name:"x",type:UINT32_TYPE}]}]});
  assert.match(f.asm,/push dx\s+push ax\s+mov \[bp-4\], ax\s+mov \[bp-2\], dx/);
  for(const x of [0,0xffff,0xffffffff]){
    const expected=(x+1)>>>0;
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16],externs:[
      {address:0x100,convention:"near-caller",stackBytes:4,fn:c=>{assert.equal(c.readStack16(0)+65536*c.readStack16(2),expected);return 0;}},
    ]});
    assert.equal(r.ax+r.dx*65536,expected);
  }
  const nested=compileV2(`uint32_t f(uint16_t a){
    /* @casm wide=stack */ uint32_t v;
    (/* @casm order=rtl stage=after-push */ sink(v=inner(a),7));
    return v;
  }`,{defaultRegDir:"r",externs:[
    {...f46Extern("inner",0x100,1),returnType:UINT32_TYPE},
    {...f46Extern("sink",0x200,2),params:[{name:"x",type:UINT32_TYPE},{name:"y",type:UINT16_TYPE}]},
  ]});
  assert.match(nested.asm,/push byte 7[\s\S]*call 0x100[\s\S]*push dx\s+push ax\s+mov \[bp-4\], ax\s+mov \[bp-2\], dx/,nested.asm);
  const nr=runX86_16({bytes:nested.bytes,convention:"near-caller",stackArgs:[9],externs:[
    {address:0x100,convention:"near-caller",stackBytes:2,fn:c=>c.readStack16(0)+1},
    {address:0x200,convention:"near-caller",stackBytes:6,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)],[10,0x5d5d,7]);return 0;
    }},
  ]});
  assert.equal(nr.ax,10);assert.equal(nr.dx,0x5d5d);
});


test("F49a: expression CX and LEA-form shift-add scaling", () => {
  for(const form of ["shift-add","lea"]) for(const k of [3,5,6,10,12,28]){
    const f=compileV2(`uint16_t f(uint16_t x) {
      return (/* @casm loc=cx form=${form} */ x*${k});
    }`,{defaultRegDir:"r"});
    assert.match(f.asm,/shl cx,/);
    for(const x of [0,1,12345,65535]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x]}).ax,(x*k)&65535);
  }
});

test("F49g: independent RTL stack argument hoists ahead of the AL clamp", () => {
  for (const ternary of [false,true]) {
    const f=compileV2(`uint16_t f(uint8_t a){
      /* @casm loc=al */ uint8_t x=a;
      ${ternary?"":"if(x>9)x=9;"}
      return /* @casm order=rtl */ sink(${ternary?"x>9?9:x":"x"},(g+3)<<1);
    }`,{defaultRegDir:"r",externs:[f46Extern("sink",0x100,2)],globals:[{name:"g",address:0x400,type:UINT16_TYPE}]});
    assert.match(f.asm,/shl \w+, 1\s+push \w+[\s\S]*cmp al, 9/);
    assert.match(f.asm,/cmp al, 9\s+j(?:be|le) [^\n]+[\s\S]*mov al, 9/);
    assert.doesNotMatch(f.asm,/jmp /);
    assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x76,2,0xb0,9])),f.asm);
    for(const x of [0,9,10,255]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x],
      dsWords:new Map([[0x400,7]]),externs:[{address:0x100,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)}]}).ax,Math.min(x,9)+20);
  }
});

test("F49g: signed assignment-expression clamp shares the sign extension", () => {
  const f=compileV2(`int16_t f(int8_t a) {
    /* @casm loc=al */ int8_t x;
    return (x=a)>9 ? 9 : x;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/cmp al, 9\s+jle [^\n]+[\s\S]*mov al, 9/);
  assert.doesNotMatch(f.asm,/jmp /);
  assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x7e,2,0xb0,9])),f.asm);
  for(const x of [-128,-1,0,9,10,127]) {
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&255]}).ax,Math.min(x,9)&65535);
  }
});

test("F49e: a nested call reads a stack-local computation after the trailing push", () => {
  const f=compileV2(`uint16_t f(uint16_t a) {
    /* @casm loc=stack */ uint16_t local=a;
    return /* @casm order=rtl */ sink(inner((uint32_t)(local+3)),7);
  }`,{defaultRegDir:"r",externs:[
    {...f46Extern("inner",0x100,1),params:[{name:"a",type:UINT32_TYPE}]},
    f46Extern("sink",0x200,2),
  ]});
  assert.match(f.asm,/push byte 7[\s\S]*add \w+, 3[\s\S]*call 0x100[\s\S]*call 0x200/);
  for(const a of [0,65535]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a],externs:[
    {address:0x100,convention:"near-caller",stackBytes:4,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2)],[(a+3)&65535,0],f.asm); return 19;
    }},
    {address:0x200,convention:"near-caller",stackBytes:4,fn:c=>c.readStack16(0)+c.readStack16(2)},
  ]}).ax,26);
});

test("F49b: legacy frame=enter retains the existing MOV/POP epilogue", () => {
  const src=`/* @casm frame=enter */ uint16_t f(uint16_t x) {
    /* @casm loc=stack */ uint16_t local=x; return local+1;
  }`;
  const legacy=compileV2(src,{defaultRegDir:"r",preserveLegacyBodyEncoding:true});
  const modern=compileV2(src,{defaultRegDir:"r"});
  assert.match(legacy.asm,/mov\.r sp, bp\s+pop bp\s+ret/);
  assert.doesNotMatch(legacy.asm,/\bleave\b/);
  assert.match(modern.asm,/leave\s+ret/);
  for(const f of [legacy,modern]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[9]}).ax,10);
});

// F50c: RTL global-assignment tails and far pointer + constant pairs.
test("F50c: RTL global assignment argument is a two-use tail after the trailing push", () => {
  const externs = [f46Extern("inner", 0x100, 1), f46Extern("sink", 0x200, 2)];
  const globals = [{ name: "g", address: 0x400, type: UINT16_TYPE }];
  for (const nested of [false, true]) {
    const src = `uint16_t f(uint16_t x) {
      return /* @casm order=rtl */ sink(g = ${nested ? "inner(x)" : "x + 1"}, 7);
    }`;
    const f = compileV2(src, { defaultRegDir: "r", externs, globals });
    assert.match(f.asm, /push byte 7[\s\S]*mov \[1024\], ax\s+push ax\s+call 0x200/, f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", externs, globals, preserveLegacyBodyEncoding: true });
    for (const c of [f, legacy]) for (const x of [0, 9, 65535]) {
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [x], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => (e.readStack16(0) + 1) & 0xffff },
        { address: 0x200, convention: "near-caller", stackBytes: 4, fn: e => {
          assert.deepEqual([e.readStack16(0), e.readStack16(2)], [(x + 1) & 0xffff, 7]);
          return 42;
        } },
      ] });
      assert.equal(r.ax, 42);
      assert.equal(r.ds[0x400] | r.ds[0x401] << 8, (x + 1) & 0xffff);
    }
  }
  // A right-hand argument that reads the same global keeps source order.
  const reads = compileV2(`uint16_t f(uint16_t x) {
    return /* @casm order=rtl */ sink(g = x + 1, g);
  }`, { defaultRegDir: "r", externs, globals });
  assert.match(reads.asm, /mov \[1024\], ax\s+push word \[1024\]/, reads.asm);
});

test("F50c: far pointer plus constant stays in one DX:AX RTL slice", () => {
  const far = makePtrType(UINT8_TYPE, false, "far");
  const externs = [f46Extern("inner", 0x100, 1),
    { ...f46Extern("sink", 0x200, 2), params: [{ name: "p", type: far }, { name: "n", type: UINT16_TYPE }] }];
  const structs = [{ name: "P", size: 8, fields: [{ name: "a", offset: 0, type: UINT16_TYPE }, { name: "field", offset: 4, type: UINT8_TYPE }] }];
  for (const [param, argument, k] of [
    ["uint8_t __far *p", "p + 3", 3], ["uint8_t __far *p", "(uint8_t __far *)p - 2", -2],
    ["struct P __far *p", "&p->field", 4],
  ] as const) for (const nested of [false, true]) {
    const src = `uint16_t f(${param}, uint16_t x) {
      return /* @casm order=rtl */ sink(${argument}, ${nested ? "inner(x)" : "x + 1"});
    }`;
    const f = compileV2(src, { defaultRegDir: "r", externs, structs });
    assert.match(f.asm, new RegExp(`mov ax, \\[bp\\+4\\]\\s+mov dx, \\[bp\\+6\\]\\s+${k > 0 ? "add" : "sub"} ax, ${Math.abs(k)}\\s+push dx\\s+push ax\\s+call 0x200`), f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", externs, structs, preserveLegacyBodyEncoding: true });
    assert.doesNotMatch(legacy.asm, /push dx\s+push ax\s+call 0x200/, legacy.asm);
    for (const c of [f, legacy]) for (const off of [0x400, 0xffff]) {
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [off, 0x5000, 9], externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => (e.readStack16(0) + 1) & 0xffff },
        { address: 0x200, convention: "near-caller", stackBytes: 6, fn: e => {
          assert.deepEqual([e.readStack16(0), e.readStack16(2), e.readStack16(4)], [(off + k) & 0xffff, 0x5000, 10]);
          return 42;
        } },
      ] });
      assert.equal(r.ax, 42);
    }
  }
});

// F50d: pure NEG/NOT/shift setup and deferred far register arguments.
test("F50d: a saved SI/DI copy stages after pushes even across NEG/NOT/shift setup", () => {
  const sink = { name: "sink", asmTarget: "0x0100", convention: "near-callee" as const,
    params: ["a", "b"].map(name => ({ name, type: UINT16_TYPE })), returnType: { kind: "void" as const } };
  for (const loc of ["si", "di"] as const) for (const [expr, op, fn] of [
    ["-old", "neg", (x: number) => -x & 0xffff],
    ["~old", "not", (x: number) => ~x & 0xffff],
    ["old >> 2", "shr", (x: number) => x >> 2],
    ["(int16_t)old >> 1", "sar", (x: number) => ((x << 16 >> 16) >> 1) & 0xffff],
  ] as const) {
    const f = compileV2(`uint16_t f(uint16_t x, uint16_t y) {
      /* @casm loc=${loc} */ uint16_t old = x;
      /* @casm loc=ax */ uint16_t source = y;
      /* @casm loc=${loc} */ uint16_t next = source;
      (/* @casm stage=after-push */ sink(${expr}, 7));
      return next;
    }`, { defaultRegDir: "r", externs: [sink] });
    assert.match(f.asm, new RegExp(`${op} \\w+[^\\n]*\\s+push byte 7\\s+push \\w+\\s+mov\\.r ${loc}, ax\\s+call`), f.asm);
    for (const x of [0, 1, 0x8001, 0xffff]) assert.equal(runX86_16({
      bytes: f.bytes, convention: "near-caller", stackArgs: [x, 0xabcd],
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: c => {
        assert.deepEqual([c.readStack16(0), c.readStack16(2)], [fn(x), 7]);
        assert.equal(c.regs[loc], 0xabcd);
      } }],
    }).ax, 0xabcd);
  }
});

test("F50d: a far register argument load is deferred past a nested RTL stack-argument call", () => {
  const externs = [f46Extern("inner", 0x100, 1),
    { ...f46Extern("outer", 0x200, 2, ["ax"]), convention: "near-callee" as const }];
  for (const add of [false, true]) {
    const src = `uint16_t f(uint16_t __far *p, uint16_t b) {
      return /* @casm order=rtl */ outer(p[1]${add ? " + 3" : ""}, inner(b));
    }`;
    const f = compileV2(src, { defaultRegDir: "r", externs });
    assert.match(f.asm, new RegExp(`call 0x100\\s+add sp, 2\\s+push ax\\s+les bx, \\[bp\\+4\\]\\s+mov ax, \\[es:bx\\+2\\]${add ? "\\s+add ax, 3" : ""}\\s+call 0x200`), f.asm);
    assert.doesNotMatch(f.asm, /push si/, f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", externs, preserveLegacyBodyEncoding: true });
    for (const c of [f, legacy]) {
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000, 9],
        farSegs: new Map([[0x5000, new Map([[0x402, 0x34], [0x403, 0x12]])]]), externs: [
          { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => e.readStack16(0) + 1 },
          { address: 0x200, convention: "near-callee", stackBytes: 2, fn: e => {
            assert.equal(e.regs.ax, add ? 0x1237 : 0x1234);
            return e.readStack16(0) + 100;
          } },
        ] });
      assert.equal(r.ax, 110);
    }
  }
  // A far read through a local pointer copy is deferred just as safely.
  const moved = compileV2(`uint16_t f(uint16_t __far *p, uint16_t b) {
    uint16_t __far *q = p;
    return /* @casm order=rtl */ outer(q[1], inner(b));
  }`, { defaultRegDir: "r", externs });
  assert.equal(runX86_16({ bytes: moved.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000, 9],
    farSegs: new Map([[0x5000, new Map([[0x402, 0x34], [0x403, 0x12]])]]), externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => e.readStack16(0) + 1 },
      { address: 0x200, convention: "near-callee", stackBytes: 2, fn: e => { assert.equal(e.regs.ax, 0x1234); return e.readStack16(0); } },
    ] }).ax, 10);
});


test("F50a: share-tail reuses an earlier conditional that falls through into the fallback", () => {
  const src = (share: boolean) => `int16_t f(int16_t mode) {
    if (mode != 0) goto other;
    if ((g_flags & 0x40) != 0) goto hit;
  miss:
    return 0;
  hit:
    return 1;
  other:
    ${share ? "/* @casm form=share-tail */" : ""} if ((g_flags & 0x80) != 0) goto hit;
    goto miss;
  }`;
  const globals = [{ name: "g_flags", address: 0x5383, type: UINT8_TYPE }];
  const f = compileV2(src(true), { defaultRegDir: "r", globals });
  assert.match(f.asm, /test byte \[21379\], 64\n\.shared_branch_\d+:\n  jne \.label_hit_\d+\n\.label_miss_\d+:/, f.asm);
  assert.match(f.asm, /test byte \[21379\], 128\n  jmp short \.shared_branch_\d+/, f.asm);
  assert.equal((f.asm.match(/\bjne \.label_hit/g) ?? []).length, 1, f.asm);
  const plain = compileV2(src(false), { defaultRegDir: "r", globals });
  assert.equal(f.bytes.length, plain.bytes.length - 2, f.asm + plain.asm); // jcc+jmp -> one short jmp
  for (const mode of [0, 1, 0xffff]) for (const flags of [0, 0x40, 0x80, 0xc0]) {
    const want = mode ? Number((flags & 0x80) !== 0) : Number((flags & 0x40) !== 0);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [mode], dsInit: new Map([[0x5383, flags]]) }).ax, want, f.asm);
  }
  // Legacy encoding keeps rejecting an earlier fallthrough-only anchor.
  assert.throws(() => compileV2(src(true), { defaultRegDir: "r", globals, preserveLegacyBodyEncoding: true }), /share-tail/);
});

test("F50b: pad=nop on a shared-call site trails its jump instead of splitting the shared prefix", () => {
  const externs = [{ ...f46Extern("left", 0x100, 2) }];
  const f = compileV2(`int16_t f(int16_t x) {
    int16_t r;
    if (x == 1) { r = /* @casm form=shared-call pad=nop */ left(x, 1); goto done; }
    if (x == 2) { r = /* @casm form=shared-call */ left(x, 2); goto done; }
    r = /* @casm form=shared-call pad=nop */ left(x, 3);
  done:
    return r + 1;
  }`, { defaultRegDir: "r", externs });
  assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1, f.asm);
  assert.match(f.asm, /mov ax, 1\n  jmp short \.shared_call_\d+\n\.shared_call_pad_\d+:\n  nop\n/, f.asm);
  assert.match(f.asm, /call 0x100\n  mov\.r sp, bp\n  nop\n\.label_done_\d+:/, f.asm);
  assert.equal((f.asm.match(/\bnop\b/g) ?? []).length, 2, f.asm);
  for (const x of [0, 1, 2, 3]) assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x], externs: [
    { address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => c.readStack16(0) * 10 + c.readStack16(2) },
  ] }).ax, x * 10 + (x === 1 ? 1 : x === 2 ? 2 : 3) + 1);
  const ret = compileV2(`int16_t f(int16_t x) {
    if (x) return /* @casm form=shared-call pad=nop */ left(x, 1);
    return /* @casm form=shared-call */ left(x, 1);
  }`, { defaultRegDir: "r", externs });
  assert.equal(ret.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1, ret.asm);
  assert.match(ret.asm, /jmp short \.shared_call_\d+\n\.shared_call_pad_\d+:\n  nop\n/, ret.asm);
  for (const x of [0, 5]) assert.equal(runX86_16({ bytes: ret.bytes, convention: "near-caller", stackArgs: [x], externs: [
    { address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => c.readStack16(0) + c.readStack16(2) },
  ] }).ax, x + 1);
});

test("F50b: four-plus shared-call sites factor two distinct sub-prefix buckets", () => {
  const params = ["a", "b"].map(name => ({ name, type: INT16_TYPE }));
  const options = { defaultRegDir: "r" as const, convention: "far-caller" as const,
    globals: [{ name: "gv", address: 0x300, type: INT16_TYPE }],
    externs: [{ name: "g", asmTarget: "0x0100", convention: "near-caller" as const, params, returnType: INT16_TYPE }] };
  const f = compileV2(`int16_t f(int16_t x) {
    if (x == 1) return /* @casm form=shared-call */ g(7, x + 5);
    if (x == 2) return /* @casm form=shared-call */ g(7, x - 9);
    if (x == 3) return /* @casm form=shared-call */ g(7, gv);
    if (x == 4) return /* @casm form=shared-call */ g(7, gv);
    return /* @casm form=shared-call */ g(7, 3);
  }`, options);
  const labels = new Set(f.asm.match(/\.shared_call_prefix_\d+(?=:)/g) ?? []);
  assert.equal(labels.size, 2, f.asm);
  assert.equal((f.asm.match(/push word \[768\]/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/push ax\n/g) ?? []).length, 2, f.asm); // `push ax` bucket + shared `mov ax, 7; push ax`
  assert.equal(f.mir.blocks.flatMap(b => b.insts).filter(i => i.op === "call").length, 1, f.asm);
  assert.match(f.asm, /\.shared_call_prefix_\d+:\n  push word \[768\]\n  jmp short \.shared_call_\d+/, f.asm);
  for (const x of [0, 1, 2, 3, 4, 5, 0xfff0]) {
    const r = runX86_16({ bytes: f.bytes, convention: "far-caller", stackArgs: [x], dsWords: new Map([[0x300, 1000]]),
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 4, fn: c => {
        assert.equal(c.readStack16(0), 7);
        return c.readStack16(2);
      } }] });
    assert.equal(r.ax, x === 1 ? x + 5 : x === 2 ? (x - 9) & 0xffff : x === 3 || x === 4 ? 1000 : 3, f.asm);
  }
  // Three sites can only have one proper bucket: the F43b shape is unchanged.
  const three = compileV2(`int16_t f(int16_t x) {
    if (x == 1) return /* @casm form=shared-call */ g(7, x + 5);
    if (x == 2) return /* @casm form=shared-call */ g(7, x - 9);
    return /* @casm form=shared-call */ g(7, gv);
  }`, options);
  assert.equal(new Set(three.asm.match(/\.shared_call_prefix_\d+(?=:)/g) ?? []).size, 1, three.asm);
});



test("F50e: widening multiply folds an indexed word load into 1-op imul word [bx+disp] / [bp+si+disp]", () => {
  const ks = [0, 1, -1, 7, 1234, 32767, -32768];
  const p = compileV2(`int32_t f(int16_t *p, int16_t k) {
    /* @casm loc=bx */ int16_t *q = p; return (int32_t)k * q[3];
  }`, { defaultRegDir: "r" });
  assert.match(p.asm, /mov ax, \[bp\+6\]\s+imul word \[bx\+6\]/, p.asm);
  assert.doesNotMatch(p.asm, /imul bx/);
  for (const k of ks) for (const x of [0, -1, 300, 32767, -32768]) {
    const r = runX86_16({ bytes: p.bytes, convention: "near-caller", stackArgs: [0x400, k & 0xffff],
      dsWords: new Map([[0x406, x & 0xffff]]) });
    assert.equal(r.dx * 65536 + r.ax, (k * x) >>> 0, p.asm);
  }
  const a = compileV2(`int32_t f(int16_t k, uint16_t j) {
    int16_t a[4]; /* @casm loc=si */ uint16_t i = j; a[i] = k; return (int32_t)k * a[i];
  }`, { defaultRegDir: "r" });
  assert.match(a.asm, /mov ax, \[bp\+4\]\s+imul word \[bp\+si-8\]/, a.asm);
  for (const k of ks) for (const j of [0, 3]) {
    const r = runX86_16({ bytes: a.bytes, convention: "near-caller", stackArgs: [k & 0xffff, j] });
    assert.equal(r.dx * 65536 + r.ax, (k * k) >>> 0, a.asm);
  }
});

test("F50e: word shifts fold in place into indexed, stack-array, global and frame memory", () => {
  const words = [0, 1, 0x4000, 0x8000, 0xffff, 0x1234];
  const b = compileV2(`void f(uint16_t *p) { /* @casm loc=bx */ uint16_t *q = p; q[3] <<= 1; }`, { defaultRegDir: "r" });
  assert.match(b.asm, /shl word \[bx\+6\], 1/, b.asm);
  assert.doesNotMatch(b.asm, /mov \[bx\+6\]/);
  for (const x of words) {
    const r = runX86_16({ bytes: b.bytes, convention: "near-caller", stackArgs: [0x400], dsWords: new Map([[0x406, x]]) });
    assert.equal(r.ds[0x406] | r.ds[0x407] << 8, (x << 1) & 0xffff);
  }
  const s = compileV2(`uint16_t f(uint16_t k, uint16_t j) {
    uint16_t a[4]; /* @casm loc=si */ uint16_t i = j; a[i] = k; a[i] <<= 1; return a[i];
  }`, { defaultRegDir: "r" });
  assert.match(s.asm, /shl word \[bp\+si-8\], 1/, s.asm);
  for (const x of words) for (const j of [0, 3])
    assert.equal(runX86_16({ bytes: s.bytes, convention: "near-caller", stackArgs: [x, j] }).ax, (x << 1) & 0xffff);
  for (const n of [1, 3, 15]) {
    const g = compileV2(`void f(void) { g >>= ${n}; }`, { defaultRegDir: "r",
      globals: [{ name: "g", address: 0x400, type: INT16_TYPE }] });
    assert.match(g.asm, new RegExp(`sar word \\[1024\\], ${n}`), g.asm);
    assert.doesNotMatch(g.asm, /mov \[1024\]/);
    for (const x of words) {
      const r = runX86_16({ bytes: g.bytes, convention: "near-caller", dsWords: new Map([[0x400, x]]) });
      assert.equal(r.ds[0x400] | r.ds[0x401] << 8, ((x << 16 >> 16) >> n) & 0xffff);
    }
  }
  const l = compileV2(`int16_t f(int16_t k) { /* @casm loc=stack */ int16_t v = k; v >>= 2; return v; }`, { defaultRegDir: "r" });
  assert.match(l.asm, /sar word \[bp-2\], 2/, l.asm);
  for (const x of words)
    assert.equal(runX86_16({ bytes: l.bytes, convention: "near-caller", stackArgs: [x] }).ax, ((x << 16 >> 16) >> 2) & 0xffff);
});

test("F50e: in-place wide=stack local32 <<= 1 emits shl word [bp-N], 1; rcl word [bp-N+2], 1", () => {
  for (const type of ["int32_t", "uint32_t"]) {
    const f = compileV2(`${type} f(${type} k) { /* @casm wide=stack */ ${type} v = k; v <<= 1; return v; }`, { defaultRegDir: "r" });
    assert.match(f.asm, /shl word \[bp-4\], 1\s+rcl word \[bp-2\], 1/, f.asm);
    assert.doesNotMatch(f.asm, /rcl dx/);
    for (const x of [0, 1, 0x8000, 0xffff, 0x80000000, 0x7fffffff, 0xffffffff, 0x12348765]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x & 0xffff, x >>> 16] });
      assert.equal(r.dx * 65536 + r.ax, (x * 2) % 0x100000000, f.asm);
    }
  }
  const legacy = compileV2(`int32_t f(int32_t k) { /* @casm wide=stack */ int32_t v = k; v <<= 1; return v; }`,
    { defaultRegDir: "r", preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /shl word \[bp-4\]/);
});

test("F50e: dos_relocated_address high word alone emits only the segment move", () => {
  for (const [seg, off] of [[0x1234, 0x10], [0x181f, 0xf6], [0xffff, 0x1234]]) {
    const f = compileV2(`uint16_t f(void) { return (uint16_t)(dos_relocated_address(${seg}, ${off}) >> 16); }`, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`mov ax, ${seg}\\b`), f.asm);
    assert.doesNotMatch(f.asm, /mov dx,/, f.asm);
    const marked = f.mir.blocks.flatMap(b => b.insts).filter(i => i.relocatedSegment !== undefined);
    assert.equal(marked.length, 1, f.asm);
    assert.equal(marked[0].relocatedSegment, seg);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller" }).ax, seg);
    const s = compileV2(`uint16_t f(void) {
      /* @casm loc=si */ uint16_t s = (uint16_t)(dos_relocated_address(${seg}, ${off}) >> 16); return s + 1;
    }`, { defaultRegDir: "r" });
    assert.match(s.asm, new RegExp(`mov si, ${seg}\\b`), s.asm);
    assert.doesNotMatch(s.asm, new RegExp(`mov \\w+, ${off}\\b`), s.asm);
    assert.equal(runX86_16({ bytes: s.bytes, convention: "near-caller" }).ax, (seg + 1) & 0xffff);
  }
  // The full 32-bit value still materializes both words.
  const full = compileV2(`uint32_t f(void) { return dos_relocated_address(0x1234, 0x10); }`, { defaultRegDir: "r" });
  const r = runX86_16({ bytes: full.bytes, convention: "near-caller" });
  assert.deepEqual([r.ax, r.dx], [0x10, 0x1234]);
});

test("F50f: a resident LES of a global far pointer is pushed as ES:BX", () => {
  const farp=makePtrType(UINT16_TYPE,false,"far");
  const sink={...f46Extern("sink",0x100,2),params:[{name:"p",type:farp},{name:"v",type:UINT16_TYPE}]};
  const globals=[{name:"g",address:0x400,type:farp},{name:"g2",address:0x402,type:UINT16_TYPE}];
  const run=(bytes:Uint8Array,seg:number)=>runX86_16({bytes,convention:"near-caller",
    dsWords:new Map([[0x400,0x10],[0x402,0x5000]]),
    farSegs:new Map([[0x5000,new Map([[0x14,0x34],[0x15,0x12]])]]),externs:[
      {address:0x100,convention:"near-caller",stackBytes:6,fn:c=>{
        assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)],[0x10,seg,0x1234]);return 7;}},
    ]}).ax;
  for(const order of [""," /* @casm order=rtl */"]){
    const f=compileV2(`uint16_t f(void){ uint16_t v=g[2]; return${order} sink(g,v); }`,{defaultRegDir:"r",globals,externs:[sink]});
    assert.match(f.asm,/les bx, \[1024\][\s\S]*push \w+\s+push es\s+push bx\s+call 0x100/,f.asm);
    assert.doesNotMatch(f.asm,/\[1026\]/);
    assert.equal(run(f.bytes,0x5000),7);
  }
  // Writing the segment word invalidates the resident pair.
  const w=compileV2(`uint16_t f(void){ uint16_t v=g[2]; g2=0x5000; return sink(g,v); }`,{defaultRegDir:"r",globals,externs:[sink]});
  assert.doesNotMatch(w.asm,/push es/);
  assert.equal(run(w.bytes,0x5000),7);
  const legacy=compileV2(`uint16_t f(void){ uint16_t v=g[2]; return sink(g,v); }`,{defaultRegDir:"r",globals,externs:[sink],preserveLegacyBodyEncoding:true});
  assert.doesNotMatch(legacy.asm,/push es/);
  assert.equal(run(legacy.bytes,0x5000),7);
});

test("F50f: frame_var - global subtracts the global from memory", () => {
  const globals=[{name:"g",address:0x400,type:INT16_TYPE}];
  for(const [src,re] of [
    [`int16_t f(int16_t x){ return x - g; }`,/mov ax, \[bp\+4\]\s+sub ax, \[1024\]/],
    [`int16_t f(int16_t x){ /* @casm loc=stack */ int16_t l=x*3; return l - g; }`,/mov ax, \[bp-2\]\s+sub ax, \[1024\]/],
  ] as const){
    const f=compileV2(src,{defaultRegDir:"r",globals});
    assert.match(f.asm,re,f.asm);
    assert.doesNotMatch(f.asm,/mov ax, \[1024\]/);
    const k=src.includes("*3")?3:1;
    for(const [x,g] of [[0,0],[5,7],[65535,1],[32768,65535]])
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x],dsWords:new Map([[0x400,g]])}).ax,(x*k-g)&65535);
  }
});

test("F50g: form=or on a ternary condition tests a global or call result with OR", () => {
  const g=compileV2(`uint16_t f(void){ return (/* @casm form=or */ g) ? 3 : 5; }`,
    {defaultRegDir:"r",globals:[{name:"g",address:0x400,type:UINT16_TYPE}]});
  assert.match(g.asm,/mov ax, \[1024\]\s+or(?:\.r)? ax, ax\s+je /,g.asm);
  for(const v of [0,1,0x8000]) assert.equal(runX86_16({bytes:g.bytes,convention:"near-caller",dsWords:new Map([[0x400,v]])}).ax,v?3:5);
  const c=compileV2(`uint16_t f(uint16_t x){ return (/* @casm form=or */ sink(x,1)) ? 3 : 5; }`,
    {defaultRegDir:"r",externs:[f46Extern("sink",0x100,2)]});
  assert.match(c.asm,/call 0x100\s+add sp, 4\s+or(?:\.r)? ax, ax\s+je /,c.asm);
  for(const x of [0,1,9]) assert.equal(runX86_16({bytes:c.bytes,convention:"near-caller",stackArgs:[x],externs:[
    {address:0x100,convention:"near-caller",stackBytes:4,fn:s=>s.readStack16(0)-s.readStack16(2)}]}).ax,x===1?5:3);
});

test("F50g: two uint8_t ternary arms share one zero extension after the merge", () => {
  const f=compileV2(`uint16_t f(uint16_t c, uint8_t *p){ return c ? (uint8_t)p[0] : (uint8_t)p[1]; }`,{defaultRegDir:"r"});
  assert.equal((f.asm.match(/sub(?:\.r)? ah, ah/g) ?? []).length,1,f.asm);
  assert.match(f.asm,/\.ternary_merge_\d+:\s+sub(?:\.r)? ah, ah/);
  for(const c of [0,1]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[c,0x400],dsInit:new Map([[0x400,0xfe],[0x401,0x81]])});
    assert.equal(r.ax,c?0xfe:0x81);
  }
  const legacy=compileV2(`uint16_t f(uint16_t c, uint8_t *p){ return c ? (uint8_t)p[0] : (uint8_t)p[1]; }`,{defaultRegDir:"r",preserveLegacyBodyEncoding:true});
  assert.equal((legacy.asm.match(/sub(?:\.r)? ah, ah/g) ?? []).length,2,legacy.asm);
});

test("F50g: an independent frame parameter hoists ahead of a mixed-call ternary", () => {
  const f=compileV2(`uint16_t f(uint16_t a,uint16_t b,uint16_t c){
    return /* @casm order=rtl */ sink(c, a ? 1 : 2, b);
  }`,{defaultRegDir:"r",externs:[f46Extern("sink",0x100,3,["ax"])]});
  assert.match(f.asm,/push word \[bp\+6\]\s+cmp word \[bp\+4\], 0[\s\S]*ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+8\]\s+call/,f.asm);
  for(const a of [0,1]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,20,300],externs:[
    {address:0x100,convention:"near-caller",stackBytes:4,fn:s=>{
      assert.deepEqual([s.regs.ax,s.readStack16(0),s.readStack16(2)],[300,a?1:2,20]);return 9;}}]}).ax,9);
  // A parameter the diamond itself reads stays in the merge block.
  const r=compileV2(`uint16_t f(uint16_t a,uint16_t b,uint16_t c){
    return /* @casm order=rtl */ sink(c, b ? b : 2, b);
  }`,{defaultRegDir:"r",externs:[f46Extern("sink",0x100,3,["ax"])]});
  assert.match(r.asm,/ternary_merge_\d+:\s+push word \[bp\+6\]/,r.asm);
});

test("F50h: form=shift-add anchor=here prefers CX as the saved multiplicand scratch register", () => {
  const f = compileV2(`uint16_t f(uint16_t x) {
    /* @casm loc=ax */ uint16_t v = x;
    return /* @casm form=shift-add anchor=here */ (v * 13);
  }`, { defaultRegDir: "r" });
  assert.match(f.asm, /mov(?:\.r)? cx, ax\s+shl ax, 1\s+add(?:\.r)? ax, cx\s+shl ax, 2\s+add(?:\.r)? ax, cx/, f.asm);
  for (const x of [0, 1, 7, 100, 5000])
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, (x * 13) & 0xffff);
});

test("F50i: form=share-tail skips other share-tail request blocks as anchors", () => {
  const f = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
    if (a == 1) goto yes;
  no:
    return 0;
  yes:
    if (b == 2) {
      /* @casm form=share-tail */ if (a == 28) goto yes;
      goto no;
    }
    /* @casm form=share-tail */ if (a == 25) goto yes;
    goto no;
  }`, { defaultRegDir: "r" });
  assert.equal((f.asm.match(/shared_branch_\d+:/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/jmp .*shared_branch_/g) ?? []).length, 2, f.asm);
  for (const [a, b, exp] of [[1, 0, 0], [0, 0, 0]] as const)
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a, b] }).ax, exp);
});

test("F50j: form=wide-copy on reg16=reg16 after sub hi,hi copies before the high-byte clear", () => {
  const f = compileV2(`uint16_t f(uint8_t *p, uint16_t seed) {
    /* @casm loc=ax */ uint16_t acc = seed;
    /* @casm loc=al */ uint8_t g = p[0];
    /* @casm form=sub-zero */ acc = g;
    /* @casm loc=cx form=wide-copy */ uint16_t gc = acc;
    return acc + (uint8_t)gc;
  }`, { defaultRegDir: "r" });
  assert.match(f.asm, /mov(?:\.r)? cx, ax\s+sub(?:\.r)? ah, ah/, f.asm);
  for (const [b, s] of [[0, 0x1200], [5, 0xab00], [200, 0xff00]])
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, s],
      dsInit: new Map([[0x400, b]]) }).ax, (b * 2) & 0xffff);
});

// F51a: stage=after-push defers independent frame stores and saved-register copies.
test("F51a: an RTL assignment-chain frame store is deferred past later pushes on caller and callee cleanup", () => {
  for (const convention of ["near-caller", "near-callee"] as const) {
    const sink = { ...f46Extern("sink", 0x100, 3), convention };
    const src = (stage: string) => `uint16_t f(uint16_t a, uint16_t b) {
      /* @casm loc=stack */ int16_t s;
      /* @casm loc=cx */ uint16_t x;
      (/* @casm order=rtl ${stage} */ sink((x = a + 12), (s = b + 1), 0x92));
      return s;
    }`;
    const f = compileV2(src("stage=after-push"), { defaultRegDir: "r", externs: [sink] });
    assert.match(f.asm, /push 146\s+mov ax, \[bp\+6\]\s+add ax, 1\s+push ax\s+mov cx, \[bp\+4\]\s+add cx, 12\s+push cx\s+mov \[bp-2\], ax\s+call 0x100/, f.asm);
    const plain = compileV2(src(""), { defaultRegDir: "r", externs: [sink] });
    assert.match(plain.asm, /mov \[bp-2\], ax\s+push ax/, plain.asm);
    const legacy = compileV2(src("stage=after-push"), { defaultRegDir: "r", externs: [sink], preserveLegacyBodyEncoding: true });
    assert.doesNotMatch(legacy.asm, /push cx\s+mov \[bp-2\], ax/, legacy.asm);
    for (const c of [f, plain, legacy]) for (const [a, b] of [[0, 0], [5, 9], [0xffff, 0xffff]]) {
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [a, b], externs: [
        { address: 0x100, convention, stackBytes: 6, fn: e => {
          assert.deepEqual([e.readStack16(0), e.readStack16(2), e.readStack16(4)], [(a + 12) & 0xffff, (b + 1) & 0xffff, 0x92]);
          return 0x7777;
        } },
      ] });
      assert.equal(r.ax, (b + 1) & 0xffff, c.asm);
    }
  }
  // A later argument slice that overwrites the stored register keeps the store ahead of it.
  const clobber = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
    /* @casm loc=stack */ int16_t s;
    /* @casm loc=ax */ uint16_t x;
    (/* @casm order=rtl stage=after-push */ sink((x = a + 12), (s = b + 1), 0x92));
    return s;
  }`, { defaultRegDir: "r", externs: [f46Extern("sink", 0x100, 3)] });
  assert.match(clobber.asm, /mov \[bp-2\], ax\s+push ax\s+mov ax, \[bp\+4\]/, clobber.asm);
  for (const [a, b] of [[0, 0], [3, 41]]) assert.equal(runX86_16({ bytes: clobber.bytes, convention: "near-caller", stackArgs: [a, b], externs: [
    { address: 0x100, convention: "near-caller", stackBytes: 6, fn: e => {
      assert.deepEqual([e.readStack16(0), e.readStack16(2)], [a + 12, b + 1]);
    } },
  ] }).ax, b + 1);
});

test("F51a: a DI wide frame save moves past every outgoing push including a trailing constant", () => {
  const rep = { name: "rep", asmTarget: "0x100", convention: "near-caller" as const,
    params: [{ name: "k", type: INT16_TYPE }, { name: "v", type: INT32_TYPE }], returnType: { kind: "void" as const } };
  const src = `int32_t f(uint16_t a) {
    /* @casm wide=stack */ int32_t net;
    /* @casm loc=ax */ int16_t value = a;
    {
      /* @casm loc=dx form=sub-zero */ int16_t net_hi = 0;
      /* @casm loc=di */ int16_t net_lo = value;
      net = (int32_t)casm_make32(net_hi, net_lo);
      (/* @casm stage=after-push */ rep(2, (int32_t)casm_make32(net_hi, value)));
    }
    return net;
  }`;
  const f = compileV2(src, { defaultRegDir: "r", externs: [rep] });
  assert.match(f.asm, /push dx\s+push ax\s+push byte 2\s+mov(?:\.r)? di, ax\s+mov \[bp-4\], di\s+mov \[bp-2\], dx\s+call 0x100/, f.asm);
  const legacy = compileV2(src, { defaultRegDir: "r", externs: [rep], preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /push byte 2\s+mov(?:\.r)? di, ax/, legacy.asm);
  for (const c of [f, legacy]) for (const a of [0, 1, 0x8000, 0xffff]) {
    const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [a], externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 6, fn: e => {
        assert.deepEqual([e.readStack16(0), e.readStack16(2), e.readStack16(4)], [2, a, 0]);
        assert.equal(e.regs.di, a);
      } },
    ] });
    assert.deepEqual([r.ax, r.dx], [a, 0], c.asm);
  }
});

test("F51a: a saved-register copy of a register parameter stages after the push on a caller-cleanup call", () => {
  const sink = { name: "s1", asmTarget: "0x100", convention: "near-caller" as const,
    params: [{ name: "p", type: makePtrType(UINT16_TYPE) }], returnType: { kind: "void" as const } };
  const f = compileV2(`void f(uint16_t *key, uint16_t __far *d) {
    /* @casm loc=si */ uint16_t *t;
    t = key;
    (/* @casm stage=after-push */ s1(key));
    d[0] = t[0];
  }`, { defaultRegDir: "r", externs: [sink], regArgs: ["bx"], convention: "near-callee" });
  assert.match(f.asm, /push bx\s+mov(?:\.r)? si, bx\s+call 0x100\s+add sp, 2/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-callee", regArgs: { bx: 0x400 }, stackArgs: [0x10, 0x5000],
    dsWords: new Map([[0x400, 0xbeef]]), externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => {
        assert.equal(e.readStack16(0), 0x400);
        assert.equal(e.regs.si, 0x400);
        e.regs.bx = 0;
      } },
    ] });
  assert.equal(r.farSegs.get(0x5000)![0x10] | r.farSegs.get(0x5000)![0x11] << 8, 0xbeef);
});

// F51b: order=rtl pushes independent stack arguments before register-argument setup.
const f51PairCall = (name: string, address: number, convention: "near-caller" | "near-callee", last = UINT16_TYPE as any) => ({
  name, asmTarget: "0x" + address.toString(16), convention, regArgs: ["ax", "dx"] as ("ax" | "dx")[],
  params: [{ name: "n", type: UINT16_TYPE }, { name: "h", type: UINT16_TYPE }, { name: "a", type: UINT16_TYPE }, { name: "b", type: last }],
  returnType: UINT16_TYPE,
});
const f51PairStub = (address: number, convention: "near-caller" | "near-callee", check: (c: any) => void) =>
  ({ address, convention, stackBytes: 4, fn: (c: any) => { check(c); return (c.regs.ax ^ c.regs.dx ^ c.readStack16(0) ^ c.readStack16(2)) & 0xffff; } });

test("F51b: an inc/cwd register pair and form=cwd constants follow the RTL stack pushes", () => {
  const call = f51PairCall("pair", 0x200, "near-caller");
  const src = `uint16_t f(int16_t c, uint16_t p) {
    /* @casm loc=ax */ int16_t v = c;
    int32_t w = (int32_t)(/* @casm form=inc */ (v + 1));
    return /* @casm order=rtl */ pair((uint16_t)w, (uint16_t)(w >> 16), 14, p);
  }`;
  const f = compileV2(src, { defaultRegDir: "r", externs: [call] });
  assert.match(f.asm, /push word \[bp\+6\]\s+push byte 14\s+mov ax, \[bp\+4\]\s+inc ax\s+cwd\s+call 0x200/, f.asm);
  const legacy = compileV2(src, { defaultRegDir: "r", externs: [call], preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /push byte 14\s+mov ax, \[bp\+4\]/, legacy.asm);
  for (const c of [f, legacy]) for (const x of [0, 5, 0x7fff, 0xfffe, 0xffff, 0x8000]) {
    const wide = ((x + 1) << 16) >> 16; // 16-bit int addition wraps before widening
    runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [x, 0x1234], externs: [f51PairStub(0x200, "near-caller", e => {
      assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0), e.readStack16(2)],
        [wide & 0xffff, wide < 0 ? 0xffff : 0, 14, 0x1234], c.asm);
    })] });
  }
  for (const [lo, hi] of [[20, 0], [-3, 0xffff], [0x7fff, 0]]) {
    const k = compileV2(`uint16_t f(uint16_t a, uint16_t b) {
      return /* @casm order=rtl form=cwd */ pair(${lo}, ${hi}, a, b);
    }`, { defaultRegDir: "r", externs: [call] });
    assert.match(k.asm, new RegExp(`push word \\[bp\\+6\\]\\s+push word \\[bp\\+4\\]\\s+mov ax, ${lo}\\s+cwd\\s+call 0x200`), k.asm);
    runX86_16({ bytes: k.bytes, convention: "near-caller", stackArgs: [3, 4], externs: [f51PairStub(0x200, "near-caller", e => {
      assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0), e.readStack16(2)], [lo & 0xffff, hi, 3, 4]);
    })] });
  }
  // The high word must be the sign of the low word.
  assert.throws(() => compileV2(`uint16_t f(uint16_t a, uint16_t b) {
    return /* @casm order=rtl form=cwd */ pair(-3, 0, a, b);
  }`, { defaultRegDir: "r", externs: [call] }), /SELECT_ILLEGAL_FORM/);
});

test("F51b: a global and global-minus-K register pair loads once after saved-register and LEA pushes", () => {
  const globals = [{ name: "g", address: 0x400, type: UINT16_TYPE }];
  for (const convention of ["near-caller", "near-callee"] as const) {
    const call = f51PairCall("pair", 0x200, convention);
    const f = compileV2(`uint16_t f(uint16_t a) {
      /* @casm loc=si */ uint16_t s = a;
      /* @casm loc=di */ uint16_t d = a + 2;
      return /* @casm order=rtl */ pair(g, g - 5, d, s);
    }`, { defaultRegDir: "r", externs: [call], globals });
    assert.match(f.asm, /push si\s+push di\s+mov ax, \[1024\]\s+mov(?:\.r)? dx, ax\s+sub dx, 5\s+call 0x200/, f.asm);
    assert.equal((f.asm.match(/\[1024\]/g) ?? []).length, 1, f.asm);
    for (const [a, g] of [[0, 0], [7, 3], [0xffff, 0x1234]]) runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a],
      dsWords: new Map([[0x400, g]]), externs: [f51PairStub(0x200, convention, e => {
        assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0), e.readStack16(2)], [g, (g - 5) & 0xffff, (a + 2) & 0xffff, a]);
      })] });
    const lea = compileV2(`uint16_t f(void) {
      uint8_t buf[8];
      buf[0] = 1;
      return /* @casm order=rtl */ pair(g, g - 5, 10, buf);
    }`, { defaultRegDir: "r", externs: [f51PairCall("pair", 0x200, convention, makePtrType(UINT8_TYPE))], globals });
    assert.match(lea.asm, /lea (\w+), \[bp-8\]\s+push \1\s+push byte 10\s+mov ax, \[1024\]\s+mov(?:\.r)? dx, ax\s+sub dx, 5\s+call 0x200/, lea.asm);
    runX86_16({ bytes: lea.bytes, convention: "near-caller", dsWords: new Map([[0x400, 9]]), externs: [f51PairStub(0x200, convention, e => {
      assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0)], [9, 4, 10]);
      assert.equal(e.readStack16(2), e.regs.bp - 8);
    })] });
  }
});

test("F51b: pure register arguments are evaluated after a nested RTL stack-argument call", () => {
  const src = `uint16_t f(uint16_t x, uint16_t p) {
    return /* @casm order=rtl */ pair(x + 3, x - 5, inner(x), p);
  }`;
  const externs = [f51PairCall("pair", 0x200, "near-caller"), f46Extern("inner", 0x100, 1)];
  const f = compileV2(src, { defaultRegDir: "r", externs });
  assert.match(f.asm, /push word \[bp\+6\]\s+push word \[bp\+4\]\s+call 0x100\s+add sp, 2\s+push ax\s+mov \w+, \[bp\+4\][\s\S]*call 0x200/, f.asm);
  assert.doesNotMatch(f.asm, /push si|push di/, f.asm);
  const legacy = compileV2(src, { defaultRegDir: "r", externs, preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /push ax\s+mov \w+, \[bp\+4\]/, legacy.asm);
  for (const c of [f, legacy]) for (const x of [0, 6, 0xffff]) runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [x, 0x55], externs: [
    { address: 0x100, convention: "near-caller", stackBytes: 2, fn: e => e.readStack16(0) * 2 },
    f51PairStub(0x200, "near-caller", e => {
      assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0), e.readStack16(2)], [(x + 3) & 0xffff, (x - 5) & 0xffff, (x * 2) & 0xffff, 0x55]);
    }),
  ] });
  // A global read stays ahead of the nested call (it may write the global).
  const barrier = compileV2(`uint16_t f(uint16_t x, uint16_t p) {
    return /* @casm order=rtl */ pair(g, g - 5, inner(x), p);
  }`, { defaultRegDir: "r", externs, globals: [{ name: "g", address: 0x400, type: UINT16_TYPE }] });
  assert.match(barrier.asm, /\[1024\][\s\S]*call 0x100/, barrier.asm);
});

// F51c: widening imul word [bx/si+disp] folds inside an RTL argument slice.
test("F51c: a long-divide numerator in an RTL slice folds the indexed load into imul word [bx/si+disp]", () => {
  for (const [loc, convention] of [["bx", "near-callee"], ["si", "near-caller"]] as const) {
    const ldiv = { name: "ldiv", asmTarget: "0x100", convention,
      params: [{ name: "a", type: INT32_TYPE }, { name: "b", type: INT32_TYPE }], returnType: INT32_TYPE };
    const src = `int32_t f(int16_t *p, int16_t k) {
      /* @casm loc=${loc} */ int16_t *q = p;
      return /* @casm order=rtl */ ldiv((int32_t)k * q[3], 100L);
    }`;
    const f = compileV2(src, { defaultRegDir: "r", externs: [ldiv] });
    assert.match(f.asm, new RegExp(`push byte 0\\s+push byte 100\\s+mov ${loc}, \\[bp\\+4\\]\\s+mov ax, \\[bp\\+6\\]\\s+imul word \\[${loc}\\+6\\]\\s+push dx\\s+push ax\\s+call 0x100`), f.asm);
    assert.doesNotMatch(f.asm, /imul bx/, f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", externs: [ldiv], preserveLegacyBodyEncoding: true });
    assert.doesNotMatch(legacy.asm, /imul word \[/, legacy.asm);
    for (const c of [f, legacy]) for (const k of [0, 1, -1, 300, 32767, -32768]) for (const x of [0, -7, 1234, -32768]) {
      const product = Math.imul(k, x);
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [0x400, k & 0xffff],
        dsWords: new Map([[0x406, x & 0xffff]]), externs: [{ address: 0x100, convention, stackBytes: 8, fn: e => {
          const a = (e.readStack16(2) << 16 | e.readStack16(0)) | 0;
          assert.deepEqual([a, e.readStack16(4), e.readStack16(6)], [product, 100, 0], c.asm);
          return Math.trunc(a / 100) & 0xffff;
        } }] });
      assert.equal(r.ax, Math.trunc(product / 100) & 0xffff, c.asm); // the stub returns only AX
    }
  }
});

// F51d: diamond-hoisted RTL pushes precede the ternary condition computation.
test("F51d: hoisted global and frame pushes are emitted before the ternary condition load/compute", () => {
  const globals = [{ name: "g", address: 0x18a, type: UINT16_TYPE }, { name: "h", address: 0x200, type: INT16_TYPE }];
  const two = compileV2(`uint16_t f(int16_t a) {
    return /* @casm order=rtl */ sink((a - h > 3) ? 1 : 2, g);
  }`, { defaultRegDir: "r", externs: [f46Extern("sink", 0x100, 2)], globals });
  assert.match(two.asm, /\.entry:\s+push bp\s+mov(?:\.r)? bp, sp\s+push word \[394\]\s+mov ax, \[bp\+4\]\s+sub ax, \[512\]\s+cmp ax, 3\s+jle/, two.asm);
  for (const [a, h] of [[10, 2], [5, 2], [-40, -50], [0, 0]]) {
    const r = runX86_16({ bytes: two.bytes, convention: "near-caller", stackArgs: [a & 0xffff],
      dsWords: new Map([[0x18a, 0x4321], [0x200, h & 0xffff]]), externs: [
        { address: 0x100, convention: "near-caller", stackBytes: 4, fn: e => {
          assert.deepEqual([e.readStack16(0), e.readStack16(2)], [a - h > 3 ? 1 : 2, 0x4321]);
          return 9;
        } },
      ] });
    assert.equal(r.ax, 9);
  }
  const mixedSrc = `uint16_t f(uint16_t a, uint16_t b, uint16_t c) {
    return /* @casm order=rtl */ sink(c, (a - h > 0) ? 1 : 2, b);
  }`;
  const mixed = compileV2(mixedSrc, { defaultRegDir: "r", externs: [f46Extern("sink", 0x100, 3, ["ax"])], globals });
  assert.match(mixed.asm, /push word \[bp\+6\]\s+mov ax, \[bp\+4\]\s+sub ax, \[512\]\s+je [\s\S]*ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+8\]\s+call 0x100/, mixed.asm);
  const legacy = compileV2(mixedSrc, { defaultRegDir: "r", externs: [f46Extern("sink", 0x100, 3, ["ax"])], globals, preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /push word \[bp\+6\]\s+mov ax, \[bp\+4\]/, legacy.asm);
  for (const c of [mixed, legacy]) for (const [a, h] of [[7, 7], [7, 3]]) runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [a, 20, 300],
    dsWords: new Map([[0x200, h]]), externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 4, fn: e => {
        assert.deepEqual([e.regs.ax, e.readStack16(0), e.readStack16(2)], [300, a !== h ? 1 : 2, 20], c.asm);
      } },
    ] });
});

// F51e: share-tail anchor=first and pad=nop in a narrow byte ternary.
test("F51e: share-tail anchor=first prefers an earlier fallthrough anchor over a later one", () => {
  const globals = [{ name: "g_flags", address: 0x5383, type: UINT8_TYPE }];
  const src = (hint: string) => `int16_t f(int16_t mode) {
    if (mode == 2) goto later;
    if (mode != 0) goto other;
    if ((g_flags & 0x40) != 0) goto hit;
  miss:
    return 0;
  hit:
    return 1;
  other:
    ${hint} if ((g_flags & 0x80) != 0) goto hit;
    goto miss;
  later:
    if ((g_flags & 0x20) != 0) goto hit;
    goto miss;
  }`;
  const first = compileV2(src("/* @casm form=share-tail anchor=first */"), { defaultRegDir: "r", globals });
  assert.match(first.asm, /test byte \[21379\], 64\n\.shared_branch_\d+:\n  jne \.label_hit_\d+\n\.label_miss/, first.asm);
  assert.match(first.asm, /test byte \[21379\], 32\n  jne \.label_hit/, first.asm);
  const later = compileV2(src("/* @casm form=share-tail */"), { defaultRegDir: "r", globals });
  assert.match(later.asm, /test byte \[21379\], 32\n\.shared_branch_\d+:\n  jne \.label_hit/, later.asm);
  assert.equal(first.bytes.length, later.bytes.length);
  for (const c of [first, later]) for (const mode of [0, 1, 2]) for (const flags of [0, 0x20, 0x40, 0x80, 0xe0]) {
    const want = mode === 2 ? Number((flags & 0x20) !== 0) : mode ? Number((flags & 0x80) !== 0) : Number((flags & 0x40) !== 0);
    assert.equal(runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [mode], dsInit: new Map([[0x5383, flags]]) }).ax, want, c.asm);
  }
  assert.throws(() => compileV2(src("/* @casm form=share-tail anchor=here */"), { defaultRegDir: "r", globals }), /anchor=first/);
  assert.throws(() => compileV2(src("/* @casm form=share-tail anchor=first */"), { defaultRegDir: "r", globals, preserveLegacyBodyEncoding: true }));
});

test("F51e: pad=nop inside a uint8_t ?: uint8_t ternary keeps the single post-merge sub ah, ah", () => {
  const globals = [{ name: "ga", address: 0x339, type: UINT8_TYPE }, { name: "gb", address: 0x337, type: UINT8_TYPE }];
  const src = `uint16_t f(uint16_t c) { return /* @casm order=rtl */ sink(/* @casm pad=nop */ (c ? (uint8_t)ga : (uint8_t)gb), 3, 68); }`;
  const externs = [f46Extern("sink", 0x100, 3)];
  const f = compileV2(src, { defaultRegDir: "r", globals, externs });
  assert.match(f.asm, /mov al, \[825\]\n  jmp short (\.ternary_merge_\d+)\n\.jump_pad_\d+:\n  nop\n\.ternary_else_\d+:\n  mov al, \[823\]\n\1:\n  sub(?:\.r)? ah, ah\n  push ax/, f.asm);
  assert.equal((f.asm.match(/sub(?:\.r)? ah, ah/g) ?? []).length, 1, f.asm);
  assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0xeb, 0x04, 0x90, 0xa0, 0x37, 0x03, 0x2a, 0xe4])), f.asm);
  const legacy = compileV2(src, { defaultRegDir: "r", globals, externs, preserveLegacyBodyEncoding: true });
  assert.equal((legacy.asm.match(/sub(?:\.r)? ah, ah/g) ?? []).length, 2, legacy.asm);
  for (const c of [f, legacy]) for (const cond of [0, 1]) runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [cond],
    dsInit: new Map([[0x339, 0xfe], [0x337, 0x81]]), externs: [{ address: 0x100, convention: "near-caller", stackBytes: 6, fn: e => {
      assert.deepEqual([e.readStack16(0), e.readStack16(2), e.readStack16(4)], [cond ? 0xfe : 0x81, 3, 68], c.asm);
    } }] });
});

// F51f: signed byte shift narrowing and a shared RTL scaled index copied into SI.
test("F51f: int8_t x >>= imm on a byte-register local is sar r8, imm with no dead cbw", () => {
  for (const n of [1, 2, 7]) {
    const src = `int16_t f(int8_t *p) {
      /* @casm loc=al */ int8_t pop = p[0];
      pop >>= ${n};
      p[1] = pop;
      return 0;
    }`;
    const f = compileV2(src, { defaultRegDir: "r" });
    assert.match(f.asm, new RegExp(`mov al, \\[bx\\]\\s+sar al, ${n}\\s+mov bx, \\[bp\\+4\\]\\s+mov \\[bx\\+1\\], al`), f.asm);
    assert.doesNotMatch(f.asm, /cbw/, f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", preserveLegacyBodyEncoding: true });
    assert.match(legacy.asm, /cbw/, legacy.asm);
    for (const c of [f, legacy]) for (const x of [0, 1, 0x7f, 0x80, 0xff, 0xc3]) {
      const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [0x400], dsInit: new Map([[0x400, x]]) });
      assert.equal(r.ds[0x401], ((x << 24 >> 24) >> n) & 0xff, c.asm);
    }
  }
  // The returned value is still sign-extended exactly once.
  const ret = compileV2(`int16_t f(int8_t *p) { /* @casm loc=al */ int8_t v = p[0]; v >>= 2; return v; }`, { defaultRegDir: "r" });
  assert.equal((ret.asm.match(/cbw/g) ?? []).length, 1, ret.asm);
  for (const x of [0x80, 0x7f, 0xfd])
    assert.equal(runX86_16({ bytes: ret.bytes, convention: "near-caller", stackArgs: [0x400], dsInit: new Map([[0x400, x]]) }).ax,
      ((x << 24 >> 24) >> 2) & 0xffff);
});

test("F51f: an RTL cache-index imul bx stays in its slices and is copied to SI after the last push", () => {
  const structs = [{ name: "Col", size: 52, fields: [{ name: "x", offset: 0, type: UINT8_TYPE }, { name: "y", offset: 1, type: UINT8_TYPE }, { name: "pop", offset: 2, type: UINT8_TYPE }] },
    { name: "Tribe", size: 6, fields: [{ name: "x", offset: 0, type: UINT8_TYPE }, { name: "y", offset: 1, type: UINT8_TYPE }] }];
  const arrays = [{ name: "cols", address: 0x2000, elemType: makeStructType("Col"), elemStride: 52 }];
  const externs = [f46Extern("calc4", 0x100, 4)];
  const src = (between: string) => `uint16_t f(uint16_t i, struct Tribe *t) {
    (/* @casm order=rtl stage=after-push */ calc4(cols[i].x, (/* @casm form=cache-index */ cols[i]).y, t->x, t->y));
    ${between}
    return (/* @casm loc=si */ cols[i]).pop;
  }`;
  const f = compileV2(src(""), { defaultRegDir: "r", structs, arrays, externs });
  assert.match(f.asm, /push ax\s+imul bx, \[bp\+4\], 52\s+mov al, \[bx\+8193\]\s+push ax\s+mov al, \[bx\+8192\]\s+push ax\s+mov(?:\.r)? si, bx\s+call 0x100\s+add sp, 8\s+mov al, \[si\+8194\]/, f.asm);
  assert.equal((f.asm.match(/imul/g) ?? []).length, 1, f.asm);
  const legacy = compileV2(src(""), { defaultRegDir: "r", structs, arrays, externs, preserveLegacyBodyEncoding: true });
  assert.doesNotMatch(legacy.asm, /mov(?:\.r)? si, bx\s+call/, legacy.asm);
  // Changing the index after the call forces the rescale.
  const changed = compileV2(src("i++;"), { defaultRegDir: "r", structs, arrays, externs });
  assert.equal((changed.asm.match(/imul/g) ?? []).length, 2, changed.asm);
  for (const [c, step] of [[f, 0], [legacy, 0], [changed, 1]] as const) for (const i of [0, 3]) {
    const ds = new Map<number, number>([[0x400, 11], [0x401, 12]]);
    for (const j of [i, i + step]) { ds.set(0x2000 + j * 52, 21 + j); ds.set(0x2001 + j * 52, 31 + j); ds.set(0x2002 + j * 52, 41 + j); }
    const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [i, 0x400], dsInit: ds, externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 8, fn: e => {
        assert.deepEqual([0, 2, 4, 6].map(o => e.readStack16(o)), [21 + i, 31 + i, 11, 12], c.asm);
        e.regs.bx = 0xdead;
      } },
    ] });
    assert.equal(r.ax, 41 + i + step, c.asm);
  }
});

// F51g: 8086-legal near 32-bit compares, LES SI base, byte shift-add and byte loc=bx loads.
test("F51g: a 32-bit compare with branch=near uses inverted short Jcc + JMP NEAR for every distant conditional", () => {
  const globals = [{ name: "g", address: 0x400, type: UINT16_TYPE }];
  const body = Array.from({ length: 50 }, (_, i) => `g = g + ${i + 300};`).join("\n");
  for (const [type, op, k, pred] of [
    ["int32_t", "<=", "100000L", (a: number) => a <= 100000],
    ["int32_t", ">", "-5L", (a: number) => a > -5],
    ["uint32_t", "<", "70000UL", (a: number) => (a >>> 0) < 70000],
  ] as const) {
    const src = `uint16_t f(${type} a) {
      /* @casm branch=near */ if (a ${op} ${k}) goto far_away;
      ${body}
      return 1;
    far_away:
      return 2;
    }`;
    const f = compileV2(src, { defaultRegDir: "r", globals });
    const hex = Buffer.from(f.bytes).toString("hex");
    assert.ok(![...hex.matchAll(/0f8[0-9a-f]/g)].some(m => m.index! % 2 === 0), f.asm);
    assert.equal((f.asm.match(/jmp near \.label_far_away/g) ?? []).length, 2, f.asm);
    assert.doesNotMatch(f.asm.replace(/jmp near/g, ""), /j\w+ near/, f.asm);
    for (const a of [0, 1, -1, -5, -6, 69999, 70000, 100000, 100001, 0x7fffffff, -0x80000000]) {
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a & 0xffff, (a >>> 16) & 0xffff] });
      assert.equal(r.ax, pred(a) ? 2 : 1, `${type} ${op} ${k} a=${a}\n` + f.asm);
    }
  }
});

test("F51g: a loc=si far load uses LES SI instead of borrowing a live BX", () => {
  const structs = [{ name: "G", size: 0x40, fields: [{ name: "w", offset: 0xa, type: UINT16_TYPE }, { name: "style", offset: 0x20, type: UINT16_TYPE }] }];
  const src = `uint16_t f(struct G far *a, struct G far *b) {
    /* @casm loc=bx */ uint16_t hl = a->w;
    /* @casm loc=si */ uint16_t v = b->style;
    return hl + v;
  }`;
  const f = compileV2(src, { defaultRegDir: "r", structs });
  assert.match(f.asm, /les bx, \[bp\+4\]\s+mov bx, \[es:bx\+10\]\s+les si, \[bp\+8\]\s+mov si, \[es:si\+32\]/, f.asm);
  assert.doesNotMatch(f.asm, /push bx|pop bx/, f.asm);
  const legacy = compileV2(src, { defaultRegDir: "r", structs, preserveLegacyBodyEncoding: true });
  assert.match(legacy.asm, /push bx[\s\S]*pop bx/, legacy.asm);
  for (const c of [f, legacy]) {
    const r = runX86_16({ bytes: c.bytes, convention: "near-caller", stackArgs: [0x100, 0x5000, 0x200, 0x6000], farSegs: new Map([
      [0x5000, new Map([[0x10a, 0x34], [0x10b, 0x12]])], [0x6000, new Map([[0x220, 0x01], [0x221, 0x01]])]]) });
    assert.equal(r.ax, 0x1335, c.asm);
  }
});

test("F51g: byte form=shift-add multiplies in AL with a word CX copy; a byte global loads directly into loc=bx", () => {
  for (const [k, re] of [[3, /mov(?:\.r)? cx, ax\s+shl al, 1\s+add(?:\.r)? al, cl/], [5, /mov(?:\.r)? cx, ax\s+shl al, 2\s+add(?:\.r)? al, cl/],
      [6, /mov(?:\.r)? cx, ax\s+shl al, 1\s+add(?:\.r)? al, cl\s+shl al, 1/]] as const) {
    const src = `uint16_t f(uint8_t x) {
      /* @casm loc=al */ uint8_t v = x;
      /* @casm form=shift-add */ v = v * ${k};
      return v;
    }`;
    const f = compileV2(src, { defaultRegDir: "r" });
    assert.match(f.asm, re, f.asm);
    assert.doesNotMatch(f.asm, /imul|mov(?:\.r)? cl, al/, f.asm);
    if (k === 3) assert.ok(Buffer.from(f.bytes).includes(Buffer.from([0x8b, 0xc8, 0xd0, 0xe0, 0x02, 0xc1])), f.asm);
    assert.throws(() => compileV2(src, { defaultRegDir: "r", preserveLegacyBodyEncoding: true }), /SELECT_ILLEGAL_FORM/);
    for (const x of [0, 1, 7, 85, 86, 200, 255])
      assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x | 0xab00] }).ax, (x * k) & 0xff, f.asm);
  }
  const globals = [{ name: "gb", address: 0x53a6, type: UINT8_TYPE }];
  const arrays = [{ name: "tab", address: 0x2000, elemType: UINT16_TYPE, elemStride: 2 }];
  const g = compileV2(`uint16_t f(uint16_t a) {
    /* @casm loc=ax */ uint16_t keep = a;
    /* @casm loc=bx form=sub-zero */ uint16_t w = gb;
    return tab[w] + keep;
  }`, { defaultRegDir: "r", globals, arrays });
  assert.match(g.asm, /mov bl, \[21414\]\s+sub(?:\.r)? bh, bh/, g.asm);
  assert.doesNotMatch(g.asm, /mov al, \[21414\]|mov(?:\.r)? bl, al/, g.asm);
  for (const b of [0, 3, 255]) assert.equal(runX86_16({ bytes: g.bytes, convention: "near-caller", stackArgs: [10],
    dsInit: new Map([[0x53a6, b]]), dsWords: new Map([[0x2000 + b * 2, 1000 + b]]) }).ax, 1010 + b, g.asm);
});

// F52a: nested register setup and saved copies belong to the inner RTL slice.
test("F52a: outer pushes precede saved-register copy and nested register calls", () => {
  const inner = { ...f46Extern("inner", 0x100, 2, ["ax", "dx"]), convention: "near-callee" as const };
  const outer = { ...f46Extern("outer", 0x200, 2), convention: "near-callee" as const };
  for (const loc of ["ax", "bx"]) {
    const src = `uint16_t f(uint16_t x, uint16_t c) {
      /* @casm loc=${loc} */ uint16_t v=x;
      /* @casm loc=si */ uint16_t save=v;
      return (/* @casm order=rtl */ outer(inner(v,1),c))+save;
    }`;
    const f = compileV2(src, { defaultRegDir: "r", externs: [inner, outer] });
    assert.match(f.asm, new RegExp(`push word \\[bp\\+6\\][\\s\\S]*mov(?:\\.r)? si, ${loc}\\s+call 0x100\\s+push ax\\s+call 0x200`), f.asm);
    const legacy = compileV2(src, { defaultRegDir: "r", externs: [inner, outer], preserveLegacyBodyEncoding: true });
    assert.match(legacy.asm, /call 0x100\s+push word \[bp\+6\]/, legacy.asm);
    for (const compiled of [f, legacy]) for (const x of [0, 123, 0xffff]) {
      const r = runX86_16({ bytes: compiled.bytes, convention: "near-caller", stackArgs: [x, 41], externs: [
        { address: 0x100, convention: "near-callee", stackBytes: 0, fn: e => {
          assert.deepEqual([e.regs.ax, e.regs.dx, e.regs.si], [x, 1, x]); return x + 1;
        } },
        { address: 0x200, convention: "near-callee", stackBytes: 4, fn: e => {
          assert.deepEqual([e.readStack16(0), e.readStack16(2)], [(x + 1) & 65535, 41]); return e.readStack16(0) + 41;
        } },
      ] });
      assert.equal(r.ax, (2*x + 42) & 65535);
    }
  }
  const src = `uint16_t f(uint16_t a,uint16_t b,uint16_t c) {
    /* @casm loc=si */ uint16_t v;
    return (/* @casm order=rtl */ outer(inner(v=inner(a,b),b),c))+v;
  }`;
  const f = compileV2(src, { defaultRegDir: "r", externs: [inner, outer] });
  assert.match(f.asm, /push word \[bp\+8\][\s\S]*call 0x100[\s\S]*mov(?:\.r)? si, ax\s+call 0x100\s+push ax\s+call 0x200/, f.asm);
  for (const a of [0, 7, 65535]) {
    const b = 9, c = 53, v = (a+b)&65535;
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [a,b,c], externs: [
      { address: 0x100, convention: "near-callee", stackBytes: 0, fn: e => (e.regs.ax + e.regs.dx) & 65535 },
      { address: 0x200, convention: "near-callee", stackBytes: 4, fn: e => {
        assert.deepEqual([e.readStack16(0), e.readStack16(2)], [(v+b)&65535,c]); return e.readStack16(0)+c;
      } },
    ] });
    assert.equal(r.ax, (2*v+b+c)&65535, f.asm);
  }
});

test("F52a: register arguments reuse a value already in AX", () => {
  const extern = { ...f46Extern("sink", 0x100, 3, ["ax", "dx"]), convention: "near-callee" as const };
  const f = compileV2(`uint16_t f(uint16_t x) {
    /* @casm loc=si */ uint16_t s=x;
    return /* @casm order=rtl */ sink(s,s,2);
  }`, { defaultRegDir: "r", externs: [extern] });
  assert.match(f.asm, /mov(?:\.r)? ax, si\s+mov(?:\.r)? dx, ax\s+call 0x100/, f.asm);
  for (const x of [0, 0xffff, 301]) assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x], externs: [
    { address: 0x100, convention: "near-callee", stackBytes: 2, fn: e => {
      assert.deepEqual([e.regs.ax,e.regs.dx,e.readStack16(0)], [x,x,2]); return e.regs.ax;
    } },
  ] }).ax, x);
});

// F52b: independent outer and inner pushes stay ahead of the clamp.
test("F52b: nested callee-cleaned clamp hoists both independent pushes and stages the wide writeback", () => {
  const inner = { ...f46Extern("inner", 0x100, 2), convention: "near-callee" as const, returnType: UINT32_TYPE };
  const outer = { ...f46Extern("outer", 0x200, 2), convention: "near-callee" as const,
    params: [{ name:"w", type:UINT32_TYPE }, { name:"c", type:UINT16_TYPE }] };
  const src = `uint32_t f(uint8_t *arr,uint16_t i,uint16_t b,uint16_t c) {
    /* @casm wide=stack */ uint32_t w;
    /* @casm loc=al */ uint8_t rate=arr[i];
    if(rate>10) rate=10;
    (/* @casm order=rtl stage=after-push */ outer(w=(/* @casm order=rtl */ inner(rate,b)),c));
    return w;
  }`;
  const f = compileV2(src, { defaultRegDir:"r", externs:[inner,outer] });
  assert.match(f.asm, /push word \[bp\+10\]\s+push word \[bp\+8\][\s\S]*mov al, \[bx\]\s+cmp al, 10/, f.asm);
  assert.match(f.asm, /call 0x100\s+push dx\s+push ax\s+mov \[bp-4\], ax\s+mov \[bp-2\], dx\s+call 0x200/, f.asm);
  for (const x of [0, 10, 11, 255]) {
    const rate = Math.min(x,10);
    const r = runX86_16({ bytes:f.bytes, convention:"near-caller", stackArgs:[0x400,3,18,92],
      dsInit:new Map([[0x403,x]]), externs:[
        { address:0x100, convention:"near-callee", stackBytes:4, fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[rate,18]); return rate+18;
        } },
        { address:0x200, convention:"near-callee", stackBytes:6, fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2),e.readStack16(4)],[rate+18,0x5d5d,92]);
        } },
      ] });
    assert.deepEqual([r.ax,r.dx],[rate+18,0x5d5d],f.asm);
  }
});

test("F52b: a private AX subtract-and-clamp setup follows the independent push", () => {
  const sink = { ...f46Extern("sink",0x100,2), convention:"near-callee" as const };
  const f = compileV2(`uint16_t f(uint16_t a,uint16_t b) {
    /* @casm loc=ax */ uint16_t v=a;
    v-=g;
    if(v>10) v=10;
    return /* @casm order=rtl */ sink(v,b);
  }`, {defaultRegDir:"r", externs:[sink], globals:[{name:"g",address:0x400,type:UINT16_TYPE}]});
  assert.match(f.asm,/push word \[bp\+6\][\s\S]*sub ax, \[1024\]\s+cmp ax, 10/,f.asm);
  for (const a of [0,3,13,14,65535]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,23],
    dsWords:new Map([[0x400,3]]),externs:[{address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
      assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min((a-3)&65535,10),23]);
    }}]});
});

test("F52b: a clamp's nested inner call need not carry a redundant RTL hint", () => {
  const externs = [f46Extern("inner",0x100,2),f46Extern("outer",0x200,2)]
    .map(e=>({...e,convention:"near-callee" as const}));
  const src = `uint16_t f(uint8_t *arr,uint16_t i,uint16_t b,uint16_t c) {
    /* @casm loc=al */ uint8_t rate=arr[i];
    if(rate>10)rate=10;
    return /* @casm order=rtl */ outer(inner(rate,b),c);
  }`;
  const f=compileV2(src,{defaultRegDir:"r",externs});
  assert.match(f.asm,/push word \[bp\+10\]\s+push word \[bp\+8\][\s\S]*cmp al, 10/,f.asm);
  for(const rate of [0,9,10,11,255]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,3,17,71],
      dsInit:new Map([[0x403,rate]]),externs:[
        {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(10,rate),17]);return e.readStack16(0)+17;
        }},
        {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(10,rate)+17,71]);return e.readStack16(0)+71;
        }},
      ]});
    assert.equal(r.ax,Math.min(10,rate)+88);
  }
});

test("F52b: independent globals in both nested calls push before the clamp", () => {
  const externs=[f46Extern("inner",0x100,2),f46Extern("outer",0x200,2)]
    .map(e=>({...e,convention:"near-callee" as const}));
  const f=compileV2(`uint16_t f(uint8_t *arr,uint16_t i) {
    /* @casm loc=al */ uint8_t rate=arr[i];
    if(rate>10)rate=10;
    return /* @casm order=rtl */ outer(/* @casm order=rtl */ inner(rate,b),c);
  }`,{defaultRegDir:"r",externs,globals:[
    {name:"b",address:0x400,type:UINT16_TYPE},{name:"c",address:0x402,type:UINT16_TYPE}]});
  assert.match(f.asm,/push word \[1026\]\s+push word \[1024\][\s\S]*cmp al, 10/,f.asm);
  for(const rate of [0,11,255]){
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x500,3],
      dsInit:new Map([[0x503,rate]]),dsWords:new Map([[0x400,7],[0x402,81]]),externs:[
        {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(rate,10),7]);
          e.writeDs16(0x402,999); return Math.min(rate,10)+7;
        }},
        {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(rate,10)+7,81]);return e.readStack16(0)+81;
        }},
      ]});
    assert.equal(r.ax,Math.min(rate,10)+88);
  }
});

test("F52b: an after-push wide frame save retains DI's staged copy across the extra push", () => {
  const externs = [{...f46Extern("inner",0x100,2),convention:"near-callee" as const},
    {...f46Extern("outer",0x200,2),convention:"near-callee" as const,
      params:[{name:"w",type:UINT32_TYPE},{name:"c",type:UINT16_TYPE}]}];
  const f=compileV2(`uint32_t f(uint8_t *arr,uint16_t i,uint16_t b,uint16_t c) {
    /* @casm wide=stack */ uint32_t w;
    /* @casm loc=al */ uint8_t rate=arr[i];
    if(rate>10)rate=10;
    /* @casm loc=ax */ uint16_t v=(/* @casm order=rtl */ inner(rate,b));
    /* @casm loc=dx */ uint16_t hi=0;
    /* @casm loc=di */ uint16_t lo=v;
    w=casm_make32(hi,lo);
    (/* @casm order=rtl stage=after-push */ outer(casm_make32(hi,v),c));
    return w;
  }`,{defaultRegDir:"r",externs});
  assert.match(f.asm,/push word \[bp\+10\]\s+push dx\s+push ax\s+mov(?:\.r)? di, ax\s+mov \[bp-4\], di\s+mov \[bp-2\], dx\s+call 0x200/,f.asm);
  for(const rate of [0,10,255]){
    const v=Math.min(rate,10)+7;
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,3,7,83],
      dsInit:new Map([[0x403,rate]]),externs:[
        {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(rate,10),7]);return v;
        }},
        {address:0x200,convention:"near-callee",stackBytes:6,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2),e.readStack16(4),e.regs.di],[v,0,83,v]);
        }},
      ]});
    assert.deepEqual([r.ax,r.dx],[v,0]);
  }
});

// F52c: defer simple reads on the left of a ternary until the merge.
test("F52c: frame and global arguments push directly from memory after the ternary", () => {
  const src = `uint16_t f(uint16_t a,uint16_t b,uint16_t c) {
    return /* @casm order=rtl */ sink(a,g,b?3:4,c);
  }`;
  const opts = {defaultRegDir:"r" as const,externs:[f46Extern("sink",0x100,4)],globals:[{name:"g",address:0x400,type:UINT16_TYPE}]};
  const f = compileV2(src,opts);
  assert.match(f.asm,/push word \[bp\+8\]\s+cmp word \[bp\+6\], 0[\s\S]*ternary_merge_\d+:\s+push ax\s+push word \[1024\]\s+push word \[bp\+4\]\s+call 0x100/,f.asm);
  const legacy = compileV2(src,{...opts,preserveLegacyBodyEncoding:true});
  assert.doesNotMatch(legacy.asm,/ternary_merge_\d+:\s+push ax\s+push word \[1024\]/,legacy.asm);
  for(const compiled of [f,legacy]) for(const b of [0,1,65535]) runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[123,b,456],
    dsWords:new Map([[0x400,789]]),externs:[{address:0x100,convention:"near-caller",stackBytes:8,fn:e=>{
      assert.deepEqual([0,2,4,6].map(i=>e.readStack16(i)),[123,789,b?3:4,456]);
    }}]});
  // Do not sink a captured global across a write inside the ternary.
  const hazard = compileV2(`uint16_t f(uint16_t b) {
    return /* @casm order=rtl */ sink(g,b?(g=9):4,2,3);
  }`,opts);
  for(const b of [0,1]) runX86_16({bytes:hazard.bytes,convention:"near-caller",stackArgs:[b],
    dsWords:new Map([[0x400,789]]),externs:[{address:0x100,convention:"near-caller",stackBytes:8,fn:e=>{
      assert.deepEqual([e.readStack16(0),e.readStack16(2)],[789,b?9:4]);
    }}]});
});

// F52d: CWD's AX:DX pair is compatible with a third register argument.
test("F52d: form=cwd sets AX:DX before BX and reuses AX for equal immediates", () => {
  const sink={...f46Extern("sink",0x100,4),regArgs:["ax","dx","bx"] as const,convention:"near-callee" as const};
  for (const [lo,hi,bx] of [[1,0,1],[-3,65535,7],[32767,0,32767]]) {
    const f=compileV2(`uint16_t f(uint16_t x) {return /* @casm order=rtl form=cwd */ sink(${lo},${hi},${bx},x);}`,
      {defaultRegDir:"r",externs:[sink]});
    assert.match(f.asm,/push word \[bp\+4\]\s+mov ax, [^\n]+\s+cwd\s+mov(?:\.r)? bx, [^\n]+\s+call 0x100/,f.asm);
    if(lo===bx) assert.match(f.asm,/cwd\s+mov(?:\.r)? bx, ax/,f.asm);
    runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[99],externs:[
      {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
        assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.bx,e.readStack16(0)],[lo&65535,hi,bx,99]);
      }},
    ]});
  }
});

test("F52d: folded far word ALU under six-register pressure needs no frame spill", () => {
  const f=compileV2(`uint16_t f(uint16_t far *p,uint16_t a,uint16_t b,uint16_t c,uint16_t d,uint16_t e,uint16_t z) {
    /* @casm loc=ax */ uint16_t acc=a;
    /* @casm loc=bx */ uint16_t vb=b;
    /* @casm loc=cx */ uint16_t vc=c;
    /* @casm loc=dx */ uint16_t vd=d;
    /* @casm loc=si */ uint16_t ve=e;
    /* @casm loc=di */ uint16_t vz=z;
    acc+=*p;
    return acc+vb+vc+vd+ve+vz;
  }`,{defaultRegDir:"r"});
  assert.equal(f.allocated.localStackBytes,0,f.asm);
  assert.match(f.asm,/add ax, \[es:(?:bx|si|di)\]/,f.asm);
  for(const x of [0,1,65535,0x1234]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x2345,65535,2,3,4,5,6],
      farSegs:new Map([[0x2345,new Map([[0x400,x&255],[0x401,x>>>8]])]])});
    assert.equal(r.ax,(65535+2+3+4+5+6+x)&65535,f.asm);
  }
});

test("F52d: a nonconstant signed word extends to AX:DX with a third BX argument", () => {
  const sink={...f46Extern("sink",0x100,4),regArgs:["ax","dx","bx"] as const,convention:"near-callee" as const};
  const f=compileV2(`uint16_t f(int16_t a,uint16_t b,uint16_t c) {
    int32_t v=(int32_t)a;
    return sink((uint16_t)v,(uint16_t)(v>>16),b,c);
  }`,{defaultRegDir:"r",externs:[sink]});
  assert.match(f.asm,/push word \[bp\+8\]\s+mov ax, \[bp\+4\]\s+cwd\s+mov bx, \[bp\+6\]\s+call 0x100/,f.asm);
  for(const a of [0,1,32767,32768,65535]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,51,97],externs:[
    {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
      assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.bx,e.readStack16(0)],[a,a>=32768?65535:0,51,97]);
    }},
  ]});
});

// F52e: explicit high zero and in-place zero-extended word addition.
test("F52e: zero-extended word shifted by eight honors sub-zero at the shift or cast", () => {
  for(const expr of ["(/* @casm form=sub-zero */ ((uint32_t)(uint16_t)x << 8))",
    "((/* @casm form=sub-zero */ (uint32_t)(uint16_t)x) << 8)"]) {
    const f=compileV2(`uint32_t f(uint16_t x){return ${expr};}`,{defaultRegDir:"r"});
    assert.match(f.asm,/sub(?:\.r)? dx, dx/,f.asm);
    assert.doesNotMatch(f.asm,/mov dx, 0/,f.asm);
    for(const x of [0,1,255,256,32768,65535]){
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x]});
      assert.equal(r.ax+r.dx*65536,x*256,f.asm);
    }
  }
});

test("F52e: pinned DX:AX accumulator adds a zero-extended word in place", () => {
  const f=compileV2(`uint32_t f(uint32_t x,uint16_t v) {
    /* @casm wide=dx:ax */ uint32_t acc=x;
    /* @casm loc=cx */ uint16_t val=v;
    acc+=(uint16_t)val; return acc;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/add(?:\.r)? ax, cx\s+adc dx, 0/,f.asm);
  assert.doesNotMatch(f.asm,/mov(?:\.r)? (?:bx|si), (?:ax|dx)|push si|push di/,f.asm);
  for(const x of [0,65535,0x1234ffff,0xffffffff]) for(const v of [0,1,65535]){
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16,v]});
    assert.equal((r.ax+r.dx*65536)>>>0,(x+v)>>>0,f.asm);
  }
});

test("F52e: a frame word can feed the pinned wide accumulator directly", () => {
  const f=compileV2(`uint32_t f(uint32_t x,uint16_t v) {
    /* @casm wide=dx:ax */ uint32_t acc=x;
    acc+=(uint16_t)v;
    return acc;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/add ax, \[bp\+8\]\s+adc dx, 0/,f.asm);
  assert.equal(f.allocated.localStackBytes,0,f.asm);
  for(const x of [0,65535,0x1234ffff,0xffffffff]) for(const v of [0,1,65535]){
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16,v]});
    assert.equal((r.ax+r.dx*65536)>>>0,(x+v)>>>0,f.asm);
  }
});

test("F52e: nested RTL index scaling is saved after the inner push and survives both calls", () => {
  const structs=[{name:"S",size:52,fields:[{name:"x",offset:0,type:UINT16_TYPE},{name:"y",offset:2,type:UINT16_TYPE}]}];
  const arrays=[{name:"arr",address:0x2000,elemType:makeStructType("S"),elemStride:52}];
  const externs=[{...f46Extern("inner",0x100,2),convention:"near-callee" as const},{...f46Extern("outer",0x200,2),convention:"near-callee" as const}];
  const src=`uint16_t f(uint16_t i,uint16_t b,uint16_t c) {
    (/* @casm order=rtl stage=after-push */ outer(/* @casm order=rtl */ inner((/* @casm form=cache-index */ arr[i]).x,b),c));
    return (/* @casm loc=si */ arr[i]).y;
  }`;
  const f=compileV2(src,{defaultRegDir:"r",structs,arrays,externs});
  assert.match(f.asm,/push word \[bx\+8192\]\s+mov(?:\.r)? si, bx\s+call 0x100\s+push ax\s+call 0x200\s+mov ax, \[si\+8194\]/,f.asm);
  assert.equal((f.asm.match(/imul/g)??[]).length,1,f.asm);
  const legacy=compileV2(src,{defaultRegDir:"r",structs,arrays,externs,preserveLegacyBodyEncoding:true});
  assert.equal((legacy.asm.match(/imul/g)??[]).length,2,legacy.asm);
  for(const compiled of [f,legacy]) for(const i of [0,3,17]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[i,14,93],
      dsWords:new Map([[0x2000+i*52,200+i],[0x2002+i*52,900+i]]),externs:[
        {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[200+i,14]);return 214+i;
        }},
        {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[214+i,93]);return 0;
        }},
      ]});
    assert.equal(r.ax,900+i,compiled.asm);
  }
});

// F53a: range-check the byte before widening the table index.
test("F53a: unsigned byte dense switch has one index extension and trailing NOP", () => {
  const src = `uint16_t f(uint8_t x) {
    /* @casm switch=dense pad=nop */ switch(x) {
      case 3: return 11; case 4: return 22; case 6: return 33; default: return 99;
    }
  }`;
  const f = compileV2(src, {defaultRegDir:"r"});
  assert.match(f.asm,/sub al, 3\s+cmp al, 3\s+ja /,f.asm);
  assert.match(f.asm,/mov(?:\.r)? bl, al\s+sub(?:\.r)? bh, bh\s+shl bx, 1\s+jmp word \[cs:bx[^\n]*\n\.switch_table_pad_\d+:\s+nop\s+\.sw_tbl_/,f.asm);
  assert.doesNotMatch(f.asm,/sub(?:\.r)? ah, ah/,f.asm);
  const legacy=compileV2(src,{defaultRegDir:"r",...{preserveLegacyBodyEncoding:true}});
  assert.doesNotMatch(legacy.asm,/sub al, 3/,legacy.asm);
  for(const compiled of [f,legacy]) for(let x=0;x<256;x++)
    assert.equal(runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x]}).ax,
      x===3?11:x===4?22:x===6?33:99,compiled.asm);
});

test("F53b: explicit ES setup folds pinned global and frame far pointer halves", () => {
  for(const loc of ["bx","si"]) for(const global of [false,true]) {
    const src=`uint16_t f(${global?"void":"uint16_t far *p"}) {
      /* @casm loc=${loc} */ uint16_t off=(uint16_t)(uint32_t)p;
      dos_set_es((uint16_t)((uint32_t)p>>16));
      return dos_es_load16(off);
    }`;
    const opts={defaultRegDir:"r" as const,globals:global?[{name:"p",address:0x400,type:makePtrType(UINT16_TYPE,false,"far")}]:[]};
    const f=compileV2(src,opts);
    assert.match(f.asm,new RegExp(`les ${loc}, \\[${global?"1024":"bp\\+4"}\\]\\s+mov ax, \\[es:${loc}\\]`),f.asm);
    assert.equal((f.asm.match(/les /g)??[]).length,1,f.asm);
    assert.doesNotMatch(f.asm,/mov es,|mov (?:ax|bx|si), \[(?:1024|1026)\]/,f.asm);
    for(const at of [0x200,0x500]) {
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:global?[]:[at,0x2345],
        dsWords:new Map([[0x400,at],[0x402,0x2345]]),
        farSegs:new Map([[0x2345,new Map([[at,0xef],[at+1,0xbe]])]])});
      assert.equal(r.ax,0xbeef,f.asm);
    }
  }
});

test("F53b: explicit ES setup reads a contiguous local far pointer with LES", () => {
  const f=compileV2(`uint16_t f(uint16_t far *p) {
    /* @casm wide=stack */ uint16_t far *q=p;
    /* @casm loc=si */ uint16_t off=(uint16_t)(uint32_t)q;
    dos_set_es((uint16_t)((uint32_t)q>>16));
    return dos_es_load16(off);
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/les si, \[bp-4\]\s+mov ax, \[es:si\]/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x500,0x2345],
    farSegs:new Map([[0x2345,new Map([[0x500,0x34],[0x501,0x12]])]])}).ax,0x1234);
});

test("F53c: independent constant stack pushes precede address/index setup", () => {
  const f=compileV2(`uint16_t f(uint16_t i) {
    /* @casm loc=di */ uint16_t n=i; n<<=2;
    /* @casm loc=bx */ uint16_t *p=(uint16_t*)g;
    return /* @casm order=rtl */ sink(p[n],14,1);
  }`,{defaultRegDir:"r",globals:[{name:"g",address:0x400,type:UINT16_TYPE}],
    externs:[{...f46Extern("sink",0x100,3),convention:"near-callee"}]});
  assert.match(f.asm,/push byte 1\s+push byte 14\s+mov di, \[bp\+4\]\s+shl di, 2\s+mov bx, \[1024\]/,f.asm);
  for(const i of [0,1,17]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[i],
    dsWords:new Map([[0x400,0x500],[0x500+i*8,123+i]]),externs:[
      {address:0x100,convention:"near-callee",stackBytes:6,fn:e=>{
        assert.deepEqual([0,2,4].map(n=>e.readStack16(n)),[123+i,14,1]);
      }}
    ]});
});

test("F53c: direct global stack words precede independent index and register arithmetic", () => {
  const globals=[{name:"g",address:0x400,type:UINT16_TYPE},{name:"h",address:0x402,type:UINT16_TYPE}];
  const indexed=compileV2(`uint16_t f(uint16_t i) {
    /* @casm loc=di */ uint16_t n=i; n<<=2;
    /* @casm loc=bx */ uint16_t *p=(uint16_t*)g;
    return /* @casm order=rtl */ sink(p[n],h);
  }`,{defaultRegDir:"r",globals,externs:[{...f46Extern("sink",0x100,2),convention:"near-callee"}]});
  assert.match(indexed.asm,/push word \[1026\]\s+mov di, \[bp\+4\]\s+shl di, 2/,indexed.asm);
  runX86_16({bytes:indexed.bytes,convention:"near-caller",stackArgs:[4],
    dsWords:new Map([[0x400,0x500],[0x402,93],[0x520,17]]),externs:[
      {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[17,93]);
      }}
    ]});
  const mixed=compileV2(`uint16_t f(void) {
    /* @casm loc=ax */ uint16_t x=g;
    /* @casm loc=dx */ uint16_t y=x; y-=12;
    return /* @casm order=rtl */ sink(x,y,h);
  }`,{defaultRegDir:"r",globals,externs:[{...f46Extern("sink",0x100,3,["ax","dx"]),convention:"near-callee"}]});
  assert.match(mixed.asm,/push word \[1026\]\s+mov ax, \[1024\]\s+mov(?:\.r)? dx, ax\s+sub dx, 12/,mixed.asm);
  for(const x of [0,12,65535]) runX86_16({bytes:mixed.bytes,convention:"near-caller",
    dsWords:new Map([[0x400,x],[0x402,93]]),externs:[
      {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
        assert.deepEqual([e.regs.ax,e.regs.dx,e.readStack16(0)],[x,(x-12)&65535,93]);
      }}
    ]});
});

test("F53c: shared-call buckets each push the independent word before their clamp", () => {
  const f=compileV2(`uint16_t f(uint16_t x,uint16_t y) {
    if(y) {
      /* @casm loc=dx */ uint16_t v=x;
      if(v>10)v=10;
      return /* @casm order=rtl form=shared-call */ sink(v,14);
    } else {
      /* @casm loc=dx */ uint16_t w=x;
      if(w>20)w=20;
      return /* @casm order=rtl form=shared-call */ sink(w,14);
    }
  }`,{defaultRegDir:"r",externs:[{...f46Extern("sink",0x100,2),convention:"near-callee"}]});
  assert.match(f.asm,/push byte 14\s+cmp dx, 10/,f.asm);
  assert.match(f.asm,/push byte 14\s+cmp dx, 20/,f.asm);
  assert.equal((f.asm.match(/call 0x100/g)??[]).length,1,f.asm);
  for(const y of [0,1]) for(const x of [0,10,11,20,21,65535]) runX86_16({
    bytes:f.bytes,convention:"near-caller",stackArgs:[x,y],externs:[
      {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[Math.min(x,y?10:20),14]);
      }}
    ]});
});

test("F53c: before-push or RTL moves a private local push across an independent frame update", () => {
  for(const hint of ["stage=before-push","order=rtl"]) {
    const f=compileV2(`uint16_t f(uint16_t a,uint16_t b) {
      /* @casm loc=stack */ uint16_t x=a;
      /* @casm loc=stack */ uint16_t y=b;
      y-=3;
      return /* @casm ${hint} */ sink(y,x);
    }`,{defaultRegDir:"r",externs:[{...f46Extern("sink",0x100,2),convention:"near-callee"}]});
    assert.match(f.asm,/push word \[bp-2\][\s\S]*sub word \[bp-4\], 3\s+push word \[bp-4\]/,f.asm);
    for(const a of [0,71,65535]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,2],
      externs:[{address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[65535,a]);
      }}]});
  }
});

test("F53d: immediate half stores and hi-first zeroing of a wide frame local", () => {
  const f=compileV2(`uint32_t f(uint32_t a) {
    /* @casm wide=stack */ uint32_t x=a;
    ((uint16_t*)&x)[1]=0x1234;
    ((uint16_t*)&x)[0]=0x5678;
    return x;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/mov word \[bp-2\], 4660\s+mov word \[bp-4\], 22136/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0,0]}).ax,0x5678);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0,0]}).dx,0x1234);
  const zero=compileV2(`uint32_t f(uint32_t a){
    /* @casm wide=stack */ uint32_t v=a;
    (/* @casm order=hi-first */ v=0); return v;
  }`,{defaultRegDir:"r"});
  assert.match(zero.asm,/mov word \[bp-2\], 0\s+mov word \[bp-4\], 0/,zero.asm);
  const r=runX86_16({bytes:zero.bytes,convention:"near-caller",stackArgs:[0xffff,0xffff]});
  assert.deepEqual([r.ax,r.dx],[0,0]);
  const far=compileV2(`uint32_t f(uint16_t far *p) {
    /* @casm wide=stack */ uint16_t far *q=p;
    /* @casm order=hi-first */ q=0;
    return (uint32_t)q;
  }`,{defaultRegDir:"r"});
  assert.match(far.asm,/mov word \[bp-2\], 0\s+mov word \[bp-4\], 0/,far.asm);
  const ptr=runX86_16({bytes:far.bytes,convention:"near-caller",stackArgs:[0x400,0x2345]});
  assert.deepEqual([ptr.ax,ptr.dx],[0,0]);
});

test("F53d: masks preserve one word and set the other directly; initialization can be hi-first", () => {
  const f=compileV2(`uint32_t f(uint32_t a) {
    /* @casm wide=stack */ uint32_t v=a;
    v=(v&0xffff0000UL)|0x1234UL; return v;
  }`,{defaultRegDir:"r"});
  assert.match(f.asm,/mov word \[bp-4\], 4660/,f.asm);
  assert.doesNotMatch(f.asm,/\b(?:and|or)\b/,f.asm);
  for(const hi of [0,123,65535]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[65535,hi]});
    assert.deepEqual([r.ax,r.dx],[0x1234,hi]);
  }
  const init=compileV2(`uint32_t f(void) {
    /* @casm wide=stack order=hi-first */ uint32_t v=0x12345678UL; return v;
  }`,{defaultRegDir:"r"});
  assert.match(init.asm,/mov word \[bp-2\], 4660\s+mov word \[bp-4\], 22136/,init.asm);
  const r=runX86_16({bytes:init.bytes,convention:"near-caller"});
  assert.deepEqual([r.ax,r.dx],[0x5678,0x1234]);
});

test("F53e: wide SI:CX indirect load shares BX and reads both words directly", () => {
  const src=`uint32_t f(uint32_t *p) {
    /* @casm wide=si:cx */ uint32_t x=p[1]; return x;
  }`;
  const f=compileV2(src,{defaultRegDir:"r"});
  assert.match(f.asm,/mov bx, \[bp\+4\]\s+mov cx, \[bx\+4\]\s+mov si, \[bx\+6\]/,f.asm);
  assert.equal((f.asm.match(/mov bx, \[bp\+4\]/g)??[]).length,1,f.asm);
  const legacy=compileV2(src,{defaultRegDir:"r",...{preserveLegacyBodyEncoding:true}});
  assert.doesNotMatch(legacy.asm,/mov cx, \[bx\+4\]\s+mov si/,legacy.asm);
  const pinned=compileV2(`uint32_t f(uint32_t *p) {
    /* @casm loc=bx */ uint32_t *q=p;
    /* @casm wide=si:cx */ uint32_t x=q[1]; return x;
  }`,{defaultRegDir:"r"});
  assert.match(pinned.asm,/mov bx, \[bp\+4\]\s+mov cx, \[bx\+4\]\s+mov si, \[bx\+6\]/,pinned.asm);
  assert.doesNotMatch(pinned.asm,/push di/,pinned.asm);
  for(const compiled of [f,legacy,pinned]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[0x400],
      dsWords:new Map([[0x404,0x1234],[0x406,0xabcd]])});
    assert.deepEqual([r.ax,r.dx],[0x1234,0xabcd]);
  }
});

test("F53e: after-push register arithmetic follows a DS far pointer push", () => {
  for(const global of [false,true]) {
    const f=compileV2(`uint16_t f(uint16_t a${global?"":",uint16_t *p"}) {
      /* @casm loc=ax */ uint16_t x=a; x-=12;
      return /* @casm order=rtl stage=after-push */ sink(x,(uint16_t far*)p);
    }`,{defaultRegDir:"r",globals:global?[{name:"p",address:0x400,type:makePtrType(UINT16_TYPE)}]:[],
      externs:[{...f46Extern("sink",0x100,2,["ax"]),
      convention:"near-callee",params:[{name:"x",type:UINT16_TYPE},{name:"p",type:makePtrType(UINT16_TYPE,false,"far")}]}]});
    assert.match(f.asm,/push ds\s+push word \[(?:bp\+6|1024)\]\s+mov ax, \[bp\+4\]\s+sub ax, 12/,f.asm);
    for(const a of [0,12,65535]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:global?[a]:[a,0x456],
      dsWords:new Map([[0x400,0x456]]),externs:[{address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.regs.ax,e.readStack16(0),e.readStack16(2)],[(a-12)&65535,0x456,0x2000]);
      }}]});
  }
});

test("F53e: multiply a full 32-bit value by three with carry propagation", () => {
  for(const expr of ["x*3UL","3UL*x"]) {
    const src=`uint32_t f(uint32_t x){return ${expr};}`;
    const f=compileV2(src,{defaultRegDir:"r"});
    assert.match(f.asm,/shl ax, 1\s+rcl dx, 1\s+add(?:\.r)? ax, bx\s+adc(?:\.r)? dx, cx/,f.asm);
    assert.doesNotMatch(f.asm,/\b(?:mul|imul|call)\b/,f.asm);
    const legacy=compileV2(src,{defaultRegDir:"r",...{preserveLegacyBodyEncoding:true}});
    assert.match(legacy.asm,/\bmul\b/,legacy.asm);
    for(const compiled of [f,legacy]) for(const x of [0,1,0x5555,0xffff,0x1234ffff,0x80000000,0xffffffff]) {
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16]});
      assert.equal((r.ax+r.dx*65536)>>>0,Math.imul(x,3)>>>0,compiled.asm);
    }
  }
});

test("F53e: three nested RTL slices retain all outer argument pushes", () => {
  const f=compileV2(`uint16_t f(uint16_t a,uint16_t b) {
    return /* @casm order=rtl */ outer(/* @casm order=rtl */ i1(/* @casm order=rtl */ i2(i3(a),7),8),b);
  }`,{defaultRegDir:"r",externs:["i3","i2","i1","outer"].map((n,i)=>({
    ...f46Extern(n,(i+1)*0x100,i===0?1:2),convention:"near-callee" as const}))});
  assert.match(f.asm,/push word \[bp\+6\]\s+push byte 8\s+push byte 7\s+push word \[bp\+4\]\s+call 0x100/,f.asm);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[4,19],externs:[
    {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{assert.equal(e.readStack16(0),4);return 5;}},
    {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[5,7]);return 12;}},
    {address:0x300,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[12,8]);return 20;}},
    {address:0x400,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[20,19]);return 39;}},
  ]});
  assert.equal(r.ax,39);
});

test("F53e: three-deep RTL calls own a nested DS far argument exactly once", () => {
  const f=compileV2(`uint16_t f(uint16_t *p,uint16_t b) {
    return /* @casm order=rtl */ outer(/* @casm order=rtl */ i1(/* @casm order=rtl */ i2(i3((uint16_t far*)p),7),8),b);
  }`,{defaultRegDir:"r",externs:["i3","i2","i1","outer"].map((n,i)=>({
    ...f46Extern(n,(i+1)*0x100,i===0?1:2),convention:"near-callee" as const,
    params:i===0?[{name:"p",type:makePtrType(UINT16_TYPE,false,"far")}]:f46Extern(n,0,2).params
  }))});
  assert.match(f.asm,/push word \[bp\+6\]\s+push byte 8\s+push byte 7\s+push ds\s+push word \[bp\+4\]\s+call 0x100/,f.asm);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,19],externs:[
    {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
      assert.deepEqual([e.readStack16(0),e.readStack16(2)],[0x400,0x2000]);return 5;
    }},
    {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[5,7]);return 12;}},
    {address:0x300,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[12,8]);return 20;}},
    {address:0x400,convention:"near-callee",stackBytes:4,fn:e=>{assert.deepEqual([e.readStack16(0),e.readStack16(2)],[20,19]);return 39;}},
  ]});
  assert.equal(r.ax,39);
});

// F54a: an explicit ES word load is folded into a pinned accumulator.
const f54Legacy = {preserveLegacyBodyEncoding:true};

test("F54a: single-use ES word ALUs under full register pressure do not spill", () => {
  const operations = [
    ["+", "add", (a:number,b:number)=>a+b],
    ["-", "sub", (a:number,b:number)=>a-b],
    ["|", "or", (a:number,b:number)=>a|b],
    ["&", "and", (a:number,b:number)=>a&b],
    ["^", "xor", (a:number,b:number)=>a^b],
  ] as const;
  for (const pin of ["ax","cx","dx"]) for (const [op,mnemonic,apply] of operations) {
    const others = ["ax","bx","cx","dx","di"].filter(r=>r!==pin);
    const src = `uint16_t f(uint16_t a,uint16_t b,uint16_t c,uint16_t d,uint16_t e,uint16_t sub) {
      /* @casm loc=${pin} */ uint16_t work=a;
      ${others.map((r,i)=>`/* @casm loc=${r} */ uint16_t v${i}=${"bcde"[i]};`).join("\n")}
      /* @casm loc=si */ uint16_t off=sub;
      work ${op}= (int16_t)dos_es_load16(off);
      return work+v0+v1+v2+v3+off;
    }`;
    const f = compileV2(src,{defaultRegDir:"r"});
    assert.equal(f.allocated.localStackBytes,0,f.asm);
    assert.match(f.asm,new RegExp(`${mnemonic} ${pin}, \\[es:si\\]`),f.asm);
    const legacy = compileV2(src,{defaultRegDir:"r",...f54Legacy});
    assert.doesNotMatch(legacy.asm,new RegExp(`${mnemonic} ${pin}, \\[es:si\\]`),legacy.asm);
    for (const compiled of [f,legacy]) for (const word of [0,1,0xffff,0x1234]) {
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",
        stackArgs:[0xa55a,2,3,4,5,0x400],dsWords:new Map([[0x400,word]])});
      assert.equal(r.ax,(apply(0xa55a,word)+2+3+4+5+0x400)&65535,compiled.asm);
    }
  }
});

test("F54b: a pure AX binary argument and saved copy follow the outer push", () => {
  const src=`uint16_t f(uint16_t unused,uint16_t nation) {
    /* @casm loc=ax */ uint16_t t=nation-20;
    /* @casm loc=si */ uint16_t save=t;
    return (/* @casm order=rtl */ outer(inner(t,t),12))+save;
  }`;
  const externs=[f46Extern("inner",0x100,2,["ax","dx"]),f46Extern("outer",0x200,2)]
    .map(e=>({...e,convention:"near-callee" as const}));
  const opts={defaultRegDir:"r" as const,externs};
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.match(f.asm,/push byte 12\s+mov ax, \[bp\+6\]\s+sub ax, 20\s+mov(?:\.r)? dx, ax\s+mov(?:\.r)? si, ax\s+call 0x100/,f.asm);
  assert.match(legacy.asm,/sub ax, 20[\s\S]*call 0x100\s+push byte 12/,legacy.asm);
  for(const compiled of [f,legacy]) for(const nation of [0,20,23,65535]) {
    const t=(nation-20)&65535;
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[123,nation],externs:[
      {address:0x100,convention:"near-callee",stackBytes:0,fn:e=>{
        assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.si],[t,t,t]);return (t*2)&65535;
      }},
      {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[(t*2)&65535,12]);return e.readStack16(0)+12;
      }},
    ]});
    assert.equal(r.ax,(t*3+12)&65535,compiled.asm);
  }
});

test("F54b: two nested register calls retain both frame-parameter assignments in the outer slice", () => {
  const src=`uint16_t f(uint16_t unused,uint16_t a,uint16_t b,uint16_t c) {
    return (/* @casm order=rtl */ outer(a=inner2(a=inner1(-2,-2)),b,c))+a;
  }`;
  const externs=[f46Extern("inner1",0x100,2,["ax","dx"]),f46Extern("inner2",0x200,1,["ax"]),f46Extern("outer",0x300,3)]
    .map(e=>({...e,convention:"near-callee" as const}));
  const opts={defaultRegDir:"r" as const,externs};
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.match(f.asm,/push word \[bp\+10\]\s+push word \[bp\+8\]\s+mov ax, -2\s+mov(?:\.r)? dx, ax\s+call 0x100\s+mov \[bp\+6\], ax\s+call 0x200\s+mov \[bp\+6\], ax\s+push ax\s+call 0x300/,f.asm);
  assert.match(legacy.asm,/call 0x200[\s\S]*push word \[bp\+10\]/,legacy.asm);
  for(const compiled of [f,legacy]) for(const [b,c] of [[0,1],[123,456],[65535,65535]]) {
    const seen:number[]=[];
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[0,33,b,c],externs:[
      {address:0x100,convention:"near-callee",stackBytes:0,fn:e=>{
        seen.push(1);assert.deepEqual([e.regs.ax,e.regs.dx],[65534,65534]);return 11;
      }},
      {address:0x200,convention:"near-callee",stackBytes:0,fn:e=>{
        seen.push(2);assert.equal(e.regs.ax,11);return 19;
      }},
      {address:0x300,convention:"near-callee",stackBytes:6,fn:e=>{
        seen.push(3);assert.deepEqual([0,2,4].map(i=>e.readStack16(i)),[19,b,c]);return b+c+19;
      }},
    ]});
    assert.deepEqual(seen,[1,2,3]);assert.equal(r.ax,(38+b+c)&65535,compiled.asm);
  }
});

test("F54b: the nested cache-index follows the rightward push and survives both calls for RMW", () => {
  const structs=[{name:"S",size:52,fields:[{name:"gold",offset:0,type:UINT16_TYPE}]}];
  const arrays=[{name:"arr",address:0x2000,elemType:makeStructType("S"),elemStride:52}];
  const externs=[f46Extern("inner",0x100,2),f46Extern("outer",0x200,2)]
    .map(e=>({...e,convention:"near-callee" as const}));
  for(const innerOrder of ["","/* @casm order=rtl */"]) {
    const src=`uint16_t f(uint16_t i,uint16_t b,uint16_t c) {
      /* @casm loc=ax */ uint16_t res=/* @casm order=rtl stage=after-push */ outer(${innerOrder} inner((/* @casm form=cache-index */ arr[i]).gold,b),c);
      (/* @casm loc=si */ arr[i]).gold-=res;
      return res;
    }`;
    const opts={defaultRegDir:"r" as const,structs,arrays,externs};
    const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
    assert.match(f.asm,/push word \[bp\+8\]\s+push word \[bp\+6\]\s+imul bx, \[bp\+4\], 52\s+push word \[bx\+8192\]\s+mov(?:\.r)? si, bx\s+call 0x100\s+push ax\s+call 0x200\s+sub \[si\+8192\], ax/,f.asm);
    assert.equal((f.asm.match(/imul/g)??[]).length,1,f.asm);
    assert.equal((legacy.asm.match(/imul/g)??[]).length,2,legacy.asm);
    for(const compiled of [f,legacy]) for(const i of [0,3,17]) {
      const addr=0x2000+i*52,gold=200+i;
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[i,14,93],
        dsWords:new Map([[addr,gold],[addr+2,0xbeef]]),externs:[
          {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
            assert.deepEqual([e.readStack16(0),e.readStack16(2)],[gold,14]);return gold+14;
          }},
          {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
            assert.deepEqual([e.readStack16(0),e.readStack16(2)],[gold+14,93]);return 37;
          }},
        ]});
      assert.equal(r.ax,37,compiled.asm);
      assert.equal(r.ds[addr]+256*r.ds[addr+1],gold-37);
      assert.equal(r.ds[addr+2]+256*r.ds[addr+3],0xbeef);
    }
  }
});

test("F54c: signed byte clamp stages the entire DI wide save after the DX:AX push", () => {
  const externs=[{...f46Extern("inner",0x100,2),convention:"near-callee" as const,
    params:[{name:"w",type:INT32_TYPE},{name:"b",type:UINT16_TYPE}]},
    {...f46Extern("outer",0x200,2),convention:"near-callee" as const}];
  for(const innerOrder of ["","/* @casm order=rtl stage=after-push */"]) for(const widePin of [false,true]) {
    const src=`uint32_t f(int8_t a,uint16_t b,uint16_t c) {
      /* @casm loc=al */ int8_t rate=a; if(rate>10)rate=10;
      ${widePin?"/* @casm wide=dx:ax */":""} int32_t w=(int32_t)rate;
      ${widePin?"":"/* @casm loc=dx */"} uint16_t hi=(uint16_t)(w>>16);
      /* @casm loc=di */ uint16_t lo=(uint16_t)w;
      /* @casm wide=stack */ uint32_t saved=casm_make32(hi,lo);
      (/* @casm order=rtl stage=after-push */ outer(${innerOrder} inner(w,b),c));
      return saved;
    }`;
    const opts={defaultRegDir:"r" as const,externs};
    const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
    assert.match(f.asm,/cbw\s+cwd[\s\S]*push dx\s+push ax\s+mov(?:\.r)? di, ax\s+mov \[bp-4\], di\s+mov \[bp-2\], dx\s+call 0x100/,f.asm);
    assert.equal(f.allocated.localStackBytes,4,f.asm);
    assert.doesNotMatch(legacy.asm,/push dx\s+push ax\s+mov(?:\.r)? di, ax\s+mov \[bp-4\], di/,legacy.asm);
    for(const compiled of [f,legacy]) for(const rate of [-128,-1,0,10,11,127]) {
      const w=Math.min(rate,10);
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[rate&255,7,83],externs:[
        {address:0x100,convention:"near-callee",stackBytes:6,fn:e=>{
          assert.deepEqual([0,2,4].map(i=>e.readStack16(i)),[w&65535,w<0?65535:0,7]);return 123;
        }},
        {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[123,83]);return 456;
        }},
      ]});
      assert.deepEqual([r.ax,r.dx],[w&65535,w<0?65535:0],compiled.asm);
    }
  }
});

test("F54d: CX minimum clamp hoists the AX push but writes the frame before pushing CX", () => {
  const src=`uint16_t f(int16_t a,uint16_t b) {
    /* @casm loc=ax */ uint16_t v=b;
    /* @casm loc=cx */ int16_t x0=a; if(x0<1)x0=1;
    /* @casm loc=stack */ int16_t col=x0;
    /* @casm loc=si */ uint16_t save=v;
    return (/* @casm order=rtl stage=after-push */ callee(x0,v))+col+save;
  }`;
  const opts={defaultRegDir:"r" as const,externs:[{...f46Extern("callee",0x100,2),convention:"near-callee" as const}]};
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.match(f.asm,/push ax\s+mov cx, \[bp\+4\]\s+cmp cx, 1[\s\S]*mov \[bp-2\], cx\s+push cx\s+mov(?:\.r)? si, ax\s+call 0x100/,f.asm);
  assert.doesNotMatch(legacy.asm,/push ax\s+mov cx, \[bp\+4\]/,legacy.asm);
  for(const compiled of [f,legacy]) for(const a of [-32768,-1,0,1,2,32767]) {
    const x=Math.max(a,1);
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[a&65535,17],externs:[
      {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[x,17]);return 9;
      }},
    ]});
    assert.equal(r.ax,(x+26)&65535,compiled.asm);
  }
});

test("F54d: private frame register arguments are deferred across a ternary call without spills", () => {
  const src=`uint16_t f(uint16_t x,uint16_t y,uint16_t width,uint16_t b) {
    return /* @casm order=rtl stage=after-push */ sink(x,y,width,b?inner(3,4):4);
  }`;
  const opts={defaultRegDir:"r" as const,externs:[
    {...f46Extern("sink",0x100,4),convention:"near-callee" as const,regArgs:["ax","dx","bx"] as const},
    {...f46Extern("inner",0x200,2),convention:"near-callee" as const}]};
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.equal(f.allocated.localStackBytes,0,f.asm);
  assert.match(f.asm,/ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+4\]\s+mov dx, \[bp\+6\]\s+mov bx, \[bp\+8\]\s+call 0x100/,f.asm);
  for(const compiled of [f,legacy]) for(const b of [0,1,65535]) {
    let called=0;
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[123,456,789,b],externs:[
      {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
        called++;assert.deepEqual([e.readStack16(0),e.readStack16(2)],[3,4]);return 7;
      }},
      {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
        assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.bx,e.readStack16(0)],[123,456,789,b?7:4]);return 19;
      }},
    ]});
    assert.equal(called,b?1:0);assert.equal(r.ax,19);
  }
  // Updating a captured parameter in the conditional arm must not retime its read.
  const hazard=compileV2(src.replace("b?inner(3,4):4","b?(x=7):4"),opts);
  for(const b of [0,1]) runX86_16({bytes:hazard.bytes,convention:"near-caller",stackArgs:[123,456,789,b],externs:[
    {address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
      assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.bx,e.readStack16(0)],[123,456,789,b?7:4]);
    }},
  ]});
});

test("F54d: a saved-register frame assignment does not block ternary argument deferral", () => {
  const src=`uint16_t f(uint16_t x,uint16_t y,uint16_t b) {
    /* @casm loc=si */ uint16_t pres=y;
    /* @casm loc=stack */ uint16_t slot_02;
    return (/* @casm order=rtl stage=after-push */ sink(x,slot_02=pres,b?3:4))+slot_02;
  }`;
  const opts={defaultRegDir:"r" as const,externs:[{...f46Extern("sink",0x100,3),convention:"near-callee" as const}]};
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.match(f.asm,/mov \[bp-2\], si\s+cmp word \[bp\+8\], 0[\s\S]*ternary_merge_\d+:\s+push ax\s+push si\s+push word \[bp\+4\]\s+call 0x100/,f.asm);
  for(const compiled of [f,legacy]) for(const b of [0,1,65535]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[123,456,b],externs:[
      {address:0x100,convention:"near-callee",stackBytes:6,fn:e=>{
        assert.deepEqual([0,2,4].map(i=>e.readStack16(i)),[123,456,b?3:4]);return 17;
      }},
    ]});
    assert.equal(r.ax,473,compiled.asm);
  }
});

test("F54e: a global far pointer used only for ES selects one four-byte LES into BX", () => {
  const globals=[{name:"fp",address:0x400,type:makePtrType(UINT16_TYPE,false,"far")}];
  const opts={defaultRegDir:"r" as const,globals};
  const shapes=[
    "dos_set_es((uint16_t)((uint32_t)fp>>16));",
    "(void)(/* @casm form=les */ fp);",
    "dos_set_es((uint16_t)((uint32_t)(/* @casm loc=bx */ fp)>>16));",
    "/* @casm loc=bx */ uint16_t off=(uint16_t)(uint32_t)fp; dos_set_es((uint16_t)((uint32_t)fp>>16)); off=8;",
  ];
  for(const [i,setup] of shapes.entries()) {
    const src=`uint16_t f(void) { ${setup} return dos_es_load16(${i===3?"off":"8"}); }`;
    const f=compileV2(src,opts);
    assert.equal(f.allocated.localStackBytes,0,f.asm);
    assert.equal((f.asm.match(/les /g)??[]).length,1,f.asm);
    assert.match(f.asm,/les bx, \[1024\]/,f.asm);
    assert.doesNotMatch(f.asm,/mov es,|mov \w+, \[102[46]\]/,f.asm);
    const lesAt=f.bytes.indexOf(0xc4);
    assert(lesAt>=0);
    assert.deepEqual([...f.bytes.slice(lesAt,lesAt+4)],[0xc4,0x1e,0x00,0x04]);
    // Explicit LES and expression-level location hints are modern-only.
    const variants=i===1||i===2?[f]:[f,compileV2(src,{...opts,...f54Legacy})];
    for(const compiled of variants) for(const seg of [0x2345,0x3456]) {
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",
        dsWords:new Map([[0x400,0x456],[0x402,seg],[8,0xdead]]),
        farSegs:new Map([[seg,new Map([[8,0xef],[9,0xbe]])]])});
      assert.equal(r.ax,0xbeef,compiled.asm);
    }
  }
  // An ES assignment must remain even with no pointer/segment consumer.
  const discarded=compileV2(`uint16_t f(void){(void)(/* @casm form=les */ fp); return 7;}`,opts);
  assert.match(discarded.asm,/les bx, \[1024\]/,discarded.asm);
  assert.equal(runX86_16({bytes:discarded.bytes,convention:"near-caller",
    dsWords:new Map([[0x400,0x456],[0x402,0x2345]])}).ax,7);
  // No virtual wide pointer spill even if every general-purpose word is live.
  const pressure=compileV2(`uint16_t f(uint16_t a,uint16_t b,uint16_t c,uint16_t d,uint16_t e,uint16_t g) {
    /* @casm loc=ax */ uint16_t work=a;
    /* @casm loc=bx */ uint16_t vb=b;
    /* @casm loc=cx */ uint16_t vc=c;
    /* @casm loc=dx */ uint16_t vd=d;
    /* @casm loc=si */ uint16_t ve=e;
    /* @casm loc=di */ uint16_t vg=g;
    dos_set_es((uint16_t)((uint32_t)fp>>16));
    work+=dos_es_load16(8);
    return work+vb+vc+vd+ve+vg;
  }`,opts);
  assert.equal(pressure.allocated.localStackBytes,0,pressure.asm);
  assert.equal((pressure.asm.match(/les /g)??[]).length,1,pressure.asm);
  assert.equal(runX86_16({bytes:pressure.bytes,convention:"near-caller",stackArgs:[1,2,3,4,5,6],
    dsWords:new Map([[0x400,0x456],[0x402,0x2345]]),
    farSegs:new Map([[0x2345,new Map([[8,77],[9,0]])]])}).ax,98,pressure.asm);

});


const f55Callee = (name: string, address: number, types: readonly V2Type[], returnType: V2Type = UINT16_TYPE) => ({
  ...f46Extern(name, address, types.length), convention: "near-callee" as const,
  params: types.map((type, i) => ({name: "a" + i, type})), returnType,
});
const f55Word = (ds: Uint8Array, addr: number) => ds[addr] | ds[addr + 1] << 8;

test("F55a: nested cached long field follows signed pointer-byte argument and reuses SI", () => {
  for (const type of [INT32_TYPE, UINT32_TYPE]) for (const order of ["", "/* @casm order=rtl */"])
    for (const stage of ["", "stage=after-push"]) {
    const S=makeStructType("S");
    const structs=[{name:"S",size:52,fields:[{name:"gold",offset:0,type},{name:"pop",offset:31,type:INT8_TYPE}]}];
    const opts={defaultRegDir:"r" as const,structs,arrays:[{name:"arr",address:8192,elemType:S,elemStride:52}],
      globals:[{name:"p",address:1024,type:makePtrType(S)}],
      externs:[f55Callee("inner",0x100,[type,INT32_TYPE]),f55Callee("outer",0x200,[UINT16_TYPE,UINT16_TYPE],type)]};
    const t=type===INT32_TYPE?"int32_t":"uint32_t";
    const src=`${t} f(uint16_t i,uint16_t c) {
      /* @casm wide=dx:ax */ ${t} taken=/* @casm order=rtl ${stage} */ outer(${order} inner((/* @casm form=cache-index */ arr[i]).gold,(int32_t)p->pop),c);
      (/* @casm loc=si */ arr[i]).gold-=taken;
      return taken;
    }`;
    const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
    assert.match(f.asm,/push word \[bp\+6\]\s+mov bx, \[1024\]\s+mov al, \[bx\+31\]\s+cbw\s+cwd\s+push dx\s+push ax\s+imul bx, \[bp\+4\], 52\s+push word \[bx\+8194\]\s+push word \[bx\+8192\]\s+mov(?:\.r)? si, bx\s+call 0x100\s+push ax\s+call 0x200\s+sub \[si\+8192\], ax\s+sbb \[si\+8194\], dx/,f.asm);
    assert.equal((f.asm.match(/imul/g)??[]).length,1,f.asm);
    assert.equal((legacy.asm.match(/imul/g)??[]).length,2,legacy.asm);
    for(const compiled of [f,legacy]) for(const i of [0,3,17]) for(const pop of [-128,-1,0,127]) {
      const addr=8192+i*52, gold=(0x81230000+i*3)>>>0, taken=0x5d5d0025;
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[i,93],
        dsWords:new Map([[1024,0x500],[addr,gold&65535],[addr+2,gold>>>16],[addr+4,0xbeef]]),
        dsInit:new Map([[0x500+31,pop&255]]),externs:[
          {address:0x100,convention:"near-callee",stackBytes:8,fn:e=>{
            assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[gold&65535,gold>>>16,pop&65535,pop<0?65535:0]);return 123;
          }},
          {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
            assert.deepEqual([0,2].map(k=>e.readStack16(k)),[123,93]);return 37;
          }},
        ]});
      assert.deepEqual([r.ax,r.dx],[37,0x5d5d],compiled.asm);
      assert.equal((f55Word(r.ds,addr)+65536*f55Word(r.ds,addr+2))>>>0,(gold-taken)>>>0,compiled.asm);
      assert.equal(f55Word(r.ds,addr+4),0xbeef);
    }
  }
});

test("F55b: discarded LES does not block automatic indexed far loads; frame index follows LES", () => {
  const globals=["fp","terrain_cursor","visibility_cursor"].map((name,i)=>({
    name,address:1024+i*4,type:makePtrType(UINT8_TYPE,false,"far"),
  }));
  const opts={defaultRegDir:"r" as const,globals,externalFrame:{localBytes:18,pinnedLocals:new Map([["slot_12",{bpOffset:-18,width:2 as const}]])}};
  const src=`uint8_t f(uint16_t x,uint16_t y) {
    (void)(/* @casm form=les */ fp);
    /* @casm loc=stack */ uint16_t slot_12=x;
    uint8_t a=terrain_cursor[slot_12];
    /* @casm loc=si */ uint16_t off2=y;
    return a+visibility_cursor[off2];
  }`;
  const f=compileV2(src,opts);
  assert.match(f.asm,/les bx, \[1024\][\s\S]*les bx, \[1028\]\s+mov si, \[bp-18\]\s+mov al, \[es:bx\+si\][\s\S]*les bx, \[1032\]\s+mov \w+, \[es:bx\+si\]/,f.asm);
  assert.doesNotMatch(f.asm,/(?:push|pop) es|mov es,/,f.asm);
  const auto=compileV2(src.replace("/* @casm loc=si */ uint16_t off2=y;", "/* @casm loc=stack */ uint16_t off2=y;"),opts);
  assert.match(auto.asm,/les bx, \[1028\]\s+mov si, \[bp-18\]\s+mov al, \[es:bx\+si\]/,auto.asm);
  assert.match(auto.asm,/les bx, \[1032\]\s+mov (?:si|di), \[bp-\d+\]\s+mov \w+, \[es:bx\+(?:si|di)\]/,auto.asm);
  assert.doesNotMatch(auto.asm,/(?:push|pop) es|mov es,/,auto.asm);
  // A real explicit ES consumer must still see the selector from the discarded LES.
  const observed=compileV2(src.replace("return a+visibility_cursor[off2];","return a+visibility_cursor[off2]+dos_es_load8(8);"),opts);
  for(const [x,y] of [[0,1],[3,5],[17,23]]) for(const compiled of [f,auto,observed]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x,y],
      dsWords:new Map([[1024,0x100],[1026,0x2345],[1028,0x200],[1030,0x3456],[1032,0x300],[1034,0x4567]]),
      farSegs:new Map([[0x2345,new Map([[8,9]])],[0x3456,new Map([[0x200+x,211]])],[0x4567,new Map([[0x300+y,71]])]])});
    assert.equal(r.al,(211+71+(compiled===observed?9:0))&255,compiled.asm);
  }
});

test("F55c: address-taken frame parameters defer across a pure ternary but not a write or call", () => {
  const p=makePtrType(UINT16_TYPE);
  const opts={defaultRegDir:"r" as const,globals:[{name:"g",address:1024,type:UINT16_TYPE},{name:"alias",address:1026,type:p}],
    externs:[{...f46Extern("prep",0x100,4),convention:"near-callee" as const,
      params:Array.from({length:4},(_,i)=>({name:"a"+i,type:p}))},
      {...f46Extern("sink",0x200,5),convention:"near-callee" as const,regArgs:["ax","dx","bx"] as const},
      {...f46Extern("mutate",0x300,1),convention:"near-callee" as const,params:[{name:"p",type:p}]}]};
  const src=`uint16_t f(uint16_t x,uint16_t y,uint16_t width,uint16_t height,uint16_t cond) {
    prep(&x,&y,&width,&height);
    return /* @casm order=rtl stage=after-push */ sink(x,y,width,cond?-1:g,height);
  }`;
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.equal(f.allocated.localStackBytes,0,f.asm);
  assert.match(f.asm,/call 0x100\s+push word \[bp\+10\][\s\S]*ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+4\]\s+mov dx, \[bp\+6\]\s+mov bx, \[bp\+8\]\s+call 0x200/,f.asm);
  assert.doesNotMatch(legacy.asm,/ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+4\]\s+mov dx, \[bp\+6\]/,legacy.asm);
  const write=compileV2(src.replace("cond?-1:g","cond?(x=7):g"),opts);
  const call=compileV2(src.replace("cond?-1:g","cond?mutate(&x):g"),opts);
  const indirect=compileV2(src.replace("cond?-1:g","cond?(*alias=7):g"),opts);
  assert.doesNotMatch(indirect.asm,/ternary_merge_\d+:[^:]*mov ax, \[bp\+4\]/,indirect.asm);
  assert.doesNotMatch(write.asm,/ternary_merge_\d+:[^:]*mov ax, \[bp\+4\]/,write.asm);
  assert.doesNotMatch(call.asm,/ternary_merge_\d+:[^:]*mov ax, \[bp\+4\]/,call.asm);
  for(const compiled of [f,legacy,write,call,indirect]) for(const cond of [0,1,65535]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[123,456,789,321,cond],
      dsWords:new Map([[1024,54],[1026,0x500],[0x500,11]]),externs:[
        {address:0x100,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)-e.regs.bp),[4,6,8,10]);
        }},
        {address:0x300,convention:"near-callee",stackBytes:2,fn:()=>77},
        {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.regs.ax,e.regs.dx,e.regs.bx,e.readStack16(0),e.readStack16(2)],[123,456,789,cond?((compiled===write||compiled===indirect)?7:compiled===call?77:65535):54,321]);return 19;
        }},
      ]});
    assert.equal(r.ax,19,compiled.asm);
    assert.equal(f55Word(r.ds,0x500),compiled===indirect&&cond?7:11);
  }
});

test("F55d: constant long divisor pushes precede pinned arithmetic and nested multiplication", () => {
  const divide=f55Callee("crt_signed_long_divide",0x100,[INT32_TYPE,INT32_TYPE],INT32_TYPE);
  const opts={defaultRegDir:"r" as const,globals:[{name:"g",address:1024,type:INT16_TYPE}],externs:[divide]};
  for(const order of ["order=rtl","order=rtl stage=after-push"]) {
    const src=`uint16_t f(int16_t x) {
      /* @casm loc=ax */ int16_t share=x;
      /* @casm loc=cx */ int16_t keep=share;
      /* @casm wide=dx:ax */ int32_t product=(int32_t)share*g;
      /* @casm loc=si */ int16_t remainder=keep;
      return (uint16_t)(/* @casm ${order} */ crt_signed_long_divide(product,100L))+remainder;
    }`;
    const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
    assert.match(f.asm,/push byte 0\s+push byte 100[\s\S]*mov(?:\.r)? cx, ax\s+imul word \[1024\]/,f.asm);
    assert.doesNotMatch(legacy.asm,/push byte 100[\s\S]*imul word \[1024\]/,legacy.asm);
    for(const compiled of [f,legacy]) for(const [x,g] of [[-32768,127],[-11,-300],[0,9],[32767,32767]]) {
      const n=x*g;
      const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535],
        dsWords:new Map([[1024,g&65535]]),externs:[{address:0x100,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[n&65535,n>>>16,100,0]);return Math.trunc(n/100);
        }}]});
      assert.equal(r.ax,(Math.trunc(n/100)+x)&65535,compiled.asm);
    }
  }
  const S=makeStructType("S"), structs=[{name:"S",size:52,fields:[{name:"pop",offset:31,type:INT8_TYPE}]}];
  const nestedOpts={defaultRegDir:"r" as const,structs,globals:[{name:"p",address:1024,type:makePtrType(S)}],
    externs:[divide,f55Callee("lmul",0x200,[INT32_TYPE,INT32_TYPE],INT32_TYPE)]};
  const nested=`uint16_t f(int16_t x) {
    /* @casm loc=ax */ int16_t price=x;
    /* @casm loc=bx */ struct S *base=p;
    /* @casm loc=cx */ int16_t product=price;
    /* @casm wide=dx:ax */ int32_t tax=(int32_t)base->pop;
    /* @casm loc=di */ int16_t hundred=100;
    /* @casm loc=bx form=sub-zero */ int16_t zero=0;
    /* @casm wide=bx:di */ int32_t untaxed=casm_make32(zero,hundred);
    untaxed-=tax;
    return (uint16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide(
      (/* @casm order=rtl stage=after-push */ lmul((int32_t)product,untaxed)),100L));
  }`;
  const f=compileV2(nested,nestedOpts), legacy=compileV2(nested,{...nestedOpts,...f54Legacy});
  assert.match(f.asm,/push byte 0\s+push byte 100[\s\S]*mov bx, \[1024\][\s\S]*cbw\s+cwd[\s\S]*sbb(?:\.r)? bx, dx[\s\S]*call 0x200\s+push dx\s+push ax\s+call 0x100/,f.asm);
  assert.doesNotMatch(legacy.asm,/push byte 100[\s\S]*call 0x200/,legacy.asm);
  for(const compiled of [f,legacy]) for(const [x,tax] of [[-32768,-128],[-9,127],[7,0],[32767,-1]]) {
    const n=x*(100-tax);
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535],dsWords:new Map([[1024,0x500]]),
      dsInit:new Map([[0x500+31,tax&255]]),externs:[
        {address:0x200,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[x&65535,x<0?65535:0,(100-tax)&65535,tax>100?65535:0]);return n;
        }},
        {address:0x100,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[n&65535,0x5d5d,100,0]);return 73;
        }},
      ]});
    assert.equal(r.ax,73,compiled.asm);
  }
  // Explicit RTL must not move the divisor across an ordinary frame store.
  const hazard=compileV2(`uint16_t f(int16_t x) {
    /* @casm wide=dx:ax */ int32_t product=(int32_t)x*g;
    /* @casm loc=stack */ int16_t slot=x+1;
    return (uint16_t)(/* @casm order=rtl */ crt_signed_long_divide(product,100L))+slot;
  }`,opts);
  assert.match(hazard.asm,/mov \[bp-2\], \w+[\s\S]*push byte 0\s+push byte 100/,hazard.asm);
  for(const x of [-32768,-9,0,32767]) {
    const n=x*37;
    const r=runX86_16({bytes:hazard.bytes,convention:"near-caller",stackArgs:[x&65535],
      dsWords:new Map([[1024,37]]),externs:[{address:0x100,convention:"near-callee",stackBytes:8,fn:e=>{
        assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[n&65535,n>>>16,100,0]);return Math.trunc(n/100);
      }}]});
    assert.equal(r.ax,(Math.trunc(n/100)+x+1)&65535,hazard.asm);
  }
});

test("F55e: second far field pointer uses saved SI and retains dialog offset for wide argument", () => {
  const S=makeStructType("S");
  const structs=[{name:"S",size:52,fields:[{name:"bar_y",offset:4,type:UINT16_TYPE},
    {name:"bar_text_inset",offset:6,type:UINT16_TYPE},{name:"off",offset:8,type:UINT16_TYPE},{name:"seg",offset:10,type:UINT16_TYPE}]}];
  const opts={defaultRegDir:"r" as const,structs,externalFrame:{localBytes:12,pinnedLocals:new Map([["slot",{bpOffset:-12,width:2 as const,bytes:4}]])},externs:[{...f46Extern("sink",0x100,5),convention:"near-callee" as const,
    params:[{name:"style",type:makePtrType(UINT8_TYPE,false,"far")},...Array.from({length:4},(_,i)=>({name:"a"+i,type:UINT16_TYPE}))]}]};
  const src=`/* @casm save=si */ uint16_t f(uint16_t unused,struct S far *dialog,struct S far *group) {
    /* @casm wide=stack */ struct S far *slot=group;
    return /* @casm order=rtl */ sink((uint8_t far*)dialog+32,slot->off,slot->seg,dialog->bar_y,dialog->bar_text_inset);
  }`;
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  assert.match(f.asm,/les bx, \[bp\+6\]\s+push word \[es:bx\+6\]\s+push word \[es:bx\+4\]\s+les si, \[bp-12\]\s+push word \[es:si\+10\]\s+push word \[es:si\+8\]\s+mov(?:\.r)? ax, bx\s+mov dx, \[bp\+8\]\s+add ax, 32\s+push dx\s+push ax\s+call 0x100/,f.asm);
  assert.doesNotMatch(legacy.asm,/les si, \[bp-12\][\s\S]*mov(?:\.r)? ax, bx/,legacy.asm);
  const noSave=compileV2(src.replace("save=si","save=none"),opts);
  assert.doesNotMatch(noSave.asm,/les si,/,noSave.asm);
  for(const compiled of [f,legacy,noSave]) for(const [d,g] of [[0x200,0x300],[0xfff0,0x300],[0x700,0x700]]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[0,d,0x2345,g,0x3456],
      farSegs:new Map([[0x2345,new Map([[(d+4)&65535,11],[(d+6)&65535,22]])],[0x3456,new Map([[g+8,33],[g+10,44]])]]),
      externs:[{address:0x100,convention:"near-callee",stackBytes:12,fn:e=>{
        assert.deepEqual([0,2,4,6,8,10].map(k=>e.readStack16(k)),[(d+32)&65535,0x2345,33,44,11,22]);return 71;
      }}]});
    assert.equal(r.ax,71,compiled.asm);
  }
});

test("F56a: eight RTL shared-call arms share clamp/store tails at equal staged depths", () => {
  const opts = { defaultRegDir: "r" as const, externs: [f46Extern("update", 0x400, 3)],
    globals: [{ name: "effect", address: 0x500, type: UINT16_TYPE }] };
  const source = (continuation: boolean, hazards = false, mixedSwitch = false, minimum = false) => {
    const arms = Array.from({ length: 8 }, (_, i) => {
      const v = i < 4 ? "y" : "x", t = "t" + i;
      const max = hazards && i === 1 ? 21 : 20;
      const effect = hazards && i === 5 ? "effect=99;" : "";
      const form = i === 3 || i === 7 ? "shared-call-anchor" : "shared-call";
      return `${mixedSwitch ? `case ${i}:` : `if (arm==${i})`} {
        /* @casm loc=ax */ int16_t ${t}=${v}+${i+1};
        ${continuation ? `if(${t}<0)${t}=0;` : ""}
        ${mixedSwitch && (i === 2 || i === 6) ? "" : minimum ? `if(${t}<0)${t}=0;` :
          `if(${t}>${max}) { ${t}=${max}; ${effect} }`}
        ${continuation ? "r=" : "return "} /* @casm form=${form} order=rtl */
          update(${i < 4 ? "x,y=" + t : "x=" + t + ",y"},1);
        ${continuation ? "goto done;" : ""}
      }`;
    }).join("\n");
    return `uint16_t f(int16_t x,int16_t y,int16_t arm) {
      uint16_t r; ${mixedSwitch ? `switch(arm) { ${arms} default:return 0; }` : arms}
      ${continuation ? "r=0; done:return r+x+y;" : "return 0;"}
    }`;
  };
  const modern = compileV2(source(false), opts);
  const legacy = compileV2(source(false), { ...opts, ...f54Legacy });
  const cont = compileV2(source(true), opts);
  const hazard = compileV2(source(false, true), opts);
  // Mix direct store-only arms with the clamp arms, in a switch whose
  // physical case/merge layout spans more than the old diamond window.
  const mixed = compileV2(source(false, false, true), opts);
  const minimum = compileV2(source(false, false, false, true), opts);
  for (const f of [modern, cont, mixed, minimum]) {
    assert.equal((f.asm.match(/shared_call_clamp_\d+:/g) ?? []).length, 2, f.asm);
    assert.equal((f.asm.match(f === minimum ? /jns /g : /cmp ax, 20/g) ?? []).length, 2, f.asm);
    assert.equal((f.asm.match(/mov \[bp\+6\], ax/g) ?? []).length, 1, f.asm);
    assert.equal((f.asm.match(/mov \[bp\+4\], ax/g) ?? []).length, 1, f.asm);
    assert.equal((f.asm.match(/push byte 1\n/g) ?? []).length, 8, f.asm);
    assert.equal((f.asm.match(/call 0x400/g) ?? []).length, 1, f.asm);
  }
  for (const f of [modern, mixed, minimum]) {
    assert.equal((f.asm.match(/push byte 1\s+mov ax, \[bp\+6\]/g) ?? []).length, 4, f.asm);
    assert.equal((f.asm.match(/push byte 1\s+push word \[bp\+6\]\s+mov ax, \[bp\+4\]/g) ?? []).length, 4, f.asm);
  }
  assert.doesNotMatch(legacy.asm, /shared_call_clamp_/);
  assert.equal((legacy.asm.match(/cmp ax, 20/g) ?? []).length, 8, legacy.asm);
  // A distinct limit and a side-effecting setter cannot enter the common
  // clamp label. The two axis buckets also have different staged depths.
  assert.match(hazard.asm, /cmp ax, 21/, hazard.asm);
  assert.equal((hazard.asm.match(/cmp ax, 20/g) ?? []).length, 3, hazard.asm);
  assert.equal((hazard.asm.match(/shared_call_clamp_\d+:/g) ?? []).length, 2, hazard.asm);
  for (const f of [modern, legacy, cont, hazard, mixed, minimum]) for (let arm = 0; arm < 8; arm++) {
    for (const n of [-40, -1, 5, 20, 40]) {
      const x = arm < 4 ? 13 : n, y = arm < 4 ? n : 17;
      const updated = n + arm + 1;
      const max = f === hazard && arm === 1 ? 21 : 20;
      const clamped = f === minimum ? Math.max(0, updated) :
        f === mixed && (arm === 2 || arm === 6) ? updated :
        Math.min(max, f === cont ? Math.max(0, updated) : updated);
      const expected = arm < 4 ? [x, clamped, 1] : [clamped, y, 1];
      let calls = 0;
      const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x & 65535, y & 65535, arm],
        dsWords: new Map([[0x500, 7]]), externs: [
          { address: 0x400, convention: "near-caller", stackBytes: 6, fn: e => {
            calls++;
            assert.deepEqual([0, 2, 4].map(k => e.readStack16(k)), expected.map(v => v & 65535));
            return 123;
          } },
        ] });
      assert.equal(calls, 1);
      assert.equal(r.ax, (123 + (f === cont ? expected[0] + expected[1] : 0)) & 65535, f.asm);
      assert.equal(f55Word(r.ds, 0x500), f === hazard && arm === 5 && updated > max ? 99 : 7);
    }
  }
});

test("F56a: identical clamp code cannot merge different callees or continuations", () => {
  const opts = { defaultRegDir: "r" as const,
    externs: [f46Extern("left", 0x400, 3), f46Extern("right", 0x600, 3)] };
  const src = `uint16_t f(int16_t x,int16_t y,uint16_t arm) {
    uint16_t r;
    ${Array.from({ length: 6 }, (_, i) => `if(arm==${i}) {
      /* @casm loc=ax */ int16_t t${i}=y+${i+1};
      if(t${i}>20)t${i}=20;
      r=/* @casm form=shared-call order=rtl */ ${i >= 4 ? "right" : "left"}(x,y=t${i},1);
      goto ${i >= 2 && i < 4 ? "other" : "done"};
    }`).join("\n")}
    return 0;
    other: return r+100;
    done: return r+y;
  }`;
  const f = compileV2(src, opts);
  assert.equal((f.asm.match(/shared_call_clamp_\d+:/g) ?? []).length, 3, f.asm);
  assert.equal((f.asm.match(/cmp ax, 20/g) ?? []).length, 3, f.asm);
  assert.equal((f.asm.match(/call 0x400/g) ?? []).length, 2, f.asm);
  assert.equal((f.asm.match(/call 0x600/g) ?? []).length, 1, f.asm);
  for (let arm = 0; arm < 6; arm++) for (const y of [-30, 0, 20, 50]) {
    const v = Math.min(20, y + arm + 1);
    let calls = 0;
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [13, y & 65535, arm],
      externs: [0x400, 0x600].map(address => ({
        address, convention: "near-caller" as const, stackBytes: 6, fn: e => {
          calls++;
          assert.equal(address, arm >= 4 ? 0x600 : 0x400);
          assert.deepEqual([0, 2, 4].map(k => e.readStack16(k)), [13, v & 65535, 1]);
          return 19;
        },
      })) });
    assert.equal(calls, 1);
    assert.equal(r.ax, (19 + (arm >= 2 && arm < 4 ? 100 : v)) & 65535, f.asm);
  }
});

test("F56b: escaped frame stack and register arguments defer past a pure ternary and private sibling store", () => {
  const p = makePtrType(UINT16_TYPE);
  const opts = { defaultRegDir: "r" as const,
    globals: [{ name: "g", address: 0x400, type: UINT16_TYPE }, { name: "alias", address: 0x402, type: p }],
    externs: [
      { ...f46Extern("prep", 0x100, 4), convention: "near-callee" as const,
        params: Array.from({ length: 4 }, (_, i) => ({ name: "a" + i, type: p })) },
      { ...f46Extern("regcall", 0x200, 5), convention: "near-callee" as const, regArgs: ["ax", "dx", "bx"] as const },
      { ...f46Extern("sink", 0x300, 7), convention: "near-callee" as const },
      { ...f46Extern("mutate", 0x600, 1), convention: "near-callee" as const, params: [{ name: "p", type: p }] },
    ] };
  const src = `uint16_t f(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t cond,uint16_t p) {
    /* @casm loc=si */ uint16_t pres=p;
    /* @casm loc=stack */ uint16_t slot_02;
    prep(&x,&y,&w,&h);
    (/* @casm order=rtl stage=after-push */ regcall(x,y,w,cond?-1:g,h));
    return (/* @casm order=rtl stage=after-push */ sink(x,y,w,h,slot_02=pres,cond?-1:g,0))+slot_02;
  }`;
  const f = compileV2(src, opts), legacy = compileV2(src, { ...opts, ...f54Legacy });
  // The one explicit local consumes two bytes; no temporary spill slots.
  assert.equal(f.allocated.localStackBytes, 2, f.asm);
  assert.match(f.asm, /ternary_merge_\d+:\s+push ax\s+mov ax, \[bp\+4\]\s+mov dx, \[bp\+6\]\s+mov bx, \[bp\+8\]\s+call 0x200/, f.asm);
  const stackTail = /ternary_merge_\d+:\s+push ax\s+push si\s+push word \[bp\+10\]\s+push word \[bp\+8\]\s+push word \[bp\+6\]\s+push word \[bp\+4\]\s+call 0x300/;
  assert.match(f.asm, /push byte 0\s+mov \[bp-2\], si\s+cmp word \[bp\+12\], 0/, f.asm);
  assert.match(f.asm, stackTail, f.asm);
  assert.doesNotMatch(legacy.asm, stackTail, legacy.asm);
  const hazards = ["cond?(x=7):g", "cond?mutate(&x):g", "cond?(*alias=7):g", "cond?(slot_02=7):g"].map(expr =>
    compileV2(src.replace("slot_02=pres,cond?-1:g", "slot_02=pres," + expr), opts));
  for (const h of hazards) assert.doesNotMatch(h.asm, stackTail, h.asm);
  for (const compiled of [f, legacy, ...hazards]) for (const cond of [0, 1, 65535]) {
    const [x, y, w, h, pres] = [123, 456, 789, 321, 42];
    let calls = 0;
    const r = runX86_16({ bytes: compiled.bytes, convention: "near-caller", stackArgs: [x, y, w, h, cond, pres],
      dsWords: new Map([[0x400, 54], [0x402, 0x500], [0x500, 11]]), externs: [
        { address: 0x100, convention: "near-callee", stackBytes: 8, fn: e => {
          assert.deepEqual([0, 2, 4, 6].map(k => e.readStack16(k) - e.regs.bp), [4, 6, 8, 10]);
        } },
        { address: 0x200, convention: "near-callee", stackBytes: 4, fn: e => {
          assert.deepEqual([e.regs.ax, e.regs.dx, e.regs.bx, e.readStack16(0), e.readStack16(2)],
            [x, y, w, cond ? 65535 : 54, h]);
        } },
        { address: 0x600, convention: "near-callee", stackBytes: 2, fn: () => { calls++; return 77; } },
        { address: 0x300, convention: "near-callee", stackBytes: 14, fn: e => {
          const ternary = cond ? (compiled === hazards[0] || compiled === hazards[2] || compiled === hazards[3] ? 7 :
            compiled === hazards[1] ? 77 : 65535) : 54;
          assert.deepEqual([0, 2, 4, 6, 8, 10, 12].map(k => e.readStack16(k)), [x, y, w, h, pres, ternary, 0]);
          return 19;
        } },
      ] });
    assert.equal(r.ax, 19 + (compiled === hazards[3] && cond ? 7 : pres), compiled.asm);
    assert.equal(calls, compiled === hazards[1] && cond ? 1 : 0);
    assert.equal(f55Word(r.ds, 0x500), compiled === hazards[2] && cond ? 7 : 11);
  }
});

// Explicit wide returns keep DX meaningful for the nested helper chains;
// all existing scalar stub return conventions remain unchanged.
const f56WideReturn = (value: number) => ({ax:value&65535,dx:value>>>16});
const f56SignedWord = (value: number) => (value<<16)>>16;
const f56Long = (low: number, high: number) => (high<<16)|low;

test("F56c: an RTL local RMW assigned to AX pushes the already-loaded value", () => {
  const opts={defaultRegDir:"r" as const,externs:[f55Callee("sink",0x100,[INT16_TYPE,INT16_TYPE])]};
  const src=`uint16_t f(int16_t x) {
    /* @casm loc=stack */ int16_t slot=x;
    /* @casm loc=ax */ int16_t y;
    return /* @casm order=rtl */ sink(y=(slot+=3),9);
  }`;
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  const other=compileV2(src.replace("loc=ax","loc=cx"),opts);
  assert.match(f.asm,/add word \[bp-2\], 3\s+mov ax, \[bp-2\]\s+push ax\s+call 0x100/,f.asm);
  assert.doesNotMatch(legacy.asm,/add word \[bp-2\], 3\s+mov ax, \[bp-2\]\s+push ax/,legacy.asm);
  assert.doesNotMatch(other.asm,/add word \[bp-2\], 3\s+mov ax, \[bp-2\]\s+push ax/,other.asm);
  for(const compiled of [f,legacy,other]) for(const x of [-32768,-3,0,32767]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535],
      externs:[{address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[(x+3)&65535,9]);
        return e.readStack16(0);
      }}]});
    assert.equal(r.ax,(x+3)&65535,compiled.asm);
  }
});

test("F56c: far byte load stays after the distinct private frame push, not after an escaped slot", () => {
  const opts={defaultRegDir:"r" as const,externs:[f55Callee("sink",0x100,[INT16_TYPE,INT16_TYPE]),
    f55Callee("touch",0x200,[makePtrType(INT16_TYPE)])]};
  const src=`uint16_t f(int16_t x,uint8_t far *fp) {
    /* @casm loc=stack */ int16_t slot=x;
    /* @casm loc=stack */ int16_t other=x+1;
    return /* @casm order=rtl */ sink(slot+=(/* @casm form=inc */ ((uint8_t)/* @casm seg=es */ fp[0]+2)),other);
  }`;
  const pattern=/push word \[bp-4\]\s+les bx, \[bp\+6\]\s+mov al, \[es:bx\]\s+sub(?:\.r)? ah, ah\s+inc ax\s+inc ax/;
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  const escaped=src.replace("return /*","touch(&other); return /*");
  const hazard=compileV2(escaped,opts), hazardLegacy=compileV2(escaped,{...opts,...f54Legacy});
  assert.match(f.asm,pattern,f.asm);
  assert.doesNotMatch(legacy.asm,pattern,legacy.asm);
  assert.doesNotMatch(hazard.asm,pattern,hazard.asm);
  assert.match(hazard.asm,/les bx, \[bp\+6\][\s\S]*push word \[bp-4\]/,hazard.asm);
  for(const compiled of [f,legacy,hazard,hazardLegacy]) for(const [x,b] of [[-32768,255],[-3,0],[0,128],[32767,1]]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535,0x500,0x2345],
      farSegs:new Map([[0x2345,new Map([[0x500,b]])]]),externs:[
        {address:0x200,convention:"near-callee",stackBytes:2,fn:()=>0},
        {address:0x100,convention:"near-callee",stackBytes:4,fn:e=>{
          assert.deepEqual([e.readStack16(0),e.readStack16(2)],[(x+b+2)&65535,(x+1)&65535]); return 55;
        }}]});
    assert.equal(r.ax,55,compiled.asm);
  }
});

test("F56d: nested signed-byte lmul pushes gross before loading the byte and saves the original pair", () => {
  const opts={defaultRegDir:"r" as const,externs:[
    f55Callee("lmul",0x300,[INT32_TYPE,INT32_TYPE],INT32_TYPE),
    f55Callee("crt_signed_long_divide",0x400,[INT32_TYPE,INT32_TYPE],INT32_TYPE)]};
  const src=`int16_t f(int16_t x,int8_t *ptr) {
    /* @casm loc=ax */ int16_t price=x;
    /* @casm wide=di:si */ int32_t gross;
    return (int16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide(
      (/* @casm order=rtl stage=after-push */ lmul((int32_t)(int8_t)ptr[1],gross=(int32_t)price)),100L))
      +(int16_t)gross+(int16_t)(gross>>16);
  }`;
  const pattern=/push byte 0\s+push byte 100\s+mov ax, \[bp\+4\]\s+cwd\s+push dx\s+push ax\s+mov bx, \[bp\+6\]\s+mov(?:\.r)? cx, ax\s+mov al, \[bx\+1\]\s+cbw\s+mov(?:\.r)? bx, dx\s+cwd\s+push dx\s+push ax\s+mov(?:\.r)? si, cx\s+mov(?:\.r)? di, bx\s+call 0x300\s+push dx\s+push ax\s+call 0x400/;
  const f=compileV2(src,opts), legacy=compileV2(src,{...opts,...f54Legacy});
  const hazardSrc=src.replace("wide=di:si","wide=stack");
  const hazard=compileV2(hazardSrc,opts), hazardLegacy=compileV2(hazardSrc,{...opts,...f54Legacy});
  assert.match(f.asm,pattern,f.asm);
  assert.doesNotMatch(legacy.asm,pattern,legacy.asm);
  assert.doesNotMatch(hazard.asm,pattern,hazard.asm);
  for(const compiled of [f,legacy,hazard,hazardLegacy]) for(const [x,b] of [[-32768,-128],[-11,127],[0,-1],[32767,127]]) {
    const product=(x*b)|0, divided=Math.trunc(product/100);
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535,0x500],
      dsInit:new Map([[0x501,b&255]]),externs:[
        {address:0x300,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.equal(f56Long(e.readStack16(0),e.readStack16(2)),b);
          assert.equal(f56Long(e.readStack16(4),e.readStack16(6)),x);
          if(compiled===f) assert.deepEqual([e.regs.si,e.regs.di],[x&65535,x<0?65535:0]);
          return f56WideReturn(product);
        }},
        {address:0x400,convention:"near-callee",stackBytes:8,fn:e=>{
          assert.equal(f56Long(e.readStack16(0),e.readStack16(2)),product);
          assert.equal(f56Long(e.readStack16(4),e.readStack16(6)),100);
          return f56WideReturn(divided);
        }}]});
    assert.equal(r.ax,(divided+x+(x<0?-1:0))&65535,compiled.asm);
  }
});

test("F56d: AX-pinned constant local assignment stays after four global word pushes", () => {
  const opts={defaultRegDir:"r" as const,globals:[{name:"g",address:1024,type:INT32_TYPE},{name:"h",address:1028,type:INT32_TYPE}],
    externs:[f55Callee("sink",0x200,[INT16_TYPE,INT32_TYPE,INT32_TYPE])]};
  const src=`int16_t f(int16_t x) {
    /* @casm loc=stack */ int16_t slot=x;
    return (/* @casm order=rtl stage=after-push */ sink(slot=(/* @casm loc=ax */ 7),g,h))+slot;
  }`;
  const pattern=/push word \[1030\]\s+push word \[1028\]\s+push word \[1026\]\s+push word \[1024\]\s+mov ax, 7\s+mov \[bp-2\], ax\s+push ax\s+call 0x200/;
  const f=compileV2(src,opts);
  // Legacy does not accept a location hint on a literal expression.
  const legacy=compileV2(src.replace("/* @casm loc=ax */ ",""),{...opts,...f54Legacy});
  const hazardOpts={...opts,globals:opts.globals.map(g=>({...g,volatile:true}))};
  const hazard=compileV2(src,hazardOpts);
  assert.match(f.asm,pattern,f.asm);
  assert.doesNotMatch(legacy.asm,pattern,legacy.asm);
  assert.doesNotMatch(hazard.asm,pattern,hazard.asm);
  for(const compiled of [f,legacy,hazard]) for(const x of [0,1,65535]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x],
      dsWords:new Map([[1024,1],[1026,0xffff],[1028,0x8000],[1030,4]]),
      externs:[{address:0x200,convention:"near-callee",stackBytes:10,fn:e=>{
        assert.deepEqual([0,2,4,6,8].map(k=>e.readStack16(k)),[7,1,0xffff,0x8000,4]); return 19;
      }}]});
    assert.equal(r.ax,26,compiled.asm);
  }
});

test("F56d: preserve CX before shift and transfer AX to SI after the old SI argument push", () => {
  const opts={defaultRegDir:"r" as const,externs:[f55Callee("sink",0x100,[INT16_TYPE])]};
  const src=`int16_t f(int16_t x,int16_t y) {
    /* @casm loc=cx */ int16_t c=x;
    /* @casm loc=si */ int16_t s=y;
    /* @casm loc=ax */ int16_t keep=c;
    c>>=1;
    /* @casm loc=si */ int16_t saved=keep;
    return (/* @casm order=rtl stage=after-push */ sink(s-=c))+saved;
  }`;
  const pattern=/mov(?:\.r)? ax, cx\s+sar cx, 1\s+sub(?:\.r)? si, cx\s+push si\s+mov(?:\.r)? si, ax\s+call 0x100/;
  const f=compileV2(src,opts);
  // Legacy cannot allocate two simultaneously live loc=si variables.
  const legacySrc=src.replace("loc=si */ int16_t saved","loc=stack */ int16_t saved");
  const legacy=compileV2(legacySrc,{...opts,...f54Legacy});
  const negative=compileV2(src.replace("loc=si */ int16_t s=y","loc=stack */ int16_t s=y")
    .replace("sink(s-=c)","sink(s-=saved)"),opts);
  assert.match(f.asm,pattern,f.asm);
  assert.doesNotMatch(legacy.asm,pattern,legacy.asm);
  assert.doesNotMatch(negative.asm,pattern,negative.asm);
  for(const compiled of [f,legacy,negative]) for(const [x,y] of [[-32768,9],[-3,-11],[0,2],[32767,-32768]]) {
    const arg=(y-(compiled===negative?x:x>>1))&65535;
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535,y&65535],
      externs:[{address:0x100,convention:"near-callee",stackBytes:2,fn:e=>{
        assert.equal(e.readStack16(0),arg);
        if(compiled===f) assert.equal(e.regs.si,x&65535);
        return arg;
      }}]});
    assert.equal(r.ax,(arg+x)&65535,compiled.asm);
  }
});

test("F56e: recursive RTL constant streaming and hinted signed/unsigned wide multiply by three", () => {
  const divide=f55Callee("crt_signed_long_divide",0x400,[INT32_TYPE,INT32_TYPE],INT32_TYPE);
  const mul=f55Callee("lmul",0x300,[INT32_TYPE,INT32_TYPE],INT32_TYPE);
  const clamp=f55Callee("clamp",0x500,[INT16_TYPE,INT16_TYPE,INT16_TYPE]);
  const opts={defaultRegDir:"r" as const,externs:[divide,mul,clamp]};
  const pattern=/push (?:word )?200\s+push byte 10\s+push byte 0\s+push byte 50[\s\S]*call 0x400\s+push dx\s+push ax\s+call 0x300/;
  const shift=/mov(?:\.r)? cx, ax\s+mov(?:\.r)? bx, dx\s+shl ax, 1\s+rcl dx, 1\s+add(?:\.r)? ax, cx\s+adc(?:\.r)? dx, bx/;
  for(const order of ["order=rtl","order=rtl stage=after-push"]) for(const factor of ["3L","3UL"]) {
    const src=`int16_t f(int32_t gold,int32_t strength) {
      return /* @casm ${order} */ clamp((int16_t)(/* @casm order=rtl */ crt_signed_long_divide(
        (/* @casm form=shift-add */ ((/* @casm order=rtl */ lmul(
          (/* @casm order=rtl */ crt_signed_long_divide(gold,50L)),strength))*${factor})),50L)),10,200);
    }`;
    const f=compileV2(src,opts), legacy=compileV2(src.replace("/* @casm form=shift-add */ ",""),{...opts,...f54Legacy});
    const caller=compileV2(src,{...opts,externs:[divide,{...mul,convention:"near-caller"},clamp]});
    assert.match(f.asm,pattern,f.asm);
    assert.match(f.asm,shift,f.asm);
    assert.doesNotMatch(legacy.asm,pattern,legacy.asm);
    assert.doesNotMatch(caller.asm,pattern,caller.asm);
    for(const compiled of [f,legacy,caller]) for(const gold of [0,50,1000,0x7fffffff,-50,-1000,-2147483648])
      for(const strength of [1,7,-13,32767]) {
        const first=Math.trunc(gold/50)|0, product=Math.imul(first,strength), tripled=Math.imul(product,3);
        const quotient=Math.trunc(tripled/50)|0, narrow=f56SignedWord(quotient);
        const expected=Math.min(200,Math.max(10,narrow));
        let divisions=0;
        const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",
          stackArgs:[gold&65535,gold>>>16,strength&65535,strength>>>16],externs:[
            {address:0x400,convention:"near-callee",stackBytes:8,fn:e=>{
              const n=f56Long(e.readStack16(0),e.readStack16(2));
              assert.equal(n,divisions++===0?gold:tripled);
              assert.equal(f56Long(e.readStack16(4),e.readStack16(6)),50);
              return f56WideReturn(Math.trunc(n/50));
            }},
            {address:0x300,convention:compiled===caller?"near-caller":"near-callee",stackBytes:8,fn:e=>{
              assert.equal(f56Long(e.readStack16(0),e.readStack16(2)),first);
              assert.equal(f56Long(e.readStack16(4),e.readStack16(6)),strength);
              return f56WideReturn(product);
            }},
            {address:0x500,convention:"near-callee",stackBytes:6,fn:e=>{
              assert.deepEqual([e.readStack16(0),e.readStack16(2),e.readStack16(4)],[narrow&65535,10,200]);
              return expected;
            }}]});
        assert.equal(divisions,2);
        assert.equal(r.ax,expected,compiled.asm);
      }
  }
});

test("F56e: wide shift-add protects live CX/BX and rejects unsupported factors", () => {
  const src=`int32_t f(int32_t x,int16_t a,int16_t b) {
    /* @casm loc=cx */ int16_t c=a;
    /* @casm loc=bx */ int16_t d=b;
    /* @casm wide=dx:ax */ int32_t result=/* @casm form=shift-add */ (x*3L);
    return result+(int32_t)c+(int32_t)d;
  }`;
  const f=compileV2(src,{defaultRegDir:"r"});
  const legacy=compileV2(src.replace("/* @casm form=shift-add */ ",""),{defaultRegDir:"r",...f54Legacy});
  assert.throws(()=>compileV2(src.replace("x*3L","x*5L"),{defaultRegDir:"r"}),/SELECT_ILLEGAL_FORM/);
  for(const compiled of [f,legacy]) for(const x of [0,50,0x7fffffff,-2147483648,-1]) {
    const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16,37,0xfff0]});
    assert.equal(f56Long(r.ax,r.dx),(Math.imul(x,3)+37-16)|0,compiled.asm);
  }
});

test("F57a: shared-call global coordinate clamps hoist pushes across global RMW and thread skips", () => {
  const opts = {
    defaultRegDir: "r" as const,
    globals: [
      { name: "gx", address: 0x17c, type: INT16_TYPE },
      { name: "gy", address: 0x17e, type: INT16_TYPE },
      { name: "gstep", address: 0x188, type: INT16_TYPE },
      { name: "gmax", address: 0x853c, type: INT16_TYPE },
    ],
    externs: [f46Extern("update", 0x400, 3)],
  };
  const src = `void f(int16_t arm) {
    /* @casm loc=ax */ int16_t v;
    if (arm == 0) {
      /* @casm form=dec */ --gy;
      v = gy;
      if (/* @casm form=or */ v < 0) /* @casm form=dir-r */ v -= v;
      (/* @casm form=shared-call-anchor anchor=first order=rtl */ update(gx, gy = v, 1));
      goto done;
    }
    if (arm == 1) {
      v = gmax; /* @casm form=dec */ --v;
      /* @casm form=inc */ ++gy;
      if (v > gy) v = gy;
      (/* @casm form=shared-call order=rtl */ update(gx, gy = v, 1));
      goto done;
    }
    if (arm == 2) {
      v = gstep; gy -= v; v = gy;
      if (/* @casm form=or */ v < 0) /* @casm form=dir-r */ v -= v;
      (/* @casm form=shared-call order=rtl */ update(gx, gy = v, 1));
      goto done;
    }
    if (arm == 3) {
      /* @casm form=dec */ --gx;
      v = gx;
      if (/* @casm form=or */ v < 0) /* @casm form=dir-r */ v -= v;
      (/* @casm form=shared-call-anchor order=rtl */ update(gx = v, gy, 1));
      goto done;
    }
    v = gstep; gx -= v; v = gx;
    if (/* @casm form=or */ v < 0) /* @casm form=dir-r */ v -= v;
    (/* @casm form=shared-call order=rtl */ update(gx = v, gy, 1));
  done:
    return;
  }`;
  const f = compileV2(src, opts);
  const legacy = compileV2(src.replace(/\/\* @casm [^*]+ \*\/ /g, ""), { ...opts, ...f54Legacy });
  assert.match(f.asm, /push byte 1\s+dec word \[382\]/, f.asm);
  assert.match(f.asm, /push byte 1\s+push word \[382\]\s+dec word \[380\]/, f.asm);
  assert.match(f.asm, /shared_call_clamp_\d+:\s+mov ax, \[382\]\s+or(?:\.r)? ax, ax/, f.asm);
  assert.match(f.asm, /jle \.shared_call_prefix_\d+/, f.asm);
  assert.equal((f.asm.match(/call 0x400/g) ?? []).length, 1, f.asm);
  assert.equal((f.asm.match(/shared_call_clamp_\d+:/g) ?? []).length, 2, f.asm);
  for (const compiled of [f, legacy]) for (let arm = 0; arm < 5; arm++) for (const start of [0, 5, 19]) {
    let seen: number[] = [];
    const r = runX86_16({
      bytes: compiled.bytes, convention: "near-caller", stackArgs: [arm],
      dsWords: new Map([[0x17c, start], [0x17e, start], [0x188, 7], [0x853c, 20]]),
      externs: [{ address: 0x400, convention: "near-caller", stackBytes: 6, fn: e => {
        seen = [0, 2, 4].map(k => e.readStack16(k)); return 0;
      } }],
    });
    const exp = arm === 0 ? [start, Math.max(0, start - 1), 1]
      : arm === 1 ? [start, Math.min(19, start + 1), 1]
      : arm === 2 ? [start, Math.max(0, start - 7), 1]
      : arm === 3 ? [Math.max(0, start - 1), start, 1]
      : [Math.max(0, start - 7), start, 1];
    assert.deepEqual(seen, exp, compiled.asm);
    assert.equal(f55Word(r.ds, 0x17c), exp[0]);
    assert.equal(f55Word(r.ds, 0x17e), exp[1]);
  }
});

test("F57b: constant RTL pushes precede staged-copy setup and limit push precedes CX shift", () => {
  const opts = {
    defaultRegDir: "r" as const,
    globals: [{ name: "scale", address: 0x500, type: INT16_TYPE }],
    externs: [
      f55Callee("crt_signed_long_divide", 0x400, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
      f46Extern("clamp", 0x500, 3),
    ],
  };
  const srcA = `int16_t f(int16_t x) {
    /* @casm loc=ax */ int16_t w = x;
    /* @casm loc=cx */ int16_t saved = w;
    /* @casm loc=si */ int16_t share = saved;
    /* @casm loc=ax */ int16_t part = (int16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide((int32_t)w * scale, 100L));
    return share - part;
  }`;
  const fA = compileV2(srcA, opts);
  const legA = compileV2(srcA, { ...opts, ...f54Legacy });
  assert.match(fA.asm, /push byte 0\s+push byte 100\s+mov(?:\.r)? cx, ax\s+imul word \[1280\]\s+push dx\s+push ax\s+mov(?:\.r)? si, cx\s+call 0x400/, fA.asm);
  for (const compiled of [fA, legA]) for (const x of [0, 7, 100, 321]) {
    const r = runX86_16({
      bytes: compiled.bytes, convention: "near-caller", stackArgs: [x],
      dsWords: new Map([[0x500, 25]]),
      externs: [{ address: 0x400, convention: "near-callee", stackBytes: 8, fn: e =>
        f56WideReturn(Math.trunc(f56Long(e.readStack16(0), e.readStack16(2)) / f56Long(e.readStack16(4), e.readStack16(6)))) }],
    });
    assert.equal(r.ax, (x - Math.trunc((x * 25) / 100)) & 65535, compiled.asm);
  }
  const srcB = `int16_t f(int16_t w0, int16_t c0) {
    /* @casm loc=si */ int16_t center = c0;
    /* @casm loc=ax */ int16_t width = w0;
    /* @casm loc=cx */ int16_t copy = width;
    /* @casm form=imm16 */ width -= 0x131;
    width = -width;
    int16_t limit = width;
    /* @casm loc=ax */ int16_t keep = copy;
    copy >>= 1;
    /* @casm loc=si */ int16_t saved = keep;
    /* @casm loc=ax */ int16_t res = (/* @casm order=rtl stage=after-push */ clamp(/* @casm form=dir-r */ (center -= copy), 0, limit));
    return res + saved;
  }`;
  const fB = compileV2(srcB, opts);
  assert.match(fB.asm, /sub ax, 305\s+neg ax\s+push ax\s+push byte 0\s+mov(?:\.r)? ax, cx\s+sar cx, 1\s+sub(?:\.r)? si, cx\s+push si\s+mov(?:\.r)? si, ax\s+call 0x500/, fB.asm);
  for (const [w0, c0] of [[20, 50], [100, 80], [300, 200]]) {
    const r = runX86_16({
      bytes: fB.bytes, convention: "near-caller", stackArgs: [w0, c0],
      externs: [{ address: 0x500, convention: "near-caller", stackBytes: 6, fn: e => {
        const [v, lo, hi] = [0, 2, 4].map(k => (e.readStack16(k) << 16) >> 16);
        assert.equal(lo, 0);
        assert.equal(hi, -(w0 - 0x131));
        assert.equal(v, c0 - (w0 >> 1));
        assert.equal(e.regs.si, w0);
        return Math.max(lo, Math.min(hi, v));
      } }],
    });
    const clamped = Math.max(0, Math.min(-(w0 - 0x131), c0 - (w0 >> 1)));
    assert.equal(r.ax, (clamped + w0) & 65535, fB.asm);
  }
});

test("F57c: reg-pair shift, near wide-cmp reuse, nested RTL CRT div/mul + zext push + pinned-zero seed", () => {
  const opts = {
    defaultRegDir: "r" as const,
    globals: [
      { name: "ptr", address: 0x500, type: makePtrType(UINT32_TYPE) },
    ],
    arrays: [
      { name: "b_tbl", address: 0x600, elemType: UINT8_TYPE, elemStride: 1 },
      { name: "w_tbl", address: 0x620, elemType: INT16_TYPE, elemStride: 2 },
    ],
    externs: [
      f55Callee("crt_signed_long_divide", 0x400, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
      f55Callee("crt_lmul_long", 0x420, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
      f46Extern("clamp", 0x500, 3),
      { ...f46Extern("report", 0x520, 2), params: [{ name: "a", type: INT16_TYPE }, { name: "b", type: INT32_TYPE }] },
    ],
  };
  const srcA = `int16_t f(int16_t limit) {
    /* @casm wide=dx:ax */ int32_t wanted = limit;
    /* @casm loc=bx */ uint32_t *p = ptr;
    /* @casm branch=near */ if ((int32_t)*p <= wanted) goto fail;
    {
      /* @casm wide=si:cx */ uint32_t doubled = *p;
      doubled <<= 1;
      if ((int32_t)doubled > wanted) return 1;
    }
  fail:
    return 0;
  }`;
  const fA = compileV2(srcA, opts);
  assert.match(fA.asm, /cmp \[bx\+2\], dx[\s\S]*jge [^\n]+[\s\S]*jmp near [^\n]+[\s\S]*jg [^\n]+[\s\S]*cmp \[bx\], ax/, fA.asm);
  assert.match(fA.asm, /shl cx, 1\s+rcl si, 1/, fA.asm);
  for (const [val, limit] of [[50, 100], [100, 100], [101, 100], [70000, 1000]]) {
    const r = runX86_16({
      bytes: fA.bytes, convention: "near-caller", stackArgs: [limit],
      dsWords: new Map([[0x500, 0x510], [0x510, val & 0xffff], [0x512, (val >>> 16) & 0xffff]]),
    });
    assert.equal(r.ax, val > limit && (val * 2) > limit ? 1 : 0, fA.asm);
  }
  const srcB = `int16_t f(int16_t idx, int16_t x) {
    /* @casm loc=cx init=uninit */ int16_t cx_val;
    /* @casm loc=stack */ int16_t slot = 5;
    /* @casm loc=stack */ int16_t idx_local = idx;
    int16_t res = (/* @casm order=rtl */ clamp((int16_t)(/* @casm order=rtl */ crt_signed_long_divide(
      (/* @casm order=rtl */ crt_lmul_long(
        (int32_t)(uint16_t)((uint16_t)b_tbl[idx_local] + w_tbl[idx_local]),
        (/* @casm order=rtl */ crt_signed_long_divide((int32_t)*ptr, 50L))
      )), 50L)), 10, 200));
    (/* @casm order=rtl */ report((slot = (/* @casm form=sub-zero */ (cx_val = 0))), (int32_t)x));
    return res + slot;
  }`;
  const fB = compileV2(srcB, opts);
  assert.match(fB.asm, /mov bx, \[bp-\d+\]\s+mov al, \[bx\+1536\]\s+sub(?:\.r)? ah, ah\s+shl bx, 1\s+add ax, \[bx\+1568\]\s+push byte 0\s+push ax/, fB.asm);
  assert.match(fB.asm, /sub(?:\.r)? cx, cx\s+mov \[bp-\d+\], cx\s+push cx/, fB.asm);
  let repArgs: number[] = [];
  const rB = runX86_16({
    bytes: fB.bytes, convention: "near-caller", stackArgs: [2, 77],
    dsWords: new Map([[0x500, 0x510], [0x510, 5000], [0x512, 0], [0x602, 7], [0x624, 13]]),
    externs: [
      { address: 0x400, convention: "near-callee", stackBytes: 8, fn: e =>
        f56WideReturn(Math.trunc(f56Long(e.readStack16(0), e.readStack16(2)) / f56Long(e.readStack16(4), e.readStack16(6)))) },
      { address: 0x420, convention: "near-callee", stackBytes: 8, fn: e =>
        f56WideReturn(f56Long(e.readStack16(0), e.readStack16(2)) * f56Long(e.readStack16(4), e.readStack16(6))) },
      { address: 0x500, convention: "near-caller", stackBytes: 6, fn: e => {
        const [v, lo, hi] = [0, 2, 4].map(k => (e.readStack16(k) << 16) >> 16);
        return Math.max(lo, Math.min(hi, v));
      } },
      { address: 0x520, convention: "near-caller", stackBytes: 6, fn: e => {
        repArgs = [0, 2, 4].map(k => e.readStack16(k)); return 0;
      } },
    ],
  });
  assert.equal(rB.ax, 40, fB.asm);
  assert.deepEqual(repArgs, [0, 77, 0], fB.asm);
});

test("F57d: wide zero-high adc, cross-block F51f scale reuse, and nested diamond outer constant hoist", () => {
  const S = makeStructType("S");
  const opts = {
    defaultRegDir: "r" as const,
    structs: [{ name: "S", size: 52, fields: [{ name: "gold", offset: 0, type: UINT32_TYPE }, { name: "pop", offset: 31, type: INT8_TYPE }] }],
    arrays: [
      { name: "arr", address: 0x2000, elemType: S, elemStride: 52 },
      { name: "cnt", address: 0x1000, elemType: UINT8_TYPE, elemStride: 1 },
    ],
    globals: [{ name: "col", address: 0x500, type: makePtrType(S) }],
    externs: [
      f55Callee("mul32", 0x100, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
      f55Callee("div32", 0x200, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
      f46Extern("roll", 0x300, 2),
    ],
  };
  const srcA = `int16_t f(int16_t owner) {
    /* @casm wide=dx:ax */ int32_t share;
    {
      /* @casm loc=bx */ int16_t owner_bx = owner;
      /* @casm wide=dx:ax */ uint32_t denom = (uint16_t)cnt[owner_bx];
      denom += 1U;
      share = (/* @casm order=rtl */ div32(
        (/* @casm order=rtl */ mul32(
          (int32_t)(/* @casm form=cache-index */ arr[owner_bx]).gold,
          (int32_t)col->pop)),
        (int32_t)denom));
    }
    share += 10L;
    {
      /* @casm loc=ax */ int16_t cap = (int16_t)share;
      if (/* @casm form=or */ (int16_t)(share >> 16) < 0) goto do_roll;
      if (/* @casm flags=reuse */ (int16_t)(share >> 16) > 0) goto clamp_hi;
      if ((uint16_t)cap <= 32767U) goto do_roll;
clamp_hi:
      cap = 32767;
do_roll:
      share = (int32_t)(/* @casm order=rtl */ roll(50, cap));
    }
    if ((int32_t)(/* @casm loc=si */ arr[owner]).gold < share) return 0;
    return (int16_t)share;
  }`;
  const fA = compileV2(srcA, opts);
  assert.match(fA.asm, /sub(?:\.r)? dx, dx\s+add ax, 1\s+adc(?:\.r)? dx, dx/, fA.asm);
  assert.match(fA.asm, /imul bx, bx, 52\s+push word \[bx\+8194\]\s+push word \[bx\+8192\]\s+mov(?:\.r)? si, bx\s+call 0x100/, fA.asm);
  assert.equal((fA.asm.match(/imul/g) ?? []).length, 1, fA.asm);
  const rA = runX86_16({
    bytes: fA.bytes, convention: "near-caller", stackArgs: [2],
    dsWords: new Map([[0x500, 0x600], [0x2000 + 2 * 52, 500], [0x2000 + 2 * 52 + 2, 0]]),
    dsInit: new Map([[0x1002, 3], [0x600 + 31, 4]]),
    externs: [
      { address: 0x100, convention: "near-callee", stackBytes: 8, fn: e =>
        f56WideReturn(f56Long(e.readStack16(0), e.readStack16(2)) * f56Long(e.readStack16(4), e.readStack16(6))) },
      { address: 0x200, convention: "near-callee", stackBytes: 8, fn: e =>
        f56WideReturn(Math.trunc(f56Long(e.readStack16(0), e.readStack16(2)) / f56Long(e.readStack16(4), e.readStack16(6)))) },
      { address: 0x300, convention: "near-caller", stackBytes: 4, fn: e => e.readStack16(2) - 50 },
    ],
  });
  assert.equal(rA.ax, 460, fA.asm);

  const srcB = `int16_t f(int16_t tv, int16_t tp) {
    /* @casm init=uninit loc=stack */ int16_t r_hi;
    /* @casm init=uninit loc=stack */ int16_t r_lo;
    /* @casm loc=si init=uninit */ uint16_t zero_si;
    /* @casm loc=di init=uninit */ uint16_t tv_di;
    if (tp < 0) return 0;
    /* @casm loc=ax */ uint16_t tv_lo = (uint16_t)tv;
    /* @casm loc=dx form=sub-zero */ uint16_t zero_dx = 0;
    /* @casm loc=cx */ uint16_t tv_cx = tv_lo;
    /* @casm loc=ax */ int16_t rate = tp;
    if (rate > 90) rate = 90;
    tp = rate;
    /* @casm loc=bx */ uint16_t zero_bx = zero_dx;
    /* @casm wide=dx:ax */ int32_t rate32 = rate;
    {
      /* @casm loc=si */ uint16_t rate_lo = (uint16_t)rate32;
      tv_di = tv_cx;
      r_lo = rate_lo;
      r_hi = (uint16_t)(rate32 >> 16);
    }
    zero_si = zero_bx;
    /* @casm wide=dx:ax */ int32_t ta = (/* @casm order=rtl */ div32(
      (/* @casm order=rtl stage=after-push */ mul32(rate32, (int32_t)casm_make32(zero_dx, tv_cx))), 100L));
    return (int16_t)ta + (int16_t)tv_di + (int16_t)zero_si + r_lo + r_hi;
  }`;
  const fB = compileV2(srcB, opts);
  assert.match(fB.asm, /push byte 0\s+push byte 100\s+mov ax, \[bp\+4\]\s+sub(?:\.r)? dx, dx\s+push dx\s+push ax\s+mov(?:\.r)? cx, ax/, fB.asm);
  assert.match(fB.asm, /push dx\s+push ax\s+mov(?:\.r)? si, ax\s+mov(?:\.r)? di, cx\s+mov \[bp-4\], si\s+mov \[bp-2\], dx\s+mov(?:\.r)? si, bx\s+call 0x100/, fB.asm);
  for (const [tv, tp] of [[500, 20], [800, 95]]) {
    const clamped = Math.min(tp, 90);
    const rB = runX86_16({
      bytes: fB.bytes, convention: "near-caller", stackArgs: [tv, tp],
      externs: [
        { address: 0x100, convention: "near-callee", stackBytes: 8, fn: e =>
          f56WideReturn(f56Long(e.readStack16(0), e.readStack16(2)) * f56Long(e.readStack16(4), e.readStack16(6))) },
        { address: 0x200, convention: "near-callee", stackBytes: 8, fn: e =>
          f56WideReturn(Math.trunc(f56Long(e.readStack16(0), e.readStack16(2)) / f56Long(e.readStack16(4), e.readStack16(6)))) },
      ],
    });
    assert.equal(rB.ax, (Math.trunc((tv * clamped) / 100) + tv + clamped) & 65535, fB.asm);
  }
});

// F57e: non-immediate 16-bit multiply in deferred reg setup + in-place r1 push
// peephole, chained 1-armed clamps with mid-block stack hoisting, and `inc` +
// `flags=reuse` sign-flag (`jns`) branching.
test("F57e: deferred non-imm mul + r1 push peephole, chained clamp mid-block hoist, and inc sign reuse", () => {
  const globals = [
    { name: "gx", address: 0x300, type: INT16_TYPE },
    { name: "gy", address: 0x302, type: INT16_TYPE },
    { name: "vl", address: 0x304, type: INT16_TYPE },
    { name: "vt", address: 0x306, type: INT16_TYPE },
    { name: "vr", address: 0x308, type: INT16_TYPE },
    { name: "vb", address: 0x30a, type: INT16_TYPE },
    { name: "tw", address: 0x30c, type: INT16_TYPE },
    { name: "th", address: 0x30e, type: INT16_TYPE },
    { name: "s0", address: 0x310, type: UINT16_TYPE },
    { name: "s1", address: 0x312, type: UINT16_TYPE },
  ];
  const blit = {
    name: "blit", asmTarget: "0x100", convention: "near-callee" as const,
    regArgs: ["ax", "bx", "dx"] as const,
    params: [
      { name: "sx", type: INT16_TYPE }, { name: "dx", type: INT16_TYPE }, { name: "dy", type: INT16_TYPE },
      { name: "h", type: INT16_TYPE }, { name: "w", type: INT16_TYPE }, { name: "sy", type: INT16_TYPE },
      { name: "a0", type: UINT16_TYPE }, { name: "a1", type: UINT16_TYPE },
    ],
    returnType: INT16_TYPE,
  };
  const rect = {
    name: "rect", asmTarget: "0x200", convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const,
    params: [
      { name: "x1", type: INT16_TYPE }, { name: "y1", type: INT16_TYPE }, { name: "x2", type: INT16_TYPE },
      { name: "c", type: INT16_TYPE }, { name: "y2", type: INT16_TYPE },
      { name: "a0", type: UINT16_TYPE }, { name: "a1", type: UINT16_TYPE },
    ],
    returnType: INT16_TYPE,
  };
  const opts = { defaultRegDir: "r" as const, globals, externs: [blit, rect] };

  // Part A: deferred non-imm mul + (-2 B) in-place CX add/push peephole.
  const srcA = `int16_t f(int16_t x, int16_t y, int16_t w, int16_t h) {
    /* @casm loc=ax */ int16_t py = gy;
    py -= vt;
    py += y;
    py *= th;
    /* @casm loc=cx */ int16_t py_cx = py;
    /* @casm loc=bx */ int16_t w_bx;
    /* @casm loc=ax */ int16_t h_px;
    {
      /* @casm loc=ax */ int16_t pw = w;
      pw *= tw;
      /* @casm loc=dx */ int16_t pw_dx = pw;
      h_px = h;
      w_bx = pw_dx;
      h_px *= th;
    }
    {
      /* @casm loc=dx */ int16_t py_dx = py_cx;
      /* @casm loc=ax */ int16_t src_x = gx;
      src_x -= vl;
      src_x += x;
      /* @casm loc=cx */ int16_t saved_y = py_dx;
      src_x *= tw;
      /* @casm loc=bx */ int16_t dst_x = src_x;
      int16_t res = (/* @casm order=rtl stage=after-push */ blit(src_x, dst_x, saved_y, h_px, w_bx,
        (/* @casm form=imm8 */ (py_cx + 8)), s0, s1));
      return res;
    }
  }`;
  const fA = compileV2(srcA, opts);
  assert.match(fA.asm, /push word \[786\]\s+push word \[784\]\s+mov(?:\.r)? dx, cx\s+add cx, (?:byte )?8\s+push cx\s+push bx\s+push ax\s+mov ax, \[768\]/, fA.asm);
  assert.doesNotMatch(fA.asm, /push ax\s+mov(?:\.r)? dx, cx/, fA.asm);
  const rA = runX86_16({
    bytes: fA.bytes, convention: "near-caller", stackArgs: [2, 3, 4, 5],
    dsWords: new Map([[0x300, 10], [0x302, 20], [0x304, 1], [0x306, 2], [0x30c, 16], [0x30e, 12], [0x310, 0xaa], [0x312, 0xbb]]),
    externs: [{
      address: 0x100, convention: "near-callee", stackBytes: 10,
      fn: e => {
        const wantX = (10 - 1 + 2) * 16;
        const wantY = (20 - 2 + 3) * 12;
        assert.deepEqual(
          [e.regs.ax, e.regs.bx, e.regs.dx, e.readStack16(0), e.readStack16(2), e.readStack16(4), e.readStack16(6), e.readStack16(8)],
          [wantX, wantX, wantY, 5 * 12, 4 * 16, wantY + 8, 0xaa, 0xbb],
          fA.asm,
        );
        return 77;
      },
    }],
  });
  assert.equal(rA.ax, 77, fA.asm);

  // Part B: chained 1-armed clamps hoist surface pushes before D1 and
  // computed bottom_y + color mid-block before D2 so AX is reused cleanly,
  // plus `inc` + `flags=reuse` emits `jns`.
  const srcB = `int16_t f(int16_t n) {
    /* @casm loc=ax */ int16_t c = n;
    /* @casm form=inc */ ++c;
    if (/* @casm flags=reuse */ c < 0) /* @casm form=sub-zero */ c = 0;
    if (c == 0) return 0;
    /* @casm loc=ax */ int16_t bot = gy;
    /* @casm form=imm16 */ bot += 38;
    if (bot > vb) bot = vb;
    bot -= gy;
    /* @casm form=imm16 */ bot += 9;
    /* @casm loc=ax */ int16_t lx = gx;
    /* @casm loc=bx */ int16_t rx = lx;
    /* @casm form=imm8 */ rx += 55;
    if (rx > vr) rx = vr;
    rx -= lx;
    if (lx < vl) lx = vl;
    lx -= gx;
    /* @casm form=imm16 */ lx += 252;
    /* @casm loc=bx */ int16_t rx2 = /* @casm form=lea */ (rx + 252);
    /* @casm loc=dx */ int16_t ty = gy;
    if (ty < vt) ty = vt;
    ty -= gy;
    /* @casm form=imm8 */ ty += 9;
    return (/* @casm order=rtl stage=after-push */ rect(lx, ty, rx2, 15, bot, s0, s1));
  }`;
  const fB = compileV2(srcB, opts);
  assert.match(fB.asm, /inc ax\s+jns/, fB.asm);
  assert.match(fB.asm, /push word \[786\]\s+push word \[784\]\s+mov ax, \[770\]/, fB.asm);
  assert.match(fB.asm, /add ax, (?:word )?9\s+push ax\s+push byte 15\s+mov ax, \[768\]/, fB.asm);
  for (const [n, gx, gy, vl, vt, vr, vb] of [[-2, 10, 5, 12, 8, 50, 30], [5, 10, 5, 12, 8, 50, 30], [1, 10, 5, 2, 1, 90, 90]]) {
    const rB = runX86_16({
      bytes: fB.bytes, convention: "near-caller", stackArgs: [n & 0xffff],
      dsWords: new Map([[0x300, gx], [0x302, gy], [0x304, vl], [0x306, vt], [0x308, vr], [0x30a, vb], [0x310, 0x11], [0x312, 0x22]]),
      externs: [{
        address: 0x200, convention: "near-callee", stackBytes: 8,
        fn: e => {
          const wantBot = Math.min(gy + 38, vb) - gy + 9;
          const wantX1 = Math.max(gx, vl) - gx + 252;
          const wantX2 = Math.min(gx + 55, vr) - gx + 252;
          const wantY1 = Math.max(gy, vt) - gy + 9;
          assert.deepEqual(
            [e.regs.ax, e.regs.dx, e.regs.bx, e.readStack16(0), e.readStack16(2), e.readStack16(4), e.readStack16(6)],
            [wantX1, wantY1, wantX2, 15, wantBot, 0x11, 0x22],
            fB.asm,
          );
          return 99;
        },
      }],
    });
    assert.equal(rB.ax, n + 1 <= 0 ? 0 : 99, fB.asm);
  }
});

test("F57f: ds-load ALU fold, ES-to-frame store fold, before-push dual reg save, and nested F51a sink", () => {
  const opts = {
    defaultRegDir: "r" as const,
    reuseFarBase: true,
    globals: [
      { name: "g0", address: 0x300, type: UINT16_TYPE },
    ],
    externs: [
      {
        name: "fill_abx", asmTarget: "0x100", convention: "near-callee" as const, regArgs: ["ax", "dx", "bx"] as const,
        params: [
          { name: "x", type: INT16_TYPE }, { name: "y", type: INT16_TYPE }, { name: "w", type: INT16_TYPE },
          { name: "c", type: INT16_TYPE }, { name: "s", type: UINT16_TYPE },
        ],
        returnType: INT16_TYPE,
      },
      {
        name: "pool_item", asmTarget: "0x120", convention: "near-callee" as const, regArgs: ["ax", "dx"] as const,
        params: [
          { name: "sz", type: UINT16_TYPE }, { name: "hi", type: UINT16_TYPE },
          { name: "off", type: UINT16_TYPE }, { name: "seg", type: UINT16_TYPE },
        ],
        returnType: UINT16_TYPE,
      },
    ],
  };

  // Part A: `stage=before-push` + `order=rtl` callee-cleanup slides two independent
  // `mov si/di, reg` saves past stack and register-arg setup right before `call`.
  const srcA = `int16_t f(int16_t a, int16_t b, int16_t c) {
    /* @casm loc=ax */ int16_t x = a;
    /* @casm form=inc */ ++x;
    /* @casm loc=cx */ int16_t y = b;
    /* @casm form=inc */ ++y;
    /* @casm loc=dx */ int16_t w = c;
    /* @casm form=dec */ --w;
    /* @casm loc=si init=uninit */ int16_t sx;
    /* @casm loc=di init=uninit */ int16_t sy;
    (/* @casm order=rtl stage=before-push */ fill_abx((sx = x), (sy = y), w, 7, g0));
    return sx + sy;
  }`;
  const fA = compileV2(srcA, opts);
  assert.match(fA.asm, /mov(?:\.r)? bx, dx\s+mov(?:\.r)? dx, cx\s+mov(?:\.r)? si, ax\s+mov(?:\.r)? di, cx\s+call/, fA.asm);
  const rA = runX86_16({
    bytes: fA.bytes, convention: "near-caller", stackArgs: [10, 20, 30],
    dsWords: new Map([[0x300, 0x55]]),
    externs: [{
      address: 0x100, convention: "near-callee", stackBytes: 4,
      fn: e => {
        assert.deepEqual([e.regs.ax, e.regs.dx, e.regs.bx, e.readStack16(0), e.readStack16(2)], [11, 21, 29, 7, 0x55], fA.asm);
        return 0;
      },
    }],
  });
  assert.equal(rA.ax, 32, fA.asm);

  // Part B: `dos_ds_load16` folds into `add cx, [bx+4]`, `form=dir-r` keeps split `mov di, [bp+4]; mov es, [bp+6]`,
  // `form=lea` stages before `push es`, and `mov [bp-N], es` folds directly.
  const srcB = `uint16_t f(uint32_t ptr, uint16_t off0) {
    /* @casm loc=stack */ uint16_t saved_off;
    /* @casm loc=stack */ uint16_t saved_seg;
    /* @casm loc=bx */ uint16_t p = off0;
    /* @casm loc=cx */ uint16_t sum = dos_ds_load16(p + 2);
    sum += dos_ds_load16(p + 4);
    saved_off = sum;
    /* @casm loc=di */ uint16_t base;
    /* @casm form=dir-r */ base = (uint16_t)ptr;
    dos_set_es((uint16_t)(ptr >> 16));
    {
      /* @casm loc=ax */ uint16_t pool = /* @casm form=lea */ (base + 12);
      (/* @casm order=rtl form=cwd */ pool_item(34, 0, pool, dos_get_es()));
    }
    dos_set_es(0x2345);
    saved_seg = dos_get_es();
    return saved_off + saved_seg;
  }`;
  const fB = compileV2(srcB, opts);
  assert.match(fB.asm, /add cx, (?:word )?\[bx\+4\]/, fB.asm);
  assert.match(fB.asm, /mov di, (?:word )?\[bp\+4\]\s+mov es, (?:word )?\[bp\+6\]/, fB.asm);
  assert.match(fB.asm, /lea ax, \[di\+12\]\s+push es\s+push ax/, fB.asm);
  assert.match(fB.asm, /mov (?:word )?\[bp-\d+\], es/, fB.asm);
  const rB = runX86_16({
    bytes: fB.bytes, convention: "near-caller", stackArgs: [0x100, 0x1234, 0x300],
    dsWords: new Map([[0x302, 5], [0x304, 7]]),
    externs: [{
      address: 0x120, convention: "near-callee", stackBytes: 4,
      fn: e => {
        assert.deepEqual([e.regs.ax, e.regs.dx, e.readStack16(0), e.readStack16(2)], [34, 0, 0x10c, 0x1234], fB.asm);
        return 0;
      },
    }],
  });
  assert.equal(rB.ax, (12 + 0x2345) & 0xffff, fB.asm);
});

test("F58a: RTL nested-call var-RHS post-chain, sunk private-var update before sub, and retargeted CX lea for SI save", () => {
  const farU8 = makePtrType(UINT8_TYPE, false, "far");
  const opts = {
    defaultRegDir: "r" as const,
    globals: [
      { name: "g0", address: 0x300, type: UINT16_TYPE },
      { name: "g1", address: 0x302, type: UINT16_TYPE },
    ],
    externs: [
      {
        name: "draw", asmTarget: "0x100", convention: "near-caller" as const,
        params: [
          { name: "s", type: farU8 }, { name: "x", type: INT16_TYPE },
          { name: "y", type: INT16_TYPE }, { name: "c", type: INT16_TYPE },
        ],
        returnType: { kind: "void" as const },
      },
      {
        name: "width", asmTarget: "0x200", convention: "near-callee" as const, regArgs: ["ax"] as const,
        params: [
          { name: "sp", type: INT16_TYPE }, { name: "s", type: farU8 },
          { name: "fo", type: UINT16_TYPE }, { name: "fs", type: UINT16_TYPE },
        ],
        returnType: INT16_TYPE,
      },
    ],
  };

  const src = `int16_t f(int16_t y0, int16_t c0) {
    uint8_t buf[16];
    /* @casm loc=stack */ int16_t s86 = 70;
    /* @casm loc=stack */ int16_t s8c;
    /* @casm loc=si */ int16_t ty;
    /* @casm loc=ax */ int16_t yv;
    /* @casm loc=ax */ int16_t y2;
    /* @casm loc=cx */ int16_t col;
    buf[0] = 0;
    (/* @casm order=rtl */ draw(buf, (/* @casm form=imm16 */ (-((s8c = (yv = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ width(0, buf, g0, g1)) - 1))) - s86)) + 0x4a), (ty = (y2 = /* @casm form=inc */ y0 + 2)), c0));
    (/* @casm order=rtl */ draw(buf, (col = (col = (s86 += 100) - (s8c = (yv = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ width(0, buf, g0, g1)) - 1)))) + 29), ty, 97));
    return s86 + ty + s8c;
  }`;
  const f = compileV2(src, opts);
  assert.match(f.asm, /lea cx, \[bp-\d+\]\s+push ss\s+push cx\s+mov(?:\.r)? si, ax\s+sub(?:\.r)? ax, ax\s+call 0x200/, f.asm);
  assert.match(f.asm, /add word \[bp-\d+\], 100\s+mov cx, \[bp-\d+\]\s+sub(?:\.r)? cx, ax\s+add cx, (?:byte )?29\s+push cx/, f.asm);
  const draws: number[][] = [];
  const widths = [11, 21];
  const r = runX86_16({
    bytes: f.bytes, convention: "near-caller", stackArgs: [33, 12],
    dsWords: new Map([[0x300, 0x1111], [0x302, 0x2222]]),
    externs: [
      {
        address: 0x200, convention: "near-callee", stackBytes: 8,
        fn: e => {
          assert.equal(e.regs.ax, 0, f.asm);
          assert.deepEqual([e.readStack16(4), e.readStack16(6)], [0x1111, 0x2222], f.asm);
          return widths.shift()!;
        },
      },
      {
        address: 0x100, convention: "near-caller", stackBytes: 10,
        fn: e => {
          draws.push([e.readStack16(4), e.readStack16(6), e.readStack16(8)]);
          return 0;
        },
      },
    ],
  });
  assert.deepEqual(draws, [[134, 35, 12], [179, 35, 97]], f.asm);
  assert.equal(r.ax, 170 + 35 + 20, f.asm);
});

test("F58b: long constant pushes across signed clamp and independent saved-register copy", () => {
  const opts = { defaultRegDir: "r" as const, externs: [
    f55Callee("divide", 0x400, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
  ] };
  const src = `int16_t f(int16_t x, int16_t scale) {
    /* @casm loc=ax */ int16_t a = x;
    /* @casm loc=stack */ int16_t slot = a;
    /* @casm loc=bx */ int16_t b = scale;
    a *= b;
    if (/* @casm form=or */ a < 0) /* @casm form=sub-zero */ a = 0;
    a += slot;
    /* @casm wide=dx:ax */ int32_t dividend = (int32_t)a * scale;
    /* @casm loc=si */ int16_t saved = b;
    return (int16_t)(/* @casm order=rtl stage=after-push */ divide(dividend, 100L)) + saved;
  }`;
  const f = compileV2(src, opts);
  assert.match(f.asm, /push byte 0\s+push byte 100[\s\S]*mov \[bp-2\], ax[\s\S]*or(?:\.r)? ax, ax[\s\S]*push dx\s+push ax\s+mov(?:\.r)? si, bx\s+call 0x400/, f.asm);
  for (const [x, scale] of [[-123, 3], [27, 4], [0, -17], [32767, 1]]) {
    const product = (Math.max(0, (x * scale << 16) >> 16) + x << 16) >> 16;
    const n = Math.imul(product, scale);
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x & 65535, scale & 65535],
      externs: [{ address: 0x400, convention: "near-callee", stackBytes: 8, fn: e => {
        assert.equal(f56Long(e.readStack16(0), e.readStack16(2)), n);
        assert.deepEqual([e.readStack16(4), e.readStack16(6)], [100,0]);
        assert.equal(e.regs.si, scale & 65535);
        return f56WideReturn(Math.trunc(n / 100));
      }}] });
    assert.equal(r.ax, (Math.trunc(n / 100) + scale) & 65535, f.asm);
  }
});

test("F58b: RTL shift/inc arguments keep common-source copy ahead of both in-place updates", () => {
  const f = compileV2(`int16_t f(int16_t x) {
    /* @casm loc=ax */ int16_t a = x;
    /* @casm loc=cx */ int16_t c = a;
    return (/* @casm order=rtl stage=after-push */ pair(
      (c = (/* @casm form=inc */ (c >> 1) + 1)),
      (a = (/* @casm form=inc */ (a << 1) + 1))));
  }`, { defaultRegDir: "r", externs: [f46Extern("pair",0x400,2)] });
  assert.match(f.asm, /mov(?:\.r)? cx, ax\s+shl ax, 1\s+inc ax\s+push ax\s+sar cx, 1\s+inc cx\s+push cx/, f.asm);
  for (const x of [-32768,-11,0,1,32767]) {
    const r = runX86_16({ bytes:f.bytes, convention:"near-caller",stackArgs:[x&65535],
      externs:[{address:0x400,convention:"near-caller",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)], [((x>>1)+1)&65535,((x<<1)+1)&65535]);
        return 37;
      }}] });
    assert.equal(r.ax,37,f.asm);
  }
});

test("F58b: separate private frame RMW stays before constant wide divisor push", () => {
  const opts = { defaultRegDir:"r" as const, globals:[{name:"scale",address:0x500,type:INT16_TYPE}],
    externs:[f55Callee("divide",0x400,[INT32_TYPE,INT32_TYPE],INT32_TYPE)] };
  const f = compileV2(`int16_t f(int16_t x,int16_t y) {
    /* @casm loc=stack */ int16_t slot = x;
    /* @casm loc=ax */ int16_t a = y;
    a <<= 2;
    slot += a;
    return (int16_t)(/* @casm order=rtl */ divide((int32_t)(a = scale) * slot, 100L));
  }`, opts);
  assert.match(f.asm, /shl ax, 2\s+add \[bp-2\], ax\s+push byte 0\s+push byte 100\s+mov ax, \[1280\]\s+imul word \[bp-2\]/, f.asm);
  for (const [x,y,scale] of [[-12,13,-31],[32767,1,17],[0,0,100]]) {
    const n = ((x+(y<<2))<<16>>16)*scale;
    const r = runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,y&65535],
      dsWords:new Map([[0x500,scale&65535]]),externs:[{address:0x400,convention:"near-callee",stackBytes:8,fn:e=>{
        assert.deepEqual([f56Long(e.readStack16(0),e.readStack16(2)),e.readStack16(4),e.readStack16(6)],[n,100,0]);
        return f56WideReturn(Math.trunc(n/100));
      }}] });
    assert.equal(r.ax,Math.trunc(n/100)&65535,f.asm);
  }
});

test("F58b: stage private sign-extended DX:AX pair before independent CX:SI wide arithmetic", () => {
  const f = compileV2(`int16_t f(int16_t x, int16_t y, int16_t z) {
    /* @casm wide=dx:ax */ int32_t tension = x;
    /* @casm wide=cx:si */ int32_t strength = y;
    {
      /* @casm wide=dx:ax */ int32_t term = z;
      strength += term;
    }
    return (int16_t)(/* @casm order=rtl stage=after-push */ product(strength,tension));
  }`,{defaultRegDir:"r",externs:[f55Callee("product",0x400,[INT32_TYPE,INT32_TYPE],INT32_TYPE)]});
  assert.match(f.asm,/cwd\s+push dx\s+push ax[\s\S]*add(?:\.r)? si, ax\s+adc(?:\.r)? cx, dx\s+push cx\s+push si\s+call 0x400/,f.asm);
  for(const [x,y,z] of [[-32768,32767,32767],[13,-27,-18],[0,-1,1],[32767,-32768,-32768]]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535,y&65535,z&65535],
      externs:[{address:0x400,convention:"near-callee",stackBytes:8,fn:e=>{
        assert.deepEqual([f56Long(e.readStack16(0),e.readStack16(2)),f56Long(e.readStack16(4),e.readStack16(6))],[y+z,x]);
        return f56WideReturn(Math.imul(y+z,x));
      }}]});
    assert.equal(r.ax,Math.imul(y+z,x)&65535,f.asm);
  }
});

// F58e: explicit wrapping sign-mask arithmetic, staged frame clamp, and
// a freshly spilled far return reused across its null test.
test("F58e: signed sign mask uses CWD, preserving AX including INT16_MIN", () => {
  const f = compileV2(`int16_t f(int16_t x) {
    /* @casm loc=ax */ int16_t v = x;
    /* @casm loc=dx */ int16_t sign = v >> 15;
    v ^= sign;
    v = (int16_t)((uint16_t)v - (uint16_t)sign);
    v >>= 2;
    v ^= sign;
    v = (int16_t)((uint16_t)v - (uint16_t)sign);
    return v;
  }`, { defaultRegDir: "r" });
  assert.match(f.asm, /cwd\s+xor\.r ax, dx\s+sub\.r ax, dx\s+sar ax, 2\s+xor\.r ax, dx\s+sub\.r ax, dx/, f.asm);
  // The historical signed absolute-value sequence wraps on -32768.
  for (const x of [-32768, -32767, -9, -4, -1, 0, 1, 4, 9, 32767]) {
    const expected = x === -32768 ? 8192 : Math.trunc(x / 4);
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x & 0xffff] }).ax, expected & 0xffff);
  }
  const ordinary = compileV2("int16_t f(int16_t x) { return x / 4; }", { defaultRegDir: "r" });
  assert.equal(runX86_16({ bytes: ordinary.bytes, convention: "near-caller", stackArgs: [0x8000] }).ax, 0xe000);
});

test("F58e: explicitly hinted register-plus-constant LEA", () => {
  const f = compileV2(`uint16_t f(uint16_t x) {
    /* @casm loc=si */ uint16_t a = x;
    /* @casm loc=dx */ uint16_t b = /* @casm form=lea */ (a + 1);
    return b;
  }`, { defaultRegDir: "r" });
  assert.match(f.asm, /lea dx, \[si\+1\]/, f.asm);
  for (const x of [0, 1, 0x7fff, 0xffff])
    assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x] }).ax, (x + 1) & 0xffff);
});

test("F58e: staged mixed-call pushes precede a private BX frame clamp", () => {
  const mixed = { ...f46Extern("mixed", 0x100, 5, ["ax", "dx"]),
    convention: "near-callee" as const, regArgs: ["ax", "dx", "bx"] as const };
  const f = compileV2(`uint16_t f(int16_t x, int16_t limit, int16_t y) {
    /* @casm loc=bx */ int16_t n = x;
    if (n > limit) n = limit;
    int16_t saved = n;
    return /* @casm order=rtl stage=after-push */ mixed(55, limit, n, 89, y);
  }`, { defaultRegDir: "r", externs: [mixed] });
  assert.match(f.asm, /push word \[bp\+8\]\s+push byte 89\s+mov bx, \[bp\+4\]/, f.asm);
  for (const [x, limit, y] of [[6, 3, 17], [2, 3, 18], [-2, 3, 19]]) {
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [x & 0xffff, limit, y],
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 4, fn: c => {
        assert.deepEqual([c.regs.ax, c.regs.dx, c.regs.bx, c.readStack16(0), c.readStack16(2)],
          [55, limit, Math.min(x, limit) & 0xffff, 89, y]);
        return 77;
      }}] });
    assert.equal(r.ax, 77);
  }
});

test("F58e: spilled far pointer null test preserves offset for argument push", () => {
  const far = makePtrType(UINT8_TYPE, false, "far");
  const f = compileV2(`uint16_t f(void) {
    /* @casm wide=stack */ uint8_t far *p = get();
    if (p != 0) { (/* @casm order=rtl */ consume(p)); }
    return 9;
  }`, { defaultRegDir: "r", externs: [
    { ...f46Extern("get", 0x100, 0), returnType: far },
    { ...f46Extern("consume", 0x200, 1), params: [{ name: "p", type: far }] },
  ] });
  assert.match(f.asm, /or\.r dx, ax\s+je [^\n]+\s+[^\n]+:\s+push word \[bp-2\]\s+push ax/, f.asm);
  for (const [ax, dx] of [[0, 0], [0, 0x1234], [0xabcd, 0], [0x8888, 0x4321]]) {
    let consumed = false;
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller",
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 0, fn: () => ({ ax, dx }) },
        { address: 0x200, convention: "near-caller", stackBytes: 4, fn: c => {
          consumed = true;
          assert.deepEqual([c.readStack16(0), c.readStack16(2)], [ax, dx]);
          return 123;
        }}] });
    assert.equal(consumed, (ax | dx) !== 0);
    assert.equal(r.ax, 9);
  }
});

test("F58e: mixed-call trailing address/word precede duplicated signed byte in AX", () => {
  const ptr = makePtrType(INT16_TYPE);
  const spacing = { ...f46Extern("spacing", 0x100, 10), convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const,
    params: [INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, ptr, ptr,
      INT16_TYPE, INT16_TYPE, INT16_TYPE, ptr].map((type, i) => ({name: "a" + i, type})) };
  for (const indexed of [false, true]) {
    const source = indexed ? "table[index]" : "span_byte";
    const f = compileV2(`int16_t f(int16_t x, int16_t y, int16_t count, int16_t index) {
      /* @casm loc=stack */ int16_t out_a;
      /* @casm loc=stack */ int16_t out_b;
      /* @casm loc=ax */ int16_t span = (int8_t)${source};
      return (/* @casm order=rtl */ spacing(103,count,count,2,&out_a,&out_b,span,span,y,&x));
    }`, { defaultRegDir: "r", globals: [
      { name: "span_byte", address: 0x300, type: INT8_TYPE },
    ], arrays: [{name: "table", address: 0x300, elemType: INT8_TYPE, elemStride: 1, count: 8}], externs: [spacing] });
    assert.match(f.asm, /lea ax, \[bp\+4\]\s+push ax\s+push word \[bp\+6\][\s\S]*mov al, \[[^\n]+\]\s+cbw\s+push ax\s+push ax/, f.asm);
    for (const b of [0, 127, 128, 255]) {
      const r = runX86_16({bytes: f.bytes, convention: "near-caller", stackArgs: [21, 22, 23, 0],
        dsInit: new Map([[0x300, b]]),
        externs: [{address: 0x100, convention: "near-callee", stackBytes: 14, fn: c => {
          const span = (b << 24 >> 24) & 0xffff;
          assert.deepEqual([c.regs.ax, c.regs.dx, c.regs.bx], [103, 23, 23]);
          assert.deepEqual([c.readStack16(0), c.readStack16(6), c.readStack16(8), c.readStack16(10)],
            [2, span, span, 22]);
          assert.equal(c.readStack16(12), (c.regs.bp + 4) & 0xffff);
          return 99;
        }}]});
      assert.equal(r.ax, 99);
    }
  }
});

test("F58e: surface pushes precede ES setup and consume AX before next register arg", () => {
  const rect = { ...f46Extern("rect", 0x200, 9), convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const,
    params: [INT16_TYPE, INT16_TYPE, INT16_TYPE, UINT8_TYPE, INT16_TYPE,
      UINT16_TYPE, UINT16_TYPE, UINT16_TYPE, UINT16_TYPE].map((type,i) => ({name: "a" + i, type})) };
  const globals = [{name: "goff", address: 0x300, type: UINT16_TYPE}, {name: "gseg", address: 0x302, type: UINT16_TYPE},
    ...Array.from({length: 4}, (_, i) => ({name: "g" + i, address: 0x310 + 2*i, type: UINT16_TYPE}))];
  const f = compileV2(`int16_t f(int16_t x,int16_t y,int16_t sprite) {
    if (sprite < 0) return -1;
    /* @casm loc=ax */ int16_t value;
    /* @casm loc=bx */ int16_t record=sprite;
    value=record;
    record <<= 1;
    /* @casm form=dir-r */ record += value;
    record <<= 2;
    record += goff;
    dos_set_es(gseg);
    value=dos_es_load16(record+64);
    value+=y;
    /* @casm loc=dx */ int16_t bottom=value;
    value=x;
    record=dos_es_load16(record+62);
    /* @casm form=dir-r */ record += value;
    /* @casm form=dec */ --value;
    /* @casm form=inc */ ++record;
    /* @casm form=inc */ ++record;
    (/* @casm order=rtl stage=after-push */ rect(value,(/* @casm form=inc */ (y+1)),record,10,bottom,g0,g1,g2,g3));
    return 9;
  }`, {defaultRegDir: "r", globals, externs: [rect]});
  assert.match(f.asm, /push word \[790\]\s+push word \[788\]\s+push word \[786\]\s+push word \[784\]\s+mov bx, \[bp\+8\][\s\S]*mov ax, \[es:bx\+64\]\s+add ax, \[bp\+6\]\s+push ax\s+push byte 10\s+mov ax, \[bp\+4\]/, f.asm);
  for (const [x,y,sprite] of [[2,3,1],[0x7fff,0xffff,2]]) {
    const addr = 0x100 + 12*sprite;
    const r = runX86_16({bytes: f.bytes, convention: "near-caller", stackArgs: [x,y,sprite],
      dsWords: new Map([[0x300,0x100],[0x302,0x5000],[0x310,11],[0x312,12],[0x314,13],[0x316,14]]),
      farSegs: new Map([[0x5000, new Map([[addr+62,15],[addr+63,0],[addr+64,17],[addr+65,0]])]]),
      externs: [{address:0x200, convention:"near-callee", stackBytes:12, fn:c => {
        assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[(x-1)&0xffff,(y+1)&0xffff,(x+17)&0xffff]);
        assert.deepEqual(Array.from({length:6},(_,i)=>c.readStack16(i*2)),
          [10,(y+17)&0xffff,11,12,13,14]);
        return 22;
      }}]});
    assert.equal(r.ax,9);
  }
});

test("F58e: one-word before-push call keeps frame store ahead of register increment", () => {
  const mixed = {...f46Extern("mixed",0x100,4), convention:"near-callee" as const,
      regArgs:["ax","dx","bx"] as const};
  const f = compileV2(`int16_t f(int16_t x,int16_t y,int16_t n) {
    /* @casm loc=ax */ int16_t v=n;
    /* @casm loc=stack */ int16_t saved;
    saved=v;
    (/* @casm order=rtl stage=before-push */ mixed(v,x,(/* @casm form=inc */ (y+1)),7));
    return saved;
  }`,{defaultRegDir:"r",externs:[mixed]});
  assert.match(f.asm, /mov \[bp-2\], ax\s+push byte 7\s+mov bx, \[bp\+6\]\s+inc bx/,f.asm);
  for(const y of [0,0xffff]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[4,y,19],
      externs:[{address:0x100,convention:"near-callee",stackBytes:2,fn:c=>{
        assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx,c.readStack16(0)],[19,4,(y+1)&0xffff,7]);
        return 42;
      }}]});
    assert.equal(r.ax,19);
  }
});

test("F58e: dense low-byte dispatch elides high clear only after unsigned AX guard", () => {
  for (const guarded of [true, false]) {
    const f = compileV2(`int16_t f(int16_t key) {
      /* @casm loc=ax */ int16_t value = key;
      ${guarded ? "if ((uint16_t)value > 77) goto other;" : ""}
      /* @casm loc=al */ uint8_t low = (uint8_t)value;
      low -= 49;
      /* @casm switch=dense form=switch-head pad=nop */
      switch (low) {
        case 0: case 1: case 2: return 1;
        case 17: case 18: return 2;
        case 27: return 3;
        default: goto other;
      }
    other: return 4;
    }`, {defaultRegDir: "r"});
    assert.equal(/sub(?:\.r)? ah, ah/.test(f.asm), !guarded, f.asm);
    assert.match(f.asm, /cmp ax, 27[\s\S]*shl ax, 1\s+xchg ax, bx\s+jmp word \[cs:bx\+word [^\n]+\][\s\S]*nop/, f.asm);
    for (const key of [...Array.from({length:256},(_,i)=>i),0x132,0x14c,0xffff,0x8000]) {
      const low = (key - 49) & 0xff;
      const expected = guarded && key > 77 ? 4 : low <= 2 ? 1 : low === 17 || low === 18 ? 2 : low === 27 ? 3 : 4;
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[key]}).ax,expected);
    }
  }
});

test("F60: a guarded low-byte switch preserves externally reached default labels and AH across branches", () => {
  for (const bypass of [false, true]) {
    const f = compileV2(`int16_t f(int16_t key) {
      /* @casm loc=ax */ int16_t value = key;
      ${bypass ? "if (value == -207) goto byte_dispatch;" : ""}
      /* @casm branch=near */ if (value == 78) goto n;
      if (value <= 78) goto below_n;
      /* @casm branch=near */ goto high;
    below_n:
      /* @casm branch=near */ if (value == 77) goto m;
      if ((uint16_t)value <= 77) goto byte_dispatch;
      /* @casm branch=near */ goto other;
    byte_dispatch:
      /* @casm loc=al */ uint8_t low = (uint8_t)value;
      if ((int8_t)low <= 45) goto small;
      /* @casm branch=near */ goto dispatch;
    small: return 3;
    number: return 1;
    build: return 2;
    load: return 8;
    dispatch:
      low -= 49;
      /* @casm switch=dense form=switch-head pad=nop */
      switch (low) {
        case 0: case 1: case 2: goto number;
        case 17: case 18: goto build;
        case 27: goto load;
        default: goto other;
      }
    high:
      if (value == 99) goto other;
      return 7;
    other: return 4;
    n: return 5;
    m: return 6;
    }`, {defaultRegDir:"r"});
    assert.equal(/sub(?:\.r)? ah, ah/.test(f.asm), bypass, f.asm);
    assert.match(f.asm, /\.sw_tbl_\d+:[\s\S]*\.label_high_\d+:[\s\S]*\.label_other_\d+:/, f.asm);
    for (const key of [...Array.from({length: 256}, (_, i) => i), 0xff31, 0xffff, 0x8000, 0x131]) {
      const signed = (key << 16) >> 16;
      const expected = bypass && key === 0xff31 ? 1 :
        key === 78 ? 5 : key === 77 ? 6 :
        signed > 78 ? (key === 99 ? 4 : 7) :
        key > 77 ? 4 : key <= 45 ? 3 :
        key >= 49 && key <= 51 ? 1 : key === 66 || key === 67 ? 2 : key === 76 ? 8 : 4;
      assert.equal(runX86_16({bytes:f.bytes, convention:"near-caller", stackArgs:[key]}).ax, expected, f.asm);
    }
  }
});

test("F60: identical indexed signed-byte arguments reuse AX only for consecutive identical pushes", () => {
  const sink = {...f46Extern("sink", 0x300, 7), convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const};
  const arrays = ["xpos", "ypos", "height", "other"].map((name, i) =>
    ({name, address: 0x400 + i * 16, elemType: INT8_TYPE, elemStride: 1}));
  for (const equal of [true, false]) {
    const f = compileV2(`int16_t f(int16_t key, int16_t x, int16_t y) {
      /* @casm loc=bx */ int16_t index = key;
      return /* @casm stage=after-push order=rtl */ sink(x,y,9,
        ${equal ? "height" : "other"}[index], height[index], ypos[index]+y, xpos[index]+x);
    }`, {defaultRegDir:"r", arrays, externs:[sink]});
    const loads = f.asm.match(/mov al, \[bx\+1056\]/g) ?? [];
    assert.equal(loads.length, 1, f.asm);
    if (equal) assert.match(f.asm, /mov al, \[bx\+1056\]\s+cbw\s+push ax\s+push ax/, f.asm);
    else assert.match(f.asm, /mov al, \[bx\+1072\]\s+cbw\s+push ax/, f.asm);
    for (const h of [0, 127, 128, 255]) {
      const expected = (h << 24) >> 24;
      const r = runX86_16({bytes:f.bytes, convention:"near-caller", stackArgs:[1, 9, 14],
        dsInit:new Map([[0x401, 0xfe], [0x411, 3], [0x421, h], [0x431, 0x81]]),
        externs:[{address:0x300, convention:"near-callee", stackBytes:8, fn:c => {
          assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[9,14,9]);
          assert.deepEqual([0,2,4,6].map(i=>c.readStack16(i)),
            [(equal ? expected : -127)&65535, expected&65535,17,7]);
          return 23;
        }}]});
      assert.equal(r.ax,23);
    }
  }
});

// Overlay 13 +171C: push independent right-hand words before the
// signed-byte delta; RMW the frame pair, reload it, saturate, then call.
test("F58: RTL four-word wide frame RMW upper saturation diamond", () => {
  const src = `int32_t f(int16_t entry,int16_t count,int16_t flag,int32_t initial,int8_t *p) {
    /* @casm wide=stack */ int32_t total=initial;
    (/* @casm order=rtl stage=after-push */ sink(entry,
      (int16_t)(total=(total+=(int32_t)((int16_t)((uint16_t)(int16_t)*p<<3)))>32767L?32767L:total),
      count,flag));
    return total;
  }`;
  const opts = {defaultRegDir:"r" as const, externs:[{
    ...f46Extern("sink",0x500,4), params:Array.from({length:4},(_,i)=>({name:"p"+i,type:INT16_TYPE})),
  }]};
  const f = compileV2(src,opts);
  assert.match(f.asm,/push word \[bp\+8\]\s+push word \[bp\+6\]\s+mov bx, \[bp\+14\]\s+mov al, \[bx\]\s+cbw\s+shl ax, 3\s+cwd\s+add \[bp-4\], ax\s+adc \[bp-2\], dx\s+mov ax, \[bp-4\]\s+mov dx, \[bp-2\]\s+or\.r dx, dx\s+jl /,f.asm);
  assert.match(f.asm,/jg [^\n]+\s+[^\n]+:\s+cmp ax, 32767\s+jbe [^\n]+\s+[^\n]+:\s+sub\.r dx, dx\s+mov ax, 32767\s+[^\n]+:\s+mov \[bp-4\], ax\s+mov \[bp-2\], dx\s+push ax\s+push word \[bp\+4\]\s+call 0x500/,f.asm);
  // Cover all three signed high-word cases, both low-word comparison
  // outcomes, positive carry and negative borrow across the low word.
  const exercise = (compiled: ReturnType<typeof compileV2>, bound: number) => {
    for (const initial of [-131072,-65537,-65536,-1,0,31743,32759,32767,32768,65535,65536,0x123456]) {
      for (const delta of [-128,-1,0,1,127]) {
        const expected=Math.min(bound,initial+delta*8);
        let calls=0;
        const r=runX86_16({bytes:compiled.bytes,convention:"near-caller",
          stackArgs:[17,29,41,initial&65535,(initial>>>16)&65535,0x2222],
          dsInit:new Map([[0x2222,delta&255],[0x22b1,delta&255]]),
          dsWords:new Map([[0x8542,0x2222]]),
          externs:[{address:0x500,convention:"near-caller",stackBytes:8,fn:c=>{
            calls++;
            assert.deepEqual([0,2,4,6].map(o=>c.readStack16(o)),[17,expected&65535,29,41],compiled.asm);
            return 0xfeed;
          }}]});
        assert.equal(calls,1);
        assert.equal((r.dx<<16)|r.ax,expected,compiled.asm);
      }
    }
  };
  exercise(f,32767);
  // The overlay's exact frame offsets and its captured left argument.
  const frameSrc=src.replace("int16_t entry,int16_t count,int16_t flag",
    "int16_t e,int16_t c,int16_t fl").replace("/* @casm wide=stack */",
    "int16_t entry=e; int16_t count=c; int16_t flag=fl; /* @casm wide=stack */")
    .replace("*p<<3","((int8_t *)(uintptr_t)selected)[143]<<3");
  const frame=compileV2(frameSrc,{...opts,
    globals:[{name:"selected",address:0x8542,type:UINT16_TYPE}],
    externalFrame:{localBytes:0x42,pinnedLocals:new Map([
      ["entry",{bpOffset:-0x3c,width:2 as const}],
      ["count",{bpOffset:-0x3e,width:2 as const}],
      ["flag",{bpOffset:-0x42,width:2 as const}],
      ["total",{bpOffset:-0x18,width:2 as const,bytes:4}],
    ])},
  });
  // Exact bytes from overlay 13, excluding the address-dependent CALL.
  assert.ok(Buffer.from(frame.bytes).includes(Buffer.from(
    "ff76beff76c28b1e42858a878f0098c1e003990146e81156ea8b46e88b56ea0bd27c0c7f053dff7f76052bd2b8ff7f8946e88956ea50ff76c4","hex")),frame.asm);
  exercise(frame,32767);
  // A different limit and the absence of an explicit RTL hint must not
  // activate this specialized layout. Check the original lowering too.
  const other=compileV2(src.replaceAll("32767L","32766L"),opts);
  assert.doesNotMatch(other.asm,/or\.r dx, dx\s+jl /);
  exercise(other,32766);
  const unordered=compileV2(src.replace("/* @casm order=rtl stage=after-push */ ",""),opts);
  assert.doesNotMatch(unordered.asm,/or\.r dx, dx\s+jl /);
  exercise(unordered,32767);
});

test("F58c: RTL outer constants precede nested register/index setup", () => {
  const opts = { defaultRegDir: "r" as const, externs: [
    {...f46Extern("inner", 0x100, 2), regArgs: ["ax", "dx"] as const, convention: "near-callee" as const},
    f55Callee("outer", 0x200, [INT16_TYPE, INT16_TYPE]),
    f55Callee("wide_inner", 0x300, [INT32_TYPE], INT32_TYPE),
    f55Callee("wide_outer", 0x400, [INT32_TYPE, INT32_TYPE], INT32_TYPE),
  ] };
  const f = compileV2(`int16_t f(int16_t arg) {
    /* @casm loc=ax */ int16_t tile = arg;
    /* @casm loc=dx */ int16_t y = tile;
    y -= 20;
    /* @casm form=dir-r */ tile = y;
    /* @casm loc=stack */ int16_t result;
    return /* @casm order=rtl stage=before-push */ outer(result = inner(tile,y),14);
  }`, opts);
  assert.match(f.asm, /push byte 14\s+mov ax, \[bp\+4\]\s+mov(?:\.r)? dx, ax\s+sub dx, (?:byte )?20\s+mov(?:\.r)? ax, dx\s+call 0x100/, f.asm);
  for (const arg of [0, 20, 0xffff]) runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[arg],externs:[
    {address:0x100,convention:"near-callee",stackBytes:0,fn:e=>{
      assert.deepEqual([e.regs.ax,e.regs.dx],[(arg-20)&65535,(arg-20)&65535]); return 11;
    }}, {address:0x200,convention:"near-callee",stackBytes:4,fn:e=>{
      assert.deepEqual([e.readStack16(0),e.readStack16(2)],[11,14]);return 3;
    }}]});
  const w = compileV2(`int32_t f(int32_t *p,int16_t n) {
    /* @casm loc=di */ int16_t off=n;
    off <<= 2;
    /* @casm loc=bx */ int32_t *base=p;
    return /* @casm order=rtl stage=after-push */ wide_outer(
      (/* @casm order=rtl stage=after-push */ wide_inner(*(int32_t*)((uint8_t*)base + off + 4))),100L);
  }`,opts);
  assert.match(w.asm,/push byte 0\s+push byte 100\s+mov di, \[bp\+6\]\s+shl di, 2\s+mov bx, \[bp\+4\]\s+push word \[bx\+di\+6\]\s+push word \[bx\+di\+4\]/,w.asm);
  for(const n of [0,1,2]) {
    const r=runX86_16({bytes:w.bytes,convention:"near-caller",stackArgs:[0x500,n],
      dsWords:new Map([[0x504+n*4,0xabcd],[0x506+n*4,0x1234]]),externs:[
      {address:0x300,convention:"near-callee",stackBytes:4,fn:e=>{
        assert.deepEqual([e.readStack16(0),e.readStack16(2)],[0xabcd,0x1234]);return f56WideReturn(500);
      }},{address:0x400,convention:"near-callee",stackBytes:8,fn:e=>{
        assert.deepEqual([0,2,4,6].map(k=>e.readStack16(k)),[500,0,100,0]);return f56WideReturn(5);
      }}]});
    assert.deepEqual([r.ax,r.dx],[5,0]);
  }
});

test("F58c: far offset push uses SI directly", () => {
  const f=compileV2(`int16_t f(uint8_t *p) {
    /* @casm loc=si */ uint8_t *name=p;
    name += 12;
    return /* @casm order=rtl stage=before-push */ display(1,(uint8_t far*)name);
  }`,{defaultRegDir:"r",externs:[f55Callee("display",0x100,[INT16_TYPE,makePtrType(UINT8_TYPE,false,"far")])]});
  assert.match(f.asm,/add si, (?:byte )?12\s+push ds\s+push si\s+push byte 1/,f.asm);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x500],externs:[
    {address:0x100,convention:"near-callee",stackBytes:6,fn:e=>{
      assert.deepEqual([0,2,4].map(k=>e.readStack16(k)),[1,0x50c,0x2000]);return 17;
    }}]});
  assert.equal(r.ax,17);
});

test("F58c: signed word division by two rounds toward zero", () => {
  const f=compileV2(`int16_t f(int16_t x) { return /* @casm form=shift */ x / 2; }`,{defaultRegDir:"r"});
  assert.match(f.asm,/cwd\s+sub(?:\.r)? ax, dx\s+sar ax, 1/,f.asm);
  for(const x of [-32768,-32767,-3,-2,-1,0,1,2,3,32767])
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535]}).ax,Math.trunc(x/2)&65535);
});

test("F58c: typed wide stack array writes and reads both words", () => {
  const layout = localLayout("fixture", ["int16_t guard", "int32_t values[3]", "uint32_t more[2]"], [], [], true);
  assert.equal(layout.bytes, 22);
  assert.deepEqual(layout.arrays.get("values"), {name:"values",type:"int32",elementSize:4,count:3,bpOffset:-14});
  assert.throws(()=>localLayout("fixture",["int32_t values[3]"],[]),/stack-array/);
  const f=compileV2(`int32_t f(int16_t i,int32_t x) {
    int32_t values[3]; values[i]=x; values[i]+=17L; return values[i];
  }`,{defaultRegDir:"r"});
  for(const i of [0,1,2]) for(const x of [0,65535,-1,0x7ffeffff]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[i,x&65535,(x>>>16)&65535]});
    assert.equal((r.dx<<16)|r.ax,(x+17)|0,f.asm);
  }
});

test("F58c: word INC realizes a byte increment without reading a defined high lane", () => {
  const src = `void f(uint8_t *p, int16_t i) {
    /* @casm loc=bx */ uint8_t *base=p;
    /* @casm loc=si */ int16_t off=i;
    /* @casm loc=al */ uint8_t price=*(base+off+4);
    /* @casm form=wide-inc */ ++price;
    *(base+off+4)=price;
  }`;
  const opts = {defaultRegDir:"r" as const};
  const f=compileV2(src,opts);
  assert.match(f.asm,/mov al, \[bx\+si\+4\]\s+inc ax\s+mov \[bx\+si\+4\], al/,f.asm);
  assert.throws(()=>compileV2(src,{...opts,preserveLegacyBodyEncoding:true}));
  // The high input byte is immaterial, even when it wraps on carry out
  // of the low byte. Adjacent memory must not change.
  for(const high of [0,0x7f00,0xff00]) for(let low=0;low<256;low++) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{ax:high},stackArgs:[0x500,2],
      dsInit:new Map([[0x505,0x12],[0x506,low],[0x507,0x34]])});
    assert.deepEqual([...r.ds.slice(0x505,0x508)],[0x12,(low+1)&255,0x34]);
  }
  // Word INC flags cannot answer a byte zero test.
  assert.throws(()=>compileV2(src.replace("*(base+off+4)=price;", "if (/* @casm flags=reuse */ price == 0) *(base+off+4)=price;"),opts),/FLAGS/);
});

test("F58d: last RTL far stack read and deferred register read can release explicit ES", () => {
  const f = compileV2(`uint16_t f(uint16_t __far *p, uint16_t seg, uint16_t off) {
    /* @casm loc=bx */ uint16_t record = (uint16_t)(uint32_t)p;
    /* @casm loc=si */ uint16_t frames = off;
    dos_set_es(seg);
    return /* @casm order=rtl */ sink(7, ((uint16_t __far *)casm_make32((uint16_t)((uint32_t)p >> 16), record))[2],
      ((uint16_t __far *)casm_make32((uint16_t)((uint32_t)p >> 16), record))[0], dos_es_load16(frames));
  }`, { defaultRegDir: "r", externs: [{
    name: "sink", asmTarget: "0x0100", convention: "far-callee", sameSegmentFar: true,
    regArgs: ["ax", "dx"], params: ["frame", "x", "y", "resource"].map(name=>({name,type:UINT16_TYPE})),
    returnType: UINT16_TYPE,
  }] });
  assert.match(f.asm, /push word \[es:si\][\s\S]*mov es, \[bp\+6\]\n  push word \[es:bx\][\s\S]*mov dx, \[es:bx\+4\]/, f.asm);
  assert.doesNotMatch(f.asm, /push es|pop es/, f.asm);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400, 0x5000, 0x6000, 0x700],
    farSegs: new Map([[0x5000,new Map([[0x400,21],[0x404,42]])],[0x6000,new Map([[0x700,63]])]]),
    externs: [{address:0x100, convention:"far-callee", stackBytes:4, fn:c=>{
      assert.equal(c.regs.ax,7); assert.equal(c.regs.dx,42);
      assert.deepEqual([c.readStack16(0),c.readStack16(2)],[21,63]);
      return 126;
    }}],
  }).ax,126);
});

test("F58d: caller-cleaned nested index streams buffer and radix before the index call", () => {
  const table = { name: "table", address: 0x300, elemType: UINT32_TYPE, elemStride: 4 };
  const nearBytePtr = makePtrType(UINT8_TYPE,false,"near");
  for (const [delta, pinArg, pinResult] of [[6,"loc=cx",""],[3,"","loc=bx"]] as const) {
    const f = compileV2(`uint16_t f(uint16_t x) {
      uint8_t buf[16];
      /* @casm loc=stack */ uint16_t index;
      uint16_t result = /* @casm order=rtl */ sink(table[(index =
        (/* @casm stage=after-push ${pinResult} */ inner(/* @casm ${pinArg || "loc=ax"} */ (x+${delta}))))], buf, 10);
      return result + index;
    }`, { defaultRegDir:"r", arrays:[table], externs:[
      {name:"inner",asmTarget:"0x0100",convention:"far-caller",sameSegmentFar:true,
        params:[{name:"x",type:UINT16_TYPE}],returnType:UINT16_TYPE},
      {name:"sink",asmTarget:"0x0200",convention:"far-caller",sameSegmentFar:true,
        params:[{name:"v",type:UINT32_TYPE},{name:"buf",type:nearBytePtr},{name:"radix",type:UINT16_TYPE}],returnType:UINT16_TYPE},
    ] });
    assert.match(f.asm,/push byte 10\n  lea ax, \[bp-16\]\n  push ax[\s\S]*call 0x0100[\s\S]*add sp, (?:byte )?2[\s\S]*push word \[bx[^\]]+\]\n  push word \[bx[^\]]+\][\s\S]*call 0x0200/,f.asm);
    assert.match(f.asm,delta===6?/mov cx, \[bp\+4\]\n  add cx, (?:byte )?6\n  push cx/:/mov\.r bx, ax\n  mov \[bp-18\], bx/,f.asm);
    const result = runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[20],
      dsWords:new Map([[0x308,0x1234],[0x30a,0xabcd]]),externs:[
        {address:0x100,convention:"far-caller",stackBytes:2,fn:c=>{assert.equal(c.readStack16(0),20+delta);return 2;}},
        {address:0x200,convention:"far-caller",stackBytes:8,fn:c=>{
          assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4),c.readStack16(6)],[0x1234,0xabcd,c.regs.bp-16,10]);return 33;
        }},
      ]});
    assert.equal(result.ax,35);
  }
});

test("F58d: private global snapshots become outgoing pushes before memory writes", () => {
  const f = compileV2(`uint16_t f(uint16_t x) {
    uint16_t a = g1;
    uint16_t b = g0;
    g1 = x;
    g0 = x + 1;
    return /* @casm order=rtl */ sink(x,b,a);
  }`, {defaultRegDir:"r", globals:[{name:"g0",address:0x300,type:UINT16_TYPE},{name:"g1",address:0x302,type:UINT16_TYPE}],
    externs:[{name:"sink",asmTarget:"0x100",convention:"near-caller",params:["x","b","a"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}]});
  assert.match(f.asm,/push word \[770\]\n  push word \[768\][\s\S]*mov \[770\],[\s\S]*mov \[768\],[\s\S]*call 0x100/,f.asm);
  const r = runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[13],dsWords:new Map([[0x300,21],[0x302,42]]),
    externs:[{address:0x100,convention:"near-caller",stackBytes:6,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)],[13,21,42]);
      assert.equal(c.readDs16(0x300),14); assert.equal(c.readDs16(0x302),13);return 63;
    }}]});
  assert.equal(r.ax,63);
});

test("F58d: explicitly staged mixed call places frame pushes before carry materialization", () => {
  const f = compileV2(`uint16_t f(uint16_t x, uint16_t __far *p) {
    return /* @casm order=rtl stage=after-push */ sink(x,(uint16_t)(g<1),p);
  }`, {defaultRegDir:"r", globals:[{name:"g",address:0x300,type:UINT16_TYPE}],externs:[
    {name:"sink",asmTarget:"0x100",convention:"near-callee",regArgs:["ax","dx"],
      params:[{name:"x",type:UINT16_TYPE},{name:"b",type:UINT16_TYPE},{name:"p",type:makePtrType(UINT16_TYPE,false,"far")}],returnType:UINT16_TYPE}
  ]});
  assert.match(f.asm,/push word \[bp\+8\]\n  push word \[bp\+6\]\n  cmp word \[768\], (?:byte )?1\n  sbb\.r dx, dx\n  neg dx/,f.asm);
  for(const g of [0,1,0x8000,0xffff]) {
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[9,0x400,0x5000],dsWords:new Map([[0x300,g]]),
      externs:[{address:0x100,convention:"near-callee",stackBytes:4,fn:c=>{
        assert.equal(c.regs.ax,9); assert.equal(c.regs.dx,g===0?1:0);
        assert.deepEqual([c.readStack16(0),c.readStack16(2)],[0x400,0x5000]);return c.regs.dx;
      }}]}).ax,g===0?1:0);
  }
});

test("F58d: independent BX address is set before AX/DX frame loads after outgoing pushes", () => {
  const f = compileV2(`uint16_t f(uint16_t x, uint16_t y, uint16_t z) {
    return /* @casm order=rtl stage=after-push form=lea */ sink(x,y,&surface,z);
  }`, {defaultRegDir:"r", globals:[{name:"surface",address:0x300,type:UINT16_TYPE}],externs:[
    {name:"sink",asmTarget:"0x100",convention:"far-callee",sameSegmentFar:true,regArgs:["ax","dx","bx"],
      params:[{name:"x",type:UINT16_TYPE},{name:"y",type:UINT16_TYPE},{name:"s",type:makePtrType(UINT16_TYPE,false,"near")},{name:"z",type:UINT16_TYPE}],returnType:UINT16_TYPE}
  ]});
  assert.match(f.asm,/push word \[bp\+8\]\n  lea bx, \[768\]\n  mov ax, \[bp\+4\]\n  mov dx, \[bp\+6\]/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[11,22,33],externs:[
    {address:0x100,convention:"far-callee",stackBytes:2,fn:c=>{
      assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx,c.readStack16(0)],[11,22,0x300,33]);return 66;
    }}]}).ax,66);
});

test("F58d: staged caller arguments push independent words before LES", () => {
  const f = compileV2(`uint16_t f(uint16_t __far *p, uint16_t q) {
    /* @casm loc=bx */ uint16_t off = (uint16_t)(uint32_t)p;
    dos_set_es((uint16_t)((uint32_t)p >> 16));
    return /* @casm order=rtl stage=after-push */ sink(dos_es_load16(off),dos_es_load16(off+2),q,7);
  }`, {defaultRegDir:"r", externs:[{name:"sink",asmTarget:"0x100",convention:"far-caller",sameSegmentFar:true,
    params:["a","b","q","r"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}]});
  assert.match(f.asm,/push byte 7\n  push word \[bp\+8\]\n  les bx, \[bp\+4\]\n  push word \[es:bx\+2\]\n  push word \[es:bx\]/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,77],
    farSegs:new Map([[0x5000,new Map([[0x400,11],[0x402,22]])]]),externs:[
      {address:0x100,convention:"far-caller",stackBytes:8,fn:c=>{
        assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4),c.readStack16(6)],[11,22,77,7]);return 117;
      }}]}).ax,117);
});

test("F58d: staged LES follows DS and register-pair pushes with private save", () => {
  const opts = {defaultRegDir:"r" as const, globals:[{name:"g",address:0x300,type:UINT16_TYPE}],
    externs:[{name:"sink",asmTarget:"0x100",convention:"near-callee" as const,
      params:["a","b","x","y"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}]};
  const f = compileV2(`uint16_t f(uint16_t __far *p, uint16_t x, uint16_t y) {
    /* @casm loc=ax */ uint16_t a = x;
    /* @casm loc=dx */ uint16_t b = y;
    /* @casm loc=bx */ uint16_t off = (uint16_t)(uint32_t)p;
    dos_set_es((uint16_t)((uint32_t)p>>16));
    /* @casm loc=stack */ uint16_t savedA = a;
    /* @casm loc=stack */ uint16_t savedB = b;
    uint16_t r = /* @casm order=rtl stage=after-push */ sink(dos_es_load16(off),dos_es_load16(off+2),a,b);
    return r+savedA+savedB;
  }`,opts);
  assert.match(f.asm,/push dx\n  push ax\n  les bx, \[bp\+4\]\n  push word \[es:bx\+2\]\n  push word \[es:bx\][\s\S]*mov \[bp-\d+\], ax[\s\S]*mov \[bp-\d+\], dx/,f.asm);
  const farSegs = new Map([[0x5000,new Map([[0x400,11],[0x402,22]])]]);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,33,44],farSegs,
    externs:[{address:0x100,convention:"near-callee",stackBytes:8,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4),c.readStack16(6)],[11,22,33,44]);return 55;
    }}]}).ax,132);
  const g = compileV2(`uint16_t f(uint16_t __far *p) {
    /* @casm loc=bx */ uint16_t off = (uint16_t)(uint32_t)p;
    dos_set_es((uint16_t)((uint32_t)p>>16));
    return /* @casm order=rtl stage=after-push */ sink(dos_es_load16(off),dos_es_load16(off+2),0x300,dos_get_ds());
  }`,opts);
  assert.match(g.asm,/push ds\n  push (?:word )?768\n  les bx, \[bp\+4\]\n  push word \[es:bx\+2\]\n  push word \[es:bx\]/,g.asm);
  assert.equal(runX86_16({bytes:g.bytes,convention:"near-caller",stackArgs:[0x400,0x5000],farSegs,
    externs:[{address:0x100,convention:"near-callee",stackBytes:8,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)],[11,22,0x300]);return 33;
    }}]}).ax,33);
});

test("F58d: nested caller-cleaned field arithmetic streams trailing globals before its producer", () => {
  const f = compileV2(`int16_t f(int16_t __far *p, int16_t x) {
    return /* @casm order=rtl stage=after-push */ sink(p[4]+x,
      ((/* @casm order=rtl stage=after-push */ inner(p[0],p[1]))+p[2])*p[3],g0,g1);
  }`, {defaultRegDir:"r",globals:[{name:"g0",address:0x300,type:UINT16_TYPE},{name:"g1",address:0x302,type:UINT16_TYPE}],externs:[
    {name:"inner",asmTarget:"0x100",convention:"near-caller",params:["a","b"].map(name=>({name,type:INT16_TYPE})),returnType:INT16_TYPE},
    {name:"sink",asmTarget:"0x200",convention:"near-callee",regArgs:["ax"],
      params:["x","h","g0","g1"].map(name=>({name,type:INT16_TYPE})),returnType:INT16_TYPE}
  ]});
  assert.match(f.asm,/push word \[770\]\n  push word \[768\][\s\S]*call 0x100[\s\S]*add sp, 4[\s\S]*push ax[\s\S]*\[es:bx\+8\][\s\S]*call 0x200/,f.asm);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,9],dsWords:new Map([[0x300,21],[0x302,42]]),
    farSegs:new Map([[0x5000,new Map([[0x400,4],[0x402,6],[0x404,5],[0x406,3],[0x408,7]])]]),externs:[
      {address:0x100,convention:"near-caller",stackBytes:4,fn:c=>{assert.deepEqual([c.readStack16(0),c.readStack16(2)],[4,6]);return 10;}},
      {address:0x200,convention:"near-callee",stackBytes:6,fn:c=>{
        assert.equal(c.regs.ax,16);assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)],[45,21,42]);return 54;
      }}]});
  assert.equal(r.ax,54);
});

test("F58d: typed far stack fields share one saved ES scope and restore it for register geometry", () => {
  const f=compileV2(`/* @casm frame=bp save=si */ uint16_t f(uint16_t off,uint16_t seg,uint8_t __far *p,int16_t x,int16_t y,int16_t w,int16_t span) {
    /* @casm loc=bx */ uint16_t record=off;
    dos_set_es(seg);
    /* @casm loc=ax */ int16_t h=span;
    return /* @casm order=rtl stage=after-push */ sink(
      /* @casm form=dec */ (x-1), /* @casm form=dec */ (dos_es_load16(record)+y-1),
      /* @casm form=inc */ ((/* @casm form=inc loc=bx */ (w+1))+1),
      0,0,p[7],p[6],((uint16_t __far *)p)[2],((uint16_t __far *)p)[1],((uint16_t __far *)p)[0],h);
  }`,{defaultRegDir:"r",externs:[{name:"sink",asmTarget:"0x100",convention:"near-callee",regArgs:["ax","dx","bx"],
    params:["x","y","w","m","v","c1","c0","f2","f1","f0","h"].map(name=>({name,type:name.startsWith("c")?UINT8_TYPE:UINT16_TYPE})),returnType:UINT16_TYPE}]});
  assert.match(f.asm,/mov ax, es\n  les si, \[bp\+8\]\n  push word \[es:si\]\n  push word \[es:si\+2\]\n  push word \[es:si\+4\]\n  mov cl, \[es:si\+6\]\n  push cx\n  mov cl, \[es:si\+7\]\n  push cx\n  push byte 0\n  push byte 0\n  mov es, ax\n  mov dx, \[es:bx\]/,f.asm);
  assert.doesNotMatch(f.asm,/push es|pop es/);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,0x700,0x6000,20,30,40,50],
    farSegs:new Map([[0x5000,new Map([[0x400,11]])],[0x6000,new Map([[0x700,12],[0x702,13],[0x704,14],[0x706,15],[0x707,16]])]]),
    externs:[{address:0x100,convention:"near-callee",stackBytes:16,fn:c=>{
      assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[19,40,42]);
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4)&255,c.readStack16(6)&255,c.readStack16(8),c.readStack16(10),c.readStack16(12),c.readStack16(14)],[0,0,16,15,14,13,12,50]);return 123;
    }}]}).ax,123);
});

test("F58d: staged BX LEA follows its ES field read but precedes independent DX setup", () => {
  const f=compileV2(`uint16_t f(uint16_t __far *p,uint16_t x) {
    return /* @casm order=rtl stage=after-push form=lea */ sink(p[2],x,&surface,p[0]);
  }`,{defaultRegDir:"r",globals:[{name:"surface",address:0x300,type:UINT16_TYPE}],externs:[
    {name:"sink",asmTarget:"0x100",convention:"far-callee",sameSegmentFar:true,regArgs:["ax","dx","bx"],
      params:[{name:"a",type:UINT16_TYPE},{name:"x",type:UINT16_TYPE},{name:"s",type:makePtrType(UINT16_TYPE,false,"near")},{name:"z",type:UINT16_TYPE}],returnType:UINT16_TYPE}
  ]});
  assert.match(f.asm,/mov ax, \[es:bx\+4\]\n  lea bx, \[768\]\n  mov dx, \[bp\+8\]/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,22],farSegs:new Map([[0x5000,new Map([[0x400,11],[0x404,33]])]]),
    externs:[{address:0x100,convention:"far-callee",stackBytes:2,fn:c=>{
      assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx,c.readStack16(0)],[33,22,0x300,11]);return 66;
    }}]}).ax,66);
});

test("F58d: staged global surface pushes precede the resident ES transfer", () => {
  const f=compileV2(`uint16_t f(uint16_t off,uint16_t seg,int16_t x,int16_t y) {
    /* @casm loc=ax */ uint16_t work=off;
    /* @casm loc=dx */ uint16_t other=seg;
    dos_set_es(other);
    /* @casm loc=bx */ uint16_t view=work;
    /* @casm loc=ax */ int16_t top=dos_es_load16(view);
    top+=y;
    /* @casm loc=cx */ int16_t aux=top;
    work=x;
    view=work;
    view+=16;
    /* @casm form=dec */ --work;
    other=aux;
    /* @casm form=dec */ --other;
    return /* @casm order=rtl stage=after-push */ sink(work,other,view,15,top+16,g0,g1);
  }`,{defaultRegDir:"r",globals:[{name:"g0",address:0x300,type:UINT16_TYPE},{name:"g1",address:0x302,type:UINT16_TYPE}],externs:[
    {name:"sink",asmTarget:"0x100",convention:"far-callee",sameSegmentFar:true,regArgs:["ax","dx","bx"],
      params:["x","y","w","c","h","g0","g1"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}
  ]});
  assert.match(f.asm,/push word \[770\]\n  push word \[768\]\n  mov es, dx\n  mov\.r bx, ax/,f.asm);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000,33,44],farSegs:new Map([[0x5000,new Map([[0x400,11]])]]),dsWords:new Map([[0x300,21],[0x302,42]]),
    externs:[{address:0x100,convention:"far-callee",stackBytes:8,fn:c=>{
      assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[32,54,49]);
      assert.deepEqual([c.readStack16(0),c.readStack16(2),c.readStack16(4),c.readStack16(6)],[15,71,21,42]);return 66;
    }}]}).ax,66);
});

// Explicit stack snapshots retain source evaluation order, even through a
// nested call. A consecutive sequence of private pops read in ABI order
// becomes the call's existing outgoing argument words, never a second push.
test("F59: staged word snapshots feed a typed mixed call, including byte slots", () => {
  for (const convention of ["near-callee", "near-caller"] as const) {
    const regArgs = convention === "near-callee" ? ["ax"] as const : [];
    const f = compileV2(`uint16_t f(uint16_t p, uint16_t seg) {
      /* @casm loc=bx */ uint16_t view = p;
      dos_set_es(seg);
      dos_stack_push16(g);
      dos_stack_push16(dos_es_load16(view+2));
      /* @casm loc=ax */ uint16_t height = inner();
      dos_stack_push16(0);
      dos_stack_push16(height);
      ${convention === "near-caller" ? "dos_stack_push16(77);" : ""}
      ${convention === "near-caller" ? "uint16_t x = dos_stack_pop16();" : ""}
      uint8_t low = (uint8_t)dos_stack_pop16();
      uint16_t zero = dos_stack_pop16();
      uint16_t field = dos_stack_pop16();
      uint16_t global = dos_stack_pop16();
      return /* @casm stage=after-push */ sink(${convention === "near-caller" ? "x" : "77"},low,zero,field,global);
    }`, {
      defaultRegDir:"r",
      globals:[{name:"g",address:0x300,type:UINT16_TYPE}],
      externs:[
        {name:"inner",asmTarget:"0x100",convention:"near-caller",params:[],returnType:UINT16_TYPE},
        {name:"sink",asmTarget:"0x200",convention,regArgs:[...regArgs],
          params:[{name:"x",type:UINT16_TYPE},{name:"low",type:UINT8_TYPE},
            ...["zero","field","global"].map(name=>({name,type:UINT16_TYPE}))],returnType:UINT16_TYPE}
      ],
    });
    assert.match(f.asm,/push word \[768\]\n  push word \[es:bx\+2\]\n  call 0x100\n  push byte 0\n  push ax/,f.asm);
    assert.doesNotMatch(f.asm,/pop (ax|dx|cx|bx)/,f.asm);
    const r = runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x400,0x5000],
      dsWords:new Map([[0x300,0x1234]]),farSegs:new Map([[0x5000,new Map([[0x402,0xcd],[0x403,0xab]])]]),
      externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:()=>0x9a56},
        {address:0x200,convention,stackBytes:convention==="near-callee"?8:10,fn:c=>{
          const offset=convention==="near-callee"?0:2;
          assert.equal(offset?c.readStack16(0):c.regs.ax,77);
          assert.deepEqual([c.readStack16(offset)&255,c.readStack16(offset+2),
            c.readStack16(offset+4),c.readStack16(offset+6)],[0x56,0,0xabcd,0x1234]);
          return 123;
        }}]});
    assert.equal(r.ax,123);
  }
});

test("F59: permuted or reused popped words retain the ordinary call lowering", () => {
  for (const reuse of [false,true]) {
    const f=compileV2(`uint16_t f(uint16_t x) {
      dos_stack_push16(x);
      dos_stack_push16(19);
      uint16_t a=dos_stack_pop16();
      uint16_t b=dos_stack_pop16();
      ${reuse ? "return (/* @casm stage=after-push */ sink(a,b))+a;" :
        "return /* @casm stage=after-push */ sink(b,a);"}
    }`,{defaultRegDir:"r",externs:[{name:"sink",asmTarget:"0x100",convention:"near-callee",
      params:["a","b"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}]});
    assert.match(f.asm,/pop (ax|dx|cx|bx|si|di)/,f.asm);
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[41],externs:[
      {address:0x100,convention:"near-callee",stackBytes:4,fn:c=>{
        assert.deepEqual([c.readStack16(0),c.readStack16(2)],reuse?[19,41]:[41,19]);return 100;
      }}]});
    assert.equal(r.ax,reuse?119:100);
  }
});

test("F59: pre-pushed call remains fixed when its result is another call argument", () => {
  const f=compileV2(`uint16_t f(uint16_t x) {
    dos_stack_push16(x);
    dos_stack_push16(19);
    uint16_t a=dos_stack_pop16();
    uint16_t b=dos_stack_pop16();
    return /* @casm order=rtl */ outer(
      /* @casm stage=after-push */ sink(a,b), 11);
  }`,{defaultRegDir:"r",externs:[
    {name:"sink",asmTarget:"0x100",convention:"near-callee",
      params:["a","b"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE},
    {name:"outer",asmTarget:"0x200",convention:"near-callee",
      params:["a","b"].map(name=>({name,type:UINT16_TYPE})),returnType:UINT16_TYPE}
  ]});
  assert.match(f.asm,/push word \[bp\+4\]\n  push byte 19\n  call 0x100[\s\S]*push byte 11[\s\S]*call 0x200/,f.asm);
  const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[41],externs:[
    {address:0x100,convention:"near-callee",stackBytes:4,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2)],[19,41]);return 60;
    }},
    {address:0x200,convention:"near-callee",stackBytes:4,fn:c=>{
      assert.deepEqual([c.readStack16(0),c.readStack16(2)],[60,11]);return 71;
    }}]});
  assert.equal(r.ax,71);
});

test("F59a: explicit BX address precedes independent DX immediate in staged mixed call", () => {
  const sink = { ...f46Extern("sink", 0x100, 4), convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const,
    params: [INT16_TYPE, INT16_TYPE, makePtrType(INT16_TYPE), INT16_TYPE]
      .map((type, i) => ({ name: "a" + i, type })) };
  const opts = { defaultRegDir: "r" as const, externs: [sink],
    globals: [{ name: "surface", address: 0x300, type: INT16_TYPE }] };
  const src = `int16_t f(int16_t x, int16_t y) {
    return /* @casm order=rtl stage=after-push */ sink(x, 194, (/* @casm form=lea */ &surface), y);
  }`;
  const f = compileV2(src, opts);
  assert.match(f.asm, /lea bx, \[768\]\s+mov dx, 194\s+call 0x100/, f.asm);
  const ordinary = compileV2(src.replace("(/* @casm form=lea */ &surface)", "&surface"), opts);
  assert.doesNotMatch(ordinary.asm, /lea bx, \[768\]\s+mov dx, 194/);
  for (const compiled of [f, ordinary]) for (const [x,y] of [[5,9],[0xffff,0x8000]]) {
    const r = runX86_16({ bytes: compiled.bytes, convention: "near-caller", stackArgs: [x,y],
      externs: [{ address: 0x100, convention: "near-callee", stackBytes: 2, fn: c => {
        assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx,c.readStack16(0)], [x,194,0x300,y]);
        return 42;
      } }] });
    assert.equal(r.ax, 42);
  }
});

test("F59a: snapshot of shifted CX reuses AX after consuming clamp limit", () => {
  const opts = { defaultRegDir: "r" as const, externs: [f46Extern("clamp", 0x100, 3)] };
  const src = `int16_t f(int16_t w, int16_t x) {
    /* @casm loc=ax */ int16_t value = w;
    /* @casm loc=cx */ int16_t half = value;
    value -= 320;
    value = -value;
    int16_t limit = value;
    /* @casm loc=ax */ int16_t keep = half;
    /* @casm loc=di */ int16_t saved = keep;
    half >>= 1;
    /* @casm loc=dx */ int16_t center = /* @casm form=imul */ x * 24;
    center += 212;
    int16_t result = /* @casm order=rtl stage=after-push */ clamp(/* @casm form=dir-r */ (center -= half), 200, limit);
    return result + saved;
  }`;
  const f = compileV2(src, opts);
  assert.match(f.asm, /neg ax\s+push ax\s+push (?:word )?200\s+mov(?:\.r)? ax, cx\s+sar cx, 1[\s\S]*push dx\s+mov(?:\.r)? di, ax\s+call 0x100/, f.asm);
  for (const [w,x] of [[0,0],[100,5],[319,-2],[32767,15],[-32768,1]]) {
    const signed = (v: number) => (v << 16) >> 16;
    const limit = signed(320-w), center = signed(x*24+212-(w>>1));
    const result = Math.max(200,Math.min(limit,center));
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [w&65535,x&65535],
      externs: [{ address: 0x100, convention: "near-caller", stackBytes: 6, fn: c => {
        assert.deepEqual([0,2,4].map(k=>signed(c.readStack16(k))), [center,200,limit]);
        assert.equal(c.regs.di,w&65535);
        return result&65535;
      } }] });
    assert.equal(r.ax,(result+w)&65535);
  }
});

test("F59a: staged nested AX call precedes independent private DX arithmetic", () => {
  const inner = { ...f46Extern("inner", 0x100, 1), regArgs: ["ax"] as const };
  const outer = { ...f46Extern("outer", 0x200, 7), convention: "near-callee" as const,
    regArgs: ["ax", "dx", "bx"] as const,
    params: [INT16_TYPE, INT16_TYPE, makePtrType(INT16_TYPE), INT16_TYPE,
      INT16_TYPE, INT16_TYPE, INT16_TYPE].map((type,i)=>({name:"a"+i,type})) };
  const f=compileV2(`int16_t f(int16_t unit,int16_t width,int16_t x,int16_t y,int16_t h) {
    return /* @casm order=rtl stage=after-push form=lea */ outer(inner(unit), (width>>1)+x, &surface, 35, (/* @casm form=dec */ (h+y-1)), lo, hi);
  }`, {defaultRegDir:"r",externs:[inner,outer],globals:[
    {name:"surface",address:0x300,type:INT16_TYPE},{name:"lo",address:0x400,type:INT16_TYPE},
    {name:"hi",address:0x402,type:INT16_TYPE}]});
  assert.match(f.asm,/push word \[1026\]\s+push word \[1024\][\s\S]*push byte 35\s+mov ax, \[bp\+4\]\s+call 0x100\s+mov dx, \[bp\+6\]\s+sar dx, 1\s+add dx, \[bp\+8\]\s+lea bx, \[768\]\s+call 0x200/,f.asm);
  for (const [unit,w,x,y,h] of [[1,16,20,30,9],[5,-3,100,-2,8]]) {
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[unit,w,x,y,h].map(n=>n&65535),
      dsWords:new Map([[0x400,11],[0x402,12]]),externs:[
      {address:0x100,convention:"near-caller",stackBytes:0,fn:c=>{
        assert.equal(c.regs.ax,unit);return {ax:unit+100,dx:0xdead};
      }},{address:0x200,convention:"near-callee",stackBytes:8,fn:c=>{
        assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[unit+100,((w>>1)+x)&65535,0x300]);
        assert.deepEqual([0,2,4,6].map(n=>c.readStack16(n)),[35,(h+y-1)&65535,11,12]);return 42;
      }}]});
    assert.equal(r.ax,42);
  }
});

test("F59a: spilled far null test follows direct shared-call jump for dead words", () => {
  const far=makePtrType(UINT8_TYPE,false,"far");
  const f=compileV2(`int16_t f(int16_t use_name) {
    /* @casm wide=stack */ uint8_t far *p;
    uint8_t text[8];
    if (!use_name) goto fallback;
    text[0]=0;
    p=get();
    if (p != 0) (/* @casm order=rtl */ append((uint8_t far*)text,p));
    (/* @casm order=rtl form=shared-call */ draw((uint8_t far*)text,57));
    goto done;
  fallback:
    (/* @casm order=rtl form=shared-call */ draw(get_default(),57));
  done:
    return 9;
  }`,{defaultRegDir:"r",externs:[
    {...f46Extern("get",0x100,0),returnType:far},
    {...f46Extern("get_default",0x200,0),returnType:far},
    {...f46Extern("append",0x300,2),params:[{name:"a",type:far},{name:"b",type:far}]},
    {...f46Extern("draw",0x400,2),params:[{name:"a",type:far},{name:"b",type:INT16_TYPE}]}
  ]});
  assert.match(f.asm,/or\.r dx, ax\s+je [^\n]+\s+[^\n]+:\s+push word \[bp-2\]\s+push ax/,f.asm);
  for(const use of [0,1]) for(const [ax,dx] of [[0,0],[0,123],[0x1234,0],[0x1234,0xabcd]]) {
    let appended=false,drawn=false;
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[use],externs:[
      {address:0x100,convention:"near-caller",stackBytes:0,fn:()=>({ax,dx})},
      {address:0x200,convention:"near-caller",stackBytes:0,fn:()=>({ax:0x500,dx:0x3333})},
      {address:0x300,convention:"near-caller",stackBytes:8,fn:c=>{
        assert.deepEqual([c.readStack16(4),c.readStack16(6)],[ax,dx]);appended=true;return 0;
      }},{address:0x400,convention:"near-caller",stackBytes:6,fn:c=>{
        drawn=true;assert.equal(c.readStack16(4),57);
        if (!use) assert.deepEqual([c.readStack16(0),c.readStack16(2)],[0x500,0x3333]);
        return 0;
      }}]});
    assert.equal(appended,!!use && !!(ax|dx));assert.equal(drawn,true);assert.equal(r.ax,9);
  }
});

test("F59a: staged ES endpoint and padded frame color reuse AX in succession", () => {
  const rect={...f46Extern("rect",0x200,9),convention:"near-callee" as const,
    regArgs:["ax","dx","bx"] as const,
    params:[INT16_TYPE,INT16_TYPE,INT16_TYPE,UINT8_TYPE,INT16_TYPE,
      UINT16_TYPE,UINT16_TYPE,UINT16_TYPE,UINT16_TYPE].map((type,i)=>({name:"a"+i,type}))};
  const globals=[{name:"goff",address:0x300,type:UINT16_TYPE},{name:"gseg",address:0x302,type:UINT16_TYPE},
    ...Array.from({length:4},(_,i)=>({name:"g"+i,address:0x310+2*i,type:UINT16_TYPE}))];
  const f=compileV2(`int16_t f(int16_t ax0,int16_t ay0,int16_t sprite,int16_t color) {
    if (sprite < 0) return -1;
    /* @casm loc=ax */ int16_t value;
    /* @casm loc=bx */ int16_t record;
    /* @casm loc=dx */ int16_t other;
    int16_t border=color;
    int16_t x=ax0;
    int16_t y=ay0;
  outline:
    record=sprite;
    value=record;record<<=1; /* @casm form=dir-r */ record+=value;record<<=2;
    record+=goff;dos_set_es(gseg);
    value=dos_es_load16(record+64);value+=y;
    /* @casm loc=dx */ int16_t bottom=value;
    value=x;record=dos_es_load16(record+62);
    /* @casm form=dir-r */ record+=value; /* @casm form=dec */ --value;
    other=y; /* @casm form=inc */ ++other;
    /* @casm loc=dl */ uint8_t colorByte;
    (/* @casm order=rtl stage=after-push */ rect(value,other,record,(colorByte=(uint8_t)border),bottom,g0,g1,g2,g3));
    return 9;
  }`,{defaultRegDir:"r",globals,externs:[rect],externalFrame:{localBytes:6,pinnedLocals:new Map([["x",{bpOffset:-2,width:2 as const}],["y",{bpOffset:-4,width:2 as const}],["border",{bpOffset:-6,width:2 as const}]])}});
  assert.match(f.asm,/push word \[790\]\s+push word \[788\]\s+push word \[786\]\s+push word \[784\][\s\S]*add ax, \[bp-4\]\s+push ax\s+mov al, \[bp-6\]\s+push ax\s+mov ax, \[bp-2\]/,f.asm);
  for(const [x,y,sprite,color] of [[2,3,1,0x1234],[32767,65535,2,0x8000],[7,8,3,0xfffe]]) {
    const addr=0x100+12*sprite;
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x,y,sprite,color],
      dsWords:new Map([[0x300,0x100],[0x302,0x5000],[0x310,11],[0x312,12],[0x314,13],[0x316,14]]),
      farSegs:new Map([[0x5000,new Map([[addr+62,15],[addr+63,0],[addr+64,17],[addr+65,0]])]]),
      externs:[{address:0x200,convention:"near-callee",stackBytes:12,fn:c=>{
        assert.deepEqual([c.regs.ax,c.regs.dx,c.regs.bx],[(x-1)&65535,(y+1)&65535,(x+15)&65535]);
        assert.equal(c.readStack16(0)&255,color&255);
        assert.deepEqual([2,4,6,8,10].map(k=>c.readStack16(k)),[(y+17)&65535,11,12,13,14]);return 3;
      }}]});assert.equal(r.ax,9);
  }
});

test("F59a: outer RTL pushes precede saving AX across nested width call", () => {
  const far=makePtrType(UINT8_TYPE,false,"far");
  const width={...f46Extern("width",0x100,4),convention:"near-callee" as const,regArgs:["ax"] as const,
    params:[INT16_TYPE,far,INT16_TYPE,INT16_TYPE].map((type,i)=>({name:"a"+i,type}))};
  const draw={...f46Extern("draw",0x200,4),params:[far,INT16_TYPE,INT16_TYPE,INT16_TYPE].map((type,i)=>({name:"a"+i,type}))};
  const f=compileV2(`int16_t f(int16_t x,int16_t y,int16_t color) {
    uint8_t text[8];
    /* @casm loc=stack */ int16_t result;
    text[0]=0;
    /* @casm loc=ax */ int16_t coordinate=x;
    /* @casm loc=si */ int16_t saved;
  setup:
    saved=coordinate;
    /* @casm loc=cx */ int16_t row;
    return /* @casm order=rtl stage=before-push */ draw((uint8_t far*)text,
      (result=(/* @casm form=dir-r */ (saved-= (/* @casm order=rtl stage=after-push */ width(/* @casm form=sub-zero */ 0,(uint8_t far*)text,lo,hi))))),
      (row=(/* @casm form=inc */ (y+1))),color);
  }`,{defaultRegDir:"r",globals:[{name:"lo",address:0x300,type:INT16_TYPE},{name:"hi",address:0x302,type:INT16_TYPE}],externs:[width,draw]});
  assert.match(f.asm,/push word \[bp\+8\]\s+mov cx, \[bp\+6\]\s+inc cx\s+push cx\s+push word \[770\]\s+push word \[768\]\s+lea cx, \[bp-\d+\]\s+push ss\s+push cx\s+mov(?:\.r)? si, ax\s+sub(?:\.r)? ax, ax\s+call 0x100/,f.asm);
  for(const [x,y,color] of [[100,20,15],[0xffff,0xffff,4]]) {
    let ptr=0,seg=0;
    const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x,y,color],dsWords:new Map([[0x300,11],[0x302,12]]),externs:[
      {address:0x100,convention:"near-callee",stackBytes:8,fn:c=>{
        assert.equal(c.regs.ax,0);assert.equal(c.regs.si,x);ptr=c.readStack16(0);seg=c.readStack16(2);
        assert.deepEqual([c.readStack16(4),c.readStack16(6)],[11,12]);return 5;
      }},{address:0x200,convention:"near-caller",stackBytes:10,fn:c=>{
        assert.deepEqual([0,2,4,6,8].map(k=>c.readStack16(k)),[ptr,seg,(x-5)&65535,(y+1)&65535,color]);return 99;
      }}]});assert.equal(r.ax,99);
  }
});

test("F61: explicit snapshots survive a multi-predecessor shared call tail", () => {
  const f = compileV2(`uint16_t f(uint16_t mode, uint16_t a, uint16_t b) {
    if (mode) {
      dos_stack_push16(a);
      goto invoke;
    }
    dos_stack_push16(b);
    invoke:
    uint16_t snapshot = dos_stack_pop16();
    return /* @casm stage=after-push */ sink(mode, snapshot);
  }`, { defaultRegDir: "r", externs: [{ name: "sink", asmTarget: "0x100", convention: "near-callee",
    regArgs: ["ax"], params: [{ name: "mode", type: UINT16_TYPE }, { name: "saved", type: UINT16_TYPE }],
    returnType: UINT16_TYPE }] });
  assert.doesNotMatch(f.asm, /pop (?:ax|bx|cx|dx)/, f.asm);
  assert.match(f.asm, /push word \[bp\+6\][\s\S]*push word \[bp\+8\][\s\S]*call 0x100/, f.asm);
  for (const mode of [0, 1]) {
    const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [mode, 41, 97], externs: [
      { address: 0x100, convention: "near-callee", stackBytes: 2, fn: c => {
        assert.equal(c.regs.ax, mode);
        assert.equal(c.readStack16(0), mode ? 41 : 97);
        return 123;
      } },
    ] });
    assert.equal(r.ax, 123);
  }
});

test("F61: indirect word snapshots push directly from the original address", () => {
  const f = compileV2(`uint16_t f(uint8_t *p) {
    /* @casm loc=bx */ uint8_t *base = p;
    dos_stack_push16(*(uint16_t *)(base + 4));
    /* @casm loc=si */ uint8_t *saved = base;
    uint16_t snapshot = dos_stack_pop16();
    return (/* @casm stage=after-push */ sink(snapshot)) + *saved;
  }`, { defaultRegDir: "r", externs: [{ name: "sink", asmTarget: "0x100", convention: "near-caller",
    params: [{ name: "saved", type: UINT16_TYPE }], returnType: UINT16_TYPE }] });
  assert.match(f.asm, /push word \[bx\+4\]\s+mov(?:\.r)? si, bx\s+call 0x100/, f.asm);
  const r = runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [0x400],
    dsWords: new Map([[0x400, 7], [0x404, 0x1234]]), externs: [
      { address: 0x100, convention: "near-caller", stackBytes: 2, fn: c => {
        assert.equal(c.readStack16(0), 0x1234);
        return 10;
      } },
    ] });
  assert.equal(r.ax, 17);
});

console.log(`test_v2_codegen_idioms: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
