// <func>
//   <name>sorted_list_reindex</name>
//   <addr>0x0902C</addr>          ; image offset (hex)
//   <size>140</size>              ; expected byte count (checked by basm ENDSPAN)
//   <params>colony_index, base_ptr</params>
//   <locals>result, i</locals>   ; optional
//   <seg>0x0D1D</seg>            ; optional segment paragraph (enables far-call resolution)
//   <note>description text</note> ; optional, goes into artifact only
//   <see><name>get_sorted_pos</name><addr>0x8EA2</addr></see>  ; optional refs
//   ; --- body (includes push si, pop si, leave, retf, nop explicitly) ---
//   ... raw asm + nested tags ...
// </func>
//
// Emits: SPAN, prologue, body, ENDSPAN
// Prologue: enter N,0 (if <locals>) or push bp; mov.r bp, sp (otherwise).
// <frame-prologue>sub-byte|sub-word</frame-prologue> selects an equivalent
// explicit subtraction allocating precisely the declared local frame.
// Body is fully explicit — push si, pop si, leave, retf, nop are written by the user.

import { rawSuccessorFacts } from "../lib/v2/func_fragment_bridge.ts";
import { fragmentLiveness } from "../lib/v2/fragment.ts";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { lanesOfReg, isReg16, isReg8, type RegLane } from "../lib/v2/x86_table.ts";
import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes, type TagNode } from "../lib/ast.ts";
import { FuncContext, explicitReturnAbi } from "../lib/context.ts";
import { parameterLayout, splitFrameDeclarations } from "../lib/stack-layout.ts";
import { classifyRawWideExportConsumer } from "../lib/c-raw-wide-consumer.ts";
import { classifyRawDelimiterFlagConsumer } from "../lib/c-bounded-delimiter-adapter.ts";
import { classifyRawFlagsConsumer } from "../lib/c-raw-flags-consumer.ts";
import { collectDirectRawGotoLabels, rawGotoTargetsForIsland } from "../lib/c-raw-goto-targets.ts";
import { precedingRawBXFrameWordOffset } from "../lib/c-raw-bx-cache.ts";
import { analyzeRawScaledIndexFacts } from "../lib/c-raw-scaled-index.ts";
import { registerTag, registerPreTag } from "../lib/registry.ts";

// Tags that are metadata parameters of <func>, excluded from body emission.
// <overlay> names the VROOMM overlay segment; <thunk> gives the dispatcher image offset.
const PARAM_TAGS = new Set([
  "name","addr","size","seg","params","locals","returns","note","see","no-prologue",
  "overlay","thunk","reg-args","save-regs","spill-args","reg-locals","raw-reg-locals","return-type","return-abi","call-convention","far-offset-cache","frame-prologue","compact",
]);

const funcHandler: TagHandler = (children, ctx, emitChildren) => {
  const name      = childVal(children, "name");
  const addrStr   = childOpt(children, "addr");
  if (!addrStr) throw new Error(`<func name="${childOpt(children, "name") ?? "?"}">: missing required <addr>`);
  const sizeStr   = childOpt(children, "size") ?? "0";
  const paramStr  = childOpt(children, "params") ?? "";
  const localStr  = childOpt(children, "locals") ?? "";
  // If locals is a pure number, treat as byte count (anonymous local space).
  const isNumericLocals = /^\d+$/.test(localStr.trim()) && localStr.trim() !== "";
  const numericLocals = isNumericLocals ? parseInt(localStr.trim(), 10) : 0;
  const size        = parseInt(sizeStr, 10);
  const params      = splitFrameDeclarations(paramStr).map((p,i)=>{
    const inheritedFar=ctx.funcParamFarPointers.get(name)?.[i];
    if(inheritedFar && /^[A-Za-z_]\w*$/.test(p)) return `${inheritedFar.target.kind==="struct" ? `struct ${inheritedFar.target.structName}` : `${inheritedFar.target.type}_t`} far *${p}`;
    const inherited = ctx.funcParamTypes.get(name)?.[i];
    const inheritedEnum = ctx.funcParamEnumTypes.get(name)?.[i];
    const inheritedStruct = ctx.funcParamStructTypes.get(name)?.[i];
    if (inheritedStruct && /^[A-Za-z_]\w*$/.test(p)) return `struct ${inheritedStruct} *${p}`;
    if (inheritedEnum && /^[A-Za-z_]\w*$/.test(p)) return `enum ${inheritedEnum} ${p}`;
    return inherited && /^[A-Za-z_]\w*$/.test(p) ? `${inherited}_t ${p}` : p;
  });
  const locals      = isNumericLocals ? [] : splitFrameDeclarations(localStr);

  // <addr>overlay</addr>: function lives in a VROOMM overlay segment — no fixed image offset.
  // The <thunk> value is the dispatch stub offset (a separate function, not this one's address).
  const isOverlay = addrStr === "overlay";
  const thunkStr  = childOpt(children, "thunk");
  const imageOffset = isOverlay ? NaN : parseInt(addrStr, 16);

  const returnsVar = childOpt(children, "returns") ?? "";
  const noPrologue = children.some(c => c.kind === "tag" && c.name === "no-prologue");
  const savedRegs = (childOpt(children, "save-regs") ?? "").split(",").map(r => r.trim()).filter(Boolean);
  if (new Set(savedRegs).size !== savedRegs.length || savedRegs.some(r => !["si","di"].includes(r)))
    throw new Error(`${name}: <save-regs> must list distinct SI/DI registers in push order`);
  const spillArgs = (childOpt(children, "spill-args") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  const registerLocals = (childOpt(children, "reg-locals") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  const rawRegisterLocals = (childOpt(children, "raw-reg-locals") ?? "").split(",").map(p => p.trim()).filter(Boolean);
  // Wide array metadata is new to complete modern C bodies; the mixed
  // and legacy fragment profiles retain their original frame grammar.
  const executable = bodyNodes(children, ...PARAM_TAGS).filter(n => n.kind !== "line" || !n.text.trim() || !n.text.trim().startsWith(";"));
  const meaningful = executable.filter(n => n.kind !== "line" || n.text.trim());
  const modernCBody = meaningful.length === 1 && meaningful[0].kind === "tag" && meaningful[0].name === "c" &&
    /^\s*\/\*\s*@casm-backend\s+v2\s*\*\//.test(meaningful[0].children.map(n => n.kind === "line" ? n.text : "").join("\n"));
  ctx.func = new FuncContext(name, params, locals, numericLocals, returnsVar, !noPrologue, savedRegs, ctx.funcRegisterArgs.get(name) ?? [], spillArgs, registerLocals,ctx.funcReturnTypes.get(name),ctx.funcCallLayouts.get(name),ctx.funcFarPointerReturns.get(name),rawRegisterLocals,ctx.funcStructPairReturns.get(name), modernCBody);
  const compactMode = childOpt(children, "compact");
  if (compactMode !== undefined) {
    if (compactMode !== "v2") throw new Error(`${name}: <compact> only supports 'v2', got '${compactMode}'`);
    ctx.func.compactV2 = true;
  }
  for (const [i,param] of ctx.func.params.entries()) {
    const signature = ctx.funcParamFunctionPointers.get(name)?.[i];
    if (signature) ctx.func.functionPointers.set(param,signature);
  }
  for(const local of [...ctx.func.params,...ctx.func.locals,...ctx.func.registerLocals.keys(),...ctx.func.rawRegisterLocals.keys()])
    ctx.checkWideDSCounterLocalName(local);
  const framePrologueTags = children.filter((c): c is TagNode => c.kind === "tag" && c.name === "frame-prologue");
  const framePrologue = childOpt(children, "frame-prologue");
  if (framePrologueTags.length && (framePrologueTags.length !== 1 ||
      framePrologueTags[0].children.length !== 1 || framePrologueTags[0].children[0].kind !== "line" ||
      (framePrologue !== "sub-byte" && framePrologue !== "sub-word")))
    throw new Error(`${name}: <frame-prologue> requires a single sub-byte or sub-word value`);
  if (framePrologue !== undefined) {
    const bytes = ctx.func.localBytes();
    const limit = framePrologue === "sub-byte" ? 0x7F : 0x7FFF;
    if (noPrologue || isOverlay || localStr.trim() === "" || !Number.isInteger(bytes) || bytes < 1 || bytes > limit)
      throw new Error(`${name}: <frame-prologue> ${framePrologue} requires a positive allocated local frame of at most ${limit} bytes in a framed non-overlay function`);
  }
  for (const frameName of [...ctx.func.params, ...ctx.func.locals, ...ctx.func.registerLocals.keys(), ...ctx.func.rawRegisterLocals.keys()]) {
    if (ctx.enumConstants.has(frameName)) throw new Error(`${name}: frame variable '${frameName}' shadows an enum constant (shadowing not yet supported)`);
  }
  for (const scalar of [...ctx.func.parameterScalars(), ...ctx.func.stackScalars()]) {
    if (scalar.enumName && !ctx.enumIndex.has(scalar.enumName))
      throw new Error(`${name}: unknown enum type '${scalar.enumName}' for '${scalar.name}'`);
  }
  for (const pointer of ctx.func.nearStructPointers()) {
    if (!ctx.structIndex.has(pointer.structName))
      throw new Error(`${name}: unknown struct type '${pointer.structName}' for '${pointer.name}'`);
  }

  // Collect annotation children before emitting body
  let notes = "";
  const refs: Array<{ name: string; addr: string }> = [];
  const overlayName = childOpt(children, "overlay") ?? "";
  for (const c of children) {
    if (c.kind !== "tag") continue;
    if (c.name === "note") {
      const line = c.children.find(x => x.kind === "line");
      notes = line?.kind === "line" ? line.text.trim() : "";
    }
    if (c.name === "see") {
      refs.push({
        name: childOpt(c.children, "name") ?? "",
        addr: childOpt(c.children, "addr") ?? "",
      });
    }
  }

  // Draft annotations must not change executable adjacency, raw-boundary
  // proofs, generated frames or complete-body detection.
  const directBody = bodyNodes(children, ...PARAM_TAGS);
  const drafts = directBody.filter(node => node.kind === "tag" && node.name === "c-draft");
  for (const draft of drafts) emitChildren([draft], ctx);
  const body = directBody.filter(node => !drafts.includes(node));
  if(ctx.func.nearPointerVectors().length&&(isOverlay||body.filter(n=>n.kind==="tag"||!!n.text.replace(/;.*/,"").trim()).length!==1||!body.some(n=>n.kind==="tag"&&n.name==="c")))
    throw new Error(`${name}: near pointer vector requires a complete C body`);
  const firstBody=body.find(node=>node.kind==="tag"||node.kind==="line"&&
    !!node.text.trim()&&!node.text.trim().startsWith(";"));
  ctx.func.entryC=!isOverlay&&firstBody?.kind==="tag"&&firstBody.name==="c";
  const cacheMetadata=children.filter(node=>node.kind==="tag"&&node.name==="far-offset-cache");
  if(cacheMetadata.length) {
    const meaningful=body.filter(node=>node.kind==="tag"||node.text.trim()&&!node.text.trim().startsWith(";"));
    if(cacheMetadata.length!==1||isOverlay||noPrologue||meaningful.length!==1||!ctx.func.entryC)
      throw new Error(`${name}: <far-offset-cache> requires a framed single complete C body`);
    if(ctx.func.rawRegisterLocals.size)
      throw new Error(`${name}: <far-offset-cache> cannot coexist with raw register imports`);
    for(const entry of (childOpt(children,"far-offset-cache")??"").split(",")) {
      const match=/^\s*([A-Za-z_]\w*)\s*=\s*(si|di)\s*$/.exec(entry);
      if(!match||ctx.func.farParameterCacheHints.has(match[1]))
        throw new Error(`${name}: <far-offset-cache> requires distinct parameter=si/di allocations`);
      const reg=match[2] as "si"|"di";
      if(!ctx.func.farPointers().some(p=>p.name===match[1])||!savedRegs.includes(reg)||
         ctx.func.splitRegisterReserved(reg)||[...ctx.func.registerLocals.values(), ...ctx.func.incomingRegs.values(),
           ...ctx.func.farParameterCacheHints.values()].includes(reg))
        throw new Error(`${name}: far parameter cache requires a typed far parameter and free saved SI/DI register`);
      ctx.func.farParameterCacheHints.set(match[1],reg);
    }
  }

  const emitBody = () => {
    // A raw import is a storage contract for each direct C island. Raw
    // instructions own the values between islands; no proof crosses them.
    const imports=ctx.func!.rawRegisterLocals.size!==0;
    const rawGotoLabels=isOverlay?new Map():collectDirectRawGotoLabels(body,name);
    const rawScaledIndexFacts=isOverlay?new Map():analyzeRawScaledIndexFacts(body,ctx.func!.framed,ctx.enumConstants);
    const rawInstruction=(node:typeof body[number]|undefined):boolean=>
      node?.kind==="line"&&/^[A-Za-z][\w.]*\s+[^;\s]/.test(node.text.trim())&&
      !/^(?:db|dw|dd|dq|dt|times|align|org|span|endspan)\b/i.test(node.text.trim());
    const significant=(node:typeof body[number])=>node.kind==="tag"||!!node.text.replace(/;.*/, "").trim();
    const entireBody=body.filter(significant);
    // Compute a may-live lane set at every raw/C node. Unknown instructions
    // are opaque observers; a proven write kills only the written lanes.
    const fn = ctx.func!;
    const bindingLanes = new Map([...fn.rawRegisterLocals].filter(([,r])=>isReg16(r)||isReg8(r))
      .map(([name,r])=>[name,lanesOfReg(r as Parameters<typeof lanesOfReg>[0])]));
    const allLanes = [...new Set([...bindingLanes.values()].flat())];
    const rawLabels = new Map<string,number>();
    const numericLabels = new Map<number,number>();
    const ambiguousAddresses=new Set<number>();
    for(const [i,n] of body.entries()) if(n.kind==="line") {
      const m=/^\s*(\.?[A-Za-z_]\w*):\s*(?:;.*)?$/.exec(n.text);if(m)rawLabels.set(m[1].replace(/^\./,""),i);
      const address=/;\s*(?:\+)?0x([\da-f]+)\b/i.exec(n.text);
      if(address && n.text.replace(/;.*/,"").trim()){
        const offset=parseInt(address[1],16);
        if(numericLabels.has(offset)){numericLabels.delete(offset);ambiguousAddresses.add(offset);}
        else if(!ambiguousAddresses.has(offset))numericLabels.set(offset,i);
      }
    }
    const live=body.map(()=>new Set<RegLane>());
    const at=(i:number)=>i<body.length?[...live[i]]:allLanes;
    const target=(name:string)=>{const i=/^0x[\da-f]+$/i.test(name)?numericLabels.get(Number(name)):rawLabels.get(name.replace(/^\./,""));return i===undefined?allLanes:at(i);};
    const reads=(text:string)=>[...text.matchAll(/\b(?:ax|bx|cx|dx|si|di|al|ah|bl|bh|cl|ch|dl|dh)\b/gi)]
      .flatMap(m=>lanesOfReg(m[0].toLowerCase() as Parameters<typeof lanesOfReg>[0])).filter(l=>allLanes.includes(l));
    const parsed = body.map(n=>{if(n.kind!=="tag"||n.name!=="c"||n.children.some(c=>c.kind!=="line"))return undefined;
      try{return parseV2Function("void __raw_flow(){\n"+n.children.map(c=>c.kind==="line"?c.text:"").join("\n").replace(/\/\*[\s\S]*?\*\/|\/\/[^\r\n]*/g," ")+"\n}").func.body;}
      catch{return undefined;}});
    if(imports) {
      let changed=true;while(changed){changed=false;for(let i=body.length-1;i>=0;i--){
        const n=body[i];let incoming:RegLane[];const out=at(i+1);
        if(n.kind==="tag") incoming=parsed[i]?[...fragmentLiveness(parsed[i]!,bindingLanes,out,target).entry]:allLanes;
        else {
          const text=n.text.replace(/;.*/,"").trim().toLowerCase();
          const m=/^([a-z]+)(?:\.r)?(?:\s+(.*))?$/.exec(text);
          if(!text||/^\.?[a-z_]\w*:$/.test(text))incoming=out;
          else if(!m)incoming=allLanes;
          else {
            const [,op,args=""]=m;
            const ret=/^(ret|retf)$/.test(op)&&Number(args||0)===fn.returnStackBytes&&op===(fn.callLayout.returnKind==="near"?"ret":"retf");
            if(ret&&fn.returnType)incoming=allLanes.filter(l=>!["al","ah","bl","bh","cl","ch","dl","dh"].includes(l)||
              fn.returnType!=="void"&&lanesOfReg("ax").includes(l)||["int32","uint32"].includes(fn.returnType??"")&&lanesOfReg("dx").includes(l));
            else if(op==="jmp"||/^j(?:[a-z]+)$/.test(op)) {
              const dest=/^(?:(?:short|near)\s+)?(\.?[a-z_]\w*|0x[\da-f]+)$/.exec(args);
              incoming=dest?[...target(dest[1]),...(op==="jmp"?[]:out),...(op==="jcxz"?reads("cx"):[])]:allLanes;
            } else if(op==="call") {
              const far=/^(?:word\s+)?(0x[\da-f]+)\s*:\s*(?:word\s+)?(0x[\da-f]+)$/.exec(args);
              const callee=far&&[...ctx.farIndex].find(([,addr])=>addr.split(":").map(x=>parseInt(x,16)).join(":")===far.slice(1).map(Number).join(":"))?.[0];
              if(callee&&ctx.funcParamCounts.has(callee)) {
                const regs=ctx.funcCallLayouts.get(callee)?.registers??ctx.funcRegisterArgs.get(callee)??[];
                incoming=[...out.filter(l=>!["al","ah","bl","bh","cl","ch","dl","dh"].includes(l)),...reads(regs.join(" "))];
              } else incoming=allLanes;
            } else if(["mov","lea","pop","push","cmp","test","add","sub","xor","and","or","inc","dec","nop","leave"].includes(op)) {
              const [d,r=""]=args.split(",").map(x=>x.trim());
              const direct=d&&(isReg16(d)||isReg8(d))?lanesOfReg(d):[];
              const overwrite=(["mov","lea","pop"].includes(op)||["sub","xor"].includes(op)&&d===r)&&direct.length;
              incoming=overwrite?[...out.filter(l=>!direct.includes(l)),...(["sub","xor"].includes(op)&&d===r?[]:reads(r??""))]:[...out,...reads(args)];
            } else incoming=allLanes;
          }
        }
        const next=new Set(incoming);if(next.size!==live[i].size||[...next].some(l=>!live[i].has(l))){live[i]=next;changed=true;}
      }}
    }
    let rawBoundary = false, seenC = false;
    const lines: string[] = [];
    for (const [index,node] of body.entries()) {
      if (node.kind === "line") {
        rawBoundary ||= rawInstruction(node);
      } else if (node.name === "c") {
        seenC = true;
        // The C handler verifies an explicit import-free island before
        // permitting a fragment without its usual raw prefix.
        ctx.func!.rawRegisterEntryC = imports&&rawBoundary;
        ctx.func!.rawFrameEntryC = rawBoundary;
        rawBoundary = false;
        // Stronger than a raw import: the export needs both an immediately
        // adjacent raw prefix and raw consumer, ignoring only comments.
        const previous=body.slice(0,index).reverse().find(significant);
        const following=body.slice(index+1).find(significant);
        ctx.func!.rawByteLaneExportBoundary=!isOverlay&&rawInstruction(previous)&&rawInstruction(following);
        const fn=ctx.func!;
        const fallthrough=at(index+1);
        fn.rawCallDeadRegs = new Set([...fn.rawRegisterLocals.values()].filter(r=>isReg16(r)&&!lanesOfReg(r).some(l=>fallthrough.includes(l))));
        fn.rawDelimiterFlagConsumer=fn.rawByteLaneExportBoundary&&following?.kind==="line"?
          classifyRawDelimiterFlagConsumer(following.text):undefined;
        fn.rawFlagsConsumer=isOverlay?"unknown":classifyRawFlagsConsumer(body.slice(index+1),{
          terminalReturn:{kind:fn.callLayout.returnKind,stackBytes:fn.returnStackBytes,flagsABI:"none"}});
        fn.privateFrameEntryC = !isOverlay && fn.framed && !fn.rawRegisterLocals.size && entireBody[0] === node;
        fn.completeCBody=!isOverlay&&entireBody.length===1&&entireBody[0]===node;
        fn.rawGotoTargets=isOverlay?new Map():rawGotoTargetsForIsland(body,index,rawGotoLabels);
        if(imports)rawSuccessorFacts.set(fn,{fallthrough,edges:new Map([...fn.rawGotoTargets.values()].map(t=>[t.rawLabel,target(t.rawLabel)]))});
        fn.rawBXFrameWordOffset=isOverlay?undefined:precedingRawBXFrameWordOffset(body.slice(0,index));
        fn.rawScaledIndexFacts=rawScaledIndexFacts.get(index)??[];
        fn.rawWideExportConsumer=isOverlay?undefined:classifyRawWideExportConsumer(body.slice(index+1),{
          returnType:fn.returnType,returnKind:fn.callLayout.returnKind,returnStackBytes:fn.returnStackBytes,
          framed:fn.framed,savedRegs:fn.savedRegs,localBytes:fn.localBytes(),spilledArgCount:fn.spilledArgs.length,
        });
      } else {
        // A nested tag is not an explicit raw instruction boundary.
        rawBoundary = false;
        ctx.func!.rawCallDeadRegs = new Set();
      }
      lines.push(...emitChildren([node], ctx));
      ctx.func!.rawByteLaneExportBoundary=false;
      ctx.func!.rawCallDeadRegs=undefined;
      rawSuccessorFacts.delete(ctx.func!);
      ctx.func!.rawWideExportConsumer=undefined;
      ctx.func!.rawDelimiterFlagConsumer=undefined;
      ctx.func!.rawFlagsConsumer="unknown";
      ctx.func!.rawGotoTargets=new Map();
      ctx.func!.rawBXFrameWordOffset=undefined;
      ctx.func!.rawScaledIndexFacts=[];
      ctx.func!.completeCBody=false;
      ctx.func!.privateFrameEntryC=false;
    }
    if (imports&&!seenC)
      throw new Error(`${name}: <raw-reg-locals> requires a direct C fragment after raw instructions`);
    return lines;
  };
  if (isOverlay && ctx.func.rawRegisterLocals.size)
    throw new Error(`${name}: <raw-reg-locals> requires a non-overlay mixed body`);

  let out: string[];
  if (isOverlay) {
    // Overlay function: no SPAN/ENDSPAN/prologue — body is commentary only.
    out = [
      ``,
      `; ── ${name}(${params.join(", ")}) [overlay: ${overlayName}${thunkStr ? `, thunk=0x${thunkStr}` : ""}]`,
      ...emitBody(),
      ``,
    ];
  } else {
    // Borland convention: <locals> → enter N,0; otherwise push bp; mov bp, sp
    const localBytes = ctx.func.localBytes();
    const offComment = `; 0x${imageOffset.toString(16).padStart(5, "0")}`;
    const useEnter = localStr.trim() !== "";
    const prologue = framePrologue !== undefined
      ? [`    push bp                                              ${offComment}`, `    mov.r bp, sp`,
         `    sub sp, ${framePrologue === "sub-byte" ? "byte" : "word"} ${localBytes}`]
      : useEnter
      ? [`    enter 0x${localBytes.toString(16).padStart(4, "0")}, 0x00                                   ${offComment}`]
      : [`    push bp                                              ${offComment}`, `    mov.r bp, sp`];

    // Measure compiler-generated entry instructions separately from C
    // expression/body code. Attribute them to a single C body only when
    // the function has no competing raw instructions except trailing NOP padding.
    const frameLines = [
      ...(noPrologue ? [] : prologue),
      ...ctx.func.spilledArgs.map(s => `    push ${s.register}`),
      ...savedRegs.map(r => `    push ${r}`),
    ];
    const meaningful = body.filter(node => node.kind === "tag" ||
      !!node.text.replace(/;.*/, "").trim());
    const singleCBodyCandidate = meaningful[0]?.kind === "tag" && meaningful[0].name === "c" && !ctx.func.rawRegisterLocals.size &&
      meaningful.slice(1).every(node => node.kind === "line" &&
        /^nop$/i.test(node.text.replace(/;.*/, "").trim()));
    const frameId = ctx.artifacts.length;
    if (frameLines.length) {
      ctx.recordArtifact({kind:"casm-generated-frame", id:frameId, func:name,
        singleCBody:false, frameKind:noPrologue?"register-saves":framePrologue??(useEnter?"enter":"push-bp"),
        savedRegs, spilledRegs:ctx.func.spilledArgs.map(s=>s.register)});
    }
    const measuredFrame = frameLines.length ?
      [`; #generated-frame-start ${frameId}`, ...frameLines, `; #generated-frame-end ${frameId}`] : [];
    const emittedBody=emitBody();
    if(frameLines.length&&singleCBodyCandidate) {
      const spans=ctx.artifacts.slice(frameId+1).filter(a=>a.kind==="casm-c-fragment"&&a.func===name);
      ctx.artifacts[frameId].singleCBody=spans.length===1&&["v2","v2-fragment"].includes(String(spans[0].backend));
    }
    out = [
      ``,
      `; ── ${name}(${params.join(", ")}) `,
      `    SPAN ${name}, 0x${imageOffset.toString(16)}`,
      ...measuredFrame,
      ...emittedBody,
      size > 0 ? `    ENDSPAN ${name}, ${size}` : `    ENDSPAN ${name}`,
      ``,
    ];
  }

  ctx.recordArtifact({
    kind: "func",
    name,
    imageOffset: isNaN(imageOffset) ? null : imageOffset,
    linearAddr:  isNaN(imageOffset) ? null : imageOffset + ctx.loadBase,
    overlay:     isOverlay ? overlayName : undefined,
    size,
    params,
    locals,
    ...(ctx.func.stackArrays().length ? { stackArrays: ctx.func.stackArrays() } : {}),
    ...(ctx.func.nearPointerVectors().length ? {nearPointerVectors:ctx.func.nearPointerVectors()} : {}),
    ...(ctx.func.stackScalars().length ? { stackScalars: ctx.func.stackScalars() } : {}),
    ...(ctx.func.parameterScalars().length ? { parameterScalars: ctx.func.parameterScalars() } : {}),
    ...(ctx.func.farPointers().length ? { farPointers:ctx.func.farPointers() } : {}),
    ...(ctx.func.farParameterCaches.size ? { farParameterOffsetCaches:Object.fromEntries(ctx.func.farParameterCacheHints) } : {}),
    ...(ctx.func.wideParameters().length ? {wideParameters:ctx.func.wideParameters()} : {}),
    ...(ctx.func.wideLocals().length ? {wideLocals:ctx.func.wideLocals()} : {}),
    ...(ctx.func.farPointerLocals().length ? { farPointerLocals:ctx.func.farPointerLocals() } : {}),
    ...(ctx.func.nearPointers().length ? { nearPointers: ctx.func.nearPointers() } : {}),
    ...(ctx.func.nearStructPointers().length ? { nearStructPointers: ctx.func.nearStructPointers() } : {}),
    ...(ctx.func.indexCacheSlots().length ? { indexCacheSlots: ctx.func.indexCacheSlots() } : {}),
    returns: returnsVar,
    ...(ctx.func.returnType ? {returnType: ctx.func.returnType} : {}),
    ...(ctx.func.farPointerReturn ? {returnType:"far-pointer",farPointerReturn:ctx.func.farPointerReturn} : {}),
    ...(ctx.func.structPairReturn ? {returnType:"struct-pair",structPairReturn:ctx.func.structPairReturn} : {}),
    ...(ctx.funcNearPointerReturns.has(name) ? {returnType:"near-pointer",nearPointerReturn:ctx.funcNearPointerReturns.get(name)} : {}),
      ...(ctx.funcNearStructPointerReturns.has(name) ? {returnType:"near-pointer",nearStructPointerReturn:ctx.funcNearStructPointerReturns.get(name)} : {}),
    framed: !noPrologue,
    ...(framePrologue !== undefined ? { framePrologue } : {}),
    savedRegs,
    registerArgs: ctx.funcRegisterArgs.get(name) ?? [],
    ...(ctx.funcCallLayouts.has(name) ? {callLayout:ctx.func.callLayout,returnStackBytes:ctx.func.returnStackBytes} : {}),
    ...(ctx.func.spilledArgs.length ? { spilledArgs: ctx.func.spilledArgs } : {}),
    ...(ctx.func.registerLocals.size ? { registerLocals: Object.fromEntries(ctx.func.registerLocals) } : {}),
    ...(ctx.func.registerWordScalars().length ? {registerWordScalars:ctx.func.registerWordScalars()} : {}),
    ...(ctx.func.rawRegisterLocals.size ? { rawRegisterLocals: Object.fromEntries(ctx.func.rawRegisterLocals) } : {}),
    ...(ctx.func.rawWordScalars().length ? {rawWordScalars:ctx.func.rawWordScalars()} : {}),
    ...(ctx.func.rawNearPointers().length ? {rawNearPointers:ctx.func.rawNearPointers()} : {}),
    ...(ctx.func.rawNearStructPointers().length ? {rawNearStructPointers:ctx.func.rawNearStructPointers()} : {}),
    ...([...ctx.func.rawRegisterLocals.keys()].some(name=>ctx.func!.rawPointerValueOnly(name)) ?
      {rawPointerValueOnly:[...ctx.func.rawRegisterLocals.keys()].filter(name=>ctx.func!.rawPointerValueOnly(name))} : {}),
    notes,
    refs,
  });

  ctx.func = null;
  return out;
};

registerTag("func", funcHandler);

// No-op handlers for metadata-only tags that can appear at top level outside <func>.
registerTag("overlay", (_children, _ctx) => []);
registerTag("thunk",   (_children, _ctx) => []);

// Pre-phase: populate funcIndex before asm is emitted so <call-named> can
// resolve forward references within the same compilation session.
registerPreTag("func", (children, ctx) => {
  const name    = childOpt(children, "name");
  const addrStr = childOpt(children, "addr");
  if (!name || !addrStr) return;
  const declaredParams = childOpt(children, "params");
  ctx.registerSignature(name,declaredParams === undefined ? undefined : splitFrameDeclarations(declaredParams),childOpt(children,"return-type"),explicitReturnAbi(name,children));

  if (addrStr === "overlay") {
    // Overlay function: lives in a VROOMM overlay segment, no fixed image address.
    // The <thunk> offset is the dispatch stub address, which belongs to a separate
    // routine file (e.g. ovl_dispatch_6A.casm) — we do NOT register here to avoid
    // shadowing that stub.  No linearIndex entry: overlay physical address is unknown.
  } else {
    const imgOff = parseInt(addrStr, 16);
    ctx.funcIndex.set(name, imgOff);
    const parameterNames = declaredParams===undefined ? undefined : parameterLayout(name, splitFrameDeclarations(declaredParams)).names;
    ctx.registerArgs(name, parameterNames, childOpt(children, "reg-args"),childOpt(children,"call-convention"));
    if (declaredParams !== undefined) {
      ctx.funcParamCounts.set(name, splitFrameDeclarations(declaredParams).length);
    } else ctx.funcParamCounts.delete(name);
    ctx.linearIndex.set(imgOff + ctx.loadBase, name);
    const sizeStr = childOpt(children, "size");
    if (sizeStr) {
      const sz = sizeStr.startsWith("0x") ? parseInt(sizeStr, 16) : parseInt(sizeStr, 10);
      if (sz > 0) ctx.linearSizeIndex.set(imgOff + ctx.loadBase, sz);
    }
    const segStr = childOpt(children, "seg");
    if (segStr) {
      const seg = parseInt(segStr, 16);
      const off = imgOff - seg * 16;
      if (off < 0 || off > 0xFFFF) {
        throw new Error(`<func name="${name}">: <seg>0x${seg.toString(16)}</seg> gives out-of-range offset 0x${off.toString(16)} for <addr>${addrStr}</addr>`);
      }
      ctx.segIndex.set(name, seg);
    }
  }
});
