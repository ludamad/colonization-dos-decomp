// Call a function by name.
//
// The compiler resolves the name via ctx.funcIndex (near-call targets) or
// ctx.farIndex (far-call targets populated by <func-stub> with seg:off addr).
//
// Near-call targets use Borland large-model convention (push cs + call near).
// Far-call targets emit a direct far call (call word SEG:word OFF).
//
// Form 1 — inline args (pushed right-to-left, auto sp cleanup):
//   <call-named>
//     <name>get_sorted_pos</name>
//     <args>colony_index, base_ptr</args>
//     <dest>result</dest>
//   </call-named>
//
// Form 2 — block-push (manual push sequence, explicit sp-adj):
//   <call-named>
//     <name>get_sorted_pos</name>
//     <sp-adj>4</sp-adj>
//     <dest>result</dest>
//     push colony_index
//     push base_ptr
//   </call-named>
//
// Form 3 — named args (pushed in document order, auto sp cleanup):
//   <call-named>
//     <name>colony_owner_is_alive</name>
//     <colony_index>ax</colony_index>
//     <dest>result</dest>
//   </call-named>
//   Any child tag whose name is not a reserved key is a named argument.
//   Error if a named arg collides with a reserved key.
//
// If the name is not in either index, a hard error is thrown.
// Compile all .casm files together so the pre-phase can see all declarations.

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const RESERVED_KEYS = new Set(["name", "dest", "sp-adj", "args", "params", "far"]);

const callNamedHandler: TagHandler = (children, ctx, emitChildren) => {
  const funcName = childVal(children, "name");
  if(ctx.funcParamNearVectorTypes.has(funcName))throw new Error(`<call-named>: near pointer vector call ABI is not supported`);
  const dest     = childOpt(children, "dest");
  const argsRaw  = childOpt(children, "args") ?? childOpt(children, "params");
  const spAdj    = childOpt(children, "sp-adj");

  // Collect named args: child tags whose name is not a reserved key
  const namedArgs: { argName: string; value: string }[] = [];
  for (const c of children) {
    if (c.kind === "tag" && !RESERVED_KEYS.has(c.name)) {
      const line = c.children.find(x => x.kind === "line");
      const value = line && line.kind === "line" ? line.text.trim() : "";
      namedArgs.push({ argName: c.name, value });
    }
  }

  // Check far-call index first (overlay dispatch targets with seg:off stubs)
  const farAddr = ctx.farIndex.get(funcName);

  // Fall back to func index (image offsets from <func> tags)
  const imageOffset = farAddr ? undefined : ctx.funcIndex.get(funcName);
  if (!farAddr && imageOffset === undefined) {
    throw new Error(`<call-named>: unresolved function "${funcName}" — is it declared with <func><addr> or <func-stub><addr>?`);
  }

  // Check if func has a segment paragraph (enables far-call via seg:off)
  const segPara = imageOffset !== undefined ? ctx.segIndex.get(funcName) : undefined;

  // Explicit <far/> flag forces far-call emission when target has <seg>.
  // Without <far/>, same-segment calls use push cs + call near (Borland convention).
  const forceFar = childOpt(children, "far") !== undefined;
  const callerSeg = ctx.func ? ctx.segIndex.get(ctx.func.name) : undefined;
  const layout = ctx.funcCallLayouts.get(funcName);
  const trueNear = layout?.returnKind === "near";
  if (trueNear && (forceFar || farAddr || segPara === undefined || callerSeg === undefined || segPara !== callerSeg))
    throw new Error(`<call-named>: near callee '${funcName}' requires a known matching caller/target code segment`);
  if (layout?.cleanup === "callee" && spAdj !== undefined && Number(spAdj) !== 0)
    throw new Error(`<call-named>: '${funcName}' cleans its own stack arguments`);
  const checkAutoStackArgs = (count: number) => {
    if (!layout) return;
    if (layout.stackParameterBytes) throw new Error(`<call-named>: far-pointer callee '${funcName}' requires explicit offset/segment stack preparation`);
    if (layout.registers.length) throw new Error(`<call-named>: mixed/register callee '${funcName}' requires explicit register preparation (or C call)`);
    if (count!==layout.stackParamCount) throw new Error(`<call-named>: '${funcName}' expects ${layout.stackParamCount} stack arguments`);
  };
  const useFarCall = segPara !== undefined &&
    (forceFar || (callerSeg !== undefined && segPara !== callerSeg));

  const emitCall = (out: string[]) => {
    if (trueNear) {
      out.push(`    call 0x${imageOffset!.toString(16).toUpperCase()}`);
    } else if (farAddr) {
      const [seg, off] = farAddr.split(":");
      out.push(`    call word ${seg}:word ${off}`);
    } else if (useFarCall) {
      // Far call using segment paragraph from <func><seg>
      const off = imageOffset! - segPara! * 16;
      const segStr = `0x${segPara!.toString(16).padStart(4, "0").toUpperCase()}`;
      const offStr = `0x${off.toString(16).padStart(4, "0").toUpperCase()}`;
      out.push(`    call word ${segStr}:word ${offStr}`);
    } else {
      // Near call (push cs + call within same segment)
      const addrStr = `0x${imageOffset!.toString(16).toUpperCase()}`;
      out.push(`    push cs`);
      out.push(`    call ${addrStr}`);
    }
  };

  const out: string[] = [];

  if (namedArgs.length > 0 && !spAdj && argsRaw === undefined) {
    // Form 3: named args — push in document order, auto sp cleanup
    checkAutoStackArgs(namedArgs.length);
    for (const { value } of namedArgs) {
      const resolved = ctx.func ? ctx.func.subst(value) : value;
      out.push(`    push ${resolved}`);
    }
    emitCall(out);
    const adj = namedArgs.length * 2;
    if (adj > 0 && layout?.cleanup !== "callee") out.push(`    add sp, byte ${adj}`);
  } else if (argsRaw !== undefined) {
    // Form 1: inline args — push right-to-left, auto sp cleanup
    const args = argsRaw.split(",").map(s => s.trim()).filter(Boolean);
    checkAutoStackArgs(args.length);
    for (const arg of [...args].reverse()) {
      out.push(`    push ${ctx.func ? ctx.func.resolve(arg) : arg}`);
    }
    emitCall(out);
    const adj = args.length * 2;
    if (adj > 0 && layout?.cleanup !== "callee") out.push(`    add sp, byte ${adj}`);
  } else {
    // Form 2: block-push — manual push sequence, explicit sp-adj
    const body = bodyNodes(children, "name", "dest", "sp-adj", "far");
    out.push(...emitChildren(body, ctx));
    emitCall(out);
    const adj = spAdj ? parseInt(spAdj, 10) : 0;
    if (adj > 0 && layout?.cleanup !== "callee") out.push(`    add sp, byte ${adj}`);
  }

  if (dest && ctx.funcStructPairReturns.has(funcName))
    throw new Error(`<call-named>: struct-pair return from '${funcName}' requires explicit AX/DX handling`);
  if (dest && ctx.funcFarPointerReturns.has(funcName))
    throw new Error(`<call-named>: far-pointer return from '${funcName}' requires explicit AX/DX handling`);
  if (dest) {
    out.push(`    mov ${ctx.func ? ctx.func.resolve(dest) : dest}, ax`);
  }

  return out;
};

registerTag("call-named", callNamedHandler);
