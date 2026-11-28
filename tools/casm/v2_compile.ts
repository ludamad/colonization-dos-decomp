#!/usr/bin/env node
// Opt-in standalone experimental CLI driver for CASM v2.
// Does not modify or invoke the legacy CASM C backend.
//
// Usage:
//   node --experimental-strip-types tools/casm/v2_compile.ts <input.c> \
//     [--convention near-caller|near-callee|far-caller|far-callee] \
//     [--reg-args ax,dx] [--strip-hints] [--json]

import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import type { CallConvention } from "./lib/call-layout.ts";
import { compileV2, V2CompileError } from "./lib/v2/driver.ts";

const args = process.argv.slice(2);
if (args.length === 0 || args.includes("--help")) {
  console.log(
    "usage: node --experimental-strip-types v2_compile.ts <input.c> [--convention <conv>] [--reg-args ax,dx] [--strip-hints] [--json]",
  );
  process.exit(args.length === 0 ? 1 : 0);
}

let inputPath = "";
let convention: CallConvention = "near-caller";
let regArgs: ("ax" | "dx" | "bx" | "cx")[] = [];
let stripHints = false;
let jsonOut = false;

for (let i = 0; i < args.length; i++) {
  const a = args[i];
  if (a === "--convention") {
    convention = args[++i] as CallConvention;
  } else if (a === "--reg-args") {
    regArgs = args[++i].split(",").filter(Boolean) as ("ax" | "dx" | "bx" | "cx")[];
  } else if (a === "--strip-hints") {
    stripHints = true;
  } else if (a === "--json") {
    jsonOut = true;
  } else if (!a.startsWith("-")) {
    inputPath = resolve(a);
  } else {
    console.error(`unknown option: ${a}`);
    process.exit(1);
  }
}

if (!inputPath) {
  console.error("missing input C file");
  process.exit(1);
}

try {
  const source = readFileSync(inputPath, "utf8");
  const result = compileV2(source, {
    fileName: inputPath,
    convention,
    regArgs,
    stripHints,
  });
  const hex = Buffer.from(result.bytes).toString("hex");
  if (jsonOut) {
    console.log(
      JSON.stringify(
        {
          backend: result.backend,
          function: result.mir.name,
          convention: result.mir.callLayout.convention,
          byteSize: result.bytes.length,
          hex,
          hintCount: result.hintCount,
          strippedHints: result.strippedHints,
          asm: result.asm,
        },
        null,
        2,
      ),
    );
  } else {
    process.stdout.write(result.asm);
    process.stderr.write(
      `casm-v2: ${result.mir.name} (${result.bytes.length} bytes, hints=${result.hintCount}, stripped=${result.strippedHints}) hex=${hex}\n`,
    );
  }
} catch (err) {
  if (err instanceof V2CompileError) {
    console.error(err.message);
    process.exit(2);
  }
  throw err;
}
