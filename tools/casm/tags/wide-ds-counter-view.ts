// Non-owning wide view declaration. Validation runs after the full prepass,
// so the two canonical <mem> declarations may appear in either order.
import {childVal,type ASTNode} from "../lib/ast.ts";
import {registerPreTag,registerTag} from "../lib/registry.ts";

registerPreTag("wide-ds-counter-view",(children,ctx)=>{
  const required=["name","type","low-word","high-word"];
  const tags=children.filter(node=>node.kind==="tag");
  if(tags.length!==required.length||required.some(key=>tags.filter(node=>node.name===key).length!==1)||
     tags.some(node=>node.children.length!==1||node.children[0].kind!=="line")||
     children.some(node=>node.kind==="line"&&node.text.trim()&&!node.text.trim().startsWith(";")))
    throw new Error("wide DS counter view requires exactly name, uint32 type, low-word and high-word declarations");
  const type=childVal(children,"type");
  if(type!=="uint32")throw new Error("wide DS counter view requires unsigned 32-bit type");
  ctx.registerWideDSCounterView({name:childVal(children,"name"),type,lowWord:childVal(children,"low-word"),highWord:childVal(children,"high-word")});
});
registerTag("wide-ds-counter-view",(children,ctx)=>{
  const name=childVal(children,"name"),view=ctx.wideDSCounterViews.get(name),nativeProjection=ctx.wideDSCounterNative.get(name);
  if(!view||!nativeProjection)throw new Error(`unvalidated wide DS counter view '${name}'`);
  ctx.recordArtifact({...view,kind:"wide-ds-counter-view",nativeProjection});
  return [];
});

/** This annotation belongs to the declaration scope, not executable code. */
export function validateWideDSCounterViewPlacement(nodes:readonly ASTNode[],nested=false):void {
  for(const node of nodes)if(node.kind==="tag") {
    if(node.name==="wide-ds-counter-view"&&nested)
      throw new Error("wide DS counter view declaration must be top-level");
    validateWideDSCounterViewPlacement(node.children,true);
  }
}
