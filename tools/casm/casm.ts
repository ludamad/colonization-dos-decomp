#!/usr/bin/env node
// casm — CASM DSL compiler: one or more .casm files → .bin (+ optional .asm + artifacts)
//
// Usage:
//   node casm.ts <file1.casm> [file2.casm ...] [options]
//
// Options:
//   -o <output.bin>      output binary (default: first input with .bin extension)
//   --asm <output.asm>   also write intermediate .asm text (for debugging/review)
//   --artifacts <dir>    artifact output dir (default: ../../meta)
//   --load-base <hex>    linear base address of load image (default: 0x9F00)
//   --no-artifacts       skip artifact output
//   --no-assemble        skip phase 3 (assembly to binary); just emit asm + artifacts
//   --unique-inputs       with --no-assemble, process each source file only once
//   --quiet              suppress per-file progress messages
//
// Grammar (two XML forms, no self-closing; c-draft has a gap attribute):
//
//   <block-tag>              structural tag — children on following lines
//     <key>value</key>       inline leaf   — named parameter
//     ; comment
//     raw asm instruction
//     <nested-tag>...</nested-tag>
//   </block-tag>
//
// All tag handlers live in ./tags/*.ts and self-register via registerTag().
// Drop a new .ts file and import it below to add a macro.
//
// Compilation is three-phase:
//   Phase 1 (pre-phase): all inputs parsed and walked for declarations.
//                        <func> tags populate funcIndex, <struct> → structIndex, etc.
//   Phase 2 (emit):      asm lines generated; macro tags expand to raw asm text.
//   Phase 3 (assemble):  asm text assembled to binary in-process (lib/assemble.ts).
//
// .asm files are valid .casm input (all lines are raw, no XML tags).

import { readFileSync, realpathSync, writeFileSync, mkdirSync } from "node:fs";
import { resolve, basename, dirname } from "node:path";
import { fileURLToPath } from "node:url";

import { parse }                    from "./lib/parser.ts";
import { expandIncludes }           from "./lib/include.ts";
import { createSourceReader }        from "./lib/source-overlay.ts";
import { prePhaseNodes, emitNodes } from "./lib/codegen.ts";
import { CompileCtx }               from "./lib/context.ts";
import { writeArtifacts }           from "./lib/artifacts.ts";
import { assemble, type SpanInfo }   from "./lib/assemble.ts";
import { lookup as doLookup }       from "./lib/lookup.ts";
import { emitCFromSource, emitCChunked } from "./lib/emit-c.ts";

// ── load all built-in tag handlers (each calls registerTag as a side-effect) ─
import "./tags/func.ts";
import { validateCodeRegionPlacement } from "./tags/code-region.ts";
import "./tags/c.ts";
import "./tags/c-draft.ts";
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
import { validateWideDSCounterViewPlacement } from "./tags/wide-ds-counter-view.ts";
import "./tags/enum.ts";
import "./tags/inline-func.ts";
import "./tags/return.ts";
import "./tags/if.ts";
import "./tags/data.ts";
import "./tags/with-struct.ts";
import "./tags/ds-base.ts";

// ── CLI arg parsing ───────────────────────────────────────────────────────────
const args = process.argv.slice(2);
if (!args.length || args[0] === "--help") {
  console.log("usage: node casm.ts <input.casm> [more.casm ...] [-o out.bin] [--asm out.asm] [--artifacts dir] [--load-base 0xHEX] [--source-overlay manifest.json] [--source-inputs inputs.json] [--no-artifacts] [--no-assemble] [--unique-inputs] [--quiet]");
  process.exit(args[0] === "--help" ? 0 : 1);
}

const inputFiles: string[] = [];
let outputFile    = "";
let asmDumpFile   = "";
let artifactsDir  = resolve(dirname(fileURLToPath(import.meta.url)), "../../meta");
let loadBase      = 0x9F00;
let doArtifacts   = true;
let doAssemble    = true;
let uniqueInputs  = false;
let lookupAddr: number | null = null;
let memnamesTsv   = "";
let exeHeader     = "";   // --exe <ref.exe>: prepend MZ header to produce runnable EXE
let verifyExe     = "";   // --verify <ref.exe>: verify each routine against reference
let emitEmu       = "";   // --emit-emu <outdir>: emit chunked C files for x86 emulator
let emitEmuInc    = false; // --emit-emu-inc: single emu_switch.inc instead of chunks
let emitEmuFuncs: string[] = [];  // --emit-emu-func <name>: limit to specific functions
let sourceOverlay = "";
let sourceInputs  = "";
let quiet         = false;
for (let i = 0; i < args.length; i++) {
  if      (args[i] === "-o")             { outputFile   = resolve(args[++i]); }
  else if (args[i] === "--source-inputs") {
    if (!args[i + 1] || args[i + 1].startsWith("-")) { console.error("--source-inputs requires an output path"); process.exit(1); }
    if (sourceInputs) { console.error("--source-inputs may only be supplied once"); process.exit(1); }
    sourceInputs = resolve(args[++i]);
  }
  else if (args[i] === "--source-overlay") {
    if (!args[i + 1] || args[i + 1].startsWith("-")) { console.error("--source-overlay requires a manifest path"); process.exit(1); }
    if (sourceOverlay) { console.error("--source-overlay may only be supplied once"); process.exit(1); }
    sourceOverlay = resolve(args[++i]);
  }
  else if (args[i] === "--asm")          { asmDumpFile  = resolve(args[++i]); }
  else if (args[i] === "--artifacts")    { artifactsDir = resolve(args[++i]); }
  else if (args[i] === "--load-base")    { loadBase     = parseInt(args[++i], 16); }
  else if (args[i] === "--no-artifacts") { doArtifacts  = false; }
  else if (args[i] === "--no-assemble")  { doAssemble   = false; }
  else if (args[i] === "--unique-inputs") { uniqueInputs = true; }
  else if (args[i] === "--quiet")        { quiet        = true; }
  else if (args[i] === "--lookup")       { lookupAddr   = parseInt(args[++i], 16); }
  else if (args[i] === "--memnames")     { memnamesTsv  = resolve(args[++i]); }
  else if (args[i] === "--exe")          { exeHeader    = resolve(args[++i]); }
  else if (args[i] === "--verify")       { verifyExe    = resolve(args[++i]); }
  else if (args[i] === "--emit-emu")     { emitEmu      = resolve(args[++i]); }
  else if (args[i] === "--emit-emu-func"){ emitEmuFuncs.push(args[++i]); }
  else if (args[i] === "--emit-emu-inc") { emitEmuInc = true; }
  else if (!args[i].startsWith("-"))     { inputFiles.push(resolve(args[i])); }
  else { console.error(`unknown option: ${args[i]}`); process.exit(1); }
}

if (!inputFiles.length) { console.error("no input files"); process.exit(1); }
if (!outputFile) outputFile = inputFiles[0].replace(/\.(casm|asm)$/, ".bin");

// ── parse all inputs (recursively expanding <include> tags) ──────────────────
if (uniqueInputs && (doAssemble || emitEmu || emitEmuInc || emitEmuFuncs.length)) {
  console.error("--unique-inputs requires --no-assemble and cannot generate emulator code");
  process.exit(1);
}
const overlay = (sourceOverlay || sourceInputs) ? createSourceReader(sourceOverlay || undefined) : undefined;
const readSource = overlay ? overlay.read : (path: string) => readFileSync(path, "utf-8");
const seen = uniqueInputs ? new Set<string>() : undefined;
const parsed = inputFiles.flatMap(f => {
  if (seen) {
    const identity = realpathSync(f);
    if (seen.has(identity)) return [];
    seen.add(identity);
  }
  return [{
    file: basename(f),
    ast:  expandIncludes(parse(readSource(f), basename(f)), dirname(f), seen, readSource),
  }];
});

overlay?.assertAllUsed();
if (sourceInputs) writeFileSync(sourceInputs, JSON.stringify(overlay!.inputs(), null, 2) + "\n");

// ── phase 1: declaration pass (all files, populates funcIndex etc.) ───────────
const ctx = new CompileCtx(loadBase);
for (const { ast } of parsed) {
  validateCodeRegionPlacement(ast);
  validateWideDSCounterViewPlacement(ast);
  prePhaseNodes(ast, ctx);
}
ctx.validateEnumNames();
ctx.validateWideDSCounterViews();
ctx.validateCodeRegions();
if (!quiet) process.stderr.write(`casm: pre-phase complete — ${ctx.funcIndex.size} funcs, ${ctx.structIndex.size} structs, ${ctx.memIndex.size} mem labels\n`);

// ── phase 2: emit pass ────────────────────────────────────────────────────────
const allLines: string[] = [];
for (const { file, ast } of parsed) {
  const lines = emitNodes(ast, ctx);
  for (const line of lines) allLines.push(line);
  if (lookupAddr === null && !quiet) process.stderr.write(`casm: ${file} → ${lines.length} asm lines\n`);
}

// ── lookup mode ──────────────────────────────────────────────────────────────
if (lookupAddr !== null) {
  doLookup(ctx, lookupAddr!, memnamesTsv || resolve(artifactsDir, "memnames.tsv"));
} else {
  const asmSource = allLines.join("\n") + "\n";

  if (asmDumpFile) {
    writeFileSync(asmDumpFile, asmSource);
    process.stderr.write(`casm: asm dump → ${basename(asmDumpFile)}\n`);
  }

  // ── phase 3: assemble ───────────────────────────────────────────────────────
  if (doAssemble) {
    const result = assemble(asmSource, "<casm-emit>");
    // Only an assembled image has measurable byte spans. Discovery-mode
    // artifacts deliberately omit these rather than estimate from source.
    const cFragments = new Map(result.cFragments.map(span => [span.id, span]));
    const generatedFrames = new Map(result.generatedFrames.map(span => [span.id, span]));
    const codeRegions = new Map(result.regions.map(span => [span.name, span]));
    for (const record of ctx.artifacts) {
      if (record.kind === "casm-code-region") {
        const span = codeRegions.get(record.name as string);
        if (!span) throw new Error(`missing emitted byte span for code region '${record.name}'`);
        record.imageOffset = span.start;
        record.byteSize = span.size;
        continue;
      }
      const spans = record.kind === "casm-c-fragment" ? cFragments :
        record.kind === "casm-generated-frame" ? generatedFrames : undefined;
      if (!spans) continue;
      const span = spans.get(record.id as number);
      if (!span) throw new Error(`missing emitted byte span for ${record.kind} ${record.id}`);
      record.imageOffset = span.start;
      record.byteSize = span.size;
    }

    // Print ALL errors up-front (don't exit on the first one).
    // In verify mode, suppress offset errors (they're expected for non-annotated regions)
    let hasErrors = result.spanMismatches.length > 0;
    for (const e of result.spanMismatches) process.stderr.write("SPAN: " + e + "\n");
    if (!verifyExe) {
      if (result.offsetErrors.length > 0) hasErrors = true;
      for (const e of result.offsetErrors) process.stderr.write(e + "\n");
    }

    if (exeHeader) {
      // Produce a full MZ EXE: header + load image + overlay (all from reference)
      const ref = readFileSync(exeHeader);
      const e_cblp    = ref[0x02] | (ref[0x03] << 8);
      const e_cp      = ref[0x04] | (ref[0x05] << 8);
      const e_cparhdr = ref[0x08] | (ref[0x09] << 8);
      const hdrSize   = e_cparhdr * 16;
      const mzSize    = e_cp * 512 - (e_cblp ? (512 - e_cblp) : 0);
      const overlay   = ref.subarray(mzSize);  // everything after MZ load image
      const hdr       = Buffer.from(ref.buffer, ref.byteOffset, hdrSize);
      // Update MZ size fields for header + new load image (excludes overlay)
      const mzTotal       = hdrSize + result.bytes.length;
      const newPages      = Math.ceil(mzTotal / 512);
      const newLastBytes  = mzTotal % 512;
      const updated = Buffer.from(hdr);
      updated.writeUInt16LE(newLastBytes, 0x02);  // e_cblp
      updated.writeUInt16LE(newPages, 0x04);       // e_cp
      const out = Buffer.concat([updated, Buffer.from(result.bytes), overlay]);
      const exeOut = outputFile.replace(/\.bin$/, ".exe");
      writeFileSync(exeOut, out);
      process.stderr.write(`casm: exe → ${basename(exeOut)} (${out.length} bytes = hdr ${hdrSize} + image ${result.bytes.length} + overlay ${overlay.length})\n`);
    } else {
      writeFileSync(outputFile, result.bytes);
      process.stderr.write(`casm: assembled → ${basename(outputFile)} (${result.bytes.length} bytes)\n`);
    }

    // ── verify: compare each routine's bytes against reference EXE ──────────
    if (verifyExe) {
      const ref = readFileSync(verifyExe);
      const e_cparhdr = ref[0x08] | (ref[0x09] << 8);
      const hdrSize   = e_cparhdr * 16;

      let pass = 0, fail = 0, skip = 0;
      for (const span of result.spans) {
        // Use expectedAddr from <func><addr> to index into the EXE
        const imgAddr = span.expectedAddr >= 0 ? span.expectedAddr : span.start;
        const refStart = hdrSize + imgAddr;
        const refEnd   = refStart + span.size;
        if (refEnd > ref.length) {
          process.stderr.write(`VERIFY SKIP '${span.name}': ref range [0x${refStart.toString(16)}..0x${refEnd.toString(16)}) exceeds EXE size\n`);
          skip++;
          continue;
        }
        const refSlice = ref.subarray(refStart, refEnd);
        // Our bytes are at the assembled position (span.start), not expectedAddr
        const ourSlice = result.bytes.subarray(span.start, span.start + span.size);

        // Find mismatch positions
        const diffPos: number[] = [];
        for (let i = 0; i < span.size; i++) {
          if (ourSlice[i] !== refSlice[i]) diffPos.push(i);
        }

        if (diffPos.length === 0) {
          pass++;
        } else {
          fail++;
          const h = (n: number, w = 2) => n.toString(16).padStart(w, "0");
          const lines: string[] = [`VERIFY FAIL '${span.name}' (${span.size}B @ 0x${h(imgAddr, 5)}): ${diffPos.length} byte(s) differ`];

          // Show hex dump rows (16 bytes each) around each diff, with context
          const diffSet = new Set(diffPos);
          const shownRows = new Set<number>();
          for (const d of diffPos.slice(0, 20)) { // limit to first 20 diffs
            const row = (d >> 4) << 4;
            for (let r = Math.max(0, row - 16); r <= Math.min(((span.size - 1) >> 4) << 4, row + 16); r += 16)
              shownRows.add(r);
          }

          const sortedRows = [...shownRows].sort((a, b) => a - b);
          let prevRow = -99;
          for (const row of sortedRows) {
            if (row - prevRow > 16) lines.push("    ...");
            prevRow = row;
            const end = Math.min(row + 16, span.size);

            // EXE line
            let exeHex = "", ourHex = "", markers = "";
            for (let i = row; i < row + 16; i++) {
              if (i < end) {
                const isDiff = diffSet.has(i);
                exeHex  += (isDiff ? "\x1b[32m" : "") + h(refSlice[i]) + (isDiff ? "\x1b[0m" : "") + " ";
                ourHex  += (isDiff ? "\x1b[31m" : "") + h(ourSlice[i]) + (isDiff ? "\x1b[0m" : "") + " ";
              } else {
                exeHex += "   "; ourHex += "   ";
              }
            }
            lines.push(`    ${h(imgAddr + row, 5)}  exe: ${exeHex}`);
            lines.push(`    ${h(imgAddr + row, 5)}  got: ${ourHex}`);
          }
          if (diffPos.length > 20) lines.push(`    ... and ${diffPos.length - 20} more diff(s)`);
          process.stderr.write(lines.join("\n") + "\n\n");
        }
      }
      process.stderr.write(`\nVerify: ${pass} pass, ${fail} fail, ${skip} skip (${result.spans.length} routines)\n`);
      if (fail > 0) hasErrors = true;
    }

    if (hasErrors) process.exit(1);
  }

  // ── artifacts ───────────────────────────────────────────────────────────────
  if (doArtifacts) {
    writeArtifacts(ctx, artifactsDir);
    process.stderr.write(`casm: artifacts → ${artifactsDir}/\n`);
  }

  // ── emit-emu: generate C files for x86 emulator ────────────────────────────
  if (emitEmu) {
    const funcNames = emitEmuFuncs.length > 0 ? emitEmuFuncs : undefined;
    mkdirSync(emitEmu, { recursive: true });

    if (emitEmuInc) {
      // Single-file mode (for test harness): produces emu_switch.inc with goto dispatch
      const cSource = emitCFromSource(asmSource, funcNames);
      const outPath = resolve(emitEmu, "emu_switch.inc");
      writeFileSync(outPath, cSource);
      process.stderr.write(`casm: emit-emu → ${outPath} (${cSource.split("\n").length} lines)\n`);
    } else {
      // Chunked mode (for full binary): produces emu_chunk_N.c + emu_chunks.h
      const files = emitCChunked(asmSource, { funcNames, binaryPath: outputFile });
      let totalLines = 0;
      for (const [name, content] of files) {
        writeFileSync(resolve(emitEmu, name), content);
        totalLines += content.split("\n").length;
      }
      process.stderr.write(`casm: emit-emu → ${emitEmu}/ (${files.size} files, ${totalLines} lines)\n`);
    }
  }
}
