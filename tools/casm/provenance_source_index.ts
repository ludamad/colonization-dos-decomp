/** Instrument the existing tag emitters with comment-only origin markers.
 * A fresh byte-for-byte comparison is required before using any provenance.
 * This is not a new lowering pipeline: tag handlers and assembly are the
 * production implementations; only their recursive emission is wrapped.
 */
import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { parse } from "./lib/parser.ts";
import { prePhaseNodes } from "./lib/codegen.ts";
import { CompileCtx } from "./lib/context.ts";
import { getHandler } from "./lib/registry.ts";
import { assemble } from "./lib/assemble.ts";
import type { ASTNode } from "./lib/ast.ts";

// Same production tag handlers as casm.ts, all registered by side effect.
import "./tags/func.ts";
import { validateCodeRegionPlacement } from "./tags/code-region.ts";
import "./tags/c.ts";
import "./tags/func-stub.ts";
import "./tags/while.ts";
import "./tags/call.ts";
import "./tags/call-named.ts";
import "./tags/far-call.ts";
import "./tags/note.ts";
import "./tags/hl-op.ts";
import "./tags/semantic.ts";
import "./tags/arr.ts";
import "./tags/zeroext.ts";
import "./tags/borland-ops.ts";
import "./tags/test-zero.ts";
import "./tags/signext.ts";
import "./tags/mul-const.ts";
import "./tags/clamp.ts";
import "./tags/struct.ts";
import "./tags/enum.ts";
import "./tags/return.ts";
import "./tags/if.ts";
import "./tags/data.ts";
import "./tags/with-struct.ts";
import "./tags/ds-base.ts";

type Origin = { file: string; line: number; kind: "raw" | "tag"; tag?: string };
const PREFIX = "; #provenance-origin-";

function loadFile(file: string, active = new Set<string>()): ASTNode[] {
  file = resolve(file);
  if (active.has(file)) throw new Error(`recursive include ${file}`);
  active.add(file);
  function expand(nodes: ASTNode[]): ASTNode[] {
    return nodes.flatMap(node => {
      if (node.kind === "tag" && node.name === "include") {
        const text = node.children.find(c => c.kind === "line");
        if (text?.kind !== "line" || !text.text.trim()) throw new Error(`invalid include ${file}:${node.lineNum}`);
        return loadFile(resolve(dirname(file), text.text.trim()), active);
      }
      return [node.kind === "tag" ? {...node, children: expand(node.children)} : node];
    });
  }
  const nodes = expand(parse(readFileSync(file, "utf8"), file));
  active.delete(file);
  return nodes;
}

function emit(nodes: ASTNode[], ctx: CompileCtx): string[] {
  const result: string[] = [];
  for (const node of nodes) {
    if (!node.sourceFile) throw new Error(`missing source location at ${node.lineNum}`);
    const origin: Origin = { file: node.sourceFile, line: node.lineNum, kind: node.kind === "line" ? "raw" : "tag" };
    if (node.kind === "line") {
      const substituted = ctx.func ? ctx.func.subst(node.text) : node.text;
      result.push(PREFIX + "raw " + JSON.stringify(origin), ctx.substMem(substituted));
    } else {
      origin.tag = node.name;
      const handler = getHandler(node.name);
      if (!handler) throw new Error(`unknown tag ${node.name}`);
      const body = handler(node.children, ctx, emit);
      result.push(PREFIX + "begin " + JSON.stringify(origin), ...body, PREFIX + "end");
    }
  }
  return result;
}

const [entry, imagePath] = process.argv.slice(2);
if (!entry || !imagePath) throw new Error("usage: provenance_source_index.ts entry.casm verified.bin");
const ast = loadFile(entry);
validateCodeRegionPlacement(ast);
const ctx = new CompileCtx(0x9F00); // standard primary-image compiler base, not runtime physical load base
prePhaseNodes(ast, ctx);
ctx.validateEnumNames();
ctx.validateCodeRegions();
const lines = emit(ast, ctx);
const result = assemble(lines.join("\n") + "\n", "<provenance-emission>");
if (result.offsetErrors.length || result.spanMismatches.length)
  throw new Error("instrumented emission disagrees with declared offsets or spans");
if (!readFileSync(imagePath).equals(Buffer.from(result.bytes)))
  throw new Error("instrumented emission differs from supplied image bytes");

const stack: Origin[] = [];
const origins: (Origin | undefined)[] = [];
let raw: Origin | undefined;
for (const line of lines) {
  if (line.startsWith(PREFIX + "begin ")) {
    stack.push(JSON.parse(line.slice((PREFIX + "begin ").length)));
    raw = undefined;
    origins.push(undefined);
  } else if (line === PREFIX + "end") {
    if (!stack.length) throw new Error("unbalanced instrumented tag markers");
    stack.pop();
    raw = undefined;
    origins.push(undefined);
  } else if (line.startsWith(PREFIX + "raw ")) {
    raw = JSON.parse(line.slice((PREFIX + "raw ").length));
    origins.push(undefined);
  } else {
    origins.push(raw ?? stack.at(-1));
    raw = undefined;
  }
}
if (stack.length) throw new Error("unbalanced instrumented tag markers");
const spans = result.index.flatMap((row, i) => {
  const end = result.index[i + 1]?.offset ?? result.bytes.length;
  if (row.offset === end) return [];
  return [{ start: row.offset, end, origin: origins[row.line - 1] }];
});
process.stdout.write(JSON.stringify({image_size: result.bytes.length, spans}));
