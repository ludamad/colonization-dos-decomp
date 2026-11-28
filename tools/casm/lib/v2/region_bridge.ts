// Adapt a non-callable CASM <code-region>/<c> island to v2 fragment mode.
// Keep its physical register and effect contracts, without inventing an ABI.
import { parseC } from "../c-parse.ts";
import { normalizeRegionTypedConstants } from "../c-region-typed-constants.ts";
import type { CompileCtx } from "../context.ts";
import { compileV2Fragment, type FragmentContract } from "./fragment.ts";
import { formatMirInst } from "./emit.ts";
import { parseV2Function } from "./frontend.ts";
import {
  INT8_TYPE, UINT8_TYPE, INT16_TYPE, UINT16_TYPE, INT32_TYPE, UINT32_TYPE, VOID_TYPE,
  makePtrType, makeStructType, typeWidthBytes,
  type V2ArrayDecl, type V2GlobalDecl, type V2StructDecl, type V2StructFieldDecl, type V2Type,
} from "./ir.ts";

// Match the memory declaration conventions in casm_bridge.ts. Keep these
// helpers local because the function bridge does not export its adapters.
function mapMemType(ctx: CompileCtx, typeStr: string, addressSpace?: "far", fieldSize?: number): V2Type | undefined {
  const spelling = typeStr.trim();
  const pointer = /^(.+?)\s*\*$/.exec(spelling);
  if (pointer) {
    const pointee = mapMemType(ctx, pointer[1]);
    return pointee && makePtrType(pointee, false, addressSpace ?? "ds");
  }
  switch (spelling) {
    case "int8": case "int8_t": return INT8_TYPE;
    case "uint8": case "uint8_t": case "byte": return UINT8_TYPE;
    case "int16": case "int16_t": case "word": return INT16_TYPE;
    case "uint16": case "uint16_t": return UINT16_TYPE;
    case "int32": case "int32_t": case "dword": return INT32_TYPE;
    case "uint32": case "uint32_t": return UINT32_TYPE;
    case "void": return VOID_TYPE;
  }
  const structName = spelling.replace(/^struct\s+/, "");
  if (ctx.structIndex.has(structName)) return makeStructType(structName);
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

function buildContract(ctx: CompileCtx, region: NonNullable<CompileCtx["codeRegion"]>): FragmentContract {
  const structs: V2StructDecl[] = [];
  const arrays: V2ArrayDecl[] = [];
  const globals: V2GlobalDecl[] = [];
  const seenNames = new Set<string>();
  for (const binding of [...region.regBindings, ...region.wideBindings]) {
    if (ctx.memIndex.has(binding.name) || ctx.funcIndex.has(binding.name) || ctx.farIndex.has(binding.name) ||
        ctx.enumConstants.has(binding.name) || ctx.structIndex.has(binding.name) || ctx.enumIndex.has(binding.name) ||
        ctx.codeRegionDeclarations.has(binding.name))
      throw new Error(`register binding '${binding.name}' conflicts with an existing symbol`);
  }
  // Expose named DS storage only when DS provenance is established.
  const directDS = region.dsContract === "direct";

  for (const [name, s] of ctx.structIndex) {
    const fields: V2StructFieldDecl[] = [];
    for (const [fname, f] of s.fields) {
      const offset = parseInt(f.offset, 16);
      if (!Number.isInteger(offset)) continue;
      const array = decodeArray(ctx, f.type);
      if (array) {
        fields.push({ name: fname, offset, type: array.elemType, arrayCount: array.count, elemStride: array.elemStride });
      } else if (!f.type.includes("[")) {
        const type = mapMemType(ctx, f.type, undefined, f.fieldSize);
        if (type) fields.push({ name: fname, offset, type });
      }
    }
    structs.push({ name, size: s.size, fields });
    if (directDS && s.base !== undefined && Number.isInteger(s.base) && !seenNames.has(name)) {
      arrays.push({ name, address: s.base, elemType: makeStructType(name), elemStride: s.size });
      seenNames.add(name);
    }
  }

  if (directDS) for (const [name, entry] of ctx.memIndex) {
    if (seenNames.has(name) || entry.addr === undefined) continue;
    const array = decodeArray(ctx, entry.type);
    if (array) {
      arrays.push({ name, address: entry.addr, ...array });
      seenNames.add(name);
      continue;
    }
    const type = mapMemType(ctx, entry.type, entry.addressSpace);
    if (type && type.kind !== "void") {
      globals.push({ name, address: entry.addr, type });
      seenNames.add(name);
    }
  }

  return {
    mode: "code-region",
    name: region.name,
    regBindings: region.regBindings.map(b => ({
      name: b.name, width: b.type === "uint8" ? 1 : 2, reg: b.register, mode: b.mode,
    })),
    wideBindings: region.wideBindings.map(b => ({
      name: b.name, loReg: b.lowRegister, hiReg: b.highRegister, mode: b.mode,
    })),
    scratchRegs: region.scratchRegs,
    flagsContract: region.flagsContract,
    dfContract: region.dfContract,
    memoryContract: region.memoryContract,
    dsContract: region.dsContract,
    globals,
    arrays,
    structs,
    enums: ctx.enumConstants,
    defaultRegDir: "r",
    shadowedNames: new Set([...ctx.memIndex.keys(), ...ctx.funcIndex.keys(), ...ctx.farIndex.keys(),
      ...ctx.enumConstants.keys(), ...ctx.structIndex.keys(), ...ctx.enumIndex.keys(), ...ctx.codeRegionDeclarations.keys()]),
  };
}

export function compileCasmV2Region(source: string, ctx: CompileCtx, file: string, line: number): string[] {
  const region = ctx.codeRegion;
  if (!region) throw new Error(`${file}:${line}: CASM v2 fragment requires a <code-region> context`);
  const ast = parseC(source, line, file, ctx.enumConstants);
  normalizeRegionTypedConstants(ast, ctx, file);
  const result = compileV2Fragment(source, buildContract(ctx, region), ast);
  const id = ctx.artifacts.length;
  // Each fragment compiler invocation starts its local label sequence at zero.
  // Namespace labels by artifact ID so multiple islands can share a region.
  const rewriteLabel = (label: string) => `.v2_region_${id}_${label.replace(/^\./, "")}`;
  const lines: string[] = [];
  for (const block of result.mir) {
    lines.push(`${rewriteLabel(block.label)}:`);
    for (const inst of block.insts) {
      const patched = {
        ...inst,
        operands: inst.operands.map(op => op.kind === "label"
          ? { ...op, label: rewriteLabel(op.label) }
          : op.kind === "mem" && op.dispLabel
            ? { ...op, dispLabel: rewriteLabel(op.dispLabel) }
            : op),
      };
      for (const sub of formatMirInst(patched).split("\n")) lines.push("  " + sub.trim());
    }
  }

  // Match the artifact schema of the existing C tag handler. Count AST
  // statements rather than MIR instructions, which may expand or disappear.
  const { func } = parseV2Function(`void fragment(void) {\n${source}\n}`, region.name);
  ctx.recordArtifact({
    kind: "casm-c-fragment",
    id,
    ownerKind: "code-region",
    region: region.name,
    sourceFile: file,
    line,
    source,
    parent: ctx.currentSemanticScope()?.name ?? "",
    statementCount: func.body.length,
    compat: "byte-exact-lowering",
    backend: "v2-fragment",
  });
  return [`; #c-fragment-start ${id}`, ...lines, `; #c-fragment-end ${id}`];
}
