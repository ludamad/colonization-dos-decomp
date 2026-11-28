// A narrow raw-to-C basic-block fact: BX contains the word loaded from
// a nonzero signed BP-relative frame address on the immediately preceding path.
// This does not establish a slot type or authorize consuming the cache;
// the caller independently checks the frame slot and C lowering contract.
import type { ASTNode } from "./ast.ts";

const text=(line:string):string=>line.replace(/;.*/,"").trim().toLowerCase().replace(/\s+/g," ");
const conditionalJump=/^(?:ja|jae|jb|jbe|jc|je|jg|jge|jl|jle|jna|jnae|jnb|jnbe|jnc|jne|jng|jnge|jnl|jnle|jno|jnp|jns|jnz|jo|jp|jpe|jpo|js|jz|jcxz) (?:short |near )?\.[a-z_]\w*$/;

export function precedingRawBXFrameWordOffset(prefix:readonly ASTNode[]):number|undefined {
  for(let index=prefix.length-1;index>=0;index--) {
    const node=prefix[index];
    if(node.kind!=="line")return undefined;
    const line=text(node.text);
    if(!line)continue;
    const loaded=/^mov(?:\.r)? bx,\s*word \[\s*bp\s*([+-])\s*(0x[\da-f]+|\d+)\s*\]$/.exec(line);
    if(loaded) {
      const offset=Number(loaded[2])*(loaded[1]==="-"?-1:1);
      // A 16-bit frame displacement must be nonzero and representable.
      return Number.isSafeInteger(offset)&&offset!==0&&offset>=-0x8000&&offset<=0x7fff?offset:undefined;
    }
    // CMP and TEST are read-only with respect to BX, BP and frame memory.
    // A direct conditional jump either leaves the path or falls through.
    // No generic instruction-effect inference is attempted.
    if(/^(?:cmp|test)(?:\.r)? [^,]+,\s*[^,]+$/.test(line)||conditionalJump.test(line))continue;
    return undefined;
  }
  return undefined;
}
