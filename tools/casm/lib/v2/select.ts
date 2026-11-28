import { failV2, type NodeId, type SourceSpan } from "./diagnostics.ts";
import type { HintTable, HintValueMap } from "./hints.ts";
import {
  addressTakenVars, callArgumentFolds, clearedWordMasks, deferredCalleeRegSetupStart, indexedAddressAdds, instEffects, isAddrOfInst, isDecChainAlu,
  isOrZeroWideAlu, memoryFolds, preservesLegacyLirEncoding, rtlCallArgSlices, sameValue, termUses, valueUses, type CallArgFold,
} from "./lir.ts";
import {
  type AllocatedLirFunction, type CmpOp, type ConditionCode, type GeneralReg,
  type LirInst, type LirVal, type MirBlock, type MirDataTable, type MirEncoding, type MirFunction,
  type MirInst, type MirMemOperand, type MirOpcode, type MirOperand, type Origin,
  type PhysicalLoc, type Reg8, typeWidthBytes,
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
type Form = { readonly value: HintValueMap["form"]; readonly span: SourceSpan };
type Move = { dst: MirOperand; src: MirOperand; width: 1 | 2; form?: Form; zeroExtendByte?: boolean; shiftLeft?: number; lea?: boolean };
const WORD_REGS = ["ax", "dx", "cx", "bx", "si", "di"] as const;
const BYTE_REGS = ["al", "dl", "cl", "bl", "ah", "dh", "ch", "bh"] as const;
const BASE_REGS = ["bx", "si", "di"] as const;
const EMPTY_LIVE: ReadonlySet<RegLane> = new Set();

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
  const blocks: MirBlock[] = [];
  const dataTables: MirDataTable[] = [];
  let currentEs: EsProof = UNKNOWN_ES;
  let explicitEsLive = false;
  // Direct ES intrinsics expose the actual selector to C. Ordinary far
  // dereferences use ES as an implementation detail, so in such a function
  // they must not change the selector observable by these intrinsics.
  const explicitEsObserved = [...lir.blocks.values()].some(block => block.insts.some(i =>
    i.kind === "intrinsic" && (i.name === "dos_get_es" || i.name === "dos_set_es" || i.name.startsWith("dos_es_") ||
      i.name === "casm_repne_scasb" || i.name === "casm_stosb" || i.name === "casm_stosw")));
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
      else if (effects.memory === "write" || effects.memory === "read-write") {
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
    return consume(first) ?? (second !== first ? consume(second) : undefined);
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
  function parallelMoves(moves: readonly Move[], reuseImmediate = false, zeroPair = false, cwdPair = false, compactZero = false): void {
    const completedConstants = new Map<number, MirOperand>();
    const completedBpLoads = new Map<number, MirOperand>();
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
        const axMove = todo.find(m => m.width === 2 && same(m.dst, reg("ax")) && m.src.kind === "imm" && m.src.value > 0 && m.src.value <= 32767 && !m.form);
        const dxMove = todo.find(m => m.width === 2 && same(m.dst, reg("dx")) && isImm(m.src, 0) && !m.form);
        if (axMove && dxMove && !todo.some(m => m !== axMove && m !== dxMove && (overlaps(axMove.dst, m.src) || overlaps(dxMove.dst, m.src)))) {
          move(reg("ax"), axMove.src);
          emit("cwd");
          completed.push(reg("ax"), reg("dx"));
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
        } else if (reuseImmediate && m.src.kind === "imm" && m.width === 2 &&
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

  function selectMov(dst: MirOperand, src: MirOperand, form?: Form): void {
    if (!form) { move(dst, src); return; }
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
          zeroHighRegSubst.set(insts.at(-1)!, form);
          break;
        }
        requireForm(isRegister(dst) && isRegister(src), form);
        emit("mov", [dst, src], dirEncoding(form)); break;
      case "wide-copy":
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
          if (form) requireForm(form.value === "lea", form);
          const ea: MirMemOperand = { kind: "mem", width: 2, base: "bp", disp: ((slot.disp + immVal.value) << 16) >> 16 };
          if (dst.kind === "reg16") { emit("lea", [dst, ea]); return; }
          scratch(2, [dst], tmp => { emit("lea", [tmp, ea]); move(dst, tmp); });
          return;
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
    let encoding: MirEncoding | undefined;
    // A binary result destined for a frame spill can still be accumulated
    // in its disposable input register. Avoid copying the left operand to
    // the slot and then loading the right operand into another register.
    // For example, SUB AX,[BP-rhs]; MOV [BP-result],AX replaces a three-
    // instruction memory/memory update.
    const frameWord = (m: MirOperand): m is MirMemOperand =>
      m.kind === "mem" && m.width === 2 && m.base === "bp" && !m.index && !m.seg;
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
        case "imm8": case "imm16": encoding = immediateEncoding(form, inst.dst.width, right, dst); break;
        case "dir-r": case "dir-rm": encoding = dirEncoding(form); break;
        case "lea": {
          const ea = effectiveAddress(left, right);
          if (inst.op !== "+" || dst.kind !== "reg16" || !ea) illegal(form);
          emit("lea", [dst, ea]); return;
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
            zeroHighRegSubst.set(insts.at(-1)!, form);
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
        isImm(count, 1) && (form.value === "shl1" || (form.value === "add-self" && isRegister(dst)))), form);
    }
    if (count.kind === "imm") {
      move(dst, src);
      if (count.value !== 0) {
        if (form?.value === "add-self") emit("add", [dst, dst]);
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
      lowByte(count, [work, cl], low => move(cl, low, [work]));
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
      if (form.value === "shift" || form.value === "shift-add") {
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
              });
            } else scratch(inst.dst.width, [dst, left], tmp => {
              move(tmp, left);
              multiply(tmp);
            });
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

  function selectDivmod(inst: Extract<LirInst, { kind: "divmod" }>, form?: Form): void {
    const dst = value(inst.dst), left = value(inst.left), right = value(inst.right);
    const ax = reg("ax"), dx = reg("dx");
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
        else emit("xor", [dx, dx]);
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

  function selectAluPair(inst: Extract<LirInst, { kind: "alu-pair" }>): void {
    const dst = [value(inst.dstLo), value(inst.dstHi)];
    const left = [value(inst.leftLo), value(inst.leftHi)];
    const right = [value(inst.rightLo), value(inst.rightHi)];
    const operands = [...dst, ...left, ...right];
    const stage = (i: number, rhs: MirOperand[]): void => {
      if (i === 2) {
        const previous = live;
        live = new Set([...live, ...rhs.flatMap(operandLanes)]);
        parallelMoves(dst.map((d, j) => ({ dst: d, src: left[j], width: 2 })));
        live = previous;
        emit(inst.op, [dst[0], rhs[0]]);
        emit(inst.op === "add" ? "adc" : "sbb", [dst[1], rhs[1]]);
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

  function selectShiftPair(inst: Extract<LirInst, { kind: "shift-pair" }>): void {
    const lo = value(inst.dstLo), hi = value(inst.dstHi);
    const hiDead = !preservesLegacyLirEncoding(lir) && inst.count >= 16 && inst.op !== "shl" &&
      inst.dstHi.kind === "vreg" && (uses.get(inst.dstHi.id) ?? 0) === 0;
    if (hiDead) {
      move(lo, value(inst.srcHi));
      if (inst.count > 16) emit(inst.op, [lo, imm(inst.count - 16)]);
      return;
    }
    parallelMoves([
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
    if ((inst.op === "sar" || inst.op === "shr") && inst.count >= 8 && inst.count < 16 &&
        lo.kind === "reg16" && hi.kind === "reg16" && lo.reg !== hi.reg &&
        REG16_LOW8[lo.reg] && REG16_LOW8[hi.reg]) {
      const loL = reg(REG16_LOW8[lo.reg]!);
      const loH = reg((REG16_LOW8[lo.reg]![0] + "h") as Reg8);
      const hiL = reg(REG16_LOW8[hi.reg]!);
      const hiH = reg((REG16_LOW8[hi.reg]![0] + "h") as Reg8);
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

  function selectMulWide(inst: Extract<LirInst, { kind: "mul-wide" }>): void {
    const ax = reg("ax"), dx = reg("dx"), cx = reg("cx"), bx = reg("bx");
    const aLo = value(inst.leftLo), bLo = value(inst.rightLo);
    const outputs = [wordCopy(value(inst.dstLo), ax), wordCopy(value(inst.dstHi), dx)];
    if (inst.widening16) {
      const stage = bLo.kind === "imm" || overlaps(ax, bLo) || overlaps(dx, bLo);
      withClobbers(outputs, stage ? ["ax", "dx", "bx"] : ["ax", "dx"], [aLo, bLo], () => {
        if (stage) parallelMoves([wordCopy(ax, aLo), wordCopy(bx, bLo)]);
        else move(ax, aLo, [bLo]);
        emit(inst.signed ? "imul" : "mul", [stage ? bx : bLo]);
      });
      return;
    }
    const aHi = value(inst.leftHi), bHi = value(inst.rightHi);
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
          BASE_REGS.some(r=>r===allocatedOff.reg) && (load || !overlaps(allocatedOff,data))) scoped(allocatedOff);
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
        if (reload) loadEs(seg, [off, data, base, ...foldedInputs]);
        if (!resident) move(base, off);
      }
      currentEs = holdsEs(key);
      if (base.kind === "reg16") farBaseCache = {base,off,seg,key:key.identity,globalPair,
        privateFrame: pointerPair ? Boolean(pointerPair.privateFrame) : privateWord(inst.off,off) && privateWord(inst.seg,seg)};
      const mem: MirMemOperand = { kind: "mem", width: inst.width, seg: "es",
        base: base.reg as NonNullable<MirMemOperand["base"]>, ...(indexReg ? { index: indexReg } : {}), disp: inst.disp };
      if (foldedRead) foldedRead(mem);
      else if (load) move(data, mem);
      else move(mem, data);
    };
    const allocatedOff = value(inst.off);
    const basePool = indexReg ? (["bx"] as const) : BASE_REGS;
    if (cached && (!indexReg || cached.reg === "bx") && baseAllowed(cached)) access(cached,true);
    else if (!indexReg && pointerPair && allocatedOff.kind === "reg16" && BASE_REGS.some(r=>r===allocatedOff.reg) &&
        (load || !overlaps(allocatedOff,data)) && baseAllowed(allocatedOff)) access(allocatedOff);
    else if (!indexReg && off.kind === "reg16" && BASE_REGS.some(r => r === off.reg) && baseAllowed(off)) access(off, true);
    else scratch(2, [off, seg, data, ...(indexReg ? [reg(indexReg)] : []), ...foldedInputs], base => access(base), basePool);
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
    const typed = (op: MirOpcode, intrinsic: NonNullable<MirInst["typedIntrinsic"]>, operands: readonly MirOperand[] = [], encoding?: MirEncoding): void => {
      emit(op, operands, encoding);
      insts[insts.length - 1] = {...insts.at(-1)!, typedIntrinsic: intrinsic};
    };
    const requireEs = (): void => {
      if (!esDefined) failV2({pass:"select",code:"SELECT_UNPROVEN_SEG_REUSE",message:"ES is undefined after a clobbering call",span:origin?.span});
    };
    const isBulkStringIntrinsic = inst.name === "casm_memcpy_bytes" || inst.name === "casm_memcpy_words" ||
      inst.name === "casm_memset_bytes" || inst.name === "casm_memset_words";
    if (form && inst.name !== "dos_cs_load8" && inst.name !== "dos_cs_load16" &&
        !["dos_es_load8", "dos_es_load16", "dos_es_store8", "dos_es_store16"].includes(inst.name) &&
        !(isBulkStringIntrinsic && form.value === "no-cld")) illegal(form);
    switch (inst.name) {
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
          typed("lodsb","lodsb");
          move(reg("ah"),imm(0));
        });
        return;
      }
      case "casm_stosb": case "casm_stosw": {
        requireEs();
        const byte = inst.name === "casm_stosb";
        withClobbers(result(di), ["di","ax"], args, () => {
          const setup = (payload:MirOperand) => parallelMoves([copy(di,args[0]),copy(byte ? al : ax,payload)]);
          if (byte) lowByte(args[1], [di,ax,...args], setup); else setup(args[1]);
          if (byte) typed("stosb","stosb"); else typed("stosw","stosw");
        });
        // The explicit ES selector can designate memory aliased with frame slots.
        farBaseCache = undefined;
        prologueStackCopies.clear();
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
        explicitEsLive = true;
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
      case "dos_ds_load16": {
        const off = args[0];
        if (directEsMemory) {
          move(dst!, { ...directEsMemory, seg: undefined });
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
        parallelMoves([{ dst: dstHi!, src: seg, width: 2 }, { dst: dst!, src: off, width: 2 }]);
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
        withClobbers(input ? result(byteResult) : [], immediate ? ["ax"] : ["ax", "dx"], args, () => {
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
        const work = memcpy ? si : words ? ax : al;
        const segHint = hints.consume("select", inst.origin.nodeId, "seg");
        const reuseEs = segHint === "reuse";
        if (segHint && !reuseEs) {
          failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: `unsupported seg=${segHint} on ${inst.name}`, span: origin?.span });
        }
        const runBody = (): void => {
          const setup = (src: MirOperand): void => {
            parallelMoves([copy(di, args[0]), copy(work, src), copy(cx, count)]);
          };
          if (!memcpy && !words) lowByte(payload, [...args, ax, cx, di], setup);
          else setup(payload);
          if (form?.value !== "no-cld") emit("cld");
          emit(memcpy ? words ? "movsw" : "movsb" : words ? "stosw" : "stosb", [], { rep: "rep" });
          if (form?.value === "no-cld") insts[insts.length - 1] = { ...insts.at(-1)!, abiClearDf: true };
        };
        withClobbers([], memcpy ? ["si", "di", "cx"] : ["di", "cx", "ax"], args, () => {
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
  const forcedZeroHighElide = new Map<MirInst, Form>();
  const zeroHighRegSubst = new Map<MirInst, Form>();
  function pushByte(src: MirOperand, remaining: readonly MirOperand[], padded = false,
                    pool: readonly GeneralReg[] = ["ax", "dx", "cx", "bx"]): void {
    if (src.kind === "imm") { emit("push", [imm(src.value & 255)]); return; }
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
  const terminalCleanups: { block: MirInst[]; call: MirInst; cleanup: MirInst; form: Form }[] = [];
  const sharedTailCalls: MirInst[] = [];
  const sharedBranchRequests: { inst: MirInst; encoding?: MirEncoding }[] = [];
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
  const rtlPlans = rtlCallArgSlices(lir, hints);
  const currentBlockInstLive = new Map<LirInst, ReadonlySet<RegLane>>();
  const currentSliceFolded = new Set<LirInst>();
  const currentBlockSpecial = new Map<LirInst, () => void>();
  function selectCall(inst: Extract<LirInst, { kind: "call" }>, form?: Form): void {
    const layout = inst.callLayout;
    const stackSetupStart = insts.length;
    const canResetFrame = useBpFrame && alloc.localStackBytes === 0 && !alloc.frameContract.saves.length;
    const mayDeferToLeave = useBpFrame && (retHint?.value === "leave" || (alloc.frameKind === "enter" && !retHint)) && !alloc.frameContract.saves.length;
    const zeroPair = layout.stackBytes > 0 && ["ax","dx"].every(r => {
      const i = layout.registers.indexOf(r), a = inst.args[i];
      return i >= 0 && a?.kind === "imm" && a.width === 2 && a.value === 0;
    }) && (form?.value === "sub-zero" || !form && layout.cleanup === "callee" && !preservesLegacyLirEncoding(lir));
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
      } else if (form.value === "reset-sp" || form.value === "shared-call" || form.value === "keep-sp") {
        requireForm(form.value === "shared-call" ||
          (form.value === "keep-sp" ? layout.cleanup === "caller" && layout.stackBytes > 0 :
            (canResetFrame || mayDeferToLeave) && layout.cleanup === "caller" && layout.stackBytes > 0), form);
      } else {
        requireForm((form.value === "imm16" || form.value === "imm8") &&
          inst.args.slice(layout.registers.length).some(a => a.width === 2 && a.kind === "imm"), form);
      }
    }
    const perArgForms = new Map<number, Form>();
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
    const sharedTail = form?.value === "shared-call";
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
    if (rtlPlan) {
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
      const callOrigin = origin;
      const slicedDefVregs = new Set(rtlPlan.argSlices.flatMap(s =>
        s.insts.flatMap(si => instEffects(si).defs.filter(d => d.kind === "vreg").map(d => d.id))));
      const slicedArgIndices = new Set(rtlPlan.argSlices
        .filter(s => s.insts.length > 0 || (inst.args[s.argIndex]?.kind === "vreg" && slicedDefVregs.has((inst.args[s.argIndex] as Extract<LirVal, { kind: "vreg" }>).id)))
        .map(s => s.argIndex));
      for (let siIdx = 0; siIdx < rtlPlan.argSlices.length; siIdx++) {
        const slice = rtlPlan.argSlices[siIdx];
        const i = slice.argIndex;
        if (hoistedCallImmArgs.get(inst)?.has(i)) continue;
        const arg = inst.args[i];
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
        const deferredSetupRtl = deferredRegArgSetup.get(inst);
        const remaining = args.slice(0, i)
          .filter((_, idx) => !slicedArgIndices.has(idx) && !deferredSetupRtl?.deferredArgIndices.has(idx))
          .map(a => a.operand);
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
        if (!preservesLegacyLirEncoding(lir) && slice.insts.length >= 1 && arg.kind === "imm" && arg.width === 2) {
          const immMemDsts: MirMemOperand[] = [];
          let allImmStores = true;
          for (const st of slice.insts) {
            if (slice.insts.length === 1 && st.kind === "store-global" && !st.volatile && st.width === 2 &&
                st.src.kind === "imm" && st.src.value === arg.value && !hasMemoryHint(st)) {
              immMemDsts.push({ kind: "mem", width: 2, disp: st.address });
            } else if (st.kind === "mov" && !isAddrOfInst(st) && st.dst.kind === "var" &&
                st.dst.width === 2 && st.src.kind === "imm" && st.src.value === arg.value &&
                !hasMemoryHint(st) && value(st.dst).kind === "mem") {
              immMemDsts.push(value(st.dst) as MirMemOperand);
            } else {
              allImmStores = false;
              break;
            }
          }
          if (allImmStores && immMemDsts.length === slice.insts.length) {
            live = currentBlockInstLive.get(slice.insts[0]) ?? EMPTY_LIVE;
            const { tmp, save } = chooseScratch(2, remaining);
            if (!save) {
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
        const sliceStart = insts.length;
        if ((layout.registers.length || compactWordArgs) && slice.insts.length === 1 &&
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
          const innerCall = slice.insts[si + 1];
          if (sinst.kind === "load-global" && innerCall?.kind === "call" &&
              foldedCallArgs.get(innerCall)?.includes(sinst)) {
            continue;
          }
          const sliceSpecial = currentBlockSpecial.get(sinst);
          if (sliceSpecial) {
            sliceSpecial();
            checkClobber(before);
            continue;
          }
          if (!preservesLegacyLirEncoding(lir) && sinst.kind === "intrinsic" &&
              (sinst.name === "dos_get_ds" || sinst.name === "dos_get_es") &&
              si === slice.insts.length - 1 && sinst.dst && sameValue(sinst.dst, arg) && !hasMemoryHint(sinst)) {
            if (sinst.name === "dos_get_es" && !esDefined) {
              failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
            }
            emit("push", [sreg(sinst.name === "dos_get_ds" ? "ds" : "es")]);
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
          // folds directly into `push word [es:base+disp]`.
          if (!preservesLegacyLirEncoding(lir) && si === slice.insts.length - 1 &&
              sinst.kind === "load-far" && sinst.width === 2 && sameValue(sinst.dst, arg) &&
              !hasMemoryHint(sinst) && farBaseCache && !explicitEsLive) {
            const fOff = value(sinst.off), fSeg = value(sinst.seg);
            const fKey = segmentKey(sinst.segKeyId);
            if (same(farBaseCache.off, fOff) && same(farBaseCache.seg, fSeg) &&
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
              nextInst?.kind === "load-ind" && !hasMemoryHint(sinst) && !hasMemoryHint(nextInst) &&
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
          } else {
            selectInst(sinst);
            checkClobber(before);
          }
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
        // A disposable-register ALU selected directly into a frame spill
        // has already left the result in that register. A following push
        // consumes the same value without reloading its just-written slot.
        const spillStore = insts.at(-1);
        if (!array && insts.length > sliceStart && spillStore && spilledAluResultStores.has(spillStore) &&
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
          const encoding = operand.kind === "imm" ? (pushForm ? immediateEncoding(pushForm, 2, operand) :
            defaultRegDir === "r" && operand.value >= -128 && operand.value <= 127 ? { immWidth: 1 as const } : undefined) : undefined;
          emit("push", [operand], encoding);
        } else pushByte(operand, remaining, paddedByte(i), bytePushRegs);
        checkClobber(beforePush);
      }
      origin = callOrigin;
      live = new Set([...afterCall].filter(lane => !resultLanes.has(lane)));
    } else {
      const deferredSetup = deferredRegArgSetup.get(inst);
      for (let i = inst.args.length - 1; i >= layout.registers.length; i--) {
      const arg = inst.args[i];
      const { operand, array } = args[i];
      const remaining = args.slice(0, i)
        .filter((_, idx) => !deferredSetup?.deferredArgIndices.has(idx) &&
          !((deferredMulWideRegArgs.has(inst) || deferredSextRegArgs.has(inst)) && idx < layout.registers.length))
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
            !remaining.some(o => overlaps(reg("ax"), o))) {
          if (operand.value === 0) emit("sub", [reg("ax"), reg("ax")]);
          else move(reg("ax"), operand);
          emit("push", [reg("ax")]);
          continue;
        }
        if (operand.kind === "sreg" && operand.reg === "es" && !esDefined) {
          failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
        }
        const encoding = operand.kind === "imm" ? (pushForm ? immediateEncoding(pushForm, 2, operand) :
          defaultRegDir === "r" && operand.value >= -128 && operand.value <= 127 ? { immWidth: 1 as const } : undefined) : undefined;
        emit("push", [operand], encoding);
      } else pushByte(operand, remaining, paddedByte(i), bytePushRegs);
      }
    }
    // An explicitly RTL call permits an independent saved-register
    // transfer to be delayed until after its outgoing stack pushes. Only
    // move a physically adjacent, unhinted copy, across a complete sequence
    // of PUSH instructions; neither the old destination nor its address
    // may be read by any of the pushes. Do not cross scratch setup, another
    // memory effect, labels, or an intervening write to the source register.
    if (!preservesLegacyLirEncoding(lir) && layout.stackBytes > 0 &&
        inst.stage !== "before-push" &&
        (inst.stage === "after-push" || hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl"))) {
      const checkSimpleRegSave = (t: MirInst | undefined) => {
        const [d, s] = t?.operands ?? [];
        return t?.op === "mov" && t.origin &&
          !hints.listForNode(t.origin.nodeId).some(h => h.key !== "loc") &&
          d?.kind === "reg16" && (d.reg === "si" || d.reg === "di") &&
          s?.kind === "reg16" && s.reg !== d.reg && ["ax", "bx", "cx", "dx", "si", "di"].includes(s.reg);
      };
      let movedSimpleCount = 0;
      let curStart = stackSetupStart;
      while (movedSimpleCount < 2 && curStart > 0) {
        const transfer = insts[curStart - 1];
        const [d, s] = transfer?.operands ?? [];
        const outgoing = insts.slice(curStart, insts.length - movedSimpleCount);
        if (checkSimpleRegSave(transfer) &&
            outgoing.filter(mi => mi.op === "push").length * 2 === layout.stackBytes &&
            outgoing.every(mi => (mi.op === "push" || mi.op === "lea" || mi.op === "mov" ||
                (inst.stage === "after-push" && mi.op !== "call" && mi.op !== "int")) &&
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
      if (movedSimpleCount > 0) {
        // Already slid simple register saves past outgoing pushes.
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
          const firstCallOffset = tail.findIndex(mi => mi.op === "call" || mi.op === "int");
          const checkSlice = firstCallOffset >= 0 ? tail.slice(0, firstCallOffset) : tail;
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
    } else {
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
      }
      const cwdPair = !preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" && layout.stackBytes > 0 &&
        (!form || form.value === "far") && layout.registers.includes("ax") && layout.registers.includes("dx");
      const compactZero = !preservesLegacyLirEncoding(lir) && layout.cleanup === "callee" && layout.stackBytes > 0 &&
        (!form || form.value === "lea") && defaultRegDir === "r" &&
        (form?.value === "lea" || layout.registers.length >= 3);
      parallelMoves(layout.registers.flatMap((r, i) => {
        if (deferredSetup?.preloadedRegIndices?.has(i)) return [];
        const a = inst.args[i];
        const dst = reg(a.width === 1 ? REG16_LOW8[r as Reg16]! : r as Reg16);
        const byteLoad = deferredByteRegArgs.get(inst)?.get(i);
        const shift = deferredShiftRegArgs.get(inst)?.get(i);
        return [{ dst, src: byteLoad ?? shift?.source ?? args[i].operand, width: a.width,
          ...(byteLoad ? {zeroExtendByte:true} : {}), ...(shift ? {shiftLeft:shift.count} : {}),
          ...(!byteLoad && !shift && args[i].array ? {lea:true} : {}),
          ...(registerFormIndices.has(i) ? {form} : perArgForms.has(i) ? {form: perArgForms.get(i)} : {}) }];
      }), defaultRegDir === "r" && layout.registers.length > 0 && layout.stackParamCount > 0, zeroPair, cwdPair, compactZero);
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
    // On an explicit `order=rtl` call with register args, also allow an independent
    // `mov si/di, reg` save-before-call to slide past register-arg setup right before `call`.
    if (!preservesLegacyLirEncoding(lir) && layout.registers.length > 0 &&
        inst.stage !== "before-push" &&
        (inst.stage === "after-push" || ((layout.cleanup === "callee" || layout.stackBytes === 0) &&
          hints.listForNode(inst.origin.nodeId).some(h => h.key === "order" && h.value === "rtl")))) {
      const scanStart = Math.max(0, stackSetupStart - 1);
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
          insts.push(cand);
          break;
        }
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
    if (sharedTail) sharedTailCalls.push(emittedCall);
    farBaseCache = undefined;
    currentEs = applyEsEffect(currentEs, DEFAULT_CALL_EFFECT);
    esDefined = false;
    explicitEsLive = false;
    live = afterCall;
    if (layout.cleanup === "caller" && layout.stackBytes > 0) {
      if (form?.value === "reset-sp" && mayDeferToLeave) {
        emit("add", [reg("sp"), imm(layout.stackBytes)]);
        terminalCleanups.push({block:insts,call:emittedCall,cleanup:insts.at(-1)!,form});
      } else if (form?.value === "reset-sp" || sharedTail && canResetFrame) {
        emit("mov", [reg("sp"), reg("bp")]);
      } else if (sharedTail && !rtlShared && layout.stackBytes === 2 && inst.args[layout.registers.length]?.width === 2 &&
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
    takePad(...[hintNode, inst.origin.nodeId].filter(id => id !== undefined && !termPadNodes.has(id)));
    const form = takeForm(hintNode, inst.origin.nodeId);
    switch (inst.kind) {
      case "mov":
        if (isAddrOfInst(inst)) {
          const slot = value(inst.src);
          if (slot.kind !== "mem") {
            failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM", message: "address-of local requires stack storage", span: origin?.span, nodeId: origin?.nodeId });
          }
          const dst = value(inst.dst);
          if (form) requireForm(form.value === "lea" && dst.kind === "reg16", form);
          if (dst.kind === "reg16") emit("lea", [dst, slot]);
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
      case "call": selectCall(inst, form); return;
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
      default: if (form) illegal(form);
    }
    switch (inst.kind) {
      case "near-to-far": selectNearToFar(inst); break;
      case "mul-wide": selectMulWide(inst); break;
      case "shift-pair-var": selectShiftPairVar(inst); break;
      case "divmod-wide": selectDivmodWide(inst); break;
      case "alu-pair": selectAluPair(inst); break;
      case "shift-pair": selectShiftPair(inst); break;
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
        else if (inst.kind === "intrinsic" && inst.name === "dos_set_es") outgoing = { defined: true, explicit: true, proof: UNKNOWN_ES };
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
      privateDefault.add(b); successorsOf(b).forEach(visitDefault);
    }
    visitDefault(term.defaultTarget);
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
      const tail = selectionOrder.filter(b => continuation.has(b));
      selectionOrder = selectionOrder.filter(b => !continuation.has(b));
      let anchor = -1;
      for (let i = 0; i < selectionOrder.length; i++) if (shared.has(selectionOrder[i])) anchor = i;
      selectionOrder.splice(Math.max(anchor, selectionOrder.indexOf(id)) + 1, 0, ...tail);
    }
  }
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
    const skipped = new Set<LirInst>();
    const rtlSliceInsts = new Set<LirInst>();
    currentBlockInstLive.clear();
    currentSliceFolded.clear();
    currentBlockSpecial.clear();
    const liveAfterList = alloc.livePhysAfter.get(id);
    block.insts.forEach((binst, bi) => {
      if (liveAfterList?.[bi]) currentBlockInstLive.set(binst, liveAfterList[bi]);
      const plan = rtlPlans.get(binst);
      if (plan) for (const s of plan.sliceSet) { skipped.add(s); rtlSliceInsts.add(s); }
    });
    const foldedAlu = new Map<LirInst,
      { load: FoldLoad; rhs: MirOperand; rmw: boolean }>();
    const indexed = new Map<LirInst, MirMemOperand>();
    const special = currentBlockSpecial;
    const sliceFolded = currentSliceFolded;
    const explicitEsMem = new Map<LirInst, MirMemOperand>();
    const explicitFarPairs = new Map<LirInst,{off:MirMemOperand;seg:MirMemOperand}>();
    // A computed offset consumed by an immediately following explicit ES
    // access can be represented directly as a base/index/displacement EA.
    // Skip only an unhinted single-use addition; no address read crosses
    // a store, call, or another source evaluation.
    if (explicitEsObserved) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [add, access] = block.insts.slice(i, i + 2);
      if (add.kind !== "alu" || add.op !== "+" || access.kind !== "intrinsic" ||
          !(access.name.startsWith("dos_es_load") || access.name.startsWith("dos_es_store") || access.name === "dos_ds_load16") ||
          !sole(add.dst, access.args[0]) || skipped.has(add) || skipped.has(access) ||
          [...hints.listForNode(add.origin.nodeId), ...(add.hintNodeId === undefined ? [] : hints.listForNode(add.hintNodeId)),
            ...hints.listForNode(access.origin.nodeId)].length) continue;
      // Also recognize a two-step `(base + index) + imm` chain into `[es:bx+di+disp]`.
      const prevAdd = i > 0 ? block.insts[i - 1] : undefined;
      if (prevAdd?.kind === "alu" && prevAdd.op === "+" && !skipped.has(prevAdd) &&
          !hints.listForNode(prevAdd.origin.nodeId).length &&
          ((sole(prevAdd.dst, add.left) && add.right.kind === "imm") ||
           (sole(prevAdd.dst, add.right) && add.left.kind === "imm"))) {
        const immVal = (add.right.kind === "imm" ? add.right : add.left) as Extract<LirVal, { kind: "imm" }>;
        const baseEa = effectiveAddress(value(prevAdd.left), value(prevAdd.right));
        if (baseEa && baseEa.disp === 0) {
          const disp = ((immVal.value) << 16) >> 16;
          const mem: MirMemOperand = { ...baseEa, disp, width: access.name.endsWith("8") ? 1 : 2, seg: "es" };
          if (!validateMirEffectiveAddress(mem)) {
            skipped.add(prevAdd);
            skipped.add(add);
            explicitEsMem.set(access, mem);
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
          special.set(access, () => {
            const extraKeep = access.args.slice(1).map(value);
            scratch(2, [baseOp, ...extraKeep], tmp => {
              move(tmp, baseOp);
              const mem: MirMemOperand = { kind: "mem", width: w, seg: "es", base: tmp.reg as "bx" | "si" | "di", disp };
              selectIntrinsic(access, undefined, mem);
            }, BASE_REGS);
          });
        }
        continue;
      }
      const mem:MirMemOperand = {...ea, width: access.name.endsWith("8") ? 1 : 2, seg:"es"};
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(add);
      explicitEsMem.set(access, mem);
      // If a 16-bit dos_es_load16 immediately feeds an ALU `+`/`-`/`|`/`&`/`^`
      // into a register, fold it directly into `op reg, [es:ea]`.
      const nextAlu = block.insts[i + 2];
      if (!preservesLegacyLirEncoding(lir) && access.name === "dos_es_load16" && access.dst &&
          nextAlu?.kind === "alu" && (nextAlu.op === "+" || nextAlu.op === "-" || nextAlu.op === "|" || nextAlu.op === "&" || nextAlu.op === "^") &&
          !skipped.has(nextAlu) && !special.has(nextAlu) && !hasMemoryHint(nextAlu)) {
        const side = sole(access.dst, nextAlu.right) ? "right" : (nextAlu.op !== "-" && sole(access.dst, nextAlu.left)) ? "left" : undefined;
        const otherVal = side === "right" ? nextAlu.left : side === "left" ? nextAlu.right : undefined;
        if (side && otherVal && isRegister(value(nextAlu.dst)) && isRegister(value(otherVal))) {
          skipped.add(access);
          special.set(nextAlu, () => selectAlu(nextAlu, undefined, { left: value(otherVal), right: mem }));
          continue;
        }
      }
      special.set(access, () => selectIntrinsic(access, undefined, mem));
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
          !sole(alu.dst, store.args[1]) || hasMemoryHint(store)) continue;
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
      if (!m1 || !m2 || !same(m1, m2) || rhs.kind === "mem") continue;
      const aluForm = formFor(alu.hintNodeId, alu.origin.nodeId);
      if (aluForm && !["inc", "dec", "add", "sub", "imm8", "imm16"].includes(aluForm)) continue;
      if (storeAddrAdd) skipped.add(storeAddrAdd);
      skipped.add(load);
      skipped.add(alu);
      special.delete(load);
      special.set(store, () => {
        if (!esDefined) failV2({ pass: "select", code: "SELECT_UNPROVEN_SEG_REUSE", message: "ES is undefined after a clobbering call", span: origin?.span });
        selectAlu(alu, takeForm(alu.hintNodeId, alu.origin.nodeId), { dst: m1, left: m1, right: rhs });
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
          (access.kind !== "load-far" && access.kind !== "store-far") ||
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
      const [load, combine, store] = block.insts.slice(i, i + 3);
      if (load.kind !== "load-far" || combine.kind !== "alu" || store.kind !== "store-far" ||
          load.width !== store.width || combine.dst.width !== load.width ||
          combine.right.width !== load.width || !sole(load.dst, combine.left) ||
          !sole(combine.dst, store.src) || !sameValue(load.off, store.off) ||
          !sameValue(load.seg, store.seg) || load.disp !== store.disp ||
          load.segKeyId !== store.segKeyId || [load, combine, store].some(x => skipped.has(x) || special.has(x)) ||
          hasMemoryHint(load)) continue;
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
      skipped.add(load); skipped.add(combine);
      special.set(store, () => {
        const rhs = value(combine.right);
        const aluForm = takeForm(combine.hintNodeId, combine.origin.nodeId);
        selectFar(load, mem => selectAlu(combine, aluForm, {dst:mem,left:mem,right:rhs}), undefined, [rhs]);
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
        if (truncFold) skipped.add(truncFold);
        skipped.add(a);
        special.set(b, () => {
          const low = reg(REG16_LOW8[dst.reg]!);
          if (truncFold) lowByte(value(truncFold.src), [dst], lb => move(low, lb));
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
          if (target.kind !== "mem" || op.count.kind !== "imm" || op.count.value !== 1 ||
              !sole(ext.dst, op.value) || !sole(op.dst, trunc.src) ||
              (op.op === "shr" && ext.mode !== "zext") ||
              all.some(x => hasMemoryHint(x))) return undefined;
          const shiftOp = op.op === "shl" ? "shl" : ext.mode === "zext" ? "shr" : "sar";
          return () => emit(shiftOp, [target, imm(1)]);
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
        const narrowShift = a.kind === "shift" && a.dst.width === 1 && a.count.kind === "imm" && a.count.value === 1 &&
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
        }
        if (!mem) continue;
        const emitter = narrowShift
          ? () => emit(a.op, [mem!, imm(1)])
          : byteRmwEmit(a, b, trunc, mem, [load, store]);
        if (!emitter) continue;
        for (const x of [load, a, b, trunc]) skipped.add(x);
        special.set(store, emitter);
      }
      for (let i = 0; i + 3 < block.insts.length; i++) {
        const [ext, op, trunc, mv] = block.insts.slice(i, i + 4);
        if (ext.kind !== "extend" || trunc.kind !== "extend" ||
            mv.kind !== "mov" || mv.dst.width !== 1 ||
            !sole(trunc.dst, mv.src) || !sameValue(ext.src, mv.dst)) continue;
        const dstOp = value(mv.dst);
        if (!((dstOp.kind === "mem" && dstOp.width === 1) || dstOp.kind === "reg8")) continue;
        const emitter = byteRmwEmit(ext, op, trunc, dstOp, [mv]);
        if (!emitter) continue;
        for (const x of [ext, op, trunc]) skipped.add(x);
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
          explicitFarPairs.has(access) ||
          [lo, hi, add, ...(segMov ? [segMov] : []), access].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x) || hints.listForNode(x.origin.nodeId).some(h => h.key === "seg"))) continue;
      const idxVal = sole(lo.dst, add.left) ? add.right : sole(lo.dst, add.right) ? add.left : undefined;
      if (!idxVal) continue;
      const idxOp = value(idxVal);
      if (idxOp.kind !== "reg16" || (idxOp.reg !== "si" && idxOp.reg !== "di")) continue;
      const data = value(access.dst);
      const bxLiveAfter = currentBlockInstLive.get(access)?.has("bl") || currentBlockInstLive.get(access)?.has("bh");
      const baseReg: "bx" | undefined = (!bxLiveAfter || overlaps(data, reg("bx"))) ? "bx" : undefined;
      if (!baseReg) continue;
      const mem: MirMemOperand = { kind: "mem", width: access.width, base: baseReg, index: idxOp.reg, seg: "es", disp: access.disp };
      if (validateMirEffectiveAddress(mem)) continue;
      skipped.add(lo); skipped.add(hi); skipped.add(add);
      if (segMov) skipped.add(segMov);
      special.set(access, () => {
        emit("les", [reg(baseReg), { kind: "mem", width: 2, disp: lo.address }]);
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
          first.kind !== "load-far" || second.kind !== "load-far" || first.width !== 2 || second.width !== 2 ||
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
    let foldedEsCompare: { mem: MirMemOperand; side: "left" | "right" } | undefined;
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
             (cand.kind === "intrinsic" && (cand.name === "dos_es_load8" || cand.name === "dos_es_load16")) ||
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
    if (!preservesLegacyLirEncoding(lir) && explicitEsObserved && block.term.kind === "branch-test" &&
        farLoad?.kind === "intrinsic" && (farLoad.name === "dos_es_load8" || farLoad.name === "dos_es_load16") &&
        farLoad.dst && !skipped.has(farLoad) && !hasMemoryHint(farLoad) &&
        sole(farLoad.dst, block.term.left) && block.term.mask.kind === "imm") {
      let mem = explicitEsMem.get(farLoad);
      if (!mem && !special.has(farLoad)) {
        const baseOp = value(farLoad.args[0]);
        if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
          mem = { kind: "mem", width: farLoad.name === "dos_es_load8" ? 1 : 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
        }
      }
      if (mem) {
        foldedEsTest = mem;
        special.delete(farLoad);
        skipped.add(farLoad);
      }
    }
    if (!preservesLegacyLirEncoding(lir) && explicitEsObserved && block.term.kind === "branch-cmp" &&
        farLoad?.kind === "intrinsic" && (farLoad.name === "dos_es_load8" || farLoad.name === "dos_es_load16") &&
        farLoad.dst && !skipped.has(farLoad) && !hasMemoryHint(farLoad)) {
      const side = sole(farLoad.dst, block.term.left) ? "left" : sole(farLoad.dst, block.term.right) ? "right" : undefined;
      if (side) {
        const other = side === "left" ? block.term.right : block.term.left;
        const cmpForm = formFor(block.term.compareNodeId, block.term.controlNodeId);
        let mem = explicitEsMem.get(farLoad);
        if (!mem && !special.has(farLoad)) {
          const baseOp = value(farLoad.args[0]);
          if (baseOp.kind === "reg16" && BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) {
            mem = { kind: "mem", width: farLoad.name === "dos_es_load8" ? 1 : 2, seg: "es", base: baseOp.reg as "bx" | "si" | "di", disp: 0 };
          }
        }
        const immOk = other.kind === "imm" && (farLoad.name === "dos_es_load16" ||
          (other.value >= (farLoad.dst.signed ? -128 : 0) && other.value <= (farLoad.dst.signed ? 127 : 255)));
        if (mem && (immOk || isRegister(value(other))) &&
            (!cmpForm || ["cmp-zero", "imm8", "imm16", "dir-rm"].includes(cmpForm)) &&
            !(cmpForm && side === "right") &&
            !(cmpForm === "dir-rm" && (other.kind === "imm" || !isRegister(value(other))))) {
          foldedEsCompare = { mem, side };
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
      if (farLoad.width === 1 && !skipped.has(farLoad) && (!special.has(farLoad) || explicitFarPairs.has(farLoad)) &&
          sole(farLoad.dst, block.term.left) && block.term.right.kind === "imm" &&
          block.term.right.value === 0 && formFor(block.term.compareNodeId, block.term.controlNodeId) === "cmp-zero") {
        foldedFarCompare = { load: farLoad, side: "left" };
        skipped.add(farLoad);
      } else if (!preservesLegacyLirEncoding(lir) && farLoad.width === 2 && !skipped.has(farLoad) && !special.has(farLoad)) {
        const side = sole(farLoad.dst, block.term.left) ? "left" : sole(farLoad.dst, block.term.right) ? "right" : undefined;
        if (side) {
          const other = side === "left" ? block.term.right : block.term.left;
          const cmpForm = formFor(block.term.compareNodeId, block.term.controlNodeId);
          if ((other.kind === "imm" || isRegister(value(other))) && (!cmpForm || cmpForm === "dir-rm") &&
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
              termBr === "near" || value(other).kind === "mem") continue;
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
      } else if (fold.kind === "alu") {
        if (hasMemoryHint(fold.alu) || !isRegister(value(fold.alu.dst))) continue;
        const other = value(fold.side === "left" ? fold.alu.right : fold.alu.left);
        if (!isRegister(other) || fold.alu.op === "-" && fold.side === "left") continue;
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
    // Fold `[load-byte?, zext, alu("&", imm 0..255, form=imm16)]` directly into
    // `mov low, src; and dst, imm` (omitting dead `sub high, high` since the 16-bit
    // immediate mask clears the high byte; verifyMir proves high-lane definedness).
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
    // Fold `[load-global(width=2, !volatile), mul(width=2)]`:
    //  - If the other operand is an immediate and `dst` is reg16: 3-op `imul dst, word [addr], imm` (5 B vs 6 B)
    //  - If the other operand is already in `ax`: 1-op `imul/mul word [addr]` (4 B vs 6 B)
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      if (load.kind !== "load-global" || load.volatile || load.width !== 2 ||
          mul.kind !== "mul" || mul.dst.width !== 2 ||
          skipped.has(load) || special.has(load) || skipped.has(mul) || special.has(mul) ||
          hasMemoryHint(load)) continue;
      const otherVal = sole(load.dst, mul.right) ? mul.left
        : sole(load.dst, mul.left) ? mul.right : undefined;
      if (!otherVal) continue;
      const mulForm = formFor(mul.hintNodeId, mul.origin.nodeId);
      const dst = value(mul.dst), other = value(otherVal);
      if (other.kind === "imm" && dst.kind === "reg16" && (!mulForm || mulForm === "imul")) {
        skipped.add(load);
        special.set(mul, () => {
          takeForm(mul.hintNodeId, mul.origin.nodeId);
          const mem: MirMemOperand = { kind: "mem", width: 2, disp: load.address };
          emit("imul", [dst, mem, other]);
        });
        continue;
      }
      if (mulForm || !same(other, reg("ax"))) continue;
      skipped.add(load);
      special.set(mul, () => {
        const mem: MirMemOperand = { kind: "mem", width: 2, disp: load.address };
        implicit(dst, reg("ax"), ["ax", "dx"], [other], () => {
          move(reg("ax"), other);
          emit(mul.signed ? "imul" : "mul", [mem]);
        });
      });
    }
    // Fold `[load-global(width=2, !volatile), mul-wide(widening16=true)]` into
    // `mov ax, other; imul/mul word [addr]` directly without staging the global in BX.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 1 < block.insts.length; i++) {
      const [load, mul] = block.insts.slice(i, i + 2);
      if (load.kind !== "load-global" || load.volatile || load.width !== 2 ||
          mul.kind !== "mul-wide" || !mul.widening16 ||
          skipped.has(load) || special.has(load) || skipped.has(mul) || special.has(mul) ||
          hasMemoryHint(load) || hasMemoryHint(mul)) continue;
      const otherVal = sole(load.dst, mul.rightLo) ? mul.leftLo
        : sole(load.dst, mul.leftLo) ? mul.rightLo : undefined;
      if (!otherVal) continue;
      skipped.add(load);
      special.set(mul, () => {
        const ax = reg("ax"), dx = reg("dx");
        const other = value(otherVal);
        const mem: MirMemOperand = { kind: "mem", width: 2, disp: load.address };
        const outputs = [wordCopy(value(mul.dstLo), ax), wordCopy(value(mul.dstHi), dx)];
        withClobbers(outputs, ["ax", "dx"], [other], () => {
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
      const foldedLoadMem = prevInst && (prevInst.kind === "load-global" || prevInst.kind === "load-ind") &&
        !prevInst.volatile && sole(prevInst.dst, cmp.left) && cmp.right.kind === "imm" &&
        !busy(prevInst) && !hasMemoryHint(prevInst)
        ? (indexed.get(prevInst) ?? directMem(prevInst)) : undefined;
      const foldedGlobalLoad = foldedLoadMem ? prevInst : undefined;
      const cmpLeftOp = (): MirOperand => foldedLoadMem ?? value(cmp.left);
      const nextInst = block.insts[i + 2];
      // Tier A1: 16-bit borrow mask followed by `and dst, (0xFF00 | imm8)` -> `sbb dst, dst; and dstLow8, imm8`
      if (nextInst && nextInst.kind === "alu" && nextInst.op === "&" && nextInst.dst.width === 2 &&
          !busy(nextInst) && !hasMemoryHint(nextInst)) {
        const rhsVal = sole(un.dst, nextInst.left) ? nextInst.right
          : sole(un.dst, nextInst.right) ? nextInst.left : undefined;
        const andDst = value(nextInst.dst);
        if (rhsVal?.kind === "imm" && ((rhsVal.value & 0xff00) === 0xff00) &&
            andDst.kind === "reg16" && REG16_LOW8[andDst.reg]) {
          if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); }
          skipped.add(cmp); skipped.add(un); sliceFolded.add(cmp); sliceFolded.add(un);
          special.set(nextInst, () => {
            const cmpForm = takeForm(undefined, cmp.origin.nodeId);
            compare("<", false, cmpLeftOp(), value(cmp.right), cmp.left.width, cmpForm);
            if (cmp.op === ">=") emit("cmc", []);
            emit("sbb", [andDst, andDst]);
            emit("and", [reg(REG16_LOW8[andDst.reg]!), imm(rhsVal.value & 0xff)]);
          });
          continue;
        }
      }
      // Tier A2: 16-bit borrow mask truncated immediately to 8-bit register -> `sbb r8, r8`
      if (nextInst && nextInst.kind === "extend" && nextInst.mode === "trunc" &&
          nextInst.src.width === 2 && nextInst.dst.width === 1 && sole(un.dst, nextInst.src) &&
          !busy(nextInst) && !hasMemoryHint(nextInst)) {
        const dst8 = value(nextInst.dst);
        if (dst8.kind === "reg8") {
          if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); }
          skipped.add(cmp); skipped.add(un); sliceFolded.add(cmp); sliceFolded.add(un);
          special.set(nextInst, () => {
            const cmpForm = takeForm(undefined, cmp.origin.nodeId);
            compare("<", false, cmpLeftOp(), value(cmp.right), cmp.left.width, cmpForm);
            if (cmp.op === ">=") emit("cmc", []);
            emit("sbb", [dst8, dst8]);
          });
          continue;
        }
      }
      const dst = value(un.dst);
      if (dst.kind !== "reg16" && dst.kind !== "reg8") continue;
      if (foldedGlobalLoad) { skipped.add(foldedGlobalLoad); sliceFolded.add(foldedGlobalLoad); }
      skipped.add(cmp); sliceFolded.add(cmp);
      special.set(un, () => {
        const cmpForm = takeForm(undefined, cmp.origin.nodeId);
        compare("<", false, cmpLeftOp(), value(cmp.right), cmp.left.width, cmpForm);
        if (cmp.op === ">=") emit("cmc", []);
        emit("sbb", [dst, dst]);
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
    // Narrow promoted 8-bit bitwise NOT: `[extend(1->2), unary("~", 2), extend(trunc, 2->1)]`
    // is bit-exact with 8-bit `not r8`, avoiding redundant `cbw; not ax`.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const [ext, un, trunc] = block.insts.slice(i, i + 3);
      if (ext.kind !== "extend" || (ext.mode !== "sext" && ext.mode !== "zext") ||
          ext.src.width !== 1 || ext.dst.width !== 2 ||
          un.kind !== "unary" || un.op !== "bitnot" || un.dst.width !== 2 ||
          trunc.kind !== "extend" || trunc.mode !== "trunc" || trunc.src.width !== 2 || trunc.dst.width !== 1 ||
          !sole(ext.dst, un.src) || !sole(un.dst, trunc.src) ||
          [ext, un, trunc].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const src8 = value(ext.src), dst8 = value(trunc.dst);
      skipped.add(ext); skipped.add(un);
      special.set(trunc, () => {
        move(dst8, src8);
        emit("not", [dst8]);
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
      const baseOp = value(ldLo.addr);
      if (baseOp.kind !== "reg16" || !BASE_REGS.includes(baseOp.reg as typeof BASE_REGS[number])) continue;
      const rLo = value(pair.rightLo), rHi = value(pair.rightHi);
      const memLo: MirMemOperand = { kind: "mem", width: 2, base: baseOp.reg as "bx" | "si" | "di", disp: ldLo.disp };
      const memHi: MirMemOperand = { kind: "mem", width: 2, base: baseOp.reg as "bx" | "si" | "di", disp: ldHi.disp };
      if (validateMirEffectiveAddress(memLo) || validateMirEffectiveAddress(memHi)) continue;
      skipped.add(ldLo); skipped.add(ldHi); skipped.add(pair); skipped.add(stLo);
      special.set(stHi, () => {
        const emitHalf = (op: "add" | "sub" | "adc" | "sbb", mem: MirMemOperand, rhs: MirOperand, keep: readonly MirOperand[]) => {
          if (rhs.kind !== "mem") { emit(op, [mem, rhs]); return; }
          scratch(2, keep, tmp => { move(tmp, rhs); emit(op, [mem, tmp]); });
        };
        emitHalf(pair.op, memLo, rLo, [rHi, baseOp]);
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
      if (first.kind === "load-global" && !first.volatile && first.width === 2 &&
          second.kind === "load-global" && !second.volatile && second.width === 2 &&
          second.address === first.address + 2 &&
          third?.kind === "intrinsic" && third.name === "dos_set_es" &&
          sole(second.dst, third.args[0]) &&
          ![first, second, third].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) {
        const dst = value(first.dst);
        if (dst.kind === "reg16") {
          skipped.add(first);
          skipped.add(second);
          special.set(third, () => {
            emit("les", [dst, { kind: "mem", width: 2, disp: first.address }]);
            currentEs = UNKNOWN_ES;
            esDefined = true;
            explicitEsLive = true;
            farBaseCache = undefined;
          });
        }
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
      for (const fold of folds) skipped.add(fold);
      selectedCallArgs.set(inst, folds);
    }
    // Fold single-use `dos_es_load16(base [+ imm])` feeding a stack arg of a call
    // directly into `push word [es:base+disp]`, and defer an immediately preceding
    // `dos_get_es()` into a free non-arg register past stack pushes (Borland ES save).
    if (!preservesLegacyLirEncoding(lir)) for (let ci = 0; ci < block.insts.length; ci++) {
      const call = block.insts[ci];
      if (call.kind !== "call" || rtlPlans.has(call)) continue;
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
      if (call.kind !== "call" || deferredEsSaveBeforeCall.has(call)) continue;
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
        for (const s of saves) skipped.add(s.inst);
        deferredEsSaveBeforeCall.set(call, saves.map(s => ({ dst: s.dst, src: s.src })));
      }
    }
    // Fold a contiguous suffix of single-use unsigned DS-byte loads and
    // their promotions into direct register-argument setup, after stack
    // pushes. No read crosses an intervening store, call or volatile access.
    for (const [i, call] of block.insts.entries()) {
      if (call.kind !== "call" || !call.callLayout.registers.length || !call.callLayout.stackParamCount) continue;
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
      if (call.kind !== "call" || !call.callLayout.registers.length || !call.callLayout.stackParamCount) continue;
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
      if (call.kind !== "call" || call.callLayout.registers.length !== 2 || !call.callLayout.stackParamCount) continue;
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
      if (call.kind !== "call" || call.callLayout.cleanup !== "callee" ||
          !call.callLayout.registers.length || !call.callLayout.stackParamCount ||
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
        const multiStart = deferredCalleeRegSetupStart(lir, block, i, multiExcluded, uses, ownRtlSliceSet, hints);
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
      if (rtlPlans.has(call)) continue;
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
        if ((cand.kind === "load-ind" || cand.kind === "load-global") && !cand.volatile && cand.width === 2) {
          const k = regArgIndex(cand.dst);
          const dstOp = value(cand.dst);
          const mem = cand.kind === "load-ind" ? (indexed.get(cand) ?? directMem(cand)) : directMem(cand);
          if (k >= 0 && dstOp.kind === "reg16" && dstOp.reg === call.callLayout.registers[k] &&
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
      if (call.kind !== "call" || call.callLayout.cleanup !== "callee" ||
          call.callLayout.registers.length !== 2 || !call.callLayout.stackParamCount ||
          rtlPlans.has(call) || deferredMulWideRegArgs.has(call) || deferredRegArgSetup.has(call)) continue;
      const axIdx = call.callLayout.registers.indexOf("ax"), dxIdx = call.callLayout.registers.indexOf("dx");
      if (axIdx < 0 || dxIdx < 0) continue;
      const axArg = call.args[axIdx], dxArg = call.args[dxIdx];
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
      if (rLo.kind === "imm" && rHi.kind === "imm") {
        skipped.add(pair); skipped.add(wbLo);
        special.set(wbHi, () => {
          emit(pair.op, [lLo, rLo]);
          emit(pair.op === "add" ? "adc" : "sbb", [lHi, rHi]);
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
    // Fold `[intrinsic(dos_make_far_ptr, [seg, off] -> dLo, dHi), mov(vLo, dLo), mov(vHi, dHi)]`
    // directly into `move(vLo, off); move(vHi, seg)` without staging through a temp register pair.
    if (!preservesLegacyLirEncoding(lir)) for (let i = 0; i + 2 < block.insts.length; i++) {
      const mk = block.insts[i], m1 = block.insts[i + 1], m2 = block.insts[i + 2];
      if (mk.kind !== "intrinsic" || (mk.name !== "dos_make_far_ptr" && mk.name !== "casm_make32") || !mk.dst || !mk.dstHi ||
          m1.kind !== "mov" || m2.kind !== "mov" ||
          !sole(mk.dst, m1.src) || !sole(mk.dstHi, m2.src) ||
          [mk, m1, m2].some(x => skipped.has(x) || special.has(x) || hasMemoryHint(x))) continue;
      const d1 = value(m1.dst), d2 = value(m2.dst), sOff = value(mk.args[1]), sSeg = value(mk.args[0]);
      if ((d1.kind === "mem" && sOff.kind === "mem") || (d2.kind === "mem" && sSeg.kind === "mem") ||
          overlaps(d1, sSeg)) continue;
      skipped.add(mk); skipped.add(m1);
      special.set(m2, () => {
        move(d1, sOff);
        move(d2, sSeg);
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
    let lastEmittedLir: LirInst | undefined;
    for (const [i, inst] of block.insts.entries()) {
      origin = inst.origin;
      live = alloc.livePhysAfter.get(id)?.[i] ?? EMPTY_LIVE;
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
      if (skipped.has(inst)) continue;
      lastEmittedLir = inst;
      const beforeEmit = insts.length;
      const optimized = special.get(inst);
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
    }
    const term = block.term;
    origin = term.origin;
    live = alloc.livePhysAtTerm.get(id) ?? EMPTY_LIVE;
    if (foldedCompare && isRegister(value(foldedCompare.load.dst))) {
      const dead = new Set(operandLanes(value(foldedCompare.load.dst)));
      live = new Set([...live].filter(lane => !dead.has(lane)));
    }
    const next = selectionOrder[index + 1];
    const headSwitch = "controlNodeId" in term && term.controlNodeId !== undefined &&
      hints.peek("select", term.controlNodeId, "form") === "switch-head";
    if (term.kind !== "return" && term.kind !== "jump" && !headSwitch) takePad("controlNodeId" in term ? term.controlNodeId : undefined, term.origin.nodeId);
    switch (term.kind) {
      case "jump": {
        if (headSwitch && lir.blocks.get(term.target)?.term.kind === "switch-table" && term.target === next) break;
        if (headSwitch && lir.blocks.get(term.target)?.term.kind !== "switch-table") {
          takeForm(term.controlNodeId, undefined);
          if (term.target === next) break;
        }
        const encoding = branchEncoding(term.controlNodeId) ?? branchEncoding(term.origin.nodeId, true);
        const padded = [term.controlNodeId, term.origin.nodeId].some(n => n !== undefined && n !== lir.nodeId &&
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
            requestedForm = { value: prev.value, span: prev.span };
          }
        }
        const shareTail = requestedForm?.value === "share-tail";
        const form = shareTail || requestedForm?.value === "switch-head" ? undefined : requestedForm;
        const encoding = branchEncoding(term.controlNodeId);
        const reuseFlagsHint = (term.compareNodeId !== undefined ? hints.consumeWithSpan("select", term.compareNodeId, "flags") : undefined)
          ?? (term.controlNodeId !== undefined ? hints.consumeWithSpan("select", term.controlNodeId, "flags") : undefined);
        if (reuseFlagsHint?.value === "reuse") {
          if (form) illegal(form);
          conditional(cmpOpToCc(term.op, term.signed), term.trueTarget, term.falseTarget, next, encoding);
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
        const resultFlags = !foldedCompare && !foldedFarCompare &&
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
        const reuseZf = (resultFlags && (term.op === "==" || term.op === "!=")) || predReuseZf;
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
        if (term.reuseSubCompare && resultFlags && !form && last?.op === "sub" && term.signed) {
          conditional(cmpOpToCc(term.op, true), term.trueTarget, term.falseTarget, next, encoding);
          break;
        }
        if (resultFlags && !form && term.signed && (term.op === "<" || term.op === ">=")) {
          conditional(term.op === "<" ? "s" : "ns", term.trueTarget, term.falseTarget, next, encoding);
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
        const previous = blocks.at(-2), prevCmp = previous?.insts.at(-2), prevLoad = previous?.insts.at(-3);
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
          cc = compare(term.op, term.signed, left ? mem : other, left ? other : mem, mem.width, form);
        } else if (foldedFarCompare) {
          const left = foldedFarCompare.side === "left";
          const other = value(left ? term.right : term.left);
          let condition: ConditionCode | undefined;
          selectFar(foldedFarCompare.load, mem => {
            condition = compare(term.op, term.signed, left ? mem : other, left ? other : mem, term.left.width, form);
          }, explicitFarPairs.get(foldedFarCompare.load), [other]);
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
          sharedBranchRequests.push({ inst: branch, encoding });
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
            sharedBranchRequests.push({ inst: branch, encoding });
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
          withFoldMem(foldedCompare.load, [mask], mem => emit("test", [mem, mask]));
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
        const defaultTarget = term.defaultTarget;
        const range = (cc: ConditionCode): void => {
          const dispatch = fresh("sw_dispatch");
          if (defaultRegDir === "r" && encoding?.branchWidth === "near") {
            emit("jcc", [label(dispatch)], undefined, invertCc(cc));
            startBlock(fresh("sw_range_near"));
            emit("jmp", [targetLabel(defaultTarget)], { branchWidth: "near" });
          } else emit("jcc", [targetLabel(defaultTarget)], encoding, cc);
          startBlock(dispatch);
        };
        const tablePad = (): void => {
          if (headSwitch && term.controlNodeId !== undefined && hints.peek("select", term.controlNodeId, "pad")) {
            startBlock(fresh("switch_table_pad"));
            takePad(term.controlNodeId);
          }
        };
        if (defaultRegDir === "r" && term.caseTargets.length > 0 && term.caseTargets.length <= 0x8000 &&
            !intersects(lanesOfReg("bx"), live) &&
            (same(src, reg("ax")) || !intersects(lanesOfReg("ax"), live))) {
          const tableLabel = fresh("sw_tbl");
          dataTables.push({ label: tableLabel, targetLabels: term.caseTargets.map(id => lir.blocks.get(id)!.label) });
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
          // No permanent scratch can be left clobbered on an indirect edge.
          // A compare chain reads the original value without changing it.
          for (const [i, target] of term.caseTargets.entries()) {
            if (target === term.defaultTarget) continue;
            const n = term.minVal + i;
            if (term.value.width === 1 &&
                (n < (term.value.signed ? -128 : 0) || n > (term.value.signed ? 127 : 255))) continue;
            const cc = compare("==", false, src, imm(n), term.value.width);
            emit("jcc", [targetLabel(target)], encoding, cc);
            startBlock(fresh("sw_next"));
          }
          if (term.defaultTarget !== next || encoding) emit("jmp", [targetLabel(term.defaultTarget)], encoding);
          break;
        }
        const tableLabel = fresh("sw_tbl");
        dataTables.push({ label: tableLabel, targetLabels: term.caseTargets.map(id => lir.blocks.get(id)!.label) });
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
          if (retHint?.value === "leave") emit("leave");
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
  // Share a compare's terminal conditional and fallback jump with an
  // earlier identical branch tail. The new jump preserves flags, which the
  // ordinary MIR verifier checks on every incoming edge at the shared tail.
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
    const matchesTail = (i: number): boolean => {
      const b = blocks[i];
      const j = b.insts.at(-1), nextBlock = blocks[i + 1];
      if (!(j?.op === "jcc" && j.cc === request.inst.cc && j.operands[0]?.kind === "label" &&
          yes.kind === "label" && j.operands[0].label === yes.label && no.kind === "label")) return false;
      if (nextBlock?.insts.length === 1 && nextBlock.insts[0].op === "jmp" &&
          nextBlock.insts[0].operands[0]?.kind === "label" && nextBlock.insts[0].operands[0].label === no.label) return true;
      return !preservesLegacyLirEncoding(lir) && i > bi && nextBlock?.label === no.label;
    };
    let anchorIndex = blocks.findIndex((_, i) => i < bi && matchesTail(i));
    if (anchorIndex < 0 && !preservesLegacyLirEncoding(lir)) {
      anchorIndex = blocks.findIndex((_, i) => i > bi && matchesTail(i));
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
            same(dst, src) || factor.kind !== "imm" || !(src.kind === "reg16" ||
              src.kind === "mem" && src.width === 2 && !src.index && (!src.base || src.base === "bp")))
          failV2({pass:"select",code:"SELECT_ILLEGAL_FORM",message:"cache-index requires an independent word source and address register"});
        registerIndexSeeds.add(seed);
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
    for (const [i, inst] of block.insts.entries()) {
      const [dst, src, count] = inst.operands;
      const scale = inst.op === "imul" && inst.operands.length === 3 && dst.kind === "reg16" &&
        src.kind === "reg16" && !same(dst, src) && count.kind === "imm";
      if (scale && cached.some(old => old.operands.every((o, j) => same(o, inst.operands[j]))) && flagsDead(i)) continue;
      const next = block.insts[i + 1];
      const clearsHighForPush = (inst.op === "sub" || inst.op === "xor") &&
        same(dst, reg("ah")) && same(src, reg("ah")) && next?.op === "push" && same(next.operands[0], reg("ax"));
      // Consecutive zero-extended byte arguments can use the same proven
      // zero high lane even while AL is overwritten by the next byte load.
      if (clearsHighForPush && zeroArgumentHigh && flagsDead(i)) continue;
      const writes = describeMirInst(inst).writesRegs;
      if (writes.includes("ah")) zeroArgumentHigh = clearsHighForPush;
      for (let j = cached.length - 1; j >= 0; j--) {
        if (cached[j].operands.slice(0, 2).some(o => operandLanes(o).some(l => writes.includes(l)))) cached.splice(j, 1);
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
      return JSON.stringify(rest);
    };
    const stripPad = (code: readonly MirInst[]) => {
      let end = code.length;
      while (end && code[end - 1].op === "nop") end--;
      return end;
    };
    const invalid = () => failV2({ pass: "select", code: "SELECT_ILLEGAL_FORM",
      message: "shared-call requires two or more equivalent terminal or continuation call tails" });
    type ShareSite = {
      block: MirBlock;
      blockIdx: number;
      index: number;
      end: number;
      key: string;
      isReturn: boolean;
      isFallthrough: boolean;
    };
    const siteList: ShareSite[] = [];
    const usedBlocks = new Set<MirBlock>();
    for (const call of sharedTailCalls) {
      const blockIdx = blocks.findIndex(b => b.insts.includes(call));
      if (blockIdx < 0) invalid();
      const block = blocks[blockIdx];
      if (usedBlocks.has(block)) invalid();
      usedBlocks.add(block);
      const index = block.insts.indexOf(call);
      const end = stripPad(block.insts);
      const tail = block.insts.slice(index, end);
      if (tail.length === 0) invalid();
      const last = tail.at(-1)!;
      if (last.op === "ret" || last.op === "retf") {
        siteList.push({
          block, blockIdx, index, end,
          key: "RET|" + tail.map(stripOrigin).join(";"),
          isReturn: true, isFallthrough: false,
        });
      } else if (!preservesLegacyLirEncoding(lir) && last.op === "jmp" && last.operands[0]?.kind === "label") {
        const target = last.operands[0].label;
        const core = tail.slice(0, -1);
        siteList.push({
          block, blockIdx, index, end,
          key: "CONT:" + target + "|" + core.map(stripOrigin).join(";"),
          isReturn: false, isFallthrough: false,
        });
      } else if (!preservesLegacyLirEncoding(lir) && blockIdx + 1 < blocks.length) {
        const target = blocks[blockIdx + 1].label;
        siteList.push({
          block, blockIdx, index, end,
          key: "CONT:" + target + "|" + tail.map(stripOrigin).join(";"),
          isReturn: false, isFallthrough: true,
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
    const postKeyOf = (s: ShareSite): string | undefined => {
      if (preservesLegacyLirEncoding(lir)) return undefined;
      const tail = s.block.insts.slice(s.index + 1, s.end);
      const core = s.isReturn ? tail : s.isFallthrough ? tail : tail.slice(0, -1);
      if (core.length === 0 || core[0].op !== "add" ||
          core[0].operands[0]?.kind !== "reg16" || core[0].operands[0].reg !== "sp") return undefined;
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
    const fullAnchors = fullGroups.map(group =>
      group.find(s => s.isFallthrough) ??
      group.reduce((best, s) => (s.blockIdx > best.blockIdx ? s : best), group[0]));
    for (const s of singletons) {
      const pk = postKeyOf(s);
      const host = pk ? fullAnchors.find(a => postKeyOf(a) === pk) : undefined;
      if (host) {
        const list = postExtrasByAnchor.get(host) ?? [];
        list.push(s);
        postExtrasByAnchor.set(host, list);
      } else {
        unmatchedSingletons.push(s);
      }
    }
    const postGroups = new Map<string, ShareSite[]>();
    for (const s of unmatchedSingletons) {
      const pk = postKeyOf(s);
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
    const shareablePrefixOp = (op: MirInst["op"]) =>
      op === "push" || (!preservesLegacyLirEncoding(lir) && (op === "mov" || op === "cwd" || op === "lea" || op === "sub"));
    type WorkItem = { kind: "full"; group: ShareSite[] } | { kind: "post"; group: ShareSite[] };
    const workItems: WorkItem[] = [
      ...fullGroups.map(group => ({ kind: "full" as const, group })),
      ...postOnlyGroups.map(group => ({ kind: "post" as const, group })),
    ].sort((a, b) => Math.max(...b.group.map(s => s.blockIdx)) - Math.max(...a.group.map(s => s.blockIdx)));
    for (const item of workItems) {
      const group = item.group;
      const anchor = group.find(s => s.isFallthrough) ??
        group.reduce((best, s) => (s.blockIdx > best.blockIdx ? s : best), group[0]);
      const others = group.filter(s => s !== anchor);
      if (item.kind === "post") {
        const sharedPost = fresh("shared_cleanup");
        const anchorBi = blocks.indexOf(anchor.block);
        const anchorCut = anchor.index + 1;
        blocks[anchorBi] = { ...anchor.block, insts: anchor.block.insts.slice(0, anchorCut) };
        blocks.splice(anchorBi + 1, 0, { label: sharedPost, insts: anchor.block.insts.slice(anchorCut) });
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
      const shared = fresh("shared_call");
      const postExtras = postExtrasByAnchor.get(anchor) ?? [];
      const sharedPost = postExtras.length ? fresh("shared_cleanup") : undefined;
      const anchorBi = blocks.indexOf(anchor.block);
      const anchorCut = anchor.index - prefixLen;
      blocks[anchorBi] = { ...anchor.block, insts: anchor.block.insts.slice(0, anchorCut) };
      if (sharedPost) {
        blocks.splice(anchorBi + 1, 0,
          { label: shared, insts: anchor.block.insts.slice(anchorCut, anchor.index + 1) },
          { label: sharedPost, insts: anchor.block.insts.slice(anchor.index + 1) });
      } else {
        blocks.splice(anchorBi + 1, 0, { label: shared, insts: anchor.block.insts.slice(anchorCut) });
      }
      // Patch non-anchor sites in descending block index order (in case padding blocks are spliced).
      const allPatches: { site: ShareSite; cut: number; target: string }[] = [
        ...others.map(site => ({ site, cut: site.index - prefixLen, target: shared })),
        ...(sharedPost ? postExtras.map(site => ({ site, cut: site.index + 1, target: sharedPost })) : []),
      ].sort((a, b) => blocks.indexOf(b.site.block) - blocks.indexOf(a.site.block));
      for (const p of allPatches) {
        const obi = blocks.indexOf(p.site.block);
        const pad = p.site.block.insts.slice(p.site.end);
        blocks[obi] = { ...p.site.block, insts: [...p.site.block.insts.slice(0, p.cut), { op: "jmp", operands: [label(p.target)] }] };
        if (pad.length) blocks.splice(obi + 1, 0, { label: fresh("shared_call_pad"), insts: pad });
      }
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
    if (start < 0) illegal(tail.form);
    const code = blocks[start].insts as MirInst[];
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
      // If this cleanup jumps directly to a `leave; ret/retf` epilogue whose
      // fallthrough predecessor ends with `mov sp, bp`, pull that `mov sp, bp`
      // across the label into the shared epilogue so the jump shares the reset.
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
    const stepZeroHigh = (zeroHigh: Set<Reg8>, inst: MirInst): void => {
      const setHigh = isZeroHighSetter(inst);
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
    const inZeroHigh: (Set<Reg8> | undefined)[] = new Array(blocks.length);
    inZeroHigh[0] = new Set();
    const work = new Set<number>([0]);
    while (work.size > 0) {
      const bi = work.values().next().value!;
      work.delete(bi);
      const cur = new Set(inZeroHigh[bi]!);
      for (const inst of blocks[bi].insts) stepZeroHigh(cur, inst);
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
    for (let bi = 0; bi < blocks.length; bi++) {
      if (inZeroHigh[bi] === undefined) continue;
      const code = blocks[bi].insts;
      const zeroHigh = new Set<Reg8>(inCycle.has(bi) ? inZeroHigh[bi]! : []);
      const provenZeroHigh = new Set<Reg8>(inZeroHigh[bi]!);
      const zeroHighOrder: Reg8[] = [...provenZeroHigh];
      const keep: MirInst[] = [];
      let changed = false;
      for (let ii = 0; ii < code.length; ii++) {
        let inst = code[ii];
        const substForm = zeroHighRegSubst.get(inst);
        if (substForm) {
          const rh = zeroHighOrder.at(-1);
          if (!rh) illegal(substForm);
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
        if (setHigh && elidableZextHighZeros.has(inst) && zeroHigh.has(setHigh)) {
          const eff = describeMirInst(inst);
          const pending = new Set([...eff.writesFlags, ...eff.clobbersFlags]);
          if (flagsDeadFrom(bi, ii + 1, pending)) { changed = true; continue; }
        }
        keep.push(inst);
        stepZeroHigh(zeroHigh, inst);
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
