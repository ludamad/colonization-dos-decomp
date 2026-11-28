import assert from "node:assert/strict";
import { effectiveAddress16 } from "../lib/c-effective-address.ts";

const address = (displacement:number, encoding?:"byte"|"word") =>
  effectiveAddress16({base:"bx",segment:"es",width:2,displacement,encoding});
const fixtures: [number, string][] = [
  [-32768,"word [es:bx-word 0x8000]"],[-129,"word [es:bx-word 0x0081]"],
  [-128,"word [es:bx-0x0080]"],[-1,"word [es:bx-0x0001]"],[0,"word [es:bx]"],
  [1,"word [es:bx+0x0001]"],[127,"word [es:bx+0x007F]"],
  [128,"word [es:bx+word 0x0080]"],[65535,"word [es:bx+word 0xFFFF]"]];
for (const [n,out] of fixtures) assert.equal(address(n),out);
assert.equal(address(0,"word"),"word [es:bx+word 0x0000]");
assert.equal(address(-1,"word"),"word [es:bx-word 0x0001]");
assert.equal(effectiveAddress16({base:"bp+si",width:1,displacement:-2}),"byte [bp+si-0x0002]");
for (const n of [-32769,65536,NaN,1.5]) assert.throws(()=>address(n),/out of range/);
for (const n of [-129,128,65535]) assert.throws(()=>address(n,"byte"),/byte displacement/);
console.log("    typed effective address: 12 exact forms, 7 range/encoding rejections");
