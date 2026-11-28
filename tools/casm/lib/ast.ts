// AST for the CASM DSL.
//
// Grammar (two XML forms only — no self-closing, no CDATA, no PI):
//
//   file     := node*
//   node     := raw_line | block_tag | inline_tag
//   raw_line := any text line that isn't an XML open/close
//   block_tag:= '<' name attrs '>'  node*  '</' name '>'
//   inline_tag:= '<' name attrs '>' text '</' name '>'   (entire tag on one line)
//             |  '<' name attrs '></' name '>'            (empty inline)
//   attrs    := (ident '="' [^"]* '"')*
//
// Comments (';' lines) are raw_lines and pass through verbatim.
// Blank lines are raw_lines and pass through verbatim.

export type ASTNode =
  | { kind: "line"; text: string; lineNum: number; sourceFile?: string; fromCSurface?: boolean }
  | { kind: "tag"; name: string; children: ASTNode[]; lineNum: number; sourceFile?: string };

// Convenience
export type TagNode = Extract<ASTNode, { kind: "tag" }>;
export type LineNode = Extract<ASTNode, { kind: "line" }>;

// ── helpers for reading <key>value</key> child params ───────────────────────

/** Return the text content of the first <name>text</name> child, or fallback. */
export function childVal(children: ASTNode[], name: string, fallback?: string): string {
  for (const c of children) {
    if (c.kind === "tag" && c.name === name) {
      // Inline value tag: single line child holds the text
      const line = c.children.find(x => x.kind === "line");
      if (line && line.kind === "line") return line.text.trim();
      return "";
    }
  }
  if (fallback !== undefined) return fallback;
  throw new Error(`missing required child <${name}>`);
}

/** Return text of first <name> child, or undefined. */
export function childOpt(children: ASTNode[], name: string): string | undefined {
  try { return childVal(children, name); }
  catch { return undefined; }
}

/** Return all children that are NOT <key>value</key> param tags. */
export function bodyNodes(children: ASTNode[], ...skipNames: string[]): ASTNode[] {
  const skip = new Set(skipNames);
  return children.filter(c => !(c.kind === "tag" && skip.has(c.name)));
}
