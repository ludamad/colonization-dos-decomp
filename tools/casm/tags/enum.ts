// Metadata-only C enum declarations. Values must be explicit and representable
// by the recovered target's signed 16-bit int; no bytes are emitted.
import type { ASTNode } from "../lib/ast.ts";
import { childOpt } from "../lib/ast.ts";
import type { EnumDefinition } from "../lib/context.ts";
import { registerPreTag, registerTag } from "../lib/registry.ts";

const RESERVED = new Set(("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local int8_t uint8_t int16_t uint16_t int32_t uint32_t").split(" "));

function identifier(name: string, description: string): string {
  if (!/^[A-Za-z_]\w*$/.test(name) || RESERVED.has(name))
    throw new Error(`invalid ${description} '${name}'`);
  return name;
}

function parseValue(name: string, text: string): {name: string; value: number} {
  identifier(name, "enum constant name");
  const literal = /^([+-]?)(0[xX][0-9a-fA-F]+|0|[1-9][0-9]*)$/.exec(text);
  if (!literal) throw new Error(`enum constant '${name}' requires an explicit decimal or hexadecimal integer`);
  const value = Number(literal[2]) * (literal[1] === "-" ? -1 : 1);
  if (!Number.isSafeInteger(value) || value < -32768 || value > 32767)
    throw new Error(`enum constant '${name}' outside signed 16-bit int range`);
  return {name, value: value === 0 ? 0 : value};
}

export function parseEnum(children: ASTNode[]): EnumDefinition {
  const name = identifier(childOpt(children, "name") ?? "", "enum name");
  const note = childOpt(children, "note") ?? "";
  const entries: string[] = [];
  const values: EnumDefinition["values"] = [];
  let seenName = false, seenNote = false;
  for (const child of children) {
    if (child.kind === "line") {
      const text = child.text.replace(/;.*$|\/\/.*$/, "").trim();
      if (text) entries.push(text);
    } else if (child.name === "name") {
      if (seenName) throw new Error(`enum '${name}' has duplicate <name>`);
      seenName = true;
    } else if (child.name === "note") {
      if (seenNote) throw new Error(`enum '${name}' has duplicate <note>`);
      seenNote = true;
    } else if (child.name === "value") {
      // Verbose metadata form is accepted as an alternate declaration style.
      const keys = new Set<string>();
      for (const item of child.children) {
        if (item.kind === "line" && (!item.text.trim() || /^\s*;/.test(item.text))) continue;
        if (item.kind !== "tag" || !["name", "value"].includes(item.name) || keys.has(item.name))
          throw new Error(`enum '${name}' value must contain one <name> and one <value>`);
        keys.add(item.name);
      }
      const itemName = childOpt(child.children, "name") ?? "";
      const itemValue = childOpt(child.children, "value") ?? "";
      values.push(parseValue(itemName, itemValue));
    } else {
      throw new Error(`enum '${name}' has unexpected <${child.name}>`);
    }
  }
  if (entries.length && values.length) throw new Error(`enum '${name}' must use one declaration style`);
  if (entries.length) {
    const items = entries.join("\n").split(",");
    if (!items.at(-1)?.trim()) items.pop(); // optional final comma
    for (const entry of items) {
      const eq = /^\s*([A-Za-z_]\w*)\s*=\s*(\S+)\s*$/.exec(entry);
      if (!eq) throw new Error(`enum '${name}' requires NAME = integer entries separated by commas`);
      values.push(parseValue(eq[1], eq[2]));
    }
  }
  if (!values.length) throw new Error(`enum '${name}' has no constants`);
  return {name, values, note};
}

registerPreTag("enum", (children, ctx) => ctx.registerEnum(parseEnum(children)));
registerTag("enum", (children, ctx) => {
  if (ctx.func) throw new Error("<enum> is global metadata, not a function-local declaration");
  ctx.recordArtifact({kind: "enum", ...parseEnum(children)});
  return [];
});
