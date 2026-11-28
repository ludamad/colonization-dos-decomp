// Structured return from a function.
//
//   <return>result</return>     return a named local/param
//   <return>ax</return>         return ax directly (already computed)
//   <return>0xFFFF</return>     return a literal (mov ax, 0xFFFF)
//   <return>0</return>          return immediate via returns local:
//                                 mov word LOCAL, 0x0000; mov ax, LOCAL; leave; retf
//   <return></return>           void return (just leave; retf)
//
// When <returns>VAR</returns> is set on the function AND the value is not a
// known local/param, the return tag emits the Borland C pattern:
//   mov word RETURNS_LOCAL, VALUE
//   mov ax, RETURNS_LOCAL
//   leave
//   retf
//
// Notes:
//   - pop si is NOT auto-emitted — write it before <return> when needed.
//   - nop padding is written after <return> when needed.

import type { TagHandler } from "../lib/registry.ts";
import { registerTag } from "../lib/registry.ts";

// Zero-pad small integers to 4-digit hex to match Borland C output.
function toImm16(v: string): string {
  const n = parseInt(v, v.startsWith("0x") ? 16 : 10);
  if (!isNaN(n) && n >= 0 && n <= 0xFFFF) {
    return `0x${n.toString(16).toUpperCase().padStart(4, "0")}`;
  }
  return v;
}

const returnHandler: TagHandler = (children, ctx) => {
  const line = children.find(x => x.kind === "line");
  const value = line?.kind === "line" ? line.text.trim() : "";

  const out: string[] = [];

  if (value && value.toLowerCase() !== "ax") {
    const resolved = ctx.func ? ctx.func.resolve(value) : value;
    if (resolved !== value) {
      // It's a named local/param — just load into ax
      out.push(`    mov ax, ${resolved}`);
    } else if (ctx.func?.returns) {
      // Immediate + function has <returns> — store to returns local, then load
      const retLocal = ctx.func.resolve(ctx.func.returns);
      out.push(`    mov ${retLocal}, ${toImm16(value)}`);
      out.push(`    mov ax, ${retLocal}`);
    } else {
      // No returns local — just load into ax
      out.push(`    mov ax, ${value}`);
    }
  }

  out.push(`    leave`);
  out.push(`    retf`);

  return out;
};

registerTag("return", returnHandler);
