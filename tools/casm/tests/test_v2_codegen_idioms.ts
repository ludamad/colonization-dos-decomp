// Isolated tests for Category F: Codegen idioms (Clusters #10, #11, #12, #14, #23)
// - F1: Borrow-to-bool & branchless ternary (mem LHS, sbb+inc, cmc+sbb+and, sbb+and+add)
// - F2: Cross-block elidableZextHighZeros forward dataflow (AH=0 across loops/branches)
// - F3: 2-reg indexed [bx+si+disp] compare & byte-RMW
// - F4: Global far-ptr indexed [es:bx+si+disp]
// - F5: Cross-block SF (jns) & 16-bit shared-flag (cmp; jge; jl) reuse
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT8_TYPE, INT16_TYPE, UINT8_TYPE, UINT16_TYPE, makePtrType,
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

console.log(`test_v2_codegen_idioms: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
