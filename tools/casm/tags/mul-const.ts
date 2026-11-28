// Multiply-by-constant via shift+add chain.
//
//   <mul-const>
//     <reg>bx</reg>
//     <by>14</by>
//   </mul-const>
//
// Generates shift+add chains that multiply a register by a constant.
// The source value is preserved in ax (or the other register for si).
//
// Supported constants and their chains:
//   5  (si): mov.r ax, si; shl si, 0x02; add.r si, ax
//   6  (bx): mov.r ax, bx; shl bx, 1; add.r bx, ax; shl bx, 1
//  12  (bx): mov.r ax, bx; shl bx, 1; add.r bx, ax; shl bx, 0x02
//  12  (si): mov.r ax, si; shl si, 1; add.r si, ax; shl si, 0x02
//  14  (bx): mov.r ax, bx; shl bx, 1; add.r bx, ax; shl bx, 1; add.r bx, ax; shl bx, 1

import type { TagHandler } from "../lib/registry.ts";
import { childVal } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const CHAINS: Record<string, Record<string, string[]>> = {
  "5":  { si: ["    mov.r ax, si", "    shl si, 0x02", "    add.r si, ax"] },
  "6":  { bx: ["    mov.r ax, bx", "    shl bx, 1", "    add.r bx, ax", "    shl bx, 1"] },
  "12": {
    bx: ["    mov.r ax, bx", "    shl bx, 1", "    add.r bx, ax", "    shl bx, 0x02"],
    si: ["    mov.r ax, si", "    shl si, 1", "    add.r si, ax", "    shl si, 0x02"],
  },
  "14": { bx: ["    mov.r ax, bx", "    shl bx, 1", "    add.r bx, ax", "    shl bx, 1", "    add.r bx, ax", "    shl bx, 1"] },
};

const mulConstHandler: TagHandler = (children, ctx) => {
  const reg = childVal(children, "reg", "bx").toLowerCase();
  const by  = childVal(children, "by");
  const chain = CHAINS[by]?.[reg];
  if (!chain) throw new Error(`<mul-const>: unsupported by=${by} reg=${reg}`);
  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "mul-const",
    func: ctx.func?.name ?? "",
    opKind: "borland-shift-add-multiply",
    reg,
    by: parseInt(by, 10),
    compat: "byte-exact",
  });
  return chain;
};

registerTag("mul-const", mulConstHandler);
