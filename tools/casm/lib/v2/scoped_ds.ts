// A generic far scalar access may borrow DS only in a single, straight-line
// save/LDS/access/restore sequence. This check is deliberately based on the
// physical MIR, not on selector promises or a source-level encoding hint.
import type { MirBlock, MirInst } from "./ir.ts";

export function scopedDsInstructions(blocks: readonly MirBlock[],
  reject: (message: string, inst: MirInst) => never): ReadonlySet<MirInst> {
  const result = new Set<MirInst>();
  for (const block of blocks) for (const [i, load] of block.insts.entries()) {
    if (load.op !== "lds") continue;
    const save = block.insts[i - 1], access = block.insts[i + 1], restore = block.insts[i + 2];
    const isDs = (inst: MirInst | undefined, op: "push" | "pop") =>
      inst?.op === op && inst.operands.length === 1 &&
      inst.operands[0].kind === "sreg" && inst.operands[0].reg === "ds";
    const [base, pair] = load.operands;
    if (!isDs(save, "push") || !isDs(restore, "pop") ||
        load.operands.length !== 2 || base?.kind !== "reg16" ||
        !["bx", "si", "di"].includes(base.reg) || pair?.kind !== "mem" ||
        pair.width !== 2 || pair.index || pair.dispLabel ||
        (pair.base === "bp" ? (pair.seg !== undefined && pair.seg !== "ss") :
          (pair.base !== undefined || (pair.seg !== undefined && pair.seg !== "ds") ||
           pair.disp < 0 || pair.disp > 65532)))
      reject("LDS requires a scoped saved DS and a contiguous pointer slot", load);
    const binary = new Set(["mov", "add", "sub", "and", "or", "xor", "cmp", "test"]);
    const unary = new Set(["inc", "dec", "neg", "not"]);
    const memory = access?.operands.filter(o => o.kind === "mem") ?? [];
    const target = memory[0];
    if (!access || !(binary.has(access.op) && access.operands.length === 2 ||
        unary.has(access.op) && access.operands.length === 1) || memory.length !== 1 ||
        access.operands[0]?.kind === "imm" ||
        target?.kind !== "mem" || target.base !== base.reg || target.index ||
        (target.seg !== undefined && target.seg !== "ds") || target.dispLabel ||
        access.operands.some(o => o.kind === "sreg" || o.kind === "label" || o.kind === "far" ||
          o.kind === "reg16" && ["bp", "sp"].includes(o.reg)))
      reject("LDS scope requires exactly one scalar access through the loaded offset", load);
    // No CFG edge can enter the middle: all four instructions must be in
    // the same MIR block and none of the allowed opcodes is a terminator.
    for (const inst of [save!, load, access, restore!]) {
      if (result.has(inst)) reject("overlapping LDS scopes", load);
      result.add(inst);
    }
  }
  // Also allow a strictly closed Borland DS-borrow region: `mov ds, src`
  // followed by pure non-global instructions/loops and restored via
  // `mov reg, imm_dgroup; mov ds, reg` with single-entry, single-exit CFG.
  const blockIdxByLabel = new Map(blocks.map((b, idx) => [b.label, idx]));
  const isMovDs = (inst: MirInst): boolean =>
    inst.op === "mov" && inst.operands.length === 2 &&
    inst.operands[0].kind === "sreg" && inst.operands[0].reg === "ds";
  const isRestoreMovDs = (block: MirBlock, idx: number): boolean => {
    const inst = block.insts[idx];
    if (!inst || !isMovDs(inst) || inst.operands[1].kind !== "reg16") return false;
    const prev = block.insts[idx - 1];
    return !!prev && prev.op === "mov" && prev.operands.length === 2 &&
      prev.operands[0].kind === "reg16" && prev.operands[0].reg === inst.operands[1].reg &&
      prev.operands[1].kind === "imm" && prev.operands[1].value > 0;
  };
  for (let bi = 0; bi < blocks.length; bi++) {
    const startBlock = blocks[bi];
    for (let ii = 0; ii < startBlock.insts.length; ii++) {
      const enter = startBlock.insts[ii];
      if (!isMovDs(enter) || result.has(enter) || isRestoreMovDs(startBlock, ii)) continue;
      // Search forward for the matching DGROUP restore in [bi .. endBi].
      let endBi = -1, endIi = -1;
      for (let bj = bi; bj < blocks.length && endBi < 0; bj++) {
        const blk = blocks[bj];
        const from = bj === bi ? ii + 1 : 0;
        for (let ij = from; ij < blk.insts.length; ij++) {
          if (isRestoreMovDs(blk, ij)) { endBi = bj; endIi = ij; break; }
        }
      }
      if (endBi < 0) continue;
      let valid = true;
      for (let bj = bi; bj <= endBi && valid; bj++) {
        const blk = blocks[bj];
        const from = bj === bi ? ii + 1 : 0;
        const to = bj === endBi ? endIi : blk.insts.length;
        for (let ij = from; ij < to; ij++) {
          const ins = blk.insts[ij];
          if (ins.op === "call" || ins.op === "int" || ins.op === "ret" || ins.op === "retf" || ins.op === "iret" ||
              isMovDs(ins) || ins.op === "lds" || (ins.op === "pop" && ins.operands[0]?.kind === "sreg" && ins.operands[0].reg === "ds")) {
            valid = false; break;
          }
          for (const op of ins.operands) {
            if (op.kind === "mem" && !op.base && !op.index && (!op.seg || op.seg === "ds")) {
              valid = false; break;
            }
          }
          if (!valid) break;
          if ((ins.op === "jmp" || ins.op === "jcc" || ins.op === "loop" || ins.op === "loopz" || ins.op === "loopnz" || ins.op === "jcxz") &&
              ins.operands[0]?.kind === "label") {
            const tgt = blockIdxByLabel.get(ins.operands[0].label);
            if (tgt === undefined || tgt < bi || tgt > endBi || (tgt === bi && ii > 0)) {
              valid = false; break;
            }
          }
        }
      }
      // Verify no block outside [bi .. endBi] branches into (bi .. endBi].
      if (valid && endBi > bi) {
        for (let bk = 0; bk < blocks.length && valid; bk++) {
          if (bk >= bi && bk <= endBi) continue;
          for (const ins of blocks[bk].insts) {
            if (ins.operands[0]?.kind === "label") {
              const tgt = blockIdxByLabel.get(ins.operands[0].label);
              if (tgt !== undefined && tgt > bi && tgt <= endBi) { valid = false; break; }
            }
          }
        }
      }
      if (valid) {
        result.add(enter);
        result.add(blocks[endBi].insts[endIi]);
      }
    }
  }
  return result;
}
