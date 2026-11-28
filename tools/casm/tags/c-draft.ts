// An explicitly non-executable C sketch. Raw fallback owns every byte.
// The parser captures the gap as a synthetic metadata child and keeps the
// draft body opaque even if it contains apparent CASM tags.
import { registerTag } from "../lib/registry.ts";

registerTag("c-draft", (children, ctx) => {
  const [gapNode, ...body] = children;
  const gap = gapNode?.kind === "tag" && gapNode.name === "gap" &&
    gapNode.children.length === 1 && gapNode.children[0].kind === "line" ?
    gapNode.children[0].text : undefined;
  if (!gap || !/^[A-Za-z0-9_.-]+$/.test(gap) || body.some(n => n.kind !== "line"))
    throw new Error("<c-draft> requires a gap category and opaque source text");
  ctx.recordArtifact({
    kind: "casm-c-draft",
    func: ctx.func?.name ?? "",
    sourceFile: gapNode.sourceFile ?? "<input>",
    line: gapNode.lineNum,
    gap,
    code: body.map(n => n.kind === "line" ? n.text : "").join("\n"),
  });
  return [];
});
