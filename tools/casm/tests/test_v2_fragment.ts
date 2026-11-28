// Wave 4A: execute fragment machine code in an independent x86-16 simulator,
// and test the verifier directly with deliberately invalid physical MIR.
import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { compileV2Fragment, type FragmentContract, type V2FragmentResult } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { UINT8_TYPE, UINT16_TYPE, type MirBlock, type MirInst, type MirOperand } from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions, type SimResult } from "./v2_x86_sim.ts";

let passed = 0, failed = 0;
function test(name: string, fn: () => void): void {
  try { fn(); passed++; console.log(`  PASS ${name}`); }
  catch (error) { failed++; console.error(`  FAIL ${name}`, error); }
}
function contract(overrides: Partial<FragmentContract> = {}): FragmentContract {
  return { name: "wave4a", mode: "code-region", regBindings: [], flagsContract: "dead",
    dfContract: "preserve", ...overrides };
}
const r = (reg: Extract<MirOperand, { kind: "reg16" }>["reg"]): MirOperand => ({ kind: "reg16", reg });
const byteReg = (reg: Extract<MirOperand, { kind: "reg8" }>["reg"]): MirOperand => ({ kind: "reg8", reg });
const imm = (value: number): MirOperand => ({ kind: "imm", value });
const target = (label: string): MirOperand => ({ kind: "label", label });
const mem = (disp: number, width: 1 | 2 = 2): MirOperand => ({ kind: "mem", disp, width });
const inst = (op: MirInst["op"], ...operands: MirOperand[]): MirInst => ({ op, operands });
const word = (name: string, reg: Extract<MirOperand, { kind: "reg16" }>["reg"], mode: "in" | "out" | "inout") =>
  ({ name, reg, mode, width: 2 as const });
const byte = (name: string, reg: Extract<MirOperand, { kind: "reg8" }>["reg"], mode: "in" | "out" | "inout") =>
  ({ name, reg, mode, width: 1 as const });
const globalWord = (name: string, address: number) => ({ name, address, type: UINT16_TYPE });
const asm = (source: string) => assemble(source + "\n", "<fragment test harness>").bytes;

// Prefix/epilogue are test-owned assembly, not part of the fragment. The
// simulator checks balanced SP and preserved BP/SI/DI at the far return.
function execute(fragment: V2FragmentResult, opts: Omit<SimCallOptions, "bytes" | "convention"> = {},
  prefix = "", suffix = "retf"): SimResult {
  assert.equal(fragment.backend, "v2-fragment");
  assert.deepEqual(fragment.relocations, []);
  return runX86_16({ ...opts, convention: "far-caller", bytes: Buffer.concat([asm(prefix), fragment.bytes, asm(suffix)]) });
}
function expectRegs(result: SimResult, expected: Partial<SimResult["regs"]> = {}): void {
  assert.deepEqual(result.regs, { ax: 0xaaaa, bx: 0xbbbb, cx: 0xcccc, dx: 0xdddd,
    bp: 0x4321, si: 0x1357, di: 0x2468, sp: 0xff00, ...expected });
}
// Compare the entire DS image to catch accidental writes, including adjacent bytes.
function expectMemory(result: SimResult, words: readonly (readonly [number, number])[] = [],
  bytes: readonly (readonly [number, number])[] = []): void {
  const expected = new Uint8Array(65536);
  for (const [a, v] of words) { expected[a] = v & 255; expected[(a + 1) & 65535] = v >>> 8; }
  for (const [a, v] of bytes) expected[a] = v;
  assert.deepEqual(result.ds, expected);
}

// ── Code-region byte execution ───────────────────────────────────────────────
test("register-to-DS global copy preserves imported register", () => {
  const f = compileV2Fragment("result = input;", contract({ regBindings: [word("input", "ax", "in")],
    globals: [globalWord("result", 0x1200)], flagsContract: "preserve" }));
  const run = execute(f, { regArgs: { ax: 0xbeef }, dsWords: new Map([[0x11fe, 0x1122], [0x1200, 0xffff], [0x1202, 0x3344]]) });
  expectMemory(run, [[0x11fe, 0x1122], [0x1200, 0xbeef], [0x1202, 0x3344]]);
  expectRegs(run, { ax: 0xbeef });
});
test("DS immediate byte and word stores", () => {
  const f = compileV2Fragment("counter = 0x9876; marker = 0xA5;", contract({ globals: [globalWord("counter", 0x1200),
    { name: "marker", address: 0x1203, type: UINT8_TYPE }] }));
  const run = execute(f, { dsWords: new Map([[0x1200, 0xffff], [0x1202, 0x1234]]) });
  expectMemory(run, [[0x1200, 0x9876], [0x1202, 0xa534]]); expectRegs(run);
});
test("indexed DS word array read and write with scaled index", () => {
  const f = compileV2Fragment("result = items[index]; items[index] = replacement;", contract({
    regBindings: [word("index", "ax", "in"), word("result", "dx", "out"), word("replacement", "cx", "in")],
    scratchRegs: ["bx"], arrays: [{ name: "items", address: 0x2000, elemType: UINT16_TYPE, elemStride: 2, count: 4 }] }));
  for (const index of [0, 2, 3]) {
    const data = [0x1122, 0x3344, 0x5566, 0x7788];
    const words = data.map((v, i): [number, number] => [0x2000 + i * 2, v]);
    const run = execute(f, { regArgs: { ax: index, cx: 0xcafe }, dsWords: new Map(words) });
    words[index][1] = 0xcafe;
    expectMemory(run, words); expectRegs(run, { ax: index, bx: index * 2, cx: 0xcafe, dx: data[index] });
  }
});
test("ordinary-memory RMW wraps words and updates bytes independently", () => {
  const f = compileV2Fragment("counter += increment; counter++; bits |= 0x81;", contract({
    regBindings: [word("increment", "ax", "in")], memoryContract: "ordinary", globals: [globalWord("counter", 0x3000),
      { name: "bits", address: 0x3002, type: UINT8_TYPE }] }));
  const run = execute(f, { regArgs: { ax: 3 }, dsWords: new Map([[0x3000, 0xfffe], [0x3002, 0x7e24]]) });
  expectMemory(run, [[0x3000, 2], [0x3002, 0x7ea5]]); expectRegs(run, { ax: 3 });
});
for (const op of ["+", "-"] as const) {
  test(`wide pair ${op === "+" ? "addition with carry" : "subtraction with borrow"}`, () => {
    const f = compileV2Fragment(`acc ${op}= operand;`, contract({ wideBindings: [
      { name: "acc", loReg: "ax", hiReg: "dx", mode: "inout" },
      { name: "operand", loReg: "bx", hiReg: "cx", mode: "in" }] }));
    assert(f.mir.some(b => b.insts.some(i => i.op === (op === "+" ? "adc" : "sbb"))));
    for (const [a, b] of [[0x1234ffff, 0x01010002], [0x00000001, 0x00010002], [0xffffffff, 1], [0, 1]]) {
      const args = { ax: a & 65535, dx: a >>> 16, bx: b & 65535, cx: b >>> 16 };
      const run = execute(f, { regArgs: args });
      const expected = (op === "+" ? a + b : a - b) >>> 0;
      expectRegs(run, { ...args, ax: expected & 65535, dx: expected >>> 16 }); expectMemory(run);
      assert.equal(run.flags.cf, op === "+" ? a + b > 0xffffffff : a < b);
    }
  });
}
test("if/else plus while covers both branches and zero/multiple iterations", () => {
  const f = compileV2Fragment(`if (count > 2) { result = 10; } else { result = 20; }
    while (count != 0) { result += count; count--; }`, contract({
    regBindings: [word("count", "cx", "inout"), word("result", "ax", "out")] }));
  for (const [count, result] of [[0, 20], [2, 23], [3, 16], [5, 25]]) {
    const run = execute(f, { regArgs: { cx: count } });
    expectRegs(run, { cx: 0, ax: result }); expectMemory(run);
  }
});
test("establish-clear DF with CLD and REP STOSB, including zero length", () => {
  const f = compileV2Fragment("casm_memset_bytes(0x3500, 0x9A, count);", contract({
    regBindings: [word("count", "cx", "inout")], scratchRegs: ["ax", "di"], dfContract: "establish-clear",
    flagsContract: "preserve" }));
  assert.match(f.asm, /cld\s+rep\s+stosb/);
  for (const count of [0, 4]) {
    // DF starts set. Preserve DI for the simulator, but expose its fragment-exit value in BX.
    const run = execute(f, { regArgs: { cx: count }, dsWords: new Map([[0x34fe, 0x1234], [0x3500, 0x5678], [0x3502, 0xabcd], [0x3504, 0xef01]]) },
      "push di\nstd", "mov bx, di\npop di\nretf");
    expectRegs(run, { ax: 0xaa9a, bx: 0x3500 + count, cx: 0 });
    expectMemory(run, [[0x34fe, 0x1234], [0x3500, count ? 0x9a9a : 0x5678], [0x3502, count ? 0x9a9a : 0xabcd], [0x3504, 0xef01]]);
    assert.equal(run.flags.df, false);
  }
});
test("move-only fragment preserves flags and DF for different initial flag patterns", () => {
  const f = compileV2Fragment("output = input; saved = output;", contract({ flagsContract: "preserve", dfContract: "preserve",
    regBindings: [word("input", "ax", "in"), word("output", "dx", "out")], globals: [globalWord("saved", 0x4200)] }));
  for (const bits of [0x0002, 0x0ec3, 0x0083, 0x0642]) {
    const prefix = `push word ${bits}\npopf`;
    const run = execute(f, { regArgs: { ax: 0x135a } }, prefix);
    const before = runX86_16({ bytes: asm(prefix + "\nretf"), convention: "far-caller" });
    assert.deepEqual(run.flags, before.flags);
    expectRegs(run, { ax: 0x135a, dx: 0x135a }); expectMemory(run, [[0x4200, 0x135a]]);
  }
});

test("signed and unsigned narrow constant casts widen correctly", () => {
  const f = compileV2Fragment("negative = (signed char)0x80; positive = (unsigned char)0x180;", contract({
    regBindings: [word("negative", "ax", "out"), word("positive", "dx", "out")], flagsContract: "preserve" }));
  const run = execute(f);
  expectRegs(run, { ax: 0xff80, dx: 0x0080 }); expectMemory(run);
});
test("byte widening skips scratch registers without byte lanes", () => {
  const f = compileV2Fragment("output = input;", contract({
    regBindings: [byte("input", "al", "in"), word("output", "dx", "out")], scratchRegs: ["si", "bx"], flagsContract: "preserve" }));
  const run = execute(f, { regArgs: { ax: 0xffa5 } });
  expectRegs(run, { ax: 0xffa5, bx: 0xa5, dx: 0xa5 }); expectMemory(run);
});

// ── Function-fragment byte execution ──────────────────────────────────────────
test("caller-owned BP locals are read and updated using SS, without a new frame", () => {
  const f = compileV2Fragment("localValue += incoming; localValue++; outgoing = localValue;", contract({
    mode: "func-fragment", memoryContract: "ordinary", scratchRegs: ["ax"], frameBindings: [
      { name: "incoming", bpOffset: -2, width: 2, mode: "in" },
      { name: "localValue", bpOffset: -4, width: 2, mode: "inout" },
      { name: "outgoing", bpOffset: -6, width: 2, mode: "out" }] }));
  const run = execute(f, { dsWords: new Map([[0xfef4, 0x1111], [0xfef6, 0x2222], [0xfef8, 0x3333]]) },
    "push bp\nmov bp, sp\npush word 7\npush word 11\npush word 0x9999",
    "pop cx\npop dx\npop bx\npop bp\nretf");
  expectRegs(run, { ax: 19, bx: 7, cx: 19, dx: 19 });
  expectMemory(run, [[0xfef4, 0x1111], [0xfef6, 0x2222], [0xfef8, 0x3333]]);
});
test("imported live-in register transformed into a live-out register", () => {
  const f = compileV2Fragment("output = (input + 7) ^ 0x5555;", contract({ mode: "func-fragment", scratchRegs: ["bx"],
    regBindings: [word("input", "ax", "in"), word("output", "dx", "out")] }));
  const run = execute(f, { regArgs: { ax: 0xfffc } });
  expectRegs(run, { ax: 0xfffc, bx: 3, dx: 0x5556 }); expectMemory(run);
});
test("declared external goto links a rel16 displacement and skips fallthrough", () => {
  const f = compileV2Fragment("output = input; goto finish;", contract({ mode: "func-fragment",
    regBindings: [word("input", "ax", "in"), word("output", "dx", "out")], externalLabels: ["finish"], allowFallthrough: false }));
  assert.equal(f.relocations.length, 1);
  const relocation = f.relocations[0];
  assert.equal(relocation.label, "finish");
  assert.equal(f.bytes[relocation.offset - 1], 0xe9);
  assert.equal(relocation.relativeTo, relocation.offset + 2);
  assert.deepEqual(Array.from(f.bytes.slice(relocation.offset, relocation.offset + 2)), [0, 0]);
  const badPath = asm("mov dx, 0xdead\nretf");
  const goodPath = asm("mov bx, dx\nretf");
  const code = Buffer.concat([f.bytes, badPath, goodPath]);
  code.writeInt16LE(f.bytes.length + badPath.length - relocation.relativeTo, relocation.offset);
  const run = runX86_16({ bytes: code, convention: "far-caller", regArgs: { ax: 0x789a } });
  expectRegs(run, { ax: 0x789a, bx: 0x789a, dx: 0x789a }); expectMemory(run);
});

test("conditional external gotos link each relocation independently", () => {
  const f = compileV2Fragment("if (input == 0) { goto zero; } goto nonzero;", contract({ mode: "func-fragment",
    regBindings: [word("input", "ax", "in")], externalLabels: ["zero", "nonzero"], allowFallthrough: false }));
  assert.deepEqual(f.relocations.map(r => r.label), ["zero", "nonzero"]);
  const badPath = asm("mov dx, 0xdead\nretf");
  const zero = asm("mov dx, 0x1111\nretf");
  const nonzero = asm("mov dx, 0x2222\nretf");
  const code = Buffer.concat([f.bytes, badPath, zero, nonzero]);
  const targets = new Map([["zero", f.bytes.length + badPath.length], ["nonzero", f.bytes.length + badPath.length + zero.length]]);
  for (const relocation of f.relocations) {
    assert.equal(code[relocation.offset - 1], 0xe9);
    assert.equal(relocation.relativeTo, relocation.offset + 2);
    assert.equal(code.readInt16LE(relocation.offset), 0);
    code.writeInt16LE(targets.get(relocation.label)! - relocation.relativeTo, relocation.offset);
  }
  for (const input of [0, 1, 0xffff]) {
    const run = runX86_16({ bytes: code, convention: "far-caller", regArgs: { ax: input } });
    expectRegs(run, { ax: input, dx: input ? 0x2222 : 0x1111 }); expectMemory(run);
  }
});

// ── Direct verifier adversarial cases ─────────────────────────────────────────
// Demand the exact verifier diagnostic family and message, not merely any throw.
function negative(name: string, blocks: MirBlock[], c: Partial<FragmentContract>, message: RegExp): void {
  test(name, () => assert.throws(() => verifyFragmentMir(blocks, contract(c)), (error: unknown) => {
    assert(error instanceof V2CompileError);
    assert.equal(error.diagnostic.pass, "verify");
    assert.equal(error.diagnostic.code, "VERIFY_FRAGMENT");
    assert.match(error.message, message);
    return true;
  }));
}
function linear(...insts: MirInst[]): MirBlock[] { return [{ label: "entry", insts }]; }
negative("reject AX read with only AL live-in", linear(inst("mov", mem(0x100), r("ax"))),
  { regBindings: [byte("input", "al", "in")] }, /undefined register lane.*ah/);
negative("reject undeclared register write", linear(inst("mov", r("dx"), imm(1))), {}, /undeclared register lane/);
negative("reject write to in-only register even if declared scratch", linear(inst("mov", r("ax"), imm(1))),
  { regBindings: [word("input", "ax", "in")], scratchRegs: ["ax"] }, /in-only binding/);
negative("reject arithmetic flag changes under preserve", linear(inst("add", r("ax"), imm(1))),
  { regBindings: [word("input", "ax", "inout")], flagsContract: "preserve" }, /flags modified/);
negative("reject IF change under flags preserve", linear(inst("cli")), { flagsContract: "preserve" }, /flags modified/);
negative("reject missing DF establishment", linear(inst("nop")), { dfContract: "establish-clear" }, /DF is not definitely clear/);
negative("reject DF change under preserve", linear(inst("cld")), {}, /DF modified/);
negative("reject DF set after CLD", linear(inst("cld"), inst("std")), { dfContract: "establish-clear" }, /DF is not definitely clear/);
negative("reject output defined on only one if/else path", [
  { label: "entry", insts: [inst("cmp", r("ax"), imm(0)), { ...inst("jcc", target("else")), cc: "e" }] },
  { label: "then", insts: [inst("mov", r("dx"), imm(1)), inst("jmp", target("done"))] },
  { label: "else", insts: [inst("nop")] }, { label: "done", insts: [] },
], { regBindings: [word("input", "ax", "in"), word("output", "dx", "out")] }, /undefined output/);
negative("reject DF cleared on only one exit path", [
  { label: "entry", insts: [inst("cmp", r("ax"), imm(0)), { ...inst("jcc", target("done")), cc: "e" }, inst("cld")] },
  { label: "done", insts: [] },
], { regBindings: [word("input", "ax", "in")], dfContract: "establish-clear" }, /DF is not definitely clear/);
negative("reject output defined only inside a potentially zero-iteration loop", [
  { label: "entry", insts: [inst("cmp", r("cx"), imm(0)), { ...inst("jcc", target("done")), cc: "e" }] },
  { label: "body", insts: [inst("mov", r("ax"), imm(1)), inst("dec", r("cx")), inst("jmp", target("entry"))] },
  { label: "done", insts: [] },
], { regBindings: [word("count", "cx", "inout"), word("output", "ax", "out")] }, /undefined output/);
negative("reject only AL defined for AX output", linear(inst("mov", byteReg("al"), imm(4))),
  { regBindings: [word("output", "ax", "out")] }, /undefined output.*ah/);
negative("reject undeclared external jump", linear(inst("jmp", target("missing"))), { externalLabels: ["known"] }, /undeclared external jump/);
for (const op of ["ret", "retf", "enter", "leave", "iret"] as const) {
  negative(`reject forbidden ${op}`, linear(op === "enter" ? inst(op, imm(2), imm(0)) : inst(op)), {}, /forbidden fragment opcode/);
}
negative("reject unbalanced SP at fallthrough", linear(inst("push", r("ax"))),
  { regBindings: [word("input", "ax", "in")] }, /unbalanced SP/);
negative("reject unbalanced SP at external exit", linear(inst("push", r("ax")), inst("jmp", target("done"))),
  { regBindings: [word("input", "ax", "in")], externalLabels: ["done"] }, /unbalanced SP/);
negative("reject explicit SP write", linear(inst("mov", r("sp"), imm(10))), {}, /explicit SP write/);
negative("reject disabled fallthrough", linear(inst("nop")), { allowFallthrough: false }, /fallthrough is forbidden/);
for (const memoryContract of [undefined, "unspecified"] as const) {
  negative(`reject global RMW with memory contract ${String(memoryContract)}`, linear(inst("inc", mem(0x100))),
    { memoryContract }, /memory RMW requires ordinary memory/);
}
negative("reject illegal SI+DI effective address", linear(inst("mov", r("ax"), { kind: "mem", width: 2, base: "si", index: "di", disp: 0 })),
  { regBindings: [word("output", "ax", "out")] }, /16-bit EA cannot combine/);
negative("reject undefined carry input to ADC", linear(inst("adc", r("ax"), imm(1))),
  { regBindings: [word("input", "ax", "inout")] }, /undefined flag CF/);
negative("reject undeclared BP slot", linear(inst("mov", r("ax"), { kind: "mem", base: "bp", disp: -4, width: 2 })),
  { mode: "func-fragment", regBindings: [word("output", "ax", "out")], frameBindings: [{ name: "local", bpOffset: -2, width: 2, mode: "in" }] }, /undeclared caller BP slot/);
negative("reject write to caller-owned in-only slot", linear(inst("mov", { kind: "mem", base: "bp", disp: -2, width: 2 }, imm(1))),
  { mode: "func-fragment", frameBindings: [{ name: "local", bpOffset: -2, width: 2, mode: "in" }] }, /in-only binding.*frame/);
negative("reject read of uninitialized caller-owned out slot", linear(inst("mov", r("ax"), { kind: "mem", base: "bp", disp: -2, width: 2 })),
  { mode: "func-fragment", regBindings: [word("output", "ax", "out")], frameBindings: [{ name: "local", bpOffset: -2, width: 2, mode: "out" }] }, /undefined register lane or frame byte/);

negative("reject invalid register direction on nullary instruction", linear({ ...inst("nop"), encoding: { dir: "r" } }),
  {}, /invalid register direction/);
negative("reject carry branch after possibly zero-count rotate", [
  { label: "entry", insts: [inst("ror", r("ax"), byteReg("cl")), { ...inst("jcc", target("done")), cc: "b" }] },
  { label: "done", insts: [] },
], { regBindings: [word("input", "ax", "inout"), byte("count", "cl", "in")] }, /undefined flag CF/);

function selectNegative(name: string, source: string, c: Partial<FragmentContract>, message: RegExp): void {
  test(name, () => assert.throws(() => compileV2Fragment(source, contract(c)), (error: unknown) => {
    assert(error instanceof V2CompileError);
    assert.equal(error.diagnostic.pass, "select");
    assert.equal(error.diagnostic.code, "SELECT_FRAGMENT");
    assert.match(error.message, message);
    return true;
  }));
}
selectNegative("reject undeclared external goto in source", "goto missing;", { externalLabels: ["known"] }, /undeclared external goto/);
selectNegative("reject volatile global RMW even with ordinary memory", "status++;", { memoryContract: "ordinary",
  globals: [{ ...globalWord("status", 0x100), volatile: true }] }, /memory RMW requires nonvolatile ordinary memory/);
selectNegative("reject memset setup that would destroy live count in DI", "casm_memset_bytes(0x3500, 0x55, count);", {
  regBindings: [word("count", "di", "inout")], scratchRegs: ["ax", "cx"], dfContract: "establish-clear" }, /aliases a later argument/);
selectNegative("reject unsupported boolean value without recursive lowering", "output = !input;", {
  regBindings: [word("input", "ax", "in"), word("output", "dx", "out")], scratchRegs: ["bx", "cx"] }, /unsupported fragment expression/);

console.log(`v2 fragment: ${passed} passed, ${failed} failed`);
if (failed) process.exitCode = 1;
