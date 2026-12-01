// assemble.ts — TypeScript port of basm.c
//
// Two-pass 16-bit x86 assembler.  Accepts the same line syntax as basm:
//   mnem.r dst, src   d=1 encoding (reg is dst)
//   mnem   dst, src   d=0 encoding (rm  is dst)
//   push byte N       6A imm8
//   push word N       68 imm16
//   jcc ADDR          short (2 bytes)
//   jcc near ADDR     0F 8x (4 bytes)
//   jmp short ADDR    EB rel8
//   SPAN name         record start offset
//   ENDSPAN name[,N]  assert byte count
//   REGION name, 0xADDR, N  assert image start and byte count
//   ENDREGION name     finish independent non-callable region
//   db/dw/dd ...      data
//   ; comment line    ignored
//   label:            define label at current offset
//   ; 0x... annotation stripped before assembly, offset checked in pass 2
//
// export assemble(source, fileName?) → { bytes, index, spanMismatches }

// ── types ─────────────────────────────────────────────────────────────────────

const OT_NONE  = 0;
const OT_REG8  = 1;
const OT_REG16 = 2;
const OT_SREG  = 3;
const OT_MEM   = 4;
const OT_IMM   = 5;
const OT_FAR   = 6;

interface Op {
  type:      number;
  reg:       number;   // register index
  // mem fields
  base:      number;   // -1 = none
  idx:       number;   // -1 = none
  disp:      number;
  segOvr:    number;   // -1 = none
  width:     number;   // 0=unknown 1=byte 2=word 3=dword
  dispWord:  boolean;  // force 16-bit displacement
  dispByte:  boolean;  // force 8-bit displacement
  // imm fields
  imm:       number;
  isLbl:     boolean;
  lbl:       string;
  // far fields
  fseg:      number;
  foff:      number;
}

function makeOp(): Op {
  return { type: OT_NONE, reg: 0, base: -1, idx: -1, disp: 0, segOvr: -1,
           width: 0, dispWord: false, dispByte: false,
           imm: 0, isLbl: false, lbl: "", fseg: 0, foff: 0 };
}

export interface SpanInfo {
  name:      string;
  start:     number;  // actual assembled offset
  size:      number;  // actual assembled bytes
  expectedAddr: number;  // expected image offset from <addr> (-1 if not specified)
}

export interface RegionInfo {
  name: string;
  start: number;
  size: number;
  expectedAddr: number;
  expectedSize: number;
}

interface AssembleResult {
  bytes:          Uint8Array;
  /** offset → source line number (1-based) */
  index:          Array<{ offset: number; line: number }>;
  spanMismatches: string[];
  offsetErrors:   string[];
  spans:          SpanInfo[];
  regions:        RegionInfo[];
  cFragments:     Array<{ id: number; start: number; size: number }>;
  generatedFrames:Array<{ id: number; start: number; size: number }>;
}

// ── registers ─────────────────────────────────────────────────────────────────

const R8:  string[] = ["al","cl","dl","bl","ah","ch","dh","bh"];
const R16: string[] = ["ax","cx","dx","bx","sp","bp","si","di"];
const SR:  string[] = ["es","cs","ss","ds","fs","gs"];

function reg8 (s: string): number { const i = R8.findIndex(r => r === s.toLowerCase());  return i; }
function reg16(s: string): number { const i = R16.findIndex(r => r === s.toLowerCase()); return i; }
function sreg (s: string): number { const i = SR.findIndex(r => r === s.toLowerCase());  return i; }

// ── assembler state ───────────────────────────────────────────────────────────

class Assembler {
  private syms    = new Map<string, number>();  // label → offset (defined)
  private symDef  = new Map<string, boolean>(); // label → isDefined
  private out     = new Uint8Array(512 * 1024);
  private pos     = 0;
  private pass    = 0;
  private lineNum = 0;
  private fileName = "<input>";
  private sourceFile = "";   // source file from ; #source directive
  private sourceLine = 0;    // source line from ; #source directive
  private spanStart = new Map<string, number>(); // span name → start offset
  private spanExpectedAddr = new Map<string, number>(); // span name → expected image addr
  private currentSpan = "";                       // current SPAN name (for local label scoping)
  private activeRegion?: Omit<RegionInfo, "size">;
  private regionIds = new Set<string>();
  regions:        RegionInfo[] = [];
  spanMismatches: string[] = [];
  offsetErrors:   string[] = [];
  spans:          SpanInfo[] = [];
  cFragments:     Array<{ id: number; start: number; size: number }> = [];
  private activeCFragment?: { id: number; start: number };
  private cFragmentIds = new Set<number>();
  generatedFrames:Array<{ id: number; start: number; size: number }> = [];
  private activeGeneratedFrame?: { id: number; start: number };
  private generatedFrameIds = new Set<number>();
  index:          Array<{ offset: number; line: number }> = [];
  private idxLastPos  = -1;
  private idxLastLine = -1;

  /** Format location string, including original source file if available. */
  private loc(): string {
    const emit = `${this.fileName}:${this.lineNum}`;
    if (this.sourceFile) return `${emit} (${this.sourceFile}:${this.sourceLine})`;
    return emit;
  }

  private err(msg: string): never {
    throw new Error(`${this.loc()}: ${msg}`);
  }

  private emitByte(b: number): void {
    if (this.pass === 2) this.out[this.pos] = b & 0xFF;
    this.pos++;
  }
  private emitWord(w: number): void { this.emitByte(w & 0xFF); this.emitByte((w >> 8) & 0xFF); }

  private emitRel8(target: number, after: number): void {
    const distance = target - after;
    if (this.pass === 2 && this.activeCFragment && (distance < -128 || distance > 127))
      this.err(`inline C short branch out of range: rel=${distance}`);
    const rel = distance & 0xFFFF;
    const r8  = rel > 127 ? rel - 65536 : rel;
    if (this.pass === 2 && (r8 < -128 || r8 > 127)) {
      process.stderr.write(`${this.loc()}: WARNING short branch out of range: rel=${r8}\n`);
    }
    this.emitByte(r8 & 0xFF);
  }
  private emitRel16(target: number, after: number): void {
    this.emitWord((target - after) & 0xFFFF);
  }

  private markIndex(): void {
    if (this.pass !== 2) return;
    if (this.pos === this.idxLastPos && this.lineNum === this.idxLastLine) return;
    this.index.push({ offset: this.pos, line: this.lineNum });
    this.idxLastPos  = this.pos;
    this.idxLastLine = this.lineNum;
  }

  // Qualify a dot-prefixed label with the current span name so that
  // identical loop label names in different <func> bodies don't collide.
  private qualifyLocal(name: string): string {
    if (name.startsWith(".")) {
      // '@' cannot occur in source labels, so a region cannot share a
      // symbol accidentally with a function span or an unscoped label.
      if (this.activeRegion) return `@region:${this.activeRegion.name}${name}`;
      if (this.currentSpan) return `${this.currentSpan}${name}`;
    }
    return name;
  }

  private labelVal(name: string): number {
    const q = this.qualifyLocal(name);
    const v = this.syms.get(q);
    if (v === undefined) {
      if (this.pass === 2) this.err(`undefined label: ${q}`);
      return 0;
    }
    return v;
  }

  // ── parser helpers ──────────────────────────────────────────────────────────

  private ws(s: string, p: number): number {
    while (p < s.length && (s[p] === ' ' || s[p] === '\t')) p++;
    return p;
  }

  private readId(s: string, p: number): { id: string; end: number } | null {
    p = this.ws(s, p);
    if (p >= s.length) return null;
    const c = s[p];
    if (!/[a-zA-Z_]/.test(c)) return null;
    let end = p;
    while (end < s.length && /[\w]/.test(s[end])) end++;
    return { id: s.slice(p, end), end };
  }

  private readInt(s: string, p: number): { val: number; end: number } | null {
    p = this.ws(s, p);
    if (p >= s.length) return null;
    let neg = false;
    if (s[p] === '-') { neg = true; p++; p = this.ws(s, p); }
    else if (s[p] === '+') { p++; p = this.ws(s, p); }
    if (p >= s.length || !/\d/.test(s[p])) return null;
    let base = 10, start = p;
    if (s[p] === '0' && p+1 < s.length && (s[p+1] === 'x' || s[p+1] === 'X')) { base = 16; p += 2; start = p; }
    let val = 0;
    const hexRe = /[0-9a-fA-F]/;
    const decRe = /[0-9]/;
    while (p < s.length && (base === 16 ? hexRe.test(s[p]) : decRe.test(s[p]))) {
      val = val * base + parseInt(s[p], base);
      p++;
    }
    if (p === start) return null;
    return { val: neg ? -val : val, end: p };
  }

  private readExpr(s: string, p: number): { val: number; isLbl: boolean; lbl: string; end: number } | null {
    p = this.ws(s, p);
    if (p >= s.length) return null;

    // Numeric literal
    if (/\d/.test(s[p]) || s[p] === '-' || s[p] === '+') {
      const r = this.readInt(s, p);
      if (r) return { val: r.val, isLbl: false, lbl: "", end: r.end };
    }

    // Dot-prefixed local label
    if (s[p] === '.') {
      let end = p;
      while (end < s.length && /[.\w]/.test(s[end])) end++;
      if (end > p + 1) {
        const lbl = s.slice(p, end);
        return { val: this.labelVal(lbl), isLbl: true, lbl, end };
      }
    }

    // Identifier (label or keyword)
    const r = this.readId(s, p);
    if (r) {
      // Only treat as label if not a register name
      if (reg8(r.id) < 0 && reg16(r.id) < 0 && sreg(r.id) < 0) {
        return { val: this.labelVal(r.id), isLbl: true, lbl: r.id, end: r.end };
      }
    }
    return null;
  }

  // Explicit label-relative words (e.g. CS-relative switch entries).
  // Require a known numeric image origin and check range on pass 2, so
  // forward labels cannot silently wrap a segment-relative address.
  private readRelativeWord(s: string, p: number): { val: number; end: number } | null {
    const start = this.ws(s, p);
    const m = /^(\.[.\w]+|[A-Za-z_]\w*)\s*-\s*/.exec(s.slice(start));
    if (!m) return null;
    const origin = this.readInt(s, start + m[0].length);
    if (!origin || !Number.isSafeInteger(origin.val) || origin.val < 0)
      this.err("relative word requires a nonnegative numeric image origin");
    const value = this.labelVal(m[1]) - origin.val;
    if (this.pass === 2 && (!Number.isSafeInteger(value) || value < 0 || value > 0xFFFF))
      this.err(`label ${m[1]} is outside the relative word range`);
    return {val:value,end:origin.end};
  }

  private parseMem(s: string, p: number): { op: Op; end: number } {
    // Called after consuming '['
    const op = makeOp();
    op.type = OT_MEM;
    let sign = 1;

    // Optional seg override inside brackets: [es:bx+si+0x3E]
    {
      const kw = this.readId(s, this.ws(s, p));
      if (kw) {
        const si = sreg(kw.id);
        const p2 = this.ws(s, kw.end);
        if (si >= 0 && s[p2] === ':') {
          op.segOvr = si;
          p = this.ws(s, p2 + 1);
        }
      }
    }

    while (p < s.length && s[p] !== ']') {
      p = this.ws(s, p);
      if (s[p] === '+') { sign = 1; p++; continue; }
      if (s[p] === '-') { sign = -1; p++; continue; }

      // word/byte qualifier before displacement
      const kw = this.readId(s, p);
      if (kw) {
        if (kw.id.toLowerCase() === 'word') {
          const nr = this.readRelativeWord(s, kw.end) ?? this.readInt(s, kw.end);
          if (nr) { op.disp += sign * nr.val; op.dispWord = true; sign = 1; p = nr.end; continue; }
        } else if (kw.id.toLowerCase() === 'byte') {
          const nr = this.readInt(s, kw.end);
          if (nr) { op.disp += sign * nr.val; op.dispByte = true; sign = 1; p = nr.end; continue; }
        }
        // Register?
        const r16 = reg16(kw.id);
        if (r16 >= 0) {
          if (r16 === 3 || r16 === 5) { // bx or bp = base
            if (op.base < 0) op.base = r16; else this.err("two base regs in EA");
          } else if (r16 === 6 || r16 === 7) { // si or di = index
            if (op.idx < 0) op.idx = r16; else this.err("two idx regs in EA");
          } else {
            this.err(`invalid EA register: ${kw.id} (only bx,bp,si,di)`);
          }
          p = kw.end; sign = 1; continue;
        }
      }

      // Numeric displacement
      const nr = this.readInt(s, p);
      if (nr) { op.disp += sign * nr.val; sign = 1; p = nr.end; continue; }
      break;
    }

    if (p >= s.length || s[p] !== ']') this.err("missing ']'");
    return { op, end: p + 1 };
  }

  private parseOp(s: string, p: number): { op: Op; end: number } | null {
    p = this.ws(s, p);
    if (p >= s.length) return null;
    const op = makeOp();

    // Far: "word SEG : word OFF"
    if (/[wW]/.test(s[p])) {
      const kw = this.readId(s, p);
      if (kw && kw.id.toLowerCase() === 'word') {
        const p2 = this.ws(s, kw.end);
        const ex = this.readExpr(s, p2);
        if (ex) {
          const p3 = this.ws(s, ex.end);
          if (s[p3] === ':') {
            const p4 = this.ws(s, p3 + 1);
            const kw2 = this.readId(s, p4);
            const p5 = kw2 && kw2.id.toLowerCase() === 'word' ? this.ws(s, kw2.end) : p4;
            const ex2 = this.readExpr(s, p5);
            if (ex2) {
              op.type = OT_FAR; op.fseg = ex.val & 0xFFFF; op.foff = ex2.val & 0xFFFF;
              return { op, end: ex2.end };
            }
          }
        }
      }
    }

    // Width qualifier
    const wkw = this.readId(s, p);
    if (wkw) {
      const lw = wkw.id.toLowerCase();
      if (lw === 'byte')  { op.width = 1; p = this.ws(s, wkw.end); }
      else if (lw === 'word')  { op.width = 2; p = this.ws(s, wkw.end); }
      else if (lw === 'dword') { op.width = 3; p = this.ws(s, wkw.end); }
    }

    // Memory: seg:[...] or [...]
    const segkw = this.readId(s, p);
    if (segkw) {
      const si = sreg(segkw.id);
      if (si >= 0) {
        const p2 = this.ws(s, segkw.end);
        if (s[p2] === ':') {
          const p3 = this.ws(s, p2 + 1);
          if (s[p3] === '[') {
            const r = this.parseMem(s, p3 + 1);
            r.op.segOvr = si; r.op.type = OT_MEM;
            if (op.width) r.op.width = op.width;
            return { op: r.op, end: r.end };
          }
        }
      }
    }

    if (s[p] === '[') {
      const r = this.parseMem(s, p + 1);
      if (op.width) r.op.width = op.width;
      return { op: r.op, end: r.end };
    }

    // Register
    const rkw = this.readId(s, p);
    if (rkw) {
      const r8  = reg8(rkw.id);
      const r16 = reg16(rkw.id);
      const sr  = sreg(rkw.id);
      if (r8  >= 0 && op.width !== 2) { op.type = OT_REG8;  op.reg = r8;  return { op, end: rkw.end }; }
      if (r16 >= 0)                    { op.type = OT_REG16; op.reg = r16; return { op, end: rkw.end }; }
      if (sr  >= 0)                    { op.type = OT_SREG;  op.reg = sr;  return { op, end: rkw.end }; }
    }

    // Immediate / label
    const ex = this.readExpr(s, p);
    if (ex) {
      op.type = OT_IMM; op.imm = ex.val; op.isLbl = ex.isLbl; op.lbl = ex.lbl;
      return { op, end: ex.end };
    }

    return null;
  }

  // ── ModRM helpers ──────────────────────────────────────────────────────────

  private readonly SEG_PFX = [0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65];

  private segPfx(s: number): void { if (s >= 0) this.emitByte(this.SEG_PFX[s]); }

  private eaRm(base: number, idx: number): number {
    if (base === 3 && idx === 6) return 0; // bx+si
    if (base === 3 && idx === 7) return 1; // bx+di
    if (base === 5 && idx === 6) return 2; // bp+si
    if (base === 5 && idx === 7) return 3; // bp+di
    if ((base === 6 || idx === 6) && base !== 3 && base !== 5 && idx !== 7) return 4; // si
    if ((base === 7 || idx === 7) && base !== 3 && base !== 5 && idx !== 6) return 5; // di
    if (base === 5 && idx < 0) return 6; // bp
    if (base === 3 && idx < 0) return 7; // bx
    return -1;
  }

  private memMrm(op: Op, rf: number): void {
    if (op.base < 0 && op.idx < 0) {
      // direct
      this.emitByte((0 << 6) | (rf << 3) | 6);
      this.emitWord(op.disp & 0xFFFF);
      return;
    }
    const rm = this.eaRm(op.base, op.idx);
    if (rm < 0) this.err(`invalid EA: base=${op.base} idx=${op.idx}`);
    const d = op.disp;
    let mod: number, db: number;
    if (rm === 6 && d === 0 && !op.dispWord) { mod = 1; db = 1; } // [bp] special
    else if (d === 0 && !op.dispWord && !op.dispByte) { mod = 0; db = 0; }
    else if (op.dispWord) { mod = 2; db = 2; }
    else if (d >= -128 && d <= 127) { mod = 1; db = 1; }
    else { mod = 2; db = 2; }
    this.emitByte((mod << 6) | (rf << 3) | rm);
    if (db === 1) this.emitByte(d & 0xFF);
    else if (db === 2) this.emitWord(d & 0xFFFF);
  }

  private rrMrm(rf: number, rmf: number): void { this.emitByte((3 << 6) | (rf << 3) | rmf); }

  // ── instruction encoders ───────────────────────────────────────────────────

  private opwidth(a: Op, b: Op): number {
    if (a.type === OT_REG8  || b.type === OT_REG8)  return 0;
    if (a.type === OT_REG16 || b.type === OT_REG16) return 1;
    if (a.width === 1) return 0;
    if (b.type !== OT_IMM && b.width === 1) return 0;
    if (a.width === 2) return 1;
    if (b.type !== OT_IMM && b.width === 2) return 1;
    return 1;
  }

  private opval(op: Op): number {
    if (op.isLbl) return this.labelVal(op.lbl);
    return op.imm;
  }

  private encRm(op_d0: number, op_d1: number, dst: Op, src: Op, dir: boolean): void {
    const w = this.opwidth(dst, src);
    const opc0 = (op_d0 | w) & 0xFF;
    const opc1 = (op_d1 | w) & 0xFF;
    if (dst.type === OT_REG16 || dst.type === OT_REG8) {
      if (src.type === OT_REG16 || src.type === OT_REG8) {
        if (dir) { this.emitByte(opc1); this.rrMrm(dst.reg, src.reg); }
        else      { this.emitByte(opc0); this.rrMrm(src.reg, dst.reg); }
      } else if (src.type === OT_MEM) {
        this.segPfx(src.segOvr); this.emitByte(opc1); this.memMrm(src, dst.reg);
      }
    } else if (dst.type === OT_MEM) {
      if (src.type === OT_REG16 || src.type === OT_REG8) {
        this.segPfx(dst.segOvr); this.emitByte(opc0); this.memMrm(dst, src.reg);
      }
    }
  }

  private readonly ALU_B = [0x00,0x08,0x10,0x18,0x20,0x28,0x30,0x38];

  private encAlu(alu: number, dst: Op, src: Op, dir: boolean): void {
    const base = this.ALU_B[alu];
    const w    = this.opwidth(dst, src);
    if (src.type === OT_IMM) {
      const v = this.opval(src);
      const immWord  = src.width === 2;
      const byteQual = src.width === 1;
      const sx = (w !== 0 && v >= -128 && v <= 127 && !immWord);
      if (w === 0 && dst.type === OT_REG8  && dst.reg === 0) { this.emitByte(base|4); this.emitByte(v & 0xFF); return; }
      if (w === 1 && dst.type === OT_REG16 && dst.reg === 0 && !byteQual && !immWord) { this.emitByte(base|5); this.emitWord(v & 0xFFFF); return; }
      const rmIdx = (dst.type === OT_REG16 || dst.type === OT_REG8) ? dst.reg : -1;
      if (dst.type === OT_MEM) this.segPfx(dst.segOvr);
      if (!w) {
        this.emitByte(0x80);
        if (rmIdx >= 0) this.rrMrm(alu, dst.reg); else this.memMrm(dst, alu);
        this.emitByte(v & 0xFF);
      } else if (sx) {
        this.emitByte(0x83);
        if (rmIdx >= 0) this.rrMrm(alu, dst.reg); else this.memMrm(dst, alu);
        this.emitByte(v & 0xFF);
      } else {
        this.emitByte(0x81);
        if (rmIdx >= 0) this.rrMrm(alu, dst.reg); else this.memMrm(dst, alu);
        this.emitWord(v & 0xFFFF);
      }
      return;
    }
    this.encRm(base, base | 2, dst, src, dir);
  }

  private encMov(dst: Op, src: Op, dir: boolean): void {
    const w = this.opwidth(dst, src);
    // sreg
    if (dst.type === OT_SREG) {
      if (src.type === OT_MEM) this.segPfx(src.segOvr);
      this.emitByte(0x8E);
      if (src.type === OT_REG16) this.rrMrm(dst.reg, src.reg);
      else if (src.type === OT_MEM) this.memMrm(src, dst.reg);
      else this.err("mov sreg: bad src");
      return;
    }
    if (src.type === OT_SREG) {
      if (dst.type === OT_MEM) this.segPfx(dst.segOvr);
      this.emitByte(0x8C);
      if (dst.type === OT_REG16) this.rrMrm(src.reg, dst.reg);
      else if (dst.type === OT_MEM) this.memMrm(dst, src.reg);
      else this.err("mov r/m,sreg: bad dst");
      return;
    }
    // imm
    if (src.type === OT_IMM) {
      const v = this.opval(src);
      if (dst.type === OT_REG8)  { this.emitByte(0xB0 | dst.reg); this.emitByte(v & 0xFF); return; }
      if (dst.type === OT_REG16) { this.emitByte(0xB8 | dst.reg); this.emitWord(v & 0xFFFF); return; }
      if (dst.type === OT_MEM) {
        this.segPfx(dst.segOvr); this.emitByte(w ? 0xC7 : 0xC6); this.memMrm(dst, 0);
        if (w) this.emitWord(v & 0xFFFF); else this.emitByte(v & 0xFF);
        return;
      }
    }
    // ax/al ↔ [disp16] short forms
    if (dst.type === OT_REG16 && dst.reg === 0 && src.type === OT_MEM && src.base < 0 && src.idx < 0 && !src.width)
      { this.segPfx(src.segOvr); this.emitByte(0xA1); this.emitWord(src.disp & 0xFFFF); return; }
    if (dst.type === OT_REG8  && dst.reg === 0 && src.type === OT_MEM && src.base < 0 && src.idx < 0 && !src.width)
      { this.segPfx(src.segOvr); this.emitByte(0xA0); this.emitWord(src.disp & 0xFFFF); return; }
    if (src.type === OT_REG16 && src.reg === 0 && dst.type === OT_MEM && dst.base < 0 && dst.idx < 0 && !dst.width)
      { this.segPfx(dst.segOvr); this.emitByte(0xA3); this.emitWord(dst.disp & 0xFFFF); return; }
    if (src.type === OT_REG8  && src.reg === 0 && dst.type === OT_MEM && dst.base < 0 && dst.idx < 0 && !dst.width)
      { this.segPfx(dst.segOvr); this.emitByte(0xA2); this.emitWord(dst.disp & 0xFFFF); return; }
    // general
    this.encRm(w ? 0x89 : 0x88, w ? 0x8B : 0x8A, dst, src, dir);
  }

  private encTest(a: Op, b: Op): void {
    const w = this.opwidth(a, b);
    if (b.type === OT_IMM) {
      const v = this.opval(b);
      if (w === 0 && a.type === OT_REG8  && a.reg === 0) { this.emitByte(0xA8); this.emitByte(v & 0xFF); return; }
      if (w === 1 && a.type === OT_REG16 && a.reg === 0) { this.emitByte(0xA9); this.emitWord(v & 0xFFFF); return; }
      if (a.type === OT_MEM) this.segPfx(a.segOvr);
      this.emitByte(w ? 0xF7 : 0xF6);
      if (a.type === OT_REG16 || a.type === OT_REG8) this.rrMrm(0, a.reg); else this.memMrm(a, 0);
      if (w) this.emitWord(v & 0xFFFF); else this.emitByte(v & 0xFF);
      return;
    }
    const r   = (b.type === OT_REG16 || b.type === OT_REG8) ? b.reg : a.reg;
    const rm  = (b.type === OT_REG16 || b.type === OT_REG8) ? a : b;
    if (rm.type === OT_MEM) this.segPfx(rm.segOvr);
    this.emitByte(w ? 0x85 : 0x84);
    if (rm.type === OT_REG16 || rm.type === OT_REG8) this.rrMrm(r, rm.reg); else this.memMrm(rm, r);
  }

  private encUnary(g: number, op: Op): void {
    const w = (op.type === OT_REG16 || op.width === 2) ? 1 : 0;
    const w2 = (op.type === OT_REG8  || op.width === 1) ? 0 : w;
    if (op.type === OT_MEM) this.segPfx(op.segOvr);
    this.emitByte(w2 ? 0xF7 : 0xF6);
    if (op.type === OT_REG16 || op.type === OT_REG8) this.rrMrm(g, op.reg); else this.memMrm(op, g);
  }

  private encShift(shf: number, dst: Op, cnt: number, imm8: number): void {
    const w = (dst.type === OT_REG8 || dst.width === 1) ? 0 : 1;
    const OPS = [[0xD0, 0xD1], [0xD2, 0xD3], [0xC0, 0xC1]];
    if (dst.type === OT_MEM) this.segPfx(dst.segOvr);
    this.emitByte(OPS[cnt][w]);
    if (dst.type === OT_REG16 || dst.type === OT_REG8) this.rrMrm(shf, dst.reg); else this.memMrm(dst, shf);
    if (cnt === 2) this.emitByte(imm8 & 0xFF);
  }

  private encIncDec(dec: boolean, op: Op): void {
    const w = (op.type === OT_REG8 || op.width === 1) ? 0 : 1;
    if (w && op.type === OT_REG16 && op.width !== 2) {
      this.emitByte((dec ? 0x48 : 0x40) | op.reg); return;
    }
    if (op.type === OT_MEM) this.segPfx(op.segOvr);
    this.emitByte(w ? 0xFF : 0xFE);
    if (op.type === OT_REG16 || op.type === OT_REG8) this.rrMrm(dec ? 1 : 0, op.reg); else this.memMrm(op, dec ? 1 : 0);
  }

  private encPushRm(op: Op): void {
    if (op.type === OT_REG16 && op.width !== 2) { this.emitByte(0x50 | op.reg); return; }
    if (op.type === OT_MEM) this.segPfx(op.segOvr);
    this.emitByte(0xFF);
    if (op.type === OT_REG16) this.rrMrm(6, op.reg); else this.memMrm(op, 6);
  }

  private encPopRm(op: Op): void {
    if (op.type === OT_REG16) { this.emitByte(0x58 | op.reg); return; }
    this.segPfx(op.segOvr); this.emitByte(0x8F); this.memMrm(op, 0);
  }

  private encImul3(dst: Op, src: Op, immop: Op): void {
    const imm = this.opval(immop);
    const sx  = imm >= -128 && imm <= 127 && immop.width !== 2;
    if (src.type === OT_MEM) this.segPfx(src.segOvr);
    this.emitByte(sx ? 0x6B : 0x69);
    if (src.type === OT_REG16) this.rrMrm(dst.reg, src.reg); else this.memMrm(src, dst.reg);
    if (sx) this.emitByte(imm & 0xFF); else this.emitWord(imm & 0xFFFF);
  }

  // ── jcc table ──────────────────────────────────────────────────────────────

  private readonly JCC: Array<[string, number]> = [
    ["jo",0],["jno",1],["jb",2],["jc",2],["jnae",2],
    ["jnb",3],["jnc",3],["jae",3],["jz",4],["je",4],
    ["jnz",5],["jne",5],["jbe",6],["jna",6],["ja",7],["jnbe",7],
    ["js",8],["jns",9],["jpe",10],["jp",10],["jpo",11],["jnp",11],
    ["jl",12],["jnge",12],["jnl",13],["jge",13],["jle",14],["jng",14],
    ["jg",15],["jnle",15],
  ];

  private findJcc(n: string): number {
    const lc = n.toLowerCase();
    for (const [name, cc] of this.JCC) if (name === lc) return cc;
    return -1;
  }

  // ── line assembler ─────────────────────────────────────────────────────────

  private asmLine(rawLine: string): void {
    let line = rawLine;

    // Source location directive: "; #source file:line"
    // Updates tracking for error messages, emits no bytes.
    const cIdx = line.indexOf(';');
    if (cIdx >= 0) {
      const after = line.slice(cIdx + 1).trimStart();
      const entryMarker = /^#generated-frame-(start|end) (\d+)$/.exec(after);
      if (entryMarker && line.slice(0, cIdx).trim() === "") {
        if (this.pass === 2) {
          const id = Number(entryMarker[2]);
          if (entryMarker[1] === "start") {
            if (this.activeGeneratedFrame || this.activeCFragment || this.generatedFrameIds.has(id))
              this.err(`nested or repeated generated frame ${id}`);
            this.activeGeneratedFrame = { id, start: this.pos };
            this.generatedFrameIds.add(id);
          } else {
            if (this.activeGeneratedFrame?.id !== id) this.err(`unexpected generated frame end ${id}`);
            const { start } = this.activeGeneratedFrame!;
            this.generatedFrames.push({ id, start, size: this.pos - start });
            this.activeGeneratedFrame = undefined;
          }
        }
        return;
      }
      const marker = /^#c-fragment-(start|end) (\d+)$/.exec(after);
      if (marker && line.slice(0, cIdx).trim() === "") {
        if (this.pass === 2) {
          const id = Number(marker[2]);
          if (marker[1] === "start") {
            if (this.activeCFragment || this.activeGeneratedFrame || this.cFragmentIds.has(id))
              this.err(`nested or repeated C fragment ${id}`);
            this.activeCFragment = { id, start: this.pos };
            this.cFragmentIds.add(id);
          } else {
            if (this.activeCFragment?.id !== id) this.err(`unexpected C fragment end ${id}`);
            const { start } = this.activeCFragment!;
            this.cFragments.push({ id, start, size: this.pos - start });
            this.activeCFragment = undefined;
          }
        }
        return;
      }
      const srcM = /^#source (.+):(\d+)$/.exec(after);
      if (srcM) {
        this.sourceFile = srcM[1];
        this.sourceLine = parseInt(srcM[2], 10);
        return; // directive only, no asm
      }
    }

    // Strip inline comment, but check for "; 0x..." offset annotation first.
    // Only treat as offset if the comment is JUST a hex number (optionally
    // followed by a [RELOC ...] marker), not prose containing hex values.
    let expectedOff = -1;
    if (cIdx >= 0) {
      const after = line.slice(cIdx + 1).trimStart();
      const m = /^(0x[0-9a-fA-F]+)\s*(\[RELOC|$)/i.exec(after);
      if (m) expectedOff = parseInt(m[1], 16);
      line = line.slice(0, cIdx);
    }

    if (this.pass === 2 && expectedOff >= 0 && this.pos !== expectedOff && process.env.CASM_ALLOW_RESIZE !== "1") {
      this.offsetErrors.push(
        `${this.loc()}: OFFSET MISMATCH: pos=0x${this.pos.toString(16)} expected=0x${expectedOff.toString(16)} (delta=${this.pos - expectedOff})`
      );
    }

    let p = this.ws(line, 0);
    if (p >= line.length) return;

    // Label: identifier followed by ':'
    {
      let end = p;
      while (end < line.length && /[\w.]/.test(line[end])) end++;
      if (end < line.length && line[end] === ':') {
        const lbl = line.slice(p, end);
        if (lbl.length > 0) {
          if (this.pass === 1) {
            const qlbl = this.qualifyLocal(lbl);
            if (this.symDef.get(qlbl)) this.err(`duplicate label: ${lbl}`);
            this.syms.set(qlbl, this.pos);
            this.symDef.set(qlbl, true);
          }
        }
        p = this.ws(line, end + 1);
        if (p >= line.length) return;
      }
    }

    this.markIndex();

    // Mnemonic (may have .r suffix)
    let mnem = "";
    let dir  = false;
    {
      let end = p;
      while (end < line.length && (/[a-zA-Z_]/.test(line[end]) || (end > p && /\d/.test(line[end])))) end++;
      mnem = line.slice(p, end);
      if (!mnem) return; // blank line or label-only line
      p = end;
      if (p < line.length && line[p] === '.') {
        p++;
        let send = p;
        while (send < line.length && /[a-zA-Z]/.test(line[send])) send++;
        const suf = line.slice(p, send).toLowerCase();
        if (suf === 'r') dir = true;
        else this.err(`unknown suffix .${suf}`);
        p = send;
      }
      p = this.ws(line, p);
    }

    // Segment prefix on same line: "es lodsb", "cs or [bx], al"
    let segmentPrefixed = false;
    {
      const SEG_PFX: Record<string, number> = { es: 0x26, cs: 0x2E, ss: 0x36, ds: 0x3E, fs: 0x64, gs: 0x65 };
      const pfxByte = SEG_PFX[mnem.toLowerCase()];
      if (pfxByte !== undefined && p < line.length) {
        segmentPrefixed = true;
        this.emitByte(pfxByte);
        // Re-extract the real mnemonic from the rest of the line
        let end = p;
        while (end < line.length && (/[a-zA-Z_]/.test(line[end]) || (end > p && /\d/.test(line[end])))) end++;
        mnem = line.slice(p, end);
        if (!mnem) return; // bare segment prefix (just emit the byte)
        p = end;
        dir = false;
        if (p < line.length && line[p] === '.') {
          p++;
          let send = p;
          while (send < line.length && /[a-zA-Z]/.test(line[send])) send++;
          const suf = line.slice(p, send).toLowerCase();
          if (suf === 'r') dir = true;
          else this.err(`unknown suffix .${suf}`);
          p = send;
        }
        p = this.ws(line, p);
      }
    }

    const lmnem0 = mnem.toLowerCase();

    // Directives
    if (lmnem0 === 'bits' || lmnem0 === 'org') return;

    // Regions are byte-range assertions rather than callable functions.
    // Measure each pass independently, but compare the actual final offsets
    // and lengths only after forward references have been resolved.
    if (lmnem0 === 'region') {
      if (segmentPrefixed || dir) this.err("invalid REGION directive prefix or suffix");
      if (this.activeRegion || this.currentSpan) this.err("nested REGION or SPAN");
      const match = /^([a-zA-Z_]\w*)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(\d+)$/i.exec(line.slice(p).trim());
      if (!match) this.err("REGION requires name, hex image address, decimal size");
      const [, name, addr, size] = match;
      const expectedAddr = Number(addr);
      const expectedSize = Number(size);
      if (!Number.isSafeInteger(expectedAddr) || !Number.isSafeInteger(expectedSize) || expectedSize <= 0)
        this.err("invalid REGION extent");
      if (this.regionIds.has(name)) this.err(`duplicate REGION: ${name}`);
      this.regionIds.add(name);
      this.activeRegion = { name, start: this.pos, expectedAddr, expectedSize };
      if (this.pass === 2 && this.pos !== expectedAddr)
        this.err(`REGION ADDRESS MISMATCH '${name}': got 0x${this.pos.toString(16)}, expected 0x${expectedAddr.toString(16)}`);
      return;
    }
    if (lmnem0 === 'endregion') {
      if (segmentPrefixed || dir) this.err("invalid ENDREGION directive prefix or suffix");
      const name = line.slice(p).trim();
      if (!this.activeRegion || this.activeRegion.name !== name)
        this.err(`ENDREGION without matching REGION: ${name}`);
      const region = this.activeRegion;
      const size = this.pos - region.start;
      if (this.pass === 2) {
        if (size !== region.expectedSize)
          this.err(`REGION SIZE MISMATCH '${name}': got ${size} bytes, expected ${region.expectedSize}`);
        this.regions.push({ ...region, size });
      }
      this.activeRegion = undefined;
      return;
    }

    // SPAN/ENDSPAN — check before compound mnemonic pass to avoid
    // names starting with "far"/"near"/"short" being absorbed as qualifiers.
    // SPAN name[, expectedAddr]
    if (lmnem0 === 'span') {
      if (this.activeRegion || this.currentSpan) this.err("nested SPAN or REGION");
      let end = p;
      while (end < line.length && !/[\s,]/.test(line[end])) end++;
      const name = line.slice(p, end).trim();
      if (!name) this.err("SPAN requires a name");
      this.currentSpan = name;
      // Optional expected addr after comma
      let expAddr = -1;
      let pp = this.ws(line, end);
      if (pp < line.length && line[pp] === ',') {
        pp = this.ws(line, pp + 1);
        const nr = this.readInt(line, pp);
        if (nr) expAddr = nr.val;
      }
      if (this.pass === 1) {
        if (this.spanStart.has(name)) this.err(`duplicate SPAN: ${name}`);
        this.spanStart.set(name, this.pos);
      }
      this.spanExpectedAddr.set(name, expAddr);
      return;
    }

    // ENDSPAN
    if (lmnem0 === 'endspan') {
      let end = p;
      while (end < line.length && !/[,\s]/.test(line[end])) end++;
      const name = line.slice(p, end).trim();
      if (this.activeRegion || this.currentSpan !== name || !name)
        this.err(`ENDSPAN without matching SPAN: ${name}`);
      this.currentSpan = "";
      p = this.ws(line, end);
      if (p < line.length && line[p] === ',') p = this.ws(line, p + 1);
      let expected = 0;
      if (p < line.length) {
        const nr = this.readInt(line, p);
        if (nr) expected = nr.val;
      }
      if (!this.spanStart.has(name)) this.err(`ENDSPAN without matching SPAN: ${name}`);
      const spanSize = this.pos - this.spanStart.get(name)!;
      if (this.pass === 2 && expected > 0 && spanSize !== expected && process.env.CASM_ALLOW_RESIZE !== "1") {
        this.spanMismatches.push(
          `${this.loc()}: SPAN MISMATCH '${name}': got ${spanSize} bytes, expected ${expected}`
        );
      }
      if (this.pass === 2 && expected > 0 && spanSize === expected) {
        process.stderr.write(`span '${name}': ${spanSize} bytes OK\n`);
      }
      if (this.pass === 2) {
        this.spans.push({
          name,
          start: this.spanStart.get(name)!,
          size: spanSize,
          expectedAddr: this.spanExpectedAddr.get(name) ?? -1,
        });
      }
      return;
    }

    // Compound mnemonics: "jmp short/near/far", "call far", "jcc near"
    {
      let end = p;
      while (end < line.length && /[a-zA-Z]/.test(line[end])) end++;
      const qual = line.slice(p, end).toLowerCase();
      if ((qual === 'short' || qual === 'near' || qual === 'far') && end < line.length) {
        mnem = mnem + ' ' + qual;
        p = this.ws(line, end);
      }
    }

    const lmnem = mnem.toLowerCase();

    // Segment prefix as standalone mnemonic (e.g. "ss movsb")
    {
      const si = sreg(mnem);
      if (si >= 0) {
        this.emitByte(this.SEG_PFX[si]);
        let end = p;
        while (end < line.length && /[a-zA-Z_]/.test(line[end])) end++;
        mnem = line.slice(p, end);
        p = this.ws(line, end);
      }
    }

    // resb N — emit N zero bytes
    if (lmnem === 'resb') {
      const nr = this.readInt(line, p);
      if (!nr || nr.val <= 0) this.err("resb requires a positive integer");
      for (let i = 0; i < nr.val; i++) this.emitByte(0);
      return;
    }

    // db/dw/dd
    if (lmnem === 'db' || lmnem === 'dw' || lmnem === 'dd' || lmnem === 'xdb') {
      const isDb = lmnem === 'db' || lmnem === 'xdb', isDw = lmnem === 'dw';
      while (p < line.length) {
        p = this.ws(line, p);
        const relative = isDw ? this.readRelativeWord(line,p) : null;
        const ex = relative ? {...relative,isLbl:false,lbl:""} : this.readExpr(line, p);
        if (!ex) break;
        const v = ex.isLbl ? this.labelVal(ex.lbl) : ex.val;
        if (isDb) this.emitByte(v & 0xFF);
        else if (isDw) this.emitWord(v & 0xFFFF);
        else { this.emitWord(v & 0xFFFF); this.emitWord((v >>> 16) & 0xFFFF); }
        p = this.ws(line, ex.end);
        if (p < line.length && line[p] === ',') p++; else break;
      }
      return;
    }

    // Parse operands
    const ops: Op[] = [];
    while (p < line.length && ops.length < 3) {
      p = this.ws(line, p);
      if (p >= line.length) break;
      const r = this.parseOp(line, p);
      if (!r) break;
      ops.push(r.op);
      p = this.ws(line, r.end);
      if (p < line.length && line[p] === ',') p++; else break;
    }

    const D = ops[0] ?? makeOp();
    const S = ops[1] ?? makeOp();
    const T = ops[2] ?? makeOp();

    // MOV
    if (lmnem === 'mov') { if (ops.length !== 2) this.err("mov needs 2 ops"); this.encMov(D, S, dir); return; }

    // ALU
    const ALUS = ["add","or","adc","sbb","and","sub","xor","cmp"];
    for (let i = 0; i < 8; i++) {
      if (lmnem === ALUS[i]) { if (ops.length !== 2) this.err(`${mnem} needs 2 ops`); this.encAlu(i, D, S, dir); return; }
    }

    // PUSH
    if (lmnem === 'push') {
      if (ops.length !== 1) this.err("push needs 1 op");
      if (D.type === OT_IMM) {
        const v = this.opval(D);
        if (D.width === 1) { this.emitByte(0x6A); this.emitByte(v & 0xFF); }
        else               { this.emitByte(0x68); this.emitWord(v & 0xFFFF); }
        return;
      }
      if (D.type === OT_SREG) {
        const SP = [0x06, 0x0E, 0x16, 0x1E, 0, 0];
        if (D.reg <= 3) { this.emitByte(SP[D.reg]); return; }
        if (D.reg === 4) { this.emitByte(0x0F); this.emitByte(0xA0); return; }
        if (D.reg === 5) { this.emitByte(0x0F); this.emitByte(0xA8); return; }
      }
      this.encPushRm(D); return;
    }

    // POP
    if (lmnem === 'pop') {
      if (ops.length !== 1) this.err("pop needs 1 op");
      if (D.type === OT_SREG) {
        const PP = [0x07, 0, 0x17, 0x1F, 0, 0];
        if (D.reg === 0 || D.reg === 2 || D.reg === 3) { this.emitByte(PP[D.reg]); return; }
        if (D.reg === 4) { this.emitByte(0x0F); this.emitByte(0xA1); return; }
        if (D.reg === 5) { this.emitByte(0x0F); this.emitByte(0xA9); return; }
      }
      this.encPopRm(D); return;
    }

    // INC / DEC
    if (lmnem === 'inc') { if (ops.length !== 1) this.err("inc"); this.encIncDec(false, D); return; }
    if (lmnem === 'dec') { if (ops.length !== 1) this.err("dec"); this.encIncDec(true,  D); return; }

    // Unary group 3
    if (lmnem === 'not')  { this.encUnary(2, D); return; }
    if (lmnem === 'neg')  { this.encUnary(3, D); return; }
    if (lmnem === 'mul')  { this.encUnary(4, D); return; }
    if (lmnem === 'div')  { this.encUnary(6, D); return; }
    if (lmnem === 'idiv') { this.encUnary(7, D); return; }
    if (lmnem === 'imul') {
      if (ops.length === 1) { this.encUnary(5, D); return; }
      if (ops.length === 3) { this.encImul3(D, S, T); return; }
      if (ops.length === 2) { // imul r16, r/m16 → 0F AF /r
        if (S.type === OT_MEM) this.segPfx(S.segOvr);
        this.emitByte(0x0F); this.emitByte(0xAF);
        if (S.type === OT_REG16) this.rrMrm(D.reg, S.reg); else this.memMrm(S, D.reg);
        return;
      }
      this.err("imul: 1, 2, or 3 ops");
    }

    // TEST
    if (lmnem === 'test') { if (ops.length !== 2) this.err("test"); this.encTest(D, S); return; }

    // LEA / LES / LDS
    if (lmnem === 'lea') {
      if (D.type !== OT_REG16) this.err("lea dst must be reg16");
      if (S.type !== OT_MEM)   this.err("lea src must be memory");
      this.segPfx(S.segOvr); this.emitByte(0x8D); this.memMrm(S, D.reg); return;
    }
    if (lmnem === 'les') { this.segPfx(S.segOvr); this.emitByte(0xC4); this.memMrm(S, D.reg); return; }
    if (lmnem === 'lds') { this.segPfx(S.segOvr); this.emitByte(0xC5); this.memMrm(S, D.reg); return; }

    // XCHG
    if (lmnem === 'xchg') {
      const w = this.opwidth(D, S);
      if (w && D.type === OT_REG16 && S.type === OT_REG16) {
        if (D.reg === 0) { this.emitByte(0x90 | S.reg); return; }
        if (S.reg === 0) { this.emitByte(0x90 | D.reg); return; }
      }
      const r2  = (S.type === OT_REG16 || S.type === OT_REG8) ? S.reg : D.reg;
      const rm2 = (S.type === OT_REG16 || S.type === OT_REG8) ? D : S;
      if (rm2.type === OT_MEM) this.segPfx(rm2.segOvr);
      this.emitByte(w ? 0x87 : 0x86);
      if (rm2.type === OT_REG16 || rm2.type === OT_REG8) this.rrMrm(r2, rm2.reg); else this.memMrm(rm2, r2);
      return;
    }

    // Shifts
    const SHF: Array<[string, number]> = [
      ["rol",0],["ror",1],["rcl",2],["rcr",3],
      ["shl",4],["shr",5],["sal",6],["sar",7],
    ];
    for (const [sn, sv] of SHF) {
      if (lmnem === sn) {
        if (ops.length !== 2) this.err(`${mnem}: 2 ops`);
        if (S.type === OT_IMM) {
          const v = this.opval(S);
          if (v === 1) this.encShift(sv, D, 0, 0);
          else         this.encShift(sv, D, 2, v);
        } else if (S.type === OT_REG8 && S.reg === 1) this.encShift(sv, D, 1, 0);
        else this.err(`${mnem}: bad count`);
        return;
      }
    }

    // CALL
    if (lmnem === 'call') {
      if (D.type === OT_FAR)   { this.emitByte(0x9A); this.emitWord(D.foff); this.emitWord(D.fseg); return; }
      if (D.type === OT_IMM)   { this.emitByte(0xE8); this.emitRel16(this.opval(D), this.pos + 2); return; }
      if (D.type === OT_MEM)   { this.segPfx(D.segOvr); this.emitByte(0xFF); this.memMrm(D, 2); return; }
      if (D.type === OT_REG16) { this.emitByte(0xFF); this.rrMrm(2, D.reg); return; }
    }
    if (lmnem === 'call far') {
      if (D.type === OT_MEM) { this.segPfx(D.segOvr); this.emitByte(0xFF); this.memMrm(D, 3); return; }
      this.err("call far: bad op");
    }

    // JMP
    if (lmnem === 'jmp') {
      if (D.type === OT_FAR)   { this.emitByte(0xEA); this.emitWord(D.foff); this.emitWord(D.fseg); return; }
      if (D.type === OT_IMM)   { this.emitByte(0xE9); this.emitRel16(this.opval(D), this.pos + 2); return; }
      if (D.type === OT_MEM)   { this.segPfx(D.segOvr); this.emitByte(0xFF); this.memMrm(D, 4); return; }
      if (D.type === OT_REG16) { this.emitByte(0xFF); this.rrMrm(4, D.reg); return; }
    }
    if (lmnem === 'jmp short') {
      if (D.type !== OT_IMM) this.err("jmp short needs imm");
      this.emitByte(0xEB); this.emitRel8(this.opval(D), this.pos + 1); return;
    }
    if (lmnem === 'jmp near') {
      if (D.type !== OT_IMM) this.err("jmp near needs imm");
      this.emitByte(0xE9); this.emitRel16(this.opval(D), this.pos + 2); return;
    }
    if (lmnem === 'jmp far') {
      if (D.type === OT_MEM) { this.segPfx(D.segOvr); this.emitByte(0xFF); this.memMrm(D, 5); return; }
      this.err("jmp far: bad op");
    }

    // Conditional jumps
    {
      let cc = this.findJcc(lmnem);
      if (cc >= 0) {
        if (ops.length !== 1 || D.type !== OT_IMM) this.err(`${mnem}: needs imm target`);
        this.emitByte(0x70 | cc); this.emitRel8(this.opval(D), this.pos + 1); return;
      }
      // near form: "jcc near"
      const sp = lmnem.indexOf(' ');
      if (sp >= 0 && lmnem.slice(sp + 1) === 'near') {
        cc = this.findJcc(lmnem.slice(0, sp));
        if (cc >= 0) {
          if (ops.length !== 1 || D.type !== OT_IMM) this.err(`${mnem}: needs imm target`);
          this.emitByte(0x0F); this.emitByte(0x80 | cc); this.emitRel16(this.opval(D), this.pos + 2); return;
        }
      }
    }

    // LOOP / JCXZ
    if (lmnem === 'loop')   { this.emitByte(0xE2); this.emitRel8(this.opval(D), this.pos + 1); return; }
    if (lmnem === 'loopz')  { this.emitByte(0xE1); this.emitRel8(this.opval(D), this.pos + 1); return; }
    if (lmnem === 'loopnz') { this.emitByte(0xE0); this.emitRel8(this.opval(D), this.pos + 1); return; }
    if (lmnem === 'jcxz')   { this.emitByte(0xE3); this.emitRel8(this.opval(D), this.pos + 1); return; }

    // RET / RETF
    if (lmnem === 'ret')  { if (ops.length === 0) { this.emitByte(0xC3); return; } this.emitByte(0xC2); this.emitWord(this.opval(D) & 0xFFFF); return; }
    if (lmnem === 'retf') { if (ops.length === 0) { this.emitByte(0xCB); return; } this.emitByte(0xCA); this.emitWord(this.opval(D) & 0xFFFF); return; }

    // ENTER / LEAVE
    if (lmnem === 'enter') { this.emitByte(0xC8); this.emitWord(this.opval(D) & 0xFFFF); this.emitByte(this.opval(S) & 0xFF); return; }
    if (lmnem === 'leave') { this.emitByte(0xC9); return; }

    // INT
    if (lmnem === 'int3') { this.emitByte(0xCC); return; }
    if (lmnem === 'int')  { this.emitByte(0xCD); this.emitByte(this.opval(D) & 0xFF); return; }

    // IN / OUT
    if (lmnem === 'in') {
      const ax = D.type === OT_REG16 && D.reg === 0;
      if (S.type === OT_REG16 && S.reg === 2) { this.emitByte(ax ? 0xED : 0xEC); return; }
      this.emitByte(ax ? 0xE5 : 0xE4); this.emitByte(this.opval(S) & 0xFF); return;
    }
    if (lmnem === 'out') {
      const ax = S.type === OT_REG16 && S.reg === 0;
      if (D.type === OT_REG16 && D.reg === 2) { this.emitByte(ax ? 0xEF : 0xEE); return; }
      this.emitByte(ax ? 0xE7 : 0xE6); this.emitByte(this.opval(D) & 0xFF); return;
    }

    // REP / REPNE
    if (lmnem === 'rep'  || lmnem === 'repz')  { this.emitByte(0xF3); return; }
    if (lmnem === 'repne'|| lmnem === 'repnz') { this.emitByte(0xF2); return; }

    // Single-byte
    const SB: Array<[string, number]> = [
      ["nop",0x90],["cbw",0x98],["cwd",0x99],["pushf",0x9C],["popf",0x9D],
      ["pusha",0x60],["popa",0x61],["clc",0xF8],["stc",0xF9],["cmc",0xF5],
      ["cld",0xFC],["std",0xFD],["cli",0xFA],["sti",0xFB],["hlt",0xF4],
      ["iret",0xCF],
      ["xlatb",0xD7],["xlat",0xD7],
      ["insb",0x6C],["insw",0x6D],["outsb",0x6E],["outsw",0x6F],
      ["lodsb",0xAC],["lodsw",0xAD],["stosb",0xAA],["stosw",0xAB],
      ["movsb",0xA4],["movsw",0xA5],["scasb",0xAE],["scasw",0xAF],
      ["cmpsb",0xA6],["cmpsw",0xA7],
      ["sahf",0x9E],["lahf",0x9F],
      ["daa",0x27],["das",0x2F],["aaa",0x37],["aas",0x3F],
    ];
    for (const [sn, sv] of SB) {
      if (lmnem === sn) { this.emitByte(sv); return; }
    }

    this.err(`unknown mnemonic: '${mnem}'`);
  }

  // ── two-pass driver ────────────────────────────────────────────────────────

  private doPass(lines: string[], pass: number): void {
    this.pass   = pass;
    this.pos    = 0;
    this.lineNum = 0;
    this.sourceFile = "";
    this.sourceLine = 0;
    this.currentSpan = "";
    this.activeRegion = undefined;
    this.regionIds.clear();
    if (pass === 2) {
      this.index = [];
      this.idxLastPos = -1;
      this.idxLastLine = -1;
    }
    for (const line of lines) {
      this.lineNum++;
      this.asmLine(line);
    }
    this.checkClosedScopes();
  }

  private checkClosedScopes(): void {
    if (this.activeRegion) this.err(`unterminated REGION: ${this.activeRegion.name}`);
    if (this.currentSpan) this.err(`unterminated SPAN: ${this.currentSpan}`);
  }

  assemble(source: string, fileName = "<input>"): AssembleResult {
    this.fileName = fileName;
    const lines   = source.split("\n");
    this.doPass(lines, 1);
    const size1 = this.pos;
    this.doPass(lines, 2);
    if (this.activeCFragment) this.err(`unterminated C fragment ${this.activeCFragment.id}`);
    if (this.activeGeneratedFrame) this.err(`unterminated generated frame ${this.activeGeneratedFrame.id}`);
    if (this.pos !== size1) {
      process.stderr.write(`assemble: warning: pass1=${size1} pass2=${this.pos}\n`);
    }
    return {
      bytes:          this.out.slice(0, this.pos),
      index:          this.index,
      spanMismatches: this.spanMismatches,
      offsetErrors:   this.offsetErrors,
      spans:          this.spans,
      regions:        this.regions,
      cFragments:     this.cFragments,
      generatedFrames:this.generatedFrames,
    };
  }
}

// ── public API ────────────────────────────────────────────────────────────────

export function assemble(source: string, fileName?: string): AssembleResult {
  return new Assembler().assemble(source, fileName);
}
