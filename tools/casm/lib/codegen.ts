import type { ASTNode } from "./ast.ts";
import type { CompileCtx } from "./context.ts";
import type { EmitChildren } from "./registry.ts";
import { getHandler, getPreHandler } from "./registry.ts";

// ── pre-phase: walk the whole AST, call pre-handlers for declarations ────────
// Recurses into all tag children so nested <func> tags are found too.
export function prePhaseNodes(nodes: ASTNode[], ctx: CompileCtx): void {
  // The tracked VROOMM payloads declare their module-relative address
  // space in the existing source header. BITS/ORG alone also occurs in
  // the resident MZ image and cannot establish a relocatable module.
  if (nodes.some(n => n.kind === "line" && /^; VROOMM module \d+; payload file offset /i.test(n.text.trim())))
    ctx.moduleRelative = true;
  for (const node of nodes) {
    if (node.kind !== "tag") continue;
    const pre = getPreHandler(node.name);
    if (pre) pre(node.children, ctx);
    prePhaseNodes(node.children, ctx);
  }
}

// ── emit phase ───────────────────────────────────────────────────────────────

// Track last emitted source location to avoid redundant directives.
let lastSourceFile = "";
let lastSourceLine = 0;

export function emitNodes(nodes: ASTNode[], ctx: CompileCtx): string[] {
  const out: string[] = [];

  for (const node of nodes) {
    if (node.kind === "line") {
      // Emit source location directive when it changes
      if (node.sourceFile && (node.sourceFile !== lastSourceFile || node.lineNum !== lastSourceLine)) {
        out.push(`; #source ${node.sourceFile}:${node.lineNum}`);
        lastSourceFile = node.sourceFile;
        lastSourceLine = node.lineNum;
      }
      const substituted = ctx.func ? ctx.func.subst(node.text) : node.text;
      out.push(ctx.substMem(substituted));
      continue;
    }

    const handler = getHandler(node.name);
    if (!handler) {
      throw new Error(`unknown tag <${node.name}> at line ${node.lineNum}`);
    }

    const emitChildren: EmitChildren = (nodes, ctx) => emitNodes(nodes, ctx);
    out.push(...handler(node.children, ctx, emitChildren));
  }

  return out;
}

/** Reset source tracking between files. */
export function resetSourceTracking(): void {
  lastSourceFile = "";
  lastSourceLine = 0;
}
