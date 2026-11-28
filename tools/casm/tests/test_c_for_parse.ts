import assert from "node:assert/strict";
import { parseC } from "../lib/c-parse.ts";
const parse=(s:string)=>parseC(s,1,"for-test",new Map());
for(let mask=0;mask<8;mask++) {
  const ast=parse(`for (${mask&1?"i = 0":""}; ${mask&2?"i < 3":""}; ${mask&4?"i++":""}) { continue; }`);
  const loop=ast[0];assert.equal(loop.kind,"for");if(loop.kind!=="for")throw new Error();
  assert.equal(!!loop.initializer,!!(mask&1));assert.equal(!!loop.condition,!!(mask&2));assert.equal(!!loop.step,!!(mask&4));
  assert.equal(loop.body[0].kind,"continue");
}
assert.throws(()=>parse("for (; ; int16_t i = 0) ;"),/step cannot declare/);
assert.throws(()=>parse("for (; ; int16_t i) ;"),/step cannot declare/);
assert.throws(()=>parse("for (break; ; ) ;"),/reserved C keyword/);
assert.throws(()=>parse("for (i = 0; i < 3 i++) ;"),/expected ';'/);
assert.throws(()=>parse("for (;;) int16_t i = 0;"),/body requires a statement/);
console.log("C for parser: 8 optional clause masks and malformed header rejection checks passed");
