// Exhaustive Observed-Gameplay ISA Compatibility Proof for CASM v2.
//
// Reads ALL 14,903 unique in-image PCs executed during real Colonization gameplay
// (var/trace-c-probe/continuous/traces/boot-to-isabella.ctrace) against the exact
// 123,493-byte load image, decodes EVERY observed x86-16 instruction into a typed
// CASM v2 MirInst, validates its effects in x86_table.ts (describeMirInst),
// formats it via emit.ts (formatMirInst), assembles it via assemble.ts, and
// asserts 100.00% byte-for-byte identity across ALL 14,903 observed instructions.

import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import { resolve, dirname } from "node:path";
import { fileURLToPath } from "node:url";
import { assemble } from "../lib/assemble.ts";
import type { Reg16, SegReg } from "../lib/segmented-ir.ts";
import type { ConditionCode, MirEncoding, MirInst, MirMemOperand, MirOpcode, MirOperand, Reg8 } from "../lib/v2/ir.ts";
import { formatMirInst } from "../lib/v2/emit.ts";
import { describeMirInst, validateMirEffectiveAddress } from "../lib/v2/x86_table.ts";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../../..");
const TRACE_PATH = resolve(ROOT, "var/trace-c-probe/continuous/traces/boot-to-isabella.ctrace");
const IMAGE_PATH = resolve(ROOT, "out/VICEROY.bin");
const LOAD_BASE = 33344;

const R16: readonly Reg16[] = ["ax", "cx", "dx", "bx", "sp", "bp", "si", "di"];
const R8: readonly Reg8[] = ["al", "cl", "dl", "bl", "ah", "ch", "dh", "bh"];
const SREG: readonly SegReg[] = ["es", "cs", "ss", "ds"];
const ALU_OPS: readonly MirOpcode[] = ["add", "or", "adc", "sbb", "and", "sub", "xor", "cmp"];
const SHF_OPS: readonly MirOpcode[] = ["rol", "ror", "rcl", "rcr", "shl", "shr", "shl", "sar"];
const CCS: readonly ConditionCode[] = [
  "o", "no", "b", "ae", "e", "ne", "be", "a", "s", "ns", "e", "ne", "l", "ge", "le", "g",
];

function s8(v: number): number { return ((v & 0xff) << 24) >> 24; }
function s16(v: number): number { return ((v & 0xffff) << 16) >> 16; }

function readObservedOffsets(tracePath: string, imageSize: number): number[] {
  const buf = readFileSync(tracePath);
  assert.equal(buf.subarray(0, 8).toString("ascii"), "COLTRACE");
  const version = buf.readUInt32LE(8);
  assert.equal(version, 5);
  const na = buf.readUInt32LE(12);
  const nt = buf.readUInt32LE(16);
  const ni = buf.readUInt32LE(20);
  const start = 28 + na * 32 + nt * 524;
  const seen = new Set<number>();
  for (let i = 0; i < ni; i++) {
    const off = start + i * 24;
    const pc = buf.readUInt32LE(off);
    const hits = buf.readBigUInt64LE(off + 16);
    if (hits > 0n) {
      const imgOff = pc - LOAD_BASE;
      if (imgOff >= 0 && imgOff < imageSize) seen.add(imgOff);
    }
  }
  return [...seen].sort((a, b) => a - b);
}

interface Decoded {
  inst: MirInst;
  length: number;
  relTarget?: number; // signed displacement from end of instruction
}

function decodeModRm(
  img: Uint8Array,
  pos: number,
  width: 1 | 2,
  segOvr: SegReg | undefined,
): { reg: number; rm: MirOperand; nextPos: number } {
  const mrm = img[pos++];
  const mod = (mrm >> 6) & 3;
  const reg = (mrm >> 3) & 7;
  const rmBits = mrm & 7;
  if (mod === 3) {
    return {
      reg,
      rm: width === 2 ? { kind: "reg16", reg: R16[rmBits] } : { kind: "reg8", reg: R8[rmBits] },
      nextPos: pos,
    };
  }
  if (mod === 0 && rmBits === 6) {
    const disp = img[pos] | (img[pos + 1] << 8);
    pos += 2;
    const mem: MirMemOperand = { kind: "mem", width, disp, ...(segOvr ? { seg: segOvr } : {}) };
    return { reg, rm: mem, nextPos: pos };
  }
  let base: MirMemOperand["base"];
  let index: MirMemOperand["index"];
  switch (rmBits) {
    case 0: base = "bx"; index = "si"; break;
    case 1: base = "bx"; index = "di"; break;
    case 2: base = "bp"; index = "si"; break;
    case 3: base = "bp"; index = "di"; break;
    case 4: base = "si"; break;
    case 5: base = "di"; break;
    case 6: base = "bp"; break;
    case 7: base = "bx"; break;
  }
  let disp = 0;
  let dispWidth: 1 | 2 | undefined;
  if (mod === 1) {
    disp = s8(img[pos++]);
    if (disp === 0 && !(rmBits === 6)) dispWidth = 1;
  } else if (mod === 2) {
    disp = s16(img[pos] | (img[pos + 1] << 8));
    pos += 2;
    if (disp >= -128 && disp <= 127) dispWidth = 2;
  }
  const mem: MirMemOperand = {
    kind: "mem",
    width,
    base,
    ...(index ? { index } : {}),
    disp,
    ...(dispWidth ? { dispWidth } : {}),
    ...(segOvr ? { seg: segOvr } : {}),
  };
  return { reg, rm: mem, nextPos: pos };
}

function decodeObserved(img: Uint8Array, start: number): Decoded {
  let p = start;
  let segOvr: SegReg | undefined;
  let rep: "rep" | "repne" | undefined;
  while (p < img.length) {
    const b = img[p];
    if (b === 0x26) { segOvr = "es"; p++; continue; }
    if (b === 0x2e) { segOvr = "cs"; p++; continue; }
    if (b === 0x36) { segOvr = "ss"; p++; continue; }
    if (b === 0x3e) { segOvr = "ds"; p++; continue; }
    if (b === 0xf2) { rep = "repne"; p++; continue; }
    if (b === 0xf3) { rep = "rep"; p++; continue; }
    break;
  }
  const b0 = img[p++];
  const regOp = (idx: number, wide: boolean): MirOperand =>
    wide ? { kind: "reg16", reg: R16[idx] } : { kind: "reg8", reg: R8[idx] };

  // Segment push/pop (06/07/0E/16/1E/1F)
  const sregPush: Record<number, SegReg> = { 0x06: "es", 0x0e: "cs", 0x16: "ss", 0x1e: "ds" };
  const sregPop: Record<number, SegReg> = { 0x07: "es", 0x17: "ss", 0x1f: "ds" };
  if (b0 in sregPush) return { inst: { op: "push", operands: [{ kind: "sreg", reg: sregPush[b0] }] }, length: p - start };
  if (b0 in sregPop) return { inst: { op: "pop", operands: [{ kind: "sreg", reg: sregPop[b0] }] }, length: p - start };

  // Standard ALU (0x00..0x3D)
  if (b0 < 0x40 && (b0 & 7) <= 5) {
    const op = ALU_OPS[(b0 >> 3) & 7];
    const sub = b0 & 7;
    const wide = (sub & 1) === 1;
    const w: 1 | 2 = wide ? 2 : 1;
    if (sub === 0 || sub === 1) {
      const { reg, rm, nextPos } = decodeModRm(img, p, w, segOvr);
      return { inst: { op, operands: [rm, regOp(reg, wide)] }, length: nextPos - start };
    }
    if (sub === 2 || sub === 3) {
      const { reg, rm, nextPos } = decodeModRm(img, p, w, segOvr);
      const encoding: MirEncoding | undefined = rm.kind !== "mem" ? { dir: "r" } : undefined;
      return { inst: { op, operands: [regOp(reg, wide), rm], ...(encoding ? { encoding } : {}) }, length: nextPos - start };
    }
    const imm = wide ? (img[p] | (img[p + 1] << 8)) : img[p];
    p += wide ? 2 : 1;
    return { inst: { op, operands: [regOp(0, wide), { kind: "imm", value: imm }] }, length: p - start };
  }

  // INC / DEC r16 (0x40..0x4F)
  if (b0 >= 0x40 && b0 <= 0x4f) {
    return { inst: { op: b0 < 0x48 ? "inc" : "dec", operands: [{ kind: "reg16", reg: R16[b0 & 7] }] }, length: p - start };
  }

  // PUSH / POP r16 (0x50..0x5F)
  if (b0 >= 0x50 && b0 <= 0x5f) {
    return { inst: { op: b0 < 0x58 ? "push" : "pop", operands: [{ kind: "reg16", reg: R16[b0 & 7] }] }, length: p - start };
  }

  // PUSH imm16 / imm8 (0x68 / 0x6A)
  if (b0 === 0x68) {
    const v = img[p] | (img[p + 1] << 8); p += 2;
    return { inst: { op: "push", operands: [{ kind: "imm", value: v, width: 2 }] }, length: p - start };
  }
  if (b0 === 0x6a) {
    const v = s8(img[p++]);
    return { inst: { op: "push", operands: [{ kind: "imm", value: v, width: 1 }] }, length: p - start };
  }

  // IMUL 3-op (0x69 / 0x6B)
  if (b0 === 0x69 || b0 === 0x6b) {
    const { reg, rm, nextPos } = decodeModRm(img, p, 2, segOvr);
    p = nextPos;
    const imm = b0 === 0x6b ? s8(img[p++]) : s16(img[p] | (img[p + 1] << 8));
    if (b0 === 0x69) p += 2;
    const encoding: MirEncoding | undefined = b0 === 0x69 && imm >= -128 && imm <= 127 ? { immWidth: 2 } : undefined;
    return { inst: { op: "imul", operands: [{ kind: "reg16", reg: R16[reg] }, rm, { kind: "imm", value: imm }], ...(encoding ? { encoding } : {}) }, length: p - start };
  }

  // OUTSB / OUTSW (0x6E / 0x6F)
  if (b0 === 0x6e || b0 === 0x6f) {
    const encoding: MirEncoding | undefined = (rep || segOvr) ? { ...(rep ? { rep } : {}), ...(segOvr ? { segOverride: segOvr } : {}) } : undefined;
    return { inst: { op: b0 === 0x6e ? "outsb" : "outsw", operands: [], ...(encoding ? { encoding } : {}) }, length: p - start };
  }

  // Jcc short (0x70..0x7F)
  if (b0 >= 0x70 && b0 <= 0x7f) {
    const rel = s8(img[p++]);
    return {
      inst: { op: "jcc", cc: CCS[b0 & 0xf], operands: [{ kind: "label", label: "tgt" }], encoding: { branchWidth: "short" } },
      length: p - start,
      relTarget: rel,
    };
  }

  // Group 1 ALU r/m, imm (0x80, 0x81, 0x83)
  if (b0 === 0x80 || b0 === 0x81 || b0 === 0x83) {
    const w: 1 | 2 = b0 === 0x80 ? 1 : 2;
    const { reg, rm, nextPos } = decodeModRm(img, p, w, segOvr);
    p = nextPos;
    const imm = b0 === 0x81 ? (img[p] | (img[p + 1] << 8)) : b0 === 0x83 ? s8(img[p++]) : img[p++];
    if (b0 === 0x81) p += 2;
    const encoding: MirEncoding | undefined = b0 === 0x83 ? { immWidth: 1 } : b0 === 0x81 ? { immWidth: 2 } : undefined;
    return { inst: { op: ALU_OPS[reg], operands: [rm, { kind: "imm", value: imm }], ...(encoding ? { encoding } : {}) }, length: p - start };
  }

  // TEST r/m, r (0x84, 0x85)
  if (b0 === 0x84 || b0 === 0x85) {
    const wide = b0 === 0x85;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    return { inst: { op: "test", operands: [rm, regOp(reg, wide)] }, length: nextPos - start };
  }

  // XCHG r/m, r (0x86, 0x87)
  if (b0 === 0x86 || b0 === 0x87) {
    const wide = b0 === 0x87;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    return { inst: { op: "xchg", operands: [rm, regOp(reg, wide)] }, length: nextPos - start };
  }

  // MOV r/m, r and r, r/m (0x88..0x8B)
  if (b0 >= 0x88 && b0 <= 0x8b) {
    const wide = (b0 & 1) === 1;
    const dir = (b0 & 2) !== 0;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    const isDirectMoffsAcc = reg === 0 && rm.kind === "mem" && rm.base === undefined && rm.index === undefined;
    if (dir) {
      const encoding: MirEncoding | undefined =
        rm.kind !== "mem" ? { dir: "r" } : isDirectMoffsAcc ? { forceModRm: true } : undefined;
      return { inst: { op: "mov", operands: [regOp(reg, wide), rm], ...(encoding ? { encoding } : {}) }, length: nextPos - start };
    }
    const encoding: MirEncoding | undefined = isDirectMoffsAcc ? { forceModRm: true } : undefined;
    return { inst: { op: "mov", operands: [rm, regOp(reg, wide)], ...(encoding ? { encoding } : {}) }, length: nextPos - start };
  }

  // MOV r/m16, sreg (0x8C) and MOV sreg, r/m16 (0x8E)
  if (b0 === 0x8c || b0 === 0x8e) {
    const { reg, rm, nextPos } = decodeModRm(img, p, 2, segOvr);
    const sr: MirOperand = { kind: "sreg", reg: SREG[reg & 3] };
    return { inst: { op: "mov", operands: b0 === 0x8c ? [rm, sr] : [sr, rm] }, length: nextPos - start };
  }

  // LEA (0x8D)
  if (b0 === 0x8d) {
    const { reg, rm, nextPos } = decodeModRm(img, p, 2, segOvr);
    return { inst: { op: "lea", operands: [{ kind: "reg16", reg: R16[reg] }, rm] }, length: nextPos - start };
  }

  // POP r/m16 (0x8F)
  if (b0 === 0x8f) {
    const { rm, nextPos } = decodeModRm(img, p, 2, segOvr);
    return { inst: { op: "pop", operands: [rm] }, length: nextPos - start };
  }

  // NOP (0x90) / XCHG AX, r16 (0x91..0x97)
  if (b0 === 0x90) return { inst: { op: "nop", operands: [] }, length: p - start };
  if (b0 >= 0x91 && b0 <= 0x97) {
    return { inst: { op: "xchg", operands: [{ kind: "reg16", reg: "ax" }, { kind: "reg16", reg: R16[b0 & 7] }] }, length: p - start };
  }

  // CBW / CWD / PUSHF / POPF
  if (b0 === 0x98) return { inst: { op: "cbw", operands: [] }, length: p - start };
  if (b0 === 0x99) return { inst: { op: "cwd", operands: [] }, length: p - start };
  if (b0 === 0x9c) return { inst: { op: "pushf", operands: [] }, length: p - start };
  if (b0 === 0x9d) return { inst: { op: "popf", operands: [] }, length: p - start };

  // CALL far seg:off (0x9A) / JMP far seg:off (0xEA)
  if (b0 === 0x9a || b0 === 0xea) {
    const off = img[p] | (img[p + 1] << 8);
    const seg = img[p + 2] | (img[p + 3] << 8);
    p += 4;
    return { inst: { op: b0 === 0x9a ? "call" : "jmp", operands: [{ kind: "far", seg, off }] }, length: p - start };
  }

  // MOV AL/AX <-> [moffs16] (0xA0..0xA3)
  if (b0 >= 0xa0 && b0 <= 0xa3) {
    const wide = (b0 & 1) === 1;
    const disp = img[p] | (img[p + 1] << 8); p += 2;
    const mem: MirMemOperand = { kind: "mem", width: wide ? 2 : 1, disp, ...(segOvr ? { seg: segOvr } : {}) };
    const acc = regOp(0, wide);
    return { inst: { op: "mov", operands: b0 <= 0xa1 ? [acc, mem] : [mem, acc] }, length: p - start };
  }

  // String ops (0xA4..0xAF except A8/A9)
  const STR_OPS: Record<number, MirOpcode> = {
    0xa4: "movsb", 0xa5: "movsw", 0xa6: "cmpsb", 0xa7: "cmpsw",
    0xaa: "stosb", 0xab: "stosw", 0xac: "lodsb", 0xad: "lodsw",
    0xae: "scasb", 0xaf: "scasw",
  };
  if (b0 in STR_OPS) {
    const encoding: MirEncoding | undefined = (rep || segOvr) ? { ...(rep ? { rep } : {}), ...(segOvr ? { segOverride: segOvr } : {}) } : undefined;
    return { inst: { op: STR_OPS[b0], operands: [], ...(encoding ? { encoding } : {}) }, length: p - start };
  }

  // TEST AL/AX, imm (0xA8, 0xA9)
  if (b0 === 0xa8 || b0 === 0xa9) {
    const wide = b0 === 0xa9;
    const imm = wide ? (img[p] | (img[p + 1] << 8)) : img[p];
    p += wide ? 2 : 1;
    return { inst: { op: "test", operands: [regOp(0, wide), { kind: "imm", value: imm }] }, length: p - start };
  }

  // MOV r8, imm8 (0xB0..0xB7) / MOV r16, imm16 (0xB8..0xBF)
  if (b0 >= 0xb0 && b0 <= 0xb7) {
    const imm = img[p++];
    return { inst: { op: "mov", operands: [{ kind: "reg8", reg: R8[b0 & 7] }, { kind: "imm", value: imm }] }, length: p - start };
  }
  if (b0 >= 0xb8 && b0 <= 0xbf) {
    const imm = img[p] | (img[p + 1] << 8); p += 2;
    return { inst: { op: "mov", operands: [{ kind: "reg16", reg: R16[b0 & 7] }, { kind: "imm", value: imm }] }, length: p - start };
  }

  // Shifts & rotates (0xC0, 0xC1, 0xD0..0xD3)
  if (b0 === 0xc0 || b0 === 0xc1 || (b0 >= 0xd0 && b0 <= 0xd3)) {
    const wide = (b0 & 1) === 1;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    p = nextPos;
    const cnt: MirOperand = (b0 === 0xc0 || b0 === 0xc1)
      ? { kind: "imm", value: img[p++] }
      : (b0 === 0xd2 || b0 === 0xd3)
        ? { kind: "reg8", reg: "cl" }
        : { kind: "imm", value: 1 };
    return { inst: { op: SHF_OPS[reg], operands: [rm, cnt] }, length: p - start };
  }

  // RET / RETF / IRET / ENTER / LEAVE
  if (b0 === 0xc2) { const n = img[p] | (img[p + 1] << 8); p += 2; return { inst: { op: "ret", operands: [{ kind: "imm", value: n }] }, length: p - start }; }
  if (b0 === 0xc3) return { inst: { op: "ret", operands: [] }, length: p - start };
  if (b0 === 0xca) { const n = img[p] | (img[p + 1] << 8); p += 2; return { inst: { op: "retf", operands: [{ kind: "imm", value: n }] }, length: p - start }; }
  if (b0 === 0xcb) return { inst: { op: "retf", operands: [] }, length: p - start };
  if (b0 === 0xcf) return { inst: { op: "iret", operands: [] }, length: p - start };
  if (b0 === 0xc8) {
    const n = img[p] | (img[p + 1] << 8); const lvl = img[p + 2]; p += 3;
    return { inst: { op: "enter", operands: [{ kind: "imm", value: n }, { kind: "imm", value: lvl }] }, length: p - start };
  }
  if (b0 === 0xc9) return { inst: { op: "leave", operands: [] }, length: p - start };

  // LES / LDS (0xC4, 0xC5)
  if (b0 === 0xc4 || b0 === 0xc5) {
    const { reg, rm, nextPos } = decodeModRm(img, p, 2, segOvr);
    return { inst: { op: b0 === 0xc4 ? "les" : "lds", operands: [{ kind: "reg16", reg: R16[reg] }, rm] }, length: nextPos - start };
  }

  // MOV r/m, imm (0xC6, 0xC7)
  if (b0 === 0xc6 || b0 === 0xc7) {
    const wide = b0 === 0xc7;
    const { rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    p = nextPos;
    const imm = wide ? (img[p] | (img[p + 1] << 8)) : img[p];
    p += wide ? 2 : 1;
    return { inst: { op: "mov", operands: [rm, { kind: "imm", value: imm }] }, length: p - start };
  }

  // INT imm8 (0xCD)
  if (b0 === 0xcd) return { inst: { op: "int", operands: [{ kind: "imm", value: img[p++] }] }, length: p - start };

  // LOOPNZ / LOOPZ / LOOP / JCXZ (0xE0..0xE3)
  if (b0 >= 0xe0 && b0 <= 0xe3) {
    const ops: MirOpcode[] = ["loopnz", "loopz", "loop", "jcxz"];
    const rel = s8(img[p++]);
    return { inst: { op: ops[b0 - 0xe0], operands: [{ kind: "label", label: "tgt" }] }, length: p - start, relTarget: rel };
  }

  // IN / OUT (0xE4..0xE7, 0xEC..0xEF)
  if (b0 === 0xe4 || b0 === 0xe5) { const port = img[p++]; return { inst: { op: "in", operands: [regOp(0, b0 === 0xe5), { kind: "imm", value: port }] }, length: p - start }; }
  if (b0 === 0xe6 || b0 === 0xe7) { const port = img[p++]; return { inst: { op: "out", operands: [{ kind: "imm", value: port }, regOp(0, b0 === 0xe7)] }, length: p - start }; }
  if (b0 === 0xec || b0 === 0xed) return { inst: { op: "in", operands: [regOp(0, b0 === 0xed), { kind: "reg16", reg: "dx" }] }, length: p - start };
  if (b0 === 0xee || b0 === 0xef) return { inst: { op: "out", operands: [{ kind: "reg16", reg: "dx" }, regOp(0, b0 === 0xef)] }, length: p - start };

  // CALL rel16 (0xE8), JMP rel16 (0xE9), JMP rel8 (0xEB)
  if (b0 === 0xe8) {
    const rel = s16(img[p] | (img[p + 1] << 8)); p += 2;
    return { inst: { op: "call", operands: [{ kind: "label", label: ".tgt" }] }, length: p - start, relTarget: rel };
  }
  if (b0 === 0xe9) {
    const rel = s16(img[p] | (img[p + 1] << 8)); p += 2;
    return { inst: { op: "jmp", operands: [{ kind: "label", label: "tgt" }], encoding: { branchWidth: "near" } }, length: p - start, relTarget: rel };
  }
  if (b0 === 0xeb) {
    const rel = s8(img[p++]);
    return { inst: { op: "jmp", operands: [{ kind: "label", label: "tgt" }], encoding: { branchWidth: "short" } }, length: p - start, relTarget: rel };
  }

  // Flag ops (0xF5, 0xF8..0xFD)
  const FLAGS_1B: Record<number, MirOpcode> = {
    0xf5: "cmc", 0xf8: "clc", 0xf9: "stc", 0xfa: "cli", 0xfb: "sti", 0xfc: "cld", 0xfd: "std",
  };
  if (b0 in FLAGS_1B) return { inst: { op: FLAGS_1B[b0], operands: [] }, length: p - start };

  // Group 3: TEST imm, NOT, NEG, MUL, IMUL, DIV, IDIV (0xF6, 0xF7)
  if (b0 === 0xf6 || b0 === 0xf7) {
    const wide = b0 === 0xf7;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    p = nextPos;
    if (reg === 0) {
      const imm = wide ? (img[p] | (img[p + 1] << 8)) : img[p];
      p += wide ? 2 : 1;
      return { inst: { op: "test", operands: [rm, { kind: "imm", value: imm }] }, length: p - start };
    }
    const g3: Record<number, MirOpcode> = { 2: "not", 3: "neg", 4: "mul", 5: "imul", 6: "div", 7: "idiv" };
    assert(reg in g3, `unexpected F6/F7 /${reg}`);
    return { inst: { op: g3[reg], operands: [rm] }, length: p - start };
  }

  // Group 4/5: INC/DEC/CALL/JMP/PUSH (0xFE, 0xFF)
  if (b0 === 0xfe || b0 === 0xff) {
    const wide = b0 === 0xff;
    const { reg, rm, nextPos } = decodeModRm(img, p, wide ? 2 : 1, segOvr);
    const forceModRm = wide && rm.kind === "reg16" && (reg === 0 || reg === 1 || reg === 6);
    if (reg === 0) return { inst: { op: "inc", operands: [rm], ...(forceModRm ? { encoding: { forceModRm: true } } : {}) }, length: nextPos - start };
    if (reg === 1) return { inst: { op: "dec", operands: [rm], ...(forceModRm ? { encoding: { forceModRm: true } } : {}) }, length: nextPos - start };
    if (reg === 2) return { inst: { op: "call", operands: [rm] }, length: nextPos - start };
    if (reg === 3) return { inst: { op: "call", operands: [rm], encoding: { farIndirect: true } }, length: nextPos - start };
    if (reg === 4) return { inst: { op: "jmp", operands: [rm] }, length: nextPos - start };
    if (reg === 5) return { inst: { op: "jmp", operands: [rm], encoding: { farIndirect: true } }, length: nextPos - start };
    if (reg === 6) return { inst: { op: "push", operands: [rm], ...(forceModRm ? { encoding: { forceModRm: true } } : {}) }, length: nextPos - start };
  }

  throw new Error(`unsupported observed opcode 0x${b0.toString(16)} at image offset 0x${start.toString(16)}`);
}

// Assemble one formatted MirInst and extract its exact bytes (handling relative labels).
function reassemble(decoded: Decoded): Uint8Array {
  const text = formatMirInst(decoded.inst);
  if (decoded.relTarget === undefined) {
    return assemble(text + "\n", "<obs>").bytes;
  }
  const rel = decoded.relTarget;
  const len = decoded.length;
  // Place instruction at offset `base`, and `.tgt` at `base + len + rel`!
  const padBefore = rel < 0 ? Math.max(0, -rel - len) : 0;
  let src: string;
  if (rel + len <= 0) {
    // Target is at or before the instruction!
    const gap = -(rel + len);
    src = `.tgt:\n${gap > 0 ? `resb ${gap}\n` : ""}${text}\n`;
    const all = assemble(src, "<obs>").bytes;
    return all.subarray(gap, gap + len);
  } else if (rel >= 0) {
    // Target is at or after the end of the instruction!
    src = `${text}\n${rel > 0 ? `resb ${rel}\n` : ""}.tgt:\n`;
    const all = assemble(src, "<obs>").bytes;
    return all.subarray(0, len);
  } else {
    // Target is inside the instruction itself (impossible in normal code, handle gracefully)
    void padBefore;
    throw new Error(`self-interior relative target rel=${rel} len=${len}`);
  }
}

assert(existsSync(TRACE_PATH), `missing gameplay trace: ${TRACE_PATH}`);
assert(existsSync(IMAGE_PATH), `missing assembled image: ${IMAGE_PATH}`);

const img = readFileSync(IMAGE_PATH);
assert.equal(img.length, 123493, "expected exact 123,493-byte VICEROY load image");

const observed = readObservedOffsets(TRACE_PATH, img.length);
assert.equal(observed.length, 14903, "expected all 14,903 observed in-image gameplay PCs");

let verifiedCount = 0;
let mismatches = 0;
const distinctOpcodes = new Set<MirOpcode>();
const sampleFailures: string[] = [];

for (const off of observed) {
  try {
    const decoded = decodeObserved(img, off);
    distinctOpcodes.add(decoded.inst.op);
    // Validate every memory operand and effect description via x86_table.ts
    for (const op of decoded.inst.operands) {
      if (op.kind === "mem") {
        const eaErr = validateMirEffectiveAddress(op);
        assert.equal(eaErr, undefined, `EA rejected at 0x${off.toString(16)}: ${eaErr}`);
      }
    }
    const eff = describeMirInst(decoded.inst);
    assert(eff !== undefined);

    const expected = img.subarray(off, off + decoded.length);
    const actual = reassemble(decoded);
    if (Buffer.compare(expected, actual) !== 0) {
      mismatches++;
      if (sampleFailures.length < 15) {
        sampleFailures.push(
          `0x${off.toString(16)}: "${formatMirInst(decoded.inst)}" expected=${Buffer.from(expected).toString("hex")} got=${Buffer.from(actual).toString("hex")}`,
        );
      }
    } else {
      verifiedCount++;
    }
  } catch (err) {
    mismatches++;
    if (sampleFailures.length < 15) {
      sampleFailures.push(`0x${off.toString(16)}: ${err instanceof Error ? err.message : String(err)}`);
    }
  }
}

if (mismatches > 0) {
  console.error(`FAIL: ${mismatches} / ${observed.length} observed instructions mismatched:\n` + sampleFailures.join("\n"));
  process.exit(1);
}

console.log(
  `v2 observed gameplay ISA compat: PASS (${verifiedCount}/${observed.length} = 100.00% exact byte roundtrip across ${distinctOpcodes.size} typed MIR opcodes)`,
);
