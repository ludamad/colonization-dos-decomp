// Independent MIR verification. Instruction effects come from x86_table,
// not from selector annotations or allocation decisions.
import { scopedDsInstructions } from "./scoped_ds.ts";
import { V2CompileError } from "./diagnostics.ts";
import { typeWidthBytes, type MirFunction, type MirInst, type MirOperand } from "./ir.ts";
import { frameContract, type Reg16 } from "../segmented-ir.ts";
import {
  ccRequiredFlags, describeMirInst, lanesOfReg, validateMirEffectiveAddress, REG16_LOW8,
  validateTypedIntrinsic, dosServiceVector, validateDeferredCleanupTail,
  type FlagBit, type MirInstEffects, type RegLane,
} from "./x86_table.ts";

function fail(code: string, message: string, inst?: MirInst): never {
  throw new V2CompileError({
    pass: "verify", code, message,
    ...(inst?.origin ? { nodeId: inst.origin.nodeId, span: inst.origin.span } : {}),
  });
}

const binaryOps = new Set(["mov", "add", "sub", "adc", "sbb", "and", "or", "xor", "cmp", "test", "xchg"]);
const dirROps = new Set(["mov", "add", "or", "adc", "sbb", "and", "sub", "xor", "cmp"]);
const shiftRotateOps = new Set(["shl", "shr", "sar", "rol", "ror", "rcl", "rcr"]);
const writableDstOps = new Set([
  "mov", "add", "sub", "adc", "sbb", "and", "or", "xor", "xchg",
  "inc", "dec", "neg", "not", "shl", "shr", "sar", "rol", "ror", "rcl", "rcr", "pop",
]);

function isGeneralRegister(op: MirOperand | undefined): boolean {
  return op?.kind === "reg16" || op?.kind === "reg8";
}

function width(op: MirOperand | undefined): number | undefined {
  if (op?.kind === "reg8") return 1;
  if (op?.kind === "reg16" || op?.kind === "sreg") return 2;
  if (op?.kind === "mem") return op.width;
  // Immediate encoding width need not equal the operand width.
  return undefined;
}

function verifyOperands(inst: MirInst): void {
  const [d, s] = inst.operands;
  if (inst.op === "mov" && (d?.kind === "sreg" || s?.kind === "sreg")) {
    const segment = d.kind === "sreg" ? d : s;
    const other = d.kind === "sreg" ? s : d;
    if (inst.operands.length !== 2 || segment?.kind !== "sreg" ||
        !["ds", "es", "ss", "cs"].includes(segment.reg) ||
        d.kind === "sreg" && !["ds", "es"].includes(d.reg) ||
        !(other?.kind === "reg16" || other?.kind === "mem" && other.width === 2))
      fail("VERIFY_INVALID_ENCODING", "invalid segment MOV operands", inst);
  }
  if (inst.op === "int" || inst.dosService !== undefined) {
    const vector = dosServiceVector(inst.dosService);
    if (inst.op !== "int" || vector === undefined || inst.operands.length !== 1 ||
        d?.kind !== "imm" || d.value !== vector || inst.encoding !== undefined || inst.cc !== undefined)
      fail("VERIFY_INVALID_ENCODING", "INT requires a verified DOS/BIOS service and matching vector", inst);
  }
  for (const operand of inst.operands) {
    if (operand.kind === "mem") {
      const error = validateMirEffectiveAddress(operand);
      if (error !== undefined) fail("VERIFY_INVALID_EA", error, inst);
    }
  }
  if ((inst.op === "lea" || inst.op === "les" || inst.op === "lds") &&
      (inst.operands.length !== 2 || d?.kind !== "reg16" || s?.kind !== "mem")) {
    fail("VERIFY_INVALID_EA", `${inst.op} requires a word register and a memory address`, inst);
  }
  if (inst.op === "enter") {
    if (inst.operands.length !== 2 || d?.kind !== "imm" || s?.kind !== "imm" ||
        !Number.isInteger(d.value) || d.value < 0 || d.value > 0x7fff || s.value !== 0) {
      fail("VERIFY_INVALID_ENCODING", "enter requires non-negative frame size <= 32767 and nesting level 0", inst);
    }
  }
  if (inst.encoding?.segOverride && inst.operands.some(o => o.kind === "mem" && o.seg !== undefined)) {
    fail("VERIFY_INVALID_ENCODING", "duplicate segment override on memory operand", inst);
  }
  if (writableDstOps.has(inst.op) && d?.kind === "imm") {
    fail("VERIFY_OPERAND_WIDTH", `${inst.op} cannot write an immediate`, inst);
  }
  if (binaryOps.has(inst.op)) {
    if (inst.operands.length !== 2) {
      fail("VERIFY_INVALID_ENCODING", `${inst.op} requires 2 operands`, inst);
    }
    if (inst.op !== "mov" && (d?.kind === "sreg" || s?.kind === "sreg")) {
      fail("VERIFY_INVALID_ENCODING", `${inst.op} does not accept segment registers`, inst);
    }
    if ((inst.op === "cmp" || inst.op === "test") && d?.kind === "imm") {
      fail("VERIFY_INVALID_ENCODING", `${inst.op} destination cannot be an immediate`, inst);
    }
    if (inst.op === "xchg" && (d?.kind === "imm" || s?.kind === "imm")) {
      fail("VERIFY_INVALID_ENCODING", "xchg does not accept immediate operands", inst);
    }
    if ((inst.op === "add" || inst.op === "sub") && d?.kind === "reg16" && d.reg === "sp" && s?.kind === "imm") {
      if (!Number.isInteger(s.value) || s.value < 0 || s.value > 0x7fff) {
        fail("VERIFY_STACK_IMBALANCE", `invalid SP immediate delta ${s.value}`, inst);
      }
    }
    if (d?.kind === "mem" && s?.kind === "mem") {
      fail("VERIFY_INVALID_EA", `${inst.op} cannot have two memory operands`, inst);
    }
    const dw = width(d), sw = width(s);
    if (dw !== undefined && sw !== undefined && dw !== sw) {
      fail("VERIFY_OPERAND_WIDTH", `${inst.op} operands have different widths`, inst);
    }
  }
  if ((inst.op === "mul" || inst.op === "div" || inst.op === "idiv") &&
      (inst.operands.length !== 1 || !(d?.kind === "reg8" || d?.kind === "reg16" || d?.kind === "mem"))) {
    fail("VERIFY_INVALID_ENCODING", `${inst.op} requires a single register or memory operand`, inst);
  }
  if (inst.op === "imul") {
    const ok1 = inst.operands.length === 1 && (d?.kind === "reg8" || d?.kind === "reg16" || d?.kind === "mem");
    const ok2 = inst.operands.length === 2 && d?.kind === "reg16" && (s?.kind === "reg16" || (s?.kind === "mem" && s.width === 2));
    const t = inst.operands[2];
    const ok3 = inst.operands.length === 3 && d?.kind === "reg16" && (s?.kind === "reg16" || (s?.kind === "mem" && s.width === 2)) && t?.kind === "imm";
    if (!ok1 && !ok2 && !ok3) {
      fail("VERIFY_INVALID_ENCODING", "invalid imul operands", inst);
    }
  }
  if (shiftRotateOps.has(inst.op)) {
    if (inst.operands.length !== 2 || !(d?.kind === "reg8" || d?.kind === "reg16" || d?.kind === "mem") ||
        !(s?.kind === "imm" || (s?.kind === "reg8" && s.reg === "cl"))) {
      fail("VERIFY_INVALID_ENCODING", `${inst.op} requires reg/mem target and imm or cl count`, inst);
    }
  }
  if ((inst.op === "push" || inst.op === "pop") && width(d) === 1) {
    fail("VERIFY_OPERAND_WIDTH", `${inst.op} requires a word operand`, inst);
  }
  if (inst.op === "pop" && d?.kind === "sreg" && (d.reg === "cs" || d.reg === "ss")) {
    fail("VERIFY_INVALID_ENCODING", `pop ${d.reg} is illegal`, inst);
  }
  if (inst.op === "push" && d?.kind === "imm" && (inst.encoding?.immWidth === 1 || d.width === 1) &&
      (!Number.isInteger(d.value) || d.value < -128 || d.value > 127)) {
    fail("VERIFY_INVALID_ENCODING", "byte push immediate requires a signed 8-bit value", inst);
  }
  if (inst.byteArgumentPush && (inst.op !== "push" || d?.kind !== "reg16" ||
      !REG16_LOW8[d.reg] || inst.operands.length !== 1))
    fail("VERIFY_INVALID_ENCODING", "byte argument padding requires a word register push", inst);
  if (inst.byteCopyParent && (inst.op !== "mov" || inst.operands.length !== 2 ||
      d?.kind !== "reg16" || s?.kind !== "reg16" || !REG16_LOW8[d.reg] || !REG16_LOW8[s.reg]))
    fail("VERIFY_INVALID_ENCODING", "byte parent copy requires two byte-addressable word registers", inst);
  if (inst.byteIncParent && (inst.op !== "inc" || d?.kind !== "reg16" ||
      !REG16_LOW8[d.reg] || inst.operands.length !== 1))
    fail("VERIFY_INVALID_ENCODING", "byte parent increment requires an increment of a byte-addressable word register", inst);
  if ((inst.callPushedCs || inst.callRegisterBytes || inst.callStackArgBytes || inst.callDeferredCleanup !== undefined) && (inst.op !== "call" || !inst.callLayout))
    fail("VERIFY_INVALID_ENCODING", "call transfer metadata requires a declared call ABI", inst);
  if (inst.callDeferredCleanup !== undefined && (inst.callDeferredCleanup !== true ||
      inst.callLayout?.cleanup !== "caller" || !inst.callLayout.stackBytes))
    fail("VERIFY_INVALID_ENCODING", "deferred cleanup requires a caller-cleaned stack call", inst);
  if (inst.op === "call" && (d?.kind === "mem" || d?.kind === "reg16") && !inst.callLayout)
    fail("VERIFY_INVALID_ENCODING","indirect call requires a declared ABI",inst);
  if (inst.encoding?.farIndirect && (d?.kind !== "mem" || d.width !== 2 ||
      !(inst.op === "jmp" || inst.op === "call" && inst.callLayout)))
    fail("VERIFY_INVALID_ENCODING","far indirect call requires a declared ABI and word-pair memory target",inst);
  if (inst.op === "call" && inst.callLayout) {
    const l = inst.callLayout;
    const widths = inst.callRegisterBytes ?? l.registers.map(() => 2);
    if (!Number.isSafeInteger(l.stackParamCount) || l.stackParamCount < 0 || l.stackParamCount > 32764)
      fail("VERIFY_INVALID_ENCODING", "invalid direct call arity", inst);
    const stackWidths = l.stackParameterBytes ?? Array.from({length: l.stackParamCount}, () => 2);
    if (inst.operands.length !== 1 || (d?.kind !== "label" && d?.kind !== "far" && !(d?.kind === "mem" && d.width === 2) && d?.kind !== "reg16") ||
        l.returnKind !== (l.convention.startsWith("far") ? "far" : "near") ||
        l.cleanup !== (l.convention.endsWith("callee") ? "callee" : "caller") ||
        !["near-caller", "near-callee", "far-caller", "far-callee"].includes(l.convention) ||
        (d.kind === "far" || inst.callPushedCs === true || inst.encoding?.farIndirect === true) !== (l.returnKind === "far") ||
        (inst.callPushedCs && d.kind !== "label") ||
        (d.kind === "reg16" && ["sp","bp"].includes(d.reg)) ||
        (d.kind === "mem" && (d.dispLabel || inst.encoding?.farIndirect && !d.base && !d.index && (d.disp & 65535) > 65532)) ||
        d.kind === "far" && (![d.seg, d.off].every(n => Number.isInteger(n) && n >= 0 && n <= 0xffff)) ||
        stackWidths.length !== l.stackParamCount || [...stackWidths].some(w => w !== 2 && w !== 4) ||
        stackWidths.reduce<number>((a, b) => a + b, 0) !== l.stackBytes ||
        inst.callStackArgBytes !== undefined && (inst.callStackArgBytes.length !== l.stackParamCount ||
          [...inst.callStackArgBytes].some((w,i) => (![1,2,4].includes(w) ||
            (w === 4 ? 4 : 2) !== stackWidths[i]))) ||
        new Set(l.registers).size !== l.registers.length ||
        l.registers.some(r => !["ax", "bx", "cx", "dx"].includes(r)) ||
        widths.length !== l.registers.length || [...widths].some(w => w !== 1 && w !== 2))
      fail("VERIFY_INVALID_ENCODING", "invalid direct call ABI", inst);
  }
  if (inst.op === "jcc" &&
      (!inst.cc || !ccRequiredFlags(inst.cc) || d?.kind !== "label" || inst.operands.length !== 1)) {
    fail("VERIFY_INVALID_ENCODING", "jcc requires a valid condition and label", inst);
  }
  if ((inst.op === "loop" || inst.op === "loopz" || inst.op === "loopnz" || inst.op === "jcxz") &&
      (d?.kind !== "label" || inst.operands.length !== 1)) {
    fail("VERIFY_INVALID_ENCODING", `${inst.op} requires a label`, inst);
  }
  if (inst.op === "jmp" && (inst.operands.length !== 1 ||
      (d?.kind !== "label" && d?.kind !== "mem" && d?.kind !== "reg16" && d?.kind !== "far"))) {
    fail("VERIFY_INVALID_ENCODING", "jmp requires a label, far address, word register, or memory operand", inst);
  }
  if (inst.encoding?.dir === "r" &&
      (!dirROps.has(inst.op) || inst.operands.length !== 2 || !isGeneralRegister(d) || !isGeneralRegister(s))) {
    fail("VERIFY_INVALID_ENCODING", "direction r requires two general registers on a directional ALU/MOV op", inst);
  }
  if (inst.encoding?.immWidth === 1 && !inst.operands.some(
    operand => operand.kind === "imm" && Number.isInteger(operand.value) &&
      operand.value >= -128 && operand.value <= 127,
  )) {
    fail("VERIFY_INVALID_ENCODING", "byte immediate requires a signed 8-bit value", inst);
  }
}

function verifyReturnEncoding(mir: MirFunction, inst: MirInst): void {
  const layout = mir.callLayout;
  const expectedOp = layout.returnKind === "far" ? "retf" : "ret";
  const expectedBytes = layout.cleanup === "callee" ? layout.stackBytes : 0;
  const [operand] = inst.operands;
  if (inst.op !== expectedOp || inst.operands.length > 1 ||
      (operand === undefined ? expectedBytes !== 0 :
        operand.kind !== "imm" || operand.value !== expectedBytes)) {
    fail("VERIFY_ABI_RETURN", `expected ${expectedOp}${expectedBytes ? " " + expectedBytes : ""}`, inst);
  }
}

interface CheckedInst {
  inst: MirInst;
  eff: MirInstEffects;
}

interface CheckedBlock {
  label: string;
  insts: CheckedInst[];
  successors: number[];
}

function buildCfg(mir: MirFunction): CheckedBlock[] {
  if (mir.blocks.length === 0) fail("VERIFY_EMPTY_FUNCTION", "function has no blocks");
  const scopedDs = scopedDsInstructions(mir.blocks, (message, inst) => fail("VERIFY_INVALID_ENCODING", message, inst));
  const labels = new Map<string, number>();
  const linear = mir.blocks.flatMap(b=>b.insts);
  const linearLabels = new Map<string,number>();
  let linearOffset = 0;
  for (const [index, block] of mir.blocks.entries()) {
    if (!block.label || labels.has(block.label)) {
      fail("VERIFY_DUPLICATE_LABEL", `empty or duplicate block label '${block.label}'`);
    }
    labels.set(block.label, index);
    linearLabels.set(block.label,linearOffset);
    linearOffset += block.insts.length;
  }
  const tableLabels = new Set<string>();
  for (const table of mir.dataTables ?? []) {
    if (!table.label || labels.has(table.label) || tableLabels.has(table.label))
      fail("VERIFY_DUPLICATE_LABEL", `invalid or duplicate jump table label '${table.label}'`);
    if (!table.targetLabels.length || table.targetLabels.length > 0x8000)
      fail("VERIFY_INVALID_ENCODING", "jump table must have a nonempty word-offset extent");
    for (const target of table.targetLabels)
      if (!labels.has(target)) fail("VERIFY_UNKNOWN_LABEL", `unknown jump table target '${target}'`);
    tableLabels.add(table.label);
  }
  let trailingPadding = false;
  const cfg = mir.blocks.map((block, index) => {
    const insts: CheckedInst[] = [];
    const successors: number[] = [];
    let terminator: MirInst | undefined;
    for (const inst of block.insts) {
      // Alignment bytes after a return are unreachable and do not create
      // a fallthrough edge or participate in stack/register dataflow.
      if ((terminator?.op === "ret" || terminator?.op === "retf") &&
          inst.op === "nop" && inst.operands.length === 0) continue;
      if (terminator && !(terminator.op === "jcc" && inst.op === "jmp")) {
        fail("VERIFY_TERMINATOR_PLACEMENT", `instruction after terminator in '${block.label}'`, inst);
      }
      verifyOperands(inst);
      const typedError = validateTypedIntrinsic(inst, insts.at(-1)?.inst);
      if (typedError) fail("VERIFY_INVALID_ENCODING", typedError, inst);
      if (inst.callDeferredCleanup) {
        const error=validateDeferredCleanupTail(linear,linearLabels,linearLabels.get(block.label)!+insts.length+1);
        if (error) fail("VERIFY_STACK_IMBALANCE",error,inst);
      }
      if (inst.op === "int" && inst.dosService === "get-version") {
        // This single service has an immediate register protocol. Require
        // the same-block adjacent setter to make it independent of any
        // predecessor AX state or untrusted selector metadata.
        const setup = insts.at(-1)?.inst;
        const [d,s] = setup?.operands ?? [];
        if (setup?.op !== "mov" || setup.operands.length !== 2 || setup.encoding !== undefined ||
            d?.kind !== "reg8" || d.reg !== "ah" || s?.kind !== "imm" || s.value !== 0x30)
          fail("VERIFY_INVALID_ENCODING", "DOS version service requires immediate AH=30h setup",inst);
      }
      if (inst.op === "int" && (inst.dosService === "alloc-paragraphs" || inst.dosService === "free-block")) {
        const expectedAh = inst.dosService === "alloc-paragraphs" ? 0x48 : 0x49;
        const setup = insts.at(-1)?.inst;
        const [d, s] = setup?.operands ?? [];
        if (setup?.op !== "mov" || setup.operands.length !== 2 || setup.encoding !== undefined ||
            d?.kind !== "reg8" || d.reg !== "ah" || s?.kind !== "imm" || s.value !== expectedAh)
          fail("VERIFY_INVALID_ENCODING", `DOS ${inst.dosService} service requires immediate AH=0x${expectedAh.toString(16)} setup`, inst);
      }
      if (inst.op === "int" && inst.dosService === "resize-block") {
        let foundAh = false;
        for (let k = insts.length - 1; k >= Math.max(0, insts.length - 3); k--) {
          const prev = insts[k];
          const [d, s] = prev.inst.operands;
          if (prev.inst.op === "mov" && prev.inst.operands.length === 2 && prev.inst.encoding === undefined &&
              d?.kind === "reg8" && d.reg === "ah" && s?.kind === "imm" && s.value === 0x4a) {
            foundAh = true;
            break;
          }
          if (prev.eff.writesRegs.includes("ah")) break;
        }
        if (!foundAh) fail("VERIFY_INVALID_ENCODING", "DOS resize-block service requires same-block AH=0x4a setup", inst);
      }
      if (inst.op === "int" && inst.dosService === "query-max-paragraphs") {
        const prev1 = insts.at(-1)?.inst, prev2 = insts.at(-2)?.inst;
        const isAh48 = (m?: MirInst) => m?.op === "mov" && m.operands.length === 2 && m.encoding === undefined &&
          m.operands[0]?.kind === "reg8" && m.operands[0].reg === "ah" && m.operands[1]?.kind === "imm" && m.operands[1].value === 0x48;
        const isBxMax = (m?: MirInst) => m?.op === "mov" && m.operands.length === 2 && m.encoding === undefined &&
          m.operands[0]?.kind === "reg16" && m.operands[0].reg === "bx" && m.operands[1]?.kind === "imm" &&
          ((m.operands[1].value & 0xffff) === 0xffff);
        if (!((isAh48(prev2) && isBxMax(prev1)) || (isBxMax(prev2) && isAh48(prev1))))
          fail("VERIFY_INVALID_ENCODING", "DOS query-max-paragraphs service requires immediate AH=0x48 and BX=0xFFFF setup", inst);
      }
      if (inst.op === "call" && inst.callPushedCs) {
        const previous = insts.at(-1)?.inst;
        if (previous?.op !== "push" || previous.operands[0]?.kind !== "sreg" || previous.operands[0].reg !== "cs")
          fail("VERIFY_STACK_IMBALANCE", "far near-call requires immediately pushed CS", inst);
      }
      const eff = describeMirInst(inst);
      if (eff.writesRegs.includes("ds") && !scopedDs.has(inst))
        fail("VERIFY_INVALID_ENCODING", "DS changes require a verified LDS scope", inst);
      if ((inst.op === "les" || inst.op === "lds") && inst.operands[1]?.kind === "mem") {
        const pair = inst.operands[1];
        if (pair.width !== 2 || (!pair.base && !pair.index && (pair.disp & 0xffff) > 65532))
          fail("VERIFY_INVALID_EA", "far pointer load requires a complete four-byte pointer slot", inst);
      }
      insts.push({ inst, eff });
      if (eff.isTerminator) {
        terminator = inst;
        const operand = inst.operands[0];
        const table = inst.op === "jmp" && operand?.kind === "mem" && operand.dispLabel !== undefined
          ? mir.dataTables?.find(t => t.label === operand.dispLabel) : undefined;
        if (inst.op === "jmp" && operand?.kind === "mem" && operand.dispLabel !== undefined &&
            (!table || operand.seg !== "cs" || operand.width !== 2 || inst.encoding?.farIndirect))
          fail("VERIFY_INVALID_ENCODING", "labelled indirect jump requires a CS-relative word table", inst);
        if (inst.op === "jmp" && operand?.kind !== "label" && !table)
          fail("VERIFY_INVALID_ENCODING", "unlabelled indirect or far jump is not allowed in verified MIR", inst);
        const targets = eff.branchTarget !== undefined ? [eff.branchTarget] : table?.targetLabels ?? [];
        for (const name of targets) {
          const target = labels.get(name);
          if (target === undefined) {
            fail("VERIFY_UNKNOWN_LABEL", `unknown branch target '${name}'`, inst);
          }
          successors.push(target);
        }
        if (eff.stackDelta === "return") verifyReturnEncoding(mir, inst);
      }
    }
    const condTerm = terminator && (terminator.op === "jcc" || terminator.op === "loop" ||
      terminator.op === "loopz" || terminator.op === "loopnz" || terminator.op === "jcxz");
    if (!terminator || condTerm) {
      if (index + 1 >= mir.blocks.length) {
        // A terminal dispatch may be followed by alignment bytes before
        // its table. Accept only a nonempty, unreachable NOP-only block.
        const prior = mir.blocks[index - 1]?.insts.at(-1);
        const tableOperand = prior?.operands[0];
        trailingPadding = !terminator && insts.length > 0 &&
          prior?.op === "jmp" && tableOperand?.kind === "mem" &&
          tableOperand.seg === "cs" && tableOperand.dispLabel !== undefined &&
          tableLabels.has(tableOperand.dispLabel) &&
          insts.every(({ inst }) => inst.op === "nop" && inst.operands.length === 0);
        if (!trailingPadding)
          fail("VERIFY_FALLOFF_END", `block '${block.label}' falls off the function`, terminator);
      } else successors.push(index + 1);
    }
    return { label: block.label, insts, successors: [...new Set(successors)] };
  });
  if (trailingPadding) {
    const pending = [0], visited = new Set<number>();
    while (pending.length) {
      const index = pending.pop()!;
      if (visited.has(index)) continue;
      if (index === cfg.length - 1)
        fail("VERIFY_FALLOFF_END", `block '${cfg[index].label}' falls off the function`);
      visited.add(index);
      pending.push(...cfg[index].successors);
    }
  }
  return cfg;
}

const calleeSaved = ["bp", "si", "di"] as const;
type SavedReg = typeof calleeSaved[number];

// Only slots containing a proven saved register are needed; ordinary pushes
// and local allocation still affect SP, so cannot masquerade as saved slots.
// A duplicate push can contain a modified value rather than the ABI entry value.
interface SavedSlot {
  reg: SavedReg;
  dirty: boolean;
  // A saved BP may represent an outer frame while BP is temporarily reused.
  bpSpOffset?: number | null;
}

interface State {
  definedFlags: Set<FlagBit>;
  clobberedFlags: Set<FlagBit>;
  definedLanes: Set<RegLane>;
  spOffset: number | "unknown-reset-required";
  bpFrameActive: boolean;
  bpSpOffset: number | null;
  savedStack: Map<number, SavedSlot>;
  pushedWords: Set<number>;
  partialArgWords: Set<number>;
  dirty: Set<SavedReg>;
  dfMayBeSet: boolean;
  dfDirection: "clear" | "set" | "unknown";
}

function entryState(mir: MirFunction): State {
  const definedLanes = new Set<RegLane>();
  for (const reg of ["sp", "bp", "si", "di", "ds", "ss", "cs", "es"] as const) {
    for (const lane of lanesOfReg(reg)) definedLanes.add(lane);
  }
  for (const reg of mir.callLayout.registers) {
    for (const lane of lanesOfReg(reg as Reg16)) definedLanes.add(lane);
  }
  return {
    definedFlags: new Set(), clobberedFlags: new Set(), definedLanes,
    spOffset: 0, bpFrameActive: false, bpSpOffset: null,
    savedStack: new Map(), pushedWords: new Set(), partialArgWords:new Set(), dirty: new Set(), dfMayBeSet:false, dfDirection:"unknown",
  };
}

function copyState(s: State): State {
  return {
    ...s,
    definedFlags: new Set(s.definedFlags),
    clobberedFlags: new Set(s.clobberedFlags),
    definedLanes: new Set(s.definedLanes),
    savedStack: new Map(s.savedStack),
    pushedWords: new Set(s.pushedWords),
    partialArgWords: new Set(s.partialArgWords),
    dirty: new Set(s.dirty),
  };
}

function intersect<T>(dst: Set<T>, src: ReadonlySet<T>): boolean {
  let changed = false;
  for (const v of dst) if (!src.has(v)) { dst.delete(v); changed = true; }
  return changed;
}

function union<T>(dst: Set<T>, src: ReadonlySet<T>): boolean {
  let changed = false;
  for (const v of src) if (!dst.has(v)) { dst.add(v); changed = true; }
  return changed;
}

// The BP frame must agree exactly. Differing SP offsets require a frame reset;
// a saved slot is usable at a join
// only if every incoming path has saved the same register at that offset.
function merge(dst: State, src: State, label: string): boolean {
  if (dst.bpFrameActive !== src.bpFrameActive ||
      dst.bpSpOffset !== src.bpSpOffset) {
    fail("VERIFY_STACK_IMBALANCE", `incompatible stack/frame states at '${label}'`);
  }
  let changed = intersect(dst.definedFlags, src.definedFlags);
  if (dst.spOffset !== src.spOffset && dst.spOffset !== "unknown-reset-required") {
    if (!dst.bpFrameActive) fail("VERIFY_STACK_IMBALANCE", `incompatible stack states at '${label}'`);
    dst.spOffset = "unknown-reset-required";
    changed = true;
  }
  if (intersect(dst.definedLanes, src.definedLanes)) changed = true;
  if (union(dst.clobberedFlags, src.clobberedFlags)) changed = true;
  if (union(dst.dirty, src.dirty)) changed = true;
  if (src.dfMayBeSet && !dst.dfMayBeSet) { dst.dfMayBeSet = true; changed = true; }
  if (dst.dfDirection !== src.dfDirection && dst.dfDirection !== "unknown") { dst.dfDirection = "unknown"; changed = true; }
  if (intersect(dst.pushedWords, src.pushedWords)) changed = true;
  if (union(dst.partialArgWords, src.partialArgWords)) changed = true;
  for (const [offset, slot] of dst.savedStack) {
    const incoming = src.savedStack.get(offset);
    if (!incoming || incoming.reg !== slot.reg) {
      dst.savedStack.delete(offset);
      changed = true;
    } else {
      const dirty = slot.dirty || incoming.dirty;
      const bpSpOffset = slot.bpSpOffset === incoming.bpSpOffset ? slot.bpSpOffset : null;
      if (dirty !== slot.dirty || bpSpOffset !== slot.bpSpOffset) {
        dst.savedStack.set(offset, { ...slot, dirty, bpSpOffset });
        changed = true;
      }
    }
  }
  return changed;
}

function setSp(state: State, offset: number, inst: MirInst): void {
  if (!Number.isSafeInteger(offset) || offset > 0) {
    fail("VERIFY_STACK_IMBALANCE", `invalid stack offset ${offset}`, inst);
  }
  // Released (even partially) slots no longer hold a proven saved value.
  for (const slot of state.savedStack.keys()) {
    if (slot < offset) state.savedStack.delete(slot);
  }
  for (const slot of state.pushedWords) if (slot < offset) state.pushedWords.delete(slot);
  for (const slot of state.partialArgWords) if (slot < offset) state.partialArgWords.delete(slot);
  state.spOffset = offset;
}

function clearFrame(state: State): void {
  state.bpFrameActive = false;
  state.bpSpOffset = null;
}

function savedReg(operand: MirOperand | undefined): SavedReg | undefined {
  if (operand?.kind === "reg16" &&
      (operand.reg === "bp" || operand.reg === "si" || operand.reg === "di")) return operand.reg;
  return undefined;
}

function restore(state: State, reg: SavedReg, inst: MirInst): void {
  const slot = state.savedStack.get(state.spOffset as number);
  if (!slot || slot.reg !== reg) {
    fail("VERIFY_CALLEE_SAVED", `${reg} is not saved at stack offset ${state.spOffset}`, inst);
  }
  if (slot.dirty) state.dirty.add(reg);
  else state.dirty.delete(reg);
  if (reg === "bp") {
    state.bpSpOffset = slot.bpSpOffset ?? null;
    state.bpFrameActive = state.bpSpOffset !== null;
  }
}

function transferStack(state: State, inst: MirInst, eff: MirInstEffects): void {
  const [d, s] = inst.operands;
  const dst = d?.kind === "reg16" ? d.reg : undefined;
  const src = s?.kind === "reg16" ? s.reg : undefined;
  const restored = inst.op === "pop" ? savedReg(d) :
    inst.op === "leave" ? "bp" : undefined;

  const reset = inst.op === "leave" || (inst.op === "mov" && dst === "sp" && src === "bp");
  if (state.spOffset === "unknown-reset-required" && !reset &&
      (eff.stackDelta !== 0 || eff.readsRegs.includes("sp") || eff.writesRegs.includes("sp") ||
        eff.writesRegs.includes("bp") || inst.op === "call" ||
        (inst.op === "jmp" && d?.kind !== "label"))) {
    fail("VERIFY_STACK_IMBALANCE", `${inst.op} requires known SP before frame reset`, inst);
  }

  // Special handling for `enter N, 0`: atomically saves bp at sp-2, sets bp=sp-2, subtracts N from sp.
  if (inst.op === "enter") {
    const allocBytes = d?.kind === "imm" ? d.value : 0;
    const savedBpOffset = (state.spOffset as number) - 2;
    state.savedStack.set(savedBpOffset, { reg: "bp", dirty: state.dirty.has("bp"), bpSpOffset: state.bpSpOffset });
    state.dirty.add("bp");
    state.bpFrameActive = true;
    state.bpSpOffset = savedBpOffset;
    setSp(state, savedBpOffset - allocBytes, inst);
    return;
  }

  // A write must be protected by a live copy of the original register.
  for (const reg of calleeSaved) {
    if (!eff.writesRegs.includes(reg) || reg === restored) continue;
    if (![...state.savedStack.values()].some(slot => slot.reg === reg && !slot.dirty)) {
      fail("VERIFY_CALLEE_SAVED", `write to unsaved ${reg}`, inst);
    }
    state.dirty.add(reg);
    if (reg === "bp") clearFrame(state);
  }

  // An explicit write into a known BP-relative SS slot destroys its saved value.
  // Other address aliases are outside the structural frame model.
  if ((eff.memory === "write" || eff.memory === "read-write") &&
      inst.op !== "push" && inst.op !== "call" && state.bpFrameActive) {
    for (const op of inst.operands) {
      if (op.kind === "mem" && op.base === "bp" && !op.index &&
          (op.seg === undefined || op.seg === "ss")) {
        const address = state.bpSpOffset! + op.disp;
        for (const offset of state.savedStack.keys()) {
          if (address < offset + 2 && offset < address + op.width) state.savedStack.delete(offset);
        }
      }
    }
  }

  if (inst.op === "mov" && dst === "bp" && src === "sp") {
    state.bpFrameActive = true;
    state.bpSpOffset = state.spOffset as number;
  }
  if (eff.stackDelta === "return") {
    if (state.spOffset !== 0) {
      fail("VERIFY_STACK_IMBALANCE", `return with stack offset ${state.spOffset}`, inst);
    }
    if (state.dirty.size !== 0) {
      fail("VERIFY_CALLEE_SAVED", `return with unrestored ${[...state.dirty].join(", ")}`, inst);
    }
    return;
  }
  if (eff.stackDelta === "reset-to-bp" || (inst.op === "mov" && dst === "sp" && src === "bp")) {
    if (!state.bpFrameActive) {
      fail("VERIFY_STACK_IMBALANCE", `${inst.op} requires an active BP frame`, inst);
    }
    // Reset to the saved frame position, discarding locals and any
    // deferred caller argument cleanup. The BP pop (implicit for leave)
    // must still restore a proven saved slot before returning at offset 0.
    setSp(state, state.bpSpOffset!, inst);
    if (eff.stackDelta === "reset-to-bp") {
      if ((state.spOffset as number) + 2 > 0) fail("VERIFY_STACK_IMBALANCE", "leave exceeds entry SP", inst);
      restore(state, "bp", inst);
      setSp(state, (state.spOffset as number) + 2, inst);
    }
    return;
  }
  if (state.spOffset === "unknown-reset-required") return;
  if (eff.writesRegs.includes("sp") &&
      !(inst.op === "push" || inst.op === "pushf" || inst.op === "popf" ||
        (inst.op === "pop" && dst !== "sp") ||
        ((inst.op === "add" || inst.op === "sub") && dst === "sp" && s?.kind === "imm"))) {
    fail("VERIFY_STACK_IMBALANCE", `non-constant SP write by ${inst.op}`, inst);
  }

  if (inst.op === "call" && !inst.callLayout && state.partialArgWords.size)
    fail("VERIFY_STACK_IMBALANCE", "byte argument padding requires a declared call ABI", inst);
  if (inst.op === "call" && inst.callLayout) {
    const start = state.spOffset + (inst.callPushedCs ? 2 : 0);
    if (inst.callDeferredCleanup && (!state.bpFrameActive || state.bpSpOffset === null ||
        start + inst.callLayout.stackBytes > state.bpSpOffset))
      fail("VERIFY_STACK_IMBALANCE","deferred caller cleanup requires an active BP frame below the argument words",inst);
    const byteSlots = new Set<number>();
    let offset = start;
    for (const w of inst.callStackArgBytes ?? inst.callLayout.stackParameterBytes ??
         Array.from({length:inst.callLayout.stackParamCount}, () => 2)) {
      if (w === 1) byteSlots.add(offset);
      offset += w === 4 ? 4 : 2;
    }
    for (let off = start; off < start + inst.callLayout.stackBytes; off += 2) {
      if (!state.pushedWords.has(off))
        fail("VERIFY_STACK_IMBALANCE", "missing pushed call stack argument", inst);
      if (state.partialArgWords.has(off) && !byteSlots.has(off))
        fail("VERIFY_STACK_IMBALANCE", "byte argument padding cannot supply a word parameter", inst);
    }
  }
  if ((inst.op === "pop" || inst.op === "popf") && state.partialArgWords.has(state.spOffset))
    fail("VERIFY_STACK_IMBALANCE", "byte argument padding cannot be popped as a word", inst);
  if (inst.op === "pop" && state.spOffset + eff.stackDelta > 0) {
    fail("VERIFY_STACK_IMBALANCE", "pop exceeds entry SP", inst);
  }
  if (restored) restore(state, restored, inst);
  setSp(state, state.spOffset + eff.stackDelta, inst);
  if (inst.op === "push") {
    state.pushedWords.add(state.spOffset as number);
    if (inst.byteArgumentPush) state.partialArgWords.add(state.spOffset as number);
    const reg = savedReg(d);
    if (reg) state.savedStack.set(state.spOffset as number, { reg, dirty: state.dirty.has(reg),
      ...(reg === "bp" ? { bpSpOffset: state.bpSpOffset } : {}) });
  }
}

const callResultLanes: Record<0 | 1 | 2 | 4, readonly RegLane[]> = {
  0: [],
  1: lanesOfReg("al"),
  2: lanesOfReg("ax"),
  4: [...lanesOfReg("ax"), ...lanesOfReg("dx")],
};

function isRegRegXchg(inst: MirInst): boolean {
  if (inst.op !== "xchg" || inst.operands.length !== 2) return false;
  const [d, s] = inst.operands;
  return (d.kind === "reg16" && s.kind === "reg16") || (d.kind === "reg8" && s.kind === "reg8");
}

// Transfer definitions independently of uses. Uses are checked only once
// the reachable predecessor states have converged (including loop backedges).
function transferDefinitions(state: State, { inst, eff }: CheckedInst): void {
  if (inst.op === "std") { state.dfMayBeSet = true; state.dfDirection = "set"; }
  if (inst.op === "cld") { state.dfMayBeSet = false; state.dfDirection = "clear"; }
  if (inst.op === "popf") { state.dfMayBeSet = true; state.dfDirection = "unknown"; }
  for (const flag of eff.clobbersFlags) {
    state.definedFlags.delete(flag);
    state.clobberedFlags.add(flag);
  }
  for (const flag of eff.writesFlags) {
    state.definedFlags.add(flag);
    state.clobberedFlags.delete(flag);
  }
  if (isRegRegXchg(inst)) {
    const [d, s] = inst.operands as [Extract<MirOperand, { kind: "reg16" | "reg8" }>, Extract<MirOperand, { kind: "reg16" | "reg8" }>];
    const dLanes = lanesOfReg(d.reg);
    const sLanes = lanesOfReg(s.reg);
    const dDef = dLanes.map(l => state.definedLanes.has(l));
    const sDef = sLanes.map(l => state.definedLanes.has(l));
    for (let i = 0; i < dLanes.length; i++) {
      if (sDef[i]) state.definedLanes.add(dLanes[i]);
      else state.definedLanes.delete(dLanes[i]);
      if (dDef[i]) state.definedLanes.add(sLanes[i]);
      else state.definedLanes.delete(sLanes[i]);
    }
    return;
  }
  if (inst.byteIncParent) for (const flag of eff.writesFlags) {
    state.definedFlags.delete(flag);
    state.clobberedFlags.add(flag);
  }
  if ((inst.byteCopyParent || inst.byteIncParent) && inst.operands[0]?.kind === "reg16") {
    const [lo, hi] = lanesOfReg(inst.operands[0].reg);
    state.definedLanes.add(lo);
    state.definedLanes.delete(hi);
    return;
  }
  for (const lane of eff.writesRegs) {
    if (inst.op === "call" && !callResultLanes[inst.callReturnBytes ?? 2].includes(lane) ||
        inst.op === "int" && !lanesOfReg("ax").includes(lane) &&
        !(inst.dosService === "query-max-paragraphs" && lanesOfReg("bx").includes(lane))) state.definedLanes.delete(lane);
    else state.definedLanes.add(lane);
  }
}

function verifyUses(mir: MirFunction, state: State, { inst, eff }: CheckedInst): void {
  const typedString = inst.typedIntrinsic === "repne-scasb" || inst.typedIntrinsic === "lodsb" ||
      inst.typedIntrinsic === "stosb" || inst.typedIntrinsic === "stosw" ||
      inst.typedIntrinsic === "outsb" || inst.typedIntrinsic === "rep-outsb" || inst.typedIntrinsic === "insb";
  if (typedString && !inst.abiClearDf && state.dfDirection === "unknown")
    fail("VERIFY_UNDEFINED_FLAGS","typed string operation requires a definitely established DF direction",inst);
  if (typedString && state.partialArgWords.size)
    fail("VERIFY_STACK_IMBALANCE", "unverifiable string access while byte argument padding is live", inst);
  if (state.partialArgWords.size && inst.op !== "lea") for (const op of inst.operands) {
    if (op.kind !== "mem" || (op.seg !== "ss" && !(op.seg === undefined && op.base === "bp"))) continue;
    if (op.base !== "bp" || op.index || state.bpSpOffset === null)
      fail("VERIFY_STACK_IMBALANCE", "unverifiable access while byte argument padding is live", inst);
    const addr = state.bpSpOffset + op.disp;
    if ([...state.partialArgWords].some(off => off < addr + op.width && addr < off + 2))
      fail("VERIFY_STACK_IMBALANCE", "access aliases byte argument padding", inst);
  }
  for (const flag of eff.readsFlags) {
    if (flag === "DF" && inst.abiClearDf) {
      if (state.dfMayBeSet) {
        fail("VERIFY_CLOBBERED_FLAGS", `${inst.op} requires clear DF under ABI invariant`, inst);
      }
      continue;
    }
    if (!state.definedFlags.has(flag)) {
      fail(state.clobberedFlags.has(flag) ? "VERIFY_CLOBBERED_FLAGS" : "VERIFY_UNDEFINED_FLAGS",
        `${inst.op} reads undefined ${flag}`, inst);
    }
  }
  if (!isRegRegXchg(inst)) {
    const [dst, mask] = inst.operands;
    // AND with a zero high or low byte defines that byte independently of its old value.
    const high = inst.op === "and" && dst?.kind === "reg16" &&
      ["ax", "bx", "cx", "dx"].includes(dst.reg) && mask?.kind === "imm" &&
      (mask.value & 0xff00) === 0 ? lanesOfReg(dst.reg)[1] : undefined;
    const low = inst.op === "and" && dst?.kind === "reg16" &&
      ["ax", "bx", "cx", "dx"].includes(dst.reg) && mask?.kind === "imm" &&
      (mask.value & 0x00ff) === 0 ? lanesOfReg(dst.reg)[0] : undefined;
    const padding = (inst.byteArgumentPush || inst.byteIncParent) && dst?.kind === "reg16" ? lanesOfReg(dst.reg)[1]
      : inst.byteCopyParent && mask?.kind === "reg16" ? lanesOfReg(mask.reg)[1] : undefined;
    for (const lane of eff.readsRegs) {
      if (lane === high || lane === low || lane === padding) continue;
      if (!state.definedLanes.has(lane)) {
        fail("VERIFY_REG_LIVENESS", `${inst.op} reads undefined register lane ${lane}`, inst);
      }
    }
  }
  if (inst.op === "call" && inst.callLayout) {
    for (const [i, r] of inst.callLayout.registers.entries()) {
      const reg = r as Reg16;
      const lanes = lanesOfReg(inst.callRegisterBytes?.[i] === 1 ? REG16_LOW8[reg]! : reg);
      if (lanes.some(lane => !state.definedLanes.has(lane)))
        fail("VERIFY_REG_LIVENESS", "call reads undefined argument register " + r, inst);
    }
  }
  if (eff.stackDelta === "return" && mir.returnType.kind !== "void") {
    const w = typeWidthBytes(mir.returnType);
    const returnLanes = w === 4
      ? [...lanesOfReg("ax"), ...lanesOfReg("dx")]
      : lanesOfReg(w === 2 ? "ax" : "al");
    if (returnLanes.some(lane => !state.definedLanes.has(lane))) {
      fail("VERIFY_MISSING_RETURN_REG", "return value register is not fully defined", inst);
    }
  }
  if (eff.stackDelta === "return" && state.dfMayBeSet && mir.blocks.some(b=>b.insts.some(i=>
      i.op === "std" || i.typedIntrinsic === "std" || i.typedIntrinsic === "repne-scasb" || i.typedIntrinsic === "lodsb" ||
      i.typedIntrinsic === "stosb" || i.typedIntrinsic === "stosw" ||
      i.typedIntrinsic === "outsb" || i.typedIntrinsic === "rep-outsb" || i.typedIntrinsic === "insb")))
    fail("VERIFY_UNDEFINED_FLAGS", "direction operations must restore clear DF on return", inst);
}

export function verifyMir(mir: MirFunction): void {
  const cfg = buildCfg(mir);
  try {
    const expected = frameContract(mir.frameContract.saves);
    const actual = mir.frameContract.restores;
    if (!Array.isArray(actual) || actual.length !== expected.restores.length ||
        expected.restores.some((reg, index) => actual[index] !== reg)) {
      throw new Error("frame restores must reverse saves");
    }
  } catch (error) {
    fail("VERIFY_CALLEE_SAVED", String(error));
  }

  const entries: (State | undefined)[] = new Array(cfg.length);
  entries[0] = entryState(mir);
  const pending = new Set<number>([0]);
  while (pending.size > 0) {
    const index = pending.values().next().value!;
    pending.delete(index);
    const state = copyState(entries[index]!);
    for (const checked of cfg[index].insts) {
      transferStack(state, checked.inst, checked.eff);
      transferDefinitions(state, checked);
    }
    for (const successor of cfg[index].successors) {
      const current = entries[successor];
      if (!current) {
        entries[successor] = copyState(state);
        pending.add(successor);
      } else if (merge(current, state, cfg[successor].label)) {
        pending.add(successor);
      }
    }
  }

  for (const [index, block] of cfg.entries()) {
    const entry = entries[index];
    if (!entry) continue;
    const state = copyState(entry);
    for (const checked of block.insts) {
      verifyUses(mir, state, checked);
      transferStack(state, checked.inst, checked.eff);
      transferDefinitions(state, checked);
    }
  }
}
