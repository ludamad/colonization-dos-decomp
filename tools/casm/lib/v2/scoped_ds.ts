// Physical MIR verifier for temporary DS borrowing:
//  1. Single-scalar straight-line `push ds; lds base, [pair]; <1 op>; pop ds`
//  2. Balanced single-entry / single-exit `push ds; ...; pop ds` regions
//     (allowing `lds`, `mov ds`, `push es; pop ds`, string ops, and loops)
//  3. Closed Borland DS-borrow regions starting at `mov ds, src` or `lds`
//     and ending on every reachable exit path at `mov reg, imm_dgroup; mov ds, reg`
// All checks operate purely on physical MIR and CFG reachability.
import type { MirBlock, MirInst } from "./ir.ts";

export function scopedDsInstructions(blocks: readonly MirBlock[],
  reject: (message: string, inst: MirInst) => never): ReadonlySet<MirInst> {
  const result = new Set<MirInst>();
  const isDsStack = (inst: MirInst | undefined, op: "push" | "pop") =>
    inst?.op === op && inst.operands.length === 1 &&
    inst.operands[0].kind === "sreg" && inst.operands[0].reg === "ds";
  const isEsPush = (inst: MirInst | undefined) =>
    inst?.op === "push" && inst.operands.length === 1 &&
    inst.operands[0].kind === "sreg" && inst.operands[0].reg === "es";
  const isEsPop = (inst: MirInst | undefined) =>
    inst?.op === "pop" && inst.operands.length === 1 &&
    inst.operands[0].kind === "sreg" && inst.operands[0].reg === "es";
  const isMovDs = (inst: MirInst | undefined): boolean =>
    !!inst && inst.op === "mov" && inst.operands.length === 2 &&
    inst.operands[0].kind === "sreg" && inst.operands[0].reg === "ds";
  const isRestoreMovDs = (block: MirBlock, idx: number): boolean => {
    const inst = block.insts[idx];
    if (!inst || !isMovDs(inst) || inst.operands[1].kind !== "reg16") return false;
    const prev = block.insts[idx - 1];
    return !!prev && prev.op === "mov" && prev.operands.length === 2 &&
      prev.operands[0].kind === "reg16" && prev.operands[0].reg === inst.operands[1].reg &&
      prev.operands[1].kind === "imm" && prev.operands[1].value > 0;
  };
  const hasDirectDsGlobal = (ins: MirInst): boolean =>
    !ins.explicitDsAccess &&
    ins.operands.some(op => op.kind === "mem" && !op.base && !op.index && (!op.seg || op.seg === "ds"));
  const blockIdxByLabel = new Map(blocks.map((b, idx) => [b.label, idx]));

  // 1. Straight-line 4-instruction `push ds; lds; <scalar>; pop ds`.
  for (const block of blocks) for (const [i, load] of block.insts.entries()) {
    if (load.op !== "lds") continue;
    const save = block.insts[i - 1], access = block.insts[i + 1], restore = block.insts[i + 2];
    const [base, pair] = load.operands;
    if (!isDsStack(save, "push") || !isDsStack(restore, "pop") ||
        load.operands.length !== 2 || base?.kind !== "reg16" ||
        !["bx", "si", "di"].includes(base.reg) || pair?.kind !== "mem" ||
        pair.width !== 2 || pair.index || pair.dispLabel ||
        (pair.base === "bp" ? (pair.seg !== undefined && pair.seg !== "ss") :
          (pair.base !== undefined || (pair.seg !== undefined && pair.seg !== "ds") ||
           pair.disp < 0 || pair.disp > 65532))) continue;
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
          o.kind === "reg16" && ["bp", "sp"].includes(o.reg))) continue;
    for (const inst of [save!, load, access, restore!]) {
      if (result.has(inst)) reject("overlapping LDS scopes", load);
      result.add(inst);
    }
  }

  // 2. Balanced single-entry / single-exit `push ds; ...; pop ds` multi-block regions.
  for (let bi = 0; bi < blocks.length; bi++) {
    const startBlock = blocks[bi];
    for (let ii = 0; ii < startBlock.insts.length; ii++) {
      const save = startBlock.insts[ii];
      if (!isDsStack(save, "push") || result.has(save)) continue;
      // Find matching closing `pop ds` (ignoring `push es; pop ds` segment transfer).
      let endBi = -1, endIi = -1;
      for (let bj = bi; bj < blocks.length && endBi < 0; bj++) {
        const blk = blocks[bj];
        const from = bj === bi ? ii + 1 : 0;
        for (let ij = from; ij < blk.insts.length; ij++) {
          if (isDsStack(blk.insts[ij], "pop") && !(ij > 0 && isEsPush(blk.insts[ij - 1]))) {
            endBi = bj; endIi = ij; break;
          }
        }
      }
      if (endBi < 0) continue;
      // A 4-instruction `push ds; lds base, [valid-pair]; <single non-string op>; pop ds`
      // that failed section 1 has an invalid scalar access (e.g. wrong base reg).
      if (endBi === bi && endIi === ii + 3 && startBlock.insts[ii + 1]?.op === "lds") {
        const lds = startBlock.insts[ii + 1];
        const [base, pair] = lds.operands;
        const pairOk = lds.operands.length === 2 && base?.kind === "reg16" &&
          ["bx", "si", "di"].includes(base.reg) && pair?.kind === "mem" &&
          pair.width === 2 && !pair.index && !pair.dispLabel &&
          (pair.base === "bp" ? (pair.seg === undefined || pair.seg === "ss") :
            (pair.base === undefined && (pair.seg === undefined || pair.seg === "ds") &&
             pair.disp >= 0 && pair.disp <= 65532));
        if (!pairOk) continue;
        const mid = startBlock.insts[ii + 2];
        const isStringOp = mid && ["movsb", "movsw", "lodsb", "lodsw", "stosb", "stosw", "scasb", "scasw", "cmpsb", "cmpsw", "outsb", "outsw", "insb", "insw"].includes(mid.op);
        if (!isStringOp) reject("LDS scope requires exactly one scalar access", lds);
      }
      let valid = true;
      let sawDsWrite = false;
      let hasInternalBranch = false;
      const dsWrites: MirInst[] = [];
      for (let bj = bi; bj <= endBi && valid; bj++) {
        const blk = blocks[bj];
        const from = bj === bi ? ii + 1 : 0;
        const to = bj === endBi ? endIi : blk.insts.length;
        for (let ij = from; ij < to; ij++) {
          const ins = blk.insts[ij];
          if (ins.op === "call" || ins.op === "int" || ins.op === "ret" || ins.op === "retf" || ins.op === "iret" ||
              (isDsStack(ins, "push") && !isEsPop(blk.insts[ij + 1]))) {
            valid = false; break;
          }
          if (isDsStack(ins, "pop")) {
            if (ij > 0 && isEsPush(blk.insts[ij - 1])) {
              sawDsWrite = true;
              dsWrites.push(ins);
            } else {
              valid = false; break;
            }
          }
          if (ins.op === "lds" || isMovDs(ins)) {
            sawDsWrite = true;
            dsWrites.push(ins);
          }
          if (sawDsWrite && hasDirectDsGlobal(ins)) {
            valid = false; break;
          }
          if ((ins.op === "jmp" || ins.op === "jcc" || ins.op === "loop" || ins.op === "loopz" || ins.op === "loopnz" || ins.op === "jcxz") &&
              ins.operands[0]?.kind === "label") {
            const tgt = blockIdxByLabel.get(ins.operands[0].label);
            if (tgt === undefined || tgt < bi || tgt > endBi || (tgt === bi && ii > 0)) {
              valid = false; break;
            }
            hasInternalBranch = true;
          }
        }
      }
      if (valid && endBi > bi) {
        if (!hasInternalBranch) valid = false;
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
      if (valid && sawDsWrite) {
        result.add(save);
        result.add(blocks[endBi].insts[endIi]);
        for (const w of dsWrites) result.add(w);
      }
    }
  }

  // 3. Closed Borland DS-borrow regions: `mov ds, src` or `lds reg, [mem]`
  //    followed by pure non-global instructions/loops/lds-chaining and restored
  //    on every reachable exit path via `mov reg, imm_dgroup; mov ds, reg`.
  const isUncondJmp = (ins: MirInst) => ins.op === "jmp";
  const isBranch = (ins: MirInst) =>
    ins.op === "jmp" || ins.op === "jcc" || ins.op === "loop" || ins.op === "loopz" || ins.op === "loopnz" || ins.op === "jcxz";

  for (let bi = 0; bi < blocks.length; bi++) {
    const startBlock = blocks[bi];
    for (let ii = 0; ii < startBlock.insts.length; ii++) {
      const enter = startBlock.insts[ii];
      const isEnter = (isMovDs(enter) && !isRestoreMovDs(startBlock, ii)) || enter.op === "lds";
      if (!isEnter || result.has(enter)) continue;
      // Forward CFG walk from (bi, ii + 1), stopping along each path at `isRestoreMovDs`.
      const visitedBlocks = new Set<number>();
      const queue: { bIdx: number; startInst: number }[] = [{ bIdx: bi, startInst: ii + 1 }];
      const restores = new Set<MirInst>();
      const interiorWrites = new Set<MirInst>();
      let valid = true;
      let startedOnce = false;
      while (queue.length && valid) {
        const { bIdx, startInst } = queue.shift()!;
        if (bIdx === bi && startInst === ii + 1) {
          if (startedOnce) continue;
          startedOnce = true;
        } else {
          if (visitedBlocks.has(bIdx)) continue;
          visitedBlocks.add(bIdx);
        }
        const blk = blocks[bIdx];
        let terminated = false;
        let restoredHere = false;
        for (let ij = startInst; ij < blk.insts.length; ij++) {
          const ins = blk.insts[ij];
          if (isRestoreMovDs(blk, ij)) {
            restores.add(ins);
            restoredHere = true;
            break;
          }
          if (ins.op === "call" || ins.op === "int" || ins.op === "ret" || ins.op === "retf" || ins.op === "iret" ||
              (isDsStack(ins, "push") && !isEsPop(blk.insts[ij + 1])) || isDsStack(ins, "pop")) {
            valid = false; break;
          }
          if (hasDirectDsGlobal(ins)) {
            valid = false; break;
          }
          if (ins.op === "lds" || isMovDs(ins)) {
            interiorWrites.add(ins);
          }
          if (isBranch(ins)) {
            if (ins.operands[0]?.kind !== "label") { valid = false; break; }
            const tgt = blockIdxByLabel.get(ins.operands[0].label);
            if (tgt === undefined || (tgt === bi && ii > 0)) { valid = false; break; }
            queue.push({ bIdx: tgt, startInst: 0 });
            if (isUncondJmp(ins)) { terminated = true; break; }
          }
        }
        if (!valid) break;
        if (!restoredHere && !terminated) {
          if (bIdx + 1 >= blocks.length) { valid = false; break; }
          queue.push({ bIdx: bIdx + 1, startInst: 0 });
        }
      }
      // Verify no block outside the borrow region jumps into an interior visited block
      // unless every path from that entry block to `isRestoreMovDs` is DS-agnostic
      // (no DS-relative memory accesses and no interior DS writes).
      if (valid && restores.size > 0 && visitedBlocks.size > 0) {
        const usesDsRelativeMem = (ins: MirInst): boolean =>
          ["movsb", "movsw", "lodsb", "lodsw", "cmpsb", "cmpsw", "outsb", "outsw"].includes(ins.op) ||
          ins.operands.some(op => op.kind === "mem" && (!op.seg ? op.base !== "bp" : op.seg === "ds"));
        const isDsAgnosticTail = (entryBlk: number): boolean => {
          const seen = new Set<number>();
          const q = [entryBlk];
          while (q.length) {
            const cur = q.shift()!;
            if (seen.has(cur)) continue;
            seen.add(cur);
            const blk = blocks[cur];
            let stopped = false;
            for (let ij = 0; ij < blk.insts.length; ij++) {
              const ins = blk.insts[ij];
              if (isRestoreMovDs(blk, ij)) { stopped = true; break; }
              if (ins.op === "lds" || isMovDs(ins) || usesDsRelativeMem(ins)) return false;
              if (isBranch(ins)) {
                if (ins.operands[0]?.kind !== "label") return false;
                const t = blockIdxByLabel.get(ins.operands[0].label);
                if (t === undefined) return false;
                q.push(t);
                if (isUncondJmp(ins)) { stopped = true; break; }
              }
            }
            if (!stopped) {
              if (cur + 1 >= blocks.length) return false;
              q.push(cur + 1);
            }
          }
          return true;
        };
        for (let bk = 0; bk < blocks.length && valid; bk++) {
          if (bk === bi || visitedBlocks.has(bk)) continue;
          for (const ins of blocks[bk].insts) {
            if (ins.operands[0]?.kind === "label") {
              const tgt = blockIdxByLabel.get(ins.operands[0].label);
              if (tgt !== undefined && visitedBlocks.has(tgt) && !isDsAgnosticTail(tgt)) {
                valid = false; break;
              }
            }
          }
        }
      }
      if (valid && restores.size > 0) {
        result.add(enter);
        for (const w of interiorWrites) result.add(w);
        for (const r of restores) result.add(r);
      }
    }
  }

  // Reject any remaining uncovered `lds`.
  for (const block of blocks) for (const inst of block.insts) {
    if (inst.op === "lds" && !result.has(inst)) {
      reject("LDS requires a scoped saved DS or verified DS-borrow region", inst);
    }
  }
  return result;
}
