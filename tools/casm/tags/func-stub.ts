// func-stub.ts — annotation-only function stub: no asm emitted, only artifacts.
//
// Use this to name any known or speculative code address without rewriting the
// function body.  Prefix the name with '?' to mark it speculative.
//
// Format:
//   <func-stub>
//     <name>?some_fn</name>
//     <addr>0xLINEAR</addr>        ← linear (physical) address for near-call targets
//     <addr>0x0427:0x004A</addr>   ← seg:off for far-call targets (overlay dispatch)
//     <params>a, b</params>        ← optional, for artifact metadata
//     <note>description</note>
//   </func-stub>

import { registerTag, registerPreTag } from "../lib/registry.ts";
import { childVal, childOpt } from "../lib/ast.ts";
import { parameterLayout } from "../lib/stack-layout.ts";
import { stackParameterOffset } from "../lib/call-layout.ts";
import { parseWideParameter, layoutWideParameter } from "../lib/c-wide-parameter.ts";
import { explicitReturnAbi } from "../lib/context.ts";

registerPreTag("func-stub", (children, ctx) => {
  const name    = childVal(children, "name");
  const addrStr = childVal(children, "addr");

  const declaredParams = childOpt(children, "params");
  const declarations = (declaredParams ?? "").split(",").map(p => p.trim()).filter(Boolean);
  const layout = parameterLayout(name,declarations);
  if(layout.vectors.size)throw new Error(`${name}: near pointer vector stub ABI is not supported`);
  ctx.registerSignature(name,declaredParams === undefined ? undefined : declarations,childOpt(children,"return-type"),explicitReturnAbi(name,children));
  ctx.registerArgs(name, declaredParams===undefined ? undefined : layout.names, childOpt(children, "reg-args"),childOpt(children,"call-convention"));
  if (declaredParams !== undefined) {
    ctx.funcParamCounts.set(name, declaredParams.split(",").map(p => p.trim()).filter(Boolean).length);
  }

  if (addrStr.includes(":")) {
    if(ctx.funcCallLayouts.get(name)?.returnKind==="near")throw new Error(`${name}: near-call stub requires image address and <seg>, not far segment:offset`);
    // Far-call stub: seg:off format → store in farIndex for <call-named> dispatch
    ctx.farIndex.set(name, addrStr);
  } else {
    const linear = parseInt(addrStr, 16);
    // If the address is already below loadBase, treat it as an image offset directly.
    // Otherwise treat as linear address and convert to image offset.
    const imgOff = !ctx.moduleRelative && linear >= ctx.loadBase ? linear - ctx.loadBase : linear;
    ctx.funcIndex.set(name, imgOff);
    const segStr=childOpt(children,"seg");
    if(segStr!==undefined) {
      const seg=parseInt(segStr,16), off=imgOff-seg*16;
      if(!Number.isInteger(seg)||seg<0||off<0||off>0xFFFF)throw new Error(`${name}: <seg> gives out-of-range stub offset`);
      ctx.segIndex.set(name,seg);
    }
    // Don't override an existing linearIndex entry — <func> tags from routines
    // have verified names that should take priority over auto-generated stubs.
    if (!ctx.linearIndex.has(linear)) {
      ctx.linearIndex.set(linear, name);
    }
    const sizeStr = childOpt(children, "size");
    if (sizeStr) {
      const sz = sizeStr.startsWith("0x") ? parseInt(sizeStr, 16) : parseInt(sizeStr, 10);
      if (sz > 0) ctx.linearSizeIndex.set(linear, sz);
    }
  }
});

registerTag("func-stub", (children, ctx, _emitChildren) => {
  const name    = childVal(children, "name");
  const addrStr = childVal(children, "addr");
  const note    = childOpt(children, "note") ?? "";
  const paramStr = childOpt(children, "params") ?? "";
  const params   = paramStr.split(",").map(s => s.trim()).filter(Boolean);

  const isFar = addrStr.includes(":");
  const callLayout=ctx.funcCallLayouts.get(name);
  const farPointers=ctx.funcParamFarPointers.get(name)?.flatMap((pointer,i)=>{
    if (!pointer || !callLayout) return [];
    const bpOffset=stackParameterOffset(callLayout,i)!;
    return [{...pointer,stackBytes:4,stackSlots:2,bpOffset,offsetWord:bpOffset,segmentWord:bpOffset+2,pushOrder:["segment","offset"]}];
  });
  const names=parameterLayout(name,params).names;
  const wideParameters=ctx.funcParamTypes.get(name)?.flatMap((type,i)=>{
    if (!callLayout || !names[i] || type!=="int32"&&type!=="uint32") return [];
    return [layoutWideParameter(parseWideParameter(`${type}_t ${names[i]}`)!,callLayout,i)];
  });
  const pairMetadata={...(farPointers?.length?{farPointers}:{}),...(wideParameters?.length?{wideParameters}:{}),
    ...(farPointers?.length||wideParameters?.length?{returnStackBytes:callLayout!.cleanup==="callee"?callLayout!.stackBytes:0}:{})};

  if (isFar) {
    ctx.recordArtifact({
      kind:        "func",
      name,
      imageOffset: null,
      linearAddr:  null,
      farAddr:     addrStr,
      size:        0,
      params,
      registerArgs: ctx.funcRegisterArgs.get(name) ?? [],
      ...(ctx.funcCallLayouts.has(name) ? {callLayout:ctx.funcCallLayouts.get(name)} : {}),
      ...(ctx.funcReturnTypes.has(name) ? {returnType:ctx.funcReturnTypes.get(name)} : {}),
      ...(ctx.funcFarPointerReturns.has(name) ? {returnType:"far-pointer",farPointerReturn:ctx.funcFarPointerReturns.get(name)} : {}),
      ...(ctx.funcStructPairReturns.has(name) ? {returnType:"struct-pair",structPairReturn:ctx.funcStructPairReturns.get(name)} : {}),
      ...(ctx.funcNearPointerReturns.has(name) ? {returnType:"near-pointer",nearPointerReturn:ctx.funcNearPointerReturns.get(name)} : {}),
      ...(ctx.funcNearStructPointerReturns.has(name) ? {returnType:"near-pointer",nearStructPointerReturn:ctx.funcNearStructPointerReturns.get(name)} : {}),
      ...pairMetadata,
      ...(ctx.funcParamTypes.has(name) ? {parameterTypes:ctx.funcParamTypes.get(name)} : {}),
      locals:      [],
      notes:       note,
      refs:        [],
      speculative: name.startsWith("?"),
      stub:        true,
    });
  } else {
    const linear = parseInt(addrStr, 16);
    const imgOff = linear - ctx.loadBase;

    ctx.recordArtifact({
      kind:        "func",
      name,
      imageOffset: imgOff >= 0 ? imgOff : null,
      linearAddr:  linear,
      size:        0,
      params,
      registerArgs: ctx.funcRegisterArgs.get(name) ?? [],
      ...(ctx.funcCallLayouts.has(name) ? {callLayout:ctx.funcCallLayouts.get(name)} : {}),
      ...(ctx.funcReturnTypes.has(name) ? {returnType:ctx.funcReturnTypes.get(name)} : {}),
      ...(ctx.funcFarPointerReturns.has(name) ? {returnType:"far-pointer",farPointerReturn:ctx.funcFarPointerReturns.get(name)} : {}),
      ...(ctx.funcStructPairReturns.has(name) ? {returnType:"struct-pair",structPairReturn:ctx.funcStructPairReturns.get(name)} : {}),
      ...(ctx.funcNearPointerReturns.has(name) ? {returnType:"near-pointer",nearPointerReturn:ctx.funcNearPointerReturns.get(name)} : {}),
      ...(ctx.funcNearStructPointerReturns.has(name) ? {returnType:"near-pointer",nearStructPointerReturn:ctx.funcNearStructPointerReturns.get(name)} : {}),
      ...pairMetadata,
      ...(ctx.funcParamTypes.has(name) ? {parameterTypes:ctx.funcParamTypes.get(name)} : {}),
      locals:      [],
      notes:       note,
      refs:        [],
      speculative: name.startsWith("?"),
      stub:        true,
    });
  }

  // Pure annotation — emits nothing to asm
  return [];
});
