import assert from "node:assert/strict";
import { parseC } from "../lib/c-parse.ts";

const parse=(source:string)=>parseC(source,1,"ASCII fixture",new Map());
const literals:ReadonlyArray<readonly [string,number]>=[
  ["'w'",119],["' '",32],
  [String.raw`'\0'`,0],[String.raw`'\a'`,7],[String.raw`'\b'`,8],
  [String.raw`'\t'`,9],[String.raw`'\n'`,10],[String.raw`'\v'`,11],
  [String.raw`'\f'`,12],[String.raw`'\r'`,13],[String.raw`'\\'`,92],
  [String.raw`'\''`,39],[`'"'`,34],[String.raw`'\"'`,34],
];
for(const [literal,value] of literals) {
  const [stmt]=parse(`return ${literal};`);
  assert.equal(stmt.kind,"return");
  if(stmt.kind!=="return")throw new Error("missing return");
  assert.deepEqual(stmt.value,{kind:"number",value});
  const [choice]=parse(`switch (selector) { case ${literal}: return 1; default: return 0; }`);
  assert.equal(choice.kind,"switch");
  if(choice.kind!=="switch")throw new Error("missing switch");
  assert.equal(choice.cases[0].value,value);
}
for(const literal of ["''","'ab'","'é'",String.raw`'\x41'`,String.raw`'\123'`,String.raw`'\q'`,"'x"])
  assert.throws(()=>parse(`return ${literal};`),/unsupported C character literal/);
assert.throws(()=>parse("switch (selector) { case 'w': return 1; case 119: return 2; }"),/duplicate switch case/);
console.log("ASCII character constants: typed integer and switch cases, unsupported encodings rejected");
