// Single source of truth for x86-16 MIR register lanes, condition codes,
// effective address legality, and per-instruction side effects.
//
// Used by select.ts, verify.ts, and emit.ts so instruction semantics are never
// duplicated or trusted from caller annotations.

import type { Reg16, SegReg } from "../segmented-ir.ts";
import type {
  CmpOp,
  ConditionCode,
  GeneralReg,
  MirInst,
  MirMemOperand,
  MirOperand,
  Reg8,
} from "./ir.ts";

export type RegLane =
  | "al"
  | "ah"
  | "bl"
  | "bh"
  | "cl"
  | "ch"
  | "dl"
  | "dh"
  | "si"
  | "di"
  | "bp"
  | "sp"
  | "ds"
  | "ss"
  | "cs"
  | "es";

export type FlagBit = "CF" | "ZF" | "SF" | "OF" | "DF" | "IF";

/** Service-specific interrupt contracts. The general-register input/output
 * ABI deliberately exposes AX only; all other volatile words are clobbered. */
export function dosServiceVector(service: MirInst["dosService"]): number | undefined {
  switch (service) {
    case "get-version": case "alloc-paragraphs": case "free-block": case "resize-block": case "query-max-paragraphs":
    case "int21": case "int21-ax": return 0x21;
    case "int10": case "int10-ax": return 0x10;
    case "int16": case "int16-ax": return 0x16;
    case "int1a": case "int1a-ax": return 0x1a;
    case "int33": case "int33-ax": return 0x33;
    default: return undefined;
  }
}

/** Exact encoding/operand contract for typed C operations, independent of
 * the selector. The usual lane/flag/address analyses still prove their
 * incoming values at every reachable predecessor. */
export function validateTypedIntrinsic(inst: MirInst, prior?: MirInst): string | undefined {
  const tag = inst.typedIntrinsic;
  if (tag === undefined) return undefined;
  const [d,s] = inst.operands;
  const wordReg = (o?: MirOperand): o is Extract<MirOperand,{kind:"reg16"}> =>
    o?.kind === "reg16" && isReg16(o.reg) && !["bp","sp"].includes(o.reg);
  const wordMem = (o?: MirOperand) => o?.kind === "mem" && o.width === 2;
  const wordImm = (o?: MirOperand) => o?.kind === "imm" && Number.isInteger(o.value) && o.value>=-32768 && o.value<=65535;
  const bad = "invalid typed intrinsic " + tag;
  if (inst.cc !== undefined || inst.dosService !== undefined || inst.callLayout !== undefined ||
      inst.encoding?.segOverride || inst.encoding?.farIndirect) return bad;
  switch (tag) {
    case "std":
    case "lodsb":
    case "stosb":
    case "stosw":
    case "outsb":
    case "insb":
      return inst.op === tag && inst.operands.length === 0 && inst.encoding === undefined ? undefined : bad;
    case "rep-outsb":
      return inst.op === "outsb" && inst.operands.length === 0 &&
        inst.encoding?.rep === "rep" && Object.keys(inst.encoding).length === 1 ? undefined : bad;
    case "repne-scasb":
      return inst.op === "scasb" && inst.operands.length === 0 &&
        inst.encoding?.rep === "repne" && Object.keys(inst.encoding).length === 1 ? undefined : bad;
    case "shr-round8":
      return inst.op === "shr" && inst.operands.length === 2 && (d?.kind === "reg8" || d?.kind === "mem" && d.width === 1) &&
        (s?.kind === "reg8" && s.reg === "cl" ||
         s?.kind === "imm" && Number.isInteger(s.value) && s.value >= 1 && s.value <= 8) &&
        inst.encoding === undefined ? undefined : bad;
    case "adc16": case "sbb16": case "rcl16": case "rcr16": {
      if (inst.op !== tag.slice(0,-2) || inst.operands.length !== 2 || !wordReg(d) || inst.encoding?.rep) return bad;
      const rotate = tag === "rcl16" || tag === "rcr16";
      if (rotate ? s?.kind !== "imm" || s.value !== 1 : !wordReg(s) && !wordMem(s) && !wordImm(s)) return bad;
      const [carry, count] = prior?.operands ?? [];
      if (prior?.op !== "shr" || prior.operands.length !== 2 || !wordReg(carry) ||
          count?.kind !== "imm" || count.value !== 1 || carry.reg === d.reg ||
          s?.kind === "reg16" && s.reg === carry.reg ||
          s?.kind === "mem" && (s.base === carry.reg || s.index === carry.reg))
        return "typed carry intrinsic requires independent same-block SHR carry,1 setup";
      return undefined;
    }
    case "xchg16":
      return inst.op === "xchg" && inst.operands.length === 2 && !inst.encoding?.rep &&
        (wordReg(d) && wordMem(s) || wordMem(d) && wordReg(s)) &&
        [d,s].every(o=>o?.kind!=="mem" || (!o.seg || o.seg==="ds") && o.base!=="bp") ? undefined : bad;
    default: return bad;
  }
}

/** A deferred caller cleanup is not a promise that arbitrary subsequent
 * code may operate with a shifted SP. Walk the actual tail to a LEAVE/RET
 * pair; only stack-independent scalar register operations and direct jumps
 * may intervene. Any path that accesses memory, changes the frame, calls
 * other code, branches conditionally or cycles is rejected. */
export function validateDeferredCleanupTail(code: readonly MirInst[], labels: ReadonlyMap<string,number>,
    afterCall: number): string | undefined {
  const visited = new Set<number>();
  const scalar = new Set(["mov","add","sub","adc","sbb","and","or","xor","cmp","test","xchg",
    "inc","dec","neg","not","shl","shr","sar","rol","ror","rcl","rcr","cbw","cwd","nop"]);
  let pc = afterCall;
  while (pc >= 0 && pc < code.length && !visited.has(pc)) {
    visited.add(pc);
    const inst = code[pc];
    if (inst.op === "leave" && inst.operands.length === 0 &&
        (code[pc+1]?.op === "ret" || code[pc+1]?.op === "retf"))
      return undefined;
    if (inst.op === "jmp" && inst.operands.length === 1 && inst.operands[0].kind === "label") {
      pc = labels.get(inst.operands[0].label) ?? -1;
      continue;
    }
    const e = describeMirInst(inst);
    if (!scalar.has(inst.op) || e.memory !== "none" || e.stackDelta !== 0 ||
        [...e.readsRegs,...e.writesRegs].some(r=>["bp","sp","ss","ds","es","cs"].includes(r)))
      return "deferred caller cleanup requires a stack-independent terminal LEAVE";
    pc++;
  }
  return "deferred caller cleanup does not reach terminal LEAVE";
}

const ALL_ARITH_FLAGS: readonly FlagBit[] = Object.freeze(["CF", "ZF", "SF", "OF"]);
const ALL_FLAGS: readonly FlagBit[] = Object.freeze(["CF", "ZF", "SF", "OF", "DF", "IF"]);
const INC_DEC_FLAGS: readonly FlagBit[] = Object.freeze(["ZF", "SF", "OF"]);
const NO_FLAGS: readonly FlagBit[] = Object.freeze([]);

const REG16_LANES: Readonly<Record<Reg16, readonly RegLane[]>> = Object.freeze({
  ax: Object.freeze(["al", "ah"] as const),
  bx: Object.freeze(["bl", "bh"] as const),
  cx: Object.freeze(["cl", "ch"] as const),
  dx: Object.freeze(["dl", "dh"] as const),
  si: Object.freeze(["si"] as const),
  di: Object.freeze(["di"] as const),
  bp: Object.freeze(["bp"] as const),
  sp: Object.freeze(["sp"] as const),
});

const REG8_PARENT: Readonly<Record<Reg8, Reg16>> = Object.freeze({
  al: "ax",
  ah: "ax",
  bl: "bx",
  bh: "bx",
  cl: "cx",
  ch: "cx",
  dl: "dx",
  dh: "dx",
});

export const REG16_LOW8: Readonly<Partial<Record<Reg16, Reg8>>> = Object.freeze({
  ax: "al",
  bx: "bl",
  cx: "cl",
  dx: "dl",
});

export function isReg16(r: string): r is Reg16 {
  return Object.hasOwn(REG16_LANES, r);
}

export function isReg8(r: string): r is Reg8 {
  return Object.hasOwn(REG8_PARENT, r);
}

export function parentReg16(r: GeneralReg): Reg16 {
  return isReg8(r) ? REG8_PARENT[r] : r;
}

export function lanesOfReg(reg: Reg16 | Reg8 | SegReg): readonly RegLane[] {
  if (isReg16(reg)) return REG16_LANES[reg];
  return [reg as RegLane];
}

export function regsOverlap(a: Reg16 | Reg8 | SegReg, b: Reg16 | Reg8 | SegReg): boolean {
  const la = lanesOfReg(a);
  const lb = lanesOfReg(b);
  return la.some((lane) => lb.includes(lane));
}

export function invertCc(cc: ConditionCode): ConditionCode {
  const map: Record<ConditionCode, ConditionCode> = {
    e: "ne",
    ne: "e",
    l: "ge",
    ge: "l",
    le: "g",
    g: "le",
    b: "ae",
    ae: "b",
    be: "a",
    a: "be",
    s: "ns",
    ns: "s",
    o: "no",
    no: "o",
  };
  return map[cc];
}

export function cmpOpToCc(op: CmpOp, signed: boolean): ConditionCode {
  switch (op) {
    case "==":
      return "e";
    case "!=":
      return "ne";
    case "<":
      return signed ? "l" : "b";
    case "<=":
      return signed ? "le" : "be";
    case ">":
      return signed ? "g" : "a";
    case ">=":
      return signed ? "ge" : "ae";
  }
}

export function ccRequiredFlags(cc: ConditionCode): readonly FlagBit[] {
  switch (cc) {
    case "e":
    case "ne":
      return ["ZF"];
    case "b":
    case "ae":
      return ["CF"];
    case "be":
    case "a":
      return ["CF", "ZF"];
    case "s":
    case "ns":
      return ["SF"];
    case "o":
    case "no":
      return ["OF"];
    case "l":
    case "ge":
      return ["SF", "OF"];
    case "le":
    case "g":
      return ["ZF", "SF", "OF"];
  }
}

/** Validate a 16-bit x86 effective address. Returns an error message or undefined if valid. */
export function validateMirEffectiveAddress(mem: MirMemOperand): string | undefined {
  if (mem.width !== 1 && mem.width !== 2) {
    return `invalid memory width ${String(mem.width)}`;
  }
  if (mem.base !== undefined && mem.base !== "bx" && mem.base !== "bp" && mem.base !== "si" && mem.base !== "di") {
    return `invalid 16-bit EA base register '${String(mem.base)}'`;
  }
  if (mem.index !== undefined && mem.index !== "si" && mem.index !== "di") {
    return `invalid 16-bit EA index register '${String(mem.index)}'`;
  }
  if (mem.base !== undefined && mem.index !== undefined) {
    if (mem.base !== "bx" && mem.base !== "bp") {
      return `16-bit EA cannot combine '${mem.base}' with '${mem.index}' (base must be bx or bp)`;
    }
  }
  if (mem.dispLabel !== undefined && mem.disp !== 0) {
    return `labelled memory operand '${mem.dispLabel}' cannot also have non-zero numeric displacement ${mem.disp}`;
  }
  if (!Number.isInteger(mem.disp)) {
    return `memory displacement must be an integer, got ${mem.disp}`;
  }
  const hasReg = mem.base !== undefined || mem.index !== undefined;
  if (!hasReg) {
    if (mem.disp < 0 || mem.disp > 0xffff) {
      return `direct 16-bit memory address 0x${mem.disp.toString(16)} out of range [0, 0xFFFF]`;
    }
  } else {
    if (mem.disp < -32768 || mem.disp > 65535) {
      return `16-bit EA displacement ${mem.disp} out of range`;
    }
    if (mem.dispWidth === 1 && (mem.disp < -128 || mem.disp > 127)) {
      return `forced disp8 ${mem.disp} out of signed 8-bit range [-128, 127]`;
    }
  }
  return undefined;
}

export interface MirInstEffects {
  readonly readsRegs: readonly RegLane[];
  readonly writesRegs: readonly RegLane[];
  readonly readsFlags: readonly FlagBit[];
  readonly writesFlags: readonly FlagBit[];
  readonly clobbersFlags: readonly FlagBit[];
  readonly memory: "none" | "read" | "write" | "read-write";
  readonly stackDelta: number | "reset-to-bp" | "return";
  readonly isTerminator: boolean;
  readonly branchTarget?: string;
}

function addLanes(target: Set<RegLane>, reg: Reg16 | Reg8 | SegReg): void {
  for (const lane of lanesOfReg(reg)) target.add(lane);
}

function addOperandAddressReads(reads: Set<RegLane>, op: MirOperand): void {
  if (op.kind !== "mem") return;
  if (op.base) addLanes(reads, op.base);
  if (op.index) addLanes(reads, op.index);
  if (op.seg) addLanes(reads, op.seg);
  else addLanes(reads, op.base === "bp" ? "ss" : "ds");
}

function addOperandReads(reads: Set<RegLane>, op: MirOperand): void {
  if (op.kind === "reg16" || op.kind === "reg8" || op.kind === "sreg") {
    addLanes(reads, op.reg);
  } else if (op.kind === "mem") {
    addOperandAddressReads(reads, op);
  }
}

function addOperandWrites(writes: Set<RegLane>, reads: Set<RegLane>, op: MirOperand): void {
  if (op.kind === "reg16" || op.kind === "reg8" || op.kind === "sreg") {
    addLanes(writes, op.reg);
  } else if (op.kind === "mem") {
    // Writing memory still reads its address registers.
    addOperandAddressReads(reads, op);
  }
}

function memMode(hasRead: boolean, hasWrite: boolean): MirInstEffects["memory"] {
  if (hasRead && hasWrite) return "read-write";
  if (hasWrite) return "write";
  if (hasRead) return "read";
  return "none";
}

export function describeMirInst(inst: MirInst): MirInstEffects {
  const reads = new Set<RegLane>();
  const writes = new Set<RegLane>();
  let readsFlags: readonly FlagBit[] = NO_FLAGS;
  let writesFlags: readonly FlagBit[] = NO_FLAGS;
  let clobbersFlags: readonly FlagBit[] = NO_FLAGS;
  let memRead = false;
  let memWrite = false;
  let stackDelta: MirInstEffects["stackDelta"] = 0;
  let isTerminator = false;
  let branchTarget: string | undefined;

  const [d, s, t] = inst.operands;

  switch (inst.op) {
    case "mov": {
      if (s) {
        addOperandReads(reads, s);
        if (s.kind === "mem") memRead = true;
      }
      if (d) {
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") memWrite = true;
      }
      break;
    }

    case "lea": {
      if (s && s.kind === "mem") {
        if (s.base) addLanes(reads, s.base);
        if (s.index) addLanes(reads, s.index);
      }
      if (d) addOperandWrites(writes, reads, d);
      break;
    }

    case "add":
    case "sub":
    case "adc":
    case "sbb":
    case "and":
    case "or":
    case "xor": {
      const sameRegZero =
        (inst.op === "xor" || inst.op === "sub" || inst.op === "sbb") &&
        d &&
        s &&
        ((d.kind === "reg16" && s.kind === "reg16" && d.reg === s.reg) ||
          (d.kind === "reg8" && s.kind === "reg8" && d.reg === s.reg));
      if (!sameRegZero) {
        if (d) {
          addOperandReads(reads, d);
          if (d.kind === "mem") memRead = true;
        }
        if (s) {
          addOperandReads(reads, s);
          if (s.kind === "mem") memRead = true;
        }
      }
      if (d) {
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") memWrite = true;
      }
      if (inst.op === "adc" || inst.op === "sbb") readsFlags = ["CF"];
      writesFlags = ALL_ARITH_FLAGS;
      if (d?.kind === "reg16" && d.reg === "sp" && s?.kind === "imm") {
        if (inst.op === "sub") stackDelta = -s.value;
        else if (inst.op === "add") stackDelta = s.value;
      }
      break;
    }

    case "cmp":
    case "test": {
      if (d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
      }
      if (s) {
        addOperandReads(reads, s);
        if (s.kind === "mem") memRead = true;
      }
      writesFlags = ALL_ARITH_FLAGS;
      break;
    }

    case "inc":
    case "dec": {
      if (d) {
        addOperandReads(reads, d);
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") {
          memRead = true;
          memWrite = true;
        }
      }
      // Crucial x86-16 invariant: INC and DEC preserve CF!
      writesFlags = INC_DEC_FLAGS;
      break;
    }

    case "neg":
    case "not": {
      if (d) {
        addOperandReads(reads, d);
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") {
          memRead = true;
          memWrite = true;
        }
      }
      if (inst.op === "neg") writesFlags = ALL_ARITH_FLAGS;
      break;
    }

    case "shl":
    case "shr":
    case "sar":
    case "rol":
    case "ror":
    case "rcl":
    case "rcr": {
      if (d) {
        addOperandReads(reads, d);
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") {
          memRead = true;
          memWrite = true;
        }
      }
      if (s) addOperandReads(reads, s);
      if (inst.op === "rcl" || inst.op === "rcr") readsFlags = ["CF"];
      if (inst.op === "rol" || inst.op === "ror" || inst.op === "rcl" || inst.op === "rcr") {
        // Rotates modify CF (and OF for count==1) without affecting ZF/SF;
        // zero or variable CL count may leave CF unmodified.
        if (s?.kind === "imm" && s.value === 1) writesFlags = ["CF", "OF"];
        else if (s?.kind === "imm" && s.value > 1) {
          writesFlags = ["CF"];
          clobbersFlags = ["OF"];
        } else {
          clobbersFlags = ["CF", "OF"];
        }
      } else if (inst.typedIntrinsic === "shr-round8") {
        // The typed intrinsic requires a count in 1..8. CF is exactly
        // the last bit shifted out; OF is not generally defined.
        writesFlags = ["CF"];
        clobbersFlags = ["ZF", "SF", "OF"];
      } else if (s?.kind === "imm" && s.value === 1) {
        writesFlags = ALL_ARITH_FLAGS;
      } else {
        clobbersFlags = ALL_ARITH_FLAGS;
      }
      break;
    }

    case "div":
    case "idiv": {
      if (d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
        const isByte = d.kind === "reg8" || (d.kind === "mem" && d.width === 1);
        if (isByte) {
          addLanes(reads, "ax");
          addLanes(writes, "ax");
        } else {
          addLanes(reads, "ax");
          addLanes(reads, "dx");
          addLanes(writes, "ax");
          addLanes(writes, "dx");
        }
      }
      clobbersFlags = ALL_ARITH_FLAGS;
      break;
    }

    case "xchg": {
      if (d) {
        addOperandReads(reads, d);
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") {
          memRead = true;
          memWrite = true;
        }
      }
      if (s) {
        addOperandReads(reads, s);
        addOperandWrites(writes, reads, s);
        if (s.kind === "mem") {
          memRead = true;
          memWrite = true;
        }
      }
      break;
    }

    case "les":
    case "lds": {
      if (s) {
        addOperandReads(reads, s);
        if (s.kind === "mem") memRead = true;
      }
      if (d) addOperandWrites(writes, reads, d);
      addLanes(writes, inst.op === "les" ? "es" : "ds");
      break;
    }

    case "enter": {
      addLanes(reads, "bp");
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "bp");
      addLanes(writes, "sp");
      memWrite = true;
      const allocBytes = d?.kind === "imm" ? d.value : 0;
      stackDelta = -(2 + allocBytes);
      break;
    }

    case "nop":
      break;

    case "pushf": {
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      memWrite = true;
      stackDelta = -2;
      break;
    }

    case "popf": {
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      writesFlags = ALL_FLAGS;
      memRead = true;
      stackDelta = 2;
      break;
    }

    case "clc":
    case "stc":
      writesFlags = ["CF"];
      break;

    case "cmc":
      readsFlags = ["CF"];
      writesFlags = ["CF"];
      break;

    case "cld":
    case "std":
      writesFlags = ["DF"];
      break;

    case "cli":
    case "sti":
      writesFlags = ["IF"];
      break;

    case "movsb":
    case "movsw": {
      addLanes(reads, "si");
      addLanes(reads, "di");
      addLanes(reads, inst.encoding?.segOverride ?? "ds");
      addLanes(reads, "es");
      addLanes(writes, "si");
      addLanes(writes, "di");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
      }
      readsFlags = ["DF"];
      memRead = true;
      memWrite = true;
      break;
    }

    case "stosb":
    case "stosw": {
      addLanes(reads, inst.op === "stosb" ? "al" : "ax");
      addLanes(reads, "di");
      addLanes(reads, "es");
      addLanes(writes, "di");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
      }
      readsFlags = ["DF"];
      memWrite = true;
      break;
    }

    case "lodsb":
    case "lodsw": {
      addLanes(reads, "si");
      addLanes(reads, inst.encoding?.segOverride ?? "ds");
      addLanes(writes, inst.op === "lodsb" ? "al" : "ax");
      addLanes(writes, "si");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
      }
      readsFlags = ["DF"];
      memRead = true;
      break;
    }

    case "scasb":
    case "scasw": {
      addLanes(reads, inst.op === "scasb" ? "al" : "ax");
      addLanes(reads, "di");
      addLanes(reads, "es");
      addLanes(writes, "di");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
        clobbersFlags = ALL_ARITH_FLAGS;
      } else {
        writesFlags = ALL_ARITH_FLAGS;
      }
      readsFlags = ["DF"];
      memRead = true;
      break;
    }

    case "cmpsb":
    case "cmpsw": {
      addLanes(reads, "si");
      addLanes(reads, "di");
      addLanes(reads, inst.encoding?.segOverride ?? "ds");
      addLanes(reads, "es");
      addLanes(writes, "si");
      addLanes(writes, "di");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
        clobbersFlags = ALL_ARITH_FLAGS;
      } else {
        writesFlags = ALL_ARITH_FLAGS;
      }
      readsFlags = ["DF"];
      memRead = true;
      break;
    }

    case "outsb":
    case "outsw": {
      addLanes(reads, "si");
      addLanes(reads, "dx");
      addLanes(reads, inst.encoding?.segOverride ?? "ds");
      addLanes(writes, "si");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
      }
      readsFlags = ["DF"];
      memRead = true;
      break;
    }

    case "insb":
    case "insw": {
      addLanes(reads, "di");
      addLanes(reads, "dx");
      addLanes(reads, "es");
      addLanes(writes, "di");
      if (inst.encoding?.rep) {
        addLanes(reads, "cx");
        addLanes(writes, "cx");
      }
      readsFlags = ["DF"];
      memWrite = true;
      break;
    }

    case "in": {
      if (s) addOperandReads(reads, s);
      if (d) addOperandWrites(writes, reads, d);
      break;
    }

    case "out": {
      if (d) addOperandReads(reads, d);
      if (s) addOperandReads(reads, s);
      break;
    }

    case "int": {
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      if (inst.dosService === "get-version") addLanes(reads, "ah");
      else if (inst.dosService === "alloc-paragraphs" || inst.dosService === "query-max-paragraphs") {
        addLanes(reads, "ah"); addLanes(reads, "bx");
      } else if (inst.dosService === "free-block") {
        addLanes(reads, "ah"); addLanes(reads, "es");
      } else if (inst.dosService === "resize-block") {
        addLanes(reads, "ah"); addLanes(reads, "bx"); addLanes(reads, "es");
      } else if (inst.dosService?.endsWith("-ax")) addLanes(reads, "ax");
      else if (dosServiceVector(inst.dosService) !== undefined)
        for (const r of ["ax", "bx", "cx", "dx"] as const) addLanes(reads, r);
      for (const r of ["ax", "bx", "cx", "dx", "es"] as const) addLanes(writes, r);
      if (inst.dosService === "alloc-paragraphs" || inst.dosService === "free-block" ||
          inst.dosService === "resize-block" || inst.dosService === "query-max-paragraphs") {
        writesFlags = ["CF"];
        clobbersFlags = ["ZF", "SF", "OF"];
      } else {
        clobbersFlags = ALL_ARITH_FLAGS;
      }
      memRead = true;
      memWrite = true;
      break;
    }

    case "loop":
    case "loopz":
    case "loopnz": {
      isTerminator = true;
      addLanes(reads, "cx");
      addLanes(writes, "cx");
      if (inst.op === "loopz" || inst.op === "loopnz") readsFlags = ["ZF"];
      if (d?.kind === "label") branchTarget = d.label;
      break;
    }

    case "jcxz": {
      isTerminator = true;
      addLanes(reads, "cx");
      if (d?.kind === "label") branchTarget = d.label;
      break;
    }

    case "iret": {
      isTerminator = true;
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      writesFlags = ALL_FLAGS;
      memRead = true;
      stackDelta = "return";
      break;
    }

    case "mul": {
      // 1-operand mul: AL * r/m8 -> AX, or AX * r/m16 -> DX:AX
      if (d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
        const isByte = d.kind === "reg8" || (d.kind === "mem" && d.width === 1);
        if (isByte) {
          addLanes(reads, "al");
          addLanes(writes, "ax");
        } else {
          addLanes(reads, "ax");
          addLanes(writes, "ax");
          addLanes(writes, "dx");
        }
      }
      writesFlags = ["CF", "OF"];
      clobbersFlags = ["ZF", "SF"];
      break;
    }

    case "imul": {
      if (inst.operands.length === 1 && d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
        const isByte = d.kind === "reg8" || (d.kind === "mem" && d.width === 1);
        if (isByte) {
          addLanes(reads, "al");
          addLanes(writes, "ax");
        } else {
          addLanes(reads, "ax");
          addLanes(writes, "ax");
          addLanes(writes, "dx");
        }
      } else if (inst.operands.length === 2 && d && s) {
        addOperandReads(reads, d);
        addOperandReads(reads, s);
        if (s.kind === "mem") memRead = true;
        addOperandWrites(writes, reads, d);
      } else if (inst.operands.length === 3 && d && s && t) {
        addOperandReads(reads, s);
        if (s.kind === "mem") memRead = true;
        addOperandWrites(writes, reads, d);
      }
      writesFlags = ["CF", "OF"];
      clobbersFlags = ["ZF", "SF"];
      break;
    }

    case "cbw": {
      addLanes(reads, "al");
      addLanes(writes, "ah");
      break;
    }

    case "cwd": {
      addLanes(reads, "ax");
      addLanes(writes, "dx");
      break;
    }

    case "push": {
      if (d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
      }
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      memWrite = true;
      stackDelta = -2;
      break;
    }

    case "pop": {
      if (d) {
        addOperandWrites(writes, reads, d);
        if (d.kind === "mem") memWrite = true;
      }
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      memRead = true;
      stackDelta = 2;
      break;
    }

    case "leave": {
      addLanes(reads, "bp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      addLanes(writes, "bp");
      memRead = true;
      stackDelta = "reset-to-bp";
      break;
    }

    case "call": {
      if (d && d.kind !== "label") addOperandReads(reads, d);
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      // Standard Borland/cdecl16 caller-saved registers clobbered by calls.
      for (const r of ["ax", "bx", "cx", "dx", "es"] as const) addLanes(writes, r);
      clobbersFlags = ALL_ARITH_FLAGS;
      memRead = true;
      memWrite = true;
      if (inst.callLayout && inst.callLayout.cleanup === "callee") {
        stackDelta = inst.callLayout.stackBytes;
      }
      if (inst.callPushedCs) stackDelta = (stackDelta as number) + 2;
      break;
    }

    case "jmp": {
      isTerminator = true;
      if (d?.kind === "label") branchTarget = d.label;
      else if (d) {
        addOperandReads(reads, d);
        if (d.kind === "mem") memRead = true;
      }
      break;
    }

    case "jcc": {
      isTerminator = true;
      if (inst.cc) readsFlags = ccRequiredFlags(inst.cc);
      if (d?.kind === "label") branchTarget = d.label;
      break;
    }

    case "ret":
    case "retf": {
      isTerminator = true;
      addLanes(reads, "sp");
      addLanes(reads, "ss");
      addLanes(writes, "sp");
      memRead = true;
      stackDelta = "return";
      break;
    }
  }

  if (inst.encoding?.segOverride) {
    addLanes(reads, inst.encoding.segOverride);
  }
  return Object.freeze({
    readsRegs: Object.freeze([...reads]),
    writesRegs: Object.freeze([...writes]),
    readsFlags,
    writesFlags,
    clobbersFlags,
    memory: memMode(memRead, memWrite),
    stackDelta,
    isTerminator,
    ...(branchTarget !== undefined ? { branchTarget } : {}),
  });
}
