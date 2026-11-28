// lookup.ts — Pretty-print everything CASM knows about an address.
//
// Searches: funcIndex, linearIndex, farIndex, memIndex, structIndex,
// artifacts (full func metadata), and memnames.tsv (data address names).

import { readFileSync, existsSync } from "node:fs";
import type { CompileCtx, ArtifactRecord } from "./context.ts";

function hex(n: number, digits = 5): string {
  return "0x" + n.toString(16).toUpperCase().padStart(digits, "0");
}

interface MemName { linear: number; name: string; }

function loadMemnames(path: string): MemName[] {
  if (!existsSync(path)) return [];
  const entries: MemName[] = [];
  for (const line of readFileSync(path, "utf-8").split("\n")) {
    const m = line.match(/^(0x[0-9A-Fa-f]+)\t(.+)$/);
    if (m) entries.push({ linear: parseInt(m[1], 16), name: m[2] });
  }
  entries.sort((a, b) => a.linear - b.linear);
  return entries;
}

function findNearby<T extends { linear: number }>(
  sorted: T[], target: number, radius: number
): T[] {
  return sorted.filter(e => Math.abs(e.linear - target) <= radius);
}

function findContaining(
  sorted: { linear: number; name: string }[],
  target: number
): { linear: number; name: string; offset: number } | null {
  // Find the entry with the largest linear <= target
  let best: { linear: number; name: string } | null = null;
  for (const e of sorted) {
    if (e.linear <= target) best = e;
    else break;
  }
  if (!best || target - best.linear > 0x1000) return null;
  return { ...best, offset: target - best.linear };
}

export function lookup(ctx: CompileCtx, addr: number, memnamesPath: string): void {
  const out = (s: string) => process.stdout.write(s + "\n");
  const imgOff = addr - ctx.loadBase;

  out(`\n  Address: ${hex(addr)}  (image ${hex(imgOff)})`);
  out(`  ${"─".repeat(50)}`);

  // ── Exact function match ────────────────────────────────────────────────
  let exactFunc: ArtifactRecord | null = null;
  const funcArtifacts = ctx.artifacts.filter(a => a.kind === "func");

  // Check linearIndex (linear → name)
  let funcName: string | null = ctx.linearIndex.get(addr) ?? null;

  // Check farIndex
  let farAddr: string | null = null;
  for (const [name, segoff] of ctx.farIndex) {
    // Convert seg:off to linear for comparison
    const parts = segoff.split(":").map(s => parseInt(s, 16));
    if (parts.length === 2) {
      const linear = parts[0] * 16 + parts[1];
      if (linear === addr) { funcName = name; farAddr = segoff; break; }
    }
  }

  if (funcName) {
    exactFunc = funcArtifacts.find(a => a.name === funcName) ?? null;
  }

  if (exactFunc) {
    const f = exactFunc;
    const spec = (f.speculative || (f.name as string).startsWith("?")) ? " (speculative)" : "";
    const stub = f.stub ? " [stub]" : " [full body]";
    out(`\n  FUNCTION: ${f.name}${spec}${stub}`);
    if (farAddr) out(`    far addr: ${farAddr}`);
    if (f.linearAddr) out(`    linear:   ${hex(f.linearAddr as number)}`);
    if (f.imageOffset != null) out(`    image:    ${hex(f.imageOffset as number)}`);
    if ((f.size as number) > 0) out(`    size:     ${f.size} bytes`);
    const params = f.params as string[];
    if (params.length) out(`    params:   ${params.join(", ")}`);
    const locals = f.locals as string[];
    if (locals.length) out(`    locals:   ${locals.join(", ")}`);
    if (f.notes) out(`    note:     ${f.notes}`);
    const refs = f.refs as Array<{ name: string; addr: string }>;
    if (refs.length) {
      out(`    refs:`);
      for (const r of refs) out(`      ${r.name} @ ${r.addr}`);
    }
  }

  // ── Containing function (if addr is inside a known func) ────────────────
  if (!exactFunc) {
    // Build sorted list of funcs with known linear + size
    const funcsWithSize = funcArtifacts
      .filter(a => a.linearAddr != null && (a.size as number) > 0)
      .map(a => ({ linear: a.linearAddr as number, size: a.size as number, name: a.name as string }))
      .sort((a, b) => a.linear - b.linear);

    for (const f of funcsWithSize) {
      if (addr >= f.linear && addr < f.linear + f.size) {
        out(`\n  INSIDE: ${f.name} + ${hex(addr - f.linear, 3)} (${f.name} @ ${hex(f.linear)}, ${f.size}B)`);
        const full = funcArtifacts.find(a => a.name === f.name);
        if (full?.notes) out(`    note: ${full.notes}`);
        break;
      }
    }
  }

  // ── Nearby functions ────────────────────────────────────────────────────
  const allFuncs = [...ctx.linearIndex.entries()]
    .map(([linear, name]) => ({ name, linear }))
    .sort((a, b) => a.linear - b.linear);

  const nearby = findNearby(allFuncs, addr, 0x100)
    .filter(f => f.linear !== addr && !f.name.match(/^\?li_[0-9A-Fa-f]+$/));
  if (nearby.length > 0) {
    // Show at most 10 nearest
    nearby.sort((a, b) => Math.abs(a.linear - addr) - Math.abs(b.linear - addr));
    const show = nearby.slice(0, 10);
    out(`\n  NEARBY FUNCTIONS (±0x100):`);
    for (const f of show) {
      const delta = f.linear - addr;
      const sign = delta >= 0 ? "+" : "";
      out(`    ${hex(f.linear)}  ${sign}${delta}  ${f.name}`);
    }
  }

  // ── Memory/data name match ──────────────────────────────────────────────
  const memnames = loadMemnames(memnamesPath);

  // Exact data name match
  const exactMem = memnames.filter(m => m.linear === addr);
  if (exactMem.length) {
    out(`\n  DATA LABEL:`);
    for (const m of exactMem) out(`    ${m.name}`);
  }

  // Containing data structure
  if (!exactMem.length) {
    const containing = findContaining(memnames, addr);
    if (containing && containing.offset > 0) {
      out(`\n  DATA CONTEXT: ${containing.name} + ${hex(containing.offset, 3)} (${containing.name} @ ${hex(containing.linear)})`);
    }
  }

  // Nearby data names
  const nearbyMem = findNearby(memnames, addr, 0x20);
  if (nearbyMem.length) {
    const others = nearbyMem.filter(m => m.linear !== addr);
    if (others.length) {
      out(`\n  NEARBY DATA (±0x20):`);
      for (const m of others) {
        const delta = m.linear - addr;
        const sign = delta >= 0 ? "+" : "";
        out(`    ${hex(m.linear)}  ${sign}${delta}  ${m.name}`);
      }
    }
  }

  // ── CASM <mem> labels ──────────────────────────────────────────────────
  for (const [name, info] of ctx.memIndex) {
    if (info.addr != null) {
      const memLinear = info.addr + ctx.loadBase;
      if (memLinear === addr) {
        out(`\n  MEM LABEL: ${name}`);
        if (info.type) out(`    type: ${info.type}`);
        if (info.note) out(`    note: ${info.note}`);
      }
    }
  }

  // ── Struct field overlap ───────────────────────────────────────────────
  // Check if this address falls inside a known struct instance from memIndex
  for (const [memName, memInfo] of ctx.memIndex) {
    if (memInfo.addr == null || !memInfo.type) continue;
    const memLinear = memInfo.addr + ctx.loadBase;
    // Check if type references a known struct (possibly array)
    const arrayMatch = memInfo.type.match(/^(\w+)\[(\d+)?\]$/);
    const structName = arrayMatch ? arrayMatch[1] : memInfo.type;
    const structDef = ctx.structIndex.get(structName);
    if (!structDef) continue;
    // Not enough info to resolve without runtime size; skip for now
  }

  out("");
}
