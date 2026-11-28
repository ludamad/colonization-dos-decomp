import { writeFileSync, mkdirSync } from "node:fs";
import { join } from "node:path";
import type { ArtifactRecord, CompileCtx } from "./context.ts";

// ── funcs.tsv ────────────────────────────────────────────────────────────────
// Tab-separated: linearAddr(hex)\tname[\t0xSIZE]
// Read by ctrace_viz (C tool) for fast address→name annotation.
// Uses ctx.linearIndex directly so stub-registered addresses are included.
// 3rd column (size in hex) is emitted when known, enabling trace_read.py to
// detect addresses past a function's end (overlay code misattribution).
function writeFuncsTSV(ctx: CompileCtx, dir: string): void {
  const lines: string[] = [];
  for (const [linear, name] of ctx.linearIndex) {
    const size = ctx.linearSizeIndex.get(linear);
    const sizeCol = size ? `\t0x${size.toString(16)}` : "";
    lines.push(`0x${linear.toString(16).toUpperCase().padStart(5, "0")}\t${name}${sizeCol}`);
  }
  lines.sort();
  writeFileSync(join(dir, "funcs.tsv"), lines.join("\n") + "\n");
}

// ── memnames.tsv ─────────────────────────────────────────────────────────────
// Tab-separated: linearAddr(hex)\tname
// Generated from <ds-base>, <mem>, and <struct> declarations in types.casm.
// For <mem> entries: linear = dsBase + addr (DS-relative).
// For <struct> entries with <base>: expands all fields for <count> elements.
function writeMemnamesTSV(ctx: CompileCtx, dir: string): void {
  if (!ctx.dsBase) return;   // no <ds-base> declared — skip
  const dsBase = ctx.dsBase;
  const lines = new Map<number, string>(); // linear → name (last writer wins)

  const emit = (linear: number, name: string) => {
    if (!isNaN(linear)) lines.set(linear, name);
  };

  // Scalar <mem> entries: addr is DS-relative offset.
  for (const [name, entry] of ctx.memIndex) {
    if (entry.addr !== undefined) {
      emit(dsBase + entry.addr, name);
    }
  }

  // <struct> with <base>: expand fields for each element up to <count>.
  for (const [structName, def] of ctx.structIndex) {
    if (def.base === undefined || def.size === 0) continue;
    const count = (def as Record<string, unknown>).count as number | undefined ?? 0;
    if (!count) continue;

    for (let i = 0; i < count; i++) {
      for (const [fieldName, field] of def.fields) {
        const offset = parseInt(field.offset, 16);
        if (!isNaN(offset)) {
          emit(dsBase + def.base + i * def.size + offset, `${structName.toLowerCase()}[${i}].${fieldName}`);
        }
      }
    }
  }

  const out: string[] = [
    `DS base: 0x${dsBase.toString(16).toUpperCase().padStart(5, "0")} (DS=0x${(dsBase >> 4).toString(16).toUpperCase().padStart(4, "0")})`,
  ];
  for (const [linear, name] of [...lines.entries()].sort((a, b) => a[0] - b[0])) {
    out.push(`0x${linear.toString(16).toUpperCase().padStart(5, "0")}\t${name}`);
  }
  writeFileSync(join(dir, "memnames.tsv"), out.join("\n") + "\n");
}

// ── index.json ───────────────────────────────────────────────────────────────
// Single JSON file with all artifact kinds grouped by type.
// This is the canonical artifact consumed by asm_context, ctrace_viz --json, etc.
function writeIndex(records: ArtifactRecord[], dir: string): void {
  const byKind: Record<string, ArtifactRecord[]> = {};
  for (const r of records) {
    const k = r["kind"] as string;
    (byKind[k] ??= []).push(r);
  }
  writeFileSync(join(dir, "index.json"), JSON.stringify(byKind, null, 2) + "\n");
}

// ── main export ───────────────────────────────────────────────────────────────
export function writeArtifacts(ctx: CompileCtx, outDir: string): void {
  const records = ctx.artifacts;
  if (!records.length && !ctx.linearIndex.size) return;
  mkdirSync(outDir, { recursive: true });
  if (records.length) writeIndex(records, outDir);
  if (ctx.linearIndex.size) writeFuncsTSV(ctx, outDir);
  if (ctx.dsBase) writeMemnamesTSV(ctx, outDir);
}
