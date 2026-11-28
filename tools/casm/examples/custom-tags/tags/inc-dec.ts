// Custom tags: <inc> and <dec> — increment/decrement a named variable.
//
//   <inc><var>counter</var></inc>   →   inc word [bp-0x02]  (resolved via FuncContext)
//   <dec><var>counter</var></dec>   →   dec word [bp-0x02]

import { childVal } from "../../../lib/ast.ts";
import { registerTag } from "../../../lib/registry.ts";
import type { TagHandler } from "../../../lib/registry.ts";

const inc: TagHandler = (children, ctx) => {
  const v = childVal(children, "var");
  const resolved = ctx.func ? ctx.func.resolve(v) : v;
  return [`    inc ${resolved}`];
};

const dec: TagHandler = (children, ctx) => {
  const v = childVal(children, "var");
  const resolved = ctx.func ? ctx.func.resolve(v) : v;
  return [`    dec ${resolved}`];
};

registerTag("inc", inc);
registerTag("dec", dec);
