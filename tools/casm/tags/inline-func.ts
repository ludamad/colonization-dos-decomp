// Metadata-only `static inline` C helper declarations.
// Registered in pre-phase for hygienic AST-level inlining by CASM v2; emits zero bytes.
import { childVal } from "../lib/ast.ts";
import { registerPreTag, registerTag } from "../lib/registry.ts";

registerPreTag("inline-func", (children, ctx) => {
  const name = childVal(children, "name");
  const sourceNode = children.find(c => c.kind === "tag" && c.name === "source");
  if (!sourceNode || sourceNode.kind !== "tag") {
    throw new Error(`<inline-func> '${name}': missing <source> body`);
  }
  const source = sourceNode.children.map(c => c.kind === "line" ? c.text : "").join("\n");
  const fileName = sourceNode.sourceFile ?? `<inline:${name}>`;
  ctx.registerInlineFunc(name, source, fileName);
});

registerTag("inline-func", (_children, ctx) => {
  if (ctx.func) throw new Error("<inline-func> is a top-level C helper, not a function-local declaration");
  return [];
});
