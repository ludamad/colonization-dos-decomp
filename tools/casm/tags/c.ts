// Inline C always uses CASM v2. Complete functions and typed fragments share
// the compiler but have distinct frame and register contracts.
import { registerTag } from "../lib/registry.ts";
import { compileCasmV2Tag } from "../lib/v2/casm_bridge.ts";
import { compileCasmV2Region } from "../lib/v2/region_bridge.ts";
import { compileCasmV2FuncFragment } from "../lib/v2/func_fragment_bridge.ts";

registerTag("c", (children, ctx) => {
  if (children.some(child => child.kind !== "line"))
    throw new Error("<c> accepts only C source and comments, not CASM tags");
  const first = children[0];
  const file = first?.sourceFile ?? "<inline C>";
  const line = first?.lineNum ?? 1;
  const source = children.map(child => child.kind === "line" ? child.text : "").join("\n");
  const fromCSurface = children.some(child => child.kind === "line" && child.fromCSurface);
  if (ctx.codeRegion) return compileCasmV2Region(source, ctx, file, line);
  if (ctx.func && (ctx.func.completeCBody || /^\s*\/\*\s*@casm-backend\s+v2\s*\*\//.test(source)))
    return compileCasmV2Tag(source, ctx, file, line, fromCSurface);
  if (ctx.func) return compileCasmV2FuncFragment(source, ctx, file, line);
  throw new Error(`${file}:${line}: <c> missing callable or code-region context`);
});
