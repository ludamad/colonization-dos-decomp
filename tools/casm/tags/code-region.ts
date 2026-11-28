// A measured, non-callable source region. It owns bytes without creating a
// function entry, calling convention, saved registers or frame.
import type { ASTNode } from "../lib/ast.ts";
import { bodyNodes } from "../lib/ast.ts";
import { FuncContext, type CodeRegionContext, type CodeRegionRegisterBinding, type CodeRegionWideRegisterBinding } from "../lib/context.ts";
import { registerPreTag, registerTag } from "../lib/registry.ts";

const METADATA = ["name", "addr", "size", "seg", "frame", "ds-contract", "scratch-regs", "flags-contract", "df-contract", "memory-contract", "reg-bindings", "wide-reg-bindings"] as const;

// The binding namespace must not masquerade as a C keyword, intrinsic or
// machine register. Match the frontend keywords and common fixed-width type
// aliases without importing the parser into tag metadata validation.
const RESERVED_BINDINGS = new Set(("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local int8_t uint8_t int16_t uint16_t int32_t uint32_t int64_t uint64_t bool true false NULL far near").split(" "));
const MACHINE_REGISTER_NAME = /^(?:[abcd][lhx]|[sd]i|[bs]p|[cdesfg]s|ip|flags|e(?:ax|bx|cx|dx|si|di|bp|sp|ip|flags)|r(?:ax|bx|cx|dx|si|di|bp|sp|ip))$/i;
const BYTE_REGS = new Set(["al", "bl", "cl", "dl"]);

function registerBindings(regionName: string, text: string | undefined, scratchRegs: readonly "ax"[]): readonly CodeRegionRegisterBinding[] {
  if (text === undefined) return [];
  if (scratchRegs.length) throw new Error(`${regionName}: register bindings cannot coexist with scratch registers`);
  const result: CodeRegionRegisterBinding[] = [];
  const names = new Set<string>(), parentRegs = new Set<string>();
  for (const declaration of text.split(",")) {
    const matched = /^\s*(uint8|uint16)_t\s+([A-Za-z_]\w*)\s*=\s*(al|bl|cl|dl|ax|bx|cx|dx|si|di)\s*:\s*(in|out|inout)\s*$/.exec(declaration);
    if (!matched) throw new Error(`${regionName}: invalid <reg-bindings> declaration '${declaration.trim()}'`);
    const [, type, name, register, mode] = matched;
    if (name === regionName || RESERVED_BINDINGS.has(name) || MACHINE_REGISTER_NAME.test(name) || /^dos_|^__|^_[A-Z]/.test(name))
      throw new Error(`${regionName}: reserved register binding name '${name}'`);
    if (names.has(name)) throw new Error(`${regionName}: duplicate register binding name '${name}'`);
    if ((type === "uint8") !== BYTE_REGS.has(register))
      throw new Error(`${regionName}: register binding width does not match '${register}'`);
    const parent = BYTE_REGS.has(register) ? `${register[0]}x` : register;
    if (parentRegs.has(parent)) throw new Error(`${regionName}: register binding aliases parent word register '${parent}'`);
    names.add(name);
    parentRegs.add(parent);
    result.push({name, type: type as CodeRegionRegisterBinding["type"], register: register as CodeRegionRegisterBinding["register"], mode: mode as CodeRegionRegisterBinding["mode"]});
  }
  return result;
}

/** Wide pairs share the same namespace and physical parents as ordinary
 * scalar bindings. A word pair's order is high:low, as in DX:AX. */
function wideRegisterBindings(regionName:string,text:string|undefined,scratchRegs:readonly "ax"[],
    scalarBindings:readonly CodeRegionRegisterBinding[]):readonly CodeRegionWideRegisterBinding[] {
  if(text===undefined)return [];
  if(scratchRegs.length)throw new Error(`${regionName}: register bindings cannot coexist with scratch registers`);
  const result:CodeRegionWideRegisterBinding[]=[];
  const names=new Set(scalarBindings.map(b=>b.name));
  const parentRegs=new Set(scalarBindings.map(b=>BYTE_REGS.has(b.register)?b.register[0]+"x":b.register));
  for(const declaration of text.split(",")) {
    const matched=/^\s*uint32_t\s+([A-Za-z_]\w*)\s*=\s*(ax|bx|cx|dx|si|di)\s*:\s*(ax|bx|cx|dx|si|di)\s*:\s*(in|out|inout)\s*$/.exec(declaration);
    if(!matched)throw new Error(`${regionName}: invalid <wide-reg-bindings> declaration '${declaration.trim()}'`);
    const [,name,high,low,mode]=matched;
    if(name===regionName||RESERVED_BINDINGS.has(name)||MACHINE_REGISTER_NAME.test(name)||/^dos_|^__|^_[A-Z]/.test(name))
      throw new Error(`${regionName}: reserved register binding name '${name}'`);
    if(names.has(name))throw new Error(`${regionName}: duplicate register binding name '${name}'`);
    if(high===low||parentRegs.has(high)||parentRegs.has(low))
      throw new Error(`${regionName}: wide register binding aliases a physical word register`);
    names.add(name);parentRegs.add(high);parentRegs.add(low);
    result.push({name,type:"uint32",highRegister:high as CodeRegionWideRegisterBinding["highRegister"],
      lowRegister:low as CodeRegionWideRegisterBinding["lowRegister"],mode:mode as CodeRegionWideRegisterBinding["mode"]});
  }
  return result;
}

/** Validate the expanded source tree before generic pre-handlers can treat
 * a nested region as a declaration. Some other tags ignore unknown children,
 * so an emit-only check could silently drop a misplaced region. */
export function validateCodeRegionPlacement(nodes: ASTNode[], nested = false): void {
  for (const node of nodes) {
    if (node.kind !== "tag") continue;
    if (node.name === "code-region" && nested)
      throw new Error(`nested code region is not supported at line ${node.lineNum}`);
    // C source lines are not structural tags; any invalid nested tag in them
    // is rejected by the owning region/function C handler.
    if (node.name !== "c") validateCodeRegionPlacement(node.children, true);
  }
}

export function parseCodeRegion(children: ASTNode[]): CodeRegionContext {
  const fields = new Map<string, string>();
  for (const child of children) {
    if (child.kind !== "tag") {
      // Scope-moving assembler directives are owned exclusively by the tag
      // emitter; retaining ordinary raw instructions is intentional.
      if (/^\s*(?:span|endspan|region|endregion|org)\b/i.test(child.text))
        throw new Error("<code-region>: raw scope directives are not supported inside a region");
      continue;
    }
    if (child.name === "c") {
      if (child.children.some(node => node.kind !== "line"))
        throw new Error("<code-region>: C fragments must contain only source lines");
      continue;
    }
    if (!METADATA.some(name => name === child.name))
      throw new Error(`<code-region>: unsupported nested tag <${child.name}>`);
    if (fields.has(child.name) || child.children.length !== 1 || child.children[0].kind !== "line")
      throw new Error(`<code-region>: <${child.name}> requires one unique scalar value`);
    fields.set(child.name, child.children[0].text.trim());
  }
  const required = (key: typeof METADATA[number]): string => {
    const val = fields.get(key);
    if (!val) throw new Error(`<code-region>: missing required <${key}>`);
    return val;
  };
  const name = required("name");
  if (!/^[A-Za-z_]\w*$/.test(name)) throw new Error("<code-region>: invalid region name");
  const hex = (key: "addr" | "seg"): number => {
    const val = required(key);
    if (!/^(?:0x)?[0-9a-f]+$/i.test(val)) throw new Error(`${name}: <${key}> requires a hexadecimal value`);
    const number = Number.parseInt(val, 16);
    if (!Number.isSafeInteger(number)) throw new Error(`${name}: invalid <${key}> value`);
    return number;
  };
  const imageOffset = hex("addr"), segment = required("seg") === "unknown" ? null : hex("seg");
  const sizeText = required("size"), byteSize = Number(sizeText);
  if (!/^\d+$/.test(sizeText) || !Number.isSafeInteger(byteSize) || byteSize < 1)
    throw new Error(`${name}: <size> requires a positive decimal byte count`);
  if (!Number.isSafeInteger(imageOffset + byteSize)) throw new Error(`${name}: code region extent is not representable`);
  if (segment !== null && (segment > 0xffff || imageOffset < segment * 16 || imageOffset + byteSize > segment * 16 + 0x10000))
    throw new Error(`${name}: code region crosses its declared 16-bit code segment`);
  if (required("frame") !== "none") throw new Error(`${name}: code regions require <frame>none</frame>`);
  const dsContract = required("ds-contract");
  if (dsContract !== "direct" && dsContract !== "unknown")
    throw new Error(`${name}: <ds-contract> requires direct or unknown`);
  const scratch = fields.get("scratch-regs");
  if (scratch !== undefined && scratch !== "ax")
    throw new Error(`${name}: <scratch-regs> accepts only ax (omit for no scratch registers)`);
  const scratchRegs: readonly "ax"[] = scratch === "ax" ? ["ax"] : [];
  const flags = fields.get("flags-contract");
  if (flags !== undefined && flags !== "dead")
    throw new Error(`${name}: <flags-contract> accepts only dead (omit to preserve flags)`);
  const direction = fields.get("df-contract");
  if(direction!==undefined&&direction!=="clear"&&direction!=="establish-clear")
    throw new Error(`${name}: <df-contract> accepts clear or establish-clear (omit to preserve DF)`);
  const dfContract = direction??"preserve";
  const memory = fields.get("memory-contract");
  if (memory !== undefined && memory !== "ordinary")
    throw new Error(`${name}: <memory-contract> accepts only ordinary (omit for unspecified memory)`);
  const flagsContract = flags === "dead" ? "dead" : "preserve";
  const memoryContract = memory === "ordinary" ? "ordinary" : "unspecified";
  const regBindings = registerBindings(name, fields.get("reg-bindings"), scratchRegs);
  const wideBindings=wideRegisterBindings(name,fields.get("wide-reg-bindings"),scratchRegs,regBindings);
  if (regBindings.length || wideBindings.length || direction!==undefined) {
    const body = bodyNodes(children, ...METADATA);
    if (body.filter(node => node.kind === "tag" && node.name === "c").length !== 1 ||
        body.some(node => node.kind === "line" && !/^\s*(?:;.*)?$/.test(node.text)))
      throw new Error(`${name}: register bindings and DF contracts require exactly one direct C body and no raw instructions`);
  }
  return {name, imageOffset, byteSize, segment, dsContract, scratchRegs, flagsContract, dfContract, memoryContract, regBindings, wideBindings};
}

registerPreTag("code-region", (children, ctx) => {
  const region = parseCodeRegion(children);
  if (ctx.codeRegionDeclarations.has(region.name)) throw new Error(`duplicate code region '${region.name}'`);
  ctx.codeRegionDeclarations.set(region.name, region);
});

registerTag("code-region", (children, ctx, emitChildren) => {
  const region = parseCodeRegion(children);
  if (ctx.func || ctx.codeRegion || ctx.currentSemanticScope())
    throw new Error(`${region.name}: nested code region is not supported`);
  // Validate against all pre-phase function/stub symbols, not the subset of
  // declarations encountered earlier in emission order.
  ctx.validateCodeRegions();
  ctx.codeRegion = region;
  ctx.func = new FuncContext(region.name, [], [], 0, "", false);
  try {
    const body = emitChildren(bodyNodes(children, ...METADATA), ctx);
    ctx.recordArtifact({kind: "casm-code-region", name: region.name, declaredOffset: region.imageOffset,
      declaredSize: region.byteSize, segment: region.segment, frame: "none", dsContract: region.dsContract,
      scratchRegs: region.scratchRegs, flagsContract: region.flagsContract, memoryContract: region.memoryContract,
      ...(region.dfContract!=="preserve"?{dfContract:region.dfContract}:{}),
      regBindings: region.regBindings, ...(region.wideBindings.length?{wideBindings:region.wideBindings}:{})});
    return [`    REGION ${region.name}, 0x${region.imageOffset.toString(16)}, ${region.byteSize}`,
      ...body, `    ENDREGION ${region.name}`];
  } finally {
    // No frame or region-local proof may escape the region, even on failure.
    ctx.func = null;
    ctx.codeRegion = null;
  }
});
