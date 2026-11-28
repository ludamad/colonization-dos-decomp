import assert from "node:assert/strict";
import { evaluateIntegerConstant, type IntegerConstantExpression, type IntegerConstantBinaryOperator, type IntegerConstantPolicy } from "../lib/c-integer-constant.ts";
import type { CIntegerType, FixedWidthInteger } from "../lib/c-types.ts";

const n=(value:number):IntegerConstantExpression=>({kind:"number",value});
const typed=(value:number,integerType:CIntegerType):IntegerConstantExpression=>({kind:"integer-literal",value,integerType});
const cast=(type:FixedWidthInteger, value:IntegerConstantExpression):IntegerConstantExpression=>({kind:"cast",type:`${type}_t`,value});
const neg=(value:IntegerConstantExpression):IntegerConstantExpression=>({kind:"neg",value});
const op=(operator:IntegerConstantBinaryOperator,left:IntegerConstantExpression,right:IntegerConstantExpression):IntegerConstantExpression=>({kind:"binary",op:operator,left,right});
const strict:IntegerConstantPolicy={};
const target:IntegerConstantPolicy={signedConversion:"twos-complement",negativeDivision:"truncate-toward-zero",negativeRightShift:"arithmetic",signedBitwise:"twos-complement"};
let accepted=0,rejected=0,unmatched=0;
function expect(expr:IntegerConstantExpression,type:CIntegerType,value:number|bigint,policy:IntegerConstantPolicy=strict):void {
  assert.deepEqual(evaluateIntegerConstant(expr,policy),{kind:"constant",type,value:BigInt(value)});++accepted;
}
function reject(expr:IntegerConstantExpression,pattern:RegExp,policy:IntegerConstantPolicy=strict):void {
  const result=evaluateIntegerConstant(expr,policy);
  assert.equal(result.kind,"invalid");
  if(result.kind!=="invalid")throw Error("unreachable unexpected result");
  assert.match(result.reason,pattern);++rejected;
}
function no(expr:IntegerConstantExpression):void {assert.deepEqual(evaluateIntegerConstant(expr),{kind:"no-match"});++unmatched;}
const ui=(value:number)=>typed(value,"unsigned-int");
const sl=(value:number)=>typed(value,"long");
const ul=(value:number)=>typed(value,"unsigned-long");

// Literal and value-conversion types are explicit, independent of spelling.
expect(n(-32768),"int",-32768);
expect(n(32767),"int",32767);
expect(typed(32768,"long"),"long",32768);
expect(ui(0x8000),"unsigned-int",0x8000);
expect(ul(0xffffffff),"unsigned-long",0xffffffffn);
expect(typed(-128,"signed-char"),"signed-char",-128);
reject(n(32768),/literal value outside/);
reject(n(-32769),/literal value outside/);
reject(ui(-1),/literal value outside/);
reject(typed(0x100000000,"unsigned-long"),/literal value outside/);
reject(n(1.5),/literal value outside/);
reject(typed(NaN,"long"),/literal value outside/);
reject(typed(1,"bogus" as never),/unknown target integer type/);

// Integer promotions and C89 usual arithmetic conversions. At this target
// both signed and unsigned byte promote to signed int; unsigned short needs
// unsigned int, whereas signed long can represent every unsigned int value.
expect(op("+",cast("uint8",n(255)),cast("uint8",n(1))),"int",256);
expect(op("+",typed(0xffff,"unsigned-short"),n(1)),"unsigned-int",0);
expect(op("+",typed(32767,"short"),n(0)),"int",32767);
expect(op("+",ui(65535),sl(1)),"long",65536);
expect(op("+",ui(65535),sl(-1)),"long",65534);
expect(op("+",ui(65535),n(-1)),"unsigned-int",65534);
expect(op("+",ul(0xffffffff),sl(-1)),"unsigned-long",0xfffffffen);
expect(op("-",ui(0),n(1)),"unsigned-int",65535);
expect(op("+",ul(0xffffffff),n(1)),"unsigned-long",0);
expect(op("*",ui(65535),ui(65535)),"unsigned-int",1);
expect(op("*",ul(0xffffffff),ul(0xffffffff)),"unsigned-long",1);
expect(op("*",sl(65536),n(2)),"long",131072);
reject(op("+",n(32767),n(1)),/signed integer overflow/);
reject(op("-",n(-32768),n(1)),/signed integer overflow/);
reject(op("*",n(200),n(200)),/signed integer overflow/);
reject(op("+",sl(0x7fffffff),n(1)),/signed integer overflow/);
reject(op("*",sl(-0x80000000),n(-1)),/signed integer overflow/);
// An explicit widening cast before arithmetic is distinct from a later cast.
expect(op("+",cast("int32",n(32767)),n(1)),"long",32768);
reject(cast("int32",op("+",n(32767),n(1))),/signed integer overflow/);

expect(cast("uint8",n(-1)),"unsigned-char",255);
expect(cast("uint16",sl(65536)),"unsigned-int",0);
expect(cast("uint32",n(-1)),"unsigned-long",0xffffffffn);
expect(cast("int8",n(-128)),"signed-char",-128);
expect(cast("int16",n(32767)),"int",32767);
reject(cast("int8",n(255)),/out-of-range signed integer cast/);
reject(cast("int16",ui(32768)),/out-of-range signed integer cast/);
reject(cast("int32",ul(0xffffffff)),/out-of-range signed integer cast/);
reject(cast("int8",n(-129)),/out-of-range signed integer cast/);
expect(cast("int8",n(255)),"signed-char",-1,target);
expect(cast("int16",ui(32768)),"int",-32768,target);
expect(cast("int32",ul(0xffffffff)),"long",-1,target);
expect(cast("int8",n(-129)),"signed-char",127,target);
expect(cast("uint16",cast("int8",n(255))),"unsigned-int",65535,target);
expect(neg(cast("uint8",n(255))),"int",-255);
expect(neg(ui(1)),"unsigned-int",65535);
expect(neg(ul(1)),"unsigned-long",0xffffffffn);
expect(neg(sl(32768)),"long",-32768);
reject(neg(n(-32768)),/signed integer overflow/);
reject(neg(sl(-0x80000000)),/signed integer overflow/);

// C89 division/remainder: exact negative quotients are unambiguous; an
// explicit target rounding policy is needed for the inexact negative cases.
expect(op("/",n(7),n(3)),"int",2);
expect(op("%",n(7),n(3)),"int",1);
expect(op("/",n(-6),n(3)),"int",-2);
expect(op("/",n(6),n(-3)),"int",-2);
expect(op("%",n(-6),n(-3)),"int",0);
for(const [a,b] of [[-7,3],[7,-3],[-7,-3]]) {
  reject(op("/",n(a),n(b)),/implementation-defined negative integer division/);
  reject(op("%",n(a),n(b)),/implementation-defined negative integer division/);
  expect(op("/",n(a),n(b)),"int",Math.trunc(a/b),target);
  expect(op("%",n(a),n(b)),"int",a-Math.trunc(a/b)*b,target);
}
expect(op("/",n(-1),ui(2)),"unsigned-int",32767);
expect(op("%",n(-1),ui(2)),"unsigned-int",1);
for(const operator of ["/","%"] as const) {
  reject(op(operator,n(1),n(0)),/division or remainder by zero/);
  reject(op(operator,ul(1),ui(0)),/division or remainder by zero/);
  reject(op(operator,n(-32768),n(-1)),/quotient overflow/);
  reject(op(operator,sl(-0x80000000),n(-1)),/quotient overflow/,target);
}

expect(op("&",n(0xf0),n(0x0f)),"int",0);
expect(op("|",n(0xf0),n(0x0f)),"int",255);
expect(op("^",ui(0xffff),n(-1)),"unsigned-int",0);
expect(op("&",n(-1),ui(0x8000)),"unsigned-int",32768);
for(const operator of ["&","|","^"] as const)
  reject(op(operator,n(-1),n(1)),/implementation-defined negative signed bitwise/);
expect(op("&",n(-2),n(3)),"int",2,target);
expect(op("|",n(-2),n(1)),"int",-1,target);
expect(op("^",n(-1),n(0x7fff)),"int",-32768,target);
expect(op("^",sl(-1),sl(0x7fffffff)),"long",-0x80000000,target);
expect(op("|",ul(0x80000000),n(1)),"unsigned-long",0x80000001n);

// Shifts do not use the usual arithmetic type of both operands; left
// promotion alone decides width and result type. All counts are checked.
expect(op("<<",cast("uint8",n(1)),ui(8)),"int",256);
expect(op("<<",n(1),sl(14)),"int",16384);
expect(op("<<",ui(1),sl(15)),"unsigned-int",32768);
expect(op("<<",ui(65535),n(1)),"unsigned-int",65534);
expect(op("<<",ul(1),n(31)),"unsigned-long",0x80000000n);
expect(op("<<",ul(0x80000000),n(1)),"unsigned-long",0);
expect(op(">>",ui(65535),sl(1)),"unsigned-int",32767);
expect(op(">>",ul(0x80000000),n(31)),"unsigned-long",1);
expect(op(">>",n(32767),ui(15)),"int",0);
expect(op("<<",n(1),n(0)),"int",1);
reject(op("<<",n(1),n(15)),/signed integer overflow/);
reject(op("<<",sl(1),n(31)),/signed integer overflow/);
reject(op("<<",n(-1),n(1)),/negative signed left shift/,target);
reject(op(">>",n(-3),n(1)),/implementation-defined negative signed right shift/);
expect(op(">>",n(-3),n(1)),"int",-2,target);
expect(op(">>",sl(-0x80000000),n(31)),"long",-1,target);
for(const operator of ["<<",">>"] as const) {
  reject(op(operator,n(1),n(-1)),/shift count outside/);
  reject(op(operator,n(1),n(16)),/shift count outside/);
  reject(op(operator,ui(1),ul(65536)),/shift count outside/);
  reject(op(operator,ul(1),n(32)),/shift count outside/);
  reject(op(operator,cast("uint8",n(1)),n(16)),/shift count outside/);
}

// A nonconstant expression is never declared a valid constant, even if one
// child is foldable. An invalid constant subtree is not a claim about the
// whole nonconstant expression's semantic validity.
const variable={kind:"name",name:"x"} as const;
no(variable);
no({kind:"call",name:"unknown",args:[]});
no({kind:"index",name:"x",index:n(0)});
no(cast("uint16",variable));
no(neg(variable));
no(op("+",variable,n(1)));
no(op("+",variable,op("/",n(1),n(0))));
no(op("+",op("/",n(1),n(0)),variable));
reject(op("+",n(1),n(2)),/invalid target integer constant evaluation policy/,{negativeRightShift:"logical" as never});
reject(op("+",n(1),n(2)),/invalid target integer constant evaluation policy/,{unknown:true} as never);

// Differential exhaustive independently computed byte promotions. The
// source values are uint8, hence result int; only multiplication may exceed
// 32767. Host number arithmetic is exact over this narrow domain and not
// used for any target word/long bit interpretation.
let byteCases=0;
for(let a=0;a<=255;a++)for(let b=0;b<=255;b++) {
  const lhs=typed(a,"unsigned-char"),rhs=typed(b,"unsigned-char");
  for(const [operator,value] of [["+",a+b],["-",a-b],["&",a&b],["|",a|b],["^",a^b]] as const) {
    assert.deepEqual(evaluateIntegerConstant(op(operator,lhs,rhs)),{kind:"constant",type:"int",value:BigInt(value)});++byteCases;
  }
  const product=evaluateIntegerConstant(op("*",lhs,rhs));
  if(a*b>32767)assert.equal(product.kind,"invalid");
  else assert.deepEqual(product,{kind:"constant",type:"int",value:BigInt(a*b)});
  ++byteCases;
  if(b!==0) {
    assert.deepEqual(evaluateIntegerConstant(op("/",lhs,rhs)),{kind:"constant",type:"int",value:BigInt(Math.floor(a/b))});
    assert.deepEqual(evaluateIntegerConstant(op("%",lhs,rhs)),{kind:"constant",type:"int",value:BigInt(a%b)});
    byteCases+=2;
  }
}
console.log(`target integer constants: ${accepted} typed results, ${rejected} invalid, ${unmatched} no-match, ${byteCases} exhaustive byte-promotion differential cases`);
