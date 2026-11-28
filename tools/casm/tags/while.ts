// Borland while/do-while/for idioms.
//
// ── <while> ─────────────────────────────────────────────────────────────────────
//
// <while>
//   <label>name</label>          <!-- optional, default "" -->
//   <nop></nop>                  <!-- optional: emit nop after jmp short -->
//   ; body asm...
//   <cond>
//     ; condition asm ending with jcc back to .loop[_name]
//     jge .loop_name             <!-- explicit target -->
//     jge                        <!-- OR bare jcc — auto-targets .loop[_name] -->
//   </cond>
// </while>
//
// Emits:
//   jmp short .loop[_name]_cond
//   nop                          <!-- only when <nop> present -->
// .loop[_name]:
//   <body>
// .loop[_name]_cond:
//   <cond>
//
// ── <do-while> ──────────────────────────────────────────────────────────────────
//
// Same structure, but emits no initial jmp/nop:
// .loop[_name]:
//   <body>
// .loop[_name]_cond:
//   <cond>
//
// ── <for> ───────────────────────────────────────────────────────────────────────
//
// <for>
//   <label>name</label>          <!-- optional, default "" -->
//   <init>mov word i, 0</init>
//   <inc>inc word i</inc>
//   <test>
//     cmp word i, byte 20
//     jge 0x64CB                 ; forward exit
//   </test>
//   ; body (can use .for[_name]_inc to continue)
// </for>
//
// Emits:
//   <init>
//   jmp short .for[_name]_test   ; skip inc first time (NO nop)
// .for[_name]_inc:
//   <inc>
// .for[_name]_test:
//   <test>
//   <body>

import type { TagHandler } from "../lib/registry.ts";
import { childVal, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

// Fix up bare jcc in emitted cond lines: append loopLabel if missing operand.
function fixupBareJcc(lines: string[], target: string): void {
  for (let i = lines.length - 1; i >= 0; i--) {
    const trimmed = lines[i].trim().replace(/\s*;.*$/, ""); // strip inline comment
    if (!trimmed) continue;
    const m = /^(j[a-z]+)\s*$/.exec(trimmed);
    if (m) {
      lines[i] = `    ${m[1]} ${target}`;
    }
    break; // only fix the last non-blank line
  }
}

function makeWhile(doWhile: boolean): TagHandler {
  return (children, ctx, emitChildren) => {
    const label     = childVal(children, "label", "").replace(/^\./, "");
    const suffix    = label ? `_${label}` : "";
    const loopLabel = `.loop${suffix}`;
    const condLabel = `.loop${suffix}_cond`;

    // Separate <cond> block from body
    const condNode  = children.find(c => c.kind === "tag" && c.name === "cond");
    const condNodes = condNode?.kind === "tag" ? condNode.children : [];
    const bodyChil  = bodyNodes(children, "label", "cond", "nop");

    const out: string[] = [];
    if (!doWhile) {
      out.push(`    jmp short ${condLabel}`);
      // Borland C sometimes pads with a nop after the initial jmp.
      // Opt-in via <nop></nop> child tag; default is no padding
      // (consistent with <for> which also omits nop).
      const hasNop = children.some(c => c.kind === "tag" && c.name === "nop");
      if (hasNop) out.push(`    nop`);
    }
    out.push(`${loopLabel}:`);
    out.push(...emitChildren(bodyChil, ctx));
    out.push(`${condLabel}:`);
    const condLines = emitChildren(condNodes, ctx);
    fixupBareJcc(condLines, loopLabel);
    out.push(...condLines);
    return out;
  };
}

registerTag("while",    makeWhile(false));
registerTag("do-while", makeWhile(true));

// ── <for> ───────────────────────────────────────────────────────────────────────

const forHandler: TagHandler = (children, ctx, emitChildren) => {
  const label    = childVal(children, "label", "").replace(/^\./, "");
  const suffix   = label ? `_${label}` : "";
  const incLabel  = `.for${suffix}_inc`;
  const testLabel = `.for${suffix}_test`;

  const initNode = children.find(c => c.kind === "tag" && c.name === "init");
  const incNode  = children.find(c => c.kind === "tag" && c.name === "inc");
  const testNode = children.find(c => c.kind === "tag" && c.name === "test");
  const initNodes = initNode?.kind === "tag" ? initNode.children : [];
  const incNodes  = incNode?.kind  === "tag" ? incNode.children  : [];
  const testNodes = testNode?.kind === "tag" ? testNode.children : [];
  const bodyChil  = bodyNodes(children, "label", "init", "inc", "test");

  const out: string[] = [];
  out.push(...emitChildren(initNodes, ctx));
  out.push(`    jmp short ${testLabel}`);
  out.push(`${incLabel}:`);
  out.push(...emitChildren(incNodes, ctx));
  out.push(`${testLabel}:`);
  out.push(...emitChildren(testNodes, ctx));
  out.push(...emitChildren(bodyChil, ctx));
  return out;
};

registerTag("for", forHandler);
