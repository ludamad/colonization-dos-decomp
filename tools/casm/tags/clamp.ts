// Clamp/min/max idiom.
//
//   <clamp>
//     <reg>ax</reg>
//     <op>jle</op>
//     <bound>0x0064</bound>
//   </clamp>
//   → cmp ax, 0x0064
//     jle .clamp_skip_N
//     mov ax, 0x0064
//
// The <op> is the conditional jump that SKIPS the clamping mov.
// For example: jle means "if ax <= bound, skip → clamp to max".

import type { TagHandler } from "../lib/registry.ts";
import { childVal } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

let clampCounter = 0;

const clampHandler: TagHandler = (children, ctx) => {
  const reg   = childVal(children, "reg", "ax");
  const op    = childVal(children, "op");         // e.g. "jle", "jge"
  const bound = childVal(children, "bound");
  const target = childVal(children, "target");    // original jump target address

  const resolvedReg   = ctx.func ? ctx.func.resolve(reg) : reg;
  const resolvedBound = ctx.func ? ctx.func.resolve(bound) : bound;

  return [
    `    cmp ${resolvedReg}, ${resolvedBound}`,
    `    ${op} ${target}`,
    `    mov ${resolvedReg}, ${resolvedBound}`,
  ];
};

registerTag("clamp", clampHandler);
