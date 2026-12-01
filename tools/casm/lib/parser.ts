import type { ASTNode, TagNode } from "./ast.ts";
import { tryParseCSurface } from "./c-surface.ts";

// ── tag name pattern ─────────────────────────────────────────────────────────
// Grammar: bare tag names only — no attributes, no self-closing.
//   <tagname>              block open
//   </tagname>             close
//   <tagname>val</tagname> inline value (whole line)
//
// Attributes are NOT supported except the metadata-only c-draft gap. Use child tags otherwise:
//   BAD:  <func name="foo">
//   GOOD: <func><name>foo</name>...

// Block open: exactly <tagname>
const R_OPEN   = /^<([\w-]+)>$/;
// Close: </tagname>
const R_CLOSE  = /^<\/([\w-]+)>$/;
// Inline value: <tagname>content</tagname>
const R_INLINE = /^<([\w-]+)>(.*)<\/\1>$/;
// Detect old attribute syntax for a helpful error message
const R_ATTR   = /^<([\w-]+)\s[^>]*>/;
// The only attribute-backed tag has opaque source text, not an executable
// CASM subtree. Represent its category as the ordinary synthetic gap child.
const R_DRAFT = /^<c-draft\s+gap\s*=\s*(?:"([A-Za-z0-9_.-]+)"|'([A-Za-z0-9_.-]+)')\s*>/;

// ── conditional compilation pre-pass (#ifdef __CASM__ / #ifndef / #else / #endif) ─
// Enables single-source C89 files and shared headers to provide target-specific
// `static inline` helpers and `#include`s for CASM (16-bit DOS byte-exact) vs
// host C compilers (GCC/Clang native 64-bit) while preserving exact line numbers.
interface CondFrame {
  readonly lineNum: number;
  readonly parentActive: boolean;
  active: boolean;
  seenTrue: boolean;
  seenElse: boolean;
}

function stripTrailingLineComment(text: string): string {
  return text.replace(/\/\/.*$/, "").replace(/\/\*[\s\S]*?\*\//g, "").trim();
}

function evalCondExpr(rawExpr: string, macros: ReadonlySet<string>, fileName: string, lineNum: number): boolean {
  const expr = stripTrailingLineComment(rawExpr);
  if (!expr) {
    throw new Error(`${fileName}:${lineNum}: empty #if/#elif condition`);
  }
  const evalAtom = (atomRaw: string): boolean => {
    const atom = atomRaw.trim();
    if (atom === "1") return true;
    if (atom === "0") return false;
    const defM = /^(!)?\s*defined\s*(?:\(\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*))$/.exec(atom);
    if (defM) {
      const name = defM[2] ?? defM[3];
      const has = macros.has(name);
      return defM[1] ? !has : has;
    }
    const negM = /^!\s*([A-Za-z_]\w*)$/.exec(atom);
    if (negM) return !macros.has(negM[1]);
    if (/^[A-Za-z_]\w*$/.test(atom)) return macros.has(atom);
    throw new Error(`${fileName}:${lineNum}: unsupported #if/#elif expression '${atom}'`);
  };
  // Evaluate `||` over `&&` terms.
  return expr.split("||").some(orPart =>
    orPart.split("&&").every(andPart => evalAtom(andPart)),
  );
}

function preprocessConditionals(rawLines: readonly string[], fileName: string): string[] {
  const out: string[] = [];
  const macros = new Set<string>(["__CASM__"]);
  const envDefs = process.env.CASM_DEFINES;
  if (envDefs) {
    for (const d of envDefs.split(/[,\s]+/)) {
      if (d) macros.add(d);
    }
  }
  const condStack: CondFrame[] = [];
  let inDraft = false;
  let inBlockComment = false;

  const isActive = (): boolean =>
    condStack.length === 0 ? true : condStack[condStack.length - 1].active;

  for (let i = 0; i < rawLines.length; i++) {
    const raw = rawLines[i];
    const lineNum = i + 1;
    const t = raw.trim();

    if (inDraft) {
      out.push(isActive() ? raw : "");
      if (t === "</c-draft>" || t.startsWith("</c-draft>;") || /^<\/c-draft>\s*;/.test(t)) {
        inDraft = false;
      }
      continue;
    }

    if (!inBlockComment && t.startsWith("#")) {
      const ifdefM = /^#\s*(ifdef|ifndef)\s+([A-Za-z_]\w*)(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.exec(t);
      if (ifdefM) {
        const parentActive = isActive();
        const cond = ifdefM[1] === "ifdef" ? macros.has(ifdefM[2]) : !macros.has(ifdefM[2]);
        const active = parentActive && cond;
        condStack.push({ lineNum, parentActive, active, seenTrue: active, seenElse: false });
        out.push("");
        continue;
      }
      const ifM = /^#\s*if\s+(.+)$/.exec(t);
      if (ifM) {
        const parentActive = isActive();
        const cond = parentActive ? evalCondExpr(ifM[1], macros, fileName, lineNum) : false;
        const active = parentActive && cond;
        condStack.push({ lineNum, parentActive, active, seenTrue: active, seenElse: false });
        out.push("");
        continue;
      }
      const elifM = /^#\s*elif\s+(.+)$/.exec(t);
      if (elifM) {
        if (!condStack.length) {
          throw new Error(`${fileName}:${lineNum}: unexpected #elif without matching #if/#ifdef`);
        }
        const top = condStack[condStack.length - 1];
        if (top.seenElse) {
          throw new Error(`${fileName}:${lineNum}: #elif after #else`);
        }
        if (top.parentActive && !top.seenTrue) {
          const cond = evalCondExpr(elifM[1], macros, fileName, lineNum);
          top.active = cond;
          if (cond) top.seenTrue = true;
        } else {
          top.active = false;
        }
        out.push("");
        continue;
      }
      if (/^#\s*else(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.test(t)) {
        if (!condStack.length) {
          throw new Error(`${fileName}:${lineNum}: unexpected #else without matching #if/#ifdef`);
        }
        const top = condStack[condStack.length - 1];
        if (top.seenElse) {
          throw new Error(`${fileName}:${lineNum}: duplicate #else`);
        }
        top.seenElse = true;
        top.active = top.parentActive && !top.seenTrue;
        if (top.active) top.seenTrue = true;
        out.push("");
        continue;
      }
      if (/^#\s*endif(?:\s*(?:\/\/.*|\/\*.*\*\/))?$/.test(t)) {
        if (!condStack.length) {
          throw new Error(`${fileName}:${lineNum}: unexpected #endif without matching #if/#ifdef`);
        }
        condStack.pop();
        out.push("");
        continue;
      }
      if (isActive()) {
        const defM = /^#\s*define\s+([A-Za-z_]\w*)(?:\s|$)/.exec(t);
        if (defM) macros.add(defM[1]);
        const undefM = /^#\s*undef\s+([A-Za-z_]\w*)(?:\s|$)/.exec(t);
        if (undefM) {
          macros.delete(undefM[1]);
          out.push("");
          continue;
        }
      }
    }

    if (!isActive()) {
      out.push("");
      continue;
    }

    if (!inBlockComment && /^<c-draft(?:\s|>)/.test(t) && !t.includes("</c-draft>")) {
      inDraft = true;
    }
    // Track multi-line /* ... */ comments outside strings so `#ifdef` inside comments is ignored.
    let pos = 0;
    while (pos < raw.length) {
      if (inBlockComment) {
        const end = raw.indexOf("*/", pos);
        if (end < 0) break;
        inBlockComment = false;
        pos = end + 2;
      } else {
        const start = raw.indexOf("/*", pos);
        const lineCmt = raw.indexOf("//", pos);
        if (lineCmt >= 0 && (start < 0 || lineCmt < start)) break;
        if (start < 0) break;
        const end = raw.indexOf("*/", start + 2);
        if (end < 0) {
          inBlockComment = true;
          break;
        }
        pos = end + 2;
      }
    }
    out.push(raw);
  }

  if (condStack.length) {
    const top = condStack[condStack.length - 1];
    throw new Error(`${fileName}:${top.lineNum}: unclosed conditional directive (#if/#ifdef/#ifndef)`);
  }
  return out;
}

// ── parser ───────────────────────────────────────────────────────────────────
export function parse(source: string, fileName = "<input>"): ASTNode[] {
  const lines = preprocessConditionals(source.split("\n"), fileName);

  const stack: { node: TagNode }[] = [];
  const root: ASTNode[] = [];

  const current = (): ASTNode[] =>
    stack.length ? stack[stack.length - 1].node.children : root;

  for (let i = 0; i < lines.length; i++) {
    if (stack.length === 0) {
      const cSurface = tryParseCSurface(lines, i, fileName, parse);
      if (cSurface) {
        root.push(...cSurface.nodes);
        i = cSurface.nextIndex - 1;
        continue;
      }
    }
    const lineNum = i + 1;
    const raw = lines[i];
    const t = raw.trim();
    // Strip trailing asm comment AFTER the closing tag, not inside content.
    // "<signext></signext> ; comment" → "<signext></signext>"  (tag recognised)
    // "<note>cli; cmp foo</note>"     → unchanged              (content preserved)
    let tNoComment = t;
    if (t.startsWith("<")) {
      const lastClose = t.lastIndexOf(">");
      if (lastClose >= 0) {
        const afterTag = t.slice(lastClose + 1);
        if (/^\s*;/.test(afterTag)) {
          tNoComment = t.slice(0, lastClose + 1);
        }
      }
    }

    const draftParent = stack.at(-1)?.node;
    if (draftParent?.name === "c-draft") {
      if (tNoComment === "</c-draft>") stack.pop();
      else {
        if (/^<c-draft(?:\s|>)/.test(t))
          throw new Error(`${fileName}:${lineNum}: nested <c-draft> is not supported`);
        draftParent.children.push({kind:"line",text:raw,lineNum,sourceFile:fileName});
      }
      continue;
    }
    if (/^<c-draft(?:\s|>)/.test(tNoComment)) {
      const m = R_DRAFT.exec(tNoComment);
      if (!m) throw new Error(`${fileName}:${lineNum}: <c-draft> requires exactly one quoted gap category`);
      const rest = tNoComment.slice(m[0].length);
      const gap: TagNode = {kind:"tag",name:"gap",children:[
        {kind:"line",text:m[1] ?? m[2],lineNum,sourceFile:fileName}],lineNum,sourceFile:fileName};
      const node: TagNode = {kind:"tag",name:"c-draft",children:[gap],lineNum,sourceFile:fileName};
      current().push(node);
      if (!rest.trim()) stack.push({node});
      else if (rest.endsWith("</c-draft>"))
        node.children.push({kind:"line",text:rest.slice(0,-"</c-draft>".length),lineNum,sourceFile:fileName});
      else throw new Error(`${fileName}:${lineNum}: inline <c-draft> requires a closing tag on the same line`);
      continue;
    }

    // Inline: <tag>value</tag>  (including empty: <tag></tag>)
    // If value itself contains an inline tag, parse it recursively as a child tag.
    {
      const m = R_INLINE.exec(tNoComment);
      if (m) {
        const [, name, value] = m;
        const innerM = R_INLINE.exec(value.trim());
        if (innerM) {
          // Nested inline tag: <outer><inner>val</inner></outer>
          const [, innerName, innerValue] = innerM;
          const innerChild: ASTNode = { kind: "line", text: innerValue, lineNum, sourceFile: fileName };
          const innerTag: ASTNode = { kind: "tag", name: innerName, children: [innerChild], lineNum, sourceFile: fileName };
          current().push({ kind: "tag", name, children: [innerTag], lineNum, sourceFile: fileName });
        } else {
          const child: ASTNode = { kind: "line", text: value, lineNum, sourceFile: fileName };
          current().push({ kind: "tag", name, children: [child], lineNum, sourceFile: fileName });
        }
        continue;
      }
    }

    // Block open: <tag>
    {
      const m = R_OPEN.exec(tNoComment);
      if (m) {
        const node: TagNode = { kind: "tag", name: m[1], children: [], lineNum, sourceFile: fileName };
        current().push(node);
        stack.push({ node });
        continue;
      }
    }

    // Close: </tag>
    {
      const m = R_CLOSE.exec(tNoComment);
      if (m) {
        if (!stack.length || stack[stack.length - 1].node.name !== m[1]) {
          throw new Error(`${fileName}:${lineNum}: unexpected </${m[1]}>`);
        }
        stack.pop();
        continue;
      }
    }

    // Attribute syntax check — give a clear error rather than silently treating as raw asm
    if (R_ATTR.test(tNoComment)) {
      const tag = R_ATTR.exec(tNoComment)![1];
      throw new Error(
        `${fileName}:${lineNum}: tag attributes are not supported — use child tags instead\n` +
        `  got: ${t}\n` +
        `  fix: <${tag}><key>value</key></${tag}>`
      );
    }

    // Raw line (asm, comment, blank)
    current().push({ kind: "line", text: raw, lineNum, sourceFile: fileName });
  }

  if (stack.length) {
    const unclosed = stack.map(s => `<${s.node.name}>`).join(", ");
    throw new Error(`${fileName}: unclosed tags: ${unclosed}`);
  }

  return root;
}
