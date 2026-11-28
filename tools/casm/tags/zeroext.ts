// Zero-extension and clear idioms (Borland: sub.r reg, reg).
//
//   <zeroext><reg>ax</reg></zeroext>  →  sub.r ah, ah   (zero-extends AL→AX)
//   <zeroext><reg>bx</reg></zeroext>  →  sub.r bh, bh
//   <zeroext><reg>cx</reg></zeroext>  →  sub.r ch, ch
//   <zeroext><reg>dx</reg></zeroext>  →  sub.r dh, dh
//
//   <clear><reg>ax</reg></clear>      →  sub.r ax, ax

import type { TagHandler } from "../lib/registry.ts";
import { childVal } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const zeroextHandler: TagHandler = (children) => {
  const reg = childVal(children, "reg", "ax").toLowerCase();
  const hi = reg[0] + "h";
  return [`    sub.r ${hi}, ${hi}`];
};

const clearHandler: TagHandler = (children) => {
  const reg = childVal(children, "reg", "ax");
  return [`    sub.r ${reg}, ${reg}`];
};

registerTag("zeroext", zeroextHandler);
registerTag("clear",   clearHandler);
