// Opt-in standalone CASM v2 compiler driver.
//
// Pipeline:
//   C source -> parseV2Function (AST + HintTable)
//            -> buildHir        (typed C89 CFG, promotions, definite-assignment)
//            -> lowerToLir      (legalized 8/16-bit ops, loop/polarity/order layout)
//            -> allocateLir     (liveness, register/stack allocation, frame/save/loc)
//            -> selectMir       (typed x86-16 instruction selection, form/ret/branch)
//            -> verifyMir       (independent structural, lane, flag, stack & ABI checks)
//            -> assertAllConsumed (reject any unconsumed @casm hint)
//            -> emitAndAssemble (assembly printer + existing assemble.ts)
//
// Zero silent fallback to the legacy backend. Every unsupported construct or
// illegal hint throws a structured V2CompileError.

import { parseV2Function } from "./frontend.ts";
import { expandInlineFunctions } from "./inline.ts";
import { buildHir } from "./hir.ts";
import { lowerToLir } from "./lir.ts";
import { allocateLir } from "./allocate.ts";
import { selectMir } from "./select.ts";
import { verifyMir } from "./verify.ts";
import { emitAndAssemble, formatMirFunction, type EmitResult } from "./emit.ts";
import { HintTable } from "./hints.ts";
import type {
  AllocatedLirFunction,
  AstFunction,
  HirFunction,
  LirFunction,
  MirFunction,
  V2CompileOptions,
} from "./ir.ts";

export interface V2CompileResult {
  readonly backend: "v2";
  readonly ast: AstFunction;
  readonly hir: HirFunction;
  readonly lir: LirFunction;
  readonly allocated: AllocatedLirFunction;
  readonly mir: MirFunction;
  readonly asm: string;
  readonly bytes: Uint8Array;
  readonly hintCount: number;
  readonly strippedHints: boolean;
}

export function compileV2(source: string, options: V2CompileOptions = {}): V2CompileResult {
  const rawParsed = parseV2Function(source, options.fileName ?? "<v2>");
  const parsed = expandInlineFunctions(rawParsed, options.inlineFuncs);
  const hints = options.stripHints ? new HintTable() : parsed.hints;

  const hir = buildHir(parsed.func, options, hints);
  const lir = lowerToLir(hir, hints, options.compactWideZero ?? true);
  const allocated = allocateLir(lir, hints, options.externalFrame);
  const mir = selectMir(allocated, hints, options.defaultRegDir, options.reuseFarBase ?? true, options.compactWordArgs ?? false);

  // Structural & ABI verification runs unconditionally — hints cannot bypass it.
  verifyMir(mir);

  // Every attached hint must have been consumed by its owning pass.
  hints.assertAllConsumed();

  const emitted: EmitResult = options.skipAssemble
    ? { asm: formatMirFunction(mir), bytes: new Uint8Array(0), mir, backend: "v2" }
    : emitAndAssemble(mir);

  return {
    backend: "v2",
    ast: parsed.func,
    hir,
    lir,
    allocated,
    mir,
    asm: emitted.asm,
    bytes: emitted.bytes,
    hintCount: hints.count(),
    strippedHints: options.stripHints === true,
  };
}

export { V2CompileError, type V2Diagnostic } from "./diagnostics.ts";
export { HintTable, HINT_SCHEMA, ALL_HINT_KEYS } from "./hints.ts";
export type { V2CompileOptions, V2GlobalDecl, V2ExternFuncDecl } from "./ir.ts";
