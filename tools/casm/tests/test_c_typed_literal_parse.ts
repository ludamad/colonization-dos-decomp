import assert from "node:assert/strict";
import {parseC} from "../lib/c-parse.ts";
import {evaluateIntegerConstant} from "../lib/c-integer-constant.ts";
import type {Expr} from "../lib/c-ast.ts";
const value=(text:string):Expr=>{
  const result=parseC(`return ${text};`,1,"typed-literal",new Map())[0];
  assert(result.kind==="return"&&result.value);return result.value;
};
assert.deepEqual(value("32767"),{kind:"number",value:32767});
assert.deepEqual(value("32768"),{kind:"integer-literal",value:32768,integerType:"long"});
assert.deepEqual(value("0x8000"),{kind:"integer-literal",value:32768,integerType:"unsigned-int"});
assert.deepEqual(value("65535U"),{kind:"integer-literal",value:65535,integerType:"unsigned-int"});
assert.deepEqual(value("65535L"),{kind:"integer-literal",value:65535,integerType:"long"});
assert.deepEqual(value("037777777777UL"),{kind:"integer-literal",value:4294967295,integerType:"unsigned-long"});
assert.deepEqual(value("-32768"),{kind:"number",value:-32768,sourceIntegerType:"long"});
assert.deepEqual(evaluateIntegerConstant(value("-32768+1U")),{kind:"constant",value:-32767n,type:"long"});
assert.deepEqual(evaluateIntegerConstant(value("-(-32768)")),{kind:"constant",value:32768n,type:"long"});
assert.deepEqual(evaluateIntegerConstant(value("-32768 % -1")),{kind:"constant",value:0n,type:"long"});
assert.deepEqual(evaluateIntegerConstant(value("-0x8000")),{kind:"constant",value:32768n,type:"unsigned-int"});
assert.deepEqual(evaluateIntegerConstant(value("65535U + 1U")),{kind:"constant",value:0n,type:"unsigned-int"});
assert.deepEqual(evaluateIntegerConstant(value("65535U + 1L")),{kind:"constant",value:65536n,type:"long"});
for(const bad of ["1UU","1LL","08","4294967296UL","0x100000000","1ULU"])
  assert.throws(()=>value(bad),/invalid target integer literal|outside 32-bit range/);
console.log("typed literal parser: 13 C89 type/promotion fixtures and 6 malformed literals");
