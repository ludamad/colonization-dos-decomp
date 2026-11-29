// Composable, pass-owned hint schema and attachment registry for CASM v2.
//
// Rules:
// - Every hint key has exactly one owning pass.
// - Every hint key restricts which AST/IR target kinds it may attach to.
// - Unknown keys, invalid values, duplicate keys on the same node,
//   misattached targets, non-owner reads, and unconsumed hints are all hard errors.

import { failV2, type NodeId, type PassName, type SourceSpan } from "./diagnostics.ts";

export type HintTargetKind = "function" | "decl" | "stmt" | "expr" | "control";

export interface HintValueMap {
  frame: "bp" | "bp-r" | "enter" | "none";
  save: "none" | "si" | "di" | "si,di" | "di,si";
  ret: "leave" | "mov-pop" | "pop-bp";
  loc: "ax" | "bx" | "cx" | "dx" | "si" | "di" | "al" | "bl" | "cl" | "dl" | "ah" | "bh" | "ch" | "dh" | "stack";
  wide:
    | "dx:ax" | "cx:bx" | "bx:cx" | "si:di" | "di:si"
    | "si:cx" | "cx:si" | "di:cx" | "cx:di"
    | "si:bx" | "bx:si" | "di:bx" | "bx:di"
    | "dx:cx" | "cx:dx" | "bx:ax" | "ax:bx" | "cx:ax" | "ax:cx" | "si:ax" | "di:ax"
    | "ax:si" | "ax:di" | "dx:si" | "dx:di" | "dx:bx"
    | "stack" | "stack:si" | "stack:di";
  seg: "reuse" | "reload" | "es" | "ds";
  form:
    | "inc"
    | "dec"
    | "add"
    | "sub"
    | "xor-zero"
    | "sub-zero"
    | "mov-zero"
    | "imm8"
    | "imm16"
    | "dir-r"
    | "dir-rm"
    | "test"
    | "or"
    | "cmp-zero"
    | "shl1"
    | "add-self"
    | "lea"
    | "lea-imm16"
    | "moffs"
    | "imul"
    | "shift"
    | "shift-add"
    | "cwd"
    | "neg"
    | "not-inc"
    | "far"
    | "les"
    | "switch-head"
    | "cache-index"
    | "share-tail"
    | "shared-call"
    | "shared-call-anchor"
    | "shared-call-keep-sp"
    | "shared-call-reset-sp"
    | "reset-sp"
    | "keep-sp"
    | "wide-copy"
    | "wide-inc"
    | "rmw"
    | "no-cld"
    | "unroll"
    | "unroll-no-cld"
    | "reuse-zero"
    | "div8"
    | "byte-shift";
  anchor: "first" | "here";
  flags: "reuse";
  stage: "before-push" | "after-push";
  loop: "top-test" | "bottom-test" | "guarded-bottom";
  polarity: "fallthrough-then" | "fallthrough-else";
  switch: "dense" | "chain" | "dec-chain";
  branch: "short" | "near";
  order: "ltr" | "rtl" | "hi-first";
  pad: "nop" | "nop2" | "nop3";
  init: "uninit";
}

export type HintKey = keyof HintValueMap;

export interface HintSpec<K extends HintKey = HintKey> {
  readonly key: K;
  readonly owner: PassName;
  readonly targets: readonly HintTargetKind[];
  readonly values: readonly HintValueMap[K][];
}

export const HINT_SCHEMA: { readonly [K in HintKey]: HintSpec<K> } = Object.freeze({
  frame: Object.freeze({
    key: "frame",
    owner: "allocate",
    targets: Object.freeze(["function"] as const),
    values: Object.freeze(["bp", "bp-r", "enter", "none"] as const),
  }),
  save: Object.freeze({
    key: "save",
    owner: "allocate",
    targets: Object.freeze(["function"] as const),
    values: Object.freeze(["none", "si", "di", "si,di", "di,si"] as const),
  }),
  ret: Object.freeze({
    key: "ret",
    owner: "select",
    targets: Object.freeze(["function"] as const),
    values: Object.freeze(["leave", "mov-pop", "pop-bp"] as const),
  }),
  loc: Object.freeze({
    key: "loc",
    owner: "allocate",
    targets: Object.freeze(["decl", "expr"] as const),
    values: Object.freeze(["ax", "bx", "cx", "dx", "si", "di", "al", "bl", "cl", "dl", "ah", "bh", "ch", "dh", "stack"] as const),
  }),
  wide: Object.freeze({
    key: "wide",
    owner: "allocate",
    targets: Object.freeze(["decl"] as const),
    values: Object.freeze([
      "dx:ax", "cx:bx", "bx:cx", "si:di", "di:si",
      "si:cx", "cx:si", "di:cx", "cx:di",
      "si:bx", "bx:si", "di:bx", "bx:di",
      "dx:cx", "cx:dx", "bx:ax", "ax:bx", "cx:ax", "ax:cx", "si:ax", "di:ax",
      "ax:si", "ax:di", "dx:si", "dx:di", "dx:bx",
      "stack", "stack:si", "stack:di",
    ] as const),
  }),
  seg: Object.freeze({
    key: "seg",
    owner: "select",
    targets: Object.freeze(["expr", "stmt", "decl"] as const),
    values: Object.freeze(["reuse", "reload", "es", "ds"] as const),
  }),
  form: Object.freeze({
    key: "form",
    owner: "select",
    targets: Object.freeze(["decl", "stmt", "expr", "control"] as const),
    values: Object.freeze([
      "inc",
      "dec",
      "add",
      "sub",
      "xor-zero",
      "sub-zero",
      "mov-zero",
      "imm8",
      "imm16",
      "dir-r",
      "dir-rm",
      "test",
      "or",
      "cmp-zero",
      "shl1",
      "add-self",
      "lea",
      "lea-imm16",
      "moffs",
      "imul",
      "shift",
      "shift-add",
      "cwd",
      "neg",
      "not-inc",
      "far",
      "les",
      "switch-head",
      "cache-index",
      "share-tail",
      "shared-call",
      "shared-call-anchor",
      "shared-call-keep-sp",
      "shared-call-reset-sp",
      "reset-sp",
      "keep-sp",
      "wide-copy",
      "wide-inc",
      "rmw",
      "no-cld",
      "unroll",
      "unroll-no-cld",
      "reuse-zero",
      "div8",
      "byte-shift",
    ] as const),
  }),
  anchor: Object.freeze({
    key: "anchor",
    owner: "select",
    targets: Object.freeze(["expr", "stmt", "control"] as const),
    values: Object.freeze(["first", "here"] as const),
  }),
  flags: Object.freeze({
    key: "flags",
    owner: "select",
    targets: Object.freeze(["control", "expr"] as const),
    values: Object.freeze(["reuse"] as const),
  }),
  stage: Object.freeze({
    key: "stage",
    owner: "lir",
    targets: Object.freeze(["expr", "stmt"] as const),
    values: Object.freeze(["before-push", "after-push"] as const),
  }),
  loop: Object.freeze({
    key: "loop",
    owner: "lir",
    targets: Object.freeze(["control"] as const),
    values: Object.freeze(["top-test", "bottom-test", "guarded-bottom"] as const),
  }),
  polarity: Object.freeze({
    key: "polarity",
    owner: "lir",
    targets: Object.freeze(["control"] as const),
    values: Object.freeze(["fallthrough-then", "fallthrough-else"] as const),
  }),
  switch: Object.freeze({
    key: "switch",
    owner: "lir",
    targets: Object.freeze(["control"] as const),
    values: Object.freeze(["dense", "chain", "dec-chain"] as const),
  }),
  branch: Object.freeze({
    key: "branch",
    owner: "select",
    targets: Object.freeze(["control", "stmt"] as const),
    values: Object.freeze(["short", "near"] as const),
  }),
  order: Object.freeze({
    key: "order",
    owner: "lir",
    targets: Object.freeze(["expr", "decl", "stmt"] as const),
    values: Object.freeze(["ltr", "rtl", "hi-first"] as const),
  }),
  pad: Object.freeze({
    key: "pad",
    owner: "select",
    targets: Object.freeze(["stmt", "control", "function", "expr"] as const),
    values: Object.freeze(["nop", "nop2", "nop3"] as const),
  }),
  init: Object.freeze({
    key: "init",
    owner: "hir",
    targets: Object.freeze(["decl"] as const),
    values: Object.freeze(["uninit"] as const),
  }),
});

export const ALL_HINT_KEYS: readonly HintKey[] = Object.freeze(
  Object.keys(HINT_SCHEMA) as HintKey[],
);

export interface ParsedHint {
  readonly key: HintKey;
  readonly value: HintValueMap[HintKey];
  readonly span: SourceSpan;
}

export interface HintAttachment {
  readonly id: number;
  readonly key: HintKey;
  readonly value: HintValueMap[HintKey];
  readonly owner: PassName;
  readonly targetKind: HintTargetKind;
  readonly nodeId: NodeId;
  readonly span: SourceSpan;
  consumed: boolean;
}

/**
 * Parse the body of a `/* @casm ... * /` comment (the text after `@casm`).
 * Rejects empty comments, malformed tokens, unknown keys, invalid values,
 * and duplicate keys within the same comment.
 */
export function parseHintPayload(payload: string, span: SourceSpan): ParsedHint[] {
  const trimmed = payload.trim();
  if (!trimmed) {
    failV2({
      code: "HINT_EMPTY",
      pass: "hints",
      message: "empty @casm hint comment",
      span,
      alternatives: ALL_HINT_KEYS,
    });
  }
  const items = trimmed.split(/\s+/);
  const seen = new Set<string>();
  const out: ParsedHint[] = [];
  for (const item of items) {
    const match = /^([a-z][a-z0-9_-]*)=([a-zA-Z0-9_,:-]+)$/.exec(item);
    if (!match) {
      failV2({
        code: "HINT_SYNTAX",
        pass: "hints",
        message: `malformed @casm hint '${item}'; expected key=value`,
        span,
      });
    }
    const [, rawKey, rawVal] = match;
    if (!Object.hasOwn(HINT_SCHEMA, rawKey)) {
      failV2({
        code: "HINT_UNKNOWN_KEY",
        pass: "hints",
        message: `unknown @casm hint key '${rawKey}'`,
        span,
        alternatives: ALL_HINT_KEYS,
      });
    }
    const key = rawKey as HintKey;
    if (seen.has(key)) {
      failV2({
        code: "HINT_DUPLICATE",
        pass: "hints",
        message: `duplicate @casm hint key '${key}' in the same comment`,
        span,
      });
    }
    seen.add(key);
    const spec = HINT_SCHEMA[key];
    if (!(spec.values as readonly string[]).includes(rawVal)) {
      failV2({
        code: "HINT_INVALID_VALUE",
        pass: "hints",
        message: `invalid value '${rawVal}' for @casm hint '${key}'`,
        span,
        alternatives: spec.values,
      });
    }
    out.push({ key, value: rawVal as HintValueMap[HintKey], span });
  }
  return out;
}

export class HintTable {
  private nextId = 1;
  private readonly attachments: HintAttachment[] = [];
  private readonly byNode = new Map<NodeId, Map<HintKey, HintAttachment>>();

  attach(targetKind: HintTargetKind, nodeId: NodeId, hints: readonly ParsedHint[]): void {
    if (hints.length === 0) return;
    let nodeMap = this.byNode.get(nodeId);
    if (!nodeMap) {
      nodeMap = new Map();
      this.byNode.set(nodeId, nodeMap);
    }
    for (const h of hints) {
      const spec = HINT_SCHEMA[h.key];
      const targets = h.key === "order" && h.value !== "hi-first" ? ["expr"] as const : spec.targets;
      if (!(targets as readonly HintTargetKind[]).includes(targetKind)) {
        failV2({
          code: "HINT_MISATTACHED",
          pass: "hints",
          message: `hint '${h.key}=${h.value}' cannot attach to ${targetKind} node`,
          span: h.span,
          nodeId,
          alternatives: targets,
        });
      }
      if (nodeMap.has(h.key)) {
        failV2({
          code: "HINT_DUPLICATE",
          pass: "hints",
          message: `duplicate hint '${h.key}' attached to node #${nodeId}`,
          span: h.span,
          nodeId,
        });
      }
      const attachment: HintAttachment = {
        id: this.nextId++,
        key: h.key,
        value: h.value,
        owner: spec.owner,
        targetKind,
        nodeId,
        span: h.span,
        consumed: false,
      };
      nodeMap.set(h.key, attachment);
      this.attachments.push(attachment);
    }
  }

  private lookupOwned<K extends HintKey>(
    pass: PassName,
    nodeId: NodeId,
    key: K,
  ): HintAttachment | undefined {
    const spec = HINT_SCHEMA[key];
    if (spec.owner !== pass) {
      failV2({
        code: "HINT_WRONG_OWNER",
        pass,
        message: `pass '${pass}' cannot access hint '${key}' (owned by '${spec.owner}')`,
        nodeId,
      });
    }
    return this.byNode.get(nodeId)?.get(key);
  }

  peek<K extends HintKey>(pass: PassName, nodeId: NodeId, key: K): HintValueMap[K] | undefined {
    const att = this.lookupOwned(pass, nodeId, key);
    return att ? (att.value as HintValueMap[K]) : undefined;
  }

  peekAttachment<K extends HintKey>(
    pass: PassName,
    nodeId: NodeId,
    key: K,
  ): Readonly<HintAttachment> | undefined {
    return this.lookupOwned(pass, nodeId, key);
  }

  consume<K extends HintKey>(pass: PassName, nodeId: NodeId, key: K): HintValueMap[K] | undefined {
    const att = this.lookupOwned(pass, nodeId, key);
    if (!att) return undefined;
    att.consumed = true;
    return att.value as HintValueMap[K];
  }

  consumeWithSpan<K extends HintKey>(
    pass: PassName,
    nodeId: NodeId,
    key: K,
  ): { readonly value: HintValueMap[K]; readonly span: SourceSpan } | undefined {
    const att = this.lookupOwned(pass, nodeId, key);
    if (!att) return undefined;
    att.consumed = true;
    return { value: att.value as HintValueMap[K], span: att.span };
  }

  listForNode(nodeId: NodeId): readonly Readonly<HintAttachment>[] {
    const nodeMap = this.byNode.get(nodeId);
    return nodeMap ? [...nodeMap.values()] : [];
  }

  all(): readonly Readonly<HintAttachment>[] {
    return this.attachments;
  }

  count(): number {
    return this.attachments.length;
  }

  assertAllConsumed(): void {
    for (const att of this.attachments) {
      if (!att.consumed) {
        failV2({
          code: "HINT_UNCONSUMED",
          pass: "hints",
          message: `hint '${att.key}=${att.value}' on ${att.targetKind} node #${att.nodeId} was not consumed by owning pass '${att.owner}'`,
          span: att.span,
          nodeId: att.nodeId,
        });
      }
    }
  }
}
