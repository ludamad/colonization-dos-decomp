// Direct far call to a function (no push cs).
//
//   <far-call>
//     <addr>0x0D1D:0x113C</addr>
//     <args>colony_index, base_ptr</args>
//     <dest>result</dest>       ; optional — if present, emits: mov <dest>, ax
//   </far-call>
//
// Emits:
//   push args right-to-left
//   call word SEG:word OFF
//   add sp, byte <n_args * 2>
//   [mov <dest>, ax]

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const farCallHandler: TagHandler = (children, ctx) => {
  const addr    = childVal(children, "addr");
  const dest    = childOpt(children, "dest");
  const argsRaw = childOpt(children, "args");

  const out: string[] = [];

  const args = argsRaw
    ? argsRaw.split(",").map(s => s.trim()).filter(Boolean)
    : [];

  for (const arg of [...args].reverse()) {
    const resolved = ctx.func ? ctx.func.resolve(arg) : arg;
    out.push(`    push ${resolved}`);
  }

  // Format addr as "call word SEG:word OFF"
  const parts = addr.split(":");
  if (parts.length === 2) {
    out.push(`    call word ${parts[0]}:word ${parts[1]}`);
  } else {
    out.push(`    call ${addr}`);
  }

  const adj = args.length * 2;
  if (adj > 0) out.push(`    add sp, byte ${adj}`);

  if (dest) {
    const resolved = ctx.func ? ctx.func.resolve(dest) : dest;
    out.push(`    mov ${resolved}, ax`);
  }

  return out;
};

registerTag("far-call", farCallHandler);
