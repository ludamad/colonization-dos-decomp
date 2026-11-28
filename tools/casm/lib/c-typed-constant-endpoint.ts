// Checked gateway for non-legacy integer literals. The old lowerer treats
// `number` as a signed 16-bit immediate; typed literals may only enter that
// path after target C89 conversion has been established at a real endpoint.
import type { Expr, Hints, Stmt } from "./c-ast.ts";
import { evaluateIntegerConstant, type IntegerConstantPolicy } from "./c-integer-constant.ts";
import { convertInteger, fixedWidthType, integerInfo, integerPromotion, integerRepresentable,
  type FixedWidthInteger, type TypedInteger } from "./c-types.ts";

export type ConstantDestination=Extract<FixedWidthInteger,"int16"|"uint16"|"int32"|"uint32">;
export const isConstantDestination=(type:string|undefined):type is ConstantDestination=>
  type!==undefined&&["int16","uint16","int32","uint32"].includes(type);
interface TypedLiteralDetectionOptions {
  /** A legacy exact -32768 store to a verified region word needs no new
   * evaluator: the destination conversion is already owned by the region. */
  readonly regionWordDestination?:(name:string)=>boolean;
  readonly legacyWordDestination?:(name:string)=>boolean;
}
const legacyLong=(node:unknown):boolean=>!!node&&typeof node==="object"&&
  (node as Record<string,unknown>).kind==="number"&&
  (node as Record<string,unknown>).sourceIntegerType==="long"&&
  (node as Record<string,unknown>).value===-32768;
// A narrow unsigned cast of a purely additive/bitwise word expression
// depends only on its low 16 bits. Preserve existing explicit low-word
// schedules, but never hide division, shifts, calls, or a newly typed literal.
function legacyModuloTree(node:unknown):boolean {
  if(!node||typeof node!=="object")return false;
  const n=node as Record<string,unknown>;
  if(n.kind==="name")return true;
  if(n.kind==="number")return !n.sourceIntegerType||legacyLong(n);
  return n.kind==="binary"&&["+","-","&","|","^"].includes(String(n.op))&&legacyModuloTree(n.left)&&legacyModuloTree(n.right);
}
export function containsTypedIntegerLiteral(node:unknown,options:TypedLiteralDetectionOptions={}):boolean {
  if(Array.isArray(node))return node.some(n=>containsTypedIntegerLiteral(n,options));
  if(!node||typeof node!=="object")return false;
  const entry=node as Record<string,unknown>;
  if(entry.kind==="integer-literal")return entry.callArgument!==true;
  if(legacyLong(entry))return true;
  if(entry.kind==="cast"&&(entry.type==="uint16_t"&&legacyModuloTree(entry.value)||entry.type==="int16_t"&&legacyLong(entry.value)))return false;
  // Bitwise compound assignment converts its result back to the word
  // lvalue. For the one legacy long mask, low bits and signed-word range
  // are preserved by the target two's-complement operation. The normal
  // Lowerer still validates the actual lvalue type/storage and encoding.
  const legacyMask=entry.kind==="compound"&&!entry.target&&typeof entry.dest==="string"&&
    !!(options.legacyWordDestination?.(entry.dest)||options.regionWordDestination?.(entry.dest))&&
    ["&=","|=","^="].includes(String(entry.op))&&legacyLong(entry.value);
  const regionWord=entry.kind==="assign"&&!entry.target&&!entry.indirect&&!entry.indirectPost&&
    typeof entry.dest==="string"&&!!options.regionWordDestination?.(entry.dest)&&legacyLong(entry.value);
  return Object.entries(entry).some(([k,v])=>k!=="hints"&&!(k==="value"&&(legacyMask||regionWord))&&containsTypedIntegerLiteral(v,options));
}
function take(hints:Hints,key:string,expected:string):boolean {
  const value=hints[key];
  if(value===undefined)return false;
  if(value!==expected)throw new Error(`unsupported ${key}=${value}`);
  delete hints[key];return true;
}
function constantPolicy(hints:Hints):IntegerConstantPolicy {
  return {
    signedConversion:take(hints,"signed-conversion","twos-complement-wrap")?"twos-complement":"reject",
    negativeDivision:take(hints,"constant-division","truncate-toward-zero")?"truncate-toward-zero":"reject",
    negativeRightShift:take(hints,"constant-right-shift","arithmetic")?"arithmetic":"reject",
    signedBitwise:take(hints,"constant-bitwise","twos-complement")?"twos-complement":"reject",
  };
}
function evaluateWithPolicy(expr:Expr,policy:IntegerConstantPolicy):TypedInteger {
  const result=evaluateIntegerConstant(expr,policy);
  if(result.kind==="invalid")throw new Error(result.reason);
  if(result.kind!=="constant")throw new Error("signed word literal out of range or typed integer literal requires a wholly constant expression at a checked destination");
  return result;
}
/** Evaluate and convert to a declared C destination. Narrow signed casts
 * and signed assignment conversion need explicit target policy; unsigned
 * conversion takes the C-defined modulo result, not an arbitrary word mask. */
export function convertTypedConstant(expr:Expr,destination:ConstantDestination,hints:Hints):TypedInteger {
  const policy=constantPolicy(hints),value=evaluateWithPolicy(expr,policy),type=fixedWidthType(destination);
  if(integerInfo(type).signed&&!integerRepresentable(value.value,type)&&policy.signedConversion!=="twos-complement")
    throw new Error("implementation-defined signed destination conversion requires signed-conversion=twos-complement-wrap");
  return {type,value:convertInteger(value.value,type)};
}
type CallArgumentTypeResolver=(call:Extract<Expr,{kind:"call"}>,index:number)=>string|undefined;
function constantSyntax(expr:Expr):boolean {
  if(expr.kind==="number"||expr.kind==="integer-literal")return true;
  if(expr.kind==="neg"||expr.kind==="cast")return constantSyntax(expr.value);
  return expr.kind==="binary"&&constantSyntax(expr.left)&&constantSyntax(expr.right);
}
function directStatementCall(node:unknown):Extract<Expr,{kind:"call"}>|undefined {
  if(!node||typeof node!=="object")return undefined;
  const stmt=node as Stmt;
  if(stmt.kind==="call")return stmt.value?.kind==="call"?stmt.value:undefined;
  if(stmt.kind==="return"||stmt.kind==="assign"&&!stmt.target&&!stmt.indirect&&!stmt.indirectPost)
    return stmt.value?.kind==="call"?stmt.value:undefined;
  return undefined;
}
function needsWideArgumentConversion(call:Extract<Expr,{kind:"call"}>,index:number,resolve:CallArgumentTypeResolver|undefined,hints:Hints):boolean {
  const type=resolve?.(call,index),arg=call.args[index];
  if(type!=="int32"&&type!=="uint32"||!constantSyntax(arg))return false;
  // Preserve validation of pre-existing explicit zero schedules. Natural
  // newly typed literals still enter via containsTypedIntegerLiteral.
  if(hints["arg-wide-zero"]!==undefined&&(arg.kind==="number"&&arg.value===0||
     arg.kind==="cast"&&arg.value.kind==="number"&&arg.value.value===0))return false;
  return true;
}
export function containsWideConstantCall(node:unknown,resolve:CallArgumentTypeResolver|undefined):boolean {
  if(!resolve||!node||typeof node!=="object")return false;
  const call=directStatementCall(node),stmt=node as Stmt;
  if(call&&call.args.some((_,i)=>needsWideArgumentConversion(call,i,resolve,stmt.hints)))return true;
  if((stmt.kind==="if"||stmt.kind==="while"||stmt.kind==="do")&&stmt.condition?.kind==="compare") {
    const condition=stmt.condition,hints={...stmt.hints,...condition.hints};
    for(const value of [condition.left,condition.right])if(value.kind==="call"&&
      value.args.some((_,i)=>needsWideArgumentConversion(value,i,resolve,hints)))return true;
  }
  return Object.values(node).some(child=>containsWideConstantCall(child,resolve));
}
export interface TypedConstantEndpoints {
  readonly returnType:string|undefined;
  readonly legacyWordDestination?:(name:string)=>boolean;
  /** Resolved full-width value operand, never an arbitrary word/pointer. */
  readonly wideComparisonType?:(expression:Expr)=>"int32"|"uint32"|undefined;
  readonly validReturnDestination?:(stmt:Extract<Stmt,{kind:"return"}>,type:ConstantDestination)=>boolean;
  readonly assignmentType:(stmt:Extract<Stmt,{kind:"assign"}>)=>string|undefined;
  readonly callArgumentType?:CallArgumentTypeResolver;
  readonly fail:(line:number,message:string)=>never;
}
/** Validate all non-legacy literal sites. A word store/return has an actual
 * destination conversion and can safely use the old word immediate
 * AST after normalization, carrying its converted value and source type. Wide values retain their type until the pair
 * emitter materializes them. Word comparison normalizes only a promoted
 * 16-bit constant; an explicit unsigned cast retains its signedness.
 * Other contexts fail closed rather than silently truncating a long. */
export function normalizeTypedIntegerEndpoints(stmts:Stmt[],host:TypedConstantEndpoints):void {
  const reject=(line:number)=>host.fail(line,"signed word literal out of range or typed integer literal requires a checked scalar destination");
  const policyKeys=["signed-conversion","constant-division","constant-right-shift","constant-bitwise"];
  const clearPolicies=(...maps:Hints[])=>{for(const hints of maps)for(const key of policyKeys)delete hints[key];};
  const normalizeCallArguments=(call:Extract<Expr,{kind:"call"}>,hints:Hints):number=>{
    let count=0;
    for(const [index,arg] of call.args.entries()) {
      if(!containsTypedIntegerLiteral(arg)&&!needsWideArgumentConversion(call,index,host.callArgumentType,hints))continue;
      const destination=host.callArgumentType?.(call,index);
      if(!isConstantDestination(destination))throw new Error("signed word literal out of range or typed integer literal requires a declared scalar call argument destination");
      const converted=convertTypedConstant(arg,destination,{...hints});
      if(destination.endsWith("32")) {
        if(hints["arg-wide-zero"]!==undefined&&converted.value===0n)
          call.args[index]={kind:"cast",type:destination+"_t" as "int32_t"|"uint32_t",value:{kind:"number",value:0}};
        else call.args[index]={kind:"integer-literal",value:Number(converted.value),integerType:converted.type,callArgument:true};
      } else call.args[index]={kind:"number",value:Number(converted.value),sourceIntegerType:converted.type};
      ++count;
    }
    return count;
  };
  // A direct call used as a leaf comparison operand owns the same
  // argument conversions as a direct call statement. Preserve policy
  // hints until both the arguments and the predicate constant are checked.
  const normalizeConditionCalls=(stmt:Extract<Stmt,{kind:"if"|"while"|"do"}>):number=>{
    const cond=stmt.condition;
    if(cond.kind!=="compare")return 0;
    const hints={...stmt.hints,...cond.hints};
    const calls=[cond.left,cond.right].filter((e):e is Extract<Expr,{kind:"call"}>=>e.kind==="call");
    const needs=calls.some(call=>containsTypedIntegerLiteral(call)||call.args.some((_,i)=>needsWideArgumentConversion(call,i,host.callArgumentType,hints)));
    if(!needs)return 0;
    if(Object.keys(cond.hints).some(key=>Object.hasOwn(stmt.hints,key)))throw new Error("duplicate comparison lowering hint");
    return calls.reduce((count,call)=>count+normalizeCallArguments(call,hints),0);
  };
  const normalizeWidePredicate=(stmt:Extract<Stmt,{kind:"if"|"while"|"do"}>):boolean=>{
    const cond=stmt.condition;
    if(cond.kind!=="compare"||cond.namedTruth||cond.op!=="=="&&cond.op!=="!=")return false;
    const leftTyped=containsTypedIntegerLiteral(cond.left),rightTyped=containsTypedIntegerLiteral(cond.right);
    if(leftTyped===rightTyped)return false;
    const constantSide=leftTyped?"left":"right",valueSide=leftTyped?"right":"left";
    const destination=host.wideComparisonType?.(cond[valueSide]);
    if(!destination)return false;
    if(Object.keys(cond.hints).some(key=>Object.hasOwn(stmt.hints,key)))
      throw new Error("duplicate comparison lowering hint");
    const combined={...stmt.hints,...cond.hints},policy=constantPolicy(combined);
    const value=evaluateWithPolicy(cond[constantSide],policy),type=fixedWidthType(destination);
    if(value.type!==type)throw new Error("typed wide comparison requires matching signed or unsigned 32-bit constant type");
    for(const key of ["signed-conversion","constant-division","constant-right-shift","constant-bitwise"]){
      delete stmt.hints[key];delete cond.hints[key];
    }
    // Preserve the type through the real wide predicate endpoint; do not
    // normalize to a narrow numeric AST or truncate either half.
    cond[constantSide]={kind:"integer-literal",value:Number(value.value),integerType:value.type};
    return true;
  };
  const normalize=(stmt:Stmt):void=>{
    if(!containsTypedIntegerLiteral(stmt,{legacyWordDestination:host.legacyWordDestination})&&!containsWideConstantCall(stmt,host.callArgumentType))return;
    try {
      const directCall=directStatementCall(stmt);
      if(directCall&&(containsTypedIntegerLiteral(directCall)||directCall.args.some((_,i)=>needsWideArgumentConversion(directCall,i,host.callArgumentType,stmt.hints)))) {
        if(!host.callArgumentType)return reject(stmt.line);
        if(normalizeCallArguments(directCall,stmt.hints))clearPolicies(stmt.hints);
        return;
      }
      if(stmt.kind==="return"||stmt.kind==="assign"&&!stmt.target&&!stmt.indirect&&!stmt.indirectPost) {
        if(!stmt.value||!containsTypedIntegerLiteral(stmt.value))return reject(stmt.line);
        const destination=stmt.kind==="return"?host.returnType:host.assignmentType(stmt);
        if(!isConstantDestination(destination))return reject(stmt.line);
        if(stmt.kind==="return"&&host.validReturnDestination&&!host.validReturnDestination(stmt,destination))
          throw new Error("typed constant return requires a matching allocated return slot or retvalue=direct");
        const wide=destination.endsWith("32"),converted=convertTypedConstant(stmt.value,destination,wide?{...stmt.hints}:stmt.hints);
        if(!wide)stmt.value={kind:"number",value:Number(converted.value),sourceIntegerType:converted.type};
        return;
      }
      if(stmt.kind==="if") {
        const convertedArgs=normalizeConditionCalls(stmt);
        if(containsTypedIntegerLiteral(stmt.condition)&&!normalizeWidePredicate(stmt)) {
          const cond=stmt.condition,encoding=cond.kind==="compare"?(cond.hints.cmp??stmt.hints.cmp):undefined;
          if(cond.kind!=="compare"||!["mem16-imm8","mem16-imm16"].includes(encoding??"")||
             containsTypedIntegerLiteral(cond.left)||!containsTypedIntegerLiteral(cond.right))return reject(stmt.line);
          if(Object.keys(cond.hints).some(key=>Object.hasOwn(stmt.hints,key)))
            throw new Error("duplicate comparison lowering hint");
          const combined={...stmt.hints,...cond.hints},policy=constantPolicy(combined),value=evaluateWithPolicy(cond.right,policy);
          for(const key of ["signed-conversion","constant-division","constant-right-shift","constant-bitwise"]) {
            delete stmt.hints[key];delete cond.hints[key];
          }
          const type=integerPromotion(value.type),info=integerInfo(type);
          if(info.bits!==16)throw new Error("typed word comparison cannot truncate a promoted long constant");
          const bits=Number(BigInt.asIntN(16,value.value));
          cond.right=info.signed?{kind:"number",value:bits}:{kind:"cast",type:"uint16_t",value:{kind:"number",value:bits}};
        }
        if(convertedArgs&&stmt.condition.kind==="compare")clearPolicies(stmt.hints,stmt.condition.hints);
        stmt.body.forEach(normalize);stmt.alternative?.forEach(normalize);return;
      }
      if(stmt.kind==="block") {stmt.body.forEach(normalize);return;}
      if(stmt.kind==="while"||stmt.kind==="do") {
        const convertedArgs=normalizeConditionCalls(stmt);
        if(containsTypedIntegerLiteral(stmt.condition)&&!normalizeWidePredicate(stmt))return reject(stmt.line);
        if(convertedArgs&&stmt.condition.kind==="compare")clearPolicies(stmt.hints,stmt.condition.hints);
        stmt.body.forEach(normalize);return;
      }
      if(stmt.kind==="for") {
        if(containsTypedIntegerLiteral([stmt.condition,stmt.initializer,stmt.step]))return reject(stmt.line);
        stmt.body.forEach(normalize);return;
      }
      if(stmt.kind==="switch") {
        if(containsTypedIntegerLiteral(stmt.value))return reject(stmt.line);
        stmt.cases.forEach(c=>c.body.forEach(normalize));return;
      }
      reject(stmt.line);
    } catch(error) {
      host.fail(stmt.line,error instanceof Error?error.message:String(error));
    }
  };
  stmts.forEach(normalize);
}

/** High then low word of an already converted typed stack argument. The
 * marker is introduced only by the declared parameter endpoint, never by
 * the source lexer. The emitter still checks matching destination type. */
export function typedWideArgumentWords(expr:Expr,destination:"int32"|"uint32"):
    readonly [number,number]|undefined {
  if(expr.kind!=="integer-literal"||expr.callArgument!==true)return undefined;
  const type=fixedWidthType(destination);
  if(expr.integerType!==type||!integerRepresentable(expr.value,type))
    throw new Error("typed wide call constant does not match its declared parameter type");
  const bits=BigInt.asUintN(32,BigInt(expr.value));
  return [Number(bits>>16n),Number(bits&65535n)];
}

/** A checked unsigned word value may be encoded using a sign-extended
 * byte immediate when its exact 16-bit pattern permits it. Legacy raw
 * word literals retain their previous numeric interpretation. */
export function wordArgumentImmediate(expr:Extract<Expr,{kind:"number"}>):number {
  return expr.sourceIntegerType==="unsigned-int"&&expr.value>=32768&&expr.value<=65535?expr.value-65536:expr.value;
}
