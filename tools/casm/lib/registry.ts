import type { ASTNode } from "./ast.ts";
import type { CompileCtx } from "./context.ts";

export type EmitChildren = (nodes: ASTNode[], ctx: CompileCtx) => string[];

// ── emit-phase handler ───────────────────────────────────────────────────────
// Receives children, ctx, and a recursive emitter.
// Returns asm lines to emit.
export type TagHandler = (
  children: ASTNode[],
  ctx: CompileCtx,
  emitChildren: EmitChildren,
) => string[];

// ── pre-phase handler ────────────────────────────────────────────────────────
// Runs before any asm is emitted.  Used to populate ctx.funcIndex and other
// declarations so that forward references work in the emit phase.
// Return value is ignored; side-effects on ctx are the point.
export type PreHandler = (
  children: ASTNode[],
  ctx: CompileCtx,
) => void;

// ── discovery types ──────────────────────────────────────────────────────────
// Used by the --discover pass to identify macro opportunities in raw asm lines.

export interface DiscoverCtx {
  /** Param names for the current <func>, in order (index 0 = first param). */
  params: string[];
  /** Local names for the current <func>, in order (index 0 = first local). */
  locals: string[];
}

export type DiscoverResult = {
  /** Number of raw asm lines consumed (≥ 1). */
  consumed: number;
  /** Replacement XML lines to emit in place of the consumed lines. */
  lines: string[];
} | null;

/**
 * A discovery function inspects a window of raw asm lines starting at index 0
 * and returns a match (with replacement XML lines) or null.
 *
 * The window includes raw asm, comments, and blanks. The function may skip
 * over comments/blanks within a multi-line pattern and preserve them as child
 * lines inside the replacement tag.
 *
 * `ctx` provides param/local names for reverse-substitution of bp-relative operands.
 */
export type DiscoverFn = (lines: string[], ctx: DiscoverCtx) => DiscoverResult;

const emitRegistry = new Map<string, TagHandler>();
const preRegistry  = new Map<string, PreHandler>();
const discoverRegistry: DiscoverFn[] = [];

export function registerTag(name: string, handler: TagHandler): void {
  emitRegistry.set(name, handler);
}

export function registerPreTag(name: string, handler: PreHandler): void {
  preRegistry.set(name, handler);
}

export function registerDiscover(fn: DiscoverFn): void {
  discoverRegistry.push(fn);
}

export function getHandler(name: string): TagHandler | undefined {
  return emitRegistry.get(name);
}

export function getPreHandler(name: string): PreHandler | undefined {
  return preRegistry.get(name);
}

export function allDiscoverFns(): DiscoverFn[] {
  return discoverRegistry;
}
