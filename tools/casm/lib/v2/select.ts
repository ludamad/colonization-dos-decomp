import { failV2, type NodeId, type SourceSpan } from "./diagnostics.ts";
import type { HintTable, HintValueMap } from "./hints.ts";
import {
  addressTakenVars, earlyGlobalArgPushes, observesExplicitEs, boundWideNearLoad, branchLoadFold, globalAluPairFold, callArgumentFolds, clearedWordMasks, deferredCalleeRegSetupStart, diamondHoistedCallArgs, indexedAddressAdds, instEffects, isAddrOfInst, isDecChainAlu,
  isOrZeroWideAlu, isSaturationSignTest, memoryFolds, prePushedCallArgs, preservesLegacyLirEncoding, rtlCallArgSlices, rtlFarOffsetPair, rtlPinnedConstantStore, rtlSignedByteSavedWide, rtlSliceExecutionInsts, rtlWideAssignment, stagedPinnedCopies, sameValue, termUses, valueUses, xchgByteUnpack, type CallArgFold,
} from "./lir.ts";
import {
  type AllocatedLirFunction, type CmpOp, type ConditionCode, type GeneralReg,
  type LirInst, type LirVal, type MirBlock, type MirDataTable, type MirEncoding, type MirFunction,
  type MirInst, type MirMemOperand, type MirOpcode, type MirOperand, type Origin,
  type PhysicalLoc, type Reg8, type VReg, typeWidthBytes,
} from "./ir.ts";
import {
  applyEsEffect, DEFAULT_CALL_EFFECT, holdsEs, joinEs, sameSegmentKey, UNKNOWN_ES,
  type EsProof, type Reg16, type SegReg,
} from "../segmented-ir.ts";
import {
  cmpOpToCc, invertCc, isReg8, lanesOfReg, parentReg16, REG16_LOW8,
  describeMirInst, validateMirEffectiveAddress, type RegLane,
} from "./x86_table.ts";

type Register = Extract<MirOperand, { kind: "reg16" | "reg8" }>;
type Form = { readonly value: HintValueMap["form"]; readonly span: SourceSpan; readonly nodes?: readonly (NodeId | undefined)[] };
type Move = { dst: MirOperand; src: MirOperand; width: 1 | 2; form?: Form; zeroExtendByte?: boolean; shiftLeft?: number; lea?: boolean };
const WORD_REGS = ["ax", "dx", "cx", "bx", "si", "di"] as const;
const BYTE_REGS = ["al", "dl", "cl", "bl", "ah", "dh", "ch", "bh"] as const;
const BASE_REGS = ["bx", "si", "di"] as const;
const EMPTY_LIVE: ReadonlySet<RegLane> = new Set();
const SHARED_CALL_FORMS: ReadonlySet<string> = new Set(["shared-call", "shared-call-anchor", "shared-call-keep-sp", "shared-call-reset-sp"]);

const reg = (r: GeneralReg): Register => isReg8(r) ? { kind: "reg8", reg: r } : { kind: "reg16", reg: r };
const sreg = (r: SegReg): MirOperand => ({ kind: "sreg", reg: r });
const imm = (value: number): MirOperand => ({ kind: "imm", value });
const label = (name: string): MirOperand => ({ kind: "label", label: name });
const isRegister = (o: MirOperand): o is Register => o.kind === "reg16" || o.kind === "reg8";
const isImm = (o: MirOperand, n: number): boolean => o.kind === "imm" && o.value === n;
function widthOf(o: MirOperand): 1 | 2 {
  return o.kind === "reg8" ? 1 : o.kind === "mem" ? o.width : o.kind === "imm" ? o.width ?? 2 : 2;
}
function location(loc: PhysicalLoc): MirOperand {
  return loc.kind === "stack" ? { kind: "mem", base: "bp", disp: loc.bpOffset, width: loc.width } : reg(loc.reg);
}
function same(a: MirOperand, b: MirOperand): boolean {
  if (isRegister(a) && isRegister(b)) return a.reg === b.reg;
  if (a.kind === "imm" && b.kind === "imm") return a.value === b.value;
  return a.kind === "mem" && b.kind === "mem" &&
    a.base === b.base && a.index === b.index && a.seg === b.seg && a.disp === b.disp && a.width === b.width;
}
function operandLanes(o: MirOperand): readonly RegLane[] {
  if (isRegister(o) || o.kind === "sreg") return lanesOfReg(o.reg);
  if (o.kind === "mem") return [
    ...(o.base ? lanesOfReg(o.base) : []), ...(o.index ? lanesOfReg(o.index) : []),
  ];
  return [];
}
function intersects(a: readonly RegLane[], b: ReadonlySet<RegLane>): boolean {
  return a.some(l => b.has(l));
}
/** Does writing dst destroy any part of src (including its address)? */
function overlaps(dst: MirOperand, src: MirOperand): boolean {
  if (isRegister(dst)) return lanesOfReg(dst.reg).some(l => operandLanes(src).includes(l));
  if (dst.kind === "mem" && src.kind === "mem") {
    return dst.base === src.base && dst.index === src.index && dst.seg === src.seg &&
      dst.disp < src.disp + src.width && src.disp < dst.disp + dst.width;
  }
  return false;
}
const reverseCmp: Record<CmpOp, CmpOp> = { "==": "==", "!=": "!=", "<": ">", "<=": ">=", ">": "<", ">=": "<=" };
const aluOp = { "+": "add", "-": "sub", "&": "and", "|": "or", "^": "xor" } as const;

export function selectMir(alloc: AllocatedLirFunction, hints: HintTable, defaultRegDir: "rm" | "r" = "rm", reuseFarBase = false, compactWordArgs = false): MirFunction {
  const { lir } = alloc;
  const rtlPlans = rtlCallArgSlices(lir, hints);
  const diamondHoisted = diamondHoistedCallArgs(lir, hints, rtlPlans);
  const earlyGlobal = earlyGlobalArgPushes(lir,hints,rtlPlans);
  const stagedCopies = stagedPinnedCopies(lir, hints, rtlPlans);
  const stagedCopySet = new Set<LirInst>(stagedCopies.values());
  const hoistedGlobals = new Map<VReg, MirMemOperand>();
  for (const entries of diamondHoisted.byEntry.values())
    for (const entry of entries)
      for (const load of entry.globalLoads.values())
        if (load.dst.kind === "vreg")
          hoistedGlobals.set(load.dst.id, { kind: "mem", width: 2, disp: load.address });
  const useBpFrame = alloc.useBpFrame || alloc.frameKind === "enter";
  const retHint = hints.consumeWithSpan("select", lir.nodeId, "ret");
  if (retHint?.value === "leave" && !useBpFrame) {
    failV2({ pass: "select", code: "SELECT_ILLEGAL_RET", message: "leave requires a BP frame",
      span: retHint.span, nodeId: lir.nodeId, alternatives: ["mov-pop"] });
  }
  if (retHint?.value === "pop-bp" && (!useBpFrame || alloc.localStackBytes > 0)) {
    failV2({ pass: "select", code: "SELECT_ILLEGAL_RET", message: "pop-bp requires a BP frame without local stack allocation",
      span: retHint.span, nodeId: lir.nodeId, alternatives: ["mov-pop"] });
  }
  const functionPad = hints.consume("select", lir.nodeId, "pad");
  // Return/control padding belongs to the terminator rather than an
  // instruction that happens to share its source node (e.g. a return cast).
  const termPadNodes = new Set<NodeId>();
  for (const block of lir.blocks.values()) {
    termPadNodes.add(block.term.origin.nodeId);
    if ("controlNodeId" in block.term && block.term.controlNodeId !== undefined)
      termPadNodes.add(block.term.controlNodeId);
  }
  // A `form=or` on a truth-tested condition names the zero test, not the
  // instruction that produced the tested value (a global load or a call).
  const orTruthNodes = new Map<NodeId, LirVal>();
  if (!preservesLegacyLirEncoding(lir)) for (const block of lir.blocks.values()) {
    const t = block.term;
    if (t.kind === "branch-cmp" && t.compareNodeId !== undefined && (t.op === "==" || t.op === "!=") &&
        t.right.kind === "imm" && t.right.value === 0 && t.left.kind === "vreg" &&
        hints.peek("select", t.compareNodeId, "form") === "or") orTruthNodes.set(t.compareNodeId, t.left);
  }
  const blocks: MirBlock[] = [];
  const dataTables: MirDataTable[] = [];
  let currentEs: EsProof = UNKNOWN_ES;
  let explicitEsLive = false;
  // Direct ES intrinsics expose the actual selector to C. Ordinary far
  // dereferences use ES as an implementation detail, so in such a function
  // they must not change the selector observable by these intrinsics.
  // F55b: lowering a discarded form=les pointer synthesizes node 0's
  // dos_set_es. It sets the selector but does not itself observe ES.
  const explicitEsObserved = observesExplicitEs(lir);
  // A machine-level offset proof complements the LIR segment identity.
  // It never crosses a CFG block boundary or a register/slot clobber.
  let farBaseCache: {base:Register; off:MirOperand; seg:MirOperand; key:string; privateFrame:boolean; globalPair:boolean} | undefined;
  let esDefined = false;
  const usedLabels = new Set([...lir.blocks.values()].map(b => b.label));
  let serial = 0;
  const fresh = (prefix: string): string => {
    let name: string;
    do { name = prefix + "_" + serial++; } while (usedLabels.has(name));
    usedLabels.add(name);
    return name;
  };
  let insts: MirInst[] = [];
  let origin: Origin | undefined;
  let live: ReadonlySet<RegLane> = EMPTY_LIVE;
  const reservedScratch = new Set<RegLane>();
  function startBlock(name: string): void {
    farBaseCache = undefined;
    insts = [];
    blocks.push({ label: name, insts });
  }
  const prologueStackCopies = new Map<number, Reg16>();
  const addressTakenSpills = new Set([...addressTakenVars(lir)].flatMap(id => {
    const loc = alloc.varLocs.get(id);
    return loc?.kind === "stack" ? [loc.bpOffset] : [];
  }));
  const copiedFarOffsets = new Set<Reg16>();
  const cacheIndexSeeds: MirInst[] = [];
  const shiftIndexSeeds = new Set<MirInst>();
  const typedIndexSeeds = new Set<MirInst>();
  const registerIndexSeeds = new Set<MirInst>();
  const spilledAluResultStores = new Set<MirInst>();
  function invalidatePrologueCopy(inst: MirInst): void {
    if (prologueStackCopies.size === 0) return;
    if (inst.op === "call" || inst.op === "int") { prologueStackCopies.clear(); return; }
    const eff = describeMirInst(inst);
    for (const [disp, r] of prologueStackCopies) {
      if (eff.writesRegs.some(l => lanesOfReg(r).includes(l))) prologueStackCopies.delete(disp);
    }
    if (eff.memory === "write" || eff.memory === "read-write") {
      const memOps = inst.operands.filter((op): op is MirMemOperand => op.kind === "mem");
      for (const d of memOps) {
        if (d.base === "bp" && !d.index && (!d.seg || d.seg === "ss")) {
          for (const disp of prologueStackCopies.keys())
            if (d.disp < disp + 2 && disp < d.disp + d.width) prologueStackCopies.delete(disp);
        } else {
          // An unknown near/far address may alias an address-taken spill,
          // but cannot reach an unescaped callee-local parameter object.
          for (const disp of prologueStackCopies.keys())
            if (addressTakenSpills.has(disp)) prologueStackCopies.delete(disp);
        }
      }
    }
  }
  const REG_DIR_OPS = new Set<MirOpcode>(["mov", "add", "sub", "adc", "sbb", "and", "or", "xor", "cmp"]);
  function emit(op: MirOpcode, operands: readonly MirOperand[] = [], encoding?: MirEncoding, cc?: ConditionCode,
                dosService?: MirInst["dosService"]): void {
    let enc = encoding;
    if (defaultRegDir === "r" && enc?.dir === undefined && REG_DIR_OPS.has(op) &&
        operands.length === 2 && isRegister(operands[0]) && isRegister(operands[1])) {
      enc = { ...enc, dir: "r" };
    }
    const built: MirInst = { op, operands, ...(enc ? { encoding: enc } : {}), ...(cc ? { cc } : {}), ...(dosService ? { dosService } : {}), ...(origin ? { origin } : {}) };
    insts.push(built);
    invalidatePrologueCopy(built);
    if (farBaseCache) {
      const cache = farBaseCache, effects = describeMirInst(built);
      if (effects.writesRegs.some(l => [...operandLanes(cache.base), ...operandLanes(cache.off), ...operandLanes(cache.seg), "es", "ds"].includes(l)))
        farBaseCache = undefined;
      // A push writes only the free word below SP, never a live C object.
      else if ((effects.memory === "write" || effects.memory === "read-write") &&
               !(op === "push" && !preservesLegacyLirEncoding(lir))) {
        const memOps = operands.filter((op): op is MirMemOperand => op.kind === "mem");
        const dst = memOps[0];
        const disjoint = (src:MirOperand):boolean => {
          if (src.kind !== "mem") return true;
          if (memOps.length > 1) return false;
          // Private frame slots cannot be reached through ordinary C
          // pointer stores when the variable's address never escaped.
          if (cache.privateFrame && src.base === "bp" && !src.index &&
              (dst?.kind !== "mem" || dst.base !== "bp" && dst.seg !== "ss")) return true;
          if (cache.globalPair && !src.base && !src.index &&
              dst?.kind === "mem" && dst.base === "bp" && !dst.index && (!dst.seg || dst.seg === "ss")) return true;
          return dst?.kind === "mem" && !src.index && !dst.index &&
            src.base === dst.base && src.seg === dst.seg && (src.base === "bp" || !src.base) &&
            !overlaps(src,dst);
        };
        if (!disjoint(cache.off) || !disjoint(cache.seg)) farBaseCache = undefined;
      }
    }
  }
  const stackArrayVarIds = new Set(lir.vars.filter(v => v.arrayBytes !== undefined).map(v => v.id));
  const isStackArrayVal = (v: LirVal): boolean => v.kind === "var" && stackArrayVarIds.has(v.varId);
  const value = (v: LirVal): MirOperand => {
    if (v.kind === "imm") return imm(v.value);
    if (v.kind === "vreg" && hoistedGlobals.has(v.id)) return hoistedGlobals.get(v.id)!;
    const loc = v.kind === "var" ? alloc.varLocs.get(v.varId) : alloc.vregLocs.get(v.id);
    if (!loc) failV2({ pass: "select", code: "SELECT_MISSING_LOCATION", message: "missing allocated value location", span: origin?.span });
    return location(loc);
  };
  function moveVal(dst: MirOperand, v: LirVal, excluded: readonly MirOperand[] = []): void {
    if (isStackArrayVal(v)) {
      const slot = value(v) as MirMemOperand;
      if (dst.kind === "reg16") emit("lea", [dst, slot]);
      else scratch(2, [dst, ...excluded], tmp => { emit("lea", [tmp, slot]); move(dst, tmp); });
      return;
    }
    move(dst, value(v), excluded);
  }
  function takeForm(first: NodeId | undefined, second: NodeId | undefined): Form | undefined {
    const consume = (id: NodeId | undefined) => id === undefined ? undefined : hints.consumeWithSpan("select", id, "form");
    const form = consume(first) ?? (second !== first ? consume(second) : undefined);
    return form && { ...form, nodes: [first, second] };
  }
  function emitPad(pad: HintValueMap["pad"] | undefined): void {
    if (pad) emit("nop");
    if (pad === "nop2" || pad === "nop3") emit("nop");
    if (pad === "nop3") emit("nop");
  }
  function takePad(...ids: (NodeId | undefined)[]): void {
    for (const id of new Set(ids)) {
      if (id === undefined || id === lir.nodeId) continue;
      const attachment = hints.peekAttachment("select", id, "pad");
      if (attachment && !attachment.consumed) emitPad(hints.consume("select", id, "pad"));
    }
  }
  function illegal(form: Form): never {
    return failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "form=" + form.value + " is not legal for this instruction and its allocated operands",
      span: form.span, nodeId: origin?.nodeId });
  }
  function requireForm(ok: boolean, form: Form): void { if (!ok) illegal(form); }
  const dirEncoding = (form: Form): MirEncoding => ({ dir: form.value === "dir-r" ? "r" : "rm" });
  function immediateEncoding(form: Form, width: number, rhs: MirOperand, dst?: MirOperand): MirEncoding {
    requireForm(width === 2 && rhs.kind === "imm" &&
      (form.value === "imm16" || (rhs.value >= -128 && rhs.value <= 127)), form);
    // The unqualified AX immediate is the accumulator encoding (05, 2d,
    // etc.) even when the literal fits in a sign-extended byte. A "word"
    // qualifier would instead force 81 /r. Keep the latter for legacy
    // byte-pinned bodies and for word operands other than AX.
    if (form.value === "imm16" && dst?.kind === "reg16" && dst.reg === "ax" &&
        !preservesLegacyLirEncoding(lir)) return {};
    return { immWidth: form.value === "imm8" ? 1 : 2 };
  }

  // SI/DI are callee-saved even when no LIR value is currently live in them.
  function protectedLanes(): Set<RegLane> {
    const lanes = new Set(live);
    for (const r of ["si", "di"] as const) if (!alloc.frameContract.saves.includes(r)) lanes.add(r);
    return lanes;
  }
  function chooseScratch(width: 1 | 2, excluded: readonly MirOperand[], pool?: readonly GeneralReg[]):
    { tmp: Register; save?: Reg16 } {
    const candidates = pool ?? (width === 1 ? BYTE_REGS : WORD_REGS);
    const avoid = new Set([...reservedScratch, ...excluded.flatMap(operandLanes)]);
    const busy = protectedLanes();
    const free = candidates.find(r => !intersects(lanesOfReg(r), avoid) && !intersects(lanesOfReg(r), busy));
    if (free) return { tmp: reg(free) };
    // A byte scratch is saved as a whole word; never restore over a result
    // or another operand's register, even if its other byte is the scratch.
    const spill = candidates.find(r => !intersects(lanesOfReg(parentReg16(r)), avoid));
    if (spill) return { tmp: reg(spill), save: parentReg16(spill) };
    return failV2({ pass: "select", code: "SELECT_NO_SCRATCH", message: "no non-overlapping scratch register", span: origin?.span });
  }
  // Saving a live byte as a word must not read its undefined sibling.
  // Only dead lanes may be initialized; inputs still needed by the operation
  // are included in the required lane set.
  function saveWord(r: Reg16, needed: ReadonlySet<RegLane> = live): void {
    const lanes = lanesOfReg(r);
    if (lanes.length === 2 && lanes.some(l => needed.has(l))) {
      for (const lane of lanes) {
        if (!needed.has(lane)) emit("mov", [reg(lane as Reg8), imm(0)]);
      }
    }
    emit("push", [reg(r)]);
  }
  function scratch(width: 1 | 2, excluded: readonly MirOperand[], fn: (tmp: Register) => void, pool?: readonly GeneralReg[]): void {
    const { tmp, save } = chooseScratch(width, excluded, pool);
    if (save) saveWord(save);
    fn(tmp);
    if (save) emit("pop", [reg(save)]);
  }
  function move(dst: MirOperand, src: MirOperand, excluded: readonly MirOperand[] = []): void {
    if (same(dst, src)) return;
    if (dst.kind === "mem" && src.kind === "mem") {
      scratch(dst.width, [dst, src, ...excluded], tmp => {
        emit("mov", [tmp, src]); emit("mov", [dst, tmp]);
      });
    } else emit("mov", [dst, src]);
  }
  function lowByte(src: MirOperand, excluded: readonly MirOperand[], fn: (low: MirOperand) => void): void {
    if (src.kind === "imm") fn(imm(src.value & 255));
    else if (src.kind === "mem") fn({ ...src, width: 1 });
    else if (src.kind === "reg8") fn(src);
    else if (src.kind === "reg16") {
      const low = REG16_LOW8[src.reg];
      if (low) fn(reg(low));
      else scratch(2, [src, ...excluded], tmp => {
        move(tmp, src);
        fn(reg(REG16_LOW8[tmp.reg as Reg16]!));
      }, ["ax", "dx", "cx", "bx"]);
    }
  }

  // Topologically order parallel copies. Exact cycles can be exchanged in
  // place (including SI/DI, whose original values are already saved).
  // A mixed-width cycle is broken with a non-overlapping scratch lane.
  function parallelMoves(moves: readonly Move[], reuseImmediate = false, zeroPair = false, cwdPair = false, compactZero = false, reuseAx = false): void {
    const completedConstants = new Map<number, MirOperand>();
    const completedBpLoads = new Map<number, MirOperand>();
    // F52a: when a call has copied a word into AX, later equal
    // argument transfers can use the completed register instead.
    let axSource: MirOperand | undefined = reuseAx && moves.some(m => same(m.dst, reg("ax")) && same(m.dst, m.src)) ? reg("ax") : undefined;
    const oldLive = live;
    const dstLanes = new Set(moves.filter(m => isRegister(m.dst)).flatMap(m => operandLanes(m.dst)));
    const retained = new Set([...live].filter(l => !dstLanes.has(l)));
    const completed = moves.filter(m => same(m.dst, m.src)).map(m => m.dst);
    function resolve(todo: Move[]): void {
      if (!todo.length) return;
      live = new Set([...retained, ...completed.flatMap(operandLanes), ...todo.flatMap(n => operandLanes(n.src))]);
      const isZeroPair = (m: Move): boolean => zeroPair && m.width === 2 && isImm(m.src, 0) &&
        (same(m.dst, reg("ax")) || same(m.dst, reg("dx")));
      const pair = todo.filter(isZeroPair);
      if (pair.length === 2 && !todo.some(m => !isZeroPair(m) && pair.some(p => overlaps(p.dst, m.src)))) {
        emit("sub", [reg("ax"), reg("ax")]);
        emit("cwd");
        completed.push(reg("ax"), reg("dx"));
        if (reuseImmediate) completedConstants.set(0, reg("ax"));
        resolve(todo.filter(m => !isZeroPair(m)));
        return;
      }
      if (pair.length === 2 && isZeroPair(todo[0])) todo = [...todo.filter(m=>!isZeroPair(m)), ...pair];
      if (cwdPair) {
        const axMove = todo.find(m => m.width === 2 && same(m.dst, reg("ax")) && m.src.kind === "imm" && !m.form &&
          ((m.src.value > 0 && m.src.value <= 32767) || ((m.src.value << 16) >> 16) < 0));
        const axSign = axMove && axMove.src.kind === "imm"
          ? (((axMove.src.value << 16) >> 16) < 0 ? -1 : 0) : undefined;
        const dxMove = axSign !== undefined
          ? todo.find(m => m.width === 2 && same(m.dst, reg("dx")) && m.src.kind === "imm" &&
              (((m.src.value << 16) >> 16) === axSign) && !m.form)
          : undefined;
        const leadIsReadyOther = todo[0] !== axMove && todo[0] !== dxMove &&
          !todo.some((n, j) => j !== 0 && overlaps(todo[0].dst, n.src));
        if (axMove && dxMove && !leadIsReadyOther &&
            !todo.some(m => m !== axMove && m !== dxMove && (overlaps(axMove.dst, m.src) || overlaps(dxMove.dst, m.src)))) {
          move(reg("ax"), axMove.src);
          emit("cwd");
          completed.push(reg("ax"), reg("dx"));
          if (reuseAx) axSource = axMove.src;
          resolve(todo.filter(m => m !== axMove && m !== dxMove));
          return;
        }
      }
      const i = todo.findIndex((m, index) => !(pair.length === 2 && isZeroPair(m)) && !todo.some((n, j) => j !== index && overlaps(m.dst, n.src)));
      if (i >= 0) {
        const [m] = todo.splice(i, 1);
        if (m.zeroExtendByte) {
          if (m.dst.kind !== "reg16" || !REG16_LOW8[m.dst.reg]) throw new Error("byte argument requires byte-addressable register");
          const low = REG16_LOW8[m.dst.reg]!;
          move(reg(low), m.src);
          const high = reg((low[0] + "h") as Reg8);
          emit(defaultRegDir === "r" ? "sub" : "xor", [high, high]);
        } else if (m.shiftLeft !== undefined) {
          move(m.dst, m.src);
          emit("shl", [m.dst, imm(m.shiftLeft)]);
        } else if (m.lea) {
          emit("lea", [m.dst, m.src]);
        } else if (m.form) selectMov(m.dst, m.src, m.form);
        else if (compactZero && m.width === 2 && isImm(m.src, 0) && m.dst.kind === "reg16") {
          emit("sub", [m.dst, m.dst]);
        } else if (reuseAx && axSource && m.width === 2 && same(m.src, axSource) && !same(m.dst, reg("ax"))) move(m.dst, reg("ax"));
        else if (reuseImmediate && m.src.kind === "imm" && m.width === 2 &&
                 completedConstants.has(m.src.value)) move(m.dst, completedConstants.get(m.src.value)!);
        else if (reuseImmediate && m.src.kind === "mem" && m.src.base === "bp" && !m.src.index && m.width === 2 &&
                 completedBpLoads.has(m.src.disp)) move(m.dst, completedBpLoads.get(m.src.disp)!);
        else move(m.dst, m.src);
        if (reuseImmediate && m.src.kind === "imm" && m.width === 2 && m.dst.kind === "reg16" &&
            !m.shiftLeft && !m.zeroExtendByte && !m.lea && !m.form)
          completedConstants.set(m.src.value, m.dst);
        if (reuseImmediate && m.src.kind === "mem" && m.src.base === "bp" && !m.src.index && m.width === 2 &&
            m.dst.kind === "reg16" && !m.shiftLeft && !m.zeroExtendByte && !m.lea && !m.form)
          completedBpLoads.set(m.src.disp, m.dst);
        if (reuseAx && same(m.dst, reg("ax")) && m.width === 2 && !m.form && !m.lea && !m.zeroExtendByte && m.shiftLeft === undefined) axSource = m.src;
        else if (axSource && overlaps(m.dst, axSource)) axSource = undefined;
        completed.push(m.dst);
        resolve(todo);
        return;
      }
      const m = todo[0];
      if ((isRegister(m.dst) || m.dst.kind === "mem") &&
          (isRegister(m.src) || m.src.kind === "mem") &&
          todo.every(n => [m.dst, m.src].every(o => !overlaps(o, n.src) || same(o, n.src)))) {
        if (m.dst.kind === "mem" && m.src.kind === "mem") {
          scratch(m.width, [m.dst, m.src], tmp => {
            move(tmp, m.dst);
            emit("xchg", [tmp, m.src]);
            move(m.dst, tmp);
          });
        } else emit("xchg", [m.dst, m.src]);
        axSource = undefined;
        completed.push(m.dst);
        const remaining = todo.slice(1).map(n => ({
          ...n, src: same(n.src, m.dst) ? m.src : same(n.src, m.src) ? m.dst : n.src,
        }));
        completed.push(...remaining.filter(n => same(n.dst, n.src)).map(n => n.dst));
        resolve(remaining.filter(n => !same(n.dst, n.src)));
        return;
      }
      scratch(m.width, [...completed, ...todo.flatMap(n => [n.dst, n.src])], tmp => {
        move(tmp, m.src);
        axSource = undefined;
        const remapped = todo.slice(1).map(n => same(n.src, m.src) ? { ...n, src: tmp } : n);
        resolve([...remapped, { ...m, src: tmp }]);
      });
    }
    resolve(moves.filter(m => !same(m.dst, m.src)));
    live = oldLive;
  }

  function prologue(): void {
    if (alloc.frameKind === "enter") {
      emit("enter", [imm(alloc.localStackBytes), imm(0)]);
    } else {
      if (useBpFrame) {
        emit("push", [reg("bp")]);
        emit("mov", [reg("bp"), reg("sp")], alloc.frameKind === "bp-r" ? { dir: "r" } : undefined);
      }
      if (alloc.localStackBytes) emit("sub", [reg("sp"), imm(alloc.localStackBytes)]);
    }
    for (const r of alloc.frameContract.saves) emit("push", [reg(r)]);
    const moves: Move[] = [];
    for (const v of lir.vars) {
      if (!v.isParam) continue;
      const src = alloc.paramInLocs.get(v.id), dst = alloc.varLocs.get(v.id);
      if (src && dst) {
        const width = typeWidthBytes(v.type) === 1 ? 1 : 2;
        let incoming = location(src);
        if (width === 1 && incoming.kind === "reg16" && REG16_LOW8[incoming.reg]) {
          incoming = reg(REG16_LOW8[incoming.reg]!);
        } else if (width === 1 && incoming.kind === "mem") incoming = { ...incoming, width: 1 };
        moves.push({ dst: location(dst), src: incoming, width });
      }
    }
    parallelMoves(moves);
    if (defaultRegDir === "r") {
      for (const m of moves) {
        if (m.width === 2 && m.dst.kind === "mem" && m.dst.base === "bp" && !m.dst.index && m.src.kind === "reg16") {
          const srcReg = m.src.reg;
          if (!moves.some(o => o !== m && isRegister(o.dst) && overlaps(o.dst, m.src))) {
            prologueStackCopies.set(m.dst.disp, srcReg);
          }
        }
      }
    }
  }

  function zeroHighSubstitution(form: Form): void {
    const anchorNode = form.nodes?.find(n => n !== undefined && hints.peek("select", n, "anchor") !== undefined);
    const first = !preservesLegacyLirEncoding(lir) && anchorNode !== undefined &&
      hints.consume("select", anchorNode, "anchor") === "first";
    zeroHighRegSubst.set(insts.at(-1)!, { form, first });
  }

  function selectMov(dst: MirOperand, src: MirOperand, form?: Form): void {
    if (!form) {
      // F57f: fold single-use `[mov r, es/ds; (optional mov [bp+d2], reg); mov [bp+d], r]`
      // into direct `mov [bp+d], es/ds` (-2 B, e.g. wide far-ptr store from `dos_get_es()`).
      if (!preservesLegacyLirEncoding(lir) && dst.kind === "mem" && dst.base === "bp" && !dst.index &&
          dst.width === 2 && src.kind === "reg16" && operandLanes(src).every(l => !live.has(l))) {
        for (let back = 1; back <= 2 && insts.length >= back; back++) {
          const prev = insts[insts.length - back];
          if (prev.op === "mov" && same(prev.operands[0], src) && prev.operands[1]?.kind === "sreg" &&
              (prev.operands[1].reg === "es" || prev.operands[1].reg === "ds")) {
            const between = insts.slice(insts.length - back + 1);
            const srcLanes = operandLanes(src), segReg = prev.operands[1].reg;
            if (between.every(mi => mi.op === "mov" && mi.operands[0]?.kind === "mem" &&
                mi.operands[0].base === "bp" && !mi.operands[0].index &&
                !describeMirInst(mi).readsRegs.some(l => srcLanes.includes(l)) &&
                !describeMirInst(mi).writesRegs.some(l => srcLanes.includes(l) || l === segReg))) {
              insts.splice(insts.length - back, 1);
              emit("mov", [dst, prev.operands[1]]);
              return;
            }
          }
        }
      }
      move(dst, src); return;
    }
    switch (form.value) {
      case "xor-zero": case "sub-zero":
        requireForm(isImm(src, 0) && (isRegister(dst) || dst.kind === "mem"), form);
        if (dst.kind === "mem") {
          // x86 has no memory-to-memory SUB/XOR. Materialize zero in a
          // scratch lane and store it while preserving all live registers.
          scratch(dst.width, [dst], tmp => {
            emit(form.value === "xor-zero" ? "xor" : "sub", [tmp, tmp]);
            move(dst, tmp);
          });
        } else emit(form.value === "xor-zero" ? "xor" : "sub", [dst, dst]);
        break;
      case "mov-zero":
        requireForm(isImm(src, 0), form); emit("mov", [dst, src]); break;
      case "lea":
        requireForm(dst.kind === "reg16" && src.kind === "imm" && Number.isInteger(src.value) &&
          src.value >= -32768 && src.value <= 65535, form);
        emit("lea", [dst, {kind:"mem", width:2, disp:(src as Extract<MirOperand,{kind:"imm"}>).value & 65535}]); break;
      case "dir-r": case "dir-rm":
        if (!preservesLegacyLirEncoding(lir) && form.value === "dir-rm" &&
            dst.kind === "mem" && dst.width === 1 && isImm(src, 0)) {
          emit("mov", [dst, src]);
          zeroHighSubstitution(form);
          break;
        }
        if (!preservesLegacyLirEncoding(lir) && form.value === "dir-r" &&
            dst.kind === "reg16" && src.kind === "mem" && src.width === 2) {
          emit("mov", [dst, src]);
          break;
        }
        requireForm(isRegister(dst) && isRegister(src), form);
        emit("mov", [dst, src], dirEncoding(form)); break;
      case "wide-copy":
        if (!preservesLegacyLirEncoding(lir) && dst.kind === "reg16" && src.kind === "reg16" &&
            !same(dst, src) && REG16_LOW8[src.reg]) {
          const prev = insts.at(-1);
          const hi = (REG16_LOW8[src.reg]![0] + "h") as Reg8;
          if (prev && (prev.op === "sub" || prev.op === "xor") &&
              same(prev.operands[0], reg(hi)) && same(prev.operands[1], reg(hi))) {
            insts.splice(insts.length - 1, 0, {
              op: "mov", operands: [dst, src],
              ...(defaultRegDir === "r" ? { encoding: { dir: "r" as const } } : {}),
            });
            break;
          }
        }
        if (dst.kind !== "reg8" || src.kind !== "reg8" ||
            REG16_LOW8[parentReg16(dst.reg)] !== dst.reg ||
            REG16_LOW8[parentReg16(src.reg)] !== src.reg ||
            protectedLanes().has((dst.reg[0] + "h") as Reg8)) illegal(form);
        emit("mov", [reg(parentReg16(dst.reg)), reg(parentReg16(src.reg))]);
        insts[insts.length - 1] = { ...insts.at(-1)!, byteCopyParent: true };
        break;
      default: illegal(form);
    }
  }

  function effectiveAddress(a: MirOperand, b: MirOperand): MirMemOperand | undefined {
    for (const [base, other] of [[a, b], [b, a]]) {
      if (base.kind !== "reg16") continue;
      if (!["bx", "bp", "si", "di"].includes(base.reg)) continue;
      const r = base.reg as NonNullable<MirMemOperand["base"]>;
      const ea: MirMemOperand | undefined = other.kind === "imm" ? { kind: "mem", width: 2, base: r, disp: other.value }
        : other.kind === "reg16" && (r === "bx" || r === "bp") && (other.reg === "si" || other.reg === "di")
          ? { kind: "mem", width: 2, base: r, index: other.reg, disp: 0 } : undefined;
      if (ea && !validateMirEffectiveAddress(ea)) return ea;
    }
    return undefined;
  }
  const byteMasks = clearedWordMasks(lir);
  function selectAlu(inst: Extract<LirInst, { kind: "alu" }>, form?: Form,
                     folded?: { dst?: MirMemOperand; left: MirOperand; right: MirOperand }): void {
    const dst = folded?.dst ?? value(inst.dst);
    let left = folded?.left ?? value(inst.left), right = folded?.right ?? value(inst.right);
    if (!folded && (isStackArrayVal(inst.left) || isStackArrayVal(inst.right))) {
      if (inst.op === "+" && inst.dst.width === 2 &&
          ((isStackArrayVal(inst.left) && inst.right.kind === "imm") ||
           (isStackArrayVal(inst.right) && inst.left.kind === "imm"))) {
        const arrVal = isStackArrayVal(inst.left) ? inst.left : inst.right;
        const immVal = (arrVal === inst.left ? inst.right : inst.left) as Extract<LirVal, { kind: "imm" }>;
        const slot = value(arrVal);
        if (slot.kind === "mem" && slot.base === "bp" && !slot.index) {
          const wideDisp = !preservesLegacyLirEncoding(lir) && form?.value === "lea-imm16";
          if (form) requireForm(form.value === "lea" || wideDisp, form);
          const ea: MirMemOperand = { kind: "mem", width: 2, base: "bp", disp: ((slot.disp + immVal.value) << 16) >> 16,
            ...(wideDisp ? { dispWidth: 2 as const } : {}) };
          if (dst.kind === "reg16") { emit("lea", [dst, ea]); return; }
          scratch(2, [dst], tmp => { emit("lea", [tmp, ea]); move(dst, tmp); });
          return;
        }
      }
      if (!preservesLegacyLirEncoding(lir) && inst.op === "+" && inst.dst.width === 2 &&
          (!form || form.value === "lea")) {
        const arrVal = isStackArrayVal(inst.left) ? inst.left : isStackArrayVal(inst.right) ? inst.right : undefined;
        const idxVal = arrVal === inst.left ? inst.right : inst.left;
        const slot = arrVal ? value(arrVal) : undefined;
        const idxOp = value(idxVal);
        if (slot?.kind === "mem" && slot.base === "bp" && !slot.index &&
            idxOp.kind === "reg16" && (idxOp.reg === "si" || idxOp.reg === "di")) {
          const ea: MirMemOperand = { kind: "mem", width: 2, base: "bp", index: idxOp.reg, disp: slot.disp };
          if (!validateMirEffectiveAddress(ea)) {
            if (dst.kind === "reg16") { emit("lea", [dst, ea]); return; }
            scratch(2, [dst], tmp => { emit("lea", [tmp, ea]); move(dst, tmp); });
            return;
          }
        }
      }
      if (isStackArrayVal(inst.left) && isStackArrayVal(inst.right)) {
        scratch(2, [dst], tmpL => {
          emit("lea", [tmpL, left]);
          scratch(2, [dst, tmpL], tmpR => {
            emit("lea", [tmpR, right]);
            selectAlu(inst, form, { left: tmpL, right: tmpR });
          });
        });
      } else {
        const leftIsArr = isStackArrayVal(inst.left);
        const slot = leftIsArr ? left : right;
        const other = leftIsArr ? right : left;
        scratch(2, [dst, other], tmp => {
          emit("lea", [tmp, slot]);
          selectAlu(inst, form, leftIsArr ? { left: tmp, right: other } : { left: other, right: tmp });
        });
      }
      return;
    }
    if (!preservesLegacyLirEncoding(lir) && form?.value === "lea" &&
        inst.op === "+" && dst.kind === "reg16" && inst.dst.width === 2) {
      const [base, disp] = left.kind === "imm" ? [right, left] : [left, right];
      if (base.kind === "reg16" && disp.kind === "imm" &&
          (base.reg === "bx" || base.reg === "si" || base.reg === "di" || base.reg === "bp")) {
        const ea: MirMemOperand = { kind: "mem", width: 2, base: base.reg, disp: (disp.value << 16) >> 16 };
        if (!validateMirEffectiveAddress(ea)) {
          emit("lea", [dst, ea]);
          return;
        }
      }
    }
    let encoding: MirEncoding | undefined;
    // A binary result destined for a frame spill can still be accumulated
    // in its disposable input register. Avoid copying the left operand to
    // the slot and then loading the right operand into another register.
    // For example, SUB AX,[BP-rhs]; MOV [BP-result],AX replaces a three-
    // instruction memory/memory update.
    const frameWord = (m: MirOperand): m is MirMemOperand =>
      m.kind === "mem" && m.width === 2 && m.base === "bp" && !m.index && !m.seg;
    if (!form && !folded && !preservesLegacyLirEncoding(lir) && !hasMemoryHint(inst) &&
        inst.op === "&" && (frameWord(dst) && same(dst, left) || dst.kind === "reg16" && REG16_LOW8[dst.reg]) &&
        right.kind === "imm" &&
        (right.value & 0xff00) === 0xff00 && (right.value & 0xff) !== 0xff) {
      move(dst, left);
      lowByte(dst, [], low => emit("and", [low, imm(right.value & 0xff)]));
      return;
    }
    if (!form && !folded && !preservesLegacyLirEncoding(lir) && frameWord(dst) &&
        frameWord(right) && left.kind === "reg16" &&
        !intersects(operandLanes(left), protectedLanes())) {
      emit(aluOp[inst.op], [left, right]);
      move(dst, left);
      spilledAluResultStores.add(insts.at(-1)!);
      return;
    }
    // A split far-pointer assignment may have just copied DX:AX to its
    // segment slot and offset register. The null test can use the original
    // pair directly: both copies are still valid and DX is the result.
    if (defaultRegDir === "r" && !form && !folded && isOrZeroWideAlu(inst) &&
        same(dst, reg("dx")) && left.kind === "mem" && left.base === "bp" &&
        left.width === 2 && right.kind === "reg16" && (right.reg === "si" || right.reg === "di")) {
      const copies = insts.slice(-2);
      const isCopy = (to: MirOperand, from: MirOperand) => copies.some(i =>
        i.op === "mov" && same(i.operands[0], to) && same(i.operands[1], from));
      if (isCopy(left, reg("dx")) && isCopy(right, reg("ax"))) {
        emit("or", [dst, reg("ax")]);
        copiedFarOffsets.add(right.reg);
        return;
      }
    }
    const cleared = byteMasks.get(inst);
    if (!form && !folded && cleared && (dst.kind === "mem" || (dst.kind === "reg16" && REG16_LOW8[dst.reg]))) {
      const source = value(cleared);
      const mask = inst.left === cleared ? right : left;
      move(dst, source);
      lowByte(dst, [], low => emit("and", [low, mask]));
      return;
    }
    if (!preservesLegacyLirEncoding(lir) && form?.value === "imm8" && !folded &&
        (inst.op === "+" || inst.op === "-" || inst.op === "|" || inst.op === "^") &&
        inst.dst.width === 2 && dst.kind === "reg16" && REG16_LOW8[dst.reg]) {
      const hiImmVal = inst.right.kind === "imm" && (inst.right.value & 0x00ff) === 0 && (inst.right.value & 0xff00) !== 0 ? inst.right
        : (inst.op !== "-" && inst.left.kind === "imm" && (inst.left.value & 0x00ff) === 0 && (inst.left.value & 0xff00) !== 0) ? inst.left : undefined;
      if (hiImmVal) {
        const srcOp = hiImmVal === inst.right ? left : right;
        const hiReg = reg((REG16_LOW8[dst.reg]![0] + "h") as Reg8);
        move(dst, srcOp);
        emit(aluOp[inst.op], [hiReg, imm((hiImmVal.value >>> 8) & 0xff)]);
        return;
      }
    }
    if (defaultRegDir === "r" && !form && !folded && (inst.op === "|" || inst.op === "^") &&
        inst.dst.width === 2 && (dst.kind === "mem" || (dst.kind === "reg16" && REG16_LOW8[dst.reg]))) {
      const maskVal = inst.right.kind === "imm" && inst.right.value >= 0 && inst.right.value <= 255 ? inst.right
        : inst.left.kind === "imm" && inst.left.value >= 0 && inst.left.value <= 255 ? inst.left : undefined;
      if (maskVal) {
        const srcOp = maskVal === inst.right ? left : right;
        if (same(dst, srcOp)) {
          lowByte(dst, [], low => emit(aluOp[inst.op], [low, imm(maskVal.value)]));
          return;
        }
      }
    }
    if (defaultRegDir === "r" && !form && !folded && isDecChainAlu(inst) &&
        inst.op === "-" && isRegister(dst) && (isImm(right, 1) || isImm(right, 2))) {
      move(dst, left);
      emit("dec", [dst]);
      if (isImm(right, 2)) emit("dec", [dst]);
      return;
    }
    if (defaultRegDir === "r" && !form && !folded && (inst.op === "|" || inst.op === "^") &&
        inst.dst.width === 2 && (dst.kind === "mem" || (dst.kind === "reg16" && REG16_LOW8[dst.reg]))) {
      const maskVal = inst.right.kind === "imm" && inst.right.value >= 0 && inst.right.value <= 255 ? inst.right
        : inst.left.kind === "imm" && inst.left.value >= 0 && inst.left.value <= 255 ? inst.left : undefined;
      if (maskVal) {
        const srcOp = value(maskVal === inst.right ? inst.left : inst.right);
        if (same(dst, srcOp)) {
          lowByte(dst, [], low => emit(aluOp[inst.op], [low, imm(maskVal.value)]));
          return;
        }
      }
    }
    if (defaultRegDir === "r" && !form && !folded && isDecChainAlu(inst) &&
        inst.op === "-" && isRegister(dst) && (isImm(right, 1) || isImm(right, 2))) {
      move(dst, left);
      emit("dec", [dst]);
      if (isImm(right, 2)) emit("dec", [dst]);
      return;
    }
    if (defaultRegDir === "r" && !form && !folded && (inst.op === "|" || inst.op === "^") &&
        inst.dst.width === 2 && (dst.kind === "mem" || (dst.kind === "reg16" && REG16_LOW8[dst.reg]))) {
      const maskVal = inst.right.kind === "imm" && inst.right.value >= 0 && inst.right.value <= 255 ? inst.right
        : inst.left.kind === "imm" && inst.left.value >= 0 && inst.left.value <= 255 ? inst.left : undefined;
      if (maskVal) {
        const srcOp = maskVal === inst.right ? left : right;
        if (same(dst, srcOp)) {
          lowByte(dst, [], low => emit(aluOp[inst.op], [low, imm(maskVal.value)]));
          return;
        }
      }
    }
    if (defaultRegDir === "r" && !form && !folded && isDecChainAlu(inst) && inst.op === "-" &&
        isRegister(dst) && (isImm(right, 1) || isImm(right, 2))) {
      move(dst, left);
      emit("dec", [dst]);
      if (isImm(right, 2)) emit("dec", [dst]);
      return;
    }
    // F58c: INC AX is one byte, whereas INC AL is two. A low-byte
    // increment has identical modulo-256 semantics, but the high byte
    // and word-sized flags are not a C byte result. The verifier marks
    // both unavailable, and the allocator must not have a live high lane.
    if (!preservesLegacyLirEncoding(lir) && form?.value === "wide-inc") {
      requireForm(inst.op === "+" && inst.dst.width === 1 && dst.kind === "reg8" &&
        REG16_LOW8[parentReg16(dst.reg)] === dst.reg && isImm(right, 1) &&
        !protectedLanes().has(lanesOfReg(parentReg16(dst.reg))[1]), form);
      if (dst.kind !== "reg8") illegal(form);
      move(dst, left);
      emit("inc", [reg(parentReg16(dst.reg))]);
      insts[insts.length - 1] = { ...insts.at(-1)!, byteIncParent: true };
      return;
    }
    if (form) {
      switch (form.value) {
        case "inc": case "dec":
          requireForm(inst.op === (form.value === "inc" ? "+" : "-") &&
            (isImm(right, 1) || (isImm(right, 2) && isRegister(dst))), form);
          move(dst, left); emit(form.value, [dst]);
          if (isImm(right, 2)) emit(form.value, [dst]);
          return;
        case "add": case "sub":
          requireForm(inst.op === (form.value === "add" ? "+" : "-"), form); break;
        case "imm8": case "imm16": {
          // A zero offset copied into a different word register can use LEA
          // with an explicitly encoded disp16 instead of MOV; ADD imm16.
          if (!preservesLegacyLirEncoding(lir) && form.value === "imm16" &&
              inst.op === "+" && dst.kind === "reg16" && isImm(right, 0) && !same(dst, left)) {
            const ea = effectiveAddress(left, right);
            if (ea) { emit("lea", [dst, { ...ea, dispWidth: 2 }]); return; }
          }
          encoding = immediateEncoding(form, inst.dst.width, right, dst); break;
        }
        case "dir-r": case "dir-rm": encoding = dirEncoding(form); break;
        case "lea": case "lea-imm16": {
          const ea = effectiveAddress(left, right);
          const wideDisp = form.value === "lea-imm16";
          if (inst.op !== "+" || dst.kind !== "reg16" || !ea ||
              wideDisp && preservesLegacyLirEncoding(lir)) illegal(form);
          emit("lea", [dst, wideDisp ? { ...ea, dispWidth: 2 } : ea]); return;
        }
        case "add-self":
          requireForm(inst.op === "+" && isRegister(left) && same(left, right), form);
          if (dst.kind === "mem") {
            scratch(dst.width, [dst, left], tmp => {
              move(tmp, left); emit("add", [tmp, tmp]); move(dst, tmp);
            });
          } else {
            move(dst, left); emit("add", [dst, dst]);
          }
          return;
        default: illegal(form);
      }
    }
    if (inst.op !== "-" && encoding?.immWidth === undefined &&
        (!encoding?.dir || isRegister(left)) && same(dst, right) && !same(dst, left)) {
      [left, right] = [right, left];
    }
    if (form && encoding?.dir) requireForm(isRegister(dst) && isRegister(right), form);
    const op = aluOp[inst.op];
    const apply = (work: MirOperand, rhs: MirOperand): void => {
      if (work.kind === "mem" && rhs.kind === "mem") {
        scratch(work.width, [work, rhs], tmp => { move(tmp, rhs); emit(op, [work, tmp], encoding); });
      } else emit(op, [work, rhs], encoding);
    };
    if (!same(dst, left) && overlaps(dst, right)) {
      scratch(inst.dst.width, [dst, left, right], tmp => {
        move(tmp, right); move(dst, left, [tmp]); apply(dst, tmp);
      });
    } else {
      move(dst, left, [right]); apply(dst, right);
    }
  }

  function compare(op: CmpOp, signed: boolean, left: MirOperand, right: MirOperand, width: 1 | 2, form?: Form): ConditionCode {
    let encoding: MirEncoding | undefined;
    if (form) {
      switch (form.value) {
        case "test": case "or":
          requireForm(isImm(right, 0) && (isRegister(left) || !preservesLegacyLirEncoding(lir) && left.kind === "mem") &&
            (op === "==" || op === "!=" || (signed && (op === "<" || op === ">=" || op === "<=" || op === ">"))), form);
          if (isRegister(left)) emit(form.value, [left, left]);
          else scratch(width,[left],tmp=>{move(tmp,left);emit(form.value === "test" ? "test" : "or",[tmp,tmp]);});
          return cmpOpToCc(op, signed);
        case "cmp-zero": requireForm(isImm(right, 0), form); break;
        case "imm8": case "imm16":
          encoding = immediateEncoding(form, width, right, left); break;
        case "dir-r": case "dir-rm":
          if (!preservesLegacyLirEncoding(lir) && form.value === "dir-rm" &&
              left.kind === "mem" && width === 1 && isImm(right, 0)) {
            emit("cmp", [left, right]);
            zeroHighSubstitution(form);
            return cmpOpToCc(op, signed);
          }
          requireForm(isRegister(left) && isRegister(right) ||
            form.value === "dir-rm" && left.kind === "mem" && isRegister(right), form);
          encoding = dirEncoding(form); break;
        default: illegal(form);
      }
    }
    if (left.kind === "imm" && right.kind !== "imm") {
      [left, right] = [right, left]; op = reverseCmp[op];
    }
    if (left.kind === "imm" || (left.kind === "mem" && right.kind === "mem")) {
      scratch(width, [left, right], tmp => { move(tmp, left); emit("cmp", [tmp, right], encoding); });
    } else emit("cmp", [left, right], encoding);
    return cmpOpToCc(op, signed);
  }

  function selectShift(inst: Extract<LirInst, { kind: "shift" }>, form?: Form): void {
    const dst = value(inst.dst), src = value(inst.value), count = value(inst.count);
    if (form) {
      requireForm(inst.op === "shl" && (form.value === "cache-index" ?
        inst.origin.nodeId === 0 && inst.hintNodeId !== undefined && count.kind === "imm" && count.value >= 1 && count.value <= 15 &&
          dst.kind === "reg16" && BASE_REGS.includes(dst.reg as typeof BASE_REGS[number]) && !overlaps(dst, src) :
        form.value === "byte-shift" ?
          isImm(count, 8) && dst.kind === "reg16" && !!REG16_LOW8[dst.reg] :
        isImm(count, 1) && (form.value === "shl1" || (form.value === "add-self" && isRegister(dst)))), form);
    }
    // A signed 16-bit sign mask in DX can be formed directly from AX.
    // CWD is exact even for INT16_MIN, and leaves AX unchanged.
    if (!preservesLegacyLirEncoding(lir) && !form && inst.op === "sar" &&
        inst.value.width === 2 && inst.dst.width === 2 &&
        same(src, reg("ax")) && same(dst, reg("dx")) && isImm(count, 15)) {
      emit("cwd");
      return;
    }
    if (count.kind === "imm") {
      move(dst, src);
      if (count.value !== 0) {
        if (form?.value === "add-self") emit("add", [dst, dst]);
        else if (form?.value === "byte-shift" && dst.kind === "reg16" && REG16_LOW8[dst.reg]) {
          const low = reg(REG16_LOW8[dst.reg]!), high = reg((REG16_LOW8[dst.reg]![0] + "h") as Reg8);
          emit("mov", [high, low]);
          emit(defaultRegDir === "r" ? "sub" : "xor", [low, low]);
        }
        else emit(inst.op, [dst, count]);
        if (form?.value === "cache-index") shiftIndexSeeds.add(insts.at(-1)!);
      }
      return;
    }
    const cl = reg("cl");
    const countInCl = same(count, cl) || (count.kind === "reg16" && count.reg === "cx");
    const shift = (work: MirOperand): void => {
      const saveCx = protectedLanes().has("cl") && !overlaps(dst, cl) && !countInCl;
      if (src.kind === "imm" && !saveCx) {
        lowByte(count, [work, cl], low => move(cl, low, [work]));
        move(work, src);
        emit(inst.op, [work, cl]);
        move(dst, work);
        return;
      }
      // Copy the value before installing CL, but never destroy the count.
      move(work, src, [count]);
      if (saveCx) {
        const needed = [...live].filter(lane => !operandLanes(dst).includes(lane));
        saveWord("cx", new Set([...needed, ...operandLanes(work), ...operandLanes(count)]));
      }
      if (!preservesLegacyLirEncoding(lir) && saveCx && count.kind === "mem" &&
          count.base === "bp" && !count.index && count.width === 2 &&
          !overlaps(work, reg("cx"))) {
        move(reg("cx"), count);
      } else lowByte(count, [work, cl], low => move(cl, low, [work]));
      emit(inst.op, [work, cl]);
      if (saveCx) emit("pop", [reg("cx")]);
      move(dst, work);
    };
    if (overlaps(dst, cl) || (protectedLanes().has("cl") && overlaps(dst, reg("cx"))) ||
        (!same(dst, src) && overlaps(dst, count))) {
      scratch(inst.dst.width, [dst, src, count, reg("cx")], shift);
    } else shift(dst);
  }

  // Preserve live values and the ABI's callee-saved registers across fixed
  // register operations. Result copies happen in parallel before restoration.
  function withClobbers(outputs: readonly Move[], clobbered: readonly Reg16[],
                        inputs: readonly MirOperand[], operation: () => void): void {
    const dstLanes = new Set(outputs.filter(m => isRegister(m.dst)).flatMap(m => operandLanes(m.dst)));
    const busy = protectedLanes();
    const saves = clobbered.filter(r => lanesOfReg(r).some(l => busy.has(l) && !dstLanes.has(l)));
    const needed = new Set([...live].filter(l => !dstLanes.has(l)));
    for (const input of inputs) for (const lane of operandLanes(input)) needed.add(lane);
    const restore = () => { for (const r of [...saves].reverse()) emit("pop", [reg(r)]); };
    const run = (copies: readonly Move[], deferred?: Move): void => {
      for (const r of saves) saveWord(r, needed);
      const previous = live;
      live = needed;
      operation();
      live = previous;
      parallelMoves(copies);
      restore();
      if (deferred) move(deferred.dst, deferred.src);
    };
    const partial = outputs.find(m => saves.some(r => overlaps(reg(r), m.dst)));
    if (partial) {
      // Only byte destinations can overlap a saved word. Stage that byte
      // outside the clobbered registers until the sibling has been restored.
      scratch(partial.width, [...outputs.flatMap(m => [m.dst, m.src]), ...inputs, ...clobbered.map(reg)], tmp => {
        for (const lane of operandLanes(tmp)) reservedScratch.add(lane);
        run(outputs.map(m => m === partial ? { ...m, dst: tmp } : m),
          { dst: partial.dst, src: tmp, width: partial.width });
        for (const lane of operandLanes(tmp)) reservedScratch.delete(lane);
      });
    } else run(outputs);
  }

  function implicit(dst: MirOperand, result: Register, clobbered: readonly Reg16[],
                    inputs: readonly MirOperand[], operation: () => void): void {
    const src = widthOf(dst) === 1 && result.kind === "reg16"
      ? reg(REG16_LOW8[result.reg]!) : result;
    withClobbers([{ dst, src, width: widthOf(dst) }], clobbered, inputs, operation);
  }

  function selectMul(inst: Extract<LirInst, { kind: "mul" }>, form?: Form): void {
    const dst = value(inst.dst);
    let left = value(inst.left), right = value(inst.right);
    if (form && !(form.value === "imul" && inst.signed && inst.left.width === 1 && inst.right.width === 1)) {
      if (form.value === "imul" || form.value === "cache-index") {
        if (dst.kind !== "reg16" || right.kind !== "imm") illegal(form);
        if (left.kind === "imm") {
          move(dst, left);
          emit("imul", [dst, dst, right]);
        } else emit("imul", [dst, left, right]);
        if (form.value === "cache-index") {
          const seed = insts.at(-1)!;
          cacheIndexSeeds.push(seed);
          // Only a scale synthesized from typed array indexing can select
          // the register-only form. Explicit scalar multiplication retains
          // the established private spill-slot obligation.
          if (inst.origin.nodeId === 0 && inst.hintNodeId !== undefined) typedIndexSeeds.add(seed);
        }
        return;
      }
      if (form.value === "shift" || form.value === "shift-add" || !preservesLegacyLirEncoding(lir) && form.value === "lea" && dst.kind === "reg16" && dst.reg === "cx") {
        if (right.kind !== "imm" || !Number.isSafeInteger(right.value) ||
            right.value < (form.value === "shift" ? 2 : 3) || right.value > 0xffff) illegal(form);
        const factor = right.value;
        if (form.value === "shift") {
          const count = Math.log2(factor);
          requireForm(Number.isInteger(count), form);
          move(dst, left);
          emit("shl", [dst, imm(count)]);
        } else {
          // Factor out powers of two, then evaluate the odd multiplier
          // in binary using the original multiplicand for each set bit.
          let odd = factor, trailing = 0;
          while (odd % 2 === 0) { odd /= 2; trailing++; }
          if (odd === 1) {
            move(dst, left);
          } else {
            const multiply = (tmp: MirOperand): void => {
            if (!same(dst, left)) move(dst, tmp);
            let shifts = 0;
            for (const bit of odd.toString(2).slice(1)) {
              shifts++;
              if (bit === "1") {
                emit("shl", [dst, imm(shifts)]);
                emit("add", [dst, tmp]);
                shifts = 0;
              }
            }
            };
            const anchorNode = form.nodes?.find(n => n !== undefined && hints.peek("select", n, "anchor") !== undefined);
            const preferCx = !preservesLegacyLirEncoding(lir) && anchorNode !== undefined &&
              hints.consume("select", anchorNode, "anchor") === "here";
            const tmpPool: readonly GeneralReg[] | undefined = preferCx ? ["cx", "dx", "bx", "ax"] : undefined;
            if (isRegister(left) && !overlaps(dst, left)) multiply(left);
            else if (!preservesLegacyLirEncoding(lir) && dst.kind === "reg16" && !overlaps(dst, left)) {
              scratch(inst.dst.width, [dst, left], tmp => {
                move(dst, left);
                move(tmp, dst);
                let shifts = 0;
                for (const bit of odd.toString(2).slice(1)) {
                  shifts++;
                  if (bit === "1") {
                    emit("shl", [dst, imm(shifts)]);
                    emit("add", [dst, tmp]);
                    shifts = 0;
                  }
                }
              }, tmpPool);
            } else if (!preservesLegacyLirEncoding(lir) && dst.kind === "reg8" && same(dst, left) &&
                REG16_LOW8[parentReg16(dst.reg)] === dst.reg) {
              // F51g: a byte multiplicand is saved with a word copy of its
              // parent register (`mov cx, ax; shl al, 1; add al, cl`).
              const parent = reg(parentReg16(dst.reg));
              scratch(2, [parent], tmp => {
                emit("mov", [tmp, parent]);
                insts[insts.length - 1] = { ...insts.at(-1)!, byteCopyParent: true };
                multiply(reg(REG16_LOW8[(tmp as Extract<MirOperand, { kind: "reg16" }>).reg as Reg16]!));
              }, (tmpPool ?? ["cx", "dx", "bx", "ax"]).filter(r => r !== parent.reg && REG16_LOW8[r as Reg16]));
            } else scratch(inst.dst.width, [dst, left], tmp => {
              move(tmp, left);
              multiply(tmp);
            }, tmpPool);
          }
          if (trailing) emit("shl", [dst, imm(trailing)]);
        }
        return;
      }
      requireForm((form.value === "shl1" || (form.value === "add-self" && isRegister(dst))) &&
        (isImm(left, 2) || isImm(right, 2)), form);
      move(dst, isImm(right, 2) ? left : right);
      if (form.value === "add-self") emit("add", [dst, dst]);
      else emit("shl", [dst, imm(1)]);
      return;
    }
    if (left.kind === "imm" && right.kind !== "imm") [left, right] = [right, left];
    if (dst.kind === "reg16" && right.kind === "imm" && (left.kind === "reg16" || left.kind === "mem")) {
      emit("imul", [dst, left, right]); return;
    }
    const width = inst.left.width === 1 && inst.right.width === 1 ? 1 : inst.dst.width;
    const acc = reg(width === 2 ? "ax" : "al");
    const fixed: Reg16[] = width === 2 ? ["ax", "dx"] : ["ax"];
    if (same(acc, right)) [left, right] = [right, left];
    implicit(dst, inst.dst.width === 2 ? reg("ax") : acc, fixed, [left, right], () => {
      const multiply = (rhs: MirOperand): void => {
        move(acc, left, [rhs]);
        emit(inst.signed ? "imul" : "mul", [rhs]);
      };
      if (right.kind === "imm" || (!same(acc, left) && overlaps(acc, right))) {
        scratch(width, [dst, left, right, ...fixed.map(reg)], tmp => {
          move(tmp, right); multiply(tmp);
        });
      } else multiply(right);
    });
  }

  function widenWord(dst: Register, src: MirOperand, input: LirVal): void {
    if (input.width === 2 || src.kind === "imm") {
      const n = src.kind === "imm" && input.width === 1
        ? (input.signed ? (src.value << 24) >> 24 : src.value & 255) : undefined;
      move(dst, n === undefined ? src : imm(n));
      return;
    }
    const low = REG16_LOW8[dst.reg as Reg16];
    if (!low) {
      scratch(2, [dst, src], tmp => {
        widenWord(tmp, src, input);
        move(dst, tmp);
      }, ["ax", "dx", "cx", "bx"]);
      return;
    }
    move(reg(low), src);
    if (input.signed && dst.reg === "ax") emit("cbw");
    else {
      const high = reg((low[0] + "h") as Reg8);
      emit("xor", [high, high]);
      if (input.signed) {
        emit("shl", [dst, imm(8)]);
        emit("sar", [dst, imm(8)]);
      }
    }
  }

  function selectDivmod(inst: Extract<LirInst, { kind: "divmod" }>, form?: Form, rhsOverride?: MirMemOperand): void {
    const dst = value(inst.dst), left = value(inst.left), right = rhsOverride ?? value(inst.right);
    const ax = reg("ax"), dx = reg("dx");
    // F58c: signed word division by two truncates toward zero, unlike SAR.
    // CWD produces 0 or -1, so subtracting DX before SAR adds the required
    // correction for negative odd operands (including INT16_MIN).
    if (!preservesLegacyLirEncoding(lir) && form?.value === "shift") {
      requireForm(inst.op === "div" && inst.signed && inst.left.width === 2 &&
        inst.right.width === 2 && inst.dst.width === 2 && isImm(right, 2), form);
      implicit(dst, ax, ["ax", "dx"], [left], () => {
        move(ax, left);
        emit("cwd");
        emit("sub", [ax, dx]);
        emit("sar", [ax, imm(1)]);
      });
      return;
    }
    if (form) requireForm(form.value === "div8" && inst.op === "div" && inst.left.width === 1 && inst.right.width === 1, form);
    if (!preservesLegacyLirEncoding(lir) && inst.op === "div" &&
        inst.left.width === 1 && inst.right.width === 1) {
      const al = reg("al"), ah = reg("ah");
      implicit(dst, inst.dst.width === 1 ? al : ax, ["ax"], [left, right], () => {
        const divByte = (rhs: MirOperand): void => {
          move(al, left);
          if (inst.signed) {
            emit("cbw");
            emit("idiv", [rhs]);
            if (inst.dst.width === 2) emit("cbw");
          } else {
            emit("sub", [ah, ah]);
            elidableZextHighZeros.add(insts.at(-1)!);
            emit("div", [rhs]);
            if (inst.dst.width === 2) emit("sub", [ah, ah]);
          }
        };
        if (right.kind === "imm" || overlaps(ax, right)) {
          scratch(1, [ax, dst, left, right], tmp => {
            move(tmp, right);
            divByte(tmp);
          });
        } else divByte(right);
      });
      return;
    }
    implicit(dst, reg(inst.op === "div" ? "ax" : "dx"), ["ax", "dx"], [left, right], () => {
      const divide = (rhs: MirOperand): void => {
        widenWord(ax, left, inst.left);
        if (inst.signed) emit("cwd");
        else emit(!preservesLegacyLirEncoding(lir) && defaultRegDir === "r" &&
          inst.left.width === 2 && inst.right.width === 2 ? "sub" : "xor", [dx, dx]);
        emit(inst.signed ? "idiv" : "div", [rhs]);
      };
      if (right.kind === "imm" || inst.right.width === 1 || overlaps(ax, right) || overlaps(dx, right)) {
        scratch(2, [ax, dx, dst, left, right], tmp => {
          widenWord(tmp, right, inst.right);
          divide(tmp);
        });
      } else divide(right);
    });
  }

  function selectAluPair(inst: Extract<LirInst, { kind: "alu-pair" }>,
                         memory?: { side: "left" | "right"; lo: MirMemOperand; hi: MirMemOperand }): void {
    const dst = [value(inst.dstLo), value(inst.dstHi)];
    let left = memory?.side === "left" ? [memory.lo, memory.hi] : [value(inst.leftLo), value(inst.leftHi)];
    let right = memory?.side === "right" ? [memory.lo, memory.hi] : [value(inst.rightLo), value(inst.rightHi)];
    if (memory?.side === "left" && inst.op === "add") [left, right] = [right, left];
    const operands = [...dst, ...left, ...right];
    const stage = (i: number, rhs: MirOperand[]): void => {
      if (i === 2) {
        const previous = live;
        live = new Set([...live, ...rhs.flatMap(operandLanes)]);
        const zeroHigh = !preservesLegacyLirEncoding(lir) && !hasMemoryHint(inst) &&
          inst.op === "add" && dst[1].kind === "reg16" && isImm(left[1], 0) &&
          isImm(rhs[1], 0) && rhs[0].kind === "imm" && rhs[0].value > 0 && rhs[0].value <= 127;
        parallelMoves(dst.map((d, j) => ({ dst: d, src: left[j], width: 2 })), false, false, false, zeroHigh);
        live = previous;
        emit(inst.op, [dst[0], rhs[0]]);
        emit(inst.op === "add" ? "adc" : "sbb", [dst[1], zeroHigh ? dst[1] : rhs[1]]);
        return;
      }
      const r = right[i];
      const endangered = dst.some((d, j) => overlaps(d, r) && (j !== i || !same(d, left[j])));
      if (endangered || (dst[i].kind === "mem" && r.kind === "mem")) {
        scratch(2, [...operands, ...rhs], tmp => {
          move(tmp, r);
          stage(i + 1, [...rhs, tmp]);
        });
      } else stage(i + 1, [...rhs, r]);
    };
    stage(0, []);
  }

  function selectShiftPair(inst: Extract<LirInst, { kind: "shift-pair" }>, form?: Form): void {
    const lo = value(inst.dstLo), hi = value(inst.dstHi);
    const subZero = !preservesLegacyLirEncoding(lir) && form?.value === "sub-zero";
    if (subZero) requireForm(inst.op === "shl" && inst.count === 8 &&
      isImm(value(inst.srcHi), 0) && hi.kind === "reg16", form!);
    const hiDead = !preservesLegacyLirEncoding(lir) && inst.count >= 16 && inst.op !== "shl" &&
      inst.dstHi.kind === "vreg" && (uses.get(inst.dstHi.id) ?? 0) === 0;
    if (hiDead) {
      move(lo, value(inst.srcHi));
      if (inst.count > 16) emit(inst.op, [lo, imm(inst.count - 16)]);
      return;
    }
    if (subZero) {
      move(lo, value(inst.srcLo));
      emit("sub", [hi, hi], { dir: "r" });
    } else parallelMoves([
      { dst: lo, src: value(inst.srcLo), width: 2 },
      { dst: hi, src: value(inst.srcHi), width: 2 },
    ]);
    if (inst.count === 0) return;
    if (inst.count >= 16) {
      const remaining = inst.count - 16;
      if (inst.op === "shl") {
        move(hi, lo); move(lo, imm(0));
        if (remaining) emit("shl", [hi, imm(remaining)]);
      } else {
        move(lo, hi);
        if (inst.op === "sar") emit("sar", [hi, imm(15)]);
        else move(hi, imm(0));
        // Once the high word crosses into the low word, its sign is
        // still the original 32-bit sign (SAR) or zero (SHR).
        if (remaining) emit(inst.op, [lo, imm(remaining)]);
      }
      return;
    }
    if (inst.count >= 8 && inst.count < 16 &&
        lo.kind === "reg16" && hi.kind === "reg16" && lo.reg !== hi.reg &&
        REG16_LOW8[lo.reg] && REG16_LOW8[hi.reg] &&
        (inst.op === "sar" || inst.op === "shr" || (!preservesLegacyLirEncoding(lir) && inst.op === "shl"))) {
      const loL = reg(REG16_LOW8[lo.reg]!);
      const loH = reg((REG16_LOW8[lo.reg]![0] + "h") as Reg8);
      const hiL = reg(REG16_LOW8[hi.reg]!);
      const hiH = reg((REG16_LOW8[hi.reg]![0] + "h") as Reg8);
      if (inst.op === "shl") {
        if (!subZero) emit("mov", [hiH, hiL]);
        emit("mov", [hiL, loH]);
        emit("mov", [loH, loL]);
        emit(defaultRegDir === "r" ? "sub" : "xor", [loL, loL]);
        for (let i = 0; i < inst.count - 8; i++) {
          emit("shl", [lo, imm(1)]);
          emit("rcl", [hi, imm(1)]);
        }
        return;
      }
      emit("mov", [loL, loH]);
      emit("mov", [loH, hiL]);
      emit("mov", [hiL, hiH]);
      if (inst.op === "sar") {
        emit("shl", [hiH, imm(1)]);
        emit("sbb", [hiH, hiH]);
      } else {
        emit(defaultRegDir === "r" ? "sub" : "xor", [hiH, hiH]);
      }
      for (let i = 0; i < inst.count - 8; i++) {
        emit(inst.op, [hi, imm(1)]);
        emit("rcr", [lo, imm(1)]);
      }
      return;
    }
    for (let i = 0; i < inst.count; i++) {
      emit(inst.op, [inst.op === "shl" ? lo : hi, imm(1)]);
      emit(inst.op === "shl" ? "rcl" : "rcr", [inst.op === "shl" ? hi : lo, imm(1)]);
    }
  }

  function wordCopy(dst: MirOperand, src: MirOperand): Move {
    return { dst, src, width: 2 };
  }

  function selectNearToFar(inst: Extract<LirInst, { kind: "near-to-far" }>): void {
    const lo = value(inst.dstLo), hi = value(inst.dstHi);
    moveVal(lo, inst.src, [hi]);
    move(hi, sreg(inst.seg));
  }

  function selectMulWide(inst: Extract<LirInst, { kind: "mul-wide" }>, form?: Form): void {
    const ax = reg("ax"), dx = reg("dx"), cx = reg("cx"), bx = reg("bx");
    const aLo = value(inst.leftLo), bLo = value(inst.rightLo);
    const outputs = [wordCopy(value(inst.dstLo), ax), wordCopy(value(inst.dstHi), dx)];
    if (inst.widening16) {
      if (form) illegal(form);
      const stage = bLo.kind === "imm" || overlaps(ax, bLo) || overlaps(dx, bLo);
      withClobbers(outputs, stage ? ["ax", "dx", "bx"] : ["ax", "dx"], [aLo, bLo], () => {
        if (stage) parallelMoves([wordCopy(ax, aLo), wordCopy(bx, bLo)]);
        else move(ax, aLo, [bLo]);
        emit(inst.signed ? "imul" : "mul", [stage ? bx : bLo]);
      });
      return;
    }
    const aHi = value(inst.leftHi), bHi = value(inst.rightHi);
    // F53e: the low 32 bits of 3*x are (x << 1) + x, signed or unsigned.
    if (!preservesLegacyLirEncoding(lir) &&
        (isImm(bLo, 3) && isImm(bHi, 0) || isImm(aLo, 3) && isImm(aHi, 0))) {
      const [lo, hi] = isImm(bLo, 3) && isImm(bHi, 0) ? [aLo, aHi] : [bLo, bHi];
      withClobbers(outputs, ["ax", "dx", "bx", "cx"], [lo, hi], () => {
        if (form?.value === "shift-add") {
          parallelMoves([wordCopy(ax, lo), wordCopy(dx, hi)]);
          move(cx, ax);
          move(bx, dx);
          emit("shl", [ax, imm(1)]);
          emit("rcl", [dx, imm(1)]);
          emit("add", [ax, cx]);
          emit("adc", [dx, bx]);
          return;
        }
        parallelMoves([wordCopy(bx, lo), wordCopy(cx, hi)]);
        move(ax, bx);
        move(dx, cx);
        emit("shl", [ax, imm(1)]);
        emit("rcl", [dx, imm(1)]);
        emit("add", [ax, bx]);
        emit("adc", [dx, cx]);
      });
      return;
    }
    if (form && !preservesLegacyLirEncoding(lir)) illegal(form);
    withClobbers(outputs, ["ax", "dx", "cx", "bx"], [aLo, aHi, bLo, bHi], () => {
      parallelMoves([wordCopy(bx, aLo), wordCopy(ax, aHi), wordCopy(cx, bLo), wordCopy(dx, bHi)]);
      // Only the low words of the cross products contribute modulo 2^32.
      // Unsigned MUL also gives the correct low product for signed inputs.
      emit("push", [dx]);
      emit("mul", [cx]);
      emit("pop", [dx]);
      emit("push", [ax]);
      move(ax, bx);
      emit("mul", [dx]);
      emit("pop", [dx]);
      emit("add", [ax, dx]);
      emit("push", [ax]);
      move(ax, bx);
      emit("mul", [cx]);
      emit("pop", [bx]);
      emit("add", [dx, bx]);
    });
  }

  function selectShiftPairVar(inst: Extract<LirInst, { kind: "shift-pair-var" }>): void {
    const cx = reg("cx"), cl = reg("cl");
    const dstLo = value(inst.dstLo), dstHi = value(inst.dstHi);
    const lo = value(inst.srcLo), hi = value(inst.srcHi), count = value(inst.count);
    // CX cannot hold a result word until LOOP has finished. Otherwise
    // shift the allocated destinations in place, including stack words.
    const staged = overlaps(cx, dstLo) || overlaps(cx, dstHi);
    const workLo = staged ? reg("ax") : dstLo, workHi = staged ? reg("dx") : dstHi;
    withClobbers([wordCopy(dstLo, workLo), wordCopy(dstHi, workHi)],
      staged ? ["ax", "dx", "cx"] : ["cx"], [lo, hi, count], () => {
        parallelMoves([wordCopy(workLo, lo), wordCopy(workHi, hi),
          { dst: inst.count.width === 1 ? cl : cx, src: count, width: inst.count.width }]);
        move(reg("ch"), imm(0));
        emit("and", [cl, imm(31)]);
        const loop = fresh("wide_shift"), done = fresh("wide_shift_done");
        emit("jcxz", [label(done)]);
        startBlock(loop);
        emit(inst.op, [inst.op === "shl" ? workLo : workHi, imm(1)]);
        emit(inst.op === "shl" ? "rcl" : "rcr", [inst.op === "shl" ? workHi : workLo, imm(1)]);
        emit("loop", [label(loop)]);
        startBlock(done);
      });
  }

  function selectDivmodWide(inst: Extract<LirInst, { kind: "divmod-wide" }>): void {
    const ax = reg("ax"), dx = reg("dx"), bx = reg("bx"), cx = reg("cx"), si = reg("si"), di = reg("di");
    const aLo = value(inst.leftLo), aHi = value(inst.leftHi);
    const bLo = value(inst.rightLo), bHi = value(inst.rightHi);
    const quotient = inst.op === "div";
    const resultLo = quotient ? ax : si, resultHi = quotient ? dx : di;
    const outputs = [wordCopy(value(inst.dstLo), resultLo), wordCopy(value(inst.dstHi), resultHi)];
    const negate = (lo: MirOperand, hi: MirOperand): void => {
      emit("neg", [lo]);
      emit("adc", [hi, imm(0)]);
      emit("neg", [hi]);
    };
    const magnitude = (lo: Register, hi: Register): void => {
      const done = fresh("wide_abs_done");
      emit("test", [hi, hi]);
      emit("jcc", [label(done)], undefined, "ns");
      startBlock(fresh("wide_abs_neg"));
      negate(lo, hi);
      startBlock(done);
    };
    withClobbers(outputs, ["ax", "dx", "bx", "cx", "si", "di"], [aLo, aHi, bLo, bHi], () => {
      parallelMoves([wordCopy(ax, aLo), wordCopy(dx, aHi), wordCopy(bx, bLo), wordCopy(di, bHi)]);
      if (inst.signed) {
        move(cx, dx);
        if (quotient) emit("xor", [cx, di]);
        emit("push", [cx]); // original sign of the selected result
        magnitude(ax, dx);
        magnitude(bx, di);
      }
      // Seven words are needed (two each for quotient, divisor, remainder,
      // plus the counter). Spill the divisor's high word to a temporary
      // BP-relative stack slot, after all original frame inputs are read.
      emit("push", [di]);
      emit("push", [reg("bp")]);
      move(reg("bp"), reg("sp"));
      const divisorHi: MirMemOperand = { kind: "mem", base: "bp", disp: 2, width: 2 };
      const sign: MirMemOperand = { ...divisorHi, disp: 4 };
      emit("xor", [si, si]);
      emit("xor", [di, di]);
      move(cx, imm(32));
      const loop = fresh("wide_div"), lowCmp = fresh("wide_div_cmp_lo");
      const subtract = fresh("wide_div_sub"), skip = fresh("wide_div_next");
      startBlock(loop);
      // Bring down one dividend bit; AX:DX gradually becomes the quotient.
      emit("shl", [ax, imm(1)]);
      emit("rcl", [dx, imm(1)]);
      emit("rcl", [si, imm(1)]);
      emit("rcl", [di, imm(1)]);
      emit("cmp", [di, divisorHi]);
      emit("jcc", [label(skip)], undefined, "b");
      startBlock(fresh("wide_div_cmp_hi"));
      emit("jcc", [label(subtract)], undefined, "a");
      startBlock(lowCmp);
      emit("cmp", [si, bx]);
      emit("jcc", [label(skip)], undefined, "b");
      startBlock(subtract);
      emit("sub", [si, bx]);
      emit("sbb", [di, divisorHi]);
      emit("inc", [ax]); // low quotient bit was zero after the shift
      startBlock(skip);
      emit("loop", [label(loop)]);
      startBlock(fresh("wide_div_done"));
      if (inst.signed) {
        const done = fresh("wide_div_sign_done");
        emit("cmp", [sign, imm(0)]);
        emit("jcc", [label(done)], undefined, "ge");
        startBlock(fresh("wide_div_sign_neg"));
        negate(resultLo, resultHi);
        startBlock(done);
      }
      emit("pop", [reg("bp")]);
      emit("add", [reg("sp"), imm(inst.signed ? 4 : 2)]);
    });
  }

  function selectSignPair(inst: Extract<LirInst, { kind: "sext16to32" }>): void {
    const src = value(inst.src);
    withClobbers([
      { dst: value(inst.dstLo), src: reg("ax"), width: 2 },
      { dst: value(inst.dstHi), src: reg("dx"), width: 2 },
    ], ["ax", "dx"], [src], () => {
      move(reg("ax"), src);
      emit("cwd");
    });
  }

  function selectExtend(inst: Extract<LirInst, { kind: "extend" }>, form?: Form): void {
    const dst = value(inst.dst), src = value(inst.src);
    if (inst.mode === "trunc") {
      if (form) illegal(form);
      lowByte(src, [dst], low => move(dst, low));
    } else if (inst.mode === "sext") {
      if (form) illegal(form);
      implicit(dst, reg("ax"), ["ax"], [src], () => {
        move(reg("al"), src); emit("cbw");
      });
    } else {
      if (form) requireForm(form.value === "xor-zero" || form.value === "sub-zero" || form.value === "mov-zero" || form.value === "reuse-zero", form);
      const low = dst.kind === "reg16" ? REG16_LOW8[dst.reg] : undefined;
      if (low) {
        const high = (low[0] + "h") as Reg8;
        move(reg(low), src);
        if (form?.value === "mov-zero") emit("mov", [reg(high), imm(0)]);
        else {
          emit(form?.value === "xor-zero" ? "xor" : form?.value === "sub-zero" ? "sub" : defaultRegDir === "r" ? "sub" : "xor", [reg(high), reg(high)],
            form?.value === "sub-zero" && !preservesLegacyLirEncoding(lir) ? {dir:"r"} : undefined);
          if (form?.value === "reuse-zero") forcedZeroHighElide.set(insts.at(-1)!, form);
          else if (!form && !preservesLegacyLirEncoding(lir)) elidableZextHighZeros.add(insts.at(-1)!);
        }
      } else {
        if (form?.value === "reuse-zero") illegal(form);
        implicit(dst, reg("ax"), ["ax"], [src], () => {
          move(reg("al"), src);
          if (form?.value === "sub-zero" && !preservesLegacyLirEncoding(lir)) emit("sub", [reg("ah"), reg("ah")], {dir:"r"});
          else emit("mov", [reg("ah"), imm(0)]);
        });
      }
    }
  }

  function indirect(addr: MirOperand, data: MirOperand, width: 1 | 2, disp: number, load: boolean): void {
    const access = (base: NonNullable<MirMemOperand["base"]>): void => {
      const mem: MirMemOperand = { kind: "mem", width, base, disp };
      if (load) move(data, mem);
      else move(mem, data);
    };
    if (addr.kind === "reg16" && (addr.reg === "bx" || addr.reg === "si" || addr.reg === "di")) {
      access(addr.reg);
    } else if (load && data.kind === "reg8" && data.reg === "bl" &&
        !protectedLanes().has("bh") && !intersects(lanesOfReg("bx"), reservedScratch)) {
      // The effective address is consumed before the byte is written.
      // Reuse BX for a dying base and its BL result when the high lane is free.
      move(reg("bx"), addr);
      access("bx");
    } else {
      scratch(2, [addr, data], tmp => {
        move(tmp, addr);
        access(tmp.reg as NonNullable<MirMemOperand["base"]>);
      }, BASE_REGS);
    }
  }

  function loadEs(segment: MirOperand, excluded: readonly MirOperand[] = []): void {
    if (segment.kind === "sreg") {
      if (segment.reg !== "es") {
        emit("push", [segment]);
        emit("pop", [sreg("es")]);
      }
    } else if (segment.kind === "imm") {
      scratch(2, excluded, tmp => {
        move(tmp, segment);
        move(sreg("es"), tmp);
      });
    } else move(sreg("es"), segment);
    esDefined = true;
  }

  // The segment of a split local assigned once in the entry block is the
  // same value across all subsequent control edges. It cannot be aliased
  // through a local address. Calls still invalidate the ES register itself.
  const stableSegments = new Set<number>();
  const taken = addressTakenVars(lir);
  const hasOpaqueMemory = [...lir.blocks.values()].some(b => b.insts.some(i =>
    i.kind === "intrinsic" && !(i.name === "dos_set_es" || i.name === "dos_get_es" ||
      (!preservesLegacyLirEncoding(lir) && ["dos_get_ss", "dos_get_ds", "dos_get_cs", "dos_set_ds", "dos_lds_ds", "dos_ds_load8", "dos_ds_load16"].includes(i.name)) ||
      i.name.startsWith("dos_es_load") || i.name.startsWith("dos_es_store") ||
      i.name === "dos_make_far_ptr" || i.name === "casm_make32" ||
      i.name === "dos_alloc_paragraphs" || i.name === "dos_free_block" ||
      i.name === "dos_resize_block" || i.name === "dos_query_max_conventional_bytes")));
  const privateWord = (v:LirVal, op:MirOperand):boolean => {
    if (op.kind !== "mem") return true;
    if (hasOpaqueMemory || op.base !== "bp" || op.index || v.kind !== "var") return false;
    const owner = [...(lir.wideVars ?? [])].find(([,p])=>p.loVarId===v.varId||p.hiVarId===v.varId)?.[0] ?? v.varId;
    return !taken.has(owner) && !taken.has(v.varId);
  };
  const entryId = lir.blockOrder[0];
  const entryIsTarget = [...lir.blocks.values()].some(({ term }) =>
    term.kind === "jump" ? term.target === entryId :
    term.kind === "branch-cmp" || term.kind === "branch-test" ? term.trueTarget === entryId || term.falseTarget === entryId :
    term.kind === "switch-table" ? term.defaultTarget === entryId || term.caseTargets.includes(entryId) : false);
  if (!entryIsTarget) for (const [id, pair] of lir.wideVars ?? []) {
    const lo = alloc.varLocs.get(pair.loVarId), hi = alloc.varLocs.get(pair.hiVarId);
    if (lo?.kind !== "reg16" || !["si", "di"].includes(lo.reg) || hi?.kind !== "stack" ||
        taken.has(id) || taken.has(pair.loVarId) || taken.has(pair.hiVarId)) continue;
    const definitions = [...lir.blocks.values()].flatMap(block => block.insts.flatMap(inst =>
      instEffects(inst).defs.some(d => d.kind === "var" && d.varId === pair.hiVarId) ? [block.id] : []));
    if (definitions.length === 1 && definitions[0] === entryId) stableSegments.add(pair.hiVarId);
  }
  // The LIR identity denotes the segment value/version, not its allocation.
  const segmentKey = (identity: string) => ({
    identity: (() => {
      const match = /^var:(\d+):b\d+:v\d+$/.exec(identity);
      return match && stableSegments.has(Number(match[1])) ? `entry-segment:${match[1]}` : identity;
    })(), dependencies: { registers: [], readsShared: false, readsPrivateFrame: false },
  });

  function selectFar(inst: Extract<LirInst, { kind: "load-far" | "store-far" }>,
                     foldedRead?: (mem: MirMemOperand) => void,
                     pointerPair?: {off:MirMemOperand; seg:MirMemOperand; privateFrame?: boolean},
                     foldedInputs: readonly MirOperand[] = [],
                     indexReg?: "si" | "di"): void {
    const previousDefined = esDefined;
    const previousProof = currentEs;
    const preserveExplicit = explicitEsLive && previousDefined;
    if (preserveExplicit) emit("push", [sreg("es")]);
    selectFarInstruction(inst, foldedRead, pointerPair, foldedInputs, indexReg);
    if (explicitEsLive) {
      if (preserveExplicit) emit("pop", [sreg("es")]);
      // Loading a temporary selector after an opaque call does not make
      // the program's explicit ES value defined again.
      esDefined = previousDefined;
      currentEs = previousProof;
      farBaseCache = undefined;
    }
  }

  function selectFarInstruction(inst: Extract<LirInst, { kind: "load-far" | "store-far" }>,
                     foldedRead?: (mem: MirMemOperand) => void,
                     pointerPair?: {off:MirMemOperand; seg:MirMemOperand; privateFrame?: boolean},
                     foldedInputs: readonly MirOperand[] = [],
                     indexReg?: "si" | "di"): void {
    const off = pointerPair?.off ?? value(inst.off), seg = pointerPair?.seg ?? value(inst.seg);
    const load = inst.kind === "load-far";
    const data = value(load ? inst.dst : inst.src);
    const dataInputs = foldedRead && !preservesLegacyLirEncoding(lir) ? [] : [data];
    const baseAllowed = (base: MirOperand) => !foldedInputs.some(input => overlaps(base, input));
    const hint = (inst.hintNodeId === undefined ? undefined
      : hints.consumeWithSpan("select", inst.hintNodeId, "seg"))
      ?? hints.consumeWithSpan("select", inst.origin.nodeId, "seg");
    const key = segmentKey(inst.segKeyId);
    const globalPair = !!pointerPair && off.kind === "mem" && !off.base && !off.index;
    const sameCachedPair = farBaseCache && same(farBaseCache.off,off) && same(farBaseCache.seg,seg) &&
      (farBaseCache.key === key.identity || globalPair && farBaseCache.globalPair ||
       !preservesLegacyLirEncoding(lir) && farBaseCache.privateFrame);
    // Two distinct nonvolatile reloads of the same global or private frame pair
    // are equivalent while the physical slot/cache proof survives.
    const proven = currentEs.kind === "holds" && sameSegmentKey(currentEs.key, key) ||
      (globalPair || !preservesLegacyLirEncoding(lir) && !!farBaseCache?.privateFrame) && !!sameCachedPair;
    if (hint?.value === "reuse" && !proven) {
      failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE",
        message: "ES is not proven to hold this far pointer's segment", span: hint.span,
        nodeId: inst.hintNodeId ?? inst.origin.nodeId, alternatives: ["reload"] });
    }
    const reload = hint?.value === "reload" || hint?.value === "es" || !proven;
    const contiguousPair = off.kind === "mem" && seg.kind === "mem" &&
      off.base === seg.base && (off.base === "bp" || off.base === undefined && off.disp >= 0 && off.disp <= 65532) &&
      !off.index && !seg.index && off.seg === seg.seg && off.width === 2 && seg.width === 2 && seg.disp === off.disp + 2;
    const contiguous = reload && contiguousPair;
    if (hint?.value === "ds") {
      if (!contiguousPair) failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",
        message:"seg=ds requires a contiguous far pointer slot",span:hint.span,nodeId:inst.origin.nodeId});
      const pair = off as MirMemOperand;
      const scoped = (base: Register): void => {
        const memory: MirMemOperand = {kind:"mem",width:inst.width,base:base.reg as "bx"|"si"|"di",disp:inst.disp};
        const one = (operand:MirOperand): void => {
          emit("push",[sreg("ds")]);
          emit("lds",[base,pair]);
          if (foldedRead) foldedRead(memory);
          else if (load) move(operand,memory);
          else move(memory,operand);
          emit("pop",[sreg("ds")]);
        };
        // DS-relative or BP-relative data operands must not be accessed
        // while DS is borrowed. Stage them before/after the exact scope.
        if (!foldedRead && data.kind === "mem")
          scratch(inst.width,[base,pair,data],tmp=>{
            if (!load) move(tmp,data);
            one(tmp);
            if (load) move(data,tmp);
          });
        else one(data);
      };
      const allocatedOff = value(inst.off);
      if (pointerPair && allocatedOff.kind === "reg16" &&
          BASE_REGS.some(r=>r===allocatedOff.reg) && (load || !overlaps(allocatedOff,data)) &&
          (preservesLegacyLirEncoding(lir) || baseAllowed(allocatedOff))) scoped(allocatedOff);
      else scratch(2,[off,seg,data,...foldedInputs],scoped,BASE_REGS);
      // The independently checked scope restores DS and never writes ES.
      return;
    }
    const cached = (reuseFarBase || hint?.value === "reuse") && !reload && sameCachedPair ? farBaseCache!.base : undefined;
    const access = (base: Register, resident = false): void => {
      if (contiguous) {
        const prevSubZero = !preservesLegacyLirEncoding(lir) && defaultRegDir === "r" &&
          !foldedRead && !load && data.kind === "reg16" && !overlaps(base, data) &&
          insts.length > 0 && insts[insts.length - 1].op === "sub" &&
          same(insts[insts.length - 1].operands[0], data) && same(insts[insts.length - 1].operands[1], data);
        const savedSub = prevSubZero ? insts.pop() : undefined;
        emit("les", [base, off]);
        if (savedSub) insts.push(savedSub);
        esDefined = true;
      } else {
        // A pinned SI/DI offset may have just been copied from its frame
        // pair (including an incoming parameter copy in the prologue).
        // Replace that adjacent copy and segment reload with a single LES.
        const prev = insts.at(-1), low = prev?.operands[1];
        if (!preservesLegacyLirEncoding(lir) && reload && resident &&
            (base.reg === "si" || base.reg === "di") && prev?.op === "mov" &&
            same(prev.operands[0], base) && low?.kind === "mem" &&
            seg.kind === "mem" && low.base === "bp" && seg.base === "bp" &&
            !low.index && !seg.index && low.seg === seg.seg &&
            low.width === 2 && seg.width === 2 && seg.disp === low.disp + 2 &&
            !prev.encoding && ![prev.origin?.nodeId].some(n => n !== undefined &&
              hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"))) {
          insts.pop();
          emit("les", [base, low]);
          esDefined = true;
        } else {
          if (reload) loadEs(seg, [off, ...dataInputs, base, ...foldedInputs]);
          if (!resident) move(base, off);
        }
      }
      currentEs = holdsEs(key);
      if (base.kind === "reg16") farBaseCache = {base,off,seg,key:key.identity,globalPair,
        privateFrame: pointerPair ? Boolean(pointerPair.privateFrame) : privateWord(inst.off,off) && privateWord(inst.seg,seg)};
      const mem: MirMemOperand = { kind: "mem", width: inst.width, seg: "es",
        base: base.reg as NonNullable<MirMemOperand["base"]>, ...(indexReg ? { index: indexReg } : {}), disp: inst.disp };
      if (foldedRead) foldedRead(mem);
      else if (load) {
        move(data, mem);
        if (!preservesLegacyLirEncoding(lir) && overlaps(data, base)) farBaseCache = undefined;
      } else move(mem, data);
    };
    const allocatedOff = value(inst.off);
    const basePool = indexReg ? (["bx"] as const) : BASE_REGS;
    if (cached && (!indexReg || cached.reg === "bx") && baseAllowed(cached)) access(cached,true);
    else if (!indexReg && pointerPair && allocatedOff.kind === "reg16" && BASE_REGS.some(r=>r===allocatedOff.reg) &&
        (load || !overlaps(allocatedOff,data)) && baseAllowed(allocatedOff)) access(allocatedOff);
    else if (!indexReg && off.kind === "reg16" && BASE_REGS.some(r => r === off.reg) && baseAllowed(off)) access(off, true);
    else if (!preservesLegacyLirEncoding(lir) && load && !foldedRead && inst.width === 1 &&
        !indexReg && data.kind === "reg8" && parentReg16(data.reg) === "bx" &&
        !lanesOfReg("bx").some(l => reservedScratch.has(l) || l !== data.reg && live.has(l)) &&
        !overlaps(reg("bx"), seg) && baseAllowed(reg("bx"))) access(reg("bx"));
    else if (!preservesLegacyLirEncoding(lir) && load && !foldedRead && inst.width === 2 &&
        !indexReg && same(data, reg("bx")) && !overlaps(data, seg) && baseAllowed(data) &&
        !lanesOfReg("bx").some(l => reservedScratch.has(l))) {
      // Loading into BX destroys any resident offset proof.
      access(reg("bx"));
      farBaseCache = undefined;
    } else if (!preservesLegacyLirEncoding(lir) && load && !foldedRead && inst.width === 2 && !indexReg &&
        data.kind === "reg16" && (data.reg === "si" || data.reg === "di") &&
        !overlaps(data, seg) && !overlaps(data, off) && baseAllowed(data) &&
        !lanesOfReg(data.reg).some(l => reservedScratch.has(l)) &&
        lanesOfReg("bx").some(l => live.has(l) || reservedScratch.has(l))) {
      // F51g: a word load pinned to SI/DI uses its own destination as the
      // LES base rather than borrowing a live BX (`les si, [p]; mov si, [es:si+d]`).
      access(data);
      farBaseCache = undefined;
    } else scratch(2, [off, seg, ...dataInputs, ...(indexReg ? [reg(indexReg)] : []), ...foldedInputs], base => access(base), basePool);
  }

  // Preserve ES when it has a proven definition; after a call the verifier
  // considers ES undefined, and the ABI does not require preserving it.
  function withEs(segment: MirOperand, inputs: readonly MirOperand[], operation: () => void): void {
    const previous = currentEs;
    const save = esDefined;
    if (save) emit("push", [sreg("es")]);
    loadEs(segment, inputs);
    operation();
    if (save) emit("pop", [sreg("es")]);
    currentEs = save ? previous : UNKNOWN_ES;
    if (explicitEsObserved) esDefined = save;
  }

  function selectIntrinsic(inst: Extract<LirInst, { kind: "intrinsic" }>, form?: Form, directEsMemory?: MirMemOperand): void {
    const args = inst.args.map(value);
    const dst = inst.dst && value(inst.dst);
    const dstHi = inst.dstHi && value(inst.dstHi);
    const al = reg("al"), ax = reg("ax"), dx = reg("dx");
    const si = reg("si"), di = reg("di"), cx = reg("cx");
    const copy = (d: MirOperand, src: MirOperand): Move => ({ dst: d, src, width: widthOf(d) });
    const result = (src: Register): Move[] => dst ? [copy(dst, src)] : [];
    const byteResult = dst && widthOf(dst) === 2 ? ax : al;
    const finishByte = (): void => {
      if (byteResult === ax) move(reg("ah"), imm(0));
    };
    const typed = (op: MirOpcode, intrinsic: NonNullable<MirInst["typedIntrinsic"]>, operands: readonly MirOperand[] = [], encoding?: MirEncoding, abiClearDf?: boolean): void => {
      emit(op, operands, encoding);
      insts[insts.length - 1] = {...insts.at(-1)!, typedIntrinsic: intrinsic, ...(abiClearDf ? { abiClearDf: true } : {})};
    };
    const requireEs = (): void => {
      if (!esDefined) failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
    };
    const isBulkStringIntrinsic = inst.name === "casm_memcpy_bytes" || inst.name === "casm_memcpy_words" ||
      inst.name === "casm_memset_bytes" || inst.name === "casm_memset_words";
    const isNoCldStringIntrinsic = isBulkStringIntrinsic ||
      inst.name === "casm_lodsb" || inst.name === "casm_lodsb8" ||
      inst.name === "casm_stosb" || inst.name === "casm_stosw" ||
      inst.name === "casm_outsb" || inst.name === "casm_rep_outsb" || inst.name === "casm_insb";
    if (form && inst.name !== "dos_cs_load8" && inst.name !== "dos_cs_load16" &&
        !["dos_es_load8", "dos_es_load16", "dos_es_store8", "dos_es_store16",
          "dos_ss_load8", "dos_ss_load16", "dos_ss_store8", "dos_ss_store16"].includes(inst.name) &&
        !(isNoCldStringIntrinsic && form.value === "no-cld") &&
        !(!preservesLegacyLirEncoding(lir) && inst.name === "casm_memcpy_words" && (form.value === "unroll" || form.value === "unroll-no-cld"))) illegal(form);
    const noCld = form?.value === "no-cld";
    switch (inst.name) {
      case "casm_shr_round8": {
        if (preservesLegacyLirEncoding(lir))
          failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "casm_shr_round8 requires modern LIR", span: origin?.span });
        const count = args[1];
        if (count.kind === "imm" && (count.value < 1 || count.value > 8))
          failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "casm_shr_round8 count must be in 1..8", span: origin?.span });
        // Reuse the ordinary variable-shift clobber handling. Its POP/MOV
        // result transfer preserves the carry for ADC.
        const start = insts.length;
        selectShift({ kind: "shift", op: "shr", dst: inst.dst!, value: inst.args[0], count: inst.args[1], origin: inst.origin });
        const shiftIndex = insts.findIndex((mi, i) => i >= start && mi.op === "shr");
        if (shiftIndex < 0) throw new Error("missing rounded byte shift");
        insts[shiftIndex] = { ...insts[shiftIndex], typedIntrinsic: "shr-round8" };
        emit("adc", [dst!, imm(0)]);
        return;
      }
      case "dos_clear_direction_flag": emit("cld"); return;
      case "dos_set_direction_flag": typed("std", "std"); return;
      case "casm_repne_scasb": {
        requireEs();
        withClobbers([copy(dst!,di),copy(dstHi!,cx)], ["di","cx","ax"], args, () => {
          lowByte(args[2], [di,cx,ax,...args], needle => {
            parallelMoves([copy(di,args[0]),copy(cx,args[1]),copy(al,needle)]);
          });
          typed("scasb","repne-scasb",[],{rep:"repne"});
        });
        return;
      }
      case "casm_lodsb": {
        withClobbers([copy(dst!,ax),copy(dstHi!,si)], ["si","ax"], args, () => {
          move(si,args[0]);
          typed("lodsb","lodsb",[],undefined,noCld);
          move(reg("ah"),imm(0));
        });
        return;
      }
      case "casm_lodsb8": {
        if (same(dst!, ax) && same(dstHi!, si)) {
          move(si, args[0]);
          typed("lodsb", "lodsb", [], undefined, noCld);
        } else {
          withClobbers([copy(dst!, ax), copy(dstHi!, si)], ["si", "ax"], args, () => {
            move(si, args[0]);
            typed("lodsb", "lodsb", [], undefined, noCld);
          });
        }
        return;
      }
      case "casm_stosb": case "casm_stosw": {
        requireEs();
        const byte = inst.name === "casm_stosb";
        const axResident = same(args[1], byte ? al : ax);
        const clobbered: Reg16[] = axResident ? ["di"] : ["di", "ax"];
        withClobbers(result(di), clobbered, args, () => {
          const setup = (payload:MirOperand) => parallelMoves([copy(di,args[0]),copy(byte ? al : ax,payload)]);
          if (byte) lowByte(args[1], [di,ax,...args], setup); else setup(args[1]);
          if (byte) typed("stosb","stosb",[],undefined,noCld); else typed("stosw","stosw",[],undefined,noCld);
        });
        // The explicit ES selector can designate memory aliased with frame slots.
        farBaseCache = undefined;
        prologueStackCopies.clear();
        return;
      }
      case "casm_outsb": {
        const dxResident = same(args[0], dx);
        withClobbers(result(si), dxResident ? ["si"] : ["si", "dx"], args, () => {
          parallelMoves([copy(dx, args[0]), copy(si, args[1])]);
          typed("outsb", "outsb", [], undefined, noCld);
        });
        return;
      }
      case "casm_rep_outsb": {
        const dxResident = same(args[0], dx);
        withClobbers(result(si), dxResident ? ["si", "cx"] : ["si", "dx", "cx"], args, () => {
          parallelMoves([copy(dx, args[0]), copy(si, args[1]), copy(cx, args[2])]);
          typed("outsb", "rep-outsb", [], { rep: "rep" }, noCld);
        });
        return;
      }
      case "casm_insb": {
        requireEs();
        const dxResident = same(args[0], dx);
        withClobbers(result(di), dxResident ? ["di"] : ["di", "dx"], args, () => {
          parallelMoves([copy(dx, args[0]), copy(di, args[1])]);
          typed("insb", "insb", [], undefined, noCld);
        });
        farBaseCache = undefined;
        prologueStackCopies.clear();
        return;
      }
      case "casm_make16": {
        const [hi, lo] = args;
        if (hi.kind === "reg8" && lo.kind === "reg8" &&
            hi.reg[1] === "h" && lo.reg[1] === "l" && hi.reg[0] === lo.reg[0]) {
          const parent = reg((lo.reg[0] + "x") as Reg16);
          move(dst!, parent);
        } else if (dst!.kind === "reg16" && REG16_LOW8[dst!.reg]) {
          const loReg = reg(REG16_LOW8[dst!.reg]!);
          const hiReg = reg((dst!.reg[0] + "h") as Reg8);
          parallelMoves([copy(hiReg, hi), copy(loReg, lo)]);
        } else {
          scratch(2, [hi, lo, dst!], tmp => {
            const loReg = reg(REG16_LOW8[tmp.reg]!);
            const hiReg = reg((tmp.reg[0] + "h") as Reg8);
            parallelMoves([copy(hiReg, hi), copy(loReg, lo)]);
            move(dst!, tmp);
          }, ["ax", "bx", "cx", "dx"]);
        }
        return;
      }
      case "casm_adc16": case "casm_sbb16": case "casm_rcl16": case "casm_rcr16": {
        const op = inst.name.slice(5,8) as "adc"|"sbb"|"rcl"|"rcr";
        const rotate = op === "rcl" || op === "rcr";
        const carry = args[rotate ? 1 : 2];
        withClobbers(result(ax), rotate ? ["ax","dx"]:["ax","dx","cx"], args, () => {
          parallelMoves([copy(ax,args[0]),copy(dx,carry),...(rotate?[]:[copy(cx,args[1])])]);
          emit("shr",[dx,imm(1)]);
          typed(op,`${op}16`,[ax,rotate ? imm(1) : cx]);
        });
        return;
      }
      case "casm_xchg16": {
        const [ptr,val] = args;
        const exchange = (base:Register): void => {
          const mem:MirMemOperand = {kind:"mem",width:2,base:base.reg as "bx"|"si"|"di",disp:0};
          scratch(2,[base,val,dst!],work=>{
            move(work,val);
            typed("xchg","xchg16",[mem,work]);
            move(dst!,work);
          });
        };
        if (ptr.kind === "reg16" && BASE_REGS.some(r=>r===ptr.reg)) exchange(ptr);
        else scratch(2,[...args,dst!],base=>{move(base,ptr);exchange(base);},BASE_REGS);
        return;
      }
      case "dos_int86_ax":
      case "dos_int_ax": {
        const [vector,...inputs] = args;
        const axOnly = inst.name === "dos_int_ax";
        const services = new Map<number, NonNullable<MirInst["dosService"]>>(axOnly
          ? [[0x21,"int21-ax"],[0x10,"int10-ax"],[0x16,"int16-ax"],[0x1a,"int1a-ax"],[0x33,"int33-ax"]]
          : [[0x21,"int21"],[0x10,"int10"],[0x16,"int16"],[0x1a,"int1a"],[0x33,"int33"]]);
        const service = vector.kind === "imm" ? services.get(vector.value) : undefined;
        if (!service) failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"DOS/BIOS vector must be a supported immediate",span:origin?.span});
        withClobbers(result(ax),["ax","bx","cx","dx"],inputs,()=>{
          const targetRegs = axOnly ? [ax] : [ax,reg("bx"),cx,dx];
          parallelMoves(targetRegs.map((r,i)=>copy(r,inputs[i])));
          emit("int",[vector],undefined,undefined,service);
          currentEs = UNKNOWN_ES;
          esDefined = false;
        });
        return;
      }
      case "dos_get_version": {
        // The only supported DOS service is AH=30h. AX is the typed
        // result; no caller may observe undocumented register/flag outputs.
        withClobbers(result(ax), ["ax","bx","cx","dx"], [], () => {
          emit("mov", [reg("ah"), imm(0x30)]);
          emit("int", [imm(0x21)], undefined, undefined, "get-version");
          currentEs = UNKNOWN_ES;
          esDefined = false;
        });
        return;
      }
      case "dos_alloc_paragraphs": {
        const paragraphs = args[0];
        withClobbers(result(ax), ["ax", "bx", "cx", "dx"], [paragraphs], () => {
          move(reg("bx"), paragraphs);
          emit("mov", [reg("ah"), imm(0x48)]);
          emit("int", [imm(0x21)], undefined, undefined, "alloc-paragraphs");
          const ok = fresh("dos_alloc_ok");
          emit("jcc", [label(ok)], undefined, "ae");
          emit("xor", [ax, ax]);
          startBlock(ok);
          currentEs = UNKNOWN_ES;
          esDefined = false;
        });
        return;
      }
      case "dos_free_block": {
        const [off, seg] = args;
        const contiguous = off.kind === "mem" && seg.kind === "mem" && !off.index && !seg.index &&
          off.base === seg.base && off.seg === seg.seg && seg.disp === off.disp + 2;
        withClobbers(result(ax), ["ax", "bx", "cx", "dx"], [off, seg], () => {
          if (contiguous) emit("les", [ax, off]);
          else loadEs(seg);
          emit("mov", [reg("ah"), imm(0x49)]);
          emit("int", [imm(0x21)], undefined, undefined, "free-block");
          emit("rcr", [reg("al"), imm(1)]);
          emit("cbw");
          emit("mov", [reg("al"), reg("ah")], { dir: "r" });
          currentEs = UNKNOWN_ES;
          esDefined = false;
          farBaseCache = undefined;
        });
        return;
      }
      case "dos_resize_block": {
        const [off, seg, paragraphs] = args;
        const contiguous = off.kind === "mem" && seg.kind === "mem" && !off.index && !seg.index &&
          off.base === seg.base && off.seg === seg.seg && seg.disp === off.disp + 2;
        const resultUsed = inst.dst !== undefined && (inst.dst.kind !== "vreg" || (uses.get(inst.dst.id) ?? 0) > 0);
        if (!resultUsed) {
          const lesReg: Reg16 = !live.has("di") ? "di" : "bx";
          const clobbers: Reg16[] = lesReg === "di" ? ["ax", "bx", "cx", "dx", "di"] : ["ax", "bx", "cx", "dx"];
          withClobbers([], clobbers, [off, seg, paragraphs], () => {
            emit("mov", [reg("ah"), imm(0x4a)]);
            if (contiguous) emit("les", [reg(lesReg), off]);
            else loadEs(seg);
            move(reg("bx"), paragraphs);
            emit("int", [imm(0x21)], undefined, undefined, "resize-block");
            currentEs = UNKNOWN_ES;
            esDefined = false;
            farBaseCache = undefined;
          });
        } else {
          withClobbers(result(ax), ["ax", "bx", "cx", "dx"], [off, seg, paragraphs], () => {
            if (contiguous) emit("les", [reg("bx"), off]);
            else loadEs(seg);
            move(reg("bx"), paragraphs);
            emit("mov", [reg("ah"), imm(0x4a)]);
            emit("int", [imm(0x21)], undefined, undefined, "resize-block");
            emit("rcr", [reg("al"), imm(1)]);
            emit("cbw");
            emit("mov", [reg("al"), reg("ah")], { dir: "r" });
            currentEs = UNKNOWN_ES;
            esDefined = false;
            farBaseCache = undefined;
          });
        }
        return;
      }
      case "dos_query_max_conventional_bytes": {
        const loDst = dst;
        const hiDst = inst.dstHi ? value(inst.dstHi) : undefined;
        const outMoves: Move[] = [];
        if (loDst) outMoves.push(copy(loDst, ax));
        if (hiDst) outMoves.push(copy(hiDst, dx));
        withClobbers(outMoves, ["ax", "bx", "cx", "dx"], [], () => {
          emit("mov", [reg("ah"), imm(0x48)]);
          emit("mov", [reg("bx"), imm(-1)]);
          emit("int", [imm(0x21)], undefined, undefined, "query-max-paragraphs");
          emit("xor", [reg("dh"), reg("dh")], { dir: "r" });
          emit("mov", [reg("dl"), reg("bh")], { dir: "r" });
          emit("shl", [dx, imm(4)]);
          emit("mov", [reg("dl"), reg("dh")], { dir: "r" });
          emit("xor", [reg("dh"), reg("dh")], { dir: "r" });
          emit("mov", [ax, reg("bx")], { dir: "r" });
          emit("shl", [ax, imm(4)]);
          currentEs = UNKNOWN_ES;
          esDefined = false;
          farBaseCache = undefined;
        });
        return;
      }
      case "dos_cs_load8": case "dos_cs_load16": {
        const width = inst.name === "dos_cs_load8" ? 1 : 2, off = args[0];
        if (!dst) throw new Error("missing typed CS read result");
        if (off.kind === "imm") {
          if (form) requireForm(form.value === "moffs" && dst.kind === (width === 1 ? "reg8" : "reg16") &&
            dst.reg === (width === 1 ? "al" : "ax"), form);
          if (off.value < 0 || off.value + width > 65536)
            failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"CS read extends outside its segment",span:origin?.span});
          move(dst, {kind:"mem",width,seg:"cs",disp:off.value});
        } else {
          if (form) illegal(form);
          const access = (base: Register):void => move(dst, {kind:"mem",width,seg:"cs",base:base.reg as "bx"|"si"|"di",disp:0});
          if (off.kind === "reg16" && BASE_REGS.some(r=>r===off.reg)) access(off);
          else scratch(2,[off,dst],base=>{move(base,off);access(base);},BASE_REGS);
        }
        return;
      }
      case "dos_get_ds": case "dos_get_ss": case "dos_get_es": case "dos_get_cs": {
        if (!dst) throw new Error("missing typed segment register result");
        const segment = inst.name.slice(-2) as SegReg;
        if (segment === "es" && !esDefined)
          failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
        move(dst, sreg(segment));
        return;
      }
      case "dos_set_es": {
        loadEs(args[0]);
        // Explicit selector assignment does not establish the identity of any
        // typed far pointer; discard both semantic and physical cache proofs.
        currentEs = UNKNOWN_ES;
        explicitEsLive = explicitEsObserved;
        farBaseCache = undefined;
        return;
      }
      case "dos_set_ds": {
        const src = args[0];
        if (src.kind === "imm") {
          scratch(2, [], tmp => { move(tmp, src); emit("mov", [sreg("ds"), tmp]); });
        } else {
          emit("mov", [sreg("ds"), src]);
        }
        farBaseCache = undefined;
        prologueStackCopies.clear();
        return;
      }
      case "dos_push_ds": {
        emit("push", [sreg("ds")]);
        return;
      }
      case "dos_pop_ds": {
        emit("pop", [sreg("ds")]);
        farBaseCache = undefined;
        prologueStackCopies.clear();
        return;
      }
      case "dos_ds_from_es": {
        requireEs();
        emit("push", [sreg("es")]);
        emit("pop", [sreg("ds")]);
        farBaseCache = undefined;
        prologueStackCopies.clear();
        return;
      }
      case "dos_lds_ptr": {
        const [off, seg] = args;
        const contiguous = off.kind === "mem" && seg.kind === "mem" &&
          off.base === seg.base && (off.base === "bp" || (off.base === undefined && off.disp >= 0 && off.disp <= 65532)) &&
          !off.index && !seg.index && off.seg === seg.seg && off.width === 2 && seg.width === 2 && seg.disp === off.disp + 2;
        if (!contiguous)
          failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "dos_lds_ptr requires a contiguous far-pointer slot", span: origin?.span });
        const emitLds = (r: Register) => {
          emit("lds", [r, off]);
          farBaseCache = undefined;
          prologueStackCopies.clear();
        };
        if (dst!.kind === "reg16") emitLds(dst!);
        else scratch(2, [off, dst!], r => { emitLds(r); move(dst!, r); }, BASE_REGS);
        return;
      }
      case "dos_lds_es": case "dos_lds_ds": {
        const isEs = inst.name === "dos_lds_es";
        if (isEs) requireEs();
        const off = args[0];
        const emitLds = (mem: MirMemOperand) => {
          const m: MirMemOperand = { ...mem, width: 2, seg: isEs ? "es" : undefined };
          if (dst!.kind === "reg16") {
            emit("lds", [dst!, m]);
          } else {
            scratch(2, [m, dst!], r => { emit("lds", [r, m]); move(dst!, r); }, BASE_REGS);
          }
          farBaseCache = undefined;
          prologueStackCopies.clear();
        };
        if (directEsMemory) {
          emitLds(directEsMemory);
        } else if (off.kind === "reg16" && BASE_REGS.some(r => r === off.reg)) {
          emitLds({ kind: "mem", width: 2, base: off.reg as "bx" | "si" | "di", disp: 0 });
        } else if (off.kind === "imm") {
          emitLds({ kind: "mem", width: 2, disp: off.value & 65535 });
        } else {
          scratch(2, [off, dst!], base => {
            move(base, off);
            emitLds({ kind: "mem", width: 2, base: base.reg as "bx" | "si" | "di", disp: 0 });
          }, BASE_REGS);
        }
        return;
      }
      case "dos_stack_push16": {
        emit("push", [args[0]], !preservesLegacyLirEncoding(lir) && args[0].kind === "imm" &&
          defaultRegDir === "r" && args[0].value >= -128 && args[0].value <= 127 ? {immWidth:1} : undefined);
        return;
      }
      case "dos_stack_pop16": {
        if (dst!.kind === "reg16" || dst!.kind === "mem") emit("pop", [dst!]);
        else scratch(2, [dst!], tmp => { emit("pop", [tmp]); move(dst!, tmp); });
        return;
      }
      case "casm_xchg_al_ah": {
        implicit(dst!, ax, ["ax"], [args[0]], () => {
          move(ax, args[0]);
          emit("xchg", defaultRegDir === "r" ? [reg("ah"), reg("al")] : [reg("al"), reg("ah")]);
        });
        return;
      }
      case "dos_ds_load16": {
        const off = args[0];
        if (directEsMemory) {
          move(dst!, { ...directEsMemory, seg: undefined });
        } else if (off.kind === "imm") {
          const before = insts.length;
          move(dst!, { kind: "mem", width: 2, disp: off.value & 65535 });
          for (let k = before; k < insts.length; k++) insts[k] = { ...insts[k], explicitDsAccess: true };
        } else if (off.kind === "reg16" && BASE_REGS.some(r => r === off.reg)) {
          move(dst!, { kind: "mem", width: 2, base: off.reg as "bx" | "si" | "di", disp: 0 });
        } else {
          scratch(2, [off, dst!], base => {
            move(base, off);
            move(dst!, { kind: "mem", width: 2, base: base.reg as "bx" | "si" | "di", disp: 0 });
          }, BASE_REGS);
        }
        return;
      }
      case "dos_ss_load8": case "dos_ss_load16":
      case "dos_ss_store8": case "dos_ss_store16": {
        const load = inst.name.startsWith("dos_ss_load");
        const width = inst.name.endsWith("8") ? 1 : 2;
        const off = args[0], data = load ? dst! : args[1];
        const access = (mem: MirMemOperand): void => {
          if (load) move(data, mem);
          else move(mem, data);
        };
        if (directEsMemory) {
          if (form) illegal(form);
          access(directEsMemory);
        } else if (off.kind === "imm") {
          const disp = off.value & 65535;
          if (disp + width > 65536)
            failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"SS access extends outside its segment",span:origin?.span});
          if (form) requireForm(form.value === "moffs" && data.kind === (width === 1 ? "reg8" : "reg16") &&
            data.reg === (width === 1 ? "al" : "ax"), form);
          access({kind:"mem",width,seg:"ss",disp});
        } else {
          if (form) illegal(form);
          const readWrite = (base: Register): void => access({kind:"mem",width,seg:"ss",base:base.reg as "bx"|"si"|"di",disp:0});
          if (off.kind === "reg16" && BASE_REGS.some(r=>r===off.reg)) readWrite(off);
          else scratch(2,[off,data],base=>{move(base,off);readWrite(base);},BASE_REGS);
        }
        if (!load) {
          farBaseCache = undefined;
          prologueStackCopies.clear();
        }
        return;
      }
      case "dos_es_load8": case "dos_es_load16":
      case "dos_es_store8": case "dos_es_store16": {
        if (!esDefined)
          failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
        const load = inst.name.startsWith("dos_es_load");
        const width = inst.name.endsWith("8") ? 1 : 2;
        const off = args[0], data = load ? dst! : args[1];
        const access = (mem: MirMemOperand): void => {
          if (load) move(data, mem);
          else move(mem, data);
        };
        if (directEsMemory) {
          if (form) illegal(form);
          access(directEsMemory);
        } else if (off.kind === "imm") {
          const disp = off.value & 65535;
          if (disp + width > 65536)
            failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"ES access extends outside its segment",span:origin?.span});
          if (form) requireForm(form.value === "moffs" && data.kind === (width === 1 ? "reg8" : "reg16") &&
            data.reg === (width === 1 ? "al" : "ax"), form);
          access({kind:"mem",width,seg:"es",disp});
        } else {
          if (form) illegal(form);
          const readWrite = (base: Register): void => access({kind:"mem",width,seg:"es",base:base.reg as "bx"|"si"|"di",disp:0});
          if (off.kind === "reg16" && BASE_REGS.some(r=>r===off.reg)) readWrite(off);
          else scratch(2,[off,data],base=>{move(base,off);readWrite(base);},BASE_REGS);
        }
        if (!load) {
          // Unlike a typed data pointer, explicit selectors can designate
          // any memory, including an aliased far-pointer or spilled slot.
          farBaseCache = undefined;
          prologueStackCopies.clear();
        }
        return;
      }
      case "dos_far_read32": {
        const [seg, off] = args;
        const lo = dst!, hi = dstHi!;
        const bx = reg("bx");
        if (!explicitEsObserved && currentEs.kind === "unknown" && !protectedLanes().has("bl") && !protectedLanes().has("bh") &&
            !overlaps(lo, bx) && !overlaps(hi, bx) && !overlaps(bx, off)) {
          move(bx, seg, [off]);
          move(sreg("es"), bx);
          esDefined = true;
          move(bx, off);
          move(lo, { kind: "mem", width: 2, seg: "es", base: "bx", disp: 0 }, [hi]);
          move(hi, { kind: "mem", width: 2, seg: "es", base: "bx", disp: 2 }, [lo]);
          return;
        }
        withEs(seg, [...args, lo, hi], () => {
          const access = (base: Register): void => {
            const mem: MirMemOperand = { kind: "mem", width: 2, seg: "es",
              base: base.reg as NonNullable<MirMemOperand["base"]>, disp: 0 };
            const highMem = { ...mem, disp: 2 };
            // If the low result overwrites the address, read the high word first.
            if (overlaps(lo, mem)) {
              move(hi, highMem, [lo]);
              move(lo, mem, [hi]);
            } else {
              move(lo, mem, [hi]);
              move(hi, highMem, [lo]);
            }
          };
          if (off.kind === "reg16" && BASE_REGS.some(r => r === off.reg)) access(off);
          else scratch(2, [off, lo, hi], base => {
            move(base, off);
            access(base);
          }, BASE_REGS);
        });
        return;
      }
      case "dos_relocated_address": case "dos_make_far_ptr": {
        const [seg, off] = args;
        const start = insts.length;
        // `(uint16_t)(dos_relocated_address(seg, off) >> 16)` reads only the
        // segment word; a dead offset half needs no `mov reg, off`.
        const deadLow = !preservesLegacyLirEncoding(lir) && inst.name === "dos_relocated_address" &&
          inst.dst?.kind === "vreg" && (uses.get(inst.dst.id) ?? 0) === 0;
        if (deadLow) move(dstHi!, seg);
        else parallelMoves([{ dst: dstHi!, src: seg, width: 2 }, { dst: dst!, src: off, width: 2 }]);
        if (!preservesLegacyLirEncoding(lir) && inst.name === "dos_relocated_address" && seg.kind === "imm") {
          // Keep the loader's segment word distinct from the ordinary low
          // word, even when the result isn't returned directly in DX:AX.
          const i = insts.findIndex((op, i) => i >= start && op.op === "mov" && op.operands[1] === seg);
          if (i >= 0) insts[i] = { ...insts[i], relocatedSegment: seg.value & 0xffff };
        }
        return;
      }
      case "casm_cli": emit("cli"); return;
      case "casm_sti": emit("sti"); return;
      case "casm_in8": case "casm_out8": {
        const input = inst.name === "casm_in8";
        const port = args[0];
        const immediate = port.kind === "imm" && port.value >= 0 && port.value <= 255;
        // IN AL does not modify AH or DX. When both operands are already
        // resident, no whole-register save or result copy is necessary.
        if (input && dst && same(dst, al) && (immediate || same(port, dx))) {
          emit("in", [al, immediate ? port : dx]);
          return;
        }
        const clobbered: Reg16[] = (immediate || same(port, dx)) ? ["ax"] : ["ax", "dx"];
        withClobbers(input ? result(byteResult) : [], clobbered, args, () => {
          const setup = (val?: MirOperand): void => {
            const moves: Move[] = [];
            if (!immediate) moves.push(copy(dx, port));
            if (val) moves.push(copy(al, val));
            parallelMoves(moves);
          };
          if (input) {
            setup();
            emit("in", [al, immediate ? port : dx]);
            finishByte();
          } else {
            lowByte(args[1], [port, ax, dx], setup);
            emit("out", [immediate ? port : dx, al]);
          }
        });
        return;
      }
      case "casm_atomic_xchg8": {
        const [ptr, val] = args;
        const exchange = (base: Register): void => {
          const mem: MirMemOperand = { kind: "mem", width: 1,
            base: base.reg as NonNullable<MirMemOperand["base"]>, disp: 0 };
          withClobbers(result(byteResult), ["ax"], [base, val], () => {
            lowByte(val, [base, ax], low => move(al, low));
            emit("xchg", [mem, al]);
            finishByte();
          });
        };
        if (ptr.kind === "reg16" && BASE_REGS.some(r => r === ptr.reg)) exchange(ptr);
        else scratch(2, [...args, ...(dst ? [dst] : [])], base => {
          move(base, ptr);
          exchange(base);
        }, BASE_REGS);
        return;
      }
      case "casm_memcpy_bytes": case "casm_memcpy_words":
      case "casm_memset_bytes": case "casm_memset_words": {
        const memcpy = inst.name.startsWith("casm_memcpy");
        const words = inst.name.endsWith("_words");
        // Legalized far destinations have an extra segment word immediately
        // after their offset; near destinations use DS.
        const far = args.length === 4;
        const segment = far ? args[1] : sreg("ds");
        const payload = args[far ? 2 : 1], count = args[far ? 3 : 2];
        const unroll = form?.value === "unroll" || form?.value === "unroll-no-cld";
        const omitCld = noCld || form?.value === "unroll-no-cld";
        if (unroll) requireForm(count.kind === "imm" && count.value >= 1 && count.value <= 3, form!);
        const work = memcpy ? si : words ? ax : al;
        const segHint = hints.consume("select", inst.origin.nodeId, "seg");
        const reuseEs = segHint === "reuse";
        if (segHint && !reuseEs) {
          failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: `unsupported seg=${segHint} on ${inst.name}`, span: origin?.span });
        }
        const runBody = (): void => {
          const setup = (src: MirOperand): void => {
            parallelMoves([copy(di, args[0]), copy(work, src), ...(!unroll ? [copy(cx, count)] : [])]);
          };
          if (!memcpy && !words) lowByte(payload, [...args, ax, cx, di], setup);
          else setup(payload);
          if (!omitCld) emit("cld");
          if (unroll && count.kind === "imm") {
            for (let n = 0; n < count.value; n++) {
              emit("movsw");
              if (omitCld) insts[insts.length - 1] = { ...insts.at(-1)!, abiClearDf: true };
            }
          } else {
            emit(memcpy ? words ? "movsw" : "movsb" : words ? "stosw" : "stosb", [], { rep: "rep" });
            if (omitCld) insts[insts.length - 1] = { ...insts.at(-1)!, abiClearDf: true };
          }
        };
        const axResident = !memcpy && same(payload, words ? ax : al);
        const clobbered: Reg16[] = memcpy ? unroll ? ["si", "di"] : ["si", "di", "cx"] : axResident ? ["di", "cx"] : ["di", "cx", "ax"];
        withClobbers([], clobbered, args, () => {
          if (reuseEs) {
            requireEs();
            runBody();
          } else {
            withEs(segment, args, runBody);
          }
        });
        return;
      }
      case "casm_strlen_far": {
        withClobbers(result(cx), ["di", "cx", "ax"], args, () => {
          withEs(args[1], args, () => {
            move(di, args[0]);
            emit("xor", [al, al]);
            move(cx, imm(0xffff));
            emit("cld");
            emit("scasb", [], { rep: "repne" });
            emit("not", [cx]);
            emit("dec", [cx]);
          });
        });
        return;
      }
    }
  }

  const elidableBytePushHighZeros = new Set<MirInst>();
  const elidableZextHighZeros = new Set<MirInst>();
  const guardedSwitchHighClears = new Set<MirInst>();
  const forcedZeroHighElide = new Map<MirInst, Form>();
  const zeroHighRegSubst = new Map<MirInst, { form: Form; first: boolean }>();
  function pushByte(src: MirOperand, remaining: readonly MirOperand[], padded = false,
                    pool: readonly GeneralReg[] = ["ax", "dx", "cx", "bx"], encoding?: MirEncoding): void {
    if (src.kind === "imm") { emit("push", [imm(src.value & 255)], encoding); return; }
    // Zero-extend the high half of a low-byte register so the pushed word is
    // deterministic and its high lane is defined for structural verification.
    if (src.kind === "reg8" && REG16_LOW8[parentReg16(src.reg)] === src.reg) {
      const parent = parentReg16(src.reg);
      if (padded && !preservesLegacyLirEncoding(lir)) {
        emit("push", [reg(parent)]);
        insts[insts.length - 1] = {...insts.at(-1)!, byteArgumentPush:true};
        return;
      }
      const high = (src.reg[0] + "h") as Reg8;
      if (!protectedLanes().has(high) && !remaining.some(o => operandLanes(o).includes(high))) {
        emit("mov", [reg(high), imm(0)]);
        elidableBytePushHighZeros.add(insts.at(-1)!);
        emit("push", [reg(parent)]);
        return;
      }
    }
    const previousLive = live;
    const needed = new Set([...live, ...remaining.flatMap(operandLanes)]);
    live = needed;
    const { tmp, save } = chooseScratch(2, [src], pool);
    live = previousLive;
    const low = REG16_LOW8[tmp.reg as Reg16]!;
    if (save) {
      // Reserve the argument slot below the saved scratch. Fill it through a
      // temporary BP only after the source (possibly BP-relative) is read.
      emit("push", [imm(0)]); saveWord(save, needed);
    }
    move(reg(low), src);
    if (padded && !save && (!preservesLegacyLirEncoding(lir) ||
        src.kind === "mem" && src.base === "bp" && !src.index)) {
      // A byte parameter occupies a word stack slot. The high byte is
      // unobservable padding, explicitly tracked by the independent verifier.
      emit("push", [tmp]);
      insts[insts.length - 1] = {...insts.at(-1)!, byteArgumentPush:true};
      return;
    }
    emit("mov", [reg((low[0] + "h") as Reg8), imm(0)]);
    if (!save) elidableBytePushHighZeros.add(insts.at(-1)!);
    if (save) {
      emit("push", [reg("bp")]); emit("mov", [reg("bp"), reg("sp")]);
      emit("mov", [{ kind: "mem", base: "bp", disp: 4, width: 2 }, tmp]);
      emit("pop", [reg("bp")]); emit("pop", [reg(save)]);
    } else emit("push", [tmp]);
  }

  // Record caller cleanups and prove their safety against the selected CFG
  // once all branches, scratch saves and epilogues are known.
  const callerCleanups: { block: MirInst[]; inst: MirInst }[] = [];
  const terminalCleanups: { block: MirInst[]; call: MirInst; cleanup: MirInst; form: Form; optional?: true }[] = [];
  const explicitSharedResets = new Set<MirInst>();
  const sharedResetInsts = new Set<MirInst>();
  const sharedTailCalls: MirInst[] = [];
  const sharedTrailingPads = new Map<MirInst, (HintValueMap["pad"] | undefined)[]>();
  const sharedTailAnchorCalls = new Set<MirInst>();
  const sharedCallAnchors = new Map<MirInst, HintValueMap["anchor"]>();
  const sharedBranchRequests: { inst: MirInst; encoding?: MirEncoding; anchorFirst?: boolean }[] = [];
  // F51f/F52e: emitted `order=rtl stage=after-push` calls and their
  // nested calls, for the shared scaled-index copy into SI/DI.
  const f51fRtlAfterPushCalls = new Set<MirInst>();
  const nestedAfterPushCalls = new Set<LirInst>();
  const ternaryMergeCalls = new Set<LirInst>();
  if (!preservesLegacyLirEncoding(lir)) for (const block of lir.blocks.values()) {
    for (const call of block.insts) {
      if (call.kind !== "call") continue;
      if (block.label.startsWith("ternary_merge")) ternaryMergeCalls.add(call);
      if (hints.peek("lir", call.origin.nodeId, "order") === "rtl") {
        for (const n of rtlPlans.get(call)?.sliceSet ?? []) if (n.kind === "call") {
          const wideCachedField = rtlPlans.get(n)?.argSlices.some(s => {
            const [scale, lo, hi] = s.insts;
            return s.insts.length === 3 && scale?.kind === "mul" &&
              hints.peek("select", scale.hintNodeId ?? scale.origin.nodeId, "form") === "cache-index" &&
              lo?.kind === "load-ind" && hi?.kind === "load-ind" &&
              sameValue(lo.addr, scale.dst) && sameValue(hi.addr, scale.dst);
          });
          if (call.stage === "after-push" || wideCachedField && call.stage !== "before-push") {
            nestedAfterPushCalls.add(n);
            if (wideCachedField) nestedAfterPushCalls.add(call);
          }
        }
      }
    }
  }
  // F51g: distant targets of `branch=near` conditionals, by the label of
  // the block whose compare lowering may continue in `<label>.lirN` blocks.
  const f51gNearTargets = new Map<string, Set<number>>();
  // F51e: `anchor=first` on a share-tail conditional prefers the earliest
  // preceding identical tail, including one that falls into the fallback.
  const shareTailAnchorFirst = (nodes: readonly (NodeId | undefined)[]): boolean => {
    if (preservesLegacyLirEncoding(lir)) return false;
    const node = nodes.find(n => n !== undefined && hints.peek("select", n, "anchor") !== undefined);
    if (node === undefined) return false;
    const anchor = hints.consume("select", node, "anchor");
    if (anchor !== "first") failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "share-tail only accepts anchor=first", nodeId: node });
    return true;
  };
  const foldedCallArgs = callArgumentFolds(lir);
  const selectedCallArgs = new Map<LirInst, CallArgFold[]>();
  const deferredEsLoadArgs = new Map<LirInst, Map<number, MirMemOperand>>();
  const deferredEsSaveBeforeCall = new Map<LirInst, { dst: MirOperand; src: MirOperand }[]>();
  const deferredByteRegArgs = new Map<LirInst, Map<number, MirMemOperand>>();
  const deferredShiftRegArgs = new Map<LirInst, Map<number, {source:MirOperand; count:number}>>();
  const hoistedCallImmArgs = new Map<LirInst, Set<number>>();
  const hoistedImmPushesBefore = new Map<LirInst, { call: Extract<LirInst, { kind: "call" }>; argIndices: number[] }[]>();
  const deferredMulWideRegArgs = new Map<LirInst, { inst: Extract<LirInst, { kind: "mul-wide" }>; left: MirMemOperand; right: MirMemOperand }>();
  const deferredSextRegArgs = new Map<LirInst, { inst: Extract<LirInst, { kind: "sext16to32" }>; src: MirMemOperand }>();
  const deferredRegArgSetup = new Map<LirInst, { steps: { inst: LirInst; dst: MirOperand; src: MirOperand; setEs?: true; emitNormal?: true; specialFn?: () => void; form?: Form }[]; deferredArgIndices: ReadonlySet<number>; preloadedRegIndices?: ReadonlySet<number> }>();
  for (const [call, argSet] of diamondHoisted.byCall) {
    hoistedCallImmArgs.set(call, new Set(argSet));
  }
  for (const [call,argSet] of earlyGlobal.byCall)
    hoistedCallImmArgs.set(call,new Set([...hoistedCallImmArgs.get(call) ?? [],...argSet]));
  if (!preservesLegacyLirEncoding(lir)) for (const block of lir.blocks.values())
    for (const inst of block.insts) {
      const pending = prePushedCallArgs(inst);
      if (pending) hoistedCallImmArgs.set(inst, new Set(pending));
    }
  const currentBlockInstLive = new Map<LirInst, ReadonlySet<RegLane>>();
  const currentSliceFolded = new Set<LirInst>();
  const currentBlockSpecial = new Map<LirInst, () => void>();
  const currentBlockExplicitFarPairs = new Map<LirInst, { off: MirMemOperand; seg: MirMemOperand; privateFrame?: boolean }>();
  const currentBlockRtlSliceInsts = new Set<LirInst>();
  // An adjacent far read can leave ES:base ready for the call's stack
  // push instead of materializing its single-use word result.
  function deferFarLoadArg(load: LirInst, call: LirInst | undefined): boolean {
    if (preservesLegacyLirEncoding(lir) || explicitEsLive ||
        load.kind !== "load-far" || load.width !== 2 || hasMemoryHint(load) ||
        call?.kind !== "call" || call.indirect || call.stage || rtlPlans.has(call) ||
        currentBlockSpecial.has(call) || deferredEsLoadArgs.has(call)) return false;
    const ai = call.args.findIndex((arg, i) =>
      i >= call.callLayout.registers.length && arg.width === 2 && sole(load.dst, arg));
    // The first stack push must consume the read: a far pointer can alias
    // the stack, so do not sink the read across another outgoing push.
    if (ai < 0 || ai !== call.args.length - 1) return false;
    const pair = currentBlockExplicitFarPairs.get(load);
    if (currentBlockSpecial.has(load) && !pair) return false;
    const off = pair?.off ?? value(load.off), seg = pair?.seg ?? value(load.seg);
    if (off.kind !== "mem" || seg.kind !== "mem" || off.width !== 2 || seg.width !== 2 ||
        off.index || seg.index || off.base !== seg.base || off.seg !== seg.seg ||
        (off.base !== "bp" && !(off.base === undefined && off.disp >= 0 && off.disp <= 65532)) ||
        seg.disp !== off.disp + 2) return false;
    if ([load.hintNodeId, load.origin.nodeId].some(n => n !== undefined && hints.peek("select", n, "seg"))) return false;
    // Never leave a saved scratch word under an outgoing argument, or
    // change the physical source of any other argument.
    const inputs = [off, seg, ...call.args.filter((_, i) => i !== ai).map(value)];
    const key = segmentKey(load.segKeyId);
    const cache = farBaseCache;
    const cachedBase = reuseFarBase && cache && same(cache.off, off) && same(cache.seg, seg) &&
      (cache.key === key.identity || cache.privateFrame || pair && cache.globalPair)
      ? BASE_REGS.find(r => r === cache.base.reg) : undefined;
    const busy = protectedLanes();
    const base = cachedBase ?? BASE_REGS.find(r => !intersects(lanesOfReg(r), busy) &&
      !inputs.some(op => overlaps(reg(r), op)) && !intersects(lanesOfReg(r), reservedScratch));
    if (!base) return false;
    const mem: MirMemOperand = { kind: "mem", width: 2, seg: "es", base, disp: load.disp };
    if (validateMirEffectiveAddress(mem)) return false;
    if (!cachedBase) emit("les", [reg(base), off]);
    esDefined = true;
    currentEs = holdsEs(key);
    deferredEsLoadArgs.set(call, new Map([[ai, mem]]));
    return true;
  }
  // A global far pointer whose `les base, [global]` is still resident
  // (ES:base unchanged since the load, and both global words unwritten)
  // can be pushed from ES and the base register instead of rereading it.
  function pushCachedFarGlobal(lo: MirOperand, hi: MirOperand): boolean {
    const cache = farBaseCache;
    if (preservesLegacyLirEncoding(lir) || !cache?.globalPair || !esDefined || explicitEsLive ||
        cache.base.kind !== "reg16" || lo.kind !== "mem" || hi.kind !== "mem" ||
        lo.base || lo.index || lo.seg || lo.width !== 2 || hi.width !== 2 ||
        !same(cache.off, lo) || !same(cache.seg, hi)) return false;
    emit("push", [sreg("es")]);
    emit("push", [cache.base]);
    return true;
  }

  // F51b: inside an argument-register setup run, a repeated word load of
  // the same memory operand copies the register that already holds it
  // (`mov ax, [g]; mov dx, [g]` -> `mov ax, [g]; mov dx, ax`). Stop at any
  // write to the holding register, the address registers, or memory.
  const f51VolatileGlobals = new Set([...lir.blocks.values()].flatMap(b => b.insts.flatMap(n =>
    (n.kind === "load-global" || n.kind === "store-global") && n.volatile ? [n.address, n.address + 1] : [])));
  function f51ReuseRepeatedLoads(list: MirInst[], from: number): void {
    for (let k = from + 1; k < list.length; k++) {
      const [d, s] = list[k].operands;
      if (list[k].op !== "mov" || d?.kind !== "reg16" || s?.kind !== "mem" || s.width !== 2 ||
          (s.seg !== undefined && s.seg !== "ss") || s.index !== undefined ||
          (s.base !== undefined && s.base !== "bp") ||
          (s.base === undefined && (f51VolatileGlobals.has(s.disp) || f51VolatileGlobals.has(s.disp + 1)))) continue;
      const addrLanes = [...(s.base ? lanesOfReg(s.base) : []), ...(s.index ? lanesOfReg(s.index) : [])];
      for (let j = k - 1; j >= from; j--) {
        const [pd, ps] = list[j].operands;
        if (list[j].op === "mov" && pd?.kind === "reg16" && ps && same(ps, s) &&
            list.slice(j + 1, k).every(mi => !describeMirInst(mi).writesRegs.some(l => lanesOfReg(pd.reg).includes(l)))) {
          if (pd.reg === d.reg) list.splice(k--, 1);
          else list[k] = { ...list[k], operands: [d, pd] };
          break;
        }
        const eff = describeMirInst(list[j]);
        if (list[j].op === "call" || list[j].op === "int" || eff.memory === "write" || eff.memory === "read-write" ||
            eff.writesRegs.some(l => addrLanes.includes(l))) break;
      }
    }
  }
  // F51a: an unhinted `mov si/di, reg16` saved-register copy or a
  // `mov [bp-N], reg16` frame-local word store.
  function f51SinkableTransfer(mi: MirInst | undefined): boolean {
    const [d, s] = mi?.operands ?? [];
    if (mi?.op !== "mov" || !mi.origin || hints.listForNode(mi.origin.nodeId).some(h => h.key !== "loc" &&
          !(d?.kind === "mem" && h.key === "wide" && h.value === "stack" && h.targetKind === "decl"))) return false;
    if (d?.kind === "reg16") {
      return (d.reg === "si" || d.reg === "di") &&
        s?.kind === "reg16" && ["ax", "bx", "cx", "dx", "si", "di"].includes(s.reg) && d.reg !== s.reg;
    }
    return d?.kind === "mem" && d.base === "bp" && !d.index && (!d.seg || d.seg === "ss") &&
      d.disp < 0 && d.width === 2 &&
      ((s?.kind === "reg16" && ["ax", "bx", "cx", "dx", "si", "di"].includes(s.reg)) ||
       (s?.kind === "sreg" && (s.reg === "es" || s.reg === "ds")));
  }
  // F51a: whether `mi` may read or write the frame word `slot`. A direct
  // [bp+disp] access overlaps by range; any other memory access may alias
  // the slot only if a stack variable near it has its address taken.
  function f51TouchesFrameSlot(mi: MirInst, slot: MirMemOperand): boolean {
    const eff = describeMirInst(mi);
    const mems = mi.operands.filter((o): o is MirMemOperand => o.kind === "mem");
    if (!mems.length) return eff.memory !== "none" && mi.op !== "push" && mi.op !== "pop";
    const aliased = [...addressTakenSpills].some(t => t <= slot.disp + 1 && slot.disp < t + 4);
    return mems.some(o => o.base === "bp" && !o.index && (!o.seg || o.seg === "ss")
      ? o.disp < slot.disp + 2 && slot.disp < o.disp + Math.max(1, o.width)
      : o.base === "bp" || (mi.op !== "lea" && aliased && (o.base !== undefined || o.index !== undefined || o.seg !== undefined)));
  }
  // F51a: whether the transfer `g` can be moved after every inst in `past`.
  function f51CanSinkPast(g: MirInst, past: readonly MirInst[]): boolean {
    const eff = describeMirInst(g);
    const dst = g.operands[0];
    return past.every(mi => {
      if (mi.op === "call" || mi.op === "int") return false;
      const e = describeMirInst(mi);
      if (e.writesRegs.some(l => eff.readsRegs.includes(l))) return false;
      if (dst.kind === "reg16") {
        const lanes = operandLanes(dst);
        return !e.readsRegs.some(l => lanes.includes(l)) && !e.writesRegs.some(l => lanes.includes(l));
      }
      return dst.kind === "mem" && !f51TouchesFrameSlot(mi, dst);
    });
  }

  function selectCall(inst: Extract<LirInst, { kind: "call" }>, form?: Form): void {
    const layout = inst.callLayout;
    const stackSetupStart = insts.length;
    const pinnedConstantStores = new Set<MirInst>();
    const stagedCopy = stagedCopies.get(inst);
    const stagedSourceLanes = stagedCopy ? operandLanes(value(stagedCopy.src)).filter(l => !reservedScratch.has(l)) : [];
    for (const lane of stagedSourceLanes) reservedScratch.add(lane);
    const canResetFrame = useBpFrame && alloc.localStackBytes === 0 && !alloc.frameContract.saves.length;
    const mayDeferToLeave = useBpFrame && (retHint?.value === "leave" || (alloc.frameKind === "enter" && !retHint)) && !alloc.frameContract.saves.length;
    const sharedKeepSp = !preservesLegacyLirEncoding(lir) && form?.value === "shared-call-keep-sp";
    const sharedResetSp = !preservesLegacyLirEncoding(lir) && form?.value === "shared-call-reset-sp";
    const zeroPair = layout.stackBytes > 0 && ["ax","dx"].every(r => {
      const i = layout.registers.indexOf(r), a = inst.args[i];
      return i >= 0 && a?.kind === "imm" && a.width === 2 && a.value === 0;
    }) && (form?.value === "sub-zero" || !preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" &&
      (!form || form.value === "shared-call" || form.value === "shared-call-anchor" || sharedKeepSp || sharedResetSp));
    let registerFormIndices = new Set<number>();
    if (form) {
      if (form.value === "lea" || form.value === "sub-zero" || form.value === "xor-zero") {
        // On a call, LEA selects all immediate typed near-pointer register
        // arguments (and stack-array args); zero forms remain restricted to
        // one unique operand (word or byte).
        // LEA is not a way to turn arbitrary constants into addresses.
        const candidates = layout.registers.map((_, i) => i).filter(i => {
          const a = inst.args[i], t = inst.registerArgTypes?.[i];
          if (form.value === "lea") {
            return (a?.kind === "imm" && a.width === 2 && t?.kind === "ptr" && t.provenance !== "far") ||
              (!preservesLegacyLirEncoding(lir) && a !== undefined && isStackArrayVal(a));
          }
          return a?.kind === "imm" && (a.width === 2 || (!preservesLegacyLirEncoding(lir) && a.width === 1)) && a.value === 0;
        });
        requireForm(form.value === "lea" ? candidates.length >= 1 :
          candidates.length === 1 || form.value === "sub-zero" && zeroPair, form);
        registerFormIndices = new Set(zeroPair ? candidates.filter(i=>["ax","dx"].includes(layout.registers[i])) : candidates);
      } else if (form.value === "far") {
        requireForm(Boolean((inst.farTarget || inst.sameSegmentFar || inst.indirect) && layout.returnKind === "far"), form);
      } else if (form.value === "reset-sp" || form.value === "shared-call" || form.value === "shared-call-anchor" || form.value === "keep-sp" || sharedKeepSp || sharedResetSp) {
        requireForm(form.value === "shared-call" || form.value === "shared-call-anchor" ||
          (form.value === "keep-sp" || sharedKeepSp ? layout.cleanup === "caller" && layout.stackBytes > 0 :
            (canResetFrame || mayDeferToLeave || sharedResetSp && useBpFrame && !alloc.frameContract.saves.length) && layout.cleanup === "caller" && layout.stackBytes > 0), form);
      } else if (form.value === "cwd") {
        // F51b: `form=cwd` on a call loads an AX:DX immediate register pair
        // whose high word is the sign of the low word as `mov ax, K; cwd`.
        const axArg = inst.args[layout.registers.indexOf("ax")], dxArg = inst.args[layout.registers.indexOf("dx")];
        requireForm(!preservesLegacyLirEncoding(lir) && layout.registers.includes("ax") && layout.registers.includes("dx") &&
          axArg?.kind === "imm" && dxArg?.kind === "imm" && axArg.width === 2 && dxArg.width === 2 && (axArg.value & 0xffff) !== 0 &&
          (dxArg.value & 0xffff) === (((axArg.value << 16) >> 16) < 0 ? 0xffff : 0), form);
      } else {
        requireForm((form.value === "imm16" || form.value === "imm8") &&
          inst.args.slice(layout.registers.length).some(a => a.width === 2 && a.kind === "imm"), form);
      }
    }
    const perArgForms = new Map<number, Form>();
    const perStackArgForms = new Map<number, Form>();
    if (!preservesLegacyLirEncoding(lir) && inst.registerArgNodeIds) {
      for (let i = 0; i < layout.registers.length; i++) {
        const nid = inst.registerArgNodeIds[i];
        if (nid === undefined) continue;
        const af = formFor(nid);
        if (af === "lea") {
          const a = inst.args[i], t = inst.registerArgTypes?.[i];
          const taken = takeForm(nid, undefined)!;
          requireForm((a?.kind === "imm" && a.width === 2 && t?.kind === "ptr" && t.provenance !== "far") ||
            (a !== undefined && isStackArrayVal(a)), taken);
          perArgForms.set(i, taken);
        } else if (af === "sub-zero") {
          const a = inst.args[i];
          if (a?.kind === "imm" && a.value === 0) perArgForms.set(i, takeForm(nid, undefined)!);
        }
      }
    }
    if (!preservesLegacyLirEncoding(lir) && inst.argNodeIds) {
      for (let i = layout.registers.length; i < inst.args.length; i++) {
        const nid = inst.argNodeIds[i];
        if (nid === undefined) continue;
        const af = formFor(nid);
        if (af === "imm16" || af === "imm8") {
          const a = inst.args[i];
          if (a?.kind === "imm") {
            const taken = takeForm(nid, undefined);
            if (taken) perStackArgForms.set(i, taken);
          }
        }
      }
    }
    const paddedByte = (i: number): boolean => {
      if (!inst.stackArgBytes || preservesLegacyLirEncoding(lir) &&
          (defaultRegDir !== "r" || !layout.registers.length)) return false;
      let word = layout.registers.length;
      for (const bytes of inst.stackArgBytes) {
        if (word === i) return bytes === 1;
        word += bytes === 4 ? 2 : 1;
      }
      return false;
    };
    // The zero pair fixes AX/DX to the paired SUB/CWD idiom. For the
    // three-register mixed ABI, stage a byte in the unused register (e.g.
    // CL/CX for AX:DX:BX), independently of the paired zeroing. Preserve
    // the established AL/AX push shape for ordinary mixed calls.
    const bytePushRegs = zeroPair && !preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" && layout.registers.length === 3
      ? ["cx", "ax", "dx", "bx"].sort((a,b)=>Number(layout.registers.includes(a))-Number(layout.registers.includes(b))) as GeneralReg[]
      : undefined;
    const callReturnBytes = inst.returnBytes ?? (inst.dstHi ? 4 : inst.dst ? inst.dst.width : 0);
    // The result lanes are live after the call, but not yet defined during
    // argument setup. Actual argument lanes are protected by pushByte and
    // parallelMoves until they have been consumed.
    const afterCall = live;
    const resultLanes = new Set([inst.dst, inst.dstHi].flatMap(d => d ? operandLanes(value(d)) : []));
    live = new Set([...live].filter(lane => !resultLanes.has(lane)));
    if (inst.indirect) live = new Set([...live,...operandLanes(value(inst.indirect.value))]);
    const sameVal = (a: LirVal, b: LirVal) => a.kind === "vreg" && b.kind === "vreg" && a.id === b.id;
    const folds = selectedCallArgs.get(inst) ?? [];
    const prologueCopy = (op: MirOperand): MirOperand =>
      !preservesLegacyLirEncoding(lir) && op.kind === "mem" && op.base === "bp" && !op.index &&
      op.width === 2 && prologueStackCopies.has(op.disp)
        ? reg(prologueStackCopies.get(op.disp)!) : op;
    const argValue = (arg: LirVal, argIdx?: number): { operand: MirOperand; array: boolean } => {
      if (argIdx !== undefined) {
        const esMem = deferredEsLoadArgs.get(inst)?.get(argIdx);
        if (esMem) return { operand: esMem, array: false };
      }
      for (const fold of folds) {
        if (fold.kind === "load-global" && sameVal(arg, fold.dst))
          return { operand: { kind: "mem", width: 2, disp: fold.address }, array: false };
        if (fold.kind === "intrinsic" && (fold.name === "dos_get_es" || fold.name === "dos_get_ds") &&
            fold.dst && sameVal(arg, fold.dst))
          return { operand: sreg(fold.name === "dos_get_ds" ? "ds" : "es"), array: false };
        if (fold.kind === "near-to-far") {
          if (sameVal(arg, fold.dstHi)) return { operand: sreg(fold.seg), array: false };
          if (sameVal(arg, fold.dstLo)) {
            const addrMov = folds.find((f): f is Extract<LirInst, { kind: "mov" }> =>
              f.kind === "mov" && sameVal(f.dst, fold.src));
            if (addrMov) return { operand: value(addrMov.src), array: true };
            const isArr = isStackArrayVal(fold.src);
            return { operand: isArr ? value(fold.src) : prologueCopy(value(fold.src)), array: isArr };
          }
        }
      }
      const isArr = isStackArrayVal(arg);
      return { operand: isArr ? value(arg) : prologueCopy(value(arg)), array: isArr };
    };
    const args = inst.args.map((a, idx) => argValue(a, idx));
    const sharedTail = form?.value === "shared-call" || form?.value === "shared-call-anchor" || sharedKeepSp || sharedResetSp;
    const rtlShared = sharedTail && hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl");
    if (sharedTail && preservesLegacyLirEncoding(lir)) requireForm(!rtlPlans.has(inst) &&
      args.slice(layout.registers.length).every(a =>
        (rtlShared && a.array) ||
        (!a.array && (a.operand.kind === "imm" || a.operand.kind === "mem" &&
          a.operand.base === "bp" && !a.operand.index && a.operand.width === 2 ||
          rtlShared && (a.operand.kind === "reg16" || a.operand.kind === "mem" && !a.operand.base && !a.operand.index && a.operand.width === 2)))) &&
      (layout.registers.length > 0 || rtlShared || !intersects(lanesOfReg("ax"), live)), form!);
    const pushForm = form && (form.value === "imm8" || form.value === "imm16") ? form : undefined;
    const rtlPlan = rtlPlans.get(inst);
    // F56d: for this complete two-wide-argument slice, the temporary
    // words are exclusively consumed by the call and the gross save.
    // Stage them in CX/BX as the signed byte is widened in DX:AX.
    const savedWide = rtlPlan && !preservesLegacyLirEncoding(lir) &&
      rtlSignedByteSavedWide(lir,hints,inst,[...rtlPlan.sliceSet]);
    const savedPointer = savedWide && (savedWide.pointer?.kind === "load-global"
      ? {kind:"mem" as const,width:2 as const,disp:savedWide.pointer.address}
      : value(savedWide.load.addr));
    const savedWideSafe = savedWide && savedPointer && savedPointer.kind === "mem" &&
      !savedPointer.index && (!savedPointer.base || savedPointer.base==="bp") &&
      same(value(savedWide.right.src),reg("ax")) &&
      same(value(savedWide.lo.dst),reg("si")) && same(value(savedWide.hi.dst),reg("di")) &&
      !form && !hoistedCallImmArgs.get(inst)?.size &&
      !["ax","dx","cx","bx"].some(r=>intersects(lanesOfReg(r as Reg16),live));
    if (savedWideSafe && savedWide && savedPointer) {
      origin = savedWide.right.origin;
      emit("cwd");
      emit("push",[reg("dx")]);
      emit("push",[reg("ax")]);
      origin = savedWide.load.origin;
      move(reg("bx"),savedPointer);
      move(reg("cx"),reg("ax"));
      move(reg("al"),{kind:"mem",width:1,base:"bx",disp:savedWide.load.disp});
      emit("cbw");
      move(reg("bx"),reg("dx"));
      emit("cwd");
      emit("push",[reg("dx")]);
      emit("push",[reg("ax")]);
      origin = savedWide.lo.origin;
      move(reg("si"),reg("cx"));
      origin = savedWide.hi.origin;
      move(reg("di"),reg("bx"));
      origin = inst.origin;
    } else if (rtlPlan) {
      type CachedBase =
        | { reg: "bx" | "si" | "di"; kind: "global"; address: number }
        | { reg: "bx" | "si" | "di"; kind: "var"; varId: number };
      let cachedBase: CachedBase | undefined;
      const checkClobber = (fromIdx: number) => {
        if (!cachedBase) return;
        const baseLanes = lanesOfReg(cachedBase.reg);
        for (let k = fromIdx; k < insts.length; k++) {
          if (insts[k].op === "call" || insts[k].op === "int") {
            cachedBase = undefined;
            return;
          }
          const eff = describeMirInst(insts[k]);
          if (eff.writesRegs.some(l => baseLanes.includes(l))) {
            cachedBase = undefined;
            return;
          }
        }
      };
      // F55e: ES can change while the old offset word is still useful.
      // Retain BX only for a later offset+constant argument of this call.
      let retainedOffset: { off: MirOperand; seg: MirOperand; from: number } | undefined;
      const futureOffsetUses = (from: number, off: MirOperand, seg: MirOperand): boolean =>
        rtlPlan.argSlices.slice(from).some((high, j) => {
          const pair = rtlFarOffsetPair(lir, inst, high, rtlPlan.argSlices[from + j + 1]);
          return pair !== undefined && same(value(pair.off.left), off) && same(value(pair.seg.src), seg);
        });
      const retainedOffsetValid = (): boolean => !!retainedOffset && insts.slice(retainedOffset.from).every(n => {
        const effect = describeMirInst(n);
        return n.op !== "call" && n.op !== "int" && !effect.writesRegs.some(l => lanesOfReg("bx").includes(l)) &&
          (n.op === "push" || (effect.memory !== "write" && effect.memory !== "read-write"));
      });
      const callOrigin = origin;
      const slicedDefVregs = new Set(rtlPlan.argSlices.flatMap(s =>
        s.insts.flatMap(si => instEffects(si).defs.filter(d => d.kind === "vreg").map(d => d.id))));
      const slicedArgIndices = new Set(rtlPlan.argSlices
        .filter(s => s.insts.length > 0 || (inst.args[s.argIndex]?.kind === "vreg" && slicedDefVregs.has((inst.args[s.argIndex] as Extract<LirVal, { kind: "vreg" }>).id)))
        .map(s => s.argIndex));
      let deferredZeroHi = false;
      // Adjacent identical signed-byte stack arguments can share the
      // current AX word. Only consider unhinted nonvolatile typed loads
      // from a complete RTL slice; never infer volatility from MIR alone.
      let prevSignedBytePush: { end: number; source: MirMemOperand } | undefined;
      for (let siIdx = 0; siIdx < rtlPlan.argSlices.length; siIdx++) {
        const rawSlice = rtlPlan.argSlices[siIdx];
        const slice = preservesLegacyLirEncoding(lir) ? rawSlice :
          { ...rawSlice, insts: rtlSliceExecutionInsts(rawSlice, rtlPlans) };
        const i = slice.argIndex;
        if (hoistedCallImmArgs.get(inst)?.has(i)) continue;
        const arg = inst.args[i];
        const nextSlicePre = rtlPlan.argSlices[siIdx + 1];
        // Once every explicit ES argument has been consumed, ordinary
        // typed far reads in the remaining outgoing argument setup may
        // leave ES loaded: the call clobbers it. Reject segment-hinted
        // reads, implicit segment observers, nested calls, and ES saves.
        if (!preservesLegacyLirEncoding(lir) && explicitEsLive && !inst.indirect &&
            i >= layout.registers.length && !deferredEsSaveBeforeCall.has(inst) && !deferredEsLoadArgs.has(inst) &&
            !deferredByteRegArgs.has(inst) && !deferredShiftRegArgs.has(inst)) {
          const tail = rtlPlan.argSlices.slice(siIdx).flatMap(s => [...s.insts]);
          const setup = deferredRegArgSetup.get(inst)?.steps.map(s => s.inst) ?? [];
          const noExplicitEs = (n: LirInst): boolean => {
            if (n.kind === "load-far") return !hasMemoryHint(n) && [n.hintNodeId,n.origin.nodeId].every(id =>
              id === undefined || hints.peek("select",id,"seg") === undefined);
            return n.kind === "mov" || n.kind === "alu" || n.kind === "load-global" ||
              n.kind === "load-ind" || n.kind === "near-to-far" && n.seg !== "es";
          };
          if (tail.some(n => n.kind === "load-far") && [...tail,...setup].every(noExplicitEs))
            explicitEsLive = false;
        }
        // F57c: in a callee-cleaned 32-bit CRT helper call (e.g. crt_lmul_long),
        // evaluate a zero-extended 16-bit low-word expression before pushing the
        // constant 0 high word (`eval lo; push 0; push lo`).
        if (!preservesLegacyLirEncoding(lir) && !deferredZeroHi && layout.cleanup === "callee" &&
            !layout.registers.length && (i & 1) === 1 && slice.insts.length === 0 &&
            arg.kind === "imm" && arg.value === 0 && nextSlicePre && nextSlicePre.argIndex === i - 1 &&
            nextSlicePre.insts.length > 0 && !hoistedCallImmArgs.get(inst)?.has(i - 1) &&
            !nextSlicePre.insts.some(n => n.kind === "call") &&
            !(nextSlicePre.insts.length === 1 && (nextSlicePre.insts[0].kind === "load-global" || nextSlicePre.insts[0].kind === "load-ind") && nextSlicePre.insts[0].width === 2)) {
          deferredZeroHi = true;
          continue;
        }
        if (!preservesLegacyLirEncoding(lir) && i < layout.registers.length) {
          // A nested register-argument call is evaluated after the stack
          // arguments, but its result is consumed by the parallel reg setup.
          for (const [partIndex, part] of slice.insts.entries()) {
            origin = part.origin;
            live = currentBlockInstLive.get(part) ?? EMPTY_LIVE;
            if (currentSliceFolded.has(part)) continue;
            const inner = slice.insts[partIndex + 1];
            if (part.kind === "load-global" && inner?.kind === "call" &&
                foldedCallArgs.get(inner)?.includes(part)) continue;
            const before = insts.length;
            const special = currentBlockSpecial.get(part);
            if (special) special(); else selectInst(part);
            checkClobber(before);
          }
          continue;
        }
        // If this slice is a pure `push ds` (`dos_get_ds()`) and the immediately
        // following slice begins with a `[mov reg, [bp+d]; dos_set_es([bp+d+2])]`
        // `les` pair, emit `les` right before `push ds` (Borland far-ptr staging).
        const nextSlice = rtlPlan.argSlices[siIdx + 1];
        if (!preservesLegacyLirEncoding(lir) && slice.insts.length === 1 &&
            slice.insts[0].kind === "intrinsic" && slice.insts[0].name === "dos_get_ds" &&
            slice.insts[0].dst && sameValue(slice.insts[0].dst, arg) && !hasMemoryHint(slice.insts[0]) &&
            nextSlice && nextSlice.insts.length >= 2 &&
            nextSlice.insts[0].kind === "mov" && !isAddrOfInst(nextSlice.insts[0]) &&
            nextSlice.insts[1].kind === "intrinsic" && nextSlice.insts[1].name === "dos_set_es" &&
            !hasMemoryHint(nextSlice.insts[0]) && !hasMemoryHint(nextSlice.insts[1])) {
          const dst = value(nextSlice.insts[0].dst), loOp = value(nextSlice.insts[0].src);
          const hiOp = value((nextSlice.insts[1] as Extract<LirInst, { kind: "intrinsic" }>).args[0]);
          if (dst.kind === "reg16" && loOp.kind === "mem" && hiOp.kind === "mem" &&
              loOp.base === "bp" && hiOp.base === "bp" && !loOp.index && !hiOp.index &&
              loOp.width === 2 && hiOp.width === 2 && hiOp.disp === loOp.disp + 2) {
            emit("les", [dst, loOp]);
            currentEs = UNKNOWN_ES;
            esDefined = true;
            explicitEsLive = true;
            farBaseCache = undefined;
            emit("push", [sreg("ds")]);
            (nextSlice.insts as LirInst[]).splice(0, 2);
            continue;
          }
        }
        // F57f: when a pure `push es` (`dos_get_es()`) precedes a single explicit
        // `form=lea` `reg16 + imm` slice (`lea ax, [di+0x3c]`), compute the LEA
        // right before `push es` (Borland far-pointer arg staging).
        if (!preservesLegacyLirEncoding(lir) && slice.insts.length === 1 &&
            slice.insts[0].kind === "intrinsic" && slice.insts[0].name === "dos_get_es" &&
            slice.insts[0].dst && sameValue(slice.insts[0].dst, arg) && !hasMemoryHint(slice.insts[0]) &&
            nextSlice && nextSlice.insts.length === 1 &&
            nextSlice.insts[0].kind === "alu" && nextSlice.insts[0].op === "+" &&
            formFor(nextSlice.insts[0].hintNodeId, nextSlice.insts[0].origin.nodeId) === "lea") {
          const leaInst = nextSlice.insts[0];
          const leaDst = value(leaInst.dst), leaL = value(leaInst.left), leaR = value(leaInst.right);
          if (leaDst.kind === "reg16" && leaL.kind === "reg16" && leaR.kind === "imm") {
            if (!esDefined) failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE",
              message: "ES is undefined after a clobbering call", span: origin?.span });
            origin = leaInst.origin;
            live = currentBlockInstLive.get(leaInst) ?? EMPTY_LIVE;
            selectInst(leaInst);
            emit("push", [sreg("es")]);
            (nextSlice.insts as LirInst[]).splice(0, 1);
            continue;
          }
        }
        const deferredSetupRtl = deferredRegArgSetup.get(inst);
        const remaining = args.slice(0, i)
          .filter((_, idx) => !slicedArgIndices.has(idx) && !deferredSetupRtl?.deferredArgIndices.has(idx))
          .map(a => a.operand);
        // Evaluate both words of an RTL wide assignment before storing
        // either. Keep the computed pair in DX:AX through both pushes.
        const wideAssignment = rtlWideAssignment(lir, inst, slice, nextSlice);
        if (wideAssignment && !hasMemoryHint(wideAssignment.lo) && !hasMemoryHint(wideAssignment.hi)) {
          const { lo, hi } = wideAssignment;
          const loDst = value(lo.dst), hiDst = value(hi.dst);
          const loSrc = value(lo.src), hiSrc = value(hi.src);
          const ax = reg("ax"), dx = reg("dx");
          const pairLanes = [...operandLanes(ax), ...operandLanes(dx)];
          const isFrameWord = (o: MirOperand) => o.kind === "mem" && o.base === "bp" && !o.index && o.width === 2;
          const safeSource = (o: MirOperand) => isFrameWord(o) || o.kind === "reg16" || o.kind === "imm";
          const prefixLive = new Set([...(currentBlockInstLive.get(lo) ?? EMPTY_LIVE),
            ...(currentBlockInstLive.get(hi) ?? EMPTY_LIVE),
            ...[...afterCall].filter(l => !resultLanes.has(l))]);
          if (isFrameWord(loDst) && isFrameWord(hiDst) && safeSource(loSrc) && safeSource(hiSrc) &&
              !intersects(pairLanes, prefixLive) &&
              !remaining.some(o => overlaps(ax, o) || overlaps(dx, o)) &&
              !overlaps(loDst, hiSrc) && !overlaps(hiDst, loSrc)) {
            parallelMoves([{ dst: ax, src: loSrc, width: 2 }, { dst: dx, src: hiSrc, width: 2 }]);
            if (inst.stage === "after-push") {
              emit("push", [dx]);
              emit("push", [ax]);
              move(loDst, ax);
              move(hiDst, dx);
            } else {
              move(loDst, ax);
              move(hiDst, dx);
              emit("push", [dx]);
              emit("push", [ax]);
            }
            cachedBase = undefined;
            siIdx++;
            continue;
          }
        }
        // F55a: keep a cached wide field's shared scale in the high slice,
        // then push the two words directly from the same base.
        if (!preservesLegacyLirEncoding(lir) && nextSlice?.insts.length === 0 &&
            slice.insts.length === 3) {
          const [scale, lo, hi] = slice.insts;
          if (scale.kind === "mul" && formFor(scale.hintNodeId, scale.origin.nodeId) === "cache-index" &&
              lo.kind === "load-ind" && hi.kind === "load-ind" && !lo.volatile && !hi.volatile &&
              lo.width === 2 && hi.width === 2 && hi.disp === lo.disp + 2 &&
              sameValue(lo.addr, scale.dst) && sameValue(hi.addr, scale.dst) &&
              sole(hi.dst, arg) && sole(lo.dst, inst.args[nextSlice.argIndex]) &&
              !hasMemoryHint(lo) && !hasMemoryHint(hi)) {
            const base = value(scale.dst);
            if (base.kind === "reg16" && BASE_REGS.some(r => r === base.reg)) {
              origin = scale.origin;
              live = currentBlockInstLive.get(scale) ?? EMPTY_LIVE;
              const before = insts.length;
              selectInst(scale);
              for (const load of [hi, lo])
                emit("push", [{kind:"mem", width:2, base:base.reg as "bx" | "si" | "di", disp:load.disp}]);
              checkClobber(before);
              siIdx++;
              continue;
            }
          }
        }
        // A far pointer plus constant is one DX:AX argument, not two
        // independently staged words: load both, adjust AX, push the pair.
        const farOffset = rtlFarOffsetPair(lir, inst, slice, nextSlice);
        if (farOffset && !hasMemoryHint(farOffset.seg) && !hasMemoryHint(farOffset.off) &&
            !currentSliceFolded.has(farOffset.seg) && !currentSliceFolded.has(farOffset.off) &&
            !currentBlockSpecial.has(farOffset.seg) && !currentBlockSpecial.has(farOffset.off)) {
          const { seg, off } = farOffset;
          const ax = reg("ax"), dx = reg("dx");
          const frameOff = value(off.left), segSrc = value(seg.src);
          const offSrc = retainedOffset && retainedOffsetValid() &&
            same(retainedOffset.off, frameOff) && same(retainedOffset.seg, segSrc) ? reg("bx") : frameOff;
          const consumed = new Set([...operandLanes(value(seg.dst)), ...operandLanes(value(off.dst))]);
          const prefixLive = new Set([...(currentBlockInstLive.get(seg) ?? EMPTY_LIVE),
            ...(currentBlockInstLive.get(off) ?? EMPTY_LIVE)].filter(l => !consumed.has(l)));
          for (const l of afterCall) if (!resultLanes.has(l)) prefixLive.add(l);
          const k = (off.right as Extract<LirVal, { kind: "imm" }>).value;
          if (!intersects([...operandLanes(ax), ...operandLanes(dx)], prefixLive) &&
              !remaining.some(o => overlaps(ax, o) || overlaps(dx, o)) &&
              !overlaps(offSrc, dx) && !overlaps(segSrc, ax)) {
            origin = off.origin;
            parallelMoves([{ dst: ax, src: offSrc, width: 2 }, { dst: dx, src: segSrc, width: 2 }]);
            if (k !== 0) emit(off.op === "+" ? "add" : "sub", [ax, imm(k)]);
            emit("push", [dx]);
            emit("push", [ax]);
            cachedBase = undefined;
            siIdx++;
            continue;
          }
        }
        // Fast path: 32-bit `near-to-far` (ds/ss + imm/reg/stack-array, or preceded by load-global)
        // in RTL slice emits `push ds/ss` for the high word and `push imm/reg/[global]` directly.
        if (!preservesLegacyLirEncoding(lir) && nextSlice && nextSlice.insts.length === 0) {
          if (slice.insts.length === 1 && slice.insts[0].kind === "near-to-far" && !hasMemoryHint(slice.insts[0]) &&
              sameValue(slice.insts[0].dstHi, arg) && sameValue(slice.insts[0].dstLo, inst.args[nextSlice.argIndex])) {
            const ntf = slice.insts[0];
            const srcOp = value(ntf.src);
            if (srcOp.kind === "imm" || isRegister(srcOp) || (srcOp.kind === "mem" && srcOp.base === "bp" && !srcOp.index)) {
              if (isStackArrayVal(ntf.src) && srcOp.kind === "mem") {
                const ntfDead = new Set([...operandLanes(value(ntf.dstLo)), ...operandLanes(value(ntf.dstHi))]);
                live = new Set([...(currentBlockInstLive.get(ntf) ?? EMPTY_LIVE)].filter(l => !ntfDead.has(l)));
                const { tmp, save } = chooseScratch(2, remaining);
                if (!save) {
                  emit("lea", [tmp, srcOp]);
                  emit("push", [sreg(ntf.seg)]);
                  emit("push", [tmp]);
                } else {
                  emit("push", [sreg(ntf.seg)]);
                  scratch(2, remaining, t => { emit("lea", [t, srcOp]); emit("push", [t]); });
                }
              } else {
                emit("push", [sreg(ntf.seg)]);
                emit("push", [srcOp]);
              }
              siIdx++;
              continue;
            }
          }
          if (slice.insts.length === 2 &&
              slice.insts[0].kind === "mov" && (isAddrOfInst(slice.insts[0]) || isStackArrayVal(slice.insts[0].src)) &&
              slice.insts[1].kind === "near-to-far" && !hasMemoryHint(slice.insts[1]) &&
              sameValue(slice.insts[0].dst, slice.insts[1].src) &&
              sameValue(slice.insts[1].dstHi, arg) && sameValue(slice.insts[1].dstLo, inst.args[nextSlice.argIndex])) {
            const dstOp = value(slice.insts[0].dst), srcSlot = value(slice.insts[0].src);
            if (dstOp.kind === "reg16" && srcSlot.kind === "mem" && srcSlot.base === "bp" && !srcSlot.index) {
              emit("lea", [dstOp, srcSlot]);
              emit("push", [sreg(slice.insts[1].seg)]);
              emit("push", [dstOp]);
              siIdx++;
              continue;
            }
          }
          if (slice.insts.length === 2 &&
              slice.insts[0].kind === "load-global" && !slice.insts[0].volatile && slice.insts[0].width === 2 && !hasMemoryHint(slice.insts[0]) &&
              slice.insts[1].kind === "near-to-far" && !hasMemoryHint(slice.insts[1]) &&
              sole(slice.insts[0].dst, slice.insts[1].src) &&
              sameValue(slice.insts[1].dstHi, arg) && sameValue(slice.insts[1].dstLo, inst.args[nextSlice.argIndex])) {
            emit("push", [sreg(slice.insts[1].seg)]);
            emit("push", [{ kind: "mem", width: 2, disp: slice.insts[0].address }]);
            siIdx++;
            continue;
          }
          const cast = slice.insts.at(-1);
          const assignment = slice.insts.at(-2);
          if (cast?.kind === "near-to-far" && assignment?.kind === "alu" &&
              assignment.op === "+" && assignment.dst.kind === "var" &&
              sameValue(assignment.dst, cast.src) && same(value(assignment.dst), reg("cx")) &&
              sameValue(cast.dstHi, arg) && sameValue(cast.dstLo, inst.args[nextSlice.argIndex]) &&
              !hasMemoryHint(cast) &&
              slice.insts.slice(0, -1).every(part => !currentBlockSpecial.has(part) && !currentSliceFolded.has(part)) &&
              (slice.insts.length === 2 || slice.insts.length === 3 &&
                slice.insts[0].kind === "load-global" && !hasMemoryHint(slice.insts[0]) &&
                !slice.insts[0].volatile && sole(slice.insts[0].dst, assignment.left))) {
            for (const part of slice.insts.slice(0, -1)) {
              origin = part.origin;
              live = currentBlockInstLive.get(part) ?? EMPTY_LIVE;
              if (part === assignment && !hasMemoryHint(assignment) && !isStackArrayVal(assignment.left) &&
                  (isImm(value(assignment.right), 1) || isImm(value(assignment.right), 2))) {
                const base = value(assignment.left), cx = reg("cx");
                const ea = effectiveAddress(base, value(assignment.right));
                if (ea) emit("lea", [cx, ea]);
                else {
                  move(cx, base);
                  emit("inc", [cx]);
                  if (isImm(value(assignment.right), 2)) emit("inc", [cx]);
                }
              } else selectInst(part);
            }
            emit("push", [sreg(cast.seg)]);
            emit("push", [reg("cx")]);
            siIdx++;
            continue;
          }
          if (slice.insts.length === 3 &&
              slice.insts[0].kind === "load-global" && !slice.insts[0].volatile && slice.insts[0].width === 2 && !hasMemoryHint(slice.insts[0]) &&
              slice.insts[1].kind === "alu" && slice.insts[1].op === "+" && slice.insts[1].dst.width === 2 && slice.insts[1].right.kind === "imm" &&
              sole(slice.insts[0].dst, slice.insts[1].left) &&
              slice.insts[2].kind === "near-to-far" && !hasMemoryHint(slice.insts[2]) &&
              sole(slice.insts[1].dst, slice.insts[2].src) &&
              sameValue(slice.insts[2].dstHi, arg) && sameValue(slice.insts[2].dstLo, inst.args[nextSlice.argIndex])) {
            const dstOp = value(slice.insts[1].dst);
            if (dstOp.kind === "reg16") {
              selectInst(slice.insts[0]);
              selectInst(slice.insts[1]);
              emit("push", [sreg(slice.insts[2].seg)]);
              emit("push", [dstOp]);
              siIdx++;
              continue;
            }
          }
        }
        // Fast path: `(g = imm)` or `(local1 = local2 = ... = imm)` absorbed into an RTL slice emits
        // `sub ax, ax` (for 0) or `mov ax, imm`, followed by `mov [dst], ax; ...; push ax`.
        // F57c: also honor an explicit leading pinned-register zero/constant seed
        // (`(slot = (/* @casm form=sub-zero */ (cx_val = 0)))`) using that register.
        if (!preservesLegacyLirEncoding(lir) && slice.insts.length >= 1 && arg.kind === "imm" && arg.width === 2) {
          const immMemDsts: MirMemOperand[] = [];
          let pinnedSeed: { inst: Extract<LirInst, { kind: "mov" }>; reg: Register } | undefined;
          let allImmStores = true;
          for (let stIdx = 0; stIdx < slice.insts.length; stIdx++) {
            const st = slice.insts[stIdx];
            if (slice.insts.length === 1 && st.kind === "store-global" && !st.volatile && st.width === 2 &&
                st.src.kind === "imm" && st.src.value === arg.value && !hasMemoryHint(st)) {
              immMemDsts.push({ kind: "mem", width: 2, disp: st.address });
            } else if (stIdx === 0 && slice.insts.length >= 2 && st.kind === "mov" && !isAddrOfInst(st) &&
                st.dst.kind === "var" && st.dst.width === 2 && st.src.kind === "imm" && st.src.value === arg.value &&
                value(st.dst).kind === "reg16" &&
                (!hasMemoryHint(st) || (arg.value === 0 && formFor(st.hintNodeId, st.origin.nodeId) === "sub-zero" &&
                  !hints.peek("select", st.origin.nodeId, "pad")))) {
              pinnedSeed = { inst: st, reg: value(st.dst) as Register };
            } else if (st.kind === "mov" && !isAddrOfInst(st) && st.dst.kind === "var" &&
                st.dst.width === 2 && st.src.kind === "imm" && st.src.value === arg.value &&
                !hasMemoryHint(st) && value(st.dst).kind === "mem") {
              immMemDsts.push(value(st.dst) as MirMemOperand);
            } else {
              allImmStores = false;
              break;
            }
          }
          const expectedMemCount = slice.insts.length - (pinnedSeed ? 1 : 0);
          if (allImmStores && immMemDsts.length === expectedMemCount && immMemDsts.length >= 1) {
            live = currentBlockInstLive.get(slice.insts[0]) ?? EMPTY_LIVE;
            const scratchPick = pinnedSeed
              ? (!remaining.some(o => overlaps(pinnedSeed!.reg, o)) ? { tmp: pinnedSeed.reg, save: undefined } : undefined)
              : chooseScratch(2, remaining);
            if (scratchPick && !scratchPick.save) {
              const tmp = scratchPick.tmp;
              if (pinnedSeed) takeForm(pinnedSeed.inst.hintNodeId, pinnedSeed.inst.origin.nodeId);
              const beforeStores = insts.length;
              if (arg.value === 0) emit(defaultRegDir === "r" ? "sub" : "xor", [tmp, tmp]);
              else emit("mov", [tmp, imm(arg.value)]);
              for (const dstMem of immMemDsts) emit("mov", [dstMem, tmp]);
              emit("push", [tmp]);
              checkClobber(beforeStores);
              continue;
            }
          }
        }
        // RTL far pointer argument read from a global whose ES:base pair is
        // still resident: both one-load slices become `push es; push base`.
        if (!preservesLegacyLirEncoding(lir) && nextSlice?.argIndex === i - 1 && i - 1 >= layout.registers.length &&
            !hoistedCallImmArgs.get(inst)?.has(i - 1) && slice.insts.length === 1 && nextSlice.insts.length === 1) {
          const [hi, lo] = [slice.insts[0], nextSlice.insts[0]];
          if (hi.kind === "load-global" && lo.kind === "load-global" && !hi.volatile && !lo.volatile &&
              hi.width === 2 && lo.width === 2 && ((lo.address + 2) & 0xffff) === (hi.address & 0xffff) &&
              !hasMemoryHint(hi) && !hasMemoryHint(lo) &&
              sameValue(hi.dst, arg) && sameValue(lo.dst, inst.args[i - 1]) &&
              pushCachedFarGlobal({ kind: "mem", width: 2, disp: lo.address }, { kind: "mem", width: 2, disp: hi.address })) {
            siIdx++;
            continue;
          }
        }
        const sliceStart = insts.length;
        const pinnedConstantStore = rtlPinnedConstantStore(lir,hints,slice);
        if ((layout.registers.length || compactWordArgs || ternaryMergeCalls.has(inst) &&
            slice.insts[0]?.kind === "load-global" && sole(slice.insts[0].dst, arg) ||
            !preservesLegacyLirEncoding(lir) && hints.peek("lir", inst.origin.nodeId, "order") === "rtl" &&
            slice.insts[0]?.kind === "load-global" && sole(slice.insts[0].dst, arg) &&
            rtlPlan.argSlices.some(s => s.insts.some(n => n.kind === "load-ind") ||
              inst.stage === "after-push" && rtlPinnedConstantStore(lir,hints,s))) && slice.insts.length === 1 &&
            (slice.insts[0].kind === "load-global" || slice.insts[0].kind === "load-ind") &&
            slice.insts[0].width === 2 && !slice.insts[0].volatile && !hasMemoryHint(slice.insts[0]) &&
            sameValue(slice.insts[0].dst, arg) &&
            (slice.insts[0].kind === "load-global" || (!preservesLegacyLirEncoding(lir) && directMem(slice.insts[0]) !== undefined))) {
          const pushMem = slice.insts[0].kind === "load-global"
            ? ({ kind: "mem", width: 2, disp: slice.insts[0].address } as MirMemOperand)
            : directMem(slice.insts[0])!;
          emit("push", [pushMem]);
          continue;
        }
        let pushedDirect = false;
        for (let si = 0; si < slice.insts.length; si++) {
          const sinst = slice.insts[si];
          origin = sinst.origin;
          live = currentBlockInstLive.get(sinst) ?? EMPTY_LIVE;
          const before = insts.length;
          // Skip instructions already folded into a later instruction inside this
          // same slice (e.g., `load-global` folded into a nested call's `push [addr]`
          // or `cmp-val` folded into a borrow-mask `special` emitter).
          if (currentSliceFolded.has(sinst)) continue;
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "near-to-far" &&
              si === slice.insts.length - 1 && nextSlice?.insts.length === 0 &&
              sameValue(sinst.dstHi, arg) && sameValue(sinst.dstLo, inst.args[nextSlice.argIndex]) &&
              sole(sinst.dstHi, arg) && sole(sinst.dstLo, inst.args[nextSlice.argIndex]) &&
              same(value(sinst.src), reg("cx")) && !hasMemoryHint(sinst)) {
            emit("push", [sreg(sinst.seg)]);
            emit("push", [reg("cx")]);
            pushedDirect = true;
            siIdx++;
            break;
          }
          const innerCall = slice.insts[si + 1];
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "mov" && !isAddrOfInst(sinst) &&
              (sameValue(sinst.dst, arg) || sinst.dst.kind === "vreg" &&
                uses.get(sinst.dst.id) === 2 && slice.insts.slice(si + 2).some(n =>
                  instEffects(n).uses.some(u => sameValue(u, sinst.dst)))) &&
              sinst.src.kind === "var" && value(sinst.src).kind !== "mem" &&
              innerCall?.kind === "alu" && (innerCall.op === "+" || innerCall.op === "-") &&
              sameValue(innerCall.dst, sinst.src) && sameValue(innerCall.left, sinst.dst) &&
              innerCall.right.kind === "imm" && innerCall.right.value === 1 &&
              !hasMemoryHint(sinst) && !hasMemoryHint(innerCall)) {
            move(value(sinst.dst), value(sinst.src));
            emit(innerCall.op === "+" ? "inc" : "dec", [value(sinst.src)]);
            checkClobber(before);
            si++;
            continue;
          }
          if (sinst.kind === "load-global" && innerCall?.kind === "call" &&
              foldedCallArgs.get(innerCall)?.includes(sinst)) {
            continue;
          }
          if (!preservesLegacyLirEncoding(lir) &&
              ((sinst.kind === "load-global" && !sinst.volatile && sinst.width === 1) ||
               (sinst.kind === "load-far" && sinst.width === 1) ||
               (sinst.kind === "load-ind" && !sinst.volatile && sinst.width === 1 && !currentBlockSpecial.has(sinst))) &&
              !hasMemoryHint(sinst) && si + 1 < slice.insts.length) {
            const nxt = slice.insts[si + 1];
            if (nxt.kind === "extend" && nxt.mode === "zext" && nxt.src.width === 1 && nxt.dst.width === 2 &&
                sole(sinst.dst, nxt.src) && !currentSliceFolded.has(nxt) && !currentBlockSpecial.has(nxt) &&
                !hasMemoryHint(nxt)) {
              const dst16 = value(nxt.dst);
              if (dst16.kind === "reg16" && REG16_LOW8[dst16.reg]) {
                const low = REG16_LOW8[dst16.reg]!, high = reg((low[0] + "h") as Reg8);
                origin = nxt.origin;
                live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                if (sinst.kind === "load-global") {
                  move(reg(low), { kind: "mem", width: 1, disp: sinst.address });
                } else if (sinst.kind === "load-ind") {
                  withFoldMem(sinst, [reg(low)], mem => move(reg(low), mem));
                } else {
                  selectFar(sinst, mem => move(reg(low), mem), currentBlockExplicitFarPairs.get(sinst));
                }
                emit(defaultRegDir === "r" ? "sub" : "xor", [high, high]);
                elidableZextHighZeros.add(insts.at(-1)!);
                checkClobber(before);
                si++;
                continue;
              }
            }
          }
          if (deferFarLoadArg(sinst, innerCall)) {
            checkClobber(before);
            continue;
          }
          // A zero-extended byte plus a bounded constant cannot carry
          // into the high word. The two adjacent outgoing words can use
          // an immediate high word and a normal 16-bit add for the low.
          if (!preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" &&
              nextSlice && nextSlice.insts.length === 0 && si === slice.insts.length - 1 &&
              sinst.kind === "alu-pair" && sinst.op === "add" &&
              sole(sinst.dstHi, arg) && sole(sinst.dstLo, inst.args[nextSlice.argIndex]) &&
              isImm(value(sinst.leftHi), 0) && isImm(value(sinst.rightHi), 0) &&
              sinst.rightLo.kind === "imm" && sinst.rightLo.value >= 0 &&
              sinst.rightLo.value <= 0xffff - 0xff && !hasMemoryHint(sinst) &&
              !currentBlockSpecial.has(sinst) && sinst.leftLo.kind === "vreg" &&
              slice.insts.slice(0, si).some(part => part.kind === "extend" &&
                part.mode === "zext" && part.src.width === 1 && sameValue(part.dst, sinst.leftLo))) {
            emit("push", [imm(0)], defaultRegDir === "r" ? { immWidth: 1 } : undefined);
            selectAlu({ kind: "alu", op: "+", dst: sinst.dstLo,
              left: sinst.leftLo, right: sinst.rightLo, evalOrder: "ltr", origin: sinst.origin });
            emit("push", [value(sinst.dstLo)]);
            checkClobber(before);
            pushedDirect = true;
            siIdx++;
            break;
          }
          // A preselected far-pair load normally runs its special emitter
          // before the trailing-load push fold. In a deferred mixed call,
          // consume the existing ES:base proof before that emitter stages
          // the word in a register.
          if (!preservesLegacyLirEncoding(lir) && deferredRegArgSetup.has(inst) &&
              !explicitEsLive && farBaseCache && si === slice.insts.length - 1 &&
              sinst.kind === "load-far" && sinst.width === 2 && sole(sinst.dst, arg) &&
              !hasMemoryHint(sinst)) {
            const segNode = [sinst.hintNodeId, sinst.origin.nodeId].find(n =>
              n !== undefined && hints.peek("select", n, "seg"));
            const segHint = segNode === undefined ? undefined : hints.peek("select", segNode, "seg");
            const pair = currentBlockExplicitFarPairs.get(sinst);
            const off = pair?.off ?? value(sinst.off), seg = pair?.seg ?? value(sinst.seg);
            const cache = farBaseCache;
            if ((segHint === "reuse" || !segHint && reuseFarBase) &&
                (!currentBlockSpecial.has(sinst) || pair) &&
                same(cache.off, off) && same(cache.seg, seg) &&
                (cache.key === segmentKey(sinst.segKeyId).identity ||
                  cache.privateFrame || pair && cache.globalPair)) {
              const mem: MirMemOperand = { kind: "mem", width: 2, seg: "es",
                base: cache.base.reg as "bx" | "si" | "di", disp: sinst.disp };
              if (!validateMirEffectiveAddress(mem)) {
                if (segNode !== undefined) hints.consume("select", segNode, "seg");
                emit("push", [mem]);
                pushedDirect = true;
                break;
              }
            }
          }
          // A resident base needs no scratch or intermediate data
          // register. Let the normal far selector establish ES while
          // consuming the word directly with the outgoing stack push.
          if (!preservesLegacyLirEncoding(lir) && !explicitEsLive &&
              si === slice.insts.length - 1 && sinst.kind === "load-far" &&
              sinst.width === 2 && sole(sinst.dst, arg) && !hasMemoryHint(sinst) &&
              !currentBlockSpecial.has(sinst) && !currentBlockExplicitFarPairs.has(sinst) &&
              ![sinst.hintNodeId, sinst.origin.nodeId].some(n => n !== undefined && hints.peek("select", n, "seg") === "ds")) {
            const off = value(sinst.off), seg = value(sinst.seg);
            if (off.kind === "reg16" && BASE_REGS.some(r => r === off.reg) &&
                (seg.kind === "reg16" || seg.kind === "mem" && seg.width === 2) &&
                !validateMirEffectiveAddress({kind:"mem", width:2, seg:"es",
                  base:off.reg as "bx" | "si" | "di", disp:sinst.disp})) {
              selectFar(sinst, mem => emit("push", [mem]));
              checkClobber(before);
              pushedDirect = true;
              break;
            }
          }
          const sliceSpecial = currentBlockSpecial.get(sinst);
          // F43a: a trailing word read through a global far-pointer pair
          // (whose paired load-global words are already slice-folded) tries
          // the direct `les; push word [es:base+disp]` fast path below first;
          // the pair special remains the fallback when no scratch base fits.
          const farPushFirst = Boolean(sliceSpecial) && !preservesLegacyLirEncoding(lir) &&
            si === slice.insts.length - 1 && sinst.kind === "load-far" && sinst.width === 2 &&
            sameValue(sinst.dst, arg) && !hasMemoryHint(sinst) && !explicitEsLive &&
            currentBlockExplicitFarPairs.has(sinst);
          if (sliceSpecial && !farPushFirst) {
            sliceSpecial();
            checkClobber(before);
            continue;
          }
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "near-to-far" &&
              si === slice.insts.length - 1 && sameValue(sinst.dstHi, arg) && !hasMemoryHint(sinst)) {
            if (sinst.seg === "es" && !esDefined) {
              failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
            }
            moveVal(value(sinst.dstLo), sinst.src);
            emit("push", [sreg(sinst.seg)]);
            pushedDirect = true;
            break;
          }
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "intrinsic" &&
              (sinst.name === "dos_get_ds" || sinst.name === "dos_get_es" || sinst.name === "dos_get_ss") &&
              si === slice.insts.length - 1 && sinst.dst && sameValue(sinst.dst, arg) && !hasMemoryHint(sinst)) {
            if (sinst.name === "dos_get_es" && !esDefined) {
              failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
            }
            emit("push", [sreg(sinst.name === "dos_get_ds" ? "ds" : sinst.name === "dos_get_ss" ? "ss" : "es")]);
            pushedDirect = true;
            break;
          }
          // Fast path: trailing `dos_es_load16` (with optional preceding `alu + imm` inside slice)
          // folded directly into `push word [es:base+disp]`.
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "intrinsic" && sinst.name === "dos_es_load16" &&
              si === slice.insts.length - 1 && sinst.dst && sameValue(sinst.dst, arg) && !hasMemoryHint(sinst)) {
            const baseOp = value(sinst.args[0]);
            if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
              emit("push", [{ kind: "mem", width: 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 }]);
              pushedDirect = true;
              break;
            }
          }
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "alu" && sinst.op === "+" && sinst.dst.width === 2 &&
              ((sinst.left.kind === "imm") !== (sinst.right.kind === "imm")) &&
              si + 1 === slice.insts.length - 1 && slice.insts[si + 1].kind === "intrinsic" &&
              (slice.insts[si + 1] as Extract<LirInst, { kind: "intrinsic" }>).name === "dos_es_load16" &&
              !hasMemoryHint(sinst) && !hasMemoryHint(slice.insts[si + 1])) {
            const esLd = slice.insts[si + 1] as Extract<LirInst, { kind: "intrinsic" }>;
            if (esLd.dst && sole(sinst.dst, esLd.args[0]) && sameValue(esLd.dst, arg)) {
              const immSide = sinst.left.kind === "imm" ? sinst.left : (sinst.right as Extract<LirVal, { kind: "imm" }>);
              const baseOp = value(sinst.left.kind === "imm" ? sinst.right : sinst.left);
              if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
                const mem: MirMemOperand = { kind: "mem", width: 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: (immSide.value << 16) >> 16 };
                if (!validateMirEffectiveAddress(mem)) {
                  emit("push", [mem]);
                  pushedDirect = true;
                  break;
                }
              }
            }
          }
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "mov" && !isAddrOfInst(sinst) &&
              slice.insts[si + 1]?.kind === "intrinsic" &&
              (slice.insts[si + 1] as Extract<LirInst, { kind: "intrinsic" }>).name === "dos_set_es" &&
              !hasMemoryHint(sinst) && !hasMemoryHint(slice.insts[si + 1])) {
            const setEs = slice.insts[si + 1] as Extract<LirInst, { kind: "intrinsic" }>;
            const dst = value(sinst.dst), loOp = value(sinst.src), hiOp = value(setEs.args[0]);
            if (dst.kind === "reg16" && loOp.kind === "mem" && hiOp.kind === "mem" &&
                loOp.base === "bp" && hiOp.base === "bp" && !loOp.index && !hiOp.index &&
                loOp.width === 2 && hiOp.width === 2 && hiOp.disp === loOp.disp + 2) {
              emit("les", [dst, loOp]);
              currentEs = UNKNOWN_ES;
              esDefined = true;
              explicitEsLive = true;
              farBaseCache = undefined;
              checkClobber(before);
              si++;
              continue;
            }
          }
          // Fast path: trailing 2-byte indirect load feeding a nested call inside an RTL slice
          // folds directly into `push word [base+disp]` via deferredEsLoadArgs.
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "load-ind" && !sinst.volatile &&
              sinst.width === 2 && !hasMemoryHint(sinst) &&
              slice.insts[si + 1]?.kind === "call") {
            const nestedCall = slice.insts[si + 1] as Extract<LirInst, { kind: "call" }>;
            const addrOp = value(sinst.addr);
            if (!nestedCall.indirect && nestedCall.callLayout.registers.length === 0 &&
                nestedCall.args.length === 1 && sole(sinst.dst, nestedCall.args[0]) &&
                addrOp.kind === "reg16" && (addrOp.reg === "bx" || addrOp.reg === "si" || addrOp.reg === "di")) {
              const m = deferredEsLoadArgs.get(nestedCall) ?? new Map<number, MirMemOperand>();
              m.set(0, { kind: "mem", width: 2, base: addrOp.reg, disp: sinst.disp });
              deferredEsLoadArgs.set(nestedCall, m);
              continue;
            }
          }
          // Fast path: trailing 2-byte far load with a live matching ES:base cache
          // (or fresh contiguous far-pointer pair) folds directly into `push word [es:base+disp]`.
          if (!preservesLegacyLirEncoding(lir) && si === slice.insts.length - 1 &&
              sinst.kind === "load-far" && sinst.width === 2 && sameValue(sinst.dst, arg) &&
              !hasMemoryHint(sinst) && !explicitEsLive) {
            const fOff = value(sinst.off), fSeg = value(sinst.seg);
            const fKey = segmentKey(sinst.segKeyId);
            const fSegHint = hints.peek("select", sinst.hintNodeId ?? sinst.origin.nodeId, "seg");
            // An explicit `seg=es` asks for a reload: the pair fast path
            // never answers it from the cached ES:base.
            if (!(farPushFirst && fSegHint !== undefined) &&
                farBaseCache && same(farBaseCache.off, fOff) && same(farBaseCache.seg, fSeg) &&
                (farBaseCache.key === fKey.identity || farBaseCache.privateFrame || farBaseCache.globalPair)) {
              const fMem: MirMemOperand = {
                kind: "mem", width: 2, seg: "es",
                base: farBaseCache.base.reg as "bx" | "si" | "di", disp: sinst.disp,
              };
              if (!validateMirEffectiveAddress(fMem)) {
                emit("push", [fMem]);
                pushedDirect = true;
                break;
              }
            }
            const fPair = currentBlockExplicitFarPairs.get(sinst);
            const pOff = fPair ? fPair.off : fOff;
            const pSeg = fPair ? fPair.seg : fSeg;
            const isContigPair = pOff.kind === "mem" && pSeg.kind === "mem" &&
              pOff.base === pSeg.base && (pOff.base === "bp" || (pOff.base === undefined && pOff.disp >= 0 && pOff.disp <= 65532)) &&
              !pOff.index && !pSeg.index && pOff.seg === pSeg.seg && pOff.width === 2 && pSeg.width === 2 &&
              pSeg.disp === pOff.disp + 2;
            if (isContigPair && fSegHint !== "ds" && fSegHint !== "reuse" &&
                (!farPushFirst || fSegHint === undefined || fSegHint === "es")) {
              const preserveOffset = farBaseCache?.privateFrame && farBaseCache.base.reg === "bx" &&
                !same(farBaseCache.off, pOff) && futureOffsetUses(siIdx + 1, farBaseCache.off, farBaseCache.seg) &&
                hints.peek("lir", inst.origin.nodeId, "order") === "rtl";
              // Do not grow the prologue for a one-byte saving: use SI
              // only when the existing frame already preserves it.
              const siFree = alloc.frameContract.saves.includes("si") &&
                !intersects(lanesOfReg("si"), protectedLanes()) &&
                !intersects(lanesOfReg("si"), reservedScratch) &&
                ![pOff, pSeg, ...remaining].some(o => overlaps(o, reg("si")));
              if (preserveOffset && siFree && farBaseCache) {
                retainedOffset = { off: farBaseCache.off, seg: farBaseCache.seg, from: insts.length };
              }
              const { tmp, save } = preserveOffset && siFree ? { tmp: reg("si"), save: undefined } :
                chooseScratch(2, [pOff, pSeg], BASE_REGS);
              if (!save && (tmp.reg === "bx" || tmp.reg === "si" || tmp.reg === "di")) {
                const fMem: MirMemOperand = { kind: "mem", width: 2, seg: "es", base: tmp.reg, disp: sinst.disp };
                if (!validateMirEffectiveAddress(fMem)) {
                  if (farPushFirst && fSegHint === "es") {
                    // Consumed exactly as selectFarInstruction would.
                    if (sinst.hintNodeId === undefined || !hints.consume("select", sinst.hintNodeId, "seg"))
                      hints.consume("select", sinst.origin.nodeId, "seg");
                  }
                  emit("les", [tmp, pOff]);
                  esDefined = true;
                  currentEs = holdsEs(fKey);
                  const globalPair = pOff.base === undefined;
                  farBaseCache = {
                    base: tmp, off: pOff, seg: pSeg, key: fKey.identity, globalPair,
                    privateFrame: fPair ? Boolean(fPair.privateFrame) : privateWord(sinst.off, pOff) && privateWord(sinst.seg, pSeg),
                  };
                  emit("push", [fMem]);
                  pushedDirect = true;
                  break;
                }
              }
            }
          }
          if (farPushFirst) {
            sliceSpecial!();
            checkClobber(before);
            continue;
          }
          // Fast path: trailing 2-byte indirect load folded directly into `push word [base+disp]`.
          if (si === slice.insts.length - 1 && sinst.kind === "load-ind" &&
              sinst.width === 2 && sameValue(sinst.dst, arg) && !hasMemoryHint(sinst)) {
            const addrOp = value(sinst.addr);
            if (isStackArrayVal(sinst.addr) && addrOp.kind === "mem" && addrOp.base === "bp" && !addrOp.index) {
              emit("push", [{ kind: "mem", width: 2, base: "bp", disp: addrOp.disp + sinst.disp }]);
              pushedDirect = true;
              break;
            }
            if (sinst.addr.kind === "var" && cachedBase?.kind === "var" && cachedBase.varId === sinst.addr.varId) {
              emit("push", [{ kind: "mem", width: 2, base: cachedBase.reg, disp: sinst.disp }]);
              pushedDirect = true;
              break;
            }
            if (addrOp.kind === "reg16" && (addrOp.reg === "bx" || addrOp.reg === "si" || addrOp.reg === "di")) {
              emit("push", [{ kind: "mem", width: 2, base: addrOp.reg, disp: sinst.disp }]);
              pushedDirect = true;
              break;
            }
            const { tmp, save } = chooseScratch(2, [addrOp], BASE_REGS);
            if (!save && (tmp.reg === "bx" || tmp.reg === "si" || tmp.reg === "di")) {
              move(tmp, addrOp);
              cachedBase = sinst.addr.kind === "var" ? { reg: tmp.reg, kind: "var", varId: sinst.addr.varId } : undefined;
              emit("push", [{ kind: "mem", width: 2, base: tmp.reg, disp: sinst.disp }]);
              pushedDirect = true;
              break;
            }
          }
          const nextInst = slice.insts[si + 1];
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "alu" && sinst.op === "+" && sinst.dst.width === 2 &&
              (nextInst?.kind === "load-ind" || nextInst?.kind === "store-ind") &&
              !hasMemoryHint(sinst) && !hasMemoryHint(nextInst) &&
              sole(sinst.dst, nextInst.addr)) {
            let mem: MirMemOperand | undefined;
            if ((sinst.left.kind === "imm") !== (sinst.right.kind === "imm")) {
              const immSide = sinst.left.kind === "imm" ? sinst.left : (sinst.right as Extract<LirVal, { kind: "imm" }>);
              const baseOp = value(sinst.left.kind === "imm" ? sinst.right : sinst.left);
              if (baseOp.kind === "reg16" && (baseOp.reg === "bx" || baseOp.reg === "si" || baseOp.reg === "di")) {
                const disp = ((immSide.value + nextInst.disp) << 16) >> 16;
                const cand: MirMemOperand = { kind: "mem", width: nextInst.width, base: baseOp.reg, disp };
                if (!validateMirEffectiveAddress(cand)) mem = cand;
              }
            } else if (isStackArrayVal(sinst.left) || isStackArrayVal(sinst.right)) {
              const arr = isStackArrayVal(sinst.left) ? sinst.left : sinst.right;
              const slot = value(arr);
              const offOp = value(arr === sinst.left ? sinst.right : sinst.left);
              if (slot.kind === "mem" && slot.base === "bp" && !slot.index &&
                  offOp.kind === "reg16" && (offOp.reg === "si" || offOp.reg === "di")) {
                const cand: MirMemOperand = { kind: "mem", width: nextInst.width, base: "bp", index: offOp.reg, disp: slot.disp + nextInst.disp };
                if (!validateMirEffectiveAddress(cand)) mem = cand;
              }
            } else {
              const ea = effectiveAddress(value(sinst.left), value(sinst.right));
              if (ea && ea.base === "bx" && ea.index) {
                const cand: MirMemOperand = { ...ea, width: nextInst.width, disp: nextInst.disp };
                if (!validateMirEffectiveAddress(cand)) mem = cand;
              }
            }
            if (mem) {
              if (nextInst.kind === "store-ind") {
                origin = nextInst.origin;
                live = currentBlockInstLive.get(nextInst) ?? EMPTY_LIVE;
                move(mem, value(nextInst.src));
                checkClobber(before);
                si++;
                continue;
              }
              if (si + 1 === slice.insts.length - 1 && nextInst.width === 2 && sameValue(nextInst.dst, arg)) {
                origin = nextInst.origin;
                live = currentBlockInstLive.get(nextInst) ?? EMPTY_LIVE;
                emit("push", [mem]);
                pushedDirect = true;
                break;
              }
              const extInst = slice.insts[si + 2];
              if (nextInst.width === 1 && extInst?.kind === "extend" && extInst.mode === "zext" &&
                  sole(nextInst.dst, extInst.src) && !hasMemoryHint(extInst)) {
                const dst16 = value(extInst.dst);
                if (dst16.kind === "reg16" && REG16_LOW8[dst16.reg]) {
                  origin = extInst.origin;
                  live = currentBlockInstLive.get(extInst) ?? EMPTY_LIVE;
                  const low = REG16_LOW8[dst16.reg]!, high = reg((low[0] + "h") as Reg8);
                  move(reg(low), mem);
                  emit(defaultRegDir === "r" ? "sub" : "xor", [high, high]);
                  elidableZextHighZeros.add(insts.at(-1)!);
                  checkClobber(before);
                  si += 2;
                  continue;
                }
              }
              origin = nextInst.origin;
              live = currentBlockInstLive.get(nextInst) ?? EMPTY_LIVE;
              move(value(nextInst.dst), mem);
              checkClobber(before);
              si++;
              continue;
            }
          }
          // F57f: a single-use frame-slot snapshot `[mov vreg, [bp+disp]]` inside
          // an RTL argument slice pushes `word [bp+disp]` directly (-1 B).
          if (!preservesLegacyLirEncoding(lir) && slice.insts.length === 1 &&
              sinst.kind === "mov" && !isAddrOfInst(sinst) && sinst.src.kind === "var" &&
              sameValue(sinst.dst, arg) && arg.kind === "vreg" && uses.get(arg.id) === 1 &&
              !hasMemoryHint(sinst)) {
            const mem = value(sinst.src);
            if (mem.kind === "mem" && mem.base === "bp" && !mem.index && mem.width === 2) {
              emit("push", [mem]);
              pushedDirect = true;
              continue;
            }
          }
          // Consume a private frame local's old value before updating its slot.
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "mov" && !isAddrOfInst(sinst) &&
              sinst.src.kind === "var" && sameValue(sinst.dst, arg) &&
              si + 2 === slice.insts.length && !hasMemoryHint(sinst)) {
            const al = slice.insts[si + 1], mem = value(sinst.src);
            if (al.kind === "alu" && (al.op === "+" || al.op === "-") &&
                sameValue(al.dst, sinst.src) && sameValue(al.left, arg) &&
                al.right.kind === "imm" && al.right.value === 1 &&
                mem.kind === "mem" && mem.base === "bp" && !mem.index && mem.width === 2 &&
                !addressTakenVars(lir).has(sinst.src.varId) &&
                arg.kind === "vreg" && uses.get(arg.id) === 2 &&
                (!hasMemoryHint(al) || formFor(al.hintNodeId, al.origin.nodeId) === (al.op === "+" ? "inc" : "dec")) &&
                ![al.hintNodeId, al.origin.nodeId].some(n => n !== undefined && hints.peek("select", n, "pad"))) {
              takeForm(al.hintNodeId, al.origin.nodeId);
              emit("push", [mem]);
              emit(al.op === "+" ? "inc" : "dec", [mem]);
              pushedDirect = true;
              si++;
              continue;
            }
          }
          // Fast path: post-inc/dec global RMW inside RTL slice `[load-global(addr)->v1, alu(+/- imm), store-global(addr)]`
          // lowers directly to `mov dst(v1), [addr]; inc/dec/add/sub [addr]`.
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "load-global" && !sinst.volatile &&
              !hasMemoryHint(sinst) && si + 2 < slice.insts.length) {
            const al = slice.insts[si + 1], st = slice.insts[si + 2];
            if (al.kind === "alu" && (al.op === "+" || al.op === "-") &&
                sameValue(al.left, sinst.dst) && al.right.kind === "imm" &&
                al.dst.kind === "vreg" && uses.get(al.dst.id) === 1 &&
                st.kind === "store-global" && !st.volatile && !hasMemoryHint(st) &&
                st.address === sinst.address && st.width === sinst.width && sameValue(st.src, al.dst)) {
              const dst = value(sinst.dst);
              const mem: MirMemOperand = { kind: "mem", width: sinst.width, disp: sinst.address };
              move(dst, mem);
              const rmwForm = takeForm(al.hintNodeId, al.origin.nodeId);
              if (al.right.value === 1 && (!rmwForm || rmwForm.value === (al.op === "+" ? "inc" : "dec"))) {
                emit(al.op === "+" ? "inc" : "dec", [mem]);
              } else {
                selectAlu(al, rmwForm, { dst: mem, left: mem, right: value(al.right) });
              }
              checkClobber(before);
              si += 2;
              continue;
            }
          }
          // F32-D: Fold `[load-global(w=2, !volatile), alu(+|-|&|||^)]`,
          // `[load-global(w=2, !volatile), mul(w=2)]`, and
          // `[load-global(w=1, !volatile) | load-far(w=1), extend(zext, 1->2)]`
          // directly inside `order=rtl` stack-arg slices.
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "load-global" && !sinst.volatile &&
              sinst.width === 2 && !hasMemoryHint(sinst) && si + 1 < slice.insts.length) {
            const nxt = slice.insts[si + 1];
            const gmem: MirMemOperand = { kind: "mem", width: 2, disp: sinst.address };
            if (nxt.kind === "alu" && ["+", "-", "&", "|", "^"].includes(nxt.op) && nxt.dst.width === 2 &&
                !currentSliceFolded.has(nxt) && !currentBlockSpecial.has(nxt) && !hasMemoryHint(nxt)) {
              const side = sole(sinst.dst, nxt.right) ? "right"
                : (nxt.op !== "-" && sole(sinst.dst, nxt.left)) ? "left" : undefined;
              const otherVal = side === "right" ? nxt.left : side === "left" ? nxt.right : undefined;
              const otherOp = otherVal ? value(otherVal) : undefined;
              const dstOp = value(nxt.dst);
              if (side && otherOp && otherOp.kind !== "imm" && (isRegister(otherOp) || isRegister(dstOp))) {
                origin = nxt.origin;
                live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                selectAlu(nxt, takeForm(nxt.hintNodeId, nxt.origin.nodeId), { left: otherOp, right: gmem });
                checkClobber(before);
                si++;
                continue;
              }
            } else if (nxt.kind === "mul" && nxt.dst.width === 2 &&
                !currentSliceFolded.has(nxt) && !currentBlockSpecial.has(nxt)) {
              const otherVal = sole(sinst.dst, nxt.right) ? nxt.left
                : sole(sinst.dst, nxt.left) ? nxt.right : undefined;
              const mulForm = formFor(nxt.hintNodeId, nxt.origin.nodeId);
              if (otherVal) {
                const dstOp = value(nxt.dst), otherOp = value(otherVal);
                if (otherOp.kind === "imm" && dstOp.kind === "reg16" && (!mulForm || mulForm === "imul")) {
                  origin = nxt.origin;
                  live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                  takeForm(nxt.hintNodeId, nxt.origin.nodeId);
                  emit("imul", [dstOp, gmem, otherOp]);
                  checkClobber(before);
                  si++;
                  continue;
                }
                if (!mulForm && same(otherOp, reg("ax"))) {
                  origin = nxt.origin;
                  live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                  implicit(dstOp, reg("ax"), ["ax", "dx"], [otherOp], () => {
                    move(reg("ax"), otherOp);
                    emit(nxt.signed ? "imul" : "mul", [gmem]);
                  });
                  checkClobber(before);
                  si++;
                  continue;
                }
              }
            }
          }
          if (!preservesLegacyLirEncoding(lir) &&
              ((sinst.kind === "load-global" && !sinst.volatile && sinst.width === 1) ||
               (sinst.kind === "load-far" && sinst.width === 1)) &&
              !hasMemoryHint(sinst) && si + 1 < slice.insts.length) {
            const nxt = slice.insts[si + 1];
            if (nxt.kind === "extend" && nxt.mode === "zext" && nxt.src.width === 1 && nxt.dst.width === 2 &&
                sole(sinst.dst, nxt.src) && !currentSliceFolded.has(nxt) && !currentBlockSpecial.has(nxt) &&
                !hasMemoryHint(nxt)) {
              const dst16 = value(nxt.dst);
              if (dst16.kind === "reg16" && REG16_LOW8[dst16.reg]) {
                const low = REG16_LOW8[dst16.reg]!, high = reg((low[0] + "h") as Reg8);
                origin = nxt.origin;
                live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                if (sinst.kind === "load-global") {
                  move(reg(low), { kind: "mem", width: 1, disp: sinst.address });
                } else {
                  selectFar(sinst, mem => move(reg(low), mem), currentBlockExplicitFarPairs.get(sinst));
                }
                emit(defaultRegDir === "r" ? "sub" : "xor", [high, high]);
                elidableZextHighZeros.add(insts.at(-1)!);
                checkClobber(before);
                si++;
                continue;
              }
            }
          }
          if (sinst.kind === "load-global" && !sinst.volatile && sinst.width === 2 && !hasMemoryHint(sinst)) {
            const dst = value(sinst.dst);
            if (dst.kind === "reg16" && cachedBase?.kind === "global" &&
                cachedBase.address === sinst.address && cachedBase.reg === dst.reg) {
              continue;
            }
            selectInst(sinst);
            if (dst.kind === "reg16" && (dst.reg === "bx" || dst.reg === "si" || dst.reg === "di")) {
              cachedBase = { reg: dst.reg, kind: "global", address: sinst.address };
            } else {
              checkClobber(before);
            }
          } else if (sinst.kind === "load-ind" && !hasMemoryHint(sinst) && isStackArrayVal(sinst.addr)) {
            const addrOp = value(sinst.addr) as MirMemOperand;
            move(value(sinst.dst), { ...addrOp, width: sinst.width, disp: addrOp.disp + sinst.disp });
            checkClobber(before);
          } else if (sinst.kind === "load-ind" && !hasMemoryHint(sinst) && sinst.addr.kind === "var" &&
              value(sinst.addr).kind === "mem") {
            if (cachedBase?.kind === "var" && cachedBase.varId === sinst.addr.varId) {
              move(value(sinst.dst), { kind: "mem", width: sinst.width, base: cachedBase.reg, disp: sinst.disp });
              checkClobber(before);
            } else {
              const addrOp = value(sinst.addr), dstOp = value(sinst.dst);
              const { tmp, save } = chooseScratch(2, [addrOp, dstOp], BASE_REGS);
              if (!save && (tmp.reg === "bx" || tmp.reg === "si" || tmp.reg === "di")) {
                move(tmp, addrOp);
                cachedBase = { reg: tmp.reg, kind: "var", varId: sinst.addr.varId };
                move(dstOp, { kind: "mem", width: sinst.width, base: tmp.reg, disp: sinst.disp });
                checkClobber(before + 1);
              } else {
                selectInst(sinst);
                checkClobber(before);
              }
            }
          } else if (!preservesLegacyLirEncoding(lir) && sinst.kind === "load-ind" && !sinst.volatile &&
              sinst.width === 2 && !hasMemoryHint(sinst) && si + 1 < slice.insts.length && directMem(sinst)) {
            const nxt = slice.insts[si + 1];
            const mem = directMem(sinst)!;
            if (nxt.kind === "alu" && (nxt.op === "+" || nxt.op === "-") && !hasMemoryHint(nxt) &&
                !currentSliceFolded.has(nxt) && !currentBlockSpecial.has(nxt) && nxt.dst.width === 2 &&
                (sole(sinst.dst, nxt.right) || (nxt.op === "+" && sole(sinst.dst, nxt.left)))) {
              const other = sole(sinst.dst, nxt.right) ? value(nxt.left) : value(nxt.right);
              if (other.kind === "reg16") {
                origin = nxt.origin;
                live = currentBlockInstLive.get(nxt) ?? EMPTY_LIVE;
                selectAlu(nxt, undefined, { left: other, right: mem });
                checkClobber(before);
                si++;
                continue;
              }
            }
            selectInst(sinst);
            checkClobber(before);
          } else {
            selectInst(sinst);
            checkClobber(before);
          }
        }
        if (!preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" && !layout.registers.length &&
            sliceStart < insts.length) {
          f51ReuseRepeatedLoads(insts, sliceStart);
        }
        if (pinnedConstantStore) {
          const store = insts.at(-1);
          if (store?.op === "mov" && same(store.operands[0],value(pinnedConstantStore.dst)))
            pinnedConstantStores.add(store);
        }
        if (pushedDirect) continue;
        origin = callOrigin;
        live = new Set([...afterCall].filter(lane => !resultLanes.has(lane)));
        // Prefix values used by later slices are not necessarily arguments
        // themselves. Protect those lanes through the current argument push.
        if (!preservesLegacyLirEncoding(lir)) {
          const sliceTail = slice.insts.at(-1);
          if (sliceTail) for (const lane of currentBlockInstLive.get(sliceTail) ?? [])
            (live as Set<RegLane>).add(lane);
          for (const future of rtlPlan.argSlices.filter(s => s.argIndex < i)) {
            const defined: LirVal[] = [];
            for (const n of future.insts) {
              const eff = instEffects(n);
              for (const u of eff.uses) if (!defined.some(d => sameValue(d,u)))
                for (const lane of operandLanes(value(u))) (live as Set<RegLane>).add(lane);
              defined.push(...eff.defs);
            }
          }
        }
        if (cachedBase) for (const l of lanesOfReg(cachedBase.reg)) (live as Set<RegLane>).add(l);
        let { operand, array } = args[i];
        if (!preservesLegacyLirEncoding(lir) && !array && arg.kind === "var" &&
            cachedBase?.kind === "var" && cachedBase.varId === arg.varId && operand.kind === "mem" && arg.width === 2) {
          operand = reg(cachedBase.reg);
        }
        // F56c: an in-place frame update followed by a copy to AX
        // has already produced the exact outgoing word in AX.
        const rmwCopy = slice.insts.at(-1), rmwUpdate = slice.insts.at(-2);
        if (!preservesLegacyLirEncoding(lir) && !array &&
            operand.kind === "mem" && operand.base === "bp" && !operand.index && operand.disp < 0 &&
            rmwCopy?.kind === "mov" && !isAddrOfInst(rmwCopy) &&
            sameValue(rmwCopy.src, arg) && same(value(rmwCopy.dst), reg("ax")) &&
            rmwUpdate?.kind === "alu" && sameValue(rmwUpdate.dst, arg) &&
            sameValue(rmwUpdate.left, arg) &&
            insts.at(-1)?.op === "mov" && same(insts.at(-1)!.operands[0], reg("ax")) &&
            same(insts.at(-1)!.operands[1], operand))
          operand = reg("ax");
        // A disposable-register ALU selected directly into a frame spill
        // has already left the result in that register. A following push
        // consumes the same value without reloading its just-written slot.
        const spillStore = insts.at(-1);
        if (!array && insts.length > sliceStart && spillStore &&
            (spilledAluResultStores.has(spillStore) ||
             (!preservesLegacyLirEncoding(lir) && spillStore.op === "mov" &&
              operand.kind === "mem" && operand.base === "bp" && !operand.index && operand.width === 2)) &&
            same(spillStore.operands[0], operand) && spillStore.operands[1]?.kind === "reg16")
          operand = spillStore.operands[1];
        // For an assignment used as a stack argument, keep a just-computed
        // coordinate in AX through its final add and store. The RHS must be
        // a separate frame slot, and AX's scratch value must be dead before
        // the next argument. Push the stored result directly from AX.
        if (defaultRegDir === "r" && !array && operand.kind === "mem" &&
            operand.base === "bp" && !operand.index && operand.disp < 0 && operand.width === 2 &&
            insts.length >= sliceStart + 3 && slice.insts.length > 0) {
          const [write, rhsLoad, add] = insts.slice(-3);
          const ax = reg("ax");
          const rhs = rhsLoad.operands[1];
          const after = currentBlockInstLive.get(slice.insts.at(-1)!);
          if (after && !intersects(operandLanes(ax), after) &&
              !remaining.some(o => overlaps(ax, o)) &&
              write.op === "mov" && same(write.operands[0], operand) && same(write.operands[1], ax) &&
              rhsLoad.op === "mov" && same(rhsLoad.operands[0], ax) &&
              rhs?.kind === "mem" && rhs.base === "bp" && !rhs.index && rhs.disp > 0 && rhs.width === 2 &&
              add.op === "add" && same(add.operands[0], operand) && same(add.operands[1], ax)) {
            insts.splice(-3, 3);
            emit("add", [ax, rhs]);
            emit("mov", [operand, ax]);
            operand = ax;
          }
        }
        if (defaultRegDir === "r" && !array &&
            (operand.kind === "reg16" && operand.reg !== "ax" ||
             operand.kind === "mem" && operand.base === "bp" && !operand.index && operand.disp < 0 && operand.width === 2) &&
            insts.length >= sliceStart + 2 && slice.insts.length > 0) {
          const [copy, add] = insts.slice(-2);
          const ax = reg("ax"), rhs = add.operands[1];
          const after = currentBlockInstLive.get(slice.insts.at(-1)!);
          if (after && !intersects(operandLanes(ax), after) && !remaining.some(o => overlaps(ax, o)) &&
              copy.op === "mov" && same(copy.operands[0], operand) && same(copy.operands[1], ax) &&
              add.op === "add" && same(add.operands[0], operand) &&
              (rhs?.kind === "reg16" || rhs?.kind === "mem" && rhs.base === "bp" && !rhs.index && rhs.width === 2) &&
              !overlaps(operand, rhs)) {
            insts.splice(-2, 2);
            emit("add", [ax, rhs]);
            emit("mov", [operand, ax]);
            operand = ax;
          }
        }
        const beforePush = insts.length;
        if (array) {
          const previousLive = live;
          const needed = new Set([...live, ...remaining.flatMap(operandLanes)]);
          live = needed;
          const { tmp, save } = chooseScratch(2, [operand]);
          live = previousLive;
          if (save) { emit("push", [imm(0)]); saveWord(save, needed); }
          emit("lea", [tmp, operand]);
          if (save) {
            emit("push", [reg("bp")]); emit("mov", [reg("bp"), reg("sp")]);
            emit("mov", [{ kind: "mem", base: "bp", disp: 4, width: 2 }, tmp]);
            emit("pop", [reg("bp")]); emit("pop", [reg(save)]);
          } else emit("push", [tmp]);
        } else if (arg.width === 2) {
          if (deferredZeroHi) {
            emit("push", [imm(0)], defaultRegDir === "r" ? { immWidth: 1 } : undefined);
            deferredZeroHi = false;
          }
          const argPushForm = perStackArgForms.get(i) ?? pushForm;
          const encoding = operand.kind === "imm" ? (argPushForm ? immediateEncoding(argPushForm, 2, operand) :
            defaultRegDir === "r" && operand.value >= -128 && operand.value <= 127 ? { immWidth: 1 as const } : undefined) : undefined;
          emit("push", [operand], encoding);
        } else {
          const argPushForm = perStackArgForms.get(i) ?? pushForm;
          const encoding = operand.kind === "imm"
            ? (argPushForm ? immediateEncoding(argPushForm, 2, operand)
              : defaultRegDir === "r" && (operand.value & 255) <= 127 ? { immWidth: 1 as const } : undefined)
            : undefined;
          pushByte(operand, remaining, paddedByte(i), bytePushRegs, encoding);
        }
        checkClobber(beforePush);
        if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" &&
            layout.registers.length > 0 && insts.length === sliceStart + 3 &&
            slice.insts.filter(n => n.kind === "load-ind" && !n.volatile && n.width === 1).length === 1 &&
            slice.insts.every(n => !hasMemoryHint(n) &&
              (n.kind === "load-ind" && !n.volatile || n.kind === "extend" ||
               n.kind === "alu" || n.kind === "mov"))) {
          const [load, extend, push] = insts.slice(sliceStart);
          const source = load.operands[1];
          if (load.op === "mov" && same(load.operands[0], reg("al")) &&
              source?.kind === "mem" && source.width === 1 && !source.seg &&
              !!source.base && source.base !== "bp" && !source.dispLabel &&
              !load.encoding?.segOverride && !load.explicitDsAccess &&
              extend.op === "cbw" && push.op === "push" && same(push.operands[0], reg("ax"))) {
            if (prevSignedBytePush?.end === sliceStart && same(prevSignedBytePush.source, source))
              insts.splice(sliceStart, 2);
            prevSignedBytePush = { end: insts.length, source };
          } else prevSignedBytePush = undefined;
        } else prevSignedBytePush = undefined;
      }
      origin = callOrigin;
      live = new Set([...afterCall].filter(lane => !resultLanes.has(lane)));
    } else {
      const deferredSetup = deferredRegArgSetup.get(inst);
      for (let i = inst.args.length - 1; i >= layout.registers.length; i--) {
      if (hoistedCallImmArgs.get(inst)?.has(i)) continue;
      const arg = inst.args[i];
      const { operand, array } = args[i];
      const remaining = args.slice(0, i)
        .filter((_, idx) => !deferredSetup?.deferredArgIndices.has(idx) &&
          !(deferredMulWideRegArgs.has(inst) && idx < layout.registers.length) &&
          !(deferredSextRegArgs.has(inst) && ["ax", "dx"].includes(layout.registers[idx])))
        .map(a => a.operand);
      if (operand.kind === "sreg" && operand.reg === "ss" && i > layout.registers.length &&
          args[i - 1].array) {
        // Compute the stack offset before pushing its segment. Only use
        // this ordering when the scratch needs no stack save.
        const slot = args[i - 1].operand;
        const previousLive = live;
        live = new Set([...live, ...remaining.flatMap(operandLanes)]);
        const { tmp, save } = chooseScratch(2, [slot]);
        live = previousLive;
        if (!save) {
          emit("lea", [tmp, slot]);
          emit("push", [operand]);
          emit("push", [tmp]);
          i--;
          continue;
        }
      }
      if (array) {
        const previousLive = live;
        const needed = new Set([...live, ...remaining.flatMap(operandLanes)]);
        live = needed;
        const { tmp, save } = chooseScratch(2, [operand]);
        live = previousLive;
        if (save) { emit("push", [imm(0)]); saveWord(save, needed); }
        emit("lea", [tmp, operand]);
        if (save) {
          emit("push", [reg("bp")]); emit("mov", [reg("bp"), reg("sp")]);
          emit("mov", [{ kind: "mem", base: "bp", disp: 4, width: 2 }, tmp]);
          emit("pop", [reg("bp")]); emit("pop", [reg(save)]);
        } else emit("push", [tmp]);
      } else if (arg.width === 2) {
        if (sharedTail && !rtlShared && !layout.registers.length && operand.kind === "imm" &&
            !stagedSourceLanes.some(l => operandLanes(reg("ax")).includes(l)) &&
            !remaining.some(o => overlaps(reg("ax"), o))) {
          if (operand.value === 0) emit("sub", [reg("ax"), reg("ax")]);
          else move(reg("ax"), operand);
          emit("push", [reg("ax")]);
          continue;
        }
        if (operand.kind === "sreg" && operand.reg === "es" && !esDefined) {
          failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
        }
        if (i > layout.registers.length && !hoistedCallImmArgs.get(inst)?.has(i - 1) &&
            args[i - 1].operand && !args[i - 1].array && inst.args[i - 1].width === 2 &&
            pushCachedFarGlobal(args[i - 1].operand, operand)) { i--; continue; }
        const argPushForm = perStackArgForms.get(i) ?? pushForm;
        const encoding = operand.kind === "imm" ? (argPushForm ? immediateEncoding(argPushForm, 2, operand) :
          defaultRegDir === "r" && operand.value >= -128 && operand.value <= 127 ? { immWidth: 1 as const } : undefined) : undefined;
        emit("push", [operand], encoding);
      } else {
        const argPushForm = perStackArgForms.get(i) ?? pushForm;
        const encoding = operand.kind === "imm"
          ? (argPushForm ? immediateEncoding(argPushForm, 2, operand)
            : defaultRegDir === "r" && (operand.value & 255) <= 127 ? { immWidth: 1 as const } : undefined)
          : undefined;
        pushByte(operand, remaining, paddedByte(i), bytePushRegs, encoding);
      }
      }
    }
    // Capture the actual outgoing divisor pushes before later staging
    // rewrites change their positions in the instruction list.
    const divisor = inst.args.slice(-2);
    const divisorPushes = !preservesLegacyLirEncoding(lir) && inst.callee === "crt_signed_long_divide" &&
      inst.args.length === 4 && !layout.registers.length &&
      !inst.indirect && hints.peek("lir", inst.origin.nodeId, "order") === "rtl" &&
      inst.stackArgBytes?.at(-1) === 4 && divisor.length === 2 && divisor.every(a => a.kind === "imm") &&
      !hoistedCallImmArgs.get(inst)?.has(2) && !hoistedCallImmArgs.get(inst)?.has(3) &&
      insts[stackSetupStart]?.op === "push" && insts[stackSetupStart + 1]?.op === "push" &&
      same(insts[stackSetupStart].operands[0], value(divisor[1])) &&
      same(insts[stackSetupStart + 1].operands[0], value(divisor[0]))
      ? insts.slice(stackSetupStart, stackSetupStart + 2) : undefined;
    if (stagedCopy) {
      for (const lane of stagedSourceLanes) reservedScratch.delete(lane);
      const previousOrigin = origin;
      origin = stagedCopy.origin;
      move(value(stagedCopy.dst), value(stagedCopy.src));
      origin = previousOrigin;
      // F57b: with `stage=after-push` and a staged saved-register copy,
      // pure constant RTL pushes precede the register copy feeding `stagedCopy.src`
      // (`push 0; push 100; mov cx, ax; imul ...; mov si, cx; call`), and a
      // temporary `mov tmp, ax` before `mov ax, cx; sar cx, 1; push tmp; push imm`
      // folds directly into `push ax; push imm; mov ax, cx; sar cx, 1`.
      if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" &&
          hints.peek("lir", inst.origin.nodeId, "order") === "rtl" && stackSetupStart > 0) {
        const srcOp = value(stagedCopy.src);
        let immEnd = stackSetupStart;
        while (immEnd < insts.length && insts[immEnd].op === "push" && insts[immEnd].operands[0]?.kind === "imm") immEnd++;
        const prev = insts[stackSetupStart - 1];
        if (immEnd > stackSetupStart && prev.op === "mov" &&
            same(prev.operands[0], srcOp) && prev.operands[1]?.kind === "reg16") {
          const immPushes = insts.splice(stackSetupStart, immEnd - stackSetupStart);
          insts.splice(stackSetupStart - 1, 0, ...immPushes);
        } else if (stackSetupStart >= 3 && stackSetupStart + 2 <= insts.length) {
          const [saveTmp, copyAx, shiftCx] = insts.slice(stackSetupStart - 3, stackSetupStart);
          const [pushTmp, pushImm] = insts.slice(stackSetupStart, stackSetupStart + 2);
          if (saveTmp.op === "mov" && saveTmp.operands[0]?.kind === "reg16" &&
              same(saveTmp.operands[1], reg("ax")) &&
              copyAx.op === "mov" && same(copyAx.operands[0], reg("ax")) &&
              same(copyAx.operands[1], reg("cx")) && same(srcOp, reg("ax")) &&
              shiftCx.op === "sar" && same(shiftCx.operands[0], reg("cx")) &&
              pushTmp.op === "push" && same(pushTmp.operands[0], saveTmp.operands[0]) &&
              pushImm.op === "push" && pushImm.operands[0]?.kind === "imm") {
            const tmpLanes = operandLanes(saveTmp.operands[0]);
            const tail = insts.slice(stackSetupStart + 2);
            const usedAfter = tail.some(mi => describeMirInst(mi).readsRegs.some(l => tmpLanes.includes(l))) ||
              tmpLanes.some(l => afterCall.has(l) && !resultLanes.has(l));
            if (!usedAfter) {
              insts.splice(stackSetupStart - 3, 5,
                { ...pushTmp, operands: [reg("ax")] }, pushImm, copyAx, shiftCx);
            }
          }
        }
      }
    }
    // F51a: with `stage=after-push`, a contiguous group of independent
    // saved-register copies and frame-local stores (for example the
    // `mov di, ax; mov [bp-N], di; mov [bp-N+2], dx` wide save) that sits
    // immediately before the outgoing stack pushes is delayed past all of
    // them, including trailing constant pushes. Single-instruction shapes
    // keep the original staging below.
    const f51aAfterPush = !stagedCopy && !preservesLegacyLirEncoding(lir) && layout.stackBytes > 0 &&
      inst.stage === "after-push";
    let f51aMovedGroup = false;
    if (f51aAfterPush) {
      const outgoing = insts.slice(stackSetupStart);
      const firstCall = outgoing.findIndex(mi => mi.op === "call" || mi.op === "int");
      const sinkSpan = firstCall >= 0 ? outgoing.slice(0, firstCall) : outgoing;
      if (sinkSpan.some(mi => mi.op === "push") && sinkSpan.every(mi => mi.op !== "call" && mi.op !== "int")) {
        let start = stackSetupStart;
        while (start > 0 && stackSetupStart - start < 5 && f51SinkableTransfer(insts[start - 1])) start--;
        for (; stackSetupStart - start >= 2; start++) {
          const group = insts.slice(start, stackSetupStart);
          const stores = group.map(g => g.operands[0]).filter((d): d is MirMemOperand => d?.kind === "mem");
          if (!stores.some(lo => stores.some(hi => hi.disp === lo.disp + 2)) ||
              !group.every(g => f51CanSinkPast(g, sinkSpan))) continue;
          insts.splice(start, group.length);
          const insertAt = firstCall >= 0 ? start + firstCall : insts.length;
          insts.splice(insertAt, 0, ...group);
          // F57f: when a nested-call save group moved past leading independent
          // `[bp+disp]` pushes, hoist those pushes above pure register setup.
          if (firstCall > 0 && start > 0 && hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
            let leadEnd = start;
            while (leadEnd < start + firstCall && insts[leadEnd].op === "push") {
              const op = insts[leadEnd].operands[0];
              if (op?.kind !== "mem" || op.base !== "bp" || op.index || (op.seg && op.seg !== "ss") || op.width !== 2) break;
              leadEnd++;
            }
            if (leadEnd > start) {
              const leadPushes = insts.slice(start, leadEnd);
              let hoistTo = start;
              while (hoistTo > 0) {
                const prev = insts[hoistTo - 1];
                const eff = describeMirInst(prev);
                if (!["mov", "add", "sub", "lea"].includes(prev.op) ||
                    eff.memory === "write" || eff.memory === "read-write" ||
                    eff.writesRegs.some(l => l === "sp" || l === "bp" || l === "ss" || l === "es" || l === "ds") ||
                    eff.readsRegs.includes("sp")) break;
                hoistTo--;
              }
              if (hoistTo < start) {
                insts.splice(start, leadPushes.length);
                insts.splice(hoistTo, 0, ...leadPushes);
              }
            }
          }
          f51aMovedGroup = true;
          break;
        }
      }
    }
    // An explicitly RTL call permits an independent saved-register
    // transfer to be delayed until after its outgoing stack pushes. Only
    // move a physically adjacent, unhinted copy, across a complete sequence
    // of PUSH instructions; neither the old destination nor its address
    // may be read by any of the pushes. Do not cross scratch setup, another
    // memory effect, labels, or an intervening write to the source register.
    if (!f51aMovedGroup && !stagedCopy && !preservesLegacyLirEncoding(lir) && layout.stackBytes > 0 &&
        inst.stage !== "before-push" &&
        (inst.stage === "after-push" || hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl"))) {
      const checkSimpleRegSave = (t: MirInst | undefined) => {
        const [d, s] = t?.operands ?? [];
        return t?.op === "mov" && t.origin &&
          !hints.listForNode(t.origin.nodeId).some(h => h.key !== "loc") &&
          d?.kind === "reg16" && (d.reg === "si" || d.reg === "di") &&
          (s?.kind === "reg16" && s.reg !== d.reg && ["ax", "bx", "cx", "dx", "si", "di"].includes(s.reg) ||
           s?.kind === "sreg" && s.reg === "es");
      };
      let movedSimpleCount = 0;
      let curStart = stackSetupStart;
      while (movedSimpleCount < 2 && curStart > 0) {
        const transfer = insts[curStart - 1];
        const [d, s] = transfer?.operands ?? [];
        const outgoing = insts.slice(curStart, insts.length - movedSimpleCount);
        if (checkSimpleRegSave(transfer) &&
            outgoing.filter(mi => mi.op === "push").length * 2 === layout.stackBytes -
              (!layout.registers.length && inst.stage === "after-push" && diamondHoisted.byCall.has(inst) &&
                [...diamondHoisted.byCall.get(inst)!].every(ai => inst.args[ai].kind === "imm")
                ? diamondHoisted.byCall.get(inst)!.size * 2 : 0) &&
            outgoing.every(mi => (mi.op === "push" || mi.op === "lea" || mi.op === "mov" ||
                (inst.stage === "after-push" && mi.op !== "call" && mi.op !== "int")) &&
              // PUSH reads its operand: delaying a write to SI/DI would
              // pass the old value, even with an explicit stage hint.
              !describeMirInst(mi).readsRegs.some(lane => operandLanes(d).includes(lane)) &&
              !describeMirInst(mi).writesRegs.some(lane => operandLanes(d).includes(lane) || operandLanes(s).includes(lane)))) {
          insts.splice(curStart - 1, 1);
          insts.splice(insts.length - movedSimpleCount, 0, transfer);
          curStart--;
          movedSimpleCount++;
          continue;
        }
        break;
      }
      if (movedSimpleCount > 0 && inst.stage === "after-push" && curStart > 0 &&
          hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
        const slidSrc = insts[insts.length - movedSimpleCount]?.operands[1];
        const prev = insts[curStart - 1];
        let immEnd = curStart;
        while (immEnd < insts.length - movedSimpleCount &&
               insts[immEnd].op === "push" && insts[immEnd].operands[0]?.kind === "imm") immEnd++;
        if (immEnd > curStart && prev.op === "mov" && slidSrc && same(prev.operands[0], slidSrc) &&
            prev.operands[1]?.kind === "reg16") {
          const immPushes = insts.splice(curStart, immEnd - curStart);
          insts.splice(curStart - 1, 0, ...immPushes);
        }
      }
      if (movedSimpleCount === 0 && inst.stage === "after-push" && insts.length >= stackSetupStart + 2) {
        const prev = insts[insts.length - 2];
        const last = insts[insts.length - 1];
        const [pd, ps] = prev?.operands ?? [];
        if (last.op === "push" && checkSimpleRegSave(prev) && pd && ps) {
          const eff = describeMirInst(last);
          if (!eff.readsRegs.some(lane => operandLanes(pd).includes(lane)) &&
              !eff.writesRegs.some(lane => operandLanes(pd).includes(lane) || operandLanes(ps).includes(lane))) {
            insts[insts.length - 2] = last;
            insts[insts.length - 1] = prev;
            movedSimpleCount = 1;
          }
        }
      }
      const transfer = movedSimpleCount === 0 ? insts[stackSetupStart - 1] : undefined;
      const [d, s] = transfer?.operands ?? [];
      const outgoing = insts.slice(stackSetupStart);
      const isBpFrameSave = transfer?.op === "mov" && transfer.origin &&
        !hints.listForNode(transfer.origin.nodeId).some(h => h.key !== "loc") &&
        d?.kind === "reg16" && (d.reg === "si" || d.reg === "di") &&
        s?.kind === "mem" && s.base === "bp" && !s.index && s.width === 2;
      const isBpFrameStore = inst.stage === "after-push" && transfer?.op === "mov" && transfer.origin &&
        !hints.listForNode(transfer.origin.nodeId).some(h => h.key !== "loc") &&
        d?.kind === "mem" && d.base === "bp" && !d.index && d.disp < 0 && d.width === 2 &&
        s?.kind === "reg16" && ["ax", "bx", "cx", "dx", "si", "di"].includes(s.reg);
      if (movedSimpleCount > 0) {
        // Already slid simple register saves past outgoing pushes.
      } else if (isBpFrameStore && d.kind === "mem" && s?.kind === "reg16" &&
          outgoing.every(mi => {
            if (mi.op === "call" || mi.op === "int") return false;
            const eff = describeMirInst(mi);
            if (eff.writesRegs.some(lane => operandLanes(s).includes(lane))) return false;
            if (mi.operands.some(op => op.kind === "mem" && op.base === "bp" && !op.index && op.disp === d.disp)) return false;
            if (eff.memory !== "none" && mi.operands.some(op => op.kind === "mem" && op.base !== "bp" && op.base !== undefined)) {
              const matchingVar = lir.vars.find(v => {
                const slot = value({ kind: "var", varId: v.id, width: 2, signed: true });
                return slot.kind === "mem" && slot.base === "bp" && !slot.index && slot.disp === d.disp;
              });
              if (!matchingVar || addressTakenVars(lir).has(matchingVar.id)) return false;
            }
            return true;
          })) {
        insts.splice(stackSetupStart - 1, 1);
        insts.push(transfer);
      } else if (isBpFrameSave && s.kind === "mem" &&
          outgoing.every(mi => {
            if (mi.op === "int") return false;
            const eff = describeMirInst(mi);
            if (eff.readsRegs.some(lane => operandLanes(d).includes(lane)) ||
                eff.writesRegs.some(lane => operandLanes(d).includes(lane))) return false;
            if (mi.op === "call") {
              // Frame slot read is safe across nested call if no local's address at s.disp was taken.
              const matchingVar = lir.vars.find(v => {
                const slot = value({ kind: "var", varId: v.id, width: 2, signed: true });
                return slot.kind === "mem" && slot.base === "bp" && !slot.index && slot.disp === s.disp;
              });
              return matchingVar !== undefined && !addressTakenVars(lir).has(matchingVar.id);
            }
            if (eff.memory === "write" || eff.memory === "read-write") {
              const dstOp = mi.operands[0];
              if (dstOp?.kind === "mem" && dstOp.base === "bp" && !dstOp.index && dstOp.disp === s.disp) return false;
              if (dstOp?.kind === "mem" && dstOp.base !== "bp" && dstOp.base !== undefined) return false;
            }
            return true;
          })) {
        insts.splice(stackSetupStart - 1, 1);
        insts.push(transfer);
      } else if (rtlPlan) {
        // Also defer pure `mov si/di, reg` emitted inside an RTL argument slice
        // to right before the call when no intervening instruction reads/writes
        // `si/di` or overwrites the source register (Borland C save-before-call).
        let insertAt = insts.length;
        for (let k = insts.length - 2; k >= stackSetupStart; k--) {
          const cand = insts[k];
          const [cd, cs] = cand.operands;
          if (cand.op !== "mov" || !cand.origin || hints.listForNode(cand.origin.nodeId).some(h => h.key !== "loc")) continue;
          if (cd?.kind !== "reg16" || (cd.reg !== "si" && cd.reg !== "di")) continue;
          if (cs?.kind !== "reg16" || cs.reg === cd.reg || !["ax", "bx", "cx", "dx", "si", "di"].includes(cs.reg)) continue;
          const tail = insts.slice(k + 1, insertAt);
          let firstCallOffset = tail.findIndex(mi => mi.op === "call" || mi.op === "int");
          if (firstCallOffset > 0 && tail[firstCallOffset - 1].op === "push" &&
              tail[firstCallOffset - 1].operands[0]?.kind === "sreg" &&
              tail[firstCallOffset - 1].operands[0].reg === "cs") {
            firstCallOffset--;
          }
          // F58a: stop before a register-arg zeroing (`sub ax, ax` / `xor ax, ax`)
          // immediately preceding a nested call so `mov si/di, ax` lands right before it.
          if (firstCallOffset > 0 && (tail[firstCallOffset - 1].op === "sub" || tail[firstCallOffset - 1].op === "xor") &&
              same(tail[firstCallOffset - 1].operands[0], cs) && same(tail[firstCallOffset - 1].operands[1], cs)) {
            firstCallOffset--;
          }
          const checkSlice = firstCallOffset >= 0 ? tail.slice(0, firstCallOffset) : tail;
          if (firstCallOffset >= 0 && !checkSlice.some(mi => mi.op === "push") &&
              checkSlice.some(mi => mi.op === "mov" && mi.operands[0]?.kind === "mem" && mi.operands[0].base === "bp")) continue;
          const dLanes = operandLanes(cd);
          let effectiveSrc = cs;
          const canSlideWith = (srcOp: MirOperand) => {
            const sLanes = operandLanes(srcOp);
            return checkSlice.length > 0 && checkSlice.every(mi => {
              const eff = describeMirInst(mi);
              return !eff.readsRegs.some(l => dLanes.includes(l)) &&
                !eff.writesRegs.some(l => dLanes.includes(l) || sLanes.includes(l));
            });
          };
          // F58a: if the only blocker in `checkSlice` is a trailing `lea ax, [bp+d]; push ss/ds; push ax`
          // and CX is completely unused in `checkSlice`, retarget that scratch LEA to CX so `mov si/di, ax` slides cleanly.
          if (!canSlideWith(effectiveSrc) && firstCallOffset >= 3 && cs.reg === "ax") {
            const cxLanes = operandLanes(reg("cx"));
            const leaIdx = checkSlice.length - 3;
            const [mLea, mPushSeg, mPushReg] = checkSlice.slice(leaIdx);
            if (mLea.op === "lea" && same(mLea.operands[0], reg("ax")) &&
                mPushSeg.op === "push" && mPushSeg.operands[0]?.kind === "sreg" &&
                mPushReg.op === "push" && same(mPushReg.operands[0], reg("ax")) &&
                checkSlice.every(mi => {
                  const eff = describeMirInst(mi);
                  return !eff.readsRegs.some(l => cxLanes.includes(l)) && !eff.writesRegs.some(l => cxLanes.includes(l));
                })) {
              const prevSlice = checkSlice.slice(0, leaIdx);
              const sLanes = operandLanes(cs);
              if (prevSlice.every(mi => {
                const eff = describeMirInst(mi);
                return !eff.readsRegs.some(l => dLanes.includes(l)) &&
                  !eff.writesRegs.some(l => dLanes.includes(l) || sLanes.includes(l));
              })) {
                const absLea = k + 1 + leaIdx;
                insts[absLea] = { ...mLea, operands: [reg("cx"), mLea.operands[1]] };
                insts[absLea + 2] = { ...mPushReg, operands: [reg("cx")] };
                checkSlice[leaIdx] = insts[absLea];
                checkSlice[leaIdx + 2] = insts[absLea + 2];
              }
            }
          }
          if (!canSlideWith(effectiveSrc) && k > stackSetupStart) {
            const prev = insts[k - 1];
            const [pd, ps] = prev.operands;
            if (prev.op === "mov" && pd?.kind === "reg16" && pd.reg !== cd.reg &&
                ["ax", "bx", "cx", "dx"].includes(pd.reg) && ps && same(ps, cs) && canSlideWith(pd)) {
              effectiveSrc = pd;
            }
          }
          if (canSlideWith(effectiveSrc)) {
            const moved: MirInst = same(effectiveSrc, cs) ? cand : { ...cand, operands: [cd, effectiveSrc] };
            insts.splice(k, 1);
            if (firstCallOffset >= 0) {
              insts.splice(k + firstCallOffset, 0, moved);
            } else {
              insts.splice(insertAt - 1, 0, moved);
              insertAt--;
            }
          }
        }
      }
    }
    // F51a: a single independent frame-local store emitted inside the
    // outgoing argument sequence (an RTL assignment-chain argument such as
    // `(slot = (v = x + 1))`) is delayed until after the last push.
    if (f51aAfterPush && !f51aMovedGroup) {
      for (let k = insts.length - 2; k >= stackSetupStart; k--) {
        const cand = insts[k];
        if (pinnedConstantStores.has(cand) || !f51SinkableTransfer(cand) || cand.operands[0]?.kind !== "mem") continue;
        const tail = insts.slice(k + 1);
        if (!tail.some(mi => mi.op === "push") || tail.some(mi => mi.op === "call" || mi.op === "int") ||
            !f51CanSinkPast(cand, tail)) continue;
        insts.splice(k, 1);
        insts.push(cand);
        break;
      }
    }
    // A split RTL wide assignment can leave its low store immediately
    // before the pair of pushes and its high store immediately afterward.
    // Move only across register pushes, which neither read the frame slot
    // nor change the source value.
    if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" && hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
      const frameStore = (n: MirInst, r: Reg16): MirMemOperand | undefined => {
        const [d, src] = n.operands;
        return n.op === "mov" && d?.kind === "mem" && d.base === "bp" && !d.index &&
          d.disp < 0 && d.width === 2 && same(src, reg(r)) &&
          !hints.listForNode(n.origin?.nodeId ?? 0).some(h => h.key !== "loc" &&
            !(h.key === "wide" && h.value === "stack" && h.targetKind === "decl")) ? d : undefined;
      };
      for (let k = Math.max(0, stackSetupStart - 3); k + 3 < insts.length; k++) {
        const window = insts.slice(k, k + 4);
        const pushes = window.filter(n => n.op === "push");
        const stores = window.filter(n => n.op !== "push");
        if (pushes.length !== 2 || stores.length !== 2 ||
            !same(pushes[0].operands[0], reg("dx")) || !same(pushes[1].operands[0], reg("ax"))) continue;
        const [lo, hi] = stores;
        const low = frameStore(lo, "ax") ?? frameStore(lo, "di") ?? frameStore(lo, "si");
        const high = frameStore(hi, "dx");
        if (!low || !high || high.disp !== low.disp + 2 || low.seg !== high.seg) continue;
        // A preceding saved-register copy of AX can travel with the
        // low store as long as the only intervening operations are pushes.
        let copyAt = k - 1;
        while (copyAt >= 0 && insts[copyAt].op === "push") copyAt--;
        const copy = insts[copyAt];
        const src = lo.operands[1];
        const moveCopy = src.kind === "reg16" && (src.reg === "si" || src.reg === "di") &&
          copy?.op === "mov" && same(copy.operands[0], src) && same(copy.operands[1], reg("ax")) &&
          !hints.listForNode(copy.origin?.nodeId ?? 0).some(h => h.key !== "loc") &&
          f51CanSinkPast(copy, [...insts.slice(copyAt + 1, k), ...pushes]);
        if (moveCopy) {
          const priorPushes = insts.slice(copyAt + 1, k);
          insts.splice(copyAt, k + 4 - copyAt, ...priorPushes, ...pushes, copy, lo, hi);
        } else insts.splice(k, 4, ...pushes, lo, hi);
        k += 3;
      }
    }
    // F54d: the CX clamp's frame writeback belongs immediately
    // before its own push. Only the independent AX-to-SI copy is staged.
    if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" &&
        diamondHoisted.byCall.has(inst) && insts.length >= 3) {
      const [push, copy, store] = insts.slice(-3);
      if (push.op === "push" && same(push.operands[0], reg("cx")) &&
          copy.op === "mov" && same(copy.operands[0], reg("si")) && same(copy.operands[1], reg("ax")) &&
          f51SinkableTransfer(store) && store.operands[0].kind === "mem" && same(store.operands[1], reg("cx")))
        insts.splice(-3, 3, store, push, copy);
    }
    // F51b: Borland evaluates an `order=rtl` call's independent stack
    // arguments before its register arguments. When the register-argument
    // setup (`mov ax, K; cwd`, `inc ax; cwd`, `mov ax, [g]; mov dx, ax;
    // sub dx, K`) was emitted ahead of the pushes, move that pure run after
    // them. The run may only write argument registers and read memory; the
    // pushes (and their scratch setup) must neither read its results nor
    // overwrite its inputs.
    if (!preservesLegacyLirEncoding(lir) && !stagedCopy && inst.stage !== "before-push" &&
        layout.registers.length > 0 && layout.stackBytes > 0 &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
      const argLanes = new Set(layout.registers.flatMap(r => lanesOfReg(r as Reg16)));
      const outgoing = insts.slice(stackSetupStart);
      const pureOps = new Set(["mov", "add", "sub", "inc", "dec", "cwd", "cbw", "neg", "not", "shl", "shr", "sar", "and", "or", "xor"]);
      let start = stackSetupStart;
      while (start > 0) {
        const mi = insts[start - 1];
        const eff = describeMirInst(mi);
        if (!pureOps.has(mi.op) || !mi.origin || eff.memory === "write" || eff.memory === "read-write" ||
            !eff.writesRegs.length || eff.writesRegs.some(l => !argLanes.has(l)) ||
            mi.operands.some(o => o.kind === "mem" && o.seg === "es")) break;
        start--;
      }
      const run = insts.slice(start, stackSetupStart);
      const written = new Set<RegLane>(), liveIn = new Set<RegLane>();
      for (const mi of run) {
        const eff = describeMirInst(mi);
        for (const l of eff.readsRegs) if (!written.has(l)) liveIn.add(l);
        for (const l of eff.writesRegs) written.add(l);
      }
      const setsUpArgs = run.some(mi => mi.op === "cwd" || mi.op === "inc" || mi.op === "dec" ||
        (mi.op === "sub" || mi.op === "add") && mi.operands[1]?.kind === "imm");
      if (run.length && setsUpArgs && outgoing.some(mi => mi.op === "push") &&
          outgoing.every(mi => {
            if (mi.op !== "push" && mi.op !== "lea" && mi.op !== "mov") return false;
            if (mi.op === "mov" && mi.operands[0]?.kind !== "reg16") return false;
            const eff = describeMirInst(mi);
            return !eff.readsRegs.some(l => written.has(l)) && !eff.writesRegs.some(l => liveIn.has(l));
          })) {
        insts.splice(start, run.length);
        f51ReuseRepeatedLoads(run, 0);
        insts.push(...run);
      }
    }
    const f51RegSetupStart = insts.length;
    const deferredMul = deferredMulWideRegArgs.get(inst);
    const deferredSext = deferredSextRegArgs.get(inst);
    const deferredSetup = deferredRegArgSetup.get(inst);
    if (deferredMul) {
      const prevOrigin = origin;
      origin = deferredMul.inst.origin;
      move(reg("ax"), deferredMul.left);
      emit(deferredMul.inst.signed ? "imul" : "mul", [deferredMul.right]);
      origin = prevOrigin;
    } else if (deferredSext) {
      const prevOrigin = origin;
      origin = deferredSext.inst.origin;
      move(reg("ax"), deferredSext.src);
      emit("cwd");
      origin = prevOrigin;
      for (const [i, r] of layout.registers.entries()) {
        if (r === "ax" || r === "dx") continue;
        move(reg(r as Reg16), args[i].operand);
      }
    } else {
      const preZeroPair = !preservesLegacyLirEncoding(lir) && !!deferredSetup && zeroPair &&
        layout.registers.length >= 3 && layout.registers[0] === "ax" && layout.registers[1] === "dx" &&
        !deferredSetup.deferredArgIndices.has(0) && !deferredSetup.deferredArgIndices.has(1) &&
        deferredSetup.steps.every(step => {
          const eff = instEffects(step.inst);
          return ![...eff.uses, ...eff.defs].some(v => {
            const op = value(v);
            return overlaps(op, reg("ax")) || overlaps(op, reg("dx"));
          });
        });
      if (preZeroPair) {
        emit("sub", [reg("ax"), reg("ax")]);
        emit("cwd", []);
      }
      if (deferredSetup) {
        const prevOrigin = origin;
        const prevLive = live;
        for (const step of deferredSetup.steps) {
          origin = step.inst.origin;
          live = currentBlockInstLive.get(step.inst) ?? EMPTY_LIVE;
          if (step.setEs) {
            emit("mov", [sreg("es"), step.src]);
            currentEs = UNKNOWN_ES;
            esDefined = true;
            explicitEsLive = true;
            farBaseCache = undefined;
          } else if (step.form?.value === "sub-zero" && (step.dst.kind === "reg16" || step.dst.kind === "reg8")) {
            emit("sub", [step.dst, step.dst], { dir: "r" });
          } else if (step.emitNormal) {
            if (step.specialFn) step.specialFn();
            else selectInst(step.inst);
          } else {
            move(step.dst, step.src);
          }
        }
        origin = prevOrigin;
        live = prevLive;
        // F57e: when a stack-arg slice copied `r1` to `r2`, added/subtracted an
        // immediate into `r2`, pushed `r2`, and then deferred reg setup reloads
        // `mov r2, r1` while `r1` is overwritten before any further read, update
        // `r1` in place (`mov r2, r1; add/sub r1, imm; push r1`) and drop the
        // redundant `mov r2, r1` (-2 B).
        if (!preservesLegacyLirEncoding(lir) && f51RegSetupStart > stackSetupStart + 2 &&
            f51RegSetupStart < insts.length) {
          const reload = insts[f51RegSetupStart];
          if (reload.op === "mov" && reload.operands[0]?.kind === "reg16" &&
              reload.operands[1]?.kind === "reg16" && !same(reload.operands[0], reload.operands[1])) {
            const r2 = reload.operands[0], r1 = reload.operands[1];
            const r1Lanes = operandLanes(r1), r2Lanes = operandLanes(r2);
            // Scan backwards from f51RegSetupStart-1 across pushes not touching r1/r2.
            let pIdx = f51RegSetupStart - 1;
            while (pIdx > stackSetupStart && insts[pIdx].op === "push" &&
                !operandLanes(insts[pIdx].operands[0]!).some(l => r1Lanes.includes(l) || r2Lanes.includes(l))) {
              pIdx--;
            }
            if (pIdx >= stackSetupStart + 2) {
              const pushR2 = insts[pIdx], aluR2 = insts[pIdx - 1], copyR2 = insts[pIdx - 2];
              if (pushR2.op === "push" && same(pushR2.operands[0], r2) &&
                  (aluR2.op === "add" || aluR2.op === "sub") && same(aluR2.operands[0], r2) &&
                  aluR2.operands[1]?.kind === "imm" &&
                  copyR2.op === "mov" && same(copyR2.operands[0], r2) && same(copyR2.operands[1], r1)) {
                // Verify r1 is overwritten before any read in insts[f51RegSetupStart+1..end].
                let r1Killed = false;
                for (let q = f51RegSetupStart + 1; q < insts.length; q++) {
                  const eff = describeMirInst(insts[q]);
                  if (eff.readsRegs.some(l => r1Lanes.includes(l))) break;
                  if (r1Lanes.every(l => eff.writesRegs.includes(l))) { r1Killed = true; break; }
                }
                if (r1Killed) {
                  insts[pIdx - 1] = { ...aluR2, operands: [r1, aluR2.operands[1]] };
                  insts[pIdx] = { ...pushR2, operands: [r1] };
                  insts.splice(f51RegSetupStart, 1);
                }
              }
            }
          }
        }
      }
      const cwdPair = !preservesLegacyLirEncoding(lir) && (form?.value === "cwd" ||
        layout.cleanup === "callee" && layout.stackBytes > 0 && (!form || form.value === "far")) &&
        layout.registers.includes("ax") && layout.registers.includes("dx");
      const compactZero = !preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" && layout.stackBytes > 0 &&
        (!form || form.value === "lea") && defaultRegDir === "r" &&
        (form?.value === "lea" || layout.registers.length >= 3);
      const registerMoves = layout.registers.flatMap((r, i) => {
        if (deferredSetup?.preloadedRegIndices?.has(i)) return [];
        if (preZeroPair && (i === 0 || i === 1)) return [];
        const a = inst.args[i];
        const dst = reg(a.width === 1 ? REG16_LOW8[r as Reg16]! : r as Reg16);
        const byteLoad = deferredByteRegArgs.get(inst)?.get(i);
        const shift = deferredShiftRegArgs.get(inst)?.get(i);
        return [{ dst, src: byteLoad ?? shift?.source ?? args[i].operand, width: a.width,
          ...(byteLoad ? {zeroExtendByte:true} : {}), ...(shift ? {shiftLeft:shift.count} : {}),
          ...(!byteLoad && !shift && args[i].array ? {lea:true} : {}),
          ...(registerFormIndices.has(i) ? {form} : perArgForms.has(i) ? {form: perArgForms.get(i)} : {}) }];
      });
      // Borland stages an explicitly requested address in BX before the
      // independent immediate DX coordinate. Both are register-only moves;
      // parallelMoves still resolves any dependencies on the old registers.
      if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" &&
          hints.peek("lir", inst.origin.nodeId, "order") === "rtl" &&
          layout.cleanup === "callee" && layout.stackBytes > 0 &&
          layout.registers.join(",") === "ax,dx,bx" && registerMoves.length === 3 &&
          registerMoves[1].src.kind === "imm" && !registerMoves[1].form &&
          registerMoves[2].src.kind === "imm" && perArgForms.get(2)?.value === "lea") {
        [registerMoves[1], registerMoves[2]] = [registerMoves[2], registerMoves[1]];
      }
      parallelMoves(registerMoves, defaultRegDir === "r" && layout.registers.length > 0 && layout.stackParamCount > 0, preZeroPair ? false : zeroPair, cwdPair, compactZero, !preservesLegacyLirEncoding(lir) && layout.registers.includes("ax"));
    }
    const esSaves = deferredEsSaveBeforeCall.get(inst);
    if (esSaves) {
      for (const sv of esSaves) {
        if (sv.src.kind === "sreg" && sv.src.reg === "es" && !esDefined) {
          failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
        }
        emit("mov", [sv.dst, sv.src]);
      }
    }
    // On an explicit `order=rtl` call with register args, also allow independent
    // `mov si/di, reg` save-before-call transfers to slide past stack/register-arg
    // setup right before `call`, preserving their original order.
    if (!stagedCopy && !preservesLegacyLirEncoding(lir) && layout.registers.length > 0 &&
        ((inst.stage !== "before-push" &&
          (inst.stage === "after-push" || ((layout.cleanup === "callee" || layout.stackBytes === 0) &&
            hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")))) ||
         (inst.stage === "before-push" && layout.cleanup === "callee" &&
          hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")))) {
      const scanStart = Math.max(0, stackSetupStart - (inst.stage === "before-push" ? 2 : 1));
      const movedSaves: MirInst[] = [];
      for (let k = insts.length - 2; k >= scanStart; k--) {
        const cand = insts[k];
        const [cd, cs] = cand.operands;
        if (cand.op !== "mov" || !cand.origin || hints.listForNode(cand.origin.nodeId).some(h => h.key !== "loc")) continue;
        if (cd?.kind !== "reg16" || (cd.reg !== "si" && cd.reg !== "di")) continue;
        if (cs?.kind !== "reg16" || !["ax", "bx", "cx", "dx"].includes(cs.reg)) continue;
        const tail = insts.slice(k + 1);
        const dLanes = operandLanes(cd), sLanes = operandLanes(cs);
        if (tail.every(mi => {
          if (mi.op === "call" || mi.op === "int") return false;
          const eff = describeMirInst(mi);
          return !eff.readsRegs.some(l => dLanes.includes(l)) &&
            !eff.writesRegs.some(l => dLanes.includes(l) || sLanes.includes(l));
        })) {
          insts.splice(k, 1);
          movedSaves.unshift(cand);
          if (inst.stage !== "before-push" || movedSaves.length >= 2) break;
        }
      }
      if (movedSaves.length > 0) insts.push(...movedSaves);
    }
    if (!preservesLegacyLirEncoding(lir) && layout.registers.length > 0 && layout.stackBytes > 0 &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
      let from = f51RegSetupStart;
      while (from > stackSetupStart && insts[from - 1].op !== "push" && insts[from - 1].op !== "call") from--;
      f51ReuseRepeatedLoads(insts, from);
    }
    // F53c/e: hoist an independent outgoing word across a contiguous
    // pure setup, without crossing another push, call, or unknown store.
    if (!preservesLegacyLirEncoding(lir) &&
        !stagedCopy && (hints.peek("lir", inst.origin.nodeId, "order") === "rtl" || inst.stage === "before-push")) {
      const volatileNodes = new Set([...lir.blocks.values()].flatMap(b => b.insts
        .filter(n => (n.kind === "load-global" || n.kind === "load-ind") && n.volatile)
        .map(n => n.origin.nodeId)));
      const pureOps = new Set(["mov","lea","add","sub","inc","dec","shl","shr","sar","and","or","xor","cwd","cbw"]);
      const canCross = (push: MirInst, setup: MirInst): boolean => {
        if (!setup.origin || !pureOps.has(setup.op) || volatileNodes.has(setup.origin.nodeId) ||
            hints.listForNode(setup.origin.nodeId).some(h => h.key === "pad" || h.key === "form")) return false;
        const arg = push.operands[0], eff = describeMirInst(setup);
        if (arg.kind === "sreg" && setup.op === "lea") return false;
        if (eff.writesRegs.some(l => l === "sp" || l === "bp" || l === "ds" || l === "ss" || l === "es" || operandLanes(arg).includes(l)) ||
            eff.readsRegs.includes("sp")) return false;
        if (eff.memory === "write" || eff.memory === "read-write") {
          const dst = setup.operands[0];
          if (eff.memory === "write" && inst.stage !== "before-push") return false;
          if (dst.kind !== "mem" || dst.base !== "bp" || dst.index || dst.disp >= 0 || (dst.seg && dst.seg !== "ss") ||
              arg.kind !== "mem" || arg.base !== "bp" || f51TouchesFrameSlot(setup, arg)) return false;
        }
        return true;
      };
      // Only process actual argument pushes (no saved scratch words).
      const tail = insts.slice(stackSetupStart);
      if (tail.filter(n => n.op === "push").length * 2 === layout.stackBytes &&
          !tail.some(n => n.op === "pop" || n.op === "call" || n.op === "int")) {
        for (const push of tail.filter(n => n.op === "push")) {
          const arg = push.operands[0];
          const independent = arg.kind === "imm" || arg.kind === "mem" && arg.width === 2 &&
            !arg.index && (arg.base === "bp" && (!arg.seg || arg.seg === "ss") ||
              !arg.base && (!arg.seg || arg.seg === "ds")) ||
            layout.registers.length > 0 && inst.stage === "after-push" && arg.kind === "sreg" && (arg.reg === "ds" || arg.reg === "ss");
          if (!independent) continue;
          const at = insts.indexOf(push);
          let dest = at;
          while (dest > 0 && canCross(push, insts[dest - 1])) dest--;
          const crossed = insts.slice(dest, at);
          const addressSetup = crossed.some(n => n.op === "lea" ||
            ["shl", "shr", "sar"].includes(n.op) && n.operands[0]?.kind === "reg16" &&
            BASE_REGS.some(r => r === (n.operands[0] as Register).reg));
          const arithmeticSetup = crossed.some(n => !["mov", "lea", "shl", "shr", "sar"].includes(n.op));
          // Keep a standalone scalar shift in its original position;
          // the new shift-hoist rule is for effective-address setup.
          if (dest < at && (arg.kind === "sreg" || addressSetup || arithmeticSetup ||
              arg.kind === "mem" && arg.base === "bp" && arg.disp < 0)) {
            insts.splice(at, 1);
            insts.splice(dest, 0, push);
          }
        }
      }
    }
    // F58e: consume stack values before recycling their AX register for
    // later register arguments. Restrict these schedules to explicitly RTL,
    // mixed callee-cleaned calls with a complete, local argument setup.
    if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r" && !inst.indirect &&
        !stagedCopy && layout.cleanup === "callee" && layout.registers.length > 0 &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
      const ax = reg("ax"), dx = reg("dx"), bx = reg("bx");
      const ownPushes = insts.map((n, i) => n.op === "push" ? i : -1).filter(i => i >= 0);
      const count = layout.stackBytes / 2;
      const first = ownPushes.at(-count) ?? -1;
      const noNested = count > 0 && first >= 0 && insts.slice(first).every(n =>
        n.op !== "call" && n.op !== "int" && n.op !== "pop" && n.op !== "jmp" && n.op !== "jcc");
      const overwriteBeforeUse = (start: number, r: Register): boolean => {
        const pending = new Set(operandLanes(r));
        for (const n of insts.slice(start)) {
          const e = describeMirInst(n);
          if (e.readsRegs.some(l => pending.has(l))) return false;
          for (const l of e.writesRegs) pending.delete(l);
          if (!pending.size) return true;
        }
        return !layout.registers.some(r => lanesOfReg(r as Reg16).some(l => pending.has(l))) &&
          ![...pending].some(l => afterCall.has(l) && !resultLanes.has(l));
      };
      const volatileNodes = new Set([...lir.blocks.values()].flatMap(b => b.insts
        .filter(n => (n.kind === "load-global" || n.kind === "load-ind") && n.volatile)
        .map(n => n.origin.nodeId)));
      const pure = (n: MirInst): boolean => {
        const e = describeMirInst(n);
        return ["mov", "lea", "add", "sub", "shl", "shr", "sar", "inc", "dec", "cbw"].includes(n.op) &&
          e.memory !== "write" && e.memory !== "read-write" && e.stackDelta === 0 &&
          !e.readsRegs.includes("sp") &&
          !e.writesRegs.some(l => ["sp", "bp", "ss", "ds", "cs"].includes(l)) &&
          !hints.listForNode(n.origin?.nodeId ?? 0).some(h => h.key === "pad") &&
          !volatileNodes.has(n.origin?.nodeId ?? 0);
      };
      const plainPush = (n: MirInst): boolean => n.op === "push" && !n.byteArgumentPush && !n.encoding?.segOverride;
      const bpWord = (o: MirOperand): boolean => o.kind === "mem" && o.width === 2 &&
        o.base === "bp" && !o.index && !o.seg;
      // A sign-extended byte supplies two consecutive arguments. The
      // preceding address and frame argument do not need to keep it live.
      if (noNested && count >= 4 && first >= 3) {
        const [load, ext, lea, pushAddr, pushFrame, p1, p2] = insts.slice(first - 3, first + 4);
        if (p2 && load.op === "mov" && same(load.operands[0], reg("al")) &&
            load.operands[1]?.kind === "mem" && !load.operands[1].seg &&
            ext.op === "cbw" && lea.op === "lea" && same(lea.operands[0], dx) && bpWord(lea.operands[1]) &&
            [pushAddr, pushFrame, p1, p2].every(plainPush) &&
            same(pushAddr.operands[0], dx) && bpWord(pushFrame.operands[0]) &&
            same(p1.operands[0], ax) && same(p2.operands[0], ax) &&
            [load, ext, lea].every(pure) && overwriteBeforeUse(first + 4, dx)) {
          const prev = insts[first - 4];
          const baseLoad = load.operands[1].base === "bx" && prev?.op === "mov" &&
            same(prev.operands[0], bx) && bpWord(prev.operands[1]) && pure(prev);
          const at = first - (baseLoad ? 4 : 3);
          insts.splice(at, first + 2 - at, { ...lea, operands: [ax, lea.operands[1]] },
            { ...pushAddr, operands: [ax] }, pushFrame, ...(baseLoad ? [prev] : []), load, ext);
        }
      }
      // A one-word immediate may be pushed ahead of the independent
      // frame load and INC that prepare a register argument. Keep the
      // preceding frame write before the push (stage=before-push).
      if (noNested && count === 1 && inst.stage === "before-push" && first >= 2) {
        const [load, increment, push] = insts.slice(first - 2, first + 1);
        if (load.op === "mov" && load.operands[0]?.kind === "reg16" &&
            bpWord(load.operands[1]) && increment.op === "inc" &&
            same(increment.operands[0], load.operands[0]) &&
            plainPush(push) && push.operands[0].kind === "imm" &&
            layout.registers.includes(load.operands[0].reg) && [load, increment].every(pure)) {
          insts.splice(first - 2, 3, push, load, increment);
        }
      }
      // Four independent surface words precede a computed endpoint and a
      // constant (or a padded frame byte). Push the endpoint in AX before the later AX/BX setup,
      // eliminating the temporary DX copy once DX is redefined.
      if (noNested && count === 6 && inst.stage === "after-push" &&
          layout.registers.join(",") === "ax,dx,bx") {
        const pushIndices = insts.map((n, i) => n.op === "push" ? i : -1).filter(i => i >= 0).slice(-6);
        const [p, , , q, r, t] = pushIndices;
        const surface = insts.slice(p, q + 1);
        const endpoint = insts[r], constant = insts[t];
        const colorLoad = t === r + 2 ? insts[r + 1] : undefined;
        const frameColor = colorLoad?.operands[1];
        const byteColor = constant.byteArgumentPush && same(constant.operands[0], dx) &&
          colorLoad?.op === "mov" && same(colorLoad.operands[0], reg("dl")) &&
          frameColor?.kind === "mem" && frameColor.width === 1 && frameColor.base === "bp" &&
          !frameColor.index && !frameColor.seg && pure(colorLoad);
        const constantColor = t === r + 1 && plainPush(constant) && constant.operands[0].kind === "imm";
        if (q === p + 3 && (constantColor || byteColor) && surface.every(n => {
          const o = n.operands[0];
          return plainPush(n) && o.kind === "mem" && o.width === 2 && !o.base && !o.index && !o.seg;
        }) && plainPush(endpoint) && same(endpoint.operands[0], dx) &&
            overwriteBeforeUse(t + 1, dx)) {
          const before = insts.slice(0, r);
          const copyAt = before.findLastIndex(n => n.op === "mov" &&
            same(n.operands[0], dx) && same(n.operands[1], ax));
          if (copyAt >= 0 && (copyAt < p || copyAt > q) &&
              insts.slice(copyAt + 1, r).every(n => surface.includes(n) ||
                pure(n) && !describeMirInst(n).readsRegs.some(l => operandLanes(dx).includes(l)) &&
                !describeMirInst(n).writesRegs.some(l => operandLanes(dx).includes(l))) &&
              // Require the prefix to be an isolated ES-address setup;
              // the surface pushes read DS and cannot depend on ES.
              insts.slice(0, p).every(pure) && insts.slice(0, p).some(n =>
                n.op === "mov" && n.operands[0]?.kind === "sreg" && n.operands[0].reg === "es")) {
            const prefix = insts.slice(0, copyAt).filter(n => !surface.includes(n));
            const later = insts.slice(copyAt + 1, r).filter(n => !surface.includes(n));
            // When retargeting the padded byte, the later setup must
            // completely redefine AX before observing the new low lane.
            let axReplaced = !byteColor;
            if (byteColor) {
              const firstAxUse = later.find(n => {
                const e = describeMirInst(n);
                return [...e.readsRegs, ...e.writesRegs].some(l => operandLanes(ax).includes(l));
              });
              axReplaced = firstAxUse
                ? !describeMirInst(firstAxUse).readsRegs.some(l => operandLanes(ax).includes(l)) &&
                  operandLanes(ax).every(l => describeMirInst(firstAxUse).writesRegs.includes(l))
                : overwriteBeforeUse(t + 1, ax);
            }
            if (axReplaced) insts.splice(0, t + 1, ...surface, ...prefix,
              { ...endpoint, operands: [ax] },
              ...(byteColor ? [{ ...colorLoad!, operands: [reg("al"), frameColor!] },
                { ...constant, operands: [ax] }] : [constant]), ...later);
          }
        }
      }
    }
    // F55d: hoist a constant long divisor as one pair across pure
    // numerator setup, including IMUL and carry chains. Never cross
    // another call, outgoing push, volatile access, or frame write.
    if (divisorPushes) {
      const at = insts.indexOf(divisorPushes[0]);
      if (at >= 0 && insts[at + 1] === divisorPushes[1]) {
        const volatileNodes = new Set([...lir.blocks.values()].flatMap(b => b.insts
          .filter(n => (n.kind === "load-global" || n.kind === "load-ind") && n.volatile)
          .map(n => n.origin.nodeId)));
        const pureOps = new Set(["mov", "lea", "add", "sub", "inc", "dec", "shl", "shr", "sar",
          "and", "or", "xor", "cwd", "cbw", "imul", "mul", "adc", "sbb", "neg", "not"]);
        let dest = at;
        while (dest > 0) {
          const setup = insts[dest - 1], eff = describeMirInst(setup);
          if (!setup.origin || !pureOps.has(setup.op) || volatileNodes.has(setup.origin.nodeId) ||
              hints.listForNode(setup.origin.nodeId).some(h => h.key === "pad") ||
              eff.memory === "write" || eff.memory === "read-write" || eff.readsRegs.includes("sp") ||
              eff.writesRegs.some(l => ["sp", "bp", "ds", "ss", "es"].includes(l))) break;
          dest--;
        }
        if (dest < at && insts.slice(dest, at).some(n => !["mov", "lea", "shl", "shr", "sar"].includes(n.op))) {
          insts.splice(at, 2);
          insts.splice(dest, 0, ...divisorPushes);
        }
      }
    }
    // F58c: a staged RTL outer call can have its nested call's register
    // setup (or index setup for its memory arguments) emitted before the
    // outer constant pushes. Move only the leading immediate words across
    // pure setup; never cross a memory write, a stack access or another call.
    if (!preservesLegacyLirEncoding(lir) && inst.stage &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl" && !stagedCopy &&
        insts.slice(stackSetupStart).some(n => n.op === "call")) {
      let end = stackSetupStart;
      while (insts[end]?.op === "push" && insts[end].operands[0]?.kind === "imm") end++;
      if (end > stackSetupStart) {
        const volatileNodes = new Set([...lir.blocks.values()].flatMap(b => b.insts
          .filter(n => (n.kind === "load-global" || n.kind === "load-ind") && n.volatile)
          .map(n => n.origin.nodeId)));
        let start = stackSetupStart;
        while (start > 0) {
          const n = insts[start - 1], eff = describeMirInst(n);
          if (!n.origin || volatileNodes.has(n.origin.nodeId) ||
              hints.listForNode(n.origin.nodeId).some(h => h.key === "pad") ||
              !["mov", "lea", "add", "sub", "shl", "shr", "sar", "imul"].includes(n.op) ||
              eff.memory === "write" || eff.memory === "read-write" ||
              eff.readsRegs.includes("sp") || eff.writesRegs.some(l => ["sp", "bp", "ss", "ds", "es"].includes(l))) break;
          start--;
        }
        if (start < stackSetupStart) {
          const pushes = insts.splice(stackSetupStart, end - stackSetupStart);
          insts.splice(start, 0, ...pushes);
        }
      }
    }
    // An outer staged call may save an AX coordinate before its pushes,
    // then call a string-width-like helper with a stack address and zero
    // in AX. Keep the coordinate in AX until that helper's zeroing; CX
    // can hold the transient stack address instead. The inner call must
    // consume AX only and clobber CX, and no crossed setup may touch AX
    // or the saved register.
    if (!preservesLegacyLirEncoding(lir) && inst.stage === "before-push" && rtlPlan &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl" &&
        !layout.registers.length && stackSetupStart > 0) {
      const ax = reg("ax"), cx = reg("cx");
      const saveAt = stackSetupStart - 1, save = insts[saveAt];
      const [dst, src] = save.operands;
      const innerAt = insts.findIndex((n, i) => i >= stackSetupStart && n.op === "call");
      if (save.op === "mov" && dst?.kind === "reg16" && ["si", "di"].includes(dst.reg) &&
          same(src, ax) && innerAt >= stackSetupStart + 4 &&
          insts[innerAt].callLayout?.registers.join(",") === "ax" &&
          insts[innerAt].callLayout?.cleanup === "callee" &&
          lanesOfReg("cx").every(l => describeMirInst(insts[innerAt]).writesRegs.includes(l))) {
        const [lea, seg, push, zero] = insts.slice(innerAt - 4, innerAt);
        const addr = lea.operands[1];
        const lanes = [...operandLanes(ax), ...operandLanes(dst)];
        if (lea.op === "lea" && same(lea.operands[0], ax) && addr?.kind === "mem" &&
            addr.base === "bp" && !addr.index && !addr.seg &&
            seg.op === "push" && seg.operands[0]?.kind === "sreg" && seg.operands[0].reg === "ss" &&
            push.op === "push" && same(push.operands[0], ax) && !push.byteArgumentPush &&
            (zero.op === "sub" || zero.op === "xor") && same(zero.operands[0], ax) && same(zero.operands[1], ax) &&
            insts.slice(stackSetupStart, innerAt - 4).every(n => {
              const e = describeMirInst(n);
              return ["push", "mov", "inc"].includes(n.op) &&
                ![...e.readsRegs, ...e.writesRegs].some(l => lanes.includes(l)) &&
                !e.writesRegs.some(l => ["bp", "ss", "ds"].includes(l)) &&
                (n.op === "push" || e.memory !== "write" && e.memory !== "read-write");
            }) && ![save,lea,push].some(n => hints.listForNode(n.origin?.nodeId ?? 0).some(h =>
              h.key === "loc" || h.key === "pad" || h.key === "seg"))) {
          insts[innerAt - 4] = { ...lea, operands: [cx, addr] };
          insts[innerAt - 2] = { ...push, operands: [cx] };
          insts.splice(innerAt - 1, 0, save);
          insts.splice(saveAt, 1);
        }
      }
    }
    // A staged two-word indexed argument may have materialized BX+SI/DI
    // immediately before the two pushes. The direct-call ABI clobbers BX
    // and flags, so use the original effective address instead. Restrict
    // this to exactly one wide argument with no register arguments.
    if (!preservesLegacyLirEncoding(lir) && inst.stage === "after-push" &&
        !inst.indirect && !layout.registers.length && layout.stackBytes === 4 &&
        inst.stackArgBytes?.length === 1 && inst.stackArgBytes[0] === 4 && insts.length >= 3) {
      const [add, hi, lo] = insts.slice(-3);
      const [base, index] = add.operands;
      const h = hi.operands[0], l = lo.operands[0];
      if (add.op === "add" && same(base, reg("bx")) && index?.kind === "reg16" &&
          (index.reg === "si" || index.reg === "di") && hi.op === "push" && lo.op === "push" &&
          h?.kind === "mem" && l?.kind === "mem" && h.width === 2 && l.width === 2 &&
          h.base === "bx" && l.base === "bx" && !h.index && !l.index && !h.seg && !l.seg &&
          h.disp === l.disp + 2 && !intersects(lanesOfReg("bx"), afterCall)) {
        insts.splice(-3, 3, { ...hi, operands: [{ ...h, index: index.reg }] },
          { ...lo, operands: [{ ...l, index: index.reg }] });
      }
    }
    // A near-to-far offset already held in a saved register needs no AX
    // staging copy when only the pushed word consumes AX. The direct
    // stack-only call clobbers AX; preserve the original SI/DI value.
    if (!preservesLegacyLirEncoding(lir) && inst.stage === "before-push" &&
        !inst.indirect && !layout.registers.length && insts.length >= 3 &&
        !lanesOfReg("ax").some(l => afterCall.has(l) && !resultLanes.has(l))) {
      for (let k = Math.max(0, stackSetupStart - 1); k + 2 < insts.length; k++) {
        const [copy, seg, push] = insts.slice(k, k + 3);
        const [dst, src] = copy.operands;
        if (copy.op === "mov" && same(dst, reg("ax")) && src?.kind === "reg16" &&
            (src.reg === "si" || src.reg === "di") && seg.op === "push" && seg.operands[0]?.kind === "sreg" && seg.operands[0].reg === "ds" &&
            push.op === "push" && same(push.operands[0], dst) &&
            insts.slice(k + 3).every(n => n.op === "push" && !describeMirInst(n).readsRegs.some(l => lanesOfReg("ax").includes(l)))) {
          insts.splice(k, 3, seg, { ...push, operands: [src] });
          break;
        }
      }
    }
    // For an explicitly staged mixed call, a direct BX address setup is
    // independent of the two BP-relative coordinate loads. Similarly a
    // borrow-to-bool DX setup can follow the two pure frame-word pushes.
    // The matched MOV/LEA/PUSH instructions neither write flags nor touch
    // the compared DS word, and no other argument or control flow moves.
    if (!preservesLegacyLirEncoding(lir) && !inst.indirect && inst.stage === "after-push" &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl") {
      const frame = (op: MirOperand | undefined) => op?.kind === "mem" && op.width === 2 &&
        op.base === "bp" && !op.index && (!op.seg || op.seg === "ss");
      const direct = (op: MirOperand | undefined) => op?.kind === "mem" && op.width === 2 &&
        !op.base && !op.index && (!op.seg || op.seg === "ds");
      // Several typed far stack arguments can share one temporary ES
      // scope. The ordinary selector saves/restores ES for each read so
      // an explicit ES consumer after the pushes observes its original
      // value. For identical frame-based LES reads, keep the original ES
      // in dead AX instead, push words directly, and use CL for byte
      // arguments (whose high stack byte is unspecified by the ABI).
      let scopedEsStaged = false;
      if (layout.registers.join(",") === "ax,dx,bx" && inst.stackArgBytes) {
        const widths = [...inst.stackArgBytes].reverse().flatMap(w=>w===4?[2,2]:[w]);
        const deadUntilCall = (lanes: readonly RegLane[], from: number): boolean => {
          const pending = new Set(lanes);
          for (const n of insts.slice(from)) {
            const e = describeMirInst(n);
            if (e.readsRegs.some(l=>pending.has(l)) || n.op === "call" || n.op === "int" || e.isTerminator) return false;
            for (const l of e.writesRegs) pending.delete(l);
          }
          return !layout.registers.some(r=>lanesOfReg(r as Reg16).some(l=>pending.has(l)));
        };
        for (let at=stackSetupStart; at+9<insts.length; at++) {
          const setup = insts[at+1];
          if (setup?.op !== "les" || !same(setup.operands[0],reg("si")) || !frame(setup.operands[1])) continue;
          const before = insts.slice(stackSetupStart,at);
          if (before.some(n=>n.op === "call" || n.op === "int" || n.op === "pop" || describeMirInst(n).isTerminator)) continue;
          const firstWord=before.filter(n=>n.op === "push").length;
          const reads: {load:MirInst; mem:MirMemOperand; byte:boolean}[]=[];
          let after=at;
          while (after+4<insts.length) {
            const [save,les,load,restore,push]=insts.slice(after,after+5);
            const mem=load.operands[1];
            if (save.op!=="push" || !(save.operands[0]?.kind==="sreg" && save.operands[0].reg==="es") || les.op!=="les" ||
                !same(les.operands[0],setup.operands[0]) || !same(les.operands[1],setup.operands[1]) ||
                load.op!=="mov" || mem?.kind!=="mem" || mem.seg!=="es" || mem.base!=="si" || mem.index ||
                !same(load.operands[0],reg(mem.width===1?"al":"ax")) ||
                restore.op!=="pop" || !(restore.operands[0]?.kind==="sreg" && restore.operands[0].reg==="es") || push.op!=="push" ||
                !same(push.operands[0],reg("ax")) || widths[firstWord+reads.length]!==mem.width ||
                [save,les,load,restore,push].some(n=>hints.listForNode(n.origin?.nodeId??0).some(h=>h.key==="pad"))) break;
            reads.push({load,mem,byte:mem.width===1}); after+=5;
          }
          if (reads.length<3 || !reads.some(r=>r.byte) || !deadUntilCall(lanesOfReg("ax"),after) ||
              !deadUntilCall(["cl"],after) || insts.slice(after).some(n=>n.op==="pop") ||
              firstWord+reads.length+insts.slice(after).filter(n=>n.op==="push").length!==widths.length) continue;
          let restoreAt=after;
          while (restoreAt<insts.length && insts[restoreAt].op==="push" && insts[restoreAt].operands[0]?.kind==="imm") restoreAt++;
          const groups:MirInst[]=[{op:"mov",operands:[reg("ax"),sreg("es")],origin:setup.origin},setup];
          for (const r of reads) {
            if (r.byte) groups.push({...r.load,operands:[reg("cl"),r.mem]}, {op:"push",operands:[reg("cx")],byteArgumentPush:true,origin:r.load.origin});
            else groups.push({op:"push",operands:[r.mem],origin:r.load.origin});
          }
          insts.splice(at,restoreAt-at,...groups,...insts.slice(after,restoreAt),{op:"mov",operands:[sreg("es"),reg("ax")],origin:setup.origin});
          scopedEsStaged = true;
          break;
        }
      }
      // The restored ES feeds the DX coordinate. Complete that read and
      // its arithmetic before the independent AX frame coordinate. Both
      // DEC instructions preserve CF; the following BX INCs and call
      // consume no intervening flag result.
      if (scopedEsStaged && insts.length>=8) {
        const [a,ad,d,da,dd,b,bi1,bi2]=insts.slice(-8);
        const isDec=(n:MirInst,r:Reg16)=>n.op==="dec" && same(n.operands[0],reg(r));
        const isInc=(n:MirInst,r:Reg16)=>n.op==="inc" && same(n.operands[0],reg(r));
        if (a.op==="mov" && same(a.operands[0],reg("ax")) && frame(a.operands[1]) && isDec(ad,"ax") &&
            d.op==="mov" && same(d.operands[0],reg("dx")) && d.operands[1]?.kind==="mem" && d.operands[1].seg==="es" &&
            d.operands[1].base==="bx" && !d.operands[1].index && da.op==="add" && same(da.operands[0],reg("dx")) &&
            frame(da.operands[1]) && isDec(dd,"dx") && b.op==="mov" && same(b.operands[0],reg("bx")) && frame(b.operands[1]) &&
            isInc(bi1,"bx") && isInc(bi2,"bx")) insts.splice(-8,8,d,da,dd,a,ad,b,bi1,bi2);
      }
      // A segment transfer used by later ES-based geometry can follow
      // independent direct DS surface words; neither operand depends on ES.
      if (layout.registers.join(",") === "ax,dx,bx") for (let at=Math.max(0,stackSetupStart-layout.stackBytes/2-1); at<insts.length;at++) {
        const n=insts[at];
        if (n.op!=="mov" || n.operands[0]?.kind!=="sreg" || n.operands[0].reg!=="es" ||
            !same(n.operands[1],reg("dx")) || hints.listForNode(n.origin?.nodeId??0).some(h=>h.key==="pad")) continue;
        let end=at+1;
        while (end<insts.length && insts[end].op==="push" && direct(insts[end].operands[0])) end++;
        if (end-at>=3) { insts.splice(at,end-at,...insts.slice(at+1,end),n); break; }
      }
      // A resident LES used only for final stack-memory arguments can
      // follow independent frame/constant pushes in an explicitly staged
      // call. A final pair of private frame copies may remain after the
      // pushes. Do not cross any other use of ES or of the LES base.
      if (!layout.registers.length && layout.stackBytes >= 4) {
        const words = layout.stackBytes / 2;
        let end = insts.length;
        while (end > 0 && insts.length - end < 2 && f51SinkableTransfer(insts[end-1]) &&
            frame(insts[end-1].operands[0])) end--;
        const lesAt = end - words - 1;
        const les = insts[lesAt];
        const pushes = insts.slice(lesAt + 1,end);
        if (les?.op === "les" && les.operands[0]?.kind === "reg16" && frame(les.operands[1]) &&
            pushes.length === words && pushes.every(n=>n.op === "push") &&
            !hints.listForNode(les.origin?.nodeId ?? 0).some(h=>h.key === "pad")) {
          const base = les.operands[0].reg;
          const count = pushes.findIndex(n => {
            const op = n.operands[0];
            return !(op.kind === "imm" || frame(op) ||
              op.kind === "sreg" && (op.reg === "ds" || op.reg === "ss") ||
              op.kind === "reg16" && op.reg !== base && op.reg !== "sp");
          });
          if (count > 0 && pushes.slice(count).every(n=> {
            const op = n.operands[0];
            return op.kind === "mem" && op.seg === "es" && op.base === base && !op.index;
          })) insts.splice(lesAt, words+1, ...pushes.slice(0,count),les,...pushes.slice(count));
        }
      }
      if (registerFormIndices.has(2) && layout.registers.join(",") === "ax,dx,bx" &&
          insts.length >= stackSetupStart + 3) {
        const [a,d,b] = insts.slice(-3);
        if (a.op === "mov" && same(a.operands[0],reg("ax")) &&
            d.op === "mov" && same(d.operands[0],reg("dx")) && frame(d.operands[1]) &&
            b.op === "lea" && same(b.operands[0],reg("bx")) && direct(b.operands[1])) {
          if (frame(a.operands[1])) insts.splice(-3,3,b,a,d);
          else if (a.operands[1]?.kind==="mem" && a.operands[1].seg==="es" && a.operands[1].base==="bx" && !a.operands[1].index)
            insts.splice(-3,3,a,b,d);
        }
      }
      if (layout.registers.join(",") === "ax,dx" && layout.stackBytes === 4 && insts.length >= 6) {
        const [cmp,sbb,neg,hi,lo,a] = insts.slice(-6);
        if (cmp.op === "cmp" && direct(cmp.operands[0]) && isImm(cmp.operands[1],1) &&
            sbb.op === "sbb" && sbb.operands.every(o=>same(o,reg("dx"))) &&
            neg.op === "neg" && same(neg.operands[0],reg("dx")) &&
            hi.op === "push" && frame(hi.operands[0]) && lo.op === "push" && frame(lo.operands[0]) &&
            a.op === "mov" && same(a.operands[0],reg("ax")) && frame(a.operands[1]) &&
            [cmp,sbb,neg,hi,lo,a].every(n=>!hints.listForNode(n.origin?.nodeId ?? 0).some(h=>h.key === "pad")))
          insts.splice(-6,6,hi,lo,cmp,sbb,neg,a);
      }
    }
    const segHint = hints.peek("select", inst.origin.nodeId, "seg")
      ? hints.consume("select", inst.origin.nodeId, "seg") : undefined;
    if (segHint && (segHint !== "reload" && segHint !== "reuse" ||
        segHint === "reuse" && !inst.sameSegmentFar || segHint === "reload" && inst.sameSegmentFar && !inst.farTarget)) {
      failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "seg=" + segHint + " is not legal on a call", span: origin?.span, nodeId: origin?.nodeId });
    }
    if (inst.indirect) {
      const target = value(inst.indirect.value), far = layout.returnKind === "far";
      const invoke = (operand: MirOperand) => insts.push({op:"call",operands:[operand],encoding:far ? {farIndirect:true} : undefined,
        callLayout:layout,callRegisterBytes:[],callStackArgBytes:inst.stackArgBytes,callReturnBytes,origin});
      if (inst.indirect.frameHi) {
        const hi = value(inst.indirect.frameHi);
        if (target.kind !== "mem" || hi.kind !== "mem" || target.base !== "bp" || hi.base !== "bp" || hi.disp !== target.disp + 2)
          failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"far callback needs a contiguous frame pair",span:origin?.span});
        invoke(target);
      } else if (!inst.indirect.slot) {
        if (target.kind === "imm") failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"indirect call requires a word pointer",span:origin?.span});
        invoke(target);
      } else if (target.kind === "imm") invoke({kind:"mem",width:2,disp:target.value & 65535});
      else {
        const callAt = (base: "bx"|"si"|"di")=>invoke({kind:"mem",width:2,base,disp:0,...(inst.indirect!.segment === "ss" ? {seg:"ss" as const} : {})});
        if (target.kind === "reg16" && BASE_REGS.includes(target.reg as typeof BASE_REGS[number])) callAt(target.reg as "bx"|"si"|"di");
        else {
          // The call must see its arguments at the top of the stack. Do not
          // use the spilling scratch helper to stage its effective address.
          const addrReg = BASE_REGS.find(r=>r === "bx" || alloc.frameContract.saves.includes(r));
          if (!addrReg || intersects(lanesOfReg(addrReg),afterCall)) failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"no call address register available",span:origin?.span});
          move(reg(addrReg),target); callAt(addrReg);
        }
      }
    } else if (inst.sameSegmentFar && segHint !== "reload" &&
        (form?.value !== "far" || segHint === "reuse" || !inst.farTarget)) {
      emit("push", [{ kind: "sreg", reg: "cs" }]);
      insts.push({ op: "call", operands: [label(inst.asmTarget)], callLayout: layout,
        callPushedCs: true, callRegisterBytes: layout.registers.map((_, i) => inst.args[i].width), callStackArgBytes: inst.stackArgBytes, callReturnBytes, origin });
    } else {
      const target: MirOperand = inst.farTarget ? { kind: "far", ...inst.farTarget } : label(inst.asmTarget);
      insts.push({ op: "call", operands: [target], callLayout: layout, callRegisterBytes: layout.registers.map((_, i) => inst.args[i].width), callStackArgBytes: inst.stackArgBytes, callReturnBytes, origin });
    }
    const emittedCall = insts.at(-1)!;
    if (!preservesLegacyLirEncoding(lir) && (nestedAfterPushCalls.has(inst) || inst.stage === "after-push" &&
        hints.peek("lir", inst.origin.nodeId, "order") === "rtl")) f51fRtlAfterPushCalls.add(emittedCall);
    if (sharedTail) {
      sharedTailCalls.push(emittedCall);
      if (sharedResetSp) explicitSharedResets.add(emittedCall);
      if (form?.value === "shared-call-anchor") sharedTailAnchorCalls.add(emittedCall);
      if (!preservesLegacyLirEncoding(lir)) {
        const anchor = hints.consume("select", inst.origin.nodeId, "anchor");
        if (anchor) sharedCallAnchors.set(emittedCall, anchor);
      }
    }
    farBaseCache = undefined;
    currentEs = applyEsEffect(currentEs, DEFAULT_CALL_EFFECT);
    esDefined = false;
    explicitEsLive = false;
    live = afterCall;
    if (layout.cleanup === "caller" && layout.stackBytes > 0) {
      const inOuterRtlSlice = !preservesLegacyLirEncoding(lir) && currentBlockRtlSliceInsts.has(inst);
      if (sharedKeepSp) {
        emit("add", [reg("sp"), imm(layout.stackBytes)]);
      } else if (sharedResetSp) {
        requireForm(!inOuterRtlSlice, form!);
        emit("mov", [reg("sp"), reg("bp")]);
        sharedResetInsts.add(insts.at(-1)!);
      } else if ((form?.value === "reset-sp" && mayDeferToLeave) ||
          (sharedTail && canResetFrame && alloc.frameKind === "enter" && mayDeferToLeave)) {
        emit("add", [reg("sp"), imm(layout.stackBytes)]);
        terminalCleanups.push({block:insts,call:emittedCall,cleanup:insts.at(-1)!,form:form!,...(sharedTail ? {optional:true as const} : {})});
      } else if (form?.value === "reset-sp" || sharedTail && canResetFrame) {
        emit("mov", [reg("sp"), reg("bp")]);
      } else if (sharedTail && !rtlShared && !inOuterRtlSlice && layout.stackBytes === 2 && inst.args[layout.registers.length]?.width === 2 &&
          !inst.stackArgBytes?.includes(1)) {
        // A discarded caller word can be popped into the clobbered CX
        // without disturbing the return pair or saved-register stack.
        emit("pop", [reg("cx")]);
      } else {
        emit("add", [reg("sp"), imm(layout.stackBytes)]);
        if (form?.value !== "keep-sp") callerCleanups.push({ block: insts, inst: insts.at(-1)! });
      }
    }
    if (inst.dst && inst.dstHi) {
      parallelMoves([
        { dst: value(inst.dst), src: reg("ax"), width: 2 },
        { dst: value(inst.dstHi), src: reg("dx"), width: 2 },
      ]);
    } else if (inst.dst) move(value(inst.dst), reg(inst.dst.width === 2 ? "ax" : "al"));
  }

  function selectInst(inst: LirInst): void {
    const hintNode = "hintNodeId" in inst ? inst.hintNodeId : undefined;
    // A pad on a shared-call site trails the site's call/jump tail rather
    // than leading its argument setup, so the shared prefix still matches.
    // Defer it to the shared-call rewrite, which keeps trailing pads.
    const sharedPadNodes = !preservesLegacyLirEncoding(lir) && inst.kind === "call" &&
      SHARED_CALL_FORMS.has(String(formFor(hintNode, inst.origin.nodeId)))
      ? [hintNode, inst.origin.nodeId].filter((id): id is NodeId => id !== undefined && id !== lir.nodeId &&
          !termPadNodes.has(id) && hints.peekAttachment("select", id, "pad")?.consumed === false)
      : [];
    const sharedPads = [...new Set(sharedPadNodes)].map(id => hints.consume("select", id, "pad"));
    takePad(...[hintNode, inst.origin.nodeId].filter(id => id !== undefined && !termPadNodes.has(id)));
    const testedLater = (id: NodeId | undefined): boolean => {
      const tested = id === undefined ? undefined : orTruthNodes.get(id);
      return !!tested && instEffects(inst).defs.some(d => sameValue(d, tested));
    };
    const form = takeForm(testedLater(hintNode) ? undefined : hintNode,
      testedLater(inst.origin.nodeId) ? undefined : inst.origin.nodeId);
    switch (inst.kind) {
      case "mov":
        if (isAddrOfInst(inst)) {
          const slot = value(inst.src);
          if (slot.kind !== "mem") {
            failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "address-of local requires stack storage", span: origin?.span, nodeId: origin?.nodeId });
          }
          const dst = value(inst.dst);
          const wideDisp = !preservesLegacyLirEncoding(lir) && form?.value === "lea-imm16";
          if (form) requireForm((form.value === "lea" || wideDisp) && dst.kind === "reg16", form);
          if (dst.kind === "reg16") emit("lea", [dst, wideDisp ? { ...slot, dispWidth: 2 } : slot]);
          else scratch(2, [dst], tmp => { emit("lea", [tmp, slot]); move(dst, tmp); });
          return;
        }
        if (isStackArrayVal(inst.src) && !form) moveVal(value(inst.dst), inst.src);
        else {
          const dst = value(inst.dst);
          let src = value(inst.src);
          if (!form && src.kind === "mem" && src.base === "bp" && !src.index && src.width === 2 &&
              (dst.kind === "reg16" || (!preservesLegacyLirEncoding(lir) && dst.kind === "mem")) &&
              prologueStackCopies.has(src.disp)) {
            src = reg(prologueStackCopies.get(src.disp)!);
          }
          selectMov(dst, src, form);
        }
        return;
      case "extend": selectExtend(inst, form); return;
      case "alu": selectAlu(inst, form); return;
      case "shift": selectShift(inst, form); return;
      case "mul": selectMul(inst, form); return;
      case "cmp-val": {
        const dst = value(inst.dst), left = value(inst.left), right = value(inst.right);
        if (!preservesLegacyLirEncoding(lir) && !form && !inst.signed &&
            dst.kind === "reg8" && left.kind !== "imm" &&
            (inst.op === "<" || inst.op === ">=" && isImm(right, 1) ||
             inst.op === "!=" && isImm(right, 0))) {
          // x != 0 is the complement of the unsigned borrow from x - 1.
          const nonzero = inst.op !== "<";
          compare("<", false, left, nonzero ? imm(1) : right, inst.left.width);
          emit("sbb", [dst, dst]);
          emit(nonzero ? "inc" : "neg", [dst]);
          return;
        }
        if (defaultRegDir === "r" && !inst.signed && inst.op === "<" && dst.kind === "reg16" &&
            (!preservesLegacyLirEncoding(lir) || same(dst, left) || same(dst, right))) {
          compare(inst.op, false, left, right, inst.left.width, form);
          emit("sbb", [dst, dst]);
          emit("neg", [dst]);
          return;
        }
        if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r" && !inst.signed && inst.op === ">=" &&
            dst.kind === "reg16" && right.kind === "imm" && right.value === 1) {
          compare("<", false, left, right, inst.left.width, form);
          emit("sbb", [dst, dst]);
          emit("inc", [dst]);
          return;
        }
        const cc = compare(inst.op, inst.signed, left, right, inst.left.width, form);
        const done = fresh("cmp_done");
        emit("mov", [dst, imm(1)]);
        emit("jcc", [label(done)], undefined, cc);
        startBlock(fresh("cmp_false"));
        emit("mov", [dst, imm(0)]);
        startBlock(done);
        return;
      }
      case "unary": {
        if (form) requireForm(inst.op === "neg" && (form.value === "neg" || form.value === "not-inc"), form);
        const dst = value(inst.dst);
        move(dst, value(inst.src));
        emit(inst.op === "neg" && form?.value !== "not-inc" ? "neg" : "not", [dst]);
        if (form?.value === "not-inc") emit("inc", [dst]);
        return;
      }
      case "load-global": case "store-global": {
        const data = value(inst.kind === "load-global" ? inst.dst : inst.src);
        const mem: MirMemOperand = { kind: "mem", width: inst.width, disp: inst.address };
        if (inst.kind === "store-global" && data.kind === "imm") {
          if (!form) emit("mov", [mem, data]);
          else {
            requireForm(form.value === "moffs", form);
            scratch(inst.width, [mem], tmp => {
              move(tmp, data);
              move(mem, tmp);
            }, [inst.width === 1 ? "al" : "ax"]);
          }
          return;
        }
        if (form) requireForm(form.value === "moffs" && isRegister(data) &&
          data.reg === (inst.width === 1 ? "al" : "ax"), form);
        if (inst.kind === "load-global") move(data, mem);
        else if (isStackArrayVal(inst.src)) moveVal(mem, inst.src);
        else move(mem, data);
        return;
      }
      case "call": {
        selectCall(inst, form);
        const emitted = sharedTailCalls.at(-1);
        if (sharedPads.length && emitted && insts.includes(emitted)) sharedTrailingPads.set(emitted, sharedPads);
        else for (const pad of sharedPads) emitPad(pad);
        return;
      }
      case "intrinsic": selectIntrinsic(inst, form); return;
      case "divmod": selectDivmod(inst, form); return;
      case "store-ind":
        if (form && !(form.value === "dir-rm" && !preservesLegacyLirEncoding(lir) &&
            isStackArrayVal(inst.addr) && inst.width === 1)) illegal(form);
        if (isStackArrayVal(inst.addr)) {
          const baseSlot = value(inst.addr) as MirMemOperand;
          const dstMem: MirMemOperand = { ...baseSlot, width: inst.width, disp: baseSlot.disp + inst.disp };
          if (isStackArrayVal(inst.src)) moveVal(dstMem, inst.src);
          else selectMov(dstMem, value(inst.src), form);
        } else if (isStackArrayVal(inst.src)) {
          const addrOp = value(inst.addr);
          scratch(2, [addrOp], tmp => {
            emit("lea", [tmp, value(inst.src) as MirMemOperand]);
            indirect(addrOp, tmp, inst.width, inst.disp, false);
          });
        } else indirect(value(inst.addr), value(inst.src), inst.width, inst.disp, false);
        return;
      default: if (form && !(!preservesLegacyLirEncoding(lir) && (inst.kind === "sext16to32" && form.value === "cwd" && inst.src.kind === "imm" || inst.kind === "shift-pair" && form.value === "sub-zero" || inst.kind === "mul-wide" && form.value === "shift-add"))) illegal(form);
    }
    switch (inst.kind) {
      case "near-to-far": selectNearToFar(inst); break;
      case "mul-wide": selectMulWide(inst, form); break;
      case "shift-pair-var": selectShiftPairVar(inst); break;
      case "divmod-wide": selectDivmodWide(inst); break;
      case "alu-pair": selectAluPair(inst); break;
      case "shift-pair": selectShiftPair(inst, form); break;
      case "sext16to32": selectSignPair(inst); break;
      case "load-far": case "store-far": selectFar(inst); break;
      case "load-ind":
        if (isStackArrayVal(inst.addr)) {
          const baseSlot = value(inst.addr) as MirMemOperand;
          move(value(inst.dst), { ...baseSlot, width: inst.width, disp: baseSlot.disp + inst.disp });
        } else indirect(value(inst.addr), value(inst.dst), inst.width, inst.disp, true);
        break;
    }
  }

  function branchEncoding(id?: NodeId, stmtOnly = false): MirEncoding | undefined {
    if (id === undefined) return undefined;
    const att = hints.peekAttachment("select", id, "branch");
    if (!att || att.consumed) return undefined;
    if (stmtOnly && att.targetKind !== "stmt") return undefined;
    const hint = hints.consumeWithSpan("select", id, "branch");
    return hint ? { branchWidth: hint.value } : undefined;
  }
  const targetLabel = (id: number): MirOperand => label(lir.blocks.get(id)!.label);

  function conditional(cc: ConditionCode, trueTarget: number, falseTarget: number,
                       next: number | undefined, encoding?: MirEncoding): void {
    if (defaultRegDir === "r" && encoding?.branchWidth === "near") {
      const skip = fresh("jcc_skip");
      if (trueTarget === next) {
        emit("jcc", [label(skip)], undefined, cc);
        startBlock(fresh("jcc_near"));
        emit("jmp", [targetLabel(falseTarget)], { branchWidth: "near" });
        startBlock(skip);
      } else {
        emit("jcc", [label(skip)], undefined, invertCc(cc));
        startBlock(fresh("jcc_near"));
        emit("jmp", [targetLabel(trueTarget)], { branchWidth: "near" });
        startBlock(skip);
        if (falseTarget !== next) emit("jmp", [targetLabel(falseTarget)]);
      }
      return;
    }
    if (trueTarget === next) emit("jcc", [targetLabel(falseTarget)], encoding, invertCc(cc));
    else {
      emit("jcc", [targetLabel(trueTarget)], encoding, cc);
      if (falseTarget !== next) {
        startBlock(fresh("branch_false"));
        emit("jmp", [targetLabel(falseTarget)]);
      }
    }
  }

  // Track both whether ES is defined and which semantic segment it holds.
  // Missing states are lattice top (unvisited), not an unknown segment.
  const predecessors = new Map<number, number[]>();
  for (const id of lir.blockOrder) {
    const term = lir.blocks.get(id)!.term;
    const targets = term.kind === "jump" ? [term.target]
      : term.kind === "branch-cmp" || term.kind === "branch-test" ? [term.trueTarget, term.falseTarget]
      : term.kind === "switch-table" ? [term.defaultTarget, ...term.caseTargets] : [];
    for (const target of targets) {
      const preds = predecessors.get(target) ?? [];
      preds.push(id);
      predecessors.set(target, preds);
    }
  }
  type EsState = { defined: boolean; explicit: boolean; proof: EsProof };
  const esAtEntry = new Map<number, EsState>();
  const esAtExit = new Map<number, EsState>();
  const farBaseCacheOut = new Map<number, typeof farBaseCache>();
  // Backward liveness of explicit ES observations (dos_get_es / dos_es_*):
  // if an explicit ES consumer is reachable from a block entry without an
  // intervening dos_set_es or call, any explicit (or incoming ambient) ES
  // selector is live at that entry and must be preserved across temporary LES.
  const explicitEsNeededAtEntry = new Map<number, boolean>();
  const explicitEsNeededAtExit = new Map<number, boolean>();
  if (explicitEsObserved) {
    let needChanged = false;
    do {
      needChanged = false;
      for (let bi = lir.blockOrder.length - 1; bi >= 0; bi--) {
        const id = lir.blockOrder[bi];
        const term = lir.blocks.get(id)!.term;
        const succs = term.kind === "jump" ? [term.target]
          : term.kind === "branch-cmp" || term.kind === "branch-test" ? [term.trueTarget, term.falseTarget]
          : term.kind === "switch-table" ? [term.defaultTarget, ...term.caseTargets] : [];
        let needed = succs.some(s => explicitEsNeededAtEntry.get(s) === true);
        const outNeed = needed;
        const bInsts = lir.blocks.get(id)!.insts;
        for (let k = bInsts.length - 1; k >= 0; k--) {
          const inst = bInsts[k];
          if (inst.kind === "call" || inst.kind === "intrinsic" &&
              (inst.name === "dos_set_es" || inst.name === "dos_get_version" || inst.name === "dos_int86_ax" || inst.name === "dos_int_ax" ||
               inst.name === "dos_alloc_paragraphs" || inst.name === "dos_free_block" || inst.name === "dos_resize_block" || inst.name === "dos_query_max_conventional_bytes")) {
            needed = false;
          } else if (inst.kind === "intrinsic" && (inst.name === "dos_get_es" || inst.name.startsWith("dos_es_") ||
              inst.name === "casm_repne_scasb" || inst.name === "casm_stosb" || inst.name === "casm_stosw")) {
            needed = true;
          }
        }
        if (explicitEsNeededAtEntry.get(id) !== needed || explicitEsNeededAtExit.get(id) !== outNeed) {
          explicitEsNeededAtEntry.set(id, needed);
          explicitEsNeededAtExit.set(id, outNeed);
          needChanged = true;
        }
      }
    } while (needChanged);
  }
  const initialEs: EsState = { defined: true, explicit: explicitEsNeededAtEntry.get(lir.blockOrder[0]) === true, proof: UNKNOWN_ES };
  const unknownEs: EsState = { defined: false, explicit: false, proof: UNKNOWN_ES };
  function sameEs(a: EsState | undefined, b: EsState): boolean {
    return a !== undefined && a.defined === b.defined && a.explicit === b.explicit &&
      (a.proof.kind === "unknown" && b.proof.kind === "unknown" ||
        a.proof.kind === "holds" && b.proof.kind === "holds" && sameSegmentKey(a.proof.key, b.proof.key));
  }
  function joinState(a: EsState | undefined, b: EsState): EsState {
    return a === undefined ? b : { defined: a.defined && b.defined, explicit: a.explicit || b.explicit, proof: joinEs(a.proof, b.proof) };
  }
  let changed: boolean;
  do {
    changed = false;
    for (const [index, id] of lir.blockOrder.entries()) {
      const preds = predecessors.get(id) ?? [];
      let incoming: EsState | undefined = index === 0 ? initialEs : undefined;
      for (const p of preds) {
        const state = esAtExit.get(p);
        if (state !== undefined) incoming = joinState(incoming, state);
      }
      if (incoming === undefined) continue;
      let outgoing = incoming;
      for (const inst of lir.blocks.get(id)!.insts) {
        if (inst.kind === "call" || inst.kind === "intrinsic" && (inst.name === "dos_get_version" || inst.name === "dos_int86_ax" || inst.name === "dos_int_ax" ||
            inst.name === "dos_alloc_paragraphs" || inst.name === "dos_free_block" || inst.name === "dos_resize_block" || inst.name === "dos_query_max_conventional_bytes")) outgoing = unknownEs;
        else if (inst.kind === "intrinsic" && inst.name === "dos_set_es") outgoing = { defined: true, explicit: explicitEsObserved, proof: UNKNOWN_ES };
        else if (inst.kind === "load-far" || inst.kind === "store-far") {
          const segmentHint = (inst.hintNodeId === undefined ? undefined : hints.peek("select",inst.hintNodeId,"seg"))
            ?? hints.peek("select",inst.origin.nodeId,"seg");
          if (!outgoing.explicit && segmentHint !== "ds") outgoing = { defined: true, explicit: false, proof: holdsEs(segmentKey(inst.segKeyId)) };
        }
        // withEs preserves a defined incoming ES, or defines an unknown
        // segment when the incoming ES was clobbered by a call.
        else if (!outgoing.explicit && inst.kind === "intrinsic" && (inst.name.startsWith("casm_memcpy") ||
          inst.name.startsWith("casm_memset") || inst.name === "casm_strlen_far" ||
          inst.name === "dos_far_read32"))
          outgoing = { defined: explicitEsObserved ? outgoing.defined : true, explicit: false, proof: outgoing.proof };
      }
      if (!sameEs(esAtEntry.get(id), incoming) || !sameEs(esAtExit.get(id), outgoing)) {
        esAtEntry.set(id, incoming);
        esAtExit.set(id, outgoing);
        changed = true;
      }
    }
  } while (changed);

  const foldsByBlock = memoryFolds(lir);
  // A head-dispatch dense switch places the dispatch table and the default
  // case's private region before the explicit cases. Shared continuations
  // stay in their existing position. Branch selection uses this final order
  // so every changed fallthrough is still checked by the MIR verifier.
  let selectionOrder = [...lir.blockOrder];
  const successorsOf = (id: number): readonly number[] => {
    const term = lir.blocks.get(id)!.term;
    return term.kind === "jump" ? [term.target] :
      term.kind === "branch-cmp" || term.kind === "branch-test" ? [term.trueTarget, term.falseTarget] :
      term.kind === "switch-table" ? [term.defaultTarget, ...term.caseTargets] : [];
  };
  for (const id of lir.blockOrder) {
    const term = lir.blocks.get(id)!.term;
    if (term.kind !== "switch-table" || term.controlNodeId === undefined ||
        hints.peek("select", term.controlNodeId, "form") !== "switch-head") continue;
    const entries = lir.blockOrder.filter(other => {
      const t = lir.blocks.get(other)!.term;
      return t.kind === "jump" && t.target === id && t.controlNodeId === term.controlNodeId;
    });
    if (entries.length !== 1) failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "switch-head requires a single dispatch entry", nodeId: term.controlNodeId });
    const defaultTarget = term.defaultTarget;
    const shared = new Set<number>();
    function visitCase(b: number): void {
      if (shared.has(b) || b === id || b === entries[0]) return;
      shared.add(b); successorsOf(b).forEach(visitCase);
    }
    term.caseTargets.filter(b => b !== defaultTarget).forEach(visitCase);
    const privateDefault = new Set<number>();
    function visitDefault(b: number): void {
      if (privateDefault.has(b) || shared.has(b) || b === id || b === entries[0]) return;
      // An explicit label reached independently of the switch is not a
      // private default body. Keep it in source order, including when an
      // empty default arm jumps to that label.
      if (!preservesLegacyLirEncoding(lir) && lir.blocks.get(b)?.label.startsWith("label_") &&
          (predecessors.get(b) ?? []).some(p => p !== id && !privateDefault.has(p))) return;
      privateDefault.add(b); successorsOf(b).forEach(visitDefault);
    }
    visitDefault(term.defaultTarget);
    if (!preservesLegacyLirEncoding(lir)) {
      const entryPos0 = selectionOrder.indexOf(entries[0]);
      for (const b of [...privateDefault]) if (selectionOrder.indexOf(b) < entryPos0) privateDefault.delete(b);
    }
    const region = selectionOrder.filter(b => privateDefault.has(b));
    if (region.includes(term.defaultTarget)) {
      region.splice(region.indexOf(term.defaultTarget), 1);
      region.unshift(term.defaultTarget);
    }
    selectionOrder = selectionOrder.filter(b => b !== id && !privateDefault.has(b));
    selectionOrder.splice(selectionOrder.indexOf(entries[0]) + 1, 0, id, ...region);
    if (shared.has(defaultTarget)) {
      // A default that is also a common case continuation belongs after
      // the case bodies, rather than immediately after the table.
      const caseRoots = new Set(term.caseTargets.filter(b => b !== defaultTarget));
      const continuation = new Set<number>();
      function visitTail(b: number): void {
        if (continuation.has(b) || caseRoots.has(b) || b === id || b === entries[0]) return;
        continuation.add(b); successorsOf(b).forEach(visitTail);
      }
      visitTail(defaultTarget);
      if (!preservesLegacyLirEncoding(lir)) {
        const idPos = selectionOrder.indexOf(id);
        for (const b of [...continuation]) if (selectionOrder.indexOf(b) < idPos) continuation.delete(b);
      }
      const tail = selectionOrder.filter(b => continuation.has(b));
      selectionOrder = selectionOrder.filter(b => !continuation.has(b));
      let anchor = -1;
      for (let i = 0; i < selectionOrder.length; i++) if (shared.has(selectionOrder[i])) anchor = i;
      selectionOrder.splice(Math.max(anchor, selectionOrder.indexOf(id)) + 1, 0, ...tail);
    }
  }
  // Only a switch's private, unhinted empty default block can disappear.
  // Keep the original LIR for allocation and ES dataflow; redirect both the
  // range check and any table holes that referenced the removed block.
  const threadedSwitchDefaults = new Map<number, number>();
  if (!preservesLegacyLirEncoding(lir)) for (const id of selectionOrder) {
    const term = lir.blocks.get(id)!.term;
    if (term.kind !== "switch-table") continue;
    const def = lir.blocks.get(term.defaultTarget);
    if (!def || def.id === entryId || def.insts.length !== 0 || def.term.kind !== "jump" ||
        def.term.target === def.id || !(predecessors.get(def.id) ?? []).every(p => p === id) ||
        [def.term.controlNodeId, def.term.origin.nodeId].some(n => n !== undefined &&
          hints.listForNode(n).some(h => h.key === "pad" || h.key === "branch" || h.key === "form"))) continue;
    threadedSwitchDefaults.set(def.id, def.term.target);
  }
  selectionOrder = selectionOrder.filter(id => !threadedSwitchDefaults.has(id));
  const uses = valueUses(lir);
  const sole = (def: LirVal, use: LirVal) => def.kind === "vreg" && uses.get(def.id) === 1 && sameValue(def, use);
  const indexedAdds = indexedAddressAdds(lir);
  const formFor = (...ids: (NodeId | undefined)[]) =>
    ids.flatMap(id => id === undefined ? [] : hints.listForNode(id)).find(h => h.key === "form")?.value;
  const hasMemoryHint = (inst: LirInst) =>
    ["hintNodeId" in inst ? inst.hintNodeId : undefined, inst.origin.nodeId].some(id => id !== undefined &&
      hints.listForNode(id).some(h => h.key === "form" || h.key === "pad"));
  const splitPointer = (lo: LirVal, hi: LirVal): boolean =>
    lo.kind === "var" && hi.kind === "var" &&
    [...(lir.wideVars?.values() ?? [])].some(pair => pair.loVarId === lo.varId && pair.hiVarId === hi.varId) &&
    value(lo).kind === "reg16" && ["si", "di"].some(r => same(value(lo), reg(r as Reg16))) &&
    value(hi).kind === "mem";
  type FoldLoad = Extract<LirInst, { kind: "load-global" | "load-ind" }>;
  const directMem = (access: FoldLoad): MirMemOperand | undefined => {
    if (access.kind === "load-global") return { kind: "mem", width: access.width, disp: access.address };
    const base = value(access.addr);
    if (isStackArrayVal(access.addr) && base.kind === "mem")
      return { ...base, width: access.width, disp: base.disp + access.disp };
    if (base.kind === "reg16" && (base.reg === "bx" || base.reg === "si" || base.reg === "di"))
      return { kind: "mem", width: access.width, base: base.reg, disp: access.disp };
    return undefined;
  };

  function withFoldMem(access: FoldLoad, excluded: readonly MirOperand[], fn: (mem: MirMemOperand) => void): void {
    const direct = directMem(access);
    if (direct) { fn(direct); return; }
    if (access.kind !== "load-ind") throw new Error("missing indirect fold address");
    const addr = value(access.addr);
    scratch(2, [addr, ...excluded], tmp => {
      move(tmp, addr);
      fn({ kind: "mem", width: access.width, base: tmp.reg as NonNullable<MirMemOperand["base"]>, disp: access.disp });
    }, BASE_REGS);
  }

  // For explicit `order=rtl` calls whose rightmost stack argument is a pure
  // local address (`&local`), Borland C pushes `lea ax, [bp-N]; push ax`
  // before evaluating an immediately preceding single-entry, single-exit
  // conditional/ternary diamond that computes an earlier argument.
  const hoistedBlockEntryAddrPush = new Map<number, { mem: MirMemOperand; origin: Origin }>();
  if (!preservesLegacyLirEncoding(lir)) {
    const orderIdx = new Map(selectionOrder.map((bid, idx) => [bid, idx]));
    for (let mi = 1; mi < selectionOrder.length; mi++) {
      const mergeId = selectionOrder[mi];
      const mergeBlock = lir.blocks.get(mergeId)!;
      const mergePreds = predecessors.get(mergeId) ?? [];
      if (mergePreds.length < 2) continue;
      for (let ci = 0; ci < mergeBlock.insts.length; ci++) {
        const call = mergeBlock.insts[ci];
        if (call.kind !== "call" || call.indirect) continue;
        const plan = rtlPlans.get(call);
        if (!plan) break;
        if (!hints.listForNode(call.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")) break;
        const regCount = call.callLayout.registers.length;
        const lastIdx = call.args.length - 1;
        if (lastIdx < regCount) break;
        const slice = plan.argSlices.find(s => s.argIndex === lastIdx);
        if (!slice || slice.insts.length !== 1) break;
        const addrMov = slice.insts[0];
        if (addrMov.kind !== "mov" || !isAddrOfInst(addrMov) || addrMov.src.kind !== "var" ||
            !sameValue(addrMov.dst, call.args[lastIdx]) || addrMov.dst.kind !== "vreg" ||
            uses.get(addrMov.dst.id) !== 1 || hasMemoryHint(addrMov)) break;
        const mem = value(addrMov.src);
        if (mem.kind !== "mem" || mem.base !== "bp" || mem.index) break;
        const mergeHasSideEffectBefore = mergeBlock.insts.slice(0, ci).some(
          inst => inst.kind === "call" || inst.kind === "intrinsic");
        if (mergeHasSideEffectBefore) break;
        // Find the nearest single-entry, single-exit acyclic diamond header `entryId`.
        for (let ei = mi - 1; ei >= Math.max(0, mi - 6); ei--) {
          const entryId = selectionOrder[ei];
          if (ei === 0 || hoistedBlockEntryAddrPush.has(entryId)) continue;
          const regionIds = new Set(selectionOrder.slice(ei, mi + 1));
          let valid = true;
          for (const bid of regionIds) {
            if (bid !== entryId) {
              const ps = predecessors.get(bid) ?? [];
              if (!ps.length || ps.some(p => !regionIds.has(p))) { valid = false; break; }
            }
            if (bid !== mergeId) {
              const ss = successorsOf(bid);
              const bIdx = orderIdx.get(bid)!;
              if (!ss.length || ss.some(s => !regionIds.has(s) || orderIdx.get(s)! <= bIdx)) { valid = false; break; }
              const bInsts = lir.blocks.get(bid)!.insts;
              if (bInsts.some(inst => inst.kind === "call" || inst.kind === "intrinsic")) { valid = false; break; }
            }
          }
          if (!valid) continue;
          const firstEntry = lir.blocks.get(entryId)!.insts[0];
          if (!firstEntry) continue;
          const eff = instEffects(firstEntry);
          const definesAx = eff.defs.some(d => { const op = value(d); return op.kind === "reg16" && op.reg === "ax"; });
          const readsAx = eff.uses.some(u => overlaps(value(u), reg("ax")));
          if (!definesAx || readsAx) continue;
          hoistedBlockEntryAddrPush.set(entryId, { mem, origin: addrMov.origin });
          const set = hoistedCallImmArgs.get(call) ?? new Set<number>();
          set.add(lastIdx);
          hoistedCallImmArgs.set(call, set);
          break;
        }
        break;
      }
    }
  }

  for (const [index, id] of selectionOrder.entries()) {
    const block = lir.blocks.get(id)!;
    const plannedBranchLoad = branchLoadFold(lir, block, hints, uses);
    const skipped = new Set<LirInst>();
    const rtlSliceInsts = new Set<LirInst>();
    currentBlockInstLive.clear();
    currentSliceFolded.clear();
    currentBlockSpecial.clear();
    currentBlockExplicitFarPairs.clear();
    currentBlockRtlSliceInsts.clear();
    const liveAfterList = alloc.livePhysAfter.get(id);
    block.insts.forEach((binst, bi) => {
      if (liveAfterList?.[bi]) currentBlockInstLive.set(binst, liveAfterList[bi]);
      const plan = rtlPlans.get(binst);
      if (plan) for (const s of plan.sliceSet) { skipped.add(s); rtlSliceInsts.add(s); currentBlockRtlSliceInsts.add(s); }
      if (stagedCopySet.has(binst)) skipped.add(binst);
    });
    const foldedAlu = new Map<LirInst,
      { load: FoldLoad; rhs: MirOperand; rmw: boolean }>();
    const indexed = new Map<LirInst, MirMemOperand>();
    const special = currentBlockSpecial;
    const sliceFolded = currentSliceFolded;
    const explicitEsMem = new Map<LirInst, MirMemOperand>();
    const esCompareOffsets = new Map<LirInst, { offset: MirOperand; disp: number }>();
    const explicitFarPairs = currentBlockExplicitFarPairs;
    for (let i = 0; i + 2 < block.insts.length; i++) {
      const unpack = xchgByteUnpack(lir, block, i, hints);
      if (!unpack || [unpack.lo, unpack.shift, unpack.hi].some(x => skipped.has(x))) continue;
      skipped.add(unpack.lo);
      skipped.add(unpack.shift);
      // AL and AH are the two lanes of the same word; no shift is needed.
      special.set(unpack.hi, () => move(reg("ax"), value(unpack.lo.src)));
    }
    // A computed offset consumed by an immediately following explicit ES
    // access can be represented directly as a base/index/displacement EA.
    // Skip only an unhinted single-use addition; no address read crosses
    // a store, call, or another source evaluation.
    const explicitSsObserved = [...lir.blocks.values()].some(b => b.insts.some(inst =>
      inst.kind === "intrinsic" && (inst.name.startsWith("dos_ss_load") || inst.name.startsWith("dos_ss_store") ||
        inst.name === "dos_lds_ds" || inst.name === "dos_lds_es" || inst.name === "dos_ds_load16")));
    // Both single-add and base+index+displacement EAs can feed a word ALU.
    const foldExplicitEsAlu = (access: Extract<LirInst, { kind: "intrinsic" }>,
                               mem: MirMemOperand, nextAlu: LirInst | undefined): boolean => {
      if (preservesLegacyLirEncoding(lir) || (access.name !== "dos_es_load16" && access.name !== "dos_ds_load16") || !access.dst ||
          nextAlu?.kind !== "alu" || !["+", "-", "|", "&", "^"].includes(nextAlu.op) ||
          skipped.has(nextAlu) || special.has(nextAlu) || hasMemoryHint(nextAlu)) return false;
      const otherVal = sole(access.dst, nextAlu.right) ? nextAlu.left
        : nextAlu.op !== "-" && sole(access.dst, nextAlu.left) ? nextAlu.right : undefined;
      if (!otherVal || !isRegister(value(nextAlu.dst)) || !isRegister(value(otherVal))) return false;
      const effMem = access.name === "dos_ds_load16" ? { ...mem, seg: undefined } : mem;
      skipped.add(access);
      special.set(nextAlu, () => selectAlu(nextAlu, undefined, { left: value(otherVal), right: effMem }));
      return true;
    };
    if (explicitEsObserved || explicitSsObserved) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [add, access] = block.insts.slice(i, i + 2);
      const isSsAccess = access.kind === "intrinsic" && (access.name.startsWith("dos_ss_load") || access.name.startsWith("dos_ss_store"));
      const isEsAccess = access.kind === "intrinsic" && (access.name.startsWith("dos_es_load") || access.name.startsWith("dos_es_store") ||
        access.name === "dos_ds_load16" || access.name === "dos_lds_es" || access.name === "dos_lds_ds");
      if (add.kind !== "alu" || add.op !== "+" || (!isEsAccess && !isSsAccess) ||
          !sole(add.dst, access.args[0]) || skipped.has(add) || skipped.has(access) ||
          [...hints.listForNode(add.origin.nodeId), ...(add.hintNodeId === undefined ? [] : hints.listForNode(add.hintNodeId)),
            ...hints.listForNode(access.origin.nodeId)].length) continue;
      const accessSeg: "es" | "ss" = isSsAccess ? "ss" : "es";
      // Also recognize a two-step `(base + index) + imm` chain into `[es/ss:bx+di+disp]`.
      const prevAdd = i > 0 ? block.insts[i - 1] : undefined;
      if (prevAdd?.kind === "alu" && prevAdd.op === "+" && !skipped.has(prevAdd) &&
          !hints.listForNode(prevAdd.origin.nodeId).length &&
          ((sole(prevAdd.dst, add.left) && add.right.kind === "imm") ||
           (sole(prevAdd.dst, add.right) && add.left.kind === "imm"))) {
        const immVal = (add.right.kind === "imm" ? add.right : add.left) as Extract<LirVal, { kind: "imm" }>;
        const baseEa = effectiveAddress(value(prevAdd.left), value(prevAdd.right));
        if (baseEa && baseEa.disp === 0) {
          const disp = ((immVal.value) << 16) >> 16;
          const mem: MirMemOperand = { ...baseEa, disp, width: access.name.endsWith("8") ? 1 : 2, seg: accessSeg };
          if (!validateMirEffectiveAddress(mem)) {
            skipped.add(prevAdd);
            skipped.add(add);
            explicitEsMem.set(access, mem);
            if (!foldExplicitEsAlu(access, mem, block.insts[i + 2]))
              special.set(access, () => selectIntrinsic(access, undefined, mem));
            continue;
          }
        }
      }
      const ea = effectiveAddress(value(add.left), value(add.right));
      if (!ea) {
        if (!preservesLegacyLirEncoding(lir) && ((add.left.kind === "imm") !== (add.right.kind === "imm"))) {
          const immSide = (add.left.kind === "imm" ? add.left : add.right) as Extract<LirVal, { kind: "imm" }>;
          const baseOp = value(add.left.kind === "imm" ? add.right : add.left);
          const disp = ((immSide.value) << 16) >> 16;
          const w: 1 | 2 = access.name.endsWith("8") ? 1 : 2;
          skipped.add(add);
          if (plannedBranchLoad?.load === access) {
            esCompareOffsets.set(access, { offset: baseOp, disp });
            continue;
          }
          special.set(access, () => {
            const extraKeep = access.args.slice(1).map(value);
            scratch(2, [baseOp, ...extraKeep], tmp => {
              move(tmp, baseOp);
              const mem: MirMemOperand = { kind: "mem", width: w, seg: accessSeg, base: tmp.reg as "bx" | "si" | "di", disp };
              selectIntrinsic(access, undefined, mem);
            }, BASE_REGS);
          });
        }
        continue;
      }
      const mem:MirMemOperand = {...ea, width: access.name.endsWith("8") ? 1 : 2, seg: accessSeg};
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(add);
      explicitEsMem.set(access, mem);
      if (foldExplicitEsAlu(access, mem, block.insts[i + 2])) continue;
      special.set(access, () => selectIntrinsic(access, undefined, mem));
    }
    // A single-use word load immediately consumed by the explicit stack
    // snapshot intrinsic can be pushed from memory without a scratch lane.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, push] = block.insts.slice(i,i+2);
      if (push.kind !== "intrinsic" || push.name !== "dos_stack_push16" ||
          skipped.has(load) || skipped.has(push) || special.has(push) ||
          hasMemoryHint(load) || hasMemoryHint(push)) continue;
      let mem: MirMemOperand | undefined;
      if (load.kind === "load-global" && load.width === 2 && !load.volatile &&
          sole(load.dst,push.args[0]) && !special.has(load))
        mem = {kind:"mem",width:2,disp:load.address};
      if (load.kind === "load-ind" && load.width === 2 && !load.volatile &&
          sole(load.dst,push.args[0]) && !special.has(load))
        mem = directMem(load);
      if (load.kind === "intrinsic" && load.name === "dos_es_load16" && load.dst &&
          sole(load.dst,push.args[0])) {
        mem = explicitEsMem.get(load);
        if (!mem && !special.has(load)) {
          const base = value(load.args[0]);
          if (base.kind === "reg16" && BASE_REGS.some(r => r === base.reg))
            mem = {kind:"mem",width:2,seg:"es",base:base.reg as "bx"|"si"|"di",disp:0};
        }
      }
      if (!mem) continue;
      const operand = mem;
      skipped.add(load); special.delete(load);
      special.set(push, () => {
        if (operand.seg === "es" && !esDefined)
          failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
        emit("push",[operand]);
      });
    }
    // F54a: an adjacent explicit ES word read can feed a pinned
    // accumulator directly, without a separate allocated result.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, alu] = block.insts.slice(i, i + 2);
      if (load.kind !== "intrinsic" || load.name !== "dos_es_load16" || load.dst?.kind !== "vreg" ||
          alu.kind !== "alu" || alu.dst.kind !== "var" || alu.dst.width !== 2 ||
          [load, alu].some(n => skipped.has(n) || special.has(n) || hasMemoryHint(n)) ||
          !["+", "-", "|", "&", "^"].includes(alu.op) ||
          !(sameValue(alu.dst, alu.left) && sole(load.dst, alu.right) ||
            alu.op !== "-" && sameValue(alu.dst, alu.right) && sole(load.dst, alu.left))) continue;
      const dst = value(alu.dst);
      if (dst.kind !== "reg16" || !["ax", "cx", "dx"].includes(dst.reg)) continue;
      const off = value(load.args[0]);
      skipped.add(load);
      special.set(alu, () => {
        if (!esDefined) failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
        const apply = (mem: MirMemOperand) => selectAlu(alu, undefined, { left: dst, right: mem });
        if (off.kind === "imm") {
          const disp = off.value & 65535;
          if (disp === 65535) failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"ES access extends outside its segment",span:origin?.span});
          apply({kind:"mem",width:2,seg:"es",disp});
        } else if (off.kind === "reg16" && BASE_REGS.some(r => r === off.reg)) {
          apply({kind:"mem",width:2,seg:"es",base:off.reg as "bx"|"si"|"di",disp:0});
        } else scratch(2, [off, dst], base => {
          move(base, off);
          apply({kind:"mem",width:2,seg:"es",base:base.reg as "bx"|"si"|"di",disp:0});
        }, BASE_REGS);
      });
    }
    // Fold explicit-ES read-modify-write `[dos_es_load(mem), alu(op, rhs), dos_es_store(mem)]`
    // directly into `op [es:ea], rhs` (e.g. `inc word [es:si+24]`).
    if (explicitEsObserved && !preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const load = block.insts[i], alu = block.insts[i + 1];
      if (load.kind !== "intrinsic" || (load.name !== "dos_es_load16" && load.name !== "dos_es_load8") ||
          !load.dst || alu.kind !== "alu" || !["+", "-", "&", "|", "^"].includes(alu.op) ||
          !sole(load.dst, alu.left) || skipped.has(load) || skipped.has(alu) || special.has(alu) ||
          hasMemoryHint(load)) continue;
      let stIdx = i + 2;
      while (stIdx < block.insts.length && skipped.has(block.insts[stIdx])) stIdx++;
      const store = block.insts[stIdx];
      const expectedStore = load.name === "dos_es_load16" ? "dos_es_store16" : "dos_es_store8";
      if (!store || store.kind !== "intrinsic" || store.name !== expectedStore ||
          !sole(alu.dst, store.args[1])) continue;
      const storeForm = formFor(store.origin.nodeId);
      const storeIncDec = store.name === "dos_es_store16" && (storeForm === "inc" || storeForm === "dec");
      if (hasMemoryHint(store) && (!storeIncDec ||
          hints.listForNode(store.origin.nodeId).some(h => h.key === "pad"))) continue;
      const getEsMem = (acc: Extract<LirInst, { kind: "intrinsic" }>): MirMemOperand | undefined => {
        const m = explicitEsMem.get(acc);
        if (m) return m;
        if (special.has(acc)) return undefined;
        const b = value(acc.args[0]);
        if (b.kind === "reg16" && BASE_REGS.includes(b.reg as typeof BASE_REGS[number])) {
          return { kind: "mem", width: acc.name.endsWith("8") ? 1 : 2, seg: "es", base: b.reg as "bx" | "si" | "di", disp: 0 };
        }
        return undefined;
      };
      const m1 = getEsMem(load);
      let m2 = explicitEsMem.get(store);
      let storeAddrAdd: LirInst | undefined;
      if (m1 && !m2 && !special.has(store)) {
        for (let k = i - 1; k >= Math.max(0, i - 3); k--) {
          const candAdd = block.insts[k];
          if (candAdd.kind === "alu" && candAdd.op === "+" && sole(candAdd.dst, store.args[0]) &&
              !skipped.has(candAdd) && !special.has(candAdd) && !hasMemoryHint(candAdd)) {
            const ea2 = effectiveAddress(value(candAdd.left), value(candAdd.right));
            if (ea2) {
              const candMem: MirMemOperand = { ...ea2, width: m1.width, seg: "es" };
              if (!validateMirEffectiveAddress(candMem) && same(m1, candMem)) {
                m2 = candMem;
                storeAddrAdd = candAdd;
                break;
              }
            }
          }
        }
        if (!m2) m2 = getEsMem(store);
      }
      const rhs = value(alu.right);
      const directOffset = storeIncDec && !m1 && !m2 && !special.has(load) && !special.has(store) &&
        sameValue(load.args[0], store.args[0]) ? value(load.args[0]) : undefined;
      if ((!directOffset && (!m1 || !m2 || !same(m1, m2))) || rhs.kind === "mem") continue;
      const aluForm = formFor(alu.hintNodeId, alu.origin.nodeId);
      if (aluForm && !["inc", "dec", "add", "sub", "imm8", "imm16"].includes(aluForm)) continue;
      if (storeIncDec && (aluForm || alu.op !== (storeForm === "inc" ? "+" : "-") || !isImm(rhs, 1))) continue;
      if (storeAddrAdd) skipped.add(storeAddrAdd);
      skipped.add(load);
      skipped.add(alu);
      special.delete(load);
      special.set(store, () => {
        if (!esDefined) failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
        const form = storeIncDec ? takeForm(store.origin.nodeId, undefined) :
          takeForm(alu.hintNodeId, alu.origin.nodeId);
        const update = (mem: MirMemOperand) => selectAlu(alu, form, { dst: mem, left: mem, right: rhs });
        if (directOffset) {
          scratch(2, [directOffset], base => {
            move(base, directOffset);
            update({ kind: "mem", width: 2, seg: "es", base: base.reg as "bx" | "si" | "di", disp: 0 });
          }, BASE_REGS);
        } else update(m1!);
        farBaseCache = undefined;
        prologueStackCopies.clear();
      });
    }
    // Fold explicit-ES far-pointer step into `les dst, [es:base+disp]`:
    //   1. `seg = dos_es_load16(base + d + 2); dst = dos_es_load16(base + d); dos_set_es(seg);` (safe even if dst == base)
    //   2. `dst = dos_es_load16(base + d); seg = dos_es_load16(base + d + 2); dos_set_es(seg);` (when dst != base)
    if (explicitEsObserved && !preservesLegacyLirEncoding(lir)) {
      const getEsMem16 = (acc: Extract<LirInst, { kind: "intrinsic" }>): MirMemOperand | undefined => {
        const m = explicitEsMem.get(acc);
        if (m) return m;
        if (special.has(acc)) return undefined;
        const b = value(acc.args[0]);
        if (b.kind === "reg16" && BASE_REGS.includes(b.reg as typeof BASE_REGS[number])) {
          return { kind: "mem", width: 2, seg: "es", base: b.reg as "bx" | "si" | "di", disp: 0 };
        }
        return undefined;
      };
      for (let i = 0; i < block.insts.length; i++) {
        const first = block.insts[i];
        if (first.kind !== "intrinsic" || first.name !== "dos_es_load16" || !first.dst ||
            skipped.has(first) || hasMemoryHint(first)) continue;
        let i2 = i + 1;
        while (i2 < block.insts.length && skipped.has(block.insts[i2])) i2++;
        const second = block.insts[i2];
        if (!second || second.kind !== "intrinsic" || second.name !== "dos_es_load16" || !second.dst ||
            hasMemoryHint(second)) continue;
        let i3 = i2 + 1;
        while (i3 < block.insts.length && skipped.has(block.insts[i3])) i3++;
        const setEs = block.insts[i3];
        if (!setEs || setEs.kind !== "intrinsic" || setEs.name !== "dos_set_es" ||
            special.has(setEs) || hasMemoryHint(setEs)) continue;
        const mFirst = getEsMem16(first), mSecond = getEsMem16(second);
        if (!mFirst || !mSecond || mFirst.base !== mSecond.base || mFirst.index !== mSecond.index) continue;
        const isDeadSegTemp = (d: LirVal, segUse: LirVal): boolean => {
          if (sole(d, segUse)) return true;
          if (d.kind !== "var" || !sameValue(d, segUse) || addressTakenVars(lir).has(d.varId)) return false;
          for (let k = i3 + 1; k < block.insts.length; k++) {
            if (instEffects(block.insts[k]).uses.some(u => sameValue(u, d))) return false;
          }
          if (termUses(block.term).some(u => sameValue(u, d))) return false;
          for (const [bid, ob] of lir.blocks) {
            if (bid === id) continue;
            if (ob.insts.some(oi => instEffects(oi).uses.some(u => sameValue(u, d))) ||
                termUses(ob.term).some(u => sameValue(u, d))) return false;
          }
          return true;
        };
        let loInst: Extract<LirInst, { kind: "intrinsic" }> | undefined;
        let hiInst: Extract<LirInst, { kind: "intrinsic" }> | undefined;
        let loMem: MirMemOperand | undefined;
        if (isDeadSegTemp(first.dst, setEs.args[0]) && mFirst.disp === mSecond.disp + 2) {
          hiInst = first; loInst = second; loMem = mSecond;
        } else if (isDeadSegTemp(second.dst, setEs.args[0]) && mSecond.disp === mFirst.disp + 2) {
          loInst = first; hiInst = second; loMem = mFirst;
        }
        if (!loInst || !hiInst || !loMem) continue;
        const dst = value(loInst.dst!);
        if (dst.kind !== "reg16") continue;
        if (loInst === first && (dst.reg === loMem.base || dst.reg === loMem.index)) continue;
        skipped.add(first);
        skipped.add(second);
        special.delete(first);
        special.delete(second);
        special.set(setEs, () => {
          if (!esDefined) failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
          emit("les", [dst, loMem!]);
          currentEs = UNKNOWN_ES;
          esDefined = true;
          explicitEsLive = true;
          farBaseCache = undefined;
        });
      }
    }
    // Fold `[alu("+", ptr.off, idx), mov seg, ptr.seg, store-far/load-far(off, seg, disp)]`
    // where `ptr` is a contiguous stack far-pointer pair and `idx` is in SI/DI
    // into `les bx, [bp-N]; mov [es:bx+si/di+disp], data`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [add, segMv, access] = block.insts.slice(i, i + 3);
      if (add.kind !== "alu" || add.op !== "+" || segMv.kind !== "mov" ||
          (access.kind !== "load-far" && access.kind !== "store-far") || plannedBranchLoad?.load === access ||
          !sole(add.dst, access.off) || !sole(segMv.dst, access.seg) ||
          [add, segMv, access].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const segOp = value(segMv.src);
      const baseSide = value(add.left).kind === "mem" ? add.left : value(add.right).kind === "mem" ? add.right : undefined;
      if (!baseSide || segOp.kind !== "mem" || segOp.base !== "bp" || segOp.index) continue;
      const baseOp = value(baseSide);
      const idxOp = value(baseSide === add.left ? add.right : add.left);
      if (baseOp.kind !== "mem" || baseOp.base !== "bp" || baseOp.index || segOp.disp !== baseOp.disp + 2 ||
          idxOp.kind !== "reg16" || (idxOp.reg !== "si" && idxOp.reg !== "di")) continue;
      skipped.add(add); skipped.add(segMv);
      const pair = { off: baseOp, seg: segOp, privateFrame: privateWord(baseSide, baseOp) && privateWord(segMv.src, segOp) };
      const idxReg = idxOp.reg;
      special.set(access, () => selectFar(access, undefined, pair, [], idxReg));
    }
    // Consecutive far loads/ALU/stores of the same address and width
    // represent one nonvolatile C read/modify/write. There is no intervening
    // effect to reorder. Consume the load directly as a memory ALU operand;
    // preserve any segment setup/reuse proof and the exact ALU flags.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const load = block.insts[i];
      const rhsLoad = block.insts[i + 1];
      const withGlobalRhs = load.kind === "load-far" && load.width === 2 &&
        rhsLoad.kind === "load-global" && !rhsLoad.volatile && rhsLoad.width === 2 &&
        !skipped.has(rhsLoad) && !special.has(rhsLoad) && !hasMemoryHint(rhsLoad) &&
        block.insts[i + 2]?.kind === "alu";
      const combine = block.insts[i + (withGlobalRhs ? 2 : 1)];
      const store = block.insts[i + (withGlobalRhs ? 3 : 2)];
      if (!store || load.kind !== "load-far" || combine.kind !== "alu" || store.kind !== "store-far" ||
          load.width !== store.width || combine.dst.width !== load.width ||
          combine.right.width !== load.width || !sole(load.dst, combine.left) ||
          !sole(combine.dst, store.src) || !sameValue(load.off, store.off) ||
          !sameValue(load.seg, store.seg) || load.disp !== store.disp ||
          load.segKeyId !== store.segKeyId || [load, combine, store].some(x => skipped.has(x) || special.has(x)) ||
          hasMemoryHint(load)) continue;
      const wordBitwise = load.width === 2 && ["|", "&", "^"].includes(combine.op) &&
        !hasMemoryHint(combine) && !hasMemoryHint(store);
      if (withGlobalRhs && (!wordBitwise || !sole(rhsLoad.dst, combine.right))) continue;
      const storeHints = [store.hintNodeId, store.origin.nodeId].flatMap(n => n === undefined ? [] : hints.listForNode(n));
      const form = formFor(combine.hintNodeId, combine.origin.nodeId);
      const loadSeg = [load.hintNodeId, load.origin.nodeId].flatMap(n => n === undefined ? [] : hints.listForNode(n))
        .find(h => h.key === "seg")?.value;
      // The single scoped LDS verifier deliberately accepts one memory
      // access followed by restoration; don't alter that contract.
      if (loadSeg === "ds" || storeHints.some(h => h.key === "seg" || h.key === "pad") ||
          [combine.hintNodeId, combine.origin.nodeId].some(n => n !== undefined &&
            hints.listForNode(n).some(h => h.key === "pad")) ||
          (form && !["inc", "dec", "add", "sub", "imm8", "imm16"].includes(form))) continue;
      // Keep ALU/store-attached forms if they are the same consumed hint.
      if (storeHints.some(h => h.key === "form" && h.nodeId !== combine.hintNodeId && h.nodeId !== combine.origin.nodeId)) continue;
      let pointerPair: {off: MirMemOperand; seg: MirMemOperand} | undefined;
      const [offWord, segWord] = block.insts.slice(Math.max(0, i - 2), i);
      if (wordBitwise && i >= 2 && offWord.kind === "load-global" && segWord.kind === "load-global" &&
          !offWord.volatile && !segWord.volatile && offWord.width === 2 && segWord.width === 2 &&
          offWord.address >= 0 && offWord.address <= 65532 && segWord.address === offWord.address + 2 &&
          sameValue(offWord.dst, load.off) && sameValue(segWord.dst, load.seg) &&
          offWord.dst.kind === "vreg" && segWord.dst.kind === "vreg" &&
          uses.get(offWord.dst.id) === 2 && uses.get(segWord.dst.id) === 2 &&
          [offWord, segWord].every(x => !skipped.has(x) && !special.has(x) && !hasMemoryHint(x))) {
        pointerPair = { off: {kind:"mem",width:2,disp:offWord.address},
          seg: {kind:"mem",width:2,disp:segWord.address} };
        skipped.add(offWord); skipped.add(segWord);
      }
      skipped.add(load); skipped.add(combine);
      if (withGlobalRhs) skipped.add(rhsLoad);
      special.set(store, () => {
        const rhs: MirOperand = withGlobalRhs ? {kind:"mem",width:2,disp:rhsLoad.address} : value(combine.right);
        const aluForm = takeForm(combine.hintNodeId, combine.origin.nodeId);
        selectFar(load, mem => selectAlu(combine, aluForm, {dst:mem,left:mem,right:rhs}), pointerPair, [rhs]);
      });
    }
    // A packed wide far null test may read its two adjacent words through
    // the same ES base and OR the second directly with the first, instead
    // of materializing both words. Only fuse an isolated, single-use pair.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [low, high, combine] = block.insts.slice(i, i + 3);
      if (low.kind !== "load-far" || high.kind !== "load-far" || low.width !== 2 || high.width !== 2 ||
          high.disp !== low.disp + 2 || (low.disp & 0xffff) > 65532 ||
          !sameValue(low.off, high.off) || !sameValue(low.seg, high.seg) || low.segKeyId !== high.segKeyId ||
          combine.kind !== "alu" || !isOrZeroWideAlu(combine) ||
          !sole(low.dst, sameValue(low.dst, combine.left) ? combine.left : combine.right) ||
          !sole(high.dst, sameValue(high.dst, combine.left) ? combine.left : combine.right) ||
          [low, high, combine].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const result = value(combine.dst);
      const segmentHints = (access: typeof low) => [access.hintNodeId, access.origin.nodeId].flatMap(n =>
        n === undefined ? [] : hints.listForNode(n)).find(h => h.key === "seg")?.value;
      if (result.kind !== "reg16" || segmentHints(low) === "ds" || segmentHints(high)) continue;
      let pointerPair: {off:MirMemOperand;seg:MirMemOperand} | undefined;
      const [offWord, segWord] = block.insts.slice(Math.max(0, i - 2), i);
      // If the typed far base resides in a nonvolatile contiguous global
      // pair, consume both pointer-word loads by LES in the same proof.
      if (i >= 2 && offWord?.kind === "load-global" && segWord?.kind === "load-global" &&
          !offWord.volatile && !segWord.volatile && offWord.width === 2 && segWord.width === 2 &&
          offWord.address >= 0 && offWord.address <= 65532 && segWord.address === offWord.address + 2 &&
          sameValue(offWord.dst, low.off) && sameValue(segWord.dst, low.seg) &&
          offWord.dst.kind === "vreg" && segWord.dst.kind === "vreg" &&
          uses.get(offWord.dst.id) === 2 && uses.get(segWord.dst.id) === 2 &&
          [offWord, segWord].every(x => !skipped.has(x) && !special.has(x) && !hasMemoryHint(x))) {
        pointerPair = {off:{kind:"mem",width:2,disp:offWord.address},seg:{kind:"mem",width:2,disp:segWord.address}};
        skipped.add(offWord); skipped.add(segWord);
      }
      skipped.add(low); skipped.add(high);
      special.set(combine, () => selectFar(low, mem => {
        const hiMem = {...mem, disp: high.disp};
        const lowFirst = sameValue(low.dst, combine.left);
        selectAlu(combine, undefined, {left:lowFirst ? mem : hiMem, right:lowFirst ? hiMem : mem});
      }, pointerPair, [result]));
    }
    // A byte read/modify/write through a contiguous stack far pointer can
    // use LES, add the dynamic offset, then operate on the ES byte directly.
    // The single-use temporaries prove that neither the intermediate offset
    // nor the loaded byte has an independent consumer.
    if (!explicitEsObserved && defaultRegDir === "r") for (let i = 0; i + 5 < block.insts.length; i++) {
      const [add, seg, load, trunc, combine, store] = block.insts.slice(i, i + 6);
      if (add.kind !== "alu" || add.op !== "+" || seg.kind !== "mov" ||
          load.kind !== "load-far" || load.width !== 1 || trunc.kind !== "extend" || trunc.mode !== "trunc" ||
          combine.kind !== "alu" || combine.dst.width !== 1 || store.kind !== "store-far" || store.width !== 1 ||
          add.dst.kind !== "vreg" || seg.dst.kind !== "vreg" || uses.get(add.dst.id) !== 2 || uses.get(seg.dst.id) !== 2 ||
          !sameValue(add.dst, load.off) || !sameValue(add.dst, store.off) || !sameValue(seg.dst, load.seg) ||
          !sameValue(seg.dst, store.seg) || load.disp !== store.disp || load.segKeyId !== store.segKeyId ||
          !sole(load.dst, combine.left) || !sole(trunc.dst, combine.right) || !sole(combine.dst, store.src) ||
          [add, seg, load, trunc, combine, store].some(x => skipped.has(x) || hasMemoryHint(x) ||
            hints.listForNode(x.origin.nodeId).some(h => h.key === "seg"))) continue;
      const offsetWord = value(add.left), segmentWord = value(seg.src), index = value(add.right);
      const base = value(add.dst), data = value(trunc.src), al = reg("al");
      if (offsetWord.kind !== "mem" || segmentWord.kind !== "mem" || offsetWord.base !== "bp" ||
          segmentWord.base !== "bp" || offsetWord.index || segmentWord.index || offsetWord.seg !== segmentWord.seg ||
          offsetWord.width !== 2 || segmentWord.width !== 2 || segmentWord.disp !== offsetWord.disp + 2 ||
          base.kind !== "reg16" || !["bx", "si", "di"].includes(base.reg) || overlaps(base, index) || overlaps(al, index) ||
          data.kind !== "mem" || data.base !== "bp" || data.index || data.disp >= 0 || data.width !== 2 ||
          intersects([...operandLanes(al), ...operandLanes(base)], liveAfterList?.[i + 5] ?? EMPTY_LIVE)) continue;
      for (const x of [add, seg, load, trunc, combine]) skipped.add(x);
      special.set(store, () => {
        move(al, { ...data, width: 1 });
        emit("les", [base, offsetWord]);
        emit("add", [base, index]);
        emit(aluOp[combine.op], [{ kind: "mem", width: 1, seg: "es", base: base.reg as "bx" | "si" | "di", disp: store.disp }, al]);
        currentEs = holdsEs(segmentKey(store.segKeyId));
        esDefined = true;
      });
    }
    // A variable x86 word shift already masks its count to five bits.
    // Fold an explicit single-use count mask and any single-use word
    // copies of the shift result into the final allocated destination.
    if (defaultRegDir === "r") for (let i = 0; i + 1 < block.insts.length; i++) {
      const [mask, shift] = block.insts.slice(i, i + 2);
      if (mask.kind !== "alu" || mask.op !== "&" || mask.right.kind !== "imm" || mask.right.value !== 31 ||
          shift.kind !== "shift" || shift.op !== "shl" || shift.dst.width !== 2 ||
          shift.value.kind !== "imm" || !sole(mask.dst, shift.count) ||
          [mask, shift].some(x => skipped.has(x) || hasMemoryHint(x))) continue;
      let end = i + 1, dest = shift.dst;
      while (end + 1 < block.insts.length) {
        const copy = block.insts[end + 1];
        if (copy.kind !== "mov" || copy.dst.width !== 2 || !sole(dest, copy.src) ||
            skipped.has(copy) || hasMemoryHint(copy)) break;
        dest = copy.dst; end++;
      }
      if (value(dest).kind !== "reg16") continue;
      for (let j = i; j < end; j++) skipped.add(block.insts[j]);
      special.set(block.insts[end], () => selectShift({ ...shift, dst: dest, count: mask.left }));
    }
    // A nested array field often produces (scaled record + constant field
    // displacement) + byte index. Both adds can be consumed directly as
    // one 8086 effective address when neither temporary has another use.
    if (defaultRegDir === "r") for (let i = 0; i + 2 < block.insts.length; i++) {
      const [a, b, access] = block.insts.slice(i, i + 3);
      if (a.kind !== "alu" || a.op !== "+" || a.right.kind !== "imm" || b.kind !== "alu" || b.op !== "+" ||
          (access.kind !== "load-ind" && access.kind !== "store-ind") || !sole(b.dst, access.addr) ||
          [a, b, access].some(x => skipped.has(x) || hasMemoryHint(x))) continue;
      const other = sole(a.dst, b.left) ? b.right : sole(a.dst, b.right) ? b.left : undefined;
      if (!other) continue;
      const ea = effectiveAddress(value(a.left), value(other));
      if (!ea || ea.base !== "bx" || !ea.index) continue;
      const disp = ((a.right.value + access.disp) << 16) >> 16;
      const mem = { ...ea, disp, width: access.width };
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(a); skipped.add(b);
      special.set(access, () => {
        if (access.kind === "load-ind") move(value(access.dst), mem);
        else move(mem, value(access.src));
      });
    }
    if (defaultRegDir === "r") for (let i = 0; i + 2 < block.insts.length; i++) {
      const [a, b, c, d] = block.insts.slice(i, i + 4);
      if (a.kind === "near-to-far" && isStackArrayVal(a.src) && b.kind === "mov" && c.kind === "mov" &&
          sole(a.dstLo, b.src) && sole(a.dstHi, c.src) && splitPointer(b.dst, c.dst) &&
          ![a, b, c].some(x => skipped.has(x) || hasMemoryHint(x)) &&
          !intersects(operandLanes(reg("ax")), liveAfterList?.[i + 2] ?? EMPTY_LIVE)) {
        // A stack-array address is already in SS. Store that segment directly
        // into the split pointer's stack slot rather than staging it in DX.
        skipped.add(a); skipped.add(b);
        special.set(c, () => {
          moveVal(reg("ax"), a.src);
          move(value(b.dst), reg("ax"));
          move(value(c.dst), sreg(a.seg));
        });
      } else if (d && a.kind === "alu" && a.op === "+" && a.right.kind === "imm" && a.right.value === 1 &&
          b.kind === "mov" && c.kind === "mov" && d.kind === "mov" &&
          sole(a.dst, c.src) && sole(b.dst, d.src) && sameValue(c.dst, a.left) && sameValue(d.dst, b.src) &&
          splitPointer(c.dst, d.dst) && a.hintNodeId !== undefined &&
          hints.peek("select", a.hintNodeId, "form") === "inc" && hints.peek("select", a.hintNodeId, "seg") === "reload" &&
          ![a, b, c, d].some(x => skipped.has(x) || hints.listForNode(x.origin.nodeId).some(h => h.key === "pad")) &&
          !intersects(operandLanes(reg("ax")), liveAfterList?.[i + 3] ?? EMPTY_LIVE)) {
        // Far pointer increment changes only the offset. In the Borland
        // reload form, the unchanged segment is also loaded into AX.
        skipped.add(a); skipped.add(b); skipped.add(c);
        special.set(d, () => {
          hints.consume("select", a.hintNodeId!, "form");
          hints.consume("select", a.hintNodeId!, "seg");
          emit("inc", [value(c.dst)]);
          move(reg("ax"), value(d.dst));
        });
      }
    }
    for (let i = 0; i < block.insts.length - 1; i++) {
      const a = block.insts[i], b = block.insts[i + 1];
      if (skipped.has(a) || special.has(a)) continue;
      if (hasMemoryHint(a) || hasMemoryHint(b)) {
        // An explicit XOR form may accompany order=rtl on the cast, and
        // form=div8 explicitly enables narrow byte division.
        const isDiv8Pair = !hasMemoryHint(a) && b.kind === "divmod" && formFor(b.origin.nodeId, b.hintNodeId) === "div8" &&
          !hints.listForNode(b.origin.nodeId).some(h => h.key === "pad");
        if (!isDiv8Pair && (a.kind !== "load-global" || b.kind !== "extend")) continue;
      }
      if (defaultRegDir === "r" && a.kind === "extend" && a.mode === "trunc" &&
          b.kind === "alu" && b.dst.width === 1 && sole(a.dst, b.right) &&
          isRegister(value(b.dst))) {
        const source = value(a.src);
        if (source.kind !== "mem" || source.base !== "bp" || source.width !== 2) continue;
        // The low byte of a stack word is directly addressable. An adjacent
        // single-use truncation needs no temporary register for byte ALU.
        skipped.add(a);
        special.set(b, () => selectAlu(b, undefined, {
          left: value(b.left), right: { ...source, width: 1 },
        }));
      } else if (a.kind === "extend" && a.mode === "trunc" &&
          b.kind === "intrinsic" && b.name === "casm_out8" &&
          b.args[0].kind === "imm" && b.args[0].value >= 0 && b.args[0].value <= 255 &&
          sole(a.dst, b.args[1]) && same(value(a.src), reg("ax"))) {
        skipped.add(a);
        special.set(b, () => emit("out", [value(b.args[0]), reg("al")]));
      } else if (a.kind === "alu" && a.op === "&" && a.dst.width === 1 &&
          b.kind === "extend" && b.mode === "zext" && sole(a.dst, b.src)) {
        const mask = a.right.kind === "imm" ? a.right : a.left.kind === "imm" ? a.left : undefined;
        if (!mask) continue;
        const valSide = mask === a.right ? a.left : a.right;
        const prev = i > 0 ? block.insts[i - 1] : undefined;
        const truncFold = !preservesLegacyLirEncoding(lir) && prev?.kind === "extend" &&
          prev.mode === "trunc" && sole(prev.dst, valSide) &&
          !skipped.has(prev) && !special.has(prev) && !hasMemoryHint(prev) ? prev : undefined;
        const src = value(valSide), dst = value(b.dst);
        if (dst.kind !== "reg16" || !REG16_LOW8[dst.reg]) continue;
        // F43c: `(uint8_t)(uint16_t)byte & imm8` -- the word produced by a
        // single-use byte zext is only truncated back for the mask. The
        // final `and dst, imm` (high byte 0x00) clears the high byte, so the
        // zext's `sub high, high` is dead: read the byte source directly.
        const prev2 = truncFold && i > 1 ? block.insts[i - 2] : undefined;
        const zextFold = prev2?.kind === "extend" && prev2.mode === "zext" && prev2.src.width === 1 &&
          prev2.dst.width === 2 && sole(prev2.dst, truncFold!.src) &&
          !skipped.has(prev2) && !special.has(prev2) && !hasMemoryHint(prev2) &&
          ![prev2.origin.nodeId, prev2.hintNodeId].some(n => n !== undefined && hints.listForNode(n).length)
          ? prev2 : undefined;
        if (truncFold) skipped.add(truncFold);
        if (zextFold) skipped.add(zextFold);
        skipped.add(a);
        special.set(b, () => {
          const low = reg(REG16_LOW8[dst.reg]!);
          if (zextFold) move(low, value(zextFold.src));
          else if (truncFold) lowByte(value(truncFold.src), [dst], lb => move(low, lb));
          else move(low, src);
          emit("and", [dst, imm(mask.value & 255)]);
        });
      } else if (!preservesLegacyLirEncoding(lir) && a.kind === "shift" && a.op === "shl" &&
          a.value.width === 2 && a.count.kind === "imm" && a.count.value === 8 &&
          b.kind === "alu" && b.op === "&" && b.dst.width === 2 && sole(a.dst, b.left) && b.right.kind === "imm" &&
          (b.right.value & 0xff) === 0 && !hasMemoryHint(b)) {
        const dst = value(b.dst);
        const prev = i > 0 ? block.insts[i - 1] : undefined;
        if (dst.kind === "reg16" && REG16_LOW8[dst.reg] &&
            prev?.kind === "extend" && prev.mode === "zext" && prev.src.width === 1 &&
            sole(prev.dst, a.value) && !skipped.has(prev) && !special.has(prev) && !hasMemoryHint(prev)) {
          const prev2 = i > 1 ? block.insts[i - 2] : undefined;
          const ldGlobal = prev2?.kind === "load-global" && !prev2.volatile && prev2.width === 1 &&
            sole(prev2.dst, prev.src) && !skipped.has(prev2) && !special.has(prev2) && !hasMemoryHint(prev2) ? prev2 : undefined;
          const hi = reg((REG16_LOW8[dst.reg]![0] + "h") as Reg8);
          const maskImm = b.right.value & 0xffff;
          if (ldGlobal) skipped.add(ldGlobal);
          skipped.add(prev); skipped.add(a);
          special.set(b, () => {
            move(hi, ldGlobal ? { kind: "mem", width: 1, disp: ldGlobal.address } : value(prev.src));
            emit("and", [dst, imm(maskImm)]);
          });
        }
      } else if (!preservesLegacyLirEncoding(lir) && a.kind === "extend" && (a.mode === "zext" || a.mode === "sext") && a.src.width === 1 &&
          b.kind === "divmod" && b.op === "div" &&
          ((a.mode === "zext" && !b.signed) || (a.mode === "sext" && b.signed && formFor(b.origin.nodeId, b.hintNodeId) === "div8")) &&
          (sole(a.dst, b.right) || (sole(a.dst, b.left) && b.right.kind === "imm" &&
            (b.signed ? b.right.value >= -128 && b.right.value <= 127 && b.right.value !== 0
                      : b.right.value >= 1 && b.right.value <= 255)))) {
        const rightIsA = sole(a.dst, b.right);
        const leftExt = rightIsA && i > 0 ? block.insts[i - 1] : undefined;
        const leftExtTyped = leftExt?.kind === "extend" && leftExt.mode === a.mode && leftExt.src.width === 1 &&
          sole(leftExt.dst, b.left) && !skipped.has(leftExt) && !special.has(leftExt) && !hasMemoryHint(leftExt) ? leftExt : undefined;
        if (!rightIsA || leftExtTyped) {
          const dstOp = value(b.dst);
          const leftOp = leftExtTyped ? value(leftExtTyped.src) : value(a.src);
          const rightOp = leftExtTyped ? value(a.src) : value(b.right);
          const ax = reg("ax"), al = reg("al"), ah = reg("ah");
          if (leftExtTyped) skipped.add(leftExtTyped);
          skipped.add(a);
          special.set(b, () => {
            takeForm(b.origin.nodeId, b.hintNodeId);
            implicit(dstOp, b.dst.width === 1 ? al : ax, ["ax"], [leftOp, rightOp], () => {
              const divByte = (rhs: MirOperand): void => {
                move(al, leftOp);
                if (b.signed) {
                  emit("cbw");
                  emit("idiv", [rhs]);
                  if (b.dst.width === 2) emit("cbw");
                } else {
                  emit("sub", [ah, ah]);
                  elidableZextHighZeros.add(insts.at(-1)!);
                  emit("div", [rhs]);
                  if (b.dst.width === 2) emit("sub", [ah, ah]);
                }
              };
              if (rightOp.kind === "imm" || overlaps(ax, rightOp)) {
                scratch(1, [ax, dstOp, leftOp, rightOp], tmp => {
                  if (b.signed && rightOp.kind === "imm") {
                    move(al, leftOp);
                    move(tmp, rightOp);
                    emit("cbw");
                    emit("idiv", [tmp]);
                    if (b.dst.width === 2) emit("cbw");
                  } else {
                    move(tmp, rightOp);
                    divByte(tmp);
                  }
                });
              } else divByte(rightOp);
            });
          });
        }
      } else if (a.kind === "shift" && a.op === "shr" && !a.value.signed &&
          a.value.width === 2 && a.count.kind === "imm" && a.count.value === 8 &&
          b.kind === "extend" && b.mode === "trunc" && sole(a.dst, b.src)) {
        const src = value(a.value), dst = value(b.dst);
        const hi = src.kind === "reg16" && REG16_LOW8[src.reg]
          ? reg((REG16_LOW8[src.reg]![0] + "h") as Reg8)
          : src.kind === "mem" ? { ...src, disp: src.disp + 1, width: 1 as const }
          : src.kind === "imm" ? imm((src.value >>> 8) & 255) : undefined;
        if (!hi) continue;
        skipped.add(a);
        special.set(b, () => move(dst, hi));
      } else if (a.kind === "load-global" && !a.volatile && a.width === 1 &&
          b.kind === "extend" && b.mode === "zext" && sole(a.dst, b.src) &&
          hints.listForNode(b.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")) {
        const dst = value(b.dst);
        if (dst.kind !== "reg16" || !REG16_LOW8[dst.reg] || hasMemoryHint(a)) continue;
        const form = formFor("hintNodeId" in b ? b.hintNodeId as NodeId | undefined : undefined, b.origin.nodeId);
        if (form && form !== "xor-zero") continue;
        skipped.add(a);
        special.set(b, () => {
          takeForm("hintNodeId" in b ? b.hintNodeId as NodeId | undefined : undefined, b.origin.nodeId);
          takePad("hintNodeId" in b ? b.hintNodeId as NodeId | undefined : undefined, b.origin.nodeId);
          const low = REG16_LOW8[dst.reg]!, hi = reg((low[0] + "h") as Reg8);
          emit("xor", [hi, hi]);
          move(reg(low), { kind: "mem", width: 1, disp: a.address });
        });
      }
    }
    // Direct byte-memory RMW for promoted 8-bit shift-by-1 and immediate ALU
    // (shl/shr/sar byte [mem], 1; inc/dec byte [mem]; add/sub/and/or/xor byte [mem], imm8).
    // C promotes uint8_t/int8_t operands to 16-bit int before truncating back to
    // 8 bits, which is bit-exact with an 8-bit RMW for shl (any ext), shr (zext),
    // sar (sext), and +, -, &, |, ^ with an immediate (any ext).
    if (!preservesLegacyLirEncoding(lir)) {
      const byteRmwEmit = (
        ext: LirInst,
        op: LirInst,
        trunc: LirInst,
        target: MirMemOperand | Register,
        extra: LirInst[],
      ): (() => void) | undefined => {
        if (ext.kind !== "extend" || (ext.mode !== "zext" && ext.mode !== "sext") ||
            ext.src.width !== 1 || ext.dst.width !== 2 ||
            trunc.kind !== "extend" || trunc.mode !== "trunc" ||
            trunc.src.width !== 2 || trunc.dst.width !== 1) return undefined;
        const all = [ext, op, trunc, ...extra];
        if (all.some(x => skipped.has(x) || special.has(x))) return undefined;
        if (op.kind === "shift") {
          if (target.kind !== "mem" || op.count.kind !== "imm" || op.count.value < 1 || op.count.value > 7 ||
              !sole(ext.dst, op.value) || !sole(op.dst, trunc.src) ||
              (op.op === "shr" && ext.mode !== "zext") ||
              all.some(x => hasMemoryHint(x))) return undefined;
          const shiftOp = op.op === "shl" ? "shl" : ext.mode === "zext" ? "shr" : "sar";
          return () => emit(shiftOp, [target, imm(op.count.value)]);
        }
        if (op.kind === "alu" && op.right.kind === "imm" &&
            ["+", "-", "&", "|", "^"].includes(op.op) &&
            sole(ext.dst, op.left) && sole(op.dst, trunc.src)) {
          const allowedNodeIds = new Set<NodeId>([
            op.origin.nodeId,
            ...(op.hintNodeId !== undefined ? [op.hintNodeId] : []),
          ]);
          const hasUnexpectedHint = all.some(x => {
            const ids = [x.origin.nodeId, ...("hintNodeId" in x && x.hintNodeId !== undefined ? [x.hintNodeId as NodeId] : [])];
            return ids.some(id => hints.listForNode(id).some(h =>
              !(allowedNodeIds.has(id) && h.key === "form")));
          });
          if (hasUnexpectedHint) return undefined;
          const form = formFor(op.hintNodeId, op.origin.nodeId);
          const imm8 = op.right.value & 0xff;
          if (form === "inc") {
            if (op.op !== "+" || imm8 !== 1) return undefined;
            return () => { takeForm(op.hintNodeId, op.origin.nodeId); emit("inc", [target]); };
          }
          if (form === "dec") {
            if (op.op !== "-" || imm8 !== 1) return undefined;
            return () => { takeForm(op.hintNodeId, op.origin.nodeId); emit("dec", [target]); };
          }
          if (target.kind !== "mem") return undefined;
          if (form && form !== "add" && form !== "sub" && form !== "imm8") return undefined;
          const mnemonic = op.op === "+" ? "add" : op.op === "-" ? "sub" : op.op === "&" ? "and" : op.op === "|" ? "or" : "xor";
          return () => { takeForm(op.hintNodeId, op.origin.nodeId); emit(mnemonic, [target, imm(imm8)]); };
        }
        return undefined;
      };
      for (let i = 0; i + 4 < block.insts.length; i++) {
        const [load, a, b, trunc, store] = block.insts.slice(i, i + 5);
        const narrowShift = a.kind === "shift" && a.dst.width === 1 && a.count.kind === "imm" &&
          a.count.value >= 1 && a.count.value <= 7 &&
          b.kind === "extend" && (b.mode === "zext" || b.mode === "sext") && b.src.width === 1 && b.dst.width === 2 &&
          trunc.kind === "extend" && trunc.mode === "trunc" && trunc.src.width === 2 && trunc.dst.width === 1 &&
          sole(a.dst, b.src) && sole(b.dst, trunc.src) &&
          ![load, a, b, trunc, store].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x));
        const firstSrc = narrowShift ? a.value : a.kind === "extend" ? a.src : undefined;
        if (!firstSrc || trunc.kind !== "extend") continue;
        let mem: MirMemOperand | undefined;
        if (load.kind === "load-ind" && store.kind === "store-ind" &&
            load.width === 1 && store.width === 1 && load.disp === store.disp &&
            isStackArrayVal(load.addr) && sameValue(load.addr, store.addr) &&
            sole(load.dst, firstSrc) && sole(trunc.dst, store.src)) {
          const baseSlot = value(load.addr) as MirMemOperand;
          mem = { ...baseSlot, width: 1, disp: baseSlot.disp + load.disp };
        } else if (load.kind === "load-global" && !load.volatile && store.kind === "store-global" &&
            !store.volatile && load.width === 1 && store.width === 1 &&
            load.address === store.address &&
            sole(load.dst, firstSrc) && sole(trunc.dst, store.src)) {
          mem = { kind: "mem", width: 1, disp: load.address };
        } else if (load.kind === "load-ind" && !load.volatile && store.kind === "store-ind" &&
            !store.volatile && load.width === 1 && store.width === 1 &&
            load.disp === store.disp && sameValue(load.addr, store.addr) &&
            sole(load.dst, firstSrc) && sole(trunc.dst, store.src)) {
          const addrOp = value(load.addr);
          if (addrOp.kind === "reg16" && BASE_REGS.includes(addrOp.reg as typeof BASE_REGS[number])) {
            const cand: MirMemOperand = { kind: "mem", width: 1, base: addrOp.reg as "bx" | "si" | "di", disp: load.disp };
            if (!validateMirEffectiveAddress(cand)) mem = cand;
          }
        }
        if (!mem) continue;
        const emitter = narrowShift
          ? () => emit(a.op, [mem!, imm(a.count.value)])
          : byteRmwEmit(a, b, trunc, mem, [load, store]);
        if (!emitter) continue;
        for (const x of [load, a, b, trunc]) skipped.add(x);
        special.set(store, emitter);
      }
      for (let i = 0; i + 2 < block.insts.length; i++) {
        const [a, b, trunc] = block.insts.slice(i, i + 3);
        if (a.kind === "shift" && a.dst.width === 1 && a.count.kind === "imm" &&
            a.count.value >= 1 && a.count.value <= 7 &&
            b.kind === "extend" && (b.mode === "zext" || b.mode === "sext") && b.src.width === 1 && b.dst.width === 2 &&
            trunc.kind === "extend" && trunc.mode === "trunc" && trunc.src.width === 2 && trunc.dst.width === 1 &&
            sole(a.dst, b.src) && sole(b.dst, trunc.src) && sameValue(a.value, trunc.dst) &&
            ![a, b, trunc].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
          const dstOp = value(trunc.dst);
          if (dstOp.kind === "mem" && dstOp.width === 1) {
            skipped.add(a); skipped.add(b);
            special.set(trunc, () => emit(a.op, [dstOp, imm(a.count.value)]));
          }
        }
      }
      for (let i = 0; i + 3 < block.insts.length; i++) {
        const [a, b, trunc, mv] = block.insts.slice(i, i + 4);
        if (trunc.kind !== "extend" || mv.kind !== "mov" || mv.dst.width !== 1 ||
            !sole(trunc.dst, mv.src)) continue;
        if (a.kind === "shift" && a.dst.width === 1 && a.count.kind === "imm" &&
            a.count.value >= 1 && a.count.value <= 7 &&
            b.kind === "extend" && (b.mode === "zext" || b.mode === "sext") && b.src.width === 1 && b.dst.width === 2 &&
            trunc.mode === "trunc" && trunc.src.width === 2 && trunc.dst.width === 1 &&
            sole(a.dst, b.src) && sole(b.dst, trunc.src) && sameValue(a.value, mv.dst) &&
            ![a, b, trunc, mv].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
          const dstOp = value(mv.dst);
          if (dstOp.kind === "mem" && dstOp.width === 1) {
            for (const x of [a, b, trunc]) skipped.add(x);
            special.set(mv, () => emit(a.op, [dstOp, imm(a.count.value)]));
            continue;
          }
        }
        if (a.kind !== "extend" || !sameValue(a.src, mv.dst)) continue;
        const dstOp = value(mv.dst);
        if (!((dstOp.kind === "mem" && dstOp.width === 1) || dstOp.kind === "reg8")) continue;
        const emitter = byteRmwEmit(a, b, trunc, dstOp, [mv]);
        if (!emitter) continue;
        for (const x of [a, b, trunc]) skipped.add(x);
        special.set(mv, emitter);
      }
      // 3-instruction in-place byte RMW `[ext, op, trunc]` where `trunc.dst === ext.src`
      // (e.g. `/* @casm form=dec */ --x` -> `dec al`, `/* @casm form=inc */ ++b` -> `inc bl`).
      for (let i = 0; i + 2 < block.insts.length; i++) {
        const [ext, op, trunc] = block.insts.slice(i, i + 3);
        if (ext.kind !== "extend" || trunc.kind !== "extend" ||
            trunc.dst.width !== 1 || !sameValue(ext.src, trunc.dst)) continue;
        if (skipped.has(trunc) || special.has(trunc)) continue;
        const dstOp = value(trunc.dst);
        if (!((dstOp.kind === "mem" && dstOp.width === 1) || dstOp.kind === "reg8")) continue;
        const emitter = byteRmwEmit(ext, op, trunc, dstOp, []);
        if (!emitter) continue;
        skipped.add(ext); skipped.add(op);
        special.set(trunc, emitter);
      }
    }
    // A wide null test consumes both nonvolatile global words exactly
    // once. Fold both loads into the OR; if the same pair was just stored
    // from registers, those register words still contain the pair.
    for (let i=0; i+2<block.insts.length; i++) {
      const [lo,hi,combine] = block.insts.slice(i,i+3);
      if (lo.kind!=="load-global" || hi.kind!=="load-global" || lo.volatile || hi.volatile ||
          lo.width!==2 || hi.width!==2 || hi.address!==lo.address+2 || combine.kind!=="alu" ||
          !isOrZeroWideAlu(combine) || !sole(lo.dst, sameValue(lo.dst,combine.left)?combine.left:combine.right) ||
          !sole(hi.dst, sameValue(hi.dst,combine.left)?combine.left:combine.right) ||
          [lo,hi,combine].some(x=>skipped.has(x)||hasMemoryHint(x))) continue;
      const rtl = [combine.hintNodeId, combine.origin.nodeId, lo.origin.nodeId, hi.origin.nodeId,
        block.term.kind === "branch-cmp" ? block.term.compareNodeId : undefined,
        block.term.kind === "branch-cmp" ? block.term.controlNodeId : undefined]
        .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "order" && h.value === "rtl"));
      const loFirst = rtl ? false : sameValue(lo.dst,combine.left);
      skipped.add(lo); skipped.add(hi);
      special.set(combine,()=>{
        let low:MirOperand = {kind:"mem",width:2,disp:lo.address};
        let high:MirOperand = {kind:"mem",width:2,disp:hi.address};
        // Consult the *actual emitted* stores, not allocation predictions:
        // folding or scratch moves may have changed their physical source.
        const [sl,sh]=insts.slice(-2);
        if (sl?.op==="mov" && sh?.op==="mov" && same(sl.operands[0],low) && same(sh.operands[0],high) &&
            sl.operands[1]?.kind==="reg16" && sh.operands[1]?.kind==="reg16") {
          low=sl.operands[1]; high=sh.operands[1];
        }
        selectAlu(combine,undefined,{left:loFirst?low:high,right:loFirst?high:low});
      });
    }
    // Stack-frame wide null test with explicit `order=rtl` (`mov ax, [bp-hi]; or ax, [bp-lo]`).
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i < block.insts.length; i++) {
      const combine = block.insts[i];
      if (combine.kind !== "alu" || !isOrZeroWideAlu(combine) || skipped.has(combine) || special.has(combine)) continue;
      const rtl = [combine.hintNodeId, combine.origin.nodeId,
        block.term.kind === "branch-cmp" ? block.term.compareNodeId : undefined,
        block.term.kind === "branch-cmp" ? block.term.controlNodeId : undefined]
        .some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "order" && h.value === "rtl"));
      if (!rtl) continue;
      const lOp = value(combine.left), rOp = value(combine.right);
      if (lOp.kind === "mem" && rOp.kind === "mem" && lOp.base === "bp" && rOp.base === "bp" &&
          !lOp.index && !rOp.index && rOp.disp === lOp.disp + 2) {
        special.set(combine, () => selectAlu(combine, undefined, { left: rOp, right: lOp }));
      }
    }
    // Nonvolatile contiguous global pointer words can be consumed by
    // LES/LDS (or a proved cached pair) instead of staging both loads.
    const wantsGlobalReuse = reuseFarBase || block.insts.some(i =>
      (i.kind === "load-far" || i.kind === "store-far") &&
      ((i.hintNodeId === undefined ? undefined : hints.peek("select",i.hintNodeId,"seg")) ??
        hints.peek("select",i.origin.nodeId,"seg")) === "reuse");
    for (let i=0;i+2<block.insts.length;i++) {
      const [lo,hi,access]=block.insts.slice(i,i+3);
      const inSlice = !preservesLegacyLirEncoding(lir) && rtlSliceInsts.has(lo) && rtlSliceInsts.has(hi) && rtlSliceInsts.has(access);
      if (lo.kind !== "load-global" || hi.kind !== "load-global" ||
          lo.volatile || hi.volatile || lo.width !== 2 || hi.width !== 2 ||
          lo.address < 0 || lo.address > 65532 || hi.address !== lo.address+2 ||
          (access.kind !== "load-far" && access.kind !== "store-far") ||
          !sole(lo.dst,access.off) || !sole(hi.dst,access.seg) ||
          [lo,hi,access].some(x=>(inSlice ? sliceFolded.has(x) : skipped.has(x))||hasMemoryHint(x))) continue;
      const hint = (access.hintNodeId === undefined ? undefined : hints.peek("select",access.hintNodeId,"seg"))
        ?? hints.peek("select",access.origin.nodeId,"seg");
      if (hint !== "ds" && hint !== "es" && !wantsGlobalReuse) continue;
      if (inSlice) { sliceFolded.add(lo); sliceFolded.add(hi); }
      else { skipped.add(lo); skipped.add(hi); }
      const pair = {off:{kind:"mem",width:2,disp:lo.address},seg:{kind:"mem",width:2,disp:hi.address}} as const;
      explicitFarPairs.set(access,pair);
      special.set(access,()=>selectFar(access,undefined,pair));
    }
    // Global far-pointer indexed load: `[load-global lo, load-global hi, alu +(lo, idx), (optional mov hiCopy, hi), load-far(add.dst, seg, disp)]`
    // -> `les bx, [addr]; mov dst, [es:bx+si/di+disp]`.
    if (!preservesLegacyLirEncoding(lir) && !explicitEsObserved) for (let i = 0; i + 3 < block.insts.length; i++) {
      const lo = block.insts[i], hi = block.insts[i + 1], add = block.insts[i + 2];
      const fourth = block.insts[i + 3], fifth = block.insts[i + 4];
      const segMov = hi.kind === "load-global" && fourth.kind === "mov" && !isAddrOfInst(fourth) && sole(hi.dst, fourth.src) ? fourth : undefined;
      const access = segMov ? fifth : fourth;
      if (!access || lo.kind !== "load-global" || hi.kind !== "load-global" ||
          lo.volatile || hi.volatile || lo.width !== 2 || hi.width !== 2 ||
          hi.address !== lo.address + 2 || add.kind !== "alu" || add.op !== "+" || add.dst.width !== 2 ||
          access.kind !== "load-far" ||
          !sole(add.dst, access.off) ||
          !(segMov ? sole(segMov.dst, access.seg) : sole(hi.dst, access.seg)) ||
          explicitFarPairs.has(access) || plannedBranchLoad?.load === access ||
          [lo, hi, add, ...(segMov ? [segMov] : []), access].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x) || hints.listForNode(x.origin.nodeId).some(h => h.key === "seg"))) continue;
      const idxVal = sole(lo.dst, add.left) ? add.right : sole(lo.dst, add.right) ? add.left : undefined;
      if (!idxVal) continue;
      const idxOp = value(idxVal);
      const data = value(access.dst);
      const idxReg = idxOp.kind === "reg16" && (idxOp.reg === "si" || idxOp.reg === "di") ? idxOp.reg :
        idxOp.kind === "mem" && idxOp.base === "bp" && !idxOp.index && idxOp.width === 2 &&
          [lo, hi, add, ...(segMov ? [segMov] : []), access].every(n => !rtlSliceInsts.has(n))
          ? (["si", "di"] as const).find(r => alloc.frameContract.saves.includes(r) &&
              !lanesOfReg(r).some(l => currentBlockInstLive.get(access)?.has(l) && !operandLanes(data).includes(l)))
          : undefined;
      if (!idxReg) continue;
      const bxLiveAfter = currentBlockInstLive.get(access)?.has("bl") || currentBlockInstLive.get(access)?.has("bh");
      const baseReg: "bx" | undefined = (!bxLiveAfter || overlaps(data, reg("bx"))) ? "bx" : undefined;
      if (!baseReg) continue;
      const mem: MirMemOperand = { kind: "mem", width: access.width, base: baseReg, index: idxReg, seg: "es", disp: access.disp };
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(lo); skipped.add(hi); skipped.add(add);
      if (segMov) skipped.add(segMov);
      special.set(access, () => {
        emit("les", [reg(baseReg), { kind: "mem", width: 2, disp: lo.address }]);
        if (idxOp.kind === "mem") move(reg(idxReg), idxOp);
        move(data, mem);
        currentEs = holdsEs(segmentKey(access.segKeyId));
        esDefined = true;
        farBaseCache = overlaps(data, reg(baseReg)) ? undefined : {
          base: reg(baseReg),
          off: { kind: "mem", width: 2, disp: lo.address },
          seg: { kind: "mem", width: 2, disp: hi.address },
          key: segmentKey(access.segKeyId).identity,
          globalPair: true,
          privateFrame: false,
        };
      });
    }
    // A nonvolatile global far pointer used by a single adjacent load can
    // also be loaded atomically into ES and its allocated address register.
    if (!explicitEsObserved) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [lo, hi, access] = block.insts.slice(i, i + 3);
      if (lo.kind !== "load-global" || hi.kind !== "load-global" ||
          lo.volatile || hi.volatile || lo.width !== 2 || hi.width !== 2 ||
          hi.address !== lo.address + 2 || access.kind !== "load-far" ||
          !sole(lo.dst, access.off) || !sole(hi.dst, access.seg) ||
          explicitFarPairs.has(access) ||
          [lo, hi, access].some(x => skipped.has(x) || hasMemoryHint(x) || hints.listForNode(x.origin.nodeId).some(h => h.key === "seg"))) continue;
      if (plannedBranchLoad?.load === access ||
          (!preservesLegacyLirEncoding(lir) && (foldsByBlock.get(id) ?? []).some(f => f.kind === "far-alu" && f.load === access))) {
        skipped.add(lo); skipped.add(hi);
        const pair = { off: { kind: "mem", width: 2, disp: lo.address },
          seg: { kind: "mem", width: 2, disp: hi.address } } as const;
        explicitFarPairs.set(access, pair);
        if (plannedBranchLoad?.load !== access) special.set(access, () => selectFar(access, undefined, pair));
        continue;
      }
      const base = value(access.off), data = value(access.dst);
      if (base.kind !== "reg16" || !BASE_REGS.some(r => r === base.reg)) continue;
      skipped.add(lo); skipped.add(hi);
      special.set(access, () => {
        const memOff: MirMemOperand = { kind: "mem", width: 2, disp: lo.address };
        if (!(farBaseCache && farBaseCache.globalPair && same(farBaseCache.off, memOff) && farBaseCache.base.reg === base.reg)) {
          emit("les", [base, memOff]);
        }
        move(data, { kind: "mem", width: access.width, base: base.reg as "bx" | "si" | "di", seg: "es", disp: access.disp });
        currentEs = holdsEs(segmentKey(access.segKeyId));
        esDefined = true;
      });
    }
    // A contiguous far-pointer global can be consumed by LES. Fold only
    // adjacent, nonvolatile pointer words exclusively used by the two reads.
    if (!explicitEsObserved) for (let i = 0; i + 3 < block.insts.length; i++) {
      const [lo, hi, first, second] = block.insts.slice(i, i + 4);
      if (lo.kind !== "load-global" || hi.kind !== "load-global" || lo.volatile || hi.volatile ||
          lo.width !== 2 || hi.width !== 2 || hi.address !== lo.address + 2 ||
          first.kind !== "load-far" || second.kind !== "load-far" || plannedBranchLoad?.load === second || first.width !== 2 || second.width !== 2 ||
          second.disp !== first.disp + 2 || !sameValue(lo.dst, first.off) || !sameValue(lo.dst, second.off) ||
          !sameValue(hi.dst, first.seg) || !sameValue(hi.dst, second.seg) ||
          lo.dst.kind !== "vreg" || hi.dst.kind !== "vreg" || uses.get(lo.dst.id) !== 2 || uses.get(hi.dst.id) !== 2 ||
          [lo, hi, first, second].some(x => skipped.has(x) || hasMemoryHint(x) || hints.listForNode(x.origin.nodeId).some(h => h.key === "seg"))) continue;
      const low = value(first.dst), high = value(second.dst), base = value(first.off);
      if (base.kind !== "reg16" || !BASE_REGS.some(r => r === base.reg) ||
          overlaps(low, base) || overlaps(high, base) || !isRegister(low) || !isRegister(high)) continue;
      skipped.add(lo); skipped.add(hi); skipped.add(second);
      special.set(first, () => {
        emit("les", [base, { kind: "mem", width: 2, disp: lo.address }]);
        move(low, { kind: "mem", width: 2, base: base.reg as "bx" | "si" | "di", seg: "es", disp: first.disp });
        move(high, { kind: "mem", width: 2, base: base.reg as "bx" | "si" | "di", seg: "es", disp: second.disp });
        currentEs = holdsEs(segmentKey(first.segKeyId));
        esDefined = true;
      });
    }
    let foldedCompare: { side: "left" | "right"; load: FoldLoad } | undefined;
    let foldedFarCompare: { load: Extract<LirInst, { kind: "load-far" }>; side: "left" | "right" } | undefined;
    let foldedEsCompare: { mem: MirMemOperand; offset?: MirOperand; side: "left" | "right"; explicitDs?: true } | undefined;
    let foldedEsTest: MirMemOperand | undefined;
    if (!preservesLegacyLirEncoding(lir) && block.term.kind === "branch-cmp" &&
        ((block.term.compareNodeId !== undefined && hints.peek("select", block.term.compareNodeId, "flags") === "reuse") ||
         (block.term.controlNodeId !== undefined && hints.peek("select", block.term.controlNodeId, "flags") === "reuse"))) {
      // `flags=reuse` reuses the flags from the previous compare; skip any pure
      // single-use loads that exist solely to feed this branch's operands.
      const reuseRoots = new Set<number>();
      if (block.term.left.kind === "vreg") reuseRoots.add(block.term.left.id);
      if (block.term.right.kind === "vreg") reuseRoots.add(block.term.right.id);
      for (let k = block.insts.length - 1; k >= 0 && reuseRoots.size > 0; k--) {
        const cand = block.insts[k];
        if ((cand.kind === "load-far" || cand.kind === "load-global" || cand.kind === "load-ind" ||
             (cand.kind === "intrinsic" && (cand.name === "dos_es_load8" || cand.name === "dos_es_load16" ||
              cand.name === "dos_ss_load8" || cand.name === "dos_ss_load16")) ||
             cand.kind === "alu" || cand.kind === "extend") &&
            "dst" in cand && cand.dst?.kind === "vreg" && reuseRoots.has(cand.dst.id) &&
            uses.get(cand.dst.id) === 1 && !skipped.has(cand)) {
          skipped.add(cand);
          reuseRoots.delete(cand.dst.id);
          for (const u of instEffects(cand).uses) if (u.kind === "vreg") reuseRoots.add(u.id);
        }
      }
    }
    let foldedAllocBranch: { inst: Extract<LirInst, { kind: "intrinsic" }>; op: "==" | "!=" } | undefined;
    if (!preservesLegacyLirEncoding(lir) && block.term.kind === "branch-cmp" &&
        (block.term.op === "==" || block.term.op === "!=") &&
        block.term.right.kind === "imm" && block.term.right.value === 0) {
      const tailInst = block.insts.at(-1);
      const prevInst = block.insts.length >= 2 ? block.insts.at(-2) : undefined;
      let allocInst: Extract<LirInst, { kind: "intrinsic" }> | undefined;
      let skipMov: LirInst | undefined;
      if (tailInst?.kind === "intrinsic" && tailInst.name === "dos_alloc_paragraphs" &&
          tailInst.dst && sameValue(tailInst.dst, block.term.left) && !skipped.has(tailInst)) {
        allocInst = tailInst;
      } else if (tailInst?.kind === "mov" && !isAddrOfInst(tailInst) && !skipped.has(tailInst) &&
          prevInst?.kind === "intrinsic" && prevInst.name === "dos_alloc_paragraphs" &&
          prevInst.dst && sole(prevInst.dst, tailInst.src) && sameValue(tailInst.dst, block.term.left) &&
          same(value(tailInst.dst), reg("ax")) && !skipped.has(prevInst)) {
        allocInst = prevInst;
        skipMov = tailInst;
      }
      if (allocInst) {
        foldedAllocBranch = { inst: allocInst, op: block.term.op };
        skipped.add(allocInst);
        if (skipMov) skipped.add(skipMov);
      }
    }
    const farLoad = block.insts.at(-1);
    const isExplicitSegLoad = (inst: LirInst | undefined): inst is Extract<LirInst, { kind: "intrinsic" }> =>
      inst?.kind === "intrinsic" &&
      (inst.name === "dos_es_load8" || inst.name === "dos_es_load16" ||
       inst.name === "dos_ss_load8" || inst.name === "dos_ss_load16" ||
       inst.name === "dos_ds_load16");
    if (!preservesLegacyLirEncoding(lir) && (explicitEsObserved || explicitSsObserved) && block.term.kind === "branch-test" &&
        isExplicitSegLoad(farLoad) &&
        farLoad.dst && !skipped.has(farLoad) && !hasMemoryHint(farLoad) &&
        sole(farLoad.dst, block.term.left) && block.term.mask.kind === "imm") {
      const segName: "es" | "ss" = farLoad.name.startsWith("dos_ss_") ? "ss" : "es";
      let mem = explicitEsMem.get(farLoad);
      if (!mem && !special.has(farLoad)) {
        const baseOp = value(farLoad.args[0]);
        if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
          mem = { kind: "mem", width: farLoad.name.endsWith("8") ? 1 : 2, seg: segName, base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
        } else if (baseOp.kind === "imm") {
          mem = { kind: "mem", width: farLoad.name.endsWith("8") ? 1 : 2, seg: segName, disp: baseOp.value & 65535 };
        }
      }
      if (mem) {
        foldedEsTest = mem;
        special.delete(farLoad);
        skipped.add(farLoad);
      }
    }
    if (!preservesLegacyLirEncoding(lir) && (explicitEsObserved || explicitSsObserved || farLoad?.name === "dos_ds_load16") && block.term.kind === "branch-cmp" &&
        isExplicitSegLoad(farLoad) &&
        farLoad.dst && !skipped.has(farLoad) && !hasMemoryHint(farLoad)) {
      const segName: "es" | "ss" | undefined = farLoad.name.startsWith("dos_ss_") ? "ss" : farLoad.name.startsWith("dos_es_") ? "es" : undefined;
      const side = sole(farLoad.dst, block.term.left) ? "left" : sole(farLoad.dst, block.term.right) ? "right" : undefined;
      if (side) {
        const other = side === "left" ? block.term.right : block.term.left;
        const cmpForm = formFor(block.term.compareNodeId, block.term.controlNodeId);
        let mem = explicitEsMem.get(farLoad);
        if (!mem && !special.has(farLoad)) {
          const baseOp = value(farLoad.args[0]);
          if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
            mem = { kind: "mem", width: farLoad.name.endsWith("8") ? 1 : 2, ...(segName ? { seg: segName } : {}), base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
          } else if (baseOp.kind === "imm") {
            mem = { kind: "mem", width: farLoad.name.endsWith("8") ? 1 : 2, ...(segName ? { seg: segName } : {}), disp: baseOp.value & 65535 };
          }
        }
        const immOk = other.kind === "imm" && (farLoad.name.endsWith("16") ||
          (other.value >= (farLoad.dst.signed ? -128 : 0) && other.value <= (farLoad.dst.signed ? 127 : 255)));
        const planned = plannedBranchLoad?.load === farLoad;
        const stagedOffset = esCompareOffsets.get(farLoad);
        const offset = planned && !mem && !special.has(farLoad) ? stagedOffset?.offset ?? value(farLoad.args[0]) : undefined;
        if (offset) mem = { kind: "mem", width: 2, seg: "es", disp: stagedOffset?.disp ?? 0 };
        if (mem && (immOk || isRegister(value(other)) || planned) &&
            (!cmpForm || ["cmp-zero", "imm8", "imm16", "dir-rm"].includes(cmpForm)) &&
            !(cmpForm && side === "right") &&
            !(cmpForm === "dir-rm" && (other.kind === "imm" || !isRegister(value(other))))) {
          foldedEsCompare = { mem, offset, side, ...(segName === undefined ? { explicitDs: true as const } : {}) };
          special.delete(farLoad);
          skipped.add(farLoad);
        }
      }
    }
    let foldedFarTest: { load: Extract<LirInst, { kind: "load-far" }>; side: "left" | "right" } | undefined;
    if (!preservesLegacyLirEncoding(lir) && block.term.kind === "branch-test" &&
        farLoad?.kind === "load-far" && !hasMemoryHint(farLoad) &&
        !skipped.has(farLoad) && !special.has(farLoad)) {
      const side = sole(farLoad.dst, block.term.left) ? "left" : sole(farLoad.dst, block.term.mask) ? "right" : undefined;
      if (side) {
        const other = side === "left" ? block.term.mask : block.term.left;
        const immOk = other.kind === "imm" && (farLoad.width === 2 || (other.value >= 0 && other.value <= 255));
        if (immOk || isRegister(value(other))) {
          foldedFarTest = { load: farLoad, side };
          skipped.add(farLoad);
        }
      }
    }
    if (block.term.kind === "branch-cmp" && farLoad?.kind === "load-far" && !hasMemoryHint(farLoad)) {
      const cmpForm = formFor(block.term.compareNodeId, block.term.controlNodeId);
      if (farLoad.width === 1 && !skipped.has(farLoad) && (!special.has(farLoad) || explicitFarPairs.has(farLoad)) &&
          sole(farLoad.dst, block.term.left) && block.term.right.kind === "imm" &&
          ((block.term.right.value === 0 && cmpForm === "cmp-zero") ||
           (!preservesLegacyLirEncoding(lir) && block.term.right.value !== 0 && !cmpForm &&
            block.term.right.value >= (farLoad.dst.signed ? -128 : 0) &&
            block.term.right.value <= (farLoad.dst.signed ? 127 : 255)))) {
        foldedFarCompare = { load: farLoad, side: "left" };
        skipped.add(farLoad);
      } else if (!preservesLegacyLirEncoding(lir) && farLoad.width === 2 && !skipped.has(farLoad) &&
          (!special.has(farLoad) || explicitFarPairs.has(farLoad))) {
        const side = sole(farLoad.dst, block.term.left) ? "left" : sole(farLoad.dst, block.term.right) ? "right" : undefined;
        if (side) {
          const other = side === "left" ? block.term.right : block.term.left;
          const cmpForm = formFor(block.term.compareNodeId, block.term.controlNodeId);
          if ((other.kind === "imm" || isRegister(value(other)) || plannedBranchLoad?.load === farLoad) && (!cmpForm || cmpForm === "dir-rm") &&
              !(cmpForm && side === "right") &&
              !(cmpForm === "dir-rm" && (other.kind === "imm" || !isRegister(value(other))))) {
            foldedFarCompare = { load: farLoad, side };
            skipped.add(farLoad);
          }
        }
      }
    }
    const foldedByteTerm = new Map<LirVal, MirOperand>();
    if (block.term.kind === "branch-cmp" && block.term.right.kind === "imm" &&
        block.term.right.value === 0 && ["<", "<=", ">", ">=", "==", "!="].includes(block.term.op)) {
      const ext = block.insts.at(-1), form = formFor(block.term.compareNodeId, block.term.controlNodeId);
      const isSignedSext = block.term.signed && ext?.kind === "extend" && ext.mode === "sext";
      const isEqZext = !preservesLegacyLirEncoding(lir) && (block.term.op === "==" || block.term.op === "!=") &&
        ext?.kind === "extend" && ext.mode === "zext";
      if ((isSignedSext || isEqZext) && ext.src.width === 1 && ext.dst.width === 2 &&
          sole(ext.dst, block.term.left) && !hasMemoryHint(ext) && (form === "or" || form === "test") &&
          value(ext.src).kind === "reg8") {
        // Sign/zero extension does not change the signed/equality ordering relative to
        // zero. Test the byte directly, without first constructing AX.
        foldedByteTerm.set(block.term.left, value(ext.src));
        skipped.add(ext);
      }
    }
    if (block.term.kind === "branch-test" || block.term.kind === "branch-cmp" && !preservesLegacyLirEncoding(lir)) {
      const term = block.term;
      const trunc = block.insts.at(-1);
      if (trunc?.kind === "extend" && trunc.mode === "trunc" && !skipped.has(trunc) && !special.has(trunc) && !hasMemoryHint(trunc)) {
        const source = value(trunc.src);
        const right = term.kind === "branch-test" ? term.mask : term.right;
        const operand = sole(trunc.dst, term.left) ? term.left : sole(trunc.dst, right) ? right : undefined;
        const form = formFor(term.compareNodeId, term.controlNodeId);
        const registerForm = term.kind === "branch-cmp" &&
          (form === "dir-r" || form === "or" || form === "test" || form === "dir-rm" && operand === right);
        if (operand && !registerForm && source.kind === "mem" && source.base === "bp" && trunc.dst.width === 1) {
          foldedByteTerm.set(operand, { ...source, width: 1 });
          skipped.add(trunc);
        }
      }
    }
    for (const fold of foldsByBlock.get(id) ?? []) {
      if (fold.kind === "far-alu") {
        const { load, alu, side } = fold;
        const dst = value(alu.dst), other = value(side === "left" ? alu.right : alu.left);
        if (skipped.has(load) || skipped.has(alu) || special.has(alu) ||
            (special.has(load) && !explicitFarPairs.has(load)) ||
            hasMemoryHint(load) || hasMemoryHint(alu) ||
            dst.kind !== "reg16" || other.kind !== "reg16" ||
            // DS scopes cannot borrow DS for an arbitrary folded consumer.
            [load.hintNodeId, load.origin.nodeId].some(n => n !== undefined && hints.peek("select", n, "seg") === "ds")) continue;
        const pair = explicitFarPairs.get(load);
        const off = pair?.off ?? value(load.off), seg = pair?.seg ?? value(load.seg);
        const inputs = [other, dst];
        const baseAllowed = (base: MirOperand) => base.kind === "reg16" &&
          BASE_REGS.some(r => r === base.reg) && !inputs.some(op => overlaps(base, op));
        // Retain the ordinary load when the ALU operands leave no legal
        // effective-address register for the far access.
        if (!(baseAllowed(off) || pair && baseAllowed(value(load.off)) ||
              BASE_REGS.some(r => ![off, seg, ...inputs].some(op => overlaps(reg(r), op))))) continue;
        skipped.add(load);
        special.set(alu, () => {
          selectFar(load, mem => selectAlu(alu, undefined, { left: other, right: mem }), pair, inputs);
        });
        continue;
      }
      const rmwOwnHint = fold.kind === "rmw" && !preservesLegacyLirEncoding(lir) &&
        ["inc", "dec"].includes(formFor(fold.alu.hintNodeId, fold.alu.origin.nodeId) ?? "");
      if ((!rmwOwnHint && hasMemoryHint(fold.load)) || skipped.has(fold.load) || special.has(fold.load)) continue;
      if (fold.kind === "compare" && block.term.kind === "branch-cmp") {
        const other = fold.side === "left" ? block.term.right : block.term.left;
        if (fold.load.dst.kind === "vreg" && uses.get(fold.load.dst.id) === 2) {
          const nextBlockId = selectionOrder[index + 1];
          const termBr = hints.listForNode(block.term.controlNodeId ?? 0).find(h => h.key === "branch")?.value;
          if (nextBlockId !== block.term.falseTarget ||
              (predecessors.get(block.term.falseTarget)?.length ?? 0) !== 1 ||
              (preservesLegacyLirEncoding(lir) && termBr === "near") || value(other).kind === "mem") continue;
        }
        if (other.kind !== "imm" && !isRegister(value(other)) && fold.load.kind !== "load-global") continue;
        if (fold.load.kind === "load-ind" &&
            (fold.load.width !== 1 && (preservesLegacyLirEncoding(lir) || !(directMem(fold.load) || indexedAdds.has(fold.load))) ||
            fold.load.width === 1 && (other.kind === "imm"
              ? (other.value < (fold.load.dst.signed ? -128 : 0) || other.value > (fold.load.dst.signed ? 127 : 255))
              : !isRegister(value(other))))) continue;
        const form = formFor(block.term.compareNodeId, block.term.controlNodeId);
        if (form && !["cmp-zero", "imm8", "imm16", "dir-rm", "share-tail"].includes(form)) continue;
        if (form && fold.side === "right") continue;
        const zeroHighCmp = !preservesLegacyLirEncoding(lir) && form === "dir-rm" &&
          fold.load.width === 1 && other.kind === "imm" && other.value === 0;
        if (form === "dir-rm" && !zeroHighCmp && (other.kind === "imm" || !isRegister(value(other)))) continue;
        if (fold.load.kind === "load-ind") {
          const idxAdd = indexedAdds.get(fold.load);
          if (idxAdd) {
            const arr = isStackArrayVal(idxAdd.left) ? idxAdd.left : isStackArrayVal(idxAdd.right) ? idxAdd.right : undefined;
            if (arr) {
              if (skipped.has(idxAdd) || hasMemoryHint(idxAdd) || (idxAdd.dst.kind === "vreg" && uses.get(idxAdd.dst.id) !== 1)) continue;
              const slot = value(arr);
              const offset = value(arr === idxAdd.left ? idxAdd.right : idxAdd.left);
              if (slot.kind !== "mem" || slot.base !== "bp" || slot.index ||
                  offset.kind !== "reg16" || (offset.reg !== "si" && offset.reg !== "di")) continue;
              skipped.add(idxAdd);
              indexed.set(fold.load, { kind: "mem", width: fold.load.width, base: "bp", index: offset.reg,
                disp: slot.disp + fold.load.disp });
            } else if (!preservesLegacyLirEncoding(lir) && !skipped.has(idxAdd) && !hasMemoryHint(idxAdd) &&
                (idxAdd.dst.kind !== "vreg" || uses.get(idxAdd.dst.id) === 1)) {
              const ea = effectiveAddress(value(idxAdd.left), value(idxAdd.right));
              if (ea && ea.base === "bx" && ea.index) {
                const mem: MirMemOperand = { ...ea, width: fold.load.width, disp: fold.load.disp };
                if (!validateMirEffectiveAddress(mem)) {
                  skipped.add(idxAdd);
                  indexed.set(fold.load, mem);
                }
              }
            }
          }
        }
        skipped.add(fold.load);
        foldedCompare = { side: fold.side, load: fold.load };
      } else if (fold.kind === "test" && block.term.kind === "branch-test") {
        const other = fold.side === "left" ? block.term.mask : block.term.left;
        if (other.kind !== "imm" && !isRegister(value(other))) continue;
        if (fold.load.kind === "load-ind") {
          const idxAdd = indexedAdds.get(fold.load);
          if (idxAdd) {
            const arr = isStackArrayVal(idxAdd.left) ? idxAdd.left : isStackArrayVal(idxAdd.right) ? idxAdd.right : undefined;
            if (arr) {
              if (skipped.has(idxAdd) || hasMemoryHint(idxAdd) || (idxAdd.dst.kind === "vreg" && uses.get(idxAdd.dst.id) !== 1)) continue;
              const slot = value(arr);
              const offset = value(arr === idxAdd.left ? idxAdd.right : idxAdd.left);
              if (slot.kind !== "mem" || slot.base !== "bp" || slot.index ||
                  offset.kind !== "reg16" || (offset.reg !== "si" && offset.reg !== "di")) continue;
              skipped.add(idxAdd);
              indexed.set(fold.load, { kind: "mem", width: fold.load.width, base: "bp", index: offset.reg,
                disp: slot.disp + fold.load.disp });
            } else if (!preservesLegacyLirEncoding(lir) && !skipped.has(idxAdd) && !hasMemoryHint(idxAdd) &&
                (idxAdd.dst.kind !== "vreg" || uses.get(idxAdd.dst.id) === 1)) {
              const ea = effectiveAddress(value(idxAdd.left), value(idxAdd.right));
              if (ea && ea.base === "bx" && ea.index) {
                const mem: MirMemOperand = { ...ea, width: fold.load.width, disp: fold.load.disp };
                if (!validateMirEffectiveAddress(mem)) {
                  skipped.add(idxAdd);
                  indexed.set(fold.load, mem);
                }
              }
            }
          }
        }
        skipped.add(fold.load);
        foldedCompare = { side: fold.side, load: fold.load };
      } else if (fold.kind === "rmw") {
        if ((!rmwOwnHint && hasMemoryHint(fold.store)) || special.has(fold.store)) continue;
        const form = formFor(fold.alu.hintNodeId, fold.alu.origin.nodeId);
        if (form && (!["inc", "dec", "add", "sub", "imm8", "imm16"].includes(form) ||
            fold.rhs !== fold.alu.right)) continue;
        if (fold.load.kind === "load-ind") {
          const idxAdd = indexedAdds.get(fold.load);
          const arr = idxAdd ? (isStackArrayVal(idxAdd.left) ? idxAdd.left : isStackArrayVal(idxAdd.right) ? idxAdd.right : undefined) : undefined;
          if (idxAdd && arr) {
            if (skipped.has(idxAdd) || hasMemoryHint(idxAdd)) continue;
            const slot = value(arr);
            const offset = value(arr === idxAdd.left ? idxAdd.right : idxAdd.left);
            if (slot.kind !== "mem" || slot.base !== "bp" || slot.index) continue;
            skipped.add(idxAdd);
            skipped.add(fold.load);
            skipped.add(fold.store);
            const loadDisp = fold.load.disp;
            const rhsOp = value(fold.rhs);
            if (offset.kind === "reg16" && (offset.reg === "si" || offset.reg === "di")) {
              indexed.set(fold.load, { kind: "mem", width: fold.load.width, base: "bp", index: offset.reg,
                disp: slot.disp + loadDisp });
              foldedAlu.set(fold.alu, { load: fold.load, rhs: rhsOp, rmw: true });
            } else {
              special.set(fold.alu, () => {
                takePad(...[fold.alu.hintNodeId, fold.alu.origin.nodeId].filter(n => n !== undefined && !termPadNodes.has(n)));
                const dead = new Set(operandLanes(value(fold.alu.dst)));
                if (isRegister(value(fold.alu.dst))) live = new Set([...live].filter(lane => !dead.has(lane)));
                scratch(2, [offset, rhsOp], tmp => {
                  move(tmp, offset);
                  const mem: MirMemOperand = { kind: "mem", width: fold.load.width, base: "bp",
                    index: tmp.reg as "si" | "di", disp: slot.disp + loadDisp };
                  selectAlu(fold.alu, takeForm(fold.alu.hintNodeId, fold.alu.origin.nodeId),
                    { dst: mem, left: mem, right: rhsOp });
                }, ["si", "di"]);
              });
            }
            continue;
          }
          if (!preservesLegacyLirEncoding(lir) && idxAdd && !arr && !skipped.has(idxAdd) && !hasMemoryHint(idxAdd)) {
            const ea = effectiveAddress(value(idxAdd.left), value(idxAdd.right));
            if (ea && ea.base === "bx" && ea.index) {
              const mem: MirMemOperand = { ...ea, width: fold.load.width, disp: fold.load.disp };
              if (!validateMirEffectiveAddress(mem)) {
                skipped.add(idxAdd);
                indexed.set(fold.load, mem);
              }
            }
          }
        }
        skipped.add(fold.load);
        skipped.add(fold.store);
        foldedAlu.set(fold.alu, { load: fold.load, rhs: value(fold.rhs), rmw: true });
      } else if (fold.kind === "rmw-shift") {
        // `shl/shr/sar word [mem], imm` for a word read, shifted by a
        // constant and stored back to the same global or indexed element.
        const { load, shift, store } = fold;
        if (hasMemoryHint(store) || hasMemoryHint(shift) || special.has(store) ||
            skipped.has(shift) || special.has(shift) || skipped.has(store)) continue;
        let mem: MirMemOperand | undefined;
        const idxAdd = load.kind === "load-ind" ? indexedAdds.get(load) : undefined;
        if (idxAdd) {
          if (skipped.has(idxAdd) || special.has(idxAdd) || hasMemoryHint(idxAdd) ||
              idxAdd.dst.kind === "vreg" && uses.get(idxAdd.dst.id) !== 2) continue;
          const arr = isStackArrayVal(idxAdd.left) ? idxAdd.left : isStackArrayVal(idxAdd.right) ? idxAdd.right : undefined;
          if (arr) {
            const slot = value(arr);
            const offset = value(arr === idxAdd.left ? idxAdd.right : idxAdd.left);
            if (slot.kind === "mem" && slot.base === "bp" && !slot.index &&
                offset.kind === "reg16" && (offset.reg === "si" || offset.reg === "di"))
              mem = { kind: "mem", width: 2, base: "bp", index: offset.reg, disp: slot.disp + load.disp };
          } else {
            const ea = effectiveAddress(value(idxAdd.left), value(idxAdd.right));
            if (ea && ea.base === "bx" && ea.index) mem = { ...ea, width: 2, disp: load.disp };
          }
          if (!mem || validateMirEffectiveAddress(mem)) continue;
          skipped.add(idxAdd);
        } else {
          mem = directMem(load);
          if (!mem) continue;
        }
        const target = mem;
        const count = value(shift.count);
        skipped.add(load);
        skipped.add(store);
        special.set(shift, () => {
          takePad(...[shift.hintNodeId, shift.origin.nodeId].filter(n => n !== undefined && !termPadNodes.has(n)));
          emit(shift.op, [target, count]);
        });
      } else if (fold.kind === "alu") {
        if (hasMemoryHint(fold.alu) || !isRegister(value(fold.alu.dst))) continue;
        const other = value(fold.side === "left" ? fold.alu.right : fold.alu.left);
        // `frame_var - global` loads the frame word into the result register
        // and subtracts the global directly from memory.
        const frameMinusGlobal = !preservesLegacyLirEncoding(lir) && fold.load.kind === "load-global" &&
          fold.alu.op === "-" && fold.side === "right" && fold.load.width === 2 && !isStackArrayVal(fold.alu.left) &&
          other.kind === "mem" && other.base === "bp" && !other.index && other.width === 2;
        if (!isRegister(other) && !frameMinusGlobal || fold.alu.op === "-" && fold.side === "left") continue;
        if (fold.load.kind === "load-ind") {
          const idxAdd = indexedAdds.get(fold.load);
          const arr = idxAdd ? (isStackArrayVal(idxAdd.left) ? idxAdd.left : isStackArrayVal(idxAdd.right) ? idxAdd.right : undefined) : undefined;
          if (idxAdd && arr && !skipped.has(idxAdd) && !hasMemoryHint(idxAdd)) {
            const slot = value(arr);
            const offsetVal = arr === idxAdd.left ? idxAdd.right : idxAdd.left;
            if (slot.kind === "mem" && slot.base === "bp" && !slot.index && offsetVal.kind === "imm") {
              const disp = ((slot.disp + offsetVal.value + fold.load.disp) << 16) >> 16;
              const mem: MirMemOperand = { kind: "mem", width: fold.load.width, base: "bp", disp };
              if (!validateMirEffectiveAddress(mem) && !overlaps(value(fold.alu.dst), mem)) {
                skipped.add(idxAdd);
                indexed.set(fold.load, mem);
                skipped.add(fold.load);
                foldedAlu.set(fold.alu, { load: fold.load, rhs: other, rmw: false });
                continue;
              }
            }
          }
          if (!preservesLegacyLirEncoding(lir) && idxAdd && !arr && !skipped.has(idxAdd) && !hasMemoryHint(idxAdd)) {
            const leftOp = value(idxAdd.left), rightOp = value(idxAdd.right);
            const bx = leftOp.kind === "reg16" && leftOp.reg === "bx" ? leftOp : rightOp.kind === "reg16" && rightOp.reg === "bx" ? rightOp : undefined;
            const idxOp = bx === leftOp ? rightOp : bx === rightOp ? leftOp : undefined;
            if (bx && idxOp?.kind === "reg16" && (idxOp.reg === "si" || idxOp.reg === "di")) {
              const mem: MirMemOperand = { kind: "mem", width: fold.load.width, base: "bx", index: idxOp.reg, disp: fold.load.disp };
              if (!validateMirEffectiveAddress(mem) && !overlaps(value(fold.alu.dst), mem)) {
                skipped.add(idxAdd);
                indexed.set(fold.load, mem);
                skipped.add(fold.load);
                foldedAlu.set(fold.alu, { load: fold.load, rhs: other, rmw: false });
                continue;
              }
            }
          }
          // Only fuse a natively addressable RHS, with a base still intact
          // after setting up the ALU accumulator. Otherwise an extra scratch
          // may cost more bytes than the original load.
          const mem = directMem(fold.load);
          if (!mem || overlaps(value(fold.alu.dst), mem)) continue;
        }
        skipped.add(fold.load);
        foldedAlu.set(fold.alu, { load: fold.load, rhs: other, rmw: false });
      }
    }
    const sharedIndexedAdds = new Set<LirInst>();
    for (const access of block.insts) {
      const add = indexedAdds.get(access);
      if (!add || (access.kind !== "load-ind" && access.kind !== "store-ind") ||
          skipped.has(access) || (skipped.has(add) && !sharedIndexedAdds.has(add)) || foldedAlu.has(add) ||
          hasMemoryHint(add) || hasMemoryHint(access)) continue;
      // A local array variable denotes its address, not the word at its
      // first element. Fold a single-use indexed access into BP+SI/DI so
      // the effective address is in SS even when DS differs from SS.
      const array = isStackArrayVal(add.left) ? add.left : isStackArrayVal(add.right) ? add.right : undefined;
      if (array) {
        const slot = value(array);
        const offsetVal = array === add.left ? add.right : add.left;
        if (slot.kind !== "mem" || slot.base !== "bp" || slot.index) continue;
        if (offsetVal.kind === "imm") {
          const disp = ((slot.disp + offsetVal.value + access.disp) << 16) >> 16;
          const mem: MirMemOperand = { kind: "mem", width: access.width, base: "bp", disp };
          if (!validateMirEffectiveAddress(mem)) {
            skipped.add(add);
            sharedIndexedAdds.add(add);
            indexed.set(access, mem);
          }
          continue;
        }
        const offset = value(offsetVal);
        const data = value(access.kind === "load-ind" ? access.dst : access.src);
        if (add.dst.kind === "vreg" && (uses.get(add.dst.id) ?? 0) > 1 && !sharedIndexedAdds.has(add)) {
          const users = block.insts.filter(x => indexedAdds.get(x) === add);
          if (users.length !== uses.get(add.dst.id) ||
              users.some((u, ui) => ui < users.length - 1 && u.kind === "load-ind" && overlaps(value(u.dst), offset))) {
            continue;
          }
        }
        skipped.add(add);
        sharedIndexedAdds.add(add);
        special.set(access, () => {
          const useIndex = (index: "si" | "di") => {
            const mem: MirMemOperand = { kind: "mem", width: access.width, base: "bp", index,
              disp: slot.disp + access.disp };
            if (access.kind === "load-ind") move(data, mem);
            else move(mem, data);
          };
          if (offset.kind === "reg16" && (offset.reg === "si" || offset.reg === "di")) useIndex(offset.reg);
          else scratch(2, [offset, data], tmp => {
            move(tmp, offset);
            useIndex(tmp.reg as "si" | "di");
          }, ["si", "di"]);
        });
        continue;
      }
      if (!preservesLegacyLirEncoding(lir) && ((add.left.kind === "imm") !== (add.right.kind === "imm"))) {
        const immSide = add.left.kind === "imm" ? add.left : (add.right as Extract<LirVal, { kind: "imm" }>);
        const baseVal = add.left.kind === "imm" ? add.right : add.left;
        const baseOp = value(baseVal);
        if (baseOp.kind === "reg16" && (baseOp.reg === "bx" || baseOp.reg === "si" || baseOp.reg === "di")) {
          const disp = ((immSide.value + access.disp) << 16) >> 16;
          const mem: MirMemOperand = { kind: "mem", width: access.width, base: baseOp.reg, disp };
          if (!validateMirEffectiveAddress(mem)) {
            skipped.add(add);
            indexed.set(access, mem);
          }
        }
        continue;
      }
      const ea = effectiveAddress(value(add.left), value(add.right));
      if (!ea || ea.base !== "bx" || !ea.index) continue;
      const mem = { ...ea, width: access.width, disp: access.disp };
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(add);
      indexed.set(access, mem);
    }
    // Fold `[load-byte?, zext, alu("&", imm 0..255, form=imm16)]` directly into
    // `mov low, src; and dst, imm` (omitting dead `sub high, high` since the 16-bit
    // immediate mask clears the high byte; verifyMir proves high-lane definedness).
    // Must run BEFORE `[load-byte, zext]` so `ext` is not marked `special` first.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [ext, al] = block.insts.slice(i, i + 2);
      const inSlice = rtlSliceInsts.has(ext) && rtlSliceInsts.has(al);
      const busy = (x: LirInst) => inSlice
        ? (!rtlSliceInsts.has(x) || sliceFolded.has(x) || special.has(x))
        : (skipped.has(x) || special.has(x));
      if (ext.kind !== "extend" || ext.mode !== "zext" || ext.src.width !== 1 || ext.dst.width !== 2 ||
          al.kind !== "alu" || al.op !== "&" || al.dst.width !== 2 ||
          busy(ext) || busy(al) || hasMemoryHint(ext)) continue;
      const andForm = formFor(al.hintNodeId, al.origin.nodeId);
      if (andForm !== "imm16" && andForm !== "imm8") continue;
      const mask = sole(ext.dst, al.left) ? al.right : sole(ext.dst, al.right) ? al.left : undefined;
      const dst = value(al.dst);
      if (!mask || mask.kind !== "imm" || mask.value < 0 || mask.value > (andForm === "imm8" ? 127 : 255) ||
          dst.kind !== "reg16" || !REG16_LOW8[dst.reg]) continue;
      const prev = i > 0 ? block.insts[i - 1] : undefined;
      const loadMem = prev && (prev.kind === "load-ind" || prev.kind === "load-global") &&
        !prev.volatile && prev.width === 1 && sole(prev.dst, ext.src) &&
        !busy(prev) && !hasMemoryHint(prev)
        ? (indexed.get(prev) ?? directMem(prev)) : undefined;
      const srcOp = loadMem ?? value(ext.src);
      if (loadMem && prev) { skipped.add(prev); sliceFolded.add(prev); }
      skipped.add(ext); sliceFolded.add(ext);
      special.set(al, () => {
        takePad(al.origin.nodeId);
        const taken = takeForm(al.hintNodeId, al.origin.nodeId);
        move(reg(REG16_LOW8[dst.reg]!), srcOp);
        emit("and", [dst, imm(mask.value)], taken?.value === "imm8" ? { immWidth: 1 } : dst.reg === "ax" ? undefined : { immWidth: 2 });
      });
    }
    // Explicit unsigned-byte widening can consume a single-use adjacent
    // byte load in the allocated word's own low lane. This matters for a
    // pinned CX/DX/BX result, where otherwise AL is loaded and copied.
    // Give existing indexed-address folds precedence: a different temporary
    // load register is not worth rematerializing the whole effective address.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, ext] = block.insts.slice(i, i + 2);
      const inSlice = rtlSliceInsts.has(load) && rtlSliceInsts.has(ext);
      const busy = (x: LirInst) => inSlice
        ? (!rtlSliceInsts.has(x) || sliceFolded.has(x) || special.has(x))
        : (skipped.has(x) || special.has(x));
      if ((load.kind !== "load-ind" && load.kind !== "load-global") || load.volatile || load.width !== 1 ||
          ext.kind !== "extend" || ext.mode !== "zext" || !sole(load.dst, ext.src) ||
          hasMemoryHint(load) ||
          busy(load) || busy(ext)) continue;
      if (inSlice && !(block.insts[i + 2]?.kind === "mul" && sole(ext.dst, (block.insts[i + 2] as Extract<LirInst, { kind: "mul" }>).left))) continue;
      const extForm = formFor(ext.origin.nodeId, ext.hintNodeId);
      if (extForm && extForm !== "sub-zero" && extForm !== "reuse-zero") continue;
      const dst = value(ext.dst), mem = indexed.get(load) ?? directMem(load);
      if (dst.kind !== "reg16" || !REG16_LOW8[dst.reg] || !mem ||
          same(value(load.dst), reg(REG16_LOW8[dst.reg]!))) continue;
      skipped.add(load); sliceFolded.add(load);
      special.set(ext, () => {
        takePad(ext.origin.nodeId);
        const taken = takeForm(ext.origin.nodeId, ext.hintNodeId);
        const low = REG16_LOW8[dst.reg]!, high = reg((low[0] + "h") as Reg8);
        move(reg(low), mem);
        emit("sub", [high,high], {dir:"r"});
        if (taken?.value === "reuse-zero") forcedZeroHighElide.set(insts.at(-1)!, taken);
        else if (!taken) elidableZextHighZeros.add(insts.at(-1)!);
      });
    }
    // Fold `[extend(trunc, 2->1, src=reg16 with low8), store-ind(width=1)]`
    // directly into `mov byte [mem], low8(src)` without a redundant temp reg move.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [ext, st] = block.insts.slice(i, i + 2);
      if (ext.kind !== "extend" || ext.mode !== "trunc" || ext.src.width !== 2 || ext.dst.width !== 1 ||
          st.kind !== "store-ind" || st.volatile || st.width !== 1 || !sole(ext.dst, st.src) ||
          [ext, st].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const srcOp = value(ext.src);
      const mem = indexed.get(st) ?? directMem(st);
      if (srcOp.kind !== "reg16" || !REG16_LOW8[srcOp.reg] || !mem) continue;
      skipped.add(ext);
      special.set(st, () => move(mem, reg(REG16_LOW8[srcOp.reg]!)));
    }
    // Fold `[load-byte, zext, mov(reg16, zext.dst)]` directly into the target
    // word register's low/high halves (e.g. `mov cl, [bx+2]; sub.r ch, ch` or
    // `mov bl, [bx+disp]; sub.r bh, bh`), avoiding a temporary AX/DX copy.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [load, ext, mv] = block.insts.slice(i, i + 3);
      if ((load.kind !== "load-ind" && load.kind !== "load-global") || load.volatile || load.width !== 1 ||
          ext.kind !== "extend" || ext.mode !== "zext" || !sole(load.dst, ext.src) ||
          mv.kind !== "mov" || mv.dst.width !== 2 || !sole(ext.dst, mv.src) ||
          [load, ext, mv].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const dst = value(mv.dst), mem = indexed.get(load) ?? directMem(load);
      if (dst.kind !== "reg16" || !REG16_LOW8[dst.reg] || !mem) continue;
      skipped.add(load); skipped.add(ext);
      special.set(mv, () => {
        const low = REG16_LOW8[dst.reg]!, high = reg((low[0] + "h") as Reg8);
        move(reg(low), mem);
        emit(defaultRegDir === "r" ? "sub" : "xor", [high, high]);
        elidableZextHighZeros.add(insts.at(-1)!);
      });
    }
    // Fold `[alu(+)?, load-byte(!volatile), mul(1x1->2, other=imm)]` directly into
    // `mov al, imm; mul/imul byte [mem]` (6 B vs 7 B, saves a scratch register).
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      const inSlice = rtlSliceInsts.has(load) && rtlSliceInsts.has(mul);
      const busy = (x: LirInst) => inSlice
        ? (!rtlSliceInsts.has(x) || sliceFolded.has(x) || special.has(x))
        : (skipped.has(x) || special.has(x));
      if ((load.kind !== "load-ind" && load.kind !== "load-global") || load.volatile || load.width !== 1 ||
          mul.kind !== "mul" || mul.left.width !== 1 || mul.right.width !== 1 || mul.dst.width !== 2 ||
          busy(load) || busy(mul) || hasMemoryHint(load) || hasMemoryHint(mul)) continue;
      const otherVal = sole(load.dst, mul.right) ? mul.left
        : sole(load.dst, mul.left) ? mul.right : undefined;
      if (!otherVal || otherVal.kind !== "imm") continue;
      let mem = indexed.get(load);
      let foldedAdd: LirInst | undefined;
      if (!mem && load.kind === "load-ind" && i > 0) {
        const prev = block.insts[i - 1];
        if (prev.kind === "alu" && prev.op === "+" && prev.dst.width === 2 &&
            ((prev.left.kind === "imm") !== (prev.right.kind === "imm")) &&
            sole(prev.dst, load.addr) && !busy(prev) && !hasMemoryHint(prev)) {
          const immSide = prev.left.kind === "imm" ? prev.left : (prev.right as Extract<LirVal, { kind: "imm" }>);
          const baseOp = value(prev.left.kind === "imm" ? prev.right : prev.left);
          if (baseOp.kind === "reg16" && (baseOp.reg === "bx" || baseOp.reg === "si" || baseOp.reg === "di")) {
            const candMem: MirMemOperand = { kind: "mem", width: 1, base: baseOp.reg, disp: ((immSide.value + load.disp) << 16) >> 16 };
            if (!validateMirEffectiveAddress(candMem)) { mem = candMem; foldedAdd = prev; }
          }
        }
      }
      if (!mem) mem = directMem(load);
      if (!mem) continue;
      if (foldedAdd) { skipped.add(foldedAdd); sliceFolded.add(foldedAdd); }
      skipped.add(load); sliceFolded.add(load);
      special.set(mul, () => {
        const dst = value(mul.dst);
        implicit(dst, reg("ax"), ["ax"], [mem!], () => {
          move(reg("al"), imm(otherVal.value));
          emit(mul.signed ? "imul" : "mul", [mem!]);
        });
      });
    }
    // Fold `[load-global(w=2, !volatile) | load-ind(w=2, !volatile), divmod(w=2)]`
    // directly into `cwd/xor dx,dx; idiv/div word [mem]` without staging the divisor in a register.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, dm] = block.insts.slice(i, i + 2);
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile || load.width !== 2 ||
          dm.kind !== "divmod" || dm.right.width !== 2 || !sole(load.dst, dm.right) ||
          [load, dm].some(x => skipped.has(x) || special.has(x)) || hasMemoryHint(load)) continue;
      const mem = load.kind === "load-global"
        ? ({ kind: "mem", width: 2, disp: load.address } as MirMemOperand)
        : (indexed.get(load) ?? directMem(load));
      if (!mem) continue;
      // Avoid clobbering base/index register of `mem` when `divmod` writes AX/DX.
      if (overlaps(reg("ax"), mem) || overlaps(reg("dx"), mem)) continue;
      skipped.add(load);
      special.set(dm, () => {
        takePad(dm.origin.nodeId);
        selectDivmod(dm, takeForm(undefined, dm.origin.nodeId), mem);
      });
    }
    // Fold `[load-global | load-ind | dos_es_load16 | load-far (width=2, !volatile), mul(width=2)]`:
    //  - If the other operand is an immediate and `dst` is reg16: 3-op `imul dst, word [mem], imm`
    //  - If the other operand is already in `ax`: 1-op `imul/mul word [mem]`
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      if (mul.kind !== "mul" || mul.dst.width !== 2 ||
          skipped.has(load) || skipped.has(mul) || special.has(mul) ||
          hasMemoryHint(load)) continue;
      const isDirectWordLoad =
        (load.kind === "load-global" && !load.volatile && load.width === 2 && !special.has(load)) ||
        (load.kind === "load-ind" && !load.volatile && load.width === 2 && !special.has(load)) ||
        (load.kind === "load-far" && load.width === 2 && (!special.has(load) || explicitFarPairs.has(load))) ||
        (load.kind === "intrinsic" && load.name === "dos_es_load16" && !!load.dst && (!special.has(load) || explicitEsMem.has(load)));
      if (!isDirectWordLoad) continue;
      const loadDst = load.kind === "intrinsic" ? load.dst! : load.dst;
      const otherVal = sole(loadDst, mul.right) ? mul.left
        : sole(loadDst, mul.left) ? mul.right : undefined;
      if (!otherVal) continue;
      const mulForm = formFor(mul.hintNodeId, mul.origin.nodeId);
      const dst = value(mul.dst), other = value(otherVal);
      const resolveMem = (): MirMemOperand | undefined => {
        if (load.kind === "load-global") return { kind: "mem", width: 2, disp: load.address };
        if (load.kind === "load-ind") return indexed.get(load) ?? directMem(load);
        if (load.kind === "intrinsic") {
          const m = explicitEsMem.get(load);
          if (m) return m;
          const b = value(load.args[0]);
          if (b.kind === "reg16" && BASE_REGS.includes(b.reg as typeof BASE_REGS[number])) {
            return { kind: "mem", width: 2, seg: "es", base: b.reg as "bx" | "si" | "di", disp: 0 };
          }
          return undefined;
        }
        return undefined;
      };
      if (load.kind === "load-far") {
        if (other.kind === "imm" && dst.kind === "reg16" && (!mulForm || mulForm === "imul")) {
          skipped.add(load);
          special.set(mul, () => {
            takePad(mul.hintNodeId, mul.origin.nodeId);
            takeForm(mul.hintNodeId, mul.origin.nodeId);
            selectFar(load, mem => emit("imul", [dst, mem, other]), explicitFarPairs.get(load), [dst]);
          });
          continue;
        }
        if (mulForm || !same(other, reg("ax"))) continue;
        skipped.add(load);
        special.set(mul, () => {
          takePad(mul.hintNodeId, mul.origin.nodeId);
          selectFar(load, mem => {
            implicit(dst, reg("ax"), ["ax", "dx"], [other, mem], () => {
              move(reg("ax"), other);
              emit(mul.signed ? "imul" : "mul", [mem]);
            });
          }, explicitFarPairs.get(load), [other, dst]);
        });
        continue;
      }
      const mem = resolveMem();
      if (!mem) continue;
      if (other.kind === "imm" && dst.kind === "reg16" && (!mulForm || mulForm === "imul")) {
        skipped.add(load);
        if (load.kind === "intrinsic") special.delete(load);
        special.set(mul, () => {
          takePad(mul.hintNodeId, mul.origin.nodeId);
          takeForm(mul.hintNodeId, mul.origin.nodeId);
          emit("imul", [dst, mem, other]);
        });
        continue;
      }
      if (mulForm || !same(other, reg("ax"))) continue;
      skipped.add(load);
      if (load.kind === "intrinsic") special.delete(load);
      special.set(mul, () => {
        takePad(mul.hintNodeId, mul.origin.nodeId);
        implicit(dst, reg("ax"), ["ax", "dx"], [other, mem], () => {
          move(reg("ax"), other);
          emit(mul.signed ? "imul" : "mul", [mem]);
        });
      });
    }
    // Fold `[load-global(width=2, !volatile), mul-wide(widening16=true)]` into
    // `mov ax, other; imul/mul word [addr]` directly without staging the global in BX.
    // An indexed (`[bx+disp]`, `[bp+si+disp]`, ...) right operand is
    // folded the same way, keeping the left operand's evaluation in AX.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      // F51c: the same fold applies when both sit inside one RTL call
      // argument slice (for example a long-divide numerator).
      const inSlice = rtlSliceInsts.has(load) && rtlSliceInsts.has(mul);
      const busy = (x: LirInst) => inSlice ? (sliceFolded.has(x) || special.has(x)) : (skipped.has(x) || special.has(x));
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile || load.width !== 2 ||
          mul.kind !== "mul-wide" || !mul.widening16 ||
          (inSlice ? busy(load) : skipped.has(load)) || busy(mul) ||
          hasMemoryHint(load) || hasMemoryHint(mul)) continue;
      const otherVal = sole(load.dst, mul.rightLo) ? mul.leftLo
        : load.kind === "load-global" && sole(load.dst, mul.leftLo) ? mul.rightLo : undefined;
      if (!otherVal) continue;
      let mem: MirMemOperand | undefined;
      if (load.kind === "load-global") {
        if (special.has(load)) continue;
        mem = { kind: "mem", width: 2, disp: load.address };
      } else if (special.has(load)) {
        // A single-use stack-array element whose byte offset is already
        // resident in SI/DI is addressed as `[bp+si/di+disp]`.
        const add = indexedAdds.get(load);
        const arr = add && (isStackArrayVal(add.left) ? add.left : isStackArrayVal(add.right) ? add.right : undefined);
        if (!add || !arr || add.dst.kind !== "vreg" || uses.get(add.dst.id) !== 1) continue;
        const slot = value(arr), offset = value(arr === add.left ? add.right : add.left);
        if (slot.kind !== "mem" || slot.base !== "bp" || slot.index ||
            offset.kind !== "reg16" || (offset.reg !== "si" && offset.reg !== "di")) continue;
        mem = { kind: "mem", width: 2, base: "bp", index: offset.reg, disp: slot.disp + load.disp };
        if (validateMirEffectiveAddress(mem)) continue;
        special.delete(load);
      } else mem = indexed.get(load) ?? directMem(load);
      // Plain `[bp-N]` elements stay with the deferred register-argument
      // multiply, which schedules both frame operands after the pushes.
      if (load.kind === "load-ind" && mem?.base === "bp" && !mem.index) continue;
      if (!mem || overlaps(reg("ax"), mem) || overlaps(reg("dx"), mem)) continue;
      skipped.add(load);
      if (inSlice) sliceFolded.add(load);
      special.set(mul, () => {
        const ax = reg("ax"), dx = reg("dx");
        const other = value(otherVal);
        const outputs = [wordCopy(value(mul.dstLo), ax), wordCopy(value(mul.dstHi), dx)];
        withClobbers(outputs, ["ax", "dx"], [other, mem!], () => {
          move(ax, other);
          emit(mul.signed ? "imul" : "mul", [mem]);
        });
      });
    }
    // Fold unsigned borrow-mask `[cmp-val("<" | ">="), unary("neg")]` directly
    // into `cmp left, right; [cmc;] sbb dst, dst` (Borland branchless -1/0 mask),
    // including:
    //  - 3-inst narrow mask `[cmp-val, unary("neg"), alu("&", 0xFF00|imm8)]` -> `sbb ax, ax; and al, imm8`
    //  - 3-inst 8-bit trunc `[cmp-val, unary("neg"), extend("trunc", 2->1)]` -> `sbb al, al`
    if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r") for (let i = 0; i + 1 < block.insts.length; i++) {
      const [cmp, un] = block.insts.slice(i, i + 2);
      const inSlice = rtlSliceInsts.has(cmp) && rtlSliceInsts.has(un);
      const busy = (x: LirInst) => inSlice
        ? (!rtlSliceInsts.has(x) || sliceFolded.has(x) || special.has(x))
        : (skipped.has(x) || special.has(x));
      if (cmp.kind !== "cmp-val" || cmp.signed || (cmp.op !== "<" && cmp.op !== ">=") ||
          un.kind !== "unary" || un.op !== "neg" || !sole(cmp.dst, un.src) ||
          busy(cmp) || busy(un) ||
          hasMemoryHint(un)) continue;
      const prevInst = i > 0 ? block.insts[i - 1] : undefined;
      const prevEsMem = prevInst && prevInst.kind === "intrinsic" &&
        (prevInst.name === "dos_es_load8" || prevInst.name === "dos_es_load16") &&
        prevInst.dst && sole(prevInst.dst, cmp.left) && cmp.right.kind === "imm" &&
        !(inSlice ? (!rtlSliceInsts.has(prevInst) || sliceFolded.has(prevInst)) : skipped.has(prevInst)) &&
        (!special.has(prevInst) || explicitEsMem.has(prevInst)) && !hasMemoryHint(prevInst)
        ? (explicitEsMem.get(prevInst) ?? (() => {
            const b = value(prevInst.args[0]);
            return b.kind === "reg16" && BASE_REGS.includes(b.reg as typeof BASE_REGS[number])
              ? ({ kind: "mem", width: prevInst.name === "dos_es_load8" ? 1 : 2, seg: "es", base: b.reg as "bx" | "si" | "di", disp: 0 } as MirMemOperand)
              : undefined;
          })())
        : undefined;
      const foldedFarLoad = !prevEsMem && prevInst && prevInst.kind === "load-far" &&
        sole(prevInst.dst, cmp.left) && cmp.right.kind === "imm" &&
        !busy(prevInst) && !hasMemoryHint(prevInst) ? prevInst : undefined;
      const foldedLoadMem = prevEsMem ?? (prevInst && (prevInst.kind === "load-global" || prevInst.kind === "load-ind") &&
        !prevInst.volatile && sole(prevInst.dst, cmp.left) && cmp.right.kind === "imm" &&
        !busy(prevInst) && !hasMemoryHint(prevInst)
        ? (indexed.get(prevInst) ?? directMem(prevInst)) : undefined);
      const foldedGlobalLoad = (foldedLoadMem || foldedFarLoad) ? prevInst : undefined;
      const prevSubBorrow = prevInst && prevInst.kind === "alu" && prevInst.op === "-" &&
        prevInst.dst.width === 1 && prevInst.right.kind === "imm" &&
        prevInst.right.value >= 1 && prevInst.right.value <= 255 &&
        sameValue(prevInst.dst, cmp.left) && cmp.op === ">=" && cmp.right.kind === "imm" &&
        cmp.right.value === 256 - prevInst.right.value &&
        !busy(prevInst) && !hasMemoryHint(prevInst);
      const emitBorrowCmp = (cmpForm: Form | undefined, body: (skipCmc?: boolean) => void): void => {
        if (prevSubBorrow && !cmpForm) {
          // Unsigned `(x - K) >= (256 - K)` holds iff `sub r8, K` set CF=1.
          body(true);
        } else if (foldedFarLoad) {
          selectFar(foldedFarLoad, mem => {
            compare("<", false, mem, value(cmp.right), cmp.left.width, cmpForm);
            body();
          }, explicitFarPairs.get(foldedFarLoad));
        } else {
          compare("<", false, foldedLoadMem ?? value(cmp.left), value(cmp.right), cmp.left.width, cmpForm);
          body();
        }
      };
      const nextInst = block.insts[i + 2];
      // Tier A1: 16-bit borrow mask followed by `and dst, (0xFF00 | imm8)` -> `sbb dst, dst; and dstLow8, imm8`
      if (nextInst && nextInst.kind === "alu" && nextInst.op === "&" && nextInst.dst.width === 2 &&
          !busy(nextInst) && !hasMemoryHint(nextInst)) {
        const rhsVal = sole(un.dst, nextInst.left) ? nextInst.right
          : sole(un.dst, nextInst.right) ? nextInst.left : undefined;
        const andDst = value(nextInst.dst);
        if (rhsVal?.kind === "imm" && ((rhsVal.value & 0xff00) === 0xff00) &&
            andDst.kind === "reg16" && REG16_LOW8[andDst.reg]) {
          if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); if (prevEsMem) special.delete(foldedGlobalLoad); }
          skipped.add(cmp); skipped.add(un); sliceFolded.add(cmp); sliceFolded.add(un);
          special.set(nextInst, () => {
            const cmpForm = takeForm(undefined, cmp.origin.nodeId);
            emitBorrowCmp(cmpForm, (skipCmc) => {
              if (cmp.op === ">=" && !skipCmc) emit("cmc", []);
              emit("sbb", [andDst, andDst]);
              emit("and", [reg(REG16_LOW8[andDst.reg]!), imm(rhsVal.value & 0xff)]);
            });
          });
          continue;
        }
      }
      // Tier A2: 16-bit borrow mask truncated immediately to 8-bit register -> `sbb r8, r8`
      if (nextInst && nextInst.kind === "extend" && nextInst.mode === "trunc" &&
          nextInst.src.width === 2 && nextInst.dst.width === 1 && sole(un.dst, nextInst.src) &&
          !busy(nextInst) && !hasMemoryHint(nextInst)) {
        const dst8 = value(nextInst.dst);
        // F43d: `m = -(x < K); x -= K;` (unsigned byte, K = 1..255). The
        // byte `sub x, K` sets CF exactly when `x < K`, so it replaces the
        // compare: `sub r8, K; sbb m8, m8`. The SBB is now the final flag
        // writer, which no later flag-reuse proof can mistake for the SUB.
        const subInst = block.insts[i + 3];
        const subK = cmp.right.kind === "imm" ? cmp.right.value : -1;
        if (dst8.kind === "reg8" && cmp.op === "<" && cmp.left.width === 1 && subK >= 1 && subK <= 255 &&
            !foldedGlobalLoad && !prevSubBorrow &&
            subInst?.kind === "alu" && subInst.op === "-" && subInst.dst.width === 1 &&
            sameValue(subInst.dst, cmp.left) && sameValue(subInst.left, cmp.left) &&
            subInst.right.kind === "imm" && subInst.right.value === subK &&
            !busy(subInst) && !hasMemoryHint(subInst) &&
            ![subInst.origin.nodeId, subInst.hintNodeId].some(n => n !== undefined && hints.listForNode(n).length) &&
            !formFor(undefined, cmp.origin.nodeId)) {
          const subDst = value(subInst.dst);
          if ((subDst.kind === "reg8" || (subDst.kind === "mem" && subDst.width === 1)) && !overlaps(subDst, dst8)) {
            skipped.add(cmp); skipped.add(un); skipped.add(nextInst);
            sliceFolded.add(cmp); sliceFolded.add(un); sliceFolded.add(nextInst);
            special.set(subInst, () => {
              emit("sub", [subDst, imm(subK)]);
              emit("sbb", [dst8, dst8]);
            });
            continue;
          }
        }
        if (dst8.kind === "reg8") {
          if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); if (prevEsMem) special.delete(foldedGlobalLoad); }
          skipped.add(cmp); skipped.add(un); sliceFolded.add(cmp); sliceFolded.add(un);
          special.set(nextInst, () => {
            const cmpForm = takeForm(undefined, cmp.origin.nodeId);
            emitBorrowCmp(cmpForm, (skipCmc) => {
              if (cmp.op === ">=" && !skipCmc) emit("cmc", []);
              emit("sbb", [dst8, dst8]);
            });
          });
          continue;
        }
      }
      const dst = value(un.dst);
      if (dst.kind !== "reg16" && dst.kind !== "reg8") continue;
      if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); if (prevEsMem) special.delete(foldedGlobalLoad); }
      skipped.add(cmp); sliceFolded.add(cmp);
      special.set(un, () => {
        const cmpForm = takeForm(undefined, cmp.origin.nodeId);
        emitBorrowCmp(cmpForm, (skipCmc) => {
          if (cmp.op === ">=" && !skipCmc) emit("cmc", []);
          emit("sbb", [dst, dst]);
        });
      });
    }
    // Fold `[load-global | load-ind, cmp-val("<" | ">=", !signed, imm)]` directly
    // into `cmp byte/word [mem], imm; sbb dst, dst; neg/inc dst` (branchless 0/1).
    if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r") for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, cmp] = block.insts.slice(i, i + 2);
      const inSlice = rtlSliceInsts.has(load) && rtlSliceInsts.has(cmp);
      const busy = (x: LirInst) => inSlice
        ? (!rtlSliceInsts.has(x) || sliceFolded.has(x) || special.has(x))
        : (skipped.has(x) || special.has(x));
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile ||
          cmp.kind !== "cmp-val" || cmp.signed || !sole(load.dst, cmp.left) ||
          cmp.right.kind !== "imm" || busy(load) || busy(cmp) || hasMemoryHint(load)) continue;
      if (!(cmp.op === "<" || (cmp.op === ">=" && cmp.right.value === 1))) continue;
      const dst = value(cmp.dst), mem = indexed.get(load) ?? directMem(load);
      if (dst.kind !== "reg16" || !mem) continue;
      skipped.add(load); sliceFolded.add(load);
      special.set(cmp, () => {
        const cmpForm = takeForm(undefined, cmp.origin.nodeId);
        compare("<", false, mem, value(cmp.right), load.width, cmpForm);
        emit("sbb", [dst, dst]);
        emit(cmp.op === "<" ? "neg" : "inc", [dst]);
      });
    }
    // Narrow promoted 8-bit NOT/NEG: [extend(1->2), unary(2), extend(trunc, 2->1)]
    // has the same low byte as the byte operation, regardless of extension.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [ext, un, trunc] = block.insts.slice(i, i + 3);
      if (ext.kind !== "extend" || (ext.mode !== "sext" && ext.mode !== "zext") ||
          ext.src.width !== 1 || ext.dst.width !== 2 ||
          un.kind !== "unary" || (un.op !== "bitnot" && un.op !== "neg") || un.dst.width !== 2 ||
          trunc.kind !== "extend" || trunc.mode !== "trunc" || trunc.src.width !== 2 || trunc.dst.width !== 1 ||
          !sole(ext.dst, un.src) || !sole(un.dst, trunc.src) ||
          [ext, un, trunc].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const src8 = value(ext.src), dst8 = value(trunc.dst);
      skipped.add(ext); skipped.add(un);
      special.set(trunc, () => {
        move(dst8, src8);
        emit(un.op === "neg" ? "neg" : "not", [dst8]);
      });
    }
    // Narrow promoted 8-bit immediate shift: `[extend(1->2), shift(shl|shr|sar, imm 0..7), extend(trunc, 2->1)]`
    // is bit-exact with 8-bit `shl/shr/sar r8, imm` when extension matches shift kind.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [ext, sh, trunc] = block.insts.slice(i, i + 3);
      if (ext.kind !== "extend" || (ext.mode !== "sext" && ext.mode !== "zext") ||
          ext.src.width !== 1 || ext.dst.width !== 2 ||
          sh.kind !== "shift" || sh.dst.width !== 2 || sh.count.kind !== "imm" ||
          sh.count.value < 0 || sh.count.value > 7 ||
          (sh.op === "shr" && ext.mode !== "zext") ||
          (sh.op === "sar" && ext.mode !== "sext") ||
          trunc.kind !== "extend" || trunc.mode !== "trunc" || trunc.src.width !== 2 || trunc.dst.width !== 1 ||
          !sole(ext.dst, sh.value) || !sole(sh.dst, trunc.src) ||
          [ext, sh, trunc].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const src8 = value(ext.src), dst8 = value(trunc.dst);
      const countVal = sh.count.value;
      skipped.add(ext); skipped.add(sh);
      special.set(trunc, () => {
        move(dst8, src8);
        if (countVal !== 0) emit(sh.op, [dst8, imm(countVal)]);
      });
    }
    // Fold single-use 1-byte memory load directly into an 8x8 -> 8/16 multiply:
    // `[load-global(1) | load-ind(1), mul(1x1)]` -> `mov al, other; mul/imul byte [mem]`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      if ((load.kind !== "load-global" && load.kind !== "load-ind") || load.volatile || load.width !== 1 ||
          mul.kind !== "mul" || mul.left.width !== 1 || mul.right.width !== 1 ||
          [load, mul].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const onLeft = sole(load.dst, mul.left);
      const onRight = sole(load.dst, mul.right);
      if (onLeft === onRight) continue;
      const mem = indexed.get(load) ?? directMem(load);
      if (!mem || mem.width !== 1) continue;
      const other = value(onLeft ? mul.right : mul.left);
      const dst = value(mul.dst);
      skipped.add(load);
      special.set(mul, () => {
        const al = reg("al");
        implicit(dst, mul.dst.width === 2 ? reg("ax") : al, ["ax"], [other, mem], () => {
          move(al, other, [mem]);
          emit(mul.signed ? "imul" : "mul", [mem]);
        });
      });
    }
    // Fold 32-bit global read-modify-write `[load-global lo, load-global hi,
    // alu-pair add|sub, store-global lo, store-global hi]` directly into
    // `add/sub [lo], rLo; adc/sbb [hi], rHi`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 4 < block.insts.length; i++) {
      const [ldLo, ldHi, pair, stLo, stHi] = block.insts.slice(i, i + 5);
      if (ldLo.kind !== "load-global" || ldHi.kind !== "load-global" ||
          ldLo.volatile || ldHi.volatile || ldLo.width !== 2 || ldHi.width !== 2 ||
          pair.kind !== "alu-pair" || (pair.op !== "add" && pair.op !== "sub") ||
          stLo.kind !== "store-global" || stHi.kind !== "store-global" ||
          stLo.volatile || stHi.volatile || stLo.width !== 2 || stHi.width !== 2 ||
          ldLo.address !== stLo.address || ldHi.address !== stHi.address ||
          !sole(ldLo.dst, pair.leftLo) || !sole(ldHi.dst, pair.leftHi) ||
          !sole(pair.dstLo, stLo.src) || !sole(pair.dstHi, stHi.src) ||
          [ldLo, ldHi, pair, stLo, stHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const rLo = value(pair.rightLo), rHi = value(pair.rightHi);
      skipped.add(ldLo); skipped.add(ldHi); skipped.add(pair); skipped.add(stLo);
      special.set(stHi, () => {
        const memLo: MirMemOperand = { kind: "mem", width: 2, disp: ldLo.address };
        const memHi: MirMemOperand = { kind: "mem", width: 2, disp: ldHi.address };
        const emitHalf = (op: "add" | "sub" | "adc" | "sbb", mem: MirMemOperand, rhs: MirOperand, keep: readonly MirOperand[]) => {
          if (rhs.kind !== "mem") { emit(op, [mem, rhs]); return; }
          scratch(2, keep, tmp => { move(tmp, rhs); emit(op, [mem, tmp]); });
        };
        emitHalf(pair.op, memLo, rLo, [rHi]);
        emitHalf(pair.op === "add" ? "adc" : "sbb", memHi, rHi, []);
      });
    }
    // F53e: directly bound wide loads share a single effective-address
    // register. Both words are read before that scratch register is released.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const pair = boundWideNearLoad(lir, block, i, hints);
      if (!pair) continue;
      const { lo, hi } = pair;
      if ([lo, hi].some(n => skipped.has(n) || special.has(n) || rtlSliceInsts.has(n))) continue;
      const low = value(lo.dst), high = value(hi.dst), addr = value(lo.addr);
      if (!same(low, reg("cx")) || !same(high, reg("si"))) continue;
      skipped.add(lo);
      special.set(hi, () => {
        const loadPair = (base: "bx" | "si" | "di") => {
          const mem: MirMemOperand = { kind: "mem", width: 2, base, disp: lo.disp };
          move(low, mem);
          move(high, { ...mem, disp: hi.disp });
        };
        if (addr.kind === "reg16" && (addr.reg === "bx" || addr.reg === "si" || addr.reg === "di")) {
          loadPair(addr.reg);
        } else scratch(2, [low, high, addr], tmp => {
          move(tmp, addr);
          loadPair(tmp.reg as "bx" | "si" | "di");
        }, BASE_REGS);
      });
    }
    // F53d: a direct half-word store through a just-computed frame
    // address needs neither an address register nor an intermediate value.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [addr, store] = block.insts.slice(i, i + 2);
      if (addr.kind !== "mov" || !isAddrOfInst(addr) || store.kind !== "store-ind" ||
          store.volatile || store.width !== 2 || store.src.kind !== "imm" ||
          !sole(addr.dst, store.addr) || [addr, store].some(n =>
            skipped.has(n) || special.has(n) || hasMemoryHint(n) || rtlSliceInsts.has(n))) continue;
      const slot = value(addr.src);
      if (slot.kind !== "mem" || slot.base !== "bp" || slot.index || slot.disp >= 0) continue;
      skipped.add(addr);
      special.set(store, () => move({...slot, disp:slot.disp + store.disp, width:2}, value(store.src)));
    }
    // F58c: two contiguous stores to a local wide array share a BP+SI/DI
    // effective address. Keep SS as the implicit segment rather than
    // materializing a near address in BX (whose default segment is DS).
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [add, lo, hi] = block.insts.slice(i, i + 3);
      if (add.kind !== "alu" || add.op !== "+" || add.dst.kind !== "vreg" || uses.get(add.dst.id) !== 2 ||
          lo.kind !== "store-ind" || hi.kind !== "store-ind" || lo.volatile || hi.volatile ||
          lo.width !== 2 || hi.width !== 2 || hi.disp !== lo.disp + 2 ||
          !sameValue(add.dst, lo.addr) || !sameValue(add.dst, hi.addr) ||
          [add, lo, hi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x) || rtlSliceInsts.has(x))) continue;
      const arr = isStackArrayVal(add.left) ? add.left : isStackArrayVal(add.right) ? add.right : undefined;
      if (!arr) continue;
      const slot = value(arr), off = value(arr === add.left ? add.right : add.left);
      if (slot.kind !== "mem" || slot.base !== "bp" || slot.index ||
          off.kind !== "reg16" || (off.reg !== "si" && off.reg !== "di")) continue;
      const mem: MirMemOperand = { kind: "mem", width: 2, base: "bp", index: off.reg, disp: slot.disp + lo.disp };
      const high = {...mem, disp:mem.disp+2};
      if (validateMirEffectiveAddress(mem) || validateMirEffectiveAddress(high)) continue;
      skipped.add(add);
      special.set(lo, () => move(mem, value(lo.src), [off, value(hi.src)]));
      special.set(hi, () => move(high, value(hi.src), [off]));
    }
    // Fold 32-bit indirect read-modify-write `[load-ind lo, load-ind hi,
    // alu-pair add|sub, store-ind lo, store-ind hi]` directly into
    // `add/sub [base+disp], rLo; adc/sbb [base+disp+2], rHi`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 4 < block.insts.length; i++) {
      const [ldLo, ldHi, pair, stLo, stHi] = block.insts.slice(i, i + 5);
      if (ldLo.kind !== "load-ind" || ldHi.kind !== "load-ind" ||
          ldLo.volatile || ldHi.volatile || ldLo.width !== 2 || ldHi.width !== 2 ||
          !sameValue(ldLo.addr, ldHi.addr) || ldHi.disp !== ldLo.disp + 2 ||
          pair.kind !== "alu-pair" || (pair.op !== "add" && pair.op !== "sub") ||
          stLo.kind !== "store-ind" || stHi.kind !== "store-ind" ||
          stLo.volatile || stHi.volatile || stLo.width !== 2 || stHi.width !== 2 ||
          !sameValue(stLo.addr, ldLo.addr) || !sameValue(stHi.addr, ldLo.addr) ||
          stLo.disp !== ldLo.disp || stHi.disp !== ldHi.disp ||
          !sole(ldLo.dst, pair.leftLo) || !sole(ldHi.dst, pair.leftHi) ||
          !sole(pair.dstLo, stLo.src) || !sole(pair.dstHi, stHi.src) ||
          [ldLo, ldHi, pair, stLo, stHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      // The address can have four uses (both loads and stores), so the
      // ordinary single-use indexed-address pass cannot discard its add.
      // Match it here, atomically with the whole RMW; allocation already
      // treats the five instructions as one step with no temporary defs.
      const add = block.insts[i - 1];
      let memLo = indexed.get(ldLo);
      let foldedAdd: LirInst | undefined;
      if (!memLo && add?.kind === "alu" && add.op === "+" && add.dst.width === 2 &&
          add.dst.kind === "vreg" && uses.get(add.dst.id) === 4 && sameValue(add.dst, ldLo.addr) &&
          !skipped.has(add) && !special.has(add) && !foldedAlu.has(add) && !hasMemoryHint(add)) {
        const arr = isStackArrayVal(add.left) ? add.left : isStackArrayVal(add.right) ? add.right : undefined;
        if (arr) {
          const slot = value(arr), off = value(arr === add.left ? add.right : add.left);
          if (slot.kind === "mem" && slot.base === "bp" && !slot.index &&
              off.kind === "reg16" && (off.reg === "si" || off.reg === "di")) {
            memLo = { kind: "mem", width: 2, base: "bp", index: off.reg, disp: slot.disp + ldLo.disp };
            foldedAdd = add;
          }
        } else {
          const ea = effectiveAddress(value(add.left), value(add.right));
          if (ea?.base === "bx" && ea.index) {
            memLo = { ...ea, disp: ldLo.disp };
            foldedAdd = add;
          }
        }
      }
      const rLo = value(pair.rightLo), rHi = value(pair.rightHi);
      memLo ??= directMem(ldLo);
      if (!memLo) continue;
      const memHi: MirMemOperand = { ...memLo, disp: memLo.disp + 2 };
      if (validateMirEffectiveAddress(memLo) || validateMirEffectiveAddress(memHi)) continue;
      if (foldedAdd) skipped.add(foldedAdd);
      const lowMem = memLo;
      skipped.add(ldLo); skipped.add(ldHi); skipped.add(pair); skipped.add(stLo);
      special.set(stHi, () => {
        const emitHalf = (op: "add" | "sub" | "adc" | "sbb", mem: MirMemOperand, rhs: MirOperand, keep: readonly MirOperand[]) => {
          if (rhs.kind !== "mem") { emit(op, [mem, rhs]); return; }
          scratch(2, [mem, rhs, ...keep], tmp => { move(tmp, rhs); emit(op, [mem, tmp]); });
        };
        emitHalf(pair.op, lowMem, rLo, [rHi]);
        emitHalf(pair.op === "add" ? "adc" : "sbb", memHi, rHi, []);
      });
    }
    // Fold 32-bit far-pointer read-modify-write `[load-far lo, load-far hi,
    // alu-pair add|sub, store-far lo, store-far hi]` directly into
    // `add/sub [es:base+disp], rLo; adc/sbb [es:base+disp+2], rHi`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 4 < block.insts.length; i++) {
      const [ldLo, ldHi, pair, stLo, stHi] = block.insts.slice(i, i + 5);
      if (ldLo.kind !== "load-far" || ldHi.kind !== "load-far" ||
          ldLo.width !== 2 || ldHi.width !== 2 ||
          !sameValue(ldLo.off, ldHi.off) || !sameValue(ldLo.seg, ldHi.seg) || ldHi.disp !== ldLo.disp + 2 ||
          pair.kind !== "alu-pair" || (pair.op !== "add" && pair.op !== "sub") ||
          stLo.kind !== "store-far" || stHi.kind !== "store-far" ||
          stLo.width !== 2 || stHi.width !== 2 ||
          !sameValue(stLo.off, ldLo.off) || !sameValue(stHi.off, ldLo.off) ||
          !sameValue(stLo.seg, ldLo.seg) || !sameValue(stHi.seg, ldLo.seg) ||
          stLo.disp !== ldLo.disp || stHi.disp !== ldHi.disp ||
          !sole(ldLo.dst, pair.leftLo) || !sole(ldHi.dst, pair.leftHi) ||
          !sole(pair.dstLo, stLo.src) || !sole(pair.dstHi, stHi.src) ||
          [ldLo, ldHi, pair, stLo, stHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const rLo = value(pair.rightLo), rHi = value(pair.rightHi);
      skipped.add(ldLo); skipped.add(ldHi); skipped.add(pair); skipped.add(stLo);
      special.set(stHi, () => {
        hints.consume("select", ldHi.origin.nodeId, "seg");
        hints.consume("select", stLo.origin.nodeId, "seg");
        hints.consume("select", stHi.origin.nodeId, "seg");
        selectFar(ldLo, memLo => {
          const memHi: MirMemOperand = { ...memLo, disp: ldHi.disp };
          const emitHalf = (op: "add" | "sub" | "adc" | "sbb", mem: MirMemOperand, rhs: MirOperand, keep: readonly MirOperand[]) => {
            if (rhs.kind !== "mem") { emit(op, [mem, rhs]); return; }
            scratch(2, keep, tmp => { move(tmp, rhs); emit(op, [mem, tmp]); });
          };
          emitHalf(pair.op, memLo, rLo, [rHi, ...(memLo.base ? [reg(memLo.base)] : [])]);
          emitHalf(pair.op === "add" ? "adc" : "sbb", memHi, rHi, []);
        }, undefined, [rLo, rHi]);
      });
    }
    // Fold contiguous `[mov/load-global reg16, lo; (optional load-global hi); dos_set_es(hi)]`
    // into a single `les reg16, [lo]` when `(lo, hi)` is a contiguous `[bp+disp]` or global pair.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const first = block.insts[i], second = block.insts[i + 1], third = block.insts[i + 2];
      if (first.kind === "mov" && !isAddrOfInst(first) &&
          second.kind === "intrinsic" && second.name === "dos_set_es" &&
          ![first, second].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
        const dst = value(first.dst), loOp = value(first.src), hiOp = value(second.args[0]);
        if (dst.kind === "reg16" && loOp.kind === "mem" && hiOp.kind === "mem" &&
            loOp.base === "bp" && hiOp.base === "bp" && !loOp.index && !hiOp.index &&
            loOp.width === 2 && hiOp.width === 2 && hiOp.disp === loOp.disp + 2) {
          skipped.add(first);
          special.set(second, () => {
            emit("les", [dst, loOp]);
            currentEs = UNKNOWN_ES;
            esDefined = true;
            explicitEsLive = true;
            farBaseCache = undefined;
          });
          continue;
        }
      }
      const fourth = block.insts[i + 3];
      if (first.kind === "load-global" && !first.volatile && first.width === 2 &&
          second.kind === "mov" && !isAddrOfInst(second) && sole(first.dst, second.src) &&
          third?.kind === "load-global" && !third.volatile && third.width === 2 &&
          third.address === first.address + 2 && fourth?.kind === "intrinsic" &&
          fourth.name === "dos_set_es" && sole(third.dst, fourth.args[0]) &&
          [first, second, third, fourth].every(x => !skipped.has(x) && !special.has(x) &&
            !hasMemoryHint(x) && !rtlSliceInsts.has(x))) {
        const dst = value(second.dst);
        if (dst.kind === "reg16") {
          skipped.add(first); skipped.add(second); skipped.add(third);
          special.set(fourth, () => {
            emit("les", [dst, { kind: "mem", width: 2, disp: first.address }]);
            currentEs = UNKNOWN_ES;
            esDefined = explicitEsLive = true;
            farBaseCache = undefined;
          });
          continue;
        }
      }
      if (first.kind === "load-global" && !first.volatile && first.width === 2 &&
          second.kind === "load-global" && !second.volatile && second.width === 2 &&
          second.address === first.address + 2 &&
          third?.kind === "intrinsic" && third.name === "dos_set_es" &&
          sole(second.dst, third.args[0]) &&
          ![first, second, third].some(x => skipped.has(x) || special.has(x) || rtlSliceInsts.has(x) ||
            hasMemoryHint(x) && !(x === first && formFor(first.hintNodeId, first.origin.nodeId) === "les" &&
              ![first.hintNodeId, first.origin.nodeId].some(n => n !== undefined && hints.peek("select", n, "pad"))))) {
        const dst = value(first.dst);
        const deadOffset = first.dst.kind === "vreg" && !uses.get(first.dst.id);
        if (deadOffset || dst.kind === "reg16") {
          skipped.add(first);
          skipped.add(second);
          special.set(third, () => {
            if (formFor(first.hintNodeId, first.origin.nodeId) === "les") takeForm(first.hintNodeId, first.origin.nodeId);
            const mem: MirMemOperand = { kind: "mem", width: 2, disp: first.address };
            // F54e: only ES is live; BX is the preferred disposable
            // destination, and scratch selection protects any live word.
            if (deadOffset) {
              const pinned = [first.hintNodeId, first.origin.nodeId].some(n => n !== undefined &&
                hints.peekAttachment("allocate", n, "loc")?.targetKind === "expr");
              const requested = pinned && dst.kind === "reg16" ? WORD_REGS.find(r => r === dst.reg) : undefined;
              const pool = requested ? [requested] : ["bx", "ax", "cx", "dx", "si", "di"] as const;
              scratch(2, [], tmp => emit("les", [tmp, mem]), pool);
            } else emit("les", [dst, mem]);
            currentEs = UNKNOWN_ES;
            esDefined = true;
            explicitEsLive = explicitEsObserved;
            farBaseCache = undefined;
          });
          continue;
        }
      }
      if (first.kind === "load-global" && !first.volatile && first.width === 2 &&
          second.kind === "intrinsic" && second.name === "dos_set_es" &&
          sole(first.dst, second.args[0]) &&
          ![first, second].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
        skipped.add(first);
        special.set(second, () => {
          emit("mov", [sreg("es"), { kind: "mem", width: 2, disp: first.address }]);
          currentEs = UNKNOWN_ES;
          esDefined = true;
          explicitEsLive = true;
          farBaseCache = undefined;
        });
      }
      if (first.kind === "intrinsic" && (first.name === "dos_get_ds" || first.name === "dos_get_ss") &&
          first.dst && second.kind === "intrinsic" && second.name === "dos_set_es" &&
          sole(first.dst, second.args[0]) &&
          ![first, second].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
        skipped.add(first);
        special.set(second, () => {
          emit("push", [sreg(first.name === "dos_get_ds" ? "ds" : "ss")]);
          emit("pop", [sreg("es")]);
          currentEs = UNKNOWN_ES;
          esDefined = true;
          explicitEsLive = true;
          farBaseCache = undefined;
        });
      }
      if (first.kind === "intrinsic" &&
          (first.name === "dos_get_ss" || first.name === "dos_get_ds" || first.name === "dos_get_es" || first.name === "dos_get_cs") &&
          first.dst && second.kind === "store-global" && !second.volatile && second.width === 2 &&
          sole(first.dst, second.src) &&
          ![first, second].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
        const segName = first.name.slice(-2) as SegReg;
        skipped.add(first);
        special.set(second, () => {
          if (segName === "es" && !esDefined) {
            failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
          }
          emit("mov", [{ kind: "mem", width: 2, disp: second.address }, sreg(segName)]);
        });
      }
    }
    for (const inst of block.insts) {
      if (rtlPlans.has(inst)) continue;
      const candidates = foldedCallArgs.get(inst);
      if (!candidates) continue;
      const folds = candidates.filter(fold => {
        const ids = [fold.origin.nodeId, "hintNodeId" in fold ? fold.hintNodeId : undefined];
        return !ids.some(n => n !== undefined && hints.listForNode(n).some(h => h.key === "form" || h.key === "pad"));
      });
      for (const fold of folds) {
        skipped.add(fold);
        // If this call is itself inside an outer RTL slice, its stack
        // address conversion is already emitted by selectCall.
        if (!preservesLegacyLirEncoding(lir) && rtlSliceInsts.has(inst) &&
            rtlSliceInsts.has(fold) &&
            (fold.kind === "near-to-far" && (fold.seg === "ss" || fold.seg === "ds") ||
             fold.kind === "mov" && isAddrOfInst(fold))) sliceFolded.add(fold);
      }
      selectedCallArgs.set(inst, folds);
    }
    // Fold single-use `dos_es_load16(base [+ imm])` feeding a stack arg of a call
    // directly into `push word [es:base+disp]`, and defer an immediately preceding
    // `dos_get_es()` into a free non-arg register past stack pushes (Borland ES save).
    const deferredEsSaveInsts = new Set<LirInst>();
    if (!preservesLegacyLirEncoding(lir)) for (let ci = 0; ci < block.insts.length; ci++) {
      const call = block.insts[ci];
      if (call.kind !== "call" || stagedCopies.has(call) || rtlPlans.has(call)) continue;
      const regCount = call.callLayout.registers.length;
      const esArgs = new Map<number, MirMemOperand>();
      let j = ci - 1;
      const callFoldSet = new Set<LirInst>(selectedCallArgs.get(call) ?? []);
      while (j >= 0 && callFoldSet.has(block.insts[j])) j--;
      while (j >= 0) {
        const cand = block.insts[j];
        if (skipped.has(cand)) { j--; continue; }
        if (cand.kind === "intrinsic" && cand.name === "dos_es_load16" && cand.dst?.kind === "vreg" &&
            uses.get(cand.dst.id) === 1 && !hasMemoryHint(cand) &&
            (!special.has(cand) || explicitEsMem.has(cand))) {
          const argIdx = call.args.findIndex((a, idx) => idx >= regCount && sameValue(a, cand.dst!));
          if (argIdx >= 0) {
            const preMem = explicitEsMem.get(cand);
            if (preMem) {
              esArgs.set(argIdx, preMem);
              special.delete(cand);
              skipped.add(cand);
              j--;
              continue;
            }
            const baseOp = value(cand.args[0]);
            if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
              esArgs.set(argIdx, { kind: "mem", width: 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 });
              skipped.add(cand);
              j--;
              continue;
            }
          }
        }
        break;
      }
      if (esArgs.size) deferredEsLoadArgs.set(call, esArgs);
      while (j >= 0 && skipped.has(block.insts[j])) j--;
      if (j >= 0) {
        const maybeEsSave = block.insts[j];
        if (maybeEsSave.kind === "intrinsic" && maybeEsSave.name === "dos_get_es" && maybeEsSave.dst &&
            !skipped.has(maybeEsSave) && !special.has(maybeEsSave) && !hasMemoryHint(maybeEsSave)) {
          const dstOp = value(maybeEsSave.dst);
          if (dstOp.kind === "reg16" &&
              !call.args.slice(0, regCount).some(a => overlaps(dstOp, value(a))) &&
              !call.args.slice(regCount).some(a => sameValue(a, maybeEsSave.dst!)) &&
              !call.callLayout.registers.some(r => overlaps(dstOp, reg(r as Reg16))) &&
              !(call.indirect && overlaps(dstOp, value(call.indirect.value))) &&
              ![...esArgs.values()].some(m => m.base === dstOp.reg)) {
            skipped.add(maybeEsSave);
            deferredEsSaveInsts.add(maybeEsSave);
            deferredEsSaveBeforeCall.set(call, [{ dst: dstOp, src: sreg("es") }]);
          }
        }
      }
    }
    // For explicit `order=rtl` calls that perform an ES-based load inside their
    // slices, defer immediately preceding `[mov [bp-N], reg; dos_get_es -> [bp-M]/reg]`
    // ES-save stores right before the call instruction (Borland post-push ES save).
    if (!preservesLegacyLirEncoding(lir)) for (let ci = 0; ci < block.insts.length; ci++) {
      const call = block.insts[ci];
      if (call.kind !== "call" || stagedCopies.has(call) || deferredEsSaveBeforeCall.has(call)) continue;
      const plan = rtlPlans.get(call);
      if (!plan) continue;
      const hasEsLoadSlice = plan.argSlices.some(s =>
        s.insts.some(si => si.kind === "intrinsic" && (si.name === "dos_es_load16" || si.name === "dos_get_es")));
      if (!hasEsLoadSlice) continue;
      let j = ci - 1;
      while (j >= 0 && (skipped.has(block.insts[j]) || plan.sliceSet.has(block.insts[j]))) j--;
      const saves: { inst: LirInst; dst: MirOperand; src: MirOperand }[] = [];
      let sawEsGet = false;
      while (j >= 0) {
        const cand = block.insts[j];
        if (skipped.has(cand) || special.has(cand) || hasMemoryHint(cand)) break;
        if (cand.kind === "intrinsic" && cand.name === "dos_get_es" && cand.dst) {
          const dstOp = value(cand.dst);
          const safeReg = dstOp.kind === "reg16" &&
            !call.args.some(a => overlaps(dstOp, value(a))) &&
            !call.callLayout.registers.some(r => overlaps(dstOp, reg(r as Reg16))) &&
            !(call.indirect && overlaps(dstOp, value(call.indirect.value))) &&
            !plan.argSlices.some(s => s.insts.some(si => instEffects(si).uses.some(u => overlaps(dstOp, value(u)))));
          const safeFrame = dstOp.kind === "mem" && dstOp.base === "bp" && !dstOp.index && dstOp.width === 2 &&
            !call.args.some(a => same(dstOp, value(a))) &&
            !plan.argSlices.some(s => s.insts.some(si => instEffects(si).uses.some(u => same(dstOp, value(u)))));
          if (safeReg || safeFrame) {
            saves.push({ inst: cand, dst: dstOp, src: sreg("es") });
            sawEsGet = true;
            j--;
            continue;
          }
          break;
        }
        if (sawEsGet && cand.kind === "mov" && !isAddrOfInst(cand) && cand.dst.width === 2 && cand.src.width === 2) {
          const dstOp = value(cand.dst), srcOp = value(cand.src);
          const safeFrameDst = dstOp.kind === "mem" && dstOp.base === "bp" && !dstOp.index && srcOp.kind === "reg16" &&
            !call.args.some(a => same(dstOp, value(a))) &&
            !plan.argSlices.some(s => s.insts.some(si =>
              instEffects(si).uses.some(u => same(dstOp, value(u))) ||
              instEffects(si).defs.some(d => overlaps(srcOp, value(d)))));
          const safeRegDst = dstOp.kind === "reg16" && srcOp.kind === "reg16" &&
            !call.args.some(a => overlaps(dstOp, value(a))) &&
            !call.callLayout.registers.some(r => overlaps(dstOp, reg(r as Reg16))) &&
            !(call.indirect && overlaps(dstOp, value(call.indirect.value))) &&
            !plan.argSlices.some(s => s.insts.some(si =>
              instEffects(si).uses.some(u => overlaps(dstOp, value(u))) ||
              instEffects(si).defs.some(d => overlaps(srcOp, value(d)))));
          if (safeFrameDst || safeRegDst) {
            saves.push({ inst: cand, dst: dstOp, src: srcOp });
            j--;
            continue;
          }
        }
        break;
      }
      if (sawEsGet && saves.length) {
        // Check if an immediately preceding `dos_set_es` or `lea`-style `alu + imm`
        // can also move into the ES slice (e.g. `lea ax, [di+26]; push es; push ax`).
        const maybePrev = j >= 0 ? block.insts[j] : undefined;
        const esSliceIdx = plan.argSlices.findIndex(s => s.insts.some(si => si.kind === "intrinsic" && (si.name === "dos_es_load16" || si.name === "dos_get_es")));
        const esSlice = esSliceIdx >= 0 ? plan.argSlices[esSliceIdx] : undefined;
        if (maybePrev && maybePrev.kind === "intrinsic" && maybePrev.name === "dos_set_es" &&
            !skipped.has(maybePrev) && !special.has(maybePrev) && !hasMemoryHint(maybePrev) &&
            esSlice && !esSlice.insts.some(si => si.kind === "intrinsic" && si.name === "dos_set_es")) {
          const segOp = value(maybePrev.args[0]);
          if (segOp.kind === "mem" && segOp.base === "bp" && !segOp.index && segOp.width === 2) {
            skipped.add(maybePrev);
            (esSlice.insts as LirInst[]).unshift(maybePrev);
          }
        } else if (maybePrev && maybePrev.kind === "alu" && maybePrev.op === "+" && maybePrev.dst.width === 2 &&
            ((maybePrev.left.kind === "imm") !== (maybePrev.right.kind === "imm")) &&
            !skipped.has(maybePrev) && !special.has(maybePrev) && esSlice) {
          const dstOp = value(maybePrev.dst);
          const priorSlices = plan.argSlices.slice(0, esSliceIdx);
          if (dstOp.kind === "reg16" &&
              call.args.some(a => sameValue(a, maybePrev.dst)) &&
              !priorSlices.some(s => s.insts.some(si =>
                instEffects(si).uses.some(u => overlaps(dstOp, value(u))) ||
                instEffects(si).defs.some(d => overlaps(dstOp, value(d)))))) {
            skipped.add(maybePrev);
            (esSlice.insts as LirInst[]).unshift(maybePrev);
          }
        }
        saves.reverse();
        for (const s of saves) { skipped.add(s.inst); deferredEsSaveInsts.add(s.inst); }
        deferredEsSaveBeforeCall.set(call, saves.map(s => ({ dst: s.dst, src: s.src })));
      }
    }
    // Fold a contiguous suffix of single-use unsigned DS-byte loads and
    // their promotions into direct register-argument setup, after stack
    // pushes. No read crosses an intervening store, call or volatile access.
    for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || stagedCopies.has(call) || !call.callLayout.registers.length || !call.callLayout.stackParamCount) continue;
      if (preservesLegacyLirEncoding(lir) && rtlPlans.has(call)) continue;
      const ownSliceSet = rtlPlans.get(call)?.sliceSet;
      const args = new Map<number, MirMemOperand>();
      let j = i - 1;
      while (j >= 1) {
        if (ownSliceSet?.has(block.insts[j])) { j--; continue; }
        const ext = block.insts[j], load = block.insts[j - 1];
        if (ownSliceSet?.has(load)) break;
        if (ext.kind !== "extend" || ext.mode !== "zext" || ext.dst.kind !== "vreg" ||
            (load.kind !== "load-global" && load.kind !== "load-far") ||
            !sameValue(ext.src, load.dst) || !sole(load.dst, ext.src) ||
            uses.get(ext.dst.id) !== 1 || [ext,load].some(x => hasMemoryHint(x))) break;
        const k = call.args.findIndex((a, k) => k < call.callLayout.registers.length && sameValue(a, ext.dst));
        if (k < 0) break;
        if (load.kind === "load-global" && load.width === 1 && !load.volatile) {
          args.set(k, {kind:"mem", width:1, disp:load.address});
          skipped.add(ext); skipped.add(load);
          j -= 2;
        } else if (call.stage === "after-push" && load.kind === "load-far" && load.width === 1) {
          const preds = predecessors.get(id) ?? [];
          const cached = preds.length >= 1 && preds.every(p => farBaseCacheOut.has(p)) ? farBaseCacheOut.get(preds[0]) : undefined;
          const offOp = value(load.off), segOp = value(load.seg);
          if (cached && same(cached.off, offOp) && same(cached.seg, segOp)) {
            args.set(k, { kind: "mem", width: 1, seg: "es", base: cached.base.reg as "bx" | "si" | "di", disp: load.disp });
            skipped.add(ext); skipped.add(load);
            j -= 2;
          } else break;
        } else break;
      }
      if (args.size) deferredByteRegArgs.set(call, args);
    }
    for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || stagedCopies.has(call) || !call.callLayout.registers.length || !call.callLayout.stackParamCount) continue;
      const plan = rtlPlans.get(call);
      if (!plan || plan.argSlices.some(s => s.insts.some(x => x.kind !== "load-global" || x.volatile))) continue;
      let j = i - 1;
      while (j >= 0 && plan.sliceSet.has(block.insts[j])) j--;
      const shift = block.insts[j];
      if (shift?.kind !== "shift" || shift.op !== "shl" || shift.dst.kind !== "vreg" ||
          shift.dst.width !== 2 || uses.get(shift.dst.id) !== 1 || shift.count.kind !== "imm" ||
          shift.count.value < 1 || shift.count.value > 15 || hasMemoryHint(shift)) continue;
      const source = value(shift.value);
      if (source.kind !== "mem" || source.base !== "bp" || source.index || source.width !== 2) continue;
      const k = call.args.findIndex((a,k) => k < call.callLayout.registers.length && sameValue(a,shift.dst));
      if (k < 0) continue;
      skipped.add(shift);
      deferredShiftRegArgs.set(call,new Map([[k,{source,count:shift.count.value}]]));
    }
    // Defer a widening 16x16->32 multiply that exclusively feeds (ax, dx) of a
    // mixed-ABI call to right after stack pushes (Borland C register-arg order).
    if (!preservesLegacyLirEncoding(lir)) for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || stagedCopies.has(call) || call.callLayout.registers.length !== 2 || !call.callLayout.stackParamCount) continue;
      const axIdx = call.callLayout.registers.indexOf("ax"), dxIdx = call.callLayout.registers.indexOf("dx");
      if (axIdx < 0 || dxIdx < 0) continue;
      const axArg = call.args[axIdx], dxArg = call.args[dxIdx];
      const directFrameMem = (v: LirVal, beforeIdx: number): { mem: MirMemOperand; load?: LirInst } | undefined => {
        const op = value(v);
        if (op.kind === "mem" && op.base === "bp" && !op.index && op.width === 2) return { mem: op };
        if (v.kind === "vreg" && uses.get(v.id) === 1) {
          for (let m = beforeIdx - 1; m >= 0; m--) {
            const ld = block.insts[m];
            if (ld.kind === "call" || ld.kind === "store-global" || ld.kind === "store-ind" || ld.kind === "store-far") break;
            if (ld.kind === "load-ind" && ld.width === 2 && !ld.volatile && sameValue(ld.dst, v) && !skipped.has(ld) && !special.has(ld) && !hasMemoryHint(ld)) {
              const idxMem = indexed.get(ld);
              if (idxMem && idxMem.base === "bp" && !idxMem.index) return { mem: idxMem, load: ld };
              const dm = directMem(ld);
              if (dm && dm.base === "bp" && !dm.index) return { mem: dm, load: ld };
            }
          }
        }
        return undefined;
      };
      const exclusiveValues = (tracked: readonly { val: LirVal; def: LirInst }[], allowedUsers: ReadonlySet<LirInst>): boolean => {
        for (const { val, def } of tracked) {
          if (val.kind === "var" && addressTakenVars(lir).has(val.varId)) return false;
          for (const bid of lir.blockOrder) {
            const b = lir.blocks.get(bid)!;
            for (const bi of b.insts) {
              const eff = instEffects(bi);
              if (bi !== def && eff.defs.some(d => sameValue(d, val))) return false;
              if (!allowedUsers.has(bi) && eff.uses.some(u => sameValue(u, val))) return false;
            }
            if (termUses(b.term).some(u => sameValue(u, val))) return false;
          }
        }
        return true;
      };
      // Find `mul-wide` producing (axArg, dxArg) (possibly through a dead-high `shift-pair 16`).
      for (let j = i - 1; j >= 0; j--) {
        const cand = block.insts[j];
        if (cand.kind === "call" || cand.kind === "store-global" || cand.kind === "store-ind" || cand.kind === "store-far") break;
        if (cand.kind !== "mul-wide" || !cand.widening16 || skipped.has(cand) || special.has(cand) || hasMemoryHint(cand)) continue;
        const leftInfo = directFrameMem(cand.leftLo, j), rightInfo = directFrameMem(cand.rightLo, j);
        if (!leftInfo || !rightInfo) break;
        // Trace through optional mov/shift-pair copies to call's axArg and dxArg
        const intermediates: LirInst[] = [];
        const tracked: { val: LirVal; def: LirInst }[] = [
          { val: cand.dstLo, def: cand },
          { val: cand.dstHi, def: cand },
        ];
        let loVal: LirVal = cand.dstLo, hiVal: LirVal = cand.dstHi;
        let prevLoVal: LirVal | undefined;
        let ok = true;
        const isPureSetup = (k: LirInst["kind"]) =>
          k === "near-to-far" || k === "mov" || k === "extend" || k === "alu" || k === "alu-pair" || k === "shift" || k === "shift-pair";
        for (let k = j + 1; k < i; k++) {
          const mid = block.insts[k];
          if (skipped.has(mid)) continue;
          if (mid.kind === "mov" && sameValue(mid.src, loVal)) {
            intermediates.push(mid); prevLoVal = loVal; loVal = mid.dst; tracked.push({ val: loVal, def: mid });
          } else if (mid.kind === "mov" && sameValue(mid.src, hiVal)) {
            intermediates.push(mid); hiVal = mid.dst; tracked.push({ val: hiVal, def: mid });
          } else if (mid.kind === "shift-pair" && mid.count === 16 && mid.op !== "shl" &&
              sameValue(mid.srcHi, hiVal) &&
              (sameValue(mid.srcLo, loVal) || (prevLoVal !== undefined && sameValue(mid.srcLo, prevLoVal))) &&
              mid.dstHi.kind === "vreg" && (uses.get(mid.dstHi.id) ?? 0) === 0) {
            intermediates.push(mid); hiVal = mid.dstLo; tracked.push({ val: hiVal, def: mid });
          } else if (isPureSetup(mid.kind)) {
            const eff = instEffects(mid);
            if (eff.uses.some(u => sameValue(u, loVal) || sameValue(u, hiVal)) ||
                eff.defs.some(d => sameValue(d, cand.leftLo) || sameValue(d, cand.rightLo) || sameValue(d, loVal) || sameValue(d, hiVal))) {
              ok = false; break;
            }
          } else {
            ok = false; break;
          }
        }
        const allowedUsers = new Set<LirInst>([...intermediates, call]);
        if (ok && sameValue(loVal, axArg) && sameValue(hiVal, dxArg) &&
            exclusiveValues(tracked, allowedUsers)) {
          skipped.add(cand);
          if (leftInfo.load) skipped.add(leftInfo.load);
          if (rightInfo.load) skipped.add(rightInfo.load);
          for (const mid of intermediates) skipped.add(mid);
          deferredMulWideRegArgs.set(call, { inst: cand, left: leftInfo.mem, right: rightInfo.mem });
        }
        break;
      }
    }
    // Defer a contiguous suffix of pure register-argument loads (and optional
    // immediate frame-slot copies of those register arguments) across stack
    // pushes on `far-callee` mixed-ABI calls (Borland C pushes stack args
    // before loading/saving register args).
    if (!preservesLegacyLirEncoding(lir)) for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || stagedCopies.has(call) ||
          (call.stage !== "after-push" && (call.callLayout.cleanup !== "callee" || !call.callLayout.registers.length)) ||
          !call.callLayout.stackParamCount ||
          deferredMulWideRegArgs.has(call) ||
          deferredByteRegArgs.has(call) || deferredShiftRegArgs.has(call)) continue;
      const regCount = call.callLayout.registers.length;
      const foldsForCall = selectedCallArgs.get(call) ?? [];
      const foldedArgVregs = new Set<number>();
      for (const f of foldsForCall) {
        if (f.kind === "load-global" && f.dst.kind === "vreg") foldedArgVregs.add(f.dst.id);
        else if (f.kind === "near-to-far") {
          if (f.dstLo.kind === "vreg") foldedArgVregs.add(f.dstLo.id);
          if (f.dstHi.kind === "vreg") foldedArgVregs.add(f.dstHi.id);
        }
      }
      const stackArgOperands = call.args.slice(regCount)
        .filter(a => !(a.kind === "vreg" && foldedArgVregs.has(a.id)))
        .map(a => value(a));
      const regArgIndex = (v: LirVal): number => {
        for (let k = 0; k < regCount; k++) {
          if (sameValue(call.args[k], v)) return k;
        }
        return -1;
      };
      // Check shared multi-op callee reg-arg setup suffix (matched with allocate.ts).
      if (!deferredEsLoadArgs.has(call)) {
        const multiExcluded = new Set<LirInst>([...(selectedCallArgs.get(call) ?? [])]);
        for (const bInst of block.insts) {
          const p = rtlPlans.get(bInst);
          if (p) for (const s of p.sliceSet) multiExcluded.add(s);
        }
        const ownRtlSliceSet = rtlPlans.get(call)?.sliceSet;
        const multiStart = deferredCalleeRegSetupStart(lir, block, i, multiExcluded, uses, ownRtlSliceSet, hints, deferredEsSaveInsts);
        if (multiStart < i) {
          const multiSteps: { inst: LirInst; dst: MirOperand; src: MirOperand; setEs?: true; emitNormal?: true; specialFn?: () => void; form?: Form }[] = [];
          const multiDeferred = new Set<number>();
          const preloadedRegs = new Set<number>();
          for (let k = multiStart; k < i; k++) {
            const cand = block.insts[k];
            if (skipped.has(cand) || ownRtlSliceSet?.has(cand)) continue;
            if (cand.kind === "intrinsic" && cand.name === "dos_set_es") {
              multiSteps.push({ inst: cand, dst: sreg("es"), src: value(cand.args[0]), setEs: true });
            } else if (cand.kind === "intrinsic" && cand.name === "dos_es_load16" && cand.dst) {
              const dstOp = value(cand.dst);
              let mem = explicitEsMem.get(cand);
              if (!mem) {
                const baseOp = value(cand.args[0]);
                if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
                  mem = { kind: "mem", width: 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
                }
              }
              if (mem) multiSteps.push({ inst: cand, dst: dstOp, src: mem });
              else multiSteps.push({ inst: cand, dst: dstOp, src: dstOp, emitNormal: true });
              const ri = regArgIndex(cand.dst);
              if (ri >= 0) multiDeferred.add(ri);
            } else {
              const cf = formFor("hintNodeId" in cand ? cand.hintNodeId : undefined, cand.origin.nodeId);
              if (cand.kind === "mov" && cand.src.kind === "imm" && cand.src.value === 0 && cf === "sub-zero") {
                const taken = takeForm(cand.hintNodeId, cand.origin.nodeId);
                multiSteps.push({ inst: cand, dst: value(cand.dst), src: value(cand.src), form: taken });
              } else if (cand.kind === "load-global" && !cand.volatile && cand.width === 2 &&
                  value(cand.dst).kind === "mem" && regArgIndex(cand.dst) >= 0) {
                const ri = regArgIndex(cand.dst);
                const targetReg = reg(call.callLayout.registers[ri] as Reg16);
                const dstMem = value(cand.dst) as MirMemOperand;
                const srcMem: MirMemOperand = { kind: "mem", width: 2, disp: cand.address };
                const remainingLater = block.insts.slice(k + 1, i).some(x =>
                  !skipped.has(x) && !ownRtlSliceSet?.has(x) &&
                  instEffects(x).defs.some(d => overlaps(value(d), targetReg)));
                multiSteps.push({
                  inst: cand, dst: dstMem, src: srcMem, emitNormal: true,
                  specialFn: () => { move(targetReg, srcMem); move(dstMem, targetReg); },
                });
                multiDeferred.add(ri);
                if (!remainingLater) preloadedRegs.add(ri);
              } else {
                const folded = cand.kind === "alu" ? foldedAlu.get(cand) : undefined;
                const ea = cand.kind === "load-ind" ? indexed.get(cand) : undefined;
                const emitFn = special.get(cand) ??
                  (ea && cand.kind === "load-ind" ? () => move(value(cand.dst), ea)
                    : folded && cand.kind === "alu" ? () => {
                        const idxMem = indexed.get(folded.load);
                        if (idxMem) selectAlu(cand, takeForm(cand.hintNodeId, cand.origin.nodeId),
                          folded.rmw ? { dst: idxMem, left: idxMem, right: folded.rhs } : { left: folded.rhs, right: idxMem });
                        else withFoldMem(folded.load, [folded.rhs, ...(!folded.rmw ? [value(cand.dst)] : [])], mem =>
                          selectAlu(cand, takeForm(cand.hintNodeId, cand.origin.nodeId),
                            folded.rmw ? { dst: mem, left: mem, right: folded.rhs } : { left: folded.rhs, right: mem }));
                      }
                    : undefined);
                multiSteps.push({ inst: cand, dst: reg("ax"), src: reg("ax"), emitNormal: true, specialFn: emitFn });
              }
              for (const d of instEffects(cand).defs) {
                const ri = regArgIndex(d);
                if (ri >= 0) multiDeferred.add(ri);
              }
            }
          }
          if (multiSteps.length) {
            for (const step of multiSteps) { skipped.add(step.inst); if (!step.emitNormal) special.delete(step.inst); }
            deferredRegArgSetup.set(call, { steps: multiSteps, deferredArgIndices: multiDeferred, preloadedRegIndices: preloadedRegs });
            continue;
          }
        }
      }
      if (call.callLayout.cleanup !== "callee" || !regCount) continue;
      const ownRtlForFallback = rtlPlans.get(call);
      if (ownRtlForFallback &&
          (preservesLegacyLirEncoding(lir) || call.callLayout.cleanup !== "callee" || call.callLayout.registers.length < 2)) continue;
      if (ownRtlForFallback) {
        for (const sl of ownRtlForFallback.argSlices) {
          for (const si of sl.insts) {
            for (const u of instEffects(si).uses) stackArgOperands.push(value(u));
          }
        }
      }
      const collected: { inst: LirInst; dst: MirOperand; src: MirOperand; setEs?: true; form?: Form }[] = [];
      const deferredIndices = new Set<number>();
      const writtenFrameDisps = new Set<number>();
      const writtenRegLanes = new Set<RegLane>();
      const esLoadBases = new Set<Reg16>();
      let esUsed = false;
      for (let j = i - 1; j >= 0; j--) {
        const cand = block.insts[j];
        if (skipped.has(cand)) {
          if (esUsed && cand.kind === "intrinsic" && (cand.name === "dos_es_load16" || cand.name === "dos_es_load8" || cand.name === "dos_get_es")) {
            esUsed = false;
            break;
          }
          continue;
        }
        const candForm = formFor("hintNodeId" in cand ? cand.hintNodeId : undefined, cand.origin.nodeId);
        const allowZeroForm = cand.kind === "mov" && cand.src.kind === "imm" && cand.src.value === 0 && candForm === "sub-zero";
        const allowMoffsForm = cand.kind === "load-global" && candForm === "moffs";
        if (hasMemoryHint(cand) && !allowZeroForm && !allowMoffsForm) break;
        if (cand.kind === "intrinsic" && cand.name === "dos_es_load16" && cand.dst &&
            (!special.has(cand) || explicitEsMem.has(cand))) {
          const k = regArgIndex(cand.dst);
          const dstOp = value(cand.dst);
          let mem = explicitEsMem.get(cand);
          if (!mem && !special.has(cand)) {
            const baseOp = value(cand.args[0]);
            if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
              mem = { kind: "mem", width: 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
            }
          }
          if (k >= 0 && dstOp.kind === "reg16" && dstOp.reg === call.callLayout.registers[k] && mem) {
            collected.push({ inst: cand, dst: dstOp, src: mem });
            deferredIndices.add(k);
            for (const l of operandLanes(dstOp)) writtenRegLanes.add(l);
            if (mem.base) esLoadBases.add(mem.base);
            esUsed = true;
            continue;
          }
          break;
        }
        if (special.has(cand)) break;
        if (cand.kind === "intrinsic" && cand.name === "dos_set_es" && esUsed && !deferredEsLoadArgs.has(call)) {
          const segSrc = value(cand.args[0]);
          if (segSrc.kind === "reg16" || (segSrc.kind === "mem" && segSrc.base === "bp" && !segSrc.index && segSrc.width === 2)) {
            collected.push({ inst: cand, dst: sreg("es"), src: segSrc, setEs: true });
            esUsed = false;
            continue;
          }
          break;
        }
        if (cand.kind === "mov" && cand.dst.width === 2 && cand.src.width === 2) {
          const dstOp = value(cand.dst), srcOp = value(cand.src);
          if (allowZeroForm) {
            const kZero = regArgIndex(cand.dst);
            if (kZero >= 0 && dstOp.kind === "reg16" && dstOp.reg === call.callLayout.registers[kZero]) {
              const taken = takeForm(cand.hintNodeId, cand.origin.nodeId);
              collected.push({ inst: cand, dst: dstOp, src: srcOp, form: taken });
              deferredIndices.add(kZero);
              for (const l of operandLanes(dstOp)) writtenRegLanes.add(l);
              continue;
            }
          }
          const kRegDst = regArgIndex(cand.dst);
          if (kRegDst >= 0 && dstOp.kind === "reg16" && dstOp.reg === call.callLayout.registers[kRegDst] &&
              (srcOp.kind === "imm" || (srcOp.kind === "mem" && srcOp.base === "bp" && !srcOp.index && !writtenFrameDisps.has(srcOp.disp)))) {
            collected.push({ inst: cand, dst: dstOp, src: srcOp });
            deferredIndices.add(kRegDst);
            for (const l of operandLanes(dstOp)) writtenRegLanes.add(l);
            continue;
          }
          if (dstOp.kind === "reg16" && srcOp.kind === "reg16" &&
              (esLoadBases.has(dstOp.reg) ||
               ((dstOp.reg === "si" || dstOp.reg === "di") &&
                !operandLanes(srcOp).some(l => writtenRegLanes.has(l)) &&
                !stackArgOperands.some(s => overlaps(dstOp, s))))) {
            collected.push({ inst: cand, dst: dstOp, src: srcOp });
            esLoadBases.delete(dstOp.reg);
            for (const l of operandLanes(dstOp)) writtenRegLanes.add(l);
            continue;
          }
          const k = regArgIndex(cand.src);
          if (k >= 0 && !deferredIndices.has(k) && dstOp.kind === "mem" && dstOp.base === "bp" && !dstOp.index &&
              srcOp.kind === "reg16" && srcOp.reg === call.callLayout.registers[k] &&
              !stackArgOperands.some(s => same(s, dstOp))) {
            collected.push({ inst: cand, dst: dstOp, src: srcOp });
            writtenFrameDisps.add(dstOp.disp);
            continue;
          }
          break;
        }
        if ((cand.kind === "load-ind" || cand.kind === "load-global") && !cand.volatile &&
            (cand.width === 2 || (!preservesLegacyLirEncoding(lir) && cand.kind === "load-global" && cand.width === 1))) {
          const k = regArgIndex(cand.dst);
          const dstOp = value(cand.dst);
          const mem = cand.kind === "load-ind" ? (indexed.get(cand) ?? directMem(cand)) : directMem(cand);
          const regMatch = cand.width === 2
            ? (dstOp.kind === "reg16" && dstOp.reg === call.callLayout.registers[k])
            : (dstOp.kind === "reg8" && dstOp.reg === REG16_LOW8[call.callLayout.registers[k] as Reg16]);
          if (k >= 0 && regMatch &&
              mem && (!mem.base || (mem.base === "bp" && !mem.index)) &&
              !(mem.base === "bp" && writtenFrameDisps.has(mem.disp))) {
            if (allowMoffsForm) takeForm(cand.hintNodeId, cand.origin.nodeId);
            collected.push({ inst: cand, dst: dstOp, src: mem });
            deferredIndices.add(k);
            for (const l of operandLanes(dstOp)) writtenRegLanes.add(l);
            continue;
          }
        }
        break;
      }
      if (deferredIndices.size > 0 &&
          !stackArgOperands.some(s => operandLanes(s).some(l => writtenRegLanes.has(l)))) {
        collected.reverse();
        for (const step of collected) { skipped.add(step.inst); special.delete(step.inst); }
        deferredRegArgSetup.set(call, { steps: collected, deferredArgIndices: deferredIndices });
      }
    }
    // Defer a 16->32 sign extension (`mov ax, [bp-N]; cwd`) feeding (ax, dx)
    // of a `far-callee` mixed-ABI call to right after stack pushes.
    if (!preservesLegacyLirEncoding(lir)) for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || stagedCopies.has(call) || call.callLayout.cleanup !== "callee" ||
          (call.callLayout.registers.length !== 2 && call.callLayout.registers.length !== 3) ||
          !call.callLayout.stackParamCount ||
          rtlPlans.has(call) || deferredMulWideRegArgs.has(call) || deferredRegArgSetup.has(call)) continue;
      const axIdx = call.callLayout.registers.indexOf("ax"), dxIdx = call.callLayout.registers.indexOf("dx");
      if (axIdx < 0 || dxIdx < 0) continue;
      const axArg = call.args[axIdx], dxArg = call.args[dxIdx];
      // A third word argument can follow CWD if neither AX nor DX holds
      // its source and it needs no special address/form staging.
      if (call.callLayout.registers.length === 3 && (formFor(call.origin.nodeId) && formFor(call.origin.nodeId) !== "far" ||
          call.args.slice(0, 3).some((arg, k) =>
            k !== axIdx && k !== dxIdx && (arg.width !== 2 || isStackArrayVal(arg) ||
              overlaps(value(arg), reg("ax")) || overlaps(value(arg), reg("dx")) ||
              hints.listForNode(call.registerArgNodeIds?.[k] ?? 0).length)))) continue;
      for (let j = i - 1; j >= 0; j--) {
        const cand = block.insts[j];
        if (cand.kind === "call" || cand.kind === "intrinsic" || cand.kind === "store-global" || cand.kind === "store-ind" || cand.kind === "store-far") break;
        if (cand.kind !== "sext16to32" || skipped.has(cand) || special.has(cand) || hasMemoryHint(cand)) continue;
        const srcOp = value(cand.src);
        if (srcOp.kind !== "mem" || srcOp.base !== "bp" || srcOp.index || srcOp.width !== 2) break;
        if (!sameValue(cand.src, axArg) && !sameValue(cand.dstLo, axArg)) break;
        const intermediates: LirInst[] = [];
        let hiVal: LirVal = cand.dstHi;
        let ok = true;
        for (let k = j + 1; k < i; k++) {
          const mid = block.insts[k];
          if (skipped.has(mid)) continue;
          if (mid.kind === "shift-pair" && mid.count === 16 && mid.op !== "shl" &&
              sameValue(mid.srcHi, hiVal) && sole(hiVal, mid.srcHi) &&
              mid.dstLo.kind === "vreg" && mid.dstHi.kind === "vreg" && (uses.get(mid.dstHi.id) ?? 0) === 0) {
            intermediates.push(mid); hiVal = mid.dstLo;
          } else if (mid.kind === "mov" && mid.dst.kind === "vreg" && sameValue(mid.src, hiVal) && sole(hiVal, mid.src)) {
            intermediates.push(mid); hiVal = mid.dst;
          } else if (mid.kind === "near-to-far") {
            continue;
          } else {
            ok = false; break;
          }
        }
        if (ok && sameValue(hiVal, dxArg) && (hiVal.kind !== "vreg" || uses.get(hiVal.id) === 1) &&
            (cand.dstLo.kind !== "vreg" || (uses.get(cand.dstLo.id) ?? 0) <= (sameValue(cand.dstLo, axArg) ? 1 : 0) +
              (intermediates.some(m => m.kind === "shift-pair" && sameValue(m.srcLo, cand.dstLo)) ? 1 : 0))) {
          skipped.add(cand);
          for (const mid of intermediates) skipped.add(mid);
          deferredSextRegArgs.set(call, { inst: cand, src: srcOp });
        }
        break;
      }
    }
    for (let i = 0; i + 2 < block.insts.length; i++) {
      const fold = globalAluPairFold(lir, block, i, hints, uses);
      if (!fold || [fold.lo, fold.hi, fold.pair].some(x => skipped.has(x) || special.has(x))) continue;
      const { lo, hi, pair, side } = fold;
      skipped.add(lo); skipped.add(hi);
      special.set(pair, () => selectAluPair(pair, { side,
        lo: { kind: "mem", width: 2, disp: lo.address },
        hi: { kind: "mem", width: 2, disp: hi.address } }));
    }
    // Fold `[alu-pair add|sub, mov leftLo, dstLo, mov leftHi, dstHi]` with
    // `[bp+disp]` RHS (from frame var or immediately preceding `load-ind` pair)
    // directly into `add/sub leftLo, [bp+disp]; adc/sbb leftHi, [bp+disp+2]`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const pair = block.insts[i], wbLo = block.insts[i + 1], wbHi = block.insts[i + 2];
      if (pair.kind !== "alu-pair" || (pair.op !== "add" && pair.op !== "sub") ||
          wbLo.kind !== "mov" || wbHi.kind !== "mov" ||
          !sole(pair.dstLo, wbLo.src) || !sole(pair.dstHi, wbHi.src) ||
          !sameValue(wbLo.dst, pair.leftLo) || !sameValue(wbHi.dst, pair.leftHi) ||
          [pair, wbLo, wbHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const lLo = value(pair.leftLo), lHi = value(pair.leftHi);
      const rLo = value(pair.rightLo), rHi = value(pair.rightHi);
      const isBpWord = (op: MirOperand): op is MirMemOperand =>
        op.kind === "mem" && op.base === "bp" && !op.index && op.width === 2;
      if ((isBpWord(lLo) || isRegister(lLo)) && (isBpWord(lHi) || isRegister(lHi)) &&
          (isBpWord(lLo) || isBpWord(lHi)) && !same(lLo, lHi) && !overlaps(lLo, rHi)) {
        skipped.add(pair); skipped.add(wbLo);
        special.set(wbHi, () => {
          const emitHalf = (op: "add" | "sub" | "adc" | "sbb", dst: MirOperand, rhs: MirOperand, keep: readonly MirOperand[]) => {
            if (dst.kind !== "mem" || rhs.kind !== "mem") { emit(op, [dst, rhs]); return; }
            scratch(2, keep, tmp => { move(tmp, rhs); emit(op, [dst, tmp]); });
          };
          emitHalf(pair.op, lLo, rLo, [lHi, rHi]);
          emitHalf(pair.op === "add" ? "adc" : "sbb", lHi, rHi, []);
        });
        continue;
      }
      if (!isRegister(lLo) || !isRegister(lHi)) continue;
      if ((rLo.kind === "imm" && rHi.kind === "imm") ||
          (pair.op === "add" && isImm(rHi, 0) && (isRegister(rLo) || rLo.kind === "mem"))) {
        skipped.add(pair); skipped.add(wbLo);
        special.set(wbHi, () => {
          const prevZeroHigh = !preservesLegacyLirEncoding(lir) && pair.op === "add" &&
            lHi.kind === "reg16" && isImm(rHi, 0) && rLo.kind === "imm" && rLo.value > 0 && rLo.value <= 127 &&
            insts.at(-1)?.op === "mov" && same(insts.at(-1)!.operands[0], lHi) &&
            isImm(insts.at(-1)!.operands[1], 0);
          if (prevZeroHigh) {
            insts.pop();
            emit("sub", [lHi, lHi], defaultRegDir === "r" ? { dir: "r" } : undefined);
          }
          emit(pair.op, [lLo, rLo]);
          emit(pair.op === "add" ? "adc" : "sbb", [lHi, prevZeroHigh ? lHi : rHi]);
        });
        continue;
      }
      let mLo: MirMemOperand | undefined, mHi: MirMemOperand | undefined;
      let ldLo: LirInst | undefined, ldHi: LirInst | undefined;
      let farPair: { lo: Extract<LirInst, { kind: "load-far" }>; hi: Extract<LirInst, { kind: "load-far" }> } | undefined;
      if (isBpWord(rLo) && isBpWord(rHi)) {
        mLo = rLo; mHi = rHi;
      } else if (i >= 2) {
        const cLo = block.insts[i - 2], cHi = block.insts[i - 1];
        if (cLo.kind === "load-ind" && cHi.kind === "load-ind" &&
            !cLo.volatile && !cHi.volatile && cLo.width === 2 && cHi.width === 2 &&
            sole(cLo.dst, pair.rightLo) && sole(cHi.dst, pair.rightHi) &&
            ![cLo, cHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
          const imLo = indexed.get(cLo) ?? directMem(cLo);
          const imHi = indexed.get(cHi) ?? directMem(cHi);
          if (imLo && imHi && imLo.base === "bp" && imHi.base === "bp" && !imLo.index && !imHi.index) {
            mLo = imLo; mHi = imHi; ldLo = cLo; ldHi = cHi;
          }
        } else if (cLo.kind === "load-far" && cHi.kind === "load-far" &&
            cLo.width === 2 && cHi.width === 2 &&
            sameValue(cLo.off, cHi.off) && sameValue(cLo.seg, cHi.seg) &&
            sole(cLo.dst, pair.rightLo) && sole(cHi.dst, pair.rightHi) &&
            ![cLo, cHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
          farPair = { lo: cLo, hi: cHi };
        } else if (cLo.kind === "intrinsic" && cLo.name === "dos_es_load16" &&
            cHi.kind === "intrinsic" && cHi.name === "dos_es_load16" &&
            cLo.dst && cHi.dst && sole(cLo.dst, pair.rightLo) && sole(cHi.dst, pair.rightHi) &&
            ![cLo, cHi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
          const imLo = explicitEsMem.get(cLo);
          const imHi = explicitEsMem.get(cHi);
          if (imLo && imHi && imLo.seg === "es" && imHi.seg === "es") {
            mLo = imLo; mHi = imHi; ldLo = cLo; ldHi = cHi;
          }
        }
      }
      if (farPair) {
        skipped.add(farPair.lo); skipped.add(farPair.hi);
        skipped.add(pair); skipped.add(wbLo);
        special.set(wbHi, () => {
          selectFar(farPair!.lo, memLo => {
            emit(pair.op, [lLo, memLo]);
            emit(pair.op === "add" ? "adc" : "sbb", [lHi, { ...memLo, disp: farPair!.hi.disp }]);
          }, undefined, [lLo, lHi]);
        });
        continue;
      }
      if (!mLo || !mHi) {
        if (isRegister(rLo) && isRegister(rHi) && !same(lLo, lHi) &&
            !overlaps(lLo, rHi) && !overlaps(lLo, rLo) && !overlaps(lHi, rLo)) {
          skipped.add(pair); skipped.add(wbLo);
          special.set(wbHi, () => {
            emit(pair.op, [lLo, rLo]);
            emit(pair.op === "add" ? "adc" : "sbb", [lHi, rHi]);
          });
        }
        continue;
      }
      if (ldLo) skipped.add(ldLo);
      if (ldHi) skipped.add(ldHi);
      skipped.add(pair); skipped.add(wbLo);
      special.set(wbHi, () => {
        emit(pair.op, [lLo, mLo!]);
        emit(pair.op === "add" ? "adc" : "sbb", [lHi, mHi!]);
      });
    }
    // In-place wide negation uses the low word's borrow to adjust
    // the high word before negating it. The three contiguous LIR
    // instructions have no intervening aliasing operation, so even an
    // address-taken frame pair is safe here.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [neg, lo, hi] = block.insts.slice(i, i + 3);
      if (neg.kind !== "alu-pair" || neg.op !== "sub" ||
          !isImm(value(neg.leftLo), 0) || !isImm(value(neg.leftHi), 0) ||
          lo.kind !== "mov" || hi.kind !== "mov" ||
          !sole(neg.dstLo, lo.src) || !sole(neg.dstHi, hi.src) ||
          !sameValue(lo.dst, neg.rightLo) || !sameValue(hi.dst, neg.rightHi) ||
          lo.dst.kind !== "var" || hi.dst.kind !== "var" ||
          [neg, lo, hi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const low = value(lo.dst), high = value(hi.dst);
      const loId = lo.dst.varId, hiId = hi.dst.varId;
      const pair = [...(lir.wideVars ?? [])].find(([, p]) =>
        !p.farPointer && p.loVarId === loId && p.hiVarId === hiId);
      if (!pair ||
          lir.vars.find(v => v.id === pair[1].loVarId)?.isParam ||
          low.kind !== "mem" || high.kind !== "mem" ||
          low.base !== "bp" || high.base !== "bp" || low.index || high.index ||
          low.width !== 2 || high.width !== 2 || low.disp >= 0 || high.disp !== low.disp + 2) continue;
      skipped.add(neg); skipped.add(lo);
      special.set(hi, () => {
        emit("neg", [low]);
        emit("adc", [high, imm(0)]);
        emit("neg", [high]);
      });
    }
    // In-place `local32 <<= 1` on a private frame pair shifts the low
    // word in memory and rotates its carry into the high word.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [sh, lo, hi] = block.insts.slice(i, i + 3);
      if (sh.kind !== "shift-pair" || sh.op !== "shl" || sh.count !== 1 ||
          lo.kind !== "mov" || hi.kind !== "mov" ||
          !sole(sh.dstLo, lo.src) || !sole(sh.dstHi, hi.src) ||
          !sameValue(lo.dst, sh.srcLo) || !sameValue(hi.dst, sh.srcHi) ||
          lo.dst.kind !== "var" || hi.dst.kind !== "var" ||
          [sh, lo, hi].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const low = value(lo.dst), high = value(hi.dst);
      const loId = lo.dst.varId, hiId = hi.dst.varId;
      const isFramePair = low.kind === "mem" && high.kind === "mem" &&
          low.base === "bp" && high.base === "bp" && !low.index && !high.index &&
          low.width === 2 && high.width === 2 && low.disp < 0 && high.disp === low.disp + 2;
      const isRegPair = low.kind === "reg16" && high.kind === "reg16" && low.reg !== high.reg;
      if (![...(lir.wideVars?.values() ?? [])].some(p => !p.farPointer && p.loVarId === loId && p.hiVarId === hiId) ||
          (!isFramePair && !isRegPair)) continue;
      skipped.add(sh); skipped.add(lo);
      special.set(hi, () => {
        emit("shl", [low, imm(1)]);
        emit("rcl", [high, imm(1)]);
      });
    }
    // Fold `[intrinsic(dos_make_far_ptr, [seg, off] -> dLo, dHi), mov(vLo, dLo), mov(vHi, dHi)]`
    // (or hi-first `order=rtl`: `[..., mov(vHi, dHi), mov(vLo, dLo)]`)
    // directly into `move(vLo, off); move(vHi, seg)` without staging through a temp register pair.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const mk = block.insts[i], m1 = block.insts[i + 1], m2 = block.insts[i + 2];
      if (mk.kind !== "intrinsic" || (mk.name !== "dos_make_far_ptr" && mk.name !== "casm_make32") || !mk.dst || !mk.dstHi ||
          m1.kind !== "mov" || m2.kind !== "mov" ||
          [mk, m1, m2].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const loFirst = sole(mk.dst, m1.src) && sole(mk.dstHi, m2.src);
      const hiFirst = sole(mk.dstHi, m1.src) && sole(mk.dst, m2.src);
      if (!loFirst && !hiFirst) continue;
      const d1 = value(m1.dst), d2 = value(m2.dst);
      const s1 = value(loFirst ? mk.args[1] : mk.args[0]), s2 = value(loFirst ? mk.args[0] : mk.args[1]);
      if ((d1.kind === "mem" && s1.kind === "mem") || (d2.kind === "mem" && s2.kind === "mem") ||
          overlaps(d1, s2)) continue;
      skipped.add(mk); skipped.add(m1);
      special.set(m2, () => {
        move(d1, s1);
        move(d2, s2);
      });
    }
    // Fold high-word extraction `[shift-pair(16, hiDead), mov(dst, shift.dstLo)]`
    // directly into `move(dst, shift.srcHi)` (e.g. `mov [bp-2], dx` instead of
    // staging through `ax`). Runs after deferredMulWideRegArgs so `mul-wide`
    // register-arg chains can consume the `shift-pair` first.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [sh, mv] = block.insts.slice(i, i + 2);
      if (sh.kind !== "shift-pair" || sh.count !== 16 || sh.op === "shl" ||
          sh.dstHi.kind !== "vreg" || (uses.get(sh.dstHi.id) ?? 0) !== 0 ||
          mv.kind !== "mov" || mv.dst.width !== 2 || !sole(sh.dstLo, mv.src) ||
          [sh, mv].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const dst = value(mv.dst), srcHi = value(sh.srcHi);
      if (dst.kind === "mem" && srcHi.kind === "mem") continue;
      skipped.add(sh);
      special.set(mv, () => move(dst, srcHi));
    }
    // For explicit `order=rtl` calls with trailing immediate stack args
    // immediately preceded by a multi-instruction 32-bit argument setup in
    // the same block, emit the trailing `push imm` before that setup (matching
    // Borland C right-to-left push order). Safe because `push imm` only
    // adjusts SP below BP and no intervening instruction calls or reads SP.
    if (!preservesLegacyLirEncoding(lir)) for (let ci = 0; ci < block.insts.length; ci++) {
      const call = block.insts[ci];
      if (call.kind !== "call" || call.indirect) continue;
      const plan = rtlPlans.get(call);
      if (!plan) continue;
      const hasExplicitRtl = hints.listForNode(call.origin.nodeId).some(h => h.key === "order" && h.value === "rtl");
      if (!hasExplicitRtl) continue;
      const regCount = call.callLayout.registers.length;
      const trailingImms: number[] = [];
      let k = call.args.length - 1;
      while (k >= regCount && call.args[k].kind === "imm") {
        const sl = plan.argSlices.find(s => s.argIndex === k);
        if (!sl || sl.insts.length > 0) break;
        trailingImms.push(k);
        k--;
      }
      if (trailingImms.length === 0 || k - 1 < regCount) continue;
      const hiArg = call.args[k], loArg = call.args[k - 1];
      if (hiArg.kind !== "var" || loArg.kind !== "var") continue;
      const isWidePair = !!lir.wideVars && [...lir.wideVars.values()].some(
        p => p.loVarId === loArg.varId && p.hiVarId === hiArg.varId);
      if (!isWidePair) continue;
      if (plan.argSlices.some(s => (s.argIndex === k || s.argIndex === k - 1) && s.insts.length > 0)) continue;
      // Find the earliest instruction in the same basic block after the last
      // call/intrinsic (and outside earlier call RTL slices) that starts this
      // argument's setup.
      let barrier = -1;
      for (let j = ci - 1; j >= 0; j--) {
        const cand = block.insts[j];
        if (cand.kind === "call" || cand.kind === "intrinsic") { barrier = j; break; }
      }
      let hasAluPairForArg = false;
      for (let j = ci - 1; j > barrier; j--) {
        const cand = block.insts[j];
        if (cand.kind === "alu-pair" &&
            ((sameValue(cand.leftLo, loArg) && sameValue(cand.leftHi, hiArg)) ||
             (sameValue(cand.dstLo, loArg) && sameValue(cand.dstHi, hiArg)))) {
          hasAluPairForArg = true;
          break;
        }
      }
      if (!hasAluPairForArg) continue;
      let startIdx = barrier + 1;
      while (startIdx < ci && (skipped.has(block.insts[startIdx]) || plan.sliceSet.has(block.insts[startIdx]))) startIdx++;
      if (startIdx >= ci) continue;
      const anchor = block.insts[startIdx];
      hoistedCallImmArgs.set(call, new Set(trailingImms));
      const list = hoistedImmPushesBefore.get(anchor) ?? [];
      list.push({ call, argIndices: trailingImms });
      hoistedImmPushesBefore.set(anchor, list);
    }
    // The bit discarded by a one-bit logical right shift is exactly
    // CF. When the captured bit is used only by the immediate branch,
    // avoid materializing it and testing it separately.
    let shiftCarryBranch = false;
    if (!preservesLegacyLirEncoding(lir) && block.term.kind === "branch-cmp" &&
        (block.term.op === "==" || block.term.op === "!=") && isImm(value(block.term.right), 0) &&
        ![block.term.compareNodeId, block.term.controlNodeId].some(n => n !== undefined &&
          hints.listForNode(n).some(h => h.key === "form" || h.key === "flags")) &&
        !diamondHoisted.byEntry.has(id)) {
      const [mask, shift] = block.insts.slice(-2);
      if (mask?.kind === "alu" && mask.op === "&" && shift?.kind === "shift" &&
          shift.op === "shr" && isImm(value(shift.count), 1) &&
          sameValue(mask.dst, block.term.left) && sameValue(shift.dst, shift.value) &&
          (sameValue(mask.left, shift.value) && isImm(value(mask.right), 1) ||
           sameValue(mask.right, shift.value) && isImm(value(mask.left), 1)) &&
          shift.dst.width === 2 && value(shift.dst).kind === "reg16" &&
          ![mask, shift].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x) ||
            foldedAlu.has(x) || hoistedImmPushesBefore.has(x)) &&
          (sole(mask.dst, block.term.left) || mask.dst.kind === "var" &&
            !taken.has(mask.dst.varId) && privateWord(mask.dst, value(mask.dst)) &&
            !alloc.liveOut.get(id)?.has("v:" + mask.dst.varId)) &&
          !sameValue(mask.dst, shift.dst)) {
        skipped.add(mask);
        shiftCarryBranch = true;
      }
    }
    startBlock(block.label);
    const entryEs = esAtEntry.get(id) ?? unknownEs;
    currentEs = entryEs.proof;
    esDefined = entryEs.defined;
    explicitEsLive = entryEs.explicit && (explicitEsNeededAtEntry.get(id) === true);
    if (!preservesLegacyLirEncoding(lir) && !explicitEsLive) {
      const preds = predecessors.get(id) ?? [];
      const multiPredReuseOptIn = preds.length >= 2 && block.insts.some(bi =>
        (bi.kind === "call" && bi.stage === "after-push") ||
        ((bi.kind === "load-far" || bi.kind === "store-far") &&
          ((bi.hintNodeId !== undefined && hints.peek("select", bi.hintNodeId, "seg") === "reuse") ||
           hints.peek("select", bi.origin.nodeId, "seg") === "reuse")));
      if ((preds.length === 1 || multiPredReuseOptIn) && preds.every(p => farBaseCacheOut.has(p))) {
        const first = farBaseCacheOut.get(preds[0]);
        if (first && preds.every(p => {
          const c = farBaseCacheOut.get(p);
          return !!c && c.base.reg === first.base.reg && same(c.off, first.off) && same(c.seg, first.seg) &&
            (c.key === first.key || (c.privateFrame && first.privateFrame) || (c.globalPair && first.globalPair));
        })) {
          farBaseCache = first;
        }
      }
    }
    origin = undefined;
    live = EMPTY_LIVE;
    if (index === 0) prologue();
    else prologueStackCopies.clear();
    const hoistedEntryPush = hoistedBlockEntryAddrPush.get(id);
    if (hoistedEntryPush) {
      origin = hoistedEntryPush.origin;
      emit("lea", [reg("ax"), hoistedEntryPush.mem]);
      emit("push", [reg("ax")]);
    }
    const blockBodyStart = insts.length;
    let lastEmittedLir: LirInst | undefined;
    const f51dMirStart = new Map<LirInst, number>();
    const allBlockDiamondEntries = diamondHoisted.byEntry.get(id);
    const emitDiamondEntry = (entry: NonNullable<typeof allBlockDiamondEntries>[number], liveAfter: ReadonlySet<RegLane>) => {
      origin = entry.call.origin;
      const callPushForm = formFor(entry.call.origin.nodeId);
      const defaultPushForm = callPushForm === "imm8" || callPushForm === "imm16" ? callPushForm : undefined;
      const afterHoistedInst = new Map<LirInst, ReadonlySet<RegLane>>();
      const afterHoistedPush = new Map<number, ReadonlySet<RegLane>>();
      if (entry.pureSlices.size) {
        // Mirror the allocator's relocated steps. In particular, do not
        // reserve the lanes of a future temporary before it is defined.
        const pending = new Set(liveAfter);
        for (const ai of [...entry.argIndices].reverse()) {
          if (entry.globalLoads.has(ai)) continue;
          afterHoistedPush.set(ai, new Set(pending));
          for (const lane of operandLanes(value(entry.call.args[ai]))) pending.add(lane);
          for (const n of [...(entry.pureSlices.get(ai) ?? [])].reverse()) {
            afterHoistedInst.set(n, new Set(pending));
            const eff = instEffects(n);
            for (const d of eff.defs) {
              const op = value(d);
              if (isRegister(op)) for (const lane of operandLanes(op)) pending.delete(lane);
            }
            for (const u of eff.uses)
              for (const lane of operandLanes(value(u))) pending.add(lane);
          }
        }
      }
      for (const ai of entry.argIndices) {
        const load = entry.globalLoads.get(ai);
        if (load) {
          emit("push", [{ kind: "mem", width: 2, disp: load.address }]);
          continue;
        }
        const argVal = entry.call.args[ai];
        const slice = entry.pureSlices.get(ai);
        if (slice) {
          for (const n of slice) {
            origin = n.origin;
            live = afterHoistedInst.get(n) ?? EMPTY_LIVE;
            selectInst(n);
          }
          origin = entry.call.origin;
        }
        live = afterHoistedPush.get(ai) ?? liveAfter;
        const op = value(argVal);
        const nid = entry.call.argNodeIds?.[ai];
        const argHint = nid !== undefined ? formFor(nid) : undefined;
        const argForm = argHint === "imm8" || argHint === "imm16" ? takeForm(nid, undefined) : undefined;
        const enc = op.kind === "imm"
          ? (argForm ? immediateEncoding(argForm, 2, op)
            : defaultPushForm ? { immWidth: (defaultPushForm === "imm8" ? 1 : 2) as 1 | 2 }
            : defaultRegDir === "r" && (argVal.width === 1 ? (op.value & 255) <= 127 : op.value >= -128 && op.value <= 127)
              ? { immWidth: 1 as const } : undefined)
          : undefined;
        if (argVal.width === 2) {
          emit("push", [op], enc);
        } else {
          pushByte(op, [], false, undefined, enc);
        }
      }
    };
    for (const [i, inst] of block.insts.entries()) {
      origin = inst.origin;
      live = alloc.livePhysAfter.get(id)?.[i] ?? EMPTY_LIVE;
      f51dMirStart.set(inst, insts.length);
      for (const entry of allBlockDiamondEntries ?? []) {
        if (entry.insertBeforeIndex === i) emitDiamondEntry(entry, live);
      }
      const hoistedList = hoistedImmPushesBefore.get(inst);
      if (hoistedList) {
        for (const { call, argIndices } of hoistedList) {
          for (const ai of argIndices) {
            const argVal = call.args[ai];
            if (argVal.kind === "imm") {
              const enc = defaultRegDir === "r" && argVal.value >= -128 && argVal.value <= 127
                ? { immWidth: 1 as const } : undefined;
              emit("push", [imm(argVal.value)], enc);
            }
          }
        }
      }
      if (!preservesLegacyLirEncoding(lir) && earlyGlobal.byLoad.has(inst)) {
        emit("push", [{kind:"mem",width:2,disp:earlyGlobal.byLoad.get(inst)!}]);
        continue;
      }
      if (skipped.has(inst)) continue;
      lastEmittedLir = inst;
      const beforeEmit = insts.length;
      const optimized = special.get(inst);
      const nextInst = block.insts[i + 1];
      if (nextInst && !skipped.has(nextInst) && !hoistedImmPushesBefore.has(nextInst) &&
          deferFarLoadArg(inst, nextInst)) continue;
      if (optimized) { optimized(); }
      else {
        const folded = foldedAlu.get(inst);
        const ea = indexed.get(inst);
        if (ea && inst.kind === "load-ind") { move(value(inst.dst), ea); }
        else if (ea && inst.kind === "store-ind") { move(ea, value(inst.src)); }
        else if (folded && inst.kind === "alu") {
          takePad(...[inst.hintNodeId, inst.origin.nodeId].filter(n => n !== undefined && !termPadNodes.has(n)));
          // The allocated result is dead once the store has been folded.
          // Do not save an undefined register solely for that eliminated temp.
          const dead = new Set(operandLanes(value(inst.dst)));
          if (folded.rmw && isRegister(value(inst.dst))) live = new Set([...live].filter(lane => !dead.has(lane)));
          const idxMem = indexed.get(folded.load);
          if (idxMem) {
            selectAlu(inst, takeForm(inst.hintNodeId, inst.origin.nodeId),
              folded.rmw ? { dst: idxMem, left: idxMem, right: folded.rhs } : { left: folded.rhs, right: idxMem });
          } else {
            withFoldMem(folded.load, [folded.rhs, ...(!folded.rmw ? [value(inst.dst)] : [])], mem =>
              selectAlu(inst, takeForm(inst.hintNodeId, inst.origin.nodeId),
                folded.rmw ? { dst: mem, left: mem, right: folded.rhs } : { left: folded.rhs, right: mem }));
          }
        } else selectInst(inst);
      }
      for (const mi of insts.slice(beforeEmit)) invalidatePrologueCopy(mi);
      if (allBlockDiamondEntries) {
        const liveAfterMid = alloc.livePhysAfter.get(id)?.[i] ?? EMPTY_LIVE;
        for (const entry of allBlockDiamondEntries) {
          if (entry.insertAfterIndex === i) emitDiamondEntry(entry, liveAfterMid);
        }
      }
    }
    const diamondEntries = allBlockDiamondEntries?.filter(e => e.insertAfterIndex === undefined && e.insertBeforeIndex === undefined);
    const f51dHoistStart = insts.length;
    if (diamondEntries && diamondEntries.length) {
      const liveAtTerm = alloc.livePhysAtTerm.get(id) ?? EMPTY_LIVE;
      live = liveAtTerm;
      for (const entry of diamondEntries) emitDiamondEntry(entry, liveAtTerm);
    }
    // F51d / F57a: the hoisted pushes do not depend on the ternary/clamp condition, so
    // emit them before the trailing instructions that only compute it (or for
    // shared-call clamp arms, at the top of the arm block before global coordinate RMWs).
    if (diamondEntries && diamondEntries.length && !preservesLegacyLirEncoding(lir) && insts.length > f51dHoistStart) {
      let f57aHoisted = false;
      if (f51dHoistStart > 0 && diamondEntries.some(e =>
          ["shared-call", "shared-call-anchor"].includes(hints.peek("select", e.call.origin.nodeId, "form") ?? ""))) {
        const hoisted = insts.slice(f51dHoistStart);
        const readGlobals = new Set<number>();
        const simpleHoisted = hoisted.length > 0 && hoisted.every(mi => {
          if (mi.op !== "push") return false;
          const op = mi.operands[0];
          if (op?.kind === "imm") return true;
          if (op?.kind === "mem" && !op.base && !op.index && !op.segment && op.disp !== undefined) {
            readGlobals.add(op.disp & 0xffff);
            return true;
          }
          return false;
        });
        const prefix = insts.slice(0, f51dHoistStart);
        const hasGlobalWrite = prefix.some(mi => {
          const eff = describeMirInst(mi);
          return eff.memory === "write" || eff.memory === "read-write";
        });
        const prefixSafe = simpleHoisted && hasGlobalWrite && prefix.every(mi => {
          const eff = describeMirInst(mi);
          if (mi.op === "call" || mi.op === "int" || mi.op === "push" || mi.op === "pop" ||
              eff.stackDelta !== 0 || eff.isTerminator) return false;
          if (eff.memory === "write" || eff.memory === "read-write") {
            const dst = mi.operands[0];
            if (dst?.kind !== "mem" || dst.base || dst.index || dst.segment || dst.disp === undefined) return false;
            const addr = dst.disp & 0xffff;
            if (readGlobals.has(addr) || readGlobals.has((addr + 1) & 0xffff) || readGlobals.has((addr - 1) & 0xffff)) return false;
          }
          return true;
        });
        if (prefixSafe) {
          insts.splice(0, insts.length, ...hoisted, ...prefix);
          f57aHoisted = true;
        }
      }
      // F58b: constant-only long stack arguments may precede the full
      // private clamp computation, including its independent BP stores.
      if (!f57aHoisted && block.term.kind === "branch-cmp" && block.term.op === "<" &&
          block.term.right.kind === "imm" && block.term.right.value === 0 &&
          diamondEntries.every(e => e.call.stage === "after-push" && !e.call.callLayout.registers.length &&
            e.call.stackArgBytes?.length === 2 && e.call.stackArgBytes.every(w => w === 4) &&
            e.argIndices.every(ai => e.call.args[ai].kind === "imm")) &&
          insts.slice(f51dHoistStart).every(mi => mi.op === "push" && mi.operands[0]?.kind === "imm") &&
          block.insts.every(n => ["mov","alu","mul","shift","extend","load-global","load-ind"].includes(n.kind) && !isAddrOfInst(n)) &&
          insts.slice(blockBodyStart,f51dHoistStart).every(mi => {
            const e = describeMirInst(mi);
            return !e.isTerminator && e.stackDelta === 0 && !e.readsRegs.includes("sp") && !e.writesRegs.includes("sp") &&
              (e.memory !== "write" && e.memory !== "read-write" || mi.operands[0]?.kind === "mem" && mi.operands[0].base === "bp" && !mi.operands[0].index);
          })) {
        const pushed = insts.splice(f51dHoistStart);
        insts.splice(blockBodyStart,0,...pushed);
        f57aHoisted = true;
      }
      if (!f57aHoisted) {
      const needed = new Set(termUses(block.term).filter(v => v.kind !== "imm").map(v => v.kind === "var" ? "v" + v.varId : "t" + v.id));
      const localKey = (v: LirVal) => v.kind === "var" ? "v" + v.varId : v.kind === "vreg" ? "t" + v.id : "";
      const privatePinned = (v: LirVal) => {
        if (v.kind !== "var" || addressTakenVars(lir).has(v.varId)) return false;
        const info = lir.vars.find(x => x.id === v.varId);
        return info && !info.isParam && (["al", "ax", "cx"].includes(hints.peek("allocate", info.declNodeId, "loc") ?? "") ||
          diamondEntries.some(e => e.call.stage === "after-push") &&
          hints.peek("allocate", info.declNodeId, "loc") === "bx");
      };
      let cut: number | undefined;
      for (let k = block.insts.length - 1; k >= 0 && needed.size; k--) {
        const n = block.insts[k];
        const eff = instEffects(n);
        if (n.kind === "call" || n.kind === "intrinsic" || n.kind.startsWith("store-") ||
            (n.kind === "load-global" || n.kind === "load-ind") && n.volatile ||
            eff.defs.some(d => !needed.has(localKey(d)) || d.kind !== "vreg" && !privatePinned(d)) || !eff.defs.length) break;
        for (const d of eff.defs) needed.delete(localKey(d));
        for (const u of eff.uses) if (u.kind !== "imm") needed.add(localKey(u));
        if (!skipped.has(n)) cut = f51dMirStart.get(n);
      }
      if (cut !== undefined && cut < f51dHoistStart) {
        const cond = insts.slice(cut, f51dHoistStart), hoisted = insts.slice(f51dHoistStart);
        const condWrites = new Set<RegLane>(), condLiveIn = new Set<RegLane>();
        for (const mi of cond) {
          const eff = describeMirInst(mi);
          for (const l of eff.readsRegs) if (!condWrites.has(l)) condLiveIn.add(l);
          for (const l of eff.writesRegs) condWrites.add(l);
        }
        const condPure = cond.every(mi => {
          const eff = describeMirInst(mi);
          return mi.op !== "call" && mi.op !== "int" && mi.op !== "push" && mi.op !== "pop" &&
            eff.memory !== "write" && eff.memory !== "read-write" && eff.stackDelta === 0 && !eff.isTerminator;
        });
        if (condPure && hoisted.every(mi => {
          const eff = describeMirInst(mi);
          return !eff.readsRegs.some(l => condWrites.has(l) && l !== "sp") &&
            !eff.writesRegs.some(l => condLiveIn.has(l));
        })) {
          insts.splice(cut, insts.length - cut, ...hoisted, ...cond);
          // F57d: when an outer constant pair (`push 0; push K`) precedes an
          // inner hoisted push pair across a clamp, push the outer constants
          // before the entry prefix (`mov ax, [bp-N]; sub dx, dx`), and keep
          // `mov cx, ax` after `push dx; push ax` rather than pushing `cx`.
          if (diamondEntries.length >= 2 && cut > 0) {
            const outerCount = diamondEntries[0].argIndices.length;
            const outerPushes = insts.slice(cut, cut + outerCount);
            if (outerCount > 0 && outerPushes.every(mi => mi.op === "push" && mi.operands[0]?.kind === "imm") &&
                insts.slice(0, cut).every(mi => {
                  const e = describeMirInst(mi);
                  return mi.op !== "call" && mi.op !== "int" && mi.op !== "push" && mi.op !== "pop" &&
                    e.memory !== "write" && e.memory !== "read-write" && e.stackDelta === 0 && !e.isTerminator;
                })) {
              insts.splice(cut, outerCount);
              insts.splice(0, 0, ...outerPushes);
              cut += outerCount;
            }
            if (cut >= 1 && cut + 2 <= insts.length) {
              const prevMov = insts[cut - 1];
              const p1 = insts[cut], p2 = insts[cut + 1];
              if (prevMov.op === "mov" && prevMov.operands[0]?.kind === "reg16" &&
                  prevMov.operands[1]?.kind === "reg16" && !same(prevMov.operands[0], prevMov.operands[1]) &&
                  p1.op === "push" && p2.op === "push" &&
                  same(p2.operands[0], prevMov.operands[0]) && !same(p1.operands[0], prevMov.operands[0])) {
                insts.splice(cut - 1, 3, p1, { ...p2, operands: [prevMov.operands[1]] }, prevMov);
              }
            }
          }
        }
      } else if (cut === undefined && f51dHoistStart > 0 && diamondEntries.some(e => e.call.stage === "after-push")) {
        // F57b: an immediate hoisted push (e.g. `push byte 0`) precedes a
        // trailing private stack-local save from a callee-saved register (`mov [bp-N], si/di`).
        const hoisted = insts.slice(f51dHoistStart);
        const prev = insts[f51dHoistStart - 1];
        if (hoisted.every(mi => mi.op === "push" && mi.operands[0]?.kind === "imm") &&
            prev.op === "mov" && prev.operands[0]?.kind === "mem" && prev.operands[0].base === "bp" &&
            !prev.operands[0].index && (prev.operands[0].disp ?? 0) < 0 &&
            prev.operands[1]?.kind === "reg16" && (prev.operands[1].reg === "si" || prev.operands[1].reg === "di")) {
          insts.splice(f51dHoistStart - 1, insts.length - (f51dHoistStart - 1), ...hoisted, prev);
        }
      }
      }
    }
    const term = block.term;
    origin = term.origin;
    live = alloc.livePhysAtTerm.get(id) ?? EMPTY_LIVE;
    if (foldedCompare && plannedBranchLoad?.load !== foldedCompare.load && isRegister(value(foldedCompare.load.dst))) {
      const dead = new Set(operandLanes(value(foldedCompare.load.dst)));
      live = new Set([...live].filter(lane => !dead.has(lane)));
    }
    const next = selectionOrder[index + 1];
    const headSwitch = "controlNodeId" in term && term.controlNodeId !== undefined &&
      hints.peek("select", term.controlNodeId, "form") === "switch-head";
    if (term.kind !== "return" && term.kind !== "jump" && !headSwitch &&
        !(!preservesLegacyLirEncoding(lir) && term.kind === "switch-table" && term.value.width === 1)) takePad("controlNodeId" in term ? term.controlNodeId : undefined, term.origin.nodeId);
    switch (term.kind) {
      case "jump": {
        if (headSwitch && lir.blocks.get(term.target)?.term.kind === "switch-table" && term.target === next) {
          const last = insts.at(-1);
          if (!preservesLegacyLirEncoding(lir) && last && (last.op === "sub" || last.op === "xor") &&
              same(last.operands[0], reg("ah")) && same(last.operands[1], reg("ah")) &&
              !hints.listForNode(last.origin?.nodeId ?? 0).some(h => h.key === "form" || h.key === "pad"))
            guardedSwitchHighClears.add(last);
          break;
        }
        if (headSwitch && lir.blocks.get(term.target)?.term.kind !== "switch-table") {
          takeForm(term.controlNodeId, undefined);
          if (term.target === next) break;
        }
        // Dense dispatch has a synthetic entry jump sharing the switch
        // node. Keep its near hint for the actual out-of-range condition.
        const dispatchTerm = lir.blocks.get(term.target)?.term;
        const rangeHint = !preservesLegacyLirEncoding(lir) &&
          dispatchTerm?.kind === "switch-table" &&
          term.controlNodeId !== undefined &&
          hints.peek("select", term.controlNodeId, "branch") === "near" &&
          (hints.peek("select", term.controlNodeId, "pad") === undefined ||
            dispatchTerm.value.width === 1);
        const encoding = rangeHint ? undefined :
          branchEncoding(term.controlNodeId) ?? branchEncoding(term.origin.nodeId, true);
        const padded = !(!preservesLegacyLirEncoding(lir) && dispatchTerm?.kind === "switch-table" &&
          dispatchTerm.value.width === 1) && [term.controlNodeId, term.origin.nodeId].some(n => n !== undefined && n !== lir.nodeId &&
          hints.peekAttachment("select", n, "pad")?.consumed === false);
        if (term.target !== next || encoding || padded) emit("jmp", [targetLabel(term.target)], encoding);
        if (padded) {
          // A jump's alignment bytes are unreachable. A separate MIR block
          // keeps the verifier's terminator placement invariant intact.
          startBlock(fresh("jump_pad"));
          takePad(term.controlNodeId, term.origin.nodeId);
        }
        break;
      }
      case "branch-cmp": {
        let requestedForm = takeForm(term.compareNodeId, term.controlNodeId);
        if (!requestedForm && !preservesLegacyLirEncoding(lir) && term.compareNodeId !== undefined) {
          const prev = hints.peekAttachment("select", term.compareNodeId, "form");
          if (prev && prev.consumed && (prev.value === "dir-rm" || prev.value === "dir-r" || prev.value === "or")) {
            requestedForm = { value: prev.value, span: prev.span, nodes: [term.compareNodeId, term.controlNodeId] };
          }
        }
        const shareTail = requestedForm?.value === "share-tail";
        const form = shareTail || requestedForm?.value === "switch-head" ? undefined : requestedForm;
        let encoding = branchEncoding(term.controlNodeId);
        // F51g: a split 32-bit compare has several conditionals for one
        // `branch=near` statement. Each one to the same distant target
        // also uses the 8086 inverted short Jcc + JMP NEAR form; the
        // assembler would otherwise widen it to a 386-only `0F 8x` Jcc.
        if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r") {
          const jumpTarget = term.trueTarget === next ? term.falseTarget : term.trueTarget;
          const chain = block.label.split(".lir")[0];
          if (encoding?.branchWidth === "near") {
            const targets = f51gNearTargets.get(chain) ?? new Set<number>();
            targets.add(jumpTarget);
            f51gNearTargets.set(chain, targets);
          } else if (!encoding && term.controlNodeId === undefined && chain !== block.label &&
              f51gNearTargets.get(chain)?.has(jumpTarget)) {
            encoding = { branchWidth: "near" };
          }
        }
        const reuseFlagsHint = (term.compareNodeId !== undefined ? hints.consumeWithSpan("select", term.compareNodeId, "flags") : undefined)
          ?? (term.controlNodeId !== undefined ? hints.consumeWithSpan("select", term.controlNodeId, "flags") : undefined);
        if (reuseFlagsHint?.value === "reuse") {
          if (form) illegal(form);
          const prevFlagInst = insts.at(-1);
          const incSignReuse = !preservesLegacyLirEncoding(lir) && term.signed &&
            (term.op === "<" || term.op === ">=") && isImm(value(term.right), 0) &&
            prevFlagInst?.op === "inc" &&
            same(prevFlagInst.operands[0], value(term.left));
          conditional(incSignReuse ? (term.op === "<" ? "s" : "ns") : cmpOpToCc(term.op, term.signed),
            term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (shiftCarryBranch) {
          conditional(term.op === "==" ? "ae" : "b", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (foldedAllocBranch && !form) {
          const paragraphs = value(foldedAllocBranch.inst.args[0]);
          withClobbers([{ dst: reg("ax"), src: reg("ax"), width: 2 }], ["ax", "bx", "cx", "dx"], [paragraphs], () => {
            move(reg("bx"), paragraphs);
            emit("mov", [reg("ah"), imm(0x48)]);
            emit("int", [imm(0x21)], undefined, undefined, "alloc-paragraphs");
            currentEs = UNKNOWN_ES;
            esDefined = false;
            farBaseCache = undefined;
          });
          conditional(foldedAllocBranch.op === "==" ? "b" : "ae", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        let cc: ConditionCode;
        // Only reuse flags from the actual final machine instruction, on the
        // entire compared value (not a low-byte update or a staged temporary).
        const last = insts.at(-1);
        const lastEmittedSpecialRmw = !preservesLegacyLirEncoding(lir) && lastEmittedLir &&
          (lastEmittedLir.kind === "extend" || lastEmittedLir.kind === "mov") &&
          special.has(lastEmittedLir) && sameValue(lastEmittedLir.dst, term.left);
        const resultFlags = !foldedCompare && !foldedFarCompare && !foldedEsCompare &&
          ((lastEmittedLir?.kind === "alu" && sameValue(lastEmittedLir.dst, term.left)) || lastEmittedSpecialRmw) &&
          term.right.kind === "imm" && term.right.value === 0 &&
          last && ["inc", "dec", "add", "sub", "and", "or", "xor"].includes(last.op) &&
          same(last.operands[0], value(term.left)) && widthOf(last.operands[0]) === term.left.width &&
          (!form || (lastEmittedLir?.kind === "alu" && form.value === "or" && isOrZeroWideAlu(lastEmittedLir)));
        const arithmeticFlags = resultFlags && ["inc", "dec", "add", "sub"].includes(last.op);
        const predReuseFlags = !preservesLegacyLirEncoding(lir) && !form && !foldedCompare && !foldedFarCompare && !foldedEsCompare &&
          insts.length === 0 &&
          ((term.op === "==" || term.op === "!=") || (term.signed && (term.op === "<" || term.op === ">="))) &&
          term.right.kind === "imm" && term.right.value === 0 &&
          isRegister(value(term.left)) && (predecessors.get(id)?.length ?? 0) >= 2 &&
          (predecessors.get(id) ?? []).every(pid => {
            const plabel = lir.blocks.get(pid)?.label;
            const pblk = blocks.find(b => b.label === plabel);
            if (!pblk || pblk.insts.length === 0) return false;
            let k = pblk.insts.length - 1;
            if (pblk.insts[k].op === "jmp") k--;
            const mi = pblk.insts[k];
            return !!mi && ["inc", "dec", "add", "sub", "and", "or", "xor"].includes(mi.op) &&
              same(mi.operands[0], value(term.left)) && widthOf(mi.operands[0]) === term.left.width;
          });
        const predReuseZf = predReuseFlags && (term.op === "==" || term.op === "!=");
        const predReuseSf = predReuseFlags && term.signed && (term.op === "<" || term.op === ">=");
        // STOSB leaves flags and AL unchanged. Walk back over only
        // flag-preserving register transfers, checking that none writes AL.
        const stosReuseZf = !preservesLegacyLirEncoding(lir) && !form &&
          !foldedCompare && !foldedFarCompare && !foldedEsCompare &&
          (term.op === "==" || term.op === "!=") && isImm(value(term.right), 0) &&
          same(value(term.left), reg("al")) && (() => {
            let sawStos = false;
            for (let k = insts.length - 1; k >= 0; k--) {
              const mi = insts[k];
              if (["sub", "xor", "add", "or"].includes(mi.op))
                return sawStos && same(mi.operands[0], reg("al"));
              if (!["mov", "push", "pop", "stosb", "cld"].includes(mi.op)) return false;
              const eff = describeMirInst(mi);
              if (eff.writesRegs.includes("al") || eff.writesFlags.includes("ZF") ||
                  eff.clobbersFlags.includes("ZF")) return false;
              if (mi.op === "stosb") sawStos = true;
            }
            return false;
          })();
        const reuseZf = (resultFlags && (term.op === "==" || term.op === "!=")) || predReuseZf || stosReuseZf;
        if (predReuseSf) {
          conditional(term.op === "<" ? "s" : "ns", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (!preservesLegacyLirEncoding(lir) && !form && resultFlags && last?.op === "dec" &&
            same(last.operands[0], reg("cx")) && term.op === "!=" && term.right.value === 0 &&
            term.falseTarget === next && term.controlNodeId !== undefined &&
            hints.peek("lir", term.controlNodeId, "loop") === "bottom-test") {
          insts.pop();
          emit("loop", [targetLabel(term.trueTarget)]);
          break;
        }
        if (term.reuseSubCompare && resultFlags && !form && (last?.op === "sub" || last?.op === "dec") && term.signed) {
          conditional(cmpOpToCc(term.op, true), term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (resultFlags && !form && term.signed && (term.op === "<" || term.op === ">=")) {
          // The saturation diamond deliberately shares this OR's cleared OF
          // with the following signed JG; retain Borland's signed JL form.
          const signedOr = !preservesLegacyLirEncoding(lir) && !!lastEmittedLir &&
            isSaturationSignTest(lastEmittedLir) && last?.op === "or";
          conditional(signedOr ? cmpOpToCc(term.op, true) : term.op === "<" ? "s" : "ns", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (arithmeticFlags && !form && term.signed && (term.op === ">" || term.op === "<=")) {
          // OF from ADD/SUB/INC/DEC describes the operation, not a comparison
          // of its wrapped result with zero. Positive means !SF && !ZF.
          const nonPositive = term.op === "<=" ? term.trueTarget : term.falseTarget;
          emit("jcc", [targetLabel(nonPositive)], encoding, "s");
          startBlock(fresh("result_zero"));
          conditional(term.op === "<=" ? "e" : "ne", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (resultFlags && !form && !term.signed && (term.op === ">" || term.op === "<=")) {
          conditional(term.op === ">" ? "ne" : "e", term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (resultFlags && !form && !term.signed && (term.op === "<" || term.op === ">=")) {
          const target = term.op === "<" ? term.falseTarget : term.trueTarget;
          if (target !== next || encoding) emit("jmp",[targetLabel(target)],encoding);
          break;
        }
        if (resultFlags && !arithmeticFlags && !form && term.signed) {
          conditional(cmpOpToCc(term.op, true), term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        const nearPrev = !preservesLegacyLirEncoding(lir) &&
          blocks.at(-2)?.insts.length === 0 &&
          blocks.at(-3)?.insts.length === 1 && blocks.at(-3)?.insts[0].op === "jmp" &&
          blocks.at(-4)?.insts.at(-1)?.op === "jcc" &&
          blocks.at(-4)?.insts.at(-1)?.operands[0]?.kind === "label" &&
          blocks.at(-4)?.insts.at(-1)?.operands[0]?.label === blocks.at(-2)?.label;
        const previous = nearPrev ? blocks.at(-4) : blocks.at(-2);
        const prevCmp = previous?.insts.at(-2), prevLoad = previous?.insts.at(-3);
        const prevId = selectionOrder[index-1];
        const reusedWideFlags = term.reuseWideFlags && !form && !foldedCompare && !foldedFarCompare && !foldedEsCompare &&
          insts.length===0 && predecessors.get(id)?.length===1 && predecessors.get(id)![0]===prevId &&
          previous?.label===lir.blocks.get(prevId)?.label && previous?.insts.at(-1)?.op==="jcc" &&
          ((prevCmp?.op==="cmp" &&
            (same(prevCmp.operands[1],value(term.right)) ||
              (!preservesLegacyLirEncoding(lir) && prevCmp.operands[1].kind === "mem" && term.right.kind === "vreg")) &&
            (same(prevCmp.operands[0],value(term.left)) ||
              (!preservesLegacyLirEncoding(lir) && prevCmp.operands[0].kind === "mem" && term.left.kind === "vreg") ||
              prevLoad?.op==="mov" && same(prevLoad.operands[0],prevCmp.operands[0]) && same(prevLoad.operands[1],value(term.left)))) ||
           (!preservesLegacyLirEncoding(lir) && prevCmp?.op==="or" &&
            same(prevCmp.operands[0], prevCmp.operands[1]) &&
            same(prevCmp.operands[0], value(term.left)) && isImm(value(term.right), 0)));
        const singlePredId = predecessors.get(id)?.length === 1 ? predecessors.get(id)![0] : undefined;
        const singlePredBlock = singlePredId !== undefined ? blocks.find(b => b.label === lir.blocks.get(singlePredId)?.label) : undefined;
        const singlePredCmp = singlePredBlock?.insts.at(-2);
        const reusedPrevCmp = !preservesLegacyLirEncoding(lir) && !form && !foldedCompare && !foldedFarCompare && !foldedEsCompare &&
          !block.label.startsWith("label_") &&
          insts.length === 0 && singlePredBlock !== undefined && singlePredBlock.insts.at(-1)?.op === "jcc" &&
          singlePredCmp?.op === "cmp" &&
          same(singlePredCmp.operands[0], value(term.left)) && same(singlePredCmp.operands[1], value(term.right));
        if (reusedWideFlags || reusedPrevCmp) {
          cc = cmpOpToCc(term.op,term.signed);
        } else if (foldedEsCompare) {
          const left = foldedEsCompare.side === "left";
          const other = value(left ? term.right : term.left);
          const mem = foldedEsCompare.mem;
          const before = insts.length;
          let condition: ConditionCode | undefined;
          const runCompare = (m: MirMemOperand) => {
            condition = compare(term.op, term.signed, left ? m : other, left ? other : m, m.width, form);
          };
          const offset = foldedEsCompare.offset;
          if (offset) scratch(2, [offset, other], base => {
            move(base, offset);
            runCompare({ ...mem, base: base.reg as "bx" | "si" | "di" });
          }, BASE_REGS);
          else runCompare(mem);
          cc = condition!;
          if (foldedEsCompare.explicitDs) {
            for (let k = before; k < insts.length; k++) insts[k] = { ...insts[k], explicitDsAccess: true };
          }
        } else if (foldedFarCompare) {
          const left = foldedFarCompare.side === "left";
          const other = value(left ? term.right : term.left);
          let condition: ConditionCode | undefined;
          const load = foldedFarCompare.load;
          const runCompare = (rhs: MirOperand) => selectFar(load, mem => {
            condition = compare(term.op, term.signed, left ? mem : rhs, left ? rhs : mem, term.left.width, form);
          }, explicitFarPairs.get(load), [rhs]);
          if (plannedBranchLoad?.load === load && other.kind === "mem") {
            scratch(2, [other, value(load.off), value(load.seg)], tmp => {
              move(tmp, other);
              runCompare(tmp);
            });
          } else runCompare(other);
          cc = condition!;
        } else if (reuseZf) {
          cc = cmpOpToCc(term.op, false);
        } else if (foldedCompare) {
          const left = foldedCompare.side === "left";
          const other = value(left ? term.right : term.left);
          let condition: ConditionCode | undefined;
          const idxMem = indexed.get(foldedCompare.load);
          const runCmp = (mem: MirMemOperand) => {
            condition = left && (term.op === "==" || term.op === "!=") && !form
              ? compare(term.op, term.signed, other, mem, term.left.width)
              : compare(term.op, term.signed, left ? mem : other, left ? other : mem, term.left.width, form);
          };
          if (idxMem) runCmp(idxMem);
          else withFoldMem(foldedCompare.load, [other], runCmp);
          cc = condition!;
        } else {
          const copyOf = (op: MirOperand): MirOperand =>
            !preservesLegacyLirEncoding(lir) && op.kind === "mem" && op.base === "bp" && !op.index &&
            op.width === 2 && prologueStackCopies.has(op.disp) ? reg(prologueStackCopies.get(op.disp)!) : op;
          if (isStackArrayVal(term.left) || isStackArrayVal(term.right)) {
            const leftIsArr = isStackArrayVal(term.left);
            const arrSlot = value(leftIsArr ? term.left : term.right) as MirMemOperand;
            const otherOp = copyOf(foldedByteTerm.get(leftIsArr ? term.right : term.left) ?? value(leftIsArr ? term.right : term.left));
            let cond: ConditionCode | undefined;
            scratch(2, [otherOp], tmp => {
              emit("lea", [tmp, arrSlot]);
              cond = compare(term.op, term.signed, leftIsArr ? tmp : otherOp, leftIsArr ? otherOp : tmp, 2, form);
            });
            cc = cond!;
          } else {
            const left = copyOf(foldedByteTerm.get(term.left) ?? value(term.left));
            const right = copyOf(foldedByteTerm.get(term.right) ?? value(term.right));
            cc = compare(term.op, term.signed, left, right, widthOf(left), form);
          }
        }
        const beforeBranch = insts.length, branchBlock = insts;
        conditional(cc, term.trueTarget, term.falseTarget, next, shareTail ? undefined : encoding);
        if (shareTail) {
          const branch = branchBlock[beforeBranch];
          if (branch?.op !== "jcc") illegal(requestedForm!);
          sharedBranchRequests.push({ inst: branch, encoding,
            anchorFirst: shareTailAnchorFirst([term.compareNodeId, term.controlNodeId]) });
        }
        break;
      }
      case "branch-test": {
        const requestedForm = takeForm(term.compareNodeId, term.controlNodeId);
        const shareTail = requestedForm?.value === "share-tail";
        const form = shareTail || requestedForm?.value === "switch-head" ? undefined : requestedForm;
        if (form && form.value !== "test" && form.value !== "imm16") illegal(form);
        if (form?.value === "imm16")
          requireForm(term.left.width === 2 && term.mask.kind === "imm", form);
        const encoding = branchEncoding(term.controlNodeId);
        const emitTestBranch = (cc: ConditionCode) => {
          const beforeBranch = insts.length, branchBlock = insts;
          conditional(cc, term.trueTarget, term.falseTarget, next, shareTail ? undefined : encoding);
          if (shareTail) {
            const branch = branchBlock[beforeBranch];
            if (branch?.op !== "jcc") illegal(requestedForm!);
            sharedBranchRequests.push({ inst: branch, encoding,
              anchorFirst: shareTailAnchorFirst([term.compareNodeId, term.controlNodeId]) });
          }
        };
        if (foldedEsTest) {
          emit("test", [foldedEsTest, value(term.mask)]);
          emitTestBranch(term.op === "==" ? "e" : "ne");
          break;
        }
        if (foldedFarTest) {
          const mask = value(foldedFarTest.side === "left" ? term.mask : term.left);
          selectFar(foldedFarTest.load, mem => emit("test", [mem, mask]), explicitFarPairs.get(foldedFarTest.load), [mask]);
          emitTestBranch(term.op === "==" ? "e" : "ne");
          break;
        }
        if (foldedCompare) {
          const mask = value(foldedCompare.side === "left" ? term.mask : term.left);
          const idxMem = indexed.get(foldedCompare.load);
          if (idxMem) emit("test", [idxMem, mask]);
          else withFoldMem(foldedCompare.load, [mask], mem => emit("test", [mem, mask]));
          emitTestBranch(term.op === "==" ? "e" : "ne");
          break;
        }
        let left = foldedByteTerm.get(term.left) ?? value(term.left), mask = foldedByteTerm.get(term.mask) ?? value(term.mask);
        if (left.kind === "imm" || (left.kind === "reg16" || left.kind === "reg8") && mask.kind === "mem") {
          [left, mask] = [mask, left];
        }
        if (left.kind === "imm" || left.kind === "mem" && mask.kind === "mem") {
          scratch(term.left.width, [left, mask], tmp => {
            move(tmp, mask);
            if (left.kind === "imm") emit("test", [tmp, left]);
            else emit("test", [left, tmp]);
          });
        } else emit("test", [left, mask]);
        emitTestBranch(term.op === "==" ? "e" : "ne");
        break;
      }
      case "switch-table": {
        const form = takeForm(term.controlNodeId, undefined);
        if (form) requireForm(form.value === "switch-head", form);
        const encoding = branchEncoding(term.controlNodeId);
        const src = value(term.value);
        const defaultTarget = threadedSwitchDefaults.get(term.defaultTarget) ?? term.defaultTarget;
        const caseTargets = term.caseTargets.map(id => id === term.defaultTarget ? defaultTarget : id);
        const range = (cc: ConditionCode): void => {
          const dispatch = fresh("sw_dispatch");
          const hasSwitchPad = term.controlNodeId !== undefined && hints.peek("select", term.controlNodeId, "pad") !== undefined;
          if ((defaultRegDir === "r" || (!preservesLegacyLirEncoding(lir) && (!hasSwitchPad || term.value.width === 1))) && encoding?.branchWidth === "near") {
            emit("jcc", [label(dispatch)], undefined, invertCc(cc));
            startBlock(fresh("sw_range_near"));
            emit("jmp", [targetLabel(defaultTarget)], { branchWidth: "near" });
          } else emit("jcc", [targetLabel(defaultTarget)], encoding, cc);
          startBlock(dispatch);
        };
        const tablePad = (): void => {
          if ((headSwitch || !preservesLegacyLirEncoding(lir) && term.value.width === 1) && term.controlNodeId !== undefined && hints.peek("select", term.controlNodeId, "pad")) {
            startBlock(fresh("switch_table_pad"));
            takePad(term.controlNodeId);
          }
        };
        // F53a: subtract and range-check modulo 256 before zero-extending
        // the table index. The range cannot wrap because all cases fit a byte.
        if (!preservesLegacyLirEncoding(lir) && term.value.width === 1 && !term.value.signed &&
            term.minVal > 0 && term.minVal + term.caseTargets.length <= 256 &&
            !intersects(lanesOfReg("bx"), live) &&
            (same(src, reg("al")) || !intersects(lanesOfReg("ax"), live))) {
          const tableLabel = fresh("sw_tbl");
          dataTables.push({ label: tableLabel, targetLabels: caseTargets.map(id => lir.blocks.get(id)!.label) });
          const al = reg("al"), bx = reg("bx");
          move(al, src);
          emit("sub", [al, imm(term.minVal)]);
          emit("cmp", [al, imm(term.caseTargets.length - 1)]);
          range("a");
          move(reg("bl"), al);
          emit("sub", [reg("bh"), reg("bh")]);
          emit("shl", [bx, imm(1)]);
          emit("jmp", [{ kind: "mem", width: 2, seg: "cs", base: "bx", disp: 0, dispLabel: tableLabel }]);
          tablePad();
          break;
        }
        if (defaultRegDir === "r" && term.caseTargets.length > 0 && term.caseTargets.length <= 0x8000 &&
            !intersects(lanesOfReg("bx"), live) &&
            (same(src, reg("ax")) || !intersects(lanesOfReg("ax"), live))) {
          const tableLabel = fresh("sw_tbl");
          dataTables.push({ label: tableLabel, targetLabels: caseTargets.map(id => lir.blocks.get(id)!.label) });
          const ax = reg("ax"), bx = reg("bx");
          widenWord(ax, src, term.value);
          if (term.minVal === 1) emit("dec", [ax]);
          else if (term.minVal !== 0) emit("sub", [ax, imm(term.minVal)]);
          emit("cmp", [ax, imm(term.caseTargets.length - 1)]);
          range("a");
          emit("shl", [ax, imm(1)]);
          emit("xchg", [ax, bx]);
          emit("jmp", [{ kind: "mem", width: 2, seg: "cs", base: "bx", disp: 0, dispLabel: tableLabel }]);
          tablePad();
          break;
        }
        const base = BASE_REGS.find(r => !intersects(lanesOfReg(r), live) &&
          (r === "bx" || term.value.width === 2 && alloc.frameContract.saves.includes(r)));
        if (!base || term.caseTargets.length === 0 || term.caseTargets.length > 0x8000) {
          if (!preservesLegacyLirEncoding(lir) && term.controlNodeId !== undefined &&
              hints.listForNode(term.controlNodeId).some(h => h.key === "switch" && h.value === "dense"))
            failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "dense switch requires a dead address register",
              nodeId: term.controlNodeId, span: term.origin.span });
          if (!preservesLegacyLirEncoding(lir) && term.value.width === 1) takePad(term.controlNodeId);
          // No permanent scratch can be left clobbered on an indirect edge.
          // A compare chain reads the original value without changing it.
          for (const [i, target] of caseTargets.entries()) {
            if (target === defaultTarget) continue;
            const n = term.minVal + i;
            if (term.value.width === 1 &&
                (n < (term.value.signed ? -128 : 0) || n > (term.value.signed ? 127 : 255))) continue;
            const cc = compare("==", false, src, imm(n), term.value.width);
            emit("jcc", [targetLabel(target)], encoding, cc);
            startBlock(fresh("sw_next"));
          }
          if (defaultTarget !== next || encoding) emit("jmp", [targetLabel(defaultTarget)], encoding);
          break;
        }
        const tableLabel = fresh("sw_tbl");
        dataTables.push({ label: tableLabel, targetLabels: caseTargets.map(id => lir.blocks.get(id)!.label) });
        if (defaultRegDir === "r" && base === "bx" &&
            (same(src, reg("ax")) || !intersects(lanesOfReg("ax"), live))) {
          const ax = reg("ax");
          widenWord(ax, src, term.value);
          if (term.minVal === 1) emit("dec", [ax]);
          else if (term.minVal !== 0) emit("sub", [ax, imm(term.minVal)]);
          emit("cmp", [ax, imm(term.caseTargets.length - 1)]);
          range("a");
          emit("shl", [ax, imm(1)]);
          emit("xchg", [ax, reg("bx")]);
          emit("jmp", [{ kind: "mem", width: 2, seg: "cs", base: "bx", disp: 0, dispLabel: tableLabel }]);
          tablePad();
          break;
        }
        const indexReg = reg(base);
        widenWord(indexReg, src, term.value);
        if (term.minVal !== 0) emit("sub", [indexReg, imm(term.minVal)]);
        emit("cmp", [indexReg, imm(term.caseTargets.length)]);
        range("ae");
        emit("shl", [indexReg, imm(1)]);
        emit("jmp", [{ kind: "mem", width: 2, seg: "cs", base, disp: 0, dispLabel: tableLabel }]);
          tablePad();
        break;
      }
      case "return": {
        if (term.value && term.valueHi) {
          parallelMoves([
            { dst: reg("ax"), src: value(term.value), width: 2 },
            { dst: reg("dx"), src: value(term.valueHi), width: 2 },
          ]);
        } else if (term.value) {
          const dst = reg(typeWidthBytes(lir.returnType) === 1 ? "al" : "ax");
          const form = term.value.kind === "imm" && term.value.value === 0
            ? takeForm(term.origin.nodeId, undefined) : undefined;
          if (form) selectMov(dst, value(term.value), form);
          else if (term.value.kind === "imm" && term.value.value === 0 && defaultRegDir === "r")
            emit("sub", [dst, dst]);
          else moveVal(dst, term.value);
        }
        if (defaultRegDir === "rm") takePad(term.origin.nodeId);
        emitPad(functionPad);
        for (const r of alloc.frameContract.restores) emit("pop", [reg(r)]);
        if (useBpFrame) {
          if (retHint?.value === "leave" || !preservesLegacyLirEncoding(lir) && alloc.frameKind === "enter" && !retHint) emit("leave");
          else {
            if (retHint?.value !== "pop-bp" && alloc.localStackBytes > 0) emit("mov", [reg("sp"), reg("bp")]);
            emit("pop", [reg("bp")]);
          }
        }
        const layout = lir.callLayout;
        emit(layout.returnKind === "far" ? "retf" : "ret",
          layout.cleanup === "callee" && layout.stackBytes > 0 ? [imm(layout.stackBytes)] : []);
        if (defaultRegDir === "r") takePad(term.origin.nodeId);
        break;
      }
    }
    farBaseCacheOut.set(id, explicitEsLive ? undefined : farBaseCache);
  }
  // Fold a private unsigned-byte saturation diamond. The compare
  // and underflowing subtraction use exactly the same operands; SUB
  // sets CF and the zero arm can simply clear the wrapped result.
  if (!preservesLegacyLirEncoding(lir)) for (const head of lir.blocks.values()) {
    const t = head.term;
    if (t.kind !== "branch-cmp" || t.op !== "<" || t.signed || t.left.width !== 1 ||
        !same(value(t.left), reg("al")) ||
        ![t.compareNodeId, t.controlNodeId].every(n => n === undefined || !hints.listForNode(n).length)) continue;
    const zero = lir.blocks.get(t.trueTarget), sub = lir.blocks.get(t.falseTarget);
    if (!zero || !sub || zero.insts.length !== 1 || sub.insts.length !== 1 ||
        zero.term.kind !== "jump" || sub.term.kind !== "jump" || zero.term.target !== sub.term.target ||
        predecessors.get(zero.id)?.length !== 1 || predecessors.get(sub.id)?.length !== 1) continue;
    const [z] = zero.insts, [a] = sub.insts;
    if (z.kind !== "mov" || !sameValue(z.dst, t.left) || !isImm(value(z.src), 0) ||
        a.kind !== "alu" || a.op !== "-" || !sameValue(a.dst, t.left) ||
        !sameValue(a.left, t.left) || !sameValue(a.right, t.right) ||
        [z, a].some(n => hasMemoryHint(n))) continue;
    const hi = blocks.findIndex(b => b.label === head.label);
    const zi = blocks.findIndex(b => b.label === zero.label);
    const ai = blocks.findIndex(b => b.label === sub.label);
    const mergeLabel = lir.blocks.get(zero.term.target)!.label;
    if (hi < 0 || ai < 0 || zi !== hi + 1 || blocks[zi + 1]?.label !== mergeLabel) continue;
    const hb = blocks[hi], zb = blocks[zi], ab = blocks[ai];
    const [cmp, branch] = hb.insts.slice(-2);
    const [clear] = zb.insts, [subtract, jump] = ab.insts;
    if (cmp?.op !== "cmp" || branch?.op !== "jcc" || branch.cc !== "ae" ||
        branch.operands[0]?.kind !== "label" || branch.operands[0].label !== ab.label ||
        branch.encoding?.branchWidth || zb.insts.length !== 1 || clear.op !== "mov" ||
        !same(clear.operands[0], reg("al")) || !isImm(clear.operands[1], 0) ||
        ab.insts.length !== 2 || subtract.op !== "sub" || jump.op !== "jmp" ||
        jump.operands[0]?.kind !== "label" || jump.operands[0].label !== mergeLabel ||
        !same(cmp.operands[0], subtract.operands[0]) || !same(cmp.operands[1], subtract.operands[1]) ||
        !["reg8", "mem"].includes(cmp.operands[1].kind)) continue;
    if (blocks.some(b => b.insts.some(mi => mi !== branch &&
        mi.operands.some(o => o.kind === "label" && o.label === ab.label))) ||
        dataTables.some(d => d.targetLabels.includes(ab.label)) ||
        !["jmp", "ret", "retf"].includes(blocks[ai - 1]?.insts.at(-1)?.op ?? "")) continue;
    blocks[hi] = { ...hb, insts: [...hb.insts.slice(0, -2), subtract,
      { ...branch, cc: "ae", operands: [label(mergeLabel)] }] };
    blocks[zi] = { ...zb, insts: [{ ...clear, op: "xor", operands: [reg("al"), reg("al")] }] };
    blocks.splice(ai, 1);
  }
  // A byte clamp's promoted result often has MOV AX,K in its taken
  // arm and a byte-to-word extension in the unchanged arm. Clamp AL
  // first, then share the extension: the skip spans exactly MOV AL,K.
  if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 3 < blocks.length; i++) {
    const [head, yes, no, merge] = blocks.slice(i, i + 4);
    const [cmp, branch] = head.insts.slice(-2);
    const [set, jump] = yes.insts;
    const [extend] = no.insts;
    const copied = head.insts.at(-3);
    const compared = cmp?.operands[0];
    // An assignment expression may compare its original frame operand
    // even though the preceding MOV has just pinned that byte in AL.
    const copiedToAl = compared?.kind === "mem" && compared.width === 1 &&
      compared.base === "bp" && !compared.index && copied?.op === "mov" &&
      same(copied.operands[0], reg("al")) && same(copied.operands[1], compared);
    if (!yes.label.startsWith("ternary_then") || !no.label.startsWith("ternary_else") ||
        !merge.label.startsWith("ternary_merge") || cmp?.op !== "cmp" ||
        (!same(cmp.operands[0], reg("al")) && !copiedToAl) || cmp.operands[1]?.kind !== "imm" ||
        branch?.op !== "jcc" || (branch.cc !== "be" && branch.cc !== "le") ||
        branch.encoding?.branchWidth || branch.operands[0]?.kind !== "label" ||
        branch.operands[0].label !== no.label || yes.insts.length !== 2 ||
        set.op !== "mov" || !same(set.operands[0], reg("ax")) || set.operands[1]?.kind !== "imm" ||
        (set.operands[1].value & 255) !== (cmp.operands[1].value & 255) ||
        jump.op !== "jmp" || jump.encoding?.branchWidth || jump.operands[0]?.kind !== "label" ||
        jump.operands[0].label !== merge.label || no.insts.length !== 1 ||
        [cmp, branch, set, extend].some(n => hints.listForNode(n.origin?.nodeId ?? 0).length)) continue;
    const k = set.operands[1].value & 0xffff;
    const zeroExtend = (extend.op === "sub" || extend.op === "xor") &&
      same(extend.operands[0], reg("ah")) && same(extend.operands[1], reg("ah"));
    if (!(zeroExtend && k <= 255 || extend.op === "cbw" && k === (((k << 24) >> 24) & 0xffff))) continue;
    // Extending on the taken path must not change any observable flags.
    const eff = describeMirInst(extend);
    const pending = new Set([...eff.writesFlags, ...eff.clobbersFlags]);
    let dead = pending.size === 0;
    for (const n of merge.insts) {
      if (dead) break;
      const e = describeMirInst(n);
      if (e.readsFlags.some(f => pending.has(f))) break;
      for (const f of [...e.writesFlags, ...e.clobbersFlags]) pending.delete(f);
      if (!pending.size || n.op === "ret" || n.op === "retf") { dead = true; break; }
      if (e.isTerminator) break;
    }
    if (!dead || blocks.some(b => b.insts.some(n => n !== branch &&
        n.operands.some(o => o.kind === "label" && (o.label === yes.label || o.label === no.label)))) ||
        dataTables.some(t => t.targetLabels.includes(yes.label) || t.targetLabels.includes(no.label))) continue;
    if (copiedToAl) blocks[i] = { ...head, insts: [...head.insts.slice(0, -2),
      { ...cmp, operands: [reg("al"), cmp.operands[1]], encoding: undefined }, branch] };
    blocks[i + 1] = { ...yes, insts: [{ ...set, operands: [reg("al"), imm(k & 255)] }] };
  }
  // Two byte ternary arms each widened by `sub ah, ah` (or another high
  // byte) can share one widening at the merge. The clear is each arm's last
  // operation before the edge, and its flags are input-independent, so the
  // merge observes the same register and flag state either way.
  if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < blocks.length; i++) {
    // F51e: a `pad=nop` block may sit between the then-arm's jump and the
    // else arm; it is unreachable padding and keeps its position.
    const pad = blocks[i + 1]?.label.startsWith("jump_pad") && blocks[i + 1].insts.length > 0 &&
      blocks[i + 1].insts.every(n => n.op === "nop") ? 1 : 0;
    if (i + 2 + pad >= blocks.length) continue;
    const [yes, no, merge] = [blocks[i], blocks[i + 1 + pad], blocks[i + 2 + pad]];
    if (!yes.label.startsWith("ternary_then") || !no.label.startsWith("ternary_else") ||
        !merge.label.startsWith("ternary_merge") || yes.insts.length < 3 || no.insts.length < 2) continue;
    const yesClear = yes.insts.at(-2)!, jump = yes.insts.at(-1)!, noClear = no.insts.at(-1)!;
    const high = yesClear.operands[0];
    const isClear = (n: MirInst) => (n.op === "sub" || n.op === "xor") && n.op === yesClear.op &&
      n.operands.length === 2 && same(n.operands[0], n.operands[1]) && same(n.operands[0], high) &&
      n.encoding?.dir === yesClear.encoding?.dir &&
      !hints.listForNode(n.origin?.nodeId ?? 0).some(h => !(pad && h.key === "pad"));
    if (high?.kind !== "reg8" || !high.reg.endsWith("h") || !isClear(yesClear) || !isClear(noClear) ||
        jump.op !== "jmp" || jump.operands[0]?.kind !== "label" || jump.operands[0].label !== merge.label ||
        blocks.some(b => b.insts.some(n => n !== jump &&
          n.operands.some(o => o.kind === "label" && o.label === merge.label))) ||
        dataTables.some(t => t.targetLabels.includes(merge.label))) continue;
    if (pad && blocks.some(b => b.insts.some(n => n.operands.some(o => o.kind === "label" && o.label === blocks[i + 1].label)))) continue;
    blocks[i] = { ...yes, insts: [...yes.insts.slice(0, -2), jump] };
    blocks[i + 1 + pad] = { ...no, insts: no.insts.slice(0, -1) };
    blocks[i + 2 + pad] = { ...merge, insts: [yesClear, ...merge.insts] };
  }
  // Share a compare's terminal conditional and fallback jump with an
  // earlier identical branch tail. The new jump preserves flags, which the
  // ordinary MIR verifier checks on every incoming edge at the shared tail.
  const requestedSharedJccs = new Set(sharedBranchRequests.map(r => r.inst));
  for (const request of sharedBranchRequests) {
    const invalid = () => failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "share-tail requires an earlier identical conditional/jump tail", span: request.inst.origin?.span });
    const bi = blocks.findIndex(b => b.insts.includes(request.inst));
    const block = blocks[bi], fallback = blocks[bi + 1];
    if (!block || block.insts.at(-1) !== request.inst || !fallback || fallback.insts.length !== 1 ||
        fallback.insts[0].op !== "jmp" || fallback.insts[0].operands[0]?.kind !== "label" ||
        request.inst.operands[0]?.kind !== "label") invalid();
    const yes = request.inst.operands[0], no = fallback.insts[0].operands[0];
    const targets = new Set(blocks.flatMap(b => b.insts.flatMap(i => {
      const target = describeMirInst(i).branchTarget;
      return target === undefined ? [] : [target];
    })).concat(dataTables.flatMap(t => t.targetLabels)));
    if (targets.has(fallback.label)) invalid();
    const matchesTail = (i: number, earlierFallthrough = false): boolean => {
      const b = blocks[i];
      const j = b.insts.at(-1), nextBlock = blocks[i + 1];
      if (!preservesLegacyLirEncoding(lir) && j && requestedSharedJccs.has(j)) return false;
      if (!(j?.op === "jcc" && j.cc === request.inst.cc && j.operands[0]?.kind === "label" &&
          yes.kind === "label" && j.operands[0].label === yes.label && no.kind === "label")) return false;
      if (nextBlock?.insts.length === 1 && nextBlock.insts[0].op === "jmp" &&
          nextBlock.insts[0].operands[0]?.kind === "label" && nextBlock.insts[0].operands[0].label === no.label) return true;
      return !preservesLegacyLirEncoding(lir) && (i > bi || earlierFallthrough) && nextBlock?.label === no.label;
    };
    let anchorIndex = request.anchorFirst
      ? blocks.findIndex((_, i) => i < bi && (matchesTail(i) || matchesTail(i, true)))
      : blocks.findIndex((_, i) => i < bi && matchesTail(i));
    if (anchorIndex < 0 && !preservesLegacyLirEncoding(lir)) {
      anchorIndex = blocks.findIndex((_, i) => i > bi && matchesTail(i));
    }
    // An earlier anchor whose conditional falls straight into the fallback
    // target is equally shareable: the inserted tail block keeps that
    // fallthrough edge, and the verifier checks flags on the new edge.
    // Tried last so existing explicit/later anchors keep their choice.
    if (anchorIndex < 0 && !preservesLegacyLirEncoding(lir)) {
      anchorIndex = blocks.findIndex((_, i) => i < bi && matchesTail(i, true));
    }
    if (anchorIndex < 0) invalid();
    const anchor = blocks[anchorIndex];
    const tail = anchor.insts.length === 1 ? anchor.label : fresh("shared_branch");
    // Remove the exclusive fallthrough jump, preserving any following pad.
    blocks.splice(bi + 1, 1);
    if (anchorIndex > bi) anchorIndex--;
    (block.insts as MirInst[]).splice(-1, 1, { op: "jmp", operands: [label(tail)], encoding: request.encoding, origin: request.inst.origin });
    if (tail !== anchor.label) {
      const branch = (anchor.insts as MirInst[]).pop()!;
      blocks.splice(anchorIndex + 1, 0, { label: tail, insts: [branch] });
    }
  }
  // F51f: an RTL argument slice scales an index once (`imul bx, i, K`,
  // shared by consecutive `col[i].x, col[i].y` arguments). When the first
  // use after the call rescales the same index into saved SI/DI, copy the
  // still-resident scaled index right after the last push instead
  // (`push ...; mov si, bx; call ...; mov al, [si+disp]`). SI/DI survive the
  // call; the index source must be unchanged throughout.
  for (const call of f51fRtlAfterPushCalls) {
    const callBi = blocks.findIndex(b => b.insts.includes(call));
    const code = callBi >= 0 ? (blocks[callBi].insts as MirInst[]) : undefined;
    if (!code) continue;
    const ci = code.indexOf(call);
    let start = ci - 1;
    while (start >= 0 && code[start].op !== "call" && code[start].op !== "int") start--;
    const before = code.slice(start + 1, ci);
    const scaledAt = before.findLastIndex(n => n.op === "imul" && n.operands.length === 3 &&
      n.operands[0].kind === "reg16" && n.operands[2]?.kind === "imm");
    if (scaledAt < 0) continue;
    const scale = before[scaledAt];
    const [scaled, rawSource, factor] = scale.operands as [Extract<MirOperand, { kind: "reg16" }>, MirOperand, MirOperand];
    let source: MirOperand = rawSource;
    if (!preservesLegacyLirEncoding(lir) && same(scaled, rawSource)) {
      // F57d: `imul bx, bx, K` where `bx` was loaded from an unmodified private
      // frame slot `[bp+d]` earlier in the same block still scales `[bp+d]`.
      for (let j = start + 1 + scaledAt - 1; j >= 0; j--) {
        const m = code[j];
        const eff = describeMirInst(m);
        if (m.op === "mov" && same(m.operands[0], scaled) && m.operands[1]?.kind === "mem" &&
            m.operands[1].base === "bp" && !m.operands[1].index && (!m.operands[1].seg || m.operands[1].seg === "ss") &&
            m.operands[1].width === 2) {
          source = m.operands[1];
          break;
        }
        if (m.op === "call" || m.op === "int" || eff.writesRegs.some(l => lanesOfReg(scaled.reg).includes(l))) break;
      }
    }
    const sourceOk = source.kind === "reg16" ? !["ax", "bx", "cx", "dx"].includes(source.reg) && source.reg !== scaled.reg
      : source.kind === "mem" && source.base === "bp" && !source.index && (!source.seg || source.seg === "ss") &&
        source.width === 2 && ![...addressTakenSpills].some(t => t <= source.disp + 1 && source.disp < t + 4);
    if (!sourceOk) continue;
    const writesSource = (n: MirInst) => source.kind === "reg16"
      ? describeMirInst(n).writesRegs.some(l => lanesOfReg(source.reg).includes(l))
      : n.op !== "call" && n.op !== "int" && describeMirInst(n).memory !== "read" && describeMirInst(n).memory !== "none" &&
        n.op !== "push" && f51TouchesFrameSlot(n, source as MirMemOperand);
    const afterScale = before.slice(scaledAt + 1);
    if (afterScale.some(n => describeMirInst(n).writesRegs.some(l => lanesOfReg(scaled.reg).includes(l)) || writesSource(n))) continue;
    // The rescale after the call, before anything touches its target.
    let targetCode: MirInst[] = code;
    let k = ci + 1;
    let betweenInsts: MirInst[] = [];
    for (; k < code.length; k++) {
      const n = code[k];
      if (n.op === "imul" && n.operands.length === 3 && n.operands[0].kind === "reg16" &&
          (n.operands[0].reg === "si" || n.operands[0].reg === "di") && same(n.operands[1], source) &&
          same(n.operands[2], factor)) break;
      if (n.op === "int" || describeMirInst(n).isTerminator || writesSource(n) ||
          n.op === "call" && !f51fRtlAfterPushCalls.has(n)) { k = code.length; break; }
    }
    if (k < code.length) {
      betweenInsts = code.slice(0); // marker: handled by same-block path below
    } else if (!preservesLegacyLirEncoding(lir) && source.kind === "mem") {
      // F57d: also allow the matching rescale in a closely following block
      // reached through a short internal clamp diamond (no external entry,
      // no writes to the private frame source, SI/DI preserved across calls).
      const scanned: MirInst[] = [];
      let foundBi = -1, foundK = -1;
      for (let bi = callBi; bi < Math.min(blocks.length, callBi + 6) && foundBi < 0; bi++) {
        const bInsts = blocks[bi].insts as MirInst[];
        const fromIdx = bi === callBi ? ci + 1 : 0;
        if (bi > callBi) {
          const lbl = blocks[bi].label;
          const externalJump = blocks.some((ob, obi) => obi < callBi && ob.insts.some(mi =>
            describeMirInst(mi).branchTarget === lbl));
          if (externalJump) break;
        }
        for (let idx = fromIdx; idx < bInsts.length; idx++) {
          const n = bInsts[idx];
          if (n.op === "imul" && n.operands.length === 3 && n.operands[0].kind === "reg16" &&
              (n.operands[0].reg === "si" || n.operands[0].reg === "di") && same(n.operands[1], source) &&
              same(n.operands[2], factor)) {
            foundBi = bi; foundK = idx; break;
          }
          if (n.op === "int" || n.op === "ret" || n.op === "retf" || writesSource(n)) {
            foundBi = -2; break;
          }
          scanned.push(n);
        }
        if (foundBi === -2) break;
      }
      if (foundBi > callBi && foundK >= 0) {
        targetCode = blocks[foundBi].insts as MirInst[];
        k = foundK;
        betweenInsts = scanned;
      }
    }
    if (k >= targetCode.length) continue;
    const target = targetCode[k].operands[0] as Extract<MirOperand, { kind: "reg16" }>;
    const targetLanes = lanesOfReg(target.reg);
    const lastPush = before.findLastIndex(n => n.op === "push");
    const insertAt = start + 1 + Math.max(lastPush, scaledAt) + 1;
    const mid = targetCode === code ? code.slice(insertAt, k) : [...code.slice(insertAt, ci), ...betweenInsts];
    if (mid.some(n => n !== call && (describeMirInst(n).readsRegs.some(l => targetLanes.includes(l)) ||
        describeMirInst(n).writesRegs.some(l => targetLanes.includes(l)))) ||
        describeMirInst(call).writesRegs.some(l => targetLanes.includes(l)) ||
        code.slice(insertAt, ci).some(n => describeMirInst(n).writesRegs.some(l => lanesOfReg(scaled.reg).includes(l)))) continue;
    targetCode.splice(k, 1);
    code.splice(insertAt, 0, { op: "mov", operands: [target, scaled], origin: targetCode[k - 1]?.origin ?? call.origin,
      encoding: defaultRegDir === "r" ? { dir: "r" } : undefined });
  }
  // A marked scale followed by a private frame-slot store is an explicit
  // index cache. Propagate the proof across control edges, invalidating it
  // on writes to the source index or the cache slot. Track residency in
  // the destination register separately, since dispatch and calls clobber it.
  if (cacheIndexSeeds.length) {
    const indices = new Map(blocks.map((b, i) => [b.label, i]));
    const edges = blocks.map((b, i) => {
      const targets = new Set<number>();
      for (const inst of b.insts) {
        const target = describeMirInst(inst).branchTarget;
        if (target !== undefined && indices.has(target)) targets.add(indices.get(target)!);
        if (inst.op === "jmp" && inst.operands[0]?.kind === "mem")
          for (const t of dataTables.find(t => t.label === (inst.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
            targets.add(indices.get(t)!);
      }
      const last = [...b.insts].reverse().find(inst => inst.op !== "nop");
      if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length) targets.add(i + 1);
      return [...targets];
    });
    for (const seed of cacheIndexSeeds) {
      const code = blocks.find(b => b.insts.includes(seed))?.insts;
      const store = code?.[code.indexOf(seed) + 1];
      const [dst, src, factor] = seed.operands;
      const slot = store?.operands[0];
      if (typedIndexSeeds.has(seed)) {
        if (dst.kind !== "reg16" || !BASE_REGS.includes(dst.reg as typeof BASE_REGS[number]) ||
            (same(dst, src) && preservesLegacyLirEncoding(lir)) || factor.kind !== "imm" || !(src.kind === "reg16" ||
              src.kind === "mem" && src.width === 2 && !src.index && (!src.base || src.base === "bp")))
          failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"cache-index requires an independent word source and address register"});
        if (!same(dst, src)) registerIndexSeeds.add(seed);
        continue;
      }
      if (dst.kind !== "reg16" || src.kind !== "reg16" || same(dst, src) || factor.kind !== "imm" ||
          store?.op !== "mov" || !slot || slot.kind !== "mem" || slot.base !== "bp" || slot.index || slot.disp >= 0 ||
          slot.width !== 2 || !same(store.operands[1], dst) || !lir.vars.some(v => {
            const l = alloc.varLocs.get(v.id);
            return l?.kind === "stack" && l.bpOffset === slot.disp && l.width === 2 && !addressTakenVars(lir).has(v.id);
          })) failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "cache-index requires a scale stored immediately in a private frame word" });
      const matches = (i: MirInst) => i.op === "imul" && i.operands.length === 3 && seed.operands.every((o, j) => same(o, i.operands[j]));
      const writesCache = (i: MirInst): boolean => {
        const effect = describeMirInst(i);
        if (effect.memory !== "write" && effect.memory !== "read-write") return false;
        return i.operands.some(op => op.kind === "mem" && op.base === "bp" && !op.index &&
          (op.seg ?? "ss") === (slot.seg ?? "ss") &&
          op.disp < slot.disp + slot.width && slot.disp < op.disp + op.width);
      };
      const step = (state: number, i: MirInst): number => {
        if (i === store) return 3;
        if (matches(i)) return (state & 1) | 2;
        const e = describeMirInst(i);
        if (e.writesRegs.some(l => operandLanes(src).includes(l)) || writesCache(i)) return 0;
        return e.writesRegs.some(l => operandLanes(dst).includes(l)) ? state & 1 : state;
      };
      const entry: (number | undefined)[] = new Array(blocks.length);
      entry[0] = 0;
      const work = new Set<number>([0]);
      while (work.size) {
        const i = work.values().next().value!; work.delete(i);
        const state = blocks[i].insts.reduce(step, entry[i]!);
        for (const next of edges[i]) {
          const joined = entry[next] === undefined ? state : entry[next]! & state;
          if (joined !== entry[next]) { entry[next] = joined; work.add(next); }
        }
      }
      for (const [bi, block] of blocks.entries()) {
        if (entry[bi] === undefined) continue;
        let state = entry[bi]!;
        const keep: MirInst[] = [];
        for (const [ii, inst] of block.insts.entries()) {
          const dead = (): boolean => {
            const e = describeMirInst(inst), pending = new Set([...e.writesFlags, ...e.clobbersFlags]);
            for (const next of block.insts.slice(ii + 1)) {
              const effect = describeMirInst(next);
              if (effect.readsFlags.some(f => pending.has(f))) return false;
              for (const f of [...effect.writesFlags, ...effect.clobbersFlags]) pending.delete(f);
              if (!pending.size) return true;
              if (effect.isTerminator) return false;
            }
            return false;
          };
          if (!cacheIndexSeeds.includes(inst) && matches(inst) && (state & 1) && dead()) {
            if (!(state & 2)) keep.push({ op: "mov", operands: [dst, slot], origin: inst.origin });
          } else keep.push(inst);
          state = step(state, inst);
        }
        (block.insts as MirInst[]).splice(0, block.insts.length, ...keep);
      }
    }
  }
  // Register-only cache-index seeds opt into same-block reuse. Match the
  // complete scale (IMUL or MOV/SHL); an unknown write kills memory-source
  // proofs, and every written register lane kills dependent proofs.
  if (registerIndexSeeds.size || shiftIndexSeeds.size) for (const block of blocks) {
    type Scale = { dst: MirOperand; src: MirOperand; factor: number; shift: boolean; start: number; end: number };
    const code = block.insts;
    const active: Scale[] = [], keep: MirInst[] = [];
    const frameWord = (o: MirOperand) => o.kind === "mem" && o.width === 2 && !o.index && (!o.base || o.base === "bp");
    const scaleAt = (i: number): Scale | undefined => {
      const inst = code[i], [dst, src, factor] = inst.operands;
      if (dst?.kind !== "reg16" || !BASE_REGS.includes(dst.reg as typeof BASE_REGS[number]) || !src) return;
      if (inst.op === "imul" && factor?.kind === "imm" && !overlaps(dst,src) &&
          (src.kind === "reg16" || frameWord(src))) return {dst,src,factor:factor.value,shift:false,start:i,end:i};
      const next = code[i+1];
      if (inst.op === "mov" && !overlaps(dst,src) && (src.kind === "reg16" || frameWord(src)) &&
          next?.op === "shl" && same(next.operands[0],dst) && next.operands[1]?.kind === "imm")
        return {dst,src,factor:next.operands[1].value,shift:true,start:i,end:i+1};
    };
    const flagsDeadAfter = (i: number): boolean => {
      const e = describeMirInst(code[i]), pending = new Set([...e.writesFlags,...e.clobbersFlags]);
      for (const next of code.slice(i+1)) {
        const eff = describeMirInst(next);
        if (eff.readsFlags.some(f=>pending.has(f))) return false;
        for (const f of [...eff.writesFlags,...eff.clobbersFlags]) pending.delete(f);
        if (!pending.size || next.op === "ret" || next.op === "retf") return true;
        if (eff.isTerminator) return false;
      }
      return false;
    };
    const invalidate = (inst: MirInst) => {
      const eff = describeMirInst(inst);
      for (let j=active.length-1;j>=0;j--) {
        const {dst,src} = active[j];
        const written = eff.writesRegs;
        // Stack pushes cannot modify a named frame slot; all other opaque
        // stores/calls invalidate memory dependencies conservatively.
        const memoryWrite = eff.memory === "write" || eff.memory === "read-write";
        if ([...operandLanes(dst),...operandLanes(src)].some(l=>written.includes(l)) ||
            src.kind === "mem" && (written.includes("ds") || written.includes("ss") ||
              memoryWrite && inst.op !== "push" && inst.op !== "pushf")) active.splice(j,1);
      }
    };
    for(let i=0;i<code.length;i++) {
      const scale=scaleAt(i);
      if (scale) {
        const seed=registerIndexSeeds.has(code[scale.end]) || shiftIndexSeeds.has(code[scale.end]);
        const hit=active.some(c=>same(c.dst,scale.dst)&&same(c.src,scale.src)&&c.factor===scale.factor&&c.shift===scale.shift);
        if (hit && flagsDeadAfter(scale.end)) { i=scale.end; continue; }
        for(let j=i;j<=scale.end;j++) { invalidate(code[j]); keep.push(code[j]); }
        if(seed || hit) active.push(scale);
        i=scale.end;
      } else { invalidate(code[i]); keep.push(code[i]); }
    }
    (block.insts as MirInst[]).splice(0,code.length,...keep);
  }
  // Reuse an already scaled index in the same block when both the source
  // and destination registers are unchanged. Do not remove IMUL if any of
  // its flag effects are consumed before another instruction kills them.
  if (defaultRegDir === "r") for (const block of blocks) {
    const cached: MirInst[] = [];
    const keep: MirInst[] = [];
    let zeroArgumentHigh = false;
    const flagsDead = (at: number): boolean => {
      const effect = describeMirInst(block.insts[at]);
      const pending = new Set([...effect.writesFlags, ...effect.clobbersFlags]);
      for (const next of block.insts.slice(at + 1)) {
        const e = describeMirInst(next);
        if (e.readsFlags.some(f => pending.has(f))) return false;
        for (const f of [...e.writesFlags, ...e.clobbersFlags]) pending.delete(f);
        if (!pending.size || next.op === "ret" || next.op === "retf") return true;
        if (e.isTerminator) return false;
      }
      return false;
    };
    const frameWord = (o: MirOperand) => o.kind === "mem" && o.width === 2 && !o.index && (!o.base || o.base === "bp");
    for (const [i, inst] of block.insts.entries()) {
      const [dst, src, count] = inst.operands;
      const scale = inst.op === "imul" && inst.operands.length === 3 && dst.kind === "reg16" &&
        (src.kind === "reg16" || (!preservesLegacyLirEncoding(lir) && frameWord(src))) &&
        !overlaps(dst, src) && count.kind === "imm";
      if (scale && cached.some(old => old.operands.every((o, j) => same(o, inst.operands[j]))) && flagsDead(i)) continue;
      const next = block.insts[i + 1];
      const clearsHighForPush = (inst.op === "sub" || inst.op === "xor") &&
        same(dst, reg("ah")) && same(src, reg("ah")) && next?.op === "push" && same(next.operands[0], reg("ax"));
      // Consecutive zero-extended byte arguments can use the same proven
      // zero high lane even while AL is overwritten by the next byte load.
      if (clearsHighForPush && zeroArgumentHigh && flagsDead(i)) continue;
      const eff = describeMirInst(inst);
      const writes = eff.writesRegs;
      const memWrite = eff.memory === "write" || eff.memory === "read-write";
      if (writes.includes("ah")) zeroArgumentHigh = clearsHighForPush;
      for (let j = cached.length - 1; j >= 0; j--) {
        const cSrc = cached[j].operands[1];
        if (cached[j].operands.slice(0, 2).some(o => operandLanes(o).some(l => writes.includes(l))) ||
            (cSrc.kind === "mem" && (writes.includes("ds") || writes.includes("ss") ||
              (memWrite && inst.op !== "push" && inst.op !== "pushf")))) cached.splice(j, 1);
      }
      if (scale) cached.push(inst);
      keep.push(inst);
    }
    if (keep.length !== block.insts.length) (block.insts as MirInst[]).splice(0, block.insts.length, ...keep);
  }
  // Two or more calls (including multiple independent groups per function)
  // may share identical trailing argument pushes, the call itself, and the
  // epilogue or continuation jump. Keep branch-specific prefixes and let the
  // verifier prove equal stack depth at each new join.
  if (sharedTailCalls.length) {
    const equivalent = (a: MirInst, b: MirInst): boolean => {
      const { origin: _a, ...left } = a, { origin: _b, ...right } = b;
      return JSON.stringify(left) === JSON.stringify(right);
    };
    const stripOrigin = (inst: MirInst): string => {
      const { origin: _o, ...rest } = inst;
      if (!preservesLegacyLirEncoding(lir) && rest.op === "call" && rest.callLayout && rest.callRegisterBytes) {
        // Aliased extern stubs can describe the same physical arguments in
        // a different source order. Keep the verifier's ABI contract, but
        // compare register/width pairs in physical-register order.
        const pairs = rest.callLayout.registers.map((r, i) => ({ r, width: rest.callRegisterBytes![i] }))
          .sort((a, b) => a.r.localeCompare(b.r));
        return JSON.stringify({ ...rest,
          callLayout: { ...rest.callLayout, registers: pairs.map(p => p.r) },
          callRegisterBytes: pairs.map(p => p.width),
        });
      }
      return JSON.stringify(rest);
    };
    const stripPad = (code: readonly MirInst[]) => {
      let end = code.length;
      while (end && code[end - 1].op === "nop") end--;
      return end;
    };
    const invalid = () => failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "shared-call requires two or more equivalent terminal or continuation call tails" });
    // Follow a single continuation without allowing the outgoing stack
    // depth to become observable. A common epilogue may already reset SP.
    const terminalResetPath = (bi: number, from: number, seen = new Set<number>()): "mov" | "leave" | "pop" | undefined => {
      if (bi < 0 || bi >= blocks.length || seen.has(bi)) return undefined;
      seen.add(bi);
      for (const op of blocks[bi].insts.slice(from)) {
        if (op.op === "leave") return "leave";
        if (op.op === "mov" && same(op.operands[0], reg("sp")) && same(op.operands[1], reg("bp"))) return "mov";
        if (op.op === "pop" && same(op.operands[0], reg("bp"))) return "pop";
        if (op.op === "jmp" && op.operands[0]?.kind === "label") {
          const target = op.operands[0].label;
          return terminalResetPath(blocks.findIndex(b => b.label === target), 0, seen);
        }
        const eff = describeMirInst(op);
        if (eff.stackDelta !== 0 || eff.readsRegs.includes("sp") ||
            eff.writesRegs.includes("sp") || eff.writesRegs.includes("bp") || eff.isTerminator || op.op === "call") return undefined;
      }
      return terminalResetPath(bi + 1, 0, seen);
    };
    type ShareSite = {
      block: MirBlock;
      blockIdx: number;
      index: number;
      end: number;
      key: string;
      isReturn: boolean;
      isFallthrough: boolean;
      explicitAnchor: boolean;
    };
    const siteList: ShareSite[] = [];
    const usedBlocks = new Set<MirBlock>();
    // Deferred site pads trail the call/jump tail. stripPad treats them as
    // padding, and the rewrite below preserves them after each site's jump.
    for (const [call, pads] of sharedTrailingPads) {
      const block = blocks.find(b => b.insts.includes(call));
      if (!block) invalid();
      for (const pad of pads) for (let n = pad === "nop3" ? 3 : pad === "nop2" ? 2 : pad ? 1 : 0; n > 0; n--)
        (block!.insts as MirInst[]).push({ op: "nop", operands: [] });
    }
    for (const call of sharedTailCalls) {
      const blockIdx = blocks.findIndex(b => b.insts.includes(call));
      if (blockIdx < 0) invalid();
      const block = blocks[blockIdx];
      if (usedBlocks.has(block)) invalid();
      usedBlocks.add(block);
      const index = block.insts.indexOf(call);
      if (explicitSharedResets.has(call) && alloc.localStackBytes > 0) {
        // Resetting SP releases the local frame. No subsequent call, push,
        // or stack adjustment may reuse those slots before function exit.
        if (!terminalResetPath(blockIdx, index + 2)) invalid();
        const code = block.insts as MirInst[];
        if (code[index + 2]?.op === "mov" && same(code[index + 2].operands[0], reg("sp")) &&
            same(code[index + 2].operands[1], reg("bp"))) code.splice(index + 2, 1);
      }
      const end = stripPad(block.insts);
      const tail = block.insts.slice(index, end);
      if (tail.length === 0) invalid();
      const last = tail.at(-1)!;
      const explicitAnchor = sharedTailAnchorCalls.has(call);
      if (last.op === "ret" || last.op === "retf") {
        siteList.push({
          block, blockIdx, index, end,
          key: "RET|" + tail.map(stripOrigin).join(";"),
          isReturn: true, isFallthrough: false, explicitAnchor,
        });
      } else if (!preservesLegacyLirEncoding(lir) && last.op === "jmp" && last.operands[0]?.kind === "label") {
        const target = last.operands[0].label;
        const core = tail.slice(0, -1);
        siteList.push({
          block, blockIdx, index, end,
          key: "CONT:" + target + "|" + core.map(stripOrigin).join(";"),
          isReturn: false, isFallthrough: false, explicitAnchor,
        });
      } else if (!preservesLegacyLirEncoding(lir) && blockIdx + 1 < blocks.length) {
        const target = blocks[blockIdx + 1].label;
        siteList.push({
          block, blockIdx, index, end,
          key: "CONT:" + target + "|" + tail.map(stripOrigin).join(";"),
          isReturn: false, isFallthrough: true, explicitAnchor,
        });
      } else {
        invalid();
      }
    }
    const groups = new Map<string, ShareSite[]>();
    for (const s of siteList) {
      const g = groups.get(s.key) ?? [];
      g.push(s);
      groups.set(s.key, g);
    }
    // A full shared call historically uses POP CX or resets an empty
    // frame. For post-only sharing, retain each call's ABI and use a
    // common explicit byte-count cleanup instead.
    const postCleanup = (s: ShareSite): MirInst | undefined => {
      if (preservesLegacyLirEncoding(lir)) return undefined;
      const call = s.block.insts[s.index], cleanup = s.block.insts[s.index + 1];
      if (explicitSharedResets.has(call)) return undefined;
      if (call.callLayout?.cleanup !== "caller" || !call.callLayout.stackBytes || !cleanup) return undefined;
      if (cleanup.op === "mov" && same(cleanup.operands[0], reg("sp")) && same(cleanup.operands[1], reg("bp")) ||
          cleanup.op === "pop" && same(cleanup.operands[0], reg("cx")) && call.callLayout.stackBytes === 2) {
        return { op: "add", operands: [reg("sp"), imm(call.callLayout.stackBytes)], origin: cleanup.origin };
      }
      return undefined;
    };
    const postKeyOf = (s: ShareSite, normalize = false): string | undefined => {
      if (preservesLegacyLirEncoding(lir)) return undefined;
      const tail = s.block.insts.slice(s.index + 1, s.end);
      const core = s.isReturn ? tail : s.isFallthrough ? tail : tail.slice(0, -1);
      if (normalize && core.length) core[0] = postCleanup(s) ?? core[0];
      const reset = explicitSharedResets.has(s.block.insts[s.index]) &&
        core[0]?.op === "mov" && same(core[0].operands[0], reg("sp")) && same(core[0].operands[1], reg("bp"));
      if (!reset && (core.length === 0 || core[0].op !== "add" ||
          core[0].operands[0]?.kind !== "reg16" || core[0].operands[0].reg !== "sp")) return undefined;
      const prefix = s.isReturn ? "RET|" : (() => {
        const last = s.block.insts[s.end - 1];
        const target = !s.isFallthrough && last?.op === "jmp" && last.operands[0]?.kind === "label"
          ? last.operands[0].label : blocks[s.blockIdx + 1]?.label;
        return target ? "CONT:" + target + "|" : undefined;
      })();
      return prefix ? "POST|" + prefix + core.map(stripOrigin).join(";") : undefined;
    };
    const fullGroups: ShareSite[][] = [];
    const singletons: ShareSite[] = [];
    for (const g of groups.values()) {
      if (g.length >= 2) fullGroups.push(g);
      else singletons.push(g[0]);
    }
    const postExtrasByAnchor = new Map<ShareSite, ShareSite[]>();
    const unmatchedSingletons: ShareSite[] = [];
    const chooseShareAnchor = (group: ShareSite[]): ShareSite => {
      if (!preservesLegacyLirEncoding(lir)) {
        const explicit = group.filter(s => sharedCallAnchors.get(s.block.insts[s.index]) === "here");
        if (explicit.length > 1) invalid();
        const requested = explicit[0] ?? (group.some(s => sharedCallAnchors.get(s.block.insts[s.index]) === "first")
          ? group.reduce((best, s) => s.blockIdx < best.blockIdx ? s : best) : undefined);
        if (requested) return requested;
      }
      const fallthrough = group.find(s => s.isFallthrough);
      if (fallthrough) return fallthrough;
      if (!preservesLegacyLirEncoding(lir)) {
        const explicit = group.find(s => s.explicitAnchor);
        if (explicit) return explicit;
        // Prefer a continuation jump that will disappear after empty-block
        // elimination. Otherwise keep the existing late anchor: moving
        // a real jump to another site can increase its relaxed width.
        const adjacent = group.find(s => {
          const last = s.block.insts[s.end - 1];
          if (s.isReturn || last.op !== "jmp" || last.encoding?.branchWidth ||
              last.operands[0]?.kind !== "label" || s.end !== s.block.insts.length) return false;
          for (let i = s.blockIdx + 1; i < blocks.length; i++) {
            if (blocks[i].label === last.operands[0].label) return true;
            if (blocks[i].insts.length) break;
          }
          return false;
        });
        if (adjacent) return adjacent;
      }
      return group.reduce((best, s) => (s.blockIdx > best.blockIdx ? s : best), group[0]);
    };
    const fullAnchors = fullGroups.map(chooseShareAnchor);
    for (const s of singletons) {
      const pk = postKeyOf(s);
      const normalized = postKeyOf(s, true);
      const host = (pk ? fullAnchors.find(a => postKeyOf(a) === pk) : undefined) ??
        (normalized ? fullAnchors.find(a => postKeyOf(a, true) === normalized) : undefined);
      if (host) {
        const list = postExtrasByAnchor.get(host) ?? [];
        list.push(s);
        postExtrasByAnchor.set(host, list);
      } else {
        unmatchedSingletons.push(s);
      }
    }
    // Full groups may have distinct call instructions but identical
    // continuations. Allocate the common label before rewriting any site.
    const fullPostGroups = new Map<string, ShareSite[]>();
    const fullPosts = new Map<ShareSite, { host: ShareSite; label: string }>();
    if (!preservesLegacyLirEncoding(lir)) {
      for (const anchor of fullAnchors) {
        const key = postKeyOf(anchor, true);
        if (key) fullPostGroups.set(key, [...(fullPostGroups.get(key) ?? []), anchor]);
      }
      for (const group of fullPostGroups.values()) {
        if (group.length < 2) continue;
        // Call anchors are independent of cleanup placement. Prefer a
        // fallthrough continuation, otherwise the latest call anchor.
        const host = group.find(s => s.isFallthrough) ??
          group.reduce((best, s) => s.blockIdx > best.blockIdx ? s : best);
        const sharedPost = fresh("shared_cleanup");
        for (const anchor of group) {
          fullPosts.set(anchor, { host, label: sharedPost });
          if (anchor === host) continue;
          postExtrasByAnchor.set(host, [...(postExtrasByAnchor.get(host) ?? []), ...(postExtrasByAnchor.get(anchor) ?? [])]);
          postExtrasByAnchor.delete(anchor);
        }
      }
    }
    const postGroups = new Map<string, ShareSite[]>();
    for (const s of unmatchedSingletons) {
      const pk = postKeyOf(s, true);
      if (!pk) { invalid(); continue; }
      const g = postGroups.get(pk) ?? [];
      g.push(s);
      postGroups.set(pk, g);
    }
    const postOnlyGroups: ShareSite[][] = [];
    for (const g of postGroups.values()) {
      if (g.length < 2) invalid();
      postOnlyGroups.push(g);
    }
    const explicitPost = (s: ShareSite): MirInst[] => {
      const post = s.block.insts.slice(s.index + 1);
      post[0] = postCleanup(s) ?? post[0];
      return post;
    };
    const shareablePrefixOp = (op: MirInst["op"]) =>
      op === "push" || (!preservesLegacyLirEncoding(lir) && (op === "mov" || op === "cwd" || op === "lea" || op === "sub"));
    type WorkItem = { kind: "full" | "post"; group: ShareSite[]; anchor: ShareSite };
    const workItems: WorkItem[] = [
      ...fullGroups.map((group, i) => ({ kind: "full" as const, group, anchor: fullAnchors[i] })),
      ...postOnlyGroups.map(group => ({ kind: "post" as const, group, anchor: chooseShareAnchor(group) })),
    ].sort((a, b) => Math.max(...b.group.map(s => s.blockIdx)) - Math.max(...a.group.map(s => s.blockIdx)));
    for (const item of workItems) {
      const group = item.group;
      const anchor = item.anchor;
      const others = group.filter(s => s !== anchor);
      if (item.kind === "post") {
        const sharedPost = fresh("shared_cleanup");
        const anchorBi = blocks.indexOf(anchor.block);
        const anchorCut = anchor.index + 1;
        blocks[anchorBi] = { ...anchor.block, insts: anchor.block.insts.slice(0, anchorCut) };
        blocks.splice(anchorBi + 1, 0, { label: sharedPost, insts: explicitPost(anchor) });
        const sortedOthers = [...others].sort((a, b) => blocks.indexOf(b.block) - blocks.indexOf(a.block));
        for (const other of sortedOthers) {
          const obi = blocks.indexOf(other.block);
          const oCut = other.index + 1;
          const pad = other.block.insts.slice(other.end);
          blocks[obi] = { ...other.block, insts: [...other.block.insts.slice(0, oCut), { op: "jmp", operands: [label(sharedPost)] }] };
          if (pad.length) blocks.splice(obi + 1, 0, { label: fresh("shared_call_pad"), insts: pad });
        }
        continue;
      }
      let prefixLen = 0;
      while (true) {
        const ai = anchor.index - prefixLen - 1;
        if (ai < 0 || !shareablePrefixOp(anchor.block.insts[ai].op)) break;
        const refInst = anchor.block.insts[ai];
        if (!others.every(o => {
          const oi = o.index - prefixLen - 1;
          return oi >= 0 && shareablePrefixOp(o.block.insts[oi].op) && equivalent(o.block.insts[oi], refInst);
        })) break;
        prefixLen++;
      }
      // F43b: nested prefix sharing. With three or more sites, a subset of
      // two or more may agree on further shareable instructions just above
      // the common prefix (e.g. two arms `push ax` where the anchor pushes
      // a memory word). Emit that sub-prefix once, behind a fresh
      // `shared_call_prefix` label that the other subset members jump to.
      // Every member already ends in a jump to (or falls into) the shared
      // call, so this only removes the duplicated sub-prefix bytes.
      // F50b: with four or more sites, several disjoint buckets may each
      // share their own sub-prefix behind a separate label.
      type SubPrefix = { sites: ShareSite[]; len: number; anchor: ShareSite; label: string };
      const subPrefixes: SubPrefix[] = [];
      if (!preservesLegacyLirEncoding(lir) && group.length >= 3) {
        const instAt = (s: ShareSite, depth: number): MirInst | undefined => {
          const k = s.index - prefixLen - 1 - depth;
          return k >= 0 && shareablePrefixOp(s.block.insts[k].op) ? s.block.insts[k] : undefined;
        };
        const buckets = new Map<string, ShareSite[]>();
        for (const s of group) {
          const first = instAt(s, 0);
          if (!first) continue;
          const key = stripOrigin(first);
          buckets.set(key, [...(buckets.get(key) ?? []), s]);
        }
        const candidates: { sites: ShareSite[]; len: number; gain: number }[] = [];
        for (const members of buckets.values()) {
          // A bucket of every site would have extended the common prefix.
          if (members.length < 2 || members.length === group.length) continue;
          let len = 1;
          for (;;) {
            const ref = instAt(members[0], len);
            if (!ref || !members.every(m => { const x = instAt(m, len); return x !== undefined && equivalent(x, ref); })) break;
            len++;
          }
          candidates.push({ sites: members, len, gain: (members.length - 1) * len });
        }
        // Buckets are disjoint (keyed by their first instruction). The
        // historical single-bucket choice keeps the first maximal gain.
        const best = candidates.reduce<typeof candidates[number] | undefined>((b, c) => !b || c.gain > b.gain ? c : b, undefined);
        const chosen = best ? (group.length >= 4 ? [best, ...candidates.filter(c => c !== best)] : [best]) : [];
        for (const c of chosen) {
          const subAnchor = c.sites.includes(anchor) ? anchor
            : c.sites.find(s => s.explicitAnchor) ??
              c.sites.reduce((b, s) => s.blockIdx > b.blockIdx ? s : b);
          subPrefixes.push({ sites: c.sites, len: c.len, anchor: subAnchor, label: fresh("shared_call_prefix") });
        }
      }
      const subOf = (s: ShareSite) => subPrefixes.find(p => p.sites.includes(s));
      const anchorSub = subOf(anchor);
      const shared = fresh("shared_call");
      const postExtras = postExtrasByAnchor.get(anchor) ?? [];
      const fullPost = fullPosts.get(anchor);
      const sharedPost = fullPost?.label ?? (postExtras.length ? fresh("shared_cleanup") : undefined);
      const remotePost = fullPost !== undefined && fullPost.host !== anchor;
      const postAnchor = sharedPost && !remotePost && !anchor.isFallthrough
        ? postExtras.find(s => s.isFallthrough) : undefined;
      const anchorBi = blocks.indexOf(anchor.block);
      const anchorCut = anchor.index - prefixLen;
      if (anchorSub) {
        // The anchor itself carries the sub-prefix and falls into the call.
        const subCut = anchorCut - anchorSub.len;
        blocks[anchorBi] = { ...anchor.block, insts: anchor.block.insts.slice(0, subCut) };
        blocks.splice(anchorBi + 1, 0, { label: anchorSub.label, insts: anchor.block.insts.slice(subCut, anchorCut) });
      } else {
        blocks[anchorBi] = { ...anchor.block, insts: anchor.block.insts.slice(0, anchorCut) };
      }
      const sharedBi = anchorSub ? anchorBi + 1 : anchorBi;
      if (sharedPost && (remotePost || postAnchor)) {
        const anchorPad = anchor.block.insts.slice(anchor.end);
        blocks.splice(sharedBi + 1, 0,
          { label: shared, insts: [...anchor.block.insts.slice(anchorCut, anchor.index + 1), { op: "jmp", operands: [label(sharedPost)] }] },
          ...(anchorPad.length ? [{ label: fresh("shared_call_pad"), insts: anchorPad }] : []));
        if (postAnchor) {
          const pbi = blocks.indexOf(postAnchor.block);
          const pCut = postAnchor.index + 1;
          blocks[pbi] = { ...postAnchor.block, insts: postAnchor.block.insts.slice(0, pCut) };
          blocks.splice(pbi + 1, 0, { label: sharedPost, insts: explicitPost(postAnchor) });
        }
      } else if (sharedPost) {
        blocks.splice(sharedBi + 1, 0,
          { label: shared, insts: anchor.block.insts.slice(anchorCut, anchor.index + 1) },
          { label: sharedPost, insts: explicitPost(anchor) });
      } else {
        blocks.splice(sharedBi + 1, 0, { label: shared, insts: anchor.block.insts.slice(anchorCut) });
      }
      // Patch non-anchor sites in descending block index order (in case padding blocks are spliced).
      const allPatches: { site: ShareSite; cut: number; target: string; prefix?: SubPrefix }[] = [
        ...others.map(site => {
          const sub = subOf(site);
          return !sub
            ? { site, cut: site.index - prefixLen, target: shared }
            : site === sub.anchor
              ? { site, cut: site.index - prefixLen - sub.len, target: shared, prefix: sub }
              : { site, cut: site.index - prefixLen - sub.len, target: sub.label };
        }),
        ...(sharedPost ? postExtras.filter(site => site !== postAnchor).map(site => ({ site, cut: site.index + 1, target: sharedPost })) : []),
      ].sort((a, b) => blocks.indexOf(b.site.block) - blocks.indexOf(a.site.block));
      for (const p of allPatches) {
        const obi = blocks.indexOf(p.site.block);
        const pad = p.site.block.insts.slice(p.site.end);
        const jump: MirInst = { op: "jmp", operands: [label(p.target)] };
        if (p.prefix) {
          // Sub-anchor: `...; shared_call_prefix: <sub-prefix>; jmp shared_call`.
          blocks[obi] = { ...p.site.block, insts: p.site.block.insts.slice(0, p.cut) };
          blocks.splice(obi + 1, 0, { label: p.prefix.label,
            insts: [...p.site.block.insts.slice(p.cut, p.cut + p.prefix.len), jump] });
          if (pad.length) blocks.splice(obi + 2, 0, { label: fresh("shared_call_pad"), insts: pad });
          continue;
        }
        blocks[obi] = { ...p.site.block, insts: [...p.site.block.insts.slice(0, p.cut), jump] };
        if (pad.length) blocks.splice(obi + 1, 0, { label: fresh("shared_call_pad"), insts: pad });
      }
    }
    // F56a: F50b has factored the straight-line store/push/call tails.
    // Extend those tails through identical one-armed clamp diamonds, but
    // leave the staged RTL pushes and the arm-specific updates at each site.
    if (!preservesLegacyLirEncoding(lir)) {
      const rtlSites = new Map(fullGroups.flatMap(group => group.filter(s => {
        const call = s.block.insts[s.index];
        return call.origin && hints.peek("lir", call.origin.nodeId, "order") === "rtl" &&
          ["shared-call", "shared-call-anchor"].includes(hints.peek("select", call.origin.nodeId, "form") ?? "");
      }).map(s => [s.block.label, s] as const)));
      // Resolve only unadorned jumps and empty fallthroughs. In particular,
      // pads, hinted jumps, and side effects are not transparent.
      const tailTarget = (start: number): string | undefined => {
        const seen = new Set<number>();
        for (let i = start; i >= 0 && i < blocks.length && !seen.has(i);) {
          seen.add(i);
          const b = blocks[i];
          if (b.label.startsWith("shared_call_") && b.insts.length) return b.label;
          if (!b.insts.length) { i++; continue; }
          const jump = b.insts[0];
          if (b.insts.length !== 1 || jump.op !== "jmp" || jump.encoding ||
              jump.operands[0]?.kind !== "label") return undefined;
          const target = jump.operands[0].label;
          i = blocks.findIndex(x => x.label === target);
        }
        return undefined;
      };
      // Compute exact incoming SP offsets on the selected CFG. Unknown or
      // conflicting depths are deliberately not candidates for this rewrite.
      const indices = new Map(blocks.map((b, i) => [b.label, i]));
      const edges: number[][] = blocks.map((b, i) => {
        const targets = new Set<number>();
        for (const n of b.insts) {
          const target = describeMirInst(n).branchTarget;
          if (target && indices.has(target)) targets.add(indices.get(target)!);
          if (n.op === "jmp" && n.operands[0]?.kind === "mem")
            for (const t of dataTables.find(t => t.label === (n.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
              if (indices.has(t)) targets.add(indices.get(t)!);
        }
        const last = b.insts.at(-1);
        if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length)
          targets.add(i + 1);
        return [...targets];
      });
      const depths = new Map<number, number | null>([[0, 0]]);
      const pending = new Set([0]);
      const advance = (depth: number | null, code: readonly MirInst[]): number | null => {
        for (const n of code) {
          const eff = describeMirInst(n);
          if (depth === null || typeof eff.stackDelta !== "number" ||
              eff.writesRegs.includes("sp") && eff.stackDelta === 0) return null;
          depth += eff.stackDelta;
        }
        return depth;
      };
      while (pending.size) {
        const i = pending.values().next().value!;
        pending.delete(i);
        const propagate = (next: number, depth: number | null) => {
          const old = depths.get(next);
          const merged = old === undefined || old === depth ? depth : null;
          if (old !== merged) { depths.set(next, merged); pending.add(next); }
        };
        let depth: number | null = depths.get(i) ?? null;
        for (const n of blocks[i].insts) {
          depth = advance(depth, [n]);
          const target = describeMirInst(n).branchTarget;
          if (target && indices.has(target)) propagate(indices.get(target)!, depth);
          if (n.op === "jmp" || n.op === "ret" || n.op === "retf") {
            if (n.op === "jmp" && n.operands[0]?.kind === "mem")
              for (const next of edges[i]) propagate(next, depth);
            break;
          }
          if (n === blocks[i].insts.at(-1) && i + 1 < blocks.length) propagate(i + 1, depth);
        }
        if (!blocks[i].insts.length && i + 1 < blocks.length) propagate(i + 1, depth);
      }
      const preds = blocks.map((_, i) => edges.flatMap((ss, p) => ss.includes(i) ? [p] : []));
      type ClampSite = { head: MirBlock; setter: MirBlock; merge: MirBlock; cut: number; anchor: boolean };
      const buckets = new Map<string, ClampSite[]>();
      for (let i = 0; i + 1 < blocks.length; i++) {
        const [head, setter] = blocks.slice(i, i + 2);
        const [cmp, branch] = head.insts.slice(-2);
        if (branch?.op !== "jcc" || branch.operands[0]?.kind !== "label") continue;
        const mi = indices.get(branch.operands[0].label);
        if (mi === undefined || mi === i + 1) continue;
        const merge = blocks[mi];
        const original = rtlSites.get(merge.label);
        if (!original) continue;
        const target = tailTarget(mi);
        if (!target) continue;
        const set = setter.insts[0];
        const [dst, src] = set?.operands ?? [];
        if (dst?.kind !== "reg16" || branch.encoding ||
            head.insts.slice(0, -1).some(n => describeMirInst(n).isTerminator) ||
            (setter.insts.length !== 1 && !(setter.insts.length === 2 &&
              setter.insts[1].op === "jmp" && !setter.insts[1].encoding &&
              setter.insts[1].operands[0]?.kind === "label" && setter.insts[1].operands[0].label === merge.label)) ||
            preds[i + 1].length !== 1 || preds[i + 1][0] !== i ||
            preds[mi].length !== 2 || !preds[mi].includes(i) || !preds[mi].includes(i + 1) ||
            edges[i + 1].length !== 1 || edges[i + 1][0] !== mi ||
            dataTables.some(t => t.targetLabels.includes(setter.label) || t.targetLabels.includes(merge.label))) continue;
        const bound = set.op === "mov" && src?.kind === "imm" ? src.value :
          (set.op === "xor" || set.op === "sub") && src && same(dst, src) ? 0 : undefined;
        if (bound === undefined) continue;
        const sameRegister = cmp?.operands[0] && same(dst, cmp.operands[0]);
        const compare = sameRegister && (cmp.op === "cmp" && isImm(cmp.operands[1], bound) ||
          bound === 0 && (cmp.op === "test" || cmp.op === "or") && same(dst, cmp.operands[1]));
        // A signed minimum clamp may reuse SF from the arm's arithmetic
        // instead of emitting CMP/OR. Share the JNS and setter only: the
        // preceding arithmetic (and the flags it produces) stays local.
        const flagsOnly = bound === 0 && branch.cc === "ns" && sameRegister &&
          describeMirInst(cmp).writesFlags.includes("SF");
        if (!compare && !flagsOnly) continue;
        // Compare physical operands, encoding and condition code. Both
        // paths read/write exactly the same register lanes and flags, and
        // reach the very same already-shared suffix (including its ABI).
        const cut = head.insts.length - (compare ? 2 : 1);
        const depth = depths.has(i) ? advance(depths.get(i)!, head.insts.slice(0, cut)) : null;
        if (depth === null) continue;
        const key = JSON.stringify([depth, target, compare ? stripOrigin(cmp) : "SF", branch.cc, stripOrigin(set)]);
        const anchor = original.explicitAnchor ||
          !merge.insts.length && blocks[mi + 1]?.label === target;
        buckets.set(key, [...(buckets.get(key) ?? []), { head, setter, merge, cut, anchor }]);
      }
      for (const group of buckets.values()) {
        if (group.length < 2) continue;
        // F57a: if every arm in the shared clamp bucket precedes the compare
        // with the exact same pure global-to-register load (`mov ax, [disp]`),
        // pull that load into the shared clamp label as well.
        if (group.every(s => {
          const prev = s.cut > 0 ? s.head.insts[s.cut - 1] : undefined;
          return prev?.op === "mov" && prev.operands[0]?.kind === "reg16" &&
            prev.operands[1]?.kind === "mem" && !prev.operands[1].base && !prev.operands[1].index &&
            !prev.operands[1].segment && prev.operands[1].disp !== undefined;
        })) {
          const firstKey = JSON.stringify(stripOrigin(group[0].head.insts[group[0].cut - 1]));
          if (group.every(s => JSON.stringify(stripOrigin(s.head.insts[s.cut - 1])) === firstKey)) {
            for (const s of group) s.cut--;
          }
        }
        const anchor = group.find(s => s.anchor) ?? group.at(-1)!;
        const sharedClamp = fresh("shared_call_clamp");
        const ai = blocks.indexOf(anchor.head);
        blocks[ai] = { ...anchor.head, insts: anchor.head.insts.slice(0, anchor.cut) };
        blocks.splice(ai + 1, 0, { label: sharedClamp, insts: anchor.head.insts.slice(anchor.cut) });
        for (const other of group) {
          if (other === anchor) continue;
          const oi = blocks.indexOf(other.head);
          blocks[oi] = { ...other.head, insts: [...other.head.insts.slice(0, other.cut),
            { op: "jmp", operands: [label(sharedClamp)] }] };
          // The old setter/merge have no other incoming edges. Remove
          // them rather than leave unreachable copies of the clamp.
          blocks.splice(blocks.indexOf(other.setter), 1);
          blocks.splice(blocks.indexOf(other.merge), 1);
        }
      }
      // F57a: thread conditional clamp skips directly to their shared_call
      // prefix when the merge block is a single unconditional jump to that
      // prefix and the target is within short-jump range.
      for (let bi = 0; bi < blocks.length; bi++) {
        const b = blocks[bi];
        const last = b.insts.at(-1);
        if (last?.op !== "jcc" || last.encoding || last.operands[0]?.kind !== "label") continue;
        const mi = blocks.findIndex(x => x.label === last.operands[0].label);
        if (mi < 0 || !rtlSites.has(blocks[mi].label)) continue;
        const merge = blocks[mi];
        if (merge.insts.length !== 1 || merge.insts[0].op !== "jmp" || merge.insts[0].encoding ||
            merge.insts[0].operands[0]?.kind !== "label") continue;
        const targetLabel = merge.insts[0].operands[0].label;
        if (!targetLabel.startsWith("shared_call_")) continue;
        const ti = blocks.findIndex(x => x.label === targetLabel);
        if (ti < 0) continue;
        const lo = Math.min(bi, ti), hi = Math.max(bi, ti);
        const approxInsts = blocks.slice(lo, hi + 1).reduce((n, blk) => n + blk.insts.length, 0);
        if (approxInsts <= 52) {
          b.insts[b.insts.length - 1] = { ...last, operands: [label(targetLabel)] };
        }
      }
    }
    // A continuation that already has an ordinary MOV SP,BP epilogue
    // can perform the shared reset there instead of emitting it twice.
    // The verifier permits differing pending caller-byte depths at that join.
    for (const reset of sharedResetInsts) {
      const bi = blocks.findIndex(b => b.insts.includes(reset));
      if (bi < 0) continue;
      const code = blocks[bi].insts as MirInst[];
      const at = code.indexOf(reset);
      const resetPath = terminalResetPath(bi, at + 1);
      if (resetPath === "mov" || !preservesLegacyLirEncoding(lir) && resetPath === "leave" &&
          (alloc.localStackBytes > 0 || alloc.frameKind === "enter")) code.splice(at, 1);
    }
  }
  // Explicit tail cleanup is only deferred when all paths go directly to
  // LEAVE. Unlike an immediate MOV SP,BP, a deferred cleanup must never be
  // observed by an intervening stack access, another call, or a memory
  // access whose address could alias the outgoing stack arguments.
  for (const tail of terminalCleanups) {
    const start = blocks.findIndex(b=>b.insts.includes(tail.cleanup));
    const seen = new Set<number>();
    function terminalLeave(bi:number, offset:number):boolean {
      if (bi < 0 || bi >= blocks.length || seen.has(bi)) return false;
      seen.add(bi);
      for (const inst of blocks[bi].insts.slice(offset)) {
        if (inst.op === "leave") return true;
        if (inst.op === "jmp" && inst.operands[0]?.kind === "label") {
          const target = inst.operands[0].label;
          return terminalLeave(blocks.findIndex(b=>b.label===target),0);
        }
        const eff = describeMirInst(inst);
        const onlyDsGlobalMem = eff.memory !== "none" && !preservesLegacyLirEncoding(lir) &&
          inst.operands.every(op => op.kind !== "mem" || (!op.base && !op.index && (!op.seg || op.seg === "ds")));
        if ((eff.memory !== "none" && !onlyDsGlobalMem) || eff.stackDelta !== 0 || eff.readsRegs.includes("sp") ||
            eff.writesRegs.includes("sp") || eff.readsRegs.includes("bp") || eff.writesRegs.includes("bp") ||
            inst.op === "call" || eff.isTerminator) return false;
      }
      return terminalLeave(bi+1,0);
    }
    if (start < 0) {
      if (tail.optional) continue;
      illegal(tail.form);
    }
    const code = blocks[start].insts as MirInst[];
    // A post-only shared cleanup has several distinct call predecessors.
    // Its ADD must remain explicit, rather than being deferred for one call.
    if (tail.optional && !preservesLegacyLirEncoding(lir) && !code.includes(tail.call)) continue;
    if (!terminalLeave(start,code.indexOf(tail.cleanup)+1)) {
      // Earlier reset-sp syntax selected an immediate MOV SP,BP in an
      // empty, unsaved frame even for a nonterminal call. This is distinct
      // from deferred cleanup and remains byte-compatible.
      if (alloc.localStackBytes !== 0 || alloc.frameContract.saves.length) illegal(tail.form);
      code[code.indexOf(tail.cleanup)] = {op:"mov",operands:[reg("sp"),reg("bp")],
        ...(defaultRegDir === "r" ? {encoding:{dir:"r" as const}} : {}),origin:tail.cleanup.origin};
      continue;
    }
    const callIndex = code.indexOf(tail.call);
    if (callIndex < 0) illegal(tail.form);
    code[callIndex] = {...tail.call, callDeferredCleanup:true};
    code.splice(code.indexOf(tail.cleanup),1);
  }
  if (useBpFrame && retHint?.value !== "pop-bp" && !alloc.frameContract.restores.length) {
    const indices = new Map(blocks.map((b, i) => [b.label, i]));
    const edges = blocks.map((b, i) => {
      const targets = new Set<number>();
      for (const inst of b.insts) {
        const target = describeMirInst(inst).branchTarget;
        if (target !== undefined && indices.has(target)) targets.add(indices.get(target)!);
        if (inst.op === "jmp" && inst.operands[0]?.kind === "mem")
          for (const t of dataTables.find(t => t.label === (inst.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
            targets.add(indices.get(t)!);
      }
      const last = [...b.insts].reverse().find(inst => inst.op !== "nop");
      if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length)
        targets.add(i + 1);
      return [...targets];
    });
    const reachable = new Set<number>();
    function mark(i: number): void {
      if (reachable.has(i)) return;
      reachable.add(i);
      edges[i].forEach(mark);
    }
    mark(0);
    const callerCleanupBlockIndices = new Set(callerCleanups.map(c => blocks.findIndex(b => b.insts === c.block)).filter(i => i >= 0));
    for (const cleanup of callerCleanups) {
      const start = blocks.findIndex(b => b.insts === cleanup.block);
      const seen = new Set<number>(), visiting = new Set<number>();
      const resets = new Map<number, MirInst>();
      function safe(i: number, offset: number): boolean {
        if (visiting.has(i)) return false;
        if (seen.has(i)) return true;
        visiting.add(i);
        for (const inst of blocks[i].insts.slice(offset)) {
          if (inst.op === "leave" || inst.op === "mov" && same(inst.operands[0], reg("sp")) && same(inst.operands[1], reg("bp"))) {
            visiting.delete(i); seen.add(i); return true;
          }
          if (inst.op === "pop" && same(inst.operands[0], reg("bp"))) {
            resets.set(i, inst);
            visiting.delete(i); seen.add(i); return true;
          }
          const eff = describeMirInst(inst);
          if (eff.readsRegs.includes("sp") || eff.writesRegs.includes("sp") ||
              eff.writesRegs.includes("bp") || inst.op === "call" ||
              inst.typedIntrinsic !== undefined ||
              inst.operands.some(o => o.kind === "mem" && o.base === "bp" && o.index !== undefined) ||
              (eff.isTerminator && inst.op !== "jmp")) return false;
        }
        if (edges[i].length !== 1 || !safe(edges[i][0], 0)) return false;
        visiting.delete(i); seen.add(i); return true;
      }
      if (start < 0 || !reachable.has(start) || !safe(start, cleanup.block.indexOf(cleanup.inst) + 1)) continue;
      // A side entrance can join at a proven reset, or when every side entrance
      // is itself a caller-cleanup block sharing the same reset epilogue.
      if (resets.size && [...reachable].some(i => !seen.has(i) &&
          (preservesLegacyLirEncoding(lir) || !callerCleanupBlockIndices.has(i)) &&
          edges[i].some(j => j !== start && seen.has(j)))) continue;
      for (const [i, pop] of resets) {
        const code = blocks[i].insts as MirInst[];
        code.splice(code.indexOf(pop), 0, {
          op: "mov",
          operands: [reg("sp"), reg("bp")],
          encoding: { dir: defaultRegDir },
          origin: pop.origin,
        });
      }
      // A directly shared LEAVE already resets SP for both predecessors;
      // discard an otherwise redundant reset on the fallthrough path.
      if (!preservesLegacyLirEncoding(lir) && !resets.size &&
          alloc.localStackBytes === 0 && !alloc.frameContract.saves.length) {
        const jmpInst = cleanup.block.at(-1);
        if (jmpInst?.op === "jmp" && jmpInst.operands[0]?.kind === "label") {
          const ti = indices.get(jmpInst.operands[0].label);
          if (ti !== undefined && ti > 0 && ti !== start) {
            const tb = blocks[ti].insts as MirInst[];
            const pb = blocks[ti - 1].insts as MirInst[];
            const pLast = pb.at(-1);
            if (tb[0]?.op === "leave" && (tb[1]?.op === "ret" || tb[1]?.op === "retf") &&
                pLast?.op === "mov" && same(pLast.operands[0], reg("sp")) && same(pLast.operands[1], reg("bp"))) {
              pb.pop();
              tb.unshift(pLast);
            }
          }
        }
      }
      cleanup.block.splice(cleanup.block.indexOf(cleanup.inst), 1);
    }
  }
  // A ternary/if arm can become empty after physical move coalescing:
  //    jcc else; then: jmp merge; else: ...; merge:
  // Invert the branch to skip the nonempty arm directly, dropping the
  // trampoline. Preserve hinted branch polarity, widths and any labels
  // that have independent incoming references. A short bounded else
  // block ensures the new forward conditional is representable as rel8.
  if (!preservesLegacyLirEncoding(lir) &&
      !hints.all().some(h => h.key === "polarity" || h.key === "form" && h.value === "share-tail")) {
    const referenced = (target: string): boolean =>
      dataTables.some(t => t.label === target || t.targetLabels.includes(target)) ||
      blocks.some(b => b.insts.some(i => i.operands.some(o =>
        o.kind === "label" && o.label === target || o.kind === "mem" && o.dispLabel === target)));
    for (let i = 0; i + 3 < blocks.length; i++) {
      const [head, trampoline, other, merge] = blocks.slice(i, i + 4);
      const branch = head.insts.at(-1), jump = trampoline.insts[0];
      if (branch?.op !== "jcc" || !branch.cc || branch.encoding?.branchWidth ||
          branch.operands[0]?.kind !== "label" || branch.operands[0].label !== other.label ||
          trampoline.insts.length !== 1 || jump.op !== "jmp" || jump.encoding?.branchWidth ||
          jump.operands[0]?.kind !== "label" || jump.operands[0].label !== merge.label ||
          other.insts.length > 7 || other.insts.some(inst => inst.op === "jmp" &&
            inst.operands[0]?.kind === "mem" && inst.operands[0].dispLabel) ||
          referenced(trampoline.label)) continue;
      blocks[i] = { ...head, insts: [...head.insts.slice(0, -1),
        { ...branch, cc: invertCc(branch.cc), operands: [jump.operands[0]] }] };
      blocks[i + 1] = { ...trampoline, insts: [] };
    }
  }
  // An unhinted jump to a subsequent label with no intervening bytes
  // is just fallthrough, even when several empty blocks separate them.
  for (let i = blocks.length - 2; i >= 0; i--) {
    const last = blocks[i].insts.at(-1);
    if (last?.op !== "jmp" || last.encoding?.branchWidth || last.operands[0]?.kind !== "label") continue;
    const target = last.operands[0].label;
    for (let j = i + 1; j < blocks.length; j++) {
      if (blocks[j].label === target) {
        blocks[i] = { ...blocks[i], insts: blocks[i].insts.slice(0, -1) };
        break;
      }
      if (blocks[j].insts.length) break;
    }
  }
  if (!preservesLegacyLirEncoding(lir) && alloc.localStackBytes > 0) for (const block of blocks) {
    const code = block.insts as MirInst[];
    for (let i = code.length - 2; i >= 0; i--) {
      if (code[i].op === "mov" && same(code[i].operands[0], reg("sp")) &&
          same(code[i].operands[1], reg("bp")) && code[i + 1].op === "leave") code.splice(i, 1);
    }
  }
  // Elide synthetic high-byte zeroing inserted by pushByte whenever the high
  // lane is already proven defined along every incoming path without relying
  // on any elidable zeroing instruction.
  if (elidableBytePushHighZeros.size > 0) {
    const indices = new Map(blocks.map((b, i) => [b.label, i]));
    const edges = blocks.map((b, i) => {
      const targets = new Set<number>();
      for (const inst of b.insts) {
        const target = describeMirInst(inst).branchTarget;
        if (target !== undefined && indices.has(target)) targets.add(indices.get(target)!);
        if (inst.op === "jmp" && inst.operands[0]?.kind === "mem")
          for (const t of dataTables.find(t => t.label === (inst.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
            targets.add(indices.get(t)!);
      }
      const last = [...b.insts].reverse().find(inst => inst.op !== "nop");
      if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length)
        targets.add(i + 1);
      return [...targets];
    });
    const callResLanes: Record<0 | 1 | 2 | 4, readonly RegLane[]> = {
      0: [], 1: lanesOfReg("al"), 2: lanesOfReg("ax"), 4: [...lanesOfReg("ax"), ...lanesOfReg("dx")],
    };
    const initLanes = new Set<RegLane>();
    for (const r of ["sp", "bp", "si", "di", "ds", "ss", "cs", "es"] as const)
      for (const l of lanesOfReg(r)) initLanes.add(l);
    for (const r of lir.callLayout.registers)
      for (const l of lanesOfReg(r as Reg16)) initLanes.add(l);
    const stepLanes = (lanes: Set<RegLane>, inst: MirInst): void => {
      if (elidableBytePushHighZeros.has(inst)) return;
      const eff = describeMirInst(inst);
      for (const lane of eff.writesRegs) {
        if (inst.op === "call" && !callResLanes[inst.callReturnBytes ?? 2].includes(lane)) lanes.delete(lane);
        else lanes.add(lane);
      }
    };
    const inLanes: (Set<RegLane> | undefined)[] = new Array(blocks.length);
    inLanes[0] = new Set(initLanes);
    const work = new Set<number>([0]);
    while (work.size > 0) {
      const bi = work.values().next().value!;
      work.delete(bi);
      const cur = new Set(inLanes[bi]!);
      for (const inst of blocks[bi].insts) stepLanes(cur, inst);
      for (const succ of edges[bi]) {
        const prev = inLanes[succ];
        if (!prev) {
          inLanes[succ] = new Set(cur);
          work.add(succ);
        } else {
          let shrunk = false;
          for (const l of prev) if (!cur.has(l)) { prev.delete(l); shrunk = true; }
          if (shrunk) work.add(succ);
        }
      }
    }
    for (let bi = 0; bi < blocks.length; bi++) {
      const entry = inLanes[bi];
      if (!entry) continue;
      const cur = new Set(entry);
      const keep: MirInst[] = [];
      for (const inst of blocks[bi].insts) {
        if (elidableBytePushHighZeros.has(inst) &&
            inst.operands[0]?.kind === "reg8" &&
            cur.has(inst.operands[0].reg)) {
          continue;
        }
        keep.push(inst);
        stepLanes(cur, inst);
      }
      if (keep.length !== blocks[bi].insts.length) {
        blocks[bi] = { ...blocks[bi], insts: keep };
      }
    }
  }
  // Across basic blocks (forward dataflow intersection), elide an unhinted
  // zext high-byte clear (`sub ch, ch` / `xor ch, ch`) when that high byte is
  // already proven 0 along every incoming path and the instruction's flags
  // are dead before any flag consumer or block exit.
  if (elidableZextHighZeros.size > 0 || forcedZeroHighElide.size > 0 || zeroHighRegSubst.size > 0) {
    const HIGH_BYTE_REGS = new Set<Reg8>(["ah", "bh", "ch", "dh"]);
    const blockByLabel = new Map(blocks.map((b, i) => [b.label, i]));
    const edges = blocks.map((b, i) => {
      const targets = new Set<number>();
      for (const inst of b.insts) {
        const target = describeMirInst(inst).branchTarget;
        if (target !== undefined && blockByLabel.has(target)) targets.add(blockByLabel.get(target)!);
        if (inst.op === "jmp" && inst.operands[0]?.kind === "mem")
          for (const t of dataTables.find(t => t.label === (inst.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
            targets.add(blockByLabel.get(t)!);
      }
      const last = [...b.insts].reverse().find(inst => inst.op !== "nop");
      if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length)
        targets.add(i + 1);
      return [...targets];
    });
    const isZeroHighSetter = (inst: MirInst): Reg8 | undefined => {
      const [d, s] = inst.operands;
      if (d?.kind !== "reg8" || !HIGH_BYTE_REGS.has(d.reg)) return undefined;
      if ((inst.op === "sub" || inst.op === "xor") && s?.kind === "reg8" && s.reg === d.reg) return d.reg;
      if (inst.op === "mov" && s?.kind === "imm" && (s.value & 0xff) === 0) return d.reg;
      return undefined;
    };
    const isWordZeroHighSetter = (inst: MirInst): Reg8 | undefined => {
      const [d, s] = inst.operands;
      if (!preservesLegacyLirEncoding(lir) && d?.kind === "reg16" &&
          (inst.op === "sub" || inst.op === "xor") && same(d, s) && REG16_LOW8[d.reg])
        return (REG16_LOW8[d.reg]![0] + "h") as Reg8;
      return undefined;
    };
    const stepZeroHigh = (zeroHigh: Set<Reg8>, inst: MirInst, wordOnly = false): void => {
      const setHigh = wordOnly ? isWordZeroHighSetter(inst) : isZeroHighSetter(inst);
      if (setHigh) {
        zeroHigh.add(setHigh);
      } else if (inst.op === "call" || inst.op === "int") {
        zeroHigh.clear();
      } else {
        const eff = describeMirInst(inst);
        for (const h of [...zeroHigh]) {
          if (eff.writesRegs.includes(h)) zeroHigh.delete(h);
        }
      }
    };
    const deadNarrowZeros = new Set<MirInst>();
    const incomingZeroHigh = (wordOnly = false): (Set<Reg8> | undefined)[] => {
      const inZeroHigh: (Set<Reg8> | undefined)[] = new Array(blocks.length);
      inZeroHigh[0] = new Set();
      const work = new Set<number>([0]);
      while (work.size > 0) {
        const bi = work.values().next().value!;
        work.delete(bi);
        const cur = new Set(inZeroHigh[bi]!);
        for (const inst of blocks[bi].insts) if (!deadNarrowZeros.has(inst)) stepZeroHigh(cur, inst, wordOnly);
        for (const succ of edges[bi]) {
          const prev = inZeroHigh[succ];
          if (!prev) {
            inZeroHigh[succ] = new Set(cur);
            work.add(succ);
          } else {
            let shrunk = false;
            for (const h of [...prev]) if (!cur.has(h)) { prev.delete(h); shrunk = true; }
            if (shrunk) work.add(succ);
          }
        }
      }
      return inZeroHigh;
    };
    const flagsDeadFrom = (startBi: number, startIi: number, pendingInit: ReadonlySet<string>): boolean => {
      const pending = new Set(pendingInit);
      if (pending.size === 0) return true;
      let curBi = startBi;
      let curIi = startIi;
      const visited = new Set<number>();
      for (let hops = 0; hops < 4; hops++) {
        const curCode = blocks[curBi].insts;
        let fellThrough = true;
        for (let k = curIi; k < curCode.length; k++) {
          const nextInst = curCode[k];
          const nextEff = describeMirInst(nextInst);
          if (nextEff.readsFlags.some(f => pending.has(f))) return false;
          for (const f of [...nextEff.writesFlags, ...nextEff.clobbersFlags]) pending.delete(f);
          if (pending.size === 0 || nextInst.op === "ret" || nextInst.op === "retf") return true;
          if (nextInst.op === "jmp" && nextInst.operands[0]?.kind === "label") {
            const targetBi = blockByLabel.get(nextInst.operands[0].label);
            if (targetBi === undefined || visited.has(targetBi)) return false;
            visited.add(targetBi);
            curBi = targetBi;
            curIi = 0;
            fellThrough = false;
            break;
          }
          if (nextEff.isTerminator) return false;
        }
        if (fellThrough) {
          if (curBi + 1 >= blocks.length || visited.has(curBi + 1)) return false;
          visited.add(curBi + 1);
          curBi = curBi + 1;
          curIi = 0;
        }
      }
      return false;
    };
    // Identify blocks that lie on a CFG cycle (loop bodies/headers). Borland C
    // resets byte-high zero tracking at non-loop straight-line branch merges,
    // while carrying proven high-zero state across loop iterations.
    // A full-word zero idiom also establishes a high lane at a non-loop
    // join; track that proof separately from the historical byte-clear rule.
    const inCycle = new Set<number>();
    for (let bi = 0; bi < blocks.length; bi++) {
      const seen = new Set<number>();
      const stack = [...edges[bi]];
      while (stack.length > 0) {
        const cur = stack.pop()!;
        if (cur === bi) { inCycle.add(bi); break; }
        if (seen.has(cur)) continue;
        seen.add(cur);
        for (const nxt of edges[cur]) stack.push(nxt);
      }
    }
    // A narrow shift followed by a byte comparison does not need a
    // widened result if the high lane is dead on every outgoing path.
    // Model pending zero-register substitutions as reads of every candidate.
    const narrowZeroCandidates = new Map<MirInst, Reg8>();
    if (!preservesLegacyLirEncoding(lir)) for (const block of blocks) {
      for (let ii = 1; ii + 1 < block.insts.length; ii++) {
        const inst = block.insts[ii], prev = block.insts[ii - 1], next = block.insts[ii + 1];
        if (!elidableZextHighZeros.has(inst)) continue;
        const high = isZeroHighSetter(inst);
        if (!high) continue;
        const low = reg((high[0] + "l") as Reg8);
        if (prev.op === "shr" && same(prev.operands[0], low) &&
            next.op === "cmp" && same(next.operands[0], low) &&
            next.operands[1]?.kind === "mem" && next.operands[1].width === 1)
          narrowZeroCandidates.set(inst, high);
      }
    }
    const highLiveIn = blocks.map(() => new Set<Reg8>());
    const highLiveOut = blocks.map(() => new Set<Reg8>());
    const highLiveBefore = (inst: MirInst, live: Set<Reg8>): void => {
      const eff = describeMirInst(inst);
      for (const h of HIGH_BYTE_REGS) {
        if (eff.writesRegs.includes(h)) live.delete(h);
        if (eff.readsRegs.includes(h) || zeroHighRegSubst.has(inst) ||
            forcedZeroHighElide.has(inst) && same(reg(h), inst.operands[0])) live.add(h);
      }
      if (inst.op === "call") for (const [i, r] of (inst.callLayout?.registers ?? []).entries()) {
        if (inst.callRegisterBytes?.[i] === 1) continue;
        for (const lane of lanesOfReg(r as Reg16)) if (HIGH_BYTE_REGS.has(lane as Reg8)) live.add(lane as Reg8);
      }
      if (inst.op === "ret" || inst.op === "retf") {
        if (typeWidthBytes(lir.returnType) >= 2) live.add("ah");
        if (typeWidthBytes(lir.returnType) === 4) live.add("dh");
      }
    };
    if (narrowZeroCandidates.size) {
      let changed = true;
      while (changed) {
        changed = false;
        for (let bi = blocks.length - 1; bi >= 0; bi--) {
          const out = new Set(edges[bi].flatMap(s => [...highLiveIn[s]]));
          const cur = new Set(out);
          for (const inst of [...blocks[bi].insts].reverse()) highLiveBefore(inst, cur);
          if (cur.size !== highLiveIn[bi].size || [...cur].some(h => !highLiveIn[bi].has(h))) changed = true;
          highLiveIn[bi] = cur;
          highLiveOut[bi] = out;
        }
      }
    }
    if (narrowZeroCandidates.size) for (let bi = 0; bi < blocks.length; bi++) {
      const code = blocks[bi].insts;
      const laneLive = new Set(highLiveOut[bi]);
      for (let ii = code.length - 1; ii >= 0; ii--) {
        const inst = code[ii], high = narrowZeroCandidates.get(inst);
        if (high && !laneLive.has(high)) deadNarrowZeros.add(inst);
        highLiveBefore(inst, laneLive);
      }
    }
    const inZeroHigh = incomingZeroHigh();
    const inWordZero = preservesLegacyLirEncoding(lir) ? [] : incomingZeroHigh(true);
    const predCount = new Array<number>(blocks.length).fill(0);
    for (let bi = 0; bi < blocks.length; bi++) for (const succ of edges[bi]) predCount[succ]++;
    for (let bi = 0; bi < blocks.length; bi++) {
      if (inZeroHigh[bi] === undefined) continue;
      const code = blocks[bi].insts;
      const zeroHigh = new Set<Reg8>(inCycle.has(bi) ? inZeroHigh[bi]! : []);
      const wordZeroHigh = new Set<Reg8>(!inCycle.has(bi) && predCount[bi] >= 2 ? inWordZero[bi] ?? [] : []);
      const provenZeroHigh = new Set<Reg8>(inZeroHigh[bi]!);
      const zeroHighOrder: Reg8[] = [...provenZeroHigh];
      const keep: MirInst[] = [];
      let changed = false;
      for (let ii = 0; ii < code.length; ii++) {
        let inst = code[ii];
        const substForm = zeroHighRegSubst.get(inst);
        if (substForm) {
          const rh = zeroHighOrder.at(substForm.first ? 0 : -1);
          if (!rh) illegal(substForm.form);
          inst = { ...inst, operands: [inst.operands[0], reg(rh)] };
          changed = true;
        }
        const setHigh = isZeroHighSetter(inst);
        const forcedElide = forcedZeroHighElide.get(inst);
        if (forcedElide) {
          if (!setHigh || !provenZeroHigh.has(setHigh)) illegal(forcedElide);
          const eff = describeMirInst(inst);
          const pending = new Set([...eff.writesFlags, ...eff.clobbersFlags]);
          if (!flagsDeadFrom(bi, ii + 1, pending)) illegal(forcedElide);
          changed = true;
          continue;
        }
        const next = code[ii + 1];
        const maskClearsHigh = !preservesLegacyLirEncoding(lir) && setHigh !== undefined && next?.op === "and" &&
          same(next.operands[0], reg(parentReg16(setHigh))) && next.operands[1]?.kind === "imm" &&
          (next.operands[1].value & 0xff00) === 0;
        const wordZeroAndElide = setHigh !== undefined && wordZeroHigh.has(setHigh) && next?.op === "and";
        if (setHigh && elidableZextHighZeros.has(inst) && (zeroHigh.has(setHigh) || wordZeroAndElide || maskClearsHigh || deadNarrowZeros.has(inst))) {
          const eff = describeMirInst(inst);
          const pending = new Set([...eff.writesFlags, ...eff.clobbersFlags]);
          if (flagsDeadFrom(bi, ii + 1, pending)) { changed = true; continue; }
        }
        keep.push(inst);
        stepZeroHigh(zeroHigh, inst);
        stepZeroHigh(wordZeroHigh, inst, true);
        stepZeroHigh(provenZeroHigh, inst);
        if (setHigh) {
          const idx = zeroHighOrder.indexOf(setHigh);
          if (idx >= 0) zeroHighOrder.splice(idx, 1);
          zeroHighOrder.push(setHigh);
        } else {
          for (let k = zeroHighOrder.length - 1; k >= 0; k--) {
            if (!provenZeroHigh.has(zeroHighOrder[k])) zeroHighOrder.splice(k, 1);
          }
        }
      }
      if (changed) {
        blocks[bi] = { ...blocks[bi], insts: keep };
      }
    }
  }
  // A dense switch may normalize a previously range-checked AX in AL.
  // Propagate the unsigned bound through direct branches, flag-preserving
  // jumps and AL-only arithmetic. Intersect facts at every CFG join,
  // including table edges. Only remove a marked high clear when AH is
  // proven zero on every incoming path and the next CMP replaces its flags.
  if (!preservesLegacyLirEncoding(lir) && guardedSwitchHighClears.size) {
    type BoundFact = { zeroAh: boolean; cmpBound: boolean };
    const blockByLabel = new Map(blocks.map((b, i) => [b.label, i]));
    const incoming: (BoundFact | undefined)[] = new Array(blocks.length);
    incoming[0] = { zeroAh: false, cmpBound: false };
    const work = new Set<number>([0]);
    const merge = (target: number | undefined, fact: BoundFact): void => {
      if (target === undefined) return;
      const prev = incoming[target];
      const joined = prev ? { zeroAh: prev.zeroAh && fact.zeroAh, cmpBound: prev.cmpBound && fact.cmpBound } : { ...fact };
      if (!prev || prev.zeroAh !== joined.zeroAh || prev.cmpBound !== joined.cmpBound) {
        incoming[target] = joined;
        work.add(target);
      }
    };
    const transfer = (fact: BoundFact, n: MirInst): void => {
      const eff = describeMirInst(n);
      if (eff.writesRegs.includes("ah")) fact.zeroAh = false;
      if (eff.writesRegs.includes("ah") || eff.writesRegs.includes("al") ||
          [...eff.writesFlags, ...eff.clobbersFlags].some(f => f === "CF" || f === "ZF"))
        fact.cmpBound = false;
      if (n.op === "cmp" && same(n.operands[0], reg("ax")) &&
          n.operands[1]?.kind === "imm" && n.operands[1].value >= 0 && n.operands[1].value <= 255)
        fact.cmpBound = true;
    };
    while (work.size) {
      const i = work.values().next().value!;
      work.delete(i);
      const fact = { ...incoming[i]! };
      let fallsThrough = true;
      for (const n of blocks[i].insts) {
        const target = describeMirInst(n).branchTarget;
        if (n.op === "jcc") {
          const taken = { ...fact };
          if (fact.cmpBound) {
            if (n.cc === "be" || n.cc === "e") taken.zeroAh = true;
            if (n.cc === "a" || n.cc === "ne") fact.zeroAh = true;
          }
          merge(target !== undefined ? blockByLabel.get(target) : undefined, taken);
        } else if (n.op === "loop" || n.op === "loopz" || n.op === "loopnz" || n.op === "jcxz") {
          transfer(fact, n);
          merge(target !== undefined ? blockByLabel.get(target) : undefined, fact);
        } else if (n.op === "jmp") {
          if (target !== undefined) merge(blockByLabel.get(target), fact);
          else if (n.operands[0]?.kind === "mem") {
            const table = dataTables.find(t => t.label === (n.operands[0] as MirMemOperand).dispLabel);
            for (const l of table?.targetLabels ?? []) merge(blockByLabel.get(l), fact);
          }
          fallsThrough = false;
          break;
        } else if (describeMirInst(n).isTerminator) {
          fallsThrough = false;
          break;
        } else transfer(fact, n);
      }
      if (fallsThrough && i + 1 < blocks.length) merge(i + 1, fact);
    }
    for (let i = 0; i + 1 < blocks.length; i++) {
      const [normalize, dispatch] = blocks.slice(i, i + 2);
      const clear = normalize.insts.at(-1);
      if (!clear || !guardedSwitchHighClears.has(clear)) continue;
      const first = dispatch.insts[0], entry = incoming[i];
      if (!entry || first?.op !== "cmp" || !same(first.operands[0], reg("ax"))) continue;
      if (normalize.insts.slice(0, -1).some(n => describeMirInst(n).isTerminator)) continue;
      const fact = { ...entry };
      for (const n of normalize.insts.slice(0, -1)) transfer(fact, n);
      if (!fact.zeroAh) continue;
      blocks[i] = { ...normalize, insts: normalize.insts.slice(0, -1) };
    }
  }
  // F58e: A just-spilled DX:AX far value can test its two resident
  // words in DX, preserving AX for the immediately following stack push.
  // Only rewrite a complete closed pattern, and prove both changed words
  // dead on the null and non-null paths before any subsequent read.
  if (!preservesLegacyLirEncoding(lir) && defaultRegDir === "r") {
    const ax = reg("ax"), dx = reg("dx");
    const indices = new Map(blocks.map((b, i) => [b.label, i]));
    const wordsDead = (bi: number, start: number): boolean => {
      const pending = new Set<RegLane>([...operandLanes(ax), ...operandLanes(dx)]);
      const visited = new Set<string>();
      for (let j = bi, from = start; j < blocks.length; j++, from = 0) {
        const state = `${j}:${from}:${[...pending].join(",")}`;
        if (visited.has(state)) return false;
        visited.add(state);
        let jumpTo: number | undefined;
        for (const n of blocks[j].insts.slice(from)) {
          const e = describeMirInst(n);
          if (e.readsRegs.some(r => pending.has(r))) return false;
          if (n.op === "call") {
            if (!n.callLayout || n.callLayout.registers.some(r =>
                lanesOfReg(r as Reg16).some(l => pending.has(l)))) return false;
          }
          if (n.op === "ret" || n.op === "retf") {
            const width = typeWidthBytes(lir.returnType);
            return !(width >= 1 && pending.has("al") ||
              width >= 2 && pending.has("ah") ||
              width === 4 && (pending.has("dl") || pending.has("dh")));
          }
          // Follow a direct, unconditional shared-call tail. A register
          // not used by this jump is still pending at its destination.
          if (n.op === "jmp" && n.operands[0]?.kind === "label") {
            jumpTo = indices.get(n.operands[0].label);
            if (jumpTo === undefined) return false;
            break;
          }
          if (e.isTerminator || n.op === "int") return false;
          for (const r of e.writesRegs) pending.delete(r);
          if (!pending.size) return true;
        }
        if (jumpTo !== undefined) j = jumpTo - 1;
      }
      return false;
    };
    const frame = (o: MirOperand | undefined): o is MirMemOperand =>
      o?.kind === "mem" && o.base === "bp" && !o.index && !o.seg &&
      o.width === 2 && o.disp < 0;
    for (let i = 0; i + 1 < blocks.length; i++) {
      const head = blocks[i], arm = blocks[i + 1];
      const [lo, hi, reload, combine, branch] = head.insts.slice(-5);
      if (head.insts.length < 5 || lo.op !== "mov" || hi.op !== "mov" || reload.op !== "mov" ||
          combine.op !== "or" || branch.op !== "jcc" || branch.cc !== "e") continue;
      const low = lo.operands[0], high = hi.operands[0];
      if (!frame(low) || !frame(high) || high.disp !== low.disp + 2 ||
          [lo, hi, reload, combine].some(n => n.encoding?.segOverride) ||
          !same(lo.operands[1], ax) || !same(hi.operands[1], dx) ||
          !same(reload.operands[0], ax) || !same(reload.operands[1], low) ||
          !same(combine.operands[0], ax) || !same(combine.operands[1], high) ||
          [reload, combine].some(n => hints.listForNode(n.origin?.nodeId ?? 0).length)) continue;
      const target = branch.operands[0];
      if (target?.kind !== "label") continue;
      const ti = indices.get(target.label);
      if (ti === undefined || ti <= i + 1) continue;
      const [ph, pl] = arm.insts;
      if (ph?.op !== "push" || pl?.op !== "push" || ph.encoding?.segOverride || pl.encoding?.segOverride ||
          !same(ph.operands[0], high) || !same(pl.operands[0], low)) continue;
      if (blocks.some(b => b.insts.some(n => n.operands.some(o =>
          o.kind === "label" && o.label === arm.label))) ||
          dataTables.some(t => t.targetLabels.includes(arm.label))) continue;
      if (!wordsDead(ti, 0) || !wordsDead(i + 1, 2)) continue;
      blocks[i] = { ...head, insts: [...head.insts.slice(0, -3),
        { ...combine, operands: [dx, ax], encoding: { dir: "r" } }, branch] };
      blocks[i + 1] = { ...arm, insts: [ph, { ...pl, operands: [ax] }, ...arm.insts.slice(2)] };
    }
  }
  // The offset of a split pointer may remain in AX after the null test.
  // Prove register equality at every incoming edge before eliding a reload.
  // A write to either register (including a partial write or a call) kills it.
  if (copiedFarOffsets.size > 0) {
    const indices = new Map(blocks.map((b, i) => [b.label, i]));
    const edges = blocks.map((b, i) => {
      const targets = new Set<number>();
      for (const inst of b.insts) {
        const target = describeMirInst(inst).branchTarget;
        if (target !== undefined && indices.has(target)) targets.add(indices.get(target)!);
        if (inst.op === "jmp" && inst.operands[0]?.kind === "mem")
          for (const t of dataTables.find(t => t.label === (inst.operands[0] as MirMemOperand).dispLabel)?.targetLabels ?? [])
            targets.add(indices.get(t)!);
      }
      const last = [...b.insts].reverse().find(inst => inst.op !== "nop");
      if (last?.op !== "jmp" && last?.op !== "ret" && last?.op !== "retf" && i + 1 < blocks.length)
        targets.add(i + 1);
      return [...targets];
    });
    for (const offset of copiedFarOffsets) {
      const ax = reg("ax"), off = reg(offset);
      const copy = (i: MirInst, to: MirOperand, from: MirOperand) =>
        i.op === "mov" && same(i.operands[0], to) && same(i.operands[1], from);
      const lanes = new Set([...operandLanes(ax), ...operandLanes(off)]);
      const step = (known: boolean, i: MirInst): boolean => {
        if (copy(i, ax, off) || copy(i, off, ax)) return true;
        return known && !describeMirInst(i).writesRegs.some(lane => lanes.has(lane));
      };
      const entry: (boolean | undefined)[] = new Array(blocks.length);
      entry[0] = false;
      const work = new Set<number>([0]);
      while (work.size > 0) {
        const i = work.values().next().value!;
        work.delete(i);
        const known = blocks[i].insts.reduce(step, entry[i]!);
        for (const next of edges[i]) {
          const joined = entry[next] === undefined ? known : entry[next] && known;
          if (joined !== entry[next]) { entry[next] = joined; work.add(next); }
        }
      }
      for (let i = 0; i < blocks.length; i++) {
        if (entry[i] === undefined) continue;
        let known = entry[i]!;
        const kept: MirInst[] = [];
        for (const inst of blocks[i].insts) {
          if (!known || !copy(inst, ax, off)) kept.push(inst);
          known = step(known, inst);
        }
        blocks[i] = { ...blocks[i], insts: kept };
      }
    }
  }
  return {
    backend: "v2", name: lir.name, returnType: lir.returnType, callLayout: lir.callLayout,
    useBpFrame, frameContract: alloc.frameContract, localStackBytes: alloc.localStackBytes, blocks,
    ...(dataTables.length ? { dataTables } : {}),
  };
}
