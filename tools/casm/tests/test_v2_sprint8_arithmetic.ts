// Sprint 8: exact low/high-lane zero-extension and scoped direction forms.
// Machine-code byte oracles are explicit x86 encodings. The simulator uses
// the actual bytes and checks arithmetic independently of selector internals.
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { compileV2Fragment, type FragmentContract, type V2FragmentResult } from "../lib/v2/fragment.ts";
import { INT8_TYPE, UINT8_TYPE, UINT16_TYPE, makePtrType, makeStructType, type GeneralReg, type V2Type } from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions } from "./v2_x86_sim.ts";

type Mode = "in" | "inout" | "out";
type WordReg = "ax" | "bx" | "cx" | "dx";
const word = (name: string, reg: GeneralReg, mode: Mode = "inout", type: V2Type = UINT16_TYPE) =>
  ({ name, reg, mode, width: 2 as const, type });
const byte = (name: string, reg: GeneralReg, mode: Mode = "inout", type: V2Type = UINT8_TYPE) =>
  ({ name, reg, mode, width: 1 as const, type, signed: type === INT8_TYPE });
const contract = (overrides: Partial<FragmentContract> = {}): FragmentContract => ({
  name: "sprint8-arithmetic", mode: "func-fragment", regBindings: [],
  flagsContract: "dead", dfContract: "preserve", dsContract: "direct",
  memoryContract: "ordinary", scratchRegs: ["ax", "bx", "cx", "dx"], defaultRegDir: "rm",
  returnContract: { framed: true, savedRegs: [], kind: "retf", stackBytes: 0 }, ...overrides,
});
const hex = (bytes: Uint8Array) => Buffer.from(bytes).toString("hex");
const asm = (source: string) => assemble(source + "\n", "<sprint8 harness>").bytes;
const u8 = (n: number) => n & 255, u16 = (n: number) => n & 65535;
const byteHex = (n: number) => u8(n).toString(16).padStart(2, "0");
let passed = 0, failed = 0, vectors = 0;
function test(name: string, f: () => void) {
  try { f(); passed++; console.log(`  PASS ${name}`); }
  catch (e) { failed++; console.error(`  FAIL ${name}`, e); }
}
function execute(f: V2FragmentResult, opts: Omit<SimCallOptions, "bytes" | "convention"> = {}, prefix = "", suffix = "retf") {
  assert.deepEqual(f.relocations, []);
  vectors++;
  return runX86_16({ ...opts, convention: "far-caller", bytes: Buffer.concat([asm(prefix), f.bytes, asm(suffix)]) });
}

// Low-byte register numbers are AX/CX/DX/BX in ModRM, high lanes +4.
const regCode = { ax: 0, cx: 1, dx: 2, bx: 3 } as const;
const registers = ["ax", "bx", "cx", "dx"] as const;
const byteValues = [0, 1, 2, 0x7f, 0x80, 0xfe, 0xff];
const words = [0, 1, 2, 5, 0x7f, 0x80, 0x1234, 0x7fff, 0x8000, 0xfffe, 0xffff];

function indexedFixture(dst: WordReg, declaration: boolean, defaultRegDir: "r" | "rm" = "rm") {
  const base = dst === "bx" ? "si" : "bx";
  const src = word("p", base, "in", makePtrType(UINT8_TYPE, false, "ds"));
  const c = contract({ defaultRegDir, regBindings: declaration ? [src] : [src, word("result", dst, "out")],
    globals: declaration ? [{ name: "sink", address: 0x1300, type: UINT16_TYPE }] : [] });
  // 8A /r MOV low,[base+5]; 2A /r SUB high,high (direction bit set).
  const rm = base === "si" ? 4 : 7;
  const low = regCode[dst], high = low + 4;
  const expected = "8a" + byteHex(0x40 | low << 3 | rm) + "05" + "2a" + byteHex(0xc0 | high << 3 | high);
  const f = compileV2Fragment(declaration
    ? `/* @casm loc=${dst} form=sub-zero */ uint16_t tmp=p[5]; sink=tmp;`
    : `/* @casm form=sub-zero */ result=p[5];`, c);
  const sink = dst === "ax" ? "a30013" : "89" + byteHex(0x06 | regCode[dst] << 3) + "0013";
  assert.equal(hex(f.bytes), expected + (declaration ? sink : ""), f.asm);
  for (const n of byteValues) for (const old of [0x5ab7, 0xff12, 0x0080]) {
    const regArgs = { [dst]: old, ...(base === "bx" ? { bx: 0x4100 } : {}) };
    const prefix = base === "si" ? "push si\nmov si,0x4100" : "";
    const suffix = base === "si" ? "pop si\nretf" : "retf";
    const run = execute(f, { regArgs, dsWords: new Map([[0x4105, 0xa300 | n], [0x1300, 0xffff]]) }, prefix, suffix);
    assert.equal(run.regs[dst], n, `${dst}: ${f.asm}`);
    if (base === "bx") assert.equal(run.regs.bx, 0x4100);
    assert.equal(run.ds[0x4105], n); assert.equal(run.ds[0x4106], 0xa3);
    assert.equal(run.ds[0x1300] | run.ds[0x1301] << 8, declaration ? n : 0xffff);
  }
}

test("form=sub-zero widens indexed unsigned bytes directly into all four word registers", () => {
  for (const dir of ["r", "rm"] as const) for (const dst of registers) indexedFixture(dst, false, dir);
});
test("form=sub-zero on an explicit word lexical initializer accepts unsigned byte data", () => {
  for (const dst of registers) indexedFixture(dst, true);
});
test("explicit unsigned-byte cast can widen in place without rereading a lane", () => {
  for (const dst of registers) {
    const c = contract({ regBindings: [word("value", dst)] });
    const f = compileV2Fragment("/* @casm form=sub-zero */ value=(uint16_t)(uint8_t)value;", c);
    const high = regCode[dst] + 4;
    assert.equal(hex(f.bytes), "2a" + byteHex(0xc0 | high << 3 | high), f.asm);
    for (const n of [...words, ...byteValues.map(n => 0xb700 | n)]) {
      const run = execute(f, { regArgs: { [dst]: n } });
      assert.equal(run.regs[dst], u8(n));
    }
  }
});

// Explicitly composed forms use the established x86 terminology: dir-r is
// direction=1 (03 /r), dir-rm is direction=0 (01 /r). The nested hint controls
// generated ADDs only, not the separate copy of the original input.
const shiftBy = (n: number) => n === 1 ? "d1e3" : "c1e3" + byteHex(n);
const schedules = new Map<number, readonly (number | "add")[]>([
  [3, [1, "add"]], [5, [2, "add"]], [9, [3, "add"]], [10, [2, "add", 1]],
  [12, [1, "add", 2]], [14, [1, "add", 1, "add", 1]], [28, [1, "add", 1, "add", 2]],
]);
test("nested shift-add direction applies to every ADD for all requested factors", () => {
  for (const defaultRegDir of ["r", "rm"] as const) for (const form of ["dir-r", "dir-rm"] as const) {
    const c = contract({ defaultRegDir, regBindings: [word("offset", "bx")], scratchRegs: ["ax", "cx", "dx"] });
    for (const [factor, steps] of schedules) {
      const f = compileV2Fragment(`/* @casm form=shift-add */ offset *= /* @casm form=${form} */ ${factor};`, c);
      const copy = defaultRegDir === "r" ? "8bc3" : "89d8";
      const expected = copy + steps.map(step => step === "add" ? form === "dir-r" ? "03d8" : "01c3" : shiftBy(step)).join("");
      assert.equal(hex(f.bytes), expected, f.asm);
      for (const x of [...words, ...Array.from({ length: 64 }, (_, i) => i * 1019 & 65535)]) {
        const run = execute(f, { regArgs: { bx: x, cx: 0x5312, dx: 0x8397 } });
        assert.equal(run.regs.bx, u16(x * factor));
        assert.equal(run.ax, x); assert.equal(run.regs.cx, 0x5312); assert.equal(run.dx, 0x8397);
      }
    }
  }
});

test("scoped shift-add direction in scalar assignments and indexed struct loads", () => {
  const c = contract({ regBindings: [word("index", "dx", "in"), word("out", "cx", "out")], scratchRegs: ["ax", "bx"],
    structs: [{ name: "Record", size: 14, fields: [{ name: "key", offset: 4, type: UINT16_TYPE }] }],
    arrays: [{ name: "arr", address: 0x3000, elemType: makeStructType("Record"), elemStride: 14, count: 32 }] });
  for (const form of ["dir-r", "dir-rm"] as const) {
    const scalar = compileV2Fragment(`/* @casm form=shift-add */ out = /* @casm form=${form} */ index * 14;`, c);
    const addCx = form === "dir-r" ? "03c8" : "01c1";
    assert.equal(hex(scalar.bytes), "89d189c8d1e1" + addCx + "d1e1" + addCx + "d1e1", scalar.asm);
    const indexed = compileV2Fragment(`/* @casm form=shift-add */ out = /* @casm form=${form} */ arr[index].key;`, c);
    const addBx = form === "dir-r" ? "03d8" : "01c3";
    assert.equal(hex(indexed.bytes), "89d389d8d1e3" + addBx + "d1e3" + addBx + "d1e38b8f0430", indexed.asm);
    for (const n of words) {
      const run = execute(scalar, { regArgs: { dx: n } });
      assert.equal(run.regs.cx, u16(n * 14)); assert.equal(run.dx, n);
    }
    for (const n of [0, 1, 5, 14, 31]) {
      const addr = 0x3004 + n * 14, v = 0x91c0 + n;
      const run = execute(indexed, { regArgs: { dx: n }, dsWords: new Map([[addr, v], [addr + 2, 0x7314]]) });
      assert.equal(run.regs.cx, v); assert.equal(run.dx, n);
      assert.equal(run.ds[addr + 2] | run.ds[addr + 3] << 8, 0x7314);
    }
  }
});

test("standalone direction forms retain both reg-reg encodings and all unaffected lanes", () => {
  const operations = [
    ["=", 0x88, (_a: number, s: number) => s],
    ["+=", 0x00, (a: number, s: number) => a + s],
    ["-=", 0x28, (a: number, s: number) => a - s],
    ["&=", 0x20, (a: number, s: number) => a & s],
    ["|=", 0x08, (a: number, s: number) => a | s],
    ["^=", 0x30, (a: number, s: number) => a ^ s],
  ] as const;
  for (const width of [1, 2] as const) for (const form of ["dir-r", "dir-rm"] as const) {
    // BH and CH deliberately exercise high lanes, not merely AL/DL.
    const c = contract({ regBindings: width === 1 ? [byte("out", "bh"), byte("arg", "ch", "in")] : [word("out", "bx"), word("arg", "cx", "in")] });
    const dst = width === 1 ? 7 : 3, src = width === 1 ? 5 : 1;
    const d = form === "dir-r", modrm = 0xc0 | (d ? dst << 3 | src : src << 3 | dst);
    for (const [op, code, arithmetic] of operations) {
      const f = compileV2Fragment(`/* @casm form=${form} */ out ${op} arg;`, c);
      assert.equal(hex(f.bytes), byteHex(code + width - 1 + (d ? 2 : 0)) + byteHex(modrm), f.asm);
      for (const [a, b] of [[0x1234, 0x9876], [0xffff, 0x0101], [0x80ff, 0x7f00], [0x01fe, 0xffcc]]) {
        const expected = width === 1 ? (a & 255) | u8(arithmetic(a >>> 8, b >>> 8)) << 8 : u16(arithmetic(a, b));
        const run = execute(f, { regArgs: { bx: a, cx: b, ax: 0xaaaa, dx: 0xdddd } });
        assert.equal(run.regs.bx, expected); assert.equal(run.regs.cx, b);
        assert.equal(run.ax, 0xaaaa); assert.equal(run.dx, 0xdddd);
      }
    }
  }
});

test("encoding requests cannot bypass flag or register ownership contracts", () => {
  const c = contract({ regBindings: [word("out", "cx", "out"), word("p", "bx", "in", makePtrType(UINT8_TYPE, false, "ds"))] });
  assert.throws(() => compileV2Fragment("/* @casm form=sub-zero */ out=p[5];", { ...c, flagsContract: "preserve" }));
  assert.throws(() => compileV2Fragment("/* @casm form=sub-zero */ out=p[5];", { ...c, regBindings: [word("out", "cx", "in"), c.regBindings[1]] }));
  const signed = { ...c, regBindings: [c.regBindings[0], word("p", "bx", "in", makePtrType(INT8_TYPE, false, "ds"))] };
  assert.throws(() => compileV2Fragment("/* @casm form=sub-zero */ out=p[5];", signed));
  assert.throws(() => compileV2Fragment("/* @casm form=sub-zero */ out=1234;", c));
  assert.throws(() => compileV2Fragment("/* @casm form=sub-zero */ out=p[5];", { ...c, regBindings: [word("out", "si", "out"), c.regBindings[1]],
    returnContract: { ...c.returnContract!, savedRegs: ["si"] } }));
  const scale = contract({ regBindings: [word("offset", "bx"), word("factor", "cx", "in")] });
  assert.throws(() => compileV2Fragment("/* @casm form=shift-add */ offset *= factor;", scale));
  assert.throws(() => compileV2Fragment("/* @casm form=shift-add */ offset *= 1;", scale));
  assert.throws(() => compileV2Fragment("/* @casm form=dir-r */ offset=42;", scale));
});

console.log(`Sprint 8 arithmetic: ${passed} passed, ${failed} failed, ${vectors} simulated vectors`);
if (failed) process.exitCode = 1;
