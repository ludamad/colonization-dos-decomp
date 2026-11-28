// Expand <include>path</include> tags by inlining the referenced file's AST.
// Paths are resolved relative to the directory of the file containing the include.
// Recursive includes are supported.

import { readFileSync, realpathSync } from "node:fs";
import { resolve, dirname, basename } from "node:path";
import { parse } from "./parser.ts";
import type { ASTNode } from "./ast.ts";

// Metadata builds can supply a shared set to collect each source only once.
// Keep ordinary expansion unchanged for .casm/.asm: repeated includes may emit bytes.
// Standard C headers (`.h`) with `#pragma once` or `#ifndef GUARD` are deduplicated
// automatically, matching C preprocessor include-guard semantics.
function hasCIncludeGuard(source: string): boolean {
  return /^\s*#\s*pragma\s+once\b/m.test(source) ||
    /^\s*#\s*ifndef\s+[A-Za-z_]\w*\s*$/m.test(source);
}

export function expandIncludes(
  nodes: ASTNode[],
  baseDir: string,
  seen?: Set<string>,
  readSource: (path: string) => string = path => readFileSync(path, "utf-8"),
  seenHeaders: Set<string> = new Set(),
): ASTNode[] {
  const out: ASTNode[] = [];

  for (const node of nodes) {
    if (node.kind === "tag" && node.name === "include") {
      // <include>relative/path.casm</include>
      const child = node.children.find(c => c.kind === "line");
      if (!child || child.kind !== "line" || !child.text.trim()) {
        throw new Error(`<include> at line ${node.lineNum}: missing file path`);
      }
      const relPath = child.text.trim();
      const fullPath = resolve(baseDir, relPath);
      const identity = (seen || relPath.endsWith(".h")) ? realpathSync(fullPath) : "";
      if (seen) {
        if (seen.has(identity)) continue;
        seen.add(identity);
      }
      const source = readSource(fullPath);
      if (relPath.endsWith(".h") && hasCIncludeGuard(source)) {
        if (seenHeaders.has(identity)) continue;
        seenHeaders.add(identity);
      }
      const included = parse(source, basename(fullPath));
      // Recursively expand includes in the included file
      out.push(...expandIncludes(included, dirname(fullPath), seen, readSource, seenHeaders));
    } else if (node.kind === "tag") {
      // Recurse into tag children (includes could be nested inside blocks)
      out.push({ ...node, children: expandIncludes(node.children, baseDir, seen, readSource, seenHeaders) });
    } else {
      out.push(node);
    }
  }

  return out;
}
