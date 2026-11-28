// Tests for CASM C89 surface syntax (tools/casm/lib/c-surface.ts):
// verifies that #include, @casm-mem, @casm-stub, @casm-func, @casm-struct,
// @casm-enum, and @casm-pad desugar into the exact same AST and assemble
// byte-identically to the XML form.
import assert from "node:assert/strict";
import { parse } from "../lib/parser.ts";
import { CompileCtx } from "../lib/context.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
import { assemble } from "../lib/assemble.ts";

import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/struct.ts";
import "../tags/enum.ts";
import "../tags/c.ts";

let passed = 0;
function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log("  PASS " + name);
}

function assembleSource(src: string): Uint8Array {
  const ast = parse(src, "test.c");
  const ctx = new CompileCtx(0);
  ctx.moduleRelative = true;
  prePhaseNodes(ast, ctx);
  const asm = emitNodes(ast, ctx).join("\n") + "\n";
  return assemble(asm).bytes;
}

test("C-surface @casm-mem, @casm-stub, @casm-func match XML form byte-for-byte", () => {
  const xmlSrc = `
bits 16
org 0
<mem>
  <name>g_stream</name>
  <addr>0x2014</addr>
  <type>uint16</type>
</mem>
<mem>
  <name>g_buf</name>
  <addr>0x2018</addr>
  <type>uint8[8]</type>
</mem>
<func-stub>
  <name>ext_close</name>
  <addr>0x0D1D:0x03F4</addr>
  <params>uint16_t handle</params>
  <return-type>void</return-type>
  <call-convention>far-caller</call-convention>
</func-stub>
thunk_0000:
<func>
  <name>close_stream</name>
  <addr>0x0000</addr>
  <seg>0x0000</seg>
  <size>26</size>
  <params></params>
  <return-type>void</return-type>
  <call-convention>far-caller</call-convention>
  <no-prologue></no-prologue>
  <c>
    /* @casm-backend v2 */
    /* @casm frame=none */
    if (g_stream != 0) {
      (/* @casm form=far */ ext_close(g_stream));
      g_stream = 0;
    }
  </c>
</func>
  db 0x90
`;

  const cSrc = `
bits 16
org 0
#include <stdint.h>

/* @casm-mem addr=0x2014 */
extern uint16_t g_stream;

/* @casm-mem addr=0x2018 */
extern uint8_t g_buf[8];

/* @casm-stub addr=0x0D1D:0x03F4 cc=far-caller */
extern void ext_close(uint16_t handle);

/* @casm-func addr=0x0000 seg=0x0000 size=26 cc=far-caller no-prologue label=thunk_0000 pad-after=1 */
void close_stream(void) {
  /* @casm frame=none */
  if (g_stream != 0) {
    (/* @casm form=far */ ext_close(g_stream));
    g_stream = 0;
  }
}
`;

  const xmlBytes = assembleSource(xmlSrc);
  const cBytes = assembleSource(cSrc);
  assert.deepEqual(cBytes, xmlBytes);
  assert.equal(cBytes.length, 27);
});

test("C-surface @casm-struct, @casm-enum, @casm-thunk, function pointers, and #include parse cleanly", () => {
  const src = `
#include "shared.h"
/* @casm-enum */
enum Mode {
  MODE_OFF = 0,
  MODE_ON = 1,
};

/* @casm-struct size=4 */
struct Pair {
  /* @casm-field offset=0x00 size=2 */ int16_t lo;
  /* @casm-field offset=0x02 size=2 */ int16_t hi;
};

/* @casm-mem addr=0x2472 */
extern void (far *g_cb)(void);

/* @casm-thunk target=0x191F:0x0FD0 label=loc_0168,.loc_0168 */
`;
  const ast = parse(src, "decls.c");
  const tags = ast.filter(n => n.kind === "tag");
  assert.deepEqual(tags.map(t => t.name), ["include", "enum", "struct", "mem"]);
  const thunkXml = `
bits 16
org 0
loc_0168:
.loc_0168:
    jmp word 0x191f:word 0xfd0
`;
  const thunkC = `
bits 16
org 0
/* @casm-thunk target=0x191F:0x0FD0 label=loc_0168,.loc_0168 */
`;
  assert.deepEqual(assembleSource(thunkC), assembleSource(thunkXml));
});

test("C-surface rejects unknown metadata attributes and malformed declarations", () => {
  assert.throws(
    () => parse("/* @casm-func addr=0x0000 bogus=1 */\nvoid f(void) {}\n", "bad.c"),
    /unknown @casm-func attribute 'bogus'/,
  );
  assert.throws(
    () => parse("/* @casm-stub cc=far-caller */\nextern void f(void);\n", "bad.c"),
    /requires addr=/,
  );
  assert.throws(
    () => parse("/* @casm-mem addr=0x1000 */\nextern int16_t broken\n", "bad.c"),
    /expected ';'/,
  );
});

console.log(`C-surface parser tests: ${passed} passed, 0 failed`);
