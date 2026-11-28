import type { Condition, Stmt } from "./c-ast.ts";
import { effectiveAddress16, type DisplacementEncoding16 } from "./c-effective-address.ts";
import type { NearStructLayout } from "./c-near-struct-field.ts";

export interface BoundedDelimiterCopyMatch {
  readonly source:string;
  readonly destination:string;
  readonly count:string;
  readonly originalCount:string;
  readonly declaresOriginalCount:boolean;
  readonly byteLocal:string;
  readonly delimiter:number;
  readonly record:string;
  readonly pointerField:string;
}

const namePattern=/^[A-Za-z_]\w*$/;
const unhinted=(stmt:{hints:Readonly<Record<string,string>>})=>Object.keys(stmt.hints).length===0;
function unequalLiteral(condition:Condition,name:string):number|undefined {
  return condition.kind==="compare"&&unhinted(condition)&&condition.op==="!="&&
    condition.left.kind==="name"&&condition.left.name===name&&condition.right.kind==="number"?
    condition.right.value:undefined;
}

/** Recognize only a full C copy-until-delimiter island. The saved count
 * remains distinct from the decremented count and the byte temporary is
 * lexical; it is not the AX result. The final store updates the record's
 * near source cursor without changing the last-byte comparison flags.
 *
 * The host validates/consumes the leading statement's machine hints.
 * All nested statements must be unhinted and exactly match the semantic
 * shape; no extra calls, stores, side effects, or loop control are hidden.
 */
export function matchBoundedDelimiterCopyLoop(stmts:readonly Stmt[]):BoundedDelimiterCopyMatch|undefined {
  const [save,decl,loop,writeback]=stmts;
  if(stmts.length!==4||save?.kind!=="assign"||save.target||save.indirect||save.value.kind!=="name"||
     save.declare&&save.declType!=="uint16_t"||decl?.kind!=="declare"||decl.declType!=="uint8_t"||
     decl.names.length!==1||!unhinted(decl)||loop?.kind!=="do"||loop.body.length!==3||!unhinted(loop)||
     writeback?.kind!=="assign"||writeback.declare||writeback.indirect||!unhinted(writeback)||
     writeback.target?.kind!=="pointer-member"||writeback.target.index||writeback.target.path?.length||
     writeback.dest!==writeback.target.name||writeback.value.kind!=="name")return undefined;
  const [load,store,step]=loop.body;
  const byte=decl.names[0],count=save.value.name;
  if(load.kind!=="assign"||load.declare||load.indirect||load.target||load.dest!==byte||!unhinted(load)||
     load.value.kind!=="post-deref"||load.value.field||load.value.op!=="inc"||
     store.kind!=="assign"||store.declare||!store.indirect||store.indirectPost!=="inc"||store.target||
     store.value.kind!=="name"||store.value.name!==byte||!unhinted(store)||
     step.kind!=="inc"||step.target||step.op!=="dec"||step.dest!==count||!unhinted(step))return undefined;
  const src=load.value.name,dst=store.dest,record=writeback.target.name;
  if(writeback.value.name!==src||loop.condition.kind!=="and")return undefined;
  const {left,right}=loop.condition;
  const delimiter=unequalLiteral(left,count)===0?unequalLiteral(right,byte):
    unequalLiteral(right,count)===0?unequalLiteral(left,byte):undefined;
  if(delimiter===undefined||!Number.isInteger(delimiter)||delimiter<0||delimiter>255)return undefined;
  const names=[src,dst,count,save.dest,byte,record];
  if(names.some(name=>!namePattern.test(name))||new Set(names).size!==names.length||!namePattern.test(writeback.target.field))
    return undefined;
  return Object.freeze({source:src,destination:dst,count,originalCount:save.dest,declaresOriginalCount:save.declare,
    byteLocal:byte,delimiter,record,pointerField:writeback.target.field});
}

export interface BoundedDelimiterCopyPointer {
  readonly name:string;
  readonly kind:"near-pointer";
  readonly type:"uint8";
  readonly elementSize:1;
  readonly register:"si"|"di";
  readonly initialized:true;
}
export interface BoundedDelimiterCopyWord {
  readonly name:string;
  readonly kind:"word";
  readonly type:"uint16";
  readonly register:"ax"|"cx";
}
export interface BoundedDelimiterCopyBindings {
  readonly source:BoundedDelimiterCopyPointer;
  readonly destination:BoundedDelimiterCopyPointer;
  readonly count:BoundedDelimiterCopyWord & {readonly initialized:true};
  readonly originalCount:BoundedDelimiterCopyWord & {readonly writable:true};
  readonly record:{readonly name:string;readonly kind:"near-struct-pointer";readonly register:"bx";
    readonly initialized:true;readonly layout:NearStructLayout};
}
export type BoundedDelimiterCopyResource="ax"|"bx"|"cx"|"dx"|"si"|"di"|"bp"|"sp"|"ds"|"es"|"ss"|"cs"|"flags";
export interface BoundedDelimiterCopyOptions {
  readonly directionFlag:"clear";
  readonly esEqualsDS:true;
  readonly countNonzero:true;
  /** Both extents contain count bytes and their final one-past addresses
   * are representable. The source and destination do not overlap. The
   * record pointer field and temporarily pushed stack word are disjoint
   * from both extents and each other. */
  readonly extents:"bounded-disjoint";
  /** The lexical byte local does not escape; AX is restored to the saved
   * original count, not a representation of that byte. */
  readonly byteLocalDeadAfter:true;
  readonly flagsExport:"delimiter-equal";
  readonly labelPrefix:string;
  readonly padding?:"nop"|"none";
  readonly fieldDisplacement?:DisplacementEncoding16;
  /** Independent incoming values, not the C variables updated by this
   * loop, must survive the entire island. */
  readonly liveAcross?:readonly BoundedDelimiterCopyResource[];
}
export interface BoundedDelimiterCopyPlan {
  readonly lines:readonly string[];
  readonly match:BoundedDelimiterCopyMatch;
  readonly clobbers:readonly ["ax","cx","si","di","flags"];
  readonly preserves:readonly BoundedDelimiterCopyResource[];
  readonly resultRegisters:Readonly<{originalCount:"ax";remainingCount:"cx";source:"si";destination:"di"}>;
  readonly flags:"zf-is-delimiter-equality";
  readonly stackDelta:0;
  readonly temporaryStackBytes:2;
  readonly sourceRead:Readonly<{segment:"ds";base:"si";width:1;frequency:"once-per-iteration"}>;
  readonly destinationWrite:Readonly<{segment:"es";base:"di";width:1;frequency:"once-per-iteration"}>;
  readonly recordWrite:Readonly<{segment:"ds";base:"bx";offset:number;width:2}>;
  readonly countRange:readonly [1,65535];
}
const resources:readonly BoundedDelimiterCopyResource[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","cs","flags"];
function fail(reason:string):never { throw new Error("bounded delimiter copy requires "+reason); }

/** Emit the byte-for-byte 8086 bounded delimiter loop with CX/LOOPNZ and
 * an AH delimiter. Every iteration makes exactly one read and one write
 * at the old pointer values, then advances the byte pointers and decreases
 * CX. CMP supplies ZF and LOOPNZ, POP AX, and the final MOV preserve that
 * ZF until the raw caller consumes it. No other final flag is claimed.
 *
 * The source and destination are already in SI/DI; the caller owns saved
 * register ABI and DS/ES/DF setup. Stack storage for the one balanced PUSH
 * CX/POP AX must be valid and independent of referenced objects. No guard
 * is generated because the matched do/while requires a nonzero bound.
 */
export function planBoundedDelimiterCopyLoop(match:BoundedDelimiterCopyMatch,bindings:BoundedDelimiterCopyBindings,
    options:BoundedDelimiterCopyOptions):BoundedDelimiterCopyPlan {
  if(!match||!Number.isInteger(match.delimiter)||match.delimiter<0||match.delimiter>255||
     [match.source,match.destination,match.count,match.originalCount,match.byteLocal,match.record,match.pointerField]
       .some(name=>typeof name!=="string"||!namePattern.test(name))||
     new Set([match.source,match.destination,match.count,match.originalCount,match.byteLocal,match.record]).size!==6||
     typeof match.declaresOriginalCount!=="boolean")fail("a valid distinct typed semantic match");
  if(!options||options.directionFlag!=="clear"||options.esEqualsDS!==true)fail("DF clear and ES equal to DS");
  if(options.countNonzero!==true)fail("a proven nonzero unsigned word count");
  if(options.extents!=="bounded-disjoint")fail("bounded disjoint memory and stack extents");
  if(options.byteLocalDeadAfter!==true||options.flagsExport!=="delimiter-equal")
    fail("a nonescaping byte local and explicit delimiter-equality flag export");
  if(typeof options.labelPrefix!=="string"||!/^\.[A-Za-z_]\w*$/.test(options.labelPrefix))fail("a unique local label prefix");
  const padding=options.padding??"none";
  if(padding!=="none"&&padding!=="nop")fail("valid optional loop padding");
  const live=options.liveAcross??[];
  const clobbers=Object.freeze(["ax","cx","si","di","flags"] as const);
  if(!Array.isArray(live)||new Set(live).size!==live.length||live.some(reg=>!resources.includes(reg)))
    fail("a valid independent live-across set");
  if(live.some(reg=>clobbers.some(clobber=>clobber===reg)))fail("no independent live clobbered register or flag");
  const src=bindings?.source,dst=bindings?.destination,count=bindings?.count,saved=bindings?.originalCount,record=bindings?.record;
  if(!src||src.name!==match.source||src.kind!=="near-pointer"||src.type!=="uint8"||src.elementSize!==1||
     src.register!=="si"||src.initialized!==true||!dst||dst.name!==match.destination||dst.kind!=="near-pointer"||
     dst.type!=="uint8"||dst.elementSize!==1||dst.register!=="di"||dst.initialized!==true)
    fail("initialized typed near unsigned byte pointers in SI and DI");
  if(!count||count.name!==match.count||count.kind!=="word"||count.type!=="uint16"||count.register!=="cx"||
     count.initialized!==true||!saved||saved.name!==match.originalCount||saved.kind!=="word"||saved.type!=="uint16"||
     saved.register!=="ax"||saved.writable!==true)fail("CX unsigned count and AX unsigned original-count result");
  if(!record||record.name!==match.record||record.kind!=="near-struct-pointer"||record.register!=="bx"||
     record.initialized!==true)fail("an initialized independent near record pointer in BX");
  const layout=record.layout,field=layout?.fields.get(match.pointerField);
  if(!layout||!Number.isInteger(layout.size)||layout.size<2||layout.size>65536||!field||field.type!=="uint8*"||
     field.fieldSize!==2||!/^(?:0x)?[0-9a-f]+$/i.test(field.offset))fail("a declared two-byte near unsigned byte cursor field");
  const offset=parseInt(field.offset,16);
  if(!Number.isInteger(offset)||offset<0||offset+2>layout.size)fail("a cursor field within the record extent");
  const operand=effectiveAddress16({base:"bx",width:2,displacement:offset,encoding:options.fieldDisplacement});
  const loop=options.labelPrefix+"_loop",delimiter=match.delimiter.toString(16).toUpperCase().padStart(2,"0");
  const lines=[`    mov ah, 0x${delimiter}`,"    push cx",...(padding==="nop"?["    nop"]:[]),
    loop+":","    lodsb","    stosb","    cmp.r al, ah",`    loopnz ${loop}`,"    pop ax",`    mov ${operand}, si`];
  return Object.freeze({lines:Object.freeze(lines),match:Object.freeze({...match}),clobbers,
    preserves:Object.freeze(resources.filter(reg=>!clobbers.some(clobber=>clobber===reg))),
    resultRegisters:Object.freeze({originalCount:"ax",remainingCount:"cx",source:"si",destination:"di"}),
    flags:"zf-is-delimiter-equality",stackDelta:0,temporaryStackBytes:2,
    sourceRead:Object.freeze({segment:"ds",base:"si",width:1,frequency:"once-per-iteration"}),
    destinationWrite:Object.freeze({segment:"es",base:"di",width:1,frequency:"once-per-iteration"}),
    recordWrite:Object.freeze({segment:"ds",base:"bx",offset,width:2}), countRange:Object.freeze([1,65535] as const)});
}
