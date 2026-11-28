import { assemble } from "../assemble.ts";
import { failV2 } from "./diagnostics.ts";
import type { MirFunction, MirInst, MirOperand } from "./ir.ts";

export interface EmitResult {
  readonly asm: string;
  readonly bytes: Uint8Array;
  readonly mir: MirFunction;
  readonly backend: "v2";
}

const localLabel = (label: string): string => label.startsWith(".") ? label : "." + label;

function formatSegSub(segBase: number): string {
  return segBase === 0 ? "-0" : ` - 0x${segBase.toString(16).toUpperCase()}`;
}

function formatOperand(op: MirOperand, inst: MirInst, opIndex: number, segBase = 0): string {
  switch (op.kind) {
    case "reg16": case "reg8": case "sreg": {
      if (inst.encoding?.forceModRm && op.kind === "reg16" &&
          (inst.op === "inc" || inst.op === "dec" || inst.op === "push") && opIndex === 0) {
        return "word " + op.reg;
      }
      return op.reg;
    }
    case "label": return inst.op === "call" ? op.label : localLabel(op.label);
    case "far":
      return `word 0x${(op.seg & 0xffff).toString(16).toUpperCase()} : word 0x${(op.off & 0xffff).toString(16).toUpperCase()}`;
    case "imm": {
      // PUSH's immediate encoding width describes the sign-extended
      // immediate, not the word-sized stack operand.
      const width = inst.encoding?.immWidth ?? op.width;
      if (inst.op === "enter" || inst.op === "ret" || inst.op === "retf" || inst.op === "int" || inst.op === "in" || inst.op === "out") {
        return String(op.value);
      }
      return (width === 1 ? "byte " : width === 2 ? "word " : "") + op.value;
    }
    case "mem": {
      const regs = [op.base, op.index].filter(Boolean).join("+");
      const dispQualifier = op.dispWidth === 1 ? "byte " : op.dispWidth === 2 ? "word " : "";
      let ea = regs;
      if (op.dispLabel) {
        const lbl = "word " + localLabel(op.dispLabel) + formatSegSub(segBase);
        ea = regs ? regs + "+" + lbl : lbl;
      } else if (!regs) {
        ea = dispQualifier + op.disp;
      } else if (op.disp || op.dispWidth) {
        ea += (op.disp < 0 ? "-" : "+") + dispQualifier + Math.abs(op.disp);
      }
      // CL is a shift count, not an indication of the shifted operand width.
      const inferred = !inst.encoding?.forceModRm &&
        !["shl", "shr", "sar", "rol", "ror", "rcl", "rcr"].includes(inst.op) &&
        inst.operands.some(o => o.kind === "reg16" || o.kind === "reg8" || o.kind === "sreg");
      const width = inferred ? "" : op.width === 1 ? "byte " : "word ";
      return width + "[" + (op.seg ? op.seg + ":" : "") + ea + "]";
    }
  }
}

export function formatMirInst(inst: MirInst, segBase = 0): string {
  const near = inst.encoding?.branchWidth === "near";
  const farInd = inst.encoding?.farIndirect === true;
  const mnemonic = inst.op === "jcc" ? "j" + inst.cc + (near ? " near" : "")
    : inst.op === "jmp"
      ? (farInd ? "jmp far" : inst.operands[0]?.kind === "label" ? "jmp " + (near ? "near" : "short") : "jmp")
    : inst.op === "call"
      ? (farInd ? "call far" : "call")
    : inst.op + (inst.encoding?.dir === "r" ? ".r" : "");
  const segPfx = inst.encoding?.segOverride ? inst.encoding.segOverride + " " : "";
  const body = segPfx + mnemonic + (inst.operands.length ? " " + inst.operands.map((o, i) => formatOperand(o, inst, i, segBase)).join(", ") : "");
  if (inst.encoding?.rep) {
    return inst.encoding.rep + "\n  " + body;
  }
  return body;
}

export function formatMirFunction(mir: MirFunction, segBase = 0,
  instructionLines?: Map<number, { blockIndex: number; instIndex: number }>): string {
  const tablesByLabel = new Map((mir.dataTables ?? []).map(t => [t.label, t]));
  const emittedTables = new Set<string>();
  const formatTable = (table: NonNullable<MirFunction["dataTables"]>[number]): string[] => {
    emittedTables.add(table.label);
    const suffix = segBase === 0 ? "" : ` - 0x${segBase.toString(16).toUpperCase()}`;
    return [
      localLabel(table.label) + ":",
      ...table.targetLabels.map(t => "  dw " + localLabel(t) + suffix),
    ];
  };
  let pendingTable: NonNullable<MirFunction["dataTables"]>[number] | undefined;
  let nextLine = 3; // fragment marker and function label precede the blocks
  const bodyLines = mir.blocks.flatMap((block, index) => {
    const out = [localLabel(block.label) + ":"];
    let line = nextLine + 1;
    for (const [instIndex, inst] of block.insts.entries()) {
      const formatted = "  " + formatMirInst(inst, segBase);
      for (const _ of formatted.split("\n"))
        instructionLines?.set(line++, { blockIndex: index, instIndex });
      out.push(formatted);
    }
    if (pendingTable) { out.push(...formatTable(pendingTable)); pendingTable = undefined; }
    const last = block.insts.at(-1);
    if (last?.op === "jmp" && last.operands[0]?.kind === "mem" && last.operands[0].dispLabel) {
      const tbl = tablesByLabel.get(last.operands[0].dispLabel);
      if (tbl && !emittedTables.has(tbl.label)) {
        const pad = mir.blocks[index + 1];
        if (pad?.label.startsWith("switch_table_pad_") && pad.insts.every(inst => inst.op === "nop")) pendingTable = tbl;
        else out.push(...formatTable(tbl));
      }
    }
    nextLine += out.reduce((n, line) => n + line.split("\n").length, 0);
    return out;
  });
  const remainingTables = (mir.dataTables ?? [])
    .filter(t => !emittedTables.has(t.label))
    .flatMap(formatTable);
  return [mir.name + ":", ...bodyLines, ...remainingTables].join("\n") + "\n";
}

function assembleWithRelaxation(mir: MirFunction, layoutOnly: boolean): EmitResult {
  // Keep the input immutable. Relax only the offending unhinted branch, then
  // retry: widening one branch can move another outside the rel8 range.
  let current = mir;
  for (;;) {
    const lines = new Map<number, { blockIndex: number; instIndex: number }>();
    const asm = formatMirFunction(current, 0, lines);
    // The bridge links external symbols later. For range measurement only,
    // substitute a numeric target for direct calls (same fixed encoding size).
    const measurement = layoutOnly ? formatMirFunction({
      ...current,
      blocks: current.blocks.map(b => ({ ...b, insts: b.insts.map(inst =>
        inst.op === "call" && inst.operands[0]?.kind === "label"
          ? { ...inst, operands: [{ kind: "label" as const, label: "0" }] }
          : inst) })),
    }) : asm;
    try {
      const result = assemble("; #c-fragment-start 1\n" + measurement + "; #c-fragment-end 1\n", mir.name);
      return { asm, bytes: result.bytes, mir: current, backend: "v2" };
    } catch (err) {
      if (!(err instanceof Error) || !/short branch out of range/.test(err.message)) throw err;
      // Assembler diagnostics identify the exact source line in the wrapped
      // fragment. Match that line to its MIR instruction, not just any hint.
      const line = Number(/:(\d+): .*short branch out of range/.exec(err.message)?.[1]);
      const location = lines.get(line);
      if (!location) throw err;
      const { blockIndex, instIndex } = location;
      const offender = current.blocks[blockIndex].insts[instIndex];
      if (!offender || (offender.op !== "jmp" && offender.op !== "jcc")) throw err;
      if (offender.encoding?.branchWidth === "short") {
        failV2({
          pass: "emit", code: "EMIT_SHORT_BRANCH_RANGE",
          message: err.message, alternatives: ["near"],
          span: offender.origin?.span, nodeId: offender.origin?.nodeId,
        });
      }
      if (offender.encoding?.branchWidth === "near") throw err;
      current = {
        ...current,
        blocks: current.blocks.map((block, bi) => bi !== blockIndex ? block : {
          ...block,
          insts: block.insts.map((inst, ii) => ii !== instIndex ? inst : {
            ...inst, encoding: { ...inst.encoding, branchWidth: "near" },
          }),
        }),
      };
    }
  }
}

export function emitAndAssemble(mir: MirFunction): EmitResult {
  return assembleWithRelaxation(mir, false);
}

/** Resolve local branch widths without claiming linked external-call bytes. */
export function relaxLinkedMir(mir: MirFunction): MirFunction {
  return assembleWithRelaxation(mir, true).mir;
}
