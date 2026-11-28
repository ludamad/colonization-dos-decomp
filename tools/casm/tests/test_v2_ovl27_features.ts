// Tests for compiler features & fixes unlocked while graduating ovl_27:
// - Stack-array + constant offset LEA (`&arr[1]`) and direct `[bp-disp]` load/store
// - High-word extraction `(int16_t)(x32 >> 16)` without dead high-word work
// - Bitwise `|`/`&`/`^` memory-ALU folding on 16-bit globals
// - 32-bit global RMW folding (`sub [lo], ax; sbb [hi], dx`) with allocator
//   pressure collapse (zero dead callee-saved pushes or spills) + `form=inc`
// - 32-bit global ordered comparison (`cmp [hi], dx; jg; jl; cmp [lo], ax; ja`)
// - Mixed-ABI `far-callee` register-arg idioms: `cwdPair`, `compactZero`,
//   `deferredMulWideRegArgs`, and `deferredRegArgSetup`
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT16_TYPE, UINT8_TYPE, UINT16_TYPE, UINT32_TYPE,
  makePtrType, type V2ExternFuncDecl,
} from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed = 0;
let vectors = 0;
function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log("  PASS " + name);
}

const u8Ptr = makePtrType(UINT8_TYPE, false, "ds");
const u8Far = makePtrType(UINT8_TYPE, false, "far");

test("stack-array + constant offset uses LEA for address and [bp+disp] for load", () => {
  const f = compileV2(
    `uint16_t f(uint8_t flag, uint16_t payload) {
       uint8_t buf[16];
       buf[0] = flag;
       buf[1] = 0x55;
       *(uint16_t *)(buf + 6) = payload;
       /* @casm loc=di */ uint8_t *p = buf;
       if (buf[0] == 0x2a) p = &buf[1];
       return ((uint16_t)p - (uint16_t)buf) + *(uint16_t *)(buf + 6);
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /lea\s+di,\s*\[bp-15\]/, f.asm);
  assert.match(f.asm, /add\s+ax,\s*\[bp-10\]/, f.asm);
  for (const [flag, payload, expected] of [
    [0x2a, 0x100, 0x101],
    [0x11, 0x200, 0x200],
  ]) {
    vectors++;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [flag, payload],
    });
    assert.equal(res.ax, expected);
  }
});

test("high-word extraction (x >> 16) folds directly without dead high-word shift", () => {
  const f = compileV2(
    `int16_t f(int16_t a, int16_t b) {
       int32_t prod = (int32_t)a * (int32_t)b;
       int16_t hi = (int16_t)(prod >> 16);
       return hi;
     }`,
    { defaultRegDir: "r" },
  );
  assert.doesNotMatch(f.asm, /sar\s+dx,\s*15/, f.asm);
  for (const [a, b, expected] of [
    [1000, 1000, 15],
    [-1000, 1000, 0xfff0],
    [10, 20, 0],
  ]) {
    vectors++;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [a & 0xffff, b & 0xffff],
    });
    assert.equal(res.ax, expected);
  }
});

test("folds bitwise OR/AND/XOR with 16-bit global directly into memory ALU", () => {
  const f = compileV2(
    `uint16_t f(uint16_t a) {
       /* @casm loc=ax */ uint16_t r = a;
       r |= g_lo;
       r &= g_mask;
       r ^= g_xor;
       return r;
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_lo", type: UINT16_TYPE, address: 0x0200 },
        { name: "g_mask", type: UINT16_TYPE, address: 0x0202 },
        { name: "g_xor", type: UINT16_TYPE, address: 0x0204 },
      ],
    },
  );
  assert.match(f.asm, /or\s+ax,\s*\[512\]/, f.asm);
  assert.match(f.asm, /and\s+ax,\s*\[514\]/, f.asm);
  assert.match(f.asm, /xor\s+ax,\s*\[516\]/, f.asm);
  vectors++;
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0x00f0],
    dsWords: new Map([[0x0200, 0x000f], [0x0202, 0x0055], [0x0204, 0x0003]]),
  });
  assert.equal(res.ax, (((0x00f0 | 0x000f) & 0x0055) ^ 0x0003) & 0xffff);
});

test("32-bit global ordered compare + 32-bit global RMW + form=inc with zero callee-saved pushes", () => {
  const f = compileV2(
    `uint16_t f(void) {
       {
         /* @casm wide=dx:ax */ int32_t rem = (int32_t)g_rem;
         if ((int32_t)g_req > rem) return 0;
       }
       /* @casm form=inc */ ++g_count;
       {
         /* @casm loc=ax form=moffs */ int16_t req_lo = g_req_lo;
         /* @casm loc=dx */ int16_t req_hi = g_req_hi;
         g_rem -= (((uint32_t)(uint16_t)req_hi << 16) | (uint16_t)req_lo);
       }
       return 1;
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_rem", type: UINT32_TYPE, address: 0x0210 },
        { name: "g_req", type: UINT32_TYPE, address: 0x0214 },
        { name: "g_req_lo", type: INT16_TYPE, address: 0x0214 },
        { name: "g_req_hi", type: INT16_TYPE, address: 0x0216 },
        { name: "g_count", type: UINT16_TYPE, address: 0x0218 },
      ],
    },
  );
  assert.doesNotMatch(f.asm, /push\s+si|push\s+di/, f.asm);
  assert.match(f.asm, /cmp\s+\[534\],\s*dx/, f.asm);
  assert.match(f.asm, /cmp\s+\[532\],\s*ax/, f.asm);
  assert.match(f.asm, /inc\s+word\s+\[536\]/, f.asm);
  assert.match(f.asm, /sub\s+\[528\],\s*ax/, f.asm);
  assert.match(f.asm, /sbb\s+\[530\],\s*dx/, f.asm);

  const cases: readonly [number, number, number, number][] = [
    // [rem, req, expectedRet, expectedRemAfter]
    [0x00020005, 0x00010010, 1, 0x0000fff5], // borrow across low word
    [0x00010005, 0x00010005, 1, 0x00000000], // exact equality
    [0x00010004, 0x00010005, 0, 0x00010004], // low word greater -> rejected
    [0x0001ffff, 0x00020000, 0, 0x0001ffff], // high word greater -> rejected
  ];
  for (const [rem, req, expRet, expRem] of cases) {
    vectors++;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      dsWords: new Map([
        [0x0210, rem & 0xffff],
        [0x0212, (rem >>> 16) & 0xffff],
        [0x0214, req & 0xffff],
        [0x0216, (req >>> 16) & 0xffff],
        [0x0218, 4],
      ]),
    });
    assert.equal(res.ax, expRet);
    const remLo = res.ds[0x0210] | (res.ds[0x0211] << 8);
    const remHi = res.ds[0x0212] | (res.ds[0x0213] << 8);
    assert.equal(((remHi << 16) | remLo) >>> 0, expRem);
    assert.equal(res.ds[0x0218] | (res.ds[0x0219] << 8), expRet ? 5 : 4);
  }
});

test("mixed-ABI far-callee emits cwdPair, compactZero, deferredMulWide, and deferredRegArgSetup", () => {
  const openFn: V2ExternFuncDecl = {
    name: "open_res",
    params: [
      { name: "mode", type: u8Ptr },
      { name: "flags", type: INT16_TYPE },
      { name: "path", type: u8Far },
    ],
    returnType: INT16_TYPE,
    convention: "far-callee",
    regArgs: ["bx", "ax"],
    farTarget: { seg: 0x1a1f, off: 0x0e9e },
  };
  const readFn: V2ExternFuncDecl = {
    name: "read_res",
    params: [
      { name: "lo", type: INT16_TYPE },
      { name: "hi", type: INT16_TYPE },
      { name: "file", type: u8Far },
      { name: "dst", type: u8Far },
    ],
    returnType: UINT32_TYPE,
    convention: "far-callee",
    regArgs: ["ax", "dx"],
    farTarget: { seg: 0x1a1f, off: 0x0e82 },
  };
  const allocFn: V2ExternFuncDecl = {
    name: "alloc_res",
    params: [
      { name: "lo", type: INT16_TYPE },
      { name: "hi", type: INT16_TYPE },
      { name: "name", type: u8Far },
    ],
    returnType: UINT32_TYPE,
    convention: "far-callee",
    regArgs: ["ax", "dx"],
    farTarget: { seg: 0x1a1f, off: 0x0e90 },
  };
  const f = compileV2(
    `uint16_t f(void) {
       /* @casm loc=stack */ int16_t sz_saved_lo = 0;
       /* @casm loc=stack */ int16_t sz_saved_hi = 0;
       uint16_t hdr[2];
       uint8_t name[16];
       uint8_t rec[32];
       hdr[0] = 4; hdr[1] = 8; name[0] = 0; rec[0] = 0;
       if (/* @casm form=or */ (/* @casm form=lea */ open_res(g_mode, 0, (uint8_t __far *)name)) != 0) return 1;
       if (/* @casm form=or */ (/* @casm form=far */ read_res(8, 0, (uint8_t __far *)rec, (uint8_t __far *)hdr)) == 0) return 1;
       {
         /* @casm wide=dx:ax */ int32_t total = (int32_t)(int16_t)hdr[1] * (int32_t)(int16_t)hdr[0];
         if (/* @casm form=or */ (/* @casm form=far */ read_res((int16_t)total, (int16_t)(total >> 16), (uint8_t __far *)rec, (uint8_t __far *)name)) == 0) return 1;
       }
       {
         /* @casm loc=ax */ int16_t lo = *(int16_t *)(rec + 4);
         /* @casm loc=dx */ int16_t hi = *(int16_t *)(rec + 6);
         sz_saved_lo = lo;
         sz_saved_hi = hi;
         if (/* @casm form=or */ (/* @casm form=far */ alloc_res(lo, hi, (uint8_t __far *)name)) == 0) return 1;
       }
       return (uint16_t)(sz_saved_lo + sz_saved_hi);
     }`,
    {
      defaultRegDir: "r",
      skipAssemble: true,
      arrays: [{ name: "g_mode", address: 0x23fe, elemType: UINT8_TYPE, elemStride: 1 }],
      externs: [openFn, readFn, allocFn],
    },
  );
  // compactZero alongside form=lea
  assert.match(f.asm, /lea\s+bx,\s*\[9214\]\n\s*sub(?:\.r)?\s+ax,\s*ax\n\s*call word 0x1A1F : word 0xE9E/, f.asm);
  // cwdPair for positive 16-bit immediate + 0
  assert.match(f.asm, /mov\s+ax,\s*8\n\s*cwd\n\s*call word 0x1A1F : word 0xE82/, f.asm);
  // deferredMulWideRegArgs emits mov ax,[bp-..]; imul word [bp-..] right before call
  assert.match(f.asm, /push ax\n\s*mov\s+ax,\s*\[bp-\d+\]\n\s*imul\s+word\s+\[bp-\d+\]\n\s*call word 0x1A1F : word 0xE82/, f.asm);
  // deferredRegArgSetup pushes `name` using ax BEFORE loading/storing (lo, hi)
  assert.match(f.asm, /lea\s+ax,\s*\[bp-\d+\]\n\s*push ss\n\s*push ax\n\s*mov\s+ax,\s*\[bp-\d+\]\n\s*mov\s+dx,\s*\[bp-\d+\]\n\s*mov\s+\[bp-\d+\],\s*ax\n\s*mov\s+\[bp-\d+\],\s*dx\n\s*call word 0x1A1F : word 0xE90/, f.asm);
});

test("indexed 32-bit stack-array load + alu-pair frame-var RHS writeback (DS != SS)", () => {
  const f = compileV2(
    `uint32_t f(int16_t idx, uint32_t addend) {
       /* @casm wide=stack */ uint32_t base_pos = addend;
       uint8_t rec[32];
       *(uint32_t *)(rec + 4) = 0x00010020;
       *(uint32_t *)(rec + 14) = 0x0002fff0;
       /* @casm loc=di */ int16_t off = idx;
       /* @casm loc=ax */ int16_t tmp = off;
       off <<= 2;
       off += tmp;
       off <<= 1;
       /* @casm wide=dx:ax */ uint32_t val = *(uint32_t *)(rec + 4 + off);
       val += base_pos;
       return val;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[bp\+di-\d+\]\n\s*mov\s+dx,\s*\[bp\+di-\d+\]\n\s*add\s+ax,\s*\[bp-\d+\]\n\s*adc\s+dx,\s*\[bp-\d+\]/, f.asm);
  for (const [idx, addend, expLo, expHi] of [
    [0, 0x00000030, 0x0050, 0x0001],
    [1, 0x00000020, 0x0010, 0x0003],
  ]) {
    vectors++;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [idx, addend & 0xffff, (addend >>> 16) & 0xffff],
    });
    assert.equal(res.ax, expLo);
    assert.equal(res.dx, expHi);
  }
});

test("order=rtl 32-bit var-write + framePair AX zero test + split 32-bit form=dir-rm compare", () => {
  const f = compileV2(
    `uint16_t f(uint32_t x) {
       /* @casm wide=stack */ uint32_t saved;
       {
         /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
         (/* @casm order=rtl */ (saved = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
       }
       if (/* @casm form=or */ x != 0) saved = x;
       if (/* @casm form=or */ saved == 0) return 0;
       {
         /* @casm wide=dx:ax */ uint32_t sv = saved;
         if ((/* @casm form=dir-rm */ g_offer != sv)) return 2;
       }
       return 1;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_offer", type: UINT32_TYPE, address: 0x0220 }],
    },
  );
  // order=rtl zero store writes hi before lo
  assert.match(f.asm, /mov\s+\[bp-2\],\s*ax\n\s*mov\s+\[bp-4\],\s*ax/, f.asm);
  // framePair zero test prefers AX over DX
  assert.match(f.asm, /mov\s+ax,\s*\[bp-2\]\n\s*or\s+ax,\s*\[bp-4\]/, f.asm);
  // split 32-bit form=dir-rm applies to BOTH low and high words
  assert.match(f.asm, /cmp\s+\[544\],\s*ax/, f.asm);
  assert.match(f.asm, /cmp\s+\[546\],\s*dx/, f.asm);
  for (const [x, expected] of [
    [0x00000000, 0],
    [0x12345678, 1],
    [0x12340000, 2],
    [0x00005678, 2],
  ]) {
    vectors++;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [x & 0xffff, (x >>> 16) & 0xffff],
      dsWords: new Map([[0x0220, 0x5678], [0x0222, 0x1234]]),
    });
    assert.equal(res.ax, expected);
  }
});

test("flow-sensitive ES liveness + far base+index EA + folded 16-bit far compare + dos_get_es fold", () => {
  const f = compileV2(
    `void f(uint8_t __far *blk, uint8_t __far *in_arr) {
       *(uint16_t __far *)(blk + 0) = 1;
       *(uint16_t __far *)(blk + 2) = 2;
       /* @casm loc=si form=sub-zero */ int16_t i = 0;
       while (!(/* @casm form=dir-rm */ *(int16_t __far *)(blk + 4) <= i)) {
         /* @casm loc=di */ uint16_t off = (uint16_t)i << 2;
         *(uint16_t __far *)(blk + off + 8) = 0;
         dos_set_es((uint16_t)((uint32_t)in_arr >> 16));
         /* @casm loc=cx */ uint16_t saved_es = dos_get_es();
         /* @casm loc=ax */ uint16_t v = dos_es_load16((uint16_t)((uint16_t)(uint32_t)in_arr + off));
         dos_set_es((uint16_t)((uint32_t)blk >> 16));
         dos_es_store16((uint16_t)((uint16_t)(uint32_t)blk + off + 8), v);
         dos_set_es(saved_es);
         /* @casm form=inc */ ++i;
       }
     }`,
    { defaultRegDir: "r", skipAssemble: true },
  );
  // Initial stores reuse single les bx without push/pop es
  assert.doesNotMatch(f.asm, /push\s+es|pop\s+es/, f.asm);
  assert.match(f.asm, /cmp\s+\[es:bx\+4\],\s*si/, f.asm);
  assert.match(f.asm, /mov\s+word\s+\[es:bx\+di\+8\],\s*0/, f.asm);
  assert.match(f.asm, /mov\s+cx,\s*es/, f.asm);
});

test("order=rtl hoists trailing imm push before 32-bit arg setup and folds stack-array push", () => {
  const seekFn: V2ExternFuncDecl = {
    name: "seek_file",
    params: [
      { name: "stream", type: UINT16_TYPE },
      { name: "offset", type: UINT32_TYPE },
      { name: "origin", type: INT16_TYPE },
    ],
    returnType: INT16_TYPE,
    convention: "far-caller",
    farTarget: { seg: 0x0d1d, off: 0x0a3e },
  };
  const f = compileV2(
    `void f(uint32_t base_pos) {
       /* @casm wide=stack */ uint32_t pos = base_pos;
       uint8_t rec[16];
       *(uint16_t *)(rec + 2) = 7;
       *(uint32_t *)(rec + 8) = 100;
       {
         /* @casm wide=dx:ax */ uint32_t off = *(uint32_t *)(rec + 8);
         off += pos;
         (/* @casm order=rtl */ seek_file(*(uint16_t *)(rec + 2), off, 0));
       }
     }`,
    { defaultRegDir: "r", skipAssemble: true, externs: [seekFn] },
  );
  assert.match(
    f.asm,
    /push\s+byte\s+0[\s\S]*add\s+ax,\s*\[bp-\d+\]\n\s*adc\s+dx,\s*\[bp-\d+\]\n\s*push\s+dx\n\s*push\s+ax\n\s*push\s+word\s+\[bp-\d+\]\n\s*call word 0xD1D : word 0xA3E/,
    f.asm,
  );
});

console.log(`v2_ovl27_features: ${passed} passed (${vectors} sim vectors)`);
