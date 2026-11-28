/** Read-only assembler emission index, independently checked against an image. */
import { readFileSync } from "node:fs";
import { assemble } from "./lib/assemble.ts";

const [asmPath, imagePath] = process.argv.slice(2);
if (!asmPath || !imagePath) throw new Error("usage: emit_source_index.ts emitted.asm verified.bin");
const source = readFileSync(asmPath, "utf8");
const expected = readFileSync(imagePath);
const result = assemble(source, asmPath);
if (result.offsetErrors.length || result.spanMismatches.length)
  throw new Error("emission index requires all annotated offsets and spans to match");
if (!expected.equals(Buffer.from(result.bytes)))
  throw new Error("emission index requires byte-identical supplied load image");
process.stdout.write(JSON.stringify({ image_size: result.bytes.length, index: result.index }));
