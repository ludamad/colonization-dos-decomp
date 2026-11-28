// Test-for-zero idiom (Borland: or.r reg, reg — sets flags without modifying value).
//
//   <test-zero><reg>ax</reg></test-zero>  →  or.r ax, ax
//
// Supports both 16-bit (ax, bx, cx, dx, si, di) and 8-bit (al, ah, bl, cl, dl).

import type { TagHandler } from "../lib/registry.ts";
import { childVal } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

const testZeroHandler: TagHandler = (children) => {
  const reg = childVal(children, "reg", "ax").toLowerCase();
  return [`    or.r ${reg}, ${reg}`];
};

registerTag("test-zero", testZeroHandler);
