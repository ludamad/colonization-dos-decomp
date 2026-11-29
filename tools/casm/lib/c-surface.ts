// C89 surface syntax desugaring for CASM.
//
// Translates top-level C89 declarations and function definitions annotated with
// structured `/* @casm-... */` metadata headers (plus `#include "..."`) into the
// exact same ASTNode representation as CASM's XML tags (<mem>, <func-stub>,
// <func>, <struct>, <enum>, <include>, <c>).
//
// This layer is purely syntactic: it does NOT add any codegen hint keys to
// tools/casm/lib/v2/hints.ts and preserves 100% byte-identical lowering.

import type { ASTNode, LineNode, TagNode } from "./ast.ts";

export interface CSurfaceParseResult {
  readonly nodes: ASTNode[];
  readonly nextIndex: number;
}

type ParseFallback = (source: string, fileName: string) => ASTNode[];

function lineNode(text: string, lineNum: number, sourceFile: string): LineNode {
  return { kind: "line", text, lineNum, sourceFile };
}

function tagNode(name: string, children: ASTNode[], lineNum: number, sourceFile: string): TagNode {
  return { kind: "tag", name, children, lineNum, sourceFile };
}

function leafTag(name: string, value: string, lineNum: number, sourceFile: string): TagNode {
  return tagNode(name, [lineNode(value, lineNum, sourceFile)], lineNum, sourceFile);
}

// Parse `/* @casm-<kind> key=val flag key="quoted val" */` (single- or multi-line).
function readDirectiveComment(
  lines: readonly string[],
  startIdx: number,
  fileName: string,
): { kind: string; attrs: Map<string, string>; endIdx: number; lineNum: number } | undefined {
  const first = lines[startIdx].trim();
  const head = /^\/\*\s*@casm-(mem|stub|func|struct|enum|pad|thunk)\b/.exec(first);
  if (!head) return undefined;
  const kind = head[1];
  const lineNum = startIdx + 1;
  let idx = startIdx;
  let combined = first;
  while (!combined.includes("*/")) {
    idx++;
    if (idx >= lines.length) {
      throw new Error(`${fileName}:${lineNum}: unclosed /* @casm-${kind} ... */ header`);
    }
    combined += " " + lines[idx].trim();
  }
  const closePos = combined.indexOf("*/");
  const trailing = combined.slice(closePos + 2).trim();
  if (trailing.length > 0 && !trailing.startsWith("//") && !trailing.startsWith(";")) {
    throw new Error(`${fileName}:${lineNum}: @casm-${kind} comment must end on its own line before the C declaration`);
  }
  const inner = combined.slice(head[0].length, closePos).trim();
  const attrs = parseAttrs(inner, fileName, lineNum, kind);
  return { kind, attrs, endIdx: idx, lineNum };
}

function parseAttrs(
  inner: string,
  fileName: string,
  lineNum: number,
  kind: string,
): Map<string, string> {
  const attrs = new Map<string, string>();
  let pos = 0;
  while (pos < inner.length) {
    while (pos < inner.length && /\s/.test(inner[pos])) pos++;
    if (pos >= inner.length) break;
    const keyStart = pos;
    while (pos < inner.length && /[A-Za-z0-9_-]/.test(inner[pos])) pos++;
    const key = inner.slice(keyStart, pos);
    if (!key) {
      throw new Error(`${fileName}:${lineNum}: malformed @casm-${kind} attribute near '${inner.slice(pos)}'`);
    }
    while (pos < inner.length && /\s/.test(inner[pos])) pos++;
    let value = "true";
    if (inner[pos] === "=") {
      pos++;
      while (pos < inner.length && /\s/.test(inner[pos])) pos++;
      if (inner[pos] === '"' || inner[pos] === "'") {
        const quote = inner[pos++];
        let out = "";
        while (pos < inner.length && inner[pos] !== quote) {
          if (inner[pos] === "\\" && pos + 1 < inner.length) {
            pos++;
            out += inner[pos++];
          } else {
            out += inner[pos++];
          }
        }
        if (pos >= inner.length) {
          throw new Error(`${fileName}:${lineNum}: unterminated quoted value for '${key}' in @casm-${kind}`);
        }
        pos++; // closing quote
        value = out;
      } else {
        const valStart = pos;
        while (pos < inner.length && !/\s/.test(inner[pos])) pos++;
        value = inner.slice(valStart, pos);
      }
    }
    if (attrs.has(key)) {
      throw new Error(`${fileName}:${lineNum}: duplicate @casm-${kind} attribute '${key}'`);
    }
    attrs.set(key, value);
  }
  return attrs;
}

function validateAllowedKeys(
  attrs: Map<string, string>,
  allowed: ReadonlySet<string>,
  kind: string,
  fileName: string,
  lineNum: number,
): void {
  for (const key of attrs.keys()) {
    if (!allowed.has(key)) {
      throw new Error(`${fileName}:${lineNum}: unknown @casm-${kind} attribute '${key}'`);
    }
  }
}

// Advance past blank lines and single-line comments to find the C declaration start.
function skipTrivia(lines: readonly string[], startIdx: number): number {
  let idx = startIdx;
  while (idx < lines.length) {
    const t = lines[idx].trim();
    if (!t || t.startsWith("//") || t.startsWith(";")) {
      idx++;
      continue;
    }
    break;
  }
  return idx;
}

// Collect lines until an unquoted/uncommented target character (`;` or `{`).
function collectUntilChar(
  lines: readonly string[],
  startIdx: number,
  target: ";" | "{",
  fileName: string,
  startLine: number,
  context: string,
): { text: string; endIdx: number; matchCol: number } {
  let inBlockComment = false;
  const collected: string[] = [];
  for (let idx = startIdx; idx < lines.length; idx++) {
    const raw = lines[idx];
    let inStr: '"' | "'" | null = null;
    for (let c = 0; c < raw.length; c++) {
      const ch = raw[c];
      const next = raw[c + 1];
      if (inBlockComment) {
        if (ch === "*" && next === "/") { inBlockComment = false; c++; }
        continue;
      }
      if (inStr) {
        if (ch === "\\") { c++; continue; }
        if (ch === inStr) inStr = null;
        continue;
      }
      if (ch === "/" && next === "/") break;
      if (ch === "/" && next === "*") { inBlockComment = true; c++; continue; }
      if (ch === '"' || ch === "'") { inStr = ch; continue; }
      if (ch === target) {
        collected.push(raw.slice(0, c));
        return { text: collected.join("\n"), endIdx: idx, matchCol: c };
      }
    }
    collected.push(raw);
  }
  throw new Error(`${fileName}:${startLine}: expected '${target}' in ${context}`);
}

// Collect a balanced `{ ... }` block starting at `openIdx` line, `openCol` column.
function collectBraceBlock(
  lines: readonly string[],
  openIdx: number,
  openCol: number,
  fileName: string,
  startLine: number,
  context: string,
): { bodyLines: string[]; closeIdx: number; afterClose: string } {
  let depth = 0;
  let inBlockComment = false;
  const bodyLines: string[] = [];
  for (let idx = openIdx; idx < lines.length; idx++) {
    const raw = lines[idx];
    const startCol = idx === openIdx ? openCol : 0;
    let inStr: '"' | "'" | null = null;
    for (let c = startCol; c < raw.length; c++) {
      const ch = raw[c];
      const next = raw[c + 1];
      if (inBlockComment) {
        if (ch === "*" && next === "/") { inBlockComment = false; c++; }
        continue;
      }
      if (inStr) {
        if (ch === "\\") { c++; continue; }
        if (ch === inStr) inStr = null;
        continue;
      }
      if (ch === "/" && next === "/") break;
      if (ch === "/" && next === "*") { inBlockComment = true; c++; continue; }
      if (ch === '"' || ch === "'") { inStr = ch; continue; }
      if (ch === "{") {
        depth++;
      } else if (ch === "}") {
        depth--;
        if (depth === 0) {
          if (idx === openIdx) {
            bodyLines.push(raw.slice(openCol + 1, c));
          } else {
            const prefix = raw.slice(0, c);
            if (prefix.trim().length > 0) bodyLines.push(prefix);
          }
          return { bodyLines, closeIdx: idx, afterClose: raw.slice(c + 1) };
        }
      }
    }
    if (idx === openIdx) {
      const rest = raw.slice(openCol + 1);
      if (rest.trim().length > 0) bodyLines.push(rest);
    } else {
      bodyLines.push(raw);
    }
  }
  throw new Error(`${fileName}:${startLine}: unclosed '{' in ${context}`);
}

function stripCComments(text: string): string {
  return text
    .replace(/\/\*[\s\S]*?\*\//g, " ")
    .replace(/\/\/[^\n]*/g, " ")
    .replace(/\s+/g, " ")
    .trim();
}

// Parse a C89 variable/global declarator (with optional leading `extern`/`static`):
//   extern struct CrtStream *ovl24_text_stream
//   extern uint8_t ovl24_record_extension[5]
//   extern void (far *ovl29_cleanup_callback)(void)
function parseCDeclarator(
  rawDecl: string,
  addressSpace: string | undefined,
  fileName: string,
  lineNum: number,
): { name: string; type: string } {
  const clean = stripCComments(rawDecl).replace(/^(?:extern|static)\s+/, "").trim();
  // Function pointer: `<ret> ([far|__far] [pascal|__pascal] *<name>)(<params>)`
  const fnPtr = /^(.+?)\s*\(\s*((?:(?:(?:__)?far|(?:__)?pascal)\s*)*)\*\s*([?A-Za-z_]\w*)\s*\)\s*\((.*)\)$/.exec(clean);
  if (fnPtr) {
    const ret = fnPtr[1].trim();
    const rawQual = fnPtr[2];
    const hasFar = /(?:__)?far\b/.test(rawQual);
    const hasPascal = /(?:__)?pascal\b/.test(rawQual);
    const qual = `${hasFar ? "far " : ""}${hasPascal ? "pascal " : ""}`;
    const name = fnPtr[3];
    const params = fnPtr[4].trim() || "void";
    return { name, type: `${ret} (${qual}*)(${params})` };
  }
  // Scalar, pointer, or array: `<type-and-stars> <name>[<dims>]`
  const simple = /^(.+?)([?A-Za-z_]\w*)\s*((?:\[\s*\d*\s*\])?)$/.exec(clean);
  if (!simple) {
    throw new Error(`${fileName}:${lineNum}: cannot parse C global declaration '${clean}'`);
  }
  let baseType = simple[1].trim();
  const name = simple[2];
  const arraySuffix = simple[3].replace(/\s+/g, "");
  if (addressSpace === "far") {
    // tags/struct.ts memoryAddressSpace requires `StructName*` without `struct `, `far`, or space.
    baseType = baseType.replace(/^struct\s+/, "").replace(/\s*(?:(?:__)?far\s+)?\*$/, "*");
  }
  const fullType = arraySuffix ? `${baseType}${arraySuffix}` : baseType;
  return { name, type: fullType };
}

// Parse a C89 function signature: `[extern|static] <ret> <name>(<params>)`
function parseCFunctionSignature(
  rawSig: string,
  fileName: string,
  lineNum: number,
): { returnType: string; name: string; params: string } {
  const clean = stripCComments(rawSig).replace(/^(?:extern|static)\s+/, "").trim();
  // Find the matching parameter list `(...)` at the end of the signature.
  if (!clean.endsWith(")")) {
    throw new Error(`${fileName}:${lineNum}: expected parameter list '(...)' in C function signature '${clean}'`);
  }
  let depth = 0;
  let openPos = -1;
  for (let i = clean.length - 1; i >= 0; i--) {
    if (clean[i] === ")") depth++;
    else if (clean[i] === "(") {
      depth--;
      if (depth === 0) { openPos = i; break; }
    }
  }
  if (openPos < 0) {
    throw new Error(`${fileName}:${lineNum}: unmatched '(' in C function signature '${clean}'`);
  }
  const beforeParams = clean.slice(0, openPos).trim();
  const rawParams = clean.slice(openPos + 1, -1).trim();
  const nameMatch = /^(.+?)([?A-Za-z_]\w*)$/.exec(beforeParams);
  if (!nameMatch) {
    throw new Error(`${fileName}:${lineNum}: cannot parse return type and function name in '${beforeParams}'`);
  }
  const returnType = nameMatch[1].trim();
  const name = nameMatch[2];
  const params = rawParams === "void" ? "" : rawParams;
  return { returnType, name, params };
}

const MEM_KEYS = new Set(["addr", "sav-offset", "address-space", "note", "type"]);
const STUB_KEYS = new Set(["addr", "seg", "size", "cc", "call-convention", "reg-args", "return-abi", "note"]);
const FUNC_KEYS = new Set([
  "addr", "seg", "size", "cc", "call-convention", "reg-args", "spill-args",
  "save-regs", "locals", "returns", "return-abi", "no-prologue", "frame-prologue",
  "overlay", "thunk", "note", "reg-locals", "raw-reg-locals", "far-offset-cache",
  "label", "pad-after", "raw", "compact",
]);
const STRUCT_KEYS = new Set(["size", "base", "count", "note"]);
const FIELD_KEYS = new Set(["offset", "size", "type", "note"]);
const ENUM_KEYS = new Set(["note"]);
const PAD_KEYS = new Set(["bytes", "byte"]);
const THUNK_KEYS = new Set(["target", "label", "note"]);

// Try to parse a top-level C-surface construct starting at `lines[startIdx]`.
// Returns undefined if `lines[startIdx]` is not a C-surface construct.
export function tryParseCSurface(
  lines: readonly string[],
  startIdx: number,
  fileName: string,
  parseNested: ParseFallback,
): CSurfaceParseResult | undefined {
  const trimmed = lines[startIdx].trim();
  const lineNum = startIdx + 1;

  // 1. `#include "file"` / `#include <std.h>` and standard C header guards
  if (trimmed.startsWith("#")) {
    if (trimmed.startsWith("#include")) {
      const localInc = /^#include\s+"([^"]+)"(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.exec(trimmed);
      if (localInc) {
        return {
          nodes: [leafTag("include", localInc[1], lineNum, fileName)],
          nextIndex: startIdx + 1,
        };
      }
      const sysInc = /^#include\s+<([^>]+)>(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.exec(trimmed);
      if (sysInc) {
        // Standard C headers (e.g. <stdint.h>) are metadata for host C tooling; ignore in CASM.
        return { nodes: [], nextIndex: startIdx + 1 };
      }
      throw new Error(`${fileName}:${lineNum}: malformed #include directive '${trimmed}'`);
    }
    if (/^#\s*(?:pragma\s+once|ifndef\s+[A-Za-z_]\w*|define\s+[A-Za-z_]\w*|endif)(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.test(trimmed)) {
      return { nodes: [], nextIndex: startIdx + 1 };
    }
  }

  // 1b. Plain top-level C `enum Name { ... };` (no `@casm-enum` header required)
  if (/^enum\s+[A-Za-z_]\w*\s*(?:\{|$)/.test(trimmed)) {
    const { text: header, endIdx: openIdx, matchCol } = collectUntilChar(lines, startIdx, "{", fileName, lineNum, "enum declaration");
    const m = /^enum\s+([A-Za-z_]\w*)$/.exec(stripCComments(header));
    if (m) {
      const { bodyLines, closeIdx, afterClose } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `enum ${m[1]}`);
      let finalIdx = closeIdx;
      if (!afterClose.trim().startsWith(";")) {
        const semi = collectUntilChar(lines, closeIdx + 1, ";", fileName, lineNum, `enum ${m[1]} ';'`);
        finalIdx = semi.endIdx;
      }
      const children: ASTNode[] = [leafTag("name", m[1], lineNum, fileName)];
      for (let bi = 0; bi < bodyLines.length; bi++) {
        children.push(lineNode(bodyLines[bi], openIdx + 1 + bi, fileName));
      }
      return { nodes: [tagNode("enum", children, lineNum, fileName)], nextIndex: finalIdx + 1 };
    }
  }

  // 1b2. Plain top-level C forward declaration `struct Name;` or `struct Name { ... };`
  if (/^struct\s+[A-Za-z_]\w*\s*;(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.test(trimmed)) {
    return { nodes: [], nextIndex: startIdx + 1 };
  }
  if (/^struct\s+[A-Za-z_]\w*\s*(?:\{|$)/.test(trimmed)) {
    const { text: header, endIdx: openIdx, matchCol } = collectUntilChar(lines, startIdx, "{", fileName, lineNum, "struct declaration");
    const m = /^struct\s+([A-Za-z_]\w*)$/.exec(stripCComments(header));
    if (m) {
      const { bodyLines, closeIdx, afterClose } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `struct ${m[1]}`);
      let finalIdx = closeIdx;
      if (!afterClose.trim().startsWith(";")) {
        const semi = collectUntilChar(lines, closeIdx + 1, ";", fileName, lineNum, `struct ${m[1]} ';'`);
        finalIdx = semi.endIdx;
      }
      const children: ASTNode[] = [leafTag("name", m[1], lineNum, fileName)];
      for (let fi = 0; fi < bodyLines.length; fi++) {
        const ft = bodyLines[fi].trim();
        if (!ft || ft.startsWith("//") || ft.startsWith(";")) continue;
        if (ft.startsWith("/*") && ft.endsWith("*/") && !/^\/\*\s*@casm-/.test(ft)) continue;
        const fLine = openIdx + 1 + fi;
        let fAttrs = new Map<string, string>();
        let declText = ft;
        const fHead = /^\/\*\s*@casm-field\b([\s\S]*?)\*\/\s*(.*)$/.exec(ft);
        if (fHead) {
          fAttrs = parseAttrs(fHead[1].trim(), fileName, fLine, "field");
          validateAllowedKeys(fAttrs, FIELD_KEYS, "field", fileName, fLine);
          declText = fHead[2].trim();
          if (!declText) {
            fi++;
            declText = (bodyLines[fi] ?? "").trim();
          }
        }
        const semiPos = declText.indexOf(";");
        if (semiPos < 0) {
          throw new Error(`${fileName}:${fLine}: struct ${m[1]} field declaration must end with ';'`);
        }
        const { name: fname, type: ftype } = parseCDeclarator(declText.slice(0, semiPos), undefined, fileName, fLine);
        const fChildren: ASTNode[] = [leafTag("name", fname, fLine, fileName)];
        if (fAttrs.has("offset")) fChildren.push(leafTag("offset", fAttrs.get("offset")!, fLine, fileName));
        if (fAttrs.has("size")) fChildren.push(leafTag("size", fAttrs.get("size")!, fLine, fileName));
        fChildren.push(leafTag("type", fAttrs.get("type") ?? ftype, fLine, fileName));
        if (fAttrs.has("note")) fChildren.push(leafTag("note", fAttrs.get("note")!, fLine, fileName));
        children.push(tagNode("field", fChildren, fLine, fileName));
      }
      return { nodes: [tagNode("struct", children, lineNum, fileName)], nextIndex: finalIdx + 1 };
    }
  }

  // 1c. Top-level `static inline <ret> <name>(<params>) { ... }` C helper
  if (/^(?:static\s+inline|inline\s+static)\b/.test(trimmed)) {
    const { text: sigText, endIdx: openIdx, matchCol } = collectUntilChar(lines, startIdx, "{", fileName, lineNum, "static inline function");
    const strippedSig = sigText.replace(/^\s*(?:static\s+inline|inline\s+static)\s+/, "");
    const { name } = parseCFunctionSignature(strippedSig, fileName, lineNum);
    const { bodyLines, closeIdx } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `static inline ${name}`);
    const sourceLines: ASTNode[] = [
      lineNode(`${strippedSig.trim()} {`, lineNum, fileName),
      ...bodyLines.map((l, bi) => lineNode(l, openIdx + 1 + bi, fileName)),
      lineNode("}", closeIdx + 1, fileName),
    ];
    const children: ASTNode[] = [
      leafTag("name", name, lineNum, fileName),
      tagNode("source", sourceLines, lineNum, fileName),
    ];
    return { nodes: [tagNode("inline-func", children, lineNum, fileName)], nextIndex: closeIdx + 1 };
  }

  // 2. `/* @casm-<kind> ... */`
  const directive = readDirectiveComment(lines, startIdx, fileName);
  if (!directive) return undefined;

  const { kind, attrs, endIdx } = directive;

  if (kind === "pad") {
    validateAllowedKeys(attrs, PAD_KEYS, kind, fileName, lineNum);
    const count = parseInt(attrs.get("bytes") ?? "1", 10);
    const fillByte = attrs.get("byte") ?? "0x90";
    if (!Number.isInteger(count) || count < 1) {
      throw new Error(`${fileName}:${lineNum}: @casm-pad requires a positive byte count`);
    }
    const dbLine = `    db ${Array(count).fill(fillByte).join(", ")}`;
    return { nodes: [lineNode(dbLine, lineNum, fileName)], nextIndex: endIdx + 1 };
  }

  if (kind === "thunk") {
    validateAllowedKeys(attrs, THUNK_KEYS, kind, fileName, lineNum);
    const target = attrs.get("target");
    const m = target ? /^(0x[0-9A-Fa-f]+):(0x[0-9A-Fa-f]+)$/.exec(target) : null;
    if (!m) {
      throw new Error(`${fileName}:${lineNum}: @casm-thunk requires target=0xSEG:0xOFF`);
    }
    const outNodes: ASTNode[] = [];
    if (attrs.has("label")) {
      for (const lbl of attrs.get("label")!.split(",").map(s => s.trim()).filter(Boolean)) {
        outNodes.push(lineNode(`${lbl}:`, lineNum, fileName));
      }
    }
    outNodes.push(lineNode(`    jmp word ${m[1]}:word ${m[2]}`, lineNum, fileName));
    return { nodes: outNodes, nextIndex: endIdx + 1 };
  }

  const declStart = skipTrivia(lines, endIdx + 1);
  if (declStart >= lines.length) {
    throw new Error(`${fileName}:${lineNum}: expected C declaration after @casm-${kind}`);
  }

  if (kind === "mem") {
    validateAllowedKeys(attrs, MEM_KEYS, kind, fileName, lineNum);
    const { text, endIdx: semiIdx } = collectUntilChar(lines, declStart, ";", fileName, lineNum, "@casm-mem declaration");
    const addressSpace = attrs.get("address-space");
    const { name, type } = parseCDeclarator(text, addressSpace, fileName, lineNum);
    const children: ASTNode[] = [leafTag("name", name, lineNum, fileName)];
    if (attrs.has("addr")) children.push(leafTag("addr", attrs.get("addr")!, lineNum, fileName));
    if (attrs.has("sav-offset")) children.push(leafTag("sav-offset", attrs.get("sav-offset")!, lineNum, fileName));
    children.push(leafTag("type", attrs.get("type") ?? type, lineNum, fileName));
    if (addressSpace) children.push(leafTag("address-space", addressSpace, lineNum, fileName));
    if (attrs.has("note")) children.push(leafTag("note", attrs.get("note")!, lineNum, fileName));
    return { nodes: [tagNode("mem", children, lineNum, fileName)], nextIndex: semiIdx + 1 };
  }

  if (kind === "stub") {
    validateAllowedKeys(attrs, STUB_KEYS, kind, fileName, lineNum);
    const { text, endIdx: semiIdx } = collectUntilChar(lines, declStart, ";", fileName, lineNum, "@casm-stub prototype");
    const { returnType, name, params } = parseCFunctionSignature(text, fileName, lineNum);
    const children: ASTNode[] = [
      leafTag("name", name, lineNum, fileName),
      leafTag("addr", attrs.get("addr") ?? "", lineNum, fileName),
    ];
    if (!attrs.has("addr")) {
      throw new Error(`${fileName}:${lineNum}: @casm-stub '${name}' requires addr=...`);
    }
    if (attrs.has("seg")) children.push(leafTag("seg", attrs.get("seg")!, lineNum, fileName));
    if (attrs.has("size")) children.push(leafTag("size", attrs.get("size")!, lineNum, fileName));
    children.push(leafTag("params", params, lineNum, fileName));
    if (attrs.has("reg-args")) children.push(leafTag("reg-args", attrs.get("reg-args")!, lineNum, fileName));
    children.push(leafTag("return-type", returnType, lineNum, fileName));
    if (attrs.has("return-abi")) children.push(leafTag("return-abi", attrs.get("return-abi")!, lineNum, fileName));
    const cc = attrs.get("cc") ?? attrs.get("call-convention");
    if (cc) children.push(leafTag("call-convention", cc, lineNum, fileName));
    if (attrs.has("note")) children.push(leafTag("note", attrs.get("note")!, lineNum, fileName));
    return { nodes: [tagNode("func-stub", children, lineNum, fileName)], nextIndex: semiIdx + 1 };
  }

  if (kind === "enum") {
    validateAllowedKeys(attrs, ENUM_KEYS, kind, fileName, lineNum);
    const { text: header, endIdx: openIdx, matchCol } = collectUntilChar(lines, declStart, "{", fileName, lineNum, "@casm-enum");
    const m = /^enum\s+([A-Za-z_]\w*)$/.exec(stripCComments(header));
    if (!m) throw new Error(`${fileName}:${lineNum}: expected 'enum Name {' after @casm-enum, got '${header.trim()}'`);
    const { bodyLines, closeIdx, afterClose } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `enum ${m[1]}`);
    let finalIdx = closeIdx;
    if (!afterClose.trim().startsWith(";")) {
      const semi = collectUntilChar(lines, closeIdx + 1, ";", fileName, lineNum, `enum ${m[1]} ';'`);
      finalIdx = semi.endIdx;
    }
    const children: ASTNode[] = [leafTag("name", m[1], lineNum, fileName)];
    if (attrs.has("note")) children.push(leafTag("note", attrs.get("note")!, lineNum, fileName));
    for (let bi = 0; bi < bodyLines.length; bi++) {
      children.push(lineNode(bodyLines[bi], openIdx + 1 + bi, fileName));
    }
    return { nodes: [tagNode("enum", children, lineNum, fileName)], nextIndex: finalIdx + 1 };
  }

  if (kind === "struct") {
    validateAllowedKeys(attrs, STRUCT_KEYS, kind, fileName, lineNum);
    const { text: header, endIdx: openIdx, matchCol } = collectUntilChar(lines, declStart, "{", fileName, lineNum, "@casm-struct");
    const m = /^struct\s+([A-Za-z_]\w*)$/.exec(stripCComments(header));
    if (!m) throw new Error(`${fileName}:${lineNum}: expected 'struct Name {' after @casm-struct, got '${header.trim()}'`);
    const { bodyLines, closeIdx, afterClose } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `struct ${m[1]}`);
    let finalIdx = closeIdx;
    if (!afterClose.trim().startsWith(";")) {
      const semi = collectUntilChar(lines, closeIdx + 1, ";", fileName, lineNum, `struct ${m[1]} ';'`);
      finalIdx = semi.endIdx;
    }
    const children: ASTNode[] = [leafTag("name", m[1], lineNum, fileName)];
    if (attrs.has("size")) children.push(leafTag("size", attrs.get("size")!, lineNum, fileName));
    if (attrs.has("base")) children.push(leafTag("base", attrs.get("base")!, lineNum, fileName));
    if (attrs.has("count")) children.push(leafTag("count", attrs.get("count")!, lineNum, fileName));
    if (attrs.has("note")) children.push(leafTag("note", attrs.get("note")!, lineNum, fileName));
    // Parse fields: `/* @casm-field offset=0x00 size=2 [type=...] [note="..."] */ <C-type> <name>;`
    for (let fi = 0; fi < bodyLines.length; fi++) {
      const ft = bodyLines[fi].trim();
      if (!ft || ft.startsWith("//") || ft.startsWith(";")) continue;
      if (ft.startsWith("/*") && ft.endsWith("*/") && !/^\/\*\s*@casm-/.test(ft)) continue;
      const fHead = /^\/\*\s*@casm-field\b([\s\S]*?)\*\/\s*(.*)$/.exec(ft);
      if (!fHead) {
        throw new Error(`${fileName}:${openIdx + 1 + fi}: struct ${m[1]} field requires /* @casm-field offset=... */`);
      }
      const fLine = openIdx + 1 + fi;
      const fAttrs = parseAttrs(fHead[1].trim(), fileName, fLine, "field");
      validateAllowedKeys(fAttrs, FIELD_KEYS, "field", fileName, fLine);
      let declText = fHead[2].trim();
      if (!declText) {
        fi++;
        declText = (bodyLines[fi] ?? "").trim();
      }
      const semiPos = declText.indexOf(";");
      if (semiPos < 0) {
        throw new Error(`${fileName}:${fLine}: struct ${m[1]} field declaration must end with ';'`);
      }
      const { name: fname, type: ftype } = parseCDeclarator(declText.slice(0, semiPos), undefined, fileName, fLine);
      const fChildren: ASTNode[] = [leafTag("name", fname, fLine, fileName)];
      if (fAttrs.has("offset")) fChildren.push(leafTag("offset", fAttrs.get("offset")!, fLine, fileName));
      if (fAttrs.has("size")) fChildren.push(leafTag("size", fAttrs.get("size")!, fLine, fileName));
      fChildren.push(leafTag("type", fAttrs.get("type") ?? ftype, fLine, fileName));
      if (fAttrs.has("note")) fChildren.push(leafTag("note", fAttrs.get("note")!, fLine, fileName));
      children.push(tagNode("field", fChildren, fLine, fileName));
    }
    return { nodes: [tagNode("struct", children, lineNum, fileName)], nextIndex: finalIdx + 1 };
  }

  // kind === "func"
  validateAllowedKeys(attrs, FUNC_KEYS, kind, fileName, lineNum);
  const { text: sigText, endIdx: openIdx, matchCol } = collectUntilChar(lines, declStart, "{", fileName, lineNum, "@casm-func definition");
  const { returnType, name, params } = parseCFunctionSignature(sigText, fileName, lineNum);
  const { bodyLines, closeIdx } = collectBraceBlock(lines, openIdx, matchCol, fileName, lineNum, `function ${name}`);

  const outNodes: ASTNode[] = [];
  if (attrs.has("label")) {
    for (const lbl of attrs.get("label")!.split(",").map(s => s.trim()).filter(Boolean)) {
      outNodes.push(lineNode(`${lbl}:`, lineNum, fileName));
    }
  }

  const children: ASTNode[] = [
    leafTag("name", name, lineNum, fileName),
    leafTag("addr", attrs.get("addr") ?? "", lineNum, fileName),
  ];
  if (!attrs.has("addr")) {
    throw new Error(`${fileName}:${lineNum}: @casm-func '${name}' requires addr=...`);
  }
  if (attrs.has("seg")) children.push(leafTag("seg", attrs.get("seg")!, lineNum, fileName));
  if (attrs.has("size")) children.push(leafTag("size", attrs.get("size")!, lineNum, fileName));
  children.push(leafTag("params", params, lineNum, fileName));
  if (attrs.has("reg-args")) children.push(leafTag("reg-args", attrs.get("reg-args")!, lineNum, fileName));
  if (attrs.has("spill-args")) children.push(leafTag("spill-args", attrs.get("spill-args")!, lineNum, fileName));
  if (attrs.has("save-regs")) children.push(leafTag("save-regs", attrs.get("save-regs")!, lineNum, fileName));
  if (attrs.has("locals")) children.push(leafTag("locals", attrs.get("locals")!, lineNum, fileName));
  if (attrs.has("returns")) children.push(leafTag("returns", attrs.get("returns")!, lineNum, fileName));
  children.push(leafTag("return-type", returnType, lineNum, fileName));
  if (attrs.has("return-abi")) children.push(leafTag("return-abi", attrs.get("return-abi")!, lineNum, fileName));
  const cc = attrs.get("cc") ?? attrs.get("call-convention");
  if (cc) children.push(leafTag("call-convention", cc, lineNum, fileName));
  if (attrs.has("no-prologue")) {
    const v = attrs.get("no-prologue")!;
    if (v !== "" && v !== "true") {
      throw new Error(`${fileName}:${lineNum}: @casm-func '${name}' flag no-prologue does not accept '${v}'`);
    }
    children.push(tagNode("no-prologue", [], lineNum, fileName));
  }
  if (attrs.has("frame-prologue")) children.push(leafTag("frame-prologue", attrs.get("frame-prologue")!, lineNum, fileName));
  if (attrs.has("overlay")) children.push(leafTag("overlay", attrs.get("overlay")!, lineNum, fileName));
  if (attrs.has("thunk")) children.push(leafTag("thunk", attrs.get("thunk")!, lineNum, fileName));
  if (attrs.has("reg-locals")) children.push(leafTag("reg-locals", attrs.get("reg-locals")!, lineNum, fileName));
  if (attrs.has("raw-reg-locals")) children.push(leafTag("raw-reg-locals", attrs.get("raw-reg-locals")!, lineNum, fileName));
  if (attrs.has("far-offset-cache")) children.push(leafTag("far-offset-cache", attrs.get("far-offset-cache")!, lineNum, fileName));
  if (attrs.has("compact")) children.push(leafTag("compact", attrs.get("compact")!, lineNum, fileName));
  if (attrs.has("note")) children.push(leafTag("note", attrs.get("note")!, lineNum, fileName));

  if (attrs.has("raw")) {
    const v = attrs.get("raw")!;
    if (v !== "" && v !== "true") {
      throw new Error(`${fileName}:${lineNum}: @casm-func '${name}' flag raw does not accept '${v}'`);
    }
  }
  const isRawMixed = attrs.has("raw") || bodyLines.some(l => /^\s*<c(?:\s|>)/.test(l));
  if (isRawMixed) {
    children.push(...parseNested(bodyLines.join("\n"), fileName));
  } else {
    const hasBackendMarker = /^\s*\/\*\s*@casm-backend\s+v2\s*\*\//.test(bodyLines.join("\n"));
    const cChildren: ASTNode[] = [];
    if (!hasBackendMarker) {
      cChildren.push({ kind: "line", text: "  /* @casm-backend v2 */", lineNum: openIdx + 1, sourceFile: fileName, fromCSurface: true });
    }
    for (let bi = 0; bi < bodyLines.length; bi++) {
      cChildren.push({ kind: "line", text: bodyLines[bi], lineNum: openIdx + 1 + bi, sourceFile: fileName, fromCSurface: true });
    }
    children.push(tagNode("c", cChildren, openIdx + 1, fileName));
  }

  outNodes.push(tagNode("func", children, lineNum, fileName));

  if (attrs.has("pad-after")) {
    const padCount = parseInt(attrs.get("pad-after")!, 10);
    if (!Number.isInteger(padCount) || padCount < 1) {
      throw new Error(`${fileName}:${lineNum}: @casm-func '${name}' pad-after must be a positive integer`);
    }
    outNodes.push(lineNode(`    db ${Array(padCount).fill("0x90").join(", ")}`, closeIdx + 1, fileName));
  }

  return { nodes: outNodes, nextIndex: closeIdx + 1 };
}
