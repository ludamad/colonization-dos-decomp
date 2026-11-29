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
// Explicit C stack snapshots may be consumed by an ordinary typed call.
const prePushedCalls = new WeakMap<LirInst, ReadonlySet<number>>();
export const prePushedCallArgs = (inst: LirInst) => prePushedCalls.get(inst);
// A normalized saturation argument already has an explicit outgoing-stack
// schedule and must not be sliced a second time by the RTL scheduler.
const saturationCalls = new WeakMap<LirInst, { entry: BlockId; before: number }>();
const saturationReloadRegs = new WeakMap<LirInst, "ax" | "dx">();
const saturationSignTests = new WeakSet<LirInst>();
export const isSaturationSignTest = (inst: LirInst) => saturationSignTests.has(inst);
export const saturationReloadReg = (inst: LirInst) => saturationReloadRegs.get(inst);
const EMPTY_VAR_SET: ReadonlySet<HirVarId> = new Set();

// A discarded form=les pointer synthesizes a node-0 ES assignment.
// Unlike explicit ES intrinsics, that assignment alone does not make ES
// observable across ordinary far-pointer accesses.
export function observesExplicitEs(lir: LirFunction): boolean {
  return [...lir.blocks.values()].some(block => block.insts.some(i =>
    i.kind === "intrinsic" && (i.name === "dos_get_es" ||
      i.name === "dos_set_es" && (preservesLegacyLirEncoding(lir) || i.origin.nodeId !== 0) ||
      i.name.startsWith("dos_es_") || i.name === "casm_repne_scasb" ||
      i.name === "casm_stosb" || i.name === "casm_stosw")));
}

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
// F53e: match the directly bound SI:CX pair once for allocation and
// selection. Selection consumes the pointer once and defines both words.
export function boundWideNearLoad(lir: LirFunction, block: LirBlock, i: number, hints: HintTable) {
  if (preservesLegacyLirEncoding(lir)) return undefined;
  const [lo, hi] = block.insts.slice(i, i + 2);
  if (lo?.kind !== "load-ind" || hi?.kind !== "load-ind" ||
      lo.width !== 2 || hi.width !== 2 || lo.volatile || hi.volatile ||
      !sameValue(lo.addr, hi.addr) || hi.disp !== lo.disp + 2 ||
      lo.dst.kind !== "var" || hi.dst.kind !== "var" ||
      [lo, hi].some(n => hints.listForNode(n.origin.nodeId).some(h => h.key === "form" || h.key === "pad"))) return undefined;
  const lowId = lo.dst.varId, highId = hi.dst.varId;
  const addr = lo.addr;
  if (addr.kind === "var" && lir.vars.some(v => v.id === addr.varId && v.arrayBytes !== undefined)) return undefined;
  const pair = [...(lir.wideVars?.values() ?? [])].find(p => p.loVarId === lowId && p.hiVarId === highId);
  if (!pair || hints.peek("allocate", pair.declNodeId, "wide") !== "si:cx") return undefined;
  return { lo, hi };
}

// The two byte extracts are a single representation change of the word
// returned by XCHG. Match once for both allocation and selection so the
// register lanes become live together, rather than overlapping the word.
export function xchgByteUnpack(lir: LirFunction, block: LirBlock, i: number, hints: HintTable) {
  if (preservesLegacyLirEncoding(lir)) return undefined;
  const [lo, shift, hi] = block.insts.slice(i, i + 3);
  if (lo?.kind !== "extend" || lo.mode !== "trunc" || lo.src.width !== 2 ||
      shift?.kind !== "shift" || shift.op !== "shr" || shift.count.kind !== "imm" || shift.count.value !== 8 ||
      hi?.kind !== "extend" || hi.mode !== "trunc" ||
      !sameValue(lo.src, shift.value) || !sameValue(shift.dst, hi.src) ||
      shift.dst.kind !== "vreg" || valueUses(lir).get(shift.dst.id) !== 1) return undefined;
  const loc = (v: LirVal) => {
    const info = v.kind === "var" ? lir.vars.find(lv => lv.id === v.varId) : undefined;
    return info && !addressTakenVars(lir).has(info.id) ? hints.peek("allocate", info.declNodeId, "loc") : undefined;
  };
  if (loc(lo.dst) !== "al" || loc(hi.dst) !== "ah" ||
      lo.src.kind === "var" && addressTakenVars(lir).has(lo.src.varId)) return undefined;
  let producer = block.insts[i - 1];
  let pair = lo.src;
  if (producer?.kind === "mov" && sameValue(producer.dst, pair)) {
    pair = producer.src;
    producer = block.insts[i - 2];
  }
  if (producer?.kind !== "intrinsic" || producer.name !== "casm_xchg_al_ah" ||
      !producer.dst || !sameValue(producer.dst, pair)) return undefined;
  if ([lo, shift, hi].some(inst => [inst.origin.nodeId, inst.hintNodeId].some(n =>
      n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad" || (h.key === "loc" && h.targetKind !== "decl"))))) return undefined;
  // Do not kill a word that is used again (including on another CFG path).
  let reads = 0;
  for (const b of lir.blocks.values()) {
    for (const inst of b.insts) reads += instEffects(inst).uses.filter(v => sameValue(v, lo.src)).length;
    reads += termUses(b.term).filter(v => sameValue(v, lo.src)).length;
  }
  return reads === 2 ? { lo, shift, hi } : undefined;
}

// Allocation may omit a compare's single-use memory result only when the
// selector can consume the load at the terminator instead.
export function branchLoadFold(lir: LirFunction, block: LirBlock, hints: HintTable, uses: ReadonlyMap<VReg, number>) {
  const load = block.insts.at(-1), term = block.term;
  if (preservesLegacyLirEncoding(lir) || !load || term.kind !== "branch-cmp" ||
      !(load.kind === "load-global" && !load.volatile ||
        load.kind === "load-far" ||
        load.kind === "intrinsic" && load.name === "dos_es_load16") ||
      load.dst?.kind !== "vreg" || uses.get(load.dst.id) !== 1 ||
      [load.origin.nodeId, "hintNodeId" in load ? load.hintNodeId : undefined].some(n =>
        n !== undefined && hints.listForNode(n).some(h => ["form", "pad", "loc"].includes(h.key)))) return;
  const side = sameValue(load.dst, term.left) ? "left" : sameValue(load.dst, term.right) ? "right" : undefined;
  if (!side) return;
  const other = side === "left" ? term.right : term.left;
  const info = other.kind === "var" ? lir.vars.find(v => v.id === other.varId) : undefined;
  const pinned = !!info && !addressTakenVars(lir).has(info.id) && !info.arrayBytes &&
    !!hints.peek("allocate", info.declNodeId, "loc") && hints.peek("allocate", info.declNodeId, "loc") !== "stack";
  if (other.kind === "var" && !pinned &&
      (load.kind === "load-global" || !info || info.arrayBytes || addressTakenVars(lir).has(info.id) ||
       hints.peek("allocate", info.declNodeId, "loc") === "stack" ||
       info.isParam && (info.paramIndex ?? -1) >= lir.callLayout.registers.length)) return;
  const termHints = [term.compareNodeId, term.controlNodeId].flatMap(n => n === undefined ? [] : hints.listForNode(n));
  if (termHints.some(h => h.key === "flags" && h.value === "reuse")) return;
  const form = termHints.find(h => h.key === "form")?.value;
  // Match the selector's narrower byte-far compare rules exactly.
  if (load.kind === "load-far" && load.width === 1) {
    if (side !== "left" || other.kind !== "imm" ||
        !(other.value === 0 && form === "cmp-zero" ||
          other.value !== 0 && !form && other.value >= (load.dst.signed ? -128 : 0) &&
          other.value <= (load.dst.signed ? 127 : 255))) return;
    return { load, dst: load.dst, side } as const;
  }
  if (form && (side === "right" ||
      !(load.kind === "load-far" ? ["dir-rm"] : ["cmp-zero", "imm8", "imm16", "dir-rm", ...(load.kind === "load-global" ? ["share-tail"] : [])]).includes(form) ||
      form === "dir-rm" && !pinned && !(load.kind === "load-global" && load.width === 1 && other.kind === "imm" && other.value === 0))) return;
  return { load, dst: load.dst, side } as const;
}

// Two adjacent, nonvolatile words used exclusively by a wide arithmetic
// operation can remain memory operands. Only addition can commute the pair.
export function globalAluPairFold(lir: LirFunction, block: LirBlock, i: number, hints: HintTable, uses: ReadonlyMap<VReg, number>) {
  if (preservesLegacyLirEncoding(lir)) return;
  const [lo, hi, pair] = block.insts.slice(i, i + 3);
  if (lo?.kind !== "load-global" || hi?.kind !== "load-global" || pair?.kind !== "alu-pair" ||
      lo.volatile || hi.volatile || lo.width !== 2 || hi.width !== 2 ||
      hi.address !== lo.address + 2 ||
      [lo, hi, pair].some(x => [x.origin.nodeId, "hintNodeId" in x ? x.hintNodeId : undefined].some(n =>
        n !== undefined && hints.listForNode(n).some(h => ["form", "pad", "loc"].includes(h.key))))) return;
  const single = (def: LirVal, use: LirVal) => def.kind === "vreg" && uses.get(def.id) === 1 && sameValue(def, use);
  const side = single(lo.dst, pair.rightLo) && single(hi.dst, pair.rightHi) ? "right" :
    single(lo.dst, pair.leftLo) && single(hi.dst, pair.leftHi) ? "left" : undefined;
  if (!side) return;
  return { lo, hi, pair, side } as const;
}

export type MemoryFold =
  | { kind: "compare" | "test"; load: MemoryLoad; side: "left" | "right" }
  | { kind: "far-alu"; load: Extract<LirInst, { kind: "load-far" }>; alu: Extract<LirInst, { kind: "alu" }>; side: "left" | "right" }
  | { kind: "alu"; load: MemoryLoad; alu: Extract<LirInst, { kind: "alu" }>; side: "left" | "right" }
  | { kind: "rmw"; load: MemoryLoad;
      alu: Extract<LirInst, { kind: "alu" }>; store: MemoryStore; rhs: LirVal }
  | { kind: "rmw-shift"; load: MemoryLoad;
      shift: Extract<LirInst, { kind: "shift" }>; store: MemoryStore };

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
      const alu = insts[i + 1], store = insts[i + 2];
      if (load.kind === "load-far" && !preservesLegacyLirEncoding(lir) &&
          load.width === 2 && alu?.kind === "alu" && alu.dst.width === 2 &&
          ["+", "-", "|", "&", "^"].includes(alu.op)) {
        const side = single(load.dst, alu.right) ? "right" :
          alu.op !== "-" && single(load.dst, alu.left) ? "left" : undefined;
        if (side && (side === "right" ? alu.left : alu.right).width === 2)
          folds.push({ kind: "far-alu", load, alu, side });
      }
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile) continue;
      // A word shifted by a constant and written back to the location it
      // was read from can shift the memory operand in place.
      if (!preservesLegacyLirEncoding(lir) && alu?.kind === "shift" && load.width === 2 &&
          alu.dst.width === 2 && alu.count.kind === "imm" && alu.count.value >= 1 && alu.count.value <= 15 &&
          single(load.dst, alu.value) &&
          (store?.kind === "store-global" && load.kind === "load-global" && load.address === store.address ||
           store?.kind === "store-ind" && load.kind === "load-ind" &&
             load.disp === store.disp && sameValue(load.addr, store.addr)) &&
          !store.volatile && store.width === 2 && single(alu.dst, store.src)) {
        folds.push({ kind: "rmw-shift", load, shift: alu, store });
        continue;
      }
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

// F56d: identify the private word store belonging to an explicitly
// AX-pinned constant stack argument. The store is not an independent save.
export function rtlPinnedConstantStore(lir: LirFunction, hints: HintTable,
    slice: RtlCallPlan["argSlices"][number]) {
  if (preservesLegacyLirEncoding(lir) || slice.insts.length !== 2) return undefined;
  const [constant, store] = slice.insts;
  if (constant.kind === "mov" && constant.src.kind === "imm" &&
      constant.dst.kind === "vreg" && store.kind === "mov" && !isAddrOfInst(store) &&
      store.dst.kind === "var" && sameValue(store.src,constant.dst) &&
      hints.peek("allocate",constant.hintNodeId ?? constant.origin.nodeId,"loc") === "ax" &&
      !addressTakenVars(lir).has(store.dst.varId)) return store;
  return undefined;
}

// F56d: a signed byte numerator and a saved sign-extended word are
// two independent wide arguments. Recognize the complete suffix so the
// selector can stage the saved pair without exposing a partial argument.
export function rtlSignedByteSavedWide(lir: LirFunction, hints: HintTable,
    call: Extract<LirInst, {kind:"call"}>, suffix: readonly LirInst[]) {
  if (preservesLegacyLirEncoding(lir) || call.stage !== "after-push" ||
      hints.peek("lir",call.origin.nodeId,"order") !== "rtl" ||
      call.indirect || call.callLayout.registers.length || call.callLayout.cleanup !== "callee" ||
      call.stackArgBytes?.length !== 2 || call.stackArgBytes.some(b => b !== 4) ||
      call.args.length !== 4 || (suffix.length !== 6 && suffix.length !== 7)) return undefined;
  const [load, extend, left, right, lo, hi] = suffix.slice(-6);
  const pointer = suffix.length === 7 ? suffix[0] : undefined;
  if (load.kind !== "load-ind" || load.volatile || load.width !== 1 ||
      extend.kind !== "extend" || extend.mode !== "sext" || !sameValue(extend.src,load.dst) ||
      left.kind !== "sext16to32" || !sameValue(left.src,extend.dst) ||
      right.kind !== "sext16to32" || right.src.kind !== "var" ||
      lo.kind !== "mov" || hi.kind !== "mov" || isAddrOfInst(lo) || isAddrOfInst(hi) ||
      lo.dst.kind !== "var" || hi.dst.kind !== "var" ||
      !sameValue(lo.src,right.dstLo) || !sameValue(hi.src,right.dstHi) ||
      ![left.dstLo,left.dstHi,right.dstLo,right.dstHi].every((v,i)=>sameValue(v,call.args[i])))
    return undefined;
  if (pointer ? pointer.kind !== "load-global" || pointer.volatile || pointer.width !== 2 ||
      !sameValue(pointer.dst,load.addr) : load.addr.kind !== "var") return undefined;
  const lowId = lo.dst.varId, highId = hi.dst.varId, priceId = right.src.varId;
  const gross = [...lir.wideVars?.values() ?? []].find(p=>p.loVarId===lowId && p.hiVarId===highId);
  const price = lir.vars.find(v=>v.id===priceId);
  if (!gross || hints.peek("allocate",gross.declNodeId,"wide") !== "di:si" ||
      !price || hints.peek("allocate",price.declNodeId,"loc") !== "ax" ||
      [lowId,highId,priceId].some(id=>addressTakenVars(lir).has(id)) ||
      lowId===priceId || highId===priceId ||
      load.addr.kind === "var" && [lowId,highId,priceId].includes(load.addr.varId) ||
      suffix.some(n => [n.origin.nodeId, "hintNodeId" in n ? n.hintNodeId : undefined].some(id=>
        id!==undefined && hints.listForNode(id).some(h=>h.targetKind==="expr" || h.key!=="loc" && h.key!=="wide")))) return undefined;
  const uses = valueUses(lir);
  if (suffix.some(n=>instEffects(n).defs.some(d=>d.kind==="vreg" &&
      (uses.get(d.id)??0)!==[...suffix,call].reduce((count,p)=>count+
        instEffects(p).uses.filter(u=>sameValue(u,d)).length,0)))) return undefined;
  return {pointer,load,extend,left,right,lo,hi};
}

// Nested plans own their argument producers. Keep the full slice for
// dependency checks, but visit each producer only at its owning call.
export function rtlSliceExecutionInsts(
  slice: RtlCallPlan["argSlices"][number], plans: ReadonlyMap<LirInst, RtlCallPlan>,
): readonly LirInst[] {
  const owned = new Set<LirInst>();
  for (const part of slice.insts)
    for (const n of plans.get(part)?.sliceSet ?? []) owned.add(n);
  return owned.size ? slice.insts.filter(n => !owned.has(n)) : slice.insts;
}

// A pair assignment split into two word slices still represents one C
// argument. Identify it using the original parameter width and wide-var
// identity, not merely two adjacent independent word assignments.
export function rtlWideAssignment(lir: LirFunction, call: Extract<LirInst, { kind: "call" }>,
                                  high: RtlCallPlan["argSlices"][number],
                                  low: RtlCallPlan["argSlices"][number] | undefined) {
  if (preservesLegacyLirEncoding(lir) || !low || high.argIndex !== low.argIndex + 1 ||
      high.insts.length !== 1 || low.insts.length !== 1) return undefined;
  let index = call.callLayout.registers.length;
  const isPair = call.stackArgBytes?.some(bytes => {
    const matches = bytes === 4 && index === low.argIndex;
    index += bytes === 4 ? 2 : 1;
    return matches;
  });
  if (!isPair) return undefined;
  const [lo] = low.insts, [hi] = high.insts;
  if (lo.kind !== "mov" || hi.kind !== "mov" || isAddrOfInst(lo) || isAddrOfInst(hi) ||
      lo.dst.kind !== "var" || hi.dst.kind !== "var" ||
      !sameValue(lo.src, call.args[low.argIndex]) || !sameValue(hi.src, call.args[high.argIndex]) ||
      lo.dst.width !== 2 || hi.dst.width !== 2) return undefined;
  const loId = lo.dst.varId, hiId = hi.dst.varId;
  if (![...lir.wideVars?.values() ?? []].some(p => p.loVarId === loId && p.hiVarId === hiId) ||
      addressTakenVars(lir).has(loId) || addressTakenVars(lir).has(hiId)) return undefined;
  return { lo, hi };
}

// `(T __far *)p + K` and `&p->field` on a far pointer variable lower to
// a segment copy slice and an offset `+ K` slice. Borland evaluates the
// 32-bit argument as one DX:AX value: load both words, adjust AX, then
// push DX and AX. Recognize the adjacent pair of explicit RTL slices.
export function rtlFarOffsetPair(lir: LirFunction, call: Extract<LirInst, { kind: "call" }>,
                                 high: RtlCallPlan["argSlices"][number],
                                 low: RtlCallPlan["argSlices"][number] | undefined) {
  if (preservesLegacyLirEncoding(lir) || !low || high.argIndex !== low.argIndex + 1 ||
      high.insts.length !== 1 || low.insts.length !== 1) return undefined;
  let index = call.callLayout.registers.length;
  if (!call.stackArgBytes?.some(bytes => {
    const matches = bytes === 4 && index === low.argIndex;
    index += bytes === 4 ? 2 : 1;
    return matches;
  })) return undefined;
  const [seg] = high.insts, [off] = low.insts;
  if (seg.kind !== "mov" || isAddrOfInst(seg) || seg.src.kind !== "var" || seg.src.width !== 2 ||
      !sameValue(seg.dst, call.args[high.argIndex]) || seg.dst.kind !== "vreg" ||
      off.kind !== "alu" || (off.op !== "+" && off.op !== "-") || off.dst.width !== 2 ||
      off.left.kind !== "var" || off.right.kind !== "imm" || off.dst.kind !== "vreg" ||
      !sameValue(off.dst, call.args[low.argIndex])) return undefined;
  const uses = valueUses(lir);
  if (uses.get(seg.dst.id) !== 1 || uses.get(off.dst.id) !== 1) return undefined;
  const loId = off.left.varId, hiId = seg.src.varId;
  if (![...lir.wideVars?.values() ?? []].some(p => p.farPointer && p.loVarId === loId && p.hiVarId === hiId))
    return undefined;
  return { seg, off };
}

// An explicit after-push copy may reuse a saved register occupied by
// a distinct value whose last use is an outgoing stack argument. Model
// the logical uses before the copy, not merely the physical register name.
export function stagedPinnedCopies(lir: LirFunction, hints: HintTable, plans = rtlCallArgSlices(lir, hints)) {
  const result = new Map<LirInst, Extract<LirInst, { kind: "mov" }>>();
  if (preservesLegacyLirEncoding(lir)) return result;
  const sliced = new Set([...plans.values()].flatMap(p => [...p.sliceSet]));
  const pin = (v: LirVal) => {
    const info = v.kind === "var" ? lir.vars.find(x => x.id === v.varId) : undefined;
    return info && hints.peek("allocate", info.declNodeId, "loc");
  };
  for (const block of lir.blocks.values()) for (const [i, call] of block.insts.entries()) {
    if (call.kind !== "call" || call.stage !== "after-push" || call.indirect ||
        sliced.has(call)) continue;
    const plan = plans.get(call);
    let j = i - 1;
    // NEG/NOT and register shifts read and write only their private
    // temporaries, so they may stay between the copy and the call.
    const pureProducer = (n: LirInst): boolean =>
      ["mov", "extend", "alu", "load-ind", "load-global", "unary", "shift"].includes(n.kind) &&
      !isAddrOfInst(n) && instEffects(n).defs.every(d => d.kind === "vreg") &&
      !((n.kind === "load-ind" || n.kind === "load-global") && n.volatile);
    while (j >= 0 && (plan ? plan.sliceSet.has(block.insts[j]) : pureProducer(block.insts[j]))) j--;
    const copy = block.insts[j];
    if (copy?.kind !== "mov" || isAddrOfInst(copy) || copy.dst.kind !== "var" ||
        copy.dst.width !== 2 || copy.src.width !== 2 || copy.src.kind === "imm" ||
        sliced.has(copy) ||
        addressTakenVars(lir).has(copy.dst.varId) ||
        [copy.origin.nodeId, copy.hintNodeId].some(n => n !== undefined &&
          hints.listForNode(n).some(h => h.key !== "loc"))) continue;
    const target = pin(copy.dst);
    if (target !== "si" && target !== "di") continue;
    const stackArgs = call.args.slice(call.callLayout.registers.length);
    const slices = block.insts.slice(j + 1, i);
    if (!stackArgs.length || stackArgs.some(a => a.width !== 2 || sameValue(a, copy.dst) ||
        a.kind === "var" && lir.vars.some(v => v.id === a.varId && v.arrayBytes !== undefined)) ||
        slices.some(n => !(pureProducer(n) ||
          // F56d: the outgoing saved-register value may itself be
          // updated in place before its final push. The delayed copy
          // must read an unchanged AX and write a distinct private local.
          pin(copy.src) === "ax" && n.kind === "alu" && n.dst.kind === "var" &&
          sameValue(n.dst,n.left) && pin(n.dst) === target &&
          !addressTakenVars(lir).has(n.dst.varId) &&
          stackArgs.some(a => sameValue(a,n.dst)) &&
          [n.left,n.right].every(u => u.kind === "imm" || u.kind === "var" && !addressTakenVars(lir).has(u.varId))) ||
          instEffects(n).uses.some(u => sameValue(u, copy.dst)) ||
          instEffects(n).defs.some(d => sameValue(d, copy.dst)) ||
          instEffects(n).defs.some(d => sameValue(d, copy.src)))) continue;
    const reads = [...stackArgs, ...slices.flatMap(n => instEffects(n).uses)];
    if (!reads.some(a => !sameValue(a, copy.dst) && pin(a) === target)) continue;
    result.set(call, copy);
  }
  return result;
}

export interface DiamondHoistedEntry {
  readonly call: Extract<LirInst, { kind: "call" }>;
  readonly argIndices: readonly number[];
  readonly vals: readonly LirVal[];
  readonly globalLoads: ReadonlyMap<number, Extract<LirInst, { kind: "load-global" }>>;
  readonly pureSlices: ReadonlyMap<number, readonly LirInst[]>;
  readonly insertAfterIndex?: number;
  readonly insertBeforeIndex?: number;
}

export interface DiamondHoistedCallPlan {
  readonly byEntry: ReadonlyMap<BlockId, readonly DiamondHoistedEntry[]>;
  readonly byCall: ReadonlyMap<LirInst, ReadonlySet<number>>;
}

// Borland C evaluates cdecl16 call arguments right-to-left. When an explicit
// `order=rtl` call has a ternary (`?:`) expression as argument `k`, all
// stack arguments strictly to the right (`k+1 .. N-1`) whose slices are empty,
// single nonvolatile word global reads, or short independent pure chains
// are pushed before the condition at the end of the diamond header block.
export function diamondHoistedCallArgs(
  lir: LirFunction,
  hints: HintTable,
  rtlPlans: ReadonlyMap<LirInst, RtlCallPlan>,
): DiamondHoistedCallPlan {
  const byEntry = new Map<BlockId, DiamondHoistedEntry[]>();
  const byCall = new Map<LirInst, Set<number>>();
  if (preservesLegacyLirEncoding(lir)) return { byEntry, byCall };

  for (const block of lir.blocks.values()) for (const call of block.insts) {
    const sat = saturationCalls.get(call);
    if (!sat || call.kind !== "call") continue;
    byEntry.set(sat.entry, [{ call, argIndices: [3, 2], vals: [call.args[3], call.args[2]],
      globalLoads: new Map(), pureSlices: new Map(), insertBeforeIndex: sat.before }]);
    byCall.set(call, new Set([3, 2]));
  }

  const uses = valueUses(lir);
  const orderIdx = new Map(lir.blockOrder.map((bid, idx) => [bid, idx]));
  const predecessors = new Map<BlockId, BlockId[]>();
  for (const bid of lir.blockOrder) predecessors.set(bid, []);
  for (const bid of lir.blockOrder) {
    for (const s of new Set(successors(lir.blocks.get(bid)!.term))) {
      predecessors.get(s)?.push(bid);
    }
  }
  const stackArrayVars = new Set(
    lir.vars.filter(v => v.arrayBytes !== undefined).map(v => v.id),
  );

  for (let mi = 1; mi < lir.blockOrder.length; mi++) {
    const mergeId = lir.blockOrder[mi];
    const mergeBlock = lir.blocks.get(mergeId)!;
    if (!mergeBlock.label.startsWith("ternary_merge") && !mergeBlock.label.startsWith("if_merge")) continue;
    const mergePreds = predecessors.get(mergeId) ?? [];
    if (mergePreds.length < 2) continue;

    let call: Extract<LirInst, { kind: "call" }> | undefined;
    let callIdx = -1;
    for (let ci = 0; ci < mergeBlock.insts.length; ci++) {
      const inst = mergeBlock.insts[ci];
      if (inst.kind === "call") { call = inst; callIdx = ci; break; }
      if (inst.kind === "intrinsic") break;
    }
    if (!call || call.indirect || byCall.has(call) || prePushedCalls.has(call)) continue;
    const plan = rtlPlans.get(call);
    const explicitlyRtl = (c: LirInst) => hints.listForNode(c.origin.nodeId).some(h => h.key === "order" && h.value === "rtl");
    // A callee-cleaned inner call in an explicitly RTL outer slice is
    // already evaluated as a unit, even without its own order hint.
    if (!explicitlyRtl(call) && !(call.callLayout.cleanup === "callee" &&
        mergeBlock.insts.slice(callIdx + 1).some(c => c.kind === "call" &&
          c.callLayout.cleanup === "callee" && explicitlyRtl(c) && rtlPlans.get(c)?.sliceSet.has(call!)))) continue;
    const regCount = call.callLayout.registers.length;
    if (call.args.length <= regCount) continue;

    // F57e: chained 1-armed clamps (`if (v > g) v = g; ...`) feeding an
    // explicit `order=rtl stage=after-push` mixed call can hoist independent
    // stack arguments progressively before each clamp (e.g. surface words
    // before a bottom-bound clamp, then the computed bottom word + color
    // before the register-arg clamps so AX can be reused).
    if (mergeBlock.label.startsWith("if_merge") && explicitlyRtl(call) &&
        call.stage === "after-push" && regCount > 0 && !byCall.has(call)) {
      type ClampLink = { entryId: BlockId; armId: BlockId; mergeId: BlockId; leftVar: HirVarId };
      const chain: ClampLink[] = [];
      let curMergeId = mergeId;
      while (chain.length < 8) {
        const curMerge = lir.blocks.get(curMergeId)!;
        if (!curMerge.label.startsWith("if_merge")) break;
        const preds = predecessors.get(curMergeId) ?? [];
        if (preds.length !== 2) break;
        let found: ClampLink | undefined;
        for (const p of preds) {
          const entryBlock = lir.blocks.get(p)!;
          const head = entryBlock.term;
          if (head.kind !== "branch-cmp" || (head.op !== "<" && head.op !== ">") ||
              head.falseTarget !== curMergeId || head.left.kind !== "var" || head.left.width !== 2) continue;
          const armId = head.trueTarget;
          if (!preds.includes(armId) || armId === p) continue;
          const leftVar = lir.vars.find(v => v.id === (head.left as Extract<LirVal, { kind: "var" }>).varId);
          if (!leftVar || leftVar.isParam || addressTakenVars(lir).has(leftVar.id)) continue;
          const pin = hints.peek("allocate", leftVar.declNodeId, "loc");
          if (!pin || !["ax", "bx", "cx", "dx"].includes(pin)) continue;
          const arm = lir.blocks.get(armId)!;
          if (arm.term.kind !== "jump" || arm.term.target !== curMergeId) continue;
          const set = arm.insts.at(-1);
          const headGlobalLoad = head.right.kind === "vreg"
            ? entryBlock.insts.find(n => n.kind === "load-global" && !n.volatile && sameValue(n.dst, head.right))
            : undefined;
          const armGlobalLoad = headGlobalLoad && (
            (arm.insts.length === 1 && arm.insts[0].kind === "load-global" && !arm.insts[0].volatile &&
              arm.insts[0].address === headGlobalLoad.address && sameValue(arm.insts[0].dst, head.left)) ||
            (arm.insts.length === 2 && arm.insts[0].kind === "load-global" && !arm.insts[0].volatile &&
              arm.insts[0].address === headGlobalLoad.address &&
              set?.kind === "mov" && sameValue(set.dst, head.left) && sameValue(set.src, arm.insts[0].dst)));
          const armImmOrMov = arm.insts.length === 1 && set?.kind === "mov" &&
            sameValue(set.dst, head.left) && sameValue(set.src, head.right);
          if (!armGlobalLoad && !armImmOrMov) continue;
          const mergeInsts = curMergeId === mergeId ? curMerge.insts.slice(0, callIdx) : curMerge.insts;
          if (mergeInsts.some(n => n.kind === "call" || n.kind === "intrinsic" || n.kind.startsWith("store-"))) continue;
          if (orderIdx.get(p)! >= orderIdx.get(curMergeId)!) continue;
          found = { entryId: p, armId, mergeId: curMergeId, leftVar: leftVar.id };
          break;
        }
        if (!found) break;
        chain.unshift(found);
        curMergeId = found.entryId;
      }
      if (chain.length >= 2 && chain.every(c => !byEntry.has(c.entryId))) {
        const sliceByArg = plan ? new Map(plan.argSlices.map(s => [s.argIndex, s])) : undefined;
        let topArg = call.args.length - 1;
        const plannedEntries: { entryId: BlockId; entry: DiamondHoistedEntry }[] = [];
        const allHoisted = new Set<number>();
        for (let ci = 0; ci < chain.length && topArg >= regCount; ci++) {
          const link = chain[ci];
          const tailChain = chain.slice(ci);
          const tailInsts: LirInst[] = [];
          for (const tl of tailChain) {
            tailInsts.push(...lir.blocks.get(tl.armId)!.insts);
            const mb = lir.blocks.get(tl.mergeId)!;
            tailInsts.push(...(tl.mergeId === mergeId ? mb.insts.slice(0, callIdx) : mb.insts));
          }
          const taintedVars = new Set<HirVarId>();
          const taintedVregs = new Set<VReg>();
          for (const tl of tailChain) {
            taintedVars.add(tl.leftVar);
            for (const inst of lir.blocks.get(tl.armId)!.insts) {
              for (const d of instEffects(inst).defs) {
                if (d.kind === "var") taintedVars.add(d.varId);
                else if (d.kind === "vreg") taintedVregs.add(d.id);
              }
            }
          }
          for (const inst of tailInsts) {
            const eff = instEffects(inst);
            const readsTainted = eff.uses.some(u =>
              (u.kind === "var" && taintedVars.has(u.varId)) ||
              (u.kind === "vreg" && taintedVregs.has(u.id)));
            for (const d of eff.defs) {
              if (d.kind === "var") {
                taintedVars.add(d.varId);
              } else if (d.kind === "vreg" && readsTainted) {
                taintedVregs.add(d.id);
              }
            }
          }
          const hoistedIndices: number[] = [];
          const globalLoads = new Map<number, Extract<LirInst, { kind: "load-global" }>>();
          const entryBlock = lir.blocks.get(link.entryId)!;
          let insertAfterIndex: number | undefined;
          for (let ai = topArg; ai >= regCount; ai--) {
            const a = call.args[ai];
            if ((a.kind === "var" && taintedVars.has(a.varId)) ||
                (a.kind === "vreg" && taintedVregs.has(a.id))) break;
            if (sliceByArg) {
              const sl = sliceByArg.get(ai);
              if (!sl) break;
              if (sl.insts.length > 0) {
                const load = sl.insts[0];
                if (sl.insts.length !== 1 || load.kind !== "load-global" || load.volatile ||
                    load.width !== 2 || load.dst.kind !== "vreg" || uses.get(load.dst.id) !== 1 ||
                    !sameValue(load.dst, a) ||
                    [load.origin.nodeId, load.hintNodeId, call.argNodeIds?.[ai]].some(n => n !== undefined &&
                      hints.listForNode(n).some(h => ["form", "pad", "loc"].includes(h.key)))) break;
                globalLoads.set(ai, load);
                hoistedIndices.push(ai);
                continue;
              }
            }
            if (a.kind === "var") {
              if (stackArrayVars.has(a.varId) || addressTakenVars(lir).has(a.varId)) break;
              // If this var is defined inside entryBlock (e.g. merge of the previous clamp),
              // push right after its last definition and verify no later use before the call.
              let lastDef = -1;
              for (let k = 0; k < entryBlock.insts.length; k++) {
                if (instEffects(entryBlock.insts[k]).defs.some(d => sameValue(d, a))) lastDef = k;
              }
              if (lastDef >= 0) {
                const usedLaterInEntry = entryBlock.insts.slice(lastDef + 1).some(n =>
                  instEffects(n).uses.some(u => sameValue(u, a))) ||
                  termUses(entryBlock.term).some(u => sameValue(u, a));
                const usedInTail = tailInsts.some(n => instEffects(n).uses.some(u => sameValue(u, a))) ||
                  tailChain.some(tl => termUses(lir.blocks.get(tl.entryId)!.term).some(u => sameValue(u, a)) ||
                    termUses(lir.blocks.get(tl.armId)!.term).some(u => sameValue(u, a)));
                if (usedLaterInEntry || usedInTail) break;
                insertAfterIndex = Math.max(insertAfterIndex ?? -1, lastDef);
              }
            } else if (a.kind === "vreg") {
              break;
            }
            hoistedIndices.push(ai);
          }
          if (hoistedIndices.length > 0) {
            const vals = hoistedIndices.filter(ai => !globalLoads.has(ai)).map(ai => call.args[ai]);
            plannedEntries.push({
              entryId: link.entryId,
              entry: {
                call,
                argIndices: hoistedIndices,
                vals,
                globalLoads,
                pureSlices: new Map(),
                ...(insertAfterIndex !== undefined ? { insertAfterIndex } : {}),
              },
            });
            for (const ai of hoistedIndices) allHoisted.add(ai);
            topArg = Math.min(...hoistedIndices) - 1;
          }
        }
        if (plannedEntries.length > 0) {
          for (const { entryId, entry } of plannedEntries) {
            const list = byEntry.get(entryId) ?? [];
            list.push(entry);
            byEntry.set(entryId, list);
          }
          byCall.set(call, allHoisted);
          continue;
        }
      }
    }

    // Find the nearest single-entry, single-exit acyclic diamond header `entryId`.
    // F56a: switch layout can place many other arms between a shared-call
    // clamp and its merge. Its header must be a direct predecessor, so
    // look there instead of imposing the ordinary layout-window limit.
    const sharedClamp = mergeBlock.label.startsWith("if_merge") &&
      ["shared-call", "shared-call-anchor"].includes(hints.peek("select", call.origin.nodeId, "form") ?? "");
    const entryCandidates = sharedClamp
      ? mergePreds.map(p => orderIdx.get(p)!).filter(ei => ei < mi).sort((a, b) => b - a)
      : Array.from({ length: Math.min(mi, 12) }, (_, n) => mi - 1 - n);
    for (const ei of entryCandidates) {
      const entryId = lir.blockOrder[ei];
      if (byEntry.has(entryId)) continue;
      let regionIds = new Set(lir.blockOrder.slice(ei, mi + 1));
      if (mergeBlock.label.startsWith("if_merge")) {
        // Unlike ?:, an arbitrary preceding if is a separate full
        // expression. Only cross a one-armed clamp (byte or pinned AX/CX).
        const head = lir.blocks.get(entryId)!.term;
        const shared = ["shared-call", "shared-call-anchor", "shared-call-keep-sp", "shared-call-reset-sp"].includes(
          hints.peek("select", call.origin.nodeId, "form") ?? "");
        // Shared-call layout can interleave another bucket's blocks with
        // this clamp. Use its actual CFG diamond, not a layout interval.
        if (shared && head.kind === "branch-cmp" && head.falseTarget === mergeId)
          regionIds = new Set([entryId, head.trueTarget, mergeId]);
        const sharedClampArm = sharedClamp && !preservesLegacyLirEncoding(lir);
        // F58b: a stack-only long helper may stage its constant divisor
        // across a private signed zero-clamp, just as a mixed call does.
        const constantClamp = !preservesLegacyLirEncoding(lir) && explicitlyRtl(call) &&
          call.stage === "after-push" && regCount === 0 && call.stackArgBytes?.length === 2 &&
          call.stackArgBytes.every(w => w === 4) && call.args.slice(2).every(a => a.kind === "imm") &&
          head.kind === "branch-cmp" && head.op === "<" && head.signed &&
          head.right.kind === "imm" && head.right.value === 0;
        const stagedFrameClamp = !preservesLegacyLirEncoding(lir) && explicitlyRtl(call) &&
          call.stage === "after-push" && regCount > 0 && head.kind === "branch-cmp" &&
          head.op === ">" && head.right.kind === "var" &&
          !addressTakenVars(lir).has(head.right.varId);
        if (regionIds.size !== 3 || head.kind !== "branch-cmp" ||
            (head.op !== ">" && !(head.op === "<" && head.left.width === 2)) ||
            (head.right.kind !== "imm" && !sharedClampArm && !stagedFrameClamp) ||
            head.falseTarget !== mergeId) continue;
        if (head.left.width !== 1) {
          const left = head.left;
          const v = left.kind === "var" ? lir.vars.find(x => x.id === left.varId) : undefined;
          if (!v || v.isParam || addressTakenVars(lir).has(v.id)) continue;
          const pin = hints.peek("allocate", v.declNodeId, "loc");
          if (head.op === "<" ? pin !== "cx" && !((sharedClamp || constantClamp) && pin === "ax") :
              pin !== "ax" && pin !== "cx" && !shared && !(stagedFrameClamp && pin === "bx")) continue;
        }
        const arm = lir.blocks.get(head.trueTarget);
        const set = arm?.insts.at(-1);
        const isZeroSub = sharedClampArm && head.right.kind === "imm" && head.right.value === 0 &&
          set?.kind === "alu" && set.op === "-" && sameValue(set.dst, head.left) &&
          sameValue(set.left, head.left) && sameValue(set.right, head.left);
        const entryInsts = lir.blocks.get(entryId)!.insts;
        const headGlobalLoad = sharedClampArm && head.right.kind === "vreg"
          ? entryInsts.find(n => n.kind === "load-global" && !n.volatile && sameValue(n.dst, head.right))
          : undefined;
        const armGlobalLoad = sharedClampArm && headGlobalLoad && (
          (arm?.insts.length === 1 && arm.insts[0].kind === "load-global" && !arm.insts[0].volatile &&
            arm.insts[0].address === headGlobalLoad.address && sameValue(arm.insts[0].dst, head.left)) ||
          (arm?.insts.length === 2 && arm.insts[0].kind === "load-global" && !arm.insts[0].volatile &&
            arm.insts[0].address === headGlobalLoad.address &&
            set?.kind === "mov" && sameValue(set.dst, head.left) && sameValue(set.src, arm.insts[0].dst)));
        const armMatches = arm && arm.term.kind === "jump" && arm.term.target === mergeId && (
          armGlobalLoad ||
          (arm.insts.length === 1 && (
            isZeroSub ||
            (set?.kind === "mov" && sameValue(set.dst, head.left) && sameValue(set.src, head.right))
          )));
        const allowedClampHint = (id: number | undefined) => {
          if (id === undefined) return true;
          const hs = hints.listForNode(id);
          if (!hs.length) return true;
          return (sharedClampArm || constantClamp) && hs.every(h => h.key === "form" && (h.value === "or" || h.value === "dir-r" || h.value === "sub-zero"));
        };
        if (!armMatches ||
            ![head.compareNodeId, head.controlNodeId, set?.origin.nodeId, set && "hintNodeId" in set ? set.hintNodeId : undefined].every(allowedClampHint)) continue;
      }
      let valid = true;
      for (const bid of regionIds) {
        if (bid !== entryId) {
          const ps = predecessors.get(bid) ?? [];
          if (!ps.length || ps.some(p => !regionIds.has(p))) { valid = false; break; }
        }
        if (bid !== mergeId) {
          const ss = [...new Set(successors(lir.blocks.get(bid)!.term))];
          const bIdx = orderIdx.get(bid)!;
          if (!ss.length || ss.some(s => !regionIds.has(s) || orderIdx.get(s)! <= bIdx)) { valid = false; break; }
          if (bid !== entryId) {
            const bInsts = lir.blocks.get(bid)!.insts;
            if (bInsts.some(inst => inst.kind === "call" || inst.kind === "intrinsic")) { valid = false; break; }
          }
        }
      }
      if (!valid) continue;

      const interiorWrittenVars = new Set<HirVarId>();
      const interiorWrittenVregs = new Set<VReg>();
      for (const bid of regionIds) {
        if (bid === entryId || bid === mergeId) continue;
        for (const inst of lir.blocks.get(bid)!.insts) {
          for (const d of instEffects(inst).defs) {
            if (d.kind === "var") interiorWrittenVars.add(d.varId);
            else if (d.kind === "vreg") interiorWrittenVregs.add(d.id);
          }
        }
      }
      if (interiorWrittenVars.size === 0 && interiorWrittenVregs.size === 0) continue;

      // Propagate taint from interior writes through mergeBlock.insts[0..callIdx-1]
      // to find the rightmost call argument `ternaryArgIdx` fed by the diamond.
      const mergeWrittenVars = new Set<HirVarId>();
      const mergeDefinedVregs = new Set<VReg>();
      const taintedVars = new Set<HirVarId>(interiorWrittenVars);
      const taintedVregs = new Set<VReg>(interiorWrittenVregs);
      for (let k = 0; k < callIdx; k++) {
        const eff = instEffects(mergeBlock.insts[k]);
        const readsTainted = eff.uses.some(u =>
          (u.kind === "var" && taintedVars.has(u.varId)) ||
          (u.kind === "vreg" && taintedVregs.has(u.id)));
        for (const d of eff.defs) {
          if (d.kind === "var") {
            mergeWrittenVars.add(d.varId);
            if (readsTainted) taintedVars.add(d.varId);
          } else if (d.kind === "vreg") {
            mergeDefinedVregs.add(d.id);
            if (readsTainted) taintedVregs.add(d.id);
          }
        }
      }
      let ternaryArgIdx = -1;
      for (let ai = call.args.length - 1; ai >= 0; ai--) {
        const a = call.args[ai];
        if ((a.kind === "var" && taintedVars.has(a.varId)) ||
            (a.kind === "vreg" && taintedVregs.has(a.id))) {
          ternaryArgIdx = ai;
          break;
        }
      }
      if (ternaryArgIdx < 0) continue;

      const sliceByArg = plan ? new Map(plan.argSlices.map(s => [s.argIndex, s])) : undefined;
      const hoistedIndices: number[] = [];
      const globalLoads = new Map<number, Extract<LirInst, { kind: "load-global" }>>();
      const pureSlices = new Map<number, readonly LirInst[]>();
      const intervening = [...regionIds].flatMap(bid => bid === entryId ? [] :
        bid === mergeId ? mergeBlock.insts.slice(0, callIdx) : lir.blocks.get(bid)!.insts);
      for (let ai = call.args.length - 1; ai > ternaryArgIdx && ai >= regCount; ai--) {
        if (sliceByArg) {
          const sl = sliceByArg.get(ai);
          if (!sl) break;
          if (sl.insts.length > 0) {
            const load = sl.insts[0];
            if (sl.insts.length !== 1 || load.kind !== "load-global" || load.volatile ||
                load.width !== 2 || load.dst.kind !== "vreg" || uses.get(load.dst.id) !== 1 ||
                !sameValue(load.dst, call.args[ai]) ||
                [load.origin.nodeId, load.hintNodeId, call.argNodeIds?.[ai]].some(n => n !== undefined &&
                  hints.listForNode(n).some(h => ["form", "pad", "loc"].includes(h.key))) ||
                intervening.some(inst => inst.kind === "store-ind" || inst.kind === "store-far" ||
                  inst.kind === "call" || inst.kind === "intrinsic" ||
                  (inst.kind === "store-global" &&
                    Array.from({ length: inst.width }, (_, n) => (inst.address + n) & 0xffff)
                      .some(addr => addr === (load.address & 0xffff) || addr === ((load.address + 1) & 0xffff))))) {
              // A short, closed pure chain can be evaluated at the entry.
              // No value defined by the diamond or merge may feed it.
              const defs = new Set<VReg>();
              const pure = sl.insts.length <= 3 && !intervening.some(n =>
                n.kind === "call" || n.kind === "intrinsic" || n.kind.startsWith("store-")) &&
                !hints.listForNode(call.argNodeIds?.[ai] ?? 0).length &&
                sl.insts.every(n => {
                  if (!["load-global", "alu", "shift", "extend", "mov"].includes(n.kind) ||
                      isAddrOfInst(n) || n.kind === "load-global" && n.volatile ||
                      [n.origin.nodeId, "hintNodeId" in n ? n.hintNodeId : undefined].some(id => id !== undefined && hints.listForNode(id).length)) return false;
                  const eff = instEffects(n);
                  if (eff.uses.some(u => u.kind === "var" && (interiorWrittenVars.has(u.varId) || mergeWrittenVars.has(u.varId)) ||
                      u.kind === "vreg" && !defs.has(u.id) && (interiorWrittenVregs.has(u.id) || mergeDefinedVregs.has(u.id)))) return false;
                  if (eff.defs.some(d => d.kind !== "vreg" || uses.get(d.id) !== 1)) return false;
                  for (const d of eff.defs) if (d.kind === "vreg") defs.add(d.id);
                  return true;
                });
              if (!pure || !sl.insts.some(n => instEffects(n).defs.some(d => sameValue(d, call!.args[ai])))) break;
              pureSlices.set(ai, sl.insts);
            } else globalLoads.set(ai, load);
            hoistedIndices.push(ai);
            continue;
          }
        }
        const arg = call.args[ai];
        if (arg.kind === "var") {
          if (stackArrayVars.has(arg.varId) || interiorWrittenVars.has(arg.varId) || mergeWrittenVars.has(arg.varId)) break;
          // A mixed call pushes an unchanged frame parameter that the
          // diamond itself reads directly in the merge block. One the
          // diamond never reads is independent of it, so the explicit
          // `order=rtl` (required above) pushes it ahead of the condition,
          // just as for a pure stack call.
          const info = lir.vars.find(v => v.id === arg.varId);
          const readByDiamond = [...regionIds].some(bid => {
            const b = lir.blocks.get(bid)!;
            const reads = (v: LirVal) => v.kind === "var" && v.varId === arg.varId;
            return bid === mergeId ? mergeBlock.insts.slice(0, callIdx).some(n => instEffects(n).uses.some(reads)) :
              b.insts.some(n => instEffects(n).uses.some(reads)) || termUses(b.term).some(reads);
          });
          if (ternaryArgIdx >= regCount && regCount && info?.isParam && readByDiamond &&
              !hints.peek("allocate", info.declNodeId, "loc") &&
              (info.paramIndex ?? -1) >= lir.callLayout.registers.length) break;
        } else if (arg.kind === "vreg") {
          if (interiorWrittenVregs.has(arg.id) || mergeDefinedVregs.has(arg.id)) break;
        }
        hoistedIndices.push(ai);
      }
      if (hoistedIndices.length > 0) {
        const list = byEntry.get(entryId) ?? [];
        // The outer callee-cleaned call's right-hand arguments precede the
        // entire inner call, including its own hoisted arguments. Require
        // the outer RTL plan to contain the inner call and only move a
        // suffix of independent scalar reads or constants.
        let enclosing = call;
        const outerEntries: DiamondHoistedEntry[] = [];
        let complete = true;
        for (const outer of mergeBlock.insts.slice(callIdx + 1)) {
          if (outer.kind !== "call") continue;
          const outerPlan = rtlPlans.get(outer);
          const outerIdx = mergeBlock.insts.indexOf(outer);
          const directNested = !outerPlan?.sliceSet.has(enclosing) &&
            outerIdx === mergeBlock.insts.indexOf(enclosing) + 1 &&
            enclosing.callLayout.cleanup === "callee" && outer.callLayout.cleanup === "callee" &&
            !outer.callLayout.registers.length && outer.args.length === 4 &&
            hints.listForNode(outer.origin.nodeId).some(h => h.key === "order" && h.value === "rtl") &&
            enclosing.dst?.kind === "vreg" && enclosing.dstHi?.kind === "vreg" &&
            sameValue(outer.args[0], enclosing.dst) && sameValue(outer.args[1], enclosing.dstHi) &&
            uses.get(enclosing.dst.id) === 1 && uses.get(enclosing.dstHi.id) === 1 &&
            outer.args[2].kind === "imm" && outer.args[3].kind === "imm";
          if (!outerPlan?.sliceSet.has(enclosing) && !directNested) continue;
          if (directNested) {
            outerEntries.unshift({ call: outer, argIndices: [3, 2],
              vals: [outer.args[3], outer.args[2]], globalLoads: new Map(), pureSlices: new Map() });
            enclosing = outer;
            continue;
          }
          if (enclosing.callLayout.cleanup !== "callee" || outer.callLayout.cleanup !== "callee" ||
              !hints.listForNode(outer.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")) {
            complete = false; break;
          }
          const nestedIndex = outerPlan.argSlices.find(s => s.insts.includes(enclosing))!.argIndex;
          const indices: number[] = [];
          const globals = new Map<number, Extract<LirInst, { kind: "load-global" }>>();
          const prefix = mergeBlock.insts.slice(0, mergeBlock.insts.indexOf(outer))
            .filter(n => !outerPlan.sliceSet.has(n));
          for (let ai = outer.args.length - 1; ai > nestedIndex && ai >= outer.callLayout.registers.length; ai--) {
            const slice = outerPlan.argSlices.find(s => s.argIndex === ai);
            const a = outer.args[ai];
            const load = slice?.insts.length === 1 ? slice.insts[0] : undefined;
            if (load?.kind === "load-global" && !load.volatile && load.width === 2 &&
                load.dst.kind === "vreg" && uses.get(load.dst.id) === 1 && sameValue(load.dst, a) &&
                [load.origin.nodeId, load.hintNodeId, outer.argNodeIds?.[ai]].every(n => n === undefined ||
                  !hints.listForNode(n).some(h => ["form", "pad", "loc"].includes(h.key))) &&
                ![...prefix, ...[...regionIds].filter(b => b !== entryId && b !== mergeId)
                  .flatMap(b => lir.blocks.get(b)!.insts)].some(n =>
                    n.kind === "call" || n.kind === "intrinsic" || n.kind.startsWith("store-"))) {
              globals.set(ai, load);
              indices.push(ai);
              continue;
            }
            if (!slice || slice.insts.length || a.width !== 2 ||
                a.kind !== "imm" && (a.kind !== "var" || stackArrayVars.has(a.varId) ||
                  addressTakenVars(lir).has(a.varId) || interiorWrittenVars.has(a.varId) ||
                  mergeBlock.insts.slice(0, mergeBlock.insts.indexOf(outer)).some(n => instEffects(n).defs.some(d => sameValue(d, a))))) {
              complete = false; break;
            }
            indices.push(ai);
          }
          if (!complete) break;
          if (indices.length) outerEntries.unshift({ call: outer, argIndices: indices,
            vals: indices.filter(ai => !globals.has(ai)).map(ai => outer.args[ai]), globalLoads: globals, pureSlices: new Map() });
          enclosing = outer;
        }
        // Do not interleave pre-pushed inner words with a later outer push.
        if (!complete) continue;
        for (const entry of outerEntries) {
          list.push(entry);
          byCall.set(entry.call, new Set(entry.argIndices));
        }
        list.push({ call, argIndices: hoistedIndices, vals: hoistedIndices.filter(ai => !globalLoads.has(ai) && !pureSlices.has(ai)).map(ai => call.args[ai]), globalLoads, pureSlices });
        byEntry.set(entryId, list);
        byCall.set(call, new Set(hoistedIndices));
      }
      break;
    }
  }
  // F58b: push a private DX:AX wide value immediately after its two
  // initialization moves, before an independent second wide computation.
  // The same-block schedule keeps the original evaluation order; only the
  // argument's stack capture moves. No calls, aliasing stores, or other
  // staged slices may intervene.
  for (const block of lir.blocks.values()) {
    if (byEntry.has(block.id)) continue;
    for (let ci = 0; ci < block.insts.length; ci++) {
      const call = block.insts[ci];
      if (call.kind !== "call" || call.indirect || call.stage !== "after-push" ||
          call.callLayout.registers.length || call.args.length !== 4 || call.stackArgBytes?.length !== 2 ||
          !call.stackArgBytes.every(w => w === 4) || rtlPlans.has(call) ||
          hints.peek("select", call.origin.nodeId, "form") !== undefined ||
          byCall.has(call) || hints.peek("lir", call.origin.nodeId, "order") !== "rtl") continue;
      const [leftLo, leftHi, lo, hi] = call.args;
      if (lo.kind !== "var" || hi.kind !== "var" || leftLo.kind !== "var" || leftHi.kind !== "var") continue;
      const pair = [...lir.wideVars?.values() ?? []].find(p => p.loVarId === lo.varId && p.hiVarId === hi.varId);
      if (!pair || hints.peek("allocate", pair.declNodeId, "wide") !== "dx:ax" ||
          [lo,hi].some(v => addressTakenVars(lir).has(v.varId)) ||
          [leftLo,leftHi].some(v => sameValue(v,lo) || sameValue(v,hi))) continue;
      const code = block.insts;
      for (let j = ci - 2; j >= 2; j--) {
        const [producer, low, high] = code.slice(j-2,j+1);
        if (producer.kind !== "sext16to32" || low.kind !== "mov" || high.kind !== "mov" ||
            !sameValue(low.dst,lo) || !sameValue(high.dst,hi) ||
            !sameValue(low.src,producer.dstLo) || !sameValue(high.src,producer.dstHi)) continue;
        const tail = code.slice(j+1,ci);
        if (!tail.some(n => n.kind === "alu-pair") || tail.some(n =>
            !["mov","alu","alu-pair","shift","extend","sext16to32","load-global","load-ind"].includes(n.kind) ||
            instEffects(n).defs.some(d => sameValue(d,lo) || sameValue(d,hi)) ||
            isAddrOfInst(n))) break;
        // Do not stage across any producer already owned by a different
        // call's schedule, and leave the wide argument pure until the push.
        if ([...rtlPlans.values()].some(p => [producer, low, high, ...tail, call].some(n => p.sliceSet.has(n)))) break;
        byEntry.set(block.id, [{call, argIndices:[3,2], vals:[hi,lo], globalLoads:new Map(),
          pureSlices:new Map(), insertAfterIndex:j}]);
        byCall.set(call,new Set([3,2]));
        break;
      }
      if (byEntry.has(block.id)) break;
    }
  }
  return { byEntry, byCall };
}

// A private scalar snapshot that is consumed only by a trailing stack
// argument may reside directly on the outgoing stack. Preserve the source
// order of global reads, including reads before intervening memory writes.
export function earlyGlobalArgPushes(lir: LirFunction, hints: HintTable, plans: ReadonlyMap<LirInst, RtlCallPlan>) {
  const byLoad = new Map<LirInst, number>();
  const byCall = new Map<LirInst, Set<number>>();
  if (preservesLegacyLirEncoding(lir)) return { byLoad, byCall };
  const taken = addressTakenVars(lir);
  const allInsts = [...lir.blocks.values()].flatMap(b => [...b.insts]);
  const sliced = new Set([...plans.values()].flatMap(p => [...p.sliceSet]));
  for (const block of lir.blocks.values()) for (const [i, call] of block.insts.entries()) {
    if (call.kind !== "call" || call.indirect || sliced.has(call) || call.stage === "before-push" || call.callLayout.registers.length ||
        hints.peek("lir", call.origin.nodeId, "order") !== "rtl" ||
        hints.listForNode(call.origin.nodeId).some(h => h.key === "form" && h.value !== "far" || h.key === "pad")) continue;
    const captures: {load: Extract<LirInst,{kind:"load-global"}>; argIndex: number}[] = [];
    let end = i;
    for (let ai = call.args.length - 1; ai >= 0; ai--) {
      const arg = call.args[ai];
      if (arg.kind !== "var" || arg.width !== 2 || taken.has(arg.varId)) break;
      const v = lir.vars.find(v => v.id === arg.varId);
      if (!v || v.isParam || v.arrayBytes !== undefined || hints.listForNode(v.declNodeId).length) break;
      const writes = allInsts.filter(n => instEffects(n).defs.some(d => sameValue(d,arg)));
      const reads = allInsts.reduce((n,p) => n + instEffects(p).uses.filter(u => sameValue(u,arg)).length, 0) +
        [...lir.blocks.values()].reduce((n,b) => n + termUses(b.term).filter(u => sameValue(u,arg)).length, 0);
      const load = writes[0];
      if (writes.length !== 1 || reads !== 1 || load.kind !== "load-global" || load.width !== 2 || load.volatile ||
          sliced.has(load) || [load.origin.nodeId,load.hintNodeId].some(id => id !== undefined && hints.listForNode(id).length)) break;
      const at = block.insts.indexOf(load);
      if (at < 0 || at >= i || (captures.length && at !== end + 1)) break;
      if (!captures.length && !block.insts.slice(at + 1,i).every(n =>
        n.kind === "alu" || n.kind === "mov" || n.kind === "load-global" || n.kind === "store-global" ||
        n.kind === "intrinsic" && ["dos_es_store16","dos_es_store8","dos_get_es"].includes(n.name))) break;
      end = at;
      captures.push({load,argIndex:ai});
    }
    if (captures.length < 2 || !block.insts.slice(end+1,i).some(n => n.kind === "store-global" ||
        n.kind === "intrinsic" && n.name.startsWith("dos_es_store"))) continue;
    byCall.set(call,new Set(captures.map(c => c.argIndex)));
    for (const c of captures) byLoad.set(c.load,c.load.address);
  }
  return {byLoad,byCall};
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
      if (call.kind !== "call" || call.indirect || !preservesLegacyLirEncoding(lir) && (saturationCalls.has(call) || prePushedCalls.has(call))) continue;
      const orderHint = hints.listForNode(call.origin.nodeId).find(h => h.key === "order");
      const mixedCallee = call.callLayout.cleanup === "callee" &&
        call.callLayout.registers.length > 0 && call.callLayout.stackBytes > 0;
      // F54b: a typed cache-index argument of an inner call also follows
      // RTL when the enclosing call explicitly requests that schedule.
      const lastArgLoad = insts[i - 1];
      // F55a: a wide cached field owns its shared address and both loads;
      // the right-hand signed pointer byte is an independent wide slice.
      const wideCachedIndex = (at: number): boolean => {
        if (preservesLegacyLirEncoding(lir) || at < 2) return false;
        const [scale, lo, hi] = insts.slice(at - 2, at + 1);
        return scale.kind === "mul" && scale.dst.kind === "vreg" &&
          scale.hintNodeId !== undefined && hints.peek("select", scale.hintNodeId, "form") === "cache-index" &&
          lo.kind === "load-ind" && hi.kind === "load-ind" && !lo.volatile && !hi.volatile &&
          lo.width === 2 && hi.width === 2 && hi.disp === lo.disp + 2 &&
          sameValue(lo.addr, scale.dst) && sameValue(hi.addr, scale.dst) && uses.get(scale.dst.id) === 2 &&
          lo.dst.kind === "vreg" && hi.dst.kind === "vreg" && uses.get(lo.dst.id) === 1 && uses.get(hi.dst.id) === 1 &&
          sameValue(lo.dst, call.args[0]) && sameValue(hi.dst, call.args[1]) &&
          call.stackArgBytes?.[0] === 4;
      };
      const wideCachedArg = !preservesLegacyLirEncoding(lir) && !call.callLayout.registers.length && call.args.length === 4 &&
        call.stackArgBytes?.[1] === 4 && i >= 7 && wideCachedIndex(i - 5) &&
        insts[i - 4].kind === "load-global" && insts[i - 3].kind === "load-ind" &&
        insts[i - 2].kind === "extend" && insts[i - 1].kind === "sext16to32";
      const cachedIndexArg = !preservesLegacyLirEncoding(lir) && !orderHint &&
        call.dst?.kind === "vreg" && call.callLayout.cleanup === "callee" &&
        !call.callLayout.registers.length &&
        (wideCachedArg || (lastArgLoad?.kind === "load-ind" && !lastArgLoad.volatile &&
        call.args.length > 1 && sameValue(lastArgLoad.dst, call.args[0]) &&
        insts.slice(0, i - 1).some(n => n.kind === "mul" && n.hintNodeId !== undefined &&
          hints.peek("select", n.hintNodeId, "form") === "cache-index" &&
          sameValue(n.dst, lastArgLoad.addr)) &&
        call.args.slice(1).every(a => a.kind === "imm" || a.kind === "var" && !addressTakenVars(lir).has(a.varId)))) &&
        insts.slice(i + 1).some(n => n.kind === "call" && n.args.some(a => sameValue(a, call.dst!)) &&
          hints.peek("lir", n.origin.nodeId, "order") === "rtl" &&
          (n.stage === "after-push" || wideCachedArg && n.stage !== "before-push"));
      const automatic = !preservesLegacyLirEncoding(lir) && !orderHint &&
        (cachedIndexArg || mixedCallee || call.stage === "after-push" && insts.slice(0, i).some(n =>
          n.kind === "intrinsic" && n.name === "dos_get_es") ||
          !call.callLayout.registers.length &&
          call.args.filter(a => a.kind === "vreg" && insts.slice(0, i).some(n =>
            n.kind === "extend" && n.mode !== "trunc" && sameValue(n.dst, a))).length >= 2);
      if (!automatic && orderHint?.value !== "rtl") continue;
      if (automatic && mixedCallee && insts[i - 1]?.kind === "near-to-far") continue;
      const regCount = call.callLayout.registers.length;
      if (call.args.length <= regCount) continue;
      // A wide indexed read can follow the pushes of an independent
      // local buffer address and radix, even when its index comes from a
      // caller-cleaned nested call. Own the entire contiguous expression;
      // both loads share the scale and the private assignment is retained.
      if (!preservesLegacyLirEncoding(lir) && orderHint?.value === "rtl" &&
          call.stage !== "before-push" && call.callLayout.cleanup === "caller" &&
          regCount === 0 && call.args.length === 4 && call.stackArgBytes?.[0] === 4 && i >= 6) {
        const [add, inner, save, scale, lo, hi] = insts.slice(i - 6, i);
        const buffer = call.args[2], radix = call.args[3];
        if (buffer.kind === "var" && lir.vars.some(v => v.id === buffer.varId && v.arrayBytes !== undefined) &&
            radix.kind === "imm" && radix.width === 2 &&
            add.kind === "alu" && add.op === "+" && add.left.kind === "var" && add.right.kind === "imm" &&
            add.dst.kind === "vreg" && add.dst.width === 2 && uses.get(add.dst.id) === 1 &&
            inner.kind === "call" && !inner.indirect && inner.stage === "after-push" &&
            inner.callLayout.cleanup === "caller" && inner.callLayout.registers.length === 0 &&
            inner.args.length === 1 && inner.callLayout.stackBytes === 2 && sameValue(inner.args[0], add.dst) &&
            inner.dst?.kind === "vreg" && !inner.dstHi && uses.get(inner.dst.id) === 2 &&
            save.kind === "mov" && save.dst.kind === "var" && !isAddrOfInst(save) &&
            !addressTakenVars(lir).has(save.dst.varId) && sameValue(save.src, inner.dst) &&
            scale.kind === "shift" && scale.op === "shl" && scale.count.kind === "imm" &&
            sameValue(scale.value, inner.dst) && scale.dst.kind === "vreg" && uses.get(scale.dst.id) === 2 &&
            lo.kind === "load-ind" && hi.kind === "load-ind" && !lo.volatile && !hi.volatile &&
            lo.width === 2 && hi.width === 2 && hi.disp === lo.disp + 2 &&
            sameValue(lo.addr, scale.dst) && sameValue(hi.addr, scale.dst) &&
            lo.dst.kind === "vreg" && hi.dst.kind === "vreg" && uses.get(lo.dst.id) === 1 && uses.get(hi.dst.id) === 1 &&
            sameValue(lo.dst, call.args[0]) && sameValue(hi.dst, call.args[1]) &&
            [add, inner, save, scale, lo, hi].every(n => [n.origin.nodeId, "hintNodeId" in n ? n.hintNodeId : undefined].every(id =>
              id === undefined || !hints.listForNode(id).some(h => h.key === "form" || h.key === "pad"))) &&
            !result.get(inner)?.sliceSet.size) {
          const suffix = insts.slice(i - 6, i);
          result.set(call, { argSlices: [
            {argIndex:3, insts:[]}, {argIndex:2, insts:[]},
            {argIndex:1, insts:[add, inner, save, scale, hi]}, {argIndex:0, insts:[lo]},
          ], sliceSet: new Set(suffix) });
          continue;
        }
      }
      // F56e: constant suffixes can be streamed through a complete nested
      // expression, including atomic low/high producers. Only accept a
      // contiguous, exclusively owned suffix. The constant words are
      // independent of all reads/calls; no frame reset or indirect call may
      // run with these outstanding words on the stack.
      if (!preservesLegacyLirEncoding(lir) && orderHint?.value === "rtl" &&
          regCount === 0 && call.stage !== "before-push") {
        const firstWidth = call.stackArgBytes?.[0] === 4 ? 2 : 1;
        const first = call.args.slice(0, firstWidth);
        const rest = call.args.slice(firstWidth);
        if (rest.length && rest.every(a => a.kind === "imm" && a.width === 2) &&
            first.every(a => a.kind === "vreg")) {
          const needed = new Set(first.map(a => (a as Extract<LirVal, {kind:"vreg"}>).id));
          const suffix: LirInst[] = [];
          let scan = i - 1, nestedCount = 0;
          while (scan >= 0 && needed.size) {
            const n = insts[scan];
            const e = instEffects(n);
            const safeNested = n.kind === "call" && !n.indirect &&
              n.callLayout.cleanup === "callee" && !n.callLayout.registers.length &&
              hints.peek("lir", n.origin.nodeId, "order") === "rtl" &&
              !hints.listForNode(n.origin.nodeId).some(h => h.key === "form" || h.key === "pad");
            const pure = n.kind === "mul-wide" || n.kind === "extend" ||
              n.kind === "sext16to32" || n.kind === "load-global" && !n.volatile ||
              n.kind === "load-ind" && !n.volatile || n.kind === "mul" || n.kind === "alu" ||
              n.kind === "mov" && !isAddrOfInst(n);
            if ((!safeNested && !pure) || !e.defs.length ||
                e.defs.some(d => d.kind !== "vreg") ||
                !e.defs.some(d => d.kind === "vreg" && needed.has(d.id))) break;
            for (const d of e.defs) if (d.kind === "vreg") needed.delete(d.id);
            for (const u of e.uses) if (u.kind === "vreg") needed.add(u.id);
            suffix.unshift(n);
            if (safeNested) nestedCount++;
            scan--;
          }
          // At least one nested call, and either another nested level or
          // wide arithmetic, distinguish this from the existing simple
          // single-call scheduling rules.
          if (!needed.size && nestedCount && (nestedCount > 1 || suffix.some(n => n.kind === "mul-wide")) &&
              suffix.every(n => [...result.get(n)?.sliceSet ?? []].every(p => suffix.includes(p))) &&
              suffix.every(n => instEffects(n).defs.every(d => d.kind !== "vreg" ||
                (uses.get(d.id) ?? 0) === [...suffix, call].reduce((count,p) =>
                  count + instEffects(p).uses.filter(u => sameValue(u,d)).length, 0)))) {
            result.set(call, {
              argSlices: call.args.map((_, argIndex) => ({
                argIndex, insts: argIndex === firstWidth - 1 ? suffix : [],
              })).reverse(),
              sliceSet: new Set(suffix),
            });
            continue;
          }
        }
      }
      if (!preservesLegacyLirEncoding(lir)) {
        const suffix = insts.slice(Math.max(0,i-7),i);
        const candidate = rtlSignedByteSavedWide(lir,hints,call,suffix) ?
          suffix : insts.slice(Math.max(0,i-6),i);
        const saved = rtlSignedByteSavedWide(lir,hints,call,candidate);
        if (saved) {
          result.set(call, {
            argSlices: [
              {argIndex:3,insts:[saved.right,saved.lo,saved.hi]},
              {argIndex:2,insts:[]},
              {argIndex:1,insts:candidate.slice(0,-3)},
              {argIndex:0,insts:[]},
            ],
            sliceSet:new Set(candidate),
          });
          continue;
        }
      }
      // F58b: two independent in-place shift/increment arguments. Keep
      // preceding copies/snapshots in the prefix even if the right word
      // originally supplied the left word's value.
      if (!preservesLegacyLirEncoding(lir) && orderHint?.value === "rtl" &&
          call.stage === "after-push" && regCount === 0 && call.args.length === 2 &&
          call.stackArgBytes?.length === 2 && call.stackArgBytes.every(w => w === 2) && i >= 4) {
        const [left,right] = call.args;
        const [ls,la,rs,ra] = insts.slice(i-4,i);
        const matches = (s:LirInst,a:LirInst,v:LirVal) => v.kind === "var" && v.width === 2 &&
          !addressTakenVars(lir).has(v.varId) && s.kind === "shift" &&
          sameValue(s.dst,v) && sameValue(s.value,v) && s.count.kind === "imm" && s.count.value === 1 &&
          a.kind === "alu" && a.op === "+" && sameValue(a.dst,v) && sameValue(a.left,v) &&
          a.right.kind === "imm" && a.right.value === 1;
        if (!sameValue(left,right) && matches(ls,la,left) && matches(rs,ra,right)) {
          result.set(call,{argSlices:[{argIndex:1,insts:[rs,ra]},{argIndex:0,insts:[ls,la]}],
            sliceSet:new Set([ls,la,rs,ra])});
          continue;
        }
      }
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
        // F58b: a separate private frame RMW is not part of a later
        // constant-divisor wide multiply argument. Keep the update before
        // the constant pushes; assignments to registers inside the arg
        // remain eligible for slicing.
        if (regCount === 0 && call.stage === undefined && call.stackArgBytes?.length === 2 &&
            call.stackArgBytes.every(w => w === 4) && call.args.slice(2).every(a => a.kind === "imm") &&
            candidate.kind === "alu" && sameValue(candidate.left,def) && candidate.right.kind === "var" &&
            lir.vars.some(v => v.id === def.varId && hints.peek("allocate",v.declNodeId,"loc") === "stack") &&
            (candidate.origin.span.endLine < call.origin.span.line ||
              candidate.origin.span.endLine === call.origin.span.line && candidate.origin.span.endColumn <= call.origin.span.column)) return false;
        if (readVars.has(def.varId)) return true;
        return argIndex >= regCount && candidate.kind === "mov" && !isAddrOfInst(candidate) &&
          (candidate.src.kind === "var" && readVars.has(candidate.src.varId) ||
           candidate.src.kind === "vreg" && sameValue(candidate.src, call.args[argIndex]));
      };
      const explicitRtl = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir);
      const nestedRegisterArg = explicitRtl && regCount > 0 && insts.slice(0, i).some(n => n.kind === "call" && n.dst);
      for (let argIndex = call.args.length - 1; argIndex >= (nestedRegisterArg ? 0 : regCount); argIndex--) {
        // Register arguments normally remain in the prefix. A nested call
        // producing one can instead execute after all outgoing stack pushes.
        const registerSlice = argIndex < regCount;
        const arg = call.args[argIndex];
        if (registerSlice && arg.kind !== "vreg") continue;
        if (registerSlice && cursor < 0) break;
        const slice: LirInst[] = [];
        const definedVregs = new Set<VReg>();
        const writtenVars = new Set<HirVarId>();
        const readVars = new Set<HirVarId>();
        // While walking a pure expression backward, recognize its embedded
        // post-update as a unit: the captured old value feeds both the
        // update and the rest of this argument, not another slice.
        const absorbPostUpdate = (needed: Set<VReg>): boolean => {
          if (!explicitRtl || registerSlice || cursor < 1) return false;
          const update = insts[cursor], capture = insts[cursor - 1];
          if (capture.kind !== "mov" || isAddrOfInst(capture) ||
              capture.dst.kind !== "vreg" || capture.src.kind !== "var" ||
              !needed.has(capture.dst.id) || uses.get(capture.dst.id) !== 2 ||
              update.kind !== "alu" || (update.op !== "+" && update.op !== "-") ||
              !sameValue(update.dst, capture.src) || !sameValue(update.left, capture.dst) ||
              update.right.kind !== "imm" || update.right.value !== 1 ||
              addressTakenVars(lir).has(capture.src.varId)) return false;
          const id = capture.src.varId;
          if (collected.some(c => c.readVars.has(id) || c.writtenVars.has(id) ||
              c.insts.some(n => impure(n)))) return false;
          needed.delete(capture.dst.id);
          definedVregs.add(capture.dst.id);
          writtenVars.add(id);
          readVars.add(id);
          slice.push(update, capture);
          cursor -= 2;
          return true;
        };
        const argTail = insts[cursor];
        let matchedPostInc = false;
        let handledArg = false;
        if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && arg.kind === "vreg" && cursor >= 1 &&
            collected.every(c => c.insts.every(x => !impure(x) ||
              (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && x.kind === "load-far")) &&
              [...c.readVars].every(v => lir.vars.find(lv => lv.id === v)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v)))) {
          // A local post-update is a snapshot followed by an ALU write
          // directly to the same variable (rather than a separate store).
          const localAlu = insts[cursor], localRead = insts[cursor - 1];
          if (localRead.kind === "mov" && !isAddrOfInst(localRead) &&
              localRead.src.kind === "var" && localRead.src.width === 2 &&
              localRead.dst.width === 2 && sameValue(localRead.dst, arg) &&
              uses.get(arg.id) === 2 &&
              localAlu.kind === "alu" && (localAlu.op === "+" || localAlu.op === "-") &&
              sameValue(localAlu.dst, localRead.src) && sameValue(localAlu.left, arg) &&
              localAlu.right.kind === "imm" && localAlu.right.value === 1 &&
              !addressTakenVars(lir).has(localRead.src.varId)) {
            slice.push(localRead, localAlu);
            definedVregs.add(arg.id);
            readVars.add(localRead.src.varId);
            writtenVars.add(localRead.src.varId);
            cursor -= 2;
            matchedPostInc = true;
          } else if (cursor >= 2) {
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
        }
        if (explicitRtl && !registerSlice && !matchedPostInc && arg.kind === "vreg" &&
            uses.get(arg.id) === 2 && cursor >= 1) {
          const update = insts[cursor], capture = insts[cursor - 1];
          const localId = capture.kind === "mov" && capture.src.kind === "var" ? capture.src.varId : undefined;
          if (localId !== undefined && capture.kind === "mov" && !isAddrOfInst(capture) &&
              sameValue(capture.dst, arg) && capture.src.kind === "var" &&
              update.kind === "alu" && (update.op === "+" || update.op === "-") &&
              sameValue(update.dst, capture.src) && sameValue(update.left, arg) &&
              update.right.kind === "imm" && !addressTakenVars(lir).has(localId) &&
              collected.every(c => !c.readVars.has(localId) && !c.writtenVars.has(localId) &&
                c.insts.every(n => !impure(n)))) {
            slice.push(capture, update);
            definedVregs.add(arg.id);
            writtenVars.add(capture.src.varId);
            readVars.add(capture.src.varId);
            cursor -= 2;
            matchedPostInc = true;
          }
        }
        // F56d: keep the explicitly AX-pinned constant and its private
        // store together after independent right-hand global pushes.
        if (explicitRtl && call.stage === "after-push" && arg.kind === "vreg" &&
            uses.get(arg.id) === 2 && cursor >= 1) {
          const store = insts[cursor], constant = insts[cursor - 1];
          if (store.kind === "mov" && !isAddrOfInst(store) && store.dst.kind === "var" &&
              sameValue(store.src,arg) && !addressTakenVars(lir).has(store.dst.varId) &&
              constant.kind === "mov" && constant.src.kind === "imm" && sameValue(constant.dst,arg) &&
              hints.peek("allocate", constant.hintNodeId ?? constant.origin.nodeId, "loc") === "ax" &&
              collected.every(c => c.insts.every(n => n.kind === "load-global" && !n.volatile) &&
                !c.readVars.has((store.dst as Extract<LirVal,{kind:"var"}>).varId))) {
            slice.push(constant, store);
            definedVregs.add(arg.id);
            writtenVars.add(store.dst.varId);
            cursor -= 2;
            matchedPostInc = true;
          }
        }
        if (wideCachedArg && (explicitRtl || cachedIndexArg) && argIndex === 1 && wideCachedIndex(cursor)) {
          for (const part of insts.slice(cursor - 2, cursor + 1)) {
            slice.push(part);
            for (const d of instEffects(part).defs) if (d.kind === "vreg") definedVregs.add(d.id);
            for (const u of instEffects(part).uses) if (u.kind === "var") readVars.add(u.varId);
          }
          cursor -= 3;
          handledArg = true;
        } else if (matchedPostInc) {
          handledArg = true;
        } else if (arg.kind === "vreg" && collected.some(c => c.definedVregs.has(arg.id))) {
          // Already produced by the high-word slice of a 32-bit nested call.
          handledArg = true;
        } else if (cursor >= 0 && (
            (arg.kind === "vreg" && (uses.get(arg.id) === 1 ||
              explicitRtl && uses.get(arg.id) === 2 &&
              ((argTail.kind === "mov" && sameValue(argTail.src, arg)) ||
               ((argTail.kind === "store-far" || argTail.kind === "store-ind" || argTail.kind === "store-global") && (sameValue(argTail.src, arg) ||
                 cursor >= 1 && insts[cursor - 1].kind === "store-far" &&
                 sameValue((insts[cursor - 1] as Extract<LirInst, { kind: "store-far" }>).src, arg)))))) ||
            (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && arg.kind === "var" && !addressTakenVars(lir).has(arg.varId)))) {
          const rightPure = collected.every(c =>
            c.insts.every(x => !impure(x) ||
              (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && x.kind === "load-far")) &&
            (orderHint?.value === "rtl" ||
              [...c.readVars].every(v => lir.vars.find(lv => lv.id === v)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v))));
          // Explicit RTL permits independently evaluated nested calls in
          // separate slices, but not arbitrary intervening side effects.
          const rightNested = explicitRtl && collected.every(c =>
            !c.writtenVars.size && c.insts.every(x => !impure(x) || x.kind === "call" || x.kind === "load-far" ||
              x.kind === "store-far" && !x.volatile && x.src.kind === "imm" &&
              x.hintNodeId === call.argNodeIds?.[c.argIndex]));
          const isPureVal = (v: LirVal): boolean =>
            v.kind === "imm" || (v.kind === "var" &&
              (orderHint?.value === "rtl" || lir.vars.find(lv => lv.id === v.varId)?.arrayBytes !== undefined || !addressTakenVars(lir).has(v.varId)));
          const nestedCallArgInsts = (c: Extract<LirInst, { kind: "call" }>, callIdx: number): LirInst[] | undefined => {
            if (c.indirect || !preservesLegacyLirEncoding(lir) && prePushedCalls.has(c) || result.has(c) && !explicitRtl) return undefined;
            const neededVregs = new Set<VReg>();
            for (const a of c.args) {
              if (isPureVal(a)) continue;
              if (a.kind === "vreg" && (uses.get(a.id) === 1 || explicitRtl && uses.get(a.id) === 2)) neededVregs.add(a.id);
              else return undefined;
            }
            // F55d: for a constant long divisor, a nested planned
            // numerator call can keep its existing pure suffix intact.
            // Its variable argument setup stays in the prefix.
            const innerPlanForDivisor = result.get(c);
            if (explicitRtl && call.callee === "crt_signed_long_divide" &&
                call.stackArgBytes?.at(-1) === 4 && call.args.length === 4 &&
                call.args.slice(-2).every(a => a.kind === "imm") &&
                c.callLayout.cleanup === "callee" && c.dstHi && innerPlanForDivisor) {
              const pre = insts.slice(callIdx - innerPlanForDivisor.sliceSet.size, callIdx);
              if (pre.every(n => innerPlanForDivisor.sliceSet.has(n) && !impure(n) &&
                  instEffects(n).defs.every(d => d.kind === "vreg")) &&
                  [...neededVregs].every(id => pre.some(n => instEffects(n).defs.some(d => d.kind === "vreg" && d.id === id))) &&
                  pre.every(n => instEffects(n).defs.every(d => d.kind !== "vreg" ||
                    uses.get(d.id) === [...pre, c].reduce((sum, x) => sum + instEffects(x).uses.filter(u => sameValue(u, d)).length, 0))))
                return pre;
            }
            // A saved scalar copy or a private assignment to an inner
            // argument may be part of the same contiguous evaluation.
            const neededVars = new Set(c.args.flatMap(a => a.kind === "var" ? [a.varId] : []));
            const canTakeCopy = (n: LirInst): n is Extract<LirInst, { kind: "mov" }> => {
              if (!explicitRtl || n.kind !== "mov" || isAddrOfInst(n) || n.dst.kind !== "var" ||
                  n.dst.width !== 2 || addressTakenVars(lir).has(n.dst.varId)) return false;
              const dst = n.dst;
              const info = lir.vars.find(v => v.id === dst.varId);
              const pin = info && hints.peek("allocate", info.declNodeId, "loc");
              return !!info && (!info.isParam || c.callLayout.registers.length > 0 && (!pin || pin === "stack") &&
                (info.paramIndex ?? -1) >= lir.callLayout.registers.length &&
                n.src.kind === "vreg" && neededVregs.has(n.src.id)) && !collected.some(s => s.readVars.has(dst.varId) || s.writtenVars.has(dst.varId) || sameValue(call.args[s.argIndex], dst)) &&
                (neededVars.has(dst.varId) || c.args.some(a => sameValue(a, n.src)) || (pin === "si" || pin === "di") && n.src.kind === "var") &&
                [n.origin.nodeId, n.hintNodeId].every(id => id === undefined || hints.listForNode(id).every(h => h.key === "loc"));
            };
            if (!neededVregs.size && !canTakeCopy(insts[callIdx - 1] ?? c))
              return result.get(c)?.sliceSet.size ? undefined : [];
            const extra: LirInst[] = [];
            const longCalleePair = !preservesLegacyLirEncoding(lir) &&
              c.callLayout.cleanup === "callee" && call.callLayout.cleanup === "callee" &&
              c.dstHi !== undefined && call.dstHi !== undefined;
            let scan = callIdx - 1;
            const maxScan = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) ? 16 : 1;
            while (scan >= 0 && extra.length < maxScan) {
              const prev = insts[scan];
              if (canTakeCopy(prev)) {
                if (prev.dst.kind === "var") neededVars.delete(prev.dst.varId);
                if (prev.src.kind === "vreg") neededVregs.add(prev.src.id);
                extra.unshift(prev);
                scan--;
                continue;
              }
              // F54b: a single pure word ALU defining the AX-bound
              // argument local belongs with its saved copy and inner call.
              if (explicitRtl && prev.kind === "alu" && prev.dst.kind === "var" &&
                  prev.dst.width === 2 && neededVars.has(prev.dst.varId) &&
                  !addressTakenVars(lir).has(prev.dst.varId)) {
                const dstId = prev.dst.varId;
                const info = lir.vars.find(v => v.id === dstId);
                if (info && !info.isParam && hints.peek("allocate", info.declNodeId, "loc") === "ax" &&
                    [prev.left, prev.right].every(u => u.kind === "imm" || u.kind === "var" &&
                      !addressTakenVars(lir).has(u.varId) && !collected.some(s => s.writtenVars.has(u.varId))) &&
                    !collected.some(s => s.readVars.has(dstId) || s.writtenVars.has(dstId)) &&
                    [prev.origin.nodeId, prev.hintNodeId].every(id => id === undefined ||
                      hints.listForNode(id).every(h => h.key === "loc"))) {
                  neededVars.delete(dstId);
                  extra.unshift(prev);
                  scan--;
                  continue;
                }
              }
              if (!neededVregs.size) break;
              if (explicitRtl && prev.kind === "call" && !prev.dstHi &&
                  prev.dst?.kind === "vreg" && neededVregs.has(prev.dst.id)) {
                const pre = nestedCallArgInsts(prev, scan);
                if (pre === undefined || extra.length + pre.length + 1 > maxScan) break;
                neededVregs.delete(prev.dst.id);
                extra.unshift(...pre, prev);
                scan -= pre.length + 1;
                continue;
              }
              if (prev.kind === "load-global" && !prev.volatile && prev.dst.kind === "vreg" && neededVregs.has(prev.dst.id)) {
                neededVregs.delete(prev.dst.id);
                extra.unshift(prev);
                scan--;
                continue;
              }
              // A callee-cleaned long helper's sign extension defines
              // both argument words atomically. Absorb it only if both
              // results belong exclusively to this nested call.
              if (!preservesLegacyLirEncoding(lir) && c.callLayout.cleanup === "callee" &&
                  call.callLayout.cleanup === "callee" && (c.dstHi || result.get(c)?.sliceSet.has(prev)) && prev.kind === "sext16to32" &&
                  prev.dstLo.kind === "vreg" && prev.dstHi.kind === "vreg" &&
                  neededVregs.has(prev.dstLo.id) && neededVregs.has(prev.dstHi.id) &&
                  (isPureVal(prev.src) || prev.src.kind === "vreg" && uses.get(prev.src.id) === 1)) {
                neededVregs.delete(prev.dstLo.id);
                neededVregs.delete(prev.dstHi.id);
                if (prev.src.kind === "vreg") neededVregs.add(prev.src.id);
                extra.unshift(prev);
                scan--;
                continue;
              }
              // A near address converted to a far pointer has two
              // exclusive results; both words must belong to the inner call.
              if (explicitRtl && prev.kind === "near-to-far" && (prev.seg === "ss" || prev.seg === "ds") &&
                  prev.dstLo.kind === "vreg" && prev.dstHi.kind === "vreg" &&
                  neededVregs.has(prev.dstLo.id) && neededVregs.has(prev.dstHi.id) &&
                  (isPureVal(prev.src) || prev.src.kind === "vreg" && uses.get(prev.src.id) === 1)) {
                neededVregs.delete(prev.dstLo.id);
                neededVregs.delete(prev.dstHi.id);
                if (prev.src.kind === "vreg") neededVregs.add(prev.src.id);
                extra.unshift(prev);
                scan--;
                continue;
              }
              if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                  (prev.kind === "load-far" ||
                   (prev.kind === "intrinsic" && ["dos_es_load16", "dos_es_load8", "dos_get_es", "dos_get_ds", "dos_get_ss"].includes(prev.name)) ||
                   ((prev.kind === "load-ind" || prev.kind === "alu" || prev.kind === "shift" || prev.kind === "mul" || prev.kind === "extend" || prev.kind === "mov") && !impure(prev)))) {
                const eff = instEffects(prev);
                if (eff.defs.length === 1 && eff.defs[0].kind === "vreg" && neededVregs.has(eff.defs[0].id)) {
                  let ok = true;
                  for (const u of eff.uses) {
                    if (isPureVal(u)) continue;
                    if (u.kind === "vreg") neededVregs.add(u.id);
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
            // A ternary can split the inner argument producers across
            // predecessor blocks. Those captures are already live at the
            // merge, and must remain there; only the contiguous suffix moves.
            if (longCalleePair && neededVregs.size &&
                [...neededVregs].every(id => !insts.slice(0, callIdx).some(n =>
                  instEffects(n).defs.some(d => d.kind === "vreg" && d.id === id)) &&
                  [...lir.blocks.values()].some(b => b !== block && b.insts.some(n =>
                    instEffects(n).defs.some(d => d.kind === "vreg" && d.id === id)))))
              neededVregs.clear();
            if (neededVregs.size) return undefined;
            // Shared address arithmetic is safe when every use of its
            // result belongs to the nested call, including both halves
            // of a long load. Reject values still needed outside the slice.
            if (explicitRtl && extra.some(n => instEffects(n).defs.some(d => d.kind === "vreg" &&
                uses.get(d.id) !== [...extra, c].reduce((sum, x) => sum + instEffects(x).uses.filter(u => sameValue(u, d)).length, 0))))
              return undefined;
            // An assignment to a private frame scalar can accompany the
            // numerator's sign extension. Keep it in the inner slice if
            // the outer divisor does not observe the write.
            const save = insts[scan];
            if (longCalleePair && save?.kind === "mov" && !isAddrOfInst(save) &&
                save.dst.kind === "var" && save.dst.width === 2 && save.src.width === 2) {
              const varId = save.dst.varId;
              const local = lir.vars.find(v => v.id === varId);
              const loc = local && hints.peek("allocate", local.declNodeId, "loc");
              if (local && !local.isParam && local.arrayBytes === undefined && (!loc || loc === "stack") &&
                  !addressTakenVars(lir).has(varId) &&
                  extra.some(n => n.kind === "sext16to32" && sameValue(n.src, save.src)) &&
                  !collected.some(s => s.readVars.has(varId) || s.writtenVars.has(varId) ||
                    sameValue(call.args[s.argIndex], save.dst)) &&
                  ![save.origin.nodeId, save.hintNodeId].some(n => n !== undefined &&
                    hints.listForNode(n).length)) extra.unshift(save);
            }
            // If the inner call has its own RTL plan, it must own only
            // producers contained in this contiguous nested slice.
            const innerPlan = result.get(c);
            if (innerPlan && [...innerPlan.sliceSet].some(n => !extra.includes(n))) return undefined;
            return extra;
          };
          let nested = insts[cursor];
          let postOps: LirInst[] = [];
          let nestedPre: LirInst[] | undefined;
          // A far assignment returns both stored words. Move the two
          // stores with their producing call, never independently.
          if (explicitRtl && rightPure && cursor >= 2 && argIndex - 1 >= regCount &&
              collected.every(c => c.insts.every(n => n.kind !== "load-far" &&
                n.kind !== "load-ind" && n.kind !== "load-global"))) {
            const first = insts[cursor - 1], second = insts[cursor], producer = insts[cursor - 2];
            if (producer.kind === "call" && producer.dst?.kind === "vreg" && producer.dstHi?.kind === "vreg" &&
                sameValue(producer.dstHi, arg) && sameValue(producer.dst, call.args[argIndex - 1]) &&
                first.kind === "store-far" && second.kind === "store-far" &&
                !first.volatile && !second.volatile && first.width === 2 && second.width === 2 &&
                sameValue(first.off, second.off) && sameValue(first.seg, second.seg) &&
                ((sameValue(first.src, producer.dst) && sameValue(second.src, producer.dstHi) && second.disp === first.disp + 2) ||
                 (sameValue(first.src, producer.dstHi) && sameValue(second.src, producer.dst) && first.disp === second.disp + 2)) &&
                uses.get(producer.dst.id) === 2 && uses.get(producer.dstHi.id) === 2) {
              const pre = nestedCallArgInsts(producer, cursor - 2);
              if (pre !== undefined) {
                nested = producer;
                nestedPre = pre;
                postOps = [first, second];
              }
            }
          }
          // Likewise, a staged private wide assignment keeps its two
          // word writebacks with the nested-call producer. The selector
          // may then put both register pushes ahead of those writebacks.
          if (nestedPre === undefined && explicitRtl && call.stage === "after-push" &&
              rightPure && cursor >= 2 && argIndex - 1 >= regCount) {
            const [producer, first, second] = insts.slice(cursor - 2, cursor + 1);
            if (producer.kind === "call" && producer.dst?.kind === "vreg" && producer.dstHi?.kind === "vreg" &&
                sameValue(producer.dstHi, arg) && sameValue(producer.dst, call.args[argIndex - 1]) &&
                uses.get(producer.dst.id) === 2 && uses.get(producer.dstHi.id) === 2 &&
                first.kind === "mov" && second.kind === "mov" && !isAddrOfInst(first) && !isAddrOfInst(second) &&
                first.dst.kind === "var" && second.dst.kind === "var") {
              const lo = sameValue(first.src, producer.dst) ? first : second;
              const hi = lo === first ? second : first;
              const loId = lo.dst.varId, hiId = hi.dst.varId;
              if (sameValue(lo.src, producer.dst) && sameValue(hi.src, producer.dstHi) &&
                  [...lir.wideVars?.values() ?? []].some(p => p.loVarId === loId && p.hiVarId === hiId) &&
                  ![loId, hiId].some(v => addressTakenVars(lir).has(v) ||
                    collected.some(s => s.readVars.has(v) || s.writtenVars.has(v) ||
                      call.args[s.argIndex].kind === "var" && call.args[s.argIndex].varId === v))) {
                const pre = nestedCallArgInsts(producer, cursor - 2);
                if (pre !== undefined) {
                  nested = producer;
                  nestedPre = pre;
                  postOps = [first, second];
                }
              }
            }
          }
          // A nested scalar caller-cleaned result can be added to a
          // typed word field and multiplied by another field. Keep both
          // reads after the nested call and evaluate trailing arguments
          // first under the explicit RTL schedule.
          if (nestedPre === undefined && explicitRtl && rightPure && cursor >= 4 &&
              call.stage === "after-push" && !registerSlice) {
            const [producer, field, add, factor, mul] = insts.slice(cursor-4,cursor+1);
            if (producer.kind === "call" && !producer.indirect && producer.callLayout.cleanup === "caller" &&
                producer.dst?.kind === "vreg" && !producer.dstHi && uses.get(producer.dst.id) === 1 &&
                field.kind === "load-far" && field.width === 2 && field.dst.kind === "vreg" && uses.get(field.dst.id) === 1 &&
                add.kind === "alu" && add.op === "+" && add.dst.kind === "vreg" && uses.get(add.dst.id) === 1 &&
                sameValue(add.left,producer.dst) && sameValue(add.right,field.dst) &&
                factor.kind === "load-far" && factor.width === 2 && factor.dst.kind === "vreg" && uses.get(factor.dst.id) === 1 &&
                sameValue(field.off,factor.off) && sameValue(field.seg,factor.seg) &&
                mul.kind === "mul" && mul.dst.width === 2 && sameValue(mul.dst,arg) &&
                sameValue(mul.left,add.dst) && sameValue(mul.right,factor.dst) &&
                collected.every(c=>c.insts.every(n=>n.kind === "load-global" && !n.volatile)) &&
                [field,add,factor,mul].every(n=>[n.origin.nodeId,n.hintNodeId].every(id=>id === undefined ||
                  !hints.listForNode(id).some(h=>h.key === "form" || h.key === "pad" || h.key === "seg")))) {
              const pre = nestedCallArgInsts(producer,cursor-4);
              if (pre !== undefined) { nested=producer; nestedPre=pre; postOps=[field,add,factor,mul]; }
            }
          }
          if (nestedPre === undefined && explicitRtl && (rightPure || rightNested) && cursor >= 1) {
            // Walk backward over a short pure post-chain (alu with imm, extend, or
            // neg, or non-addr-taken var copy) fed by a preceding nested call's return value.
            const chain: LirInst[] = [];
            let needVal: LirVal = arg;
            let scan = cursor;
            let rhsLeftVarId: number | undefined;
            let rhsSubInst: LirInst | undefined;
            while (scan >= 1 && chain.length < 8) {
              const cur = insts[scan];
              const prevDefsVal = (v: LirVal) => scan >= 1 && (
                instEffects(insts[scan - 1]).defs.some(d => sameValue(d, v)) ||
                (insts[scan - 1].kind === "mov" && sameValue((insts[scan - 1] as Extract<LirInst, { kind: "mov" }>).src, v))
              );
              if (cur.kind === "alu" && (cur.op === "+" || cur.op === "-" || cur.op === "&" || cur.op === "|" || cur.op === "^") &&
                  sameValue(cur.dst, needVal) &&
                  (cur.right.kind === "imm" ||
                   (!preservesLegacyLirEncoding(lir) && cur.right.kind === "var" &&
                    !addressTakenVars(lir).has(cur.right.varId) &&
                    !collected.some(c => c.writtenVars.has(cur.right.varId)) &&
                    !(cur.op === "-" && cur.left.kind === "var" && prevDefsVal(cur.right) && !prevDefsVal(cur.left)))) &&
                  (cur.left.kind === "vreg" || cur.left.kind === "var")) {
                if (cur.left.kind === "vreg" && uses.get(cur.left.id) !== 1 && !chain.some(c => instEffects(c).uses.some(u => sameValue(u, cur.left)))) break;
                chain.unshift(cur);
                needVal = cur.left;
                scan--;
                continue;
              }
              if (!preservesLegacyLirEncoding(lir) && rhsSubInst === undefined &&
                  cur.kind === "alu" && cur.op === "-" && sameValue(cur.dst, needVal) &&
                  cur.left.kind === "var" && !addressTakenVars(lir).has(cur.left.varId) &&
                  !collected.some(c => c.writtenVars.has(cur.left.varId)) &&
                  (cur.right.kind === "vreg" || cur.right.kind === "var")) {
                if (cur.right.kind === "vreg" && uses.get(cur.right.id) !== 1 && !chain.some(c => instEffects(c).uses.some(u => sameValue(u, cur.right)))) break;
                rhsLeftVarId = cur.left.varId;
                rhsSubInst = cur;
                chain.unshift(cur);
                needVal = cur.right;
                scan--;
                continue;
              }
              if (cur.kind === "unary" && cur.op === "neg" &&
                  sameValue(cur.dst, needVal) && cur.src.kind === "vreg" && uses.get(cur.src.id) === 1) {
                chain.unshift(cur);
                needVal = cur.src;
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
              if ((cur.kind === "store-far" || cur.kind === "store-ind" || cur.kind === "store-global") &&
                  !cur.volatile && sameValue(cur.src, needVal) &&
                  rightPure && collected.every(c => c.insts.every(n => n.kind !== "load-far" &&
                    n.kind !== "load-ind" && n.kind !== "load-global")) &&
                  (cur.kind === "store-far" ? [cur.off, cur.seg] : cur.kind === "store-ind" ? [cur.addr] : []).every(v => v.kind !== "vreg" ||
                    insts.slice(0, scan).some(n => instEffects(n).defs.some(d => sameValue(d, v))))) {
                chain.unshift(cur);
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
              if (prevCall.kind === "call" && pre !== undefined &&
                  (arg.kind !== "vreg" || uses.get(arg.id) === 1 || uses.get(arg.id) === 1 +
                    chain.reduce((n, op) => n + instEffects(op).uses.filter(u => sameValue(u, arg)).length, 0))) {
                // F58a: if the post-chain subtracts from a private frame/reg var
                // (`(slot += K) - call()`), sink that independent pre-call update
                // after the call so it stays inside the RTL slice without clobbering.
                const preStart = scan - pre.length;
                if (!preservesLegacyLirEncoding(lir) && rhsLeftVarId !== undefined && rhsSubInst !== undefined && preStart >= 1) {
                  const sunk: LirInst[] = [];
                  let s = preStart - 1;
                  const needSinkVars = new Set<number>([rhsLeftVarId]);
                  const needSinkVregs = new Set<VReg>();
                  while (s >= 0 && sunk.length < 4) {
                    const cand = insts[s];
                    if (impure(cand)) break;
                    const ce = instEffects(cand);
                    if (ce.defs.length !== 1) break;
                    const cd = ce.defs[0];
                    const varSafe = (vid: number) =>
                      !addressTakenVars(lir).has(vid) &&
                      !collected.some(c => c.readVars.has(vid) || c.writtenVars.has(vid)) &&
                      !pre.some(p => instEffects(p).uses.some(u => u.kind === "var" && u.varId === vid) ||
                                     instEffects(p).defs.some(d => d.kind === "var" && d.varId === vid)) &&
                      !prevCall.args.some(a => a.kind === "var" && a.varId === vid);
                    const matchesVar = cd.kind === "var" && needSinkVars.has(cd.varId) && varSafe(cd.varId);
                    const isStoreOfNeeded = cand.kind === "mov" && !isAddrOfInst(cand) &&
                      cd.kind === "var" && varSafe(cd.varId) &&
                      cand.src.kind === "var" && needSinkVars.has(cand.src.varId);
                    const matchesVreg = cd.kind === "vreg" && needSinkVregs.has(cd.id) && uses.get(cd.id) === 1;
                    if (!matchesVar && !isStoreOfNeeded && !matchesVreg) break;
                    if (!ce.uses.every(u => u.kind === "imm" || u.kind === "vreg" ||
                        (u.kind === "var" && !addressTakenVars(lir).has(u.varId) &&
                         !collected.some(c => c.writtenVars.has(u.varId))))) break;
                    if (cd.kind === "vreg") needSinkVregs.delete(cd.id);
                    else if (matchesVar) needSinkVars.delete(cd.varId);
                    for (const u of ce.uses) {
                      if (u.kind === "vreg") needSinkVregs.add(u.id);
                      else if (u.kind === "var" && u.varId !== rhsLeftVarId && (cd.kind !== "var" || u.varId !== cd.varId) && !isStoreOfNeeded) needSinkVars.add(u.varId);
                    }
                    sunk.unshift(cand);
                    s--;
                    if (needSinkVregs.size === 0 && needSinkVars.size === 0) break;
                  }
                  if (sunk.length > 0 && needSinkVregs.size === 0) {
                    const subPos = chain.indexOf(rhsSubInst);
                    if (subPos >= 0) chain.splice(subPos, 0, ...sunk);
                  }
                }
                postOps = chain;
                nested = prevCall;
                nestedPre = pre;
              }
            }
          }
          if (nestedPre === undefined && orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
              (rightPure || rightNested) && nested.kind === "call") {
            nestedPre = nestedCallArgInsts(nested, cursor);
          }
          const nestedCall = nestedPre !== undefined && nested.kind === "call" ? nested : undefined;
          const recordNestedPre = (pre: readonly LirInst[]): void => {
            for (const p of pre) {
              const pe = instEffects(p);
              for (const d of pe.defs) {
                if (d.kind === "vreg") definedVregs.add(d.id);
                else if (d.kind === "var") writtenVars.add(d.varId);
              }
              for (const u of pe.uses) if (u.kind === "var" && !writtenVars.has(u.varId)) readVars.add(u.varId);
            }
          };
          if (registerSlice && nestedCall && (nestedCall.dstHi || !nestedCall.dst ||
              !sameValue(nestedCall.dst, arg) && !postOps.length)) break;
          if (nestedCall && postOps.length > 0 && nestedCall.dst?.kind === "vreg") {
            slice.push(...nestedPre!, nestedCall, ...postOps);
            recordNestedPre(nestedPre!);
            definedVregs.add(nestedCall.dst.id);
            if (explicitRtl && nestedCall.dstHi?.kind === "vreg") definedVregs.add(nestedCall.dstHi.id);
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
          } else if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && rightPure &&
              cursor >= 1 && insts[cursor].kind === "near-to-far" &&
              sameValue((insts[cursor] as Extract<LirInst, { kind: "near-to-far" }>).dstHi, arg) &&
              argIndex - 1 >= regCount &&
              sameValue((insts[cursor] as Extract<LirInst, { kind: "near-to-far" }>).dstLo, call.args[argIndex - 1]) &&
              insts[cursor - 1].kind === "call" &&
              !(insts[cursor - 1] as Extract<LirInst, { kind: "call" }>).dstHi &&
              (insts[cursor - 1] as Extract<LirInst, { kind: "call" }>).dst?.kind === "vreg" &&
              sameValue((insts[cursor - 1] as Extract<LirInst, { kind: "call" }>).dst!, (insts[cursor] as Extract<LirInst, { kind: "near-to-far" }>).src) &&
              uses.get((insts[cursor - 1] as Extract<LirInst, { kind: "call" }>).dst!.id) === 1 &&
              nestedCallArgInsts(insts[cursor - 1] as Extract<LirInst, { kind: "call" }>, cursor - 1) !== undefined) {
            const n2f = insts[cursor] as Extract<LirInst, { kind: "near-to-far" }>;
            const inner = insts[cursor - 1] as Extract<LirInst, { kind: "call" }>;
            const innerPre = nestedCallArgInsts(inner, cursor - 1)!;
            slice.push(...innerPre, inner, n2f);
            recordNestedPre(innerPre);
            definedVregs.add((inner.dst as Extract<LirVal, { kind: "vreg" }>).id);
            if (n2f.dstLo.kind === "vreg") definedVregs.add(n2f.dstLo.id);
            if (n2f.dstHi.kind === "vreg") definedVregs.add(n2f.dstHi.id);
            for (const a of inner.args) if (a.kind === "var") readVars.add(a.varId);
            cursor -= 2 + innerPre.length;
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
            // A DS global assignment is the same two-use tail as `*p = expr`;
            // the right-hand slices may not read memory the store could alias.
            const nearStoreTail = explicitRtl && !registerSlice && uses.get(arg.id) === 2 &&
              (argTail.kind === "store-ind" || argTail.kind === "store-global") &&
              !argTail.volatile && sameValue(argTail.src, arg) &&
              rightPure && collected.every(c =>
                c.insts.every(n => n.kind !== "load-global" && n.kind !== "load-ind" && n.kind !== "load-far") &&
                [...c.readVars].every(v => !addressTakenVars(lir).has(v)));
            if (uses.get(arg.id) !== 1 && !nearStoreTail) { valid = false; break; }
            handledArg = true;
            const needed = new Set<VReg>([arg.id]);
            if (nearStoreTail) {
              slice.push(argTail);
              if (argTail.kind === "store-ind") {
                if (argTail.addr.kind === "vreg") needed.add(argTail.addr.id);
                else if (argTail.addr.kind === "var") readVars.add(argTail.addr.varId);
              }
              cursor--;
            }
            let sliceHasEsLoad = false;
            while (cursor >= 0) {
              const candidate = insts[cursor];
              const isDsGet = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
                candidate.kind === "intrinsic" && (candidate.name === "dos_get_ds" || candidate.name === "dos_get_es" || candidate.name === "dos_get_ss") &&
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
              if (absorbPostUpdate(needed)) continue;
              // F57c: in an explicitly RTL call, a callee-cleaned nested RTL call
              // (such as `crt_signed_long_divide` inside `clamp_value` or `crt_lmul_long`)
              // can be absorbed into its owning argument slice so earlier pure arguments
              // are evaluated after the nested call returns.
              if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) && !registerSlice &&
                  candidate.kind === "call" && !candidate.indirect &&
                  candidate.callLayout.cleanup === "callee" && !candidate.callLayout.registers.length &&
                  hints.peek("lir", candidate.origin.nodeId, "order") === "rtl" &&
                  !hints.listForNode(candidate.origin.nodeId).some(h => h.key === "form" || h.key === "pad") &&
                  !collected.some(c => c.insts.some(n => n.kind === "call"))) {
                const cEff = instEffects(candidate);
                const vDefs = cEff.defs.filter((d): d is Extract<LirVal, { kind: "vreg" }> => d.kind === "vreg");
                const matchesNeeded = vDefs.length > 0 && vDefs.length === cEff.defs.length &&
                  vDefs.every(d => uses.get(d.id) === 1 || (d.id === candidate.dstHi?.id && (uses.get(d.id) ?? 0) === 0)) &&
                  vDefs.some(d => needed.has(d.id)) &&
                  vDefs.every(d => needed.has(d.id) || (uses.get(d.id) ?? 0) === 0 ||
                    (argIndex - 1 >= regCount && sameValue(d, call.args[argIndex - 1])));
                if (matchesNeeded) {
                  for (const d of vDefs) { definedVregs.add(d.id); needed.delete(d.id); }
                  slice.push(candidate);
                  for (const u of cEff.uses) {
                    if (u.kind === "vreg") needed.add(u.id);
                    else if (u.kind === "var") readVars.add(u.varId);
                  }
                  cursor--;
                  continue;
                }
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
                  if (!needed.has(def.id) || (uses.get(def.id) !== 1 &&
                      !(nearStoreTail && def.id === arg.id))) break;
                  definedVregs.add(def.id);
                  needed.delete(def.id);
                } else if (!registerSlice && def.kind === "var" && canAbsorbVarDef(candidate, def, readVars, argIndex)) {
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
              if (!registerSlice) valid = false;
              break;
            }
            slice.reverse();
          }
        }
        if (registerSlice && !handledArg) break;
        if (handledArg) {
          // Already handled above.
        } else if (arg.kind === "var" && collected.some(c => c.writtenVars.has(arg.varId))) {
          // Already produced by the paired high-word slice of a far-pointer/32-bit arg.
        } else if (arg.kind === "var") {
          if (orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
              collected.every(c => c.insts.length === 0) &&
              cursor >= 0 && (insts[cursor].kind === "store-ind" || insts[cursor].kind === "store-global") &&
              !(insts[cursor] as Extract<LirInst, { kind: "store-ind" | "store-global" }>).volatile &&
              sameValue((insts[cursor] as Extract<LirInst, { kind: "store-ind" | "store-global" }>).src, arg)) {
            const needed = new Set<VReg>();
            readVars.add(arg.varId);
            while (cursor >= 0) {
              const cand = insts[cursor];
              if (cand.kind === "store-ind" && !cand.volatile && sameValue(cand.src, arg)) {
                slice.push(cand);
                if (cand.addr.kind === "vreg") needed.add(cand.addr.id);
                else if (cand.addr.kind === "var") readVars.add(cand.addr.varId);
                cursor--;
              } else if (cand.kind === "store-global" && !cand.volatile && sameValue(cand.src, arg)) {
                slice.push(cand);
                cursor--;
              } else break;
            }
            while (cursor >= 0 && (needed.size > 0 || readVars.size > 0)) {
              const candidate = insts[cursor];
              if (impure(candidate)) break;
              const eff = instEffects(candidate);
              if (eff.defs.length === 1) {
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
            if (needed.size > 0) { valid = false; break; }
            slice.reverse();
          } else {
          let wordIndex = regCount;
          const isWideHigh = call.stackArgBytes?.some(bytes => {
            const high = bytes === 4 && wordIndex + 1 === argIndex;
            wordIndex += bytes === 4 ? 2 : 1;
            return high;
          });
          const prevArg = argIndex - 1 >= regCount && call.args[argIndex - 1].kind === "var"
            ? (call.args[argIndex - 1] as Extract<LirVal, { kind: "var" }>) : undefined;
          const argVarInfo = lir.vars.find(v => v.id === arg.varId);
          const prevVarInfo = prevArg && lir.vars.find(v => v.id === prevArg.varId);
          const argPin = argVarInfo && hints.peek("allocate", argVarInfo.declNodeId, "loc");
          const prevPin = prevVarInfo && hints.peek("allocate", prevVarInfo.declNodeId, "loc");
          const isRegPair = prevPin === "ax" && argPin === "dx";
          const pairLowArg = orderHint?.value === "rtl" && !preservesLegacyLirEncoding(lir) &&
            (isWideHigh || isRegPair) && prevArg
            ? prevArg : undefined;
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
              if (absorbPostUpdate(needed)) continue;
              // F56c: a far byte read can stay in a private local's RMW
              // slice. Do not cross a push of an address-taken local.
              const privateFarByte = explicitRtl && candidate.kind === "load-far" &&
                candidate.width === 1 && candidate.dst.kind === "vreg" &&
                [candidate.hintNodeId,candidate.origin.nodeId].some(id =>
                  id !== undefined && hints.peek("select",id,"seg") === "es") &&
                needed.has(candidate.dst.id) && uses.get(candidate.dst.id) === 1 &&
                !addressTakenVars(lir).has(arg.varId) &&
                collected.every(c => c.insts.length === 0 &&
                  [...c.readVars].every(v => !addressTakenVars(lir).has(v) && v !== arg.varId));
              if (impure(candidate) && !privateFarByte) break;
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
          if (cand.kind === "store-far" && !cand.volatile && cand.width === 2 &&
              sameValue(cand.src, arg) && rightNoGlobal &&
              cand.hintNodeId === call.argNodeIds?.[argIndex]) {
            // Keep the contiguous address calculation with the store when
            // it belongs solely to this argument (e.g. a global far pair).
            const needed = new Set<VReg>();
            const recordInputs = (n: LirInst) => {
              for (const u of instEffects(n).uses) {
                if (u.kind === "var") readVars.add(u.varId);
                else if (u.kind === "vreg") needed.add(u.id);
              }
            };
            slice.push(cand);
            recordInputs(cand);
            cursor--;
            while (cursor >= 0 && needed.size) {
              const producer = insts[cursor];
              const eff = instEffects(producer);
              const d = eff.defs[0];
              if (impure(producer) || eff.defs.length !== 1 || d.kind !== "vreg" ||
                  !needed.has(d.id) || uses.get(d.id) !== 1) break;
              needed.delete(d.id);
              definedVregs.add(d.id);
              slice.unshift(producer);
              recordInputs(producer);
              cursor--;
            }
          } else if (cand.kind === "store-global" && !cand.volatile && cand.width === 2 &&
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
      // F54d: keep the AX-to-SI save at the merge, rather than
      // tying it to the independent right-hand push before a CX clamp.
      if (explicitRtl && call.stage === "after-push" && block.label.startsWith("if_merge") &&
          collected.length === 2) {
        const [right, left] = collected;
        const copy = right.insts.length === 1 ? right.insts[0] : undefined;
        const slot = left.insts.length === 1 ? left.insts[0] : undefined;
        const pin = (v: LirVal) => v.kind === "var" ? hints.peek("allocate",
          lir.vars.find(x => x.id === v.varId)?.declNodeId ?? 0, "loc") : undefined;
        if (copy?.kind === "mov" && copy.dst.kind === "var" && sameValue(copy.src, call.args[right.argIndex]) &&
            pin(copy.src) === "ax" && pin(copy.dst) === "si" &&
            !addressTakenVars(lir).has(copy.dst.varId) &&
            !isAddrOfInst(copy) && [copy.origin.nodeId, copy.hintNodeId].every(id =>
              id === undefined || hints.listForNode(id).every(h => h.key === "loc")) &&
            slot?.kind === "mov" && slot.dst.kind === "var" &&
            sameValue(slot.src, call.args[left.argIndex]) && pin(slot.src) === "cx" &&
            !sameValue(slot.dst, copy.src) && !sameValue(slot.dst, copy.dst)) {
          right.insts.length = 0;
          right.writtenVars.delete(copy.dst.varId);
          left.insts.push(copy);
          left.writtenVars.add(copy.dst.varId);
          if (copy.src.kind === "var") left.readVars.add(copy.src.varId);
        }
      }
      // A private snapshot of the CX operand belongs to the independent
      // first argument's in-place shift. Schedule the snapshot and its
      // saved-register copy after the two right-hand pushes, allowing AX
      // to be reused after the right-hand limit has been consumed.
      if (!preservesLegacyLirEncoding(lir) && explicitRtl && call.stage === "after-push" &&
          regCount === 0 && call.args.length === 3 && collected.length === 3 &&
          call.args[1].kind === "imm" && call.args[2].kind === "var" && cursor >= 1) {
        const [right, middle, left] = collected;
        const [snapshot, save] = insts.slice(cursor - 1, cursor + 1);
        const shift = left.insts[0];
        const pin = (v: LirVal) => v.kind === "var" ? hints.peek("allocate",
          lir.vars.find(x => x.id === v.varId)?.declNodeId ?? 0, "loc") : undefined;
        const privateWord = (v: LirVal) => v.kind === "var" && v.width === 2 &&
          !addressTakenVars(lir).has(v.varId);
        if (!right.insts.length && !middle.insts.length &&
            snapshot.kind === "mov" && save.kind === "mov" &&
            !isAddrOfInst(snapshot) && !isAddrOfInst(save) &&
            privateWord(snapshot.dst) && privateWord(snapshot.src) && privateWord(save.dst) &&
            pin(snapshot.dst) === "ax" && pin(snapshot.src) === "cx" &&
            (pin(save.dst) === "di" || pin(save.dst) === "si") &&
            sameValue(save.src, snapshot.dst) &&
            shift?.kind === "shift" && sameValue(shift.value, snapshot.src) &&
            sameValue(shift.dst, snapshot.src) &&
            ![snapshot, save].some(n => [n.origin.nodeId, n.hintNodeId].some(id =>
              id !== undefined && hints.listForNode(id).some(h => h.key !== "loc"))) &&
            !call.args.some(a => sameValue(a, snapshot.dst) || sameValue(a, save.dst)) &&
            left.insts.every(n => [...instEffects(n).uses, ...instEffects(n).defs].every(v =>
              !sameValue(v, snapshot.dst) && !sameValue(v, save.dst)))) {
          left.insts.unshift(snapshot, save);
          for (const n of [snapshot, save]) {
            if (n.dst.kind === "var") left.writtenVars.add(n.dst.varId);
            if (n.src.kind === "var") left.readVars.add(n.src.varId);
          }
        }
      }
      // Pure register-only slices are useful here only when they let us
      // reach a nested call. Otherwise keep the existing register setup.
      // F51b: on a caller-cleaned call, memory-free register slices also
      // follow a nested call in a stack argument slice, so the register
      // setup runs after every push. (Memory reads stay ahead of the nested
      // call; callee-cleaned calls defer their setup separately.)
      const f51PureRegistersAfterNested = call.callLayout.cleanup === "caller" &&
        collected.some(c => c.argIndex >= regCount && c.insts.some(n => n.kind === "call")) &&
        collected.filter(c => c.argIndex < regCount).every(c => c.insts.length > 0 && !c.writtenVars.size &&
          c.insts.every(n => !impure(n) && (n.kind === "alu" || n.kind === "mov" || n.kind === "extend" || n.kind === "shift") &&
            instEffects(n).uses.every(u => u.kind !== "var" || !addressTakenVars(lir).has(u.varId))));
      if (nestedRegisterArg && !f51PureRegistersAfterNested &&
          !collected.some(c => c.argIndex < regCount && c.insts.some(n => n.kind === "call"))) {
        const firstRegister = collected.findIndex(c => c.argIndex < regCount);
        if (firstRegister >= 0) collected.splice(firstRegister);
      }
      if (!valid || !collected.some(c => c.insts.length > 0)) continue;
      if (automatic && collected.some(c => c.writtenVars.size ||
          c.insts.some(n => !["load-global", "load-ind", "extend", "mov", "alu", "shift", "mul"].includes(n.kind) &&
            !(wideCachedArg && n.kind === "sext16to32")))) continue;
      // A nested AX-returning register call can precede private DX
      // arithmetic once all outer stack words have been pushed. This
      // keeps the DX computation out of the inner call's clobber set.
      // Only swap the final two register slices, with no memory accesses
      // through pointers or address-taken locals in the DX computation.
      if (!preservesLegacyLirEncoding(lir) && explicitRtl && call.stage === "after-push" &&
          call.callLayout.cleanup === "callee" && call.callLayout.registers.join(",") === "ax,dx,bx" &&
          call.args[2]?.kind === "imm" && collected.length >= 2) {
        const dx = collected.at(-2)!, ax = collected.at(-1)!;
        const inner = ax.insts[0];
        if (dx.argIndex === 1 && ax.argIndex === 0 && ax.insts.length === 1 &&
            inner?.kind === "call" && !inner.indirect && inner.dst?.width === 2 && !inner.dstHi &&
            !inner.callLayout.stackBytes && sameValue(inner.dst, call.args[0]) &&
            dx.insts.length > 0 && dx.insts.every(n =>
              (n.kind === "shift" || n.kind === "alu" || n.kind === "mov" && !isAddrOfInst(n)) &&
              instEffects(n).defs.every(d => d.kind === "vreg") &&
              instEffects(n).uses.every(u => u.kind === "imm" ||
                u.kind === "vreg" && dx.definedVregs.has(u.id) ||
                u.kind === "var" && !addressTakenVars(lir).has(u.varId))) &&
            insts.indexOf(inner) < insts.indexOf(dx.insts[0])) {
          collected.splice(collected.length - 2, 2, ax, dx);
        }
      }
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
      // Explicit ES loads must see the same preceding segment definition.
      // If setup and use belong to different slices, keep the original order.
      if (!preservesLegacyLirEncoding(lir)) {
        const execution = [...insts.slice(0, i).filter(n => !sliceSet.has(n)), ...collected.flatMap(s => s.insts)];
        const esWriter = (n: LirInst) => n.kind === "call" || n.kind === "intrinsic" && n.name === "dos_set_es";
        const esReader = (n: LirInst) => {
          if (n.kind === "intrinsic")
            return ["dos_es_load8", "dos_es_load16", "dos_es_store8", "dos_es_store16", "dos_get_es"].includes(n.name);
          if (n.kind !== "load-far") return false;
          return [n.hintNodeId, n.origin.nodeId].some(id =>
            id !== undefined && hints.peek("select", id, "seg") === "reuse") ||
            insts.slice(0, insts.indexOf(n)).some(p => p.kind === "intrinsic" &&
              (p.name === "dos_set_es" && sameValue(p.args[0], n.seg) ||
               p.name === "dos_get_es" && p.dst !== undefined && sameValue(p.dst, n.seg)));
        };
        const precedingSet = (seq: readonly LirInst[], n: LirInst) => seq.slice(0, seq.indexOf(n)).findLast(esWriter);
        if (execution.some(n => esReader(n) && precedingSet(execution, n) !== precedingSet(insts, n))) continue;
      }
      // The byte unpack must execute as a pair in the unchanged prefix,
      // rather than as two independently scheduled outgoing arguments.
      if (!preservesLegacyLirEncoding(lir) && insts.some((_, j) => {
        const unpack = xchgByteUnpack(lir, block, j, hints);
        return unpack && [unpack.lo, unpack.shift, unpack.hi].some(n => sliceSet.has(n));
      })) continue;
      result.set(call, {
        argSlices: collected.map(s => ({ argIndex: s.argIndex, insts: s.insts })),
        sliceSet,
      });
    }
  }
  // A pre-pushed call is inseparable from its earlier explicit snapshots.
  // It must never be pulled into another call's argument evaluation.
  if (!preservesLegacyLirEncoding(lir))
    for (const [call, plan] of result)
      if ([...plan.sliceSet].some(n => prePushedCalls.has(n)))
        result.delete(call);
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
  skipIgnored?: ReadonlySet<LirInst>,
): number {
  if (preservesLegacyLirEncoding(lir)) return callIdx;
  const call = block.insts[callIdx];
  if (call.kind !== "call" || call.indirect || call.stage === "before-push" ||
      !call.callLayout.stackParamCount) return callIdx;
  const mixedCallee = call.callLayout.cleanup === "callee" && call.callLayout.registers.length > 0;
  if (!mixedCallee && call.stage !== "after-push") return callIdx;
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
  let hasEsSave = false;
  let hasComplexRtlSlice = false;
  let crossedNestedCall = false;
  const frameLocal = (inst: LirInst): boolean => {
    if (!["mov", "alu", "unary", "shift", "mul", "mul-wide", "extend"].includes(inst.kind) ||
        isAddrOfInst(inst)) return false;
    const { uses, defs } = instEffects(inst);
    const allowAddrTakenRead = call.stage === "after-push";
    return defs.every(v => v.kind !== "var" || !addressTakenVars(lir).has(v.varId)) &&
      (allowAddrTakenRead || uses.every(v => v.kind !== "var" || !addressTakenVars(lir).has(v.varId)));
  };
  // Borland evaluates a register argument after the stack arguments, so a
  // plain far read of a register argument follows the nested call. The
  // load reloads ES:base itself; only its private far-pointer operands
  // must be unchanged between the original and deferred positions.
  // Reused-ES loads and loads based on captured segment registers stay put.
  const deferrableFarLoad = (inst: LirInst, at: number): boolean => {
    if (inst.kind !== "load-far" || !hints ||
        [inst.hintNodeId, inst.origin.nodeId].some(id => id !== undefined && hints.listForNode(id).length)) return false;
    return [inst.off, inst.seg].every(v => {
      if (v.kind === "var") return !addressTakenVars(lir).has(v.varId) &&
        !block.insts.slice(at + 1, callIdx).some(n => instEffects(n).defs.some(d => sameValue(d, v)));
      return v.kind === "vreg" && !block.insts.slice(0, at).some(n => n.kind === "intrinsic" &&
        instEffects(n).defs.some(d => sameValue(d, v)));
    });
  };
  const skippedFoldedDefs = new Set<string>();
  const skippedFoldedGlobalAddrs = new Set<number>();
  const skippedRtlUses = new Set<string>();
  const skippedRtlDefs = new Set<string>();
  for (let j = callIdx - 1; j >= 0; j--) {
    const cand = block.insts[j];
    // The unpack owns all three instructions as one allocation/selection
    // step. Do not split it across the outgoing argument pushes.
    if (hints && j >= 2 && xchgByteUnpack(lir, block, j - 2, hints)) break;
    if (skipIgnored?.has(cand)) continue;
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
          cand.kind === "mov" || cand.kind === "alu" || cand.kind === "shift" || cand.kind === "unary" || cand.kind === "mul" ||
          cand.kind === "extend" || cand.kind === "near-to-far" ||
          cand.kind === "load-far" ||
          ((cand.kind === "load-global" || cand.kind === "load-ind") && !cand.volatile) ||
          (cand.kind === "intrinsic" && (cand.name === "dos_es_load16" || cand.name === "dos_es_load8" ||
            cand.name === "dos_ds_load16" || cand.name === "dos_get_ds" || cand.name === "dos_get_ss" || cand.name === "dos_get_es"));
        if ((sideEffectFree || cand.kind === "call") &&
            !eff.defs.some(d => { const dk = valKey(d); return dk !== undefined && needed.has(dk); })) {
          if (cand.kind === "call") crossedNestedCall = true;
          if (cand.kind !== "load-global") hasComplexRtlSlice = true;
          for (const d of eff.defs) {
            const dk = valKey(d);
            if (dk !== undefined) skippedRtlDefs.add(dk);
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
    // A nested stack-argument call may modify arbitrary memory. Only move
    // frame-local computations across it; already-computed prefix values
    // remain live and are preserved by allocation.
    if (crossedNestedCall && !frameLocal(cand) && !deferrableFarLoad(cand, j)) break;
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
      (cand.kind === "mov" && (cand.dst.width === 1 || cand.dst.width === 2) && cand.src.width === cand.dst.width) ||
      (cand.kind === "alu" && ["+", "-", "&", "|", "^"].includes(cand.op) && (cand.dst.width === 1 || cand.dst.width === 2)) ||
      (cand.kind === "unary" && cand.dst.width === 2) ||
      (cand.kind === "shift" && cand.count.kind === "imm" && cand.dst.width === 2) ||
      (cand.kind === "mul" && cand.dst.width === 2) ||
      ((cand.kind === "load-global" || cand.kind === "load-ind") && !cand.volatile && (cand.width === 1 || cand.width === 2)) ||
      (cand.kind === "load-far" && (cand.width === 1 || cand.width === 2)) ||
      (cand.kind === "extend" && ((cand.src.width === 1 && cand.dst.width === 2) || (cand.src.width === 2 && cand.dst.width === 1))) ||
      (cand.kind === "intrinsic" && (cand.name === "dos_es_load16" || cand.name === "dos_get_es"));
    if (!allowed) break;
    const eff = instEffects(cand);
    if (eff.defs.length !== 1) break;
    const def = eff.defs[0];
    const defKey = valKey(def);
    if (!defKey || stackArgKeys.has(defKey) || skippedRtlUses.has(defKey) ||
        skippedRtlDefs.has(defKey) || eff.uses.some(u => skippedRtlDefs.has(valKey(u) ?? ""))) break;
    const candSrcVarId = cand.kind === "mov" && cand.src.kind === "var" ? cand.src.varId : undefined;
    const defVar = def.kind === "var" ? lir.vars.find(lv => lv.id === def.varId) : undefined;
    const defLoc = defVar && hints ? hints.peek("allocate", defVar.declNodeId, "loc") : undefined;
    const isCalleeRegSave = (defLoc === "si" || defLoc === "di") && cand.kind === "mov" &&
      (cand.src.kind === "vreg" || candSrcVarId !== undefined && !addressTakenVars(lir).has(candSrcVarId));
    const isEsGetter = cand.kind === "intrinsic" && cand.name === "dos_get_es";
    const isPinnedEsSave = isEsGetter && (defLoc === "si" || defLoc === "di");
    // A private copy of a register argument (or a saved-register setup)
    // need not die at the call. The stack-use checks above and the
    // reordered allocation steps ensure it cannot overwrite a pending push.
    const isSaveCopy = cand.kind === "mov" && !isAddrOfInst(cand) &&
      def.kind === "var" && !addressTakenVars(lir).has(def.varId) &&
      !defVar?.isParam &&
      (cand.src.kind === "var" || cand.src.kind === "vreg") &&
      (((hints?.peek("lir", call.origin.nodeId, "stage") === "after-push" ||
         hints?.peek("lir", call.origin.nodeId, "order") === "rtl") &&
        needed.has(valKey(cand.src) ?? "")) ||
       call.args.slice(0, regCount).some(a => sameValue(a, cand.src)) ||
       (isCalleeRegSave && (call.stage === "after-push" || hints?.peek("lir", call.origin.nodeId, "order") === "rtl"))) &&
      !skippedFoldedDefs.has(valKey(cand.src) ?? "");
    const isFrameRegArgStore = !isDeadAfterCall(def) &&
      (cand.kind === "mov" && !isAddrOfInst(cand) ||
       (cand.kind === "load-global" && !cand.volatile && cand.width === 2) ||
       (cand.kind === "alu" && ["+", "-", "&", "|", "^"].includes(cand.op) &&
        sameValue(cand.left, def) && cand.dst.width <= 2)) &&
      def.kind === "var" && !addressTakenVars(lir).has(def.varId) &&
      !defVar?.isParam &&
      (call.args.slice(0, regCount).some(a => sameValue(a, def)) ||
       (cand.kind === "alu" && needed.has(defKey)));
    if (!needed.has(defKey)) {
      if (!isSaveCopy && !isPinnedEsSave) break;
    } else if (!isDeadAfterCall(def) && !isFrameRegArgStore && !isPinnedEsSave) {
      break;
    }
    if (isEsGetter) hasEsSave = true;
    if (isFrameRegArgStore || isSaveCopy || isEsGetter) {
      hasMultiOp = true;
    }
    if (cand.kind === "shift" || cand.kind === "mul" || cand.kind === "load-far" || isAddrOfInst(cand) || (cand.kind === "load-global" && cand.width === 1)) hasMultiOp = true;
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
  // Existing single-copy staging handles ordinary caller-cleaned calls.
  // Extend the multi-op path to them only for ES captures, where the
  // segment observation itself must move along with the saved-register copy.
  return (mixedCallee || hasEsSave) &&
    (hasMultiOp || hasPriorRegStackArg || hasComplexRtlSlice) && start < callIdx ? start : callIdx;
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
  const wideVars = new Map<HirVarId, { loVarId: HirVarId; hiVarId: HirVarId; declNodeId: number; farPointer?: boolean }>();
  const vars: HirVar[] = hir.vars.flatMap(v => {
    if (typeWidthBytes(v.type) !== 4) return [v];
    const hiVarId = nextVar++;
    wideVars.set(v.id, { loVarId: v.id, hiVarId, declNodeId: v.declNodeId,
      ...(isFarPtrType(v.type) ? { farPointer: true } : {}) });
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
  const zeroHighShiftOrigins = new Map<VReg, Origin>();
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
          (inst.name === "dos_get_es" || inst.name === "dos_get_ss" || inst.name === "dos_get_ds" ||
           inst.name === "dos_es_load16" || inst.name === "dos_es_load8" ||
           inst.name === "dos_ss_load16" || inst.name === "dos_ss_load8" ||
           inst.name === "dos_lds_ptr" || inst.name === "dos_lds_es" || inst.name === "dos_lds_ds" ||
           inst.name === "dos_ds_load16" || inst.name === "casm_make16" || inst.name === "casm_xchg_al_ah"))) && inst.dst !== undefined && !isWide(inst.dst) &&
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
            if (!preservesLegacyBodyEncoding(hir) && hints.peek("select", origin.nodeId, "form") === "cwd" &&
                isSignedType(inst.type) && inst.value >= -32768 && inst.value <= 32767) {
              const dst = wideRegs.get(inst.dst)!;
              insts.push({ kind: "sext16to32", dstLo: dst.lo, dstHi: dst.hi, src: imm(inst.value), origin });
            } else {
              wideAliases.set(inst.dst, src);
              if (!localUses(inst.dst)) movPair(wideRegs.get(inst.dst)!, src, origin);
            }
          } else {
            const src = imm(inst.value, valueShape(inst.type));
            if (!preservesLegacyBodyEncoding(hir) && hints.peek("allocate", origin.nodeId, "loc") === "ax" && src.width === 2) {
              mov(vreg(inst.dst), src, origin, origin.nodeId);
            } else {
              aliases.set(inst.dst, src);
              if (!localUses(inst.dst)) mov(vreg(inst.dst), src, origin);
            }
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
          const forwarded = isWide(inst.dst) ? forwardedWideVars.get(inst.varId) : undefined;
          const aliasable = localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u =>
            !writtenBetween(inst.varId, i, u.index));
          if (isWide(inst.dst)) {
            const src = forwarded ?? varPair(inst.varId);
            const baseLoc = !preservesLegacyBodyEncoding(hir) && isFarPtrType(inst.type)
              ? hints.peek("allocate", origin.nodeId, "loc") : undefined;
            if (baseLoc === "si" || baseLoc === "di") {
              // The expression hint pins the offset only. Keep the selector
              // word in its original storage when it is safe to alias.
              const dst = wideRegs.get(inst.dst)!;
              mov(dst.lo, src.lo, origin, origin.nodeId);
              if (forwarded || aliasable) wideAliases.set(inst.dst, { lo: dst.lo, hi: src.hi });
              else mov(dst.hi, src.hi, synthetic(origin));
            } else if (forwarded || aliasable) wideAliases.set(inst.dst, src);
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
            if (writeOrder === "rtl" || (!preservesLegacyBodyEncoding(hir) && writeOrder === "hi-first")) {
              mov(d.hi, s.hi, origin, inst.hintNodeId);
              mov(d.lo, s.lo, synthetic(origin));
            } else movPair(d, s, origin, inst.hintNodeId);
          } else mov(variable(inst.varId), val(inst.src), origin, inst.hintNodeId);
          break;
        }
        case "binary": {
          const evalOrder = hints.consume("lir", origin.nodeId, "order") === "rtl" ? "rtl" : "ltr";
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
                dstLo: dst.lo, dstHi: dst.hi, srcLo: left.lo, srcHi: left.hi, count: count.value,
                origin: zeroHighShiftOrigins.get(inst.left) ?? origin });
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
                  // F53d: a mask that discards or preserves an entire
                  // word turns a half assignment into an immediate or an
                  // identity copy rather than a register ALU sequence.
                  if (!preservesLegacyBodyEncoding(hir) &&
                      !hints.listForNode(origin.nodeId).some(h => h.key === "form" || h.key === "pad")) {
                    const c = a.kind === "imm" ? a : b.kind === "imm" ? b : undefined;
                    const other = c === a ? b : a;
                    if (c && op === "&") {
                      if ((c.value & 0xffff) === 0) return c;
                      if ((c.value & 0xffff) === 0xffff) return other;
                    }
                    if (c && op === "|" && (c.value & 0xffff) === 0xffff) return c;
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
              if (!preservesLegacyBodyEncoding(hir) && inst.op === "neg" &&
                  hints.peek("select", origin.nodeId, "form") === "cwd" && isSignedType(inst.type) &&
                  src.lo.kind === "imm" && src.hi.kind === "imm" && src.hi.value === 0 && src.lo.value <= 32768) {
                insts.push({ kind: "sext16to32", dstLo: dst.lo, dstHi: dst.hi, src: imm(-src.lo.value), origin });
              } else if (inst.op === "neg") insts.push({ kind: "alu-pair", op: "sub",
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
            // F56e: the implicit signedness conversion of a hinted wide
            // multiply shares its source node. The form belongs to the
            // multiplication, not to the representation-only copy.
            const mulOwnsForm = !preservesLegacyBodyEncoding(hir) &&
              producer?.kind === "binary" && producer.op === "*" &&
              producer.origin.nodeId === origin.nodeId &&
              hints.peek("select",origin.nodeId,"form") === "shift-add";
            if (!write && localUses(inst.dst) && !hints.listForNode(origin.nodeId).some(h =>
                  h.key !== "order" && !(mulOwnsForm && h.key === "form")) &&
                (producer?.kind === "intrinsic" && producer.name === "dos_make_far_ptr" || compactWideZero) &&
                (uses.get(inst.dst) ?? []).every(u => stable(src.lo, i, u.index) && stable(src.hi, i, u.index)))
              wideAliases.set(inst.dst, src);
            else movPair(wideRegs.get(inst.dst)!, src, mulOwnsForm ? synthetic(origin) : origin);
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
            else if (!write && localUses(inst.dst) && (uses.get(inst.dst) ?? []).every(u => stable(src, i, u.index))) {
              // The cast's high word is normally an immediate alias.
              // Preserve its zeroing form at the consuming byte shift.
              if (!preservesLegacyBodyEncoding(hir) && hints.peek("select", origin.nodeId, "form") === "sub-zero") {
                const at = singleUse(inst.dst);
                const consumer = at === undefined ? undefined : block.insts[at];
                if (consumer?.kind === "binary" && consumer.op === "<<" && consumer.left === inst.dst &&
                    block.insts.some(n => n.kind === "const" && n.dst === consumer.right && n.value === 8) &&
                    !hints.listForNode(consumer.origin.nodeId).length) {
                  zeroHighShiftOrigins.set(inst.dst, origin);
                }
              }
              wideAliases.set(inst.dst, { lo: src, hi: imm(0) });
            } else movPair(dst, { lo: src, hi: imm(0) }, origin);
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
          const evalOrder = hints.consume("lir", origin.nodeId, "order") === "rtl" ? "rtl" : "ltr";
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
          // F54e: an explicitly discarded far-pointer LES expression
          // still assigns ES. Represent that effect in LIR, not as a
          // dead pointer read that selection may discard.
          if (!preservesLegacyBodyEncoding(hir) && isFarPtrType(inst.type) && dsts.length === 2 &&
              !inst.volatile && !(uses.get(inst.dst)?.length) &&
              hints.peek("select", hintNodeId ?? origin.nodeId, "form") === "les")
            insts.push({kind:"intrinsic",name:"dos_set_es",args:[dsts[1]],origin:synthetic(origin)});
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
          let values = inst.kind === "load"
            ? isWide(inst.dst) ? [wideRegs.get(inst.dst)!.lo, wideRegs.get(inst.dst)!.hi] : [destination(inst.dst)]
            : words(inst.src);
          // F53e: directly define the requested register pair for an adjacent
          // nonvolatile wide load/write, avoiding short-lived AX:DX copies.
          if (!preservesLegacyBodyEncoding(hir) && inst.kind === "load" && !seg && !inst.volatile &&
              isWide(inst.dst) && next?.kind === "var-write" && next.src === inst.dst &&
              singleUse(inst.dst) === i + 1 && !addrTaken.has(next.varId)) {
            const hv = hir.vars.find(v => v.id === next.varId);
            if (hv && hints.peek("allocate", hv.declNodeId, "wide") === "si:cx" &&
                !hints.listForNode(next.origin.nodeId).some(h => h.key !== "wide")) {
              const d = varPair(next.varId);
              values = [d.lo, d.hi];
              foldedWrites.add(i + 1);
            }
          }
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
            args: inst.args.flatMap(words), registerArgTypes: inst.argTypes.slice(0, inst.callLayout.registers.length), ...(inst.argNodeIds ? { registerArgNodeIds: inst.argNodeIds.slice(0, inst.callLayout.registers.length), argNodeIds: inst.args.flatMap((a, ai) => words(a).map(() => inst.argNodeIds![ai])) } : {}), stackArgBytes: inst.argTypes.slice(inst.callLayout.registers.length).map(t => typeWidthBytes(t) as 1 | 2 | 4), callLayout: inst.callLayout, returnBytes: typeWidthBytes(inst.returnType), origin });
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
              inst.name !== "casm_repne_scasb" && inst.name !== "casm_lodsb" && inst.name !== "casm_lodsb8" &&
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
          // F53a: the unsigned byte range check can precede widening.
          if (!preservesLegacyBodyEncoding(hir) && minVal > 0 && maxVal <= 255) {
            const ext = insts.at(-1);
            if (ext?.kind === "extend" && ext.mode === "zext" && ext.src.width === 1 &&
                sameValue(ext.dst, swVal) && singleUse(term.value) === block.insts.length &&
                !hints.listForNode(ext.origin.nodeId).length) {
              insts.pop();
              swVal = ext.src;
            }
          }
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
      // F51g: a byte result of a promoted multiply requested as
      // `form=shift-add` is computed in the byte lane (`uint8_t * 3` ->
      // `mov cx, ax; shl al, 1; add al, cl`); the low byte of a product
      // depends only on the low bytes of its operands.
      {
        const tr = block.insts[i + 2];
        const shiftAddNode = tr && [op?.origin.nodeId, op && "hintNodeId" in op ? op.hintNodeId : undefined,
          tr.origin.nodeId, "hintNodeId" in tr ? tr.hintNodeId : undefined].find(n => n !== undefined &&
            hints.listForNode(n).some(h => h.key === "form" && h.value === "shift-add"));
        if (!preservesLegacyBodyEncoding(hir) && shiftAddNode !== undefined &&
            ext.kind === "extend" && ext.mode !== "trunc" && ext.src.width === 1 &&
            ext.dst.kind === "vreg" && lirUses.get(ext.dst.id) === 1 &&
            op?.kind === "mul" && op.dst.kind === "vreg" && lirUses.get(op.dst.id) === 1 &&
            sameValue(op.left, ext.dst) && op.right.kind === "imm" &&
            tr?.kind === "extend" && tr.mode === "trunc" && tr.dst.width === 1 && sameValue(op.dst, tr.src) &&
            ![ext, op, tr].some(n => [n.origin.nodeId, "hintNodeId" in n ? n.hintNodeId : undefined].some(id =>
              id !== undefined && id !== shiftAddNode && hints.listForNode(id).some(h => h.key === "form" || h.key === "pad")))) {
          narrowed.push({ ...op, dst: tr.dst, left: ext.src, right: imm(op.right.value & 255, tr.dst),
            hintNodeId: shiftAddNode });
          i += 2;
          continue;
        }
      }
      // Low-byte consumers of a promoted ALU result do not need its high
      // byte. Arithmetic and bitwise operations commute with truncation.
      const trunc = block.insts[i + 2];
      const hasNonIncDecHint = (inst: LirInst) => [inst.origin.nodeId, "hintNodeId" in inst ? inst.hintNodeId : undefined]
        .some(n => n !== undefined && hints.listForNode(n).some(h =>
          h.key === "pad" || (h.key === "form" && h.value !== "inc" && h.value !== "dec" &&
            !(compactWideZero && h.value === "wide-inc"))));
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
          const truncate = block.insts[i + 2];
          // Keep the existing extend/truncate shape for memory RMW folds.
          // A pinned CL destination instead wants the byte result directly.
          const pinnedByteId = truncate?.kind === "extend" && truncate.dst.kind === "var"
            ? truncate.dst.varId : undefined;
          const pinnedByte = vars.find(v => v.id === pinnedByteId);
          if (!preservesLegacyBodyEncoding(hir) && ext.mode === "zext" && pinnedByte &&
              hints.peek("allocate", pinnedByte.declNodeId, "loc") === "cl" &&
              op.dst.kind === "vreg" && lirUses.get(op.dst.id) === 1 &&
              truncate?.kind === "extend" && truncate.mode === "trunc" &&
              truncate.dst.width === 1 && sameValue(op.dst, truncate.src) &&
              !hasSelectHint(ext) && !hasSelectHint(truncate)) {
            narrowed.push({ ...op, op: "shr", dst: truncate.dst, value: ext.src });
            i += 2;
            continue;
          }
          // F51f: `int8_t x; x >>= imm;` on a byte-register local stays
          // 8-bit: `sar r8, imm` with no sign extension of the result.
          const pinnedLoc = pinnedByte && hints.peek("allocate", pinnedByte.declNodeId, "loc");
          if (!preservesLegacyBodyEncoding(hir) && ext.mode === "sext" && op.op === "sar" && pinnedByte &&
              typeof pinnedLoc === "string" && ["al", "ah", "bl", "bh", "cl", "ch", "dl", "dh"].includes(pinnedLoc) &&
              op.dst.kind === "vreg" && lirUses.get(op.dst.id) === 1 &&
              truncate?.kind === "extend" && truncate.mode === "trunc" &&
              truncate.dst.width === 1 && sameValue(op.dst, truncate.src) &&
              !hasSelectHint(ext) && !hasSelectHint(truncate)) {
            narrowed.push({ ...op, dst: truncate.dst, value: ext.src });
            i += 2;
            continue;
          }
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
    // Comparison values are exactly 0 or 1. Narrow after promotion
    // removal, so the compare itself can use the final byte destination.
    if (!preservesLegacyBodyEncoding(hir)) for (let i = 0; i + 1 < narrowed.length; i++) {
      const cmp = narrowed[i], trunc = narrowed[i + 1];
      if (cmp.kind !== "cmp-val" || cmp.signed || cmp.left.width !== 1 ||
          !["<", ">=", "!="].includes(cmp.op) || cmp.dst.kind !== "vreg" || lirUses.get(cmp.dst.id) !== 1 ||
          trunc.kind !== "extend" || trunc.mode !== "trunc" || trunc.dst.width !== 1 ||
          !sameValue(cmp.dst, trunc.src) || hasSelectHint(cmp) || hasSelectHint(trunc)) continue;
      // -(uint8_t)comparison, truncated again, is a byte borrow mask.
      const [ext, neg, final] = narrowed.slice(i + 2, i + 5);
      if (trunc.dst.kind === "vreg" && lirUses.get(trunc.dst.id) === 1 &&
          ext?.kind === "extend" && ext.mode === "zext" && sameValue(ext.src, trunc.dst) &&
          ext.dst.kind === "vreg" && lirUses.get(ext.dst.id) === 1 &&
          neg?.kind === "unary" && neg.op === "neg" && sameValue(neg.src, ext.dst) &&
          neg.dst.kind === "vreg" && lirUses.get(neg.dst.id) === 1 &&
          final?.kind === "extend" && final.mode === "trunc" && final.dst.width === 1 &&
          sameValue(final.src, neg.dst) && [ext, neg, final].every(n => !hasSelectHint(n))) {
        narrowed.splice(i, 5, { ...cmp, dst: trunc.dst }, { ...neg, dst: final.dst, src: trunc.dst });
      } else narrowed.splice(i, 2, { ...cmp, dst: trunc.dst });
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
    // Unsigned bytes remain nonnegative after C promotion. After count
    // normalization, a variable right shift followed by truncation needs
    // only its byte lane (for all defined C counts, 0..15).
    if (!preservesLegacyBodyEncoding(hir)) for (let i = 0; i + 2 < narrowed.length; i++) {
      const [ext, shift, trunc] = narrowed.slice(i, i + 3);
      if (ext.kind !== "extend" || ext.mode !== "zext" || ext.src.width !== 1 ||
          ext.dst.kind !== "vreg" || lirUses.get(ext.dst.id) !== 1 ||
          shift.kind !== "shift" || (shift.op !== "sar" && shift.op !== "shr") ||
          shift.count.kind === "imm" || !sameValue(ext.dst, shift.value) ||
          shift.dst.kind !== "vreg" || lirUses.get(shift.dst.id) !== 1 ||
          trunc.kind !== "extend" || trunc.mode !== "trunc" ||
          !sameValue(shift.dst, trunc.src) || trunc.dst.width !== 1 ||
          [ext, shift, trunc].some(hasSelectHint)) continue;
      narrowed.splice(i, 3, { ...shift, op: "shr", dst: trunc.dst, value: ext.src });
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
  if (preservesLegacyBodyEncoding(hir)) legacyBodyLirs.add(result);
  const unhinted = (inst: LirInst) =>
    ![inst.origin.nodeId, "hintNodeId" in inst ? inst.hintNodeId : undefined].some(id =>
      id !== undefined && hints.listForNode(id).length);

  // A register argument evaluated before a conditional stack argument can
  // otherwise remain in a virtual register through several CFG edges and
  // force a spill. For explicitly ordered RTL calls, defer a private-frame
  // read to the register-argument transfer, which selection already emits
  // after all outgoing stack pushes. F52c also sinks earlier simple stack
  // arguments to the ternary merge, where they can be pushed from memory.
  // Prove on *every* predecessor path that the capture is reached and the
  // source has not changed; reject
  // cycles, aliased storage, opaque effects, and hinted captures.
  if (!preservesLegacyLirEncoding(result)) {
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
    const relocated = new Map<LirInst, LirInst[]>();
    for (const id of blockOrder) {
      const block = blocks.get(id)!;
      for (const [callIndex, call] of block.insts.entries()) {
        if (call.kind !== "call" || call.indirect || call.args.length <= call.callLayout.registers.length ||
            !hints.listForNode(call.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")) continue;
        const args = [...call.args];
        for (let j = 0; j < call.args.length; j++) {
          const arg = args[j];
          if (arg.kind !== "vreg" || (useCounts.get(arg.id) !== 1 &&
              !(call.stage === "after-push" && useCounts.get(arg.id) === 2))) continue;
          const site = definitions.get(arg.id);
          if (!site || site.block === id) continue;
          const capture = site.inst;
          const frameSource = capture.kind === "mov" && capture.src.kind === "var" && capture.src.width === arg.width &&
            !isAddrOfInst(capture) ? capture.src : undefined;
          const sourceInfo = frameSource && vars.find(v => v.id === frameSource.varId);
          const pin = sourceInfo && hints.peek("allocate", sourceInfo.declNodeId, "loc");
          // F55c/F56b: an escaped incoming frame parameter is still stable
          // across a pure ternary, even if an earlier call took its address.
          // Both register setup and stack pushes can read the frame at the merge.
          const deferredFrameArg = call.stage === "after-push" && block.label.startsWith("ternary_merge") &&
            sourceInfo?.isParam && sourceInfo.arrayBytes === undefined &&
            (sourceInfo.paramIndex ?? -1) >= hir.callLayout.registers.length && (!pin || pin === "stack");
          const frameRead = !!frameSource && (privateScalar(frameSource.varId) || deferredFrameArg);
          const globalRead = capture.kind === "load-global" && !capture.volatile && capture.width === 2;
          if ((!frameRead && !globalRead) || !unhinted(capture)) continue;
          // A private frame assignment can share the captured saved
          // register with this call argument. Keep the store at its
          // original position and defer only the argument read.
          const source = frameRead ? frameSource : undefined;
          const save = useCounts.get(arg.id) === 2 ? blocks.get(site.block)!.insts[site.index + 1] : undefined;
          if (useCounts.get(arg.id) !== 1 && !(source && save?.kind === "mov" &&
              save.dst.kind === "var" && save.dst.width === source.width && privateScalar(save.dst.varId) &&
              sameValue(save.src, arg) && unhinted(save) && (pin === "si" || pin === "di"))) continue;

          if (j >= call.callLayout.registers.length || globalRead) {
            if (!block.label.startsWith("ternary_merge") ||
                !call.args.slice(j + 1).some(a => a.kind === "vreg" && definitions.get(a.id) === null ||
                  a.kind === "var" && [...predecessors.get(id) ?? []].filter(b =>
                    blocks.get(b)!.insts.some(n => instEffects(n).defs.some(d => sameValue(d, a)))).length >= 2)) continue;
          }
          const varId = source?.varId;
          // F54d: the original, unescaped frame parameter survives calls
          // in either ternary arm. For escaped parameters, reject opaque
          // effects and writes to escaped storage, but permit a sibling
          // saved-register assignment to a distinct private frame slot.
          const escapedFrameArg = deferredFrameArg && varId !== undefined && !privateScalar(varId);
          const safeRange = (b: BlockId, start: number, limit: number): boolean =>
            blocks.get(b)!.insts.slice(start, limit).every(inst =>
              (deferredFrameArg && j < call.callLayout.registers.length && !escapedFrameArg && inst.kind === "call" ||
                !["call", "intrinsic", "store-global", "store-ind", "store-far"].includes(inst.kind)) &&
              !instEffects(inst).defs.some(d => {
                if (d.kind !== "var") return false;
                if (d.varId === varId) return true;
                if (!escapedFrameArg) return false;
                if (!privateScalar(d.varId)) return true;
                const owner = [...wideVars].find(([, pair]) => pair.hiVarId === d.varId)?.[0] ?? d.varId;
                const info = vars.find(v => v.id === owner);
                // A synthetic conditional result is not a C-visible write.
                if (info?.declNodeId === 0) return false;
                // The sibling assignment precedes the conditional; do not
                // admit writes to real locals/parameters in its arms.
                return b !== site.block || info?.isParam || inst.kind !== "mov";
              }));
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
          if (frameRead && capture.kind === "mov") {
            args[j] = capture.src;
            if (save?.kind === "mov") rewritten.set(save, { ...save, src: capture.src });
          }
          else {
            const loads = relocated.get(call) ?? [];
            loads.push(capture);
            relocated.set(call, loads);
          }
          removed.add(capture);
        }
        if (args.some((a, j) => a !== call.args[j])) rewritten.set(call, { ...call, args });
      }
    }
    if (removed.size) for (const id of blockOrder) {
      const block = blocks.get(id)!;
      blocks.set(id, { ...block, insts: block.insts.filter(inst => !removed.has(inst))
        .flatMap(inst => [...relocated.get(inst) ?? [], rewritten.get(inst) ?? inst]) });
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
  // F54c: keep a sign-extended high word in DX for the staged
  // long argument and its private wide frame writeback.
  if (!preservesLegacyLirEncoding(result)) {
    const uses = valueUses(result);
    const wideStackArg = (call: Extract<LirInst, { kind: "call" }>, lo: LirVal, hi: LirVal): boolean => {
      let ai = call.callLayout.registers.length;
      return call.stackArgBytes?.some(bytes => {
        const matches = bytes === 4 && sameValue(call.args[ai], lo) && sameValue(call.args[ai + 1], hi);
        ai += bytes === 4 ? 2 : 1;
        return matches;
      }) ?? false;
    };
    const stagedWideCall = (call: Extract<LirInst, { kind: "call" }>, parent: LirInst | undefined): boolean =>
      call.callLayout.cleanup === "callee" && (call.stage === "after-push" ||
        call.stage === undefined && call.dst?.kind === "vreg" && parent?.kind === "call" &&
        parent.stage === "after-push" && hints.peek("lir", parent.origin.nodeId, "order") === "rtl" &&
        parent.args.some(a => sameValue(a, call.dst!)));
    for (const [id, block] of blocks) {
      const code = [...block.insts];
      // An unbound high-word copy used only by the wide save is
      // redundant when the call already consumes its original source.
      for (let i = 0; i + 4 < code.length; i++) {
        const [hi, lo, saveLo, saveHi, call] = code.slice(i, i + 5);
        if (hi.kind !== "mov" || hi.dst.kind !== "var" || hi.dst.width !== 2 || hi.src.width !== 2 ||
            lo.kind !== "mov" || lo.dst.kind !== "var" || lo.dst.width !== 2 ||
            saveLo.kind !== "mov" || saveLo.dst.kind !== "var" || !sameValue(saveLo.src, lo.dst) ||
            saveHi.kind !== "mov" || saveHi.dst.kind !== "var" || !sameValue(saveHi.src, hi.dst) ||
            call.kind !== "call" || !stagedWideCall(call, code[i + 5]) ||
            !wideStackArg(call, lo.src, hi.src) ||
            [hi, lo, saveLo, saveHi].some(isAddrOfInst) ||
            sameValue(hi.src, lo.dst) || sameValue(hi.src, saveLo.dst) ||
            !unhinted(hi)) continue;
        const highId = hi.dst.varId, lowId = lo.dst.varId;
        const high = vars.find(v => v.id === highId), low = vars.find(v => v.id === lowId);
        if (!high || high.isParam || addrTaken.has(highId) || hints.listForNode(high.declNodeId).length ||
            !low || hints.peek("allocate", low.declNodeId, "loc") !== "di" ||
            ![...wideVars.values()].some(p => sameValue(saveLo.dst, variable(p.loVarId)) &&
              sameValue(saveHi.dst, variable(p.hiVarId)) &&
              hints.peek("allocate", p.declNodeId, "wide") === "stack")) continue;
        const all = [...blocks.values()];
        if (all.some(b => termUses(b.term).some(u => sameValue(u, hi.dst)) ||
              b.insts.some(n => n !== hi && n !== saveHi &&
                [...instEffects(n).uses, ...instEffects(n).defs].some(v => sameValue(v, hi.dst))))) continue;
        code[i + 3] = { ...saveHi, src: hi.src };
        code[i + 4] = { ...call, stage: "after-push" };
        code.splice(i, 1);
      }
      for (let i = 0; i + 1 < code.length; i++) {
        const ext = code[i], copy = code[i + 1];
        if (ext.kind !== "sext16to32" || ext.dstHi.kind !== "vreg" || uses.get(ext.dstHi.id) !== 2 ||
            copy.kind !== "mov" || copy.dst.kind !== "var" || !sameValue(copy.src, ext.dstHi) ||
            addrTaken.has(copy.dst.varId) || isAddrOfInst(copy) ||
            [copy.origin.nodeId, copy.hintNodeId].some(n => n !== undefined &&
              hints.listForNode(n).some(h => h.key !== "loc"))) continue;
        const dst = copy.dst;
        const variable = vars.find(v => v.id === dst.varId);
        if (!variable || hints.peek("allocate", variable.declNodeId, "loc") !== "dx") continue;
        const callAt = code.findIndex((n, j) => j > i + 1 && n.kind === "call");
        const call = code[callAt];
        if (call?.kind !== "call" || call.callLayout.cleanup !== "callee" ||
            !wideStackArg(call, ext.dstLo, ext.dstHi) ||
            code.slice(i + 2, callAt).some(n => n.kind !== "mov" || isAddrOfInst(n) ||
              instEffects(n).defs.some(d => sameValue(d, dst)))) continue;
        if (!stagedWideCall(call, code[callAt + 1])) continue;
        code[i] = { ...ext, dstHi: dst };
        code[callAt] = { ...call, stage: "after-push", args: call.args.map(a => sameValue(a, ext.dstHi) ? dst : a) };
        code.splice(i + 1, 1);
      }
      blocks.set(id, { ...block, insts: code });
    }
  }
  // F53b: two casts of a nonvolatile global far pointer may each
  // materialize both halves. Remove the unused companion words only in
  // the contiguous offset-copy / set-ES sequence, so LES can consume
  // the surviving pair without allocating dead temporary registers.
  if (!preservesLegacyBodyEncoding(hir)) {
    const uses = valueUses(result);
    const deadWord = (n: LirInst) => n.kind === "load-global" &&
      n.dst.kind === "vreg" && !uses.get(n.dst.id);
    const soleWord = (d: LirVal, u: LirVal) =>
      d.kind === "vreg" && uses.get(d.id) === 1 && sameValue(d, u);
    for (const [id, block] of blocks) {
      const remove = new Set<LirInst>();
      for (let i = 0; i + 5 < block.insts.length; i++) {
        const [lo, unusedHi, copy, unusedLo, hi, set] = block.insts.slice(i, i + 6);
        if (lo.kind !== "load-global" || unusedHi.kind !== "load-global" ||
            copy.kind !== "mov" || isAddrOfInst(copy) || unusedLo.kind !== "load-global" ||
            hi.kind !== "load-global" || set.kind !== "intrinsic" || set.name !== "dos_set_es" ||
            [lo, unusedHi, unusedLo, hi].some(n => n.volatile || n.width !== 2) ||
            lo.address < 0 || lo.address > 65532 || unusedLo.address !== lo.address ||
            hi.address !== lo.address + 2 || unusedHi.address !== hi.address ||
            !soleWord(lo.dst, copy.src) || !soleWord(hi.dst, set.args[0]) ||
            !deadWord(unusedHi) || !deadWord(unusedLo) ||
            [lo, unusedHi, copy, unusedLo, hi, set].some(n =>
              [n.origin.nodeId, "hintNodeId" in n ? n.hintNodeId : undefined].some(node =>
                node !== undefined && hints.listForNode(node).some(h => h.key === "form" || h.key === "pad")))) continue;
        remove.add(unusedHi);
        remove.add(unusedLo);
        i += 5;
      }
      if (remove.size) blocks.set(id, { ...block, insts: block.insts.filter(n => !remove.has(n)) });
    }
  }
  // F58b: ordinary C assignments `v = (v >> 1) + 1` avoid
  // nested unsequenced writes. Fold the single-use shift temporary into
  // its private destination before building the two RTL argument slices.
  if (!preservesLegacyLirEncoding(result)) {
    const uses = valueUses(result);
    for (const [id, block] of blocks) {
      const code = [...block.insts];
      for (let i = 4; i < code.length; i++) {
        const call = code[i];
        if (call.kind !== "call" || call.indirect || call.stage !== "after-push" ||
            call.callLayout.registers.length || call.args.length !== 2 ||
            call.stackArgBytes?.length !== 2 || !call.stackArgBytes.every(w => w === 2) ||
            hints.peek("lir", call.origin.nodeId, "order") !== "rtl") continue;
        const [left, right] = call.args;
        if (sameValue(left, right)) continue;
        const fold = (s: LirInst, a: LirInst, v: LirVal) => {
          if (v.kind !== "var" || v.width !== 2 || addrTaken.has(v.varId) ||
              s.kind !== "shift" || s.dst.kind !== "vreg" || s.dst.width !== 2 || uses.get(s.dst.id) !== 1 ||
              !sameValue(s.value, v) || s.count.kind !== "imm" || s.count.value !== 1 ||
              a.kind !== "alu" || a.op !== "+" || !sameValue(a.dst,v) || !sameValue(a.left,s.dst) ||
              a.right.kind !== "imm" || a.right.value !== 1 || !unhinted(s)) return undefined;
          const info = vars.find(x => x.id === v.varId);
          if (!info || !["ax","bx","cx","dx","si","di"].includes(hints.peek("allocate",info.declNodeId,"loc") ?? "")) return undefined;
          return [{ ...s, dst: v }, { ...a, left: v }] as const;
        };
        const l = fold(code[i-4],code[i-3],left), r = fold(code[i-2],code[i-1],right);
        if (l && r) code.splice(i-4,4,...l,...r);
      }
      blocks.set(id, { ...block, insts: code });
    }
  }
  // A signed wide upper saturation of a frame RMW, used as the second
  // of four RTL word arguments, is a particularly useful Borland idiom.
  // Normalize only the closed diamond: save the sum first, reload both
  // words into the conditional result, then overwrite it on the clamp arm.
  // The other three args must be independent, private scalar frame reads.
  if (!preservesLegacyLirEncoding(result)) {
    const counts = valueUses(result);
    const zero = (v: LirVal) => v.kind === "imm" && v.value === 0;
    const privateWord = (v: LirVal) => v.kind === "var" && v.width === 2 &&
      !addrTaken.has(v.varId) && vars.some(x => x.id === v.varId && x.arrayBytes === undefined);
    const onlyPreds = (id: BlockId, expected: BlockId[]) => {
      const actual = [...blocks.values()].filter(b => successors(b.term).includes(id)).map(b => b.id);
      return actual.length === expected.length && expected.every(p => actual.includes(p));
    };
    const noTermHint = (t: LirTerm) => [t.origin.nodeId, "compareNodeId" in t ? t.compareNodeId : undefined,
      "controlNodeId" in t ? t.controlNodeId : undefined].every(n => n === undefined || !hints.listForNode(n).length);
    const same = sameValue;
    for (let bi = 0; bi + 5 < blockOrder.length; bi++) {
      const [headId, signId, lowId, clampId, passId, joinId] = blockOrder.slice(bi, bi + 6);
      const [head, sign, low, clamp, pass, join] = [headId, signId, lowId, clampId, passId, joinId].map(id => blocks.get(id)!);
      const [h, s, l] = [head.term, sign.term, low.term];
      if (h.kind !== "branch-cmp" || h.op !== ">" || !h.signed || !zero(h.right) ||
          h.trueTarget !== clampId || h.falseTarget !== signId ||
          s.kind !== "branch-cmp" || s.op !== "<" || !s.signed || !zero(s.right) ||
          !same(s.left, h.left) || s.trueTarget !== passId || s.falseTarget !== lowId ||
          l.kind !== "branch-cmp" || l.op !== ">" || l.signed || l.right.kind !== "imm" || l.right.value !== 32767 ||
          l.trueTarget !== clampId || l.falseTarget !== passId ||
          ![h,s,l,clamp.term,pass.term].every(noTermHint) || sign.insts.length || low.insts.length ||
          clamp.term.kind !== "jump" || clamp.term.target !== joinId ||
          pass.term.kind !== "jump" || pass.term.target !== joinId ||
          !onlyPreds(signId,[headId]) || !onlyPreds(lowId,[signId]) ||
          !onlyPreds(clampId,[headId,lowId]) || !onlyPreds(passId,[signId,lowId]) ||
          !onlyPreds(joinId,[clampId,passId]) || !join.label.startsWith("ternary_merge")) continue;
      const [pair, writeLo, writeHi] = head.insts.slice(-3);
      if (pair?.kind !== "alu-pair" || pair.op !== "add" || pair.dstLo.kind !== "vreg" || pair.dstHi.kind !== "vreg" ||
          counts.get(pair.dstLo.id) !== 2 || counts.get(pair.dstHi.id) !== 3 ||
          !same(h.left,pair.dstHi) || !same(l.left,pair.dstLo) ||
          writeLo?.kind !== "mov" || writeHi?.kind !== "mov" ||
          !same(writeLo.src,pair.dstLo) || !same(writeHi.src,pair.dstHi) ||
          !same(writeLo.dst,pair.leftLo) || !same(writeHi.dst,pair.leftHi) ||
          !privateWord(writeLo.dst) || !privateWord(writeHi.dst) ||
          ![pair,writeLo,writeHi].every(unhinted)) continue;
      const wide = [...wideVars.values()].find(w =>
        same(writeLo.dst,variable(w.loVarId)) && same(writeHi.dst,variable(w.hiVarId)));
      if (!wide || wide.farPointer || hints.peek("allocate",wide.declNodeId,"wide") !== "stack") continue;
      const [clo,chi] = clamp.insts, [plo,phi] = pass.insts;
      if (clamp.insts.length !== 2 || pass.insts.length !== 2 ||
          clo.kind !== "mov" || chi.kind !== "mov" || plo.kind !== "mov" || phi.kind !== "mov" ||
          clo.src.kind !== "imm" || clo.src.value !== 32767 || !zero(chi.src) ||
          !same(clo.dst,plo.dst) || !same(chi.dst,phi.dst) ||
          !same(plo.src,writeLo.dst) || !same(phi.src,writeHi.dst) ||
          !privateWord(plo.dst) || !privateWord(phi.dst) ||
          ![clo,chi,plo,phi].every(unhinted)) continue;
      const logicLo = plo.dst, logicHi = phi.dst;
      if (![logicLo,logicHi].every(v => v.kind === "var" && vars.some(x => x.id === v.varId && x.declNodeId === 0))) continue;
      const [saveLo, saveHi, castOrCall, maybeCall] = join.insts;
      if (saveLo?.kind !== "mov" || saveHi?.kind !== "mov" ||
          !same(saveLo.dst,writeLo.dst) || !same(saveHi.dst,writeHi.dst) ||
          !same(saveLo.src,logicLo) || !same(saveHi.src,logicHi) || ![saveLo,saveHi].every(unhinted)) continue;
      const cast = castOrCall?.kind === "mov" ? castOrCall : undefined;
      const call = cast ? maybeCall : castOrCall;
      if (call?.kind !== "call" || call.indirect || call.dst || call.dstHi || call.stage !== "after-push" ||
          call.callLayout.registers.length || call.callLayout.cleanup !== "caller" ||
          call.args.length !== 4 || call.callLayout.stackBytes !== 8 ||
          hints.peek("lir",call.origin.nodeId,"order") !== "rtl" ||
          hints.listForNode(call.origin.nodeId).some(h => h.key !== "order" && h.key !== "stage") ||
          call.argNodeIds?.some(id => id !== undefined && hints.listForNode(id).length) ||
          !same(call.args[1],cast ? cast.dst : logicLo) ||
          cast && (!unhinted(cast) || !same(cast.src,logicLo) || cast.dst.kind !== "vreg" || counts.get(cast.dst.id) !== 1) ||
          ![call.args[2],call.args[3]].every(privateWord) ||
          call.args.slice(2).some(a => same(a,writeLo.dst) || same(a,writeHi.dst) || same(a,logicLo) || same(a,logicHi))) continue;
      // Match the complete read-only signed-byte/shift/CWD RHS slice.
      let start = head.insts.length - 7;
      const [load,ext,shift,cwd] = head.insts.slice(start,start+4);
      if (load?.kind !== "load-ind" || load.volatile || load.width !== 1 ||
          ext?.kind !== "extend" || ext.mode !== "sext" || !same(ext.src,load.dst) ||
          shift?.kind !== "shift" || shift.op !== "shl" || shift.count.kind !== "imm" || !same(shift.value,ext.dst) ||
          cwd?.kind !== "sext16to32" || !same(cwd.src,shift.dst) ||
          !same(cwd.dstLo,pair.rightLo) || !same(cwd.dstHi,pair.rightHi) ||
          ![load,ext,shift,cwd].every(n => unhinted(n) && instEffects(n).defs.every(d => d.kind === "vreg"))) continue;
      const base = head.insts[start-1];
      if (base?.kind === "load-global" && !base.volatile && base.width === 2 && base.dst.kind === "vreg" && same(base.dst,load.addr) && unhinted(base)) start--;
      else if (load.addr.kind !== "var") continue;
      let first = call.args[0], removeCapture = false;
      if (first.kind === "vreg") {
        const capture = head.insts[start-1];
        if (capture?.kind !== "mov" || !same(capture.dst,first) ||
            counts.get(first.id) !== 1 || !unhinted(capture) || !privateWord(capture.src)) continue;
        first = capture.src;
        removeCapture = true;
      }
      if (!privateWord(first) || [writeLo.dst,writeHi.dst,logicLo,logicHi].some(v => same(v,first))) continue;
      // No alternate definitions of the conditional result may exist.
      if ([...blocks.values()].some(b => b.insts.some(n => ![clo,chi,plo,phi].includes(n as typeof clo) &&
          instEffects(n).defs.some(d => same(d,logicLo) || same(d,logicHi))))) continue;
      const origin = { ...h.origin, nodeId: 0 };
      const testHi: LirInst = { kind:"alu", op:"|", dst:logicHi, left:logicHi, right:logicHi, evalOrder:"ltr", origin };
      const clearHi: LirInst = { kind:"alu", op:"-", dst:logicHi, left:logicHi, right:logicHi, evalOrder:"ltr", origin };
      saturationSignTests.add(testHi);
      saturationReloadRegs.set(plo,"ax");
      saturationReloadRegs.set(phi,"dx");
      const prefix = head.insts.slice(0,start - (removeCapture ? 1 : 0));
      const newCall = { ...call, stage: "before-push" as const, args:[first,{...logicLo,signed:call.args[1].signed},call.args[2],call.args[3]] };
      saturationCalls.set(newCall,{entry:headId,before:prefix.length});
      blocks.set(headId,{...head,insts:[...prefix,...head.insts.slice(start),plo,phi,testHi],
        term:{...h,op:"<",left:logicHi,trueTarget:joinId,falseTarget:signId}});
      blocks.set(signId,{...sign,term:{...s,op:">",left:logicHi,trueTarget:clampId,falseTarget:lowId,reuseWideFlags:true}});
      blocks.set(lowId,{...low,term:{...l,left:logicLo,falseTarget:joinId}});
      blocks.set(clampId,{...clamp,insts:[clearHi,clo]});
      blocks.delete(passId);
      blockOrder.splice(bi+4,1);
      blocks.set(joinId,{...join,insts:[saveLo,saveHi,newCall,...join.insts.slice(cast ? 4 : 3)]});
    }
  }
  addrTakenByFunc.set(result, addrTaken);
  // A sequence of private word pops immediately followed by a call that
  // consumes those words in exactly the same order is a no-op stack round
  // trip. Keep the words on the outgoing stack instead. The typed ABI
  // remains intact, so the MIR verifier checks every argument slot and
  // caller/callee cleanup as usual. No argument evaluation or addressable
  // local may intervene between the pops and the call.
  if (!preservesLegacyLirEncoding(result)) {
    const all = [...blocks.values()].flatMap(b => b.insts);
    const usesOf = (v: LirVal) => all.reduce((n, i) =>
      n + instEffects(i).uses.filter(u => sameValue(u, v)).length, 0) +
      [...blocks.values()].reduce((n, b) => n + termUses(b.term).filter(u => sameValue(u, v)).length, 0);
    const predecessors = new Map<BlockId, Set<BlockId>>();
    for (const [id, block] of blocks) for (const target of successors(block.term)) {
      const incoming = predecessors.get(target) ?? new Set<BlockId>();
      incoming.add(id);
      predecessors.set(target, incoming);
    }
    for (const [id, block] of blocks) {
      const code = [...block.insts];
      for (let i = 0; i < code.length; i++) {
        const call = code[i];
        if (call.kind !== "call" || call.indirect || call.stage !== "after-push" ||
            hints.listForNode(call.origin.nodeId).some(h => h.key !== "stage" && h.key !== "order") ||
            !call.stackArgBytes?.length || call.stackArgBytes.some(w => w !== 2 && w !== 1)) continue;
        const first = call.callLayout.registers.length;
        const count = call.args.length - first;
        if (count !== call.stackArgBytes.length || i < count * 2) continue;
        const start = i - count * 2;
        const pops = code.slice(start, i);
        if (!pops.every(unhinted)) continue;
        // A shared call tail may receive its explicit argument snapshots
        // from several predecessor blocks. Prove that every incoming path
        // supplies the required words, without crossing another stack
        // consumer or borrowing an unrelated saved frame. Unproven cycles
        // and the entry edge are conservative failures.
        const visiting = new Set<string>();
        const memo = new Map<string, boolean>();
        const stagedOnAllPaths = (blockId: BlockId, before: number, needed: number): boolean => {
          const insts = blockId === id ? code : blocks.get(blockId)!.insts;
          for (let j = before - 1; j >= 0; j--) {
            const n = insts[j];
            if (prePushedCalls.has(n)) return false;
            if (n.kind !== "intrinsic") continue;
            if (n.name === "dos_stack_pop16" || n.name === "dos_push_ds" || n.name === "dos_pop_ds") return false;
            if (n.name === "dos_stack_push16" && --needed === 0) return true;
          }
          if (blockId === hir.entryBlock) return false;
          const key = `${blockId}:${needed}`;
          if (memo.has(key)) return memo.get(key)!;
          if (visiting.has(key)) return false;
          visiting.add(key);
          const incoming = predecessors.get(blockId);
          const valid = !!incoming?.size && [...incoming].every(pred =>
            stagedOnAllPaths(pred, (pred === id ? code : blocks.get(pred)!.insts).length, needed));
          visiting.delete(key);
          memo.set(key, valid);
          return valid;
        };
        if (!stagedOnAllPaths(id, start, count)) continue;
        let valid = true;
        for (let k = 0; k < count; k++) {
          const pop = pops[k * 2], save = pops[k * 2 + 1], arg = call.args[first + k];
          const v = arg.kind === "var" ? vars.find(v => v.id === arg.varId) : undefined;
          if (pop.kind !== "intrinsic" || pop.name !== "dos_stack_pop16" || !pop.dst ||
              pop.dst.kind !== "vreg" || usesOf(pop.dst) !== 1 ||
              (save.kind !== "mov" && !(save.kind === "extend" && save.mode === "trunc" && arg.width === 1)) ||
              !sameValue(save.src, pop.dst) || !sameValue(save.dst, arg) ||
              !v || v.isParam || addrTaken.has(v.id) || hints.listForNode(v.declNodeId).length ||
              usesOf(arg) !== 1 || all.filter(n => instEffects(n).defs.some(d => sameValue(d,arg))).length !== 1) {
            valid = false; break;
          }
        }
        if (!valid) continue;
        const indices = new Set(Array.from({length:count}, (_,k) => first+k));
        const staged = {...call, stage: "before-push" as const, args:call.args.map((a,k) => indices.has(k) ? imm(0, a) : a)};
        prePushedCalls.set(staged, indices);
        code.splice(start, count * 2 + 1, staged);
        i = start;
      }
      blocks.set(id, {...block,insts:code});
    }
  }
  return result;
}
