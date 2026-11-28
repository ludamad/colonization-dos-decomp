// Independent structural & ABI verification matrix for CASM v2 MIR verifier.
// Constructs MIR directly (without going through hints) to verify that verifyMir
// catches every invalid register, lane, flag, EA, stack, callee-save, and ABI error.

import assert from "node:assert/strict";
import { callLayout } from "../lib/call-layout.ts";
import { frameContract } from "../lib/segmented-ir.ts";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { INT16_TYPE, UINT16_TYPE, UINT32_TYPE, UINT8_TYPE, VOID_TYPE, type MirBlock, type MirFunction, type MirInst } from "../lib/v2/ir.ts";
import { verifyMir } from "../lib/v2/verify.ts";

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
    name: "test_fn",
    returnType: opts.returnType ?? UINT16_TYPE,
    callLayout: callLayout("test_fn", opts.arity ?? 0, opts.regArgs ?? [], opts.convention ?? "near-caller"),
    useBpFrame: opts.useBpFrame ?? false,
    frameContract: frameContract(opts.saves ?? []),
    localStackBytes: 0,
    blocks,
  };
}

function expectVerifyFail(mir: MirFunction, expectedCode: string): void {
  try {
    verifyMir(mir);
  } catch (err) {
    assert(err instanceof V2CompileError, `expected V2CompileError, got ${String(err)}`);
    assert.equal(err.diagnostic.pass, "verify");
    assert.equal(err.diagnostic.code, expectedCode, `got ${err.diagnostic.code}: ${err.message}`);
    return;
  }
  assert.fail(`expected verifyMir to fail with ${expectedCode}, but it passed`);
}

// ── Positive structural proofs ───────────────────────────────────────────────

// Valid leaf function using INC preserving CF for jb, and MOV preserving ZF for je.
verifyMir(
  makeMir(
    [
      {
        label: "entry",
        insts: [
          { op: "cmp", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "dx" }] },
          { op: "inc", operands: [{ kind: "reg16", reg: "ax" }] }, // preserves CF!
          { op: "jcc", cc: "b", operands: [{ kind: "label", label: "done" }] },
        ],
      },
      {
        label: "next",
        insts: [
          { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 42 }] }, // preserves ZF from inc
          { op: "jcc", cc: "e", operands: [{ kind: "label", label: "done" }] },
        ],
      },
      {
        label: "done",
        insts: [{ op: "ret", operands: [] }],
      },
    ],
    { arity: 2, regArgs: ["ax", "dx"] },
  ),
);

// Valid callee-saved SI/DI with BP frame and leave + far-callee cleanup
verifyMir(
  makeMir(
    [
      {
        label: "entry",
        insts: [
          { op: "push", operands: [{ kind: "reg16", reg: "bp" }] },
          { op: "mov", operands: [{ kind: "reg16", reg: "bp" }, { kind: "reg16", reg: "sp" }] },
          { op: "sub", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 4 }] },
          { op: "push", operands: [{ kind: "reg16", reg: "si" }] },
          { op: "mov", operands: [{ kind: "reg16", reg: "si" }, { kind: "imm", value: 7 }] },
          { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "si" }] },
          { op: "pop", operands: [{ kind: "reg16", reg: "si" }] },
          { op: "leave", operands: [] },
          { op: "retf", operands: [{ kind: "imm", value: 2 }] },
        ],
      },
    ],
    { convention: "far-callee", arity: 1, saves: ["si"], useBpFrame: true },
  ),
);

// ── Negative verification matrix (19 independent failures) ───────────────────

// 1. Empty function
expectVerifyFail(makeMir([]), "VERIFY_EMPTY_FUNCTION");

// 2. Duplicate label
expectVerifyFail(
  makeMir([
    { label: "a", insts: [{ op: "jmp", operands: [{ kind: "label", label: "a" }] }] },
    { label: "a", insts: [{ op: "ret", operands: [] }] },
  ]),
  "VERIFY_DUPLICATE_LABEL",
);

// 3. Unknown branch target
expectVerifyFail(
  makeMir([{ label: "entry", insts: [{ op: "jmp", operands: [{ kind: "label", label: "ghost" }] }] }]),
  "VERIFY_UNKNOWN_LABEL",
);

// 4. Instruction after terminator
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
        { op: "ret", operands: [] },
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
      ],
    },
  ]),
  "VERIFY_TERMINATOR_PLACEMENT",
);

// 5. Falloff end of function
expectVerifyFail(
  makeMir([{ label: "entry", insts: [{ op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] }] }]),
  "VERIFY_FALLOFF_END",
);

// 6. Invalid 16-bit EA ([si+di] is illegal on x86-16)
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "mem", width: 2, base: "si", index: "di", disp: 0 }] },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_INVALID_EA",
);

// 7. Mem-to-mem MOV
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        {
          op: "mov",
          operands: [
            { kind: "mem", width: 2, disp: 0x100 },
            { kind: "mem", width: 2, disp: 0x200 },
          ],
        },
        { op: "ret", operands: [] },
      ],
    },
  ], { returnType: VOID_TYPE }),
  "VERIFY_INVALID_EA",
);

// 8. Mismatched operand width (reg16 <- reg8) & push reg8
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg8", reg: "bl" }, { kind: "imm", value: 1 }] },
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg8", reg: "bl" }] },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_OPERAND_WIDTH",
);
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg8", reg: "al" }, { kind: "imm", value: 1 }] },
        { op: "push", operands: [{ kind: "reg8", reg: "al" }] },
        { op: "ret", operands: [] },
      ],
    },
  ], { returnType: UINT8_TYPE }),
  "VERIFY_OPERAND_WIDTH",
);

// 9. Invalid encoding (dir=r on memory, out-of-range immWidth=1)
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "mem", width: 2, disp: 0x10 }], encoding: { dir: "r" } },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_INVALID_ENCODING",
);
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
        { op: "add", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 200 }], encoding: { immWidth: 1 } },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_INVALID_ENCODING",
);

// 10. Undefined flags before jcc
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
        { op: "jcc", cc: "e", operands: [{ kind: "label", label: "done" }] },
      ],
    },
    { label: "done", insts: [{ op: "ret", operands: [] }] },
  ]),
  "VERIFY_UNDEFINED_FLAGS",
);

// 11. Clobbered flags before jcc (variable shift clobbers ZF/SF/OF)
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "cx" }, { kind: "imm", value: 1 }] },
        { op: "cmp", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
        { op: "shl", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg8", reg: "cl" }] },
        { op: "jcc", cc: "e", operands: [{ kind: "label", label: "done" }] },
      ],
    },
    { label: "done", insts: [{ op: "ret", operands: [] }] },
  ], { arity: 1, regArgs: ["ax"] }),
  "VERIFY_CLOBBERED_FLAGS",
);

// 12. Stack imbalance at CFG join
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "cmp", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
        { op: "jcc", cc: "e", operands: [{ kind: "label", label: "join" }] },
      ],
    },
    {
      label: "pushed",
      insts: [
        { op: "push", operands: [{ kind: "reg16", reg: "ax" }] },
        { op: "jmp", operands: [{ kind: "label", label: "join" }] },
      ],
    },
    { label: "join", insts: [{ op: "ret", operands: [] }] },
  ], { arity: 1, regArgs: ["ax"] }),
  "VERIFY_STACK_IMBALANCE",
);

// 13. Stack imbalance on return
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "push", operands: [{ kind: "reg16", reg: "ax" }] },
        { op: "ret", operands: [] },
      ],
    },
  ], { arity: 1, regArgs: ["ax"] }),
  "VERIFY_STACK_IMBALANCE",
);

// 14. Unsaved callee-saved SI modification
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "si" }, { kind: "imm", value: 1 }] },
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "si" }] },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_CALLEE_SAVED",
);

// 15. Saved SI overwritten on stack via BP-relative store before pop
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "push", operands: [{ kind: "reg16", reg: "bp" }] },
        { op: "mov", operands: [{ kind: "reg16", reg: "bp" }, { kind: "reg16", reg: "sp" }] },
        { op: "push", operands: [{ kind: "reg16", reg: "si" }] },
        { op: "mov", operands: [{ kind: "reg16", reg: "si" }, { kind: "imm", value: 1 }] },
        { op: "mov", operands: [{ kind: "mem", width: 2, base: "bp", disp: -2 }, { kind: "imm", value: 0 }] },
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "si" }] },
        { op: "pop", operands: [{ kind: "reg16", reg: "si" }] },
        { op: "pop", operands: [{ kind: "reg16", reg: "bp" }] },
        { op: "ret", operands: [] },
      ],
    },
  ], { saves: ["si"], useBpFrame: true }),
  "VERIFY_CALLEE_SAVED",
);

// 16. ABI return mismatch (ret instead of retf on far-caller)
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 0 }] },
        { op: "ret", operands: [] },
      ],
    },
  ], { convention: "far-caller" }),
  "VERIFY_ABI_RETURN",
);

// 17. Register-lane overlap: writing only AL then reading AX
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg8", reg: "al" }, { kind: "imm", value: 5 }] },
        { op: "add", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_REG_LIVENESS",
);

// 18. Reading caller-saved BX after a call clobbered it
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg16", reg: "bx" }, { kind: "imm", value: 9 }] },
        { op: "call", operands: [{ kind: "label", label: "helper" }], callLayout: callLayout("helper", 0, [], "near-caller") },
        { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "bx" }] },
        { op: "ret", operands: [] },
      ],
    },
  ]),
  "VERIFY_REG_LIVENESS",
);

// 19. Missing return register AX on non-void function
expectVerifyFail(
  makeMir([
    {
      label: "entry",
      insts: [
        { op: "mov", operands: [{ kind: "reg8", reg: "al" }, { kind: "imm", value: 3 }] },
        { op: "ret", operands: [] },
      ],
    },
  ], { returnType: INT16_TYPE }),
  "VERIFY_MISSING_RETURN_REG",
);

// Call return lanes are defined by the callee's return type, not by the
// enclosing function's return type or the pre-call register contents.
function callReturning(bytes: 0 | 1 | 2 | 4): MirInst {
  return { op: "call", operands: [{ kind: "label", label: "helper" }],
    callLayout: callLayout("helper", 0, [], "near-caller"), callReturnBytes: bytes };
}
verifyMir(makeMir([{
  label: "entry",
  insts: [callReturning(4), { op: "ret", operands: [] }],
}], { returnType: UINT32_TYPE }));

verifyMir(makeMir([{
  label: "entry",
  insts: [callReturning(1), { op: "ret", operands: [] }],
}], { returnType: UINT8_TYPE }));

for (const bytes of [0, 2] as const) {
  expectVerifyFail(makeMir([{
    label: "entry",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "dx" }, { kind: "imm", value: 9 }] },
      callReturning(bytes),
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "dx" }] },
      { op: "ret", operands: [] },
    ],
  }]), "VERIFY_REG_LIVENESS");
}
expectVerifyFail(makeMir([{
  label: "entry",
  insts: [
    { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 9 }] },
    callReturning(1),
    { op: "mov", operands: [{ kind: "reg8", reg: "al" }, { kind: "reg8", reg: "ah" }] },
    { op: "ret", operands: [] },
  ],
}], { returnType: UINT8_TYPE }), "VERIFY_REG_LIVENESS");

// Every jump-table destination must participate in dataflow, even if no
// direct conditional or unconditional branch references it.
const tableDispatch: MirBlock = {
  label: "entry",
  insts: [
    { op: "mov", operands: [{ kind: "reg16", reg: "bx" }, { kind: "imm", value: 0 }] },
    { op: "jmp", operands: [{ kind: "mem", width: 2, seg: "cs", base: "bx", disp: 0, dispLabel: "table" }] },
  ],
};
const tableCase: MirBlock = {
  label: "valid",
  insts: [
    { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 1 }] },
    { op: "ret", operands: [] },
  ],
};
verifyMir({
  ...makeMir([tableDispatch, tableCase]),
  dataTables: [{ label: "table", targetLabels: ["valid"] }],
});
expectVerifyFail({
  ...makeMir([tableDispatch, tableCase, {
    label: "invalid",
    insts: [
      { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: "dx" }] },
      { op: "ret", operands: [] },
    ],
  }]),
  dataTables: [{ label: "table", targetLabels: ["valid", "invalid"] }],
}, "VERIFY_REG_LIVENESS");
expectVerifyFail({
  ...makeMir([tableDispatch, tableCase]),
  dataTables: [{ label: "table", targetLabels: ["valid", "missing"] }],
}, "VERIFY_UNKNOWN_LABEL");

// A spilled byte argument temporarily uses BP to fill its reserved slot.
// Restoring BP must recover the outer frame so leave still works.
verifyMir(makeMir([{
  label: "entry",
  insts: [
    { op: "push", operands: [{ kind: "reg16", reg: "bp" }] },
    { op: "mov", operands: [{ kind: "reg16", reg: "bp" }, { kind: "reg16", reg: "sp" }] },
    { op: "sub", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 4 }] },
    { op: "mov", operands: [{ kind: "reg16", reg: "ax" }, { kind: "imm", value: 17 }] },
    { op: "push", operands: [{ kind: "imm", value: 0 }] },
    { op: "push", operands: [{ kind: "reg16", reg: "ax" }] },
    { op: "push", operands: [{ kind: "reg16", reg: "bp" }] },
    { op: "mov", operands: [{ kind: "reg16", reg: "bp" }, { kind: "reg16", reg: "sp" }] },
    { op: "mov", operands: [{ kind: "mem", width: 2, base: "bp", disp: 4 }, { kind: "reg16", reg: "ax" }] },
    { op: "pop", operands: [{ kind: "reg16", reg: "bp" }] },
    { op: "pop", operands: [{ kind: "reg16", reg: "ax" }] },
    { op: "add", operands: [{ kind: "reg16", reg: "sp" }, { kind: "imm", value: 2 }] },
    { op: "leave", operands: [] },
    { op: "ret", operands: [] },
  ],
}], { useBpFrame: true }));

console.log("v2 MIR verifier: PASS (6 positive structural proofs + 26 targeted negative rejections)");
