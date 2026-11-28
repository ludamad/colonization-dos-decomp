// Structured diagnostics for the CASM v2 compiler pipeline.

export interface SourceSpan {
  readonly file: string;
  readonly line: number;
  readonly column: number;
  readonly endLine: number;
  readonly endColumn: number;
}

/** Deterministic positive integer identifying an AST/IR source node. 0 = synthetic. */
export type NodeId = number;

export type PassName =
  | "parse"
  | "hints"
  | "hir"
  | "lir"
  | "allocate"
  | "select"
  | "layout"
  | "verify"
  | "emit";

export interface V2Diagnostic {
  readonly code: string;
  readonly pass: PassName;
  readonly message: string;
  readonly span?: SourceSpan;
  readonly nodeId?: NodeId;
  readonly alternatives?: readonly string[];
}

export function formatSpan(span?: SourceSpan): string {
  if (!span) return "<synthetic>";
  return `${span.file}:${span.line}:${span.column}`;
}

export class V2CompileError extends Error {
  readonly diagnostic: V2Diagnostic;

  constructor(diagnostic: V2Diagnostic) {
    const loc = formatSpan(diagnostic.span);
    const alts =
      diagnostic.alternatives && diagnostic.alternatives.length > 0
        ? ` (legal alternatives: ${diagnostic.alternatives.join(", ")})`
        : "";
    super(`${loc}: [${diagnostic.pass}/${diagnostic.code}] ${diagnostic.message}${alts}`);
    this.name = "V2CompileError";
    this.diagnostic = Object.freeze({
      ...diagnostic,
      ...(diagnostic.alternatives
        ? { alternatives: Object.freeze([...diagnostic.alternatives]) }
        : {}),
    });
  }
}

export function failV2(diagnostic: V2Diagnostic): never {
  throw new V2CompileError(diagnostic);
}
