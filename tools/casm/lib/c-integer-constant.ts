// Pure C89 target integer constant-expression evaluation. Keep this separate
// from source parsing, register allocation, and instruction selection.
import type { Expr } from "./c-ast.ts";
import {
  convertInteger, fixedWidthType, integerInfo, integerPromotion,
  integerRepresentable, usualArithmeticOperands,
  type CIntegerType, type FixedWidthInteger, type TypedInteger,
} from "./c-types.ts";

export type IntegerConstantBinaryOperator = "+" | "-" | "*" | "/" | "%" | "&" | "|" | "^" | "<<" | ">>";
// Structural extension permits typed literal children before the shared AST
// has migrated. Once Expr includes integer-literal, callers can pass it
// directly; no runtime parser dependency is introduced here.
export type IntegerConstantExpression = Expr |
  { readonly kind:"integer-literal"; readonly value:number; readonly integerType:CIntegerType } |
  { readonly kind:"cast"; readonly type:`${FixedWidthInteger}_t`; readonly value:IntegerConstantExpression } |
  { readonly kind:"neg"; readonly value:IntegerConstantExpression } |
  { readonly kind:"binary"; readonly op:IntegerConstantBinaryOperator;
    readonly left:IntegerConstantExpression; readonly right:IntegerConstantExpression };

export interface IntegerConstantPolicy {
  /** C89 out-of-range conversion to a signed integer is implementation-defined. */
  readonly signedConversion?: "reject" | "twos-complement";
  /** C89 inexact division/remainder involving negative signed operands. */
  readonly negativeDivision?: "reject" | "truncate-toward-zero";
  /** C89 signed right shift of a negative value. */
  readonly negativeRightShift?: "reject" | "arithmetic";
  /** Negative signed bitwise operands depend on the representation. */
  readonly signedBitwise?: "reject" | "twos-complement";
}
export type IntegerConstantResult =
  | ({ readonly kind:"constant" } & TypedInteger)
  | { readonly kind:"no-match" }
  | { readonly kind:"invalid"; readonly reason:string };
const noMatch=Object.freeze({kind:"no-match"} as const);
const invalid=(reason:string):IntegerConstantResult=>Object.freeze({kind:"invalid",reason});
const constant=(type:CIntegerType,value:bigint):IntegerConstantResult=>Object.freeze({kind:"constant",type,value});
const binaryOperators:readonly IntegerConstantBinaryOperator[]=["+","-","*","/","%","&","|","^","<<",">>"];

function validPolicy(policy:IntegerConstantPolicy):boolean {
  const keys=Object.keys(policy);
  return keys.every(k=>["signedConversion","negativeDivision","negativeRightShift","signedBitwise"].includes(k))&&
    (policy.signedConversion===undefined||policy.signedConversion==="reject"||policy.signedConversion==="twos-complement")&&
    (policy.negativeDivision===undefined||policy.negativeDivision==="reject"||policy.negativeDivision==="truncate-toward-zero")&&
    (policy.negativeRightShift===undefined||policy.negativeRightShift==="reject"||policy.negativeRightShift==="arithmetic")&&
    (policy.signedBitwise===undefined||policy.signedBitwise==="reject"||policy.signedBitwise==="twos-complement");
}

/** Signed arithmetic overflow is never implied by a value conversion rule.
 * Unsigned arithmetic is defined modulo the promoted/result type's width. */
function arithmeticResult(type:CIntegerType,value:bigint,operation:string):IntegerConstantResult {
  if(integerInfo(type).signed&&!integerRepresentable(value,type))
    return invalid(`signed integer overflow in ${operation}`);
  return constant(type,convertInteger(value,type));
}
function promoted(value:TypedInteger):TypedInteger {
  const type=integerPromotion(value.type);
  return {type,value:convertInteger(value.value,type)};
}
function literal(value:number,type:CIntegerType):IntegerConstantResult {
  if(!Number.isSafeInteger(value)||!integerRepresentable(value,type))
    return invalid("integer literal value outside its declared target type");
  return constant(type,BigInt(value));
}
function castTarget(type:string):CIntegerType|undefined {
  const m=/^(int8|uint8|int16|uint16|int32|uint32)_t$/.exec(type);
  return m?fixedWidthType(m[1] as FixedWidthInteger):undefined;
}
function evaluateShift(left:TypedInteger,right:TypedInteger,op:"<<"|">>",policy:IntegerConstantPolicy):IntegerConstantResult {
  // Each shift operand is independently integer-promoted; the right operand
  // never changes the promoted left type or its width via usual conversions.
  const l=promoted(left),r=promoted(right),info=integerInfo(l.type);
  if(r.value<0n||r.value>=BigInt(info.bits))return invalid("integer shift count outside promoted left operand width");
  if(op==="<<") {
    if(info.signed&&l.value<0n)return invalid("negative signed left shift is not supported");
    return arithmeticResult(l.type,l.value<<r.value,"left shift");
  }
  if(info.signed&&l.value<0n&&policy.negativeRightShift!=="arithmetic")
    return invalid("implementation-defined negative signed right shift requires explicit arithmetic policy");
  // BigInt >> supplies arithmetic shift for a signed negative input; unsigned
  // promoted values are nonnegative, hence their shift is logical.
  return constant(l.type,l.value>>r.value);
}
function evaluateBinary(left:TypedInteger,right:TypedInteger,op:IntegerConstantBinaryOperator,policy:IntegerConstantPolicy):IntegerConstantResult {
  if(op==="<<"||op===">>")return evaluateShift(left,right,op,policy);
  const {type,left:a,right:b}=usualArithmeticOperands(left,right),info=integerInfo(type);
  switch(op) {
    case "+":return arithmeticResult(type,a+b,"addition");
    case "-":return arithmeticResult(type,a-b,"subtraction");
    case "*":return arithmeticResult(type,a*b,"multiplication");
    case "/":case "%": {
      if(b===0n)return invalid("integer division or remainder by zero");
      const quotient=a/b,remainder=a%b;
      // Both / and % are invalid if their shared quotient is not representable
      // (including MIN / -1), even though the mathematical remainder is 0.
      if(info.signed&&!integerRepresentable(quotient,type))return invalid("signed integer quotient overflow");
      // An exact negative quotient/remainder is unambiguous; C89 leaves
      // rounding direction implementation-defined only when inexact.
      if(info.signed&&(a<0n||b<0n)&&remainder!==0n&&policy.negativeDivision!=="truncate-toward-zero")
        return invalid("implementation-defined negative integer division/remainder requires explicit truncation policy");
      return constant(type,op==="/"?quotient:remainder);
    }
    case "&":case "|":case "^": {
      if(info.signed&&(a<0n||b<0n)&&policy.signedBitwise!=="twos-complement")
        return invalid("implementation-defined negative signed bitwise operation requires explicit two's-complement policy");
      // Treat finite word bits explicitly when signed-negative bitwise policy
      // is enabled; this does not infer a signed arithmetic wrapping rule.
      const bitsA=BigInt.asUintN(info.bits,a),bitsB=BigInt.asUintN(info.bits,b);
      const bits=op==="&"?bitsA&bitsB:op==="|"?bitsA|bitsB:bitsA^bitsB;
      return constant(type,convertInteger(bits,type));
    }
  }
}

/** Evaluate an entirely supported constant grammar, using the declared C89
 * target types rather than JavaScript number/bitwise arithmetic. Unsupported
 * names, calls, pointer expressions and other nonconstant nodes give
 * no-match. A recognized whole constant expression with invalid arithmetic
 * gives invalid; if any subtree is nonconstant, the full expression is a
 * no-match even when another subtree contains invalid constant arithmetic.
 * The caller must not use a no-match to imply that expression is valid C.
 */
export function evaluateIntegerConstant(expression:IntegerConstantExpression,policy:IntegerConstantPolicy={}):IntegerConstantResult {
  if(!policy||!validPolicy(policy))return invalid("invalid target integer constant evaluation policy");
  // Keep unexpected malformed object/type diagnostics in the invalid result
  // channel without ever silently converting them to a scalar value.
  const fold=(expr:IntegerConstantExpression):IntegerConstantResult=>{
    if(!expr||typeof expr!=="object")return noMatch;
    switch(expr.kind) {
      case "number":return literal(expr.value,expr.sourceIntegerType??"int");
      case "integer-literal":return literal(expr.value,expr.integerType);
      case "cast": {
        const value=fold(expr.value);
        if(value.kind!=="constant")return value;
        const target=castTarget(expr.type);
        if(!target)return invalid("unsupported integer constant cast type");
        if(integerInfo(target).signed&&!integerRepresentable(value.value,target)&&policy.signedConversion!=="twos-complement")
          return invalid("implementation-defined out-of-range signed integer cast requires explicit two's-complement policy");
        return constant(target,convertInteger(value.value,target));
      }
      case "neg": {
        const value=fold(expr.value);
        if(value.kind!=="constant")return value;
        const p=promoted(value);
        return arithmeticResult(p.type,-p.value,"unary negation");
      }
      case "binary": {
        if(!binaryOperators.includes(expr.op))return noMatch;
        const left=fold(expr.left),right=fold(expr.right);
        if(left.kind==="no-match"||right.kind==="no-match")return noMatch;
        if(left.kind==="invalid")return left;
        if(right.kind==="invalid")return right;
        return evaluateBinary(left,right,expr.op,policy);
      }
      default:return noMatch;
    }
  };
  try{return fold(expression);}catch(error){return invalid(error instanceof Error?error.message:String(error));}
}
