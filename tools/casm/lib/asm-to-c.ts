// asm-to-c.ts — Translate a single x86 asm line to C-like pseudocode.
//
// Used by the pretty-printer to render raw asm lines inside <func> bodies.
// The translation is cosmetic, not semantic — it produces a "C-flavored"
// rendering that keeps asm semantics explicit.

export interface AsmToCResult {
  /** C-like rendering of the instruction. Empty string to suppress output. */
  cLine: string;
  /** Original asm text for use as a trailing comment. */
  asmComment: string;
}

// ── regex patterns ──────────────────────────────────────────────────────────

const R_MOV     = /^(mov(?:\.r)?)\s+(.+?),\s*(.+)$/i;
const R_ARITH2  = /^(add|sub|and|or|xor|shl|shr|sar)(\.r)?\s+(.+?),\s*(.+)$/i;
const R_IMUL3   = /^imul\s+(.+?),\s*(.+?),\s*(.+)$/i;
const R_IMUL2   = /^imul\s+(.+?),\s*(.+)$/i;
const R_UNARY   = /^(inc|dec|neg|not)\s+(.+)$/i;
const R_PUSH    = /^push\s+(.+)$/i;
const R_POP     = /^pop\s+(.+)$/i;
const R_CMP     = /^(cmp|test)\s+(.+?),\s*(.+)$/i;
const R_JCC     = /^(j[a-z]+)\s+(.+)$/i;
const R_CALL    = /^call\s+(.+)$/i;
const R_LES     = /^(les|lds)\s+(.+?),\s*(.+)$/i;
const R_LABEL   = /^(\.[A-Za-z_]\w*):$/;
const R_SPAN    = /^(SPAN|ENDSPAN)\b/;
const R_ENTER   = /^enter\s+/i;

// Jump condition → C-like operator
const JCC_MAP: Record<string, string> = {
  je: "==", jz: "==",
  jne: "!=", jnz: "!=",
  jg: ">", jnle: ">",
  jge: ">=", jnl: ">=",
  jl: "<", jnge: "<",
  jle: "<=", jng: "<=",
  ja: ">u", jnbe: ">u",
  jae: ">=u", jnb: ">=u", jnc: ">=u",
  jb: "<u", jnae: "<u", jc: "<u",
  jbe: "<=u", jna: "<=u",
  js: "sign", jns: "!sign",
  jo: "overflow", jno: "!overflow",
  jp: "parity", jpe: "parity",
  jnp: "!parity", jpo: "!parity",
};

// Arithmetic op → C operator
const ARITH_OP: Record<string, string> = {
  add: "+=", sub: "-=", and: "&=", or: "|=", xor: "^=",
  shl: "<<=", shr: ">>=", sar: ">>=",
};

// ── main entry point ────────────────────────────────────────────────────────

export function asmToC(rawLine: string): AsmToCResult {
  // Strip leading whitespace, preserve original for comment
  const trimmed = rawLine.trim();
  if (!trimmed) return { cLine: "", asmComment: "" };

  // Separate trailing ; comment
  let line = trimmed;
  let tailComment = "";
  const semiIdx = line.indexOf(";");
  if (semiIdx >= 0) {
    // Check it's not inside brackets
    const beforeSemi = line.slice(0, semiIdx);
    const openBrackets = (beforeSemi.match(/\[/g) || []).length;
    const closeBrackets = (beforeSemi.match(/\]/g) || []).length;
    if (openBrackets <= closeBrackets) {
      tailComment = line.slice(semiIdx + 1).trim();
      line = line.slice(0, semiIdx).trim();
    }
  }

  if (!line) {
    // Line was only a comment
    return { cLine: `// ${tailComment}`, asmComment: "" };
  }

  const asmComment = trimmed;
  let m: RegExpExecArray | null;

  // ── SPAN / ENDSPAN (suppress) ──
  if (R_SPAN.test(line)) return { cLine: "", asmComment };

  // ── enter (suppress — shown via func signature) ──
  if (R_ENTER.test(line)) return { cLine: "", asmComment };

  // ── label ──
  m = R_LABEL.exec(line);
  if (m) return { cLine: `${m[1]}:`, asmComment: "" };

  // Non-local labels (e.g., "some_label:")
  if (/^\w+:$/.test(line)) return { cLine: line, asmComment: "" };

  // ── mov ──
  m = R_MOV.exec(line);
  if (m) {
    const [, , dest, src] = m;
    return { cLine: `${dest} = ${src};`, asmComment };
  }

  // ── imul 3-operand ──
  m = R_IMUL3.exec(line);
  if (m) {
    const [, dest, src, konst] = m;
    return { cLine: `${dest} = ${src} * ${konst};`, asmComment };
  }

  // ── imul 2-operand ──
  m = R_IMUL2.exec(line);
  if (m) {
    const [, dest, src] = m;
    return { cLine: `${dest} *= ${src};`, asmComment };
  }

  // ── arithmetic / bitwise / shift ──
  m = R_ARITH2.exec(line);
  if (m) {
    const [, op, dotR, dest, src] = m;
    const opLower = op.toLowerCase();

    // sub.r reg, reg → clear
    if (opLower === "sub" && dotR && dest.toLowerCase() === src.toLowerCase()) {
      return { cLine: `${dest} = 0;`, asmComment };
    }
    // or.r reg, reg → test-zero
    if (opLower === "or" && dotR && dest.toLowerCase() === src.toLowerCase()) {
      return { cLine: `test(${dest});`, asmComment };
    }

    const cOp = ARITH_OP[opLower];
    if (cOp) {
      const suffix = opLower === "sar" ? "  // arithmetic" : "";
      return { cLine: `${dest} ${cOp} ${src};${suffix}`, asmComment };
    }
  }

  // ── unary ──
  m = R_UNARY.exec(line);
  if (m) {
    const [, op, operand] = m;
    switch (op.toLowerCase()) {
      case "inc": return { cLine: `${operand}++;`, asmComment };
      case "dec": return { cLine: `${operand}--;`, asmComment };
      case "neg": return { cLine: `${operand} = -${operand};`, asmComment };
      case "not": return { cLine: `${operand} = ~${operand};`, asmComment };
    }
  }

  // ── cmp / test ──
  m = R_CMP.exec(line);
  if (m) {
    const [, op, a, b] = m;
    return { cLine: `${op}(${a}, ${b});`, asmComment };
  }

  // ── jcc / jmp ──
  m = R_JCC.exec(line);
  if (m) {
    const [, jOp, target] = m;
    const jLower = jOp.toLowerCase();
    if (jLower === "jmp") {
      return { cLine: `goto ${target.replace(/^short /, "")};`, asmComment };
    }
    const cond = JCC_MAP[jLower];
    if (cond) {
      return { cLine: `if (${cond}) goto ${target};`, asmComment };
    }
    // Unknown jump variant — pass through
    return { cLine: `${jOp} ${target};`, asmComment };
  }

  // ── push ──
  m = R_PUSH.exec(line);
  if (m) return { cLine: `push(${m[1]});`, asmComment };

  // ── pop ──
  m = R_POP.exec(line);
  if (m) return { cLine: `${m[1]} = pop();`, asmComment };

  // ── call ──
  m = R_CALL.exec(line);
  if (m) return { cLine: `call(${m[1]});`, asmComment };

  // ── les / lds ──
  m = R_LES.exec(line);
  if (m) {
    const [, op, dest, src] = m;
    const seg = op.toLowerCase() === "les" ? "es" : "ds";
    return { cLine: `${seg}:${dest} = ${src};`, asmComment };
  }

  // ── simple instructions ──
  if (/^retf?$/i.test(line)) return { cLine: "return;", asmComment };
  if (/^leave$/i.test(line)) return { cLine: "", asmComment };
  if (/^nop$/i.test(line)) return { cLine: "", asmComment };
  if (/^cbw$/i.test(line)) return { cLine: "ax = (int16)al;", asmComment };
  if (/^cwd$/i.test(line)) return { cLine: "dx:ax = (int32)ax;", asmComment };
  if (/^push\s+cs$/i.test(line)) return { cLine: "", asmComment };  // part of call convention
  if (/^cli$/i.test(line)) return { cLine: "cli();", asmComment };
  if (/^sti$/i.test(line)) return { cLine: "sti();", asmComment };
  if (/^int\s+(.+)$/i.test(line)) {
    const im = /^int\s+(.+)$/i.exec(line)!;
    return { cLine: `int(${im[1]});`, asmComment };
  }

  // ── fallback: pass through as-is ──
  return { cLine: `${line};`, asmComment };
}

// ── comment alignment helper ────────────────────────────────────────────────

export function alignComment(codePart: string, comment: string, col = 44): string {
  if (!comment) return codePart;
  const gap = Math.max(2, col - codePart.length);
  return codePart + " ".repeat(gap) + "// " + comment;
}
