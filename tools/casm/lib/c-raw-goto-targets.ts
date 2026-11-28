// A C island may refer to a separately emitted, function-local raw label
// only when the function emitter supplies exact lexical ownership evidence.
// This records source boundaries, not a proof of register/stack liveness
// across assembler code; the C lowerer owns that distinct obligation.
import type { ASTNode } from "./ast.ts";

export interface RawGotoTarget {
  readonly name: string;
  readonly rawLabel: string;
  readonly direction: "forward" | "backward";
  readonly immediateFallthrough: boolean;
}

interface DirectLabel {
  readonly name: string;
  readonly rawLabel: string;
  readonly bodyIndex: number;
}

const code = (line:string):string => line.replace(/;.*/,"").trim();
const cKeywords = new Set(("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local").split(" "));

/** Only standalone dot-local labels directly owned by a function body
 * can be targeted by C identifiers. Existing raw ASM labels outside that
 * narrow grammar remain raw-owned, not silently reinterpreted. */
export function collectDirectRawGotoLabels(body:readonly ASTNode[],owner:string):ReadonlyMap<string,DirectLabel> {
  const labels=new Map<string,DirectLabel>(), seen=new Set<string>();
  for(const [bodyIndex,node] of body.entries()) {
    if(node.kind!=="line")continue;
    const line=code(node.text);
    const match=/^\.([A-Za-z_]\w*):/.exec(line);
    if(!match)continue;
    const name=match[1],rawLabel=`.${name}`;
    // Detect even a duplicate with an instruction following its colon:
    // that label may not be exported, but it still defines the same symbol.
    if(seen.has(name))throw new Error(`${owner}: duplicate raw local label '${rawLabel}'`);
    seen.add(name);
    if(line!==rawLabel+":"||name.startsWith("c_")||cKeywords.has(name))continue;
    labels.set(name,{name,rawLabel,bodyIndex});
  }
  return labels;
}

export function rawGotoTargetsForIsland(body:readonly ASTNode[],islandIndex:number,
                                       labels:ReadonlyMap<string,DirectLabel>):ReadonlyMap<string,RawGotoTarget> {
  const targets=new Map<string,RawGotoTarget>();
  const island=body[islandIndex];
  if(island?.kind!=="tag"||island.name!=="c")return targets;
  const next=body.findIndex((node,index)=>index>islandIndex&&(node.kind==="tag"||!!code(node.text)));
  for(const {name,rawLabel,bodyIndex} of labels.values()) {
    if(bodyIndex===islandIndex)continue;
    targets.set(name,{name,rawLabel,direction:bodyIndex>islandIndex?"forward":"backward",
      immediateFallthrough:bodyIndex===next});
  }
  return targets;
}
