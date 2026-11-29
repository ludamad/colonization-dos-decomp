// Wave 9B: execute function islands in caller-owned frames, and audit the
// real include-expanded VICEROY image without changing any source or output.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { assemble } from "../lib/assemble.ts";
import { parameterLayout } from "../lib/stack-layout.ts";
import { callLayout } from "../lib/call-layout.ts";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { parse } from "../lib/parser.ts";
import { expandIncludes } from "../lib/include.ts";
import { prePhaseNodes, emitNodes, resetSourceTracking } from "../lib/codegen.ts";
import { getHandler, registerTag } from "../lib/registry.ts";
import { compileCasmV2Tag } from "../lib/v2/casm_bridge.ts";
import { buildFuncFragmentContract, compileCasmV2FuncFragment } from "../lib/v2/func_fragment_bridge.ts";
import { compileV2Fragment, type FragmentContract, type FragmentCall } from "../lib/v2/fragment.ts";
import { verifyFragmentMir } from "../lib/v2/fragment_verify.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { makePtrType, makeStructType, makeFunctionPtrType, UINT16_TYPE, UINT32_TYPE, type MirBlock, type MirInst, type MirOperand } from "../lib/v2/ir.ts";
import { runX86_16, type SimCallOptions } from "./v2_x86_sim.ts";

// Same registrations as the CLI; the audit hooks only the C emitter.
import "../tags/func.ts";
import { validateCodeRegionPlacement } from "../tags/code-region.ts";
import "../tags/c.ts";
import "../tags/c-draft.ts";
import "../tags/func-stub.ts";
import "../tags/while.ts";
import "../tags/call.ts";
import "../tags/call-named.ts";
import "../tags/far-call.ts";
import "../tags/note.ts";
import "../tags/hl-op.ts";
import "../tags/semantic.ts";
import "../tags/arr.ts";
import "../tags/zeroext.ts";
import "../tags/borland-ops.ts";
import "../tags/test-zero.ts";
import "../tags/signext.ts";
import "../tags/mul-const.ts";
import "../tags/clamp.ts";
import "../tags/struct.ts";
import { validateWideDSCounterViewPlacement } from "../tags/wide-ds-counter-view.ts";
import "../tags/enum.ts";
import "../tags/return.ts";
import "../tags/if.ts";
import "../tags/data.ts";
import "../tags/with-struct.ts";
import "../tags/ds-base.ts";

let passed = 0, failed = 0;
function test(name: string, fn: () => void): void {
  try { fn(); passed++; console.log(`  PASS ${name}`); }
  catch (error) { failed++; console.error(`  FAIL ${name}`, error); }
}
function fixture(params = ["int16_t input"], locals = ["int16_t local"], saved: string[] = [], convention = "far-caller"): CompileCtx {
  const ctx = new CompileCtx(0x9f00);
  const p = parameterLayout("fixture",params);
  const widths = p.names.map(n=>p.wideParameters.has(n)||p.farPointers.has(n)?4 as const:2 as const);
  ctx.func = new FuncContext("fixture", params, locals, 0, "", true, saved, [], [], [], "int16",
    callLayout("fixture", params.length, [], convention,widths));
  ctx.segIndex.set("fixture", 0);
  return ctx;
}
function contract(overrides: Partial<FragmentContract> = {}): FragmentContract {
  return {...buildFuncFragmentContract(fixture()), ...overrides};
}
function execute(source: string, ctx = fixture(), opts: Partial<SimCallOptions> = {}, suffix = ""): ReturnType<typeof runX86_16> {
  const fn = ctx.func!;
  const lines = compileCasmV2FuncFragment(source, ctx, "fixture.casm", 1);
  const asm = [`enter ${fn.localBytes()}, 0`, ...fn.savedRegs.map(r => `push ${r}`), ...lines, suffix].join("\n");
  return runX86_16({bytes: assemble(asm).bytes, convention: fn.callLayout.convention, stackArgs: [0x1234], ...opts});
}

test("bridge maps signed word param and local to the established BP frame", () => {
  const c = buildFuncFragmentContract(fixture());
  assert.deepEqual(c.frameBindings?.map(x => [x.name, x.bpOffset, x.width, x.signed]), [["input", 6, 2, true], ["local", -2, 2, true]]);
  assert.equal(c.mode, "func-fragment");
});
test("BP parameter to local load/store", () => assert.equal(execute("local = input; return local;").ax, 0x1234));
test("BP local to parameter store", () => assert.equal(execute("local = 0x4567; input = local; return input;").ax, 0x4567));
test("BP immediate word store", () => assert.equal(execute("local = 0xabcd; return local;").ax, 0xabcd));
test("BP immediate byte store and unsigned widening", () => assert.equal(execute("local = 0xab; return local;", fixture([], ["uint8_t local"]), {stackArgs: []}).ax, 0xab));
test("BP signed byte load and widening", () => assert.equal(execute("local = 0x80; return local;", fixture([], ["int8_t local"]), {stackArgs: []}).ax, 0xff80));
test("BP RMW wraps word and combines two frame operands", () => assert.equal(execute("local = 0xffff; local += input; local++; return local;", fixture(), {stackArgs: [7]}).ax, 7));
test("BP RMW byte store does not overwrite adjacent byte", () => {
  const ctx = fixture([], ["uint8_t lo", "uint8_t hi"]);
  assert.equal(execute("hi = 0x77; lo = 0xff; lo++; return hi;", ctx, {stackArgs: []}).ax, 0x77);
});
test("caller-owned frame declaration initializes the existing slot", () => assert.equal(execute("int16_t local = input; return local;").ax, 0x1234));
test("fresh lexical local uses scratch storage", () => assert.equal(execute("int16_t temporary = input; temporary += 3; return temporary;").ax, 0x1237));
test("early returns restore frame and saved SI/DI", () => {
  for (const input of [0, 5]) {
    const ctx = fixture(["int16_t input"], ["int16_t local"], ["si", "di"]);
    assert.equal(execute("if (input == 0) { return 99; } return input;", ctx, {stackArgs: [input]}).ax, input || 99);
  }
});
test("near callee-cleanup return restores frame and arguments", () => {
  const ctx = fixture(["int16_t input"], [], [], "near-callee");
  assert.equal(execute("return input;", ctx).ax, 0x1234);
});
test("external raw goto is linked and skips fallthrough", () => {
  const ctx = fixture();
  ctx.func!.rawGotoTargets = new Map([["finish", {name: "finish", rawLabel: ".finish", direction: "forward", immediateFallthrough: false}]]);
  assert.equal(execute("local = input; goto finish;", ctx, {}, "mov ax, 0xdead\nleave\nretf\n.finish:\nmov ax, [bp-2]\nleave\nretf").ax, 0x1234);
});
test("explicit near conditional external goto emits inverted short Jcc and forced rel16 JMP", () => {
  const ctx = fixture();
  ctx.func!.rawGotoTargets = new Map([["finish", {name: "finish", rawLabel: ".finish", direction: "forward", immediateFallthrough: false}]]);
  const source = "/* @casm branch=near */ if (input == 0) goto finish;";
  const c = buildFuncFragmentContract(ctx);
  const f = compileV2Fragment(source, c);
  verifyFragmentMir(f.mir, c);
  // CMP word [BP+6],0; JNE +3; JMP rel16 (relocation pending).
  assert.equal(Buffer.from(f.bytes).toString("hex"), "837e06007503e90000");
  assert.deepEqual(f.relocations, [{label:".finish", offset:7, relativeTo:9, width:2}]);
  assert(f.mir.flatMap(b => b.insts).some(i => i.op === "jcc" && i.cc === "ne" && i.encoding?.branchWidth === "short"));
  const lines = compileCasmV2FuncFragment(source, ctx, "fixture.casm", 1);
  assert(lines.some(l => l.trim() === "jmp near .finish"));
  for (const input of [0, 1, 0xffff]) for (const padding of [0, 160]) {
    const suffix = "mov ax, 11\nleave\nretf\n" + "nop\n".repeat(padding) + ".finish:\nmov ax, 22\nleave\nretf";
    assert.equal(execute(source, ctx, {stackArgs:[input]}, suffix).ax, input === 0 ? 22 : 11);
  }
  assert.throws(() => compileV2Fragment("/* @casm branch=near */ if (input) goto missing;", c), /undeclared external goto/);
});
test("near external conditional supports compound and wide comparisons without native near Jcc", () => {
  const ctx = fixture();
  ctx.func = new FuncContext("fixture", ["uint32_t input", "int16_t enabled"], [], 0, "", true,
    [], [], [], [], "int16", callLayout("fixture", 2, [], "far-caller", [4,2]));
  ctx.func.rawGotoTargets = new Map([["finish", {name:"finish", rawLabel:".finish", direction:"forward", immediateFallthrough:false}]]);
  const source = "/* @casm branch=near */ if (enabled && input > 65535UL) goto finish;";
  const c = buildFuncFragmentContract(ctx);
  const f = compileV2Fragment(source, c);
  verifyFragmentMir(f.mir, c);
  assert(f.relocations.length > 0);
  assert(f.relocations.every(r => r.width === 2 && f.bytes[r.offset-1] === 0xe9));
  assert(f.mir.flatMap(b => b.insts).filter(i => i.op === "jcc").every(i => i.encoding?.branchWidth !== "near"));
  for (const [lo,hi,enabled,want] of [[0,1,1,22],[65535,0,1,11],[0,1,0,11],[65535,65535,1,22]]) {
    assert.equal(execute(source, ctx, {stackArgs:[lo,hi,enabled]},
      "mov ax, 11\nleave\nretf\n" + "nop\n".repeat(160) + ".finish:\nmov ax, 22\nleave\nretf").ax, want);
  }
});
test("external rel8 relocation does not corrupt following code", () => {
  const ctx = fixture();
  ctx.func!.rawGotoTargets = new Map([["finish", {name:"finish", rawLabel:".finish", direction:"forward", immediateFallthrough:false}]]);
  const f = compileV2Fragment("/* @casm branch=short */ if (input == 0) goto finish; local = 9;", buildFuncFragmentContract(ctx));
  const site = f.relocations[0];
  assert.equal(site.width, 1);
  assert.equal(f.bytes[site.offset - 1], 0x74);
  assert.equal(f.bytes[site.relativeTo], 0xc7);
});
function mixedFixture(fixedFar = false, callerCleanup = false): CompileCtx {
  const ctx = fixture(["int16_t x", "int16_t y"], ["int16_t slot"]);
  const convention = callerCleanup ? "far-caller" : "far-callee";
  // Exercise the same pre-phase declaration path as the actual overlay stubs.
  prePhaseNodes(parse(`<func-stub>
    <name>overlay_worker</name>
    <addr>${fixedFar ? "0x0C28:0x000A" : "0x0100"}</addr>
    ${fixedFar ? "" : "<seg>0</seg>"}
    <params>int16_t x, int16_t y, int16_t *slot, int16_t flags, int16_t color</params>
    <reg-args>ax,dx,bx</reg-args>
    <call-convention>${convention}</call-convention>
    <return-type>int16_t</return-type>
  </func-stub>`, "mixed.casm"), ctx);
  return ctx;
}
test("mixed far callee-cleaned fragment call matches Borland pushes and register LEA", () => {
  const ctx = mixedFixture();
  const source = "return overlay_worker(x, y, &slot, 5, 6);";
  const c = buildFuncFragmentContract(ctx);
  const f = compileV2Fragment(source, c);
  verifyFragmentMir(f.mir, c);
  // right-to-left word pushes, three register arguments, PUSH CS + CALL,
  // no ADD SP (RETF 4 belongs to the callee).
  assert.equal(Buffer.from(f.bytes).toString("hex"), "6a066a058d5efe8b46068b56080ee80000c9cb");
  let calls = 0;
  const run = execute(source, ctx, {stackArgs:[7,9], externs:[{
    address:0x100, convention:"far-callee", stackBytes:4, fn: s => {
      calls++;
      assert.equal(s.regs.ax, 7);
      assert.equal(s.regs.dx, 9);
      assert.equal(s.regs.bx, (s.regs.bp-2)&0xffff);
      assert.equal(s.readStack16(0), 5);
      assert.equal(s.readStack16(2), 6);
      return 0x4321;
    }
  }]});
  assert.equal(run.ax, 0x4321);
  assert.equal(calls, 1);
});
test("form=far on a call expression forces the declared same-segment far address", () => {
  const ctx = mixedFixture();
  const c = buildFuncFragmentContract(ctx);
  const f = compileV2Fragment("return /* @casm form=far */ overlay_worker(x, y, &slot, 5, 6);", c);
  assert.equal(Buffer.from(f.bytes).toString("hex"), "6a066a058d5efe8b46068b56089a00010000c9cb");
  assert.equal(f.relocations.length, 0);
});
test("fixed far overlay stub emits immediate segment:offset with mixed arguments and correct cleanup", () => {
  for (const caller of [false,true]) {
    const ctx = mixedFixture(true, caller);
    const source = "/* @casm form=far */ return overlay_worker(x, y, &slot, 5, 6);";
    const c = buildFuncFragmentContract(ctx);
    const f = compileV2Fragment(source, c);
    verifyFragmentMir(f.mir, c);
    assert.equal(Buffer.from(f.bytes).toString("hex"), "6a066a058d5efe8b46068b56089a0a00280c" + (caller ? "83c404" : "") + "c9cb");
    assert.equal(f.relocations.length, 0);
    assert.throws(() => compileV2Fragment("overlay_worker(x, y);", c), /unsupported call argument layout/);
    const withoutStackArgs = f.mir.map(b => ({...b, insts:b.insts.filter(i => i.op !== "push")}));
    assert.throws(() => verifyFragmentMir(withoutStackArgs, c), /missing call stack arguments/);
    const withoutRegArg = f.mir.map(b => ({...b, insts:b.insts.filter(i => i.op !== "lea")}));
    assert.throws(() => verifyFragmentMir(withoutRegArg, c), /undefined register lane/);
  }
});
function callFixture(): CompileCtx {
  const ctx = fixture();
  ctx.funcIndex.set("sum", 0x100);
  ctx.segIndex.set("sum", 0);
  ctx.funcParamCounts.set("sum", 2);
  ctx.funcReturnTypes.set("sum", "int16");
  ctx.funcCallLayouts.set("sum", callLayout("sum", 2, [], "far-caller"));
  return ctx;
}
test("same-segment far call passes right-to-left stack args and cleans up", () => {
  const ctx = callFixture();
  let invoked = 0;
  const result = execute("local = sum(input, 9); return local;", ctx, {externs: [{address: 0x100, convention: "far-caller", stackBytes: 4, fn: s => {
    invoked++; assert.equal(s.readStack16(0), 0x1234); assert.equal(s.readStack16(2), 9);
    return s.readStack16(0) + s.readStack16(2);
  }}]});
  assert.equal(invoked, 1); assert.equal(result.ax, 0x123d);
});
test("near call passes arguments and cleans up before return", () => {
  const ctx = callFixture();
  ctx.funcCallLayouts.set("sum", callLayout("sum", 2, [], "near-caller"));
  assert.equal(execute("return sum(3, input);", ctx, {externs: [{address: 0x100, convention: "near-caller", stackBytes: 4, fn: s => {
    assert.equal(s.readStack16(0), 3); assert.equal(s.readStack16(2), 0x1234); return 0x5678;
  }}]}).ax, 0x5678);
});
test("signed and unsigned division and modulo execute accurately", () => {
  const ctx = fixture(["int16_t a", "int16_t b"], ["int16_t q", "int16_t r"]);
  assert.equal(execute("q = a / b; r = a % b; return q * 10 + r;", ctx, {stackArgs: [(-17) & 0xffff, 5]}).ax, ((-3) * 10 + (-2)) & 0xffff);
  const uctx = fixture(["uint16_t a", "uint16_t b"], ["uint16_t out"]);
  assert.equal(execute("out = a - a % b; return out;", uctx, {stackArgs: [50007, 1000]}).ax, 50000);
});
test("balanced scratch spilling preserves live register bindings", () => {
  const ctx = new CompileCtx(0x9f00);
  ctx.func = new FuncContext("spill_test", ["int16_t a", "int16_t b", "int16_t c"], ["int16_t out"], 0, "", true,
    [], ["ax", "cx", "dx"], [], [], "int16", callLayout("spill_test", 3, ["ax", "cx", "dx"], "far-caller"));
  ctx.segIndex.set("spill_test", 0);
  const run = execute("out = (a + b) + (b + c); return out + a + b + c;", ctx,
    {stackArgs: [], regArgs: {ax: 10, cx: 20, dx: 30}});
  // out = (10+20) + (20+30) = 80; return 80 + 10 + 20 + 30 = 140
  assert.equal(run.ax, 140);
});
test("moffs load and store work in func-fragment mode", () => {
  const ctx = fixture([], ["int16_t tmp"]);
  ctx.memIndex.set("g_src", {addr: 0x0200, type: "int16", note: ""});
  ctx.memIndex.set("g_dst", {addr: 0x0202, type: "int16", note: ""});
  const ds = new Map<number, number>([[0x0200, 0x34], [0x0201, 0x12]]);
  const run = execute("// @casm load=moffs store=moffs\ng_dst = g_src;\nreturn g_dst;", ctx, {stackArgs: [], dsInit: ds});
  assert.equal(run.ax, 0x1234);
  assert.equal(run.ds[0x0202], 0x34);
  assert.equal(run.ds[0x0203], 0x12);
});
test("dynamic stack array indexing reads and writes BP frame arrays", () => {
  const ctx = fixture(["int16_t idx"], ["int16_t arr[4]"], ["si"]);
  const run = execute("arr[0] = 11; arr[1] = 22; arr[2] = 33; arr[3] = 44; arr[idx] = arr[idx] + 100; return arr[idx];",
    ctx, {stackArgs: [2]});
  assert.equal(run.ax, 133);
});
test("32-bit wide param, wide local arithmetic, and wide stack argument pass", () => {
  const ctx = new CompileCtx(0x9f00);
  ctx.func = new FuncContext("wide_test", ["uint32_t wide_in"], ["uint32_t wide_v"], 0, "", true,
    [], [], [], [], "int16", callLayout("wide_test", 1, [], "far-caller", [4]));
  ctx.segIndex.set("wide_test", 0);
  ctx.funcIndex.set("consume32", 0x120);
  ctx.segIndex.set("consume32", 0);
  ctx.funcParamCounts.set("consume32", 1);
  ctx.funcParamTypes.set("consume32", ["uint32"]);
  ctx.funcReturnTypes.set("consume32", "int16");
  ctx.funcCallLayouts.set("consume32", callLayout("consume32", 1, [], "far-caller", [4]));
  let seenLo = 0, seenHi = 0;
  // Pass wide_in = 0x0005_FFFF (lo=0xffff, hi=0x0005), add 0x0001_0002 -> 0x0007_0001!
  const run = execute("wide_v = wide_in + (uint32_t)0x00010002; return consume32(wide_v);", ctx, {
    stackArgs: [0xffff, 0x0005],
    externs: [
      {address: 0x120, convention: "far-caller", stackBytes: 4, fn: s => {
        seenLo = s.readStack16(0); seenHi = s.readStack16(2); return (seenLo + seenHi) & 0xffff;
      }},
    ],
  });
  assert.equal(seenLo, 0x0001);
  assert.equal(seenHi, 0x0007);
  assert.equal(run.ax, 0x0008);
});
test("dos_irq_save_disable/restore, dos_in8/out8, and dos_atomic_exchange8 execute cleanly", () => {
  const ctx = fixture([], []);
  ctx.memIndex.set("busy", {addr: 0x0210, type: "uint8[2]", note: ""});
  const ds = new Map<number, number>([[0x0210, 0x05]]);
  const outLog: Array<[number, number]> = [];
  const run = execute(
    "uint16_t prior = dos_irq_save_disable();\n" +
    "dos_out8(0x20, 0x20);\n" +
    "// @casm reg=bx\n" +
    "uint8_t prev = dos_atomic_exchange8(&busy[0], 0x80);\n" +
    "uint8_t status = dos_in8(0x03DA);\n" +
    "dos_irq_restore(prior);\n" +
    "return (int16_t)prev + (int16_t)status;", ctx, {
      stackArgs: [], dsInit: ds,
      portIn: p => (p === 0x03DA ? 0x08 : 0),
      portOut: (p, v) => outLog.push([p, v]),
    });
  assert.equal(run.ax, 0x05 + 0x08);
  assert.equal(run.ds[0x0210], 0x80);
  assert.deepEqual(outLog, [[0x20, 0x20]]);
});
test("byte-swap idiom and companion array pointer subtraction compute exact offsets", () => {
  const ctx = new CompileCtx(0x9f00);
  ctx.func = new FuncContext("bswap", ["uint16_t x"], [], 0, "", true, [], ["cx"], [], [], "uint16",
    callLayout("bswap", 1, ["cx"], "far-caller"));
  ctx.segIndex.set("bswap", 0);
  assert.equal(execute("x = (uint16_t)((x << 8) | (x >> 8)); return x;", ctx, {stackArgs: [], regArgs: {cx: 0x1234}}).ax, 0x3412);

  const pctx = fixture(["uint16_t ptr_in"], ["uint16_t out_ptr"]);
  pctx.structIndex.set("Item", {size: 8, fields: new Map([["v", {offset: "0", type: "uint16", fieldSize: 2}]])});
  pctx.memIndex.set("arrA", {addr: 0x1000, type: "Item[4]", note: ""});
  pctx.memIndex.set("arrB", {addr: 0x1200, type: "Item[4]", note: ""});
  // ptr_in = 0x1010 (index 2 of arrA, stride 8) -> &arrB[ptr_in - arrA] must be 0x1210 (NOT 0x1280!)
  assert.equal(execute("out_ptr = (uint16_t)&arrB[ptr_in - arrA]; return out_ptr;", pctx, {stackArgs: [0x1010]}).ax, 0x1210);
});
test("switch statement and break in loop execute accurately", () => {
  const ctx = fixture(["int16_t ch"], ["int16_t res"]);
  const src =
    "res = 0;\n" +
    "// @casm switch-dispatch=sparse-byte\n" +
    "switch (ch) {\n" +
    "  case 'a': goto hit_a;\n" +
    "  case 'r': goto hit_r;\n" +
    "  case 'w': goto hit_w;\n" +
    "  default: goto hit_def;\n" +
    "}\n" +
    "hit_a: res = 1; goto done;\n" +
    "hit_r: res = 2; goto done;\n" +
    "hit_w: res = 3; goto done;\n" +
    "hit_def: res = 9;\n" +
    "done: return res;";
  assert.equal(execute(src, ctx, {stackArgs: ["a".charCodeAt(0)]}).ax, 1);
  assert.equal(execute(src, ctx, {stackArgs: ["r".charCodeAt(0)]}).ax, 2);
  assert.equal(execute(src, ctx, {stackArgs: ["w".charCodeAt(0)]}).ax, 3);
  assert.equal(execute(src, ctx, {stackArgs: ["z".charCodeAt(0)]}).ax, 9);

  const lctx = fixture(["int16_t n"], ["int16_t i"]);
  assert.equal(execute("i = 0; while (i < 10) { if (i == n) break; ++i; } return i;", lctx, {stackArgs: [4]}).ax, 4);
});
test("cleanup=reset-frame resets SP to BP when frame has no locals or saved regs", () => {
  const ctx = fixture(["int16_t input"], [], [], "far-caller");
  ctx.funcIndex.set("id", 0x100);
  ctx.segIndex.set("id", 0);
  ctx.funcParamCounts.set("id", 1);
  ctx.funcReturnTypes.set("id", "int16");
  ctx.funcCallLayouts.set("id", callLayout("id", 1, [], "far-caller"));
  const run = execute("// @casm cleanup=reset-frame\nreturn id(input);", ctx,
    {externs: [{address: 0x100, convention: "far-caller", stackBytes: 2, fn: s => s.readStack16(0) + 1}]});
  assert.equal(run.ax, 0x1235);
});
test("dead lexical reg=ax local is retired for subsequent reg=ax declaration", () => {
  const ctx = fixture(["int16_t input"], ["int16_t mid"]);
  const src =
    "// @casm reg=ax\nint16_t first = input + 1;\nmid = first;\n" +
    "// @casm reg=ax\nint16_t second = mid + 2;\nreturn second;";
  assert.equal(execute(src, ctx, {stackArgs: [10]}).ax, 13);
});

const r = (reg: Extract<MirOperand, {kind: "reg16"}>["reg"]): MirOperand => ({kind: "reg16", reg});
const imm = (value: number): MirOperand => ({kind: "imm", value});
const bp = (disp: number): MirOperand => ({kind: "mem", base: "bp", disp, width: 2});
const ins = (op: MirInst["op"], ...operands: MirOperand[]): MirInst => ({op, operands});
const label = (label: string): MirOperand => ({kind: "label", label});
function negative(name: string, insts: MirInst[], message: RegExp, c = contract()): void {
  test(name, () => {
    const mir: MirBlock[] = [{label: "entry", insts}];
    assert.throws(() => verifyFragmentMir(mir, c), (err: unknown) => {
      assert(err instanceof V2CompileError);
      assert.equal(err.diagnostic.pass, "verify"); assert.equal(err.diagnostic.code, "VERIFY_FRAGMENT");
      assert.match(err.message, message); return true;
    });
  });
}
negative("reject undeclared BP slot", [ins("mov", r("ax"), bp(-4))], /undeclared caller BP slot/);
negative("reject function prologue inside fragment", [ins("mov", r("bp"), r("sp"))], /forbidden frame prologue/);
negative("reject return without frame epilogue", [ins("mov", r("ax"), imm(1)), ins("retf")], /incorrect function epilogue/);
negative("reject undefined return value", [ins("leave"), ins("retf")], /undefined function return value/);
negative("reject unbalanced stack before return", [ins("mov", r("ax"), imm(1)), ins("push", r("ax")), ins("leave"), ins("retf")], /unbalanced SP before function return/);
negative("reject wrong return kind", [ins("leave"), ins("ret")], /return violates enclosing function epilogue/);
negative("reject undeclared external goto", [ins("jmp", label("missing"))], /undeclared external jump/);
negative("reject undeclared call ABI", [ins("call", label("unknown"))], /undeclared call ABI/);
const knownCall: FragmentCall = {name: "sum", target: {kind: "label", label: "sum"}, layout: callLayout("sum", 2, [], "near-caller"), returnBytes: 2};
const callInst: MirInst = {...ins("call", knownCall.target), callLayout: knownCall.layout, callReturnBytes: 2};
negative("reject missing stack arguments", [callInst], /missing call stack arguments/, contract({calls: [knownCall]}));
negative("reject missing caller cleanup", [ins("push", imm(1)), ins("push", imm(2)), callInst], /unbalanced SP/, contract({calls: [knownCall]}));
negative("reject excessive stack cleanup", [ins("push", imm(1)), ins("add", r("sp"), imm(4))], /invalid caller stack cleanup/);
negative("reject popf without matching pushf", [ins("popf")], /invalid function fragment popf/);
negative("reject unbalanced pushf before return", [ins("pushf"), ins("mov", r("ax"), imm(1)), ins("leave"), ins("retf")], /unbalanced SP before function return/);
negative("reject invalid IN destination register", [ins("in", r("bx"), r("dx"))], /invalid IN operands/);
negative("reject OUT immediate port above 255", [ins("mov", {kind: "reg8", reg: "al"}, imm(0)), ins("out", imm(300), {kind: "reg8", reg: "al"})], /invalid OUT operands/);
negative("reject IDIV with undefined DX", [ins("mov", r("ax"), imm(10)), ins("mov", r("cx"), imm(3)), ins("idiv", r("cx"))], /read before assignment: undefined register lane or frame byte dl/);
negative("reject indexed SS access outside declared frameArrays", [ins("mov", r("si"), imm(0)), ins("mov", r("ax"), {kind: "mem", base: "bp", index: "si", disp: -4, width: 2})], /SS access must name a caller BP slot/, contract({scratchRegs: ["ax", "bx", "cx", "dx", "si"]}));
negative("reject mov sp, bp cleanup when function has locals", [ins("push", imm(1)), ins("mov", r("sp"), r("bp"))], /unverifiable explicit SP write/);
const wideCall: FragmentCall = {name: "w", target: {kind: "label", label: "w"}, layout: callLayout("w", 1, [], "near-caller", [4]), returnBytes: 2};
const wideCallInst: MirInst = {...ins("call", wideCall.target), callLayout: wideCall.layout, callReturnBytes: 2};
negative("reject 4-byte stack argument call with only 1 word pushed", [ins("push", imm(1)), wideCallInst], /missing call stack arguments/, contract({calls: [wideCall]}));
negative("reject CLD under df-contract=preserve", [ins("cld")], /DF modified under preserve contract/);

// The audit is installed temporarily, keeping the original C emitter as the
// sole producer of the baseline. Every candidate is compiled with the live
// FuncContext (including raw-label and frame information) at its emission site.
function audit(): void {
  const root = resolve(dirname(fileURLToPath(import.meta.url)), "../../..");
  const path = resolve(root, "src/VICEROY.casm");
  const ast = expandIncludes(parse(readFileSync(path, "utf8"), "VICEROY.casm"), dirname(path));
  const ctx = new CompileCtx(0x9f00);
  validateCodeRegionPlacement(ast); validateWideDSCounterViewPlacement(ast);
  prePhaseNodes(ast, ctx);
  ctx.validateEnumNames(); ctx.validateWideDSCounterViews(); ctx.validateCodeRegions();
  type Candidate = {id: number; name: string; where: string; lines?: string[]; externalLabels?: readonly string[]; error?: string};
  const candidates: Candidate[] = [];
  const original = getHandler("c")!;
  registerTag("c", (children, ctx, emit) => {
    if (!ctx.func || ctx.codeRegion || ctx.func.completeCBody) return original(children, ctx, emit);
    const first = children[0];
    const file = first?.sourceFile ?? "<inline C>";
    const line = first?.lineNum ?? 1;
    const source = children.map(c => c.kind === "line" ? c.text : "").join("\n");
    if (/^\s*\/\*\s*@casm-backend\s+v2\s*\*\//.test(source)) return original(children, ctx, emit);
    const before = ctx.artifacts.length;
    const entry: Candidate = {id: -1, name: ctx.func.name, where: `${file}:${line}`};
    try {
      entry.externalLabels = buildFuncFragmentContract(ctx, file, line).externalLabels;
      entry.lines = compileCasmV2FuncFragment(source, ctx, file, line);
    } catch (e) {
      entry.error = e instanceof V2CompileError ? `${e.diagnostic.pass}: ${e.diagnostic.message}` : String(e);
    } finally {
      ctx.artifacts.length = before;
    }
    const legacy = original(children, ctx, emit);
    const marker = legacy.find(l => /^; #c-fragment-start \d+$/.test(l));
    assert(marker, `${entry.where}: baseline missing fragment marker`);
    entry.id = Number(marker.split(" ").at(-1));
    candidates.push(entry);
    return legacy;
  });
  let lines: string[];
  try { resetSourceTracking(); lines = emitNodes(ast, ctx); }
  finally { registerTag("c", original); }
  const baseline = assemble(lines.join("\n"), path);
  assert.equal(baseline.bytes.length, 123493);
  assert.deepEqual(baseline.spanMismatches, []);
  assert.deepEqual(baseline.offsetErrors, []);
  const spans = new Map(baseline.cFragments.map(f => [f.id, f]));
  // Resolve raw dot-labels in their real enclosing SPAN. A label-only line
  // has no assembler index entry, so its address is that of the next indexed
  // line (possibly ENDSPAN). No source offsets or guessed relocations are used.
  const labels = new Map<string, number>();
  let scope = "", indexed = 0;
  for (const [i, line] of lines.entries()) {
    const start = /^\s*SPAN\s+(\w+)/i.exec(line);
    if (start) scope = start[1];
    if (/^\s*ENDSPAN\b/i.test(line)) scope = "";
    const label = /^\s*(\.[\w.]+):/.exec(line);
    if (!label) continue;
    while (indexed < baseline.index.length && baseline.index[indexed].line < i + 1) indexed++;
    labels.set(scope + label[1], baseline.index[indexed]?.offset ?? baseline.bytes.length);
  }
  const failures = new Map<string, {count: number; example: string}>();
  function record(reason: string, c: Candidate): void {
    // Normalize changing identifier/offset details while retaining the actual
    // diagnostic category and a representative, precise source location.
    const key = reason.replace(/(?:unknown|undeclared) (?:fragment )?(?:name|call|variable|external goto|global) [\w.]+/g, m => m.replace(/[\w.]+$/, "<name>"))
      .replace(/\bframe:-?\d+\b/g, "frame:<offset>");
    const prior = failures.get(key);
    if (prior) prior.count++;
    else failures.set(key, {count: 1, example: `${c.name} (${c.where}): ${reason}`});
  }
  let verified = 0, exact = 0, linkFailures = 0;
  for (const c of candidates) {
    const f = spans.get(c.id);
    assert(f, `missing baseline bytes for ${c.name} at ${c.where}`);
    if (!c.lines) { record(c.error!, c); continue; }
    verified++;
    // Independently link one candidate at its original image address, with
    // raw external labels resolved against the unchanged baseline. Padded
    // assembly ensures numeric CALL targets use actual image-relative offsets.
    try {
      const external = new Set(c.externalLabels);
      const linked = c.lines.map(line => line.replace(/(\s)(\.[\w.]+)$/, (all, space, target) => {
        if (!external.has(target)) return all;
        const addr = labels.get(c.name + target);
        assert(addr !== undefined, `missing external label ${target}`);
        return space + "0x" + addr.toString(16);
      }));
      const actual = assemble([...(f.start ? [`resb ${f.start}`] : []), ...linked].join("\n"), c.where);
      const bytes = actual.bytes.subarray(f.start);
      if (bytes.length === f.size && Buffer.from(bytes).equals(
        Buffer.from(baseline.bytes.subarray(f.start, f.start + f.size)))) exact++;
    } catch (e) {
      linkFailures++;
      record(`image link: ${String(e).replace(/^Error: .*?:\d+: /, "")}`, c);
    }
  }
  console.log(`\nVICEROY partial-function island audit (${candidates.length} islands)`);
  console.log(`  baseline: ${baseline.bytes.length} legacy-emitted bytes, SHA256 ${createHash("sha256").update(baseline.bytes).digest("hex")}`);
  console.log(`  compiled & verifyFragmentMir passed: ${verified}/${candidates.length}`);
  console.log(`  exact baseline bytes: ${exact}/${candidates.length}`);
  console.log(`  verified but image-link failed: ${linkFailures}`);
  console.log("  Top 10 failure reasons (compile/verify/link):");
  for (const [reason, info] of [...failures].sort((a, b) => b[1].count - a[1].count || a[0].localeCompare(b[0])).slice(0, 10))
    console.log(`    ${info.count}: ${reason}\n      example: ${info.example}`);
  console.log(`  unique locations: ${new Set(candidates.map(c => c.where)).size}; unique owner/location: ${new Set(candidates.map(c => c.name + c.where)).size}`);
  assert(candidates.length > 0, "partial-function island inventory is empty");
  assert.equal(verified, candidates.length, `expected 100% partial-function islands verified, got ${verified}/${candidates.length}`);
  assert.equal(exact, candidates.length, `expected 100% partial-function islands exact, got ${exact}/${candidates.length}`);
  assert.equal(linkFailures, 0, `unexpected image-link failures: ${linkFailures}`);
}
// Distinct segment and DS sentinels catch both missing overrides and a
// failure to restore DS. Oracles below are literal 8086 instruction bytes.
function farFixture(type = "uint16_t", saved: string[] = []): CompileCtx {
  const ctx = fixture();
  ctx.func = new FuncContext("fixture", [type + " far *p"], [type + " out"], 0, "", true,
    saved, [], [], [], "int16", callLayout("fixture", 1, [], "far-caller", [4]));
  return ctx;
}
test("far fragment LES byte/word loads and stores use BX, SI and DI", () => {
  for (const [base, modrm, rm] of [["bx","5e","47"],["si","76","44"],["di","7e","45"]]) {
    for (const [type, width, opcode, store] of [["uint8_t",1,"8a","88"],["uint16_t",2,"8b","89"]] as const) {
      const ctx = farFixture(type, base === "bx" ? [] : [base]), c = buildFuncFragmentContract(ctx);
      const hint = "/* @casm seg=es loc=" + base + " */ ";
      const src = "out = " + hint + "p[2]; " + hint + "p[3] = out;";
      const load = compileV2Fragment("out = " + hint + "p[2];", c);
      verifyFragmentMir(load.mir,c);
      const disp = width === 1 ? "02" : "04";
      assert.equal(Buffer.from(load.bytes).toString("hex"), "c4"+modrm+"0626"+opcode+rm+disp+(width === 1 ? "8846fe" : "8946fe"));
      const write = compileV2Fragment(hint+"p[3] = out;",c);
      verifyFragmentMir(write.mir,c);
      assert.equal(Buffer.from(write.bytes).toString("hex"),opcode+"46fe"+"c4"+modrm+"0626"+store+rm+(width === 1 ? "03" : "06"));
      const run = execute(src+" return out;", ctx, {stackArgs:[0x100,0x5000],
        farSegs:new Map([[0x5000,new Map([[0x100+2*width,0x34],[0x101+2*width,0x12]])]])});
      assert.equal(run.ax,width === 1 ? 0x34 : 0x1234);
      assert.equal(run.farSegs.get(0x5000)![0x100+3*width],0x34);
      if (width === 2) assert.equal(run.farSegs.get(0x5000)![0x107],0x12);
    }
  }
});
test("far fragment scoped LDS reads and writes restore original DS", () => {
  const ctx = farFixture(), c = buildFuncFragmentContract(ctx);
  ctx.memIndex.set("sentinel",{addr:0x200,type:"uint16",note:""});
  const src = "out = /* @casm seg=ds */ p[2]; /* @casm seg=ds */ p[3] = out;";
  const f = compileV2Fragment(src,c);
  verifyFragmentMir(f.mir,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"1ec55e068b47041f8946fe8b46fe1ec55e068947061f");
  const run = execute(src+" return sentinel + out;",ctx,{stackArgs:[0x100,0x5000],
    dsInit:new Map([[0x200,7],[0x201,0]]),
    farSegs:new Map([[0x5000,new Map([[0x104,0x34],[0x105,0x12],[0x200,99]])]])});
  assert.equal(run.ax,0x123b);
  assert.equal(run.farSegs.get(0x5000)![0x106],0x34);
  assert.equal(run.farSegs.get(0x5000)![0x107],0x12);
  const mutate = (fn: (i:MirInst)=>MirInst|undefined) => f.mir.map(b=>({...b,insts:b.insts.flatMap(i=>{const v=fn(i);return v?[v]:[];})}));
  assert.throws(()=>verifyFragmentMir(mutate(i=>i.op==="pop"&&i.operands[0]?.kind==="sreg"?undefined:i),c),/LDS requires a scoped saved DS/);
  assert.throws(()=>verifyFragmentMir(mutate(i=>i.op==="mov"&&i.operands.some(o=>o.kind==="mem"&&o.base==="bx")?
    {...i,operands:i.operands.map(o=>o.kind==="mem"?{...o,base:"si"}:o)}:i),c),/LDS scope requires exactly one scalar access/);
  // Even balanced pushes/pops cannot justify a scope split by a CFG label.
  const block=f.mir.find(b=>b.insts.some(i=>i.op==="lds"))!;
  const splitAt=block.insts.findIndex(i=>i.op==="lds")+1;
  const split=f.mir.flatMap(b=>b===block?[{...b,insts:b.insts.slice(0,splitAt)},
    {label:"scope-interior",insts:b.insts.slice(splitAt)}]:[b]);
  assert.throws(()=>verifyFragmentMir(split,c),/LDS requires a scoped saved DS/);
  assert.throws(()=>verifyFragmentMir(mutate(i=>i.op==="lds"?{...i,operands:[i.operands[0],bp(10)]}:i),c),
    /undeclared caller BP slot/);

});
test("far fragment global far slot and multiple far operands", () => {
  const ctx = farFixture();
  ctx.memIndex.set("q",{addr:0x200,type:"uint16_t far *",note:""});
  const run = execute("out = p[0] + q[1]; p[2] = q[1]; return out;",ctx,{stackArgs:[0x100,0x5000],
    dsInit:new Map([[0x200,0],[0x201,2],[0x202,0],[0x203,0x60]]),
    farSegs:new Map([[0x5000,new Map([[0x100,9]])],[0x6000,new Map([[0x202,11]])]])});
  assert.equal(run.ax,20);
  assert.equal(run.farSegs.get(0x5000)![0x104],11);
  const f=compileV2Fragment("out = /* @casm seg=ds */ q[1];",buildFuncFragmentContract(ctx));
  assert.equal(Buffer.from(f.bytes).toString("hex"),"1ec51e00028b47021f8946fe");
});
test("far fragment stack local, split local and dynamic ES index", () => {
  for (const local of ["uint16_t far *q","uint16_t far *q @split=si"]) {
    const ctx=fixture();
    ctx.func=new FuncContext("fixture",["uint16_t far *p"],[local,"uint16_t out"],0,"",true,
      local.includes("split")?["si"]:[],[],[],[],"int16",callLayout("fixture",1,[],"far-caller",[4]));
    const src="q=p; out=q[2]; return out;";
    const run=execute(src,ctx,{stackArgs:[0x100,0x5000],farSegs:new Map([[0x5000,new Map([[0x104,0x34],[0x105,0x12]])]])});
    assert.equal(run.ax,0x1234);
    const f=compileV2Fragment("q=p; out="+(local.includes("split")?"":"/* @casm seg=ds */ ")+"q[2];",buildFuncFragmentContract(ctx));
    verifyFragmentMir(f.mir,buildFuncFragmentContract(ctx));
    assert(f.mir.flatMap(b=>b.insts).some(i=>local.includes("split")?i.op==="mov"&&i.operands[0]?.kind==="sreg"&&i.operands[0].reg==="es":i.op==="lds"));
  }
  const ctx=farFixture("uint16_t",["si"]);
  const run=execute("out=2; out=p[out]; return out;",ctx,{stackArgs:[0x100,0x5000],
    farSegs:new Map([[0x5000,new Map([[0x104,0x34],[0x105,0x12]])]])});
  assert.equal(run.ax,0x1234);
});
test("far fragment reuse checked and const/wide pointer misuse rejected", () => {
  const c=buildFuncFragmentContract(farFixture());
  const f=compileV2Fragment("out=p[0]; out=/* @casm seg=reuse */ p[1];",c);
  assert.equal(f.mir.flatMap(b=>b.insts).filter(i=>i.op==="les").length,1);
  assert.throws(()=>compileV2Fragment("out=/* @casm seg=reuse */ p[0];",c),/reuse is not proven/);
  assert.throws(()=>compileV2Fragment("p[0]=1; out=/* @casm seg=reuse */ p[1];",c),/reuse is not proven/);
  assert.throws(()=>compileV2Fragment("p[0]=1;",{...c,frameBindings:c.frameBindings!.map(b=>b.name==="p"?{...b,type:{...makePtrType(UINT16_TYPE,false,"far"),constPointee:true}}:b)}),/pointer to const/);
  assert.throws(()=>compileV2Fragment("out=/* @casm seg=ds */ p[out];",c),/LDS|dynamic/);
});
// Raw register locals belong to the island input/continuation contract,
// not to every call made by every C fragment in the enclosing function.
function rawCallFixture(): CompileCtx {
  const ctx = fixture([], []);
  ctx.func = new FuncContext("fixture", [], [], 0, "", true, [], [], [], [], "int16",
    callLayout("fixture", 0, [], "far-caller"), undefined, ["int16_t bx_val=bx"]);
  prePhaseNodes(parse(`<func-stub>
    <name>callee</name>
    <addr>0x0100</addr>
    <seg>0</seg>
    <params></params>
    <call-convention>far-caller</call-convention>
    <return-type>void</return-type>
  </func-stub>`, "call.casm"), ctx);
  return ctx;
}
test("unused raw import does not cause call saves; live raw import does", () => {
  const ctx = rawCallFixture();
  ctx.func!.rawCallDeadRegs = new Set(["bx"]); // explicit dead continuation
  const dead = "callee();";
  const c = buildFuncFragmentContract(ctx, "fixture", 1, dead);
  const f = compileV2Fragment(dead, c);
  assert.equal(Buffer.from(f.bytes).toString("hex"), "0ee80000");
  verifyFragmentMir(f.mir, c);
  const live = "callee(); return bx_val;";
  const lc = buildFuncFragmentContract(ctx, "fixture", 1, live);
  const lf = compileV2Fragment(live, lc);
  assert.equal(Buffer.from(lf.bytes).toString("hex"), "530ee800005b8bc3c9cb");
  const actual = execute(live, ctx, {stackArgs: [], regArgs: {bx: 0x1234}, externs: [{
    address: 0x100, convention: "far-caller", stackBytes: 0,
    fn: state => { state.regs.bx = 0xdead; },
  }]});
  assert.equal(actual.ax, 0x1234);
  const removed = lf.mir.map(b => ({...b, insts: b.insts.filter(i =>
    !(i.op === "push" || i.op === "pop") || i.operands[0]?.kind !== "reg16" || i.operands[0].reg !== "bx")}));
  assert.throws(() => verifyFragmentMir(removed, lc), /read before assignment|missing required call preservation/);
  // An opaque raw successor may consume BX. Explicit preserve also wins.
  ctx.func!.rawCallDeadRegs = new Set();
  assert.equal(Buffer.from(compileV2Fragment(dead, buildFuncFragmentContract(ctx, "fixture", 1, dead)).bytes).toString("hex"), "530ee800005b");
  ctx.func!.rawCallDeadRegs = new Set(["bx"]);
  assert.equal(Buffer.from(compileV2Fragment(dead, buildFuncFragmentContract(ctx, "fixture", 1, dead)).bytes).toString("hex"), "0ee80000");
  const explicit = "/* @casm preserve=bx */ callee();";
  assert.equal(Buffer.from(compileV2Fragment(explicit, buildFuncFragmentContract(ctx, "fixture", 1, explicit)).bytes).toString("hex"), "530ee800005b");
});
test("mixed function emitter respects raw successor liveness and terminal calls", () => {
  for (const [tail, expectedSave] of [["mov bx, 9", false], ["mov ax, bx", true], ["mov bl, 9", true]] as const) {
    const ctx = new CompileCtx(0x9f00);
    const ast = parse(`<func-stub>
      <name>callee</name>
      <addr>0x0100</addr>
      <seg>0</seg>
      <params></params>
      <call-convention>far-caller</call-convention>
      <return-type>void</return-type>
    </func-stub>
    <func>
      <name>fixture</name>
      <addr>0</addr>
      <seg>0</seg>
      <return-type>int16_t</return-type>
      <raw-reg-locals>int16_t bx_val=bx</raw-reg-locals>
      mov bx, 42
      <c>
        callee();
      </c>
      ${tail}
      <c>
        return bx_val;
      </c>
    </func>`, "raw-call.casm");
    prePhaseNodes(ast,ctx);
    const lines = emitNodes(ast,ctx);
    const begin = lines.findIndex(l => l.includes("#c-fragment-start"));
    const end = lines.findIndex(l => l.includes("#c-fragment-end"));
    assert(begin >= 0 && end > begin);
    const callIsland = lines.slice(begin,end).map(l => l.trim());
    assert.equal(callIsland.includes("push bx"), expectedSave);
    assert.equal(callIsland.includes("pop bx"), expectedSave);
  }
  const ctx = rawCallFixture();
  prePhaseNodes(parse(`<func-stub>
    <name>result_worker</name>
    <addr>0x0200</addr>
    <seg>0</seg>
    <params></params>
    <call-convention>far-caller</call-convention>
    <return-type>int16_t</return-type>
  </func-stub>`, "result.casm"),ctx);
  ctx.func!.rawCallDeadRegs = new Set(); // a raw tail is unknown, but the C return bypasses it
  const source = "return result_worker();";
  const c = buildFuncFragmentContract(ctx,"fixture",1,source);
  assert(c.regBindings.some(b => b.name === "bx_val"));
  const f = compileV2Fragment(source,c);
  verifyFragmentMir(f.mir,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"0ee80000c9cb");
  // A call on the left of a larger expression must not overwrite the
  // imported AX value read on its right, even though both are in one stmt.
  ctx.func = new FuncContext("fixture", [], [], 0, "", true, [], [], [], [], "int16",
    callLayout("fixture", 0, [], "far-caller"), undefined, ["int16_t ax_val=ax"]);
  const expr = "return result_worker() + ax_val;";
  const ec = buildFuncFragmentContract(ctx,"fixture",1,expr);
  const ef = compileV2Fragment(expr,ec);
  assert(ef.mir.flatMap(b=>b.insts).some(i=>i.op==="push"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="ax"));
  const run = execute(expr,ctx,{stackArgs:[],regArgs:{ax:10},externs:[{
    address:0x200, convention:"far-caller", stackBytes:0, fn:()=>7,
  }]});
  assert.equal(run.ax,17);
});
test("memory-to-memory field copy cannot clobber its destination base", () => {
  const ctx = fixture(["struct Record *input"], [], ["si"]);
  ctx.func = new FuncContext("fixture", ["struct Record *input"], [], 0, "", true,
    ["si"], [], [], ["struct Record *record=si"], "int16", callLayout("fixture", 1, [], "far-caller"));
  ctx.structIndex.set("Record", {size: 6, fields: new Map([
    ["current", {offset: "0", type: "uint16", fieldSize: 2}],
    ["base", {offset: "4", type: "uint16", fieldSize: 2}],
  ])});
  const c = buildFuncFragmentContract(ctx);
  const copy = "record->current = record->base;";
  const f = compileV2Fragment(copy, c);
  assert.equal(Buffer.from(f.bytes).toString("hex"), "8b44048904");
  verifyFragmentMir(f.mir,c);
  assert.throws(() => verifyFragmentMir(f.mir,{...c,scratchRegs:[]}), /write to undeclared register lane/);
  const cx = compileV2Fragment(copy,{...c,scratchRegs:["cx"]});
  assert.equal(Buffer.from(cx.bytes).toString("hex"),"8b4c04890c");
  const run = execute("record=input; " + copy + " return record->current;", ctx,
    {stackArgs: [0x100], dsWords: new Map([[0x100,0xaaaa],[0x104,0x200],[0x200,0xbbbb]])});
  assert.equal(run.ax, 0x200);
  assert.equal(run.ds[0x101], 2);
  assert.equal(run.ds[0x200], 0xbb);
  // With only SI writable, spilling SI into itself must be rejected instead
  // of emitting an apparently valid but self-clobbering destination address.
  assert.throws(() => compileV2Fragment(copy, {...c, scratchRegs: []}), /no declared scratch register/);
});
test("word mask branch uses non-destructive TEST with or without form hint", () => {
  const c = contract({regBindings: [{name:"render_flags",reg:"bx",width:2,mode:"inout",type:UINT16_TYPE}],
    scratchRegs:["ax","cx","dx"], externalLabels:[".done"]});
  for (const hint of ["", "/* @casm form=test */ "]) {
    const f = compileV2Fragment(hint + "if ((render_flags & 2) == 0) goto done;", c);
    assert.equal(Buffer.from(f.bytes).toString("hex"), "f7c302007400");
    verifyFragmentMir(f.mir,c);
    assert.throws(() => verifyFragmentMir(f.mir,{...c,flagsContract:"preserve"}), /flags modified/);
  }
});
test("lexical zero forms choose exact accumulator encodings and reject nonzero/flags-live cases", () => {
  const c = contract();
  for (const [form, bytes] of [["sub-zero","2bc0"],["xor-zero","33c0"]]) {
    const source = `/* @casm loc=ax form=${form} */ int16_t x = 0;`;
    const f = compileV2Fragment(source,c);
    assert.equal(Buffer.from(f.bytes).toString("hex"),bytes);
    verifyFragmentMir(f.mir,c);
    assert.throws(() => compileV2Fragment(source.replace("= 0", "= 1"),c), /requires a register initialized to zero/);
    assert.throws(() => verifyFragmentMir(f.mir,{...c,flagsContract:"preserve"}), /flags modified/);
  }
});
test("lexical scalar LEA supports legal base and signed displacement only", () => {
  for (const [base,dest,disp,bytes] of [["si","ax",1,"8d4401"],["di","dx",2,"8d5502"],["bx","ax",-3,"8d47fd"]] as const) {
    const c = contract({regBindings:[{name:"base_value",reg:base,width:2,mode:"inout",type:UINT16_TYPE}],scratchRegs:["ax","dx","cx"]});
    const source = `/* @casm loc=${dest} form=lea */ int16_t x = base_value + ${disp};`;
    const f = compileV2Fragment(source,c);
    assert.equal(Buffer.from(f.bytes).toString("hex"),bytes);
    verifyFragmentMir(f.mir,c);
    assert.throws(() => compileV2Fragment(source.replace(`+ ${disp}`,"+ 65536"),c), /signed displacement/);
    assert.throws(() => verifyFragmentMir(f.mir,{...c,regBindings:[]}), /read before assignment/);
  }
  // BP addressing remains subject to the verifier's existing declared
  // caller-frame-slot rule even though LEA does not read that memory.
  const bc = contract({regBindings:[{name:"base_value",reg:"bp",width:2,mode:"in",type:UINT16_TYPE}],scratchRegs:["ax"]});
  const bpSource = "/* @casm loc=ax form=lea */ int16_t x = base_value - 2;";
  const bf = compileV2Fragment(bpSource,bc);
  assert.equal(Buffer.from(bf.bytes).toString("hex"),"8d46fe");
  assert.throws(()=>verifyFragmentMir(bf.mir,{...bc,frameBindings:[]}),/undeclared caller BP slot/);
  const c = contract({regBindings:[{name:"base_value",reg:"cx",width:2,mode:"inout",type:UINT16_TYPE}],scratchRegs:["ax"]});
  assert.throws(() => compileV2Fragment("/* @casm loc=ax form=lea */ int16_t x = base_value + 1;",c), /signed displacement/);
});
test("module-relative numeric far declarations use PUSH CS / near CALL in both bridges",()=>{
  const ctx=new CompileCtx(0x9f00);
  const ast=parse(`; VROOMM module 99; payload file offset 0x0000; 512 bytes
bits 16
org 0
<func-stub>
  <name>local_worker</name>
  <addr>0x181F:0x0100</addr>
  <params></params>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
</func-stub>
<func-stub>
  <name>local_worker</name>
  <addr>0x0100</addr>
  <seg>0</seg>
  <params></params>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
</func-stub>
<func-stub>
  <name>high_offset_worker</name>
  <addr>0xA100</addr>
  <seg>0</seg>
  <params></params>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
</func-stub>
<func-stub>
  <name>fixed_worker</name>
  <addr>0x0000:0x0100</addr>
  <params></params>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
</func-stub>
<func>
  <name>whole</name>
  <addr>0</addr>
  <seg>0</seg>
  <params></params>
  <no-prologue>1</no-prologue>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
  <c>
    return /* @casm form=far */ local_worker();
  </c>
</func>
resb 251
<func>
  <name>local_worker</name>
  <addr>0x0100</addr>
  <seg>0</seg>
  <params></params>
  <no-prologue>1</no-prologue>
  <call-convention>far-caller</call-convention>
  <return-type>int16_t</return-type>
  <c>
    return 0x2468;
  </c>
</func>`,"module.casm");
  prePhaseNodes(ast,ctx);
  assert(ctx.moduleRelative);
  assert.equal(ctx.funcIndex.get("high_offset_worker"),0xa100);
  const bytecode=assemble(emitNodes(ast,ctx).join("\n")).bytes;
  assert.equal(Buffer.from(bytecode.slice(0,5)).toString("hex"),"0ee8fc00cb");
  assert.equal(Buffer.from(bytecode.slice(0x100)).toString("hex"),"b86824cb");
  ctx.func=new FuncContext("whole",[],[],0,"",false,[],[],[],[],"int16",callLayout("whole",0,[],"far-caller"));
  const c=buildFuncFragmentContract(ctx);
  const local=compileV2Fragment("return /* @casm form=far */ local_worker();",c);
  assert.equal(Buffer.from(local.bytes).toString("hex"),"0ee80000cb");
  assert.equal(local.relocations.length,1); // rel16 linker placeholder, not a segment relocation
  assert.equal(local.relocations[0].width,2);
  verifyFragmentMir(local.mir,c);
  const withoutCs=local.mir.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="push"&&i.operands[0]?.kind==="sreg"))}));
  assert.throws(()=>verifyFragmentMir(withoutCs,c),/requires pushed CS/);
  const fixed=compileV2Fragment("return /* @casm form=far */ fixed_worker();",c);
  assert.equal(Buffer.from(fixed.bytes).toString("hex"),"9a00010000cb");
  assert.equal(fixed.relocations.length,0);
  assert.throws(()=>compileV2Fragment("return /* @casm seg=reuse */ fixed_worker();",c),/not legal on this call/);
  assert.throws(()=>compileV2Fragment("return /* @casm seg=reload */ local_worker();",c),/not legal on this call/);
  const run=runX86_16({bytes:bytecode,convention:"far-caller"});
  assert.equal(run.ax,0x2468);
});
test("far struct fragment reuses ES and BX across proven private-frame stores",()=>{
  const ctx=fixture();
  ctx.func=new FuncContext("fixture",["struct Record far *p"],["uint16_t out"],0,"",true,[],[],[],[],"int16",
    callLayout("fixture",1,[],"far-caller",[4]));
  ctx.structIndex.set("Record",{size:4,fields:new Map([
    ["a",{offset:"0",fieldSize:2,type:"uint16"}],["b",{offset:"2",fieldSize:2,type:"uint16"}],
  ])});
  ctx.moduleRelative=true;ctx.func.privateFrameEntryC=true;
  const source="p->a=0x1234; /* @casm seg=reuse */ p->b=0x5678; out=p->a; return out;";
  const c=buildFuncFragmentContract(ctx,"fixture",1,source);
  assert(c.privateFarPointerSlots?.has("p"));
  const f=compileV2Fragment(source,c);
  assert.equal(f.mir.flatMap(b=>b.insts).filter(i=>i.op==="les").length,1);
  const noHints=source.replace("/* @casm seg=reuse */ ","");
  const old=compileV2Fragment(noHints,{...c,reuseFarBase:false});
  assert.equal(old.bytes.length-f.bytes.length,6);
  verifyFragmentMir(f.mir,c);
  const run=execute(source,ctx,{stackArgs:[0x100,0x5000],farSegs:new Map([[0x5000,new Map([[0xff,0xaa],[0x104,0xbb]])]])});
  assert.equal(run.ax,0x1234);
  assert.deepEqual(Array.from(run.farSegs.get(0x5000)!.slice(0xff,0x105)),[0xaa,0x34,0x12,0x78,0x56,0xbb]);
  assert.throws(()=>compileV2Fragment(source,{...c,privateFarPointerSlots:new Set()}),/reuse is not proven/);
  assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="les")})),c),/undefined register lane/);
  const reloaded=compileV2Fragment(noHints.replace("p->b=", "/* @casm seg=reload */ p->b="),c);
  assert.equal(reloaded.mir.flatMap(b=>b.insts).filter(i=>i.op==="les").length,2);
  prePhaseNodes(parse(`<func-stub>
    <name>clobber</name>
    <addr>0x0100</addr>
    <seg>0</seg>
    <params></params>
    <call-convention>near-caller</call-convention>
    <return-type>void</return-type>
  </func-stub>`,"clobber.casm"),ctx);
  const after="p->a=1; clobber(); p->b=2;";
  const ac=buildFuncFragmentContract(ctx,"fixture",1,after);
  const af=compileV2Fragment(after,ac);
  assert.equal(af.mir.flatMap(b=>b.insts).filter(i=>i.op==="les").length,2);
  const callRun=execute(after+" return 0;",ctx,{stackArgs:[0x100,0x5000],farSegs:new Map([[0x5000,new Map()]]),
    externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:()=>{}}]});
  assert.deepEqual(Array.from(callRun.farSegs.get(0x5000)!.slice(0x100,0x104)),[1,0,2,0]);
  assert.throws(()=>compileV2Fragment(after.replace("p->b=", "/* @casm seg=reuse */ p->b="),ac),/reuse is not proven/);
  let n=0;
  assert.throws(()=>verifyFragmentMir(af.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="les"||++n!==2)})),ac),/undefined register lane/);
});
test("wide fragment null tests use exact OR pair and preserve verifier flag checks",()=>{
  for(const type of ["uint32_t input","uint16_t far *input"]){
    const ctx=fixture();
    ctx.func=new FuncContext("fixture",[type],[],0,"",true,[],[],[],[],"int16",callLayout("fixture",1,[],"far-caller",[4]));
    ctx.func.rawGotoTargets=new Map([["done",{name:"done",rawLabel:".done",direction:"forward",immediateFallthrough:false}]]);
    const c=buildFuncFragmentContract(ctx);
    const f=compileV2Fragment("/* @casm form=or */ if(input==0) goto done;",c);
    assert.equal(Buffer.from(f.bytes).toString("hex"),"8b46060b46087400");
    assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="or")})),c),/undefined flag/);
    for(const [lo,hi] of [[0,0],[1,0],[0,1],[65535,65535]]){
      const suffix="mov ax,2\nleave\nretf\n.done:\nmov ax,1\nleave\nretf";
      for(const [expr,invert] of [["input==0",false],["0!=input",true]] as const){
        const run=execute(`/* @casm form=or */ if(${expr}) goto done;`,ctx,{stackArgs:[lo,hi]},suffix);
        const zero=lo===0&&hi===0;
        assert.equal(run.ax,(invert?!zero:zero)?1:2);
      }
    }
  }
});
test("cast-wrapped call overwrites imported AX without saving it, but a true RHS read stays live", () => {
  const ctx = fixture(["int16_t input"], []);
  ctx.func = new FuncContext("fixture", ["int16_t input"], [], 0, "", true, [], [], [], [], "int16",
    callLayout("fixture", 1, [], "far-caller"), undefined, ["int16_t value=ax"]);
  ctx.funcIndex.set("worker", 0x100); ctx.segIndex.set("worker", 0);
  ctx.funcParamCounts.set("worker", 1); ctx.funcReturnTypes.set("worker", "int16");
  ctx.funcCallLayouts.set("worker", callLayout("worker", 1, [], "far-caller"));
  for (const expr of ["worker(input)", "(int16_t)((worker(input)))", "(int16_t)worker(input)"]) {
    const source = `value = ${expr}; return value;`;
    const c = buildFuncFragmentContract(ctx,"fixture",1,source);
    const f = compileV2Fragment(source,c);
    assert.equal(Buffer.from(f.bytes).toString("hex"), "ff76060ee8000083c402c9cb");
    assert.equal(execute(source,ctx,{regArgs:{ax:77},externs:[{address:0x100,convention:"far-caller",stackBytes:2,
      fn:state=>state.readStack16(0)+1}]}).ax,0x1235);
  }
  const nested = "value = (int16_t)worker(input) + value; return value;";
  const f = compileV2Fragment(nested,buildFuncFragmentContract(ctx,"fixture",1,nested));
  assert(f.asm.includes("push ax"));
  assert.equal(execute(nested,ctx,{regArgs:{ax:77},externs:[{address:0x100,convention:"far-caller",stackBytes:2,
    fn:()=>7}]}).ax,84);
  const source = "/* @casm form=reset-sp */ return worker(input);";
  assert.equal(execute(source,ctx,{externs:[{address:0x100,convention:"far-caller",stackBytes:2,fn:()=>12}]}).ax,12);
  const c = buildFuncFragmentContract(ctx,"fixture",1,source);
  const reset = compileV2Fragment(source,c);
  assert(reset.mir.flatMap(b=>b.insts).some(i=>i.op==="mov"&&JSON.stringify(i.operands)===JSON.stringify([r("sp"),r("bp")])));
  assert.throws(()=>compileV2Fragment(source,{...c,returnContract:{...c.returnContract!,localBytes:2}}),/form=reset-sp requires/);
  assert.throws(()=>verifyFragmentMir(reset.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="push"||i.operands[0]?.kind!=="mem")})),c),/missing call stack arguments/);
});
test("cache-index reuses a scaled structure address and invalidates a changed frame index", () => {
  for (const size of [4,6]) {
    const c = contract({structs:[{name:"Record",size,fields:[{name:"a",offset:0,type:UINT16_TYPE},{name:"b",offset:2,type:UINT16_TYPE}]}],
      arrays:[{name:"Records",address:0x200,elemType:makeStructType("Record"),elemStride:size}]});
    const source = "/* @casm form=cache-index */ uint16_t a=Records[input].a; return a+Records[input].b;";
    const changed = source.replace("return", "input++; return");
    for (const [src,count,want] of [[source,1,18],[changed,2,30]] as const) {
      const f=compileV2Fragment(src,c);
      assert.equal(f.mir.flatMap(b=>b.insts).filter(i=>i.op===(size===4?"shl":"imul")).length,count);
      const run=runX86_16({bytes:assemble("enter 2, 0\n"+f.asm).bytes,convention:"far-caller",stackArgs:[1],
        dsWords:new Map([[0x200+size,7],[0x202+size,11],[0x202+size*2,23]])});
      assert.equal(run.ax,want);
      assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="imul"&&i.op!=="shl"&&!(i.op==="mov"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="bx"))})),c),/undefined register lane|read before assignment/);
    }
  }
});
test("cache-index survives a call in saved DI when its register source SI is unchanged", () => {
  const c = contract({regBindings:[{name:"i",width:2,reg:"si",mode:"inout"}],
    scratchRegs:["ax","bx","cx","dx","di"],returnContract:{framed:true,savedRegs:["si","di"],kind:"retf",stackBytes:0,returnBytes:2,localBytes:2},
    structs:[{name:"Record",size:6,fields:[{name:"a",offset:0,type:UINT16_TYPE},{name:"b",offset:2,type:UINT16_TYPE}]}],
    arrays:[{name:"Records",address:0x200,elemType:makeStructType("Record"),elemStride:6}],
    calls:[{name:"worker",target:{kind:"label",label:"worker"},layout:callLayout("worker",0,[],"near-caller"),returnBytes:0}]});
  const src="/* @casm form=cache-index loc=di */ local=Records[i].a; worker(); return local+Records[i].b;";
  for(const [source,scales,want] of [[src,1,18],[src.replace("return","i++; return"),2,30]] as const) {
    const f=compileV2Fragment(source,c);
    assert.equal(f.mir.flatMap(b=>b.insts).filter(i=>i.op==="imul").length,scales);
    const bytes=assemble("enter 2, 0\npush si\npush di\nmov si, 1\n"+f.asm.replace("call worker","call 0x100")).bytes;
    assert.equal(runX86_16({bytes,convention:"far-caller",stackArgs:[],dsWords:new Map([[0x206,7],[0x208,11],[0x20e,23]]),
      externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:s=>{s.regs.bx=0xffff;}}]}).ax,want);
  }
});
test("Sprint 4 arithmetic branch flags are reused for frame scalar results",()=>{
  for (const [op, pred] of [["!=",(n:number)=>n!==0],["<",(n:number)=>n<0],[">=",(n:number)=>n>=0],[">",(n:number)=>n>0],["<=",(n:number)=>n<=0]] as const) {
    const source=`if ((input -= 1) ${op} 0) return 1; return 2;`;
    const c=compileV2Fragment(source,contract());
    assert(!/\b(cmp|test|or)\b/.test(c.asm),c.asm);
    for (const n of [0,1,2,32768,65535]) assert.equal(execute(source,fixture(),{stackArgs:[n]}).ax,pred(((n-1)<<16)>>16)?1:2);
  }
  const separate=compileV2Fragment("input--; if(input!=0) return 1; return 2;",contract());
  assert.match(separate.asm,/dec word \[bp\+6\]\n  je/);
  assert.equal(execute("input--; if(input!=0) return 1; return 2;",fixture(),{stackArgs:[1]}).ax,2);
  assert.throws(()=>compileV2Fragment("if (--input != 0) return 1; return 2;",contract({flagsContract:"preserve"})),/flags/);
});
test("Sprint 4 wide frame and DX:AX updates propagate carries and borrows",()=>{
  for (const op of ["+","-"]) {
    const ctx=fixture(["uint32_t a","uint32_t b"],["uint32_t acc"]);
    for (const src of [`acc=a; acc ${op}= b; return (uint16_t)(acc >> 16);`,
      `acc=a ${op} b; return (uint16_t)(acc >> 16);`]) {
      const f=compileCasmV2FuncFragment(src,ctx,"fixture.casm",1).join("\n");
      assert.match(f,op==="+"?/add .*\n\s+adc /:/sub .*\n\s+sbb /);
      const v=execute(src,ctx,{stackArgs:[0xffff,5,1,2]});
      assert.equal(v.ax,op==="+"?8:3);
    }
    const r=execute(`uint32_t pair=a; pair ${op}= b; return (uint16_t)(pair >> 16);`,ctx,{stackArgs:[0xffff,5,1,2]});
    assert.equal(r.ax,op==="+"?8:3);
  }
});
test("Sprint 4 wide global pair arithmetic and DX:AX RHS aliasing",()=>{
  const ctx=fixture(["uint32_t a","uint32_t b"],[]);
  ctx.memIndex.set("acc",{addr:0x180,type:"uint32",note:""});
  const f=execute("acc=a; acc+=b; acc-=b; return (uint16_t)(acc >> 16);",ctx,{stackArgs:[65535,5,1,2]});
  assert.equal(f.ax,5);assert.equal(f.ds[0x180],255);assert.equal(f.ds[0x181],255);
  assert.equal(execute("uint32_t pair=b; pair=a-pair; return (uint16_t)(pair >> 16);",ctx,{stackArgs:[0,5,1,2]}).ax,2);
});
test("Sprint 4 typed indirect calls in global/frame/struct storage",()=>{
  for (const far of [false,true]) {
    const cbType=makeFunctionPtrType(UINT16_TYPE,[UINT16_TYPE],far);
    const ctx=fixture([`uint16_t (${far?"far ":""}*cb)(uint16_t)`,"uint16_t input"],[]);
    const c=buildFuncFragmentContract(ctx);
    const opts={stackArgs:far?[0x500,0x4000,37]:[0x500,37],dsWords:new Map([[0x180,0x500],[0x182,0x4000]]),externs:[{address:0x500,convention:far?"far-caller" as const:"near-caller" as const,stackBytes:2,fn:(s:Parameters<NonNullable<SimCallOptions["externs"]>[number]["fn"]>[0])=>s.readStack16(0)+3}]};
    const ret=compileV2Fragment("return (*cb)(input);",c);
    assert.match(ret.asm,far?/call far word \[bp/:/call word \[bp/);
    assert.equal(runX86_16({bytes:assemble("enter 0,0\n"+ret.asm).bytes,convention:"far-caller",...opts}).ax,40);
    const g={...c,globals:[{name:"global_cb",type:cbType,address:0x180},{name:"rec",type:makeStructType("Callbacks"),address:0x180}],structs:[{name:"Callbacks",size:4,fields:[{name:"cb",type:cbType,offset:0}]}]};
    for (const source of ["return global_cb(input);","return (*rec.cb)(input);"]) {
      const f=compileV2Fragment(source,g);
      assert.equal(runX86_16({bytes:assemble("enter 0,0\n"+f.asm).bytes,convention:"far-caller",...opts}).ax,40);
      assert.throws(()=>verifyFragmentMir(f.mir,g),/undeclared call ABI/);
    }
    // The verifier independently checks the declared target, its near/far
    // encoding, and all four bytes of a far frame slot.
    const call=ret.mir.flatMap(b=>b.insts).find(i=>i.op==="call")!;
    const declared:FragmentCall={name:"cb",target:call.operands[0] as FragmentCall["target"],layout:call.callLayout!,returnBytes:2,farIndirect:far};
    verifyFragmentMir(ret.mir,{...c,calls:[declared]});
    assert.throws(()=>verifyFragmentMir(ret.mir.map(b=>({...b,insts:b.insts.map(i=>i.op==="call"?{...i,encoding:{farIndirect:!far}}:i)})),{...c,calls:[declared]}),/call|encoding/i);
    if(far) assert.throws(()=>verifyFragmentMir(ret.mir,{...c,calls:[declared],frameBindings:c.frameBindings!.map(b=>b.name==="cb"?{...b,width:2}:b)}),/slot/);
    assert.throws(()=>compileV2Fragment("return cb();",c),/argument/);
  }
});
test("Sprint 4 callback metadata maps in both bridges and near register calls execute",()=>{
  for (const far of [false,true]) {
    const ctx=fixture(["uint16_t input"],[],[],"near-caller");
    ctx.memIndex.set("callback",{addr:0x180,type:`uint16_t (${far?"far ":""}*)(uint16_t)`,note:""});
    for (const lines of [compileCasmV2Tag("return callback(input);",ctx,"fixture.casm",1),compileCasmV2FuncFragment("return callback(input);",ctx,"fixture.casm",1)]) {
      assert.match(lines.join("\n"),far?/call far word \[384\]/:/call word \[384\]/);
      assert.equal(runX86_16({bytes:assemble(["push bp","mov bp, sp",...lines].join("\n")).bytes,convention:"near-caller",stackArgs:[37],dsWords:new Map([[0x180,0x500],[0x182,0x4000]]),externs:[{address:0x500,convention:far?"far-caller":"near-caller",stackBytes:2,fn:s=>s.readStack16(0)+3}]}).ax,40);
    }
  }
  const c=contract({frameBindings:[],regBindings:[{name:"callback",reg:"bx",width:2,mode:"inout",type:makeFunctionPtrType(UINT16_TYPE,[UINT16_TYPE])}],returnContract:{framed:false,savedRegs:[],kind:"ret",stackBytes:0,returnBytes:2}});
  const f=compileV2Fragment("return (*callback)(37);",c);
  assert.match(f.asm,/call bx/);
  assert.equal(runX86_16({bytes:f.bytes,convention:"near-caller",regArgs:{bx:0x500},externs:[{address:0x500,convention:"near-caller",stackBytes:2,fn:s=>s.readStack16(0)+3}]}).ax,40);
});
test("Sprint 4 byte multiplication and signed/unsigned word divide variants",()=>{
  for (const signed of [false,true]) {
    const byte=signed?"int8_t":"uint8_t", word=signed?"int16_t":"uint16_t";
    const ctx=fixture([`${byte} a`,`${byte} b`],[]);
    const source=`return (${word})(${byte})a * (${byte})b;`;
    const f=compileCasmV2FuncFragment(source,ctx,"fixture.casm",1).join("\n");
    assert.match(f,signed?/imul byte/:/mul byte/);
    assert.equal(execute(source,ctx,{stackArgs:[255,128]}).ax,signed?128:32640);
    const dc=fixture([`${word} a`,`${word} b`],[]);
    assert.match(compileCasmV2FuncFragment("return a/b;",dc,"fixture.casm",1).join("\n"),signed?/cwd\n\s+idiv/:/xor(?:\.r)? dx, dx\n\s+div/);
    assert.equal(execute("return a/b;",dc,{stackArgs:[signed?65515:21,3]}).ax,signed?65529:7);
  }
});
test("Sprint 4 module-relative dense CS switch offsets survive a nonzero module entry",()=>{
  const ctx=fixture(["uint16_t input"],[],[],"near-caller");
  ctx.moduleRelative=true;ctx.funcIndex.set("fixture",0x80);ctx.segIndex.set("fixture",0);
  const src="/* @casm switch=dense */ switch(input){case 2:return 22;case 3:return 33;case 5:return 55;default:return 99;}";
  const lines=compileCasmV2Tag(src,ctx,"fixture.casm",1);
  assert.match(lines.join("\n"),/jmp word \[cs:bx\+/);
  const code=assemble(["jmp near .entry", "db " + Array(125).fill("0x90").join(", "), ".entry:","push bp","mov bp, sp",...lines].join("\n")).bytes;
  for (const [n,want] of [[1,99],[2,22],[3,33],[4,99],[5,55],[6,99]]) assert.equal(runX86_16({bytes:code,convention:"near-caller",stackArgs:[n]}).ax,want);
});
// Sprint #5: independent ABI/CFG probes; the raw storage still exists even
// where its old value is not a live output of a particular edge.
test("Sprint 5 A1 four exact raw call-preservation probes",()=>{
  const ctx=rawCallFixture();
  ctx.func=new FuncContext("fixture",[],["int16_t local"],0,"",true,["si"],[],[],[],"int16",callLayout("fixture",0,[],"far-caller"),undefined,
    ["int16_t price=ax","int16_t record_offset=bx","int16_t count=cx","int16_t other=dx","int16_t commodity_index=si"]);
  const dead=["ax","bx","cx","dx"];
  for(const [source,live,hex] of [
    ["record_offset = 7; callee();",dead,"bb07000ee80000"],
    ["record_offset = 7; callee(); record_offset = 8;",dead,"bb07000ee80000bb0800"],
    ["record_offset = 7; callee();",[],"bb0700505351520ee800005a595b58"],
    ["record_offset = 7; callee(); return 0;",[],"bb07000ee80000b800005ec9cb"]] as const) {
    ctx.func.rawCallDeadRegs=new Set(live);
    const c=buildFuncFragmentContract(ctx,"probe",1,source),f=compileV2Fragment(source,c);
    assert.equal(Buffer.from(f.bytes).toString("hex"),hex); verifyFragmentMir(f.mir,c);
  }
});
test("Sprint 5 A2 raw CFG may-liveness, lane entry and external-edge obligations",()=>{
  const worker:FragmentCall={name:"worker",target:{kind:"label",label:"worker"},layout:callLayout("worker",0,[],"near-caller"),returnBytes:0};
  const c=contract({calls:[worker],regBindings:[{name:"value",reg:"bx",width:2,mode:"inout"}],rawRegisterImports:["value"],rawEntryInputs:["bl","bh"],rawLiveOut:{fallthrough:["bl","bh"],edges:new Map([[".raw",["bh"]]])},externalLabels:[".raw"],scratchRegs:["ax","cx","dx"]});
  const hasSave=(code:string)=>compileV2Fragment(code,c).mir.flatMap(b=>b.insts).some(i=>i.op==="push"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="bx");
  assert.equal(hasSave("worker(); value=input+1;"),false);
  assert.equal(hasSave("worker(); if(input) value=1; else value=2;"),false);
  assert.equal(hasSave("worker(); if(input) value=1;"),true);
  assert.equal(hasSave("worker(); goto raw;"),true);
  assert.equal(hasSave("while(input){worker(); input--; if(value) break;}"),true);
  const f=compileV2Fragment("worker(); goto raw;",c);
  const bad=f.mir.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="push"||i.op==="pop")||i.operands[0]?.kind!=="reg16"||i.operands[0].reg!=="bx")}));
  assert.throws(()=>verifyFragmentMir(bad,c),/preservation|undefined output/);
  assert.throws(()=>compileV2Fragment("return value;",{...c,rawEntryInputs:["bl"]}),/undefined register lane/);
  const lexical=contract({calls:[worker]});
  const loop=compileV2Fragment("/* @casm loc=bx */ int16_t x=7; loop: local=x; worker(); if(--input!=0) goto loop; return local;",lexical);
  assert.match(loop.asm,/push bx\n  call worker\n  pop bx/);
  assert.equal(runX86_16({bytes:assemble("enter 2,0\n"+loop.asm.replace("call worker","call 0x100")).bytes,convention:"far-caller",stackArgs:[3],externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:()=>{}}]}).ax,7);
});
test("Sprint 5 A2 resident/module raw successor CFG follows local jumps and byte kills",()=>{
  for(const moduleRelative of [false,true])for(const useHigh of [false,true]) {
    const ctx=new CompileCtx(0x9f00); ctx.moduleRelative=moduleRelative;
    const ast=parse(`<func-stub>
  <name>worker</name>
  <addr>0x0100</addr>
  <seg>0</seg>
  <params></params>
  <call-convention>far-caller</call-convention>
  <return-type>void</return-type>
</func-stub>
<func>
  <name>fixture</name>
  <addr>0</addr>
  <seg>0</seg>
  <params></params>
  <return-type>int16_t</return-type>
  <raw-reg-locals>int16_t value=bx</raw-reg-locals>
  mov bx, 42
  <c>
    worker();
  </c>
  jmp short .next
.next:
  mov bl, 7
  <c>
    return ${useHigh?"value":"(uint8_t)value"};
  </c>
</func>`,"lane-successor.casm");
    prePhaseNodes(ast,ctx);const lines=emitNodes(ast,ctx);
    const lo=lines.findIndex(l=>l.includes("#c-fragment-start")),hi=lines.findIndex(l=>l.includes("#c-fragment-end"));
    assert.equal(lines.slice(lo,hi).some(l=>l.trim()==="push bx"),useHigh);
  }
});
test("Sprint 5 A3 nested overlay producer exact argument schedule and ledger owner rejection",()=>{
  const inner:FragmentCall={name:"find",target:{kind:"far",seg:0x181f,off:0x07e0},layout:callLayout("find",2,["ax","dx"],"far-caller"),returnBytes:2};
  const outer:FragmentCall={name:"capability",target:{kind:"far",seg:0x181f,off:0x08bc},layout:callLayout("capability",2,[],"far-caller"),returnBytes:2};
  const c=contract({calls:[inner,outer],regBindings:[{name:"price",reg:"ax",width:2,mode:"inout"},{name:"record_offset",reg:"bx",width:2,mode:"inout"}],rawRegisterImports:["price","record_offset"],rawEntryInputs:["al","ah","bl","bh"],rawLiveOut:{fallthrough:[]},scratchRegs:["cx","dx"],returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2}});
  const source="price=capability(find(dos_ds_load8((uint16_t)record_offset),dos_ds_load8((uint16_t)(record_offset+1))),2);";
  const f=compileV2Fragment(source,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"6a028a072ae48a57012af69ae0071f18509abc081f1883c404");
  // The simulator supports same-segment PUSH CS/CALL but not immediate
  // far CALL; exercise the identical ABI using its supported encoding.
  const simContract={...c,calls:[{...inner,target:{kind:"label" as const,label:"find"},sameSegmentFar:true},{...outer,target:{kind:"label" as const,label:"capability"},sameSegmentFar:true}]};
  const ret=compileV2Fragment(source+"return price;",simContract);
  const result=runX86_16({bytes:assemble("push bp\nmov bp,sp\n"+ret.asm.replace("call find","call 0x7e0").replace("call capability","call 0x8bc")).bytes,convention:"far-caller",regArgs:{bx:0x150},dsInit:new Map([[0x150,11],[0x151,22]]),externs:[
    {address:0x7e0,convention:"far-caller",stackBytes:0,fn:s=>{assert.equal(s.regs.ax,11);assert.equal(s.regs.dx,22);return 37;}},
    {address:0x8bc,convention:"far-caller",stackBytes:4,fn:s=>{assert.equal(s.readStack16(0),37);assert.equal(s.readStack16(2),2);return 53;}}]});
  assert.equal(result.ax,53);
  const broken=ret.mir.map(b=>({...b,insts:b.insts.filter(i=>!(i.op==="push"&&i.operands[0]?.kind==="imm"&&i.operands[0].value===2))}));
  assert.throws(()=>verifyFragmentMir(broken,simContract),/missing call stack arguments/);
});
test("Sprint 5 A3 register swap and shared call tails with caller-owned cleanup",()=>{
  const swap:FragmentCall={name:"swap",target:{kind:"label",label:"swap"},layout:callLayout("swap",2,["ax","bx"],"near-caller"),returnBytes:2};
  const c=contract({calls:[swap],regBindings:[{name:"a",reg:"ax",width:2,mode:"inout"},{name:"b",reg:"bx",width:2,mode:"inout"}],rawRegisterImports:["a","b"],rawEntryInputs:["al","ah","bl","bh"],rawLiveOut:{fallthrough:[]},scratchRegs:["cx","dx"]});
  const f=compileV2Fragment("return swap(b,a);",c);assert.match(f.asm,/xchg ax, bx/);
  assert.equal(runX86_16({bytes:assemble("push bp\nmov bp,sp\n"+f.asm.replace("call swap","call 0x100")).bytes,convention:"far-caller",regArgs:{ax:2,bx:7},externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:s=>10*s.regs.ax+s.regs.bx}]}).ax,72);
  const worker:FragmentCall={name:"worker",target:{kind:"label",label:"worker"},layout:callLayout("worker",1,[],"near-caller"),returnBytes:0};
  const shared=contract({calls:[worker]});
  const src="if(input){(/* @casm form=shared-call */ worker(2));} else {(/* @casm form=shared-call */ worker(3));} return 0;";
  const sh=compileV2Fragment(src,shared);assert.equal(sh.mir.flatMap(b=>b.insts).filter(i=>i.op==="call").length,1);assert.match(sh.asm,/pop cx/);
  for(const flag of [0,1]){let got=0;runX86_16({bytes:assemble("enter 2,0\n"+sh.asm.replace("call worker","call 0x100")).bytes,convention:"far-caller",stackArgs:[flag],externs:[{address:0x100,convention:"near-caller",stackBytes:2,fn:s=>{got=s.readStack16(0);}}]});assert.equal(got,flag?2:3);}
  const incompatible={...shared,calls:[worker,{...worker,name:"other",target:{kind:"label" as const,label:"other"}}]};
  assert.throws(()=>compileV2Fragment(src.replace("worker(3)","other(3)"),incompatible),/incompatible shared call tails/);
});
test("Sprint 5 A3 explicit deferred 2+4-byte cleanup and caller/callee distinction",()=>{
  const one:FragmentCall={name:"one",target:{kind:"label",label:"one"},layout:callLayout("one",1,[],"near-caller"),returnBytes:0};
  const two:FragmentCall={name:"two",target:{kind:"label",label:"two"},layout:callLayout("two",2,[],"near-caller"),returnBytes:0};
  const c=contract({calls:[one,two]});const source="/* @casm form=share-tail */ one(1); /* @casm form=share-tail */ two(2,3); return 0;";
  const f=compileV2Fragment(source,c);assert.equal(f.mir.flatMap(b=>b.insts).filter(i=>i.op==="add"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="sp").length,1);assert.match(f.asm,/add sp, byte 6/);
  const values:number[]=[];
  runX86_16({bytes:assemble("enter 2,0\n"+f.asm.replace("call one","call 0x100").replace("call two","call 0x200")).bytes,convention:"far-caller",stackArgs:[0],externs:[{address:0x100,convention:"near-caller",stackBytes:2,fn:s=>{values.push(s.readStack16(0));}},{address:0x200,convention:"near-caller",stackBytes:4,fn:s=>{values.push(s.readStack16(0),s.readStack16(2));}}]});assert.deepEqual(values,[1,2,3]);
  assert.throws(()=>compileV2Fragment(source,{...c,calls:[one,{...two,layout:callLayout("two",2,[],"near-callee")}]}),/incompatible delayed caller cleanup/);
});
test("Sprint 5 A3 far BP/DS arguments and incoming register preservation",()=>{
  const far:FragmentCall={name:"far_arg",target:{kind:"label",label:"arg_worker"},sameSegmentFar:true,layout:callLayout("far_arg",1,[],"far-caller",[4]),returnBytes:0,paramTypes:[makePtrType(UINT16_TYPE,false,"far")]};
  const c=contract({calls:[far],arrays:[{name:"global_words",address:0x0cc0,elemType:UINT16_TYPE,elemStride:2,count:4}]});
  assert.equal(Buffer.from(compileV2Fragment("far_arg(&local);",c).bytes).toString("hex"),"8d46fe16500ee8000083c404");
  assert.equal(Buffer.from(compileV2Fragment("far_arg(global_words);",c).bytes).toString("hex"),"1e68c00c0ee8000083c404");
  const worker:FragmentCall={name:"worker",target:{kind:"label",label:"worker"},layout:callLayout("worker",0,[],"near-caller"),returnBytes:2};
  const incoming=contract({calls:[worker],regBindings:[{name:"incoming",reg:"ax",width:2,mode:"inout"}],scratchRegs:["bx","cx","dx"]});
  const f=compileV2Fragment("return worker()+incoming;",incoming);
  assert.match(f.asm,/push ax/);
  assert.equal(runX86_16({bytes:assemble("enter 2,0\n"+f.asm.replace("call worker","call 0x100")).bytes,convention:"far-caller",regArgs:{ax:11},stackArgs:[0],externs:[{address:0x100,convention:"near-caller",stackBytes:0,fn:()=>7}]}).ax,18);
});
test("Sprint 5 B1 exact direction encodings for words and bytes; reject impossible forms",()=>{
  for(const width of [1,2] as const){
    const c=contract({regBindings:[{name:"price",reg:width===1?"al":"ax",width,mode:"inout"},{name:"offset",reg:width===1?"bl":"bx",width,mode:"inout"},{name:"count",reg:width===1?"cl":"cx",width,mode:"inout"}],scratchRegs:["dx"]});
    for(const [form,hex] of [["dir-r",width===1?"8ac302d82ac80ac8":"8bc303d82bc80bc8"],["dir-rm",width===1?"88d800c328c108c1":"89d801c329c109c1"]]) {
      const source=["price=offset;","offset+=price;","count-=price;","count|=price;"].map(x=>`/* @casm form=${form} */ ${x}`).join(" ");
      assert.equal(Buffer.from(compileV2Fragment(source,c).bytes).toString("hex"),hex);
      const cmp=compileV2Fragment(`/* @casm form=${form} */ if(price==offset) goto done;`,{...c,externalLabels:[".done"]});
      const expected=width===1?(form==="dir-r"?"3ac3":"38d8"):(form==="dir-r"?"3bc3":"39d8");
      assert(Buffer.from(cmp.bytes).toString("hex").startsWith(expected));
    }
    assert.throws(()=>compileV2Fragment("/* @casm form=dir-rm */ price=1;",c),/operand direction/);
    if(width===2) {
      assert.throws(()=>compileV2Fragment("/* @casm form=dir-r */ local=price;",c),/operand direction/);
      assert.doesNotThrow(()=>compileV2Fragment("/* @casm form=dir-rm */ local=price;",c));
    }
  }
});
test("Sprint 5 B2 mixed signed bytes and signed promoted TEST masks",()=>{
  const c=contract({frameBindings:[{name:"a",bpOffset:6,width:1,signed:true,mode:"inout"},{name:"b",bpOffset:8,width:1,signed:false,mode:"inout"}],returnContract:{framed:true,savedRegs:[],kind:"retf",stackBytes:0,returnBytes:2}});
  for(const [source,pred] of [["if(a==b) return 1;return 0;",(a:number,b:number)=>((a<<24)>>24)===b],
    ...[4,128,256,65280].map(mask=>[`if(/* @casm form=test */ (a & ${mask}) != 0) return 1;return 0;`,(a:number)=>((((a<<24)>>24)&mask)!==0)] as const),
    ...[4,128,256,65280].map(mask=>[`if(/* @casm form=test */ (b & ${mask}) != 0) return 1;return 0;`,(_a:number,b:number)=>(b&mask)!==0] as const)] as const) {
    const f=compileV2Fragment(source,c); const bytes=assemble("push bp\nmov bp,sp\n"+f.asm).bytes;
    for(let x=0;x<256;x++)for(const y of [x,255])assert.equal(runX86_16({bytes,convention:"far-caller",stackArgs:[x,y]}).ax,pred(x,y)?1:0,source);
  }
});
test("Sprint 5 B3 scalar shift-add factors and explicit form rejections",()=>{
  const c=contract({regBindings:[{name:"offset",reg:"bx",width:2,mode:"inout",type:UINT16_TYPE}],scratchRegs:["ax","cx","dx"]});
  for(const factor of [3,5,9,10,14,28]) {
    const f=compileV2Fragment(`/* @casm form=shift-add */ offset *= ${factor}; return offset;`,c);
    assert(!/imul/.test(f.asm)); if(factor===9)assert(Buffer.from(f.bytes).toString("hex").startsWith("8bc3c1e30303d8"));
    const bytes=assemble("enter 2,0\n"+f.asm).bytes;
    for(const x of factor===9?Array.from({length:65536},(_,i)=>i):[0,1,2,127,128,255,32767,32768,65534,65535,...Array.from({length:128},(_,i)=>i*509&65535)])
      assert.equal(runX86_16({bytes,convention:"far-caller",stackArgs:[0],regArgs:{bx:x}}).ax,x*factor&65535);
  }
  assert.throws(()=>compileV2Fragment("/* @casm form=shift-add */ offset *= input;",c),/constant multiplier/);
});
test("Sprint 5 C5 module-relative verified single body attributes generated frame once",()=>{
  const ctx=new CompileCtx(0);ctx.moduleRelative=true;
  const nodes=parse(`<func>
  <name>fixture</name>
  <addr>0</addr>
  <seg>0</seg>
  <params>int16_t input</params>
  <return-type>int16_t</return-type>
  <c>
    return input;
  </c>
</func>`,"frame-attribution.casm");
  prePhaseNodes(nodes,ctx);const lines=emitNodes(nodes,ctx);
  const frame=ctx.artifacts.find(a=>a.kind==="casm-generated-frame")!;
  assert.equal(frame.singleCBody,true);assert.equal(ctx.artifacts.filter(a=>a.kind==="casm-c-fragment").length,1);
  const assembled=assemble(lines.join("\n"));assert.equal(assembled.generatedFrames.length,1);assert.equal(assembled.generatedFrames[0].size,3);
});
test("Sprint 6 named frame addresses select LEA into the bound destination",()=>{
  for(const [dest,code] of [["ax","46"],["bx","5e"],["si","76"],["di","7e"]] as const) {
    for(const disp of [-300,-2,10,300]) {
      const c=contract({frameBindings:[{name:"height",bpOffset:disp,width:2,mode:"inout",type:UINT16_TYPE}],
        regBindings:[{name:"offset",reg:dest,width:2,mode:"inout",type:UINT16_TYPE},
          ...(dest!=="ax"?[{name:"live",reg:"ax" as const,width:2 as const,mode:"in" as const,type:UINT16_TYPE}]:[])],
        scratchRegs:[]});
      const f=compileV2Fragment("offset=(int16_t)(uint16_t)&height;",c);
      const expected=disp>=-128&&disp<=127?"8d"+code+(disp&255).toString(16).padStart(2,"0"):
        "8d"+(parseInt(code,16)+0x40).toString(16)+(disp&255).toString(16).padStart(2,"0")+((disp>>8)&255).toString(16).padStart(2,"0");
      assert.equal(Buffer.from(f.bytes).toString("hex"),expected);
      verifyFragmentMir(f.mir,c);
      const suffix="mov dx,"+dest+"\nsub dx,bp\npop di\npop si\nleave\nretf";
      const run=runX86_16({bytes:assemble("push bp\nmov bp,sp\npush si\npush di\n"+f.asm+suffix).bytes,
        convention:"far-caller",regArgs:{ax:0x55aa}});
      assert.equal(run.dx,disp&65535);
      if(dest!=="ax")assert.equal(run.ax,0x55aa);
      assert.throws(()=>verifyFragmentMir(f.mir,{...c,frameBindings:[]}),/undeclared caller BP slot/);
    }
  }
  const c=contract({frameBindings:[{name:"height",bpOffset:10,width:2,mode:"inout",type:UINT16_TYPE}],
    regBindings:[{name:"live",reg:"ax",width:2,mode:"in",type:UINT16_TYPE}],scratchRegs:["bx"]});
  const f=compileV2Fragment("/* @casm loc=bx form=lea */ int16_t offset=(int16_t)(uint16_t)&height;",c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"8d5e0a");
  assert.throws(()=>compileV2Fragment("/* @casm loc=bx form=lea */ int16_t offset=(int16_t)0x1234;",c),/signed displacement/);
  assert.throws(()=>compileV2Fragment("/* @casm loc=bx form=lea */ int16_t offset=(int16_t)(uint16_t)&missing;",c),/signed displacement|unsupported fragment address/);
});
test("Sprint 6 indexed ES ordinary RMW folds only identical typed EAs",()=>{
  const c=contract({frameBindings:[],regBindings:[
    {name:"offset",reg:"si",width:2,mode:"in",type:UINT16_TYPE},
    {name:"live",reg:"ax",width:2,mode:"in",type:UINT16_TYPE}],
    scratchRegs:["bx","cx","dx"]});
  for(const [op,opcode,calc] of [["|","0c",(x:number)=>x|1],["&","24",(x:number)=>x&1],
    ["^","34",(x:number)=>x^1],["+","04",(x:number)=>x+1],["-","2c",(x:number)=>x-1]] as const) {
    const source="dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load8((uint16_t)offset)"+op+"1));";
    const f=compileV2Fragment(source,c);
    assert.equal(Buffer.from(f.bytes).toString("hex"),"2680"+opcode+"01");
    for(const x of [0,1,127,128,254,255]) {
      const run=runX86_16({bytes:assemble("stc\n"+f.asm+"retf").bytes,convention:"far-caller",
        regArgs:{ax:0x55aa},dsInit:new Map([[0x1356,99],[0x1357,x],[0x1358,88]])});
      assert.equal(run.ds[0x1357],calc(x)&255);
      assert.equal(run.ds[0x1356],99);assert.equal(run.ds[0x1358],88);
      assert.equal(run.ax,0x55aa);
      assert.equal(run.flags.cf,op==="+"?x===255:op==="-"?x===0:false);
    }
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,memoryContract:"unspecified"}),/memory RMW requires ordinary memory/);
  }
  for(const [form,op,hex] of [["inc","+","26fe04"],["dec","-","26fe0c"]] as const) {
    const source="/* @casm form="+form+" */ dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load8((uint16_t)offset)"+op+"1));";
    const f=compileV2Fragment(source,c); assert.equal(Buffer.from(f.bytes).toString("hex"),hex);
    for(const x of [0,255]) {
      const run=runX86_16({bytes:assemble("stc\n"+f.asm+"retf").bytes,convention:"far-caller",dsInit:new Map([[0x1357,x]])});
      assert.equal(run.ds[0x1357],(x+(form==="inc"?1:-1))&255);assert.equal(run.flags.cf,true);
    }
    assert.throws(()=>compileV2Fragment(source,{...c,flagsContract:"preserve"}),/dead flags/);
    assert.throws(()=>compileV2Fragment(source.replace(op+"1",op+"2"),c),/unit delta/);
  }
  const word=compileV2Fragment("dos_es_store16((uint16_t)(offset+2),(uint16_t)(dos_es_load16((uint16_t)(2+offset))^0x8000));",c);
  assert.equal(Buffer.from(word.bytes).toString("hex"),"268174020080");
  const run=runX86_16({bytes:assemble(word.asm+"retf").bytes,convention:"far-caller",dsWords:new Map([[0x1359,0x7fff]])});
  assert.equal(run.ds[0x1359],0xff);assert.equal(run.ds[0x135a],0xff);
  for(const source of [
    "dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load8((uint16_t)(offset+1))|1));",
    "dos_es_store8((uint16_t)offset,(uint8_t)(dos_ds_load8((uint16_t)offset)|1));",
    "dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load16((uint16_t)offset)|1));",
  ]) {
    // AL is available to materialize mismatched reads; the other bindings
    // remain independent. These are ordinary load/compute/store sequences.
    const f=compileV2Fragment(source,{...c,regBindings:c.regBindings.slice(0,1),scratchRegs:["ax","bx","cx","dx"]});
    assert(f.mir.flatMap(b=>b.insts).some(i=>i.op==="mov"&&i.operands[0]?.kind==="mem"));
    assert(!f.mir.flatMap(b=>b.insts).some(i=>i.op==="or"&&i.operands[0]?.kind==="mem"));
  }
  assert.throws(()=>compileV2Fragment("dos_es_store8((uint16_t)offset,(uint8_t)(dos_es_load8((uint16_t)++offset)|1));",c),/indexed address requires/);
});
test("Sprint 6 far packed null test high-first OR keeps an adjacent-word ES/base proof",()=>{
  const type=makePtrType(makeStructType("Record"),false,"far");
  const c=contract({frameBindings:[{name:"p",bpOffset:4,width:4,mode:"inout",type}],
    structs:[{name:"Record",size:112,fields:[{name:"key",offset:108,type:UINT32_TYPE}]}],
    externalLabels:[".done"],allowExternalShortJumps:true,scratchRegs:["ax","bx","cx","dx"],
    returnContract:{framed:true,savedRegs:[],kind:"ret",stackBytes:0,returnBytes:2}});
  const src="if (/* @casm form=or */ p->key != 0) goto done;";
  const f=compileV2Fragment(src,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"c45e04268b476e260b476c7500");
  const suffix="\nmov ax,0\nleave\nret\n.done:\nmov ax,1\nleave\nret";
  for(const [lo,hi] of [[0,0],[1,0],[0,1],[65535,65535],[0x8000,0],[0,0x8000]]) {
    for(const [expr,expected] of [["p->key != 0",+(lo!==0||hi!==0)],["0 == p->key",+(lo===0&&hi===0)]] as const) {
      const part=compileV2Fragment("if (/* @casm form=or */ "+expr+") goto done;",c);
      const data=new Map([[0x16b,0x7f],[0x16c,lo&255],[0x16d,lo>>8],[0x16e,hi&255],[0x16f,hi>>8],[0x170,0x7f]]);
      const run=runX86_16({bytes:assemble("push bp\nmov bp,sp\n"+part.asm+suffix).bytes,convention:"near-caller",stackArgs:[0x100,0x5000],farSegs:new Map([[0x5000,data]])});
      assert.equal(run.ax,expected);assert.equal(run.farSegs.get(0x5000)![0x16b],0x7f);
      assert.equal(run.farSegs.get(0x5000)![0x170],0x7f);
    }
  }
  assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="or")})),c),/undefined flag/);
  assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="les")})),c),/undefined register lane/);
  assert.throws(()=>compileV2Fragment(src,{...c,structs:[{name:"Record",size:65536,fields:[{name:"key",offset:65533,type:UINT32_TYPE}]}]}),/64 KiB object/);
  assert.throws(()=>compileV2Fragment(src.replace("!= 0","!= 1"),c),/only equality with zero/);
  assert.throws(()=>compileV2Fragment(src.replace("form=or","form=or seg=ds"),c),/requires ES/);
  assert.throws(()=>compileV2Fragment(src.replace("form=or","form=or seg=reuse"),c),/reuse is not proven/);
  const reuse=compileV2Fragment(src+src.replace("form=or","form=or seg=reuse"),c);
  assert.equal(reuse.mir.flatMap(b=>b.insts).filter(i=>i.op==="les").length,1);
  const q={...c,frameBindings:[...c.frameBindings!,{name:"q",bpOffset:8,width:4 as const,mode:"inout" as const,type}]};
  assert.throws(()=>compileV2Fragment(src+"p=q;"+src.replace("form=or","form=or seg=reuse"),q),/reuse is not proven/);
  // Caller-owned AX and BX must retain their values on both successor
  // edges: choose the other base and scratch when these are live.
  const live={...c,regBindings:[{name:"liveAx",reg:"ax" as const,width:2 as const,mode:"in" as const},
    {name:"liveBx",reg:"bx" as const,width:2 as const,mode:"in" as const}],scratchRegs:["si","cx","dx"] as const};
  const safe=compileV2Fragment(src,live);
  assert.match(safe.asm,/les si, \[bp\+4\]\n  mov cx, \[es:si\+110\]\n  or cx, \[es:si\+108\]/);
  const preserveSuffix="\nmov dx,0\njmp short .exit\n.done:\nmov dx,1\n.exit:\npop si\nleave\nret";
  for(const value of [0,1]) {
    const run=runX86_16({bytes:assemble("push bp\nmov bp,sp\npush si\n"+safe.asm+preserveSuffix).bytes,convention:"near-caller",
      stackArgs:[0x100,0x5000],regArgs:{ax:0xabcd,bx:0x1234},farSegs:new Map([[0x5000,new Map([[0x16c,value]])]])});
    assert.equal(run.ax,0xabcd);assert.equal(run.regs.bx,0x1234);assert.equal(run.dx,value);
  }
  const corrupt=safe.mir.map(b=>({...b,insts:b.insts.map(i=>i.op==="les"?{...i,operands:[r("bx"),i.operands[1]]}:i)}));
  assert.throws(()=>verifyFragmentMir(corrupt,live),/in-only binding/);
  assert.throws(()=>compileV2Fragment(src,{...live,scratchRegs:["cx","dx"]}),/free BX\/SI\/DI/);
});
test("Sprint 6 explicit far pointer and OR outputs preserve real raw successor obligations",()=>{
  const regs=["ax","bx","cx","dx","si","di"] as const,names=["work_value","record_offset","aux_word","other_word","saved_offset","saved_word"];
  const type=makePtrType(makeStructType("Record"),false,"far");
  const c=contract({
    frameBindings:[{name:"p",bpOffset:4,width:4,mode:"inout",type}],
    structs:[{name:"Record",size:112,fields:[{name:"key",offset:108,type:UINT32_TYPE}]}],
    regBindings:regs.map((reg,i)=>({name:names[i],reg,width:2,mode:"inout",type:UINT16_TYPE})),
    rawRegisterImports:names,rawEntryInputs:["al","ah","bl","bh","cl","ch","dl","dh","si","di"],
    rawLiveOut:{fallthrough:[],edges:new Map([[".done",["al","ah","bl","bh","cl","ch"]]])},
    externalLabels:[".done"],allowExternalShortJumps:true,scratchRegs:[],
    returnContract:{framed:true,savedRegs:[],kind:"ret",stackBytes:0,returnBytes:2}});
  const pure=compileV2Fragment("if(p->key!=0)goto done;",c);
  assert.equal(Buffer.from(pure.bytes).toString("hex"),"c47604268b546e260b546c7500");
  assert.throws(()=>compileV2Fragment("if(p->key!=0)goto done;",{...c,rawLiveOut:{fallthrough:[]}}),/free BX\/SI\/DI/);
  const src="record_offset=dos_load_es_offset(p);/* @casm seg=reuse */ work_value=(uint16_t)(p->key >> 16) | (uint16_t)p->key;if(work_value!=0)goto done;";
  const f=compileV2Fragment(src,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"c45e04268b476e260b476c7500");verifyFragmentMir(f.mir,c);
  const suffix="\nmov dx,0\njmp short .exit\n.done:\nmov dx,1\n.exit:\nleave\nret";
  for(const [lo,hi] of [[0,0],[0x1234,0],[0,0x8000],[0x00ff,0x5500]]) {
    const data=new Map([[0x16c,lo&255],[0x16d,lo>>8],[0x16e,hi&255],[0x16f,hi>>8]]);
    const run=runX86_16({bytes:assemble("push bp\nmov bp,sp\n"+f.asm+suffix).bytes,convention:"near-caller",
      stackArgs:[0x100,0x5000],regArgs:{ax:0xabcd,bx:0x1234,cx:0xba98},farSegs:new Map([[0x5000,data]])});
    assert.equal(run.ax,lo|hi);assert.equal(run.regs.bx,0x100);assert.equal(run.regs.cx,0xba98);assert.equal(run.dx,+(lo!==0||hi!==0));
  }
  assert.throws(()=>compileV2Fragment(src.replace("dos_load_es_offset(p)","dos_load_es_offset((uint16_t)p)"),c),/named typed far pointer/);
  assert.throws(()=>compileV2Fragment(src.replace("record_offset=dos_load_es_offset","work_value=dos_load_es_offset"),c),/word EA register/);
  assert.throws(()=>compileV2Fragment(src.replace("/* @casm seg=reuse */","dos_set_es(0x1000);/* @casm seg=reuse */"),c),/reuse is not proven/);
  assert.throws(()=>compileV2Fragment(src.replace("work_value=(uint16_t)","record_offset=(uint16_t)"),c),/aliases its address base/);
});
test("Sprint 6 typed port and CS accumulator encodings preserve live byte lanes",()=>{
  const c=contract({frameBindings:[],regBindings:[{name:"acc",reg:"al",width:1,mode:"inout"},{name:"high",reg:"ah",width:1,mode:"in"},
    {name:"other",reg:"bl",width:1,mode:"inout"},{name:"otherHigh",reg:"bh",width:1,mode:"in"},
    {name:"port",reg:"dx",width:2,mode:"in"}],scratchRegs:["cx"]});
  for(const [expr,hex] of [["acc=dos_in8(0x40);","e440"],["acc=dos_in8(port);","ec"],
    ["dos_out8((uint16_t)port,(uint8_t)acc);","ee"]] as const) {
    const f=compileV2Fragment(expr,c);assert.equal(Buffer.from(f.bytes).toString("hex"),hex);
    const log:number[][]=[];
    const run=runX86_16({bytes:assemble(f.asm+"retf").bytes,convention:"far-caller",regArgs:{ax:0x9876,bx:0x5432,dx:0x1234},
      portIn:p=>{log.push([p]);return 0xaa;},portOut:(p,v)=>log.push([p,v])});
    assert.equal(run.ax,expr.startsWith("acc=")?0x98aa:0x9876);assert.equal(run.regs.bx,0x5432);
    assert.deepEqual(log,expr.includes("dos_out8")?[[0x1234,0x76]]:expr.includes("0x40")?[[0x40]]:[[0x1234]]);
  }
  const lane={...c,regBindings:c.regBindings.filter(b=>b.name!=="acc"),scratchRegs:["ax","cx"] as const};
  const f=compileV2Fragment("other=dos_in8(0x40);",lane);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"e4408ad8");
  const run=runX86_16({bytes:assemble(f.asm+"retf").bytes,convention:"far-caller",regArgs:{ax:0x9876,bx:0x5432},portIn:()=>0xaa});
  assert.equal(run.ax,0x98aa);assert.equal(run.regs.bx,0x54aa);
  const a=contract({frameBindings:[],regBindings:[{name:"word",reg:"ax",width:2,mode:"inout"}],scratchRegs:["bx","cx","dx"]});
  const cs=compileV2Fragment("word=/* @casm form=moffs */ dos_cs_load16(0x5da3);",a);
  assert.equal(Buffer.from(cs.bytes).toString("hex"),"2ea1a35d");
  const sub=compileV2Fragment("/* @casm form=imm16 */ word-=4;",a);
  assert.equal(Buffer.from(sub.bytes).toString("hex"),"2d0400");
  assert.throws(()=>compileV2Fragment("word=/* @casm form=moffs */ dos_cs_load8(0x5da3);",a),/matching-width/);
});
test("Sprint 6 REP byte/word fill uses staged cursor registers only with a clear DF proof",()=>{
  for(const [intrinsic,width,opcode] of [["casm_memset_bytes",1,"f3aa"],["casm_memset_words",2,"f3ab"]] as const) {
    const c=contract({frameBindings:[],regBindings:[{name:"dst",reg:"di",width:2,mode:"inout"},
      {name:"count",reg:"cx",width:2,mode:"inout"},{name:"fill",reg:width===1?"al":"ax",width,mode:"in"},
      {name:"other",reg:"si",width:2,mode:"in"}],scratchRegs:[],dfContract:"clear"});
    const src=intrinsic+"(dst,fill,count);";
    const f=compileV2Fragment(src,c);assert.equal(Buffer.from(f.bytes).toString("hex"),opcode);
    for(const count of [0,1,3]) {
      const asm="push di\nmov di,0xfffe\n"+f.asm+"mov dx,di\nmov bx,cx\npop di\nretf";
      const run=runX86_16({bytes:assemble(asm).bytes,convention:"far-caller",regArgs:{ax:0x1234,cx:count},
        dsInit:new Map([[0xfffd,0x99],[0xfffe,0x7e],[0xffff,0x7e],[0,0x7e],[1,0x7e]])});
      assert.equal(run.dx,(0xfffe+count*width)&65535);assert.equal(run.regs.bx,0);assert.equal(run.regs.si,0x1357);
      assert.equal(run.ds[0xfffd],0x99);
      for(let i=0;i<count;i++)for(let j=0;j<width;j++)
        assert.equal(run.ds[(0xfffe+i*width+j)&65535],j===0?0x34:0x12);
      if(count===0)assert.equal(run.ds[0xfffe],0x7e);
      assert.equal(run.flags.df,false);
    }
    assert.throws(()=>compileV2Fragment(src,{...c,dfContract:"preserve"}),/clear/);
    assert.throws(()=>verifyFragmentMir(f.mir,{...c,dfContract:"preserve"}),/undefined flag DF/);
    assert.throws(()=>compileV2Fragment(src,{...c,memoryContract:"unspecified"}),/ordinary memory/);
  }
});
test("Sprint 6 restricted DOS version service has a verified physical ABI",()=>{
  const c=contract({frameBindings:[],scratchRegs:["ax","bx","cx","dx"],flagsContract:"dead"});
  const source="/* @casm loc=ax */ uint16_t version=dos_get_version();";
  const f=compileV2Fragment(source,c);
  assert.equal(Buffer.from(f.bytes).toString("hex"),"b430cd21");
  assert.equal(f.mir.flatMap(b=>b.insts).find(i=>i.op==="int")?.dosService,"get-version");
  for(const version of [0,0x500,0x0a07,65535]) {
    const run=runX86_16({bytes:assemble(f.asm+"retf").bytes,convention:"far-caller",dosGetVersion:()=>version});
    assert.equal(run.ax,version);
  }
  const corrupt=(fn:(i:MirInst)=>MirInst)=>f.mir.map(b=>({...b,insts:b.insts.map(fn)}));
  assert.throws(()=>verifyFragmentMir(corrupt(i=>i.op==="int"?{...i,dosService:undefined}:i),c),/verified DOS version/);
  assert.throws(()=>verifyFragmentMir(corrupt(i=>i.op==="int"?{...i,operands:[imm(0x20)]}:i),c),/verified DOS version/);
  assert.throws(()=>verifyFragmentMir(f.mir.map(b=>({...b,insts:b.insts.filter(i=>i.op!=="mov")})),c),/same-block AH/);
  assert.throws(()=>verifyFragmentMir([...f.mir,{label:"unknown",insts:[ins("mov",r("ax"),r("bx"))]}],c),/undefined register lane/);
  assert.throws(()=>compileV2Fragment(source.replace("dos_get_version()","dos_get_version(1)"),c),/exact argument count/);
  assert.throws(()=>compileV2Fragment(source,{...c,flagsContract:"preserve"}),/dead flags/);
  assert.throws(()=>compileV2Fragment(source,{...c,scratchRegs:["ax","cx","dx"],regBindings:[{name:"keep",reg:"bx",width:2,mode:"inout"}]}),/free BX\/CX\/DX/);
});
test("non-destructive VICEROY corpus audit", audit);
console.log(`v2 function fragment: ${passed} passed, ${failed} failed`);
if (failed) process.exitCode = 1;
