// Far call to a function.
//
// Inline form (args as comma-separated list):
//   <call>
//     <addr>0x8EA2</addr>
//     <args>colony_index, base_ptr</args>
//     <dest>result</dest>       ; optional — if present, emits: mov <dest>, ax
//   </call>
//
// Block form (push sequence written manually as body):
//   <call>
//     <addr>0x8EA2</addr>
//     <sp-adj>4</sp-adj>        ; bytes to pop after call
//     <dest>result</dest>       ; optional
//     push colony_index
//     push base_ptr
//   </call>
//
// Borland large-model far call convention:
//   push args right-to-left
//   push cs
//   call <near-offset>          ; treated as far by the call stub
//   add sp, <n_args * 2>

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const callHandler: TagHandler = (children, ctx, emitChildren) => {
  const addr   = childVal(children, "addr");
  const dest   = childOpt(children, "dest");
  const spAdj  = childOpt(children, "sp-adj");
  const argsRaw = childOpt(children, "args");

  const out: string[] = [];

  if (argsRaw !== undefined) {
    // Inline form: push args right-to-left
    const args = argsRaw.split(",").map(s => s.trim()).filter(Boolean);
    for (const arg of [...args].reverse()) {
      const resolved = ctx.func ? ctx.func.resolve(arg) : arg;
      out.push(`    push ${resolved}`);
    }
    out.push(`    push cs`);
    out.push(`    call ${addr}`);
    const adj = args.length * 2;
    if (adj > 0) out.push(`    add sp, byte ${adj}`);
  } else {
    // Block form: user wrote the push sequence as child asm lines
    const body = bodyNodes(children, "addr", "dest", "sp-adj");
    out.push(...emitChildren(body, ctx));
    out.push(`    push cs`);
    out.push(`    call ${addr}`);
    const adj = spAdj ? parseInt(spAdj, 10) : 0;
    if (adj > 0) out.push(`    add sp, byte ${adj}`);
  }

  if (dest) {
    const resolved = ctx.func ? ctx.func.resolve(dest) : dest;
    out.push(`    mov ${resolved}, ax`);
  }

  return out;
};

registerTag("call", callHandler);
