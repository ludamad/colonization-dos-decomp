#!/usr/bin/env node
// Custom-tag entry point — loads built-in casm tags + local custom tags,
// then runs the standard compile pipeline.
//
// Usage: node --experimental-strip-types entry.ts demo.casm --asm /dev/stdout -o /dev/null

import { readFileSync, writeFileSync } from "node:fs";
import { resolve, basename }          from "node:path";

import { parse }                    from "../../lib/parser.ts";
import { prePhaseNodes, emitNodes } from "../../lib/codegen.ts";
import { CompileCtx }               from "../../lib/context.ts";
import { assemble }                 from "../../lib/assemble.ts";

// ── built-in tags ──
import "../../tags/func.ts";
import "../../tags/while.ts";
import "../../tags/call.ts";
import "../../tags/call-named.ts";
import "../../tags/note.ts";
import "../../tags/arr.ts";
import "../../tags/zeroext.ts";
import "../../tags/struct.ts";

// ── custom tags ──
import "./tags/inc-dec.ts";

// ── minimal CLI ──
const args = process.argv.slice(2);
const inputFiles: string[] = [];
let outputFile = "", asmDumpFile = "";

for (let i = 0; i < args.length; i++) {
  if      (args[i] === "-o")    outputFile  = resolve(args[++i]);
  else if (args[i] === "--asm") asmDumpFile = resolve(args[++i]);
  else if (!args[i].startsWith("-")) inputFiles.push(resolve(args[i]));
}
if (!inputFiles.length) { console.error("usage: entry.ts <input.casm> [-o out.bin] [--asm out.asm]"); process.exit(1); }
if (!outputFile) outputFile = inputFiles[0].replace(/\.(casm|asm)$/, ".bin");

// ── compile ──
const parsed = inputFiles.map(f => ({ file: basename(f), ast: parse(readFileSync(f, "utf-8"), basename(f)) }));
const ctx = new CompileCtx(0x9F00);
for (const { ast } of parsed) prePhaseNodes(ast, ctx);

const allLines: string[] = [];
for (const { file, ast } of parsed) allLines.push(...emitNodes(ast, ctx));

const asmSource = allLines.join("\n") + "\n";
if (asmDumpFile) writeFileSync(asmDumpFile, asmSource);

const result = assemble(asmSource, "<custom-casm>");
for (const e of result.spanMismatches) { process.stderr.write(e + "\n"); process.exit(1); }

writeFileSync(outputFile, result.bytes);
process.stderr.write(`custom-casm: ${basename(outputFile)} (${result.bytes.length} bytes)\n`);
