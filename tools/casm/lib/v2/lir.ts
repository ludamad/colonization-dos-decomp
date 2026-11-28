import { preferredIfFallthrough, preservesLegacyBodyEncoding } from "./hir.ts";
import { failV2 } from "./diagnostics.ts";
import type { HintTable } from "./hints.ts";
import {
  INT16_TYPE, UINT16_TYPE, isFarPtrType, isSignedType, typesEqual, typeWidthBytes,
  type BlockId, type CmpOp, type HirBlock, type HirFunction, type HirInst,
  type HirVar, type HirVarId, type LirBlock, type LirFunction, type LirInst,
  type LirTerm, type LirVal, type Origin, type V2Type, type VReg,
} from "./ir.ts";

const addrOfInsts = new WeakSet<LirInst>();
const legacyBodyLirs = new WeakSet<LirFunction>();
export const preservesLegacyLirEncoding = (lir: LirFunction): boolean => legacyBodyLirs.has(lir);
const addrTakenByFunc = new WeakMap<LirFunction, ReadonlySet<HirVarId>>();
const decChainAlus = new WeakSet<LirInst>();
const orZeroWideAlus = new WeakSet<LirInst>();
const lowFirstWideAlus = new WeakSet<LirInst>();
const EMPTY_VAR_SET: ReadonlySet<HirVarId> = new Set();

export function isAddrOfInst(inst: LirInst): boolean { return addrOfInsts.has(inst); }
export function addressTakenVars(lir: LirFunction): ReadonlySet<HirVarId> { return addrTakenByFunc.get(lir) ?? EMPTY_VAR_SET; }
export function isDecChainAlu(inst: LirInst): boolean { return decChainAlus.has(inst); }
export function isOrZeroWideAlu(inst: LirInst): boolean { return orZeroWideAlus.has(inst); }
export function isLowFirstWideAlu(inst: LirInst): boolean { return lowFirstWideAlus.has(inst); }

function copyInstTags(src: LirInst, dst: LirInst): LirInst {
  if (addrOfInsts.has(src)) addrOfInsts.add(dst);
  if (decChainAlus.has(src)) decChainAlus.add(dst);
  if (orZeroWideAlus.has(src)) orZeroWideAlus.add(dst);
  if (lowFirstWideAlus.has(src)) lowFirstWideAlus.add(dst);
  return dst;
}

type Place = Exclude<LirVal, { kind: "imm" }>;
type Pair<T = LirVal> = { lo: T; hi: T };
type Use = { block: BlockId; index: number };
type Shape = Pick<LirVal, "width" | "signed">;
const word: Shape = { width: 2, signed: false };

function valueShape(type: V2Type): Shape {
  const width = typeWidthBytes(type);
  if (width !== 1 && width !== 2) throw new Error("non-scalar value in legalized LIR");
  return { width, signed: isSignedType(type) };
}

function imm(value: number, shape: Shape = word): LirVal {
  return { kind: "imm", value, width: shape.width, signed: shape.signed };
}

function operands(inst: HirInst): readonly VReg[] {
  switch (inst.kind) {
    case "const": case "var-read": case "global-read": return [];
    case "var-write": case "global-write": case "unary": case "cast": return [inst.src];
    case "binary": return [inst.left, inst.right];
    case "ptr-add": return [inst.base, inst.index];
    case "load": return [inst.addr];
    case "store": return [inst.addr, inst.src];
    case "call": return [...inst.args,...(inst.indirect ? [inst.indirect.value] : [])];
    case "intrinsic": return inst.args;
  }
}

export interface Effects {
  readonly uses: readonly LirVal[];
  readonly defs: readonly LirVal[];
}

export function instEffects(inst: LirInst): Effects {
  if (inst.kind === "mov" && addrOfInsts.has(inst)) return { uses: [], defs: [inst.dst] };
  switch (inst.kind) {
    case "mov": case "unary": case "extend":
      return { uses: [inst.src], defs: [inst.dst] };
    case "alu": case "mul": case "divmod": case "cmp-val":
      return { uses: [inst.left, inst.right], defs: [inst.dst] };
    case "alu-pair": return { uses: [inst.leftLo, inst.leftHi, inst.rightLo, inst.rightHi], defs: [inst.dstLo, inst.dstHi] };
    case "shift-pair": return { uses: [inst.srcLo, inst.srcHi], defs: [inst.dstLo, inst.dstHi] };
    case "sext16to32": return { uses: [inst.src], defs: [inst.dstLo, inst.dstHi] };
    case "shift": return { uses: [inst.value, inst.count], defs: [inst.dst] };
    case "load-global": return { uses: [], defs: [inst.dst] };
    case "store-global": return { uses: [inst.src], defs: [] };
    case "load-ind": return { uses: [inst.addr], defs: [inst.dst] };
    case "store-ind": return { uses: [inst.addr, inst.src], defs: [] };
    case "load-far": return { uses: [inst.off, inst.seg], defs: [inst.dst] };
    case "store-far": return { uses: [inst.off, inst.seg, inst.src], defs: [] };
    case "intrinsic": return { uses: inst.args, defs: [...(inst.dst ? [inst.dst] : []), ...(inst.dstHi ? [inst.dstHi] : [])] };
    case "call": return { uses: [...inst.args,...(inst.indirect ? [inst.indirect.value, ...(inst.indirect.frameHi ? [inst.indirect.frameHi] : [])] : [])], defs: [...(inst.dst ? [inst.dst] : []), ...(inst.dstHi ? [inst.dstHi] : [])] };
    case "near-to-far": return { uses: [inst.src], defs: [inst.dstLo, inst.dstHi] };
    case "mul-wide":
      return {
        uses: inst.widening16 ? [inst.leftLo, inst.rightLo] : [inst.leftLo, inst.leftHi, inst.rightLo, inst.rightHi],
        defs: [inst.dstLo, inst.dstHi],
      };
    case "divmod-wide":
      return { uses: [inst.leftLo, inst.leftHi, inst.rightLo, inst.rightHi], defs: [inst.dstLo, inst.dstHi] };
    case "shift-pair-var": return { uses: [inst.srcLo, inst.srcHi, inst.count], defs: [inst.dstLo, inst.dstHi] };
  }
}

export function termUses(term: LirTerm): readonly LirVal[] {
  switch (term.kind) {
    case "jump": return [];
    case "branch-cmp": return [term.left, term.right];
    case "branch-test": return [term.left, term.mask];
    case "switch-table": return [term.value];
    case "return": return [...(term.value ? [term.value] : []), ...(term.valueHi ? [term.valueHi] : [])];
  }
}

// Selection folds only adjacent operations: no memory read is moved across
// another instruction, and the original LIR remains available as a fallback.
type MemoryLoad = Extract<LirInst, { kind: "load-global" | "load-ind" }>;
type MemoryStore = Extract<LirInst, { kind: "store-global" | "store-ind" }>;
export function sameValue(a: LirVal, b: LirVal): boolean {
  return a.width === b.width && (a.kind === "vreg" && b.kind === "vreg" && a.id === b.id ||
    a.kind === "var" && b.kind === "var" && a.varId === b.varId ||
    a.kind === "imm" && b.kind === "imm" && a.value === b.value);
}
export function valueUses(lir: LirFunction): Map<VReg, number> {
  const uses = new Map<VReg, number>();
  const count = (v: LirVal) => {
    if (v.kind === "vreg") uses.set(v.id, (uses.get(v.id) ?? 0) + 1);
  };
  for (const id of lir.blockOrder) {
    const block = lir.blocks.get(id)!;
    for (const inst of block.insts) instEffects(inst).uses.forEach(count);
    termUses(block.term).forEach(count);
  }
  return uses;
}
export type MemoryFold =
  | { kind: "compare" | "test"; load: MemoryLoad; side: "left" | "right" }
  | { kind: "alu"; load: MemoryLoad; alu: Extract<LirInst, { kind: "alu" }>; side: "left" | "right" }
  | { kind: "rmw"; load: MemoryLoad;
      alu: Extract<LirInst, { kind: "alu" }>; store: MemoryStore; rhs: LirVal };

export function memoryFolds(lir: LirFunction): Map<BlockId, MemoryFold[]> {
  const uses = valueUses(lir);
  const single = (def: LirVal, use: LirVal) => def.kind === "vreg" &&
    sameValue(def, use) && uses.get(def.id) === 1;
  const result = new Map<BlockId, MemoryFold[]>();
  for (const id of lir.blockOrder) {
    const { insts, term } = lir.blocks.get(id)!;
    const folds: MemoryFold[] = [];
    for (let i = 0; i < insts.length; i++) {
      const load = insts[i];
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile) continue;
      const alu = insts[i + 1], store = insts[i + 2];
      if (alu?.kind === "alu") {
        const side = single(load.dst, alu.left) ? "left" : single(load.dst, alu.right) ? "right" : undefined;
        if (!side) continue;
        const rhs = side === "left" ? alu.right : alu.left;
        const sameLocation = store?.kind === "store-global" && load.kind === "load-global" && load.address === store.address ||
          store?.kind === "store-ind" && load.kind === "load-ind" &&
          load.disp === store.disp && sameValue(load.addr, store.addr);
        if ((store?.kind === "store-global" || store?.kind === "store-ind") && sameLocation &&
            !store.volatile && load.width === store.width && single(alu.dst, store.src) &&
            alu.dst.width === load.width && rhs.width === load.width && (side === "left" || alu.op !== "-")) {
          folds.push({ kind: "rmw", load, alu, store, rhs });
          continue;
        }
        if ((load.kind === "load-global" && (alu.op === "+" || alu.op === "-" ||
              (!preservesLegacyLirEncoding(lir) && (alu.op === "|" || alu.op === "&" || alu.op === "^"))) ||
            !preservesLegacyLirEncoding(lir) && (
              ((load.width === 1 || load.width === 2) && (side === "right" || alu.op === "+") && (alu.op === "+" || alu.op === "-")) ||
              ((load.width === 1 || load.width === 2) && (alu.op === "|" || alu.op === "&" || alu.op === "^")))) &&
            rhs.width === load.width)
          folds.push({ kind: "alu", load, alu, side });
      }
      if (i === insts.length - 1 && term.kind === "branch-cmp") {
        const reuseBlock = !preservesLegacyLirEncoding(lir) ? lir.blocks.get(term.falseTarget) : undefined;
        const reuseTerm = reuseBlock && reuseBlock.insts.length === 0 && reuseBlock.term.kind === "branch-cmp" &&
          reuseBlock.term.reuseWideFlags && sameValue(reuseBlock.term.left, term.left) &&
          sameValue(reuseBlock.term.right, term.right) ? reuseBlock.term : undefined;
        const cmpSingle = (def: LirVal, use: LirVal) => def.kind === "vreg" && sameValue(def, use) &&
          uses.get(def.id) === (reuseTerm ? 2 : 1);
        if (cmpSingle(load.dst, term.left)) folds.push({ kind: "compare", load, side: "left" });
        else if (cmpSingle(load.dst, term.right)) folds.push({ kind: "compare", load, side: "right" });
      }
      if (i === insts.length - 1 && term.kind === "branch-test") {
        if (single(load.dst, term.left) && (term.mask.kind === "imm" || !preservesLegacyLirEncoding(lir)))
          folds.push({ kind: "test", load, side: "left" });
        else if (!preservesLegacyLirEncoding(lir) && single(load.dst, term.mask))
          folds.push({ kind: "test", load, side: "right" });
      }
    }
    if (folds.length) result.set(id, folds);
  }
  return result;
}

// A word addition consumed immediately as an address can stay in its
// component registers. Allocation and selection agree on the candidate;
// selection validates the physical EA and can retain the original add.
export function indexedAddressAdds(lir: LirFunction): Map<LirInst, Extract<LirInst, { kind: "alu" }>> {
  const uses = valueUses(lir);
  const result = new Map<LirInst, Extract<LirInst, { kind: "alu" }>>();
  for (const id of lir.blockOrder) {
    const insts = lir.blocks.get(id)!.insts;
    for (let i = 1; i < insts.length; i++) {
      const access = insts[i], add = insts[i - 1];
      if ((access.kind === "load-ind" || access.kind === "store-ind") &&
          add.kind === "alu" && add.op === "+" && add.dst.width === 2 &&
          ((add.left.kind !== "imm" && add.right.kind !== "imm") ||
           (!preservesLegacyLirEncoding(lir) && ((add.left.kind === "imm") !== (add.right.kind === "imm")))) &&
          add.dst.kind === "vreg" && sameValue(add.dst, access.addr)) {
        const u = uses.get(add.dst.id);
        if (u === 1) {
          result.set(access, add);
        } else if (u === 2 && access.kind === "load-ind" &&
            insts[i + 2]?.kind === "store-ind" && sameValue(add.dst, (insts[i + 2] as Extract<LirInst, { kind: "store-ind" }>).addr) &&
            (insts[i + 2] as Extract<LirInst, { kind: "store-ind" }>).disp === access.disp &&
            (insts[i + 2] as Extract<LirInst, { kind: "store-ind" }>).width === access.width &&
            ([add.left, add.right].some(v => v.kind === "var" && lir.vars.some(d => d.id === v.varId && d.arrayBytes !== undefined)) ||
             (!preservesLegacyLirEncoding(lir) && add.left.kind !== "imm" && add.right.kind !== "imm" &&
              insts[i + 1]?.kind === "alu"))) {
          result.set(access, add);
          result.set(insts[i + 2], add);
        } else if (!preservesLegacyLirEncoding(lir) && u === 2 && access.kind === "load-ind" && access.width === 2 &&
            [add.left, add.right].some(v => v.kind === "var" && lir.vars.some(d => d.id === v.varId && d.arrayBytes !== undefined)) &&
            insts[i + 1]?.kind === "load-ind" && sameValue(add.dst, (insts[i + 1] as Extract<LirInst, { kind: "load-ind" }>).addr) &&
            (insts[i + 1] as Extract<LirInst, { kind: "load-ind" }>).width === 2) {
          result.set(access, add);
          result.set(insts[i + 1], add);
        }
      }
    }
  }
  return result;
}

// Call operands may be consumed directly from memory or from a segment
// register. Keep the original LIR definitions for allocation; only fold a
// contiguous suffix of nonvolatile loads and the final near-to-far cast,
// so selection never delays a read past a store or an unknown side effect.
export type CallArgFold = Extract<LirInst, { kind: "load-global" | "near-to-far" | "mov" | "intrinsic" }>;
// Borland cdecl16 evaluates and pushes stack arguments right-to-left.
// When a call is hinted `order=rtl`, partition the contiguous instruction
// suffix immediately preceding the call into independent per-argument slices
// so allocation and selection can lower each slice immediately before its push.
export interface RtlCallPlan {
  readonly argSlices: readonly { readonly argIndex: number; readonly insts: readonly LirInst[] }[];
  readonly sliceSet: ReadonlySet<LirInst>;
}

export function rtlCallArgSlices(lir: LirFunction, hints: HintTable): Map<LirInst, RtlCallPlan> {
  const uses = valueUses(lir);
  const result = new Map<LirInst, RtlCallPlan>();
  const impure = (inst: LirInst): boolean =>
    inst.kind === "call" || inst.kind === "intrinsic" ||
    inst.kind === "store-global" || inst.kind === "store-ind" || inst.kind === "store-far" || inst.kind === "load-far" ||
    ((inst.kind === "load-global" || inst.kind === "load-ind") && inst.volatile);
  for (const block of lir.blocks.values()) {
    const insts = block.insts;
    for (let i = 0; i < insts.length; i++) {
      const call = insts[i];
      if (call.kind !== "call" || call.indirect) continue;
      const orderHint = hints.listForNode(call.origin.nodeId).find(h => h.key === "order");
      const mixedCallee = call.callLayout.cleanup === "callee" &&
        call.callLayout.registers.length > 0 && call.callLayout.stackBytes > 0;
      const automatic = !preservesLegacyLirEncoding(lir) && !orderHint &&
        (mixedCallee || !call.callLayout.registers.length &&
          call.args.filter(a => a.kind === "vreg" && insts.slice(0, i).some(n =>
            n.kind === "extend" && n.mode !== "trunc" && sameValue(n.dst, a))).length >= 2);
      if (!automatic && orderHint?.value !== "rtl") continue;
      if (automatic && mixedCallee && insts[i - 1]?.kind === "near-to-far") continue;
      const regCount = call.callLayout.registers.length;
      if (call.args.length <= regCount) continue;
      let cursor = i - 1;
      const collected: { argIndex: number; insts: LirInst[]; definedVregs: Set<VReg>; writtenVars: Set<HirVarId>; readVars: Set<HirVarId> }[] = [];
      let valid = true;
      const canAbsorbVarDef = (
        candidate: LirInst,
        def: Extract<LirVal, { kind: "var" }>,
        readVars: Set<HirVarId>,
        argIndex: number,
      ): boolean => {
        if (orderHint?.value !== "rtl" || preservesLegacyLirEncoding(lir)) return false;
        if (addressTakenVars(lir).has(def.varId) && collected.some(c => c.insts.some(x =>
            x.kind === "load-ind" || x.kind === "store-ind" || x.kind === "load-far" || x.kind === "store-far" ||
            x.kind === "call" || x.kind === "intrinsic" || isAddrOfInst(x)))) return false;
        if (collected.some(c => c.readVars.has(def.varId) || c.writtenVars.has(def.varId))) return false;
        if (readVars.has(def.varId)) return true;
        return argIndex >= regCount && candidate.kind === "mov" && !isAddrOfInst(candidate) &&
          (candidate.src.kind === "var" && readVars.has(candidate.src.varId) ||
           candidate.src.kind === "vreg" && sameValue(candidate.src, call.args[argIndex]));
      };
      for (let argIndex = call.args.length - 1; argIndex >= regCount; argIndex--) {
        const arg = call.args[argIndex];
        const slice: LirInst[] = [];
        const definedVregs = new Set<VReg>();
        const writtenVars = new Set<HirVarId>();
        const readVars = new Set<HirVarId>();
        let matchedPostInc = false;
        let handledArg = false;
        if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && arg.kind === "vreg" && cursor >= 2 &&
            collected.every(c => c.insts.every(x => !impure(x) && x.kind !== "load-far") &&
              [...c.readVars].every(v => lir.vars.find(lv => lv.id === v)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v)))) {
          const tailInst = insts[cursor];
          const tailVarId = tailInst.kind === "mov" && !isAddrOfInst(tailInst) && tailInst.dst.kind === "var"
            ? tailInst.dst.varId : undefined;
          const hasVarAssign = tailVarId !== undefined && tailInst.kind === "mov" &&
            !addressTakenVars(lir).has(tailVarId) &&
            !collected.some(c => c.readVars.has(tailVarId) || c.writtenVars.has(tailVarId)) &&
            sameValue(tailInst.src, arg);
          const rmwEnd = hasVarAssign ? cursor - 1 : cursor;
          if (rmwEnd >= 2) {
            const st = insts[rmwEnd], al = insts[rmwEnd - 1], ld = insts[rmwEnd - 2];
            if (ld.kind === "load-global" && !ld.volatile && sameValue(ld.dst, arg) &&
                uses.get(arg.id) === (hasVarAssign ? 3 : 2) &&
                al.kind === "alu" && (al.op === "+" || al.op === "-") &&
                al.dst.kind === "vreg" && uses.get(al.dst.id) === 1 &&
                sameValue(al.left, arg) && al.right.kind === "imm" &&
                st.kind === "store-global" && !st.volatile &&
                st.address === ld.address && st.width === ld.width && sameValue(st.src, al.dst)) {
              slice.push(ld, al, st);
              definedVregs.add(arg.id);
              definedVregs.add(al.dst.id);
              if (hasVarAssign && tailInst.kind === "mov" && tailInst.dst.kind === "var") {
                slice.push(tailInst);
                writtenVars.add(tailInst.dst.varId);
              }
              cursor = rmwEnd - 3;
              matchedPostInc = true;
            }
          }
        }
        if (matchedPostInc) {
          handledArg = true;
        } else if (arg.kind === "vreg" && collected.some(c => c.definedVregs.has(arg.id))) {
          // Already produced by the high-word slice of a 32-bit nested call.
          handledArg = true;
        } else if (cursor >= 0 && (
            (arg.kind === "vreg" && uses.get(arg.id) === 1) ||
            (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && arg.kind === "var" && !addressTakenVars(lir).has(arg.varId)))) {
          const rightPure = collected.every(c =>
            c.insts.every(x => !impure(x) && x.kind !== "load-far") &&
            (orderHint?.value === "rtl" ||
              [...c.readVars].every(v => lir.vars.find(lv => lv.id === v)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v))));
          const isPureVal = (v: LirVal): boolean =>
            v.kind === "imm" || (v.kind === "var" &&
              (orderHint?.value === "rtl" || lir.vars.find(lv => lv.id === v.varId)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v.varId)));
          const nestedCallArgInsts = (c: Extract<LirInst, { kind: "call" }>, callIdx: number): LirInst[] | undefined => {
            if (c.indirect || result.has(c)) return undefined;
            const neededVregs = new Set<VReg>();
            for (const a of c.args) {
              if (isPureVal(a)) continue;
              if (a.kind === "vreg" && uses.get(a.id) === 1) neededVregs.add(a.id);
              else return undefined;
            }
            if (neededVregs.size === 0) return [];
            const extra: LirInst[] = [];
            let scan = callIdx - 1;
            const maxScan = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) ? 16 : 1;
            while (neededVregs.size > 0 && scan >= 0 && extra.length < maxScan) {
              const prev = insts[scan];
              if (prev.kind === "load-global" && !prev.volatile && prev.dst.kind === "vreg" && neededVregs.has(prev.dst.id)) {
                neededVregs.delete(prev.dst.id);
                extra.unshift(prev);
                scan--;
                continue;
              }
              if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                  (prev.kind === "load-ind" || prev.kind === "alu" || prev.kind === "shift" || prev.kind === "mul" || prev.kind === "extend" || prev.kind === "mov") &&
                  !impure(prev)) {
                const eff = instEffects(prev);
                if (eff.defs.length === 1 && eff.defs[0].kind === "vreg" && neededVregs.has(eff.defs[0].id)) {
                  let ok = true;
                  for (const u of eff.uses) {
                    if (isPureVal(u)) continue;
                    if (u.kind === "vreg" && uses.get(u.id) === 1) neededVregs.add(u.id);
                    else { ok = false; break; }
                  }
                  if (ok) {
                    neededVregs.delete(eff.defs[0].id);
                    extra.unshift(prev);
                    scan--;
                    continue;
                  }
                }
              }
              break;
            }
            return neededVregs.size === 0 ? extra : undefined;
          };
          let nested = insts[cursor];
          let postOps: LirInst[] = [];
          let nestedPre: LirInst[] | undefined;
          if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && rightPure && cursor >= 1) {
            // Walk backward over a short pure post-chain (alu with imm, extend, or
            // non-addr-taken var copy) fed by a preceding nested call's return value.
            const chain: LirInst[] = [];
            let needVal: LirVal = arg;
            let scan = cursor;
            while (scan >= 1 && chain.length < 8) {
              const cur = insts[scan];
              if (cur.kind === "alu" && (cur.op === "+" || cur.op === "-" || cur.op === "&" || cur.op === "|" || cur.op === "^") &&
                  sameValue(cur.dst, needVal) && cur.right.kind === "imm" &&
                  (cur.left.kind === "vreg" || cur.left.kind === "var")) {
                if (cur.left.kind === "vreg" && uses.get(cur.left.id) !== 1 && !chain.some(c => instEffects(c).uses.some(u => sameValue(u, cur.left)))) break;
                chain.unshift(cur);
                needVal = cur.left;
                scan--;
                continue;
              }
              if (cur.kind === "extend" && (cur.mode === "sext" || cur.mode === "zext") &&
                  sameValue(cur.dst, needVal) && cur.src.kind === "vreg" && uses.get(cur.src.id) === 1) {
                chain.unshift(cur);
                needVal = cur.src;
                scan--;
                continue;
              }
              if (cur.kind === "mov" && !isAddrOfInst(cur) && cur.dst.kind === "var" &&
                  !addressTakenVars(lir).has(cur.dst.varId)) {
                const dstVarId = cur.dst.varId;
                if (!collected.some(c => c.readVars.has(dstVarId) || c.writtenVars.has(dstVarId)) &&
                    (sameValue(cur.dst, needVal) || sameValue(cur.src, needVal))) {
                  chain.unshift(cur);
                  needVal = cur.src;
                  scan--;
                  continue;
                }
              }
              break;
            }
            if (chain.length > 0 && scan >= 0) {
              const prevCall = insts[scan];
              const pre = prevCall.kind === "call" && !prevCall.dstHi &&
                prevCall.dst?.kind === "vreg" && sameValue(prevCall.dst, needVal)
                ? nestedCallArgInsts(prevCall, scan) : undefined;
              if (prevCall.kind === "call" && pre !== undefined) {
                postOps = chain;
                nested = prevCall;
                nestedPre = pre;
              }
            }
          }
          if (nestedPre === undefined && orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
              rightPure && nested.kind === "call") {
            nestedPre = nestedCallArgInsts(nested, cursor);
          }
          const nestedCall = nestedPre !== undefined && nested.kind === "call" ? nested : undefined;
          const recordNestedPre = (pre: readonly LirInst[]): void => {
            for (const p of pre) {
              const pe = instEffects(p);
              for (const d of pe.defs) if (d.kind === "vreg") definedVregs.add(d.id);
              for (const u of pe.uses) if (u.kind === "var" && !writtenVars.has(u.varId)) readVars.add(u.varId);
            }
          };
          if (nestedCall && postOps.length > 0 && nestedCall.dst?.kind === "vreg") {
            slice.push(...nestedPre!, nestedCall, ...postOps);
            recordNestedPre(nestedPre!);
            definedVregs.add(nestedCall.dst.id);
            for (const po of postOps) {
              for (const d of instEffects(po).defs) {
                if (d.kind === "vreg") definedVregs.add(d.id);
                else if (d.kind === "var") writtenVars.add(d.varId);
              }
              for (const u of instEffects(po).uses) {
                if (u.kind === "var" && !writtenVars.has(u.varId)) readVars.add(u.varId);
              }
            }
            for (const a of nestedCall.args) if (a.kind === "var") readVars.add(a.varId);
            cursor -= 1 + postOps.length + nestedPre!.length;
            handledArg = true;
          } else if (nestedCall && !nestedCall.dstHi && nestedCall.dst?.kind === "vreg" && sameValue(nestedCall.dst, arg)) {
            slice.push(...nestedPre!, nestedCall);
            recordNestedPre(nestedPre!);
            definedVregs.add(nestedCall.dst.id);
            for (const a of nestedCall.args) if (a.kind === "var") readVars.add(a.varId);
            cursor -= 1 + nestedPre!.length;
            handledArg = true;
          } else if (nestedCall && nestedCall.dst?.kind === "vreg" && nestedCall.dstHi?.kind === "vreg" &&
              sameValue(nestedCall.dstHi, arg) && argIndex - 1 >= regCount &&
              sameValue(nestedCall.dst, call.args[argIndex - 1]) &&
              uses.get(nestedCall.dst.id) === 1) {
            slice.push(...nestedPre!, nestedCall);
            recordNestedPre(nestedPre!);
            definedVregs.add(nestedCall.dst.id);
            definedVregs.add(nestedCall.dstHi.id);
            for (const a of nestedCall.args) if (a.kind === "var") readVars.add(a.varId);
            cursor -= 1 + nestedPre!.length;
            handledArg = true;
          } else if (arg.kind === "vreg") {
            handledArg = true;
            const needed = new Set<VReg>([arg.id]);
            let sliceHasEsLoad = false;
            while (cursor >= 0) {
              const candidate = insts[cursor];
              const isDsGet = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                candidate.kind === "intrinsic" && (candidate.name === "dos_get_ds" || candidate.name === "dos_get_es") &&
                candidate.dst?.kind === "vreg" && needed.has(candidate.dst.id) && uses.get(candidate.dst.id) === 1;
              if (isDsGet) {
                const dst = candidate.dst as Extract<LirVal, { kind: "vreg" }>;
                definedVregs.add(dst.id);
                needed.delete(dst.id);
                slice.push(candidate);
                cursor--;
                continue;
              }
              const isEsLoad = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                ((candidate.kind === "intrinsic" && (candidate.name === "dos_es_load16" || candidate.name === "dos_es_load8") &&
                  candidate.dst?.kind === "vreg" && needed.has(candidate.dst.id) && uses.get(candidate.dst.id) === 1) ||
                 (candidate.kind === "load-far" &&
                  candidate.dst.kind === "vreg" && needed.has(candidate.dst.id) && uses.get(candidate.dst.id) === 1));
              const isEsSet = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                sliceHasEsLoad && candidate.kind === "intrinsic" && candidate.name === "dos_set_es";
              if (isEsLoad) {
                const dst = (candidate.kind === "load-far" ? candidate.dst : candidate.dst!) as Extract<LirVal, { kind: "vreg" }>;
                definedVregs.add(dst.id);
                needed.delete(dst.id);
                if (candidate.kind === "intrinsic") sliceHasEsLoad = true;
                slice.push(candidate);
                for (const u of instEffects(candidate).uses) {
                  if (u.kind === "vreg") needed.add(u.id);
                  else if (u.kind === "var") readVars.add(u.varId);
                }
                cursor--;
                continue;
              }
              if (isEsSet) {
                sliceHasEsLoad = false;
                slice.push(candidate);
                for (const u of instEffects(candidate).uses) {
                  if (u.kind === "vreg") needed.add(u.id);
                  else if (u.kind === "var") readVars.add(u.varId);
                }
                cursor--;
                continue;
              }
              if (impure(candidate)) break;
              const eff = instEffects(candidate);
              if (eff.defs.length === 2 && !preservesLegacyLirEncoding(lir)) {
                const [d0, d1] = eff.defs;
                if (d0.kind === "vreg" && d1.kind === "vreg" &&
                    uses.get(d0.id) === 1 && uses.get(d1.id) === 1 &&
                    needed.has(d1.id) &&
                    (needed.has(d0.id) || (argIndex - 1 >= regCount && sameValue(d0, call.args[argIndex - 1])))) {
                  definedVregs.add(d0.id);
                  definedVregs.add(d1.id);
                  needed.delete(d0.id);
                  needed.delete(d1.id);
                } else {
                  break;
                }
              } else if (eff.defs.length === 1) {
                const def = eff.defs[0];
                if (def.kind === "vreg") {
                  if (!needed.has(def.id) || uses.get(def.id) !== 1) break;
                  definedVregs.add(def.id);
                  needed.delete(def.id);
                } else if (def.kind === "var" && canAbsorbVarDef(candidate, def, readVars, argIndex)) {
                  writtenVars.add(def.varId);
                  readVars.delete(def.varId);
                } else {
                  break;
                }
              } else {
                break;
              }
              slice.push(candidate);
              for (const u of eff.uses) {
                if (u.kind === "vreg") needed.add(u.id);
                else if (u.kind === "var") readVars.add(u.varId);
              }
              cursor--;
            }
            // A shared address or other value defined in the unchanged prefix
            // stays live during all slices. Never borrow another slice's result.
            if (needed.size && (preservesLegacyLirEncoding(lir) || [...needed].some(id => !insts.slice(0, cursor + 1).some(n =>
                instEffects(n).defs.some(d => d.kind === "vreg" && d.id === id))))) {
              valid = false; break;
            }
            slice.reverse();
          }
        }
        if (handledArg) {
          // Already handled above.
        } else if (arg.kind === "var" && collected.some(c => c.writtenVars.has(arg.varId))) {
          // Already produced by the paired high-word slice of a far-pointer/32-bit arg.
        } else if (arg.kind === "var") {
          if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
              collected.every(c => c.insts.length === 0) &&
              cursor >= 0 && insts[cursor].kind === "store-ind" &&
              !(insts[cursor] as Extract<LirInst, { kind: "store-ind" }>).volatile &&
              sameValue((insts[cursor] as Extract<LirInst, { kind: "store-ind" }>).src, arg)) {
            while (cursor >= 0) {
              const cand = insts[cursor];
              if (cand.kind !== "store-ind" || cand.volatile || !sameValue(cand.src, arg)) break;
              slice.push(cand);
              if (cand.addr.kind === "var") readVars.add(cand.addr.varId);
              cursor--;
            }
            slice.reverse();
          } else {
          const pairLowArg = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
            argIndex - 1 >= regCount && call.args[argIndex - 1].kind === "var"
            ? (call.args[argIndex - 1] as Extract<LirVal, { kind: "var" }>) : undefined;
          const pairLowVar = pairLowArg && !addressTakenVars(lir).has(pairLowArg.varId) &&
            !collected.some(c => c.readVars.has(pairLowArg.varId) || c.writtenVars.has(pairLowArg.varId))
            ? pairLowArg.varId : undefined;
          const top = insts[cursor];
          const topEff = top ? instEffects(top) : undefined;
          const topDef = topEff && topEff.defs.length === 1 && topEff.defs[0].kind === "var" ? topEff.defs[0] : undefined;
          const topMatchesPairLow = pairLowVar !== undefined && top && topDef && !impure(top) &&
            topDef.varId === pairLowVar;
          const topMatches = top && topDef && !impure(top) &&
            (topDef.varId === arg.varId || topMatchesPairLow || canAbsorbVarDef(top, topDef, new Set([arg.varId]), argIndex));
          if (topMatches) {
            const needed = new Set<VReg>();
            if (topDef.varId !== arg.varId) readVars.add(arg.varId);
            const savedCursor = cursor;
            slice.push(top);
            writtenVars.add(topDef.varId);
            for (const u of topEff!.uses) {
              if (u.kind === "vreg") needed.add(u.id);
              else if (u.kind === "var") readVars.add(u.varId);
            }
            cursor--;
            while (cursor >= 0 && (needed.size > 0 || (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && readVars.size > 0))) {
              const candidate = insts[cursor];
              if (impure(candidate)) break;
              const eff = instEffects(candidate);
              if (eff.defs.length === 2 && !preservesLegacyLirEncoding(lir)) {
                const [d0, d1] = eff.defs;
                if (d0.kind === "vreg" && d1.kind === "vreg" &&
                    uses.get(d0.id) === 1 && uses.get(d1.id) === 1 &&
                    needed.has(d1.id) &&
                    (needed.has(d0.id) || (argIndex - 1 >= regCount && sameValue(d0, call.args[argIndex - 1])))) {
                  definedVregs.add(d0.id);
                  definedVregs.add(d1.id);
                  needed.delete(d0.id);
                  needed.delete(d1.id);
                } else {
                  break;
                }
              } else if (eff.defs.length === 1) {
                const def = eff.defs[0];
                if (def.kind === "vreg") {
                  if (!needed.has(def.id) || uses.get(def.id) !== 1) break;
                  definedVregs.add(def.id);
                  needed.delete(def.id);
                } else if (def.kind === "var" && canAbsorbVarDef(candidate, def, readVars, argIndex)) {
                  writtenVars.add(def.varId);
                  readVars.delete(def.varId);
                } else {
                  break;
                }
              } else {
                break;
              }
              slice.push(candidate);
              for (const u of eff.uses) {
                if (u.kind === "vreg") needed.add(u.id);
                else if (u.kind === "var") readVars.add(u.varId);
              }
              cursor--;
            }
            if (needed.size > 0 || (topMatchesPairLow && !writtenVars.has(arg.varId))) {
              if (topMatchesPairLow && !writtenVars.has(arg.varId)) {
                // Roll back speculative pair-low absorption if high word wasn't defined here.
                cursor = savedCursor;
                slice.length = 0;
                writtenVars.clear();
                readVars.clear();
                readVars.add(arg.varId);
              } else {
                valid = false; break;
              }
            } else {
              slice.reverse();
            }
          } else {
            readVars.add(arg.varId);
          }
          }
        } else if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && arg.kind === "imm" && arg.width === 2 && cursor >= 0) {
          // Absorb pure `g = imm` or `local = imm` assignment feeding an RTL call argument:
          // `call(..., (g = 0), ...)` -> `sub ax, ax; mov [g], ax; push ax` (or `mov ax, imm; mov [bp-N], ax; push ax`).
          const cand = insts[cursor];
          const rightNoGlobal = collected.every(c => c.insts.every(x =>
            !impure(x) && x.kind !== "load-global" && x.kind !== "load-ind" && x.kind !== "load-far"));
          if (cand.kind === "store-global" && !cand.volatile && cand.width === 2 &&
              cand.src.kind === "imm" && cand.src.value === arg.value && rightNoGlobal) {
            slice.push(cand);
            cursor--;
          } else if (cand.kind === "mov" && !isAddrOfInst(cand) && cand.dst.kind === "var" &&
              cand.dst.width === 2 && cand.src.kind === "imm" && cand.src.value === arg.value) {
            while (cursor >= 0) {
              const mv = insts[cursor];
              if (mv.kind !== "mov" || isAddrOfInst(mv) || mv.dst.kind !== "var" ||
                  mv.dst.width !== 2 || mv.src.kind !== "imm" || mv.src.value !== arg.value) break;
              const dstVarId = mv.dst.varId;
              if (addressTakenVars(lir).has(dstVarId) ||
                  writtenVars.has(dstVarId) ||
                  collected.some(c => c.readVars.has(dstVarId) || c.writtenVars.has(dstVarId))) break;
              slice.push(mv);
              writtenVars.add(dstVarId);
              cursor--;
            }
            slice.reverse();
          }
        }
        collected.push({ argIndex, insts: slice, definedVregs, writtenVars, readVars });
      }
      if (!valid || !collected.some(c => c.insts.length > 0)) continue;
      if (automatic && collected.some(c => c.writtenVars.size ||
          c.insts.some(n => !["load-global", "load-ind", "extend", "mov", "alu", "shift", "mul"].includes(n.kind)))) continue;
      // Every dependency outside its own slice must still be defined in
      // the unchanged prefix, rather than in a later-evaluated argument.
      const slicedDefs = new Set(collected.flatMap(c => [...c.definedVregs]));
      if (collected.some(c => c.insts.some(n => instEffects(n).uses.some(u =>
          u.kind === "vreg" && slicedDefs.has(u.id) && !c.definedVregs.has(u.id))))) continue;
      if (collected.some(c => [...c.writtenVars].some(v => addressTakenVars(lir).has(v))) &&
          collected.some(c => c.insts.some(n => n.kind === "load-ind" || n.kind === "load-far"))) continue;
      // Ensure slices do not interfere through shared variable writes/reads.
      const allWritten = new Set<HirVarId>();
      for (const s of collected) {
        for (const w of s.writtenVars) {
          if (allWritten.has(w)) { valid = false; break; }
          allWritten.add(w);
        }
      }
      if (!valid) continue;
      for (const s of collected) {
        for (const r of s.readVars) {
          if (allWritten.has(r) && !s.writtenVars.has(r)) { valid = false; break; }
        }
      }
      for (let j = 0; j < regCount; j++) {
        const ra = call.args[j];
        if (ra.kind === "var" && allWritten.has(ra.varId)) { valid = false; break; }
      }
      if (!valid) continue;
      const sliceSet = new Set<LirInst>();
      for (const s of collected) for (const inst of s.insts) sliceSet.add(inst);
      result.set(call, {
        argSlices: collected.map(s => ({ argIndex: s.argIndex, insts: s.insts })),
        sliceSet,
      });
    }
  }
  return result;
}

export function deferredCalleeRegSetupStart(
  lir: LirFunction,
  block: LirBlock,
  callIdx: number,
  excluded: ReadonlySet<LirInst>,
  allUses: ReadonlyMap<VReg, number>,
  ownRtlSliceSet?: ReadonlySet<LirInst>,
  hints?: HintTable,
): number {
  if (preservesLegacyLirEncoding(lir)) return callIdx;
  const call = block.insts[callIdx];
  if (call.kind !== "call" || call.indirect || call.callLayout.cleanup !== "callee" ||
      call.stage === "before-push" ||
      !call.callLayout.registers.length || !call.callLayout.stackParamCount) return callIdx;
  const regCount = call.callLayout.registers.length;
  const valKey = (v: LirVal): string | undefined =>
    v.kind === "var" ? "v:" + v.varId : v.kind === "vreg" ? "t:" + v.id : undefined;
  const stackArgKeys = new Set<string>();
  for (const a of call.args.slice(regCount)) {
    const k = valKey(a);
    if (k !== undefined) stackArgKeys.add(k);
  }
  const needed = new Set<string>();
  for (const a of call.args.slice(0, regCount)) {
    const k = valKey(a);
    if (k !== undefined) needed.add(k);
  }
  const isDeadAfterCall = (v: LirVal): boolean => {
    if (v.kind === "vreg") {
      // Used only inside [start..callIdx]
      for (const b of lir.blocks.values()) {
        if (b !== block) {
          for (const bi of b.insts) if (instEffects(bi).uses.some(u => sameValue(u, v))) return false;
          if (termUses(b.term).some(u => sameValue(u, v))) return false;
        }
      }
      for (let k = callIdx + 1; k < block.insts.length; k++) {
        if (instEffects(block.insts[k]).uses.some(u => sameValue(u, v))) return false;
      }
      return !termUses(block.term).some(u => sameValue(u, v));
    }
    if (v.kind === "var") {
      if (addressTakenVars(lir).has(v.varId)) return false;
      for (const b of lir.blocks.values()) {
        if (b !== block) {
          for (const bi of b.insts) if (instEffects(bi).uses.some(u => sameValue(u, v))) return false;
          if (termUses(b.term).some(u => sameValue(u, v))) return false;
        }
      }
      for (let k = callIdx + 1; k < block.insts.length; k++) {
        if (instEffects(block.insts[k]).uses.some(u => sameValue(u, v))) return false;
      }
      return !termUses(block.term).some(u => sameValue(u, v));
    }
    return false;
  };
  let start = callIdx;
  let esUsed = false;
  let hasMultiOp = false;
  let hasComplexRtlSlice = false;
  const skippedFoldedDefs = new Set<string>();
  const skippedFoldedGlobalAddrs = new Set<number>();
  const skippedRtlUses = new Set<string>();
  for (let j = callIdx - 1; j >= 0; j--) {
    const cand = block.insts[j];
    if (excluded.has(cand)) {
      if (cand.kind === "load-global" && !cand.volatile && cand.width === 2 &&
          cand.dst.kind === "vreg" && stackArgKeys.has("t:" + cand.dst.id)) {
        skippedFoldedDefs.add("t:" + cand.dst.id);
        skippedFoldedGlobalAddrs.add(cand.address);
        continue;
      }
      if (ownRtlSliceSet?.has(cand)) {
        const eff = instEffects(cand);
        const sideEffectFree =
          cand.kind === "mov" || cand.kind === "alu" || cand.kind === "shift" ||
          cand.kind === "extend" || cand.kind === "near-to-far" ||
          cand.kind === "load-far" ||
          ((cand.kind === "load-global" || cand.kind === "load-ind") && !cand.volatile) ||
          (cand.kind === "intrinsic" && (cand.name === "dos_es_load16" || cand.name === "dos_es_load8" ||
            cand.name === "dos_ds_load16" || cand.name === "dos_get_ds" || cand.name === "dos_get_ss" || cand.name === "dos_get_es"));
        if (sideEffectFree && !eff.defs.some(d => { const dk = valKey(d); return dk !== undefined && needed.has(dk); })) {
          if (cand.kind !== "load-global") hasComplexRtlSlice = true;
          for (const d of eff.defs) {
            if (d.kind === "vreg") skippedFoldedDefs.add("t:" + d.id);
          }
          for (const u of eff.uses) {
            const uk = valKey(u);
            if (uk !== undefined) skippedRtlUses.add(uk);
          }
          continue;
        }
      }
      break;
    }
    if (cand.kind === "intrinsic" && cand.name === "dos_set_es") {
      if (!esUsed) break;
      esUsed = false;
      start = j;
      continue;
    }
    if (cand.kind === "store-global" && !cand.volatile && cand.width === 2) {
      const srcKey = valKey(cand.src);
      const aliasedInRtl = skippedFoldedGlobalAddrs.has(cand.address) ||
        (ownRtlSliceSet !== undefined && [...ownRtlSliceSet].some(s =>
          (s.kind === "load-global" && s.address === cand.address) ||
          s.kind === "load-ind" || s.kind === "load-far" || s.kind === "call"));
      if (srcKey && needed.has(srcKey) && !aliasedInRtl) {
        hasMultiOp = true;
        start = j;
        continue;
      }
      break;
    }
    if (cand.kind === "mul-wide" && cand.widening16) {
      const eff = instEffects(cand);
      const defKeys = eff.defs.map(d => valKey(d));
      if (defKeys.every(k => k !== undefined && !stackArgKeys.has(k) && !skippedRtlUses.has(k)) &&
          defKeys.some(k => k !== undefined && needed.has(k)) &&
          eff.defs.every(d => isDeadAfterCall(d))) {
        hasMultiOp = true;
        for (const k of defKeys) if (k !== undefined) needed.delete(k);
        for (const u of eff.uses) {
          const uk = valKey(u);
          if (uk !== undefined && !stackArgKeys.has(uk)) needed.add(uk);
        }
        start = j;
        continue;
      }
      break;
    }
    const allowed =
      (cand.kind === "mov" && cand.dst.width === 2 && cand.src.width === 2) ||
      (cand.kind === "alu" && ["+", "-", "&", "|", "^"].includes(cand.op) && cand.dst.width === 2) ||
      (cand.kind === "unary" && cand.dst.width === 2) ||
      (cand.kind === "shift" && cand.count.kind === "imm" && cand.dst.width === 2) ||
      ((cand.kind === "load-global" || cand.kind === "load-ind") && !cand.volatile && (cand.width === 1 || cand.width === 2)) ||
      (cand.kind === "extend" && cand.src.width === 1 && cand.dst.width === 2) ||
      (cand.kind === "intrinsic" && cand.name === "dos_es_load16");
    if (!allowed) break;
    const eff = instEffects(cand);
    if (eff.defs.length !== 1) break;
    const def = eff.defs[0];
    const defKey = valKey(def);
    if (!defKey || stackArgKeys.has(defKey) || skippedRtlUses.has(defKey)) break;
    const candSrcVarId = cand.kind === "mov" && cand.src.kind === "var" ? cand.src.varId : undefined;
    const defVar = def.kind === "var" ? lir.vars.find(lv => lv.id === def.varId) : undefined;
    const defLoc = defVar && hints ? hints.peek("allocate", defVar.declNodeId, "loc") : undefined;
    const isCalleeRegSave = (defLoc === "si" || defLoc === "di") &&
      candSrcVarId !== undefined && !addressTakenVars(lir).has(candSrcVarId);
    const isSaveCopy = (ownRtlSliceSet !== undefined || skippedFoldedDefs.size > 0) && cand.kind === "mov" && !isAddrOfInst(cand) &&
      def.kind === "var" && !addressTakenVars(lir).has(def.varId) &&
      !defVar?.isParam &&
      (cand.src.kind === "var" || cand.src.kind === "vreg") &&
      (call.args.slice(0, regCount).some(a => sameValue(a, cand.src)) || isCalleeRegSave) &&
      !skippedFoldedDefs.has(valKey(cand.src) ?? "");
    const isFrameRegArgStore = !isDeadAfterCall(def) &&
      (cand.kind === "mov" && !isAddrOfInst(cand) || (cand.kind === "load-global" && !cand.volatile && cand.width === 2)) &&
      def.kind === "var" && !addressTakenVars(lir).has(def.varId) &&
      !defVar?.isParam &&
      call.args.slice(0, regCount).some(a => sameValue(a, def));
    if (!needed.has(defKey)) {
      if (!isSaveCopy) break;
    } else if (!isDeadAfterCall(def) && !isFrameRegArgStore) {
      break;
    }
    if (isFrameRegArgStore || isSaveCopy) {
      hasMultiOp = true;
    }
    if (cand.kind === "shift" || isAddrOfInst(cand)) hasMultiOp = true;
    if (cand.kind === "alu" && !(block.insts[j + 1]?.kind === "intrinsic" &&
        (block.insts[j + 1] as Extract<LirInst, { kind: "intrinsic" }>).name === "dos_es_load16" &&
        def.kind === "vreg" && allUses.get(def.id) === 1)) {
      hasMultiOp = true;
    }
    if (cand.kind === "intrinsic" && cand.name === "dos_es_load16") esUsed = true;
    needed.delete(defKey);
    for (const u of eff.uses) {
      const uk = valKey(u);
      if (uk !== undefined && !stackArgKeys.has(uk)) needed.add(uk);
    }
    start = j;
  }
  const hasPriorRegStackArg = !hasMultiOp && start < callIdx &&
    call.args.slice(regCount).some(a =>
      ((a.kind === "vreg" && !skippedFoldedDefs.has("t:" + a.id)) ||
       (a.kind === "var" && !addressTakenVars(lir).has(a.varId) && !lir.vars.find(lv => lv.id === a.varId)?.isParam)) &&
      isDeadAfterCall(a));
  return (hasMultiOp || hasPriorRegStackArg || hasComplexRtlSlice) && start < callIdx ? start : callIdx;
}

export function callArgumentFolds(lir: LirFunction): Map<LirInst, CallArgFold[]> {
  const uses = new Map<VReg, number>();
  const count = (v: LirVal) => {
    if (v.kind === "vreg") uses.set(v.id, (uses.get(v.id) ?? 0) + 1);
  };
  for (const block of lir.blocks.values()) {
    for (const inst of block.insts) instEffects(inst).uses.forEach(count);
    termUses(block.term).forEach(count);
  }
  const single = (a: LirVal, b: LirVal) => a.kind === "vreg" && b.kind === "vreg" &&
    a.id === b.id && a.width === b.width && uses.get(a.id) === 1;
  const result = new Map<LirInst, CallArgFold[]>();
  for (const block of lir.blocks.values()) {
    const insts = block.insts;
    for (let i = 0; i < insts.length; i++) {
      const call = insts[i];
      if (call.kind !== "call" || (call.indirect && preservesLegacyLirEncoding(lir))) continue;
      const stack = call.args.slice(call.callLayout.registers.length);
      const folds: CallArgFold[] = [];
      const skippedEsAddrVregs = new Set<VReg>();
      for (let j = i - 1; j >= 0; j--) {
        const inst = insts[j];
        if (inst.kind === "load-global" && !inst.volatile && inst.width === 2 &&
            stack.some(a => single(inst.dst, a))) folds.push(inst);
        else if (inst.kind === "near-to-far" &&
            (j === i - 1 || (!preservesLegacyLirEncoding(lir) && (inst.seg === "ds" || inst.seg === "ss"))) &&
            stack.some((a, k) => single(inst.dstLo, a) && k + 1 < stack.length && single(inst.dstHi, stack[k + 1])))
          folds.push(inst);
        else if (!preservesLegacyLirEncoding(lir) && inst.kind === "mov" && isAddrOfInst(inst) &&
            inst.src.kind === "var" &&
            folds.some(f => f.kind === "near-to-far" && f.seg === "ss" && single(inst.dst, f.src)))
          folds.push(inst);
        else if (!preservesLegacyLirEncoding(lir) && inst.kind === "intrinsic" &&
            (inst.name === "dos_get_es" || inst.name === "dos_get_ds") &&
            inst.dst?.kind === "vreg" && stack.some(a => single(inst.dst!, a)))
          folds.push(inst);
        else if (!preservesLegacyLirEncoding(lir) && inst.kind === "intrinsic" && inst.name === "dos_es_load16" &&
            inst.dst?.kind === "vreg" && stack.some(a => single(inst.dst!, a))) {
          if (inst.args[0]?.kind === "vreg" && uses.get(inst.args[0].id) === 1) {
            skippedEsAddrVregs.add(inst.args[0].id);
          }
          continue;
        } else if (!preservesLegacyLirEncoding(lir) && inst.kind === "alu" && inst.op === "+" &&
            inst.dst.kind === "vreg" && skippedEsAddrVregs.has(inst.dst.id)) {
          continue;
        }
        else break;
      }
      if (folds.length) result.set(call, folds);
    }
  }
  return result;
}

// A byte mask may update only the low byte of a word whose high byte is
// already proven zero. Track reaching definitions within each block; never
// assume a mutable variable or a value merged across CFG edges is cleared.
export function clearedWordMasks(lir: LirFunction): Map<LirInst, LirVal> {
  const masks = new Map<LirInst, LirVal>();
  for (const block of lir.blocks.values()) {
    const cleared = new Set<string>();
    const key = (v: LirVal) => v.kind === "vreg" ? `r${v.id}` : v.kind === "var" ? `v${v.varId}` : undefined;
    const small = (v: LirVal) => v.kind === "imm" && v.value >= 0 && v.value <= 255;
    const known = (v: LirVal) => v.width === 2 && (small(v) || cleared.has(key(v) ?? ""));
    for (const inst of block.insts) {
      let zeroResult: LirVal | undefined;
      if (inst.kind === "extend" && inst.mode === "zext") zeroResult = inst.dst;
      else if (inst.kind === "mov" && !addrOfInsts.has(inst) && known(inst.src)) zeroResult = inst.dst;
      else if (inst.kind === "alu" && inst.op === "&" && inst.dst.width === 2) {
        const source = small(inst.right) ? inst.left : small(inst.left) ? inst.right : undefined;
        if (source) {
          if (known(source)) masks.set(inst, source);
          zeroResult = inst.dst;
        }
      }
      // Calls and indirect stores may update address-taken variables. Vregs
      // remain immutable; discard mutable proofs conservatively.
      if (inst.kind === "call" || inst.kind === "intrinsic" || inst.kind === "store-ind" || inst.kind === "store-far")
        for (const k of cleared) if (k.startsWith("v")) cleared.delete(k);
      for (const dst of instEffects(inst).defs) {
        const k = key(dst);
        if (k !== undefined) cleared.delete(k);
      }
      if (zeroResult?.width === 2) {
        const k = key(zeroResult);
        if (k !== undefined) cleared.add(k);
      }
    }
  }
  return masks;
}

function successors(term: LirTerm): readonly BlockId[] {
  switch (term.kind) {
    case "jump": return [term.target];
    case "branch-cmp": case "branch-test": return [term.trueTarget, term.falseTarget];
    case "switch-table": return [...term.caseTargets, term.defaultTarget];
    case "return": return [];
  }
}

function unsupported(origin: Origin, message: string): never {
  return failV2({ pass: "lir", code: "LIR_UNSUPPORTED", message, span: origin.span, nodeId: origin.nodeId });
}

export function lowerToLir(hir: HirFunction, hints: HintTable, compactWideZero = false): LirFunction {
  const uses = new Map<VReg, Use[]>();
  function record(id: VReg, block: BlockId, index: number): void {
    const list = uses.get(id) ?? [];
    list.push({ block, index });
    uses.set(id, list);
  }
  for (const block of hir.blocks) {
    block.insts.forEach((inst, i) => operands(inst).forEach(id => record(id, block.id, i)));
    const term = block.term;
    if ((term.kind === "return" && term.value !== undefined) || term.kind === "switch")
      record(term.value!, block.id, block.insts.length);
    if (term.kind === "branch") {
      const cond = term.cond;
      for (const id of cond.kind === "cmp" ? [cond.left, cond.right] : [cond.value])
        record(id, block.id, block.insts.length);
    }
  }

  // DS and SS are architectural ABI-preserved selectors for a whole-body
  // function (scoped temporary LDS restores DS and no SS setter is legal).
  // Constructing a far data pointer with either selector therefore has the
  // same representation as a typed near-to-far conversion. Preserve that
  // provenance until call selection rather than materializing the segment
  // in a temporary register, even if offset evaluation spans control flow.
  const foldedCtorSegments = new Map<VReg, "ds" | "ss">();
  const segmentGetters = new Map<VReg, "ds" | "ss">();
  for (const block of hir.blocks) for (const inst of block.insts) {
    if (inst.kind === "intrinsic" && inst.dst !== undefined &&
        (inst.name === "dos_get_ds" || inst.name === "dos_get_ss") &&
        !hints.listForNode(inst.origin.nodeId).length)
      segmentGetters.set(inst.dst, inst.name === "dos_get_ds" ? "ds" : "ss");
  }
  for (const block of hir.blocks) for (const inst of block.insts) {
    if (inst.kind !== "intrinsic" || inst.name !== "dos_make_far_ptr") continue;
    const selector = inst.args[0], segment = segmentGetters.get(selector);
    if (segment && uses.get(selector)?.length === 1)
      foldedCtorSegments.set(selector, segment);
  }

  const hirVarTypes = new Map(hir.vars.map(v => [v.id, v.type]));
  const addrTaken = new Set<HirVarId>();
  const wideVarUses = new Map<HirVarId, { writes: number; reads: { blockId: BlockId; index: number }[] }>();
  if (compactWideZero) {
    for (const blk of hir.blocks) {
      blk.insts.forEach((hi, idx) => {
        if (hi.kind === "var-write") {
          const entry = wideVarUses.get(hi.varId) ?? { writes: 0, reads: [] };
          entry.writes++;
          wideVarUses.set(hi.varId, entry);
        } else if (hi.kind === "var-read") {
          const entry = wideVarUses.get(hi.varId) ?? { writes: 0, reads: [] };
          entry.reads.push({ blockId: blk.id, index: idx });
          wideVarUses.set(hi.varId, entry);
        }
      });
    }
  }
  const forwardedWideVars = new Map<HirVarId, Pair>();
  const forwardedWideVregs = new Set<VReg>();
  for (const block of hir.blocks) {
    for (const inst of block.insts) {
      if (inst.kind === "var-read" && !typesEqual(inst.type, hirVarTypes.get(inst.varId)!)) {
        addrTaken.add(inst.varId);
      }
    }
  }

  let nextVar = Math.max(0, ...hir.vars.map(v => v.id + 1));
  const wideVars = new Map<HirVarId, { loVarId: HirVarId; hiVarId: HirVarId; declNodeId: number }>();
  const vars: HirVar[] = hir.vars.flatMap(v => {
    if (typeWidthBytes(v.type) !== 4) return [v];
    const hiVarId = nextVar++;
    wideVars.set(v.id, { loVarId: v.id, hiVarId, declNodeId: v.declNodeId });
    return [
      { ...v, type: UINT16_TYPE },
      { ...v, id: hiVarId, name: v.name + "$hi", type: isSignedType(v.type) ? INT16_TYPE : UINT16_TYPE, declNodeId: 0 },
    ];
  });
  for (const [lo, pairInfo] of wideVars) {
    if (addrTaken.has(lo)) addrTaken.add(pairInfo.hiVarId);
  }
  const varTypes = new Map(vars.map(v => [v.id, v.type]));
  const variable = (id: HirVarId): Place => ({ kind: "var", varId: id, ...valueShape(varTypes.get(id)!) });
  const varPair = (id: HirVarId): Pair<Place> => {
    const pair = wideVars.get(id)!;
    return { lo: variable(pair.loVarId), hi: variable(pair.hiVarId) };
  };

  let nextVreg = Math.max(0, ...[...hir.vregTypes.keys()].map(id => id + 1));
  const fresh = (shape: Shape = word): Place => ({ kind: "vreg", id: nextVreg++, ...shape });
  const wideRegs = new Map<VReg, Pair<Place>>();
  // Record the extension, not the result type: a uint16_t converted to
  // signed long still requires an unsigned 16x16 multiply.
  const extended16 = new Map<VReg, boolean>();
  const isWide = (id: VReg) => typeWidthBytes(hir.vregTypes.get(id)!) === 4;
  for (const [id, type] of hir.vregTypes) {
    if (typeWidthBytes(type) === 4)
      wideRegs.set(id, { lo: { kind: "vreg", id, ...word }, hi: fresh({ ...word, signed: isSignedType(type) }) });
  }
  const vreg = (id: VReg): Place =>
    ({ kind: "vreg", id, ...valueShape(hir.vregTypes.get(id)!) });

  let nextBlock = Math.max(0, ...hir.blocks.map(b => b.id + 1));
  const blocks = new Map<BlockId, LirBlock>();
  const syntheticBlocks = new Map<BlockId, BlockId[]>();
  const switches: { entryId: BlockId; caseTargets: BlockId[]; dispatchIds: BlockId[]; exitId: BlockId }[] = [];

  function lowerBlock(block: HirBlock): void {
    let insts: LirInst[] = [];
    let current = block.id;
    const extra: BlockId[] = [];
    syntheticBlocks.set(block.id, extra);
    const label = (id: BlockId) => id === block.id ? block.label : block.label + ".lir" + id;
    function newBlock(): BlockId {
      const id = nextBlock++;
      extra.push(id);
      return id;
    }
    function finish(term: LirTerm): void {
      blocks.set(current, { id: current, label: label(current), insts, term });
      insts = [];
    }
    function start(id: BlockId): void { current = id; }
    const aliases = new Map<VReg, LirVal>();
    const wideAliases = new Map<VReg, Pair>();
    const addresses = new Map<VReg, { addr: Place; disp: number; seg?: Place; segKeyId?: string }>();
    const foldedWrites = new Set<number>();
    const scalingHintNodes = new Set<number>();
    const scaleHintOwners = new Map<VReg, number>();
    const producers = new Map(block.insts.flatMap(inst =>
      "dst" in inst && inst.dst !== undefined ? [[inst.dst, inst] as const] : []));
    const val = (id: VReg) => aliases.get(id) ?? vreg(id);
    const pair = (id: VReg) => wideAliases.get(id) ?? wideRegs.get(id)!;
    const words = (id: VReg): LirVal[] => isWide(id) ? [pair(id).lo, pair(id).hi] : [val(id)];
    const localUses = (id: VReg) => (uses.get(id) ?? []).every(u => u.block === block.id);
    const singleUse = (id: VReg): number | undefined => {
      const list = uses.get(id);
      return list?.length === 1 && list[0].block === block.id ? list[0].index : undefined;
    };
    for (const access of block.insts) {
      if (access.kind !== "store" && access.kind !== "load") continue;
      if (!hints.listForNode(access.origin.nodeId).some(h => h.key === "form" &&
          ["imul", "shift", "shift-add", "cache-index"].includes(h.value))) continue;
      const candidates: VReg[] = [];
      let address = access.addr;
      while (true) {
        const producer = producers.get(address);
        if (producer?.kind !== "ptr-add" || singleUse(producer.dst) === undefined) break;
        if (producer.elemSize !== 1 && producers.get(producer.index)?.kind !== "const")
          candidates.push(producer.dst);
        address = producer.base;
      }
      // Ambiguous nested scales must be annotated on the index expression.
      if (candidates.length === 1) scaleHintOwners.set(candidates[0], access.origin.nodeId);
    }
    const writtenBetween = (varId: number, start: number, end: number) =>
      block.insts.slice(start + 1, end).some(inst =>
        (inst.kind === "var-write" &&
          (inst.varId === varId || wideVars.get(inst.varId)?.hiVarId === varId)) ||
        (addrTaken.has(varId) && (inst.kind === "call" || inst.kind === "intrinsic" || inst.kind === "store")));
    const stable = (value: LirVal, start: number, end: number) =>
      value.kind !== "var" || !writtenBetween(value.varId, start, end);
    const synthetic = (origin: Origin): Origin => ({ ...origin, nodeId: 0 });
    function mov(dst: Place, src: LirVal, origin: Origin, hintNodeId?: number): void {
      insts.push({ kind: "mov", dst, src, origin, hintNodeId });
    }
    function movPair(dst: Pair<Place>, src: Pair, origin: Origin, hintNodeId?: number): void {
      mov(dst.lo, src.lo, origin, hintNodeId);
      mov(dst.hi, src.hi, synthetic(origin));
    }
    function constantPair(value: number, signed: boolean): Pair {
      return { lo: imm(value & 0xffff), hi: imm((value >>> 16) & 0xffff, { ...word, signed }) };
    }
    function place(value: LirVal, origin: Origin): Place {
      if (value.kind !== "imm") return value;
      const tmp = fresh(value);
      mov(tmp, value, synthetic(origin));
      return tmp;
    }
    // Use a block-local reaching-write version for mutable segment words.
    // Across CFG edges use distinct keys rather than assuming equal values.
    function segmentKey(seg: LirVal, index: number): string {
      if (seg.kind === "imm") return "literal:" + seg.value;
      if (seg.kind === "vreg") return "vreg:" + seg.id;
      let version = 0;
      const owner = [...wideVars].find(([,p]) => p.hiVarId === seg.varId)?.[0] ?? seg.varId;
      for (let j = 0; j < index; j++) {
        const inst = block.insts[j];
        if (inst.kind === "var-write" &&
            (inst.varId === seg.varId || wideVars.get(inst.varId)?.hiVarId === seg.varId) ||
            addrTaken.has(owner) && (inst.kind === "store" || inst.kind === "call" || inst.kind === "intrinsic")) version++;
      }
      return "var:" + seg.varId + ":b" + block.id + ":v" + version;
    }
    function address(id: VReg, origin: Origin, index: number, far: boolean) {
      const folded = addresses.get(id);
      if (folded) return folded;
      if (far) {
        const { lo, hi } = pair(id);
        return { addr: place(lo, origin), seg: place(hi, origin), disp: 0, segKeyId: segmentKey(hi, index) };
      }
      return { addr: place(val(id), origin), disp: 0 };
    }

    function branchCmp(op: CmpOp, left: LirVal, right: LirVal, signed: boolean,
      trueTarget: BlockId, falseTarget: BlockId, origin: Origin,
      controlNodeId?: number, compareNodeId?: number, fallthrough: "true" | "false" = "true"): Extract<LirTerm,{kind:"branch-cmp"}> {
      return { kind: "branch-cmp", op, left, right, signed, trueTarget, falseTarget, fallthrough,
        origin, controlNodeId, compareNodeId };
    }
    // Equality needs one high-word test and one low-word test. Relational
    // comparisons require two high-word predicates to distinguish all three
    // outcomes; only equality reaches the unsigned low-word comparison.
    function compareWide(op: CmpOp, left: Pair, right: Pair, signed: boolean,
      yes: BlockId, no: BlockId, origin: Origin, controlNodeId?: number, compareNodeId?: number): LirTerm {
      const low = newBlock();
      const ordered = op !== "==" && op !== "!=";
      if (!ordered) {
        const pairZero = (p: Pair) => p.lo.kind === "imm" && p.lo.value === 0 && p.hi.kind === "imm" && p.hi.value === 0;
        const form = [compareNodeId, controlNodeId].flatMap(n => n === undefined ? [] : hints.listForNode(n))
          .find(h => h.key === "form")?.value;
        const useOr = form === "or" || compactWideZero && form === undefined;
        if (useOr && pairZero(left) && !pairZero(right)) [left,right] = [right,left];
        if (pairZero(right) && useOr) {
          const combined = fresh(word);
          // The explicit legacy form uses high-first Borland selection;
          // default compact lowering uses AX/low first for stack pairs.
          const lowFirst = form !== "or";
          const orInst: LirInst = { kind: "alu", op: "|", dst: combined,
            left: lowFirst ? left.lo : left.hi, right: lowFirst ? left.hi : left.lo,
            evalOrder: "ltr", origin: synthetic(origin) };
          orZeroWideAlus.add(orInst);
          if (lowFirst) lowFirstWideAlus.add(orInst);
          insts.push(orInst);
          return branchCmp(op, combined, imm(0, combined), false, yes, no, origin, controlNodeId, compareNodeId);
        }
        const loLoad = insts.at(-2), hiLoad = insts.at(-1);
        const canSinkLoad = (ld: LirInst) =>
          ld.kind === "load-global" && ld.dst.kind === "vreg" && !forwardedWideVregs.has(ld.dst.id);
        const globalPair = loLoad?.kind === "load-global" && hiLoad?.kind === "load-global" &&
          !loLoad.volatile && !hiLoad.volatile && hiLoad.address === loLoad.address + 2 &&
          canSinkLoad(loLoad) && canSinkLoad(hiLoad) &&
          !sameValue(hiLoad.dst, left.lo) && !sameValue(hiLoad.dst, right.lo) &&
          [loLoad, hiLoad].every(load => !hints.listForNode(load.origin.nodeId).some(h => h.key === "form" || h.key === "pad")) &&
          ((sameValue(loLoad.dst, right.lo) && sameValue(hiLoad.dst, right.hi) &&
            !sameValue(loLoad.dst, left.lo) && !sameValue(loLoad.dst, left.hi) && !sameValue(hiLoad.dst, left.hi)) ||
           (sameValue(loLoad.dst, left.lo) && sameValue(hiLoad.dst, left.hi) &&
            !sameValue(loLoad.dst, right.lo) && !sameValue(loLoad.dst, right.hi) && !sameValue(hiLoad.dst, right.hi)));
        if (globalPair) {
          insts.pop();
          finish(branchCmp("!=", left.lo, right.lo, false, op === "==" ? no : yes, low,
            origin, controlNodeId, compareNodeId, "false"));
          start(low);
          insts.push(hiLoad);
          return branchCmp(op, left.hi, right.hi, false, yes, no, synthetic(origin),
            undefined, form === "dir-rm" || form === "dir-r" ? compareNodeId : undefined);
        }
        if (right.lo.kind === "imm" && right.hi.kind === "imm" &&
            (right.lo.value & 0xffff) === (right.hi.value & 0xffff) &&
            (right.lo.value & 0xffff) !== 0 &&
            left.lo.kind !== "imm" && left.hi.kind !== "imm") {
          finish(branchCmp("!=", left.lo, right.lo, false, op === "==" ? no : yes, low,
            origin, controlNodeId, compareNodeId, "false"));
          start(low);
          return branchCmp(op, left.hi, left.lo, false, yes, no, synthetic(origin));
        }
        if (compactWideZero && left.lo.kind === "var" && left.hi.kind === "var") {
          finish(branchCmp("!=", left.lo, right.lo, false, op === "==" ? no : yes, low,
            origin, controlNodeId, compareNodeId, "false"));
          start(low);
          return branchCmp(op, left.hi, right.hi, false, yes, no, synthetic(origin),
            undefined, form === "dir-rm" || form === "dir-r" ? compareNodeId : undefined);
        }
        finish(branchCmp("!=", left.hi, right.hi, false, op === "==" ? no : yes, low,
          origin, controlNodeId, compareNodeId, "false"));
      } else {
        const highOther = newBlock();
        const less = op === "<" || op === "<=";
        // When comparing a non-volatile 32-bit global against a register pair,
        // sink the low-word load into `low` so both `cmp [hi], rHi` and
        // `cmp [lo], rLo` fold directly and share flags across `highOther`.
        let sunkLowLoad: Extract<LirInst, { kind: "load-global" | "load-ind" }> | undefined;
        if (compactWideZero && insts.length >= 2) {
          const prevLo = insts[insts.length - 2];
          const prevHi = insts[insts.length - 1];
          const isPairLoad =
            (prevLo.kind === "load-global" && prevHi.kind === "load-global" &&
             !prevLo.volatile && !prevHi.volatile && prevLo.width === 2 && prevHi.width === 2) ||
            (prevLo.kind === "load-ind" && prevHi.kind === "load-ind" &&
             !prevLo.volatile && !prevHi.volatile && prevLo.width === 2 && prevHi.width === 2 &&
             sameValue(prevLo.addr, prevHi.addr) && prevHi.disp === prevLo.disp + 2);
          if (isPairLoad && prevLo.dst.kind === "vreg" && prevHi.dst.kind === "vreg" &&
              !forwardedWideVregs.has(prevLo.dst.id) && !forwardedWideVregs.has(prevHi.dst.id) &&
              (uses.get(prevLo.dst.id)?.length ?? 0) <= 1) {
            const matchLeft = sameValue(prevLo.dst, left.lo) && sameValue(prevHi.dst, left.hi) &&
              !sameValue(prevLo.dst, right.lo) && !sameValue(prevLo.dst, right.hi) &&
              !sameValue(prevHi.dst, right.lo) && !sameValue(prevHi.dst, right.hi);
            const matchRight = sameValue(prevLo.dst, right.lo) && sameValue(prevHi.dst, right.hi) &&
              !sameValue(prevLo.dst, left.lo) && !sameValue(prevLo.dst, left.hi) &&
              !sameValue(prevHi.dst, left.lo) && !sameValue(prevHi.dst, left.hi);
            if (matchLeft || matchRight) {
              insts.splice(insts.length - 2, 1);
              sunkLowLoad = prevLo;
            }
          }
        }
        const prevBlockId = current;
        finish(branchCmp(less ? "<" : ">", left.hi, right.hi, signed, yes, highOther,
          origin, controlNodeId, compareNodeId, "false"));
        start(highOther);
        finish({...branchCmp(less ? ">" : "<", left.hi, right.hi, signed, no, low, synthetic(origin),
          undefined, undefined, "false"), ...(compactWideZero || sunkLowLoad ? {reuseWideFlags:true} : {})});
        start(low);
        if (sunkLowLoad) insts.push(sunkLowLoad);
        let lowZero = right.lo.kind === "imm" && right.lo.value === 0;
        if (!lowZero && compactWideZero && right.lo.kind === "var") {
          const prevBlock = blocks.get(prevBlockId);
          const prevInsts = prevBlock?.insts ?? [];
          for (let k = prevInsts.length - 1; k >= 0; k--) {
            const pi = prevInsts[k];
            if (pi.kind === "call" || pi.kind === "intrinsic") break;
            if (addrTaken.has(right.lo.varId) && (pi.kind === "store-ind" || pi.kind === "store-far")) break;
            if (pi.kind === "mov" && sameValue(pi.dst, right.lo)) {
              if (pi.src.kind === "imm" && pi.src.value === 0) lowZero = true;
              break;
            }
            if (instEffects(pi).defs.some(d => sameValue(d, right.lo))) break;
          }
        }
        const lowOp: CmpOp = compactWideZero && lowZero
          ? (op === "<=" ? "==" : op === ">" ? "!=" : op) : op;
        const cmpForm = [compareNodeId, controlNodeId].flatMap(n => n === undefined ? [] : hints.listForNode(n))
          .find(h => h.key === "form")?.value;
        return branchCmp(lowOp, left.lo, right.lo, false, yes, no, synthetic(origin),
          undefined, cmpForm === "dir-rm" || cmpForm === "dir-r" || (cmpForm === "or" && lowZero) ? compareNodeId : undefined);
      }
      start(low);
      return branchCmp(op, left.lo, right.lo, false, yes, no, synthetic(origin));
    }
    function compareValue(op: CmpOp, dst: Place, left: Pair, right: Pair, signed: boolean,
      origin: Origin, hintNodeId?: number): void {
      const yes = newBlock(), no = newBlock(), done = newBlock();
      finish(compareWide(op, left, right, signed, yes, no, origin, undefined, hintNodeId));
      start(yes);
      mov(dst, imm(1, dst), synthetic(origin));
      finish({ kind: "jump", target: done, origin: synthetic(origin) });
      start(no);
      mov(dst, imm(0, dst), synthetic(origin));
      finish({ kind: "jump", target: done, origin: synthetic(origin) });
      start(done);
    }

    let bitTest: { left: LirVal; mask: LirVal; instructions: LirInst[]; index: number } | undefined;
    block.insts.forEach((inst, i) => {
      const { origin } = inst;
      if (foldedWrites.has(i)) return;
      // Fold scalar computations into an immediately following single-use
      // write, including div/mod and a trailing bit-identity cast.
      const canFoldWrite = (inst.kind === "binary" || inst.kind === "ptr-add" ||
        inst.kind === "unary" || inst.kind === "cast" || inst.kind === "load" ||
        inst.kind === "global-read" ||
        (compactWideZero && inst.kind === "intrinsic" &&
          (inst.name === "dos_get_es" || inst.name === "dos_get_ss" || inst.name === "dos_get_ds" || inst.name === "dos_es_load16" || inst.name === "dos_es_load8" || inst.name === "dos_ds_load16"))) && inst.dst !== undefined && !isWide(inst.dst) &&
        !(inst.kind === "binary" && typeWidthBytes(inst.operandType) === 4) &&
        !(inst.kind === "unary" && isWide(inst.src));
      const next = block.insts[i + 1], next2 = block.insts[i + 2];
      let write: Extract<HirInst, { kind: "var-write" }> | undefined;
      // Address-of is a computation, not a read of the frame object. Keep
      // its destination through a chain of word-sized representation-only
      // casts, so LEA can write the bound register directly. Do not drop
      // any observable/intermediate use or cast-attached hint.
      if (inst.kind === "var-read" && !typesEqual(inst.type, hirVarTypes.get(inst.varId)!) &&
          typeWidthBytes(inst.type) === 2) {
        let src = inst.dst, j = i + 1;
        while (singleUse(src) === j) {
          const cast = block.insts[j];
          if (cast?.kind !== "cast" || cast.src !== src ||
              typeWidthBytes(cast.fromType) !== 2 || typeWidthBytes(cast.toType) !== 2 ||
              hints.listForNode(cast.origin.nodeId).some(h => h.key !== "loc")) break;
          src = cast.dst;
          j++;
        }
        const target = block.insts[j];
        if (singleUse(src) === j && target?.kind === "var-write" && target.src === src &&
            typeWidthBytes(target.type) === 2 &&
            (!preservesLegacyBodyEncoding(hir) ||
             [target.hintNodeId, origin.nodeId].some(n => n !== undefined &&
               hints.listForNode(n).some(h => h.key === "form" && h.value === "lea")))) {
          write = target;
          for (let k = i + 1; k <= j; k++) foldedWrites.add(k);
        }
      }
      if (!write && canFoldWrite && next?.kind === "var-write" && next.src === inst.dst &&
          (singleUse(inst.dst) === i + 1 ||
            (localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u =>
              u.index === i + 1 || (u.index > i + 1 && !writtenBetween(next.varId, i + 1, u.index)))))) {
        write = next;
        foldedWrites.add(i + 1);
        if (singleUse(inst.dst) !== i + 1) aliases.set(inst.dst, variable(next.varId));
      } else if (canFoldWrite && inst.kind !== "cast" &&
          next?.kind === "cast" && typeWidthBytes(next.fromType) === typeWidthBytes(next.toType) &&
          next.src === inst.dst && singleUse(inst.dst) === i + 1 &&
          next2?.kind === "var-write" && next2.src === next.dst && singleUse(next.dst) === i + 2) {
        write = next2;
        foldedWrites.add(i + 1);
        foldedWrites.add(i + 2);
      }
      const destination = (id: VReg): Place => write ? variable(write.varId) : vreg(id);
      const returnForm = block.term.kind === "return" && inst.kind === "binary" &&
        block.term.value === inst.dst && ["inc", "dec"].includes(
          hints.listForNode(block.term.origin.nodeId).find(h => h.key === "form")?.value ?? "");
      const hintNodeId = write?.hintNodeId ?? (returnForm ? block.term.origin.nodeId : origin.nodeId);

      switch (inst.kind) {
        case "const":
          if (isWide(inst.dst)) {
            const src = constantPair(inst.value, isSignedType(inst.type));
            wideAliases.set(inst.dst, src);
            if (!localUses(inst.dst)) movPair(wideRegs.get(inst.dst)!, src, origin);
          } else {
            const src = imm(inst.value, valueShape(inst.type));
            aliases.set(inst.dst, src);
            if (!localUses(inst.dst)) mov(vreg(inst.dst), src, origin);
          }
          break;
        case "var-read": {
          if (!typesEqual(inst.type, hirVarTypes.get(inst.varId)!)) {
            const addrInst: LirInst = {
              kind: "mov",
              dst: destination(inst.dst),
              src: { kind: "var", varId: inst.varId, width: 2, signed: false },
              hintNodeId,
              origin,
            };
            addrOfInsts.add(addrInst);
            insts.push(addrInst);
            break;
          }
          if (isWide(inst.dst) && forwardedWideVars.has(inst.varId)) {
            wideAliases.set(inst.dst, forwardedWideVars.get(inst.varId)!);
            break;
          }
          const aliasable = localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u =>
            !writtenBetween(inst.varId, i, u.index));
          if (isWide(inst.dst)) {
            const src = varPair(inst.varId);
            if (aliasable) wideAliases.set(inst.dst, src);
            else movPair(wideRegs.get(inst.dst)!, src, origin);
          } else {
            const src = variable(inst.varId);
            if (aliasable) aliases.set(inst.dst, src);
            else mov(vreg(inst.dst), src, origin);
          }
          break;
        }
        case "var-write": {
          const writeOrder = isWide(inst.src) ? hints.consume("lir", inst.hintNodeId ?? origin.nodeId, "order") : undefined;
          if (isWide(inst.src)) {
            const d = varPair(inst.varId), s = pair(inst.src);
            const wu = compactWideZero ? wideVarUses.get(inst.varId) : undefined;
            const hv = hir.vars.find(v => v.id === inst.varId);
            if (compactWideZero && !writeOrder && wu && wu.writes === 1 && wu.reads.length > 0 &&
                hv && !hv.isParam && !addrTaken.has(inst.varId) &&
                !hints.listForNode(hv.declNodeId).length &&
                s.lo.kind === "vreg" && s.hi.kind === "vreg" &&
                wu.reads.every(r => r.blockId === block.id && r.index > i)) {
              forwardedWideVars.set(inst.varId, s);
              if (wu.reads.length > 1) {
                forwardedWideVregs.add(s.lo.id);
                forwardedWideVregs.add(s.hi.id);
              }
              break;
            }
            if (writeOrder === "rtl") {
              mov(d.hi, s.hi, origin, inst.hintNodeId);
              mov(d.lo, s.lo, synthetic(origin));
            } else movPair(d, s, origin, inst.hintNodeId);
          } else mov(variable(inst.varId), val(inst.src), origin, inst.hintNodeId);
          break;
        }
        case "binary": {
          const evalOrder = hints.consume("lir", origin.nodeId, "order") ?? "ltr";
          const signed = isSignedType(inst.operandType), op = inst.op;
          if (typeWidthBytes(inst.operandType) === 4) {
            const left = pair(inst.left);
            if (op === "<<" || op === ">>") {
              const count = isWide(inst.right) ? pair(inst.right).lo : val(inst.right);
              const high = isWide(inst.right) ? pair(inst.right).hi : imm(0);
              const dst = wideRegs.get(inst.dst)!;
              const use = singleUse(inst.dst);
              const trunc = use === undefined ? undefined : block.insts[use];
              if (op === "<<" && trunc?.kind === "cast" && trunc.src === inst.dst &&
                  typeWidthBytes(trunc.fromType) === 4 && typeWidthBytes(trunc.toType) === 2) {
                // Low-word left shifts never depend on the high input word.
                // Match the wide variable-shift count's five-bit masking.
                insts.push({ kind: "shift", op: "shl", dst: dst.lo, value: left.lo,
                  count: count.kind === "imm" ? imm(count.value & 31, count) : count, origin });
              } else if (count.kind !== "imm" || high.kind !== "imm" || high.value !== 0 ||
                  !Number.isInteger(count.value) || count.value < 0 || count.value > 31) {
                insts.push({ kind: "shift-pair-var", op: op === "<<" ? "shl" : signed ? "sar" : "shr",
                  dstLo: dst.lo, dstHi: dst.hi, srcLo: left.lo, srcHi: left.hi, count, origin });
              } else if (count.value === 0) movPair(dst, left, origin);
              else if (op === "<<" && count.value === 16 && !write && localUses(inst.dst) &&
                  (uses.get(inst.dst) ?? []).every(u => stable(left.lo, i, u.index))) {
                wideAliases.set(inst.dst, { lo: imm(0), hi: left.lo });
              } else if (compactWideZero && op === ">>" && count.value === 16 && !write && localUses(inst.dst) &&
                  (uses.get(inst.dst) ?? []).length > 0 &&
                  (uses.get(inst.dst) ?? []).every(u => {
                    const c = block.insts[u.index];
                    return c?.kind === "cast" && c.src === inst.dst &&
                      typeWidthBytes(c.fromType) === 4 && typeWidthBytes(c.toType) === 2 &&
                      stable(left.hi, i, u.index);
                  })) {
                wideAliases.set(inst.dst, { lo: left.hi, hi: imm(0) });
              } else insts.push({ kind: "shift-pair", op: op === "<<" ? "shl" : signed ? "sar" : "shr",
                dstLo: dst.lo, dstHi: dst.hi, srcLo: left.lo, srcHi: left.hi, count: count.value, origin });
              break;
            }
            const right = pair(inst.right);
            switch (op) {
              case "==": case "!=": case "<": case "<=": case ">": case ">=":
                compareValue(op, destination(inst.dst), left, right, signed, origin, hintNodeId);
                break;
              case "+": case "-": {
                const dst = wideRegs.get(inst.dst)!;
                insts.push({ kind: "alu-pair", op: op === "+" ? "add" : "sub",
                  dstLo: dst.lo, dstHi: dst.hi, leftLo: left.lo, leftHi: left.hi,
                  rightLo: right.lo, rightHi: right.hi, origin });
                break;
              }
              case "*": {
                const dst = wideRegs.get(inst.dst)!;
                const leftExtension = extended16.get(inst.left), rightExtension = extended16.get(inst.right);
                const widening16 = leftExtension !== undefined && leftExtension === rightExtension;
                let leftLo = left.lo, leftHi = left.hi, rightLo = right.lo, rightHi = right.hi;
                if (widening16) {
                  // A widening 16x16->32 multiply only reads the low 16-bit
                  // inputs; drop dead single-use sext16to32 instructions.
                  const elideSext = (vregId: VReg, curLo: LirVal, curHi: LirVal): [LirVal, LirVal] => {
                    if (singleUse(vregId) !== i) return [curLo, curHi];
                    const idx = insts.findIndex(x => x.kind === "sext16to32" && sameValue(x.dstLo, curLo) && sameValue(x.dstHi, curHi));
                    if (idx < 0) return [curLo, curHi];
                    const sx = insts[idx] as Extract<LirInst, { kind: "sext16to32" }>;
                    const sxAddrTaken = sx.src.kind === "var" && addrTaken.has(sx.src.varId);
                    if (!insts.slice(idx + 1).some(later =>
                        instEffects(later).defs.some(d => sameValue(d, sx.src)) ||
                        (sxAddrTaken && (later.kind === "call" || later.kind === "intrinsic" || later.kind === "store-ind" || later.kind === "store-far")))) {
                      insts.splice(idx, 1);
                      return [sx.src, imm(0)];
                    }
                    return [curLo, curHi];
                  };
                  [leftLo, leftHi] = elideSext(inst.left, leftLo, leftHi);
                  [rightLo, rightHi] = elideSext(inst.right, rightLo, rightHi);
                }
                insts.push({ kind: "mul-wide", dstLo: dst.lo, dstHi: dst.hi,
                  leftLo, leftHi, rightLo, rightHi,
                  signed: widening16 ? leftExtension : signed, widening16, origin });
                break;
              }
              case "/": case "%": {
                const dst = wideRegs.get(inst.dst)!;
                insts.push({ kind: "divmod-wide", op: op === "/" ? "div" : "mod",
                  dstLo: dst.lo, dstHi: dst.hi, leftLo: left.lo, leftHi: left.hi,
                  rightLo: right.lo, rightHi: right.hi, signed, origin });
                break;
              }
              case "&": case "|": case "^": {
                const dst = wideRegs.get(inst.dst)!;
                const simp = (a: LirVal, b: LirVal): LirVal | undefined => {
                  if (op === "|" || op === "^") {
                    if (a.kind === "imm" && a.value === 0) return b;
                    if (b.kind === "imm" && b.value === 0) return a;
                  }
                  return undefined;
                };
                const simLo = simp(left.lo, right.lo);
                const simHi = simp(left.hi, right.hi);
                if (simLo && simHi && !write && localUses(inst.dst) &&
                    (uses.get(inst.dst) ?? []).every(u => stable(simLo, i, u.index) && stable(simHi, i, u.index))) {
                  wideAliases.set(inst.dst, { lo: simLo, hi: simHi });
                } else {
                  if (simLo) mov(dst.lo, simLo, origin, hintNodeId);
                  else insts.push({ kind: "alu", op, dst: dst.lo, left: left.lo, right: right.lo, evalOrder, hintNodeId, origin });
                  if (simHi) mov(dst.hi, simHi, synthetic(origin));
                  else insts.push({ kind: "alu", op, dst: dst.hi, left: left.hi, right: right.hi, evalOrder, origin: synthetic(origin) });
                }
                break;
              }
              default: unsupported(origin, "unsupported 32-bit binary operation " + op);
            }
            break;
          }
          const dst = destination(inst.dst), left = val(inst.left), right = val(inst.right);
          const term = block.term;
          if (op === "&" && term.kind === "branch" &&
              (term.cond.kind === "truth" ? term.cond.value === inst.dst :
                (term.cond.op === "==" || term.cond.op === "!=") && term.cond.left === inst.dst) &&
              singleUse(inst.dst) === block.insts.length &&
              stable(left, i, block.insts.length) && stable(right, i, block.insts.length)) {
            // The RHS zero may be evaluated after the AND. Wait until the
            // terminator to confirm its immediate alias before removing it.
            bitTest = { left, mask: right, instructions: insts, index: insts.length };
          }
          switch (op) {
            case "+": case "-": case "&": case "|": case "^":
              insts.push({ kind: "alu", op, dst, left, right, evalOrder, hintNodeId, origin });
              break;
            case "<<": case ">>":
              insts.push({ kind: "shift", op: op === "<<" ? "shl" : signed ? "sar" : "shr",
                dst, value: left, count: right, hintNodeId, origin });
              break;
            case "*": {
              // Two equal-signedness byte extensions can be replaced by the
              // full AL*r/m8 product in AX (including unsigned 0xff*0xff).
              const byteExtension = (id: VReg, v: LirVal) => {
                if (singleUse(id) !== i) return undefined;
                const ci = block.insts.findIndex(h=>h.kind === "cast" && h.dst === id);
                if (ci < 0) return undefined;
                const cast = block.insts[ci];
                if (cast.kind !== "cast" || typeWidthBytes(cast.fromType) !== 1 || typeWidthBytes(cast.toType) !== 2 ||
                    hints.listForNode(cast.origin.nodeId).length) return undefined;
                const ext = insts.find(h=>h.kind === "extend" && sameValue(h.dst,v));
                if (ext?.kind !== "extend" || ext.dst.kind !== "vreg" || !stable(ext.src,ci,i) || ext.src.width !== 1) return undefined;
                return ext;
              };
              const l = byteExtension(inst.left,left), r = byteExtension(inst.right,right);
              const mulHints = [...hints.listForNode(origin.nodeId),...hints.listForNode(hintNodeId)].filter(h => h.key !== "loc");
              if (l && r && l.mode === r.mode && l.mode !== "trunc" &&
                  (!mulHints.length || l.mode === "sext" && mulHints.every(h=>h.key === "form" && h.value === "imul"))) {
                insts.splice(insts.indexOf(l),1);
                insts.splice(insts.indexOf(r),1);
                insts.push({kind:"mul",dst,left:l.src,right:r.src,signed:l.mode === "sext",hintNodeId,origin});
              } else insts.push({kind:"mul",dst,left,right,signed,hintNodeId,origin});
              break;
            }
            case "/": case "%":
              insts.push({ kind: "divmod", op: op === "/" ? "div" : "mod", dst, left, right, signed, ...(hintNodeId !== undefined ? { hintNodeId } : {}), origin });
              break;
            default: insts.push({ kind: "cmp-val", op, dst, left, right, signed, ...{ hintNodeId }, origin });
          }
          break;
        }
        case "unary": {
          if (isWide(inst.src)) {
            const src = pair(inst.src);
            if (inst.op === "lognot") compareValue("==", destination(inst.dst), src, constantPair(0, false), false, origin);
            else {
              const dst = wideRegs.get(inst.dst)!;
              if (inst.op === "neg") insts.push({ kind: "alu-pair", op: "sub",
                dstLo: dst.lo, dstHi: dst.hi, leftLo: imm(0), leftHi: imm(0), rightLo: src.lo, rightHi: src.hi, origin });
              else insts.push({ kind: "unary", op: "bitnot", dst: dst.lo, src: src.lo, hintNodeId, origin },
                { kind: "unary", op: "bitnot", dst: dst.hi, src: src.hi, origin: synthetic(origin) });
            }
          } else {
            const dst = destination(inst.dst), src = val(inst.src);
            const use = singleUse(inst.dst);
            // A negative literal is represented as unary negation in HIR.
            // Keep direct stack-call constants immediate so selection can
            // choose the sign-extended PUSH encoding.
            if (inst.op === "neg" && src.kind === "imm" && !write && use !== undefined &&
                (block.insts[use]?.kind === "call" ||
                  use === block.insts.length && block.term.kind === "branch" && block.term.cond.kind === "cmp") &&
                !hints.listForNode(origin.nodeId).length) {
              const bits = (-src.value) & (dst.width === 1 ? 0xff : 0xffff);
              const shift = dst.width === 1 ? 24 : 16;
              aliases.set(inst.dst, imm(dst.signed ? (bits << shift) >> shift : bits, dst));
              break;
            }
            if (inst.op === "lognot") insts.push({ kind: "cmp-val", op: "==", dst, left: src, right: imm(0, src), signed: false, ...{ hintNodeId }, origin });
            else insts.push({ kind: "unary", op: inst.op, dst, src, hintNodeId, origin });
          }
          break;
        }
        case "cast": {
          hints.consume("lir", origin.nodeId, "order");
          const from = typeWidthBytes(inst.fromType), to = typeWidthBytes(inst.toType);
          const signed = isSignedType(inst.fromType);
          if (compactWideZero && from === to && !write && localUses(inst.dst) &&
              !hints.listForNode(origin.nodeId).length &&
              inst.fromType.kind === "ptr" && inst.toType.kind === "ptr" &&
              isFarPtrType(inst.fromType) === isFarPtrType(inst.toType) &&
              addresses.has(inst.src)) {
            addresses.set(inst.dst, addresses.get(inst.src)!);
            break;
          }
          if (from === 4 && to === 4) {
            const src = pair(inst.src);
            const producer = producers.get(inst.src);
            // A representation-only 4-byte conversion (far pointer cast, signedness
            // cast, or uint32_t <-> far pointer) needs no pair copy when stable.
            if (!write && localUses(inst.dst) && !hints.listForNode(origin.nodeId).some(h => h.key !== "order") &&
                (producer?.kind === "intrinsic" && producer.name === "dos_make_far_ptr" || compactWideZero) &&
                (uses.get(inst.dst) ?? []).every(u => stable(src.lo, i, u.index) && stable(src.hi, i, u.index)))
              wideAliases.set(inst.dst, src);
            else movPair(wideRegs.get(inst.dst)!, src, origin);
            const extension = extended16.get(inst.src);
            if (extension !== undefined) extended16.set(inst.dst, extension);
          } else if (to === 4) {
            let src = val(inst.src);
            const dst = wideRegs.get(inst.dst)!;
            if (inst.fromType.kind === "ptr" && !isFarPtrType(inst.fromType) && isFarPtrType(inst.toType)) {
              insts.push({ kind: "near-to-far", dstLo: dst.lo, dstHi: dst.hi, src,
                seg: inst.fromType.provenance === "ss" ? "ss" : "ds", origin });
              break;
            }
            if (src.kind === "imm") {
              const wideVal = from === 1
                ? (signed ? (src.value << 24) >> 24 : src.value & 0xff)
                : (signed ? (src.value << 16) >> 16 : src.value & 0xffff);
              const pairVal = constantPair(wideVal, isSignedType(inst.toType));
              if (!write && localUses(inst.dst)) wideAliases.set(inst.dst, pairVal);
              else movPair(dst, pairVal, origin);
              break;
            }
            if (from === 1) {
              const tmp = fresh({ ...word, signed });
              insts.push({ kind: "extend", mode: signed ? "sext" : "zext", dst: tmp, src, origin: synthetic(origin) });
              src = tmp;
            }
            extended16.set(inst.dst, signed);
            if (signed) insts.push({ kind: "sext16to32", dstLo: dst.lo, dstHi: dst.hi, src, origin });
            else if (!write && localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u => stable(src, i, u.index)))
              wideAliases.set(inst.dst, { lo: src, hi: imm(0) });
            else movPair(dst, { lo: src, hi: imm(0) }, origin);
          } else if (from === 4) {
            const src = pair(inst.src).lo, dst = destination(inst.dst);
            if (to === 2) {
              if (compactWideZero && !write && localUses(inst.dst) &&
                  !hints.listForNode(origin.nodeId).length &&
                  (uses.get(inst.dst) ?? []).every(u => stable(src, i, u.index)))
                aliases.set(inst.dst, { ...src, signed: isSignedType(inst.toType) });
              else mov(dst, src, origin, hintNodeId);
            } else if (src.kind === "imm") {
              const narrowed = imm(src.value & 0xff, dst);
              if (!write && localUses(inst.dst)) aliases.set(inst.dst, narrowed);
              else mov(dst, narrowed, origin, hintNodeId);
            } else insts.push({ kind: "extend", mode: "trunc", dst, src, origin });
          } else {
            const src = val(inst.src);
            if (from === to) {
              if (!write && localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u => stable(src, i, u.index)))
                aliases.set(inst.dst, { ...src, signed: isSignedType(inst.toType) });
              else mov(destination(inst.dst), src, origin, hintNodeId);
            } else if (from === 2 && src.kind === "imm") {
              const dst = destination(inst.dst), narrowed = imm(src.value & 0xff, dst);
              if (!write && localUses(inst.dst)) aliases.set(inst.dst, narrowed);
              else mov(dst, narrowed, origin, hintNodeId);
            } else insts.push({ kind: "extend", mode: from === 2 ? "trunc" : signed ? "sext" : "zext",
              dst: destination(inst.dst), src, ...{ hintNodeId }, origin });
          }
          break;
        }
        case "ptr-add": {
          const far = isFarPtrType(inst.type);
          const baseEntry = !far ? addresses.get(inst.base) : undefined;
          const base = far ? pair(inst.base).lo : (baseEntry ? baseEntry.addr : val(inst.base));
          const baseDisp = baseEntry ? baseEntry.disp : 0;
          const seg = far ? pair(inst.base).hi : baseEntry?.seg;
          const idx = isWide(inst.index) ? pair(inst.index).lo : val(inst.index);
          const dst = far ? wideRegs.get(inst.dst)!.lo : destination(inst.dst);
          const evalOrder = hints.consume("lir", origin.nodeId, "order") ?? "ltr";
          const scaleHints = [hintNodeId, origin.nodeId, scaleHintOwners.get(inst.dst)].flatMap(id => id === undefined ? [] : hints.listForNode(id));
          const scalingHint = scaleHints.find(h => h.key === "form" && (h.value === "imul" || h.value === "shift" || h.value === "shift-add" || h.value === "cache-index"))
            ?? scaleHints.find(h => h.key === "loc" && h.targetKind === "expr");
          const addOrigin = scalingHint?.nodeId === origin.nodeId ? synthetic(origin) : origin;
          const addHintNodeId = scalingHint?.nodeId === hintNodeId ? undefined : hintNodeId;
          const wrapDisp = (n: number): number => {
            const d = n & 0xffff;
            return d > 32767 ? d - 65536 : d;
          };
          const useSites = uses.get(inst.dst) ?? [];
          let use = Math.max(...useSites.map(u => u.index));
          const isSameProvPtrCast = (c: HirInst | undefined, srcVreg: VReg): c is Extract<HirInst, { kind: "cast" }> =>
            Boolean(compactWideZero && c?.kind === "cast" && c.src === srcVreg &&
              c.fromType.kind === "ptr" && c.toType.kind === "ptr" &&
              isFarPtrType(c.fromType) === isFarPtrType(c.toType) &&
              !hints.listForNode(c.origin.nodeId).length);
          const canDefer = useSites.length > 0 && !write && useSites.every(u => {
            const consumer = block.insts[u.index];
            if (u.block !== block.id || u.index <= i) return false;
            if (((consumer?.kind === "load" || consumer?.kind === "store") && consumer.addr === inst.dst) ||
                (consumer?.kind === "ptr-add" && consumer.base === inst.dst && !isFarPtrType(consumer.type)))
              return true;
            if (isSameProvPtrCast(consumer, inst.dst)) {
              const castUses = uses.get(consumer.dst) ?? [];
              if (!castUses.length) return false;
              for (const cu of castUses) {
                const cc = block.insts[cu.index];
                if (cu.block !== block.id || cu.index <= u.index ||
                    !((cc?.kind === "load" || cc?.kind === "store") && cc.addr === consumer.dst))
                  return false;
                if (cu.index > use) use = cu.index;
              }
              return true;
            }
            return false;
          });
          let delta = idx;
          let op: "+" | "-" = inst.sub ? "-" : "+";
          if (idx.kind === "imm") {
            const signedBytes = (inst.sub ? -idx.value : idx.value) * inst.elemSize;
            const totalDisp = wrapDisp(baseDisp + signedBytes);
            if (!far && base.kind === "imm" && !write && localUses(inst.dst) &&
                !hints.listForNode(hintNodeId).some(h => h.key === "form" || h.key === "pad")) {
              aliases.set(inst.dst, imm((base.value + totalDisp) & 0xffff, dst));
              break;
            }
            if (canDefer && base.kind !== "imm" && stable(base, i, use!) && (!seg || stable(seg, i, use!))) {
              addresses.set(inst.dst, { addr: base, disp: totalDisp,
                ...(seg ? { seg: place(seg, origin), segKeyId: baseEntry?.segKeyId ?? segmentKey(seg, i) } : {}) });
              break;
            }
            if (baseEntry) {
              delta = imm(totalDisp & 0xffff, dst);
              op = "+";
            } else {
              delta = imm((idx.value * inst.elemSize) & 0xffff, dst);
            }
          } else {
            if (inst.elemSize !== 1) {
              const scaled = fresh(word);
              if (scalingHint) scalingHintNodes.add(scalingHint.nodeId);
              const scaleHintNodeId = scalingHint?.nodeId;
              if (!["imul", "shift", "shift-add"].includes(scalingHint?.value ?? "") && (inst.elemSize === 2 || inst.elemSize === 4 || inst.elemSize === 8))
                insts.push({ kind: "shift", op: "shl", dst: scaled, value: idx,
                  count: imm(Math.log2(inst.elemSize)), hintNodeId: scaleHintNodeId, origin: synthetic(origin) });
              else insts.push({ kind: "mul", dst: scaled, left: idx, right: imm(inst.elemSize), signed: false,
                hintNodeId: scaleHintNodeId, origin: synthetic(origin) });
              delta = scaled;
            }
            if (!far && !inst.sub && !baseEntry && base.kind === "imm" && canDefer && stable(delta, i, use!)) {
              addresses.set(inst.dst, { addr: place(delta, origin), disp: wrapDisp(base.value) });
              break;
            }
            if (baseEntry && baseDisp !== 0) {
              if (compactWideZero && !far && !inst.sub && canDefer &&
                  base.kind === "var" && hir.vars.some(d => d.id === base.varId && d.arrayBytes !== undefined) &&
                  stable(base, i, use) && stable(delta, i, use)) {
                insts.push({ kind: "alu", op: "+", dst, left: base, right: delta,
                  evalOrder, hintNodeId: addHintNodeId, origin: addOrigin });
                addresses.set(inst.dst, { addr: dst, disp: baseDisp });
                break;
              }
              const materialized = fresh(word);
              insts.push({ kind: "alu", op: "+", dst: materialized, left: base, right: imm(baseDisp & 0xffff),
                evalOrder: "ltr", origin: synthetic(origin) });
              insts.push({ kind: "alu", op, dst, left: materialized, right: delta,
                evalOrder, hintNodeId: addHintNodeId, origin: addOrigin });
              if (seg) mov(wideRegs.get(inst.dst)!.hi, seg, synthetic(origin));
              break;
            }
          }
          insts.push({ kind: "alu", op, dst, left: base, right: delta,
            evalOrder, hintNodeId: addHintNodeId, origin: addOrigin });
          if (seg) mov(wideRegs.get(inst.dst)!.hi, seg, synthetic(origin));
          break;
        }
        case "global-read": {
          const dsts = isWide(inst.dst) ? [wideRegs.get(inst.dst)!.lo, wideRegs.get(inst.dst)!.hi] : [destination(inst.dst)];
          dsts.forEach((dst, half) => insts.push({ kind: "load-global", dst, address: inst.address + 2 * half,
            width: dst.width, volatile: inst.volatile, hintNodeId: half ? undefined : hintNodeId,
            origin: half ? synthetic(origin) : origin }));
          break;
        }
        case "global-write":
          words(inst.src).forEach((src, half) => insts.push({ kind: "store-global", src, address: inst.address + 2 * half,
            width: src.width, volatile: inst.volatile, hintNodeId: half ? undefined : hintNodeId,
            origin: half ? synthetic(origin) : origin }));
          break;
        case "load": case "store": {
          const direct = !isWide(inst.addr) && hir.vregTypes.get(inst.addr)?.kind === "ptr" &&
            (hir.vregTypes.get(inst.addr) as Extract<V2Type, { kind: "ptr" }>).provenance === "ds" &&
            val(inst.addr).kind === "imm" ? val(inst.addr) : undefined;
          if (direct?.kind === "imm") {
            const values = inst.kind === "load"
              ? isWide(inst.dst) ? [wideRegs.get(inst.dst)!.lo, wideRegs.get(inst.dst)!.hi] : [destination(inst.dst)]
              : words(inst.src);
            values.forEach((v, half) => {
              const common = { address: (direct.value + 2 * half) & 0xffff, width: v.width,
                volatile: inst.volatile, origin: half ? synthetic(origin) : origin };
              if (inst.kind === "load") insts.push({ kind: "load-global", dst: v as Place, ...common });
              else insts.push({ kind: "store-global", src: v, ...common });
            });
            break;
          }
          const { addr, disp, seg, segKeyId } = address(inst.addr, origin, i, inst.isFar ?? isFarPtrType(hir.vregTypes.get(inst.addr)!));
          const values = inst.kind === "load"
            ? isWide(inst.dst) ? [wideRegs.get(inst.dst)!.lo, wideRegs.get(inst.dst)!.hi] : [destination(inst.dst)]
            : words(inst.src);
          values.forEach((value, half) => {
            const at = disp + 2 * half, width = value.width;
            const partOrigin = half || scalingHintNodes.has(origin.nodeId) ? synthetic(origin) : origin;
            if (seg && segKeyId) {
              if (inst.kind === "load") insts.push({ kind: "load-far", dst: value as Place, off: addr, seg,
                disp: at, width, segKeyId, hintNodeId: half || scalingHintNodes.has(origin.nodeId) ? undefined : origin.nodeId, origin: partOrigin });
              else insts.push({ kind: "store-far", src: value, off: addr, seg, disp: at, width, segKeyId,
                hintNodeId: half || scalingHintNodes.has(origin.nodeId) ? undefined : origin.nodeId, origin: partOrigin });
            } else if (inst.kind === "load") insts.push({ kind: "load-ind", dst: value as Place, addr,
              disp: at, width, volatile: inst.volatile, origin: partOrigin });
            else insts.push({ kind: "store-ind", src: value, addr, disp: at, width, volatile: inst.volatile, origin: partOrigin });
          });
          break;
        }
        case "call": {
          hints.consume("lir", origin.nodeId, "order");
          const dsts = inst.dst === undefined ? undefined : wideRegs.get(inst.dst);
          let indirect: Extract<LirInst,{kind:"call"}>["indirect"];
          if (inst.indirect) {
            const v = val(inst.indirect.value);
            indirect = {...inst.indirect,value:v};
            // A far callback in a BP pair can be consumed directly. The
            // HIR address-taken proof still pins both words in the frame.
            const address = insts.find(x=>x.kind === "mov" && isAddrOfInst(x) && sameValue(x.dst,v));
            if (inst.indirect.slot && inst.indirect.segment === "ss" && inst.callLayout.returnKind === "far" &&
                singleUse(inst.indirect.value) === i && address?.kind === "mov" && address.src.kind === "var" && wideVars.has(address.src.varId)) {
              const p = varPair(address.src.varId);
              indirect = {...indirect,value:p.lo,frameHi:p.hi};
              insts.splice(insts.indexOf(address),1);
            }
          }
          const stageHint = hints.consume("lir", inst.origin.nodeId, "stage");
          insts.push({ kind: "call", dst: dsts?.lo ?? (inst.dst === undefined ? undefined : vreg(inst.dst)),
            dstHi: dsts?.hi, callee: inst.callee, asmTarget: inst.asmTarget, farTarget: inst.farTarget,
            ...(indirect ? {indirect} : {}),
            ...(inst.sameSegmentFar ? { sameSegmentFar: true } : {}),
            ...(stageHint ? { stage: stageHint } : {}),
            args: inst.args.flatMap(words), registerArgTypes: inst.argTypes.slice(0, inst.callLayout.registers.length), ...(inst.argNodeIds ? { registerArgNodeIds: inst.argNodeIds.slice(0, inst.callLayout.registers.length) } : {}), stackArgBytes: inst.argTypes.slice(inst.callLayout.registers.length).map(t => typeWidthBytes(t) as 1 | 2 | 4), callLayout: inst.callLayout, returnBytes: typeWidthBytes(inst.returnType), origin });
          break;
        }
        case "intrinsic": {
          const dsts = inst.dst === undefined ? undefined : wideRegs.get(inst.dst);
          if (inst.dst !== undefined && foldedCtorSegments.has(inst.dst)) break;
          if (dsts && inst.name === "casm_make32") {
            const loV = val(inst.args[1]), hiV = val(inst.args[0]);
            if (inst.dst !== undefined && localUses(inst.dst) &&
                (uses.get(inst.dst) ?? []).every(u => stable(loV, i, u.index) && stable(hiV, i, u.index))) {
              wideAliases.set(inst.dst, { lo: loV, hi: hiV });
            } else {
              insts.push({ kind: "mov", dst: dsts.lo, src: loV, origin });
              insts.push({ kind: "mov", dst: dsts.hi, src: hiV, origin });
            }
            break;
          }
          if (dsts && inst.name === "dos_make_far_ptr") {
            const segment = foldedCtorSegments.get(inst.args[0]);
            if (segment) {
              insts.push({ kind: "near-to-far", dstLo: dsts.lo, dstHi: dsts.hi,
                src: val(inst.args[1]), seg: segment, origin });
              break;
            }
          }
          if (dsts && inst.name !== "dos_far_read32" && inst.name !== "dos_relocated_address" && inst.name !== "dos_make_far_ptr" &&
              inst.name !== "casm_repne_scasb" && inst.name !== "casm_lodsb" &&
              inst.name !== "dos_query_max_conventional_bytes")
            unsupported(origin, "wide intrinsic return value");
          insts.push({ kind: "intrinsic", name: inst.name, dst: dsts?.lo ?? (inst.dst === undefined ? undefined : destination(inst.dst)),
            dstHi: dsts?.hi, args: inst.args.flatMap(words), origin });
          break;
        }
      }
    });

    const term = block.term;
    switch (term.kind) {
      case "jump": finish(term); break;
      case "return": {
        const result = term.value === undefined ? [] : words(term.value);
        finish({ kind: "return", value: result[0], valueHi: result[1], origin: term.origin });
        break;
      }
      case "branch": {
        const cond = term.cond;
        if (cond.kind === "cmp" && cond.compareNodeId !== undefined)
          hints.consume("lir", cond.compareNodeId, "order");
        const op = cond.kind === "cmp" ? cond.op : "!=";
        const id = cond.kind === "cmp" ? cond.left : cond.value;
        const rhs = cond.kind === "cmp" ? (!isWide(cond.right) ? val(cond.right) : undefined) : imm(0);
        if (bitTest && (op === "==" || op === "!=") && rhs?.kind === "imm" && rhs.value === 0) {
          bitTest.instructions.splice(bitTest.index, 1);
          finish({ kind: "branch-test", op, left: bitTest.left, mask: bitTest.mask, trueTarget: term.trueTarget, falseTarget: term.falseTarget,
            fallthrough: "true", controlNodeId: term.controlNodeId, compareNodeId: cond.compareNodeId, origin: term.origin });
        } else if (isWide(id)) {
          finish(compareWide(op, pair(id), cond.kind === "cmp" ? pair(cond.right) : constantPair(0, false),
            isSignedType(cond.operandType), term.trueTarget, term.falseTarget, term.origin, term.controlNodeId, cond.compareNodeId));
        } else {
          const left = val(id);
          finish(branchCmp(op, left, cond.kind === "cmp" ? val(cond.right) : imm(0, left),
            cond.kind === "cmp" && isSignedType(cond.operandType), term.trueTarget, term.falseTarget,
            term.origin, term.controlNodeId, cond.compareNodeId));
        }
        break;
      }
      case "switch": {
        const hint = term.controlNodeId === undefined ? undefined : hints.consume("lir", term.controlNodeId, "switch");
        const minVal = Math.min(...term.cases.map(c => c.value)), maxVal = Math.max(...term.cases.map(c => c.value));
        const span = maxVal - minVal;
        const wide = isWide(term.value);
        const dense = hint === "dense" || (!hint && !wide && term.cases.length >= 3 &&
          span + 1 <= 2 * term.cases.length && span <= 64);
        if (dense) {
          if (!term.cases.length || span > 255 || wide)
            failV2({ pass: "lir", code: "LIR_ILLEGAL_SWITCH", message: "dense switch requires a nonempty word-sized case range of at most 256 entries",
              nodeId: term.controlNodeId, span: term.origin.span });
          const targets = new Map(term.cases.map(c => [c.value, c.target]));
          let swVal = val(term.value);
          if (swVal.kind !== "vreg") {
            const loaded = fresh({ width: swVal.width, signed: swVal.signed });
            mov(loaded, swVal, synthetic(term.origin));
            swVal = loaded;
          }
          const dispatchId = newBlock();
          finish({ kind: "jump", target: dispatchId, controlNodeId: term.controlNodeId, origin: term.origin });
          start(dispatchId);
          finish({ kind: "switch-table", value: swVal, minVal,
            caseTargets: Array.from({ length: span + 1 }, (_, i) => targets.get(minVal + i) ?? term.defaultTarget),
            defaultTarget: term.defaultTarget, controlNodeId: term.controlNodeId, origin: synthetic(term.origin) });
          switches.push({ entryId: block.id, caseTargets: term.cases.map(c => c.target), dispatchIds: [dispatchId], exitId: term.defaultTarget });
        } else if (!term.cases.length) {
          finish({ kind: "jump", target: term.defaultTarget, controlNodeId: term.controlNodeId, origin: term.origin });
        } else if (hint === "dec-chain") {
          // Compare a running remainder to zero, subtracting only the
          // distance from the preceding case. Case bodies keep source order
          // (and thus C fallthrough); Borland tail-dispatch sits after cases.
          const cases = [...term.cases].sort((a, b) => a.value - b.value);
          let previous = 0;
          let scalar = wide ? undefined : val(term.value);
          // Narrow promoted 8-bit switch expression (`switch ((uint8_t)x)`) when all
          // cases fit in the 8-bit domain so Borland emits `sub al, imm8` instead of
          // `sub ah, ah; sub ax, imm16`.
          if (scalar && scalar.kind === "vreg" && scalar.width === 2 && insts.length > 0) {
            const last = insts[insts.length - 1];
            if (last.kind === "extend" && last.mode === "zext" && last.src.width === 1 &&
                sameValue(last.dst, scalar) && cases.every(c => c.value >= 0 && c.value <= 255)) {
              insts.pop();
              scalar = last.src;
            }
          }
          const isHeadSwitch = term.controlNodeId !== undefined &&
            hints.peek("select", term.controlNodeId, "form") === "switch-head";
          let remainder = wide ? pair(term.value) : undefined;
          const dispatchIds: BlockId[] = [];
          if (!isHeadSwitch) {
            const dispatch0 = newBlock();
            dispatchIds.push(dispatch0);
            finish({ kind: "jump", target: dispatch0, controlNodeId: term.controlNodeId, origin: term.origin });
            start(dispatch0);
          }
          type DecGroup = { lo: number; hi: number; target: BlockId };
          const groups: DecGroup[] = [];
          for (const c of cases) {
            const prev = groups.at(-1);
            if (!remainder && prev && prev.target === c.target && c.value === prev.hi + 1) {
              prev.hi = c.value;
            } else {
              groups.push({ lo: c.value, hi: c.value, target: c.target });
            }
          }
          groups.forEach((g, gi) => {
            const next = gi === groups.length - 1 ? term.defaultTarget : newBlock();
            if (gi < groups.length - 1) dispatchIds.push(next);
            const origin = synthetic(term.origin);
            const ctrl = isHeadSwitch && gi === 0 ? term.controlNodeId : undefined;
            if (remainder) {
              const delta = g.lo - previous;
              previous = g.lo;
              if (delta !== 0) {
                const dst = { lo: fresh(word), hi: fresh(word) };
                const step = constantPair(delta, false);
                insts.push({ kind: "alu-pair", op: "sub", dstLo: dst.lo, dstHi: dst.hi,
                  leftLo: remainder.lo, leftHi: remainder.hi, rightLo: step.lo, rightHi: step.hi,
                  origin });
                remainder = dst;
              }
              finish(compareWide("==", remainder, constantPair(0, false), false, g.target, next, origin, ctrl));
            } else if (g.hi > g.lo) {
              const deltaLo = g.lo - previous;
              if (deltaLo !== 0) {
                const dstLo = fresh({ width: scalar!.width, signed: scalar!.signed });
                const subLo: LirInst = { kind: "alu", op: "-", dst: dstLo, left: scalar!, right: imm(deltaLo & 0xffff, dstLo),
                  evalOrder: "ltr", origin };
                decChainAlus.add(subLo);
                insts.push(subLo);
                scalar = dstLo;
              }
              const stepHi = newBlock();
              dispatchIds.push(stepHi);
              finish({ ...branchCmp("<", scalar!, imm(0, scalar!), true, term.defaultTarget, stepHi, origin, ctrl, undefined, "false"),
                reuseSubCompare: true });
              start(stepHi);
              const span = g.hi - g.lo;
              const dstHi = fresh({ width: scalar!.width, signed: scalar!.signed });
              const subHi: LirInst = { kind: "alu", op: "-", dst: dstHi, left: scalar!, right: imm(span & 0xffff, dstHi),
                evalOrder: "ltr", origin };
              decChainAlus.add(subHi);
              insts.push(subHi);
              scalar = dstHi;
              previous = g.hi;
              finish({ ...branchCmp("<=", scalar!, imm(0, scalar!), true, g.target, next, origin, undefined, undefined, "false"),
                reuseSubCompare: true });
            } else {
              const delta = g.lo - previous;
              previous = g.lo;
              if (delta !== 0) {
                const dst = fresh({ width: scalar!.width, signed: scalar!.signed });
                const subInst: LirInst = { kind: "alu", op: "-", dst, left: scalar!, right: imm(delta & 0xffff, dst),
                  evalOrder: "ltr", origin };
                decChainAlus.add(subInst);
                insts.push(subInst);
                scalar = dst;
              }
              finish(branchCmp("==", scalar!, imm(0, scalar!), false, g.target, next, origin, ctrl, undefined, "false"));
            }
            if (gi < groups.length - 1) start(next);
          });
          if (!isHeadSwitch) {
            switches.push({ entryId: block.id, caseTargets: term.cases.map(c => c.target), dispatchIds, exitId: term.defaultTarget });
          }
        } else {
          term.cases.forEach((c, i) => {
            const next = i === term.cases.length - 1 ? term.defaultTarget : newBlock();
            const origin = i === 0 ? term.origin : synthetic(term.origin);
            const control = i === 0 ? term.controlNodeId : undefined;
            finish(wide ? compareWide("==", pair(term.value), constantPair(c.value, false), false, c.target, next, origin, control)
              : branchCmp("==", val(term.value), imm(c.value, val(term.value)), false, c.target, next, origin, control, undefined, "false"));
            start(next);
          });
        }
        break;
      }
    }
  }

  for (const block of hir.blocks) lowerBlock(block);

  // Integer promotion need not force a word-sized operation when the result
  // is exactly representable at byte width. Apply before allocation so the
  // temporary byte and final extended word have their true live ranges.
  const lirUses = new Map<VReg, number>();
  const countUse = (v: LirVal) => {
    if (v.kind === "vreg") lirUses.set(v.id, (lirUses.get(v.id) ?? 0) + 1);
  };
  for (const block of blocks.values()) {
    block.insts.forEach(inst => instEffects(inst).uses.forEach(countUse));
    termUses(block.term).forEach(countUse);
  }
  for (const [id, block] of blocks) {
    const narrowed: LirInst[] = [];
    let term = block.term;
    const hasSelectHint = (inst: LirInst) => [inst.origin.nodeId, "hintNodeId" in inst ? inst.hintNodeId : undefined]
      .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"));
    for (let i = 0; i < block.insts.length; i++) {
      const ext = block.insts[i], op = block.insts[i + 1];
      if (ext.kind === "call" && ext.dst?.kind === "vreg" && !lirUses.has(ext.dst.id) &&
          (!ext.dstHi || ext.dstHi.kind === "vreg" && !lirUses.has(ext.dstHi.id))) {
        narrowed.push({ ...ext, dst: undefined, dstHi: undefined });
        continue;
      }
      if (ext.kind === "load-global" && !ext.volatile && ext.width === 2 &&
          ext.dst.kind === "vreg" && lirUses.get(ext.dst.id) === 1 &&
          op?.kind === "extend" && op.mode === "trunc" && sameValue(ext.dst, op.src) &&
          !hasSelectHint(ext) && !hasSelectHint(op)) {
        narrowed.push({ ...ext, dst: op.dst, width: 1 });
        i++;
        continue;
      }
      if (ext.kind === "extend" && ext.src.width === 1 && ext.dst.kind === "vreg" &&
          ext.dst.width === 2 && lirUses.get(ext.dst.id) === 1 && !op && !hasSelectHint(ext)) {
        const termForm = (term.kind === "branch-test" || term.kind === "branch-cmp") &&
          [term.compareNodeId, term.controlNodeId].some(n => n !== undefined &&
            hints.listForNode(n).some(h => h.key === "form" && (term.kind === "branch-cmp"
              ? h.value !== "cmp-zero" && h.value !== "share-tail" && !(compactWideZero && h.value === "dir-rm" &&
                  ((sameValue(ext.dst, term.left) && term.right.kind === "imm" && term.right.value === 0) ||
                   (sameValue(ext.dst, term.right) && term.left.kind === "imm" && term.left.value === 0)))
              : h.value !== "test" && h.value !== "share-tail")));
        if (term.kind === "branch-test" && !termForm && ext.mode === "zext") {
          const mask = sameValue(ext.dst, term.left) ? term.mask : sameValue(ext.dst, term.mask) ? term.left : undefined;
          if (mask?.kind === "imm" && mask.value >= 0 && mask.value <= 255) {
            term = { ...term, left: ext.src, mask: imm(mask.value, ext.src) };
            continue;
          }
        }
        if (term.kind === "branch-cmp" && !termForm && (ext.mode === "zext" || ext.mode === "sext")) {
          const left = sameValue(ext.dst, term.left);
          const constant = left ? term.right : sameValue(ext.dst, term.right) ? term.left : undefined;
          const signed = ext.mode === "sext";
          if (constant?.kind === "imm" && constant.value >= (signed ? -128 : 0) &&
              constant.value <= (signed ? 127 : 255) &&
              (!signed || term.signed || term.op === "==" || term.op === "!=")) {
            const byte = imm(constant.value, ext.src);
            term = { ...term, left: left ? ext.src : byte, right: left ? byte : ext.src, signed };
            continue;
          }
        }
      }
      if (ext.kind === "shift" && ext.op === "shl" && ext.dst.width === 2 &&
          ext.dst.kind === "vreg" && lirUses.get(ext.dst.id) === 1 && op?.kind === "extend" &&
          op.mode === "trunc" && op.dst.width === 1 && sameValue(ext.dst, op.src) &&
          ext.count.kind !== "imm" && !hasSelectHint(ext) && !hasSelectHint(op)) {
        const byte = ext.value.kind === "imm" ? imm(ext.value.value & 255, op.dst) : fresh({ width: 1, signed: false });
        if (ext.value.kind !== "imm") narrowed.push({ ...op, dst: byte as Place, src: ext.value });
        narrowed.push({ ...ext, dst: op.dst, value: byte });
        i++;
        continue;
      }
      const binary = block.insts[i + 2], narrowResult = block.insts[i + 3];
      if (ext.kind === "extend" && ext.mode !== "trunc" && ext.src.width === 1 &&
          op?.kind === "extend" && op.mode !== "trunc" && op.src.width === 1 &&
          ext.dst.kind === "vreg" && op.dst.kind === "vreg" &&
          lirUses.get(ext.dst.id) === 1 && lirUses.get(op.dst.id) === 1 &&
          binary?.kind === "alu" && binary.dst.kind === "vreg" && lirUses.get(binary.dst.id) === 1 &&
          narrowResult?.kind === "extend" && narrowResult.mode === "trunc" && sameValue(binary.dst, narrowResult.src) &&
          [ext, op, binary, narrowResult].every(n => !hasSelectHint(n))) {
        const leftFirst = sameValue(ext.dst, binary.left) && sameValue(op.dst, binary.right);
        const rightFirst = sameValue(ext.dst, binary.right) && sameValue(op.dst, binary.left);
        if (leftFirst || rightFirst) {
          narrowed.push({ ...binary, dst: narrowResult.dst, left: leftFirst ? ext.src : op.src, right: leftFirst ? op.src : ext.src });
          i += 3;
          continue;
        }
      }
      // Low-byte consumers of a promoted ALU result do not need its high
      // byte. Arithmetic and bitwise operations commute with truncation.
      const trunc = block.insts[i + 2];
      const hasNonIncDecHint = (inst: LirInst) => [inst.origin.nodeId, "hintNodeId" in inst ? inst.hintNodeId : undefined]
        .some(n => n !== undefined && hints.listForNode(n).some(h =>
          h.key === "pad" || (h.key === "form" && h.value !== "inc" && h.value !== "dec")));
      if (ext.kind === "extend" && ext.mode !== "trunc" && ext.src.width === 1 &&
          ext.dst.kind === "vreg" && lirUses.get(ext.dst.id) === 1 &&
          op?.kind === "alu" && op.dst.kind === "vreg" && lirUses.get(op.dst.id) === 1 &&
          trunc?.kind === "extend" && trunc.mode === "trunc" && sameValue(op.dst, trunc.src) &&
          ((!hasSelectHint(ext) && !hasSelectHint(op) && !hasSelectHint(trunc)) ||
           (compactWideZero && (op.op === "+" || op.op === "-") &&
            !hasNonIncDecHint(ext) && !hasNonIncDecHint(op) && !hasNonIncDecHint(trunc)))) {
        const left = sameValue(ext.dst, op.left), other = left ? op.right : sameValue(ext.dst, op.right) ? op.left : undefined;
        if (other?.kind === "imm" && (!hasSelectHint(op) || other.value === 1)) {
          const byte = imm(other.value & 255, trunc.dst);
          narrowed.push({ ...op, dst: trunc.dst, left: left ? ext.src : byte, right: left ? byte : ext.src });
          i += 2;
          continue;
        }
      }
      if (ext.kind === "alu" && ext.op === "&" && ext.dst.kind === "vreg" &&
          lirUses.get(ext.dst.id) === 1 && op?.kind === "extend" && op.mode === "trunc" &&
          sameValue(ext.dst, op.src) && !hasSelectHint(ext) && !hasSelectHint(op)) {
        const mask = ext.right.kind === "imm" ? ext.right : ext.left.kind === "imm" ? ext.left : undefined;
        const source = mask === ext.right ? ext.left : ext.right;
        if (mask && mask.value >= 0 && mask.value <= 255) {
          const byte = fresh({ width: 1, signed: false });
          narrowed.push({ ...op, dst: byte, src: source }, { ...ext, dst: op.dst, left: byte, right: imm(mask.value, byte) });
          i++;
          continue;
        }
      }
      if (ext.kind === "extend" && ext.src.width === 1 && ext.dst.kind === "vreg" &&
          ext.dst.width === 2 && lirUses.get(ext.dst.id) === 1 && op) {
        const extendedId = ext.dst.id;
        const matches = (v: LirVal) => v.kind === "vreg" && v.id === extendedId;
        const opHints = [op.origin.nodeId, "hintNodeId" in op ? op.hintNodeId : undefined]
          .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"));
        const extensionPad = [ext.origin.nodeId, "hintNodeId" in ext ? ext.hintNodeId : undefined].some(n => typeof n === "number" &&
          hints.listForNode(n).some(h => h.key === "pad"));
        if (!opHints && !extensionPad && op.kind === "shift" && ((ext.mode === "sext" && op.op === "sar") || (ext.mode === "zext" && (op.op === "shr" || op.op === "sar"))) &&
            matches(op.value) && op.count.kind === "imm" && op.count.value >= 1 && op.count.value <= 7) {
          const byte = fresh({ width: 1, signed: ext.mode === "sext" });
          narrowed.push({ ...op, op: ext.mode === "zext" ? "shr" : "sar", dst: byte, value: ext.src }, { ...ext, dst: op.dst, src: byte });
          i++;
          continue;
        }
        if (!opHints && !extensionPad && op.kind === "alu" && ext.mode === "zext" && op.op === "&") {
          const mask = matches(op.left) ? op.right : matches(op.right) ? op.left : undefined;
          if (mask?.kind === "imm" && mask.value >= 0 && mask.value <= 255) {
            const byte = fresh({ width: 1, signed: false });
            narrowed.push({ ...op, dst: byte, left: ext.src, right: imm(mask.value, byte) },
              { ...ext, dst: op.dst, src: byte });
            i++;
            continue;
          }
        }
        if (compactWideZero && !opHints && !extensionPad && op.kind === "cmp-val" && ext.mode === "zext" &&
            matches(op.left) && op.right.kind === "imm" && op.right.value >= 0 && op.right.value <= 255 &&
            (op.op === "<" || op.op === ">=" || op.op === "==" || op.op === "!=")) {
          narrowed.push({ ...op, left: ext.src, right: imm(op.right.value, ext.src), signed: false });
          i++;
          continue;
        }
      }
      narrowed.push(ext);
    }
    // x86 variable shifts consume CL, irrespective of the promoted C count.
    for (let i = 0; i < narrowed.length; i++) {
      const ext = narrowed[i];
      if (ext.kind !== "extend" || ext.mode === "trunc" || ext.src.width !== 1 ||
          ext.dst.kind !== "vreg" || lirUses.get(ext.dst.id) !== 1 || hasSelectHint(ext)) continue;
      const use = narrowed.findIndex((n, j) => j > i && n.kind === "shift" && sameValue(n.count, ext.dst));
      const extAddrTaken = ext.src.kind === "var" && addrTaken.has(ext.src.varId);
      if (use < 0 || narrowed.slice(i + 1, use).some(n =>
          instEffects(n).defs.some(d => sameValue(d, ext.src)) ||
          (extAddrTaken && (n.kind === "call" || n.kind === "intrinsic" || n.kind === "store-ind" || n.kind === "store-far")))) continue;
      const shift = narrowed[use];
      if (shift.kind !== "shift") continue;
      narrowed[use] = { ...shift, count: ext.src };
      narrowed.splice(i--, 1);
    }
    if (term.kind === "branch-test" || term.kind === "branch-cmp" &&
        (term.op === "==" || term.op === "!=" || compactWideZero)) {
      const right = term.kind === "branch-test" ? term.mask : term.right;
      const cmpNodeId = term.compareNodeId;
      const findPromotion = (v: LirVal) => narrowed.findIndex((n, i) =>
        n.kind === "extend" && n.mode !== "trunc" && n.src.width === 1 && n.dst.width === 2 &&
        n.dst.kind === "vreg" && lirUses.get(n.dst.id) === 1 && sameValue(n.dst, v) &&
        (n.origin.nodeId === cmpNodeId || !hasSelectHint(n)) && (n.src.kind !== "var" ||
          !narrowed.slice(i + 1).some(later =>
            instEffects(later).defs.some(d => sameValue(d, n.src)) ||
            (n.src.kind === "var" && addrTaken.has(n.src.varId) &&
              ["store-ind", "store-far", "store-global", "call", "intrinsic"].includes(later.kind)))));
      const li = findPromotion(term.left), ri = findPromotion(right);
      const le = narrowed[li], re = narrowed[ri];
      const termHints = [term.compareNodeId, term.controlNodeId].some(n => n !== undefined &&
        hints.listForNode(n).some(h => h.key === "form" && h.value !== "dir-rm" && h.value !== "dir-r"));
      const orderedOk = term.kind !== "branch-cmp" || term.op === "==" || term.op === "!=" ||
        (le?.kind === "extend" && re?.kind === "extend" && le.mode === re.mode &&
         (le.mode === "zext" || term.signed));
      if (!termHints && li >= 0 && ri >= 0 && li !== ri &&
          le.kind === "extend" && re.kind === "extend" && orderedOk &&
          // Equality and ordered comparisons of low lanes are equivalent only
          // for identical extensions: signed -1 and unsigned 255 have the same
          // byte representation but distinct promoted C values.
          (term.kind === "branch-test" ? le.mode === "zext" && re.mode === "zext" : le.mode === re.mode)) {
        term = term.kind === "branch-test" ? { ...term, left: le.src, mask: re.src } :
          { ...term, left: le.src, right: re.src, signed: le.mode === "sext" };
        for (const index of [li, ri].sort((a, b) => b - a)) narrowed.splice(index, 1);
      }
    }
    blocks.set(id, { ...block, insts: narrowed, term });
  }
  const reachable = new Set<BlockId>();
  function visit(id: BlockId): void {
    if (reachable.has(id)) return;
    reachable.add(id);
    for (const target of successors(blocks.get(id)!.term)) visit(target);
  }
  visit(hir.entryBlock);
  // HIR declaration order is stable and preserves source-level regions.
  let blockOrder = [hir.entryBlock, ...[...blocks.keys()].filter(id =>
    id !== hir.entryBlock && reachable.has(id))];

  function setFallthrough(id: BlockId, fallthrough: "true" | "false"): void {
    const block = blocks.get(id)!;
    if (block.term.kind === "branch-cmp" || block.term.kind === "branch-test")
      blocks.set(id, { ...block, term: { ...block.term, fallthrough } });
  }
  function moveAfter(anchor: BlockId, ids: readonly BlockId[]): void {
    const moving = new Set(ids.filter(id => id !== anchor && id !== hir.entryBlock));
    blockOrder = blockOrder.filter(id => !moving.has(id));
    blockOrder.splice(blockOrder.indexOf(anchor) + 1, 0, ...moving);
  }

  const preserveEmptyJump = new Set<BlockId>();
  for (const meta of hir.ifs) {
    const explicitPolarity = hints.consume("lir", meta.controlNodeId, "polarity");
    const preferFalse = !preservesLegacyBodyEncoding(hir) && preferredIfFallthrough(hir, meta.controlNodeId) === "false";
    const polarity = explicitPolarity ?? (preferFalse ? "fallthrough-else" : "fallthrough-then");
    // Preserve a requested trampoline when threading it would defeat the
    // requested branch polarity. The default goto arm can be threaded.
    if (preferFalse && explicitPolarity === "fallthrough-then")
      preserveEmptyJump.add(meta.thenEntryId);
    const then = polarity === "fallthrough-then";
    if (!reachable.has(meta.condBlockId)) continue;
    // Walk up to (but not into) either arm. Reverse postorder keeps all RHS
    // conditions and legalized wide comparisons ahead of either arm, even
    // when HIR allocated their blocks after the arms and merge.
    const conditionSeen = new Set<BlockId>();
    const conditionOrder: BlockId[] = [];
    function collectCondition(id: BlockId): void {
      if (conditionSeen.has(id) || id === meta.thenEntryId || id === meta.elseEntryId) return;
      conditionSeen.add(id);
      const term = blocks.get(id)!.term;
      const targets = successors(term);
      // Visit the non-fallthrough edge first for reverse postorder.
      for (const target of [...targets].reverse()) collectCondition(target);
      conditionOrder.push(id);
    }
    collectCondition(meta.condBlockId);
    conditionOrder.reverse();
    const target = then ? meta.thenEntryId : meta.elseEntryId;
    const region = [...conditionOrder.slice(1), ...(reachable.has(target) ? [target] : [])];
    moveAfter(meta.condBlockId, region);
    for (const [i, id] of conditionOrder.entries()) {
      const next = conditionOrder[i + 1] ?? target;
      const term = blocks.get(id)!.term;
      if (term.kind === "branch-cmp" || term.kind === "branch-test") {
        if (term.trueTarget === next) setFallthrough(id, "true");
        else if (term.falseTarget === next) setFallthrough(id, "false");
      }
    }
  }

  // A terminal merge of an if-without-else belongs after the complete
  // then-region, not between nested conditions and their bodies. HIR
  // reserves the merge before lowering the arm.
  for (const meta of hir.ifs) {
    if (meta.elseEntryId !== meta.mergeId || !reachable.has(meta.condBlockId) ||
        blocks.get(meta.mergeId)!.term.kind !== "return") continue;
    const region = new Set<BlockId>();
    let structured = true;
    function collectArm(id: BlockId): void {
      if (id === meta.mergeId || region.has(id)) return;
      if (id <= meta.mergeId && id !== meta.thenEntryId) { structured = false; return; }
      region.add(id);
      successors(blocks.get(id)!.term).forEach(collectArm);
    }
    collectArm(meta.thenEntryId);
    if (!structured || region.size <= 1 || !blockOrder.includes(meta.mergeId)) continue;
    const arm = blockOrder.filter(id => region.has(id));
    // Only move a merge which currently interrupts its own arm.
    if (arm.some(id => blockOrder.indexOf(id) > blockOrder.indexOf(meta.mergeId)))
      moveAfter(arm.at(-1)!, [meta.mergeId]);
  }

  for (const loop of hir.loops) {
    const hint = hints.consume("lir", loop.controlNodeId, "loop");
    if (loop.kind === "do-while" && hint && hint !== "bottom-test")
      failV2({ pass: "lir", code: "LIR_ILLEGAL_LOOP_HINT",
        message: "do-while requires a bottom test", nodeId: loop.controlNodeId,
        span: blocks.get(loop.headerId)?.term.origin.span, alternatives: ["bottom-test"] });
    const layout = loop.kind === "do-while" ? "bottom-test" : hint ?? "top-test";
    if (!reachable.has(loop.preheaderId)) continue;

    const condSet = new Set(loop.condBlockIds);
    if (loop.kind !== "do-while") condSet.add(loop.headerId);
    for (const id of [...condSet])
      for (const extra of syntheticBlocks.get(id) ?? []) condSet.add(extra);
    const cond = blockOrder.filter(id => condSet.has(id));
    if (condSet.has(loop.headerId) && cond.includes(loop.headerId))
      cond.splice(0, cond.length, loop.headerId, ...cond.filter(id => id !== loop.headerId));

    // Collect the loop's body region without following its back edge, exit,
    // or a goto label located after the loop's exit block.
    const exitPos = blockOrder.indexOf(loop.exitId);
    const bodySet = new Set<BlockId>();
    function collect(id: BlockId): void {
      if (bodySet.has(id) || condSet.has(id) || id === loop.exitId || id === loop.preheaderId) return;
      if (exitPos >= 0 && blocks.get(id)?.label.startsWith("label_") && blockOrder.indexOf(id) > exitPos) return;
      bodySet.add(id);
      for (const target of successors(blocks.get(id)!.term)) collect(target);
    }
    collect(loop.bodyEntryId);
    const body = blockOrder.filter(id => bodySet.has(id));
    if (body.includes(loop.bodyEntryId))
      body.splice(0, body.length, loop.bodyEntryId, ...body.filter(id => id !== loop.bodyEntryId));

    for (const id of cond) setFallthrough(id, layout === "top-test" ? "true" : "false");
    let guards: BlockId[] = [];
    if (layout === "guarded-bottom") {
      const remap = new Map(cond.map(id => [id, nextBlock++]));
      guards = cond.map(id => {
        const old = blocks.get(id)!;
        const guardId = remap.get(id)!;
        const target = (id: BlockId) => remap.get(id) ?? id;
        const origin = { ...old.term.origin, nodeId: 0 };
        const term: LirTerm = old.term.kind === "branch-cmp" || old.term.kind === "branch-test"
          ? { ...old.term, origin, controlNodeId: undefined, compareNodeId: undefined,
            trueTarget: target(old.term.trueTarget), falseTarget: target(old.term.falseTarget), fallthrough: "true" }
          : old.term.kind === "jump" ? { ...old.term, origin, controlNodeId: undefined, target: target(old.term.target) }
          : old.term.kind === "switch-table"
          ? { ...old.term, origin, controlNodeId: undefined, caseTargets: old.term.caseTargets.map(target), defaultTarget: target(old.term.defaultTarget) }
          : { ...old.term, origin };
        const insts = old.insts.map(inst => copyInstTags(inst, {
          ...inst, origin: { ...inst.origin, nodeId: 0 },
          ...("hintNodeId" in inst ? { hintNodeId: undefined } : {}),
          ...("segKeyId" in inst ? { segKeyId: inst.segKeyId + ":guard" + loop.controlNodeId } : {}),
        } as LirInst));
        blocks.set(guardId, { id: guardId, label: old.label + ".guard", insts, term });
        return guardId;
      });
      const preheader = blocks.get(loop.preheaderId)!;
      if (preheader.term.kind === "jump")
        blocks.set(preheader.id, { ...preheader, term: { ...preheader.term, target: remap.get(loop.headerId)! } });
    }
    // Terminal paths should not split the body from its latch/condition.
    const terminal = body.filter(id => id !== loop.bodyEntryId && blocks.get(id)!.term.kind === "return");
    const bodyWork = body.filter(id => !terminal.includes(id));
    const region = layout === "top-test" ? [...cond, ...bodyWork] : [...guards, ...bodyWork, ...cond];
    if (reachable.has(loop.exitId)) region.push(loop.exitId);
    region.push(...terminal);
    moveAfter(loop.preheaderId, region);
    const last = region.at(-1);
    if (last !== undefined) {
      const earlyReturns = blockOrder.slice(0, blockOrder.indexOf(last)).filter(id =>
        id !== hir.entryBlock && !region.includes(id) && blocks.get(id)!.term.kind === "return");
      moveAfter(last, earlyReturns);
    }
  }

  for (const sw of switches) {
    if (!reachable.has(sw.entryId)) continue;
    const dispatchSet = new Set(sw.dispatchIds);
    // Walk empty jumps from exitId to find the effective merge/exit block (e.g. a trailing `done:` label).
    let finalExit = sw.exitId;
    const exitSeen = new Set<BlockId>();
    while (!exitSeen.has(finalExit)) {
      exitSeen.add(finalExit);
      const b = blocks.get(finalExit);
      if (!b || b.insts.length || b.term.kind !== "jump") break;
      finalExit = b.term.target;
    }
    const caseSet = new Set<BlockId>();
    function collectCase(id: BlockId): void {
      if (caseSet.has(id) || dispatchSet.has(id) || id === sw.entryId || id === sw.exitId || id === finalExit) return;
      const b = blocks.get(id);
      if (!b || b.label.startsWith("label_")) return;
      caseSet.add(id);
      for (const target of successors(b.term)) collectCase(target);
    }
    for (const target of sw.caseTargets) collectCase(target);
    const caseBody = blockOrder.filter(id => caseSet.has(id));
    const entryIdx = blockOrder.indexOf(sw.entryId);
    const exitIdx = blockOrder.indexOf(sw.exitId);
    const finalExitIdx = blockOrder.indexOf(finalExit);
    const legacy = preservesLegacyBodyEncoding(hir);
    const moveExit = legacy || exitIdx > entryIdx;
    const moveFinalExit = finalExit !== sw.exitId && (legacy || finalExitIdx > entryIdx) &&
      !(blocks.get(finalExit)?.label.startsWith("label_") && exitIdx >= 0 && finalExitIdx > exitIdx + 1);
    const trailing = [...(moveExit ? [sw.exitId] : []), ...(moveFinalExit ? [finalExit] : [])].filter(id =>
      reachable.has(id) && id !== sw.entryId && !caseSet.has(id) && !dispatchSet.has(id));
    moveAfter(sw.entryId, [...caseBody, ...sw.dispatchIds.filter(id => reachable.has(id)), ...trailing]);
  }

  // Thread after layout so loop metadata can still refer to its original
  // preheader/latch and guarded-bottom can build its private guard blocks.
  // Inspect branch hint attachments without consuming select-owned hints.
  function finalTarget(id: BlockId): BlockId {
    const seen = new Set<BlockId>();
    let current = id;
    while (current !== hir.entryBlock) {
      if (seen.has(current)) return id; // preserve empty jump cycles
      seen.add(current);
      const block = blocks.get(current)!;
      const term = block.term;
      if (preserveEmptyJump.has(current) || block.insts.length || term.kind !== "jump" || term.target === current ||
          (term.controlNodeId !== undefined && hints.listForNode(term.controlNodeId).some(h => h.key === "branch" || h.key === "pad")) ||
          hints.listForNode(term.origin.nodeId).some(h => h.key === "branch" || h.key === "pad")) break;
      current = term.target;
    }
    return current;
  }
  for (const [id, block] of blocks) {
    const term = block.term;
    if (term.kind === "jump") blocks.set(id, { ...block, term: { ...term, target: finalTarget(term.target) } });
    else if (term.kind === "branch-cmp" || term.kind === "branch-test")
      blocks.set(id, { ...block, term: { ...term,
        trueTarget: finalTarget(term.trueTarget), falseTarget: finalTarget(term.falseTarget) } });
    else if (term.kind === "switch-table") blocks.set(id, { ...block, term: { ...term,
      caseTargets: term.caseTargets.map(finalTarget), defaultTarget: finalTarget(term.defaultTarget) } });
  }
  reachable.clear();
  visit(hir.entryBlock);
  blockOrder = blockOrder.filter(id => reachable.has(id));

  // A far-pointer pointee cast (or other representation-preserving wide
  // copy) can introduce two word moves immediately before a call. Consume
  // those words directly from their original bindings instead. This runs
  // before allocation, so the original locations stay live through all
  // subsequent argument setup; no load moves across an observable effect.
  if (!preservesLegacyBodyEncoding(hir)) {
    const counts = valueUses({ nodeId: hir.nodeId, span: hir.span, name: hir.name, returnType: hir.returnType,
      callLayout: hir.callLayout, vars, wideVars, blockOrder, blocks });
    const foldable = (inst: LirInst | undefined): inst is Extract<LirInst, { kind: "mov" }> =>
      inst?.kind === "mov" && inst.dst.kind === "vreg" && inst.dst.width === 2 &&
      inst.src.kind === "var" && inst.src.width === 2 && counts.get(inst.dst.id) === 1 &&
      !isAddrOfInst(inst) && ![inst.origin.nodeId, inst.hintNodeId].some(n =>
        n !== undefined && hints.listForNode(n).length);
    for (const id of blockOrder) {
      const block = blocks.get(id)!;
      const insts = [...block.insts];
      for (let i = 2; i < insts.length; i++) {
        const call = insts[i];
        if (call.kind !== "call" || call.indirect) continue;
        const starts: number[] = [];
        let word = call.callLayout.registers.length;
        for (const w of call.stackArgBytes ?? []) {
          if (w === 4) starts.push(word);
          word += w === 4 ? 2 : 1;
        }
        const args = [...call.args];
        let removed = false;
        while (i >= 2) {
          const lo = insts[i - 2], hi = insts[i - 1];
          if (!foldable(lo) || !foldable(hi)) break;
          const start = starts.find(j => sameValue(lo.dst, args[j]) && sameValue(hi.dst, args[j + 1]));
          if (start === undefined) break;
          args[start] = lo.src; args[start + 1] = hi.src;
          insts.splice(i - 2, 2); i -= 2; removed = true;
        }
        if (removed) insts[i] = {...call, args};
      }
      blocks.set(id, {...block, insts});
    }
  }

  // Reuse a nonvolatile global pointer across a read-only conditional edge.
  // The successor must have exactly one incoming edge: its cached pointer
  // is therefore defined on every path, including loop iterations.
  const predecessors = new Map<BlockId, Set<BlockId>>();
  for (const id of blockOrder)
    for (const target of successors(blocks.get(id)!.term)) {
      let preds = predecessors.get(target);
      if (!preds) predecessors.set(target, preds = new Set());
      preds.add(id);
    }
  const result = { nodeId: hir.nodeId, span: hir.span, name: hir.name, returnType: hir.returnType,
    callLayout: hir.callLayout, vars, wideVars, blockOrder, blocks };
  const unhinted = (inst: LirInst) =>
    ![inst.origin.nodeId, "hintNodeId" in inst ? inst.hintNodeId : undefined].some(id =>
      id !== undefined && hints.listForNode(id).length);

  // A register argument evaluated before a conditional stack argument can
  // otherwise remain in a virtual register through several CFG edges and
  // force a spill. For explicitly ordered RTL calls, defer a private-frame
  // read to the register-argument transfer, which selection already emits
  // after all outgoing stack pushes. Prove on *every* predecessor path
  // that the capture is reached and the source has not changed; reject
  // cycles, aliased storage, opaque effects, and hinted captures.
  if (!preservesLegacyBodyEncoding(hir)) {
    const useCounts = valueUses(result);
    type Site = { block: BlockId; index: number; inst: LirInst };
    const definitions = new Map<VReg, Site | null>();
    for (const id of blockOrder) for (const [index, inst] of blocks.get(id)!.insts.entries()) {
      for (const dst of instEffects(inst).defs) if (dst.kind === "vreg")
        definitions.set(dst.id, definitions.has(dst.id) ? null : { block: id, index, inst });
    }
    const privateScalar = (v: HirVarId): boolean => {
      const owner = [...wideVars].find(([, p]) => p.hiVarId === v)?.[0] ?? v;
      const variable = vars.find(x => x.id === v);
      return variable !== undefined && variable.arrayBytes === undefined && !addrTaken.has(v) && !addrTaken.has(owner);
    };
    const removed = new Set<LirInst>();
    const rewritten = new Map<LirInst, LirInst>();
    for (const id of blockOrder) {
      const block = blocks.get(id)!;
      for (const [callIndex, call] of block.insts.entries()) {
        if (call.kind !== "call" || call.indirect || call.args.length <= call.callLayout.registers.length ||
            !hints.listForNode(call.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")) continue;
        const args = [...call.args];
        for (let j = 0; j < call.callLayout.registers.length; j++) {
          const arg = args[j];
          if (arg.kind !== "vreg" || useCounts.get(arg.id) !== 1) continue;
          const site = definitions.get(arg.id);
          if (!site || site.block === id) continue;
          const capture = site.inst;
          if (capture.kind !== "mov" || capture.src.kind !== "var" || capture.src.width !== arg.width ||
              isAddrOfInst(capture) || !unhinted(capture) || !privateScalar(capture.src.varId)) continue;
          const varId = capture.src.varId;
          const safeRange = (b: BlockId, start: number, limit: number): boolean =>
            blocks.get(b)!.insts.slice(start, limit).every(inst =>
              !["call", "intrinsic", "store-global", "store-ind", "store-far"].includes(inst.kind) &&
              !instEffects(inst).defs.some(d => d.kind === "var" && d.varId === varId));
          const memo = new Map<BlockId, boolean>(), active = new Set<BlockId>();
          const proven = (b: BlockId): boolean => {
            if (active.has(b)) return false;
            const cached = memo.get(b);
            if (cached !== undefined) return cached;
            if (b === site.block) return safeRange(b, site.index + 1, blocks.get(b)!.insts.length);
            if (b === hir.entryBlock) return false;
            const preds = predecessors.get(b);
            if (!preds?.size || !safeRange(b, 0, b === id ? callIndex : blocks.get(b)!.insts.length)) return false;
            active.add(b);
            const answer = [...preds].every(proven);
            active.delete(b);
            memo.set(b, answer);
            return answer;
          };
          if (!proven(id)) continue;
          args[j] = capture.src;
          removed.add(capture);
        }
        if (args.some((a, j) => a !== call.args[j])) rewritten.set(call, { ...call, args });
      }
    }
    if (removed.size) for (const id of blockOrder) {
      const block = blocks.get(id)!;
      blocks.set(id, { ...block, insts: block.insts.filter(inst => !removed.has(inst)).map(inst => rewritten.get(inst) ?? inst) });
    }
  }

  const counts = valueUses(result);
  for (const id of blockOrder) {
    const block = blocks.get(id)!;
    if (block.term.kind !== "branch-cmp" && block.term.kind !== "branch-test") continue;
    const [base, field] = block.insts.slice(-2);
    if (base?.kind !== "load-global" || base.volatile || base.width !== 2 ||
        base.dst.kind !== "vreg" || field?.kind !== "load-ind" ||
        !sameValue(field.addr, base.dst) || !unhinted(base)) continue;
    for (const target of successors(block.term)) {
      if (target === hir.entryBlock || predecessors.get(target)?.size !== 1) continue;
      const next = blocks.get(target)!;
      const [reload, access] = next.insts;
      if (reload?.kind !== "load-global" || reload.volatile || reload.width !== 2 ||
          reload.address !== base.address || reload.dst.kind !== "vreg" ||
          counts.get(reload.dst.id) !== 1 || access?.kind !== "load-ind" ||
          !sameValue(access.addr, reload.dst) || !unhinted(reload)) continue;
      blocks.set(target, { ...next, insts: [{ ...access, addr: base.dst }, ...next.insts.slice(2)] });
    }
  }

  // Reuse an unhinted constant shift of an unmodified variable (e.g. word array
  // index scaling `i << 1`) within a block and across single-predecessor edges,
  // never stretching its live range across a call or intrinsic.
  const substVal = (v: LirVal, map: ReadonlyMap<VReg, LirVal>): LirVal =>
    v.kind === "vreg" ? map.get(v.id) ?? v : v;
  const substPlace = (v: Place, map: ReadonlyMap<VReg, LirVal>): Place =>
    (v.kind === "vreg" ? (map.get(v.id) as Place | undefined) ?? v : v);
  function substInst(inst: LirInst, map: ReadonlyMap<VReg, LirVal>): LirInst {
    if (!map.size) return inst;
    const out = ((): LirInst => {
      switch (inst.kind) {
        case "mov": case "unary": case "extend":
          return { ...inst, src: substVal(inst.src, map) };
        case "alu": case "mul": case "divmod": case "cmp-val":
          return { ...inst, left: substVal(inst.left, map), right: substVal(inst.right, map) };
        case "shift":
          return { ...inst, value: substVal(inst.value, map), count: substVal(inst.count, map) };
        case "store-global":
          return { ...inst, src: substVal(inst.src, map) };
        case "load-ind":
          return { ...inst, addr: substPlace(inst.addr, map) };
        case "store-ind":
          return { ...inst, addr: substPlace(inst.addr, map), src: substVal(inst.src, map) };
        case "load-far":
          return { ...inst, off: substPlace(inst.off, map), seg: substPlace(inst.seg, map) };
        case "store-far":
          return { ...inst, off: substPlace(inst.off, map), seg: substPlace(inst.seg, map), src: substVal(inst.src, map) };
        case "call":
          return { ...inst, ...(inst.indirect ? {indirect:{...inst.indirect,value:substVal(inst.indirect.value,map),...(inst.indirect.frameHi ? {frameHi:substVal(inst.indirect.frameHi,map)} : {})}} : {}), args:inst.args.map(a=>substVal(a,map)) };
        case "intrinsic":
          return { ...inst, args: inst.args.map(a => substVal(a, map)) };
        case "alu-pair": case "mul-wide": case "divmod-wide":
          return {
            ...inst,
            leftLo: substVal(inst.leftLo, map), leftHi: substVal(inst.leftHi, map),
            rightLo: substVal(inst.rightLo, map), rightHi: substVal(inst.rightHi, map),
          };
        case "shift-pair":
          return { ...inst, srcLo: substVal(inst.srcLo, map), srcHi: substVal(inst.srcHi, map) };
        case "shift-pair-var":
          return { ...inst, srcLo: substVal(inst.srcLo, map), srcHi: substVal(inst.srcHi, map), count: substVal(inst.count, map) };
        case "sext16to32": case "near-to-far":
          return { ...inst, src: substVal(inst.src, map) };
        case "load-global":
          return inst;
      }
    })();
    return copyInstTags(inst, out);
  }
  function substTerm(term: LirTerm, map: ReadonlyMap<VReg, LirVal>): LirTerm {
    if (!map.size) return term;
    switch (term.kind) {
      case "branch-cmp":
        return { ...term, left: substVal(term.left, map), right: substVal(term.right, map) };
      case "branch-test":
        return { ...term, left: substVal(term.left, map), mask: substVal(term.mask, map) };
      case "switch-table":
        return { ...term, value: substVal(term.value, map) };
      case "return":
        return { ...term, value: term.value && substVal(term.value, map), valueHi: term.valueHi && substVal(term.valueHi, map) };
      default:
        return term;
    }
  }
  const shiftKey = (inst: LirInst): string | undefined =>
    inst.kind === "shift" && inst.op === "shl" && inst.value.kind === "var" &&
    inst.count.kind === "imm" && inst.dst.kind === "vreg" && unhinted(inst)
      ? `${inst.value.varId}:${inst.count.value}:${inst.dst.width}` : undefined;
  const blockEndShifts = new Map<BlockId, Map<string, LirVal>>();
  function runShiftCse(id: BlockId, seed?: ReadonlyMap<string, LirVal>): void {
    const block = blocks.get(id)!;
    const avail = new Map<string, LirVal>(seed);
    const remap = new Map<VReg, LirVal>();
    const out: LirInst[] = [];
    for (const raw of block.insts) {
      const inst = substInst(raw, remap);
      const k = shiftKey(inst);
      if (k !== undefined && avail.has(k) && inst.kind === "shift" && inst.dst.kind === "vreg") {
        remap.set(inst.dst.id, avail.get(k)!);
        continue;
      }
      out.push(inst);
      if (k !== undefined && inst.kind === "shift") avail.set(k, inst.dst);
      if (inst.kind === "call" || inst.kind === "intrinsic") avail.clear();
      else {
        if ((inst.kind === "store-ind" || inst.kind === "store-far") && addrTaken.size) {
          for (const vId of addrTaken) {
            const pfx = `${vId}:`;
            for (const ak of avail.keys()) if (ak.startsWith(pfx)) avail.delete(ak);
          }
        }
        for (const d of instEffects(inst).defs) {
          if (d.kind === "var") {
            const pfx = `${d.varId}:`;
            for (const ak of avail.keys()) if (ak.startsWith(pfx)) avail.delete(ak);
          }
        }
      }
    }
    if (remap.size) blocks.set(id, { ...block, insts: out, term: substTerm(block.term, remap) });
    blockEndShifts.set(id, avail);
  }
  for (const id of blockOrder) runShiftCse(id);
  for (const id of blockOrder) {
    if (id === hir.entryBlock || predecessors.get(id)?.size !== 1) continue;
    const pred = [...predecessors.get(id)!][0];
    if (pred === id) continue;
    const seed = blockEndShifts.get(pred);
    if (seed?.size) runShiftCse(id, seed);
  }
  addrTakenByFunc.set(result, addrTaken);
  if (preservesLegacyBodyEncoding(hir)) legacyBodyLirs.add(result);
  return result;
}
