// Borland C conditional-skip idiom, with optional <else> branch.
//
// <if>
//   <cond>
//     cmp word percent, byte 25
//     jge                            <!-- bare jcc: auto-targets end/else -->
//   </cond>
//   ; body (executed when jcc does NOT fire)
// </if>
//
// Emits:
//   <cond>                           ; jcc auto-targeted to .ifN_end
//   <body>
// .ifN_end:
//
// With <else>:
// <if>
//   <cond>cmp ax, 5 / jge</cond>
//   mov ax, 0                        ; if-body
//   <else>
//   mov ax, 1                        ; else-body
//   </else>
// </if>
//
// Emits:
//   <cond>                           ; jcc auto-targeted to .ifN_else
//   <if-body>
//   jmp short .ifN_end
//   [nop]                            ; optional, via <nop> inside <else>
// .ifN_else:
//   <else-body>
// .ifN_end:
//
// Label naming: auto-incremented N per function.
// Optional <label>name</label> → .if_name_end / .if_name_else instead.

import type { TagHandler } from "../lib/registry.ts";
import { childVal, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

// Fix up bare jcc: append target label if the last non-blank line is a bare jcc.
export function fixupBareJcc(lines: string[], target: string): void {
  for (let i = lines.length - 1; i >= 0; i--) {
    const trimmed = lines[i].trim().replace(/\s*;.*$/, ""); // strip inline comment
    if (!trimmed) continue;
    const m = /^(j[a-z]+)\s*$/.exec(trimmed);
    if (m) {
      lines[i] = `    ${m[1]} ${target}`;
    }
    break;
  }
}

const ifHandler: TagHandler = (children, ctx, emitChildren) => {
  const label = childVal(children, "label", "");
  const hasElse = children.some(c => c.kind === "tag" && c.name === "else");

  let endLabel: string;
  let elseLabel: string;
  if (label) {
    const clean = label.replace(/^\./, "");
    endLabel = `.if_${clean}_end`;
    elseLabel = `.if_${clean}_else`;
  } else {
    const id = ctx.func ? ctx.func.nextIfId() : 0;
    endLabel = `.if${id}_end`;
    elseLabel = `.if${id}_else`;
  }

  const condNode  = children.find(c => c.kind === "tag" && c.name === "cond");
  const condNodes = condNode?.kind === "tag" ? condNode.children : [];

  const out: string[] = [];
  const condLines = emitChildren(condNodes, ctx);
  fixupBareJcc(condLines, hasElse ? elseLabel : endLabel);
  out.push(...condLines);

  if (hasElse) {
    // Split children into before-else body and else body
    const elseNode = children.find((c): c is Extract<typeof c, { kind: "tag" }> => c.kind === "tag" && c.name === "else")!;
    const ifBody = bodyNodes(children, "label", "cond", "else");
    const elseHasNop = elseNode.children.some(c => c.kind === "tag" && c.name === "nop");
    const elseBody = bodyNodes(elseNode.children, "nop");

    out.push(...emitChildren(ifBody, ctx));
    out.push(`    jmp short ${endLabel}`);
    if (elseHasNop) out.push("    nop");
    out.push(`${elseLabel}:`);
    out.push(...emitChildren(elseBody, ctx));
  } else {
    const bodyChil = bodyNodes(children, "label", "cond");
    out.push(...emitChildren(bodyChil, ctx));
  }

  out.push(`${endLabel}:`);
  return out;
};

registerTag("if", ifHandler);

// Register <else> as a no-op tag (consumed by <if> handler directly).
registerTag("else", () => []);
