// pretty-render.ts — Walk a CASM AST and produce C-like pseudocode.
//
// Mirrors codegen.ts but emits human-readable pseudocode instead of x86 asm.
// Keeps symbolic param/local names as-is (does NOT call subst()).

import type { ASTNode } from "./ast.ts";
import { childVal, childOpt, bodyNodes } from "./ast.ts";
import type { CompileCtx } from "./context.ts";
import { FuncContext } from "./context.ts";
import { parseEnum } from "../tags/enum.ts";
import { parseCodeRegion } from "../tags/code-region.ts";
import { asmToC, alignComment } from "./asm-to-c.ts";

// ── options ─────────────────────────────────────────────────────────────────

export interface PrettyOpts {
  asmComments: boolean;  // show original asm as trailing // comment
}

// ── handler type ────────────────────────────────────────────────────────────

type Recurse = (nodes: ASTNode[], indent: number) => string[];

type PrettyHandler = (
  children: ASTNode[],
  ctx: CompileCtx,
  indent: number,
  opts: PrettyOpts,
  recurse: Recurse,
) => string[];

// ── helpers ─────────────────────────────────────────────────────────────────

const pad = (n: number) => "  ".repeat(n);

function resolveAddrToName(ctx: CompileCtx, addrStr: string): string | null {
  const imgOff = parseInt(addrStr, 16);
  if (isNaN(imgOff)) return null;
  for (const [name, off] of ctx.funcIndex) {
    if (off === imgOff) return name;
  }
  return null;
}

// ── tag handler registry ────────────────────────────────────────────────────

const prettyHandlers = new Map<string, PrettyHandler>();

prettyHandlers.set("enum", (children, _ctx, indent) => {
  const def = parseEnum(children);
  return [
    ...(def.note ? [`${pad(indent)}// ${def.note}`] : []),
    `${pad(indent)}enum ${def.name} {`,
    ...def.values.map(v => `${pad(indent + 1)}${v.name} = ${v.value},`),
    `${pad(indent)}};`,
  ];
});

// An inline C fragment is already source code. Do not re-decompile it as
// instructions, and keep its own lexical block and indentation.
prettyHandlers.set("c", (children, _ctx, indent) => {
  const lines = children.map(node => node.kind === "line" ? node.text : `/* unexpected <${node.name}> */`);
  const nonblank = lines.filter(line => line.trim());
  const leading = nonblank.length ? Math.min(...nonblank.map(line => line.match(/^\s*/)![0].length)) : 0;
  return [`${pad(indent)}{ // inline C`,
    ...lines.map(line => line.trim() ? `${pad(indent + 1)}${line.slice(leading)}` : ""),
    `${pad(indent)}}`];
});

prettyHandlers.set("code-region", (children, _ctx, indent, _opts, recurse) => {
  const region = parseCodeRegion(children);
  const body = bodyNodes(children, "name", "addr", "size", "seg", "frame", "ds-contract", "scratch-regs", "flags-contract", "df-contract", "memory-contract", "reg-bindings", "wide-reg-bindings");
  return [
    `${pad(indent)}// code region ${region.name} @ 0x${region.imageOffset.toString(16)}, ${region.byteSize} bytes (no function entry, DS ${region.dsContract}, scratch ${region.scratchRegs.join(", ") || "none"}, flags ${region.flagsContract}, memory ${region.memoryContract}${region.dfContract!=="preserve"?", DF "+region.dfContract:""})`,
    ...region.regBindings.map(binding => `${pad(indent)}// register binding ${binding.type}_t ${binding.name}=${binding.register}:${binding.mode}`),
    ...region.wideBindings.map(binding => `${pad(indent)}// wide register binding ${binding.type}_t ${binding.name}=${binding.highRegister}:${binding.lowRegister}:${binding.mode}`),
    ...recurse(body, indent),
  ];
});

// The semantic wrapper owns an executable body. Render that body rather than
// hiding it behind the unknown-tag placeholder.
prettyHandlers.set("hl-op", (children, _ctx, indent, _opts, recurse) => {
  const body = bodyNodes(children, "name", "kind", "compat", "compiler", "memory-model", "calling", "locals",
    "side-effects", "original-intent", "source-shape", "lowering", "borland-constraints", "evidence", "uses",
    "bot-port", "byte-span", "stage", "relowers", "ai-phase", "borland-call", "borland-frame", "bot-directive",
    "data-flow", "game-op", "invariant", "lowering-rule", "memory-contract", "recovery-target", "state-machine",
    "unit-chain-op", "unit-lifecycle-op", "trade-economy-op", "combat-model");
  return [`${pad(indent)}// ${childOpt(children, "name") ?? "high-level operation"}`, ...recurse(body, indent)];
});

// ── <func> ──────────────────────────────────────────────────────────────────

prettyHandlers.set("func", (children, ctx, indent, opts, recurse) => {
  const name      = childVal(children, "name");
  const addrStr   = childOpt(children, "addr") ?? "?";
  const paramStr  = childOpt(children, "params") ?? "";
  const localStr  = childOpt(children, "locals") ?? "";
  const isNumericLocals = /^\d+$/.test(localStr.trim()) && localStr.trim() !== "";
  const params    = paramStr.split(",").map(s => s.trim()).filter(Boolean);
  const locals    = isNumericLocals
    ? [] : localStr.split(",").map(s => s.trim()).filter(Boolean);

  const returnsVar = childOpt(children, "returns") ?? "";
  const spillArgs = (childOpt(children, "spill-args") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  const framed = childOpt(children, "no-prologue") === undefined;
  const savedRegs = (childOpt(children, "save-regs") ?? "").split(",").map(r => r.trim()).filter(Boolean);
  const registerLocals = (childOpt(children, "reg-locals") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  const rawRegisterLocals = (childOpt(children, "raw-reg-locals") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  ctx.func = new FuncContext(name, params, locals,
    isNumericLocals ? parseInt(localStr.trim(), 10) : 0, returnsVar, framed, savedRegs, ctx.funcRegisterArgs.get(name) ?? [], spillArgs, registerLocals, ctx.funcReturnTypes.get(name), ctx.funcCallLayouts.get(name), ctx.funcFarPointerReturns.get(name), rawRegisterLocals, ctx.funcStructPairReturns.get(name), children.some(c => c.kind === "tag" && c.name === "c" && c.children.some(n => n.kind === "line" && n.fromCSurface)));

  // Collect notes and see-refs
  const notes: string[] = [];
  for (const c of children) {
    if (c.kind !== "tag") continue;
    if (c.name === "note") {
      const line = c.children.find(x => x.kind === "line");
      if (line?.kind === "line" && line.text.trim()) notes.push(line.text.trim());
    }
    if (c.name === "see") {
      let refName = childOpt(c.children, "name") ?? "";
      let refAddr = childOpt(c.children, "addr") ?? "";
      // Inline <see><name>X</name><addr>Y</addr></see> gets parsed as a
      // single line child — extract values from the raw text if needed.
      if (!refName || !refAddr) {
        const raw = c.children.find(x => x.kind === "line");
        if (raw?.kind === "line") {
          const nm = /<name>([^<]*)<\/name>/.exec(raw.text);
          const am = /<addr>([^<]*)<\/addr>/.exec(raw.text);
          if (nm) refName = nm[1];
          if (am) refAddr = am[1];
        }
      }
      if (refName || refAddr) notes.push(`see: ${refName} @ ${refAddr}`);
    }
  }

  const PARAM_TAGS = new Set([
    "name", "addr", "size", "params", "locals", "returns", "note",
    "see", "trail-nop", "no-epilogue", "no-save-si", "no-prologue", "seg", "overlay", "thunk", "reg-args", "save-regs", "spill-args", "reg-locals", "raw-reg-locals", "call-convention", "return-type", "return-abi", "frame-prologue",
  ]);
  const body = bodyNodes(children, ...PARAM_TAGS);

  const out: string[] = [""];
  for (const n of notes) out.push(`${pad(indent)}// ${n}`);
  const hasInlineReturn = (nodes: ASTNode[]): boolean => nodes.some(node => node.kind === "tag" &&
    (node.name === "c" ? node.children.some(child => child.kind === "line" && /^\s*return\s+[^;\s]/.test(child.text))
      : hasInlineReturn(node.children)));
  const returnsC = hasInlineReturn(body);
  const retSuffix = !returnsC && returnsVar ? ` -> ${returnsVar}` : "";
  const scalarReturn=ctx.func.returnType;
  const nearReturn=ctx.funcNearPointerReturns.get(name),nearStructReturn=ctx.funcNearStructPointerReturns.get(name);
  const retPrefix = ctx.func.structPairReturn ? `${ctx.func.structPairReturn.nativeType} ` : ctx.func.farPointerReturn ? `${ctx.func.farPointerReturn.nativeType} ` :
    nearReturn?`${nearReturn}_t *`:nearStructReturn?`struct ${nearStructReturn} *`:scalarReturn?`${scalarReturn==="void"?"void":scalarReturn+"_t"} `:returnsC ? "int16_t " : returnsVar ? "" : "void ";
  out.push(`${pad(indent)}${retPrefix}${name}(${params.join(", ")})${retSuffix} {  // @ ${addrStr}`);
  if (locals.length > 0) {
    out.push(`${pad(indent + 1)}local ${locals.join(", ")};`);
  } else if (isNumericLocals) {
    out.push(`${pad(indent + 1)}local [${localStr.trim()} bytes];`);
  }
  const registerDeclaration=(name:string):string=>{
    const scalar=ctx.func!.stackScalar(name),pointer=ctx.func!.nearPointer(name),record=ctx.func!.nearStructPointer(name);
    return record?`struct ${record.structName} *${name}`:pointer?`${pointer.type}_t *${name}`:`${scalar?.type??"int16"}_t ${name}`;
  };
  for (const [name, reg] of ctx.func.registerLocals) {
    out.push(`${pad(indent + 1)}register ${registerDeclaration(name)}; // ${reg.toUpperCase()}`);
  }
  for (const [name, reg] of ctx.func.rawRegisterLocals) {
    out.push(`${pad(indent + 1)}register ${registerDeclaration(name)}; // ${reg.toUpperCase()}, imported from raw prefix`);
  }
  out.push(...recurse(body, indent + 1));
  out.push(`${pad(indent)}}`);
  out.push("");

  ctx.func = null;
  return out;
});

// ── <func-stub> ─────────────────────────────────────────────────────────────

prettyHandlers.set("func-stub", (children, _ctx, indent) => {
  const name     = childVal(children, "name");
  const addr     = childVal(children, "addr");
  const paramStr = childOpt(children, "params") ?? "";
  const note     = childOpt(children, "note") ?? "";
  const out: string[] = [];
  if (note) out.push(`${pad(indent)}// ${note}`);
  const scalarReturn = _ctx.funcReturnTypes.get(name), nearReturn = _ctx.funcNearPointerReturns.get(name), structReturn = _ctx.funcNearStructPointerReturns.get(name);
  const returnType = _ctx.funcStructPairReturns.get(name)?.nativeType ?? _ctx.funcFarPointerReturns.get(name)?.nativeType ??
    (nearReturn ? `${nearReturn}_t *` : structReturn ? `struct ${structReturn} *` : scalarReturn ? scalarReturn === "void" ? "void" : `${scalarReturn}_t` : undefined);
  out.push(`${pad(indent)}extern ${returnType ? `${returnType} ` : ""}${name}(${paramStr});  // @ ${addr}`);
  return out;
});

// ── <call-named> ────────────────────────────────────────────────────────────

prettyHandlers.set("call-named", (children, _ctx, indent, opts, recurse) => {
  const funcName = childVal(children, "name");
  const dest     = childOpt(children, "dest");
  const argsRaw  = childOpt(children, "args");

  // Collect named args (non-reserved child tags)
  const RESERVED = new Set(["name", "dest", "sp-adj", "args"]);
  const namedArgs: string[] = [];
  for (const c of children) {
    if (c.kind === "tag" && !RESERVED.has(c.name)) {
      const line = c.children.find(x => x.kind === "line");
      namedArgs.push(line?.kind === "line" ? line.text.trim() : "");
    }
  }

  let argList: string;
  const out: string[] = [];

  if (namedArgs.length > 0) {
    argList = namedArgs.join(", ");
  } else if (argsRaw !== undefined) {
    argList = argsRaw;
  } else {
    // Block-push form: extract push operands, render non-push lines before the call
    const body = bodyNodes(children, "name", "dest", "sp-adj");
    const pushArgs: string[] = [];
    for (const n of body) {
      if (n.kind === "line") {
        const t = n.text.trim();
        const pm = /^push\s+(.+)$/i.exec(t);
        if (pm) {
          pushArgs.push(pm[1]);
        } else if (t && !t.startsWith(";")) {
          // Non-push asm line in block — render before the call
          out.push(...renderAsmLine(t, indent, opts));
        }
      } else {
        // Nested tag in block-push — render before the call
        out.push(...renderTagNode(n, _ctx, indent, opts, recurse));
      }
    }
    argList = pushArgs.join(", ");
  }

  const lhs = dest ? `${dest} = ` : "";
  out.push(`${pad(indent)}${lhs}${funcName}(${argList});`);
  return out;
});

// ── <call> ──────────────────────────────────────────────────────────────────

prettyHandlers.set("call", (children, ctx, indent, opts, recurse) => {
  const addr    = childVal(children, "addr");
  const dest    = childOpt(children, "dest");
  const argsRaw = childOpt(children, "args");

  let argList: string;
  const out: string[] = [];

  if (argsRaw !== undefined) {
    argList = argsRaw;
  } else {
    const body = bodyNodes(children, "addr", "dest", "sp-adj");
    const pushArgs: string[] = [];
    for (const n of body) {
      if (n.kind === "line") {
        const t = n.text.trim();
        const pm = /^push\s+(.+)$/i.exec(t);
        if (pm) pushArgs.push(pm[1]);
        else if (t && !t.startsWith(";")) out.push(...renderAsmLine(t, indent, opts));
      } else {
        out.push(...renderTagNode(n, ctx, indent, opts, recurse));
      }
    }
    argList = pushArgs.join(", ");
  }

  const funcName = resolveAddrToName(ctx, addr) ?? `sub_${addr}`;
  const lhs = dest ? `${dest} = ` : "";
  out.push(`${pad(indent)}${lhs}${funcName}(${argList});`);
  return out;
});

// ── <far-call> ──────────────────────────────────────────────────────────────

prettyHandlers.set("far-call", (children, _ctx, indent) => {
  const addr    = childVal(children, "addr");
  const dest    = childOpt(children, "dest");
  const argsRaw = childOpt(children, "args") ?? "";
  const lhs     = dest ? `${dest} = ` : "";
  const callTarget = `far_${addr.replace(/:/g, "_")}`;
  return [`${pad(indent)}${lhs}${callTarget}(${argsRaw});`];
});

// ── loop helpers ────────────────────────────────────────────────────────────

// Map jcc mnemonics to C-like condition strings (for the CONTINUATION case,
// i.e. the condition under which the loop keeps running).
const JCC_COND: Record<string, string> = {
  jge: ">=", jg: ">", jle: "<=", jl: "<",
  je: "==", jz: "==", jne: "!=", jnz: "!=",
  ja: ">u", jae: ">=u", jb: "<u", jbe: "<=u",
};

// Inverted: for <for> test, the jcc EXITS, so loop continues on the opposite.
const JCC_INVERT: Record<string, string> = {
  jge: "<", jg: "<=", jle: ">", jl: ">=",
  je: "!=", jz: "!=", jne: "==", jnz: "==",
  ja: "<=u", jae: "<u", jb: ">=u", jbe: ">u",
};

// Extract a bare jcc condition from cond children (single jcc line, no comparison).
function extractBareJcc(condChildren: ASTNode[]): string | null {
  const lines = condChildren.filter(n => n.kind === "line" && n.text.trim());
  if (lines.length !== 1) return null;
  const line = lines[0];
  if (line.kind !== "line") return null;
  const m = /^(j[a-z]+)\s*$/i.exec(line.text.trim());
  if (!m) return null;
  return JCC_COND[m[1].toLowerCase()] ?? null;
}

// ── <while> / <do-while> ────────────────────────────────────────────────────

function makeWhilePretty(doWhile: boolean): PrettyHandler {
  return (children, _ctx, indent, opts, recurse) => {
    const label = childVal(children, "label", "");
    const condNode = children.find(c => c.kind === "tag" && c.name === "cond");
    const condChildren = condNode?.kind === "tag" ? condNode.children : [];
    const bodyChildren = bodyNodes(children, "label", "cond", "no-nop");

    // Try to extract a simple condition for the header/footer
    const bareCond = extractBareJcc(condChildren);
    const labelComment = label ? `  // ${label}` : "";

    const out: string[] = [];
    if (doWhile) {
      out.push(`${pad(indent)}do {${labelComment}`);
    } else {
      const whileCond = bareCond ?? (label ? `/* ${label} */` : "...");
      out.push(`${pad(indent)}while (${whileCond}) {`);
    }
    out.push(...recurse(bodyChildren, indent + 1));
    if (!bareCond && condChildren.length) {
      out.push(`${pad(indent + 1)}// cond:`);
      out.push(...recurse(condChildren, indent + 1));
    }
    if (doWhile) {
      const doWhileCond = bareCond ?? (label ? `/* ${label} */` : "...");
      out.push(`${pad(indent)}} while (${doWhileCond});`);
    } else {
      out.push(`${pad(indent)}}`);
    }
    return out;
  };
}

prettyHandlers.set("while", makeWhilePretty(false));
prettyHandlers.set("do-while", makeWhilePretty(true));

// ── <for> ───────────────────────────────────────────────────────────────────

prettyHandlers.set("for", (children, _ctx, indent, opts, recurse) => {
  const label = childVal(children, "label", "");
  const suffix = label ? `_${label}` : "";

  const initNode = children.find(c => c.kind === "tag" && c.name === "init");
  const incNode  = children.find(c => c.kind === "tag" && c.name === "inc");
  const testNode = children.find(c => c.kind === "tag" && c.name === "test");
  const initChildren = initNode?.kind === "tag" ? initNode.children : [];
  const incChildren  = incNode?.kind  === "tag" ? incNode.children  : [];
  const testChildren = testNode?.kind === "tag" ? testNode.children : [];
  const bodyChildren = bodyNodes(children, "label", "init", "inc", "test");

  // Try to build C-like for header
  let initC = "...";
  let incC  = "...";
  let testC = "...";

  // Init: single asm line → asm-to-c
  const initLines = initChildren.filter(n => n.kind === "line" && n.text.trim());
  if (initLines.length === 1 && initLines[0].kind === "line") {
    const r = asmToC(initLines[0].text.trim());
    if (r.cLine) initC = r.cLine.replace(/;$/, "").replace(/^(word|byte)\s+/i, "").trim();
  }

  // Inc: single asm line → asm-to-c
  const incLines = incChildren.filter(n => n.kind === "line" && n.text.trim());
  if (incLines.length === 1 && incLines[0].kind === "line") {
    const r = asmToC(incLines[0].text.trim());
    if (r.cLine) incC = r.cLine.replace(/;$/, "").replace(/^(word|byte)\s+/i, "").trim();
  }

  // Test: try to extract from "cmp A, B; jcc EXIT"
  const testLines = testChildren.filter(n => n.kind === "line" && n.text.trim());
  if (testLines.length >= 2) {
    const cmpLine = testLines[0];
    const jccLine = testLines[testLines.length - 1];
    if (cmpLine.kind === "line" && jccLine.kind === "line") {
      const cm = /^cmp\s+(.+?),\s*(.+)$/i.exec(cmpLine.text.trim());
      const jm = /^(j[a-z]+)\s/i.exec(jccLine.text.trim());
      if (cm && jm) {
        const lhs = cm[1].replace(/^(word|byte)\s+/i, "").trim();
        const rhs = cm[2].replace(/^(byte|word)\s+/i, "").trim();
        const op  = JCC_INVERT[jm[1].toLowerCase()];
        if (op) testC = `${lhs} ${op} ${rhs}`;
      }
    }
  }

  const out: string[] = [];
  out.push(`${pad(indent)}for (${initC}; ${testC}; ${incC}) {`);

  // Render body, detecting "continue" jumps to .for[_label]_inc
  const incTarget = `.for${suffix}_inc`;
  const bodyLines = recurse(bodyChildren, indent + 1);
  for (const line of bodyLines) {
    // Detect "if (cond) goto .for_inc;" → "if (cond) continue;"
    const contMatch = line.match(
      new RegExp(`(\\s*)if \\(([^)]+)\\) goto \\${incTarget};(.*)`)
    );
    if (contMatch) {
      out.push(`${contMatch[1]}if (${contMatch[2]}) continue;${contMatch[3]}`);
    } else {
      out.push(line);
    }
  }

  out.push(`${pad(indent)}}`);
  return out;
});

// ── <if> ─────────────────────────────────────────────────────────────────────

prettyHandlers.set("if", (children, _ctx, indent, opts, recurse) => {
  const condNode = children.find(c => c.kind === "tag" && c.name === "cond");
  const condChildren = condNode?.kind === "tag" ? condNode.children : [];
  const bodyChildren = bodyNodes(children, "label", "cond");

  // Try to extract condition from "cmp A, B; jcc"
  const condLines = condChildren.filter(n => n.kind === "line" && n.text.trim());
  let condStr = "...";

  if (condLines.length >= 2) {
    // Multi-line: "cmp A, B; jcc EXIT" — invert jcc for C condition
    const cmpLine = condLines[0];
    const jccLine = condLines[condLines.length - 1];
    if (cmpLine.kind === "line" && jccLine.kind === "line") {
      const cm = /^cmp\s+(.+?),\s*(.+)$/i.exec(cmpLine.text.trim());
      const jm = /^(j[a-z]+)\s*/i.exec(jccLine.text.trim());
      if (cm && jm) {
        const lhs = cm[1].replace(/^(word|byte)\s+/i, "").trim();
        const rhs = cm[2].replace(/^(byte|word)\s+/i, "").trim();
        const op = JCC_INVERT[jm[1].toLowerCase()];
        if (op) condStr = `${lhs} ${op} ${rhs}`;
      }
    }
  } else if (condLines.length === 1 && condLines[0].kind === "line") {
    // Single bare jcc
    const m = /^(j[a-z]+)\s*$/i.exec(condLines[0].text.trim());
    if (m) {
      const cond = JCC_INVERT[m[1].toLowerCase()];
      if (cond) condStr = cond;
    }
  }

  const out: string[] = [];
  out.push(`${pad(indent)}if (${condStr}) {`);
  out.push(...recurse(bodyChildren, indent + 1));
  out.push(`${pad(indent)}}`);
  return out;
});

// ── <arr-read> ──────────────────────────────────────────────────────────────

prettyHandlers.set("arr-read", (children, _ctx, indent) => {
  const dest   = childOpt(children, "dest") ?? "al";
  const base   = childVal(children, "base");
  const stride = childVal(children, "stride");
  const index  = childVal(children, "index");
  const size   = childOpt(children, "size") ?? "byte";
  return [`${pad(indent)}${dest} = ${size} [${base} + ${index} * ${stride}];`];
});

// ── <arr-write> ─────────────────────────────────────────────────────────────

prettyHandlers.set("arr-write", (children, _ctx, indent) => {
  const src    = childOpt(children, "src") ?? "al";
  const base   = childVal(children, "base");
  const stride = childVal(children, "stride");
  const index  = childVal(children, "index");
  const size   = childOpt(children, "size") ?? "byte";
  return [`${pad(indent)}${size} [${base} + ${index} * ${stride}] = ${src};`];
});

// ── <zeroext> ───────────────────────────────────────────────────────────────

prettyHandlers.set("zeroext", (children, _ctx, indent) => {
  const reg = childVal(children, "reg", "ax").toLowerCase();
  const hi = reg[0] + "h";
  return [`${pad(indent)}${hi} = 0;  // zeroext ${reg}`];
});

// ── <clear> ─────────────────────────────────────────────────────────────────

prettyHandlers.set("clear", (children, _ctx, indent) => {
  const reg = childVal(children, "reg", "ax");
  return [`${pad(indent)}${reg} = 0;`];
});

// ── <signext> ───────────────────────────────────────────────────────────────

prettyHandlers.set("signext", (_children, _ctx, indent) => {
  return [`${pad(indent)}ax = (int16)al;  // cbw`];
});

// ── <signext-dword> ─────────────────────────────────────────────────────────

prettyHandlers.set("signext-dword", (_children, _ctx, indent) => {
  return [`${pad(indent)}dx:ax = (int32)ax;  // cwd`];
});

// ── <test-zero> ─────────────────────────────────────────────────────────────

prettyHandlers.set("test-zero", (children, _ctx, indent) => {
  const reg = childVal(children, "reg", "ax");
  return [`${pad(indent)}test(${reg});`];
});

// ── <mul-const> ─────────────────────────────────────────────────────────────

prettyHandlers.set("mul-const", (children, _ctx, indent) => {
  const reg = childVal(children, "reg", "bx");
  const by  = childVal(children, "by");
  return [`${pad(indent)}${reg} *= ${by};`];
});

// ── <clamp> ─────────────────────────────────────────────────────────────────

prettyHandlers.set("clamp", (children, _ctx, indent) => {
  const reg   = childVal(children, "reg", "ax");
  const op    = childVal(children, "op");
  const bound = childVal(children, "bound");
  // Invert the jump condition to express the clamp
  const condMap: Record<string, string> = {
    jle: ">", jge: "<", jl: ">=", jg: "<=",
  };
  const cond = condMap[op] ?? op;
  return [`${pad(indent)}if (${reg} ${cond} ${bound}) ${reg} = ${bound};  // clamp`];
});

// ── <return> ────────────────────────────────────────────────────────────────

prettyHandlers.set("return", (children, _ctx, indent) => {
  const line = children.find(x => x.kind === "line");
  const value = line?.kind === "line" ? line.text.trim() : "";
  if (value) {
    return [`${pad(indent)}return ${value};`];
  }
  return [`${pad(indent)}return;`];
});

// ── annotation tags ─────────────────────────────────────────────────────────

for (const name of ["note", "see", "param", "local-doc"]) {
  prettyHandlers.set(name, (children, _ctx, indent) => {
    const line = children.find(x => x.kind === "line");
    const text = line?.kind === "line" ? line.text.trim() : "";
    return text ? [`${pad(indent)}// ${name}: ${text}`] : [];
  });
}

// ── <struct> ────────────────────────────────────────────────────────────────

prettyHandlers.set("struct", (children, _ctx, indent) => {
  const name = childVal(children, "name");
  const size = childOpt(children, "size");
  const note = childOpt(children, "note");
  const out: string[] = [""];
  if (note) out.push(`${pad(indent)}// ${note}`);
  out.push(`${pad(indent)}struct ${name}` + (size ? ` /* ${size} bytes */` : "") + ` {`);
  for (const c of children) {
    if (c.kind === "tag" && c.name === "field") {
      const fn    = childVal(c.children, "name");
      const ft    = childOpt(c.children, "type") ?? "bytes";
      const fo    = childOpt(c.children, "offset");
      const fnote = childOpt(c.children, "note") ?? "";
      const offStr = fo ? ` /* +${fo} */` : "";
      out.push(`${pad(indent + 1)}${ft} ${fn};${offStr}${fnote ? "  // " + fnote : ""}`);
    }
  }
  out.push(`${pad(indent)}};`);
  out.push("");
  return out;
});

prettyHandlers.set("field", () => []);

// ── <mem> ───────────────────────────────────────────────────────────────────

prettyHandlers.set("mem", (children, _ctx, indent) => {
  const name      = childVal(children, "name");
  const addr      = childOpt(children, "addr");
  const savOffset = childOpt(children, "sav-offset");
  const type      = childOpt(children, "type") ?? "";
  const note      = childOpt(children, "note") ?? "";
  const loc       = addr ? `@ 0x${addr}` : savOffset ? `sav +${savOffset}` : "";
  return [`${pad(indent)}${type || "var"} ${name};  // ${loc}${note ? " — " + note : ""}`];
});

// ── render helpers ──────────────────────────────────────────────────────────

function renderAsmLine(text: string, indent: number, opts: PrettyOpts): string[] {
  const result = asmToC(text);
  if (!result.cLine) return [];
  if (opts.asmComments && result.asmComment) {
    return [alignComment(`${pad(indent)}${result.cLine}`, result.asmComment)];
  }
  return [`${pad(indent)}${result.cLine}`];
}

function renderTagNode(
  node: ASTNode,
  ctx: CompileCtx,
  indent: number,
  opts: PrettyOpts,
  recurse: Recurse,
): string[] {
  if (node.kind !== "tag") return [];
  const handler = prettyHandlers.get(node.name);
  if (handler) return handler(node.children, ctx, indent, opts, recurse);
  return [`${pad(indent)}/* <${node.name}> ... </${node.name}> */`];
}

// ── main entry point ────────────────────────────────────────────────────────

export function prettyPrintNodes(
  nodes: ASTNode[],
  ctx: CompileCtx,
  opts: PrettyOpts,
  indent = 0,
): string[] {
  const out: string[] = [];

  const recurse: Recurse = (nodes, ind) =>
    prettyPrintNodes(nodes, ctx, opts, ind);

  for (let i = 0; i < nodes.length; i++) {
    const node = nodes[i];

    if (node.kind === "line") {
      const raw = node.text.trim();

      // Blank line
      if (!raw) { out.push(""); continue; }

      // Comment
      if (raw.startsWith(";")) {
        out.push(`${pad(indent)}// ${raw.slice(1).trimStart()}`);
        continue;
      }

      // Suppress "pop si" when the next meaningful node is a <return> tag
      if (/^pop\s+si$/i.test(raw)) {
        const next = nodes.slice(i + 1).find(
          n => !(n.kind === "line" && !n.text.trim()),
        );
        if (next?.kind === "tag" && next.name === "return") continue;
      }

      // Raw asm line
      out.push(...renderAsmLine(raw, indent, opts));
      continue;
    }

    // Tag node
    out.push(...renderTagNode(node, ctx, indent, opts, recurse));
  }

  return out;
}
