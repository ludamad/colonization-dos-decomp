// Hygienic AST-level expansion for `static inline` helper functions in CASM v2.
//
// Runs directly between `parseV2Function` and `buildHir`, preserving every
// `@casm` hint inside the helper body by cloning hint attachments onto newly
// allocated AST node IDs. Emits zero standalone code and introduces zero new
// hint keys.

import { failV2, type NodeId } from "./diagnostics.ts";
import { parseV2Function, type ParsedCUnit } from "./frontend.ts";
import type { HintTable } from "./hints.ts";
import type {
  AstExpr,
  AstFunction,
  AstLValue,
  AstStmt,
  AstSwitchCase,
  V2InlineFuncDecl,
} from "./ir.ts";

function stripInlineQualifiers(source: string): string {
  return source.replace(/^\s*(?:(?:static|inline|__inline|__inline__)\s+)+/, "");
}

function maxNodeId(node: unknown): number {
  let best = 0;
  const walk = (v: unknown): void => {
    if (!v || typeof v !== "object") return;
    if (Array.isArray(v)) {
      for (const item of v) walk(item);
      return;
    }
    const rec = v as Record<string, unknown>;
    if (typeof rec.id === "number" && rec.id > best) best = rec.id;
    for (const val of Object.values(rec)) walk(val);
  };
  walk(node);
  return best;
}

function isSimplePureArg(expr: AstExpr): boolean {
  return expr.kind === "int-lit" || expr.kind === "var";
}

function countVarUses(node: unknown, name: string): number {
  let count = 0;
  const walk = (v: unknown): void => {
    if (!v || typeof v !== "object") return;
    if (Array.isArray(v)) {
      for (const item of v) walk(item);
      return;
    }
    const rec = v as Record<string, unknown>;
    if (rec.kind === "var" && rec.name === name) count++;
    if (rec.kind === "post-deref" && rec.pointerName === name) count++;
    for (const val of Object.values(rec)) walk(val);
  };
  walk(node);
  return count;
}

function isParamMutated(node: unknown, name: string): boolean {
  let mutated = false;
  const checkLVal = (lv: AstLValue): void => {
    if (lv.kind === "var" && lv.name === name) mutated = true;
    else if (lv.kind === "post-deref" && lv.pointerName === name) mutated = true;
  };
  const walk = (v: unknown): void => {
    if (mutated || !v || typeof v !== "object") return;
    if (Array.isArray(v)) {
      for (const item of v) walk(item);
      return;
    }
    const rec = v as Record<string, unknown>;
    if ((rec.kind === "assign" || rec.kind === "compound" || rec.kind === "update" ||
         rec.kind === "assign-expr" || rec.kind === "compound-expr" || rec.kind === "update-expr" ||
         rec.kind === "addr-of") && rec.target) {
      checkLVal(rec.target as AstLValue);
    }
    for (const val of Object.values(rec)) walk(val);
  };
  walk(node);
  return mutated;
}

function collectDeclaredLocalsAndLabels(stmts: readonly AstStmt[]): { locals: Set<string>; labels: Set<string> } {
  const locals = new Set<string>();
  const labels = new Set<string>();
  const walk = (list: readonly AstStmt[]): void => {
    for (const s of list) {
      switch (s.kind) {
        case "decl": locals.add(s.name); break;
        case "label": labels.add(s.name); break;
        case "block": case "while": case "do-while": walk(s.body); break;
        case "if": walk(s.thenBody); if (s.elseBody) walk(s.elseBody); break;
        case "for":
          if (s.init) walk([s.init]);
          if (s.step) walk([s.step]);
          walk(s.body);
          break;
        case "switch": for (const c of s.cases) walk(c.body); break;
      }
    }
  };
  walk(stmts);
  return { locals, labels };
}

function containsReturn(stmts: readonly AstStmt[]): boolean {
  for (const s of stmts) {
    switch (s.kind) {
      case "return": return true;
      case "block": case "while": case "do-while":
        if (containsReturn(s.body)) return true;
        break;
      case "if":
        if (containsReturn(s.thenBody) || (s.elseBody && containsReturn(s.elseBody))) return true;
        break;
      case "for":
        if (containsReturn(s.body)) return true;
        break;
      case "switch":
        if (s.cases.some(c => containsReturn(c.body))) return true;
        break;
    }
  }
  return false;
}

export function expandInlineFunctions(
  unit: ParsedCUnit,
  inlineDecls: readonly V2InlineFuncDecl[] | undefined,
): ParsedCUnit {
  if (!inlineDecls || inlineDecls.length === 0) return unit;

  const parsedMap = new Map<string, ParsedCUnit>();
  for (const decl of inlineDecls) {
    const cleanSource = stripInlineQualifiers(decl.source);
    const parsed = parseV2Function(cleanSource, decl.fileName ?? `<inline:${decl.name}>`);
    parsedMap.set(decl.name, parsed);
  }

  // Quick check: does the caller even mention any inline function name?
  let anyCandidate = false;
  const scanCalls = (v: unknown): void => {
    if (anyCandidate || !v || typeof v !== "object") return;
    if (Array.isArray(v)) { for (const x of v) scanCalls(x); return; }
    const rec = v as Record<string, unknown>;
    if (rec.kind === "call" && !rec.target && typeof rec.callee === "string" && parsedMap.has(rec.callee)) {
      anyCandidate = true;
      return;
    }
    for (const val of Object.values(rec)) scanCalls(val);
  };
  scanCalls(unit.func.body);
  if (!anyCandidate) return unit;

  let nextId = maxNodeId(unit.func) + 1;
  let inlineCounter = 0;
  const freshId = (): NodeId => nextId++;

  const callerHints = unit.hints;
  const copyNodeHints = (srcHints: HintTable, oldId: NodeId, newId: NodeId): void => {
    const list = srcHints.listForNode(oldId);
    if (list.length === 0) return;
    // Group by targetKind (typically all share one targetKind).
    const byKind = new Map<typeof list[number]["targetKind"], { key: typeof list[number]["key"]; value: typeof list[number]["value"]; span: typeof list[number]["span"] }[]>();
    for (const att of list) {
      let arr = byKind.get(att.targetKind);
      if (!arr) { arr = []; byKind.set(att.targetKind, arr); }
      arr.push({ key: att.key, value: att.value, span: att.span });
    }
    for (const [kind, items] of byKind) {
      callerHints.attach(kind, newId, items);
    }
  };

  interface CloneEnv {
    readonly srcHints: HintTable;
    readonly varSubst: ReadonlyMap<string, AstExpr>;
    readonly varRename: ReadonlyMap<string, string>;
    readonly labelRename: ReadonlyMap<string, string>;
    readonly returnMode?:
      | { readonly kind: "void"; readonly exitLabel: string }
      | { readonly kind: "assign"; readonly target: AstLValue; readonly exitLabel: string }
      | { readonly kind: "return" };
    usedExitLabel?: boolean;
  }

  const cloneExpr = (expr: AstExpr, env: CloneEnv): AstExpr => {
    if (expr.kind === "var") {
      const sub = env.varSubst.get(expr.name);
      if (sub) {
        // Clone the substituted argument with fresh IDs from callerHints.
        return cloneCallerExpr(sub);
      }
      const id = freshId();
      copyNodeHints(env.srcHints, expr.id, id);
      return { ...expr, id, name: env.varRename.get(expr.name) ?? expr.name };
    }
    const id = freshId();
    copyNodeHints(env.srcHints, expr.id, id);
    switch (expr.kind) {
      case "int-lit":
        return { ...expr, id };
      case "unary":
        return { ...expr, id, operand: cloneExpr(expr.operand, env) };
      case "binary":
        return { ...expr, id, left: cloneExpr(expr.left, env), right: cloneExpr(expr.right, env) };
      case "ternary":
        return {
          ...expr, id,
          condition: cloneExpr(expr.condition, env),
          thenExpr: cloneExpr(expr.thenExpr, env),
          elseExpr: cloneExpr(expr.elseExpr, env),
        };
      case "cast":
        return { ...expr, id, operand: cloneExpr(expr.operand, env) };
      case "deref":
        return { ...expr, id, pointer: cloneExpr(expr.pointer, env) };
      case "post-deref":
        return { ...expr, id, pointerName: env.varRename.get(expr.pointerName) ?? expr.pointerName };
      case "addr-of":
        return { ...expr, id, target: cloneLValue(expr.target, env) };
      case "index":
        return { ...expr, id, base: cloneExpr(expr.base, env), index: cloneExpr(expr.index, env) };
      case "member":
        return { ...expr, id, base: cloneExpr(expr.base, env) };
      case "call":
        return {
          ...expr, id,
          ...(expr.target ? { target: cloneExpr(expr.target, env) } : {}),
          args: expr.args.map(a => cloneExpr(a, env)),
        };
      case "assign-expr":
        return { ...expr, id, target: cloneLValue(expr.target, env), value: cloneExpr(expr.value, env) };
      case "compound-expr":
        return { ...expr, id, target: cloneLValue(expr.target, env), value: cloneExpr(expr.value, env) };
      case "update-expr":
        return { ...expr, id, target: cloneLValue(expr.target, env) };
    }
  };

  const cloneLValue = (lv: AstLValue, env: CloneEnv): AstLValue => {
    const id = freshId();
    copyNodeHints(env.srcHints, lv.id, id);
    switch (lv.kind) {
      case "var":
        return { ...lv, id, name: env.varRename.get(lv.name) ?? lv.name };
      case "deref":
        return { ...lv, id, pointer: cloneExpr(lv.pointer, env) };
      case "post-deref":
        return { ...lv, id, pointerName: env.varRename.get(lv.pointerName) ?? lv.pointerName };
      case "index":
        return { ...lv, id, base: cloneExpr(lv.base, env), index: cloneExpr(lv.index, env) };
      case "member":
        return { ...lv, id, base: cloneExpr(lv.base, env) };
    }
  };

  const cloneCallerExpr = (expr: AstExpr): AstExpr =>
    cloneExpr(expr, { srcHints: callerHints, varSubst: new Map(), varRename: new Map(), labelRename: new Map() });
  const cloneCallerLValue = (lv: AstLValue): AstLValue =>
    cloneLValue(lv, { srcHints: callerHints, varSubst: new Map(), varRename: new Map(), labelRename: new Map() });

  const cloneStmt = (stmt: AstStmt, env: CloneEnv, isLastTopLevel: boolean): AstStmt[] => {
    const id = freshId();
    copyNodeHints(env.srcHints, stmt.id, id);
    switch (stmt.kind) {
      case "block":
        return [{ ...stmt, id, body: cloneStmts(stmt.body, env, false) }];
      case "decl":
        return [{
          ...stmt, id,
          name: env.varRename.get(stmt.name) ?? stmt.name,
          ...(stmt.init ? { init: cloneExpr(stmt.init, env) } : {}),
        }];
      case "assign":
        return [{ ...stmt, id, target: cloneLValue(stmt.target, env), value: cloneExpr(stmt.value, env) }];
      case "compound":
        return [{ ...stmt, id, target: cloneLValue(stmt.target, env), value: cloneExpr(stmt.value, env) }];
      case "update":
        return [{ ...stmt, id, target: cloneLValue(stmt.target, env) }];
      case "expr-stmt":
        return [{ ...stmt, id, expr: cloneExpr(stmt.expr, env) }];
      case "label":
        return [{ ...stmt, id, name: env.labelRename.get(stmt.name) ?? stmt.name }];
      case "goto":
        return [{ ...stmt, id, target: env.labelRename.get(stmt.target) ?? stmt.target }];
      case "if":
        return [{
          ...stmt, id,
          condition: cloneExpr(stmt.condition, env),
          thenBody: cloneStmts(stmt.thenBody, env, false),
          ...(stmt.elseBody ? { elseBody: cloneStmts(stmt.elseBody, env, false) } : {}),
        }];
      case "while":
        return [{ ...stmt, id, condition: cloneExpr(stmt.condition, env), body: cloneStmts(stmt.body, env, false) }];
      case "do-while":
        return [{ ...stmt, id, body: cloneStmts(stmt.body, env, false), condition: cloneExpr(stmt.condition, env) }];
      case "for":
        return [{
          ...stmt, id,
          ...(stmt.init ? { init: cloneStmt(stmt.init, env, false)[0] } : {}),
          ...(stmt.condition ? { condition: cloneExpr(stmt.condition, env) } : {}),
          ...(stmt.step ? { step: cloneStmt(stmt.step, env, false)[0] } : {}),
          body: cloneStmts(stmt.body, env, false),
        }];
      case "switch": {
        const cases: AstSwitchCase[] = stmt.cases.map(c => ({
          ...c,
          ...(c.expr ? { expr: cloneExpr(c.expr, env) } : {}),
          body: cloneStmts(c.body, env, false),
        }));
        return [{ ...stmt, id, value: cloneExpr(stmt.value, env), cases }];
      }
      case "break": case "continue":
        return [{ ...stmt, id }];
      case "return": {
        const mode = env.returnMode;
        if (!mode || mode.kind === "return") {
          return [{ ...stmt, id, ...(stmt.value ? { value: cloneExpr(stmt.value, env) } : {}) }];
        }
        if (mode.kind === "void") {
          const out: AstStmt[] = [];
          if (stmt.value) {
            out.push({ kind: "expr-stmt", id: freshId(), span: stmt.span, expr: cloneExpr(stmt.value, env) });
          }
          if (!isLastTopLevel) {
            env.usedExitLabel = true;
            out.push({ kind: "goto", id: freshId(), span: stmt.span, target: mode.exitLabel });
          }
          return out;
        }
        // mode.kind === "assign"
        const out: AstStmt[] = [];
        if (stmt.value) {
          out.push({
            kind: "assign",
            id: freshId(),
            span: stmt.span,
            target: cloneCallerLValue(mode.target),
            value: cloneExpr(stmt.value, env),
          });
        }
        if (!isLastTopLevel) {
          env.usedExitLabel = true;
          out.push({ kind: "goto", id: freshId(), span: stmt.span, target: mode.exitLabel });
        }
        return out;
      }
    }
  };

  const cloneStmts = (stmts: readonly AstStmt[], env: CloneEnv, isTopLevel: boolean): AstStmt[] => {
    const out: AstStmt[] = [];
    for (let i = 0; i < stmts.length; i++) {
      out.push(...cloneStmt(stmts[i], env, isTopLevel && i === stmts.length - 1));
    }
    return out;
  };

  const prepareInlineCall = (
    call: Extract<AstExpr, { kind: "call" }>,
    calleeUnit: ParsedCUnit,
    expanding: Set<string>,
    returnMode: CloneEnv["returnMode"],
  ): { prefix: AstStmt[]; body: AstStmt[]; singleExpr?: AstExpr } => {
    const fn = calleeUnit.func;
    if (expanding.has(fn.name)) {
      failV2({
        pass: "hir",
        code: "HIR_TYPE_ERROR",
        message: `recursive static inline call to '${fn.name}' is not supported`,
        span: call.span,
        nodeId: call.id,
      });
    }
    if (call.args.length !== fn.params.length) {
      failV2({
        pass: "hir",
        code: "HIR_TYPE_ERROR",
        message: `static inline '${fn.name}' expects ${fn.params.length} argument(s), got ${call.args.length}`,
        span: call.span,
        nodeId: call.id,
      });
    }

    const tag = `__inl_${++inlineCounter}_`;
    const { locals, labels } = collectDeclaredLocalsAndLabels(fn.body);
    const varSubst = new Map<string, AstExpr>();
    const varRename = new Map<string, string>();
    const labelRename = new Map<string, string>();
    for (const l of locals) varRename.set(l, `${tag}${l}`);
    for (const lbl of labels) labelRename.set(lbl, `${tag}${lbl}`);

    const prefix: AstStmt[] = [];
    for (let i = 0; i < fn.params.length; i++) {
      const p = fn.params[i];
      const arg = call.args[i];
      const uses = countVarUses(fn.body, p.name);
      const mutated = isParamMutated(fn.body, p.name);
      if (!mutated && (uses <= 1 || isSimplePureArg(arg))) {
        varSubst.set(p.name, arg);
      } else {
        const renamed = `${tag}${p.name}`;
        varRename.set(p.name, renamed);
        prefix.push({
          kind: "decl",
          id: freshId(),
          span: call.span,
          name: renamed,
          type: p.type,
          init: arg,
        });
      }
    }

    const env: CloneEnv = {
      srcHints: calleeUnit.hints,
      varSubst,
      varRename,
      labelRename,
      returnMode,
    };

    // Fast path: single `return expr;` body with no prefix bindings -> direct expression!
    if (prefix.length === 0 && fn.body.length === 1 && fn.body[0].kind === "return" && fn.body[0].value && !returnMode) {
      const nextExpanding = new Set(expanding);
      nextExpanding.add(fn.name);
      const cloned = cloneExpr(fn.body[0].value, env);
      const expanded = expandExpr(cloned, nextExpanding, prefix);
      if (prefix.length === 0) return { prefix: [], body: [], singleExpr: expanded };
      return { prefix, body: [], singleExpr: expanded };
    }

    const nextExpanding = new Set(expanding);
    nextExpanding.add(fn.name);
    const clonedBody = cloneStmts(fn.body, env, true);
    if (env.usedExitLabel && returnMode && returnMode.kind !== "return") {
      clonedBody.push({ kind: "label", id: freshId(), span: call.span, name: returnMode.exitLabel });
    }
    const expandedBody = expandStmtList(clonedBody, nextExpanding);
    return { prefix, body: expandedBody };
  };

  const expandExpr = (expr: AstExpr, expanding: Set<string>, outPrefix: AstStmt[]): AstExpr => {
    switch (expr.kind) {
      case "int-lit": case "var": case "post-deref":
        return expr;
      case "unary":
        return { ...expr, operand: expandExpr(expr.operand, expanding, outPrefix) };
      case "binary":
        return { ...expr, left: expandExpr(expr.left, expanding, outPrefix), right: expandExpr(expr.right, expanding, outPrefix) };
      case "ternary":
        return {
          ...expr,
          condition: expandExpr(expr.condition, expanding, outPrefix),
          thenExpr: expandExpr(expr.thenExpr, expanding, outPrefix),
          elseExpr: expandExpr(expr.elseExpr, expanding, outPrefix),
        };
      case "cast":
        return { ...expr, operand: expandExpr(expr.operand, expanding, outPrefix) };
      case "deref":
        return { ...expr, pointer: expandExpr(expr.pointer, expanding, outPrefix) };
      case "addr-of":
        return { ...expr, target: expandLValue(expr.target, expanding, outPrefix) };
      case "index":
        return { ...expr, base: expandExpr(expr.base, expanding, outPrefix), index: expandExpr(expr.index, expanding, outPrefix) };
      case "member":
        return { ...expr, base: expandExpr(expr.base, expanding, outPrefix) };
      case "assign-expr":
        return { ...expr, target: expandLValue(expr.target, expanding, outPrefix), value: expandExpr(expr.value, expanding, outPrefix) };
      case "compound-expr":
        return { ...expr, target: expandLValue(expr.target, expanding, outPrefix), value: expandExpr(expr.value, expanding, outPrefix) };
      case "update-expr":
        return { ...expr, target: expandLValue(expr.target, expanding, outPrefix) };
      case "call": {
        const expandedArgs = expr.args.map(a => expandExpr(a, expanding, outPrefix));
        const expandedCall: Extract<AstExpr, { kind: "call" }> = {
          ...expr,
          ...(expr.target ? { target: expandExpr(expr.target, expanding, outPrefix) } : {}),
          args: expandedArgs,
        };
        if (expandedCall.target) return expandedCall;
        const calleeUnit = parsedMap.get(expandedCall.callee);
        if (!calleeUnit) return expandedCall;

        // Try direct expression substitution first.
        if (calleeUnit.func.body.length === 1 && calleeUnit.func.body[0].kind === "return" && calleeUnit.func.body[0].value) {
          const res = prepareInlineCall(expandedCall, calleeUnit, expanding, undefined);
          if (res.singleExpr) {
            outPrefix.push(...res.prefix);
            return res.singleExpr;
          }
        }
        // Multi-statement value-returning inline call inside an expression: hoist result into a fresh local temp.
        const retType = calleeUnit.func.returnType;
        if (retType.kind === "void") {
          failV2({
            pass: "hir",
            code: "HIR_TYPE_ERROR",
            message: `void static inline '${expandedCall.callee}' cannot be used as a value`,
            span: expandedCall.span,
            nodeId: expandedCall.id,
          });
        }
        const tmpName = `__inl_ret_${++inlineCounter}`;
        const exitLabel = `__inl_exit_${inlineCounter}`;
        const targetLVal: AstLValue = { kind: "var", id: freshId(), span: expandedCall.span, name: tmpName };
        const res = prepareInlineCall(expandedCall, calleeUnit, expanding, { kind: "assign", target: targetLVal, exitLabel });
        outPrefix.push({ kind: "decl", id: freshId(), span: expandedCall.span, name: tmpName, type: retType });
        outPrefix.push(...res.prefix, ...res.body);
        return { kind: "var", id: freshId(), span: expandedCall.span, name: tmpName };
      }
    }
  };

  const expandLValue = (lv: AstLValue, expanding: Set<string>, outPrefix: AstStmt[]): AstLValue => {
    switch (lv.kind) {
      case "var": case "post-deref": return lv;
      case "deref": return { ...lv, pointer: expandExpr(lv.pointer, expanding, outPrefix) };
      case "index": return { ...lv, base: expandExpr(lv.base, expanding, outPrefix), index: expandExpr(lv.index, expanding, outPrefix) };
      case "member": return { ...lv, base: expandExpr(lv.base, expanding, outPrefix) };
    }
  };

  const expandStmt = (stmt: AstStmt, expanding: Set<string>): AstStmt[] => {
    const prefix: AstStmt[] = [];
    switch (stmt.kind) {
      case "block":
        return [{ ...stmt, body: expandStmtList(stmt.body, expanding) }];
      case "decl": {
        if (!stmt.init) return [stmt];
        const init = expandExpr(stmt.init, expanding, prefix);
        return [...prefix, { ...stmt, init }];
      }
      case "assign": {
        // Direct target-assign optimization for multi-statement inline call `x = foo(...)`
        if (stmt.value.kind === "call" && !stmt.value.target && parsedMap.has(stmt.value.callee)) {
          const calleeUnit = parsedMap.get(stmt.value.callee)!;
          if (!(calleeUnit.func.body.length === 1 && calleeUnit.func.body[0].kind === "return" && calleeUnit.func.body[0].value)) {
            const expandedArgs = stmt.value.args.map(a => expandExpr(a, expanding, prefix));
            const target = expandLValue(stmt.target, expanding, prefix);
            const exitLabel = `__inl_exit_${++inlineCounter}`;
            const res = prepareInlineCall(
              { ...stmt.value, args: expandedArgs },
              calleeUnit,
              expanding,
              { kind: "assign", target, exitLabel },
            );
            return [...prefix, ...res.prefix, ...res.body];
          }
        }
        const target = expandLValue(stmt.target, expanding, prefix);
        const value = expandExpr(stmt.value, expanding, prefix);
        return [...prefix, { ...stmt, target, value }];
      }
      case "compound": {
        const target = expandLValue(stmt.target, expanding, prefix);
        const value = expandExpr(stmt.value, expanding, prefix);
        return [...prefix, { ...stmt, target, value }];
      }
      case "update": {
        const target = expandLValue(stmt.target, expanding, prefix);
        return [...prefix, { ...stmt, target }];
      }
      case "expr-stmt": {
        if (stmt.expr.kind === "call" && !stmt.expr.target && parsedMap.has(stmt.expr.callee)) {
          const calleeUnit = parsedMap.get(stmt.expr.callee)!;
          const expandedArgs = stmt.expr.args.map(a => expandExpr(a, expanding, prefix));
          const exitLabel = `__inl_exit_${++inlineCounter}`;
          const res = prepareInlineCall(
            { ...stmt.expr, args: expandedArgs },
            calleeUnit,
            expanding,
            { kind: "void", exitLabel },
          );
          return [...prefix, ...res.prefix, ...res.body];
        }
        const expr = expandExpr(stmt.expr, expanding, prefix);
        return [...prefix, { ...stmt, expr }];
      }
      case "return": {
        if (!stmt.value) return [stmt];
        if (stmt.value.kind === "call" && !stmt.value.target && parsedMap.has(stmt.value.callee)) {
          const calleeUnit = parsedMap.get(stmt.value.callee)!;
          if (!(calleeUnit.func.body.length === 1 && calleeUnit.func.body[0].kind === "return" && calleeUnit.func.body[0].value) &&
              containsReturn(calleeUnit.func.body)) {
            const expandedArgs = stmt.value.args.map(a => expandExpr(a, expanding, prefix));
            const res = prepareInlineCall({ ...stmt.value, args: expandedArgs }, calleeUnit, expanding, { kind: "return" });
            return [...prefix, ...res.prefix, ...res.body];
          }
        }
        const value = expandExpr(stmt.value, expanding, prefix);
        return [...prefix, { ...stmt, value }];
      }
      case "if": {
        const condition = expandExpr(stmt.condition, expanding, prefix);
        return [...prefix, {
          ...stmt,
          condition,
          thenBody: expandStmtList(stmt.thenBody, expanding),
          ...(stmt.elseBody ? { elseBody: expandStmtList(stmt.elseBody, expanding) } : {}),
        }];
      }
      case "while": {
        const condition = expandExpr(stmt.condition, expanding, prefix);
        return [...prefix, { ...stmt, condition, body: expandStmtList(stmt.body, expanding) }];
      }
      case "do-while": {
        const condPrefix: AstStmt[] = [];
        const condition = expandExpr(stmt.condition, expanding, condPrefix);
        return [{ ...stmt, body: [...expandStmtList(stmt.body, expanding), ...condPrefix], condition }];
      }
      case "for": {
        const initStmts = stmt.init ? expandStmt(stmt.init, expanding) : [];
        const init = initStmts.length === 1 ? initStmts[0] : initStmts.length > 1
          ? ({ kind: "block", id: freshId(), span: stmt.span, body: initStmts } as AstStmt)
          : undefined;
        const condPrefix: AstStmt[] = [];
        const condition = stmt.condition ? expandExpr(stmt.condition, expanding, condPrefix) : undefined;
        const stepStmts = stmt.step ? expandStmt(stmt.step, expanding) : [];
        const step = stepStmts.length === 1 ? stepStmts[0] : stepStmts.length > 1
          ? ({ kind: "block", id: freshId(), span: stmt.span, body: stepStmts } as AstStmt)
          : undefined;
        return [...condPrefix, { ...stmt, init, condition, step, body: expandStmtList(stmt.body, expanding) }];
      }
      case "switch": {
        const value = expandExpr(stmt.value, expanding, prefix);
        const cases: AstSwitchCase[] = stmt.cases.map(c => ({ ...c, body: expandStmtList(c.body, expanding) }));
        return [...prefix, { ...stmt, value, cases }];
      }
      case "label": case "goto": case "break": case "continue":
        return [stmt];
    }
  };

  const expandStmtList = (stmts: readonly AstStmt[], expanding: Set<string>): AstStmt[] => {
    const out: AstStmt[] = [];
    for (const s of stmts) out.push(...expandStmt(s, expanding));
    return out;
  };

  const newFunc: AstFunction = {
    ...unit.func,
    body: expandStmtList(unit.func.body, new Set([unit.func.name])),
  };
  return { func: newFunc, hints: callerHints };
}
