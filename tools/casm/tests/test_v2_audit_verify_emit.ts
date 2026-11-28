// Isolated regression tests for Category C: Verifier & Emitter soundness
// (docs/casm_v2_compiler_audit.md — Frontend/Verifier C1, C2, C3, H7, H8, M15).
import assert from "node:assert/strict";
import { callLayout } from "../lib/call-layout.ts";
import { frameContract } from "../lib/segmented-ir.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { formatMirFunction } from "../lib/v2/emit.ts";
import { UINT16_TYPE, VOID_TYPE, type MirBlock, type MirFunction } from "../lib/v2/ir.ts";
import { verifyMir } from "../lib/v2/verify.ts";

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

function makeMir(
  blocks: MirBlock[],
  opts: {
    returnType?: MirFunction["returnType"];
    convention?: "near-caller" | "near-callee" | "far-caller" | "far-callee";
    arity?: number;
    regArgs?: string[];
    saves?: ("si" | "di")[];
    useBpFrame?: boolean;
  } = {},
): MirFunction {
  return {
    backend: "v2",
    name: "audit_fn",
    returnType: opts.returnType ?? VOID_TYPE,
    callLayout: callLayout("audit_fn", opts.arity ?? 0, opts.regArgs ?? [], opts.convention ?? "near-caller"),
    useBpFrame: opts.useBpFrame ?? false,
    frameContract: frameContract(opts.saves ?? []),
    localStackBytes: 0,
    blocks,
  };
}

function expectVerifyFail(mir: MirFunction, expectedCode?: string): void {
  try {
    verifyMir(mir);
  } catch (err) {
    assert(err instanceof V2CompileError, `expected V2CompileError, got ${String(err)}`);
    assert.equal(err.diagnostic.pass, "verify");
    if (expectedCode) {
      assert.equal(err.diagnostic.code, expectedCode, `got ${err.diagnostic.code}: ${err.message}`);
    }
    return;
  }
  assert.fail(`expected verifyMir to fail${expectedCode ? ` with ${expectedCode}` : ""}, but it passed`);
}

// C1: Indirect jmp operand reads + unlabelled indirect jmp exit checks + iret rejection
test("C1a: indirect jmp reads target register/memory operand and checks exit state", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [{ op: "jmp", operands: [{ kind: "reg16", reg: "ax" }] }],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0x1000 }] },
      { op: "sub", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 4 }] },
      { op: "jmp", operands: [{ kind: "reg16", reg: "ax" }] },
    ],
  }]));
});

test("C1b: iret in a normal function is rejected by verifyMir", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [{ op: "iret", operands: [] }],
  }]));
});

// C2: enter validation, pop cs / pop ss, illegal ALU/unary/shift/imul/IO operands, SP wraparound
test("C2a: enter with nonzero nesting level or negative frame size is rejected", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "enter", operands: [{ kind: "imm", value: 4 }, { kind: "imm", value: 1 }] },
      { op: "leave", operands: [] },
      { op: "ret", operands: [] },
    ],
  }], { useBpFrame: true }));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "enter", operands: [{ kind: "imm", value: -4 }, { kind: "imm", value: 0 }] },
      { op: "leave", operands: [] },
      { op: "ret", operands: [] },
    ],
  }], { useBpFrame: true }));
});

test("C2b: pop cs and pop ss are rejected", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "push", operands: [{ kind: "sreg", reg: "ds" }] },
      { op: "pop", operands: [{ kind: "sreg", reg: "cs" }] },
      { op: "ret", operands: [] },
    ],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "push", operands: [{ kind: "sreg", reg: "ds" }] },
      { op: "pop", operands: [{ kind: "sreg", reg: "ss" }] },
      { op: "ret", operands: [] },
    ],
  }]));
});

test("C2c: illegal 8086 operands (cmp imm, reg; div imm; shl ax, bl; xor es, es) are rejected", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      { op: "cmp", operands: [{ kind: "imm", value: 5 }, { kind: "reg16", reg: "ax" }] },
      { op: "ret", operands: [] },
    ],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 10 }] },
      { op: "mov", operands: [{ kind: "reg16", reg: "dx" }, { kind: "imm", value: 0 }] },
      { op: "div", operands: [{ kind: "imm", value: 5 }] },
      { op: "ret", operands: [] },
    ],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      { op: "mov", operands: [{ kind: "reg8", reg: "bl" }, { kind: "imm", value: 2 }] },
      { op: "shl", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg8", reg: "bl" }] },
      { op: "ret", operands: [] },
    ],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "xor", operands: [{ kind: "sreg", reg: "es" }, { kind: "sreg", reg: "es" }] },
      { op: "ret", operands: [] },
    ],
  }]));
});

test("C2d: sub sp with wraparound immediate (>= 0x8000) is rejected", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "sub", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 65534 }] },
      { op: "add", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 65534 }] },
      { op: "ret", operands: [] },
    ],
  }]));
});

// C3: push byte 200 signed range + immWidth precedence in emitMir + disp with dispLabel + .r on test/xchg
test("C3a: push imm width=1 out of [-128, 127] is rejected by verifyMir", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "push", operands: [{ kind: "imm", value: 200, width: 1 }] },
      { op: "pop", operands: [{ kind: "reg16", reg: "ax" }] },
      { op: "ret", operands: [] },
    ],
  }]));
});

test("C3b: emitMir gives inst.encoding.immWidth precedence over op.width on ALU ops", () => {
  const mir = makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      { op: "add", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 4, width: 2 }], encoding: { immWidth: 1 } },
      { op: "ret", operands: [] },
    ],
  }], { returnType: UINT16_TYPE });
  verifyMir(mir);
  const asm = formatMirFunction(mir);
  assert.match(asm, /add\s+ax,\s*byte\s+4/, asm);
});

test("C3c: encoding.dir=r rejected on test/xchg and disp!=0 rejected with dispLabel", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      { op: "test", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "ax" }], encoding: { dir: "r" } },
      { op: "ret", operands: [] },
    ],
  }]));
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "bx" }, { kind: "imm", value: 0 }] },
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "mem", width: 2, base: "bx", disp: 4, dispLabel: "tbl" }] },
      { op: "ret", operands: [] },
    ],
  }]));
});

// C4 (H7 & H8): xchg reg, [bp-2] invalidating savedStack; encoding.segOverride ES liveness;
// untagged std DF check; CL/0 rotate CF liveness
test("C4a: xchg reg, [bp-2] invalidates saved callee-saved stack slot", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "push", operands: [{ kind: "reg16", reg: "bp" }] },
      { op: "mov", operands: [{ kind: "reg16", reg: "bp" }, { kind: "reg16", reg: "sp" }] },
      { op: "push", operands: [{ kind: "reg16", reg: "si" }] },
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
      { op: "xchg", operands: [{ kind: "reg16", reg: "ax" }, { kind: "mem", width: 2, base: "bp", disp: -2 }] },
      { op: "pop", operands: [{ kind: "reg16", reg: "si" }] },
      { op: "pop", operands: [{ kind: "reg16", reg: "bp" }] },
      { op: "ret", operands: [] },
    ],
  }], { useBpFrame: true, saves: ["si"] }));
});

test("C4b: encoding.segOverride=es requires live ES after clobbering call", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "call", operands: [{ kind: "label", label: "ext" }], callLayout: callLayout("ext", 0, [], "near-caller") },
      { op: "mov", operands: [{ kind: "reg16", reg: "bx" }, { kind: "imm", value: 0x100 }] },
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "mem", width: 2, base: "bx", disp: 0 }], encoding: { segOverride: "es" } },
      { op: "ret", operands: [] },
    ],
  }]));
});

test("C4c: untagged std without cld before ret is rejected", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "std", operands: [] },
      { op: "ret", operands: [] },
    ],
  }]));
});

test("C4d: rol ax, cl does not guarantee defined CF for subsequent jc", () => {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      { op: "mov", operands: [{ kind: "reg8", reg: "cl" }, { kind: "imm", value: 0 }] },
      { op: "rol", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg8", reg: "cl" }] },
      { op: "jcc", cc: "b", operands: [{ kind: "label", label: "done" }] },
    ],
  }, {
    label: "done",
    insts: [{ op: "ret", operands: [] }],
  }]));
});

console.log(`test_v2_audit_verify_emit: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
