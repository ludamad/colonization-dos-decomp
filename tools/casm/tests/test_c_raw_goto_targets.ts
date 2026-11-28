import assert from "node:assert/strict";
import { collectDirectRawGotoLabels,rawGotoTargetsForIsland } from "../lib/c-raw-goto-targets.ts";
import { parse } from "../lib/parser.ts";
import { CompileCtx } from "../lib/context.ts";
import { prePhaseNodes,emitNodes } from "../lib/codegen.ts";
import { registerTag } from "../lib/registry.ts";
import "../tags/func.ts";

const body=parse(`
.previous:
  nop
<c>
  goto next;
</c>
  ; comment between island and label

.next: ; next direct raw label
  nop
<nested>
  .nested:
  <c>
    goto later;
  </c>
</nested>
.later:
.loc_E123:
.inline: nop
.1bad:
.multiple.parts:
.c_generated:
.return:
global_label:
<c>
  goto previous;
</c>
  nop
.not_immediate:
`);
const labels=collectDirectRawGotoLabels(body,"fixture");
assert.deepEqual([...labels.keys()],["previous","next","later","loc_E123","not_immediate"]);
const islands=body.flatMap((node,index)=>node.kind==="tag"&&node.name==="c"?[index]:[]);
const first=rawGotoTargetsForIsland(body,islands[0],labels);
assert.deepEqual(first.get("previous"),{name:"previous",rawLabel:".previous",direction:"backward",immediateFallthrough:false});
assert.deepEqual(first.get("next"),{name:"next",rawLabel:".next",direction:"forward",immediateFallthrough:true});
assert.deepEqual(first.get("later"),{name:"later",rawLabel:".later",direction:"forward",immediateFallthrough:false});
assert.equal(first.get("nested"),undefined);
assert.equal(first.get("inline"),undefined);
assert.equal(first.get("global_label"),undefined);
const second=rawGotoTargetsForIsland(body,islands[1],labels);
assert.equal(second.get("next")?.direction,"backward");
assert.equal(second.get("next")?.immediateFallthrough,false);
assert.equal(second.get("not_immediate")?.direction,"forward");
assert.equal(second.get("not_immediate")?.immediateFallthrough,false);
const nested=body.findIndex(node=>node.kind==="tag"&&node.name==="nested");
assert.equal(rawGotoTargetsForIsland(body,nested,labels).size,0);
for(const duplicate of [".target:\nnop\n.target:",".target: nop\n.target:"]) {
  assert.throws(()=>collectDirectRawGotoLabels(parse(duplicate),"fixture"),/duplicate raw local label '.target'/);
}
const tagBoundary=parse("<c>\ngoto target;\n</c>\n<nested>\nnop\n</nested>\n.target:");
const separated=rawGotoTargetsForIsland(tagBoundary,0,collectDirectRawGotoLabels(tagBoundary,"fixture"));
assert.equal(separated.get("target")?.immediateFallthrough,false);

// Verify emitter lifetime and ownership independently from C lowering.
const observations:Array<{function:string,targets:string[],immediate:string[],bxCache?:number,complete:boolean}>= [];
registerTag("c",(_nodes,ctx)=>{
  const map=ctx.func!.rawGotoTargets;
  observations.push({function:ctx.func!.name,targets:[...map.keys()],
    immediate:[...map.values()].filter(target=>target.immediateFallthrough).map(target=>target.name),
    bxCache:ctx.func!.rawBXFrameWordOffset,complete:ctx.func!.completeCBody});
  return [];
});
registerTag("nested",(nodes,ctx,emit)=>emit(nodes,ctx));
const fixture=parse(`
<func>
  <name>one</name>
  <addr>0x0</addr>
  .start:
  mov bx, word [bp+0x06]
  cmp byte [bx], 0
  je .end
  <c>
    goto end;
  </c>
  .end:
  <nested>
    <c>
      goto end;
    </c>
  </nested>
</func>
<func>
  <name>two</name>
  <addr>0x10</addr>
  <locals>6</locals>
  mov.r bx, word [bp-0x06]
  test bx, bx
  jz .start
  <c>
    goto start;
  </c>
  .start:
</func>
<func>
  <name>overlay</name>
  <addr>overlay</addr>
  <c>
    goto end;
  </c>
  .end:
</func>
<func>
  <name>complete</name>
  <addr>0x20</addr>
  ; comment is not a competing instruction
  <c>
    return;
  </c>
  ; trailing comment
</func>
<func>
  <name>padded</name>
  <addr>0x30</addr>
  <c>
    return;
  </c>
  nop
</func>
`);
const ctx=new CompileCtx(0);
prePhaseNodes(fixture,ctx);
emitNodes(fixture,ctx);
assert.deepEqual(observations,[
  {function:"one",targets:["start","end"],immediate:["end"],bxCache:6,complete:false},
  {function:"one",targets:[],immediate:[],bxCache:undefined,complete:false},
  {function:"two",targets:["start"],immediate:["start"],bxCache:-6,complete:false},
  {function:"overlay",targets:[],immediate:[],bxCache:undefined,complete:false},
  {function:"complete",targets:[],immediate:[],bxCache:undefined,complete:true},
  {function:"padded",targets:[],immediate:[],bxCache:undefined,complete:false},
]);
assert.equal(ctx.func,null);
console.log("direct raw goto target ownership, direction, fallthrough and lifetime passed");
