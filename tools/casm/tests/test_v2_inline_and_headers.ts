// Isolated tests for `static inline` AST expansion + shared C headers (enum, struct, header guards).
import assert from "node:assert/strict";
import { mkdtempSync, writeFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { execFileSync } from "node:child_process";
import { compileV2 } from "../lib/v2/driver.ts";
import { INT16_TYPE } from "../lib/v2/ir.ts";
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

test("1. Expression static inline preserves @casm hints and matches hand-written bytes identically", () => {
  const inlineHelper = {
    name: "select_if_zero_i16",
    source: `static inline int16_t select_if_zero_i16(uint16_t v, int16_t mask, int16_t base) {
      return ((-(int16_t)(/* @casm form=imm16 */ v < 1)) & mask) + base;
    }`,
  };
  const viaInline = compileV2(
    `int16_t f(uint16_t x) { return select_if_zero_i16(x, -12, 13); }`,
    { defaultRegDir: "r", inlineFuncs: [inlineHelper] },
  );
  const direct = compileV2(
    `int16_t f(uint16_t x) { return ((-(int16_t)(/* @casm form=imm16 */ x < 1)) & -12) + 13; }`,
    { defaultRegDir: "r" },
  );
  assert.deepEqual(viaInline.bytes, direct.bytes, `viaInline:\n${viaInline.asm}\ndirect:\n${direct.asm}`);
  assert.equal(runX86_16({ bytes: viaInline.bytes, convention: "near-caller", stackArgs: [0] }).ax, 1);
  assert.equal(runX86_16({ bytes: viaInline.bytes, convention: "near-caller", stackArgs: [5] }).ax, 13);
});

test("2. Multi-statement static inline with locals and goto labels is hygienic across multiple calls", () => {
  const clampHelper = {
    name: "clamp_range",
    source: `static inline int16_t clamp_range(int16_t v, int16_t lo, int16_t hi) {
      int16_t out = v;
      if (out < lo) { out = lo; goto done; }
      if (out > hi) out = hi;
    done:
      return out;
    }`,
  };
  const f = compileV2(
    `int16_t f(int16_t a, int16_t b) {
       int16_t x = clamp_range(a, 0, 10);
       int16_t y = clamp_range(b, -5, 5);
       return x + y;
     }`,
    { defaultRegDir: "r", inlineFuncs: [clampHelper] },
  );
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [-3, 99] }).ax, 5);
  assert.equal((runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [4, -10] }).ax << 16) >> 16, -1);
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [20, 2] }).ax, 12);
});

test("3. Nested static inline calling another static inline works; recursion is rejected", () => {
  const helpers = [
    { name: "add_one", source: `static inline int16_t add_one(int16_t x) { return x + 1; }` },
    { name: "add_two", source: `static inline int16_t add_two(int16_t x) { return add_one(add_one(x)); }` },
  ];
  const f = compileV2(
    `int16_t f(int16_t x) { return add_two(x); }`,
    { defaultRegDir: "r", inlineFuncs: helpers },
  );
  assert.equal(runX86_16({ bytes: f.bytes, convention: "near-caller", stackArgs: [40] }).ax, 42);

  assert.throws(
    () => compileV2(`int16_t f(int16_t x) { return rec(x); }`, {
      inlineFuncs: [{ name: "rec", source: `static inline int16_t rec(int16_t x) { return rec(x - 1); }` }],
    }),
    /recursive static inline/,
  );
});

test("4. Shared .h header with #ifndef guards, plain enum, @casm-struct, and static inline assembles byte-identically", () => {
  const dir = mkdtempSync(join(tmpdir(), "casm-hdr-"));
  try {
    writeFileSync(join(dir, "shared.h"), `#ifndef SHARED_H
#define SHARED_H

#include <stdint.h>

enum Mode {
  MODE_OFF = 0,
  MODE_ON = 1,
  MODE_LIMIT = 99
};

/* @casm-struct size=4 */
struct Pair {
  /* @casm-field offset=0 size=2 */ int16_t a;
  /* @casm-field offset=2 size=2 */ int16_t b;
};

static inline int16_t clamp_limit(int16_t v) {
  if (v > MODE_LIMIT) v = MODE_LIMIT;
  return v;
}

#endif
`);
    const casmViaHeader = join(dir, "via_hdr.casm");
    const casmDirect = join(dir, "direct.casm");
    writeFileSync(casmViaHeader, `bits 16
org 0
#include "shared.h"
#include "shared.h"

/* @casm-func addr=0x0000 cc=near-caller */
int16_t compute(struct Pair *p) {
  int16_t sum = p->a + p->b;
  sum = clamp_limit(sum);
  return sum + MODE_ON;
}
`);
    writeFileSync(casmDirect, `bits 16
org 0
/* @casm-struct size=4 */
struct Pair {
  /* @casm-field offset=0 size=2 */ int16_t a;
  /* @casm-field offset=2 size=2 */ int16_t b;
};

/* @casm-func addr=0x0000 cc=near-caller */
int16_t compute(struct Pair *p) {
  int16_t sum = p->a + p->b;
  if (sum > 99) sum = 99;
  return sum + 1;
}
`);
    const cli = join(process.cwd(), "tools/casm/casm.ts");
    const out1 = join(dir, "via_hdr.bin");
    const out2 = join(dir, "direct.bin");
    execFileSync("node", ["--experimental-strip-types", cli, casmViaHeader, "--no-artifacts", "--quiet", "-o", out1]);
    execFileSync("node", ["--experimental-strip-types", cli, casmDirect, "--no-artifacts", "--quiet", "-o", out2]);
    const b1 = execFileSync("cat", [out1]);
    const b2 = execFileSync("cat", [out2]);
    assert.deepEqual(b1, b2, "header + static inline + plain enum must assemble byte-identically to direct code");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test("5. Plain C struct (no @casm-struct/@casm-field) with forward decl, nested struct, and far pointer computes Borland 16-bit offsets", () => {
  const dir = mkdtempSync(join(tmpdir(), "casm-plain-struct-"));
  try {
    writeFileSync(join(dir, "types.h"), `#ifndef TYPES_H
#define TYPES_H
#include <stdint.h>

struct Inner;

struct Inner {
  uint8_t tag;
  uint8_t flags;
  uint16_t count;
};

struct Outer {
  struct Inner hdr;
  uint8_t far *payload;
  int16_t tail;
};

#endif
`);
    const casmFile = join(dir, "use.casm");
    writeFileSync(casmFile, `bits 16
org 0
#include "types.h"

/* @casm-func addr=0x0000 cc=near-caller */
int16_t read_tail(struct Outer *o) {
  return o->hdr.count + o->tail;
}
`);
    const cli = join(process.cwd(), "tools/casm/casm.ts");
    const outBin = join(dir, "use.bin");
    execFileSync("node", ["--experimental-strip-types", cli, casmFile, "--no-artifacts", "--quiet", "-o", outBin]);
    const bytes = new Uint8Array(execFileSync("cat", [outBin]));
    // Inner.count is at offset 2, Outer.payload (far*) is 4 bytes at offset 4..7, Outer.tail is at offset 8.
    const r = runX86_16({
      bytes,
      convention: "near-caller",
      stackArgs: [0x0200],
      dsWords: new Map([[0x0202, 100], [0x0208, 23]]),
    });
    assert.equal(r.ax, 123);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test("6. Single-source #ifdef __CASM__ / #else conditional header compiles identically on CASM v2 AND host C compiler", () => {
  const dir = mkdtempSync(join(tmpdir(), "casm-cond-"));
  try {
    writeFileSync(join(dir, "target_accessors.h"), `#ifndef TARGET_ACCESSORS_H
#define TARGET_ACCESSORS_H
#include <stdint.h>

#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t raw_slot_bytes[];

static inline uint8_t read_slot_byte(int16_t byte_off) {
  return raw_slot_bytes[byte_off];
}
#else
struct HostRecord {
  uint8_t value;
  uint8_t pad[3];
};
extern struct HostRecord HostRecords[4];

static inline uint8_t read_slot_byte(int16_t byte_off) {
  return HostRecords[(uint16_t)byte_off / 4U].value;
}
#endif

#endif
`);
    writeFileSync(join(dir, "module.c"), `#include "target_accessors.h"

/* @casm-func addr=0x0000 cc=near-caller */
int16_t get_record_value(int16_t idx) {
  /* @casm loc=bx */ int16_t off = idx << 2;
  return (int16_t)read_slot_byte(off);
}
`);
    const casmWrapper = join(dir, "module.casm");
    writeFileSync(casmWrapper, `bits 16
org 0
#include "module.c"
`);
    const cli = join(process.cwd(), "tools/casm/casm.ts");
    const outBin = join(dir, "module.bin");
    execFileSync("node", ["--experimental-strip-types", cli, casmWrapper, "--no-artifacts", "--quiet", "-o", outBin]);
    const bytes = new Uint8Array(execFileSync("cat", [outBin]));
    const r = runX86_16({
      bytes,
      convention: "near-caller",
      stackArgs: [2],
      dsWords: new Map([[0x3144 + 8, 77]]),
    });
    assert.equal(r.ax, 77);

    // Now compile the EXACT SAME module.c + target_accessors.h with host `cc`!
    const hostDriver = join(dir, "driver.c");
    const hostExe = join(dir, "driver");
    writeFileSync(hostDriver, `#include <stdio.h>
#include "target_accessors.h"
struct HostRecord HostRecords[4] = { {10, {0}}, {20, {0}}, {77, {0}}, {99, {0}} };
int16_t get_record_value(int16_t idx);
int main(void) {
  return (get_record_value(2) == 77) ? 0 : 1;
}
`);
    execFileSync("cc", ["-std=c99", "-Wall", "-Wextra", "-Werror", join(dir, "module.c"), hostDriver, "-o", hostExe]);
    execFileSync(hostExe);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

console.log(`test_v2_inline_and_headers: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
