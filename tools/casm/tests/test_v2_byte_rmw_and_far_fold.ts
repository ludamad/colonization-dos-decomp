// Tests for multi-argument near-to-far call folding and promoted byte-memory
// read-modify-write peepholes (shl/shr/sar by 1, inc/dec, immediate byte ALU).
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { INT8_TYPE, UINT8_TYPE, VOID_TYPE, makePtrType, type V2ExternFuncDecl } from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed = 0;
let vectors = 0;
function test(name: string, fn: () => void): void {
  fn();
  passed++;
  console.log("  PASS " + name);
}

const farTarget = { seg: 0x0c28, off: 0x0100 };
const twoFarArgs: V2ExternFuncDecl = {
  name: "append_ext",
  params: [
    { name: "ext", type: makePtrType(UINT8_TYPE, false, "far") },
    { name: "path", type: makePtrType(UINT8_TYPE, false, "far") },
  ],
  returnType: VOID_TYPE,
  convention: "far-caller",
  farTarget,
};

const compile = (source: string, externs: V2ExternFuncDecl[] = []) =>
  compileV2(source, {
    defaultRegDir: "r",
    externs,
    globals: [
      { name: "g_ext", address: 0x2018, type: makePtrType(UINT8_TYPE, false, "ds") },
      { name: "g_u8", address: 0x2020, type: UINT8_TYPE },
      { name: "g_s8", address: 0x2021, type: INT8_TYPE },
    ],
  });

test("folds multiple contiguous DS/SS near-to-far call arguments directly onto the stack", () => {
  const f = compile(
    `void f(void) {
      uint8_t buf[16];
      (/* @casm order=rtl */ append_ext((uint8_t __far *)g_ext, (uint8_t __far *)buf));
    }`,
    [twoFarArgs],
  );
  // Both near-to-far args should push SS/DS directly without staging in DX:AX.
  assert.match(f.asm, /push\s+ss/);
  assert.match(f.asm, /push\s+ds/);
  const segPushCount = (f.asm.match(/push\s+(?:ss|ds)\b/g) ?? []).length;
  assert.equal(segPushCount, 2, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+dx,\s*(?:ss|ds)/, f.asm);
});

test("folds promoted byte-memory shift-by-1 and inc/dec on stack arrays and globals", () => {
  const fArr = compile(`
    uint8_t f(uint8_t v) {
      uint8_t a[2];
      a[1] = v;
      a[1] <<= 1;
      /* @casm form=inc */ ++a[1];
      return a[1];
    }
  `);
  assert.match(fArr.asm, /shl\s+byte\s+\[bp-1\],\s*1/, fArr.asm);
  assert.match(fArr.asm, /inc\s+byte\s+\[bp-1\]/, fArr.asm);

  const fShr = compile(`
    uint8_t f(uint8_t v) {
      uint8_t a[2];
      a[0] = v;
      a[0] >>= 1;
      /* @casm form=dec */ --a[0];
      return a[0];
    }
  `);
  assert.match(fShr.asm, /shr\s+byte\s+\[bp-2\],\s*1/, fShr.asm);
  assert.match(fShr.asm, /dec\s+byte\s+\[bp-2\]/, fShr.asm);

  const fSar = compile(`
    int8_t f(int8_t v) {
      int8_t a[2];
      a[0] = v;
      a[0] >>= 1;
      return a[0];
    }
  `);
  assert.match(fSar.asm, /sar\s+byte\s+\[bp-2\],\s*1/, fSar.asm);

  const fGlobal = compile(`
    void f(void) {
      g_u8 <<= 1;
      g_u8 >>= 1;
      g_s8 >>= 1;
      /* @casm form=inc */ ++g_u8;
      g_u8 |= 0x04;
    }
  `);
  assert.match(fGlobal.asm, /shl\s+byte\s+\[8224\],\s*1/, fGlobal.asm);
  assert.match(fGlobal.asm, /shr\s+byte\s+\[8224\],\s*1/, fGlobal.asm);
  assert.match(fGlobal.asm, /sar\s+byte\s+\[8225\],\s*1/, fGlobal.asm);
  assert.match(fGlobal.asm, /inc\s+byte\s+\[8224\]/, fGlobal.asm);
  assert.match(fGlobal.asm, /or\s+byte\s+\[8224\],\s*4/, fGlobal.asm);

  // Simulator verification across edge byte values (0, 1, 0x7f, 0x80, 0xfe, 0xff).
  for (const x of [0, 1, 0x55, 0x7f, 0x80, 0xfe, 0xff]) {
    vectors++;
    const rArr = runX86_16({ bytes: fArr.bytes, convention: "near-caller", stackArgs: [x] });
    assert.equal(rArr.ax & 0xff, (((x << 1) + 1) & 0xff), `shl+inc(${x})`);

    vectors++;
    const rShr = runX86_16({ bytes: fShr.bytes, convention: "near-caller", stackArgs: [x] });
    assert.equal(rShr.ax & 0xff, (((x >>> 1) - 1) & 0xff), `shr+dec(${x})`);

    vectors++;
    const sx = x >= 0x80 ? x - 0x100 : x;
    const rSar = runX86_16({ bytes: fSar.bytes, convention: "near-caller", stackArgs: [x] });
    assert.equal(rSar.ax & 0xff, ((sx >> 1) & 0xff), `sar(${x})`);
  }
});

console.log(`Byte RMW and multi-far-arg fold tests: ${passed} passed, ${vectors} sim vectors, 0 failed`);
