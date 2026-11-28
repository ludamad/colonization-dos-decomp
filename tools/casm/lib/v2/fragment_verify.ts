import type { FragmentStackInst } from "./fragment.ts";
import { scopedDsInstructions } from "./scoped_ds.ts";
import { failV2 } from "./diagnostics.ts";
import type { FragmentCall, FragmentContract } from "./fragment.ts";
import { typeWidthBytes, type MirBlock, type MirInst, type MirOperand } from "./ir.ts";
import { describeMirInst, lanesOfReg, validateMirEffectiveAddress, ccRequiredFlags,
  isReg8, isReg16, REG16_LOW8, validateTypedIntrinsic, dosServiceVector, validateDeferredCleanupTail,
  type RegLane, type FlagBit } from "./x86_table.ts";

function hasCallAbi(c: FragmentCall, i: MirInst): boolean {
  return JSON.stringify(c.target) === JSON.stringify(i.operands[0]) &&
    JSON.stringify(c.layout) === JSON.stringify(i.callLayout) && c.returnBytes === i.callReturnBytes &&
    !!c.farIndirect === !!i.encoding?.farIndirect;
}

function reject(message: string, inst?: MirInst): never {
  return failV2({ pass: "verify", code: "VERIFY_FRAGMENT", message,
    span: inst?.origin?.span, nodeId: inst?.origin?.nodeId });
}

const binary = new Set(["mov", "add", "sub", "adc", "sbb", "and", "or", "xor", "cmp", "test", "xchg"]);
const unary = new Set(["inc", "dec", "neg", "not"]);
const shifts = new Set(["shl", "shr", "sar", "rol", "ror", "rcl", "rcr"]);
const branches = new Set(["jmp", "jcc", "loop", "loopz", "loopnz", "jcxz"]);
const nullary = new Set(["nop", "cld", "std", "cli", "sti", "clc", "stc", "cmc", "stosb", "stosw", "cbw", "cwd"]);
const writable = (o?: MirOperand) => o?.kind === "reg8" || o?.kind === "reg16" || o?.kind === "mem";
const width = (o?: MirOperand) => o?.kind === "reg8" ? 1 : o?.kind === "reg16" || o?.kind === "sreg" ? 2 : o?.kind === "mem" ? o.width : undefined;

function checkShape(i: MirInst, functionMode = false, segmented = false, ordinaryCopy = false): void {
  const [d, s] = i.operands, n = i.operands.length;
  const segmentTransfer = d?.kind === "sreg" || s?.kind === "sreg";
  if (i.op === "int" || i.dosService !== undefined) {
    const vector=dosServiceVector(i.dosService);
    if (!functionMode || i.op !== "int" || vector === undefined ||
        n!==1 || d?.kind!=="imm" || d.value!==vector || i.encoding!==undefined || i.cc!==undefined)
      reject("invalid verified DOS version or DOS/BIOS service/vector",i);
  } else if (functionMode && i.op === "call") {
    if (n !== 1 || !(d?.kind === "label" || d?.kind === "mem" && d.width === 2 || d?.kind === "reg16" && !["sp","bp"].includes(d.reg) || d?.kind === "far" &&
      Number.isInteger(d.seg) && d.seg >= 0 && d.seg <= 65535 && Number.isInteger(d.off) && d.off >= 0 && d.off <= 65535))
      reject("function fragment requires a word call target", i);
  } else if (functionMode && ["ret", "retf", "leave"].includes(i.op)) {
    if (n !== 0 && !(i.op !== "leave" && n === 1 && d?.kind === "imm" && d.value >= 0 && d.value <= 65534 && d.value % 2 === 0))
      reject("invalid function epilogue operand", i);
  } else if (i.op === "mov" && segmentTransfer) {
    const other = d.kind === "sreg" ? s : d;
    if (n !== 2 || !writable(other) || width(other) !== 2 || d.kind === "sreg" && !["ds", "es"].includes(d.reg))
      reject("invalid segment MOV operands", i);
  } else if (i.op === "push" || i.op === "pop") {
    if (n !== 1 || !(width(d) === 2 && (writable(d) || d.kind === "sreg") ||
        i.op === "push" && d?.kind === "imm") ||
        i.op === "pop" && d.kind === "sreg" && !["ds", "es"].includes(d.reg))
      reject("invalid unary/stack operand", i);
    if (i.op === "push" && d.kind === "imm" &&
        (d.value < -32768 || d.value > 65535 || i.encoding?.immWidth === 1 && (d.value < -128 || d.value > 127)))
      reject("invalid stack immediate", i);
  } else if (i.op === "lea") {
    if (n !== 2 || d?.kind !== "reg16" || s?.kind !== "mem" || s.width !== 2 || s.seg || s.dispLabel || (!functionMode && !s.base))
      reject("invalid LEA operands", i);
  } else if (functionMode && i.op === "imul") {
    const t = i.operands[2];
    if (n === 1) {
      if (!(d?.kind === "reg16" || d?.kind === "reg8" || d?.kind === "mem")) reject("invalid word IMUL operands", i);
    } else if (d?.kind !== "reg16" || !(s?.kind === "reg16" || s?.kind === "mem" && s.width === 2) ||
        !(n === 2 || n === 3 && t?.kind === "imm" && t.value >= -32768 && t.value <= 65535))
      reject("invalid word IMUL operands", i);
  } else if (functionMode && (i.op === "div" || i.op === "idiv" || i.op === "mul")) {
    if (n !== 1 || !(d?.kind === "reg16" || d?.kind === "reg8" || d?.kind === "mem"))
      reject("invalid multiply/divide operand", i);
  } else if (functionMode && i.op === "in") {
    if (n !== 2 || !(d?.kind === "reg8" && d.reg === "al" || d?.kind === "reg16" && d.reg === "ax") ||
        !(s?.kind === "reg16" && s.reg === "dx" || s?.kind === "imm" && s.value >= 0 && s.value <= 255))
      reject("invalid IN operands", i);
  } else if (functionMode && i.op === "out") {
    if (n !== 2 || !(d?.kind === "reg16" && d.reg === "dx" || d?.kind === "imm" && d.value >= 0 && d.value <= 255) ||
        !(s?.kind === "reg8" && s.reg === "al" || s?.kind === "reg16" && s.reg === "ax"))
      reject("invalid OUT operands", i);
  } else if (functionMode && (i.op === "pushf" || i.op === "popf")) {
    if (n !== 0) reject("invalid flags stack operand", i);
  } else if (functionMode && (i.op === "les" || i.op === "lds")) {
    if (n !== 2 || d?.kind !== "reg16" || s?.kind !== "mem" || s.width !== 2)
      reject("invalid far-pointer load operands", i);
  } else if (binary.has(i.op)) {
    if (n !== 2 || !writable(d) || !(writable(s) || s?.kind === "imm") ||
        (d.kind === "mem" && s.kind === "mem") || (width(s) !== undefined && width(d) !== width(s)) ||
        (i.op === "xchg" && !writable(s))) reject("invalid binary operands", i);
  } else if (unary.has(i.op)) {
    if (n !== 1 || !writable(d))
      reject("invalid unary/stack operand", i);
  } else if (shifts.has(i.op)) {
    if (n !== 2 || !writable(d) || !(s?.kind === "imm" || (s?.kind === "reg8" && s.reg === "cl")))
      reject("invalid shift operands", i);
  } else if (branches.has(i.op)) {
    if (n !== 1 || d?.kind !== "label" || (i.op === "jcc" && (!i.cc || !ccRequiredFlags(i.cc))))
      reject("branch requires a direct label and valid condition", i);
  } else if (i.typedIntrinsic === "lodsb" || i.typedIntrinsic === "repne-scasb" ||
      segmented && ["movsb","movsw","lodsb","lodsw"].includes(i.op) ||
      ordinaryCopy && i.encoding?.rep === "rep" && ["movsb", "movsw"].includes(i.op)) {
    if (n !== 0) reject("invalid segmented string operands", i);
  } else if (!nullary.has(i.op) || n !== 0) reject("forbidden fragment opcode " + i.op, i);
  if (i.encoding?.rep && i.typedIntrinsic !== "repne-scasb" &&
      !["stosb", "stosw", ...(segmented ? ["movsb", "movsw", "lodsb", "lodsw"] :
      ordinaryCopy && i.encoding.rep === "rep" ? ["movsb", "movsw"] : [])].includes(i.op)) reject("invalid REP prefix", i);
  if (i.encoding?.farIndirect && !(functionMode && i.op === "call" && d?.kind === "mem" && d.width === 2) || i.encoding?.segOverride) reject("unsupported fragment encoding", i);
  if (i.encoding?.dir === "r" && !(n === 2 && width(d) && width(s) && d.kind.startsWith("reg") && s.kind.startsWith("reg")))
    reject("invalid register direction", i);
  for (const o of i.operands) {
    if (o.kind === "reg8" && !isReg8(o.reg) || o.kind === "reg16" && !isReg16(o.reg))
      reject("invalid register", i);
    if (o.kind === "sreg" && !["ds", "cs", "es", "ss"].includes(o.reg)) reject("invalid segment register", i);
    if (o.kind === "imm" && !Number.isSafeInteger(o.value)) reject("invalid immediate", i);
    if (o.kind === "mem") {
      const error = validateMirEffectiveAddress(o);
      if (error || o.dispLabel || (o.seg && !["ds", "cs", "es", "ss"].includes(o.seg)) ||
          (!o.base && !o.index && o.disp + o.width > 65536))
        reject(error ?? "unsupported fragment memory address", i);
    }
  }
}

interface State {
  defined: Set<string>;
  flags: Set<FlagBit>;
  dfClear: boolean;
  dfSet: boolean;
  dsOriginal: boolean;
  sp: number;
  explicitSp: number;
  stack: string[];
  deferredCleanup: boolean;
}
// Partial words are an ABI property, not initialized scratch storage. A
// word push may carry an undefined high lane only while it is owned by a
// prototyped byte parameter, or after that parameter has consumed the word
// and until a non-reading caller cleanup discards it.
const partialPrefix = "partial:";
const partial = (token: string): boolean => token.startsWith(partialPrefix);
const consumed = (token: string): boolean => token === "consumed" || token === partialPrefix + "consumed";
const copy = (s: State): State => ({ ...s, defined: new Set(s.defined), flags: new Set(s.flags), stack: [...s.stack] });
function intersect<T>(a: Set<T>, b: Set<T>): boolean {
  let changed = false;
  for (const x of a) if (!b.has(x)) { a.delete(x); changed = true; }
  return changed;
}

/** Verify the physical instruction CFG, including each conditional edge independently.
 * Segment selectors are ambient address context, not imported general-register values.
 * DF has its own contract; flagsContract governs all other tracked flags (including IF).
 */
export interface FragmentExplicitEffects {
  /** Source-level explicit effects, identified by emitted instruction identity. */
  explicitStack?: ReadonlySet<MirInst>;
  interruptLocal?: ReadonlySet<MirInst>;
  spMasks?: ReadonlySet<MirInst>;
}

export function verifyFragmentMir(mir: readonly MirBlock[], contract: FragmentContract,
    explicit: FragmentExplicitEffects = {}): void {
  if (contract.stackDelta !== undefined && (!Number.isSafeInteger(contract.stackDelta) ||
      contract.stackDelta % 2 || Math.abs(contract.stackDelta) > 65534)) reject("invalid stack delta contract");
  const functionMode = contract.mode === "func-fragment";
  const entry: State = { defined: new Set(["sp", "cs", "ds", "es", "ss"]), flags: new Set(), dfClear: contract.dfContract === "clear", dfSet:false, dsOriginal: true, sp: 0, explicitSp: 0, stack: [], deferredCleanup:false };
  if (functionMode && contract.returnContract?.framed) entry.defined.add("bp");
  const outputs = new Set<string>(), writes = new Set<string>(), readonly = new Set<string>(), bound = new Set<string>();
  function bind(keys: readonly string[], mode: "in" | "out" | "inout"): void {
    for (const k of keys) {
      if (bound.has(k)) reject("overlapping fragment binding: " + k);
      bound.add(k);
      if (mode !== "out") entry.defined.add(k);
      if (mode !== "in") { outputs.add(k); writes.add(k); }
      else readonly.add(k);
    }
  }
  for (const r of contract.regBindings) {
    if (!(r.width === 1 ? isReg8(r.reg) : r.width === 2 && isReg16(r.reg)) || r.reg === "sp")
      reject("invalid register binding " + r.name);
    bind(lanesOfReg(r.reg), r.mode);
  }
  const rawLanes = new Set(contract.regBindings.filter(b=>contract.rawRegisterImports?.includes(b.name)).flatMap(b=>lanesOfReg(b.reg)));
  if (contract.rawEntryInputs) {
    if(!functionMode||contract.rawEntryInputs.some(l=>!rawLanes.has(l)||!entry.defined.has(l))) reject("invalid raw entry lane contract");
    for(const lane of rawLanes)if(!contract.rawEntryInputs.includes(lane))entry.defined.delete(lane);
  }
  if (contract.rawLiveOut) {
    if (!functionMode || !contract.rawRegisterImports?.length && contract.rawLiveOut.fallthrough.length ||
        contract.rawLiveOut.fallthrough.some(l=>!rawLanes.has(l))) reject("invalid raw live-out contract");
    for (const [edge,lanes] of contract.rawLiveOut.edges??[]) {
      if (!contract.externalLabels?.includes(edge) || lanes.some(l=>!rawLanes.has(l))) reject("invalid raw edge live-out contract");
    }
  }
  for (const r of contract.wideBindings ?? []) {
    if (!isReg16(r.loReg) || !isReg16(r.hiReg) || r.loReg === "sp" || r.hiReg === "sp")
      reject("invalid wide binding " + r.name);
    bind([...lanesOfReg(r.loReg), ...lanesOfReg(r.hiReg)], r.mode);
  }
  const frameKeys = (offset: number, width: number) => Array.from({ length: width }, (_, j) => "frame:" + (offset + j));
  for (const f of contract.frameBindings ?? []) {
    const okWidth = functionMode ? [1, 2, 4].includes(f.width) : [1, 2].includes(f.width);
    if (!Number.isInteger(f.bpOffset) || f.bpOffset < -32768 || f.bpOffset + f.width > 32768 || !okWidth)
      reject("invalid BP frame binding " + f.name);
    bind(frameKeys(f.bpOffset, f.width), f.mode);
    entry.defined.add("bp");
  }
  if (new Set(contract.indexSpillSlots?.map(s => s.name)).size !== (contract.indexSpillSlots?.length ?? 0))
    reject("duplicate index spill slot name");
  for (const slot of contract.indexSpillSlots ?? []) {
    if (!functionMode || !contract.returnContract?.framed || !Number.isInteger(slot.bpOffset) ||
        slot.bpOffset % 2 || slot.bpOffset < -(contract.returnContract.localBytes ?? 0) || slot.bpOffset + 2 > 0)
      reject("invalid index spill slot");
    const keys = frameKeys(slot.bpOffset,2);
    bind(keys,"out");
    // Internal temporary: it must be defined before every read, but
    // early returns and unused paths need not initialize it.
    keys.forEach(k => outputs.delete(k));
  }
  if (functionMode) for (const a of contract.frameArrays ?? []) {
    if (!Number.isSafeInteger(a.count) || a.count <= 0 || ![1,2].includes(a.elemStride) ||
        !Number.isInteger(a.bpOffset) || a.bpOffset < -32768 || a.bpOffset + a.count * a.elemStride > 0)
      reject("invalid frame array " + a.name);
    bind(frameKeys(a.bpOffset, a.count * a.elemStride), "inout");
    entry.defined.add("bp");
  }
  for (const r of contract.scratchRegs ?? []) {
    if (!isReg16(r) || functionMode && (r === "bp" || r === "sp")) reject("invalid scratch register " + r);
    for (const lane of lanesOfReg(r)) writes.add(lane);
  }
  if (contract.rawFrameCache) {
    const c = contract.rawFrameCache;
    if (!functionMode || !contract.scratchRegs?.includes(c.reg) || ![1,4].includes(c.scale) ||
        !contract.frameBindings?.some(b => b.name === c.name && b.width === 2 && b.mode !== "out" && b.type?.kind === "int") ||
        lanesOfReg(c.reg).some(l => bound.has(l)))
      reject("invalid raw frame cache binding");
    lanesOfReg(c.reg).forEach(l => entry.defined.add(l));
  }
  if (contract.frameBindings?.length || functionMode) readonly.add("bp");
  if (functionMode) writes.add("es");
  // Ordinary mixed copies use unchanged DS as the source and ambient ES as
  // the destination. They do not inherit any permissions from the special
  // segmented planners (DS replacement, non-BP SS accesses or LODS).
  const ordinaryCopy = functionMode && !contract.segmentedDomain &&
    contract.dsContract === "direct" && contract.memoryContract === "ordinary";
  if (contract.segmentedDomain) {
    const domain = contract.segmentedDomain;
    if (!functionMode || contract.dsContract !== "unknown" || contract.memoryContract !== "ordinary" ||
        contract.globals?.length || contract.arrays?.length ||
        !["restore","replace"].includes(domain.ds) ||
        domain.ssReadOffset !== undefined && (!Number.isInteger(domain.ssReadOffset) || domain.ssReadOffset < 0 || domain.ssReadOffset > 65534) ||
        domain.ssWriteBase !== undefined && domain.ssWriteBase !== "bx")
      reject("segmented domain requires a function fragment with ordinary memory and explicit DS effects");
    writes.add("ds");
  }
  if (contract.mode === "code-region") {
    writes.add("es");
    if (contract.dsContract === "unknown" && !contract.globals?.length && !contract.arrays?.length) writes.add("ds");
  }

  // A block label denotes its first instruction (or the next block if empty).
  const scopedDs = functionMode && contract.dsContract === "direct" && !contract.segmentedDomain ?
    scopedDsInstructions(mir, reject) : new Set<MirInst>();
  const labels = new Map<string, number>(), external = new Set(contract.externalLabels ?? []);
  const code: MirInst[] = [];
  for (const b of mir) {
    if (!b.label || labels.has(b.label) || external.has(b.label)) reject("duplicate/conflicting label " + b.label);
    labels.set(b.label, code.length);
    code.push(...b.insts);
  }
  // An epilogue is one verified exit, not a fallthrough sequence of
  // arbitrary writes to BP/SP. No control-flow edge may enter its interior.
  const epilogues = new Map<number, number>(), interior = new Set<number>();
  const ret = contract.returnContract;
  if (functionMode) for (let pc = 0; pc < code.length; pc++) {
    const i = code[pc];
    if (i.op !== "ret" && i.op !== "retf") continue;
    if (!contract.allowReturn || !ret || i.op !== ret.kind ||
        (i.operands[0]?.kind === "imm" ? i.operands[0].value : 0) !== ret.stackBytes)
      reject("return violates enclosing function epilogue", i);
    const matchSeq = (expected: [string, string?][]): number | undefined => {
      const start = pc - expected.length;
      if (start < 0) return undefined;
      for (let j = 0; j < expected.length; j++) {
        const [op, r] = expected[j], inst = code[start + j], d = inst.operands[0], t = inst.operands[1];
        if (inst.op !== op || (r ? d?.kind !== "reg16" || d.reg !== r : inst.operands.length !== 0) ||
            (op === "mov" && (t?.kind !== "reg16" || t.reg !== "bp")))
          return undefined;
      }
      return start;
    };
    const basePops: [string, string?][] = [...ret.savedRegs].reverse().map(r => ["pop", r]);
    if (new Set(ret.savedRegs).size !== ret.savedRegs.length || ret.savedRegs.some(r => !["si","di"].includes(r)))
      reject("invalid saved register epilogue", i);
    let start: number | undefined;
    if (!ret.framed) start = matchSeq(basePops);
    else if (ret.frameExit === "reset-sp-pop-bp") start = matchSeq([...basePops, ["mov", "sp"], ["pop", "bp"]]);
    else if (ret.frameExit === "leave") start = matchSeq([...basePops, ["leave"]]);
    else start = matchSeq([...basePops, ["leave"]]) ?? matchSeq([...basePops, ["mov", "sp"], ["pop", "bp"]]);
    if (start === undefined) reject("incorrect function epilogue", i);
    epilogues.set(start, pc);
    for (let j = start+1; j <= pc; j++) interior.add(j);
  }
  for (const target of labels.values()) if (interior.has(target)) reject("branch label enters function epilogue");
  const effects = code.map((i, pc) => {
    checkShape(i, functionMode, !!contract.segmentedDomain, ordinaryCopy);
    const typedError=validateTypedIntrinsic(i, [...labels.values()].includes(pc) ? undefined : code[pc-1]);
    if (typedError) reject(typedError,i);
    const typedString = i.typedIntrinsic === "repne-scasb" || i.typedIntrinsic === "lodsb" ||
      i.typedIntrinsic === "stosb" || i.typedIntrinsic === "stosw";
    if (typedString && (contract.memoryContract !== "ordinary" || contract.dsContract !== "direct"))
      reject("typed string operation requires ordinary memory and direct DS",i);
    const ordinaryString = functionMode && !contract.segmentedDomain &&
      (typedString || ["stosb", "stosw", "movsb", "movsw"].includes(i.op));
    if (ordinaryString && !typedString && (contract.memoryContract !== "ordinary" || i.encoding?.rep !== "rep"))
      reject("mixed string operation requires ordinary memory and REP", i);
    if(i.op==="int" && i.dosService === "get-version") {
      const prior=code[pc-1];
      if(!prior||[...labels.values()].includes(pc)||prior.op!=="mov"||
          prior.operands.length!==2||prior.operands[0]?.kind!=="reg8"||prior.operands[0].reg!=="ah"||
          prior.operands[1]?.kind!=="imm"||prior.operands[1].value!==0x30)
        reject("DOS version service requires same-block AH=0x30 setup",i);
    }
    if ((i.op === "les" || i.op === "lds") && i.operands[1]?.kind === "mem") {
      const pair = i.operands[1];
      if (!pair.base && !pair.index && (pair.disp & 0xffff) > 65532)
        reject("far pointer load requires a complete four-byte pointer slot", i);
    }
    const stackRole=(i as FragmentStackInst).fragmentStackRole;
    const stackOwner=(i as FragmentStackInst).fragmentStackOwner;
    if(stackRole && ["call","argument","staging"].includes(stackRole)&&(!Number.isSafeInteger(stackOwner)||stackOwner!<0))reject("missing fragment stack owner",i);
    if(stackRole && (!functionMode||stackRole==="call"&&i.op!=="call"||stackRole==="argument"&&i.op!=="push"||stackRole==="cleanup"&&i.op!=="pop"||
       (stackRole==="staging"||stackRole.startsWith("save:")||stackRole.startsWith("spill:"))&&i.op!=="push"&&i.op!=="pop"||
       (stackRole.startsWith("save:")||stackRole.startsWith("spill:"))&&(i.operands[0]?.kind!=="reg16"||i.operands[0].reg!==stackRole.split(":")[1])))
      reject("invalid fragment stack role",i);
    const epilogue = epilogues.has(pc) || interior.has(pc);
    const call = functionMode && i.op === "call" ? contract.calls?.find(c => hasCallAbi(c,i)) : undefined;
    if (i.op === "call" && functionMode && !call) reject("undeclared call ABI", i);
    if (i.callDeferredCleanup !== undefined) {
      if (i.callDeferredCleanup !== true || !call || call.layout.cleanup !== "caller" || !call.layout.stackBytes ||
          !ret?.framed || ret.savedRegs.length || stackRole!=="call")
        reject("deferred cleanup requires an owned caller-cleaned stack call in a BP frame without saved registers",i);
      const error=validateDeferredCleanupTail(code,labels,pc+1);
      if(error) reject(error,i);
    }
    if (i.callPushedCs || i.callRegisterBytes || i.callStackArgBytes)
      reject("fragment calls must use the declared fragment ABI", i);
    const bytePush = i.byteArgumentPush;
    const pushOperand = i.operands[0];
    if (bytePush && (!functionMode || i.op !== "push" || stackRole !== "argument" ||
        pushOperand?.kind !== "reg16" || !REG16_LOW8[pushOperand.reg] || i.operands.length !== 1))
      reject("byte argument padding requires an owned word argument push", i);
    const validStackBytes = !call ? true : call.layout.stackBytes % 2 === 0 &&
      (call.layout.stackParameterBytes
        ? call.layout.stackParameterBytes.length === call.layout.stackParamCount &&
          call.layout.stackParameterBytes.every(b => b === 2 || b === 4) &&
          call.layout.stackParameterBytes.reduce((a, b) => a + b, 0) === call.layout.stackBytes
        : call.layout.stackBytes === 2 * call.layout.stackParamCount);
    if (call && (!["near-caller", "near-callee", "far-caller", "far-callee"].includes(call.layout.convention) ||
        call.layout.returnKind !== (call.layout.convention.startsWith("far") ? "far" : "near") ||
        call.layout.cleanup !== (call.layout.convention.endsWith("callee") ? "callee" : "caller") ||
        new Set(call.layout.registers).size !== call.layout.registers.length ||
        call.layout.registers.some(r => !["ax", "bx", "cx", "dx"].includes(r)) || !validStackBytes ||
        call.sameSegmentFar && (call.target.kind !== "label" || call.layout.returnKind !== "far") ||
        !call.sameSegmentFar && (call.target.kind === "far" || !!call.farIndirect) !== (call.layout.returnKind === "far") ||
        call.farIndirect && (call.target.kind !== "mem" || call.target.width !== 2 || !call.target.base && !call.target.index && (call.target.disp & 65535) > 65532) ||
        call.target.kind === "far" && ![call.target.seg, call.target.off].every(n => Number.isInteger(n) && n >= 0 && n <= 0xffff)))
      reject("unsupported call ABI", i);
    const cleanup = functionMode && i.op === "add" && i.operands[0]?.kind === "reg16" && i.operands[0].reg === "sp" &&
      i.operands[1]?.kind === "imm" && i.operands[1].value > 0 && i.operands[1].value % 2 === 0 ? i.operands[1].value : 0;
    const resetFrameCleanup = functionMode && !epilogue && i.op === "mov" &&
      i.operands[0]?.kind === "reg16" && i.operands[0].reg === "sp" &&
      i.operands[1]?.kind === "reg16" && i.operands[1].reg === "bp" &&
      !!ret?.framed && ret.savedRegs.length === 0 && (ret.localBytes ?? 0) === 0 && (ret.spilledArgBytes ?? 0) === 0;
    const e = describeMirInst(i);
    if (!epilogue && e.isTerminator && (!e.branchTarget || !labels.has(e.branchTarget) && !external.has(e.branchTarget)))
      reject("undeclared external jump label " + e.branchTarget, i);
    const stackOp = i.op === "push" || i.op === "pop" || functionMode && (i.op === "pushf" || i.op === "popf");
    const spMask = explicit.spMasks?.has(i) && contract.mode === "code-region" && contract.flagsContract === "dead" &&
      contract.stackDelta === undefined && i.op === "and" && i.operands[0]?.kind === "reg16" &&
      i.operands[0].reg === "sp" && i.operands[1]?.kind === "imm" &&
      i.operands[1].value >= -32768 && i.operands[1].value <= 65535;
    if (!epilogue && !cleanup && !resetFrameCleanup && e.writesRegs.includes("sp") && !spMask && (!stackOp || i.operands[0]?.kind === "reg16" && i.operands[0].reg === "sp"))
      reject("unverifiable explicit SP write", i);
    if (i.op === "mov" && i.operands[0]?.kind === "reg16" && i.operands[0].reg === "bp" &&
        i.operands[1]?.kind === "reg16" && i.operands[1].reg === "sp") reject("forbidden frame prologue", i);
    // Only the *padding* lane of this particular PUSH may be undefined.
    // Neither the register nor the whole stack word gains a definition.
    const padding = bytePush && pushOperand?.kind === "reg16" ? lanesOfReg(pushOperand.reg)[1] : undefined;
    const reads: string[] = e.readsRegs.filter(r => r !== padding);
    if (call) for (const r of call.layout.registers) reads.push(...lanesOfReg(r as "ax"|"bx"|"cx"|"dx"));
    // OR reg,reg is a value-preserving zero test, including for live-ins.
    const sameRegOr = i.op === "or" && (i.operands[0]?.kind === "reg8" || i.operands[0]?.kind === "reg16") &&
      i.operands[1]?.kind === i.operands[0].kind && i.operands[1].reg === i.operands[0].reg;
    const defs: string[] = sameRegOr ? [] : e.writesRegs.filter(r => !((stackOp || spMask || cleanup || resetFrameCleanup) && r === "sp"));
    for (const [j, o] of i.operands.entries()) {
      if (o.kind !== "mem" || (o.seg ?? (o.base === "bp" ? "ss" : "ds")) !== "ss") continue;
      if (contract.mode === "code-region" && !contract.frameBindings?.length && o.seg === "ss" && o.base !== "bp") continue;
      if (o.base !== "bp") {
        const domain = contract.segmentedDomain;
        // Explicitly declared caller-owned non-frame selector and vector storage.
        // The ordinary BP-slot check remains mandatory for every other access.
        if (domain && o.seg === "ss" && o.width === 2 && !o.index && i.op === "mov" &&
            (j === 1 && !o.base && o.disp === domain.ssReadOffset && i.operands[0]?.kind === "sreg" &&
              i.operands[0].reg === "ds" ||
             j === 0 && domain.ssWriteBase !== undefined && o.base === domain.ssWriteBase && o.disp === 0))
          continue;
        reject("SS access must name a caller BP slot", i);
      }
      if (o.index) {
        const arr = functionMode ? contract.frameArrays?.find(a => a.bpOffset === o.disp && o.width === a.elemStride) : undefined;
        if (!arr) reject("SS access must name a caller BP slot", i);
        continue;
      }
      const keys = frameKeys(o.disp, i.op === "lea" ? 1 : i.op === "les" || i.op === "lds" || i.op === "call" && i.encoding?.farIndirect ? 4 : o.width);
      if (keys.some(k => !bound.has(k))) reject("undeclared caller BP slot", i);
      const readsMem = i.op !== "lea" && (j !== 0 || !["mov", "pop"].includes(i.op));
      const writesMem = i.op === "xchg" || j === 0 && e.memory !== "read" && !["push","call"].includes(i.op);
      if (readsMem) reads.push(...keys);
      if (writesMem) defs.push(...keys);
    }
    const irqLocal = explicit.interruptLocal?.has(i);
    if (irqLocal && (!(["or", "and", "xor", "add", "sub", "inc", "dec"].includes(i.op)) ||
        i.operands[0]?.kind !== "mem" || i.operands[0].base || i.operands[0].index ||
        i.operands[0].seg === "ss" || i.operands.length === 2 &&
        (i.operands[1].kind !== "imm" || i.operands[1].value < (i.operands[0].width === 2 ? -128 : 0) ||
          i.operands[1].value >= 2 ** (i.operands[0].width * 8))))
      reject("invalid explicit interrupt-local RMW", i);
    if (e.memory === "read-write" && !stackOp && !call && !irqLocal && contract.memoryContract !== "ordinary")
      reject("memory RMW requires ordinary memory", i);
    for (const d of defs) if (!epilogue && (readonly.has(d) || !writes.has(d)) && !(d === "ds" && scopedDs.has(i)))
      reject(d === "ds" && contract.dsContract === "direct" ? "cannot modify DS under ds-contract=direct" : "write to " + (readonly.has(d) ? "in-only binding (read-only) " : "undeclared register lane or frame slot ") + d, i);
    const changedFlags = [...e.writesFlags, ...e.clobbersFlags];
    if (contract.flagsContract === "preserve" && changedFlags.some(f => f !== "DF"))
      reject("flags modified under preserve contract; operation requires flags-contract=dead", i);
    // POPF restores flags previously saved by PUSHF in the same fragment; under
    // dfContract="preserve", no instruction between PUSHF and POPF can alter DF.
    if (contract.dfContract === "preserve" && changedFlags.includes("DF") && !(functionMode && i.op === "popf"))
      reject("DF modified under preserve contract; requires df-contract=clear or establish-clear", i);
    return { e, reads, defs, spMask, call, cleanup, resetFrameCleanup, ordinaryString, typedString,
      explicitStack: stackOp && contract.mode === "code-region" && explicit.explicitStack?.has(i) };
  });
  let exitSp: number | undefined;
  function exit(s: State, fallthrough: boolean, edge?:string): void {
    if (s.deferredCleanup) reject("deferred cleanup cannot escape without terminal LEAVE");
    if ((contract.segmentedDomain?.ds === "restore" || contract.dsContract === "direct") && !s.dsOriginal) reject("fragment must restore original DS");
    if (fallthrough && contract.allowFallthrough === false) reject("fallthrough is forbidden");
    if (s.sp !== (contract.stackDelta ?? s.explicitSp)) reject("unbalanced SP on fragment exit: " + s.sp);
    if (s.stack.some(partial)) reject("byte argument padding may not escape a fragment");
    if (exitSp !== undefined && exitSp !== s.sp) reject("incompatible SP deltas on fragment exits");
    exitSp = s.sp;
    const requiredRaw = fallthrough ? contract.rawLiveOut?.fallthrough : edge ? contract.rawLiveOut?.edges?.get(edge) : undefined;
    for (const d of outputs) if (!(requiredRaw && rawLanes.has(d as RegLane) && !requiredRaw.includes(d as RegLane)) && !s.defined.has(d)) {
      const binding = contract.regBindings.find(b => lanesOfReg(b.reg).includes(d as RegLane));
      reject("undefined output on fragment exit; out binding must be assigned: " + d + (binding ? `; out binding '${binding.name}' must be assigned` : ""));
    }
    if (contract.dfContract !== "preserve" && !s.dfClear) reject("DF is not definitely clear on fragment exit; requires explicit direction flag clear");
  }

  // Monotone must-analysis: intersection at joins, including loop backedges.
  const states = new Map<number, State>([[0, entry]]), pending = new Set([0]);
  while (pending.size) {
    const pc = pending.values().next().value!;
    pending.delete(pc);
    const s = copy(states.get(pc)!);
    if (pc === code.length) { exit(s, true); continue; }
    const i = code[pc], { e, reads, defs, explicitStack, spMask, call, cleanup, resetFrameCleanup, ordinaryString, typedString } = effects[pc];
    if (epilogues.has(pc)) {
      if ((contract.segmentedDomain?.ds === "restore" || contract.dsContract === "direct") && !s.dsOriginal) reject("fragment must restore original DS", i);
      if (s.deferredCleanup ? i.op !== "leave" || s.sp >= 0 || s.stack.length !== -s.sp / 2 ||
          s.stack.some(t=>!consumed(t)) || !!contract.stackDelta :
          s.sp !== 0 || s.stack.length || contract.stackDelta && contract.stackDelta !== 0)
        reject("unbalanced SP before function return", i);
      if (ret?.framed && !s.defined.has("bp")) reject("undefined BP at function return", i);
      const w = ret?.returnBytes;
      const required = w === 4 ? lanesOfReg("ax").concat(lanesOfReg("dx")) : w === 2 ? lanesOfReg("ax") : w === 1 ? lanesOfReg("al") : [];
      if (required.some(r => !s.defined.has(r))) reject("undefined function return value", i);
      if (contract.dfContract !== "preserve" && !s.dfClear) reject("DF is not definitely clear on return", i);
      continue;
    }
    if (interior.has(pc)) reject("control flow enters function epilogue", i);
    // Stack words below the caller's BP frame can be read through explicit
    // SS effective addresses (or exposed by LEA). Check the physical BP
    // displacement, including two-word LES/LDS and far call slots, not
    // merely the operand width.
    if (s.stack.some(partial) && ordinaryString)
      reject("unverifiable string access while byte argument padding is live", i);
    if (s.stack.some(partial)) for (const o of i.operands) {
      if (o.kind !== "mem" || (o.seg ?? (o.base === "bp" ? "ss" : "ds")) !== "ss") continue;
      if (o.base !== "bp" || o.index || !ret?.framed || ret.localBytes === undefined ||
          !Number.isSafeInteger(ret.localBytes) || ret.localBytes < 0 ||
          !Number.isSafeInteger(ret.spilledArgBytes ?? 0) || (ret.spilledArgBytes ?? 0) < 0)
        reject("unverifiable SS access while byte argument padding is live", i);
      const bottom = -ret.localBytes - (ret.spilledArgBytes ?? 0) - 2 * ret.savedRegs.length;
      const bytes = i.op === "lea" ? 1 : i.op === "les" || i.op === "lds" || i.op === "call" && i.encoding?.farIndirect ? 4 : o.width;
      for (const [j, token] of s.stack.entries()) {
        if (!partial(token)) continue;
        const off = bottom - 2 * (j + 1);
        // Effective offsets are 16-bit, even when BP and the current SP
        // delta straddle zero. Compare both physical bytes modulo 64 KiB.
        for (let k = 0; k < bytes; k++)
          if (((o.disp + k - off) & 65535) < 2)
            reject("access aliases byte argument padding", i);
      }
    }
    for (const r of reads) if (!s.defined.has(r)) reject("read before assignment: undefined register lane or frame byte " + r, i);
    for (const f of e.readsFlags) if (f === "DF" ? !(s.dfClear || typedString && s.dfSet) : !s.flags.has(f))
      reject("read of undefined flag " + f + (f === "DF" ? "; requires a definitely clear direction flag" : ""), i);
    if (typeof e.stackDelta !== "number" && !cleanup && !resetFrameCleanup) reject("unknown SP delta", i);
    if (spMask) {
      if (s.sp !== s.explicitSp) reject("SP mask with outstanding implicit stack effects", i);
      s.sp = s.explicitSp = 0;
    }
    if (functionMode) {
      const role = (i as FragmentStackInst).fragmentStackRole;
      const owner=(i as FragmentStackInst).fragmentStackOwner;
      const roleToken=role&&owner!==undefined?`${role}@${owner}`:role;
      if (i.op === "push") {
        const dest = i.operands[0];
        s.stack.push(i.byteArgumentPush ? partialPrefix + roleToken : roleToken ?? (dest?.kind === "sreg" && dest.reg === "cs" ? "cs" :
          (contract.segmentedDomain?.ds === "restore" || scopedDs.has(i)) && dest?.kind === "sreg" && dest.reg === "ds" && s.dsOriginal ? "original-ds" : "word"));
      }
      if (i.op === "pop") {
        const token = s.stack.pop();
        if (token && partial(token)) reject("byte argument padding cannot be popped as a word", i);
        if (role ? (role === "cleanup" ? token !== "consumed" : token !== roleToken ||
            (role.startsWith("save:")||role.startsWith("spill:")) && (i.operands[0]?.kind!=="reg16"||i.operands[0].reg!==role.split(":")[1])) :
            token !== "word" && token !== "consumed" && !(token === "original-ds" && i.operands[0]?.kind === "sreg" && i.operands[0].reg === "ds"))
          reject("invalid function fragment pop", i);
        if (i.operands[0]?.kind === "sreg" && i.operands[0].reg === "ds") s.dsOriginal = token === "original-ds";
      }
      if (i.op !== "pop" && defs.includes("ds")) s.dsOriginal = false;
      if (i.op === "pushf") s.stack.push(s.dfClear ? "flags-clear" : s.dfSet ? "flags-set" : "flags");
      if (i.op === "popf") {
        const saved = s.stack.pop();
        if (saved !== "flags" && saved !== "flags-clear" && saved !== "flags-set") reject("invalid function fragment popf", i);
        // Restoring a flag word restores its prior DF fact as well. A CLD
        // after PUSHF cannot establish forward-copy safety after POPF.
        s.dfClear = saved === "flags-clear";
        s.dfSet = saved === "flags-set";
      }
      if (call) {
        if (call.sameSegmentFar && s.stack.pop() !== "cs") reject("far near-call requires pushed CS", i);
        const wordCount = call.layout.stackBytes / 2;
        const argumentWords = s.stack.slice(s.stack.length - wordCount);
        if (s.stack.length < wordCount || argumentWords.some(x => role === "call" ?
            x !== `argument@${owner}` && x !== partialPrefix + `argument@${owner}` : x !== "word" && x !== "argument"))
          reject("missing call stack arguments", i);
        if(i.callDeferredCleanup) {
          if(s.deferredCleanup || s.stack.length !== wordCount || s.sp + (call.sameSegmentFar ? 2 : 0) !== -2*wordCount)
            reject("deferred cleanup cannot discard unrelated stack words",i);
          s.deferredCleanup=true;
        }
        if (argumentWords.some(partial)) {
          // The stack ledger is in push order; the callee's parameters start
          // at the top. A four-byte parameter occupies two full word slots.
          // Resolve from declared types, never from a selector assertion.
          // More than one declaration can match an address and physical
          // frame. Every matching prototype must agree that this is a byte.
          const matchingCalls = contract.calls!.filter(c => hasCallAbi(c,i));
          const byteSlots = new Set<number>();
          let index = wordCount;
          for (let j = 0; j < call.layout.stackParamCount; j++) {
            const physical = call.layout.stackParameterBytes?.[j] ?? 2;
            index -= physical / 2;
            const p = j + call.layout.registers.length;
            if (physical === 2 && matchingCalls.every(c => !c.unprototyped &&
                c.paramTypes?.length === call.layout.stackParamCount + call.layout.registers.length &&
                c.paramTypes[p] !== undefined && typeWidthBytes(c.paramTypes[p]) === 1)) byteSlots.add(index);
          }
          if (argumentWords.some((x,j) => partial(x) && !byteSlots.has(j)))
            reject("byte argument padding cannot supply a word or unprototyped parameter", i);
        }
        if(role==="call")for(const r of (i as FragmentStackInst).fragmentPreserves??[])
          if(!s.stack.slice(0,s.stack.length-wordCount).includes(`save:${r}@${owner}`))reject("missing required call preservation: "+r,i);
        if (call.layout.cleanup === "callee") s.stack.splice(s.stack.length - wordCount, wordCount);
        else if(wordCount) s.stack.splice(s.stack.length-wordCount,wordCount,
          ...argumentWords.map(x => partial(x) ? partialPrefix + "consumed" : "consumed"));
        if (call.sameSegmentFar) s.sp += 2;
      }
      if (cleanup) {
        if (s.stack.length < cleanup / 2 || s.stack.slice(-cleanup / 2).some(x => x !== "word" && !consumed(x)))
          reject("invalid caller stack cleanup", i);
        s.stack.splice(s.stack.length - cleanup / 2, cleanup / 2);
        s.sp += cleanup;
      }
      if (resetFrameCleanup) {
        if (s.sp >= 0 || s.stack.length !== -s.sp / 2 || s.stack.some(x => x !== "word" && !consumed(x)))
          reject("invalid caller stack cleanup", i);
        s.stack.length = 0;
        s.sp = 0;
      }
    }
    s.sp += (cleanup || resetFrameCleanup) ? 0 : e.stackDelta as number;
    if (explicitStack) s.explicitSp += e.stackDelta as number;
    if (s.sp > Math.max(s.explicitSp, contract.stackDelta ?? 0, 0) || Math.abs(s.sp) > 65534)
      reject("invalid SP delta " + s.sp, i);
    if (call) {
      for (const d of defs) s.defined.delete(d);
      const w = call.returnBytes;
      for (const d of w === 4 ? [...lanesOfReg("ax"), ...lanesOfReg("dx")] : w === 2 ? lanesOfReg("ax") : w === 1 ? lanesOfReg("al") : [])
        s.defined.add(d);
      // The verifier does not allow using clobbered ES until established.
    } else if(i.op==="int"&&dosServiceVector(i.dosService)!==undefined) {
      for(const d of defs)s.defined.delete(d);
      for(const d of lanesOfReg("ax"))s.defined.add(d);
    } else for (const d of defs) s.defined.add(d);
    for (const f of e.clobbersFlags) s.flags.delete(f);
    // A zero-count rotate preserves CF rather than defining it. CL may
    // contain zero, and immediate counts may reduce to zero for the width.
    const count = i.operands[1];
    const rotate = ["rol", "ror", "rcl", "rcr"].includes(i.op);
    const rotateBits = (width(i.operands[0]) ?? 2) * 8 + (i.op === "rcl" || i.op === "rcr" ? 1 : 0);
    const mayPreserveCarry = rotate && (count?.kind !== "imm" || (count.value & 31) % rotateBits === 0);
    for (const f of e.writesFlags) if (f !== "CF" || !mayPreserveCarry) s.flags.add(f);
    if (i.op === "cld") { s.dfClear = true; s.dfSet = false; }
    if (i.op === "std") { s.dfClear = false; s.dfSet = true; }
    const next: number[] = [];
    if (e.branchTarget !== undefined) {
      const target = labels.get(e.branchTarget);
      if (target === undefined) exit(s, false,e.branchTarget);
      else next.push(target);
    }
    if (i.op !== "jmp") next.push(pc + 1);
    for (const n of next) {
      const old = states.get(n);
      if (!old) { states.set(n, copy(s)); pending.add(n); continue; }
      if (old.sp !== s.sp || old.explicitSp !== s.explicitSp || old.stack.length !== s.stack.length ||
          old.deferredCleanup !== s.deferredCleanup)
        reject("incompatible SP deltas at control-flow join", i);
      let stackChanged = false;
      for (const [j, token] of s.stack.entries()) {
        if (old.stack[j] === token) continue;
        // The same saved-flags slot can contain different DF values on
        // incoming paths. Its restore is definitely clear only if all
        // predecessors saved a clear DF.
        const flagWords = ["flags","flags-clear","flags-set"];
        if (flagWords.includes(old.stack[j]) && flagWords.includes(token) && old.stack[j]!=="flags") {
          old.stack[j] = "flags"; stackChanged = true; continue;
        }
        if (old.stack[j] === "flags" && flagWords.includes(token)) continue;
        // A shared call can have a fully defined argument on one branch
        // and a partial argument on the other. Preserve the more restrictive
        // state, but never join different owners or role kinds.
        if (partial(token) && old.stack[j] === token.slice(partialPrefix.length)) {
          old.stack[j] = token; stackChanged = true;
        } else if (!(partial(old.stack[j]) && token === old.stack[j].slice(partialPrefix.length)))
          reject("incompatible SP deltas at control-flow join", i);
      }
      const a = intersect(old.defined, s.defined), b = intersect(old.flags, s.flags);
      const c = old.dfClear && !s.dfClear;
      if (c) old.dfClear = false;
      const set = old.dfSet && !s.dfSet;
      if (set) old.dfSet = false;
      const d = old.dsOriginal && !s.dsOriginal;
      if (d) old.dsOriginal = false;
      if (a || b || c || set || d || stackChanged) pending.add(n);
    }
  }
}
