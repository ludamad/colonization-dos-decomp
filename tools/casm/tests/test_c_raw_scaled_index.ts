import assert from "node:assert/strict";
import { analyzeRawScaledIndexFacts } from "../lib/c-raw-scaled-index.ts";
import { parse } from "../lib/parser.ts";

const island="<c>\nreturn;\n</c>";
function facts(source:string,framed=true) {
  const body=parse(source);
  let index=body.length-1;
  while(index>=0&&!(body[index].kind==="tag"&&(body[index] as {name?:string}).name==="c"))index--;
  return analyzeRawScaledIndexFacts(body,framed).get(index)??[];
}
const bx=[{register:"bx",bpOffset:6,scale:4}];
const local=[{register:"bx",bpOffset:-8,scale:4}];
for(const prefix of [
  "mov bx, word [bp+0x06]\nshl bx, 2",
  "mov ax, word [bp+6]\nmov.r bx, ax\nshl bx, 0x02",
  "mov bx, word [bp+6]\nshl bx, 1\nshl bx, 1",
  "mov bx, word [bp+6]\nadd.r bx, bx\nadd bx, bx",
  "mov bx, word [bp+6]\nshl bx, 2\ncmp dx, 0\ntest bx,bx",
  "mov bx, word [bp+6]\nshl bx, 2\nmov ax, 123",
  "mov bx, word [bp+6]\nshl bx, 2\njz .join\n.join:",
  "jz .other\nmov bx, word [bp+6]\nshl bx, 2\njmp .join\n.other:\nmov bx, word [bp+6]\nshl bx,2\n.join:",
]) assert.deepEqual(facts(prefix+"\n"+island),bx,prefix);
assert.deepEqual(facts("mov si, word [bp-8]\nshl si,2\n"+island),[{register:"si",bpOffset:-8,scale:4}]);
assert.deepEqual(facts("mov di, word [bp+6]\nshl di,2\n"+island),[{register:"di",bpOffset:6,scale:4}]);
// A backward raw edge into the computation, with AX freshly loaded
// on every predecessor. The C body is opaque and clears all facts.
assert.deepEqual(facts(`
jmp .reload
.scale:
mov.r bx, ax
shl bx, 2
${island}
jmp .reload
.reload:
mov ax, word [bp-0x08]
cmp word [0x1234], ax
jle .exit
jmp .scale
.exit:
leave
retf
`),local);
// Numeric target comments use exactly the assembler measurement syntax.
assert.deepEqual(facts("jmp 0x1200\nmov bx,1\nmov bx, word [bp+6] ; 0x1200\nshl bx,2\n"+island),bx);
for(const prefix of [
  "mov bx, word [bp+6]","mov bx, word [bp+6]\nshl bx, 3","mov bx, word [bp+6]\nshl bx,1",
  "mov bx, word [bp+6]\nshl bx,2\nmov bl,0",
  "mov ax, word [bp+6]\nmov al,0\nmov.r bx,ax\nshl bx,2",
  "mov bx, word [bp+6]\nshl bx,2\nmov word [bp+6],dx",
  "mov bx, word [bp+6]\nshl bx,2\nmov word [si],dx",
  "mov bp,sp\nmov bx, word [bp+6]\nshl bx,2",
  "mov word bp,sp\nmov bx, word [bp+6]\nshl bx,2",
  "pop word bp\nmov bx, word [bp+6]\nshl bx,2",
  "mov ss,ax\nmov bx, word [bp+6]\nshl bx,2",
  "mov word ss,ax\nmov bx, word [bp+6]\nshl bx,2",
  "call 0x1000\nmov bx, word [bp+6]\nshl bx,2",
  "mov bx,word [bp+6]\nshl bx,2\ncall ax",
  "mov bx,word [bp+6]\nshl bx,2\ncall word [cs:bx]",
  "jmp .join\nmov bx,word [bp+6]\nshl bx,2\n.join:",
  "jz .join\nmov bx,word [bp+6]\nshl bx,2\n.join:",
  "jz .other\nmov bx,word [bp+6]\nshl bx,2\njmp .join\n.other:\nmov bx,word [bp+8]\nshl bx,2\n.join:",
  "jmp word [cs:bx+0x100]\nmov bx,word [bp+6]\nshl bx,2",
  "jmp bx\nmov bx,word [bp+6]\nshl bx,2",
  "jmp .unknown\nmov bx,word [bp+6]\nshl bx,2",
  "jmp 0x1200\nmov bx,word [bp+6] ; 0x1200 informal\nshl bx,2",
  "mov bx,word [bp+6] ; 0x1200\nshl bx,2 ; 0x1200",
  ".duplicate:\nmov bx,word [bp+6]\nshl bx,2\n.duplicate:",
  "mov bx,word [bp+6]\nshl bx,2\n"+island,
]) assert.deepEqual(facts(prefix+"\n"+island),[],prefix);
assert.deepEqual(facts("mov bx,word [bp+6]\nshl bx,2\n"+island,false),[]);
// A later opaque C goto must participate in the must-join: unknown
// provenance at that target is enough to invalidate a previous raw path.
const bypass=`mov bx,word [bp+6]
shl bx,2
.join:
${island}
<c>
goto join;
</c>`;
const parsed=parse(bypass),all=analyzeRawScaledIndexFacts(parsed,true);
assert.equal(all.size,0);
console.log("raw scaled-index must-fact CFG: exact register provenance, branch joins, opaque barriers passed");
