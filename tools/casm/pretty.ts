#!/usr/bin/env node
// pretty — CASM pretty-printer: .casm files → C-like pseudocode on stdout
//
// Usage:
//   node --experimental-strip-types pretty.ts <file1.casm> [file2.casm ...]
//
// Options:
//   --load-base <hex>      linear base address (default: 0x9F00)
//   --no-asm-comments      omit inline asm comments on C-like lines

import { readFileSync } from "node:fs";
import { resolve, basename, dirname } from "node:path";

import { parse }                    from "./lib/parser.ts";
import { expandIncludes }           from "./lib/include.ts";
import { prePhaseNodes }            from "./lib/codegen.ts";
import { CompileCtx }               from "./lib/context.ts";
import { prettyPrintNodes }         from "./lib/pretty-render.ts";
import type { PrettyOpts }          from "./lib/pretty-render.ts";

// ── load all built-in tag handlers (for pre-phase side-effects) ─────────────
import "./tags/func.ts";
import { validateCodeRegionPlacement } from "./tags/code-region.ts";
import "./tags/func-stub.ts";
import "./tags/while.ts";
import "./tags/call.ts";
import "./tags/call-named.ts";
import "./tags/far-call.ts";
import "./tags/note.ts";
import "./tags/arr.ts";
import "./tags/zeroext.ts";
import "./tags/test-zero.ts";
import "./tags/signext.ts";
import "./tags/mul-const.ts";
import "./tags/clamp.ts";
import "./tags/struct.ts";
import "./tags/enum.ts";
import "./tags/return.ts";
import "./tags/if.ts";
import "./tags/data.ts";
import "./tags/ds-base.ts";

// ── CLI arg parsing ─────────────────────────────────────────────────────────
const args = process.argv.slice(2);
if (!args.length || args[0] === "--help") {
  console.log("usage: node --experimental-strip-types pretty.ts <input.casm> [more.casm ...] [--load-base 0xHEX] [--no-asm-comments]");
  process.exit(args[0] === "--help" ? 0 : 1);
}

const inputFiles: string[] = [];
let loadBase     = 0x9F00;
let asmComments  = true;

for (let i = 0; i < args.length; i++) {
  if      (args[i] === "--load-base")       { loadBase = parseInt(args[++i], 16); }
  else if (args[i] === "--no-asm-comments") { asmComments = false; }
  else if (!args[i].startsWith("-"))        { inputFiles.push(resolve(args[i])); }
  else { console.error(`unknown option: ${args[i]}`); process.exit(1); }
}

if (!inputFiles.length) { console.error("no input files"); process.exit(1); }

// ── parse all inputs ────────────────────────────────────────────────────────
const parsed = inputFiles.map(f => ({
  file: basename(f),
  ast:  expandIncludes(parse(readFileSync(f, "utf-8"), basename(f)), dirname(f)),
}));

// ── phase 1: declaration pass (populates funcIndex, farIndex, etc.) ─────────
const ctx = new CompileCtx(loadBase);
for (const { ast } of parsed) {
  validateCodeRegionPlacement(ast);
  prePhaseNodes(ast, ctx);
}
ctx.validateEnumNames(false);
ctx.validateCodeRegions();
process.stderr.write(`pretty: pre-phase — ${ctx.funcIndex.size} funcs, ${ctx.farIndex.size} far stubs\n`);

// ── phase 2: pretty-print ───────────────────────────────────────────────────
const opts: PrettyOpts = { asmComments };

for (const { ast } of parsed) {
  const lines = prettyPrintNodes(ast, ctx, opts);
  for (const line of lines) {
    process.stdout.write(line + "\n");
  }
}
