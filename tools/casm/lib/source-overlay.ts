// A source overlay is an optimistic, read-only replacement of existing text.
// Only the parser's source reader uses it; other compiler inputs stay unchanged.
import { createHash } from "node:crypto";
import { readFileSync, realpathSync, statSync } from "node:fs";
import { isAbsolute } from "node:path";

interface Entry {
  path: string;
  sha256: string;
  replacement: string;
}

function fail(message: string): never {
  throw new Error(`source overlay: ${message}`);
}

function record(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

export function createSourceReader(manifestPath?: string): {
  read: (path: string) => string;
  assertAllUsed: () => void;
  inputs: () => { version: 1; entries: { path: string; sha256: string }[] };
} {
  let manifest: unknown = { version: 1, entries: [] };
  if (manifestPath) {
    try {
      manifest = JSON.parse(readFileSync(manifestPath, "utf-8"));
    } catch (error) {
      return fail(`cannot read manifest ${manifestPath}: ${String(error)}`);
    }
  }
  if (!record(manifest) || manifest.version !== 1 || !Array.isArray(manifest.entries)) {
    return fail("expected version 1 and an entries array");
  }
  const entries = new Map<string, Entry>();
  for (const item of manifest.entries) {
    if (!record(item) || typeof item.path !== "string" || !isAbsolute(item.path) ||
        typeof item.sha256 !== "string" || !/^[0-9a-f]{64}$/.test(item.sha256) ||
        typeof item.replacement !== "string") {
      return fail("entry requires an absolute path, lowercase SHA-256 and replacement text");
    }
    const identity = realpathSync(item.path);
    if (!statSync(identity).isFile()) return fail(`not a file: ${item.path}`);
    if (entries.has(identity)) return fail(`duplicate source: ${item.path}`);
    entries.set(identity, { path: item.path, sha256: item.sha256, replacement: item.replacement });
  }
  const used = new Set<string>();
  const readHashes = new Map<string, string>();
  return {
    read(path) {
      const identity = realpathSync(path);
      const bytes = readFileSync(identity);
      const actual = createHash("sha256").update(bytes).digest("hex");
      const previous = readHashes.get(identity);
      if (previous !== undefined && previous !== actual) return fail(`source changed during compilation: ${path}`);
      readHashes.set(identity, actual);
      const entry = entries.get(identity);
      if (!entry) return bytes.toString("utf8");
      if (actual !== entry.sha256) return fail(`stale source: ${entry.path} (expected ${entry.sha256}, got ${actual})`);
      used.add(identity);
      return entry.replacement;
    },
    inputs() {
      return { version: 1, entries: [...readHashes].sort(([a], [b]) => a < b ? -1 : a > b ? 1 : 0).map(([path, sha256]) => ({ path, sha256 })) };
    },
    assertAllUsed() {
      const unused = [...entries].filter(([identity]) => !used.has(identity));
      if (unused.length) fail(`unused source: ${unused.map(([, entry]) => entry.path).join(", ")}`);
    },
  };
}
