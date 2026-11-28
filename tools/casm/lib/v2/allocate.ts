import { stackParameterOffset } from "../call-layout.ts";
import { frameContract, type Reg16 } from "../segmented-ir.ts";
import { failV2 } from "./diagnostics.ts";
import type { HintTable } from "./hints.ts";
import {
  typeWidthBytes,
  type AllocatedLirFunction, type BlockId, type GeneralReg, type HirVarId,
  type LirFunction, type LirInst, type LirTerm, type LirVal, type PhysicalLoc,
  type VReg,
} from "./ir.ts";
import {
  addressTakenVars, callArgumentFolds, deferredCalleeRegSetupStart, indexedAddressAdds, instEffects, isDecChainAlu, preservesLegacyLirEncoding, isOrZeroWideAlu, isLowFirstWideAlu,
  rtlCallArgSlices, sameValue, termUses, valueUses, type Effects,
} from "./lir.ts";
import { isReg16, isReg8, lanesOfReg, REG16_LOW8, regsOverlap, type RegLane } from "./x86_table.ts";

const varKey = (id: HirVarId) => "v:" + id;
const tempKey = (id: VReg) => "t:" + id;
function key(val: LirVal): string | undefined {
  return val.kind === "var" ? varKey(val.varId) : val.kind === "vreg" ? tempKey(val.id) : undefined;
}

function successors(term: LirTerm): readonly BlockId[] {
  switch (term.kind) {
    case "jump": return [term.target];
    case "branch-cmp": case "branch-test": return [term.trueTarget, term.falseTarget];
    case "switch-table": return [...term.caseTargets, term.defaultTarget];
    case "return": return [];
  }
}

function addValues(live: Set<string>, values: readonly LirVal[]): void {
  for (const value of values) {
    const k = key(value);
    if (k !== undefined) live.add(k);
  }
}

function transfer(live: Set<string>, effects: Effects): void {
  for (const value of effects.defs) {
    const k = key(value);
    if (k !== undefined) live.delete(k);
  }
  addValues(live, effects.uses);
}

function sameSet(a: ReadonlySet<string>, b: ReadonlySet<string>): boolean {
  return a.size === b.size && [...a].every(k => b.has(k));
}

function analyze(
  lir: LirFunction,
  hints: HintTable,
  externalFrame?: {
    readonly localBytes: number;
    readonly pinnedLocals?: ReadonlyMap<string, { readonly bpOffset: number; readonly width: 1 | 2; readonly bytes?: number }>;
  },
) {
  const rtlPlans = rtlCallArgSlices(lir, hints);
  const callArgFolds = preservesLegacyLirEncoding(lir) ? new Map() : callArgumentFolds(lir);
  const foldedCallArgInsts = new Set<LirInst>();
  const allTempUses = valueUses(lir);
  for (const [call, folds] of callArgFolds) {
    if (rtlPlans.has(call)) continue;
    for (const f of folds) {
      const ids = [f.origin.nodeId, "hintNodeId" in f ? f.hintNodeId : undefined];
      if (ids.some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad" || h.key === "loc"))) continue;
      foldedCallArgInsts.add(f);
    }
  }
  const liveIn = new Map<BlockId, Set<string>>();
  const liveOut = new Map<BlockId, Set<string>>();
  const effects = new Map<BlockId, Effects[]>();
  const foldedBranchLoads = new Set<VReg>();
  const effTermUses = (term: LirTerm): readonly LirVal[] =>
    foldedBranchLoads.size === 0 ? termUses(term) : termUses(term).filter(u => !(u.kind === "vreg" && foldedBranchLoads.has(u.id)));
  const execSteps = new Map<BlockId, { origIndex: number; eff: Effects; isCall: boolean; atomicMultiDef: boolean }[]>();
  const tempWidths = new Map<VReg, 1 | 2>();
  const tempUses = new Map<VReg, number>();
  const usedAsPtrBase = new Set<string>();
  const weights = new Map<string, number>();
  const preferences = new Map<string, Map<GeneralReg, number>>();
  const order = new Map(lir.blockOrder.map((id, i) => [id, i]));
  const loopDepth = lir.blockOrder.map(() => 0);
  // Count each distinct backedge interval in physical block order.
  for (const [i, id] of lir.blockOrder.entries()) {
    for (const target of new Set(successors(lir.blocks.get(id)!.term))) {
      const start = order.get(target)!;
      if (start <= i)
        for (let j = start; j <= i; j++) loopDepth[j]++;
    }
  }
  function weight(value: LirVal, cost: number): void {
    const k = key(value);
    if (k !== undefined) weights.set(k, (weights.get(k) ?? 0) + cost);
  }
  function prefer(value: LirVal | undefined, reg: GeneralReg, cost: number): void {
    const k = value && key(value);
    if (k === undefined) return;
    let prefs = preferences.get(k);
    if (!prefs) preferences.set(k, prefs = new Map());
    prefs.set(reg, (prefs.get(reg) ?? 0) + cost);
  }
  function note(value: LirVal): void {
    if (value.kind === "vreg") tempWidths.set(value.id, value.width);
  }

  function noteUse(value: LirVal, cost: number): void {
    note(value);
    weight(value, cost);
    if (value.kind === "vreg") tempUses.set(value.id, (tempUses.get(value.id) ?? 0) + 1);
  }

  for (const id of lir.blockOrder) {
    const block = lir.blocks.get(id)!;
    liveIn.set(id, new Set());
    liveOut.set(id, new Set());
    const cost = loopDepth[order.get(id)!] > 0 ? 10 : 1;
    effects.set(id, block.insts.map(inst => {
      const e = instEffects(inst);
      e.uses.forEach(value => noteUse(value, cost));
      e.defs.forEach(note);
      if (inst.kind === "load-ind" || inst.kind === "store-ind" || inst.kind === "load-far" || inst.kind === "store-far") {
        const base = inst.kind === "load-ind" || inst.kind === "store-ind" ? inst.addr : inst.off;
        const k = key(base);
        if (k !== undefined) usedAsPtrBase.add(k);
        for (const reg of ["bx", "si", "di"] as const) prefer(base, reg, cost);
      }
      // The explicit ES offset is an address, just like an ordinary near
      // pointer. Prefer an 8086 effective-address register for it instead
      // of materializing a second copy immediately before access.
      if (inst.kind === "intrinsic" && (inst.name.startsWith("dos_es_load") || inst.name.startsWith("dos_es_store"))) {
        let base = inst.args[0];
        const prev = block.insts[block.insts.indexOf(inst) - 1];
        // If this is a displacement expression, prefer the underlying
        // base, not its transient sum: selection can omit that sum and
        // should not force a callee-saved temporary solely for it.
        if (prev?.kind === "alu" && prev.op === "+" && sameValue(prev.dst, base)) {
          if (prev.right.kind === "imm") base = prev.left;
          else if (prev.left.kind === "imm") base = prev.right;
        }
        const k = key(base);
        if (k !== undefined) usedAsPtrBase.add(k);
        for (const reg of ["bx", "si", "di"] as const) prefer(base, reg, cost);
      }
      // A two-word far load uses BX for its address and DX:AX for data.
      // Keep the segment word away from the preferred result registers.
      if (inst.kind === "load-far" && inst.width === 2) {
        const idx = block.insts.indexOf(inst), following = block.insts[idx + 1];
        if (following?.kind === "load-far" && following.segKeyId === inst.segKeyId &&
            following.disp === inst.disp + 2 && following.width === 2) {
          prefer(inst.seg, "cx", 2 * cost);
          prefer(inst.dst, "ax", 2 * cost);
          prefer(following.dst, "dx", 2 * cost);
        }
      }
      if (inst.kind === "mul-wide" || inst.kind === "sext16to32") {
        prefer(inst.dstLo, "ax", 2 * cost);
        prefer(inst.dstHi, "dx", 2 * cost);
      }
      if (!preservesLegacyLirEncoding(lir) && inst.kind === "mov" && inst.dst.kind === "var" && inst.src.kind === "vreg") {
        const dstVarId = inst.dst.varId;
        const dv = lir.vars.find(v => v.id === dstVarId);
        const lh = dv ? hints.peek("allocate", dv.declNodeId, "loc") : undefined;
        if (lh && lh !== "stack" && isReg16(lh) && inst.src.width === 2) prefer(inst.src, lh, 4 * cost);
      }
      if (!preservesLegacyLirEncoding(lir) && inst.kind === "mul" && inst.hintNodeId !== undefined &&
          inst.left.kind === "vreg" && allTempUses.get(inst.left.id) === 1) {
        const lh = hints.peek("allocate", inst.hintNodeId, "loc");
        if (lh && lh !== "stack" && isReg16(lh)) prefer(inst.left, lh, 40 * cost);
      }
      if (inst.kind === "shift-pair" && inst.count >= 8 && inst.count < 16) {
        prefer(inst.dstLo, "ax", 2 * cost);
        prefer(inst.dstHi, "dx", 2 * cost);
      }
      if (inst.kind === "alu" && isDecChainAlu(inst)) {
        prefer(inst.left, "ax", 2 * cost);
        prefer(inst.dst, "ax", 2 * cost);
      }
      if (inst.kind === "alu" && isOrZeroWideAlu(inst)) {
        const lowFirst = isLowFirstWideAlu(inst);
        const i = block.insts.indexOf(inst);
        const [lo, hi] = block.insts.slice(Math.max(0, i - 2), i);
        const farPair = !preservesLegacyLirEncoding(lir) && lo?.kind === "load-far" && hi?.kind === "load-far" &&
          lo.width === 2 && hi.width === 2 && hi.disp === lo.disp + 2 &&
          (sameValue(inst.left, lo.dst) && sameValue(inst.right, hi.dst) ||
           sameValue(inst.right, lo.dst) && sameValue(inst.left, hi.dst));
        const leftVar = inst.left.kind === "var" ? inst.left.varId : undefined;
        const rightVar = inst.right.kind === "var" ? inst.right.varId : undefined;
        const framePair = !preservesLegacyLirEncoding(lir) &&
          leftVar !== undefined && rightVar !== undefined &&
          !!lir.wideVars && [...lir.wideVars.values()].some(p => {
            if (!((p.loVarId === leftVar && p.hiVarId === rightVar) ||
                  (p.hiVarId === leftVar && p.loVarId === rightVar))) return false;
            const wh = hints.peek("allocate", p.declNodeId, "wide");
            if (wh === "stack") return true;
            if (wh) return false;
            const lv = lir.vars.find(v => v.id === p.loVarId);
            return !!lv && !lv.isParam && !!externalFrame?.pinnedLocals?.has(lv.name);
          });
        // The fused memory OR need not keep the low word in AX. Prefer AX
        // for the combined result regardless of the chosen read order.
        prefer(inst.dst, farPair || framePair || lowFirst ? "ax" : "dx", 2 * cost);
        prefer(inst.left, lowFirst ? "ax" : "dx", 2 * cost);
        prefer(inst.right, lowFirst ? "dx" : "ax", 2 * cost);
      }
      return e;
    }));
    const blockEffects = effects.get(id)!;
    const indexOfInst = new Map<LirInst, number>(block.insts.map((inst, idx) => [inst, idx]));
    const blockSliceSet = new Set<LirInst>();
    for (const inst of block.insts) {
      const plan = rtlPlans.get(inst);
      if (plan) for (const s of plan.sliceSet) blockSliceSet.add(s);
    }
    const deferredCalleeByStart = new Map<number, number>();
    if (!preservesLegacyLirEncoding(lir)) {
      const excluded = new Set<LirInst>([...blockSliceSet, ...foldedCallArgInsts]);
      for (let ci = 0; ci < block.insts.length; ci++) {
        const c = block.insts[ci];
        if (c.kind !== "call") continue;
        const st = deferredCalleeRegSetupStart(lir, block, ci, excluded, allTempUses, rtlPlans.get(c)?.sliceSet, hints);
        if (st < ci) deferredCalleeByStart.set(st, ci);
      }
    }
    const steps: { origIndex: number; eff: Effects; isCall: boolean; atomicMultiDef: boolean }[] = [];
    const pushRtlSliceSteps = (slice: { argIndex: number; insts: readonly LirInst[] }, callInst: Extract<LirInst, { kind: "call" }>) => {
      for (let siIdx = 0; siIdx < slice.insts.length; siIdx++) {
        const sinst = slice.insts[siIdx];
        const nextSinst = slice.insts[siIdx + 1];
        if (!preservesLegacyLirEncoding(lir) && sinst.kind === "load-global" && !sinst.volatile &&
            sinst.width === 2 && nextSinst?.kind === "call" &&
            callArgFolds.get(nextSinst)?.includes(sinst)) {
          continue;
        }
        const si = indexOfInst.get(sinst)!;
        const isNestedCall = !preservesLegacyLirEncoding(lir) && sinst.kind === "call";
        const satomic = isNestedCall || sinst.kind === "mul-wide" || sinst.kind === "shift-pair" || sinst.kind === "sext16to32";
        let seff = blockEffects[si];
        if (isNestedCall) {
          const folds = callArgFolds.get(sinst);
          if (folds && folds.length) {
            const foldedInSlice = new Set<VReg>();
            for (const f of folds) {
              if (f.kind === "load-global" && slice.insts.includes(f) && f.dst.kind === "vreg") {
                foldedInSlice.add(f.dst.id);
              }
            }
            if (foldedInSlice.size) {
              seff = {
                uses: seff.uses.filter(u => !(u.kind === "vreg" && foldedInSlice.has(u.id))),
                defs: seff.defs,
              };
            }
          }
        }
        steps.push({ origIndex: si, eff: seff, isCall: isNestedCall, atomicMultiDef: satomic });
      }
      steps.push({ origIndex: -1, eff: { uses: [callInst.args[slice.argIndex]], defs: [] }, isCall: false, atomicMultiDef: false });
    };
    for (let i = 0; i < block.insts.length; i++) {
      const inst = block.insts[i];
      if (blockSliceSet.has(inst) || foldedCallArgInsts.has(inst)) continue;
      if (deferredCalleeByStart.has(i)) {
        const ci = deferredCalleeByStart.get(i)!;
        const callInst = block.insts[ci] as Extract<LirInst, { kind: "call" }>;
        const regCount = callInst.callLayout.registers.length;
        const regArgs = callInst.args.slice(0, regCount);
        const callRtlPlan = rtlPlans.get(callInst);
        if (callRtlPlan) {
          for (const slice of callRtlPlan.argSlices) pushRtlSliceSteps(slice, callInst);
        } else {
          const foldedInside = new Set<VReg>();
          for (let k = i; k < ci; k++) {
            const cur = block.insts[k];
            if (foldedCallArgInsts.has(cur) && cur.kind === "load-global" && cur.dst.kind === "vreg") {
              foldedInside.add(cur.dst.id);
            }
          }
          const stackArgs = callInst.args.slice(regCount).filter(a => !(a.kind === "vreg" && foldedInside.has(a.id)));
          steps.push({ origIndex: -1, eff: { uses: stackArgs, defs: [] }, isCall: false, atomicMultiDef: false });
        }
        for (let k = i; k < ci; k++) {
          const cur = block.insts[k], nxt = block.insts[k + 1];
          if (foldedCallArgInsts.has(cur) || blockSliceSet.has(cur)) continue;
          if (k + 1 < ci && cur.kind === "alu" && cur.op === "+" && cur.dst.kind === "vreg" &&
              ((cur.left.kind === "imm") !== (cur.right.kind === "imm")) &&
              nxt.kind === "intrinsic" && nxt.name === "dos_es_load16" &&
              sameValue(cur.dst, nxt.args[0]) && allTempUses.get(cur.dst.id) === 1 &&
              ![cur.origin.nodeId, cur.hintNodeId, nxt.origin.nodeId].some(n => n !== undefined && hints.listForNode(n).length)) {
            const baseVal = cur.left.kind === "imm" ? cur.right : cur.left;
            const nxtEff = blockEffects[k + 1];
            steps.push({ origIndex: k + 1, eff: { uses: [baseVal, ...nxtEff.uses.slice(1)], defs: nxtEff.defs }, isCall: false, atomicMultiDef: false });
            k++;
            continue;
          }
          const isAtomic = cur.kind === "mul-wide" || cur.kind === "shift-pair" || cur.kind === "sext16to32";
          steps.push({ origIndex: k, eff: blockEffects[k], isCall: false, atomicMultiDef: isAtomic });
        }
        steps.push({ origIndex: ci, eff: { uses: regArgs, defs: blockEffects[ci].defs }, isCall: true, atomicMultiDef: true });
        i = ci;
        continue;
      }
      // Match select.ts's 32-bit global RMW fold (`add/sub [lo], rLo; adc/sbb [hi], rHi`)
      // so the four eliminated temporary vregs do not inflate register pressure into
      // dead callee-saved pushes or spill slots.
      if (!preservesLegacyLirEncoding(lir) && i + 4 < block.insts.length) {
        const [ldLo, ldHi, pair, stLo, stHi] = block.insts.slice(i, i + 5);
        const noHint = (x: LirInst) => ![x.origin.nodeId, "hintNodeId" in x ? x.hintNodeId : undefined]
          .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"));
        const singleTemp = (def: LirVal, use: LirVal) =>
          def.kind === "vreg" && sameValue(def, use) && allTempUses.get(def.id) === 1;
        if (ldLo.kind === "load-global" && ldHi.kind === "load-global" &&
            !ldLo.volatile && !ldHi.volatile && ldLo.width === 2 && ldHi.width === 2 &&
            pair.kind === "alu-pair" && (pair.op === "add" || pair.op === "sub") &&
            stLo.kind === "store-global" && stHi.kind === "store-global" &&
            !stLo.volatile && !stHi.volatile && stLo.width === 2 && stHi.width === 2 &&
            ldLo.address === stLo.address && ldHi.address === stHi.address &&
            singleTemp(ldLo.dst, pair.leftLo) && singleTemp(ldHi.dst, pair.leftHi) &&
            singleTemp(pair.dstLo, stLo.src) && singleTemp(pair.dstHi, stHi.src) &&
            [ldLo, ldHi, pair, stLo, stHi].every(x => !blockSliceSet.has(x) && noHint(x))) {
          steps.push({ origIndex: i + 4, eff: { uses: [pair.rightLo, pair.rightHi], defs: [] }, isCall: false, atomicMultiDef: false });
          i += 4;
          continue;
        }
        if (ldLo.kind === "load-ind" && ldHi.kind === "load-ind" &&
            !ldLo.volatile && !ldHi.volatile && ldLo.width === 2 && ldHi.width === 2 &&
            sameValue(ldLo.addr, ldHi.addr) && ldHi.disp === ldLo.disp + 2 &&
            pair.kind === "alu-pair" && (pair.op === "add" || pair.op === "sub") &&
            stLo.kind === "store-ind" && stHi.kind === "store-ind" &&
            !stLo.volatile && !stHi.volatile && stLo.width === 2 && stHi.width === 2 &&
            sameValue(stLo.addr, ldLo.addr) && sameValue(stHi.addr, ldLo.addr) &&
            stLo.disp === ldLo.disp && stHi.disp === ldHi.disp &&
            singleTemp(ldLo.dst, pair.leftLo) && singleTemp(ldHi.dst, pair.leftHi) &&
            singleTemp(pair.dstLo, stLo.src) && singleTemp(pair.dstHi, stHi.src) &&
            [ldLo, ldHi, pair, stLo, stHi].every(x => !blockSliceSet.has(x) && noHint(x))) {
          steps.push({ origIndex: i + 4, eff: { uses: [ldLo.addr, pair.rightLo, pair.rightHi], defs: [] }, isCall: false, atomicMultiDef: false });
          i += 4;
          continue;
        }
      }
      // Match select.ts's 32-bit frame-local in-place RMW fold
      // (`[alu-pair add|sub, mov leftLo, dstLo, mov leftHi, dstHi]` ->
      // `add/sub [bp+disp], rLo; adc/sbb [bp+disp+2], rHi`) so the two
      // eliminated pair result vregs do not cause spurious register spills.
      if (!preservesLegacyLirEncoding(lir) && i + 2 < block.insts.length) {
        const [pair, wbLo, wbHi] = block.insts.slice(i, i + 3);
        const noHint = (x: LirInst) => ![x.origin.nodeId, "hintNodeId" in x ? x.hintNodeId : undefined]
          .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"));
        const singleTemp = (def: LirVal, use: LirVal) =>
          def.kind === "vreg" && sameValue(def, use) && allTempUses.get(def.id) === 1;
        const isFrameSlotVar = (v: LirVal): boolean => {
          if (v.kind !== "var") return false;
          const info = lir.vars.find(lv => lv.id === v.varId);
          if (!info) return false;
          if (externalFrame?.pinnedLocals?.has(info.name)) return true;
          if (info.isParam && !hints.peek("allocate", info.declNodeId, "loc")) return true;
          if (lir.wideVars) {
            for (const p of lir.wideVars.values()) {
              if (p.loVarId === v.varId || p.hiVarId === v.varId) {
                return hints.peek("allocate", p.declNodeId, "wide") === "stack";
              }
            }
          }
          return false;
        };
        const isPinnedWideRegVar = (v: LirVal): boolean => {
          if (v.kind !== "var" || !lir.wideVars) return false;
          for (const p of lir.wideVars.values()) {
            if (p.loVarId === v.varId || p.hiVarId === v.varId) {
              const wh = hints.peek("allocate", p.declNodeId, "wide");
              return !!wh && wh !== "stack" && !wh.startsWith("stack:");
            }
          }
          return false;
        };
        if (pair.kind === "alu-pair" && (pair.op === "add" || pair.op === "sub") &&
            wbLo.kind === "mov" && wbHi.kind === "mov" &&
            singleTemp(pair.dstLo, wbLo.src) && singleTemp(pair.dstHi, wbHi.src) &&
            sameValue(wbLo.dst, pair.leftLo) && sameValue(wbHi.dst, pair.leftHi) &&
            pair.leftLo.kind === "var" && pair.leftHi.kind === "var" &&
            (((isFrameSlotVar(pair.leftLo) || isFrameSlotVar(pair.leftHi)) &&
              !isFrameSlotVar(pair.rightLo) && !isFrameSlotVar(pair.rightHi)) ||
             (isPinnedWideRegVar(pair.leftLo) && isPinnedWideRegVar(pair.leftHi) &&
              pair.rightLo.kind === "var" && pair.rightHi.kind === "var" &&
              !sameValue(pair.leftLo, pair.rightLo) && !sameValue(pair.leftHi, pair.rightLo))) &&
            !sameValue(pair.leftLo, pair.rightHi) &&
            [pair, wbLo, wbHi].every(x => !blockSliceSet.has(x) && noHint(x))) {
          steps.push({
            origIndex: i + 2,
            eff: { uses: [pair.leftLo, pair.leftHi, pair.rightLo, pair.rightHi], defs: [pair.leftLo, pair.leftHi] },
            isCall: false,
            atomicMultiDef: true,
          });
          i += 2;
          continue;
        }
      }
      // Match select.ts's explicit ES displacement fold (`dos_es_load/store(base + imm)`)
      // so the folded address-addition temp does not force a spill when all 6 regs are live.
      if (!preservesLegacyLirEncoding(lir) && i + 1 < block.insts.length) {
        const next = block.insts[i + 1];
        if (inst.kind === "alu" && inst.op === "+" && inst.dst.kind === "vreg" &&
            ((inst.left.kind === "imm") !== (inst.right.kind === "imm")) &&
            next.kind === "intrinsic" &&
            (next.name.startsWith("dos_es_load") || next.name.startsWith("dos_es_store")) &&
            sameValue(inst.dst, next.args[0]) && allTempUses.get(inst.dst.id) === 1 &&
            !blockSliceSet.has(next) &&
            ![inst.origin.nodeId, inst.hintNodeId, next.origin.nodeId].some(n => n !== undefined && hints.listForNode(n).length)) {
          const baseVal = inst.left.kind === "imm" ? inst.right : inst.left;
          const nextEff = blockEffects[i + 1];
          steps.push({
            origIndex: i + 1,
            eff: { uses: [baseVal, ...nextEff.uses.slice(1)], defs: nextEff.defs },
            isCall: false,
            atomicMultiDef: false,
          });
          i += 1;
          continue;
        }
      }
      // Match select.ts's deferred `dos_get_es()` save before a call:
      // stack arguments are pushed before `mov dst, es`, so `dst` does not
      // interfere with stack-argument values that die at the push.
      if (!preservesLegacyLirEncoding(lir) && inst.kind === "intrinsic" && inst.name === "dos_get_es" &&
          inst.dst && !blockSliceSet.has(inst)) {
        const nextIdx = i + 1;
        const nextInst = block.insts[nextIdx];
        if (nextInst?.kind === "call" && !rtlPlans.has(nextInst) && !blockSliceSet.has(nextInst)) {
          const regCount = nextInst.callLayout.registers.length;
          const regArgs = nextInst.args.slice(0, regCount);
          const stackArgs = nextInst.args.slice(regCount);
          if (stackArgs.length > 0 && !regArgs.some(a => sameValue(a, inst.dst!))) {
            steps.push({ origIndex: -1, eff: { uses: stackArgs, defs: [] }, isCall: false, atomicMultiDef: false });
            steps.push({ origIndex: i, eff: blockEffects[i], isCall: false, atomicMultiDef: false });
            steps.push({
              origIndex: nextIdx,
              eff: { uses: regArgs, defs: blockEffects[nextIdx].defs },
              isCall: true,
              atomicMultiDef: true,
            });
            i = nextIdx;
            continue;
          }
        }
      }
      const plan = rtlPlans.get(inst);
      const atomic = inst.kind === "mul-wide" || inst.kind === "shift-pair" || inst.kind === "sext16to32";
      if (plan && inst.kind === "call") {
        for (const slice of plan.argSlices) {
          // A byte-to-word stack argument naturally streams through AX.
          // Use preferences, not a forced assignment: interfering values
          // (including the address base) retain their ordinary constraints.
          const last = slice.insts.at(-1);
          if (!preservesLegacyLirEncoding(lir) && !inst.callLayout.registers.length && last?.kind === "extend" &&
              last.mode !== "trunc" && last.src.width === 1 && last.dst.width === 2) {
            prefer(last.dst, "ax", 8 * cost);
            if (last.src.kind === "vreg") prefer(last.src, "al", 8 * cost);
          }
          pushRtlSliceSteps(slice, inst);
        }
        steps.push({
          origIndex: i,
          eff: { uses: inst.args.slice(0, inst.callLayout.registers.length), defs: blockEffects[i].defs },
          isCall: true,
          atomicMultiDef: true,
        });
      } else {
        let eff = blockEffects[i];
        if (inst.kind === "call" && !preservesLegacyLirEncoding(lir)) {
          const folds = callArgFolds.get(inst);
          if (folds && folds.length) {
            const activeFolds = folds.filter((f: LirInst) => foldedCallArgInsts.has(f));
            if (activeFolds.length) {
              const foldedVregs = new Set<VReg>();
              const extraUses: LirVal[] = [];
              for (const f of activeFolds) {
                if (f.kind === "load-global" && f.dst.kind === "vreg") {
                  foldedVregs.add(f.dst.id);
                } else if (f.kind === "mov" && f.dst.kind === "vreg") {
                  foldedVregs.add(f.dst.id);
                } else if (f.kind === "near-to-far") {
                  if (f.dstLo.kind === "vreg") foldedVregs.add(f.dstLo.id);
                  if (f.dstHi.kind === "vreg") foldedVregs.add(f.dstHi.id);
                  const addrFold = activeFolds.find((a: LirInst) => a.kind === "mov" && sameValue(a.dst, f.src));
                  if (!addrFold) extraUses.push(f.src);
                }
              }
              eff = {
                uses: [...eff.uses.filter(u => !(u.kind === "vreg" && foldedVregs.has(u.id))), ...extraUses],
                defs: eff.defs,
              };
            }
          }
        }
        if (!preservesLegacyLirEncoding(lir) && i + 4 < block.insts.length &&
            inst.kind === "intrinsic" && inst.name === "dos_es_load16") {
          const cLo = inst;
          const [cHi, pair, wbLo, wbHi] = block.insts.slice(i + 1, i + 5);
          if (cHi.kind === "intrinsic" && cHi.name === "dos_es_load16" &&
              pair.kind === "alu-pair" && (pair.op === "add" || pair.op === "sub") &&
              wbLo.kind === "mov" && wbHi.kind === "mov" &&
              cLo.dst?.kind === "vreg" && allTempUses.get(cLo.dst.id) === 1 && sameValue(cLo.dst, pair.rightLo) &&
              cHi.dst?.kind === "vreg" && allTempUses.get(cHi.dst.id) === 1 && sameValue(cHi.dst, pair.rightHi) &&
              pair.dstLo.kind === "vreg" && allTempUses.get(pair.dstLo.id) === 1 && sameValue(pair.dstLo, wbLo.src) &&
              pair.dstHi.kind === "vreg" && allTempUses.get(pair.dstHi.id) === 1 && sameValue(pair.dstHi, wbHi.src) &&
              sameValue(wbLo.dst, pair.leftLo) && sameValue(wbHi.dst, pair.leftHi)) {
            steps.push({
              origIndex: i + 4,
              eff: { uses: [pair.leftLo, pair.leftHi, ...cLo.args, ...cHi.args], defs: [wbLo.dst, wbHi.dst] },
              isCall: false,
              atomicMultiDef: true,
            });
            i += 4;
            continue;
          }
        }
        if (!preservesLegacyLirEncoding(lir) && i + 4 < block.insts.length &&
            inst.kind === "load-far" && inst.width === 2) {
          const ldLo = inst;
          const [ldHi, pair, stLo, stHi] = block.insts.slice(i + 1, i + 5);
          if (ldHi.kind === "load-far" && ldHi.width === 2 &&
              sameValue(ldLo.off, ldHi.off) && sameValue(ldLo.seg, ldHi.seg) && ldHi.disp === ldLo.disp + 2 &&
              pair.kind === "alu-pair" && (pair.op === "add" || pair.op === "sub") &&
              stLo.kind === "store-far" && stHi.kind === "store-far" &&
              stLo.width === 2 && stHi.width === 2 &&
              sameValue(stLo.off, ldLo.off) && sameValue(stHi.off, ldLo.off) &&
              sameValue(stLo.seg, ldLo.seg) && sameValue(stHi.seg, ldLo.seg) &&
              stLo.disp === ldLo.disp && stHi.disp === ldHi.disp &&
              ldLo.dst.kind === "vreg" && allTempUses.get(ldLo.dst.id) === 1 && sameValue(ldLo.dst, pair.leftLo) &&
              ldHi.dst.kind === "vreg" && allTempUses.get(ldHi.dst.id) === 1 && sameValue(ldHi.dst, pair.leftHi) &&
              pair.dstLo.kind === "vreg" && allTempUses.get(pair.dstLo.id) === 1 && sameValue(pair.dstLo, stLo.src) &&
              pair.dstHi.kind === "vreg" && allTempUses.get(pair.dstHi.id) === 1 && sameValue(pair.dstHi, stHi.src)) {
            steps.push({
              origIndex: i + 4,
              eff: { uses: [ldLo.off, ldLo.seg, pair.rightLo, pair.rightHi], defs: [] },
              isCall: false,
              atomicMultiDef: false,
            });
            i += 4;
            continue;
          }
        }
        if (!preservesLegacyLirEncoding(lir) && inst.kind === "shift-pair" && inst.count >= 16 && inst.op !== "shl" &&
            inst.dstHi.kind === "vreg" && (allTempUses.get(inst.dstHi.id) ?? 0) === 0) {
          eff = { uses: [inst.srcHi], defs: [inst.dstLo] };
        }
        if (!preservesLegacyLirEncoding(lir) && i === block.insts.length - 1 &&
            inst.kind === "load-global" && !inst.volatile && inst.dst.kind === "vreg" &&
            allTempUses.get(inst.dst.id) === 1 &&
            !hints.listForNode(inst.origin.nodeId).some(h => h.key === "form" || h.key === "pad" || h.key === "loc") &&
            block.term.kind === "branch-cmp" && sameValue(inst.dst, block.term.left) &&
            block.term.right.kind === "imm" &&
            !(block.term.compareNodeId !== undefined && hints.peek("select", block.term.compareNodeId, "form") === "or") &&
            !(block.term.controlNodeId !== undefined && hints.peek("select", block.term.controlNodeId, "form") === "or")) {
          foldedBranchLoads.add(inst.dst.id);
          continue;
        }
        steps.push({ origIndex: i, eff, isCall: inst.kind === "call", atomicMultiDef: atomic || inst.kind === "call" });
      }
    }
    execSteps.set(id, steps);
    termUses(block.term).forEach(value => noteUse(value, cost));
    if (block.term.kind === "return") {
      prefer(block.term.value, block.term.value?.width === 1 ? "al" : "ax", cost);
      prefer(block.term.valueHi, "dx", cost);
    } else if (block.term.kind === "switch-table") {
      prefer(block.term.value, block.term.value.width === 1 ? "al" : "ax", 2 * cost);
    }
  }

  for (const [access, add] of indexedAddressAdds(lir)) {
    // Stack arrays require LEA rather than treating their storage as a pointer.
    const array = [add.left, add.right].find(v => v.kind === "var" &&
        lir.vars.some(d => d.id === v.varId && d.arrayBytes !== undefined));
    if (array) {
      const index = array === add.left ? add.right : add.left;
      prefer(index, "si", 2);
      prefer(index, "di", 2);
      continue;
    }
    prefer(add.left, "bx", 2);
    prefer(add.right, "si", 2);
    prefer(add.right, "di", 2);
  }
  for (const id of lir.blockOrder) {
    const cost = loopDepth[order.get(id)!] > 0 ? 10 : 1;
    for (const inst of lir.blocks.get(id)!.insts) {
      if (inst.kind !== "call") continue;
      inst.callLayout.registers.forEach((r, i) => {
        const arg = inst.args[i];
        if (arg) prefer(arg, arg.width === 1 ? REG16_LOW8[r as Reg16]! : r as Reg16, cost);
      });
      prefer(inst.dst, inst.dst?.width === 1 ? "al" : "ax", cost);
      prefer(inst.dstHi, "dx", cost);
    }
  }

  // An extension into a pointer base can share BX with its dying byte
  // input. Prefer BL, but let normal lane interference veto the affinity.
  for (const id of lir.blockOrder) {
    const cost = loopDepth[order.get(id)!] > 0 ? 10 : 1;
    for (const inst of lir.blocks.get(id)!.insts) {
      if (inst.kind === "extend" && inst.mode !== "trunc" &&
          inst.src.kind === "vreg" && inst.src.width === 1 && inst.dst.kind === "vreg" &&
          inst.dst.width === 2 && usedAsPtrBase.has(tempKey(inst.dst.id)) &&
          tempUses.get(inst.src.id) === 1)
        prefer(inst.src, "bl", cost);
    }
  }

  // Iterate to a fixed point; loop backedges need not follow the layout order.
  let changed: boolean;
  do {
    changed = false;
    for (let i = lir.blockOrder.length - 1; i >= 0; i--) {
      const id = lir.blockOrder[i];
      const block = lir.blocks.get(id)!;
      const out = new Set<string>();
      for (const target of successors(block.term))
        for (const k of liveIn.get(target)!) out.add(k);
      const before = new Set(out);
      addValues(before, effTermUses(block.term));
      const steps = execSteps.get(id)!;
      for (let j = steps.length - 1; j >= 0; j--) transfer(before, steps[j].eff);
      if (!sameSet(out, liveOut.get(id)!) || !sameSet(before, liveIn.get(id)!)) changed = true;
      liveOut.set(id, out);
      liveIn.set(id, before);
    }
  } while (changed);

  const interference = new Map<string, Set<string>>();
  const liveAcrossCall = new Set<string>();
  function edge(a: string, b: string): void {
    if (a === b) return;
    for (const [from, to] of [[a, b], [b, a]]) {
      let neighbors = interference.get(from);
      if (!neighbors) interference.set(from, neighbors = new Set());
      neighbors.add(to);
    }
  }
  function clique(live: ReadonlySet<string>): void {
    const keys = [...live];
    for (let i = 0; i < keys.length; i++)
      for (let j = i + 1; j < keys.length; j++) edge(keys[i], keys[j]);
  }

  for (const id of lir.blockOrder) {
    const block = lir.blocks.get(id)!;
    const live = new Set(liveOut.get(id)!);
    clique(live);
    addValues(live, effTermUses(block.term));
    clique(live);
    const steps = execSteps.get(id)!;
    for (let i = steps.length - 1; i >= 0; i--) {
      const step = steps[i];
      if (step.isCall) {
        const defs = new Set(step.eff.defs.map(key));
        for (const k of live) if (!defs.has(k)) liveAcrossCall.add(k);
      }
      // Multi-result instructions must have distinct locations even when
      // one result is dead. Keep their inputs intact during pair lowering.
      const defs = step.eff.defs.map(key).filter((k): k is string => k !== undefined);
      clique(new Set(defs));
      if (defs.length > 1 && !step.atomicMultiDef)
        for (const dst of defs)
          for (const src of step.eff.uses) {
            const k = key(src);
            if (k !== undefined) edge(dst, k);
          }
      // A dead definition still writes its location, so it conflicts with
      // every distinct value live immediately after the instruction.
      for (const val of step.eff.defs) {
        const k = key(val);
        if (k !== undefined) for (const other of live) edge(k, other);
      }
      transfer(live, step.eff);
      clique(live);
    }
  }

  // The selector copies every incoming parameter in the prologue, including
  // ones whose initial value is dead. Those writes must not destroy a live
  // incoming value (whether the destination is a register or a spill slot).
  for (const v of lir.vars) {
    if (v.isParam)
      for (const other of liveIn.get(lir.blockOrder[0]) ?? []) edge(varKey(v.id), other);
  }
  for (const { loVarId, hiVarId } of lir.wideVars?.values() ?? [])
    edge(varKey(loVarId), varKey(hiVarId));

  return { liveIn, liveOut, effects, execSteps, interference, liveAcrossCall, usedAsPtrBase, tempWidths, weights, preferences, foldedBranchLoads };
}

function regLoc(reg: GeneralReg): PhysicalLoc {
  return isReg16(reg) ? { kind: "reg16", reg } : { kind: "reg8", reg };
}

function calleeSaved(reg: GeneralReg): reg is "si" | "di" {
  return reg === "si" || reg === "di";
}

export function allocateLir(
  lir: LirFunction,
  hints: HintTable,
  externalFrame?: {
    readonly localBytes: number;
    readonly pinnedLocals?: ReadonlyMap<string, { readonly bpOffset: number; readonly width: 1 | 2; readonly bytes?: number }>;
  },
): AllocatedLirFunction {
  const frameHint = hints.consumeWithSpan("allocate", lir.nodeId, "frame");
  const saveHint = hints.consumeWithSpan("allocate", lir.nodeId, "save");
  const explicitSaves: ("si" | "di")[] | undefined = saveHint
    ? saveHint.value === "none" ? [] : saveHint.value.split(",") as ("si" | "di")[]
    : undefined;
  const { liveIn, liveOut, execSteps, interference, liveAcrossCall, usedAsPtrBase, tempWidths, weights, preferences, foldedBranchLoads } = analyze(lir, hints, externalFrame);
  const paramInLocs = new Map<HirVarId, PhysicalLoc>();
  const varLocs = new Map<HirVarId, PhysicalLoc>();
  const vregLocs = new Map<VReg, PhysicalLoc>();
  const assigned = new Map<string, PhysicalLoc>();
  let localStackBytes = externalFrame?.localBytes ?? 0;
  if (!Number.isSafeInteger(localStackBytes) || localStackBytes < 0 || localStackBytes > 32766)
    throw new Error("invalid external frame size");
  const spillSlots: { bpOffset: number; bytes: number; occupants: string[] }[] = [];

  // Only automatic spills participate in coloring. Declared storage and
  // arrays have stable addresses and must never be borrowed by a temporary.
  function stack(width: 1 | 2, bytes = 2, keys?: readonly string[]): PhysicalLoc {
    const size = Math.ceil(bytes / 2) * 2;
    if (keys) {
      const slot = spillSlots.find(slot => slot.bytes === size &&
        keys.every(k => slot.occupants.every(other => !interference.get(k)?.has(other))));
      if (slot) {
        slot.occupants.push(...keys);
        return { kind: "stack", bpOffset: slot.bpOffset, width };
      }
    }
    localStackBytes += size;
    if (keys) spillSlots.push({ bpOffset: -localStackBytes, bytes: size, occupants: [...keys] });
    return { kind: "stack", bpOffset: -localStackBytes, width };
  }
  const addrTaken = addressTakenVars(lir);
  function pinned(v: typeof lir.vars[number], width: 1 | 2, bytes: number): PhysicalLoc | undefined {
    const slot = (!v.isParam || paramInLocs.get(v.id)?.kind !== "stack") && externalFrame?.pinnedLocals?.get(v.name);
    if (!slot) return undefined;
    if (!Number.isSafeInteger(slot.bpOffset) || slot.width !== width || (slot.bytes !== undefined && bytes > slot.bytes) ||
        slot.bpOffset < -externalFrame!.localBytes || slot.bpOffset + bytes > 0)
      throw new Error(`'${v.name}' does not fit its declared external frame slot`);
    return { kind: "stack", bpOffset: slot.bpOffset, width };
  }
  function widthOf(v: typeof lir.vars[number]): 1 | 2 {
    const width = typeWidthBytes(v.type);
    if (width !== 1 && width !== 2) throw new Error("non-scalar variable in legalized LIR");
    return width;
  }
  function assignVar(id: HirVarId, loc: PhysicalLoc): void {
    varLocs.set(id, loc);
    assigned.set(varKey(id), loc);
  }

  const widePairs = [...(lir.wideVars?.values() ?? [])];
  const wideIds = new Set(widePairs.flatMap(pair => [pair.loVarId, pair.hiVarId]));
  const varsById = new Map(lir.vars.map(v => [v.id, v]));
  for (const { loVarId, hiVarId } of widePairs) {
    const v = varsById.get(loVarId)!;
    if (!v.isParam || v.paramIndex === undefined) continue;
    const bpOffset = stackParameterOffset(lir.callLayout, v.paramIndex);
    if (bpOffset === undefined)
      failV2({ pass: "allocate", code: "ALLOC_LOC_WIDTH", message: "wide parameters require incoming stack slots",
        nodeId: v.declNodeId, span: v.span });
    paramInLocs.set(loVarId, { kind: "stack", bpOffset, width: 2 });
    paramInLocs.set(hiVarId, { kind: "stack", bpOffset: bpOffset + 2, width: 2 });
  }
  for (const v of lir.vars) {
    if (wideIds.has(v.id) || !v.isParam || v.paramIndex === undefined) continue;
    const width = widthOf(v);
    if (v.paramIndex < lir.callLayout.registers.length) {
      const reg = lir.callLayout.registers[v.paramIndex] as Reg16;
      paramInLocs.set(v.id, regLoc(width === 1 ? REG16_LOW8[reg]! : reg));
    } else {
      paramInLocs.set(v.id, { kind: "stack", bpOffset: stackParameterOffset(lir.callLayout, v.paramIndex)!, width });
    }
  }

  function conflicting(k: string, reg: GeneralReg): string | undefined {
    for (const neighbor of interference.get(k) ?? []) {
      const loc = assigned.get(neighbor);
      if (loc && loc.kind !== "stack" && regsOverlap(reg, loc.reg)) return neighbor;
    }
    return undefined;
  }

  function stackPair(loVarId: HirVarId, hiVarId: HirVarId, reusable = false): void {
    const lo = paramInLocs.get(loVarId), hi = paramInLocs.get(hiVarId);
    if (lo?.kind === "stack" && hi?.kind === "stack") {
      assignVar(loVarId, lo);
      assignVar(hiVarId, hi);
    } else {
      const loc = pinned(varsById.get(loVarId)!, 2, 4) ??
        stack(2, 4, reusable ? [varKey(loVarId), varKey(hiVarId)] : undefined);
      if (loc.kind !== "stack") throw new Error("expected stack pair");
      assignVar(loVarId, loc);
      assignVar(hiVarId, { kind: "stack", bpOffset: loc.bpOffset + 2, width: 2 });
    }
  }

  // Reserve explicit wide pairs before any automatic assignment. Register
  // names in the hint are ordered high:low, unlike the stack representation.
  for (const { loVarId, hiVarId, declNodeId } of widePairs) {
    const hint = hints.consumeWithSpan("allocate", declNodeId, "wide");
    const loVar = varsById.get(loVarId)!;
    if (!hint) {
      if (addrTaken.has(loVarId) || pinned(loVar, 2, 4)) stackPair(loVarId, hiVarId);
      continue;
    }
    if (addrTaken.has(loVarId) && hint.value !== "stack") {
      failV2({ pass: "allocate", code: "ALLOC_LOC_WIDTH", nodeId: declNodeId, span: hint.span,
        message: `address-taken local '${loVar.name}' requires stack storage`, alternatives: ["stack"] });
    }
    if (hint.value === "stack") {
      stackPair(loVarId, hiVarId);
      continue;
    }
    if (hint.value === "stack:si" || hint.value === "stack:di") {
      const lo = hint.value.split(":")[1] as "si" | "di";
      const diagnostic = { pass: "allocate" as const, nodeId: declNodeId, span: hint.span };
      const conflict = conflicting(varKey(loVarId), lo);
      if (conflict !== undefined)
        failV2({ ...diagnostic, code: "ALLOC_REG_CONFLICT",
          message: `wide=${hint.value} for '${loVar.name}' overlaps the location of interfering ${conflict}` });
      assignVar(loVarId, regLoc(lo));
      const segSlot = pinned(loVar, 2, 2) ?? stack(2, 2);
      assignVar(hiVarId, segSlot);
      continue;
    }
    const [hi, lo] = hint.value.split(":") as Reg16[];
    const diagnostic = { pass: "allocate" as const, nodeId: declNodeId, span: hint.span };
    const name = loVar.name;
    if ((!calleeSaved(lo) && liveAcrossCall.has(varKey(loVarId))) ||
        (!calleeSaved(hi) && liveAcrossCall.has(varKey(hiVarId))))
      failV2({ ...diagnostic, code: "ALLOC_CLOBBERED_ACROSS_CALL",
        message: `'${name}' is live across a call in caller-saved ${hint.value}`, alternatives: ["si:di", "stack"] });
    for (const [id, reg] of [[loVarId, lo], [hiVarId, hi]] as const) {
      const conflict = conflicting(varKey(id), reg);
      if (conflict !== undefined)
        failV2({ ...diagnostic, code: "ALLOC_REG_CONFLICT",
          message: `wide=${hint.value} for '${name}' overlaps the location of interfering ${conflict}` });
    }
    assignVar(loVarId, regLoc(lo));
    assignVar(hiVarId, regLoc(hi));
  }

  // Reserve scalar explicit locations before considering any preferred register.
  for (const v of lir.vars) {
    if (wideIds.has(v.id)) continue;
    const hint = hints.consumeWithSpan("allocate", v.declNodeId, "loc");
    const mustStack = v.arrayBytes !== undefined || addrTaken.has(v.id);
    if (!hint) {
      const incoming = paramInLocs.get(v.id);
      if (addrTaken.has(v.id) && incoming?.kind === "stack") {
        assignVar(v.id, incoming);
        continue;
      }
      const slot = pinned(v, v.arrayBytes ? 2 : widthOf(v), v.arrayBytes ?? widthOf(v));
      if (slot) assignVar(v.id, slot);
      else if (v.arrayBytes) assignVar(v.id, stack(2, v.arrayBytes));
      else if (addrTaken.has(v.id)) assignVar(v.id, stack(widthOf(v), widthOf(v)));
      continue;
    }
    const k = varKey(v.id), width = widthOf(v), reg = hint.value;
    if (mustStack && reg !== "stack")
      failV2({ pass: "allocate", code: "ALLOC_LOC_WIDTH", nodeId: v.declNodeId, span: hint.span,
        message: `${v.arrayBytes ? "local array" : "address-taken local"} '${v.name}' requires stack storage`, alternatives: ["stack"] });
    if (reg === "stack") {
      const incoming = paramInLocs.get(v.id);
      const stackWidth = v.arrayBytes ? 2 : width;
      assignVar(v.id, incoming?.kind === "stack" ? incoming
        : pinned(v, stackWidth, v.arrayBytes ?? width) ?? stack(stackWidth, v.arrayBytes ?? 2));
      continue;
    }
    const diagnostic = { pass: "allocate" as const, nodeId: v.declNodeId, span: hint.span };
    if ((isReg16(reg) && width !== 2) || (isReg8(reg) && width !== 1))
      failV2({ ...diagnostic, code: "ALLOC_LOC_WIDTH",
        message: `loc=${reg} does not match the width of '${v.name}'`,
        alternatives: width === 1 ? ["al", "bl", "cl", "dl", "stack"] : ["ax", "bx", "cx", "dx", "si", "di", "stack"] });
    if (!calleeSaved(reg) && liveAcrossCall.has(k))
      failV2({ ...diagnostic, code: "ALLOC_CLOBBERED_ACROSS_CALL",
        message: `'${v.name}' is live across a call in caller-saved ${reg}`,
        alternatives: width === 2 ? ["si", "di", "stack"] : ["stack"] });
    const conflict = conflicting(k, reg);
    if (conflict !== undefined)
      failV2({ ...diagnostic, code: "ALLOC_REG_CONFLICT",
        message: `loc=${reg} for '${v.name}' overlaps the location of interfering ${conflict}` });
    assignVar(v.id, regLoc(reg));
  }

  function available(k: string, reg: GeneralReg): boolean {
    return (!calleeSaved(reg) || explicitSaves === undefined || explicitSaves.includes(reg)) &&
      conflicting(k, reg) === undefined;
  }

  // An indexed expression, byte-zext, or global-pointer load can pin its result
  // register without exposing a raw address.
  for (const block of lir.blocks.values()) for (const inst of block.insts) {
    const isScaled = inst.kind === "mul" || (inst.kind === "shift" && inst.origin.nodeId === 0);
    const isPinExpr = !preservesLegacyLirEncoding(lir) &&
      ((inst.kind === "extend" && inst.mode === "zext" && inst.src.width === 1 && inst.dst.width === 2) ||
       (inst.kind === "load-global" && !inst.volatile && inst.width === 2));
    if (!isScaled && !isPinExpr) continue;
    const hintNid = "hintNodeId" in inst && inst.hintNodeId !== undefined ? inst.hintNodeId : (isPinExpr ? inst.origin.nodeId : undefined);
    if (inst.dst.kind !== "vreg" || hintNid === undefined) continue;
    const attached = hints.peekAttachment("allocate", hintNid, "loc");
    if (attached?.targetKind !== "expr" || attached.consumed) continue;
    const hint = hints.consumeWithSpan("allocate", hintNid, "loc")!;
    const k = tempKey(inst.dst.id), r = hint.value;
    if (r === "stack" || !isReg16(r) || inst.dst.width !== 2 ||
        !available(k, r) || !calleeSaved(r) && liveAcrossCall.has(k))
      failV2({ pass: "allocate", code: "ALLOC_REG_CONFLICT", nodeId: hintNid,
        span: hint.span, message: `loc=${r} cannot hold this expression` });
    const loc = regLoc(r);
    vregLocs.set(inst.dst.id, loc);
    assigned.set(k, loc);
  }

  function candidates(k: string, width: 1 | 2, across = liveAcrossCall.has(k)): GeneralReg[] {
    const regs: GeneralReg[] = width === 2
      ? across ? ["si", "di"]
        : usedAsPtrBase.has(k) ? ["bx", "si", "di", "ax", "dx", "cx"]
          : ["ax", "dx", "cx", "bx", "si", "di"]
      : across ? [] : ["al", "dl", "cl", "bl"];
    const prefs = preferences.get(k);
    return regs.sort((a, b) => (prefs?.get(b) ?? 0) - (prefs?.get(a) ?? 0));
  }

  function choose(k: string, width: 1 | 2): PhysicalLoc {
    const reg = candidates(k, width).find(r => available(k, r));
    return reg === undefined ? stack(width, 2, [k]) : regLoc(reg);
  }

  // ABI stack parameters already have storage. Incoming register parameters
  // instead get a move affinity and compete with other automatic values.
  for (const v of lir.vars) {
    if (varLocs.has(v.id) || wideIds.has(v.id)) continue;
    const incoming = paramInLocs.get(v.id);
    const k = varKey(v.id);
    if (incoming?.kind === "stack") assignVar(v.id, incoming);
    else if (incoming) {
      let prefs = preferences.get(k);
      if (!prefs) preferences.set(k, prefs = new Map());
      prefs.set(incoming.reg, (prefs.get(incoming.reg) ?? 0) + 1);
    }
  }

  // Keep wide pairs atomic while ranking them alongside scalar variables
  // and temporaries. Stable ties retain the original allocation order.
  const automatic: { weight: number; color: () => void }[] = [];
  for (const { loVarId, hiVarId } of widePairs) {
    if (varLocs.has(loVarId)) continue;
    if (paramInLocs.has(loVarId)) {
      stackPair(loVarId, hiVarId);
      continue;
    }
    const loKey = varKey(loVarId), hiKey = varKey(hiVarId);
    automatic.push({ weight: (weights.get(loKey) ?? 0) + (weights.get(hiKey) ?? 0), color: () => {
      const across = liveAcrossCall.has(loKey) || liveAcrossCall.has(hiKey);
      const lows = candidates(loKey, 2, across);
      const highs = candidates(hiKey, 2, across);
      const lo = lows.find(r => available(loKey, r) &&
        highs.some(other => other !== r && available(hiKey, other)));
      if (lo !== undefined) {
        const hi = highs.find(r => r !== lo && available(hiKey, r))!;
        assignVar(loVarId, regLoc(lo));
        assignVar(hiVarId, regLoc(hi));
      } else stackPair(loVarId, hiVarId, true);
    } });
  }
  for (const v of lir.vars) {
    if (varLocs.has(v.id) || wideIds.has(v.id)) continue;
    const k = varKey(v.id);
    automatic.push({ weight: weights.get(k) ?? 0, color: () => assignVar(v.id, choose(k, widthOf(v))) });
  }
  for (const [id, width] of tempWidths) {
    if (vregLocs.has(id)) continue;
    const k = tempKey(id);
    automatic.push({ weight: weights.get(k) ?? 0, color: () => {
      const loc = choose(k, width);
      vregLocs.set(id, loc);
      assigned.set(k, loc);
    } });
  }
  automatic.sort((a, b) => b.weight - a.weight).forEach(entry => entry.color());

  // Caller-owned spill locations must not share bytes with a separate
  // declared local. Automatic spill coloring already starts below the
  // entire externally reserved frame.
  for (const v of lir.vars) {
    const incoming = paramInLocs.get(v.id), slot = varLocs.get(v.id);
    if (!v.isParam || !incoming || incoming.kind === "stack" || slot?.kind !== "stack") continue;
    for (const other of lir.vars) {
      const loc = varLocs.get(other.id);
      if (other.id === v.id || loc?.kind !== "stack") continue;
      const end = loc.bpOffset + (other.arrayBytes ?? loc.width);
      if (loc.bpOffset < slot.bpOffset + slot.width && slot.bpOffset < end)
        failV2({ pass: "allocate", code: "ALLOC_FRAME_OVERLAP",
          nodeId: other.declNodeId, span: other.span,
          message: `external frame location for '${other.name}' overlaps entry spill '${v.name}'` });
    }
  }

  const usedCalleeSaved = (["si", "di"] as const).filter(reg =>
    [...assigned.values()].some(loc => loc.kind === "reg16" && loc.reg === reg));
  if (explicitSaves !== undefined) {
    const missing = usedCalleeSaved.filter(reg => !explicitSaves.includes(reg));
    if (missing.length)
      failV2({ pass: "allocate", code: "ALLOC_UNSAVED_CALLEE_REG", nodeId: lir.nodeId,
        span: saveHint!.span, message: `save=${saveHint!.value} omits allocated callee-saved register(s): ${missing.join(", ")}` });
  }
  const needsBp = localStackBytes > 0 || [...varLocs.values(), ...paramInLocs.values()].some(loc => loc.kind === "stack");
  if (frameHint?.value === "none" && needsBp)
    failV2({ pass: "allocate", code: "ALLOC_FRAME_REQUIRED", nodeId: lir.nodeId, span: frameHint.span,
      message: "stack locations require a BP frame", alternatives: ["bp", "enter"] });

  function physical(live: ReadonlySet<string>): ReadonlySet<RegLane> {
    const lanes = new Set<RegLane>();
    for (const k of live) {
      const loc = assigned.get(k);
      if (loc && loc.kind !== "stack")
        for (const lane of lanesOfReg(loc.reg)) lanes.add(lane);
    }
    return lanes;
  }

  const livePhysAfter = new Map<BlockId, readonly ReadonlySet<RegLane>[]>();
  const livePhysAtTerm = new Map<BlockId, ReadonlySet<RegLane>>();
  for (const id of lir.blockOrder) {
    const block = lir.blocks.get(id)!;
    const live = new Set(liveOut.get(id)!);
    addValues(live, foldedBranchLoads.size === 0 ? termUses(block.term) : termUses(block.term).filter(u => !(u.kind === "vreg" && foldedBranchLoads.has(u.id))));
    livePhysAtTerm.set(id, physical(live));
    const steps = execSteps.get(id)!;
    const after: ReadonlySet<RegLane>[] = new Array(block.insts.length);
    for (let i = steps.length - 1; i >= 0; i--) {
      if (steps[i].origIndex >= 0) after[steps[i].origIndex] = physical(live);
      transfer(live, steps[i].eff);
    }
    livePhysAfter.set(id, after);
  }

  return { lir, useBpFrame: frameHint ? frameHint.value !== "none" : true, frameKind: frameHint?.value ?? "bp",
    frameContract: frameContract(explicitSaves ?? usedCalleeSaved), localStackBytes,
    varLocs, paramInLocs, vregLocs, liveIn, liveOut, livePhysAfter, livePhysAtTerm };
}
