// Independent 16-bit x86 machine-code byte interpreter for CASM v2 semantic testing.
//
// Executes raw assembled Uint8Array bytes produced by assemble.ts (NOT MIR or ASM).
// Supports the complete observed Colonization x86-16 ISA subset:
//   - 8/16-bit ALU + carry/borrow (ADD/ADC/SUB/SBB/AND/OR/XOR/CMP/TEST/INC/DEC/NEG/NOT)
//   - MUL/IMUL (1/2/3-op), DIV/IDIV, CBW/CWD, shifts & rotates (SHL/SHR/SAR/ROL/ROR/RCL/RCR)
//   - MOV, XCHG, LEA, LES, LDS, segment regs (ES/CS/SS/DS), PUSH/POP/PUSHF/POPF, ENTER/LEAVE
//   - String ops (MOVSB/MOVSW/STOSB/STOSW/LODSB/LODSW/SCASB/CMPSB) + REP/REPNE + DF
//   - Control flow (Jcc short/near, JMP short/near/indirect, CALL near/far/indirect, LOOP/JCXZ, RET/RETF)
//   - Port I/O mocks (IN/OUT), explicit DOS/BIOS interrupt mocks, and IRQ flags (CLI/STI/CLC/STC/CMC/CLD/STD)
// Checks hardware invariants on return: BP, SI, DI preserved and exact SP balance.

import type { CallConvention } from "../lib/call-layout.ts";

export interface ExternStubContext {
  regs: Record<"ax" | "bx" | "cx" | "dx" | "si" | "di" | "bp" | "sp", number>;
  readDs8(addr: number): number;
  readDs16(addr: number): number;
  writeDs8(addr: number, val: number): void;
  writeDs16(addr: number, val: number): void;
  readStack16(offsetFromRetAddr: number): number;
}

export interface ExternStub {
  readonly address: number; // code offset of stub trap
  readonly convention: CallConvention;
  readonly stackBytes: number;
  /** Explicit DX:AX returns for long helpers; scalar stubs still poison DX. */
  readonly fn: (ctx: ExternStubContext) => number | { readonly ax: number; readonly dx: number } | void;
}

export type SimInterruptVector = 0x10 | 0x16 | 0x1a | 0x21 | 0x33;
export type SimInterruptRegisters = Readonly<Record<"ax" | "bx" | "cx" | "dx", number>>;

export interface SimCallOptions {
  readonly bytes: Uint8Array;
  readonly convention: CallConvention;
  readonly regArgs?: Readonly<Partial<Record<"ax" | "bx" | "cx" | "dx", number>>>;
  readonly stackArgs?: readonly number[]; // in C left-to-right order (pushed right-to-left)
  readonly dsInit?: ReadonlyMap<number, number>; // byte address -> byte value
  readonly dsWords?: ReadonlyMap<number, number>; // word address -> uint16 value
  /** Optional extra segments (segment selector -> initial byte map) for far pointers! */
  readonly farSegs?: ReadonlyMap<number, ReadonlyMap<number, number>>;
  readonly portIn?: (port: number) => number;
  readonly portOut?: (port: number, value: number) => void;
  /** Model DOS INT 21h function 30h only. No host interrupt is issued. */
  readonly dosGetVersion?: () => number;
  /** Explicit mocks for the supported DOS/BIOS service vectors. No host I/O. */
  readonly interrupts?: Readonly<Partial<Record<SimInterruptVector, (regs: SimInterruptRegisters) => number>>>;
  readonly externs?: readonly ExternStub[];
  readonly maxSteps?: number;
}

export interface SimResult {
  readonly ax: number;
  readonly dx: number;
  readonly al: number;
  readonly ds: Uint8Array;
  readonly farSegs: ReadonlyMap<number, Uint8Array>;
  readonly steps: number;
  readonly regs: Readonly<Record<"ax" | "bx" | "cx" | "dx" | "si" | "di" | "bp" | "sp", number>>;
  readonly flags: { readonly cf: boolean; readonly zf: boolean; readonly sf: boolean; readonly of: boolean; readonly df: boolean; readonly ifFlag: boolean };
}

const u8 = (v: number) => v & 0xff;
const u16 = (v: number) => v & 0xffff;
const s8 = (v: number) => ((v & 0xff) << 24) >> 24;
const s16 = (v: number) => ((v & 0xffff) << 16) >> 16;

export function runX86_16(opts: SimCallOptions): SimResult {
  const code = new Uint8Array(65536);
  code.set(opts.bytes, 0);
  const ds = new Uint8Array(65536);
  const ss = new Uint8Array(65536);

  const SEG_CS = 0x1000;
  const SEG_DS = 0x2000;
  const SEG_SS = 0x3000;

  const segMap = new Map<number, Uint8Array>([
    [SEG_CS, code],
    [SEG_DS, ds],
    [SEG_SS, ss],
  ]);
  const farSegOut = new Map<number, Uint8Array>();
  if (opts.farSegs) {
    for (const [sel, init] of opts.farSegs) {
      const mem = new Uint8Array(65536);
      for (const [a, v] of init) mem[u16(a)] = u8(v);
      segMap.set(u16(sel), mem);
      farSegOut.set(u16(sel), mem);
    }
  }

  if (opts.dsInit) {
    for (const [addr, val] of opts.dsInit) ds[u16(addr)] = u8(val);
  }
  if (opts.dsWords) {
    for (const [addr, val] of opts.dsWords) {
      ds[u16(addr)] = u8(val);
      ds[u16(addr + 1)] = u8(val >> 8);
    }
  }

  const externByAddr = new Map<number, ExternStub>();
  for (const ex of opts.externs ?? []) externByAddr.set(ex.address, ex);

  // Regs: 0=ax, 1=cx, 2=dx, 3=bx, 4=sp, 5=bp, 6=si, 7=di
  const r = new Uint16Array(8);
  // Sregs: 0=es, 1=cs, 2=ss, 3=ds
  const sr = new Uint16Array([SEG_DS, SEG_CS, SEG_SS, SEG_DS]);

  const SENTINEL_BP = 0x4321;
  const SENTINEL_SI = 0x1357;
  const SENTINEL_DI = 0x2468;
  const INIT_SP = 0xff00;
  const RET_SENTINEL_IP = 0xfffe;
  const RET_SENTINEL_CS = 0x1234;

  r[0] = u16(opts.regArgs?.ax ?? 0xaaaa);
  r[1] = u16(opts.regArgs?.cx ?? 0xcccc);
  r[2] = u16(opts.regArgs?.dx ?? 0xdddd);
  r[3] = u16(opts.regArgs?.bx ?? 0xbbbb);
  r[4] = INIT_SP;
  r[5] = SENTINEL_BP;
  r[6] = SENTINEL_SI;
  r[7] = SENTINEL_DI;

  let cf = false;
  let zf = false;
  let sf = false;
  let of = false;
  let df = false;
  let ifFlag = true;
  let ip = 0;

  const packFlags = (): number =>
    (cf ? 0x0001 : 0) | (zf ? 0x0040 : 0) | (sf ? 0x0080 : 0) |
    (ifFlag ? 0x0200 : 0) | (df ? 0x0400 : 0) | (of ? 0x0800 : 0) | 0x0002;
  const unpackFlags = (f: number): void => {
    cf = (f & 0x0001) !== 0;
    zf = (f & 0x0040) !== 0;
    sf = (f & 0x0080) !== 0;
    ifFlag = (f & 0x0200) !== 0;
    df = (f & 0x0400) !== 0;
    of = (f & 0x0800) !== 0;
  };

  const segMem = (sregIdx: number): Uint8Array => {
    const sel = sr[sregIdx & 3];
    let mem = segMap.get(sel);
    if (!mem) {
      mem = new Uint8Array(65536);
      segMap.set(sel, mem);
      farSegOut.set(sel, mem);
    }
    return mem;
  };

  const readSeg8 = (sregIdx: number, addr: number) => segMem(sregIdx)[u16(addr)];
  const writeSeg8 = (sregIdx: number, addr: number, v: number) => {
    if (sr[sregIdx & 3] === SEG_CS) throw new Error("x86_sim: write to CS segment");
    segMem(sregIdx)[u16(addr)] = u8(v);
  };
  const readSeg16 = (sregIdx: number, addr: number) =>
    readSeg8(sregIdx, addr) | (readSeg8(sregIdx, addr + 1) << 8);
  const writeSeg16 = (sregIdx: number, addr: number, v: number) => {
    writeSeg8(sregIdx, addr, v);
    writeSeg8(sregIdx, addr + 1, v >> 8);
  };

  const push16 = (val: number) => {
    r[4] = u16(r[4] - 2);
    writeSeg16(2, r[4], val);
  };
  const pop16 = (): number => {
    const val = readSeg16(2, r[4]);
    r[4] = u16(r[4] + 2);
    return val;
  };

  const stackArgs = opts.stackArgs ?? [];
  for (let i = stackArgs.length - 1; i >= 0; i--) push16(stackArgs[i]);
  const spAfterArgs = r[4];
  const isFar = opts.convention.startsWith("far");
  const isCalleeCleanup = opts.convention.endsWith("callee");
  if (isFar) push16(RET_SENTINEL_CS);
  push16(RET_SENTINEL_IP);

  const getReg8 = (idx: number): number => (idx < 4 ? r[idx] & 0xff : (r[idx - 4] >> 8) & 0xff);
  const setReg8 = (idx: number, v: number): void => {
    if (idx < 4) r[idx] = (r[idx] & 0xff00) | u8(v);
    else r[idx - 4] = (r[idx - 4] & 0x00ff) | (u8(v) << 8);
  };

  const fetch8 = () => { const b = code[ip]; ip = u16(ip + 1); return b; };
  const fetch16 = () => { const lo = fetch8(); const hi = fetch8(); return lo | (hi << 8); };

  interface RmLoc { isReg: boolean; regIdx: number; sregIdx: number; addr: number; }

  const decodeModRm = (segOverride: number | null): { reg: number; rm: RmLoc } => {
    const mrm = fetch8();
    const mod = (mrm >> 6) & 3;
    const reg = (mrm >> 3) & 7;
    const rmBits = mrm & 7;
    if (mod === 3) return { reg, rm: { isReg: true, regIdx: rmBits, sregIdx: 3, addr: 0 } };
    if (mod === 0 && rmBits === 6) {
      const disp = fetch16();
      return { reg, rm: { isReg: false, regIdx: 0, sregIdx: segOverride ?? 3, addr: disp } };
    }
    let ea = 0;
    let defaultSeg = 3; // DS
    switch (rmBits) {
      case 0: ea = r[3] + r[6]; break;
      case 1: ea = r[3] + r[7]; break;
      case 2: ea = r[5] + r[6]; defaultSeg = 2; break;
      case 3: ea = r[5] + r[7]; defaultSeg = 2; break;
      case 4: ea = r[6]; break;
      case 5: ea = r[7]; break;
      case 6: ea = r[5]; defaultSeg = 2; break;
      case 7: ea = r[3]; break;
    }
    if (mod === 1) ea += s8(fetch8());
    else if (mod === 2) ea += s16(fetch16());
    return { reg, rm: { isReg: false, regIdx: 0, sregIdx: segOverride ?? defaultSeg, addr: u16(ea) } };
  };

  const readRm = (loc: RmLoc, wide: boolean) =>
    loc.isReg
      ? wide ? r[loc.regIdx] : getReg8(loc.regIdx)
      : wide ? readSeg16(loc.sregIdx, loc.addr) : readSeg8(loc.sregIdx, loc.addr);

  const writeRm = (loc: RmLoc, wide: boolean, v: number) => {
    if (loc.isReg) {
      if (wide) r[loc.regIdx] = u16(v);
      else setReg8(loc.regIdx, v);
    } else {
      if (wide) writeSeg16(loc.sregIdx, loc.addr, v);
      else writeSeg8(loc.sregIdx, loc.addr, v);
    }
  };

  const setLogicFlags = (val: number, wide: boolean) => {
    const masked = wide ? u16(val) : u8(val);
    zf = masked === 0;
    sf = wide ? (masked & 0x8000) !== 0 : (masked & 0x80) !== 0;
    cf = false;
    of = false;
  };

  const doAlu = (aluOp: number, a: number, b: number, wide: boolean): { res: number; write: boolean } => {
    const mask = wide ? 0xffff : 0xff;
    const signBit = wide ? 0x8000 : 0x80;
    const ua = a & mask;
    const ub = b & mask;
    const cin = cf ? 1 : 0;
    let res = 0;
    let write = true;
    switch (aluOp) {
      case 0: case 2: {
        const c = aluOp === 2 ? cin : 0;
        const full = ua + ub + c;
        res = full & mask;
        cf = full > mask;
        of = (((ua ^ res) & (ub ^ res)) & signBit) !== 0;
        zf = res === 0;
        sf = (res & signBit) !== 0;
        break;
      }
      case 1: res = (ua | ub) & mask; setLogicFlags(res, wide); break;
      case 4: res = (ua & ub) & mask; setLogicFlags(res, wide); break;
      case 6: res = (ua ^ ub) & mask; setLogicFlags(res, wide); break;
      case 3: case 5: case 7: {
        const c = aluOp === 3 ? cin : 0;
        const full = ua - ub - c;
        res = full & mask;
        cf = full < 0;
        of = (((ua ^ ub) & (ua ^ res)) & signBit) !== 0;
        zf = res === 0;
        sf = (res & signBit) !== 0;
        if (aluOp === 7) write = false;
        break;
      }
    }
    return { res, write };
  };

  const evalCc = (cc: number): boolean => {
    switch (cc & 0xf) {
      case 0x0: return of; case 0x1: return !of;
      case 0x2: return cf; case 0x3: return !cf;
      case 0x4: return zf; case 0x5: return !zf;
      case 0x6: return cf || zf; case 0x7: return !cf && !zf;
      case 0x8: return sf; case 0x9: return !sf;
      case 0xc: return sf !== of; case 0xd: return sf === of;
      case 0xe: return zf || sf !== of; case 0xf: return !zf && sf === of;
      default: throw new Error(`x86_sim: unsupported cc 0x${cc.toString(16)}`);
    }
  };

  const doShift = (shfOp: number, val: number, count: number, wide: boolean): number => {
    const cnt = count & 0x1f;
    if (cnt === 0) return wide ? u16(val) : u8(val);
    const bits = wide ? 16 : 8;
    const mask = wide ? 0xffff : 0xff;
    const signBit = wide ? 0x8000 : 0x80;
    let v = val & mask;
    let lastOut = cf;
    for (let i = 0; i < cnt; i++) {
      if (shfOp === 0) { // ROL
        lastOut = (v & signBit) !== 0;
        v = ((v << 1) | (lastOut ? 1 : 0)) & mask;
      } else if (shfOp === 1) { // ROR
        lastOut = (v & 1) !== 0;
        v = (v >>> 1) | (lastOut ? signBit : 0);
      } else if (shfOp === 2) { // RCL
        const oldCf = lastOut ? 1 : 0;
        lastOut = (v & signBit) !== 0;
        v = ((v << 1) | oldCf) & mask;
      } else if (shfOp === 3) { // RCR
        const oldCf = lastOut ? signBit : 0;
        lastOut = (v & 1) !== 0;
        v = (v >>> 1) | oldCf;
      } else if (shfOp === 4 || shfOp === 6) { // SHL/SAL
        lastOut = (v & signBit) !== 0;
        v = (v << 1) & mask;
      } else if (shfOp === 5) { // SHR
        lastOut = (v & 1) !== 0;
        v = v >>> 1;
      } else if (shfOp === 7) { // SAR
        lastOut = (v & 1) !== 0;
        v = (v >>> 1) | (v & signBit);
      }
    }
    cf = lastOut;
    if (shfOp >= 4) {
      zf = v === 0;
      sf = (v & signBit) !== 0;
    }
    if (cnt === 1) {
      if (shfOp === 0 || shfOp === 2 || shfOp === 4 || shfOp === 6) of = ((v & signBit) !== 0) !== cf;
      else if (shfOp === 5) of = (val & signBit) !== 0;
      else if (shfOp === 7) of = false;
      else of = (((v & signBit) !== 0) !== ((v & (signBit >> 1)) !== 0));
    }
    return v & ((1 << bits) - 1);
  };

  const maxSteps = opts.maxSteps ?? 200000;
  let steps = 0;

  while (steps < maxSteps) {
    if (ip === RET_SENTINEL_IP) {
      if (r[5] !== SENTINEL_BP) throw new Error(`x86_sim: BP clobbered (got 0x${r[5].toString(16)}, expected 0x${SENTINEL_BP.toString(16)})`);
      if (r[6] !== SENTINEL_SI) throw new Error(`x86_sim: SI clobbered (got 0x${r[6].toString(16)}, expected 0x${SENTINEL_SI.toString(16)})`);
      if (r[7] !== SENTINEL_DI) throw new Error(`x86_sim: DI clobbered (got 0x${r[7].toString(16)}, expected 0x${SENTINEL_DI.toString(16)})`);
      const expectedSp = isCalleeCleanup ? INIT_SP : spAfterArgs;
      if (r[4] !== expectedSp) {
        throw new Error(`x86_sim: SP mismatch on return (got 0x${r[4].toString(16)}, expected 0x${expectedSp.toString(16)})`);
      }
      return {
        ax: r[0], dx: r[2], al: r[0] & 0xff, ds, farSegs: farSegOut, steps,
        regs: { ax: r[0], cx: r[1], dx: r[2], bx: r[3], sp: r[4], bp: r[5], si: r[6], di: r[7] },
        flags: { cf, zf, sf, of, df, ifFlag },
      };
    }

    const stub = externByAddr.get(ip);
    if (stub) {
      const retIp = pop16();
      if (stub.convention.startsWith("far")) pop16();
      const spAtStubArgs = r[4];
      const ctx: ExternStubContext = {
        regs: { ax: r[0], cx: r[1], dx: r[2], bx: r[3], sp: r[4], bp: r[5], si: r[6], di: r[7] },
        readDs8: (a) => ds[u16(a)],
        readDs16: (a) => readSeg16(3, a),
        writeDs8: (a, v) => { ds[u16(a)] = u8(v); },
        writeDs16: (a, v) => writeSeg16(3, a, v),
        readStack16: (off) => readSeg16(2, u16(spAtStubArgs + off)),
      };
      const retVal = stub.fn(ctx);
      r[0] = typeof retVal === "object" ? u16(retVal.ax) : retVal !== undefined ? u16(retVal) : 0x5a5a;
      r[1] = 0x5c5c;
      r[2] = typeof retVal === "object" ? u16(retVal.dx) : 0x5d5d;
      r[3] = 0x5b5b;
      sr[0] = 0xeeee; // clobber ES across call!
      if (stub.convention.endsWith("callee")) r[4] = u16(r[4] + stub.stackBytes);
      ip = retIp;
      steps++;
      continue;
    }

    steps++;
    let segOvr: number | null = null;
    let rep: 0 | 0xf2 | 0xf3 = 0;
    let op = fetch8();
    while (op === 0x26 || op === 0x2e || op === 0x36 || op === 0x3e || op === 0xf2 || op === 0xf3) {
      if (op === 0x26) segOvr = 0; // ES
      else if (op === 0x2e) segOvr = 1; // CS
      else if (op === 0x36) segOvr = 2; // SS
      else if (op === 0x3e) segOvr = 3; // DS
      else rep = op;
      op = fetch8();
    }

    // PUSH/POP sreg
    if (op === 0x06) { push16(sr[0]); continue; }
    if (op === 0x07) { sr[0] = pop16(); continue; }
    if (op === 0x0e) { push16(sr[1]); continue; }
    if (op === 0x16) { push16(sr[2]); continue; }
    if (op === 0x17) { sr[2] = pop16(); continue; }
    if (op === 0x1e) { push16(sr[3]); continue; }
    if (op === 0x1f) { sr[3] = pop16(); continue; }

    // Standard ALU (0x00..0x3D)
    if (op < 0x40 && (op & 7) <= 5) {
      const aluOp = (op >> 3) & 7;
      const sub = op & 7;
      const wide = (sub & 1) === 1;
      if (sub === 0 || sub === 1) {
        const { reg, rm } = decodeModRm(segOvr);
        const { res, write } = doAlu(aluOp, readRm(rm, wide), wide ? r[reg] : getReg8(reg), wide);
        if (write) writeRm(rm, wide, res);
      } else if (sub === 2 || sub === 3) {
        const { reg, rm } = decodeModRm(segOvr);
        const { res, write } = doAlu(aluOp, wide ? r[reg] : getReg8(reg), readRm(rm, wide), wide);
        if (write) { if (wide) r[reg] = u16(res); else setReg8(reg, res); }
      } else {
        const { res, write } = doAlu(aluOp, wide ? r[0] : getReg8(0), wide ? fetch16() : fetch8(), wide);
        if (write) { if (wide) r[0] = u16(res); else setReg8(0, res); }
      }
      continue;
    }

    // INC/DEC r16 (0x40..0x4F)
    if (op >= 0x40 && op <= 0x4f) {
      const reg = op & 7;
      const savedCf: boolean = cf;
      const { res } = doAlu(op >= 0x48 ? 5 : 0, r[reg], 1, true);
      r[reg] = u16(res);
      cf = savedCf;
      continue;
    }

    // PUSH/POP r16 (0x50..0x5F)
    if (op >= 0x50 && op <= 0x57) { push16(r[op & 7]); continue; }
    if (op >= 0x58 && op <= 0x5f) { r[op & 7] = pop16(); continue; }
    if (op === 0x68) { push16(fetch16()); continue; }
    if (op === 0x6a) { push16(u16(s8(fetch8()))); continue; }

    // IMUL 3-op (0x69 / 0x6B)
    if (op === 0x69 || op === 0x6b) {
      const { reg, rm } = decodeModRm(segOvr);
      const prod = s16(readRm(rm, true)) * (op === 0x6b ? s8(fetch8()) : s16(fetch16()));
      r[reg] = u16(prod);
      cf = of = prod < -32768 || prod > 32767;
      continue;
    }

    // Jcc short (0x70..0x7F)
    if (op >= 0x70 && op <= 0x7f) {
      const rel = s8(fetch8());
      if (evalCc(op & 0xf)) ip = u16(ip + rel);
      continue;
    }

    // 0x0F two-byte opcodes
    if (op === 0x0f) {
      const op2 = fetch8();
      if (op2 >= 0x80 && op2 <= 0x8f) {
        const rel = s16(fetch16());
        if (evalCc(op2 & 0xf)) ip = u16(ip + rel);
        continue;
      }
      if (op2 === 0xaf) {
        const { reg, rm } = decodeModRm(segOvr);
        const prod = s16(r[reg]) * s16(readRm(rm, true));
        r[reg] = u16(prod);
        cf = of = prod < -32768 || prod > 32767;
        continue;
      }
      throw new Error(`x86_sim: unsupported 0F opcode 0x${op2.toString(16)}`);
    }

    // Group 1 ALU r/m, imm (0x80, 0x81, 0x83)
    if (op === 0x80 || op === 0x81 || op === 0x83) {
      const { reg: aluOp, rm } = decodeModRm(segOvr);
      const wide = op !== 0x80;
      const imm = op === 0x81 ? fetch16() : op === 0x83 ? u16(s8(fetch8())) : fetch8();
      const { res, write } = doAlu(aluOp, readRm(rm, wide), imm, wide);
      if (write) writeRm(rm, wide, res);
      continue;
    }

    // TEST r/m, r (0x84, 0x85)
    if (op === 0x84 || op === 0x85) {
      const wide = op === 0x85;
      const { reg, rm } = decodeModRm(segOvr);
      setLogicFlags(readRm(rm, wide) & (wide ? r[reg] : getReg8(reg)), wide);
      continue;
    }

    // XCHG r/m, r (0x86, 0x87)
    if (op === 0x86 || op === 0x87) {
      const wide = op === 0x87;
      const { reg, rm } = decodeModRm(segOvr);
      const a = readRm(rm, wide);
      const b = wide ? r[reg] : getReg8(reg);
      writeRm(rm, wide, b);
      if (wide) r[reg] = u16(a); else setReg8(reg, a);
      continue;
    }

    // MOV r/m <-> r (0x88..0x8B)
    if (op >= 0x88 && op <= 0x8b) {
      const wide = (op & 1) === 1;
      const dir = (op & 2) !== 0;
      const { reg, rm } = decodeModRm(segOvr);
      if (dir) {
        const v = readRm(rm, wide);
        if (wide) r[reg] = u16(v); else setReg8(reg, v);
      } else {
        writeRm(rm, wide, wide ? r[reg] : getReg8(reg));
      }
      continue;
    }

    // MOV r/m16, sreg (0x8C) and MOV sreg, r/m16 (0x8E)
    if (op === 0x8c) { const { reg, rm } = decodeModRm(segOvr); writeRm(rm, true, sr[reg & 3]); continue; }
    if (op === 0x8e) { const { reg, rm } = decodeModRm(segOvr); sr[reg & 3] = readRm(rm, true); continue; }

    // LEA (0x8D)
    if (op === 0x8d) {
      const { reg, rm } = decodeModRm(segOvr);
      if (rm.isReg) throw new Error("x86_sim: LEA with register operand");
      r[reg] = u16(rm.addr);
      continue;
    }

    // POP r/m16 (0x8F)
    if (op === 0x8f) { const { rm } = decodeModRm(segOvr); writeRm(rm, true, pop16()); continue; }

    // NOP / XCHG AX, r16 (0x90..0x97)
    if (op >= 0x90 && op <= 0x97) {
      const reg = op & 7;
      if (reg !== 0) { const tmp = r[0]; r[0] = r[reg]; r[reg] = tmp; }
      continue;
    }

    // CBW / CWD / PUSHF / POPF
    if (op === 0x98) { r[0] = u16(s8(r[0] & 0xff)); continue; }
    if (op === 0x99) { r[2] = (r[0] & 0x8000) ? 0xffff : 0x0000; continue; }
    if (op === 0x9c) { push16(packFlags()); continue; }
    if (op === 0x9d) { unpackFlags(pop16()); continue; }

    // MOV AL/AX <-> [moffs16] (0xA0..0xA3)
    if (op >= 0xa0 && op <= 0xa3) {
      const addr = fetch16();
      const seg = segOvr ?? 3;
      if (op === 0xa0) setReg8(0, readSeg8(seg, addr));
      else if (op === 0xa1) r[0] = readSeg16(seg, addr);
      else if (op === 0xa2) writeSeg8(seg, addr, getReg8(0));
      else writeSeg16(seg, addr, r[0]);
      continue;
    }

    // String operations (0xA4..0xAF except A8/A9)
    if (op === 0xa4 || op === 0xa5 || op === 0xa6 || op === 0xa7 ||
        op === 0xaa || op === 0xab || op === 0xac || op === 0xad || op === 0xae || op === 0xaf) {
      const wide = (op & 1) === 1;
      const step = (df ? -1 : 1) * (wide ? 2 : 1);
      const srcSeg = segOvr ?? 3;
      const isCmpOrScas = op === 0xa6 || op === 0xa7 || op === 0xae || op === 0xaf;
      const runOnce = () => {
        if (op === 0xa4 || op === 0xa5) {
          if (wide) writeSeg16(0, r[7], readSeg16(srcSeg, r[6]));
          else writeSeg8(0, r[7], readSeg8(srcSeg, r[6]));
          r[6] = u16(r[6] + step); r[7] = u16(r[7] + step);
        } else if (op === 0xaa || op === 0xab) {
          if (wide) writeSeg16(0, r[7], r[0]); else writeSeg8(0, r[7], getReg8(0));
          r[7] = u16(r[7] + step);
        } else if (op === 0xac || op === 0xad) {
          if (wide) r[0] = readSeg16(srcSeg, r[6]); else setReg8(0, readSeg8(srcSeg, r[6]));
          r[6] = u16(r[6] + step);
        } else if (op === 0xae || op === 0xaf) {
          const a = wide ? r[0] : getReg8(0);
          const b = wide ? readSeg16(0, r[7]) : readSeg8(0, r[7]);
          doAlu(7, a, b, wide);
          r[7] = u16(r[7] + step);
        } else if (op === 0xa6 || op === 0xa7) {
          const a = wide ? readSeg16(srcSeg, r[6]) : readSeg8(srcSeg, r[6]);
          const b = wide ? readSeg16(0, r[7]) : readSeg8(0, r[7]);
          doAlu(7, a, b, wide);
          r[6] = u16(r[6] + step); r[7] = u16(r[7] + step);
        }
      };
      if (rep === 0) {
        runOnce();
      } else {
        while (r[1] !== 0) {
          runOnce();
          r[1] = u16(r[1] - 1);
          if (isCmpOrScas) {
            if (rep === 0xf3 && !zf) break;
            if (rep === 0xf2 && zf) break;
          }
        }
      }
      continue;
    }

    // TEST AL/AX, imm (0xA8, 0xA9)
    if (op === 0xa8 || op === 0xa9) {
      const wide = op === 0xa9;
      setLogicFlags((wide ? r[0] : getReg8(0)) & (wide ? fetch16() : fetch8()), wide);
      continue;
    }

    // MOV r, imm (0xB0..0xBF)
    if (op >= 0xb0 && op <= 0xb7) { setReg8(op & 7, fetch8()); continue; }
    if (op >= 0xb8 && op <= 0xbf) { r[op & 7] = fetch16(); continue; }

    // Shifts & rotates (0xC0, 0xC1, 0xD0..0xD3)
    if (op === 0xc0 || op === 0xc1 || (op >= 0xd0 && op <= 0xd3)) {
      const wide = (op & 1) === 1;
      const { reg: shfOp, rm } = decodeModRm(segOvr);
      const cnt = (op === 0xc0 || op === 0xc1) ? fetch8() : (op === 0xd2 || op === 0xd3) ? getReg8(1) : 1;
      writeRm(rm, wide, doShift(shfOp, readRm(rm, wide), cnt, wide));
      continue;
    }

    // RET / RETF (0xC2, 0xC3, 0xCA, 0xCB)
    if (op === 0xc3) { ip = pop16(); continue; }
    if (op === 0xc2) { const n = fetch16(); ip = pop16(); r[4] = u16(r[4] + n); continue; }
    if (op === 0xcb) { ip = pop16(); pop16(); continue; }
    if (op === 0xca) { const n = fetch16(); ip = pop16(); pop16(); r[4] = u16(r[4] + n); continue; }

    // LES / LDS (0xC4, 0xC5)
    if (op === 0xc4 || op === 0xc5) {
      const { reg, rm } = decodeModRm(segOvr);
      if (rm.isReg) throw new Error("x86_sim: LES/LDS requires memory operand");
      r[reg] = readSeg16(rm.sregIdx, rm.addr);
      sr[op === 0xc4 ? 0 : 3] = readSeg16(rm.sregIdx, u16(rm.addr + 2));
      continue;
    }

    // MOV r/m, imm (0xC6, 0xC7)
    if (op === 0xc6 || op === 0xc7) {
      const wide = op === 0xc7;
      const { rm } = decodeModRm(segOvr);
      writeRm(rm, wide, wide ? fetch16() : fetch8());
      continue;
    }

    // ENTER / LEAVE (0xC8, 0xC9)
    if (op === 0xc8) {
      const allocSize = fetch16();
      const nesting = fetch8();
      if (nesting !== 0) throw new Error("x86_sim: ENTER nesting > 0 unsupported");
      push16(r[5]);
      r[5] = r[4];
      r[4] = u16(r[4] - allocSize);
      continue;
    }
    if (op === 0xc9) { r[4] = r[5]; r[5] = pop16(); continue; }

    // LOOPNZ / LOOPZ / LOOP / JCXZ (0xE0..0xE3)
    if (op >= 0xe0 && op <= 0xe3) {
      const rel = s8(fetch8());
      if (op === 0xe3) {
        if (r[1] === 0) ip = u16(ip + rel);
      } else {
        r[1] = u16(r[1] - 1);
        const take = op === 0xe2 ? r[1] !== 0 : op === 0xe1 ? (r[1] !== 0 && zf) : (r[1] !== 0 && !zf);
        if (take) ip = u16(ip + rel);
      }
      continue;
    }

    // Model only explicitly supplied mocks for the supported DOS/BIOS
    // vectors, or the legacy restricted DOS-version mock.
    if (op === 0xcd) {
      const vector = fetch8();
      const service = getReg8(4); // AH
      const allowed = vector === 0x10 || vector === 0x16 || vector === 0x1a || vector === 0x21 || vector === 0x33;
      const mock = allowed ? opts.interrupts?.[vector] : undefined;
      const getVersion = vector === 0x21 && service === 0x30 ? opts.dosGetVersion : undefined;
      if (!mock && !getVersion)
        throw new Error(`unsupported simulated interrupt vector=${vector.toString(16)} service=${service.toString(16)}`);
      const result = mock ? mock({ ax: r[0], bx: r[3], cx: r[1], dx: r[2] }) : getVersion!();
      if (!Number.isInteger(result) || result < 0 || result > 0xffff)
        throw new Error("DOS/BIOS interrupt callback must return a 16-bit AX value");
      r[0] = result;
      // Stress the compiler's conservative service-clobber contract: these
      // values are not C outputs and must not be read as preserved state.
      r[3] = 0x9b17;
      r[1] = 0x7c29;
      r[2] = 0x4d3b;
      sr[0] = 0x7777;
      cf = true; zf = false; sf = true; of = false;
      continue;
    }

    // IN / OUT (0xE4..0xE7, 0xEC..0xEF)
    if (op === 0xe4 || op === 0xe6 || op === 0xec || op === 0xee) {
      const port = (op === 0xe4 || op === 0xe6) ? fetch8() : r[2];
      if (op === 0xe4 || op === 0xec) {
        setReg8(0, opts.portIn ? opts.portIn(port) : 0);
      } else {
        opts.portOut?.(port, getReg8(0));
      }
      continue;
    }

    // CALL rel16 (0xE8), JMP rel16 (0xE9), JMP rel8 (0xEB)
    if (op === 0xe8) { const rel = s16(fetch16()); push16(ip); ip = u16(ip + rel); continue; }
    // CALL ptr16:16 (0x9A). Like indirect far CALL, external traps are
    // indexed by offset; executable test bytes are mapped at SEG_CS only.
    if (op === 0x9a) {
      const target = fetch16(), segment = fetch16();
      if (!externByAddr.has(target) && segment !== sr[1]) throw new Error("x86_sim: far immediate target is not mapped");
      push16(sr[1]); push16(ip);
      ip = target;
      continue;
    }
    if (op === 0xe9) { const rel = s16(fetch16()); ip = u16(ip + rel); continue; }
    if (op === 0xeb) { const rel = s8(fetch8()); ip = u16(ip + rel); continue; }

    // Flag ops (0xF5, 0xF8..0xFD)
    if (op === 0xf5) { cf = !cf; continue; }
    if (op === 0xf8) { cf = false; continue; }
    if (op === 0xf9) { cf = true; continue; }
    if (op === 0xfa) { ifFlag = false; continue; }
    if (op === 0xfb) { ifFlag = true; continue; }
    if (op === 0xfc) { df = false; continue; }
    if (op === 0xfd) { df = true; continue; }

    // Group 3: TEST imm, NOT, NEG, MUL, IMUL, DIV, IDIV (0xF6, 0xF7)
    if (op === 0xf6 || op === 0xf7) {
      const wide = op === 0xf7;
      const { reg: g, rm } = decodeModRm(segOvr);
      const val = readRm(rm, wide);
      if (g === 0) {
        setLogicFlags(val & (wide ? fetch16() : fetch8()), wide);
      } else if (g === 2) {
        writeRm(rm, wide, ~val);
      } else if (g === 3) {
        const { res } = doAlu(5, 0, val, wide);
        writeRm(rm, wide, res);
        cf = val !== 0;
      } else if (g === 4) {
        if (wide) {
          const prod = r[0] * val;
          r[0] = u16(prod); r[2] = u16(prod >>> 16);
          cf = of = r[2] !== 0;
        } else {
          const prod = getReg8(0) * val;
          r[0] = u16(prod); cf = of = (r[0] >> 8) !== 0;
        }
      } else if (g === 5) {
        if (wide) {
          const prod = s16(r[0]) * s16(val);
          r[0] = u16(prod); r[2] = u16((prod >> 16) & 0xffff);
          cf = of = prod < -32768 || prod > 32767;
        } else {
          const prod = s8(getReg8(0)) * s8(val);
          r[0] = u16(prod); cf = of = prod < -128 || prod > 127;
        }
      } else if (g === 6) {
        if (val === 0) throw new Error("x86_sim: divide by zero");
        if (wide) {
          const num = (r[2] * 65536) + r[0];
          const q = Math.trunc(num / val);
          const rem = num % val;
          if (q > 0xffff) throw new Error("x86_sim: unsigned div overflow");
          r[0] = u16(q); r[2] = u16(rem);
        } else {
          const q = Math.trunc(r[0] / val);
          const rem = r[0] % val;
          if (q > 0xff) throw new Error("x86_sim: unsigned byte div overflow");
          setReg8(0, q); setReg8(4, rem);
        }
      } else if (g === 7) {
        if (wide) {
          const d = s16(val);
          if (d === 0) throw new Error("x86_sim: signed divide by zero");
          const num = ((s16(r[2]) * 65536) + r[0]);
          const q = Math.trunc(num / d);
          const rem = num - q * d;
          if (q < -32768 || q > 32767) throw new Error("x86_sim: signed div overflow");
          r[0] = u16(q); r[2] = u16(rem);
        } else {
          const d = s8(val);
          if (d === 0) throw new Error("x86_sim: signed byte divide by zero");
          const num = s16(r[0]);
          const q = Math.trunc(num / d);
          const rem = num - q * d;
          if (q < -128 || q > 127) throw new Error("x86_sim: signed byte div overflow");
          setReg8(0, q); setReg8(4, rem);
        }
      } else {
        throw new Error(`x86_sim: unsupported F6/F7 group ${g}`);
      }
      continue;
    }

    // Group 4/5: INC/DEC/CALL/JMP/PUSH r/m (0xFE, 0xFF)
    if (op === 0xfe || op === 0xff) {
      const wide = op === 0xff;
      const { reg: g, rm } = decodeModRm(segOvr);
      if (g === 0 || g === 1) {
        const savedCf: boolean = cf;
        const { res } = doAlu(g === 1 ? 5 : 0, readRm(rm, wide), 1, wide);
        writeRm(rm, wide, res);
        cf = savedCf;
      } else if (g === 2 && wide) {
        const tgt = readRm(rm, true);
        push16(ip);
        ip = tgt;
      } else if (g === 3 && wide && !rm.isReg) {
        const tgt = readRm(rm,true), seg = readSeg16(rm.sregIdx,u16(rm.addr+2));
        push16(sr[1]); push16(ip);
        // As for immediate far calls, externally simulated callbacks are keyed
        // by offset; local executable bytes always belong to the code segment.
        if (!externByAddr.has(tgt) && seg !== sr[1]) throw new Error("x86_sim: far indirect target is not mapped");
        ip = tgt;
      } else if (g === 4 && wide) {
        ip = readRm(rm, true);
      } else if (g === 6 && wide) {
        push16(readRm(rm, true));
      } else {
        throw new Error(`x86_sim: unsupported FE/FF group ${g}`);
      }
      continue;
    }

    throw new Error(`x86_sim: unsupported opcode 0x${op.toString(16)} at ip=0x${(ip - 1).toString(16)}`);
  }

  throw new Error(`x86_sim: exceeded ${maxSteps} steps (possible infinite loop at ip=0x${ip.toString(16)})`);
}
