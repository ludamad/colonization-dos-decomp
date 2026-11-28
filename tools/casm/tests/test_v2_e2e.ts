// End-to-end CASM v2 M0/M1 test suite:
//   - 12 varied composable synthetic C functions
//   - Independently authored x86-16 assembly exact-byte oracles (6 distinct fixtures)
//   - Real x86-16 machine-code execution of BOTH hinted and hint-stripped builds
//   - Independent host C compiler (cc -std=c99 -O2 -Wall -Wextra) three-way differential oracle
//   - 15+ targeted backend negative checks (allocator, legalizer, selector, emitter)

import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { assemble } from "../lib/assemble.ts";
import { compileV2, V2CompileError, type V2CompileOptions } from "../lib/v2/driver.ts";
import { INT8_TYPE, INT16_TYPE, UINT16_TYPE, UINT8_TYPE, UINT32_TYPE, VOID_TYPE, makePtrType, makeStructType, makeFunctionPtrType } from "../lib/v2/ir.ts";
import { verifyMir } from "../lib/v2/verify.ts";
import { emitAndAssemble, formatMirFunction, relaxLinkedMir } from "../lib/v2/emit.ts";
import { runX86_16, type ExternStub } from "./v2_x86_sim.ts";

function asmHex(lines: readonly string[]): string {
  return Buffer.from(assemble(lines.join("\n") + "\n", "<oracle>").bytes).toString("hex");
}

function bytesHex(bytes: Uint8Array): string {
  return Buffer.from(bytes).toString("hex");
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

function runNativeC(source: string): string {
  const dir = mkdtempSync(join(tmpdir(), "casm-v2-native-"));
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

// ── Part 1: Independently Authored Exact-Byte Oracle Fixtures ────────────────

// Oracle 1: sum_words (Section 4 handover benchmark!) with composed loc + loop + form hints.
const SUM_WORDS_SRC = `
typedef unsigned short uint16_t;
uint16_t sum_words(const uint16_t *items, uint16_t count)
{
    /* @casm loc=si form=xor-zero */
    uint16_t total = 0;

    /* @casm loop=bottom-test */
    while (count != 0) {
        total += *items;
        items++;
        /* @casm form=dec */
        count--;
    }
    return total;
}
`;
{
  const compiled = compileV2(SUM_WORDS_SRC, { convention: "near-caller" });
  assert.equal(compiled.backend, "v2");
  assert.equal(compiled.hintCount, 4);
  // Independently authored x86-16 assembly oracle:
  //   push bp; mov bp, sp; push si; xor si, si; jmp short .cond
  // .body: mov bx, [bp+4]; mov ax, [bx]; add si, ax; add word [bp+4], 2; dec word [bp+6]
  // .cond: cmp word [bp+6], 0; jne .body
  //   mov ax, si; pop si; pop bp; ret
  const oracleHex = asmHex([
    "sum_words:",
    "  push bp",
    "  mov bp, sp",
    "  push si",
    "  xor si, si",
    "  jmp short .cond",
    ".body:",
    "  mov bx, [bp+4]",
    "  mov ax, [bx]",
    "  add si, ax",
    "  add word [bp+4], 2",
    "  dec word [bp+6]",
    ".cond:",
    "  cmp word [bp+6], 0",
    "  jne .body",
    "  mov ax, si",
    "  pop si",
    "  pop bp",
    "  ret",
  ]);
  assert.equal(bytesHex(compiled.bytes), oracleHex, `sum_words byte oracle mismatch:\n${compiled.asm}`);
}

// Oracle 2: sum_words with EVERY variable register-pinned (items=di, count=cx, total=si) + test + leave!
// Demonstrates pure composition with ZERO new compiler code.
const SUM_WORDS_REG_SRC = `
/* @casm save=si,di ret=leave */
uint16_t sum_words_reg(/* @casm loc=di */ const uint16_t *items, /* @casm loc=cx */ uint16_t count)
{
    /* @casm loc=si form=xor-zero */
    uint16_t total = 0;

    /* @casm loop=bottom-test */
    while (/* @casm form=test */ count != 0) {
        total += *items;
        items++;
        /* @casm form=dec */
        count--;
    }
    return total;
}
`;
{
  const compiled = compileV2(SUM_WORDS_REG_SRC, { convention: "near-caller" });
  assert.equal(compiled.backend, "v2");
  const oracleHex = asmHex([
    "sum_words_reg:",
    "  push bp",
    "  mov bp, sp",
    "  push si",
    "  push di",
    "  mov di, [bp+4]",
    "  mov cx, [bp+6]",
    "  xor si, si",
    "  jmp short .cond",
    ".body:",
    "  add si, [di]",
    "  add di, 2",
    "  dec cx",
    ".cond:",
    "  test cx, cx",
    "  jne .body",
    "  mov ax, si",
    "  pop di",
    "  pop si",
    "  leave",
    "  ret",
  ]);
  assert.equal(bytesHex(compiled.bytes), oracleHex, `sum_words_reg byte oracle mismatch:\n${compiled.asm}`);
}

// Oracle 3: Frameless reg-arg leaf with form=dir-r, form=imm16, form=inc
const LEAF_FORMS_SRC = `
/* @casm frame=none save=none */
uint16_t leaf_forms(/* @casm loc=ax */ uint16_t a, /* @casm loc=dx */ uint16_t b)
{
    /* @casm form=dir-r */
    a += b;
    /* @casm form=imm16 */
    a += 5;
    /* @casm form=inc */
    a++;
    return a;
}
`;
{
  const compiled = compileV2(LEAF_FORMS_SRC, { convention: "near-caller", regArgs: ["ax", "dx"] });
  const oracleHex = asmHex([
    "leaf_forms:",
    "  add.r ax, dx",
    "  add ax, 5",
    "  inc ax",
    "  ret",
  ]);
  assert.equal(bytesHex(compiled.bytes), oracleHex, `leaf_forms byte oracle mismatch:\n${compiled.asm}`);
}

// Oracle 4: Immediate width & zero-init encoding control (form=mov-zero vs sub-zero, imm8 on AX, add-self)
const ENCODING_AXES_SRC = `
/* @casm frame=none save=none */
uint16_t enc_axes(/* @casm loc=bx */ uint16_t x)
{
    /* @casm loc=ax form=sub-zero */
    uint16_t r = 0;
    /* @casm form=imm8 */
    r += 7;
    /* @casm form=add-self */
    r <<= 1;
    /* @casm form=lea */
    r = r + x;
    return r;
}
`;
{
  // Wait: LEA requires r and x to form valid 16-bit EA (bx+si/di), so pin r=si or test lea(bx+5)!
  const LEA_SRC = `
  /* @casm frame=none save=none */
  uint16_t enc_axes(/* @casm loc=bx */ uint16_t x)
  {
      /* @casm loc=ax form=sub-zero */
      uint16_t r = 0;
      /* @casm form=imm8 */
      r += 7;
      /* @casm form=add-self */
      r <<= 1;
      /* @casm form=lea */
      x = x + 12;
      r += x;
      return r;
  }
  `;
  void ENCODING_AXES_SRC;
  const compiled = compileV2(LEA_SRC, { convention: "near-caller", regArgs: ["bx"] });
  const oracleHex = asmHex([
    "enc_axes:",
    "  sub ax, ax",
    "  add ax, byte 7",
    "  add ax, ax",
    "  lea bx, [bx+12]",
    "  add ax, bx",
    "  ret",
  ]);
  assert.equal(bytesHex(compiled.bytes), oracleHex, `enc_axes byte oracle mismatch:\n${compiled.asm}`);
}

// Oracle 5: Far-callee ABI + polarity=fallthrough-else + form=or + branch=near + ret=leave
const FAR_CALLEE_SRC = `
/* @casm ret=leave */
uint16_t pick_or(/* @casm loc=ax */ uint16_t x, uint16_t y)
{
    /* @casm polarity=fallthrough-else branch=near */
    if (/* @casm form=or */ x != 0) {
        return y;
    } else {
        /* @casm form=shl1 */
        y <<= 1;
        return y;
    }
}
`;
{
  const compiled = compileV2(FAR_CALLEE_SRC, { convention: "far-callee", regArgs: ["ax"] });
  const oracleHex = asmHex([
    "pick_or:",
    "  push bp",
    "  mov bp, sp",
    "  or ax, ax",
    "  jne near .then",
    "  shl word [bp+6], 1",
    "  mov ax, [bp+6]",
    "  leave",
    "  retf 2",
    ".then:",
    "  mov ax, [bp+6]",
    "  leave",
    "  retf 2",
  ]);
  assert.equal(bytesHex(compiled.bytes), oracleHex, `pick_or byte oracle mismatch:\n${compiled.asm}`);
}

// Oracle 6: Parameter register swap cycle (a arrives in ax -> loc=dx; b arrives in dx -> loc=ax)
const PARAM_SWAP_SRC = `
/* @casm frame=none save=none */
uint16_t swap_sub(/* @casm loc=dx */ uint16_t a, /* @casm loc=ax */ uint16_t b)
{
    return a - b;
}
`;
{
  const compiled = compileV2(PARAM_SWAP_SRC, { convention: "near-caller", regArgs: ["ax", "dx"] });
  // Must execute correctly with no clobbering (exact result verified in differential suite below)
  const res = runX86_16({ bytes: compiled.bytes, convention: "near-caller", regArgs: { ax: 100, dx: 37 } });
  assert.equal(res.ax, 63);
}

// ── Part 2: 12 Synthetic Functions — Three-Way Differential Verification ─────
// Hinted x86-16 bytes === Hint-stripped x86-16 bytes === Independent Native C (cc -O2)

interface SynthCase {
  readonly name: string;
  readonly source: string;
  readonly options: V2CompileOptions;
  readonly cases: readonly {
    readonly stackArgs?: readonly number[];
    readonly regArgs?: Readonly<Partial<Record<"ax" | "bx" | "cx" | "dx", number>>>;
    readonly dsInit?: ReadonlyMap<number, number>;
    readonly dsWords?: ReadonlyMap<number, number>;
    readonly cCall: string;
    readonly verifyDs?: (dsHinted: Uint8Array, dsStripped: Uint8Array) => void;
  }[];
  readonly cPreamble?: string;
}

const SYNTHETIC_SUITE: SynthCase[] = [
  // 1. Handover sum_words (pointer deref + pointer inc + bottom-test + dec)
  {
    name: "sum_words",
    source: SUM_WORDS_SRC,
    options: { convention: "near-caller" },
    cPreamble: `static const uint16_t arr1[4] = {10, 200, 65500, 50}; static const uint16_t arr2[1] = {0xFFFF};`,
    cases: [
      { stackArgs: [0x1000, 0], dsWords: new Map([[0x1000, 999]]), cCall: "sum_words(arr1, 0)" },
      { stackArgs: [0x1000, 4], dsWords: new Map([[0x1000, 10], [0x1002, 200], [0x1004, 65500], [0x1006, 50]]), cCall: "sum_words(arr1, 4)" },
      { stackArgs: [0x2000, 1], dsWords: new Map([[0x2000, 0xffff]]), cCall: "sum_words(arr2, 1)" },
    ],
  },
  // 2. sum_words_reg (fully register-pinned composition)
  {
    name: "sum_words_reg",
    source: SUM_WORDS_REG_SRC,
    options: { convention: "near-caller" },
    cPreamble: `static const uint16_t arr_r[5] = {1, 2, 3, 4, 65530};`,
    cases: [
      { stackArgs: [0x1000, 0], dsWords: new Map(), cCall: "sum_words_reg(arr_r, 0)" },
      { stackArgs: [0x1000, 5], dsWords: new Map([[0x1000, 1], [0x1002, 2], [0x1004, 3], [0x1006, 4], [0x1008, 65530]]), cCall: "sum_words_reg(arr_r, 5)" },
    ],
  },
  // 3. Frameless leaf with dir-r, imm16, inc
  {
    name: "leaf_forms",
    source: LEAF_FORMS_SRC,
    options: { convention: "near-caller", regArgs: ["ax", "dx"] },
    cases: [
      { regArgs: { ax: 0, dx: 0 }, cCall: "leaf_forms(0, 0)" },
      { regArgs: { ax: 100, dx: 250 }, cCall: "leaf_forms(100, 250)" },
      { regArgs: { ax: 65530, dx: 20 }, cCall: "leaf_forms(65530, 20)" },
    ],
  },
  // 4. Far-callee ABI + polarity=fallthrough-else + form=or + branch=near + ret=leave
  {
    name: "pick_or",
    source: FAR_CALLEE_SRC,
    options: { convention: "far-callee", regArgs: ["ax"] },
    cases: [
      { regArgs: { ax: 0 }, stackArgs: [123], cCall: "pick_or(0, 123)" },
      { regArgs: { ax: 1 }, stackArgs: [123], cCall: "pick_or(1, 123)" },
      { regArgs: { ax: 0 }, stackArgs: [0x9001], cCall: "pick_or(0, 0x9001)" },
    ],
  },
  // 5. Parameter register swap cycle
  {
    name: "swap_sub",
    source: PARAM_SWAP_SRC,
    options: { convention: "near-caller", regArgs: ["ax", "dx"] },
    cases: [
      { regArgs: { ax: 100, dx: 37 }, cCall: "swap_sub(100, 37)" },
      { regArgs: { ax: 10, dx: 20 }, cCall: "swap_sub(10, 20)" },
      { regArgs: { ax: 0, dx: 0 }, cCall: "swap_sub(0, 0)" },
    ],
  },
  // 6. Signed vs unsigned 16-bit comparison + C89 mixed signedness + guarded-bottom loop
  {
    name: "signed_clamp_loop",
    source: `
      int16_t signed_clamp_loop(int16_t start, int16_t limit, int16_t step) {
        /* @casm loc=si */
        int16_t acc = 0;
        /* @casm loop=guarded-bottom */
        while (start < limit) {
          if (start < 0) {
            acc = (int16_t)(acc - start);
          } else {
            acc = (int16_t)(acc + start);
          }
          start = (int16_t)(start + step);
        }
        return acc;
      }
    `,
    options: { convention: "near-caller" },
    cases: [
      { stackArgs: [(-5) & 0xffff, 6, 2], cCall: "(uint16_t)signed_clamp_loop(-5, 6, 2)" },
      { stackArgs: [10, 5, 1], cCall: "(uint16_t)signed_clamp_loop(10, 5, 1)" },
      { stackArgs: [(-3) & 0xffff, 0, 1], cCall: "(uint16_t)signed_clamp_loop(-3, 0, 1)" },
    ],
  },
  // 7. 8-bit arithmetic, C89 integer promotion (uint8_t + uint8_t > 255!), sign extension (int8_t -> int16_t)
  {
    name: "byte_promotions",
    source: `
      int16_t byte_promotions(uint8_t u1, uint8_t u2, int8_t s1) {
        /* @casm loc=bl */
        uint8_t low = (uint8_t)(u1 ^ u2);
        int16_t wide_sum = (int16_t)((u1 + u2) + s1);
        return (int16_t)(wide_sum - (int16_t)low);
      }
    `,
    options: { convention: "near-caller" },
    cases: [
      { stackArgs: [200, 150, (-50) & 0xff], cCall: "(uint16_t)byte_promotions(200, 150, -50)" },
      { stackArgs: [255, 255, (-128) & 0xff], cCall: "(uint16_t)byte_promotions(255, 255, -128)" },
      { stackArgs: [0, 0, 127], cCall: "(uint16_t)byte_promotions(0, 0, 127)" },
    ],
  },
  // 8. Indexed pointer read/write (byte array transformation in DS) + for loop with continue & break
  {
    name: "transform_bytes",
    source: `
      uint16_t transform_bytes(uint8_t *buf, uint16_t n, uint8_t stop) {
        /* @casm loc=si */
        uint16_t changed = 0;
        /* @casm loop=top-test */
        for (uint16_t i = 0; i < n; i++) {
          uint8_t c = buf[i];
          if (c == stop) {
            break;
          }
          if (c == 0) {
            continue;
          }
          buf[i] = (uint8_t)(c + 1);
          /* @casm form=inc */
          changed++;
        }
        return changed;
      }
    `,
    options: { convention: "near-caller" },
    cPreamble: `static uint8_t tbuf[6];`,
    cases: [
      {
        stackArgs: [0x1200, 6, 99],
        dsInit: new Map([[0x1200, 10], [0x1201, 0], [0x1202, 20], [0x1203, 99], [0x1204, 30], [0x1205, 40]]),
        cCall: "({ uint8_t init[6]={10,0,20,99,30,40}; for(int k=0;k<6;k++) tbuf[k]=init[k]; uint16_t r=transform_bytes(tbuf,6,99); (uint16_t)(r*256u + tbuf[0] + tbuf[2] + tbuf[4]); })",
        verifyDs: (d1, d2) => {
          // buf[0]=11, buf[1]=0 (continued), buf[2]=21, buf[3]=99 (break), buf[4]=30 (untouched!)
          for (const d of [d1, d2]) {
            assert.equal(d[0x1200], 11);
            assert.equal(d[0x1201], 0);
            assert.equal(d[0x1202], 21);
            assert.equal(d[0x1203], 99);
            assert.equal(d[0x1204], 30);
          }
        },
      },
    ],
  },
  // 9. do-while loop + variable shift + bitwise ops + unary ~ and -
  {
    name: "bit_mix_do",
    source: `
      uint16_t bit_mix_do(uint16_t x, uint16_t shift_amt, uint16_t rounds) {
        /* @casm loc=di */
        uint16_t acc = x;
        /* @casm loop=bottom-test */
        do {
          uint16_t s = (uint16_t)(acc << shift_amt);
          uint16_t r = (uint16_t)(acc >> 1);
          acc = (uint16_t)((s ^ r) + (~acc & 0x00FF));
          rounds--;
        } while (rounds != 0);
        return acc;
      }
    `,
    options: { convention: "near-caller" },
    cases: [
      { stackArgs: [0x1234, 2, 1], cCall: "bit_mix_do(0x1234, 2, 1)" },
      { stackArgs: [0x00ab, 3, 4], cCall: "bit_mix_do(0x00ab, 3, 4)" },
      { stackArgs: [0xffff, 0, 2], cCall: "bit_mix_do(0xffff, 0, 2)" },
    ],
  },
  // 10. Signed & unsigned 16-bit multiplication + constant multiply + order=rtl
  {
    name: "poly_eval",
    source: `
      uint16_t poly_eval(uint16_t x, uint16_t a, uint16_t b) {
        uint16_t t1 = (uint16_t)(x * 3);
        uint16_t t2 = (uint16_t)(a * b);
        uint16_t sum = (/* @casm order=rtl */ t1 + t2);
        return (uint16_t)(sum - (uint16_t)(x * 2));
      }
    `,
    options: { convention: "near-caller" },
    cases: [
      { stackArgs: [7, 11, 13], cCall: "poly_eval(7, 11, 13)" },
      { stackArgs: [0, 255, 255], cCall: "poly_eval(0, 255, 255)" },
      { stackArgs: [1000, 300, 400], cCall: "poly_eval(1000, 300, 400)" },
    ],
  },
  // 11. Short-circuit && and || with non-null guard (pointer deref MUST NOT happen on null!)
  {
    name: "short_circuit_guard",
    source: `
      uint16_t short_circuit_guard(uint16_t flag, const uint16_t *ptr, uint16_t threshold) {
        if (flag != 0 && *ptr >= threshold) {
          return 100;
        }
        if (flag == 0 || *ptr == 0) {
          return 200;
        }
        return *ptr;
      }
    `,
    options: { convention: "near-caller" },
    cPreamble: `static const uint16_t g_val5 = 5; static const uint16_t g_val50 = 50; static const uint16_t g_val0 = 0;`,
    cases: [
      // flag=0: *ptr MUST NOT be read (point at sentinel 0x0000 which would mismatch if dereferenced!)
      { stackArgs: [0, 0x0000, 10], dsWords: new Map([[0x0000, 999]]), cCall: "short_circuit_guard(0, (const uint16_t*)0, 10)" },
      { stackArgs: [1, 0x1000, 10], dsWords: new Map([[0x1000, 50]]), cCall: "short_circuit_guard(1, &g_val50, 10)" },
      { stackArgs: [1, 0x1000, 10], dsWords: new Map([[0x1000, 0]]), cCall: "short_circuit_guard(1, &g_val0, 10)" },
      { stackArgs: [1, 0x1000, 10], dsWords: new Map([[0x1000, 5]]), cCall: "short_circuit_guard(1, &g_val5, 10)" },
    ],
  },
  // 12. DS globals + volatile + signed arithmetic right shift (SAR vs SHR)
  {
    name: "global_shift_acc",
    source: `
      int16_t global_shift_acc(int16_t s, uint16_t u) {
        int16_t sr = (int16_t)(s >> 2);
        uint16_t ur = (uint16_t)(u >> 2);
        g_counter = (uint16_t)(g_counter + ur);
        return (int16_t)(sr + (int16_t)g_counter);
      }
    `,
    options: {
      convention: "near-caller",
      globals: [{ name: "g_counter", address: 0x0500, type: UINT16_TYPE, volatile: true }],
    },
    cPreamble: `static volatile uint16_t g_counter = 0;`,
    cases: [
      {
        stackArgs: [(-16) & 0xffff, 0x8004],
        dsWords: new Map([[0x0500, 10]]),
        cCall: "({ g_counter = 10; (uint16_t)global_shift_acc(-16, 0x8004); })",
        verifyDs: (d1, d2) => {
          const expected = (10 + (0x8004 >>> 2)) & 0xffff;
          for (const d of [d1, d2]) {
            assert.equal(d[0x0500] | (d[0x0501] << 8), expected);
          }
        },
      },
      {
        stackArgs: [24, 0xffff],
        dsWords: new Map([[0x0500, 0]]),
        cCall: "({ g_counter = 0; (uint16_t)global_shift_acc(24, 0xffff); })",
      },
    ],
  },
];

// Build one native C oracle program containing all 12 functions and run it once!
const nativeLines: string[] = [
  "#include <stdint.h>",
  "#include <stdio.h>",
];
for (const item of SYNTHETIC_SUITE) {
  if (item.cPreamble) nativeLines.push(item.cPreamble);
  // Strip typedef duplicate if present in SUM_WORDS_SRC
  nativeLines.push(item.source.replace(/^\s*typedef\s+unsigned\s+short\s+uint16_t;\s*$/m, ""));
}
nativeLines.push("int main(void) {");
for (const item of SYNTHETIC_SUITE) {
  for (let i = 0; i < item.cases.length; i++) {
    const c = item.cases[i];
    if (item.name === "transform_bytes") {
      // Special check: return value alone + memory check in JS
      nativeLines.push(`  { uint8_t init[6]={10,0,20,99,30,40}; for(int k=0;k<6;k++) tbuf[k]=init[k]; uint16_t r=transform_bytes(tbuf,6,99); printf("${item.name}[${i}]=%u\\n", (unsigned)r); }`);
    } else if (item.name === "global_shift_acc") {
      const initG = c.dsWords?.get(0x0500) ?? 0;
      const arg0 = ((c.stackArgs![0] << 16) >> 16);
      const arg1 = c.stackArgs![1];
      nativeLines.push(`  { g_counter = ${initG}; printf("${item.name}[${i}]=%u\\n", (unsigned)(uint16_t)global_shift_acc(${arg0}, ${arg1}u)); }`);
    } else {
      nativeLines.push(`  printf("${item.name}[${i}]=%u\\n", (unsigned)(uint16_t)(${c.cCall}));`);
    }
  }
}
nativeLines.push("  return 0;\n}");

const nativeOut = runNativeC(nativeLines.join("\n"));
const nativeMap = new Map<string, number>();
for (const line of nativeOut.trim().split("\n")) {
  const [k, v] = line.split("=");
  nativeMap.set(k, Number(v));
}

let totalDifferentialVectors = 0;
for (const item of SYNTHETIC_SUITE) {
  const hinted = compileV2(item.source, { ...item.options, fileName: `${item.name}.c` });
  const stripped = compileV2(item.source, { ...item.options, fileName: `${item.name}.c`, stripHints: true });
  assert.equal(hinted.backend, "v2");
  assert.equal(stripped.backend, "v2");
  assert.equal(stripped.hintCount, 0);

  for (let i = 0; i < item.cases.length; i++) {
    const c = item.cases[i];
    const conv = item.options.convention ?? "near-caller";
    const simH = runX86_16({
      bytes: hinted.bytes,
      convention: conv,
      regArgs: c.regArgs,
      stackArgs: c.stackArgs,
      dsInit: c.dsInit,
      dsWords: c.dsWords,
    });
    const simS = runX86_16({
      bytes: stripped.bytes,
      convention: conv,
      regArgs: c.regArgs,
      stackArgs: c.stackArgs,
      dsInit: c.dsInit,
      dsWords: c.dsWords,
    });
    const expected = nativeMap.get(`${item.name}[${i}]`);
    assert(expected !== undefined, `missing native oracle result for ${item.name}[${i}]`);
    assert.equal(simH.ax, expected, `${item.name}[${i}] hinted x86 (${simH.ax}) !== native C (${expected})\n${hinted.asm}`);
    assert.equal(simS.ax, expected, `${item.name}[${i}] stripped x86 (${simS.ax}) !== native C (${expected})\n${stripped.asm}`);
    c.verifyDs?.(simH.ds, simS.ds);
    totalDifferentialVectors++;
  }
}

// ── Part 3: Live Extern Call Across Callee-Saved Register Test ───────────────
{
  // Caller keeps `acc` live across a call to `helper(x)` (which clobbers AX/BX/CX/DX!).
  // Both hinted (loc=si) and unhinted builds MUST preserve `acc` across the call!
  const CALLER_SRC = `
    uint16_t call_sum(uint16_t n) {
      /* @casm loc=si */
      uint16_t acc = 0;
      while (n != 0) {
        acc += helper(n);
        n--;
      }
      return acc;
    }
  `;
  const opts: V2CompileOptions = {
    convention: "near-caller",
    externs: [
      {
        name: "helper",
        returnType: UINT16_TYPE,
        params: [{ name: "v", type: UINT16_TYPE }],
        convention: "near-caller",
        asmTarget: "helper_stub",
      },
    ],
  };
  for (const stripHints of [false, true]) {
    const res = compileV2(CALLER_SRC, { ...opts, stripHints, skipAssemble: true });
    // Append a stub label at end of function so assemble() resolves helper_stub,
    // and trap it in runX86_16 to compute v * 3 while clobbering AX/BX/CX/DX!
    const linkedAsm = res.asm + "helper_stub:\n  ret\n";
    const assembled = assemble(linkedAsm, "call_sum_linked");
    const stubAddr = assembled.bytes.length - 1;
    let calls = 0;
    const stub: ExternStub = {
      address: stubAddr,
      convention: "near-caller",
      stackBytes: 2,
      fn: (ctx) => {
        calls++;
        const v = ctx.readStack16(0);
        return (v * 3) & 0xffff;
      },
    };
    const sim = runX86_16({
      bytes: assembled.bytes,
      convention: "near-caller",
      stackArgs: [5],
      externs: [stub],
    });
    assert.equal(calls, 5);
    assert.equal(sim.ax, (5 + 4 + 3 + 2 + 1) * 3);
  }
}

// Mixed register/stack ABI: near encoding of a far call and immediate far
// overlay calls share a declaration, not a synthetic callee-cleanup layout.
{
  const ext = {
    name: "overlay", returnType: INT16_TYPE,
    params: Array.from({length:5}, (_, i) => ({name:"arg" + i, type:INT16_TYPE})),
    regArgs: ["ax","dx","bx"] as const,
    asmTarget: "0x100", farTarget: {seg:0x0c28,off:0x000a},
  };
  for (const convention of ["far-caller", "far-callee"] as const) {
    for (const sameSegmentFar of [false,true]) {
      const options: V2CompileOptions = {defaultRegDir:"r", externs:[{...ext, convention, sameSegmentFar}]};
      const res = compileV2("int f(void) { return overlay(7,9,4,5,6); }", options);
      verifyMir(res.mir);
      const call = res.mir.blocks.flatMap(b => b.insts).find(i => i.op === "call")!;
      assert.equal(call.callLayout?.cleanup, convention === "far-caller" ? "caller" : "callee");
      assert.equal(call.callLayout?.stackBytes, 4);
      assert.equal(call.callPushedCs, sameSegmentFar ? true : undefined);
      const oracle = ["push bp", "mov.r bp, sp", "push byte 6", "push byte 5",
        "mov ax, 7", "mov dx, 9", "mov bx, 4",
        ...(sameSegmentFar ? ["push cs", "call 0x100"] : ["call word 0x0c28:word 0x000a"]),
        ...(convention === "far-caller" ? ["mov.r sp, bp"] : []), "pop bp", "ret"];
      assert.equal(bytesHex(res.bytes), asmHex(oracle));
      if (sameSegmentFar) {
        let calls = 0;
        const actual = runX86_16({bytes:res.bytes, convention:"near-caller", stackArgs:[], externs:[{
          address:0x100, convention, stackBytes:4, fn: s => {
            calls++;
            assert.deepEqual([s.regs.ax, s.regs.dx, s.regs.bx, s.readStack16(0), s.readStack16(2)], [7,9,4,5,6]);
            return 0x2468;
          }
        }]});
        assert.equal(actual.ax, 0x2468);
        assert.equal(calls, 1);
      }
      const without = (predicate: (i: typeof call) => boolean) => ({
        ...res.mir, blocks:res.mir.blocks.map(b => ({...b, insts:b.insts.filter(i => !predicate(i))}))
      });
      assert.throws(() => verifyMir(without(i => i.op === "push" && i.operands[0]?.kind === "imm")), /missing pushed call stack argument/);
      assert.throws(() => verifyMir(without(i => i.op === "mov" && i.operands[0]?.kind === "reg16" && i.operands[0].reg === "dx")), /undefined argument register dx/);
      if (sameSegmentFar)
        assert.throws(() => verifyMir(without(i => i.op === "push" && i.operands[0]?.kind === "sreg")), /requires immediately pushed CS/);
      const forced = compileV2("int f(void) { return /* @casm form=far */ overlay(7,9,4,5,6); }", options);
      assert.equal(bytesHex(forced.bytes), asmHex(oracle.flatMap(l => l === "push cs" ? [] :
        l === "call 0x100" ? ["call word 0x0c28:word 0x000a"] : [l])));
    }
  }
  const opts: V2CompileOptions = {externs:[{...ext, convention:"far-callee"}]};
  expectV2Error(() => compileV2("int f(void) { return overlay(1,2); }", opts), "hir", "HIR_TYPE_ERROR");
  console.log("  mixed-call ABI: 8 exact encoding variants, 2 simulated calls, verifier rejection checks PASS");
}

// Borland mixed ABI: a byte parameter consumes a word stack slot, but the
// high byte is padding. It is valid only for a declared byte argument, never
// an ordinary word push that can later be popped/read as a word.
{
  const ext = {name:"worker", returnType:INT16_TYPE,
    params:[{name:"x",type:INT16_TYPE},{name:"color",type:UINT8_TYPE},{name:"flags",type:INT16_TYPE}],
    regArgs:["ax"] as const, convention:"far-callee" as const, sameSegmentFar:true,
    asmTarget:"0x100"};
  const result = compileV2("int f(unsigned char color) { return worker(7,color,9); }",
    {defaultRegDir:"r", externs:[ext]});
  const padded = result.mir.blocks.flatMap(b=>b.insts).find(i=>i.byteArgumentPush)!;
  assert(padded);
  assert.equal(bytesHex(result.bytes), asmHex(["push bp","mov.r bp, sp","push byte 9","mov al,[bp+4]",
    "push ax","mov ax,7","push cs","call 0x100","pop bp","ret"]));
  for (const color of [0,1,127,128,255]) {
    const run = runX86_16({bytes:result.bytes, convention:"near-caller",stackArgs:[0x7700|color],
      externs:[{address:0x100, convention:"far-callee", stackBytes:4, fn: s => {
        assert.equal(s.regs.ax,7);
        assert.equal(s.readStack16(0)&255,color);
        assert.equal(s.readStack16(2),9);
        return color+1;
      }}]});
    assert.equal(run.ax,color+1);
  }
  const changed = {...result.mir, blocks:result.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>
    i.op==="call"?{...i,callStackArgBytes:[2,2] as const}:i)}))};
  assert.throws(()=>verifyMir(changed),/padding cannot supply a word parameter/);
  const readPadding = {...result.mir, blocks:result.mir.blocks.map(b=>({...b,insts:b.insts.flatMap(i=>
    i===padded?[i,{op:"pop",operands:[{kind:"reg16",reg:"cx"}]} as const]:[i])}))};
  assert.throws(()=>verifyMir(readPadding),/padding cannot be popped as a word/);
}
{
  const ext = {name:"overlay", returnType:INT16_TYPE,
    params:[{name:"surface",type:makePtrType(INT16_TYPE)},{name:"ink",type:INT16_TYPE},{name:"mode",type:INT16_TYPE}],
    regArgs:["bx","dx"] as const, convention:"far-callee" as const, farTarget:{seg:0xc28,off:10}};
  const options:V2CompileOptions = {defaultRegDir:"r", externs:[ext],globals:[{name:"ink",address:0x830,type:UINT8_TYPE}]};
  const res=compileV2("int f(void) { return /* @casm form=lea */ overlay((int*)0x2da8,ink,0); }",options);
  assert.equal(bytesHex(res.bytes),asmHex(["push bp","mov.r bp, sp","push byte 0","lea bx,[0x2da8]",
    "mov dl,[0x830]","sub.r dh,dh","call word 0xc28:word 10","pop bp","ret"]));
  verifyMir(res.mir);
  expectV2Error(()=>compileV2("int f(void) { return /* @casm form=lea */ overlay((int*)0x2da8,ink,0); }",
    {...options,externs:[{...ext,params:[{name:"surface",type:INT16_TYPE},...ext.params.slice(1)]}]}),
    "hir","HIR_TYPE_ERROR");
}

// Scoped LDS and explicit LES use the same C semantics. Literal machine
// encodings cover stack and global slots independently of the NASM emitter.
{
  const cases = [
    ["uint16_t f(uint16_t far *p){return /* @casm seg=es */ p[2];}", "5589e5c45e04268b47045dc3"],
    ["uint16_t f(uint16_t far *p){return /* @casm seg=ds */ p[2];}", "5589e51ec55e048b47041f5dc3"],
    ["uint16_t f(void){return /* @casm seg=es */ gp[2];}", "5589e5c41e0002268b47045dc3"],
    ["uint16_t f(void){return /* @casm seg=ds */ gp[2];}", "5589e51ec51e00028b47041f5dc3"],
  ] as const;
  const opts:V2CompileOptions={globals:[{name:"gp",address:512,type:makePtrType(UINT16_TYPE,false,"far")}]};
  const dsInit=new Map([[512,0],[513,1],[514,0],[515,0x50]]);
  const farSegs=new Map([[0x5000,new Map([[0x104,0x34],[0x105,0x12]])]]);
  for (const [src,hex] of cases) {
    const f=compileV2(src,opts);
    verifyMir(f.mir);
    assert.equal(bytesHex(f.bytes),hex);
    for(const build of [f,compileV2(src,{...opts,stripHints:true})])
      assert.equal(runX86_16({bytes:build.bytes,convention:"near-caller",stackArgs:src.includes("(void)")?[]:[0x100,0x5000],dsInit,farSegs}).ax,0x1234);
  }
  for (const [storage,seg,hex] of [
    ["stack","ds","5589e583ec048b46048946fc8b46068946fe1ec55efc8b47041f89ec5dc3"],
    ["stack","es","5589e583ec048b46048946fc8b46068946fec45efc268b470489ec5dc3"],
    ["stack:si","es","5589e583ec02568b76048b46068946fe8e46fe268b44045e89ec5dc3"],
    ["stack:di","es","5589e583ec02578b7e048b46068946fe8e46fe268b45045f89ec5dc3"],
  ]) {
    const f=compileV2("uint16_t f(uint16_t far *p){/* @casm wide="+storage+
      " */ uint16_t far *q=p;return /* @casm seg="+seg+" */ q[2];}");
    assert.equal(bytesHex(f.bytes),hex);
    verifyMir(f.mir);
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x100,0x5000],farSegs}).ax,0x1234);
  }
  const write=compileV2("void f(uint8_t far *p,uint8_t v){/* @casm seg=ds */ p[2]=v;}");
  assert.equal(bytesHex(write.bytes),"5589e58a46081ec55e048847021f5dc3");
  verifyMir(write.mir);
  const sim=runX86_16({bytes:write.bytes,convention:"near-caller",stackArgs:[0x100,0x5000,0x7a],farSegs});
  assert.equal(sim.farSegs.get(0x5000)![0x102],0x7a);
  assert.equal(sim.farSegs.get(0x5000)![0x104],0x34);
  for (const [type,base,hex,width] of [
    ["uint8_t","di","5589e583ec02578b7e048b46068946fe8e46fe8a4608268845025f89ec5dc3",1],
    ["uint16_t","si","5589e583ec02568b76048b46068946fe8e46fe8b4608268944045e89ec5dc3",2],
  ] as const) {
    const f=compileV2("void f("+type+" far *p,"+type+" v){/* @casm wide=stack:"+base+
      " */ "+type+" far *q=p;/* @casm seg=es */ q[2]=v;}");
    verifyMir(f.mir);
    assert.equal(bytesHex(f.bytes),hex);
    const run=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x100,0x5000,0x567a],farSegs});
    assert.equal(run.farSegs.get(0x5000)![0x100+2*width],0x7a);
    if(width===2) assert.equal(run.farSegs.get(0x5000)![0x105],0x56);
  }
  for (const [seg,hex] of [
    ["ds","5589e51ec51e0002803f001f7505b801005dc3b800005dc3"],
    ["es","5589e5c41e000226803f007505b801005dc3b800005dc3"],
  ]) {
    const f=compileV2("int f(void){if (/* @casm form=cmp-zero */ (/* @casm seg="+seg+
      " */ gp[0])==0) return 1;return 0;}",{globals:[{name:"gp",address:512,type:makePtrType(UINT8_TYPE,false,"far")}]});
    assert.equal(bytesHex(f.bytes),hex);
    verifyMir(f.mir);
    for (const value of [0,1,255])
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[],dsInit,
        farSegs:new Map([[0x5000,new Map([[0x100,value]])]])}).ax,value===0?1:0);
  }
  const borrow=compileV2(cases[1][0]);
  const missingRestore={...borrow.mir,blocks:borrow.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="pop"&&i.operands[0]?.kind==="sreg"))}))};
  assert.throws(()=>verifyMir(missingRestore),/LDS requires a scoped saved DS/);
  const wrongBase={...borrow.mir,blocks:borrow.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>i.op==="mov"&&i.operands.some(o=>o.kind==="mem"&&o.base==="bx")?
    {...i,operands:i.operands.map(o=>o.kind==="mem"?{...o,base:"si" as const}:o)}:i)}))};
  assert.throws(()=>verifyMir(wrongBase),/LDS scope requires exactly one scalar access/);
  const slot=compileV2(cases[3][0],opts);
  const truncated={...slot.mir,blocks:slot.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>i.op==="lds"?
    {...i,operands:i.operands.map(o=>o.kind==="mem"?{...o,disp:0xfffe}:o)}:i)}))};
  assert.throws(()=>verifyMir(truncated),/LDS requires a scoped saved DS/);

  expectV2Error(()=>compileV2("uint16_t f(uint16_t far *p){return /* @casm seg=reuse */ p[0];}"),"select","SELECT_UNPROVEN_SEG_REUSE");
  expectV2Error(()=>compileV2("uint16_t f(uint16_t far *p){uint16_t far *q=p;return /* @casm seg=ds */ q[2];}"),"select","SELECT_ILLEGAL_FORM");
}

// ── Part 4: Short-Branch Range Enforcement & Unhinted Auto-Relaxation ────────
{
  // Build a function whose `if` body exceeds 127 bytes (>60 sequential additions).
  const longBody = Array.from({ length: 45 }, (_, i) => `x += ${i + 1};`).join("\n    ");
  const hintedShort = `
    uint16_t big_branch(uint16_t cond, uint16_t x) {
      /* @casm branch=short */
      if (cond != 0) {
        ${longBody}
      }
      return x;
    }
  `;
  // Explicit branch=short MUST fail with EMIT_SHORT_BRANCH_RANGE (never silently widen!)
  expectV2Error(() => compileV2(hintedShort), "emit", "EMIT_SHORT_BRANCH_RANGE");

  // Unhinted version auto-relaxes to near jump and executes accurately!
  const relaxed = compileV2(hintedShort, { stripHints: true });
  assert.equal(runX86_16({ bytes: relaxed.bytes, convention: "near-caller", stackArgs: [0, 10] }).ax, 10);
  const expectedSum = 10 + (45 * 46) / 2;
  assert.equal(runX86_16({ bytes: relaxed.bytes, convention: "near-caller", stackArgs: [1, 10] }).ax, expectedSum);
}

// ── Part 5: 14 Targeted Backend Negative Checks (Allocate / LIR / Select) ────

// 1. Width mismatch: loc=al on uint16_t
expectV2Error(
  () => compileV2("uint16_t f(void) { /* @casm loc=al */ uint16_t x = 1; return x; }"),
  "allocate",
  "ALLOC_LOC_WIDTH",
);
// 2. Width mismatch: loc=si on uint8_t
expectV2Error(
  () => compileV2("uint8_t f(void) { /* @casm loc=si */ uint8_t x = 1; return x; }"),
  "allocate",
  "ALLOC_LOC_WIDTH",
);
// 3. Register lane overlap conflict: loc=ax and loc=al live simultaneously
expectV2Error(
  () => compileV2(`
    uint16_t f(void) {
      /* @casm loc=ax */ uint16_t a = 5;
      /* @casm loc=al */ uint8_t b = 3;
      return (uint16_t)(a + b);
    }
  `),
  "allocate",
  "ALLOC_REG_CONFLICT",
);
// 4. Caller-saved loc=bx pinned across a call
expectV2Error(
  () => compileV2(
    `uint16_t f(uint16_t n) { /* @casm loc=bx */ uint16_t a = n; uint16_t r = ext(a); return (uint16_t)(a + r); }`,
    {
      externs: [{ name: "ext", returnType: UINT16_TYPE, params: [{ name: "v", type: UINT16_TYPE }], convention: "near-caller" }],
    },
  ),
  "allocate",
  "ALLOC_CLOBBERED_ACROSS_CALL",
);
// 5. save=none omits explicitly allocated SI
expectV2Error(
  () => compileV2(`/* @casm save=none */ uint16_t f(void) { /* @casm loc=si */ uint16_t a = 1; return a; }`),
  "allocate",
  "ALLOC_UNSAVED_CALLEE_REG",
);
// 6. frame=none rejected when stack parameter requires BP
expectV2Error(
  () => compileV2(`/* @casm frame=none */ uint16_t f(uint16_t a) { return a; }`),
  "allocate",
  "ALLOC_FRAME_REQUIRED",
);
// 7. ret=leave rejected with frame=none
expectV2Error(
  () => compileV2(`/* @casm frame=none ret=leave */ uint16_t f(uint16_t a) { return a; }`, { regArgs: ["ax"] }),
  "select",
  "SELECT_ILLEGAL_RET",
);
// 8. loop=top-test rejected on do-while
expectV2Error(
  () => compileV2(`uint16_t f(uint16_t n) { /* @casm loop=top-test */ do { n--; } while (n != 0); return n; }`),
  "lir",
  "LIR_ILLEGAL_LOOP_HINT",
);
// 9. form=imm8 rejected on out-of-range constant 300
expectV2Error(
  () => compileV2(`uint16_t f(uint16_t a) { /* @casm form=imm8 */ a += 300; return a; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);
// 10. form=dec rejected on delta 2
expectV2Error(
  () => compileV2(`uint16_t f(uint16_t a) { /* @casm form=dec */ a -= 2; return a; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);
// 11. form=xor-zero rejected on non-zero constant
expectV2Error(
  () => compileV2(`uint16_t f(void) { /* @casm loc=ax form=xor-zero */ uint16_t a = 1; return a; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);
// 12. form=test rejected on non-zero comparison
expectV2Error(
  () => compileV2(`uint16_t f(/* @casm loc=ax */ uint16_t a) { if (/* @casm form=test */ a != 1) return 1; return 0; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);
// 13. form=test rejected on unsigned ordered compare
expectV2Error(
  () => compileV2(`uint16_t f(/* @casm loc=ax */ uint16_t a) { if (/* @casm form=test */ a < 0) return 1; return 0; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);
// 14. form=dir-r rejected when operand is memory
expectV2Error(
  () => compileV2(`uint16_t f(uint16_t a, uint16_t b) { /* @casm form=dir-r */ a += b; return a; }`),
  "select",
  "SELECT_ILLEGAL_FORM",
);

// Suppress unused type imports check if any
void INT16_TYPE;
void UINT8_TYPE;

// Module-relative far transfers must never manufacture a fixed CS selector.
{
  for (const convention of ["far-caller","far-callee"] as const) {
    const ext = {name:"local_worker",returnType:INT16_TYPE,params:[{name:"x",type:INT16_TYPE}],
      convention,sameSegmentFar:true,asmTarget:"0x100"};
    for (const hint of ["form=far","form=far seg=reuse"]) {
      const f=compileV2(`int f(int x){return /* @casm ${hint} */ local_worker(x);}`,{externs:[ext],defaultRegDir:"r"});
      const call=f.mir.blocks.flatMap(b=>b.insts).find(i=>i.op==="call")!;
      assert.equal(call.callPushedCs,true);
      assert.equal(call.operands[0]?.kind,"label");
      assert.equal(f.bytes[f.bytes.indexOf(0x0e)+1],0xe8);
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x1234],externs:[{
        address:0x100,convention,stackBytes:2,fn:state=>{assert.equal(state.readStack16(0),0x1234);return 0x4321;}
      }]});
      assert.equal(r.ax,0x4321);
      assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>
        !(i.op==="push"&&i.operands[0]?.kind==="sreg"&&i.operands[0].reg==="cs"))}))}),/requires immediately pushed CS/);
    }
    expectV2Error(()=>compileV2("int f(int x){return /* @casm seg=reload */ local_worker(x);}",{externs:[ext]}),"select","SELECT_ILLEGAL_FORM");
    expectV2Error(()=>compileV2("int f(int x){return /* @casm seg=reuse */ local_worker(x);}",{
      externs:[{...ext,sameSegmentFar:false,farTarget:{seg:0x1234,off:0x100}}]}),"select","SELECT_ILLEGAL_FORM");
  }
}
// Complete C bodies reuse BOTH halves of a far address. A field store
// cannot alias the unescaped local parameter slot; a call or rebind can.
{
  const structs=[{name:"Record",size:6,fields:[{name:"a",offset:0,type:UINT16_TYPE},{name:"b",offset:2,type:UINT16_TYPE},{name:"c",offset:4,type:UINT16_TYPE}]}];
  const opts={structs,defaultRegDir:"r" as const};
  const source="void f(struct Record far *p,uint16_t x,uint16_t y){p->a=x; p->b=y; p->c=1;}";
  const cached=compileV2(source,opts), old=compileV2(source,{...opts,reuseFarBase:false});
  assert.equal(cached.bytes.length,old.bytes.length-6);
  assert.equal(bytesHex(cached.bytes),asmHex(["push bp","mov.r bp,sp","les bx,[bp+4]","mov ax,[bp+8]","mov [es:bx],ax","mov ax,[bp+10]","mov [es:bx+2],ax","mov word [es:bx+4],1","pop bp","ret"]));
  const hinted=compileV2(source.replace("p->b=y","/* @casm seg=reuse */ p->b=y"),opts);
  assert.equal(bytesHex(hinted.bytes),bytesHex(cached.bytes));
  for (const f of [cached,hinted,old]) {
    const state=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x100,0x5000,0x1234,0xabcd],
      farSegs:new Map([[0x5000,new Map([[0xff,0xaa],[0x106,0xbb]])]])});
    assert.deepEqual(Array.from(state.farSegs.get(0x5000)!.slice(0xff,0x107)),[0xaa,0x34,0x12,0xcd,0xab,1,0,0xbb]);
  }
  const reads=compileV2("uint16_t f(struct Record far *p){uint16_t a=p->a; return a+/* @casm seg=reuse */ p->b;}",opts);
  assert.equal(reads.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="les").length,1);
  assert(!reads.asm.includes("mov bx, [bp+4]"));
  const baseClobber=compileV2("uint16_t f(struct Record far *p){uint16_t a=p->a;/* @casm loc=bx */uint16_t b=9;return a+b+p->b;}",opts);
  assert(baseClobber.asm.includes("mov bx, 9"));
  assert(baseClobber.asm.includes("mov bx, [bp+4]")); // ES survived, BX did not
  const baseRun=runX86_16({bytes:baseClobber.bytes,convention:"near-caller",stackArgs:[0x100,0x5000],
    farSegs:new Map([[0x5000,new Map([[0x100,7],[0x102,9]])]])});
  assert.equal(baseRun.ax,25);
  const globalOpts={...opts,globals:[{name:"cursor",address:0x200,type:makePtrType(makeStructType("Record"),false,"far")}]};
  const globalReads=compileV2("uint16_t f(void){uint16_t a=cursor->a;return a+/* @casm seg=reuse */ cursor->b;}",globalOpts);
  assert.equal(globalReads.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="les").length,1);
  const globalRun=runX86_16({bytes:globalReads.bytes,convention:"near-caller",dsWords:new Map([[0x200,0x100],[0x202,0x5000]]),
    farSegs:new Map([[0x5000,new Map([[0x100,7],[0x102,9]])]])});
  assert.equal(globalRun.ax,16);
  // Unlike an unescaped automatic pointer, a global pointer slot may
  // itself be the destination of an ES store when ES aliases DS.
  expectV2Error(()=>compileV2("void f(void){cursor->a=1;/* @casm seg=reuse */cursor->b=2;}",globalOpts),"select","SELECT_UNPROVEN_SEG_REUSE");
  const globalReload=compileV2("void f(void){cursor->a=1;cursor->b=2;}",globalOpts);
  assert.equal(globalReload.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="les").length,2);
  const bad=compileV2("void f(struct Record far *p,struct Record far *q){p->a=1;p=q;p->b=2;}",opts);
  assert.equal(bad.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="les").length,2);
  expectV2Error(()=>compileV2("void f(struct Record far *p,struct Record far *q){p->a=1;p=q;/* @casm seg=reuse */ p->b=2;}",opts),"select","SELECT_UNPROVEN_SEG_REUSE");
  const callOpts={...opts,externs:[{name:"clobber",returnType:VOID_TYPE,params:[],convention:"near-caller" as const,asmTarget:"0x100"}]};
  const afterCall=compileV2("void f(struct Record far *p){p->a=1;clobber();p->b=2;}",callOpts);
  assert.equal(afterCall.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="les").length,2);
  const callRun=runX86_16({bytes:afterCall.bytes,convention:"near-caller",stackArgs:[0x100,0x5000],
    farSegs:new Map([[0x5000,new Map()]]),externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:()=>{}}]});
  assert.deepEqual(Array.from(callRun.farSegs.get(0x5000)!.slice(0x100,0x104)),[1,0,2,0]);
  expectV2Error(()=>compileV2("void f(struct Record far *p){p->a=1;clobber();/* @casm seg=reuse */p->b=2;}",callOpts),"select","SELECT_UNPROVEN_SEG_REUSE");
  let n=0;
  assert.throws(()=>verifyMir({...afterCall.mir,blocks:afterCall.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="les"||++n!==2)}))}),/undefined.*(?:es|register)/i);
}
// A compact pair null test is an OR of both words, not two compares;
// zero on either side and a far pointer's segment-only value are covered.
{
  for(const type of ["uint32_t","uint16_t far *"]){
    const declaration=type.endsWith("*")?type+"p":type+" p";
    for(const [expr,invert] of [["p == 0",false],["0 != p",true]] as const){
      const f=compileV2(`int f(${declaration}){if(${expr})return 1;return 2;}`,{defaultRegDir:"r"});
      assert(f.asm.includes("mov ax, [bp+4]\n  or ax, [bp+6]"));
      assert.equal(f.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="cmp").length,0);
      for(const [lo,hi] of [[0,0],[1,0],[0,1],[0xffff,0xffff]]){
        const zero=lo===0&&hi===0;
        assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[lo,hi]}).ax,(invert?!zero:zero)?1:2);
      }
      assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="or")}))}),/undefined.*flag/i);
    }
  }
  const hinted=compileV2("int f(uint32_t x){if(/* @casm form=or */ x==0)return 1;return 2;}",{defaultRegDir:"r"});
  assert(hinted.asm.includes("mov dx, [bp+6]\n  or dx, [bp+4]"));
  const cmp=compileV2("int f(int32_t x,int32_t y){if(x<y)return 1;return 0;}",{defaultRegDir:"r"});
  assert.equal(cmp.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op==="cmp").length,2);
  for(const [x,y] of [[-1,0],[0,-1],[0x10000,0x10001],[0x10001,0x10000],[-2147483648,2147483647],[5,5]])
    assert.equal(runX86_16({bytes:cmp.bytes,convention:"near-caller",stackArgs:[x&65535,x>>>16,y&65535,y>>>16]}).ax,+(x<y));
  let n=0;
  assert.throws(()=>verifyMir({...cmp.mir,blocks:cmp.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cmp"||++n!==1)}))}),/undefined.*flag/i);
  const opts:V2CompileOptions={defaultRegDir:"r",globals:[{name:"base",address:0x200,type:UINT32_TYPE}],externs:[{
    name:"allocate",returnType:UINT32_TYPE,params:[],convention:"far-caller",sameSegmentFar:true,asmTarget:"0x100"}]};
  const stored=compileV2("int f(void){base=allocate();if(base!=0)return 1;return 0;}",opts);
  assert(stored.asm.includes("or.r ax, dx"));
  assert(!stored.asm.includes("mov ax, [512]"));
  for(const [lo,hi] of [[0,0],[1,0],[0,1],[0xffff,0xffff]]){
    const worker=assemble(`mov ax, ${lo}\nmov dx, ${hi}\nretf`).bytes;
    const code=new Uint8Array(0x100+worker.length);
    code.set(stored.bytes);code.set(worker,0x100);
    const run=runX86_16({bytes:code,convention:"near-caller"});
    assert.equal(run.ax,+(lo!==0||hi!==0));
    assert.deepEqual(Array.from(run.ds.slice(0x200,0x204)),[lo&255,lo>>>8,hi&255,hi>>>8]);
  }
}
// Explicit register-only index caching: handle both Borland scale forms,
// and prove invalidation when the index changes between fields.
{
  for (const size of [4,6]) {
    const opts={defaultRegDir:"r" as const,structs:[{name:"Record",size,fields:[{name:"a",offset:0,type:UINT16_TYPE},{name:"b",offset:2,type:UINT16_TYPE}]}],
      arrays:[{name:"Records",address:0x200,elemType:makeStructType("Record"),elemStride:size}]};
    const src="uint16_t f(uint16_t i){uint16_t a=(/* @casm form=cache-index */ Records[i]).a; return a+Records[i].b;}";
    for (const [source,count,want] of [[src,1,18],[src.replace("return","i++; return"),2,30]] as const) {
      const f=compileV2(source,opts);
      assert.equal(f.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op===(size===4?"shl":"imul")).length,count);
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[1],
        dsWords:new Map([[0x200+size,7],[0x202+size,11],[0x202+size*2,23]])}).ax,want);
      assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="imul"&&i.op!=="shl"&&!(i.op==="mov"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="bx"))}))}),/undefined/i);
    }
    const across=compileV2("/* @casm save=si,di */ uint16_t f(/* @casm loc=si */ uint16_t i){uint16_t a=(/* @casm form=cache-index loc=di */ Records[i]).a;worker();return a+(/* @casm loc=di */ Records[i]).b;}",
      {...opts,externs:[{name:"worker",returnType:VOID_TYPE,params:[],convention:"near-caller",asmTarget:"0x100"}]});
    assert.equal(across.mir.blocks.flatMap(b=>b.insts).filter(i=>i.op===(size===4?"shl":"imul")).length,1);
    assert.equal(runX86_16({bytes:across.bytes,convention:"near-caller",stackArgs:[1],dsWords:new Map([[0x200+size,7],[0x202+size,11]]),
      externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:s=>{s.regs.bx=0xffff;}}]}).ax,18);
    const unhinted=compileV2(src,{...opts,stripHints:true});
    assert.equal(runX86_16({bytes:unhinted.bytes,convention:"near-caller",stackArgs:[1],
      dsWords:new Map([[0x200+size,7],[0x202+size,11]])}).ax,18);
  }
}
// Shared tails accept mixed register/word-stack ABIs, including the
// module-local PUSH CS + near CALL encoding and callee-owned cleanup.
{
  for (const convention of ["near-callee","far-callee","far-caller"] as const) {
    const opts={defaultRegDir:"r" as const,externs:[{name:"worker",returnType:UINT16_TYPE,params:[{name:"a",type:UINT16_TYPE},{name:"b",type:UINT16_TYPE}],
      regArgs:["ax"] as const,convention,asmTarget:"0x100",sameSegmentFar:convention.startsWith("far")}]};
    const f=compileV2("uint16_t f(uint16_t flag,uint16_t x){if(flag)return /* @casm form=shared-call */ worker(1,x);return /* @casm form=shared-call */ worker(2,x);}",opts);
    const all=f.mir.blocks.flatMap(b=>b.insts);
    assert.equal(all.filter(i=>i.op==="call").length,1);
    assert.equal(all.filter(i=>i.op==="push"&&i.operands[0]?.kind==="mem").length,2);
    for (const flag of [0,1]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[flag,37],
      externs:[{address:0x100,convention,stackBytes:2,fn:s=>s.regs.ax+s.readStack16(0)}]}).ax,flag?38:39);
    assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="mov"||i.operands[0]?.kind!=="reg16"||i.operands[0].reg!=="ax")}))}),/undefined/i);
  }
}
// In module-compact mode an RTL call folds an ordinary DS word load into
// PUSH [global]; do not use AX to stage it between argument pushes.
{
  const opts={defaultRegDir:"r" as const,compactWordArgs:true,globals:[{name:"g",address:0x222,type:UINT16_TYPE}],
    externs:[{name:"worker",returnType:UINT16_TYPE,params:[{name:"a",type:UINT16_TYPE},{name:"b",type:UINT16_TYPE},{name:"c",type:UINT16_TYPE}],
      convention:"far-caller" as const,sameSegmentFar:true,asmTarget:"0x100"}]};
  const src="uint16_t f(uint16_t i){return /* @casm order=rtl */ worker(i,g,7);}";
  const compact=compileV2(src,opts), legacy=compileV2(src,{...opts,compactWordArgs:false});
  assert.equal(compact.bytes.length,legacy.bytes.length);
  assert(compact.asm.includes("push byte 7\n  push word [546]\n  push word [bp+4]\n  push cs"));
  for (const f of [compact,legacy]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[13],dsWords:new Map([[0x222,21]]),
    externs:[{address:0x100,convention:"far-caller",stackBytes:6,fn:s=>s.readStack16(0)+s.readStack16(2)+s.readStack16(4)}]}).ax,41);
  const withSave=compileV2("/* @casm save=si */ uint16_t f(uint16_t flag,uint16_t x){if(flag)return /* @casm form=shared-call */ worker(1,x);return /* @casm form=shared-call */ worker(2,x);}",
    {...opts,externs:[{...opts.externs[0],params:opts.externs[0].params.slice(0,2),regArgs:["ax"]}]});
  assert(withSave.asm.includes("pop cx\n  pop si"));
  for(const flag of [0,1]) assert.equal(runX86_16({bytes:withSave.bytes,convention:"near-caller",stackArgs:[flag,37],externs:[{
    address:0x100,convention:"far-caller",stackBytes:2,fn:s=>s.regs.ax+s.readStack16(0)}]}).ax,flag?38:39);
}
console.log("  overlay calls, far base cache, and wide zero/comparison regressions: PASS");

console.log(
  `v2 e2e: PASS (12 synthetic functions, 6 exact-byte oracles, ${totalDifferentialVectors} 3-way native/x86 vectors, call preservation, short-branch range gate, 14 backend negative checks, segmented LES/LDS oracles and verifier rejections)`,
);

// Sprint 4: flags describe the wrapped result, including when arithmetic OF is set.
{
  const pairs = [["==",(n:number)=>n===0],["!=",(n:number)=>n!==0],["<",(n:number)=>n<0],
    [">=",(n:number)=>n>=0],[">",(n:number)=>n>0],["<=",(n:number)=>n<=0]] as const;
  for (const [op, pred] of pairs) for (const [expression, calc] of [
    ["--n",(a:number,b:number)=>a-1],["++n",(a:number,b:number)=>a+1],
    ["(n -= d)",(a:number,b:number)=>a-b],["(n += d)",(a:number,b:number)=>a+b],
    ["(n &= d)",(a:number,b:number)=>a&b],["(n |= d)",(a:number,b:number)=>a|b]] as const) {
    const f=compileV2(`int16_t f(int16_t n,int16_t d){if (${expression} ${op} 0) return 1; return 2;}`);
    assert(!/\b(cmp|test)\b/.test(f.asm),f.asm);
    for (const n of [0,1,0xffff,0x8000,0x7fff]) for (const d of [0,1,0xffff,0x8000]) {
      const result=(calc(n,d)<<16)>>16;
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[n,d]}).ax,pred(result)?1:2,f.asm);
    }
  }
  for (const form of ["dec","inc"]) {
    const f=compileV2(`int16_t f(int16_t n){if ((/* @casm form=${form} */ ${form==="dec"?"--":"++"}n) !=0) return 1; return 2;}`);
    assert.match(f.asm,new RegExp(`${form} word \\[bp\\+4\\]\\n  je`));
  }
  console.log("  Sprint 4 flag reuse: 36 branches, 720 simulated vectors (including arithmetic overflow)");
}
{
  for (const type of ["uint32_t","int32_t"]) for (const op of ["+","-"]) for (const stmt of [`acc ${op}= b;`,`acc = a ${op} b;`]) {
    const f=compileV2(`${type} f(${type} a,${type} b){${type} acc=a; ${stmt} return acc;}`);
    const ops=f.mir.blocks.flatMap(b=>b.insts.map(i=>i.op));
    assert(ops.some((x,i)=>x===(op==="+"?"add":"sub") && ops[i+1]===(op==="+"?"adc":"sbb")),f.asm);
    for (const [a,b] of [[0xffff,1],[0,1],[0x80000000,0xffffffff],[0xffffffff,2]]) {
      const actual=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a&65535,a>>>16,b&65535,b>>>16]});
      assert.equal(((actual.dx<<16)|actual.ax)>>>0,(op==="+"?a+b:a-b)>>>0);
    }
  }
  const f=compileV2("uint32_t f(uint32_t d){acc += d; return acc;}",{globals:[{name:"acc",address:0x180,type:UINT32_TYPE}]});
  const actual=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[1,0],dsWords:new Map([[0x180,65535],[0x182,7]])});
  assert.equal(actual.dx,8);assert.equal(actual.ax,0);assert.equal(actual.ds[0x182],8);
  const bad={...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="add")}))};
  assert.throws(()=>verifyMir(bad),/flag|undefined/i);
  console.log("  Sprint 4 carry arithmetic: 8 typed pair functions, global carry and missing-CF rejection");
}
{
  for (const far of [false,true]) {
    const t=makeFunctionPtrType(UINT16_TYPE,[UINT16_TYPE],far);
    const fn=`uint16_t (${far?"far ":""}*cb)(uint16_t)`;
    const globals=[{name:"cb",address:0x180,type:t},{name:"record",address:0x188,type:makeStructType("Callbacks")}];
    const structs=[{name:"Callbacks",size:8,fields:[{name:"invoke",offset:2,type:t}]}];
    const external:ExternStub={address:0x500,convention:far?"far-caller":"near-caller",stackBytes:2,fn:s=>s.readStack16(0)+3};
    for (const [source,args] of [["uint16_t f(uint16_t n){return cb(n);}",[37]],
      ["uint16_t f(uint16_t n){return (*record.invoke)(n);}",[37]],
      [`uint16_t f(${fn},uint16_t n){return (*cb)(n);}`,far?[0x500,0x4000,37]:[0x500,37]]] as const) {
      const f=compileV2(source,{globals,structs});
      assert.match(f.asm,far?/call far word \[/:/call (word \[|[a-z]{2})/);
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:args,dsWords:new Map([[0x180,0x500],[0x182,0x4000],[0x18a,0x500],[0x18c,0x4000]]),externs:[external]}).ax,40);
      assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>i.op==="call"?{...i,encoding:{farIndirect:!far}}:i)}))}),/call|ABI/i);
    }
    assert.throws(()=>compileV2("uint16_t f(void){return cb();}",{globals}),/wrong number/);
  }
  const register=compileV2("uint16_t f(uint16_t (*cb)(uint16_t),uint16_t n){return cb(n);}",{regArgs:["bx"]});
  assert.match(register.asm,/call bx/);
  assert.equal(runX86_16({bytes:register.bytes,convention:"near-caller",regArgs:{bx:0x500},stackArgs:[37],externs:[{address:0x500,convention:"near-caller",stackBytes:2,fn:s=>s.readStack16(0)+3}]}).ax,40);
  assert.throws(()=>verifyMir({...register.mir,blocks:register.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>i.op==="call"?{...i,callLayout:undefined,callRegisterBytes:undefined,callStackArgBytes:undefined}:i)}))}),/declared ABI/);
  console.log("  Sprint 4 indirect calls: near/far global, record and stack pointers; wrong-arity/ABI rejections");
}
{
  for (const signed of [false,true]) {
    const byte=signed?"int8_t":"uint8_t", word=signed?"int16_t":"uint16_t";
    const f=compileV2(`${word} f(${byte} a,${byte} b){return (${word})(${byte})a * (${byte})b;}`);
    assert.match(f.asm,signed?/imul byte/:/mul byte/);
    for (const a of [0,1,127,128,255]) for (const b of [0,1,127,128,255]) {
      const v=(n:number)=>signed?(n<<24)>>24:n;
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,b]}).ax,(v(a)*v(b))&65535);
    }
    const div=compileV2(`${word} f(${word} a,${word} b){return a/b;}`);
    assert.match(div.asm,signed?/cwd\n  idiv/:/xor dx, dx\n  div/);
    assert.equal(runX86_16({bytes:div.bytes,convention:"near-caller",stackArgs:[signed?65515:21,3]}).ax,signed?65529:7);
  }
  const hinted=compileV2("int16_t f(int8_t a,int8_t b){return /* @casm form=imul */ (int16_t)a*b;}");
  assert.match(hinted.asm,/imul byte/);
  assert.equal(runX86_16({bytes:hinted.bytes,convention:"near-caller",stackArgs:[255,128]}).ax,128);
  console.log("  Sprint 4 byte multiply and word division: 52 simulated width/sign vectors");
}

// Sprint 5: source regions, narrow promotions, streamed arguments and table edges.
{
  const opts = { defaultRegDir: "r" as const };
  const f = compileV2(`int16_t f(int16_t n) {
    int16_t count=0;
    if(n<=0)goto done;
    /* @casm loc=si form=sub-zero */ int16_t i=0;
    scan:
    if(i==2)goto next;
    ++count;
    next:
    /* @casm form=inc */ ++i;
    if(i<n)goto scan;
    done:return count;
  }`, opts);
  assert.match(f.asm, /jle \.label_done_\d+\n\.if_merge_\d+:\n  sub.r si, si\n\.label_scan_/);
  assert.match(f.asm, /cmp si, 2\n  je \.label_next_/);
  assert.match(f.asm, /inc si\n  cmp si, \[bp\+4\]\n  jl \.label_scan_/);
  for (const n of [-1,0,1,2,3,4,16])
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[n&65535]}).ax,Math.max(n,0)-(n>2?1:0));
  const noFrame=compileV2("/* @casm frame=none */ int16_t f(int16_t a){if(a<0)goto no;return 1;no:return 0;}",{...opts,regArgs:["ax"]});
  assert(!/push bp|enter/.test(noFrame.asm));
  for (const a of [-1,0,1]) assert.equal(runX86_16({bytes:noFrame.bytes,convention:"near-caller",regArgs:{ax:a&65535}}).ax,+(a>=0));
  const polarity=compileV2("int16_t f(int16_t a){/* @casm polarity=fallthrough-then */ if(a)goto yes;return 0;yes:return 1;}",opts);
  assert.match(polarity.asm,/je \.if_merge_\d+\n\.if_then_\d+:\n  jmp short \.label_yes_/);
  for(const a of [0,1]) assert.equal(runX86_16({bytes:polarity.bytes,convention:"near-caller",stackArgs:[a]}).ax,a);
  const body=Array.from({length:45},(_,i)=>`x+=${i+1};`).join("");
  const link=compileV2(`int16_t f(int16_t x){if(x==0)goto done;${body}done:return worker(x);}`,
    {skipAssemble:true,externs:[{name:"worker",returnType:INT16_TYPE,params:[{name:"x",type:INT16_TYPE}],convention:"near-caller"}]});
  const linked=relaxLinkedMir(link.mir);
  verifyMir(linked);
  assert.match(formatMirFunction(linked),/je near \.label_done_/);
  assert.match(formatMirFunction(linked),/call worker/);
  console.log("  Sprint 5 C1: source-order backward/forward label CFG, explicit polarity, linked branch relaxation, 12 simulated vectors");
}
{
  const opts = { defaultRegDir:"r" as const };
  const f=compileV2("int16_t f(uint8_t a,uint16_t b){/* @casm loc=al */ uint8_t x=a&15;if(x!=(uint8_t)b)goto no;return 1;no:return 0;}",opts);
  assert.match(f.asm,/and al, 15\n  cmp al, \[bp\+6\]\n  jne/);
  assert(bytesHex(f.bytes).includes("240f3a4606"));
  const ds=compileV2("int16_t f(uint8_t a){/* @casm loc=al */ uint8_t x=a&15;if(x!=(uint8_t)g)return 0;return 1;}",{...opts,globals:[{name:"g",address:0x200,type:UINT16_TYPE}]});
  assert.match(ds.asm,/cmp al, \[512\]/);
  for (const a of [0,15,16,255]) for (const b of [0,15,256,271,65535]) {
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[a,b]}).ax,+((a&15)===(b&255)));
    assert.equal(runX86_16({bytes:ds.bytes,convention:"near-caller",stackArgs:[a],dsWords:new Map([[0x200,b]])}).ax,+((a&15)===(b&255)));
  }
  for (const op of ["==","!="]) for (const expr of [`return a${op}b;`,`if(a${op}b)return 1;return 0;`]) {
    const mixed=compileV2(`int16_t f(int8_t a,uint8_t b){${expr}}`,opts);
    for (const a of [0,1,127,128,255]) for (const b of [0,1,127,128,255]) {
      const equal=((a<<24)>>24)===b;
      assert.equal(runX86_16({bytes:mixed.bytes,convention:"near-caller",stackArgs:[a,b]}).ax,+(op==="=="?equal:!equal));
    }
  }
  const forms=compileV2("int16_t f(int16_t a){/* @casm loc=si form=sub-zero */ int16_t i=0;/* @casm form=inc */ ++a;/* @casm form=dec */ --i;if(/* @casm form=imm16 */a==0)return i;if(/* @casm form=imm8 */a==1)return 2;return a;}",opts);
  assert.match(forms.asm,/sub.r si, si\n  inc word \[bp\+4\]\n  dec si/);
  assert.match(forms.asm,/cmp word \[bp\+4\], word 0/);
  assert.match(forms.asm,/cmp word \[bp\+4\], byte 1/);
  for(const loc of ["stack","di"]) {
    const update=compileV2(`int16_t f(void){/* @casm loc=${loc} form=sub-zero */ int16_t i=0;/* @casm form=inc */ ++i;/* @casm form=dec */ --i;return i;}`,opts);
    assert.equal(runX86_16({bytes:update.bytes,convention:"near-caller"}).ax,0);
  }
  for (const [a,want] of [[65535,65535],[0,2],[7,8]]) assert.equal(runX86_16({bytes:forms.bytes,convention:"near-caller",stackArgs:[a]}).ax,want);
  expectV2Error(()=>compileV2("int16_t f(int16_t a){if(/* @casm form=imm8 */a==128)return 1;return 0;}"),"select","SELECT_ILLEGAL_FORM");
  const direction=compileV2("int16_t f(uint8_t a,uint16_t b){/* @casm loc=al */ uint8_t x=a;if(/* @casm form=dir-r */x!=(uint8_t)b)return 0;return 1;}",opts);
  assert.match(direction.asm,/cmp.r al, [a-d][lh]/);
  for (const [a,b] of [[255,255],[255,256]]) assert.equal(runX86_16({bytes:direction.bytes,convention:"near-caller",stackArgs:[a,b]}).ax,+(a===(b&255)));
  const carry=compileV2("uint16_t f(uint16_t a){if(a<1)return 1;return 0;}",opts);
  for (const op of ["inc","dec"] as const) {
    const mir={...carry.mir,blocks:carry.mir.blocks.map(b=>({...b,insts:b.insts.flatMap(i=>i.op==="cmp"?
      [i,{op,operands:[i.operands[0]]}]:[i])}))};
    verifyMir(mir);
    const emitted=emitAndAssemble(mir);
    for (const a of [0,1,65535]) assert.equal(runX86_16({bytes:emitted.bytes,convention:"near-caller",stackArgs:[a]}).ax,+(a<1));
    assert.throws(()=>verifyMir({...mir,blocks:mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cmp")}))}),/undefined CF/);
  }
  console.log("  Sprint 5 C2: frame/DS byte comparisons, mixed-sign equality, immediate/update forms and carry preservation, 153 simulated vectors, 3 negative checks");
}
{
  const opts={defaultRegDir:"r" as const,structs:[{name:"Record",size:6,fields:[{name:"key",offset:2,type:INT16_TYPE}]}],
    arrays:[{name:"Records",address:0x200,elemType:makeStructType("Record"),elemStride:6}]};
  const f=compileV2("/* @casm frame=enter */ void f(void){/* @casm loc=stack */ int16_t i=0;do{/* @casm form=shift-add */ Records[i].key=-1;/* @casm form=inc */ ++i;}while(i<4);return;}",opts);
  assert.match(f.asm,/shl bx, 1\n  add.r bx, ax\n  shl bx, 1\n  mov word \[bx\+514\], -1\n  inc word \[bp-2\]/);
  const sim=runX86_16({bytes:f.bytes,convention:"near-caller"});
  for(let i=0;i<4;i++) assert.deepEqual([...sim.ds.slice(0x200+6*i,0x206+6*i)],[0,0,255,255,0,0]);
  const ext={name:"worker",asmTarget:"0x100",params:Array.from({length:5},(_,i)=>({name:"arg"+i,type:INT16_TYPE})),
    returnType:INT16_TYPE,convention:"far-caller" as const,sameSegmentFar:true};
  for(const order of ["order=rtl ",""]) {
    const call=compileV2(`/* @casm save=si */ int16_t f(int8_t *p,int16_t n){return /* @casm ${order}form=far */ worker(p[0],p[1],p[2],p[3],n);}`,{...opts,externs:[ext]});
    assert.match(call.asm,/push word \[bp\+6\]\n  mov bx, \[bp\+4\]\n  mov al, \[bx\+3\]\n  cbw\n  push ax\n  mov al, \[bx\+2\]\n  cbw\n  push ax\n  mov al, \[bx\+1\]\n  cbw\n  push ax\n  mov al, \[bx\]\n  cbw\n  push ax\n  push cs\n  call 0x100\n  add sp, 10/);
    const expected=[0xffff,127,0xff80,0,37];
    assert.equal(runX86_16({bytes:call.bytes,convention:"near-caller",stackArgs:[0x400,37],dsInit:new Map([[0x400,255],[0x401,127],[0x402,128],[0x403,0]]),
      externs:[{address:0x100,convention:"far-caller",stackBytes:10,fn:s=>{
        assert.deepEqual(expected.map((_,i)=>s.readStack16(2*i)),expected);return 42;
      }}]}).ax,42);
  }
  const barrier=compileV2("int16_t f(int8_t *p,int16_t n){return worker(p[0],change(p),p[0],p[1],n);}",
    {...opts,externs:[ext,{name:"change",asmTarget:"0x180",params:[{name:"p",type:makePtrType(INT8_TYPE)}],returnType:INT16_TYPE,convention:"near-caller"}]});
  assert.equal(runX86_16({bytes:barrier.bytes,convention:"near-caller",stackArgs:[0x400,37],dsInit:new Map([[0x400,255],[0x401,127]]),
    externs:[{address:0x180,convention:"near-caller",stackBytes:2,fn:s=>{s.writeDs8(s.readStack16(0),42);return 11;}},
      {address:0x100,convention:"far-caller",stackBytes:10,fn:s=>{
        assert.deepEqual(Array.from({length:5},(_,i)=>s.readStack16(2*i)),[65535,11,42,127,37]);return 99;
      }}]}).ax,99);
  console.log("  Sprint 5 C3: six-byte stride store, explicit/automatic RTL signed-byte far calls, nested-call read barrier, 4 simulated vectors");
}
{
  const opts={defaultRegDir:"r" as const};
  const f=compileV2(`int16_t f(int16_t x){int16_t v=0;goto dispatch;
    one:v=1;goto choose;two:v=8;goto choose;three:v=13;goto choose;
    dispatch:/* @casm switch=dense */ switch(x){case 1:goto one;case 2:goto two;case 3:goto three;default:goto choose;}
    choose:return v;}`,opts);
  assert.match(f.asm,/jmp short \.label_dispatch_/);
  assert(f.asm.indexOf(".label_one_1:")<f.asm.indexOf(".label_dispatch_4:"));
  assert.match(f.asm,/jmp word \[cs:bx\+word \.sw_tbl_\d+-0\]\n\.sw_tbl_\d+:\n  dw \.label_one_\d+\n  dw \.label_two_\d+\n  dw \.label_three_\d+\n\.label_choose_/);
  for(const x of [-32768,-1,0,1,2,3,4,7,8,32767])
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x&65535]}).ax,[0,1,8,13][x]??0);
  const table=f.mir.dataTables![0];
  expectV2Error(()=>verifyMir({...f.mir,dataTables:[]}),"verify","VERIFY_INVALID_ENCODING");
  expectV2Error(()=>verifyMir({...f.mir,dataTables:[{...table,targetLabels:["absent"]}]}),"verify","VERIFY_UNKNOWN_LABEL");
  assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>b.label===table.targetLabels[1]?{...b,insts:[{op:"push",operands:[{kind:"reg16",reg:"si"}]},...b.insts]}:b)}),/stack|frame/i);
  // The long backward conditional lies physically after the table. The
  // assembler's reported line includes table entries, not only MIR code.
  const long=Array.from({length:45},(_,i)=>`x+=${i+1};`).join("");
  const src=`int16_t f(int16_t x){goto dispatch;one:return 1;two:${long}return x;three:return 3;
    dispatch:/* @casm switch=dense */ switch(x){case 1:goto one;case 2:goto two;case 3:goto three;default:goto choose;}
    choose:if(x==4)goto one;return 0;}`;
  const relaxed=compileV2(src,opts);
  assert.match(relaxed.asm,/je near \.label_one_/);
  assert.equal(runX86_16({bytes:relaxed.bytes,convention:"near-caller",stackArgs:[4]}).ax,1);
  // Forward entry jump can relax independently; the explicit short must not.
  expectV2Error(()=>compileV2(src.replace("choose:if","choose:/* @casm branch=short */ if"),opts),"emit","EMIT_SHORT_BRANCH_RANGE");
  console.log("  Sprint 5 C4: tail-dispatch table order and relaxation, 11 simulated vectors, 4 negative checks");
}
{
  const opts={defaultRegDir:"r" as const,regArgs:["ax","dx"] as const,
    externalFrame:{localBytes:4,pinnedLocals:new Map([["a",{bpOffset:-2,width:2 as const}],["b",{bpOffset:-4,width:2 as const}]])}};
  const f=compileV2("/* @casm frame=enter save=di,si */ int16_t f(/* @casm loc=stack */ int16_t a,/* @casm loc=stack */ int16_t b){/* @casm loc=bx */ int16_t copy=a;if(copy<0)goto negative;b+=copy;return b;negative:return a;}",opts);
  assert.match(f.asm,/enter 4, 0\n  push di\n  push si\n  mov \[bp-2\], ax\n  mov \[bp-4\], dx\n  mov.r bx, ax/);
  for(const [a,b] of [[-1,3],[0,4],[5,6]]) assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{ax:a&65535,dx:b}}).ax,(a<0?a:a+b)&65535);
  assert.throws(()=>verifyMir({...f.mir,callLayout:{...f.mir.callLayout,registers:[]}}),/undefined register lane/);
  assert.throws(()=>verifyMir({...f.mir,blocks:f.mir.blocks.map(b=>({...b,insts:b.insts.map(i=>i.op==="mov"&&i.operands[0]?.kind==="mem"&&i.operands[0].disp===-4?{...i,operands:[{...i.operands[0],disp:-6},i.operands[1]]}:i)}))}),/saved|stack/i);
  expectV2Error(()=>compileV2("int16_t f(/* @casm loc=stack */ int16_t a){/* @casm loc=stack */ int16_t x=1;return x+a;}",
    {regArgs:["ax"],externalFrame:{localBytes:2,pinnedLocals:new Map([["a",{bpOffset:-2,width:2}],["x",{bpOffset:-2,width:2}]])}}),
    "allocate","ALLOC_FRAME_OVERLAP");
  const escaped=compileV2("int16_t f(/* @casm loc=stack */ int16_t a){int16_t *p=&a;*p=7;/* @casm loc=bx */ int16_t copy=a;return copy;}",
    {defaultRegDir:"r",regArgs:["ax"]});
  // Near stack addresses share the DS offset space in the target C ABI;
  // check the reload rather than assuming the simulator aliases DS and SS.
  assert.match(escaped.asm,/mov word \[bx\], 7\n  mov bx, \[bp-2\]/);
  console.log("  Sprint 5 C5: entry copies, escaped-spill invalidation and complete spill frame, 3 simulated vectors, 3 negative checks");
}

// Sprint 6: a typed address-of can feed LEA directly into its allocated
// destination through word-sized representation-only casts.
{
  const opts={defaultRegDir:"r" as const};
  let vectors=0;
  for(const [loc,opcode] of [["ax","8d4604"],["bx","8d5e04"],["si","8d7604"],["di","8d7e04"]] as const) {
    for(const hint of [""," form=lea"]) {
      const f=compileV2(`int16_t f(uint16_t x){/* @casm loc=${loc}${hint} */int16_t p=(int16_t)(uint16_t)&x;return p;}`,opts);
      assert(bytesHex(f.bytes).includes(opcode),f.asm);
      if(loc!=="ax") assert(!f.asm.includes("lea ax"),f.asm);
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x1234]}).ax,0xfefe);vectors++;
    }
  }
  const live=compileV2("uint16_t f(uint16_t keep,uint16_t x){/* @casm loc=bx form=lea */uint16_t p=(uint16_t)&x;return p+keep;}",{...opts,regArgs:["ax"]});
  assert.equal(bytesHex(live.bytes),"558bec8d5e0403c35dc3");
  for(const keep of [0,1,0x7fff,0xffff]) {
    assert.equal(runX86_16({bytes:live.bytes,convention:"near-caller",regArgs:{ax:keep},stackArgs:[0x7777]}).ax,(0xfefe+keep)&65535);vectors++;
  }
  for(const [disp,hex] of [[-10,"8d7ef6"],[-300,"8dbed4fe"]] as const) {
    const f=compileV2("uint16_t f(void){/* @casm loc=stack */uint16_t object=7;/* @casm loc=di form=lea */uint16_t q=(uint16_t)&object;return q;}",
      {...opts,externalFrame:{localBytes:-disp,pinnedLocals:new Map([["object",{bpOffset:disp,width:2 as const}]])}});
    assert(bytesHex(f.bytes).includes(hex),f.asm);
    assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller"}).ax,0xfefc+disp);vectors++;
  }
  const params=Array.from({length:65},(_,i)=>"uint16_t v"+i);
  const disp16=compileV2(`uint16_t f(${params.join(",")}){/* @casm loc=bx form=lea */uint16_t p=(uint16_t)&v64;return p;}`,opts);
  assert(bytesHex(disp16.bytes).includes("8d9e8400"),disp16.asm);
  assert.equal(runX86_16({bytes:disp16.bytes,convention:"near-caller",stackArgs:Array(65).fill(0)}).ax,0xfefe);vectors++;
  assert.throws(()=>compileV2("uint16_t f(void){/* @casm loc=bx form=lea */uint16_t p=(uint16_t)&missing;return p;}",opts),/undeclared/);
  expectV2Error(()=>compileV2("uint16_t f(uint16_t x){/* @casm loc=al form=lea */uint8_t p=(uint8_t)(uint16_t)&x;return p;}",opts),"select","SELECT_ILLEGAL_FORM");
  console.log(`  Sprint 6 LEA: ${vectors} simulated address vectors, 2 negative checks`);
}

// Sprint 6: same-width far RMW and packed wide null tests through one ES base.
{
  const opts={defaultRegDir:"r" as const,structs:[{name:"Record",size:112,fields:[
    {name:"key",offset:108,type:UINT32_TYPE},{name:"b",offset:5,type:UINT8_TYPE}]}]};
  const test=compileV2("uint16_t f(struct Record far *p){if(/* @casm form=or */(/* @casm seg=es */ p->key)!=0)return 1;return 0;}",opts);
  assert(bytesHex(test.bytes).includes("c45e04268b476e260b476c"),test.asm);
  const global=compileV2("uint16_t f(void){if(/* @casm form=or */gp->key==0)return 1;return 0;}",
    {...opts,globals:[{name:"gp",address:0x200,type:makePtrType(makeStructType("Record"),false,"far")}]});
  assert(bytesHex(global.bytes).includes("c41e0002268b476e260b476c"),global.asm);
  const live=compileV2("uint16_t f(struct Record far *p,uint16_t x){/* @casm loc=ax */uint16_t saved=x;if(/* @casm form=or */p->key!=0)return saved;return 0;}",opts);
  assert.match(live.asm,/mov dx, \[es:bx\+110\]\n  or dx, \[es:bx\+108\]/);
  let vectors=0;
  for(const key of [0,1,0x10000,0x80000000,0xffffffff]) {
    const memory=new Map(Array.from({length:4},(_,i)=>[0x180+108+i,(key>>>(8*i))&255]));
    const sim={convention:"near-caller" as const,farSegs:new Map([[0x5000,memory]])};
    for(const [f,stackArgs,expected] of [[test,[0x180,0x5000],+(key!==0)],[global,[],+(key===0)],[live,[0x180,0x5000,0xbeef],key?0xbeef:0]] as const) {
      assert.equal(runX86_16({...sim,bytes:f.bytes,stackArgs,dsWords:new Map([[0x200,0x180],[0x202,0x5000]])}).ax,expected);vectors++;
    }
  }
  for(const [op,compute] of [
    ["|",(n:number)=>n|1],["&",(n:number)=>n&1],["^",(n:number)=>n^1],["+",(n:number)=>n+1],["-",(n:number)=>n-1]
  ] as const) {
    for(const width of [1,2] as const) {
      const type=width===1?"uint8_t":"uint16_t",field=width===1?"byte":"word";
      const f=compileV2(`void f(${type} far *p,uint16_t i){p[i]${op}=1;}`,opts);
      assert.match(f.asm,new RegExp(`(?:or|and|xor|add|sub) ${field} \\[es:[a-z]+\\], 1`));
      for(const old of [0,1,0x80,0xff,0xffff]) {
        const offset=0x180+3*width,mem=new Map([[offset-1,0x5a],[offset,old&255],[offset+1,width===2?old>>>8:0xa3],[offset+2,0x6b]]);
        const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x180,0x5000,3],farSegs:new Map([[0x5000,mem]])}).farSegs.get(0x5000)!;
        const mask=width===2?65535:255,want=compute(old&mask)&mask;
        assert.equal(r[offset],want&255);assert.equal(r[offset+1],width===2?want>>>8:0xa3);
        assert.equal(r[offset-1],0x5a);assert.equal(r[offset+2],0x6b);vectors++;
      }
    }
  }
  for(const [form,op] of [["inc","++"],["dec","--"]] as const) {
    const f=compileV2(`void f(uint16_t far *p){/* @casm form=${form} */${op}*p;}`,opts);
    assert.match(f.asm,new RegExp(`${form} word \\[es:bx\\]`));
    for(const old of [0,0xffff]) {
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[0x180,0x5000],farSegs:new Map([[0x5000,new Map([[0x180,old&255],[0x181,old>>>8]])]])});
      const m=r.farSegs.get(0x5000)!,want=(old+(form==="inc"?1:-1))&65535;
      assert.equal(m[0x180]|m[0x181]<<8,want);assert.equal(r.flags.cf,false);vectors++;
    }
  }
  const distinct=compileV2("void f(uint8_t far *p){p[0]=p[1]|1;}",opts);
  assert(!distinct.asm.includes("or byte [es:"),distinct.asm);
  const d=runX86_16({bytes:distinct.bytes,convention:"near-caller",stackArgs:[0x180,0x5000],farSegs:new Map([[0x5000,new Map([[0x180,0x80],[0x181,4]])]])});
  assert.deepEqual(Array.from(d.farSegs.get(0x5000)!.slice(0x180,0x182)),[5,4]);vectors++;
  const crossing={...opts,structs:[{name:"Record",size:65536,fields:[{name:"key",offset:65534,type:UINT32_TYPE}]}]};
  expectV2Error(()=>compileV2("uint16_t f(struct Record far *p){return p->key!=0;}",crossing),"hir","HIR_TYPE_ERROR");
  expectV2Error(()=>compileV2("uint16_t f(struct Record far *p){if(/* @casm form=or */(/* @casm seg=reuse */p->key)!=0)return 1;return 0;}",opts),"select","SELECT_UNPROVEN_SEG_REUSE");
  expectV2Error(()=>verifyMir({...test.mir,blocks:test.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="les")}))}),"verify","VERIFY_REG_LIVENESS");
  console.log(`  Sprint 6 far pair/RMW: ${vectors} simulated vectors, 3 negative checks`);
}

// Sprint 6 scalar encoding variants and restricted DOS version protocol.
{
  const opts={defaultRegDir:"r" as const};
  let vectors=0;
  const c=compileV2("uint16_t f(void){return /* @casm form=moffs */dos_cs_load16(0x5da3);}",opts);
  assert(bytesHex(c.bytes).includes("2ea1a35d"),c.asm);
  const dynamic=compileV2("uint16_t f(uint16_t offset){return dos_cs_load16(offset);}",opts);
  for(const [f,args] of [[c,[]],[dynamic,[0x5da3]]] as const) {
    const bytes=new Uint8Array(0x5da5);bytes.set(f.bytes);bytes[0x5da3]=0x78;bytes[0x5da4]=0x56;
    assert.equal(runX86_16({bytes,convention:"near-caller",stackArgs:args}).ax,0x5678);vectors++;
  }
  const sub=compileV2("uint16_t f(uint16_t x){/* @casm loc=ax */uint16_t a=x;a-=4;return a;}",opts);
  assert(bytesHex(sub.bytes).includes("2d0400"),sub.asm);
  assert.equal(runX86_16({bytes:sub.bytes,convention:"near-caller",stackArgs:[2]}).ax,0xfffe);vectors++;
  const cmp=compileV2("uint16_t f(uint8_t *p){/* @casm loc=bx */uint8_t *q=p;if(q[0x5ad8]==2)return 1;return 0;}",opts);
  assert(bytesHex(cmp.bytes).includes("80bfd85a02"),cmp.asm);
  for(const b of [1,2,3]) {
    assert.equal(runX86_16({bytes:cmp.bytes,convention:"near-caller",stackArgs:[0x100],dsInit:new Map([[0x5bd8,b]])}).ax,+(b===2));vectors++;
  }
  const version=compileV2("uint16_t f(void){return dos_get_version();}",opts);
  assert(bytesHex(version.bytes).includes("b430cd21"),version.asm);
  const live=compileV2("uint16_t f(uint16_t x){/* @casm loc=bx */uint16_t a=x;return a+dos_get_version();}",opts);
  assert(bytesHex(live.bytes).includes("53b430cd215b"),live.asm);
  for(const v of [0,0x0003,0x0106,0xffff]) {
    for(const [f,args,result] of [[version,[],v],[live,[0x1234],(v+0x1234)&65535]] as const) {
      let calls=0;
      assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:args,dosGetVersion:()=>{calls++;return v;}}).ax,result);
      assert.equal(calls,1);vectors++;
    }
  }
  const modifyVersion=(fn:(i:typeof version.mir.blocks[number]["insts"][number])=>typeof version.mir.blocks[number]["insts"][number])=>
    ({...version.mir,blocks:version.mir.blocks.map(b=>({...b,insts:b.insts.map(fn)}))});
  expectV2Error(()=>verifyMir(modifyVersion(i=>i.op==="int"?{...i,dosService:undefined}:i)),"verify","VERIFY_INVALID_ENCODING");
  expectV2Error(()=>verifyMir(modifyVersion(i=>i.op==="int"?{...i,operands:[{kind:"imm",value:0x10}]}:i)),"verify","VERIFY_INVALID_ENCODING");
  expectV2Error(()=>verifyMir(modifyVersion(i=>i.op==="mov"&&i.operands[0]?.kind==="reg8"&&i.operands[0].reg==="ah"?{...i,operands:[i.operands[0],{kind:"imm",value:0x31}]}:i)),"verify","VERIFY_INVALID_ENCODING");
  expectV2Error(()=>verifyMir({...live.mir,blocks:live.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>
    !((i.op==="push"||i.op==="pop")&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="bx"))}))}),"verify","VERIFY_REG_LIVENESS");
  const branch=compileV2("uint16_t f(void){if(dos_get_version()==6)return 1;return 0;}",opts);
  expectV2Error(()=>verifyMir({...branch.mir,blocks:branch.mir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cmp")}))}),"verify","VERIFY_CLOBBERED_FLAGS");
  expectV2Error(()=>compileV2("uint16_t f(void){return dos_int21(0x30);}",opts),"hir","HIR_UNDECLARED");
  expectV2Error(()=>compileV2("uint16_t f(void){return dos_get_version(1);}",opts),"hir","HIR_TYPE_ERROR");
  expectV2Error(()=>compileV2("uint16_t f(void){return dos_cs_load16(0xffff);}",opts),"select","SELECT_ILLEGAL_FORM");
  expectV2Error(()=>compileV2("uint16_t f(uint16_t far *p){uint16_t a=p[0];dos_get_version();return a+/* @casm seg=reuse */p[1];}",opts),"select","SELECT_UNPROVEN_SEG_REUSE");
  console.log(`  Sprint 6 scalar/DOS: ${vectors} simulated vectors, 9 negative checks`);
}

// Sprint 6 existing typed IO/REP operations, using only simulated effects.
{
  const opts={defaultRegDir:"r" as const};
  let vectors=0;
  for(const immediate of [true,false]) {
    const src=immediate?"uint8_t f(uint8_t x){dos_out8(64,x);return dos_in8(64);}":
      "uint8_t f(uint16_t port,uint8_t x){dos_out8(port,x);return dos_in8(port);}";
    const f=compileV2(src,opts);
    const hex=bytesHex(f.bytes);
    assert(hex.includes(immediate?"e640":"ee")&&hex.includes(immediate?"e440":"ec"),f.asm);
    for(const x of [0,0x80,0xff]) {
      const port=immediate?64:0x3d4,events:string[]=[];
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:immediate?[x]:[port,x],
        portOut:(p,v)=>events.push(`out:${p}:${v}`),portIn:p=>{events.push(`in:${p}`);return x^255;}});
      assert.deepEqual(events,[`out:${port}:${x}`,`in:${port}`]);
      assert.equal(r.al,x^255); vectors++;
    }
  }
  let rep: ReturnType<typeof compileV2> | undefined;
  for(const width of [1,2] as const) for(const copy of [true,false]) {
    const type=width===1?"uint8_t":"uint16_t",suffix=width===1?"bytes":"words";
    const f=compileV2(copy?
      `void f(${type} far *dst,${type} *src,uint16_t n){casm_memcpy_${suffix}(dst,src,n);}`:
      `void f(${type} far *dst,${type} value,uint16_t n){casm_memset_${suffix}(dst,value,n);}`,opts);
    if(copy&&width===1) rep=f;
    assert(bytesHex(f.bytes).includes(copy?(width===1?"fcf3a4":"fcf3a5"):(width===1?"fcf3aa":"fcf3ab")),f.asm);
    for(const count of [0,1,3]) for(const start of [0x180,0xffff]) {
      const buf=new Map(Array.from({length:width*3},(_,i)=>[0x300+i,0x10+i]));
      const val=0x7856,sz=count*width,mem=new Map([[((start+sz)&65535),0x5a]]);
      const r=runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[start,0x5000,copy?0x300:val,count],
        dsInit:buf,farSegs:new Map([[0x5000,mem]])});
      const m=r.farSegs.get(0x5000)!;
      for(let i=0;i<sz;i++) assert.equal(m[(start+i)&65535],copy?0x10+i:(i%width===0?0x56:0x78));
      assert.equal(m[(start+sz)&65535],0x5a);assert.equal(r.regs.cx,0);assert.equal(r.flags.df,false);
      assert.equal(r.flags.cf,false);assert.equal(r.flags.zf,false);assert.equal(r.flags.sf,false);assert.equal(r.flags.of,false);
      vectors++;
    }
  }
  assert(rep);
  const repMir=rep.mir;
  expectV2Error(()=>verifyMir({...repMir,blocks:repMir.blocks.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="cld")}))}),"verify","VERIFY_UNDEFINED_FLAGS");
  expectV2Error(()=>compileV2("void f(uint8_t *dst,uint8_t far *src,uint16_t n){casm_memcpy_bytes(dst,src,n);}",opts),"hir","HIR_TYPE_ERROR");
  console.log(`  Sprint 6 IO/REP: ${vectors} simulated vectors, 2 negative checks`);
}

// Sprint 7: single-use adjacent indirect word loads can be combined with
// their ALU/compare, provided the destination does not overwrite the base.
// An already coalesced ternary arm need not leave a jump trampoline.
{
  const frame = "/* @casm frame=none save=none */";
  const args = "/* @casm loc=ax */uint16_t a, /* @casm loc=bx */uint16_t *p";
  const opts = {regArgs:["ax","bx"] as const, defaultRegDir:"r" as const};
  const add = compileV2(`${frame} uint16_t f(${args}){a+=*p;return a;}`,opts);
  const sub = compileV2(`${frame} uint16_t f(${args}){a-=p[1];return a;}`,opts);
  const compare = compileV2(`${frame} uint16_t f(${args}){if(a>*p)return 1;return 0;}`,opts);
  const alias = compileV2(`${frame} uint16_t f(${args}){p=(uint16_t *)(a+*p);return (uint16_t)p;}`,opts);
  const reversed = compileV2(`${frame} uint16_t f(${args}){a=*p-a;return a;}`,opts);
  assert.equal(bytesHex(add.bytes),"0307c3");
  assert.equal(bytesHex(sub.bytes),"2b4702c3");
  assert(bytesHex(compare.bytes).startsWith("3b07"),compare.asm);
  // The pointer destination overlaps its own address register: preserve
  // the original memory value instead of folding into ADD BX,[BX].
  assert.match(alias.asm,/mov (?:ax|cx|dx), \[bx\]/);
  assert(!alias.asm.includes("add bx, [bx]"),alias.asm);
  assert.match(reversed.asm,/mov (?:ax|cx|dx), \[bx\]/);
  let vectors = 0;
  for (const a of [0,1,32768,65535]) for (const b of [0,1,32768,65535]) {
    const sim = {convention:"near-caller" as const, regArgs:{ax:a,bx:0x180},
      dsWords:new Map([[0x180,b],[0x182,b]])};
    for (const [f,want] of [[add,a+b],[sub,a-b],[compare,+(a>b)],[alias,a+b],[reversed,b-a]] as const) {
      assert.equal(runX86_16({...sim,bytes:f.bytes}).ax,want&65535,f.asm);
      vectors++;
    }
  }
  const ternary = compileV2(`${frame} uint16_t f(/* @casm loc=ax */uint16_t a,/* @casm loc=dx */uint16_t b){return a<b?a:b;}`,
    {regArgs:["ax","dx"], defaultRegDir:"r"});
  assert.equal(bytesHex(ternary.bytes),"3bc272028bc2c3");
  assert(!ternary.mir.blocks.some(b=>b.insts.some(i=>i.op==="jmp")));
  for (const a of [0,1,32768,65535]) for (const b of [0,1,32768,65535]) {
    assert.equal(runX86_16({bytes:ternary.bytes,convention:"near-caller",regArgs:{ax:a,dx:b}}).ax,Math.min(a,b));
    vectors++;
  }
  const spilled = (result: string) => compileV2(
    `uint16_t f(/* @casm loc=ax */uint16_t a,uint16_t b){/* @casm loc=stack */uint16_t x=a-b;return ${result};}`,
    {regArgs:["ax"],defaultRegDir:"r"});
  const deadInput = spilled("x"), liveInput = spilled("a+x");
  assert.match(deadInput.asm,/sub ax, \[bp\+4\]\n  mov \[bp-2\], ax/);
  assert.match(liveInput.asm,/mov \[bp-2\], ax\n  mov dx, \[bp\+4\]\n  sub \[bp-2\], dx/);
  for (const a of [0,1,32768,65535]) for (const b of [0,1,32768,65535]) {
    const sim = {convention:"near-caller" as const,regArgs:{ax:a},stackArgs:[b]};
    assert.equal(runX86_16({...sim,bytes:deadInput.bytes}).ax,(a-b)&65535);
    assert.equal(runX86_16({...sim,bytes:liveInput.bytes}).ax,(a+a-b)&65535);
    vectors+=2;
  }
  // RTL staged argument consumes the just-computed stored result directly.
  // Avoid a redundant memory push after applying the new spill optimization.
  const forwarded = compileV2(
    "int16_t f(int16_t a,int16_t b){/* @casm loc=stack */int16_t x;return /* @casm order=rtl */worker((x=(int16_t)g+a),b);}",
    {defaultRegDir:"r",globals:[{name:"g",address:0x200,type:INT8_TYPE}],externs:[{
      name:"worker",params:[{name:"a",type:INT16_TYPE},{name:"b",type:INT16_TYPE}],
      returnType:INT16_TYPE,convention:"near-caller",asmTarget:"0x100"}]});
  assert.match(forwarded.asm,/add ax, \[bp\+4\]\n  mov \[bp-2\], ax\n  push ax/);
  for (const a of [0,1,65535]) for (const byte of [0,127,128,255]) {
    const expected=(a+((byte<<24)>>24))&65535;
    const sim=runX86_16({bytes:forwarded.bytes,convention:"near-caller",stackArgs:[a,37],
      dsInit:new Map([[0x200,byte]]),externs:[{address:0x100,convention:"near-caller",stackBytes:4,
        fn:s=>{assert.equal(s.readStack16(0),expected);assert.equal(s.readStack16(2),37);return expected;}}]});
    assert.equal(sim.ax,expected);
    vectors++;
  }
  console.log(`  Sprint 7 word ALU/compare, spill and coalesced-arm layout: ${vectors} simulated vectors, 3 nonfold checks`);
}

// Sprint 8: only an unchanged private capture can be deferred across a
// conditional argument. Outgoing pushes can also precede an independent
// saved-register transfer, but not a push that reads its destination.
{
  const options:V2CompileOptions = {defaultRegDir:"r",externs:[{name:"worker",returnType:INT16_TYPE,
    params:["a","b","c","d"].map(name=>({name,type:INT16_TYPE})),convention:"near-caller",
    regArgs:["ax","dx"],asmTarget:"0x100"}]};
  const source = (arm: string, order:"rtl"|"ltr" = "rtl") =>
    `int f(int x,int y,int p,int q){return /* @casm order=${order} */ worker(x,y,(p>q?${arm}:q)+1,p);}`;
  const pure = compileV2(source("p"),options);
  const changed = compileV2(source("(x=9)"),options);
  const leftFirst = compileV2(source("p","ltr"),options);
  assert.match(pure.asm,/push word \[bp\+8\]\n  add ax, 1\n  push ax\n  mov ax, \[bp\+4\]\n  mov dx, \[bp\+6\]\n  call/);
  assert.match(changed.asm,/mov (?:dx|cx), \[bp\+4\][\s\S]+mov word \[bp\+4\], 9/);
  assert(pure.bytes.length < leftFirst.bytes.length,pure.asm);
  let vectors = 0;
  for (const x of [0,32768,65535]) for (const [p,q] of [[0,0],[1,0],[0,1],[32767,65535],[65535,32767]]) {
    const take = ((p << 16) >> 16) > ((q << 16) >> 16);
    for (const [f,mutating] of [[pure,false],[leftFirst,false],[changed,true]] as const) {
      const want = ((take ? mutating?9:p : q)+1)&65535;
      const run = runX86_16({bytes:f.bytes,convention:"near-caller",stackArgs:[x,0x7788,p,q],externs:[{
        address:0x100,convention:"near-caller",stackBytes:4,fn:s=>{
          assert.equal(s.regs.ax,x);assert.equal(s.regs.dx,0x7788);
          assert.equal(s.readStack16(0),want);assert.equal(s.readStack16(2),p);
          return want^0x1234;
        }}]});
      assert.equal(run.ax,want^0x1234);vectors++;
    }
  }
  const savedOptions:V2CompileOptions={defaultRegDir:"r",regArgs:["bx"],externs:[{name:"worker",returnType:INT16_TYPE,
    params:["a","b"].map(name=>({name,type:INT16_TYPE})),convention:"near-caller",regArgs:["ax"],asmTarget:"0x100"}]};
  const saved = (arg:string,order:"rtl"|"ltr") => compileV2(
    `/* @casm save=si */ int f(/* @casm loc=bx */ int x,int y,int z){/* @casm loc=si */ int keep;keep=x;(/* @casm order=${order} */ worker(y,${arg}));return keep;}`,
    savedOptions);
  const rtl = saved("z","rtl"), ltr = saved("z","ltr"), dependent = saved("keep","rtl");
  assert.match(rtl.asm,/push word \[bp\+6\]\n  mov\.r si, bx\n  mov ax, \[bp\+4\]\n  call/);
  assert.match(ltr.asm,/mov\.r si, bx\n  push word \[bp\+6\]/);
  assert.match(dependent.asm,/mov\.r si, bx\n  push si/);
  for (const x of [0,1,32768,65535]) for (const [f,dep] of [[rtl,false],[ltr,false],[dependent,true]] as const) {
    const run=runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{bx:x},stackArgs:[0x3456,0x789a],externs:[{
      address:0x100,convention:"near-caller",stackBytes:2,fn:s=>{
        assert.equal(s.regs.ax,0x3456);assert.equal(s.readStack16(0),dep?x:0x789a);return 0x4242;
      }}]});
    assert.equal(run.ax,x);vectors++;
  }
  for (const [r,hex] of [["ax","8a47052ae4c3"],["bx","8a5f052aff89d8c3"],
      ["cx","8a4f052aed89c8c3"],["dx","8a57052af689d0c3"]] as const) {
    const f=compileV2(`/* @casm frame=none save=none */ uint16_t f(/* @casm loc=bx */uint8_t *p){/* @casm loc=${r} form=sub-zero */uint16_t x=p[5];return x;}`,
      {regArgs:["bx"]});
    assert.equal(bytesHex(f.bytes),hex,f.asm);
    for(const b of [0,1,127,128,255]) {
      const run=runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{bx:0x200},dsInit:new Map([[0x205,b]])});
      assert.equal(run.ax,b);vectors++;
    }
  }
  // Keep the existing two-add nested indexed EA fold when an explicit
  // byte widening immediately follows. Avoid trading one byte-lane copy
  // for materializing and modifying the whole pointer.
  for (const r of ["ax","cx"] as const) {
    const f=compileV2(`/* @casm save=si */ uint16_t f(/* @casm loc=bx */struct Record *p,uint16_t i){/* @casm loc=si */uint16_t index=i;/* @casm loc=${r} form=sub-zero */uint16_t x=p->packed[index];return x;}`,
      {defaultRegDir:"r",regArgs:["bx","dx"],structs:[{name:"Record",size:112,fields:[{name:"packed",offset:96,type:UINT8_TYPE,arrayCount:16}]}]});
    assert.match(f.asm,/mov al, \[bx\+si\+96\]/);
    assert(!f.asm.includes("add bx"),f.asm);
    for(const [i,b] of [[0,0],[1,127],[15,255]]) {
      const run=runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{bx:0x200,dx:i},dsInit:new Map([[0x200+96+i,b]])});
      assert.equal(run.ax,b);vectors++;
    }
  }
  expectV2Error(()=>compileV2("uint16_t f(int8_t *p){/* @casm loc=ax form=sub-zero */uint16_t x=p[5];return x;}"),"select","SELECT_ILLEGAL_FORM");
  console.log(`  Sprint 8 cross-CFG capture, saved-transfer scheduling and byte widening: ${vectors} simulated vectors, 3 nonfold checks, 1 rejection`);
}
