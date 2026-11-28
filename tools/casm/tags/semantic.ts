// Semantic CASM tags.
//
// These tags are deliberately non-emitting. They let CASM carry a structured,
// Colonization-specific source model inside byte-exact routines while the raw
// instruction body remains authoritative.

import type { ASTNode } from "../lib/ast.ts";
import type { TagHandler } from "../lib/registry.ts";
import { registerTag } from "../lib/registry.ts";

const SEMANTIC_TAGS = [
  "ai-phase",
  "borland-call",
  "borland-frame",
  "bot-directive",
  "data-flow",
  "game-op",
  "invariant",
  "lowering-rule",
  "memory-contract",
  "recovery-target",
  "state-machine",
  "unit-chain-op",
  "unit-lifecycle-op",
  "trade-economy-op",
  "combat-model",
];

function leafText(node: ASTNode): string {
  if (node.kind !== "tag") return "";
  const lines = node.children
    .filter((c): c is Extract<ASTNode, { kind: "line" }> => c.kind === "line")
    .map(c => c.text.trim())
    .filter(Boolean);
  return lines.join("\n");
}

function collectFields(children: ASTNode[]): Record<string, string> {
  const fields: Record<string, string> = {};
  for (const child of children) {
    if (child.kind !== "tag") continue;
    const nested = child.children.some(c => c.kind === "tag");
    if (nested) continue;
    fields[child.name] = leafText(child);
  }
  return fields;
}

function rawNotes(children: ASTNode[]): string {
  return children
    .filter((c): c is Extract<ASTNode, { kind: "line" }> => c.kind === "line")
    .map(c => c.text.trim())
    .filter(Boolean)
    .join("\n");
}

function semanticHandler(tagName: string): TagHandler {
  return (children, ctx) => {
    const fields = collectFields(children);
    const name = fields.name || `${tagName}:${ctx.func?.name ?? "global"}`;
    const parent = ctx.currentSemanticScope();

    ctx.recordArtifact({
      kind: "casm-semantic",
      tag: tagName,
      name,
      opKind: fields.kind || tagName,
      func: ctx.func?.name ?? "",
      parentTag: parent?.tag ?? "",
      parent: parent?.name ?? "",
      stage: fields.stage || "",
      compat: fields.compat || "",
      source: fields.source || "",
      fields,
      notes: rawNotes(children),
    });

    return [];
  };
}

for (const tagName of SEMANTIC_TAGS) {
  registerTag(tagName, semanticHandler(tagName));
}

// Common leaf names are consumed by the semantic tag handlers. Registering them
// also makes a misplaced metadata tag harmless instead of emitting a warning.
for (const tagName of [
  "args",
  "bit-width",
  "branch-order",
  "byte-span",
  "callee",
  "calling",
  "cleanup",
  "compat",
  "compiler",
  "evidence",
  "flags",
  "kind",
  "lowering",
  "memory-model",
  "name",
  "original-intent",
  "outputs",
  "phase",
  "reads",
  "registers",
  "returns",
  "side-effects",
  "source",
  "source-shape",
  "stack",
  "stage",
  "target",
  "uses",
  "writes",
]) {
  registerTag(tagName, () => []);
}
