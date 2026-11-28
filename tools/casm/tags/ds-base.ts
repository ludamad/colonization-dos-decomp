// <ds-base>0x237E0</ds-base>
//
// Declares the linear base address of the DS (data segment) register at runtime.
// Computed from memory dump: DS_base = linear(colony[0].name) - DS:offset(colony[0].name).
// Default DS = 0x237E (DS*16 = 0x237E0).
//
// This value is used by writeArtifacts to compute linear addresses for all <mem>
// entries whose <addr> is a DS-relative offset, enabling memnames.tsv generation.

import { registerTag, registerPreTag } from "../lib/registry.ts";
import type { ASTNode } from "../lib/ast.ts";

function readValue(children: ASTNode[]): number {
  for (const c of children) {
    if (c.kind === "line") return parseInt(c.text.trim(), 16);
  }
  return 0;
}

registerPreTag("ds-base", (children, ctx) => {
  ctx.dsBase = readValue(children);
});

registerTag("ds-base", (_children, _ctx) => []);
