// <hl-op>
//   <name>colony-work-ring-20</name>
//   <kind>game-loop</kind>
//   <compat>byte-exact</compat>
//   <evidence>src/routines/reassign_colony_tiles.casm:75</evidence>
//   ; raw CASM body initially stays here
// </hl-op>
//
// High-level operation scope. This is the first safe step toward executable
// source recovery: record semantic ownership, but emit the body unchanged.

import type { ASTNode } from "../lib/ast.ts";
import type { TagHandler } from "../lib/registry.ts";
import { childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const META_TAGS = [
  "name",
  "kind",
  "compat",
  "compiler",
  "memory-model",
  "calling",
  "locals",
  "side-effects",
  "original-intent",
  "source-shape",
  "lowering",
  "borland-constraints",
  "evidence",
  "uses",
  "bot-port",
  "byte-span",
  "stage",
  "relowers",
];

function meta(children: ASTNode[], name: string): string {
  return childOpt(children, name) ?? "";
}

const hlOpHandler: TagHandler = (children, ctx, emitChildren) => {
  const name = meta(children, "name") || "unnamed-hl-op";
  const body = bodyNodes(children, ...META_TAGS);

  ctx.recordArtifact({
    kind: "hl-op",
    name,
    opKind: meta(children, "kind"),
    compat: meta(children, "compat"),
    compiler: meta(children, "compiler"),
    memoryModel: meta(children, "memory-model"),
    calling: meta(children, "calling"),
    locals: meta(children, "locals"),
    sideEffects: meta(children, "side-effects"),
    originalIntent: meta(children, "original-intent"),
    sourceShape: meta(children, "source-shape"),
    lowering: meta(children, "lowering"),
    borlandConstraints: meta(children, "borland-constraints"),
    evidence: meta(children, "evidence"),
    uses: meta(children, "uses"),
    botPort: meta(children, "bot-port"),
    byteSpan: meta(children, "byte-span"),
    stage: meta(children, "stage") || "metadata-body-unchanged",
    relowers: meta(children, "relowers"),
    func: ctx.func?.name ?? "",
  });

  ctx.pushSemanticScope("hl-op", name);
  try {
    return emitChildren(body, ctx);
  } finally {
    ctx.popSemanticScope();
  }
};

registerTag("hl-op", hlOpHandler);
