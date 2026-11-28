// Scaled-index array access.
//
// Read:
//   <arr-read>
//     <dest>al</dest>           ; default: al
//     <base>0x3150</base>
//     <index>colony_index</index>
//     <stride>28</stride>
//     <size>byte</size>         ; optional: byte (default) or word
//     <reg>bx</reg>             ; optional: index register (default: bx)
//   </arr-read>
//   → imul bx, <index>, <stride>
//     mov <dest>, byte [bx+word <base>]
//
// Write:
//   <arr-write>
//     <src>al</src>             ; default: al
//     <base>0x3150</base>
//     <index>colony_index</index>
//     <stride>28</stride>
//     <size>byte</size>         ; optional: byte (default) or word
//     <reg>bx</reg>             ; optional: index register (default: bx)
//   </arr-write>
//   → imul bx, <index>, <stride>
//     mov byte [bx+word <base>], <src>

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const arrRead: TagHandler = (children, ctx) => {
  const dest   = childOpt(children, "dest")   ?? "al";
  const base   = childVal(children, "base");
  const stride = childVal(children, "stride");
  const index  = childVal(children, "index");
  const size   = childOpt(children, "size")   ?? "byte";
  const reg    = childOpt(children, "reg")    ?? "bx";
  const res    = ctx.func ? ctx.func.resolve(index) : index;
  return [
    `    imul ${reg}, ${res}, ${stride}`,
    `    mov ${dest}, ${size} [${reg}+word ${base}]`,
  ];
};

const arrWrite: TagHandler = (children, ctx) => {
  const src    = childOpt(children, "src")    ?? "al";
  const base   = childVal(children, "base");
  const stride = childVal(children, "stride");
  const index  = childVal(children, "index");
  const size   = childOpt(children, "size")   ?? "byte";
  const reg    = childOpt(children, "reg")    ?? "bx";
  const res    = ctx.func ? ctx.func.resolve(index) : index;
  return [
    `    imul ${reg}, ${res}, ${stride}`,
    `    mov ${size} [${reg}+word ${base}], ${src}`,
  ];
};

registerTag("arr-read",  arrRead);
registerTag("arr-write", arrWrite);
