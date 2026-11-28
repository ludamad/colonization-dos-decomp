import type { Condition, Expr, Stmt } from "./c-ast.ts";
import type { FuncContext } from "./context.ts";
import type { NearStructLayout } from "./c-near-struct-field.ts";
import { matchBoundedDelimiterCopyLoop, planBoundedDelimiterCopyLoop,
  type BoundedDelimiterCopyPlan, type BoundedDelimiterCopyResource } from "./c-bounded-delimiter-copy.ts";

export type RawDelimiterFlagConsumer = "jz"|"jnz";

/** Identify only an immediately following direct equality transfer. The
 * function emitter supplies the actual adjacent raw instruction, never a
 * source hint or arbitrary search ahead. Aliases JE/JNE normalize to ZF. */
export function classifyRawDelimiterFlagConsumer(line:string|undefined):RawDelimiterFlagConsumer|undefined {
  if(typeof line!=="string")return undefined;
  const text=line.replace(/;.*/, "").trim();
  if(/[\r\n]/.test(text))return undefined;
  const m=/^(jz|jnz|je|jne)\s+(?:short\s+)?(?:0x[0-9a-f]+|\.?[A-Za-z_]\w*)$/i.exec(text);
  if(!m)return undefined;
  return ["jz","je"].includes(m[1].toLowerCase())?"jz":"jnz";
}

export interface BoundedDelimiterAdapterEnvironment {
  readonly func:FuncContext;
  /** Existing active bindings at the group, filtered through the host's
   * ordinary register liveness/initialization rules. No new aliases. */
  readonly activeBindings:ReadonlyMap<string,string>;
  readonly structs:ReadonlyMap<string,NearStructLayout>;
  /** The actual immediately following raw instruction, classified by the
   * function emitter. Undefined for a label, tag, or non-equality consumer. */
  readonly rawConsumer:RawDelimiterFlagConsumer|undefined;
  readonly nested:boolean;
  readonly unstructured:boolean;
  readonly insideCallArgument:boolean;
  readonly independentFlagsLive:boolean;
  readonly usedAfter:ReadonlySet<string>;
  readonly isReservedName:(name:string)=>boolean;
  readonly labelPrefix:string;
}

export interface BoundedDelimiterAdapterResult {
  readonly plan:BoundedDelimiterCopyPlan;
  readonly consumedStatements:4;
  readonly consumedHints:readonly string[];
  /** This final group must be followed by the asserted raw ZF consumer. */
  readonly flagsConsumer:RawDelimiterFlagConsumer;
}
const keys=["copy","df","es","count","memory","flags","loop-pad","disp"] as const;
const resources:readonly BoundedDelimiterCopyResource[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","cs","flags"];
function fail(reason:string):never {throw new Error("bounded delimiter frontend requires "+reason);}

// Restrict the already-lowered prefix to stack-neutral ordinary C. This
// admits a clamp and pointer binding but excludes calls (which can own
// outgoing stack words), branches to other islands, and segment changes.
function pureExpression(expr:Expr):boolean {
  if(expr.kind==="name"||expr.kind==="number")return true;
  if(expr.kind==="pointer-member")return !expr.index&&!expr.path?.length;
  if(expr.kind==="cast"||expr.kind==="neg")return pureExpression(expr.value);
  if(expr.kind==="binary")return pureExpression(expr.left)&&pureExpression(expr.right);
  return false;
}
function pureCondition(condition:Condition):boolean {
  return condition.kind==="compare"?pureExpression(condition.left)&&pureExpression(condition.right):
    pureCondition(condition.left)&&pureCondition(condition.right);
}
function safePrefix(stmt:Stmt):boolean {
  if(stmt.hints.copy!==undefined)return false;
  if(stmt.kind==="assign")return !stmt.declare&&!stmt.target&&!stmt.indirect&&pureExpression(stmt.value);
  if(stmt.kind==="if")return pureCondition(stmt.condition)&&stmt.body.every(safePrefix)&&
    (stmt.alternative?.every(safePrefix)??true);
  return false;
}

/** Adapt one final, explicit C copy island to the standalone machine
 * planner. The leading source contracts are assertions of the *defined
 * operation domain*, not inferred facts: DF clear, DS=ES, nonzero bounded
 * count, disjoint readable/writable extents including the private temporary
 * stack word and record field. The host must establish those assertions
 * against its supplied source/ABI before selecting the idiom. None of
 * these contracts creates a register binding or a proof of raw adjacency.
 *
 * This adapter only accepts existing typed raw imports at an established
 * mixed boundary, and only a final four-statement suffix. The optional
 * earlier C prefix may be lowered normally, but must be stack-neutral.
 * It changes neither the AST nor the active host state; the host emits the
 * result and conservatively invalidates register/memory/flag caches.
 */
export function adaptBoundedDelimiterCopyIsland(stmts:readonly Stmt[],position:number,
    env:BoundedDelimiterAdapterEnvironment):BoundedDelimiterAdapterResult|undefined {
  if(!Number.isInteger(position)||position<0||position>=stmts.length)return undefined;
  const first=stmts[position],hints=first.hints;
  if(hints.copy!=="bounded-delimiter")return undefined;
  if(Object.keys(hints).some(key=>!keys.some(allowed=>allowed===key))||hints.df!=="clear"||hints.es!=="ds"||
     hints.count!=="nonzero"||hints.memory!=="bounded-disjoint"||hints.flags!=="delimiter-equal"||
     hints["loop-pad"]!==undefined&&hints["loop-pad"]!=="nop"||
     hints.disp!==undefined&&hints.disp!=="byte"&&hints.disp!=="word")
    fail("explicit DF/ES/count/disjoint-memory/flag contracts and supported encoding hints");
  const match=matchBoundedDelimiterCopyLoop(stmts.slice(position));
  if(!match||match.declaresOriginalCount)fail("a final exact copy-until-delimiter group with an existing saved-count word");
  const fn=env.func;
  if(env.nested||env.unstructured||env.insideCallArgument||!fn.framed||!fn.rawByteLaneExportBoundary||
     !fn.savedRegs.includes("si")||!fn.savedRegs.includes("di")||
     env.rawConsumer!=="jz"&&env.rawConsumer!=="jnz"||!stmts.slice(0,position).every(safePrefix))
    fail("an outer mixed raw-framed boundary, saved SI/DI, stack-neutral prefix and adjacent raw ZF branch");
  if(env.usedAfter.has(match.byteLocal)||env.isReservedName(match.byteLocal)||fn.resolve(match.byteLocal)!==match.byteLocal||
     fn.params.includes(match.byteLocal)||fn.locals.includes(match.byteLocal)||fn.registerLocals.has(match.byteLocal)||
     fn.rawRegisterLocals.has(match.byteLocal)||fn.incomingRegs.has(match.byteLocal)||env.activeBindings.has(match.byteLocal))
    fail("a fresh nonescaping lexical byte temporary");
  // The frame parser independently guarantees unique declared raw
  // registers. Verify the same names/registers are still active, e.g. no
  // prefix call or register-consumption rule removed them.
  const expected=[[match.source,"si"],[match.destination,"di"],[match.count,"cx"],
                  [match.originalCount,"ax"],[match.record,"bx"]] as const;
  for(const [name,reg] of expected)
    if(fn.rawRegisterLocals.get(name)!==reg||env.activeBindings.get(name)!==reg||fn.splitRegisterReserved(reg))
      fail("matching existing active raw typed SI/DI/CX/AX/BX bindings");
  const pointer=(name:string,reg:"si"|"di")=>{
    const p=fn.nearPointer(name);
    if(!p||p.type!=="uint8"||p.elementSize!==1||fn.rawPointerValueOnly(name))
      fail("typed near unsigned byte pointer imports");
    return {name,kind:"near-pointer" as const,type:"uint8" as const,elementSize:1 as const,
      register:reg,initialized:true as const};
  };
  const word=(name:string,reg:"ax"|"cx")=>{
    const scalar=fn.stackScalar(name);
    if(!scalar||scalar.type!=="uint16"||scalar.elementSize!==2||scalar.register!==reg)
      fail("typed unsigned word raw count imports");
    return {name,kind:"word" as const,type:"uint16" as const,register:reg};
  };
  const record=fn.nearStructPointer(match.record),layout=record&&env.structs.get(record.structName);
  if(!record||!layout||fn.rawPointerValueOnly(match.record))fail("a typed near record pointer import with a declared layout");
  const groupNames=new Set(expected.map(([name])=>name)),live:BoundedDelimiterCopyResource[]=[];
  for(const [name,reg] of env.activeBindings)if(!groupNames.has(name)) {
    if(!resources.includes(reg as BoundedDelimiterCopyResource))fail("valid independent active register bindings");
    if(!live.includes(reg as BoundedDelimiterCopyResource))live.push(reg as BoundedDelimiterCopyResource);
  }
  for(const reg of ["ax","cx","si","di"] as const)if(fn.splitRegisterReserved(reg)&&!live.includes(reg))live.push(reg);
  if(env.independentFlagsLive)live.push("flags");
  const plan=planBoundedDelimiterCopyLoop(match,{
    source:pointer(match.source,"si"),destination:pointer(match.destination,"di"),
    count:{...word(match.count,"cx"),initialized:true},originalCount:{...word(match.originalCount,"ax"),writable:true},
    record:{name:match.record,kind:"near-struct-pointer",register:"bx",initialized:true,layout},
  },{directionFlag:"clear",esEqualsDS:true,countNonzero:true,extents:"bounded-disjoint",byteLocalDeadAfter:true,
    flagsExport:"delimiter-equal",labelPrefix:env.labelPrefix,padding:hints["loop-pad"]==="nop"?"nop":"none",
    fieldDisplacement:hints.disp as "byte"|"word"|undefined,liveAcross:live});
  return Object.freeze({plan,consumedStatements:4,consumedHints:Object.freeze(Object.keys(hints)),flagsConsumer:env.rawConsumer});
}
