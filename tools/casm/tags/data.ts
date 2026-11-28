// <data>
//   <name>seg007_bss</name>
//   <addr>0x15F4A</addr>          ; image offset (hex)
//   <size>2048</size>             ; expected byte count (checked by ENDSPAN)
//   <note>description text</note> ; optional
//
//   Body formats (mix freely):
//     <zeroes>N</zeroes>          ; N zero bytes → resb N
//     <hex>AA BB CC DD ...</hex>  ; hex bytes → db lines (16 per line)
//     raw asm lines               ; passthrough (jump tables, etc.)
// </data>
//
// Emits: SPAN, body, ENDSPAN — no prologue, no params/locals.

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

function hexToDbLines(hex: string): string[] {
  const bytes = hex.trim().split(/\s+/).filter(Boolean);
  const lines: string[] = [];
  for (let i = 0; i < bytes.length; i += 16) {
    const chunk = bytes.slice(i, i + 16).map(b => `0x${b.toUpperCase()}`);
    lines.push(`    db ${chunk.join(", ")}`);
  }
  return lines;
}

const dataHandler: TagHandler = (children, ctx, emitChildren) => {
  const name    = childVal(children, "name");
  const addrStr = childOpt(children, "addr");
  if (!addrStr) throw new Error(`<data name="${name}">: missing required <addr>`);
  const sizeStr = childOpt(children, "size") ?? "0";
  const imageOffset = parseInt(addrStr, 16);
  const size        = parseInt(sizeStr, 10);

  let notes = "";
  for (const c of children) {
    if (c.kind === "tag" && c.name === "note") {
      const line = c.children.find(x => x.kind === "line");
      notes = line?.kind === "line" ? line.text.trim() : "";
    }
  }

  const PARAM_TAGS = new Set(["name", "addr", "size", "note"]);
  const body: string[] = [];

  for (const c of children) {
    if (c.kind === "tag" && PARAM_TAGS.has(c.name)) continue;

    if (c.kind === "tag" && c.name === "zeroes") {
      const line = c.children.find(x => x.kind === "line");
      const n = line?.kind === "line" ? parseInt(line.text.trim(), 10) : 0;
      if (n > 0) body.push(`    resb ${n}`);
    } else if (c.kind === "tag" && c.name === "hex") {
      const hexParts = c.children.filter(x => x.kind === "line").map(x => x.kind === "line" ? x.text : "");
      const combined = hexParts.join(" ");
      if (combined.trim()) body.push(...hexToDbLines(combined));
    } else if (c.kind === "line") {
      body.push(c.text);
    }
  }

  const out: string[] = [
    ``,
    `; ── ${name} (data, ${size} bytes) `,
    `    SPAN ${name}, 0x${imageOffset.toString(16)}`,
    ...body,
    size > 0 ? `    ENDSPAN ${name}, ${size}` : `    ENDSPAN ${name}`,
    ``,
  ];

  ctx.recordArtifact({
    kind: "data",
    name,
    imageOffset,
    linearAddr: imageOffset + ctx.loadBase,
    size,
    notes,
  });

  return out;
};

registerTag("data", dataHandler);
