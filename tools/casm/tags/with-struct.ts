// Struct-aware block: emits imul for scaled index, then resolves field
// names in the body as register-relative memory operands.
//
// <with-struct>
//   <struct>Unit</struct>
//   <index>unit_idx</index>        ; param/local name or register
//   <reg>bx</reg>                  ; optional, default bx
//   mov al, byte [Unit.type]       ; → [bx+word 0x3146]
//   cmp byte [Unit.order], 3       ; → [bx+word 0x314C]
// </with-struct>
//
// Emits:
//   imul bx, <index>, <stride>     ; stride from struct definition
//   <body with field references resolved>
//
// Field resolution: [StructName.field] → [reg+word (base+offset)]
// where base and field offsets come from the <struct> definition.
// The struct must have <base> and <size> (stride) defined.
//
// Use <no-imul/> to suppress the imul (when the register is already set up).

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const withStructHandler: TagHandler = (children, ctx, emitChildren) => {
  const structName = childVal(children, "struct");
  const index = childVal(children, "index");
  const reg = childOpt(children, "reg") ?? "bx";
  const noImul = children.some(c => c.kind === "tag" && c.name === "no-imul");

  const structDef = ctx.structIndex.get(structName);
  if (!structDef) throw new Error(`<with-struct>: unknown struct "${structName}"`);
  if (structDef.base === undefined) throw new Error(`<with-struct>: struct "${structName}" has no <base> defined`);
  if (!structDef.size) throw new Error(`<with-struct>: struct "${structName}" has no <size> (stride) defined`);

  const base = structDef.base;
  const stride = structDef.size;
  const bodyChil = bodyNodes(children, "struct", "index", "reg", "no-imul");

  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "with-struct",
    func: ctx.func?.name ?? "",
    opKind: "array-of-struct-index",
    struct: structName,
    index,
    reg,
    noImul,
    stride,
    base,
    compat: "byte-exact",
  });

  // Emit body, then post-process field references
  const bodyLines = emitChildren(bodyChil, ctx);

  // Build regex pattern for field references: [StructName.fieldName]
  // Matches inside brackets, possibly with reg+, byte/word prefix outside
  const prefix = structName + ".";
  const resolvedLines = bodyLines.map(line => {
    if (!line.includes(prefix)) return line;
    // Replace [reg+StructName.field] and [StructName.field] patterns
    return line.replace(
      new RegExp(`\\[(?:(${reg})\\+)?${escapeRegex(prefix)}(\\w+)\\]`, "g"),
      (_match, regPart, fieldName) => {
        const field = structDef.fields.get(fieldName);
        if (!field) throw new Error(`<with-struct>: unknown field "${structName}.${fieldName}"`);
        const addr = base + parseInt(field.offset, 16);
        const hexAddr = `0x${addr.toString(16).toUpperCase()}`;
        const useReg = regPart || reg;
        return addr > 127
          ? `[${useReg}+word ${hexAddr}]`
          : `[${useReg}+${hexAddr}]`;
      }
    );
  });

  const out: string[] = [];
  if (!noImul) {
    const res = ctx.func ? ctx.func.resolve(index) : index;
    // Use "word" prefix for stride > 127 to force 16-bit immediate
    const strideStr = stride > 127 ? `word ${stride}` : `${stride}`;
    out.push(`    imul ${reg}, ${res}, ${strideStr}`);
  }
  out.push(...resolvedLines);
  return out;
};

function escapeRegex(s: string): string {
  return s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

registerTag("with-struct", withStructHandler);
registerTag("no-imul", () => []);
