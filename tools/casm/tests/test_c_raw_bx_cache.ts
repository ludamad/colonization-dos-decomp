import assert from "node:assert/strict";
import { precedingRawBXFrameWordOffset } from "../lib/c-raw-bx-cache.ts";
import { parse } from "../lib/parser.ts";

const cache=(source:string)=>precedingRawBXFrameWordOffset(parse(source));
for(const source of [
  "mov bx, word [bp+0x06]",
  "mov.r BX, word [BP + 6]",
  ".entry:\nmov bx, word [bp+6]\n; comment\ncmp byte [bx], 0\nje short .skip\ntest bx, bx\njnz .done\n",
  "mov bx, word [bp+6]\ncmp.r cx, word [bx]\njb .skip",
  "mov bx, word [bp+8]\nmov bx, word [bp+6]",
]) assert.equal(cache(source),6,source);

for(const [source,expected] of [
  ["mov bx, word [bp-0x06]",-6],
  ["mov.r BX, word [BP - 6]",-6],
  [".entry:\nmov bx, word [bp-6]\n; comment\ncmp bx, 0\nje short .skip\ntest bx, bx\njnz .done",-6],
  ["mov bx, word [bp+8]\nmov bx, word [bp-6]",-6],
  ["mov bx, word [bp-0x8000]",-32768],
  ["mov bx, word [bp+0x7fff]",32767],
] as const) assert.equal(cache(source),expected,source);

for(const source of [
  "",
  "mov bx, word [bp+0]",
  "mov bx, word [bp-0]",
  "mov bx, word [bp-0x0]",
  "mov bx, word [bp+0x8000]",
  "mov bx, word [bp-0x8001]",
  "mov bx, word [bp--0x6]",
  "mov bx, word [bp+-6]",
  "mov bx, word [bp-0x6junk]",
  "mov bx, word [bp+0x6junk]",
  "mov bx, word [bp+6+si]",
  "mov bx, word [si+6]",
  "mov bx, byte [bp+6]",
  "mov bx, word [es:bp+6]",
  "mov bx, saved",
  "mov bx, word [bp+6]\ninc bx",
  "mov bx, word [bp+6]\nmov bp, ax",
  "mov bx, word [bp+6]\nmov word [bp+6], ax",
  "mov bx, word [bp+6]\ncall .next",
  "mov bx, word [bp+6]\njmp .next",
  "mov bx, word [bp+6]\njz .next\n.next:",
  "mov bx, word [bp+6]\n.next: cmp bx, 0",
  "mov bx, word [bp+6]\n<c>\nreturn;\n</c>",
  "mov bx, word [bp+6]\nnop",
  "mov bx, word [bp+6]\ncmp bx",
  "mov bx, word [bp+6]\njz 0x1234",
]) assert.equal(cache(source),undefined,source);
console.log("raw BX frame-word cache evidence passed");
