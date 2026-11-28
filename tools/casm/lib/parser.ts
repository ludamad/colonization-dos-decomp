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

// ── parser ───────────────────────────────────────────────────────────────────
export function parse(source: string, fileName = "<input>"): ASTNode[] {
  const lines = source.split("\n");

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
