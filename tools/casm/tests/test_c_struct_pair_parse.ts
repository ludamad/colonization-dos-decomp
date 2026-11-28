import assert from "node:assert/strict";
import { parseC } from "../lib/c-parse.ts";
import type { Stmt } from "../lib/c-ast.ts";

const parse = (source: string, constants: ReadonlyMap<string,number> = new Map()) =>
  parseC(source, 10, "synthetic-struct-pair", constants);
const ret = (source:string) => {
  const ast=parse(source);
  assert.equal(ast.length,1);
  const stmt=ast[0];
  assert.equal(stmt.kind,"return");
  if(stmt.kind!=="return") throw new Error("expected return");
  assert.equal(stmt.value?.kind,"struct-pair");
  if(stmt.value?.kind!=="struct-pair") throw new Error("expected struct pair");
  return stmt.value;
};

const expected = {
  kind:"struct-pair", structName:"Pair",
  fields:[
    {field:"low",value:{kind:"name",name:"lo"}},
    {field:"high",value:{kind:"name",name:"hi"}},
  ],
};
assert.deepEqual(ret("return (struct Pair){ .low = lo, .high = hi };"), expected);
assert.deepEqual(ret("return ( struct Pair ) { .low=(lo),\n .high=hi, };"),expected);
assert.deepEqual(ret("return (struct Pair){ .high = hi, .low = lo };"),
  {...expected,fields:[...expected.fields].reverse()});
assert.deepEqual(ret("return (struct Pair){ .low = (uint16_t)lo, .high = (int16_t)hi };"),
  {...expected,fields:[
    {field:"low",value:{kind:"cast",type:"uint16_t",value:{kind:"name",name:"lo"}}},
    {field:"high",value:{kind:"cast",type:"int16_t",value:{kind:"name",name:"hi"}}},
  ]});

const invalid = [
  "return (struct Pair){};",
  "return (struct Pair){lo,hi};",
  "return (struct Pair){.low=lo};",
  "return (struct Pair){.low=lo,};",
  "return (struct Pair){.low=lo,.low=hi};",
  "return (struct Pair){.low=lo,.high=hi,.extra=x};",
  "return (struct Pair){.low=x,.high=y,,};",
  "return (struct Pair){.low=lo,hi};",
  "return (struct Pair){.low[0]=lo,.high=hi};",
  "return (struct Pair){.low.inner=lo,.high=hi};",
  "return (struct Pair){[0]=lo,.high=hi};",
  "return (Pair){.low=lo,.high=hi};",
  "return (union Pair){.low=lo,.high=hi};",
  "return (struct Pair*){.low=lo,.high=hi};",
  "return (struct){.low=lo,.high=hi};",
  "return (struct if){.low=lo,.high=hi};",
  "return (struct Pair){.return=lo,.high=hi};",
  "return (struct Pair){.low=lo+1,.high=hi};",
  "return (struct Pair){.low=read(),.high=hi};",
  "return (struct Pair){.low=lo=1,.high=hi};",
  "return (struct Pair){.low=lo++,.high=hi};",
  "return (struct Pair){.low=*p++,.high=hi};",
  "return (struct Pair){.low=arr[0],.high=hi};",
  "return (struct Pair){.low=(uint8_t)lo,.high=hi};",
  "return (struct Pair){.low=(uint32_t)lo,.high=hi};",
  "return (struct Pair){.low=(uint16_t)(lo+1),.high=hi};",
  "return (struct Pair){.low=0,.high=hi};",
  "return (struct Pair){.low=lo,.high=hi}+1;",
  "x=(struct Pair){.low=lo,.high=hi};",
  "consume((struct Pair){.low=lo,.high=hi});",
  "if ((struct Pair){.low=lo,.high=hi}) { return; }",
];
for(const source of invalid)
  assert.throws(()=>parse(source),/synthetic-struct-pair:\d+: inline C:/,source);
assert.throws(()=>parse("return (struct Pair){.low=CONST,.high=hi};",new Map([["CONST",1]])),
  /requires a named word/);

// Ordinary scalar return/cast parsing is unchanged.
assert.equal((parse("return (uint16_t)lo;")[0] as Extract<Stmt,{kind:"return"}>).value?.kind,"cast");
assert.equal((parse("return (lo);")[0] as Extract<Stmt,{kind:"return"}>).value?.kind,"name");
assert.equal((parse("return;")[0] as Extract<Stmt,{kind:"return"}>).value,undefined);

console.log(`struct-pair C parser: 4 syntax/AST fixtures, ${invalid.length+1} unsupported forms rejected`);
