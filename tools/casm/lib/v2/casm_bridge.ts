// Bridge between CASM's <func>/<c> environment (CompileCtx) and the CASM v2 compiler.
//
// Complete C bodies always use this bridge, with or without a backend marker.

import type { CompileCtx, FuncContext } from "../context.ts";
import type { FarPointerTarget } from "../c-far-pointer.ts";
import type { WholeBodyOptions } from "./hir.ts";
import { assemble } from "../assemble.ts";
import { compileV2 } from "./driver.ts";
import { relaxLinkedMir, formatMirInst } from "./emit.ts";
import { verifyMir } from "./verify.ts";
import { parseV2Function, parseFunctionPointerType } from "./frontend.ts";
import { lowerCrtStringOp, recognizeCrtStringOp, type CrtStringDomain } from "./crt_string_ops.ts";
import {
  INT8_TYPE, UINT8_TYPE, INT16_TYPE, UINT16_TYPE, INT32_TYPE, UINT32_TYPE, VOID_TYPE,
  makePtrType, makeStructType, typeWidthBytes,
  type AstExpr, type AstStmt, type MirInst,
  type V2ArrayDecl, type V2CompileOptions, type V2ExternFuncDecl,
  type V2GlobalDecl, type V2StructDecl, type V2StructFieldDecl, type V2Type,
} from "./ir.ts";

function mapMemType(ctx: CompileCtx, typeStr: string, addressSpace?: "far", fieldSize?: number): V2Type | undefined {
  const spelling = typeStr.trim().replace(/\s+/g, " ");
  const fnPointer = parseFunctionPointerType(spelling);
  if (fnPointer) return fnPointer;
  const pointer = /^(.+?)\s*(?:((?:__)?far)\s+)?\*$/.exec(spelling);
  if (pointer) {
    const rawPointee = pointer[1].trim();
    const constPointee = /^const\s+/.test(rawPointee) || /\s+const$/.test(rawPointee);
    const stripped = rawPointee.replace(/^const\s+/, "").replace(/\s+const$/, "").trim();
    const pointee = mapMemType(ctx, stripped);
    const prov = pointer[2] ? "far" : (addressSpace ?? "ds");
    return pointee && makePtrType(pointee, constPointee, prov);
  }
  const base = spelling.replace(/^const\s+/, "").replace(/\s+const$/, "").trim();
  switch (base) {
    case "int8": case "int8_t": case "char": case "signed char": return INT8_TYPE;
    case "uint8": case "uint8_t": case "byte": case "unsigned char": return UINT8_TYPE;
    case "int16": case "int16_t": case "word":
    case "short": case "short int": case "signed short": case "signed short int":
    case "int": case "signed": case "signed int": return INT16_TYPE;
    case "uint16": case "uint16_t":
    case "unsigned short": case "unsigned short int":
    case "unsigned int": case "unsigned": return UINT16_TYPE;
    case "int32": case "int32_t": case "dword":
    case "long": case "long int": case "signed long": case "signed long int": return INT32_TYPE;
    case "uint32": case "uint32_t":
    case "unsigned long": case "unsigned long int": return UINT32_TYPE;
    case "void": return VOID_TYPE;
  }
  const structName = base.replace(/^struct\s+/, "");
  if (ctx.structIndex.has(structName)) return makeStructType(structName);
  // Preserve the legacy width fallback for untyped/opaque struct fields.
  if (fieldSize === 1) return UINT8_TYPE;
  if (fieldSize === 2) return INT16_TYPE;
  if (fieldSize === 4) return INT32_TYPE;
  return undefined;
}

function decodeArray(ctx: CompileCtx, spelling: string): Pick<V2ArrayDecl, "elemType" | "elemStride" | "count"> | undefined {
  const match = /^(.+?)\s*\[(\d*)\]$/.exec(spelling.trim());
  if (!match) return undefined;
  const elemType = mapMemType(ctx, match[1]);
  if (!elemType) return undefined;
  const elemStride = elemType.kind === "struct" ? ctx.structIndex.get(elemType.name)!.size : typeWidthBytes(elemType);
  if (elemStride <= 0) return undefined;
  return { elemType, elemStride, ...(match[2] !== "" ? { count: Number(match[2]) } : {}) };
}

function formatCType(type: V2Type): string {
  switch (type.kind) {
    case "void": return "void";
    case "struct": return `struct ${type.name}`;
    case "ptr": return `${formatCType(type.pointee)} ${type.provenance === "far" ? "far " : ""}*`;
    case "int":
      switch (type.intType) {
        case "signed-char": return "int8_t";
        case "unsigned-char": return "uint8_t";
        case "short": case "int": return "int16_t";
        case "unsigned-short": case "unsigned-int": return "uint16_t";
        case "long": return "int32_t";
        case "unsigned-long": return "uint32_t";
      }
  }
}

function formatCDeclaration(type: V2Type, name: string): string {
  if (type.kind === "ptr" && type.signature) {
    const qual = `${type.provenance === "far" ? "far " : ""}${type.signature.calleeCleanup ? "pascal " : ""}`;
    return `${formatCType(type.signature.returnType)} (${qual}*${name})(${type.signature.params.map(formatCType).join(", ") || "void"})`;
  }
  return `${formatCType(type)} ${name}`;
}

function scalarType(ctx: CompileCtx, typeStr: string): V2Type {
  return mapMemType(ctx, typeStr) ?? INT16_TYPE;
}

function farPointerType(ctx: CompileCtx, target: FarPointerTarget): V2Type {
  const pointee = target.kind === "struct" ? makeStructType(target.structName) : scalarType(ctx, target.type);
  return makePtrType(pointee, false, "far");
}

// The lack of a declaration is distinct from an explicit void return.
export function declaredReturnType(ctx: CompileCtx, name: string, fn?: FuncContext): V2Type | undefined {
  const far = fn?.farPointerReturn ?? ctx.funcFarPointerReturns.get(name);
  if (far) return farPointerType(ctx, far.target);
  const near = ctx.funcNearPointerReturns.get(name);
  if (near) return makePtrType(scalarType(ctx, near));
  const nearStruct = ctx.funcNearStructPointerReturns.get(name);
  if (nearStruct) return makePtrType(makeStructType(nearStruct));
  const scalar = fn?.returnType ?? ctx.funcReturnTypes.get(name);
  if (scalar) return scalarType(ctx, scalar);
  // A struct pair is returned as two raw words in DX:AX, not a hidden
  // structure-result pointer. Neither field defines the pair's signedness.
  if (fn?.structPairReturn || ctx.funcStructPairReturns.has(name)) return UINT32_TYPE;
  return undefined;
}

export function declaredParamType(ctx: CompileCtx, name: string, index: number): V2Type | undefined {
  const callback = ctx.funcParamFunctionPointers.get(name)?.[index];
  if (callback) return callback;
  const far = ctx.funcParamFarPointers.get(name)?.[index];
  if (far) return farPointerType(ctx, far.target);
  const near = ctx.funcParamNearPointerTypes.get(name)?.[index];
  if (near) return makePtrType(scalarType(ctx, near));
  const nearStruct = ctx.funcParamStructTypes.get(name)?.[index];
  if (nearStruct) return makePtrType(makeStructType(nearStruct));
  const scalar = ctx.funcParamTypes.get(name)?.[index];
  return scalar ? scalarType(ctx, scalar) : undefined;
}

function frameVariableType(ctx: CompileCtx, fn: FuncContext, name: string): V2Type | undefined {
  const callback = fn.functionPointers.get(name);
  if (callback) return callback;
  const far = fn.farPointer(name);
  if (far) return farPointerType(ctx, far.target);
  const near = fn.nearPointer(name);
  if (near) return makePtrType(scalarType(ctx, near.type));
  const nearStruct = fn.nearStructPointer(name);
  if (nearStruct) return makePtrType(makeStructType(nearStruct.structName));
  const typed = fn.wideParameter(name) ?? fn.wideLocal(name) ?? fn.stackScalar(name);
  return typed && scalarType(ctx, typed.type);
}

function resolveCurrentCodeSegment(ctx: CompileCtx): number | undefined {
  const fn = ctx.func!;
  let curSeg = ctx.currentCodeSegment();
  const curAddr = ctx.funcIndex.get(fn.name);
  if (curSeg === undefined && curAddr !== undefined) {
    // Explicit segment annotations are sparse. Prefer the closest preceding
    // annotated function whose segment still covers this image address.
    let nearest = -1;
    let fallbackBase = -1;
    let fallbackSeg: number | undefined;
    for (const [name, seg] of ctx.segIndex) {
      const base = seg * 16;
      if (curAddr < base || curAddr >= base + 0x10000) continue;
      const addr = ctx.funcIndex.get(name);
      if (addr !== undefined && addr <= curAddr && addr > nearest) {
        nearest = addr;
        curSeg = seg;
      }
      if (base > fallbackBase) {
        fallbackBase = base;
        fallbackSeg = seg;
      }
    }
    curSeg ??= fallbackSeg;
  }
  return curSeg;
}

function buildOptionsFromCtx(ctx: CompileCtx, file: string): V2CompileOptions {
  const fn = ctx.func!;
  const structs: V2StructDecl[] = [];
  const arrays: V2ArrayDecl[] = [];
  const globals: V2GlobalDecl[] = [];
  const externs: V2ExternFuncDecl[] = [];
  const seenNames = new Set<string>();

  for (const [name, s] of ctx.structIndex) {
    const fields: V2StructFieldDecl[] = [];
    for (const [fname, f] of s.fields) {
      const offset = parseInt(f.offset, 16);
      if (!Number.isInteger(offset)) continue;
      const array = decodeArray(ctx, f.type);
      if (array) {
        fields.push({ name: fname, offset, type: array.elemType, arrayCount: array.count, elemStride: array.elemStride });
      } else if (!f.type.includes("[")) {
        const ftype = mapMemType(ctx, f.type, undefined, f.fieldSize);
        if (ftype) fields.push({ name: fname, offset, type: ftype });
      }
    }
    structs.push({ name, size: s.size, fields });
    if (s.base !== undefined && Number.isInteger(s.base) && !seenNames.has(name)) {
      arrays.push({ name, address: s.base, elemType: makeStructType(name), elemStride: s.size });
      seenNames.add(name);
    }
  }

  for (const [name, entry] of ctx.memIndex) {
    if (seenNames.has(name) || entry.addr === undefined) continue;
    const array = decodeArray(ctx, entry.type);
    if (array) {
      arrays.push({ name, address: entry.addr, ...array });
      seenNames.add(name);
      continue;
    }
    // A far pointer is itself stored in DS as an offset/segment pair.
    const gtype = mapMemType(ctx, entry.type, entry.addressSpace);
    if (gtype && gtype.kind !== "void") {
      globals.push({ name, address: entry.addr, type: gtype });
      seenNames.add(name);
    }
  }

  const curSeg = resolveCurrentCodeSegment(ctx);
  const externNames = new Set<string>([...ctx.funcIndex.keys(), ...ctx.farIndex.keys()]);
  for (const callee of externNames) {
    if (callee === fn.name || ctx.inlineFuncs.has(callee)) continue;
    const layout = ctx.funcCallLayouts.get(callee);
    const regs = layout?.registers ?? ctx.funcRegisterArgs.get(callee) ?? [];
    const arity = ctx.funcParamCounts.get(callee) ??
      (layout ? layout.stackParamCount + regs.length : regs.length);
    const params = Array.from({ length: arity }, (_, i) => ({
      name: `arg${i}`,
      type: declaredParamType(ctx, callee, i) ?? INT16_TYPE,
    }));
    const returnType = declaredReturnType(ctx, callee) ?? INT16_TYPE;
    const convention = layout?.convention ?? "far-caller";
    // Legacy all-register declarations do not necessarily have an explicit layout.
    const regArgs = regs as ("ax" | "dx" | "bx" | "cx")[];

    let farTarget: { seg: number; off: number } | undefined;
    let sameSegmentFar = false;
    let asmTarget = callee;

    const localModuleTarget = ctx.moduleRelative && ctx.funcIndex.has(callee) && curSeg !== undefined && ctx.segIndex.get(callee) === curSeg;
    const farStr = localModuleTarget ? undefined : ctx.farIndex.get(callee);
    if (farStr) {
      const [segHex, offHex] = farStr.split(":");
      const seg = Number.parseInt(segHex, 16), off = Number.parseInt(offHex, 16);
      // A fixed overlay address is a far target, never a same-segment
      // substitute even when its segment happens to match the caller.
      if (convention.startsWith("near") || ![seg, off].every(n => Number.isInteger(n) && n >= 0 && n <= 0xffff)) continue;
      farTarget = { seg, off };
    } else {
      const off = ctx.funcIndex.get(callee);
      const seg = ctx.segIndex.get(callee);
      if (off !== undefined) {
        if (ctx.moduleRelative && (curSeg === undefined || seg === undefined)) continue;
        if (seg !== undefined && curSeg !== undefined && seg !== curSeg) {
          const segOff = off - seg * 16;
          if (convention.startsWith("near") || segOff < 0 || segOff > 0xffff) continue;
          farTarget = { seg, off: segOff };
        } else if (convention.startsWith("far")) {
          sameSegmentFar = true;
          asmTarget = `0x${off.toString(16).toUpperCase()}`;
          const targetSeg = seg ?? curSeg;
          if (targetSeg !== undefined && !ctx.moduleRelative) {
            const segOff = off - targetSeg * 16;
            if (segOff >= 0 && segOff <= 0xffff) farTarget = { seg: targetSeg, off: segOff };
          }
        } else {
          asmTarget = `0x${off.toString(16).toUpperCase()}`;
        }
      }
    }

    externs.push({
      name: callee,
      returnType,
      params,
      convention,
      regArgs,
      asmTarget,
      ...(!ctx.funcParamCounts.has(callee) && !layout ? { unprototyped: true } : {}),
      ...(farTarget ? { farTarget } : {}),
      ...(sameSegmentFar ? { sameSegmentFar: true } : {}),
    });
  }

  const pinnedLocals = new Map<string, { bpOffset: number; width: 1 | 2; bytes?: number }>();
  for (const name of fn.locals) {
    const array = fn.stackArray(name);
    if (array) {
      pinnedLocals.set(name, { bpOffset: array.bpOffset, width: 2, bytes: array.count * array.elementSize });
      continue;
    }
    const wide = fn.wideLocal(name);
    const far = fn.farPointerLocals().find(local => local.name === name);
    const wideOffset = wide?.bpOffset ?? (far?.storage === "local" ? far.bpOffset : undefined);
    if (wideOffset !== undefined) {
      pinnedLocals.set(name, { bpOffset: wideOffset, width: 2, bytes: 4 });
      continue;
    }
    if (far?.storage === "split-local") {
      pinnedLocals.set(name, { bpOffset: far.segmentWord, width: 2, bytes: 2 });
      continue;
    }
    const scalar = fn.stackScalar(name);
    // FuncContext has no stackOffset accessor in this revision. resolve()
    // exposes the authoritative BP operand for untyped words and near pointers.
    const operand = /^\s*(byte|word) \[bp-0x([0-9a-f]+)\]$/i.exec(fn.resolve(name));
    const bpOffset = scalar?.bpOffset ?? (operand ? -parseInt(operand[2], 16) : undefined);
    if (bpOffset !== undefined)
      pinnedLocals.set(name, { bpOffset, width: scalar?.elementSize ?? 2 });
  }
  for (const spill of fn.spilledArgs) {
    pinnedLocals.set(spill.name, { bpOffset: spill.bpOffset, width: 2, bytes: 2 });
  }
  // An explicitly declared C cache local can bind to the existing observed
  // frame slot without allocating a second slot.
  for (const cache of fn.indexCacheSlots())
    pinnedLocals.set(cache.name, { bpOffset: cache.bpOffset, width: 2, bytes: 2 });

  return {
    fileName: file,
    externalFrame: { localBytes: fn.localBytes() + fn.spilledArgs.length * 2, pinnedLocals },
    convention: fn.callLayout.convention,
    regArgs: fn.callLayout.registers as ("ax" | "dx" | "bx" | "cx")[],
    structs,
    arrays,
    globals,
    enums: ctx.enumConstants,
    externs,
    inlineFuncs: [...ctx.inlineFuncs.values()],
    skipAssemble: true,
    defaultRegDir: "r",
    compactWideZero: ctx.moduleRelative || fn.compactV2,
    reuseFarBase: ctx.moduleRelative || fn.compactV2,
    compactWordArgs: ctx.moduleRelative || fn.compactV2,
  };
}

// Inspect exactly the declarations accepted by the v2 frontend. In particular,
// comments, casts, and similarly named identifiers are not declarations, and
// nested blocks/for initializers must count just like top-level declarations.
function inspectBody(stmts: readonly AstStmt[], declared: Set<string>): boolean {
  let hasValueReturn = false;
  for (const stmt of stmts) {
    switch (stmt.kind) {
      case "decl": declared.add(stmt.name); break;
      case "return": hasValueReturn = stmt.value !== undefined || hasValueReturn; break;
      case "block": case "while": case "do-while":
        hasValueReturn = inspectBody(stmt.body, declared) || hasValueReturn;
        break;
      case "for":
        if (stmt.init) hasValueReturn = inspectBody([stmt.init], declared) || hasValueReturn;
        hasValueReturn = inspectBody(stmt.body, declared) || hasValueReturn;
        break;
      case "if":
        hasValueReturn = inspectBody(stmt.thenBody, declared) || hasValueReturn;
        if (stmt.elseBody) hasValueReturn = inspectBody(stmt.elseBody, declared) || hasValueReturn;
        break;
      case "switch":
        for (const c of stmt.cases) hasValueReturn = inspectBody(c.body, declared) || hasValueReturn;
        break;
    }
  }
  return hasValueReturn;
}

function synthesizeFunctionSource(rawBody: string, ctx: CompileCtx, file: string, fromCSurface = false): string {
  const fn = ctx.func!;
  let body = rawBody.replace(/^\s*\/\*\s*@casm-backend\s+v2\s*\*\//, (m) =>
    "\n".repeat((m.match(/\n/g) ?? []).length),
  );
  const trimmed = body.replace(/^\s*(?:\/\*[\s\S]*?\*\/\s*|\/\/[^\n]*\n\s*)*/, "");
  const looksLikeFullFunc = /^(?:const\s+)?(?:void|u?int(?:8|16|32)_t|struct\s+\w+|(?:signed|unsigned)(?:\s+(?:char|short|int|long))?|char|short|int|long)\b\s*(?:far\s*|__far\s*)?\*?\s*[A-Za-z_]\w*\s*\(/.test(trimmed);
  if (looksLikeFullFunc) return body;

  const functionHints = new Map<string, string>();
  // Only function-exclusive keys move to the synthetic declaration. Leave
  // statement/expression hints in place and let the frontend validate them.
  body = body.replace(/^(\s*)\/\*\s*@casm\s+([\s\S]*?)\*\//, (comment, space: string, payload: string) => {
    const rest: string[] = [];
    for (const item of payload.trim().split(/\s+/)) {
      const key = item.split("=", 1)[0];
      if (!/^(frame|save|ret)=.+$/.test(item)) rest.push(item);
      else {
        if (functionHints.has(key)) throw new Error(`${file}: duplicate @casm hint '${key}'`);
        functionHints.set(key, item);
      }
    }
    if (!functionHints.size) return comment;
    return space + (rest.length ? `/* @casm ${rest.join(" ")} */` : "");
  });

  const spilledParamNames = new Set(fn.spilledArgs.map(s => s.name));
  const paramTypes = fn.params.map((name, index) =>
    frameVariableType(ctx, fn, name) ?? declaredParamType(ctx, fn.name, index));
  const declarations = (withSpillHints = false) => fn.params.length === 0 ? "void" : fn.params.map((name, index) =>
    `${withSpillHints && spilledParamNames.has(name) ? "/* @casm loc=stack */ " : ""}${formatCDeclaration(paramTypes[index] ?? INT16_TYPE,name)}`).join(", ");

  // Parse only for syntax: dereferences are AST nodes, so multiplication,
  // pointer declarators, comments and similarly named identifiers cannot
  // accidentally turn an untyped parameter into a pointer.
  const parsed = parseV2Function(`void ${fn.name}(${declarations()}) {\n${body}\n}\n`, file);
  const dereferenced = new Set<string>();
  function findDereferences(node: unknown): void {
    if (node === null || typeof node !== "object") return;
    const value = node as Partial<AstExpr>;
    if (value.kind === "deref" && value.pointer?.kind === "var")
      dereferenced.add(value.pointer.name);
    if (value.kind === "post-deref" && value.pointerName)
      dereferenced.add(value.pointerName);
    for (const child of Object.values(node)) findDereferences(child);
  }
  findDereferences(parsed.func.body);
  fn.params.forEach((name, index) => {
    if (!paramTypes[index] && dereferenced.has(name)) paramTypes[index] = makePtrType(INT16_TYPE);
  });
  const paramDecls = declarations(true);
  const declared = new Set(fn.params);
  const hasValueReturn = inspectBody(parsed.func.body, declared);
  const retType = formatCType(declaredReturnType(ctx, fn.name, fn) ?? (fn.returns || hasValueReturn ? INT16_TYPE : VOID_TYPE));
  const localDecls: string[] = [];
  if (!fromCSurface) {
    for (const name of [...fn.locals, ...fn.registerLocals.keys(), ...fn.rawRegisterLocals.keys()]) {
      // Legacy anonymous hex frame slots are not C identifiers.
      if (declared.has(name) || !/^[A-Za-z_]\w*$/.test(name)) continue;
      declared.add(name);
      const array = fn.stackArray(name);
      const far = fn.farPointerLocals().find(local => local.name === name);
      const type = array ? scalarType(ctx, array.type) : frameVariableType(ctx, fn, name) ?? INT16_TYPE;
      const register = fn.registerLocals.get(name) ?? fn.rawRegisterLocals.get(name);
      const location = register ? `/* @casm loc=${register} */ `
        : array ? ""
        : far?.storage === "split-local" ? `/* @casm wide=stack:${far.offsetRegister} */ `
        : typeWidthBytes(type) === 4 ? "/* @casm wide=stack */ " : "/* @casm loc=stack */ ";
      localDecls.push(`  ${location}${formatCDeclaration(type,name)}${array ? `[${array.count}]` : ""};\n`);
    }
  } else {
    // Pure C-surface `@casm-func` definitions must declare every local used in
    // their C body explicitly as valid C89 — never rely on comment-only locals.
    const usedVars = new Set<string>();
    const collectVars = (node: unknown): void => {
      if (node === null || typeof node !== "object") return;
      const value = node as Record<string, unknown>;
      if (value.kind === "var" && typeof value.name === "string") usedVars.add(value.name);
      if (value.kind === "post-deref" && typeof value.pointerName === "string") usedVars.add(value.pointerName);
      if (value.kind === "assign" && value.target && typeof value.target === "object") {
        const t = value.target as Record<string, unknown>;
        if (t.kind === "var" && typeof t.name === "string") usedVars.add(t.name);
      }
      for (const child of Object.values(value)) collectVars(child);
    };
    collectVars(parsed.func.body);
    for (const name of [...fn.locals, ...fn.registerLocals.keys(), ...fn.rawRegisterLocals.keys()]) {
      if (declared.has(name) || !/^[A-Za-z_]\w*$/.test(name)) continue;
      if (usedVars.has(name)) {
        throw new Error(`${file}: @casm-func '${fn.name}' uses local '${name}' without a C declaration in the function body`);
      }
    }
  }

  if (!fn.framed && !functionHints.has("frame")) functionHints.set("frame", "frame=none");
  else if (fn.framed && !functionHints.has("ret")) functionHints.set("ret", "ret=leave");
  if (fn.savedRegs.length > 0 && !functionHints.has("save"))
    functionHints.set("save", `save=${fn.savedRegs.join(",")}`);
  const leadingHints = [...functionHints.values()];
  const hintLine = leadingHints.length ? `/* @casm ${leadingHints.join(" ")} */ ` : "";
  return `${hintLine}${retType} ${fn.name}(${paramDecls}) {\n${localDecls.join("")}${body}\n}\n`;
}

// Only a sole literal address return has the loader's relocation semantics.
// The legacy artifact describes the immediate pair relative to the C fragment,
// not relative to the function (the outer <func> owns any frame prologue).
function relocatedAddressReturn(
  body: readonly AstStmt[],
  returnType: V2Type,
  emitted: readonly { inst: MirInst; lineIndex: number }[],
  lines: readonly string[],
  file: string,
  legacy: boolean,
): { fragmentOffset: number; linkSegment: number; offset: number;
     order: "segment-first" | "offset-first"; byteLength: 6; segmentImmediateOffset: number } | undefined {
  const ret = body[0];
  // Legacy bodies retain their contiguous DX:AX return artifact. Modern
  // expressions use the actual selected segment-immediate instruction.
  const containsAddress = (node: unknown): boolean => {
    if (!node || typeof node !== "object") return false;
    const record = node as Record<string, unknown>;
    return (record.kind === "call" && record.callee === "dos_relocated_address") ||
      Object.values(record).some(containsAddress);
  };
  if (!containsAddress(body)) return undefined;
  if (body.length !== 1 || ret.kind !== "return" || ret.value?.kind !== "call" ||
      ret.value.callee !== "dos_relocated_address" || ret.value.args.length !== 2 ||
      returnType.kind !== "int" || returnType.intType !== "unsigned-long") {
    if (!legacy) return undefined;
    throw new Error(`${file}: dos_relocated_address requires a sole complete uint32_t return body`);
  }

  const word = (expr: AstExpr): number | undefined => {
    if (expr.kind === "int-lit" && Number.isInteger(expr.value) && expr.value >= 0 && expr.value <= 0xffff)
      return expr.value;
    // Also accept the legacy explicitly unsigned word literal spelling.
    if (expr.kind === "cast" && expr.targetType.kind === "int" &&
        (expr.targetType.intType === "unsigned-int" || expr.targetType.intType === "unsigned-short")) {
      const operand = expr.operand;
      const n = operand.kind === "int-lit" ? operand.value
        : operand.kind === "unary" && operand.op === "-" && operand.operand.kind === "int-lit"
          ? -operand.operand.value : NaN;
      if (Number.isInteger(n) && n >= -32768 && n <= 0xffff) return n & 0xffff;
    }
    return undefined;
  };
  const linkSegment = word(ret.value.args[0]), offset = word(ret.value.args[1]);
  if (linkSegment === undefined || offset === undefined)
    throw new Error(`${file}: dos_relocated_address requires literal unsigned segment and offset words`);

  const matches = (inst: MirInst, reg: "ax" | "dx", value: number): boolean => {
    const [dst, src] = inst.operands;
    return inst.op === "mov" && dst?.kind === "reg16" && dst.reg === reg &&
      src?.kind === "imm" && (src.value & 0xffff) === value &&
      !inst.encoding?.forceModRm && !inst.encoding?.segOverride && !inst.encoding?.rep;
  };
  for (let i = 0; i + 1 < emitted.length; i++) {
    const first = emitted[i], second = emitted[i + 1];
    const segmentFirst = matches(first.inst, "dx", linkSegment) && matches(second.inst, "ax", offset);
    const offsetFirst = matches(first.inst, "ax", offset) && matches(second.inst, "dx", linkSegment);
    if (!segmentFirst && !offsetFirst) continue;
    // Each MOV r16, imm16 occupies three bytes. Assemble any emitted prefix
    // (normally empty) rather than assuming instruction count equals bytes.
    const fragmentOffset = first.lineIndex === 0 ? 0
      : assemble(lines.slice(0, first.lineIndex).join("\n") + "\n", file).bytes.length;
    return { fragmentOffset, linkSegment, offset,
      order: segmentFirst ? "segment-first" : "offset-first", byteLength: 6,
      segmentImmediateOffset: segmentFirst ? 1 : 4 };
  }
  throw new Error(`${file}: v2 literal relocated address did not emit a contiguous DX:AX immediate pair`);
}

export function compileCasmV2Tag(
  source: string,
  ctx: CompileCtx,
  file: string,
  line: number,
  fromCSurface = false,
): string[] {
  if (!ctx.func) throw new Error(`${file}:${line}: CASM v2 <c> requires a <func> context`);
  const fn = ctx.func;
  const options: WholeBodyOptions = {
    ...buildOptionsFromCtx(ctx, file),
    preserveLegacyBodyEncoding: !/^\s*\/\*\s*@casm-backend\s+v2\s*\*\//.test(source),
  };
  const cSource = synthesizeFunctionSource(source, ctx, file, fromCSurface);
  const parsedUnit = parseV2Function(cSource, file);
  const ast = parsedUnit.func;
  // The lifted DOS CRT contract: DF enters clear, string extents are readable,
  // copy extents are disjoint, and far counted transfers use huge-linear
  // indexing. This is an ABI contract, not a code-generation hint. The AST
  // selects the idiom independently of function spelling and source comments.
  const domain: CrtStringDomain = {
    entryDfClear: true, nonvolatile: true, validExtents: true,
    scanReadable: true, disjoint: true, indexing: "segment",
  };
  const crtOptions = { domain, convention: options.convention, regArgs: options.regArgs };
  // The specialized lowering owns its complete frame and uses only stack
  // arguments. Do not select it for incompatible outer <func> layouts.
  const canUseCrt = fn.framed && !fn.localBytes() && !fn.spilledArgs.length &&
    !parsedUnit.hints.all().some(h => h.targetKind !== "function") &&
    (fn.savedRegs.length === 0 || (fn.savedRegs.length === 2 && fn.savedRegs[0] === "di" && fn.savedRegs[1] === "si"));
  const rawMatch = canUseCrt ? recognizeCrtStringOp(ast, crtOptions) : undefined;
  const match = rawMatch && (fn.savedRegs.length === 0 || rawMatch.kind === "atol") ? rawMatch : undefined;
  const crt = match && lowerCrtStringOp(ast, {
    ...crtOptions,
    domain: match.far && (match.kind === "memcpy" || match.kind === "memset")
      ? { ...domain, indexing: "huge-linear" } : domain,
  });
  const result = crt ? undefined : compileV2(cSource, options);
  const linkedMir = result && !options.preserveLegacyBodyEncoding
    ? relaxLinkedMir(result.mir) : result?.mir;
  if (linkedMir && linkedMir !== result?.mir) verifyMir(linkedMir);
  const blocks = crt?.blocks ?? linkedMir!.blocks;
  const dataTables = linkedMir?.dataTables ?? [];
  const body = crt ? ast.body : result!.ast.body;

  if (result && fn.framed && !result.allocated.useBpFrame)
    throw new Error(`${file}:${line}: v2 frameless body conflicts with outer BP frame`);
  if (result && !fn.framed && result.allocated.useBpFrame)
    throw new Error(`${file}:${line}: v2 BP frame conflicts with frameless outer <func>`);
  if (result && fn.savedRegs.some((reg, index) => result.allocated.frameContract.saves[index] !== reg))
    throw new Error(`${file}:${line}: v2 saved-register layout conflicts with outer frame`);

  const externalLocalBytes = fn.localBytes() + fn.spilledArgs.length * 2;
  const extraFrameBytes = result ? result.allocated.localStackBytes - externalLocalBytes : 0;
  if (extraFrameBytes > 0 && (!fn.framed || fn.savedRegs.length || fn.spilledArgs.length)) {
    const spilled: string[] = [];
    if (result) {
      for (const v of result.lir.vars) {
        const loc = result.allocated.varLocs.get(v.id);
        if (loc?.kind === "stack" && loc.bpOffset < -externalLocalBytes) spilled.push(`var:${v.name}@${loc.bpOffset}`);
      }
      for (const [id, loc] of result.allocated.vregLocs) {
        if (loc.kind === "stack" && loc.bpOffset < -externalLocalBytes) {
          let defLine = "";
          for (const b of result.lir.blocks.values()) {
            for (const bi of b.insts) {
              const d = "dst" in bi ? bi.dst : undefined;
              const dLo = "dstLo" in bi ? bi.dstLo : undefined;
              const dHi = "dstHi" in bi ? bi.dstHi : undefined;
              if ((d?.kind === "vreg" && d.id === id) || (dLo?.kind === "vreg" && dLo.id === id) || (dHi?.kind === "vreg" && dHi.id === id)) {
                defLine = `@L${bi.origin.span.line}(${bi.kind})`;
                break;
              }
            }
            if (defLine) break;
          }
          spilled.push(`vreg:${id}@${loc.bpOffset}${defLine}`);
        }
      }
    }
    throw new Error(`${file}:${line}: v2 requires ${extraFrameBytes} extra frame bytes but cannot extend the outer frame safely (${spilled.join(", ")})`);
  }

  const curSeg = resolveCurrentCodeSegment(ctx);
  // Overlay labels are already module-relative. A missing overlay annotation
  // must not borrow a resident segment base from the external symbol index.
  const segBase = (ctx.moduleRelative ? ctx.currentCodeSegment() ?? 0 : curSeg ?? 0) * 16;
  const lines: string[] = [];
  const emitted: { inst: MirInst; lineIndex: number }[] = [];
  const labelPrefix = `.v2_${ctx.artifacts.length}_`;
  const rewriteLabel = (lbl: string) => labelPrefix + (lbl.startsWith(".") ? lbl.slice(1) : lbl);
  const tablesByLabel = new Map(dataTables.map(t => [rewriteLabel(t.label), t]));
  const emittedTables = new Set<string>();
  const emitTable = (tbl: typeof dataTables[number]) => {
    const lbl = rewriteLabel(tbl.label);
    if (emittedTables.has(lbl)) return;
    emittedTables.add(lbl);
    lines.push(`${lbl}:`);
    const suffix = segBase === 0 ? "" : ` - 0x${segBase.toString(16).toUpperCase()}`;
    for (const t of tbl.targetLabels) {
      lines.push(`  dw ${rewriteLabel(t)}${suffix}`);
    }
  };

  let pendingTable: typeof dataTables[number] | undefined;
  for (let bi = 0; bi < blocks.length; bi++) {
    const block = blocks[bi];
    if (bi > 0) lines.push(`${rewriteLabel(block.label)}:`);
    let startIdx = 0;
    if (bi === 0) {
      const insts = block.insts;
      if (fn.framed) {
        if (insts[0]?.op === "enter") {
          startIdx = 1;
        } else if (
          insts[0]?.op === "push" && insts[0].operands[0]?.kind === "reg16" && insts[0].operands[0].reg === "bp" &&
          insts[1]?.op === "mov" && insts[1].operands[0]?.kind === "reg16" && insts[1].operands[0].reg === "bp" &&
          insts[1].operands[1]?.kind === "reg16" && insts[1].operands[1].reg === "sp"
        ) {
          startIdx = 2;
          if (
            insts[2]?.op === "sub" &&
            insts[2].operands[0]?.kind === "reg16" && insts[2].operands[0].reg === "sp" &&
            insts[2].operands[1]?.kind === "imm"
          ) {
            startIdx = 3;
          }
        }
      }
      if (extraFrameBytes > 0) lines.push(`  sub sp, ${extraFrameBytes}`);
      // <func> emits `<save-regs>` pushes in its generated frame header.
      for (const saved of fn.savedRegs) {
        const pushOp = insts[startIdx]?.operands[0];
        if (insts[startIdx]?.op === "push" && pushOp?.kind === "reg16" && pushOp.reg === saved) {
          startIdx++;
        }
      }
      // <func> emits `<spill-args>` pushes in its generated frame header.
      if (fn.spilledArgs.length > 0) {
        const remainingSpills = new Set(fn.spilledArgs.map(s => `${s.bpOffset}:${s.register}`));
        while (startIdx < insts.length && remainingSpills.size > 0) {
          const cur = insts[startIdx];
          const [d, s] = cur.operands;
          if (cur.op === "mov" && d?.kind === "mem" && d.base === "bp" && !d.index &&
              s?.kind === "reg16" && remainingSpills.has(`${d.disp}:${s.reg}`)) {
            remainingSpills.delete(`${d.disp}:${s.reg}`);
            startIdx++;
          } else break;
        }
        if (remainingSpills.size)
          throw new Error(`${file}:${line}: v2 entry spills do not match the outer frame: ${[...remainingSpills].join(", ")}`);
      }
    }
    let trailingTable: typeof dataTables[number] | undefined;
    for (let ii = startIdx; ii < block.insts.length; ii++) {
      const inst = block.insts[ii];
      const patched = {
        ...inst,
        operands: inst.operands.map((op) =>
          op.kind === "label" && inst.op !== "call"
            ? { ...op, label: rewriteLabel(op.label) }
            : op.kind === "mem" && op.dispLabel
              ? { ...op, dispLabel: rewriteLabel(op.dispLabel) }
              : op,
        ),
      };
      emitted.push({ inst: patched, lineIndex: lines.length });
      for (const sub of formatMirInst(patched, segBase).split("\n")) {
        lines.push("  " + sub.trim());
      }
      if (patched.op === "jmp" && patched.operands[0]?.kind === "mem" && patched.operands[0].dispLabel) {
        trailingTable = tablesByLabel.get(patched.operands[0].dispLabel);
      }
    }
    if (pendingTable) { emitTable(pendingTable); pendingTable = undefined; }
    if (trailingTable) {
      const pad = blocks[bi + 1];
      if (pad?.label.startsWith("switch_table_pad_") && pad.insts.every(inst => inst.op === "nop"))
        pendingTable = trailingTable;
      else emitTable(trailingTable);
    }
  }
  for (const tbl of dataTables) emitTable(tbl);

  const relocation = relocatedAddressReturn(body, ast.returnType, emitted, lines, file,
    options.preserveLegacyBodyEncoding === true);
  const relocatedWords = !options.preserveLegacyBodyEncoding && !relocation
    ? emitted.filter(e => e.inst.relocatedSegment !== undefined) : [];
  let relocatedAddressWords: { fragmentOffset: number; linkSegment: number }[] | undefined;
  if (relocatedWords.length) {
    // Measure the actual fragment, including local branches and tables.
    // External call targets do not affect instruction length.
    const measurement = [...lines];
    for (const { inst, lineIndex } of emitted) {
      if (inst.op === "call" && inst.operands[0]?.kind === "label")
        measurement[lineIndex] = "  call 0";
    }
    const assembled = assemble(measurement.join("\n") + "\n", file);
    relocatedAddressWords = relocatedWords.map(({ inst, lineIndex }) => {
      const start = assembled.index.find(e => e.line === lineIndex + 1)?.offset;
      const size = assemble(formatMirInst(inst) + "\n", file).bytes.length;
      const linkSegment = inst.relocatedSegment!;
      if (start === undefined || size < 3 ||
          assembled.bytes[start + size - 2] !== (linkSegment & 0xff) ||
          assembled.bytes[start + size - 1] !== (linkSegment >>> 8))
        throw new Error(`${file}: missing relocated segment immediate in modern expression`);
      return { fragmentOffset: start + size - 2, linkSegment };
    });
  }
  const id = ctx.artifacts.length;
  ctx.recordArtifact({
    kind: "casm-c-fragment",
    id,
    func: fn.name,
    sourceFile: file,
    line,
    source,
    parent: ctx.currentSemanticScope()?.name ?? "",
    statementCount: body.length,
    compat: "byte-exact-lowering",
    backend: "v2",
    ...(relocation ? { relocatedAddressReturns: [relocation] } : {}),
    ...(relocatedAddressWords ? { relocatedAddressWords } : {}),
  });
  return [`; #c-fragment-start ${id}`, ...lines, `; #c-fragment-end ${id}`];
}
