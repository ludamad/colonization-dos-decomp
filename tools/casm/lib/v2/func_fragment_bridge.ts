import { parseFunctionPointerType } from "./frontend.ts";
// Adapt a callable function's already-established frame to an independently
// verified C island. No prologue or whole-function register allocator runs here.
import type { CompileCtx } from "../context.ts";
import { callLayout } from "../call-layout.ts";
import type { Reg16 } from "../segmented-ir.ts";
import { compileV2Fragment, type FragmentContract, type FragmentCall } from "./fragment.ts";
import { declaredParamType, declaredReturnType } from "./casm_bridge.ts";
import { formatMirInst } from "./emit.ts";
import { isReg16, isReg8, lanesOfReg, type RegLane } from "./x86_table.ts";
import { parseC } from "../c-parse.ts";
import { matchStridedHugeCopy, planStridedHugeCopy, type StridedCopyWord } from "../c-strided-huge-copy.ts";
import { planDosArgvCount } from "../c-dos-argv-count.ts";
import { planDosArgvCopy } from "../c-dos-argv-copy.ts";
import { matchFarBufferForwarding, planFarBufferForwarding } from "../c-far-buffer-forwarding.ts";
import { isSplitFarPointerLocal } from "../c-split-far-pointer.ts";
import { matchWideSubtractCap, planWideSubtractCap, type WideSubtractCapPair } from "../c-wide-subtract-cap.ts";
import { verifyFragmentMir } from "./fragment_verify.ts";
import type { MirBlock, MirInst, MirOperand, MirOpcode, ConditionCode } from "./ir.ts";
import {
  INT8_TYPE, UINT8_TYPE, INT16_TYPE, UINT16_TYPE, INT32_TYPE, UINT32_TYPE, VOID_TYPE,
  makePtrType, makeStructType, typeWidthBytes, isSignedType,
  type V2ArrayDecl, type V2GlobalDecl, type V2StructDecl, type V2StructFieldDecl, type V2Type,
} from "./ir.ts";

function mapMemType(ctx: CompileCtx, typeStr: string, addressSpace?: "far", fieldSize?: number): V2Type | undefined {
  const spelling = typeStr.trim();
  const fnPointer = parseFunctionPointerType(spelling);
  if (fnPointer) return fnPointer;
  const farPointer = /^(.+?)\s+(?:far|__far)\s*\*$/.exec(spelling);
  if (farPointer) {
    const pointee = mapMemType(ctx, farPointer[1]);
    return pointee && makePtrType(pointee, false, "far");
  }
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

/** Raw successor facts belong to a particular emitting island, not FuncContext's permanent frame. */
export const rawSuccessorFacts = new WeakMap<NonNullable<CompileCtx["func"]>, NonNullable<FragmentContract["rawLiveOut"]>>();

export function buildFuncFragmentContract(ctx: CompileCtx, file = "<function fragment>", line = 1, source?: string): FragmentContract {
  const fn = ctx.func;
  if (!fn) throw new Error(`${file}:${line}: function fragment requires a <func> context`);
  const successor = rawSuccessorFacts.get(fn);
  const explicitDead = fn.rawCallDeadRegs;
  const rawLiveOut = successor ?? (explicitDead !== undefined ? {fallthrough:[...fn.rawRegisterLocals.values()].filter(isReg16).filter(r=>!explicitDead.has(r)).flatMap(lanesOfReg)} : undefined);
  const ignoreRawImports = source !== undefined && /@casm\b[^\n*]*\braw-imports=none\b/.test(source);
  const clobberedHintRegs = new Set<string>();
  const preservedHintRegs = new Set<string>();
  let hasPreserveHint = false;
  if (source !== undefined) {
    for (const m of source.matchAll(/@casm\b[^\n*]*/g)) {
      for (const tok of m[0].split(/\s+/)) {
        const cm = /^(?:call-clobber|div-clobber)=(.+)$/.exec(tok);
        if (cm) cm[1].split("-").forEach(r => clobberedHintRegs.add(r));
        const pm = /^preserve=(.+)$/.exec(tok);
        if (pm) { hasPreserveHint = true; pm[1].split("-").forEach(r => preservedHintRegs.add(r)); }
      }
    }
  }
  let referencedIds: Set<string> | undefined;
  let hasDirectCall = false;
  let strippedSource: string | undefined;
  if (source !== undefined) {
    const stripped = source.replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\*[\s\S]*?\*\/|\/\/[^\r\n]*/g, " ");
    strippedSource = stripped;
    referencedIds = new Set(stripped.match(/[A-Za-z_]\w*/g) ?? []);
    hasDirectCall = [...stripped.matchAll(/\b([A-Za-z_]\w*)\s*\(/g)].some(m =>
      ctx.funcIndex.has(m[1]) || ctx.farIndex.has(m[1]));
  }
  const structs: V2StructDecl[] = [], arrays: V2ArrayDecl[] = [], globals: V2GlobalDecl[] = [];
  const frameBindings: NonNullable<FragmentContract["frameBindings"]>[number][] = [];
  const frameArrays: NonNullable<FragmentContract["frameArrays"]>[number][] = [];
  const splitFarPointers: NonNullable<FragmentContract["splitFarPointers"]>[number][] = [];
  const regBindings: FragmentContract["regBindings"][number][] = [];
  const localNames = new Set([...fn.params, ...fn.locals, ...fn.registerLocals.keys(), ...fn.rawRegisterLocals.keys()]);
  const seenNames = new Set(localNames);
  for (const [name, s] of ctx.structIndex) {
    const fields: V2StructFieldDecl[] = [];
    for (const [fname, f] of s.fields) {
      const offset = parseInt(f.offset, 16);
      if (!Number.isInteger(offset)) continue;
      const array = decodeArray(ctx, f.type);
      if (array) fields.push({name: fname, offset, type: array.elemType, arrayCount: array.count, elemStride: array.elemStride});
      else if (!f.type.includes("[")) {
        const type = mapMemType(ctx, f.type, undefined, f.fieldSize);
        if (type) fields.push({name: fname, offset, type});
      }
    }
    structs.push({name, size: s.size, fields});
    if (s.base !== undefined && Number.isInteger(s.base) && !seenNames.has(name)) {
      arrays.push({name, address: s.base, elemType: makeStructType(name), elemStride: s.size});
      seenNames.add(name);
    }
  }
  for (const [name, entry] of ctx.memIndex) {
    if (seenNames.has(name) || entry.addr === undefined) continue;
    const array = decodeArray(ctx, entry.type);
    if (array) arrays.push({name, address: entry.addr, ...array});
    else {
      const type = mapMemType(ctx, entry.type, entry.addressSpace);
      if (!type || type.kind === "void") continue;
      globals.push({name, address: entry.addr, type});
    }
    seenNames.add(name);
  }

  for (const name of localNames) {
    const array = fn.stackArray(name);
    if (array) {
      if (fn.framed) frameArrays.push({name, bpOffset: array.bpOffset, count: array.count,
        elemType: mapMemType(ctx, array.type)!, elemStride: array.elementSize});
      continue;
    }
    if (fn.nearPointerVectors().some(v => v.name === name)) continue;
    const wide = fn.wideLocal(name) ?? fn.wideParameter(name);
    if (wide) {
      if (fn.framed) {
        const type = fn.functionPointers.get(name) ?? (wide.type === "int32" ? INT32_TYPE : UINT32_TYPE);
        frameBindings.push({name, bpOffset: wide.bpOffset, width: 4, signed: wide.type === "int32", mode: "inout", type});
      }
      continue;
    }
    const fp = fn.farPointer(name);
    if (fp) {
      if (fn.framed && isSplitFarPointerLocal(fp)) {
        // The saved offset register and one BP segment word are distinct
        // physical storage, never a contiguous 4-byte BP pair.
        frameBindings.push({name: name + "$segment", bpOffset:fp.segmentWord, width:2, mode:"inout", type:UINT16_TYPE});
        regBindings.push({name:name + "$offset", reg:fp.offsetRegister, width:2, mode:"inout", type:UINT16_TYPE});
        const pointee = fp.target.kind === "struct" ? makeStructType(fp.target.structName) : mapMemType(ctx, fp.target.type)!;
        splitFarPointers.push({name,offsetBinding:name+"$offset",segmentBinding:name+"$segment",type:makePtrType(pointee,false,"far")});
      } else if (fn.framed && "bpOffset" in fp) {
        const pointee = fp.target.kind === "struct" ? makeStructType(fp.target.structName) : mapMemType(ctx, fp.target.type)!;
        frameBindings.push({name, bpOffset: fp.bpOffset, width: 4, signed: false, mode: "inout",
          type: makePtrType(pointee, false, "far")});
      }
      continue;
    }
    const scalar = fn.stackScalar(name), pointer = fn.nearPointer(name), structPointer = fn.nearStructPointer(name);
    const type = fn.functionPointers.get(name) ?? (structPointer ? makePtrType(makeStructType(structPointer.structName)) :
      pointer ? makePtrType(mapMemType(ctx, pointer.type)!) : mapMemType(ctx, scalar?.type ?? "int16")!);
    const width = typeWidthBytes(type) as 1 | 2;
    const incomingReg = fn.incomingRegs.get(name);
    if (incomingReg) {
      if ((!referencedIds || referencedIds.has(name)) && isReg16(incomingReg) && width === 2)
        regBindings.push({name, reg: incomingReg, width, signed: isSignedType(type), mode: "inout", type});
      continue;
    }
    const rawReg = fn.rawRegisterLocals.get(name);
    if (rawReg) {
      const unreferencedClobbered = !!referencedIds && !referencedIds.has(name) &&
        (clobberedHintRegs.has(rawReg) || (hasPreserveHint && !preservedHintRegs.has(rawReg)));
      // Raw register declarations describe potential imports, not an
      // unconditional call-save obligation. Drop an unused caller-saved
      // import only when no raw continuation can observe its old value.
      const unusedCallImport = hasDirectCall && !!referencedIds && !referencedIds.has(name) &&
        ["ax", "bx", "cx", "dx"].includes(rawReg) && !preservedHintRegs.has(rawReg) &&
        !referencedIds.has("goto") && (rawLiveOut !== undefined && isReg16(rawReg) && !lanesOfReg(rawReg).some(l=>rawLiveOut.fallthrough.includes(l)));
      if (!ignoreRawImports && !unreferencedClobbered && !unusedCallImport && isReg16(rawReg) && width === 2)
        regBindings.push({name, reg: rawReg, width, signed: isSignedType(type), mode: "inout", type});
      continue;
    }
    const regLocal = fn.registerLocals.get(name);
    if (regLocal) {
      if (isReg16(regLocal) && width === 2)
        regBindings.push({name, reg: regLocal, width, signed: isSignedType(type), mode: "inout", type});
      continue;
    }
    const resolved = fn.resolve(name);
    const frame = /^(?:byte|word) \[bp([+-])0x([0-9a-f]+)\]$/i.exec(resolved);
    if (frame && fn.framed) {
      frameBindings.push({name, bpOffset: parseInt(frame[2], 16) * (frame[1] === "-" ? -1 : 1),
        width, signed: isSignedType(type), mode: "inout", type});
    }
  }
  const savedRegs = fn.savedRegs.filter(isReg16);
  const occupied = new Set(regBindings.map(b => b.reg));
  const savedScratchOrder = (["si", "di"] as Reg16[]).filter(r => savedRegs.includes(r));
  const scratchRegs = (["ax","bx","cx","dx", ...savedScratchOrder] as Reg16[])
    .filter(r => !occupied.has(r) && !fn.splitRegisterReserved(r));
  const calls: FragmentCall[] = [];
  const callerSeg = ctx.segIndex.get(fn.name) ?? ctx.currentCodeSegment();
  for (const name of new Set([...ctx.funcIndex.keys(), ...ctx.farIndex.keys()])) {
    const declaredArity = ctx.funcParamCounts.get(name);
    const declaredLayout = ctx.funcCallLayouts.get(name);
    const regs = declaredLayout?.registers ?? ctx.funcRegisterArgs.get(name) ?? [];
    const arity = declaredArity ?? (declaredLayout ? declaredLayout.stackParamCount + regs.length : regs.length);
    const layout = declaredLayout ?? callLayout(name, arity, regs);
    let target: FragmentCall["target"];
    let sameSegmentFar = false;
    const offset = ctx.funcIndex.get(name), seg = ctx.segIndex.get(name);
    const localModuleTarget = ctx.moduleRelative && offset !== undefined && callerSeg !== undefined && seg === callerSeg;
    const far = localModuleTarget ? undefined : ctx.farIndex.get(name);
    if (far) {
      const [s, o] = far.split(":").map(n => parseInt(n, 16));
      if (layout.returnKind !== "far" || ![s, o].every(n => Number.isInteger(n) && n >= 0 && n <= 0xffff)) continue;
      target = {kind: "far", seg: s, off: o};
    } else if (offset !== undefined && Number.isFinite(offset)) {
      if (ctx.moduleRelative && (callerSeg === undefined || seg === undefined)) continue;
      if (seg !== undefined && callerSeg !== undefined && seg !== callerSeg) {
        if (layout.returnKind !== "far") continue;
        const off = offset - seg * 16;
        if (off < 0 || off > 0xffff) continue;
        target = {kind: "far", seg, off};
      } else {
        if (layout.returnKind === "near" && (seg === undefined || callerSeg !== seg)) continue;
        sameSegmentFar = layout.returnKind === "far";
        // The standalone fragment assembler uses a placeholder, while the
        // CASM bridge writes the true image-offset call operand.
        target = {kind: "label", label: ".v2_call_" + offset.toString(16)};
      }
    } else continue;
    const returnType = declaredReturnType(ctx, name);
    const returnBytes = returnType ? typeWidthBytes(returnType) : 2;
    const paramTypes = Array.from({length: arity}, (_, i) => declaredParamType(ctx, name, i) ?? INT16_TYPE);
    const farTarget = offset !== undefined && seg !== undefined && layout.returnKind === "far" && !(ctx.moduleRelative && sameSegmentFar) ?
      {kind: "far" as const, seg, off: offset - seg * 16} : undefined;
    calls.push({name, target, layout, sameSegmentFar, returnBytes: returnBytes as 0|1|2|4, paramTypes,
      returnType, farTarget,
      unprototyped: declaredArity === undefined && !ctx.funcCallLayouts.has(name)});
  }
  let rawFrameCache: FragmentContract["rawFrameCache"];
  const rawHint = source?.match(/@casm\b[^\n*]*\b(raw-word-cache|raw-index-cache)=([^\s*]+)/);
  if (rawHint) {
    const isWord = rawHint[1] === "raw-word-cache";
    const match = (isWord ? /^([A-Za-z_]\w*)-(bx)$/ : /^([A-Za-z_]\w*)-(bx|si|di)-4$/).exec(rawHint[2]);
    const b = match && frameBindings.find(b => b.name === match[1] && b.width === 2 && b.type?.kind === "int");
    const reg = match?.[2] as "bx"|"si"|"di"|undefined;
    if (!b || !reg || !fn.rawFrameEntryC || !scratchRegs.includes(reg) ||
        (isWord ? fn.rawBXFrameWordOffset !== b.bpOffset :
          !fn.rawScaledIndexFacts.some(f => f.register === reg && f.bpOffset === b.bpOffset && f.scale === 4)))
      throw new Error("raw frame cache requires verified raw predecessor and independent scratch register");
    rawFrameCache = {name:b.name,reg,scale:isWord?1:4};
  }
  // Raw-owned saves are explicitly declared by the C return's restore
  // annotation. They are part of the enclosing epilogue contract, not
  // general scratch registers for the island.
  let epilogueSaves = savedRegs;
  const restore = source?.match(/@casm\b[^\n*]*\brestore=([^\s*]+)/);
  if (restore) {
    const regs = restore[1].split("-");
    const statements = parseC(source!,line,file,ctx.enumConstants);
    const returns: string[] = [];
    const visit = (body: typeof statements) => {
      for (const s of body) {
        if (s.kind === "return") returns.push(s.hints.restore ?? "");
        if (s.kind === "if") { visit(s.body); if (s.alternative) visit(s.alternative); }
        else if (s.kind === "block" || s.kind === "while" || s.kind === "do") visit(s.body);
      }
    };
    visit(statements);
    if (!fn.framed || !returns.length || returns.some(r => r !== restore[1]) ||
        regs.some(r => r !== "si" && r !== "di") || new Set(regs).size !== regs.length ||
        savedRegs.length && restore[1] !== [...savedRegs].reverse().join("-"))
      throw new Error("restore hint conflicts with enclosing fragment epilogue");
    epilogueSaves = [...regs].reverse() as Reg16[];
  }
  let stackDelta: number | undefined;
  if (source && /@casm\b[^\n*]*\bcleanup=frame\b/.test(source)) {
    const statements = parseC(source,line,file,ctx.enumConstants);
    const s = statements[0];
    // A sole discarded call may leave its caller arguments for the
    // enclosing LEAVE. There cannot be saved-register pops above them.
    if (statements.length === 1 && s.kind === "call" && s.hints.cleanup === "frame") {
      const call = calls.find(c => c.name === s.value.name);
      if (!fn.framed || epilogueSaves.length || !call || call.layout.cleanup !== "caller")
        throw new Error("deferred frame cleanup requires a framed caller-cleaned call without saved registers");
      stackDelta = -(call.unprototyped ? s.value.args.length * 2 : call.layout.stackBytes);
    }
  }
  const spillNames = new Set<string>();
  for (const hint of source?.matchAll(/@casm\b[^\n*]*/g) ?? [])
    for (const match of hint[0].matchAll(/\b(?:spill-index|reload-index)=([A-Za-z_]\w*)/g)) spillNames.add(match[1]);
  const indexSpillSlots = fn.indexCacheSlots().filter(slot => spillNames.has(slot.name))
    .map(slot => ({name:slot.name,bpOffset:slot.bpOffset}));
  const returnBytes = fn.farPointerReturn || fn.structPairReturn ? 4 :
    ctx.funcNearPointerReturns.has(fn.name) || ctx.funcNearStructPointerReturns.has(fn.name) ? 2 :
    fn.returnType ? typeWidthBytes(mapMemType(ctx, fn.returnType)!) : fn.returns ? 2 : undefined;
  const shadowedNames = new Set([...localNames, ...ctx.memIndex.keys(), ...ctx.funcIndex.keys(),
    ...ctx.farIndex.keys(), ...ctx.structIndex.keys(), ...ctx.enumConstants.keys()]);
  // An explicit CLD in a mixed string island opts into an establish-clear
  // contract. This scan only selects a contract; it proves no DF fact.
  // The frontend rejects shadowed/malformed intrinsics and the physical
  // CFG verifier requires a proved CLD on every path to a string operation
  // and every fragment exit. Adjacent raw CLD text is not a live-in proof.
  const mixedStringIntrinsics = ["casm_memset_bytes", "casm_memset_words", "casm_memcpy_bytes", "casm_memcpy_words",
    "dos_set_direction_flag", "casm_repne_scasb", "casm_lodsb", "casm_stosb", "casm_stosw"];
  const establishClear = strippedSource !== undefined && !shadowedNames.has("dos_clear_direction_flag") &&
    /\bdos_clear_direction_flag\s*\(\s*\)/.test(strippedSource) &&
    mixedStringIntrinsics.some(name => !shadowedNames.has(name) && new RegExp(`\\b${name}\\s*\\(`).test(strippedSource));
  return {
    mode: "func-fragment", name: fn.name, regBindings, frameBindings, frameArrays, splitFarPointers, scratchRegs,
    compactWideZero: ctx.moduleRelative || fn.compactV2,
    reuseFarBase: ctx.moduleRelative || fn.compactV2,
    privateFarPointerSlots: new Set(fn.privateFrameEntryC && strippedSource !== undefined && !/\bdos_\w*\s*\(/.test(strippedSource)
      ? frameBindings.filter(b => b.type?.kind === "ptr" && b.type.provenance === "far" &&
          !new RegExp(`&\\s*${b.name}\\b`).test(strippedSource!)).map(b => b.name) : []),
    rawRegisterImports: regBindings.filter(b => fn.rawRegisterLocals.has(b.name)).map(b => b.name),
    ...(fn.rawRegisterLocals.size ? {rawEntryInputs: regBindings.filter(b=>fn.rawRegisterLocals.has(b.name)&&b.mode!=="out").flatMap(b=>lanesOfReg(b.reg))} : {}),
    ...(successor ? {rawResultExports:true} : {}),
    ...(rawLiveOut ? {rawLiveOut:{fallthrough:rawLiveOut.fallthrough.filter(l=>regBindings.some(b=>fn.rawRegisterLocals.has(b.name)&&lanesOfReg(b.reg).includes(l))),
      edges:successor?.edges ? new Map([...successor.edges].map(([edge,lanes])=>[edge,lanes.filter(l=>regBindings.some(b=>fn.rawRegisterLocals.has(b.name)&&lanesOfReg(b.reg).includes(l)))])) : undefined}} : {}),
    globals, arrays, structs, enums: ctx.enumConstants, calls, rawFrameCache, stackDelta, indexSpillSlots,
    allowFallthrough: true, allowReturn: true, allowExternalShortJumps: true, dsContract: "direct", flagsContract: "dead",
    dfContract: establishClear ? "establish-clear" : "preserve", memoryContract: "ordinary", defaultRegDir: "r",
    externalLabels: [...fn.rawGotoTargets.values()].map(t => t.rawLabel),
    returnContract: {framed: fn.framed, savedRegs:epilogueSaves, kind: fn.callLayout.returnKind === "near" ? "ret" : "retf",
      stackBytes: fn.returnStackBytes, returnBytes: returnBytes as 0|1|2|4|undefined,
      localBytes: fn.localBytes(), spilledArgBytes: fn.spilledArgs.length * 2},
    shadowedNames,
  };
}


// The existing structural planners share the legacy encoding vocabulary.
// Decode only their small instruction subset into typed MIR. All instructions
// still pass the fragment CFG verifier; no opaque assembly or bytes are used.
function plannedMir(lines: readonly string[], calls: readonly FragmentCall[] = []): MirBlock[] {
  const blocks: {label: string; insts: MirInst[]}[] = [{label: "plan_entry", insts: []}];
  const cc: Record<string, ConditionCode> = {jz:"e", jnz:"ne", jnb:"ae", jns:"ns", jb:"b", jc:"b", jnc:"ae", jl:"l", jg:"g", jbe:"be", jle:"le", ja:"a", jae:"ae"};
  let rep = false;
  const operand = (s: string): MirOperand => {
    if (isReg16(s)) return {kind:"reg16", reg:s};
    if (isReg8(s)) return {kind:"reg8", reg:s};
    if (s === "ds" || s === "es" || s === "ss" || s === "cs") return {kind:"sreg", reg:s};
    if (s.startsWith(".")) return {kind:"label", label:s.slice(1)};
    const far = /^word (0x[0-9a-f]+):word (0x[0-9a-f]+)$/i.exec(s);
    if (far) return {kind:"far",seg:Number(far[1]),off:Number(far[2])};
    const m = /^(?:(byte|word) )?\[(?:(ss):)?(?:(bp|bx|si|di))?([+-]?(?:0x[0-9a-f]+|[0-9]+))?\]$/i.exec(s);
    if (m) {
      const displacement = m[4] ?? "0";
      return {kind:"mem", width:m[1] === "byte" ? 1 : 2,
        ...(m[2] ? {seg:"ss" as const} : {}), ...(m[3] ? {base:m[3] as "bp"|"bx"|"si"|"di"} : {}),
        disp: displacement.startsWith("-") ? -Number(displacement.slice(1)) : Number(displacement.replace(/^\+/, ""))};
    }
    if (/^(?:word |byte )?(?:0x[0-9a-f]+|[0-9]+)$/i.test(s)) return {kind:"imm", value:Number(s.replace(/^(word|byte) /,""))};
    throw new Error("unsupported planned MIR operand: " + s);
  };
  for (const raw of lines) {
    const line = raw.trim();
    if (line.endsWith(":")) {
      if (rep) throw new Error("dangling REP");
      blocks.push({label:line.slice(1,-1), insts:[]}); // normalized below
      continue;
    }
    if (line === "rep") { if (rep) throw new Error("duplicate REP"); rep = true; continue; }
    const m = /^(\w+)(\.r)?(?: (short) )?(?:\s+(.*))?$/.exec(line);
    // short jump has a separate operand separator.
    const short = /^jmp short (\.\w+)$/.exec(line);
    const op = short ? "jmp" : m?.[1];
    if (!op) throw new Error("unsupported planned MIR instruction: " + line);
    const args = short ? [short[1]] : m?.[4]?.split(/,\s*/) ?? [];
    const opcode = cc[op] ? "jcc" : op as MirOpcode;
    const encoding: MirInst["encoding"] = {
      ...(m?.[2] ? {dir:"r" as const} : {}),
      ...(short ? {branchWidth:"short" as const} : {}),
      ...(rep ? {rep:"rep" as const} : {}),
      ...(args.some(a => /^word (?!\[)/.test(a)) ? {immWidth:2 as const} :
          args.some(a => /^byte (?!\[)/.test(a)) ? {immWidth:1 as const} : {}),
    };
    const operands = args.map(operand);
    const call = opcode === "call" ? calls.find(c => JSON.stringify(c.target) === JSON.stringify(operands[0])) : undefined;
    if (opcode === "call" && !call) throw new Error("planned call lacks declared ABI");
    blocks.at(-1)!.insts.push({op:opcode, operands, ...(cc[op] ? {cc:cc[op]} : {}), encoding,
      ...(call ? {callLayout:call.layout,callReturnBytes:call.returnBytes} : {})});
    rep = false;
  }
  if (rep) throw new Error("dangling REP");
  return blocks.map(b => ({...b,label:b.label.replace(/^\./,"")}));
}

function selectSegmentedPlan(source: string, ctx: CompileCtx, contract: FragmentContract, file: string, line: number):
    {mir: readonly MirBlock[]; contract: FragmentContract} | undefined {
  if (!/@casm\b[^\n]*(?:copy=strided-huge|argv-count=cursor|argv-copy=cursor|wide-cap=branch|copy=far-buffer-forward)/.test(source)) return undefined;
  const fn = ctx.func!;
  const stmts = parseC(source, line, file, ctx.enumConstants);
  const h = stmts[0]?.hints ?? {};
  let lines: readonly string[];
  let domain: NonNullable<FragmentContract["segmentedDomain"]>;
  let df: FragmentContract["dfContract"] = "clear";
  const checkVirtual = (names: readonly string[]) => {
    if (names.some(n => contract.shadowedNames?.has(n))) throw new Error("segmented loop local shadows declared storage");
  };
  if (h.copy === "far-buffer-forward") {
    if (!fn.framed || !fn.rawFrameEntryC || fn.rawRegisterLocals.size ||
        Object.keys(h).some(k => !["copy","copy-domain","cached-destination","destination-segment-push","df","frame-imports"].includes(k)))
      throw new Error("far buffer forwarding requires raw frame imports");
    const match = matchFarBufferForwarding([{...stmts[0], hints:{}},...stmts.slice(1)]);
    const destination = fn.farPointer(match.destination), source = fn.farPointer(match.source), buffer = fn.stackArray(match.buffer);
    if (!destination || "storage" in destination || !source || !isSplitFarPointerLocal(source) || !buffer || h["frame-imports"] !== match.source)
      throw new Error("far forwarding requires typed far parameter, split source, and stack buffer");
    const call = contract.calls?.find(c => c.name === match.callee);
    const params = ctx.funcParamFarPointers.get(match.callee);
    if (!call || call.target.kind !== "far" || call.layout.convention !== "far-caller" ||
        call.layout.stackBytes !== 8 || call.layout.registers.length || call.layout.stackParamCount !== 2 ||
        !params?.[0] || !params[1]) throw new Error("far forwarding requires typed far-caller ABI");
    const cache = h["cached-destination"];
    if (cache !== "si" && cache !== "di" || !contract.scratchRegs?.includes(cache))
      throw new Error("far forwarding requires free saved destination cache register");
    const plan = planFarBufferForwarding(destination,source,buffer,{name:match.callee,
      segment:call.target.seg,offset:call.target.off,imageOffset:call.target.seg*16+call.target.off,
      convention:"far-caller",parameters:[params[0].target,params[1].target],effect:"nul-terminated-byte-copy",
      preserves:["bp","sp","si","di","ds","ss"],directionFlag:"requires-clear-preserves-clear"},
      {frameBytes:fn.localBytes(),savedRegisters:fn.savedRegs.filter(r => r === "si" || r === "di") as ("si"|"di")[],
       destinationOffsetRegister:cache,rawImports:"split-source-and-cached-destination",
       memoryModel:h["copy-domain"] as "bounded-nul-disjoint-staging-nonwrapping",bufferSegment:"ss",
       directionFlag:h.df as "clear",destinationSegmentPush:h["destination-segment-push"] as "via-ax"|"memory",
       liveAcross:[...fn.registerLocals.values(),...fn.incomingRegs.values()]});
    const planContract: FragmentContract = {...contract,dfContract:"clear",
      regBindings:[...contract.regBindings,{name:match.destination+"$cachedOffset",reg:cache,width:2,mode:"in",type:UINT16_TYPE}],
      scratchRegs:contract.scratchRegs?.filter(r => r !== cache)};
    const mir = plannedMir(plan.lines,planContract.calls);
    verifyFragmentMir(mir,planContract);
    return {mir,contract:planContract};
  }
  if (h["wide-cap"] === "branch") {
    if (!fn.framed || !fn.rawByteLaneExportBoundary ||
        h["signed-conversion"] !== "twos-complement-wrap" ||
        Object.keys(h).some(k => !["wide-cap","signed-conversion","move"].includes(k)))
      throw new Error("wide subtract cap requires explicit conversion and adjacent raw frame boundary");
    const match = matchWideSubtractCap(stmts);
    checkVirtual(match.virtualNames);
    const binding = (name: string) => contract.frameBindings?.find(b => b.name === name && b.width === 2 && !b.signed && b.type?.kind === "int");
    const framePair = (pair: {low:string; high:string}) => {
      const lo = binding(pair.low), hi = binding(pair.high);
      if (!lo || !hi) throw new Error("wide subtract cap requires unsigned frame words");
      return {kind:"frame-pair" as const, lowOffset:lo.bpOffset, highOffset:hi.bpOffset};
    };
    const l = contract.regBindings.find(b => b.name === match.left.low && b.reg === "ax" && !b.signed && b.type?.kind === "int"),
      hi = contract.regBindings.find(b => b.name === match.left.high && b.reg === "dx" && !b.signed && b.type?.kind === "int");
    const left: WideSubtractCapPair = l && hi && fn.rawRegisterLocals.has(l.name) && fn.rawRegisterLocals.has(hi.name) ?
      {kind:"register-pair",low:"ax",high:"dx"} : framePair(match.left);
    const dest = contract.regBindings.find(b => b.name === match.destination && !b.signed && b.type?.kind === "int" && fn.registerLocals.has(b.name));
    if (!dest || (dest.reg !== "si" && dest.reg !== "di")) throw new Error("wide subtract cap requires saved unsigned destination");
    const liveAcross = (["ax","bx","cx","dx","si","di"] as const).filter(r =>
      fn.splitRegisterReserved(r) || [...fn.registerLocals].some(([name,reg]) => reg === r && name !== match.destination) ||
      [...fn.incomingRegs.values()].includes(r));
    const plan = planWideSubtractCap(left,framePair(match.right),match.cap,dest.reg,
      {signedConversion:"twos-complement-wrap",labelPrefix:".plan_cap",liveAcross,moveEncoding:h.move as "reg"|"rm"|undefined});
    const mir = plannedMir(plan.lines);
    verifyFragmentMir(mir,contract);
    return {mir,contract};
  }
  if (h.copy === "strided-huge") {
    if (!fn.framed || fn.rawRegisterLocals.size) throw new Error("strided copy requires stable framed storage");
    const match = matchStridedHugeCopy([{...stmts[0], hints:{}}, ...stmts.slice(1)]);
    checkVirtual([match.row, match.column]);
    if (h["frame-imports"]?.split("-").sort().join(",") !== [match.source,match.destination].sort().join(","))
      throw new Error("strided copy frame imports must match pointers");
    const word = (name: string): StridedCopyWord => {
      const binding = contract.frameBindings?.find(b => b.name === name && b.width === 2 && !b.signed && b.type?.kind === "int");
      if (!binding) throw new Error("strided copy requires typed unsigned BP slot " + name);
      return {name, type:"uint16", bpOffset:binding.bpOffset};
    };
    const pointer = (name: string) => {
      const p = fn.farPointer(name);
      if (!p || !("storage" in p) || p.storage !== "local") throw new Error("strided copy requires contiguous far frame pointers");
      return p;
    };
    lines = planStridedHugeCopy({pointer:pointer(match.destination),stride:word(match.destinationStride),gap:word(h["destination-gap"])},
      {pointer:pointer(match.source),stride:word(match.sourceStride),gap:word(h["source-gap"])},word(match.width),word(match.rows),
      {memoryModel:h.memory as "disjoint-nonvolatile-20bit-nonwrapping", indexing:h.indexing as "huge-linear",
       storage:h.storage as "valid-extents-disjoint-from-frame-stack-code", initialOffsets:h.offsets as "low-half",
       rowDomain:h["row-domain"] as "width-le-strides-le-0x8000", gapRelation:h["gap-relation"] as "stride-minus-width",
       directionFlag:h.df as "clear"|"establish-clear", preservation:"frame-saved",
       savedRegisters:fn.savedRegs.filter(r => r === "si" || r === "di") as ("si"|"di")[],
       liveAcross:contract.regBindings.map(b => b.reg), labelPrefix:".plan_copy",
       parityPadding:h["parity-padding"] as "nop"|"none"|undefined}).lines;
    df = h.df === "establish-clear" ? "establish-clear" : "clear";
    domain = {ds:"restore"};
  } else {
    if (!fn.rawByteLaneExportBoundary) throw new Error("argv cursor requires adjacent raw boundary");
    const bound = <R extends "si"|"di"|"dx"|"bx">(r: R) => {
      const b = contract.regBindings.find(b => b.reg === r && b.width === 2 && !b.signed && fn.rawRegisterLocals.has(b.name));
      if (!b) throw new Error("argv cursor requires typed raw " + r + " binding");
      return {name:b.name, register:r, type:"uint16" as const};
    };
    const intrinsics = ["dos_set_ds","dos_ds_load16","dos_ds_load8","dos_es_store8","dos_ss_load16","dos_ss_store16","dos_get_ss","dos_ds_store16"];
    if (intrinsics.some(n => contract.shadowedNames?.has(n))) throw new Error("argv intrinsic name is shadowed");
    const liveAcross = (["ax","bx","cx","dx","si","di"] as const).filter(r =>
      fn.splitRegisterReserved(r) || [...fn.registerLocals.values(), ...fn.incomingRegs.values()].includes(r));
    if (h["argv-count"] === "cursor") {
      const plan = planDosArgvCount(stmts,{argumentCount:bound("di"),byteCount:bound("dx"),directionFlag:"clear",
        scanDomain:"terminated-nonvolatile",labelPrefix:".plan_count",liveAcross});
      checkVirtual(plan.virtualNames); lines = plan.lines; domain = {ds:"replace"};
    } else {
      const plan = planDosArgvCopy(stmts,{sourceOffset:bound("si"),destinationOffset:bound("di"),vectorOffset:bound("bx"),
        directionFlag:"clear",copyDomain:"terminated-nonvolatile-disjoint",destinationSegment:"ss",labelPrefix:".plan_argv",liveAcross});
      checkVirtual(plan.virtualNames); lines = plan.lines;
      domain = {ds:"replace",ssReadOffset:plan.selectorSlot,ssWriteBase:"bx"};
    }
  }
  const planContract: FragmentContract = {...contract, dfContract:df, dsContract:"unknown", globals:[], arrays:[], segmentedDomain:domain};
  const mir = plannedMir(lines);
  verifyFragmentMir(mir, planContract);
  return {mir, contract:planContract};
}

export function compileCasmV2FuncFragment(source: string, ctx: CompileCtx, file: string, line: number): string[] {
  const contract = buildFuncFragmentContract(ctx, file, line, source);
  const result = selectSegmentedPlan(source, ctx, contract, file, line) ?? compileV2Fragment(source, contract);
  const id = ctx.artifacts.length;
  const local = new Set(result.mir.map(b => b.label));
  const rename = (l: string) => `.v2_func_${id}_${l.replace(/^\./, "")}`;
  const lines = result.mir.flatMap(b => [
    rename(b.label) + ":",
    ...b.insts.flatMap(i => formatMirInst({...i, operands: i.operands.map(o => {
      if (o.kind !== "label") return o;
      if (local.has(o.label)) return {...o, label: rename(o.label)};
      if (i.op === "call" && /^\.v2_call_[0-9a-f]+$/.test(o.label))
        return {...o, label: "0x" + o.label.slice(".v2_call_".length)};
      return o;
    })}).split("\n").map(l => {
      let trimmed = l.trim();
      // For unhinted external raw gotos, emit bare `jmp .target` so the
      // enclosing assembler chooses rel8 or rel16 from the true span layout.
      if (i.op === "jmp" && i.operands[0]?.kind === "label" && !local.has(i.operands[0].label) &&
          i.encoding?.branchWidth === undefined) {
        trimmed = trimmed.replace(/^jmp\s+(?:near|short)\s+/, "jmp ");
      }
      return "    " + trimmed;
    })),
  ]);
  ctx.recordArtifact({kind: "casm-c-fragment", id, func: contract.name, ownerKind: "function",
    sourceFile: file, line, source, backend: "v2-fragment", compat: "verified-fragment"});
  return [`; #c-fragment-start ${id}`, ...lines, `; #c-fragment-end ${id}`];
}
