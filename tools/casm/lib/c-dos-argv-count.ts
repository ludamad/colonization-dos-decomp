import type {Stmt} from "./c-ast.ts";
import {parseC} from "./c-parse.ts";
import type {AbiEffect,EffectRegister} from "./segmented-ir.ts";

export interface DosArgvCountBinding {
  readonly name:string;
  readonly register:"di"|"dx";
  readonly type:"uint16";
}
export interface DosArgvCountOptions {
  readonly argumentCount:DosArgvCountBinding;
  readonly byteCount:DosArgvCountBinding;
  readonly directionFlag:"clear";
  /** The cursor's selected DS input is nonvolatile and readable through
   * the first CR or NUL; offsets do not wrap before that terminator. */
  readonly scanDomain:"terminated-nonvolatile";
  readonly labelPrefix:string;
  readonly liveAcross?:readonly EffectRegister[];
}
export interface DosArgvCountPlan {
  readonly lines:readonly string[];
  readonly argumentCount:string;
  readonly byteCount:string;
  readonly virtualNames:readonly string[];
  readonly initialArgumentCount:number;
  readonly startOffset:number;
  readonly segmentSlot:number;
  readonly effect:AbiEffect;
  readonly requiresDirectionFlag:"clear";
  readonly leavesDirectionFlag:"clear";
  readonly usesInputByteCount:true;
  readonly outputRegisters:readonly ["di","dx"];
}

const names=["shape_argc","shape_bytes","shape_cursor","shape_ch","shape_done","shape_quoted","shape_run"] as const;
type ShapeName=typeof names[number];
const literalMarkers={initialArgumentCount:0x7001,startOffset:0x7002,segmentSlot:0x7003} as const;
type LiteralName=keyof typeof literalMarkers;
// This ordinary C shape is deliberately narrow: both count outputs,
// segment selection, all byte reads/rewinds, quote transitions and run
// rounding are stated in C. The specialized schedule eliminates the
// purely virtual done/quoted booleans via control flow and fuses adjacent
// DS byte reads and cursor increments into LODSB. No hint supplies parsing
// semantics and no application address is fixed by the matcher.
const shapeSource=`
// @casm argv-count=cursor df=clear scan-domain=terminated-nonvolatile
shape_argc = 0x7001;
uint16_t shape_cursor = 0x7002;
dos_set_ds(dos_ds_load16(0x7003));
uint8_t shape_ch;
uint16_t shape_done = 0;
while (shape_done == 0) {
    do {
        shape_ch = dos_ds_load8(shape_cursor);
        ++shape_cursor;
    } while (shape_ch == 0x20 || shape_ch == 0x09);
    if (shape_ch == 0x0d || shape_ch == 0) break;
    ++shape_argc;
    --shape_cursor;
    uint16_t shape_quoted = 0;
    while (1 != 0) {
        shape_ch = dos_ds_load8(shape_cursor);
        ++shape_cursor;
        if (shape_quoted == 0 && (shape_ch == 0x20 || shape_ch == 0x09)) break;
        if (shape_ch == 0x0d || shape_ch == 0) {
            shape_done = 1;
            break;
        }
        if (shape_ch == 0x22) {
            shape_quoted ^= 1;
            continue;
        }
        if (shape_ch == 0x5c) {
            uint16_t shape_run = 0;
            do {
                ++shape_run;
                shape_ch = dos_ds_load8(shape_cursor);
                ++shape_cursor;
            } while (shape_ch == 0x5c);
            if (shape_ch != 0x22) {
                shape_bytes += shape_run;
                --shape_cursor;
                continue;
            }
            shape_bytes += (shape_run >> 1) + (shape_run & 1);
            if ((shape_run & 1) == 0) { shape_quoted ^= 1; }
            continue;
        }
        ++shape_bytes;
    }
}
`;
const shape=parseC(shapeSource,1,"<generic DOS argv count shape>",new Map());
const identifier=(name:unknown):name is string=>typeof name==="string"&&/^[A-Za-z_]\w*$/.test(name)&&
  !/^dos_|^__|^_[A-Z]/.test(name);
const word=(value:unknown,max=65535):value is number=>typeof value==="number"&&Number.isInteger(value)&&value>=0&&value<=max;
const resources:readonly EffectRegister[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","cs","flags"];
const effects:readonly EffectRegister[]=["ax","cx","dx","si","di","ds","flags"];
const hex=(value:number)=>`0x${value.toString(16).toUpperCase().padStart(4,"0")}`;

/** Strict structural match (alpha-renaming only), then specialize the
 * two-state quote lexer to an exact branch schedule. The input/output
 * binding names are certified by the caller; virtual locals cannot alias
 * those bindings, one another, or target-memory intrinsics. The C shape
 * has no user calls, hidden memory writes, escaped locals, or evaluation
 * reordering. Incoming DX is the caller's initial byte count; DI is
 * replaced by the explicit source initializer. The selected DS is left
 * installed and all byte counts are modulo 16 bits.
 */
export function planDosArgvCount(stmts:readonly Stmt[],options:DosArgvCountOptions):DosArgvCountPlan {
  const fail=(detail:string):never=>{throw new Error("DOS argv count requires "+detail);};
  const {argumentCount,byteCount,directionFlag,scanDomain,labelPrefix}=options;
  if(!argumentCount||!byteCount||argumentCount.register!=="di"||byteCount.register!=="dx"||
     argumentCount.type!=="uint16"||byteCount.type!=="uint16"||!identifier(argumentCount.name)||
     !identifier(byteCount.name)||argumentCount.name===byteCount.name)
    return fail("distinct typed DI and DX word outputs");
  if(directionFlag!=="clear"||scanDomain!=="terminated-nonvolatile")
    return fail("DF clear and a readable terminated nonvolatile input");
  if(typeof labelPrefix!=="string"||!/^\.[A-Za-z_]\w*$/.test(labelPrefix))
    return fail("a unique local label prefix");
  if(options.liveAcross?.some(r=>!resources.includes(r)||effects.includes(r)))
    return fail("no live incoming register or flag overwritten by cursor lowering");

  const alpha=new Map<ShapeName,string>([["shape_argc",argumentCount.name],["shape_bytes",byteCount.name]]);
  const used=new Set(alpha.values());
  const literals=new Map<LiteralName,number>();
  const literalNames=Object.keys(literalMarkers) as LiteralName[];
  const compare=(expected:unknown,actual:unknown):boolean=>{
    if(typeof expected==="string"&&names.includes(expected as ShapeName)) {
      const role=expected as ShapeName, prior=alpha.get(role);
      if(prior!==undefined)return prior===actual;
      if(!identifier(actual)||used.has(actual))return false;
      alpha.set(role,actual);used.add(actual);
      return true;
    }
    if(typeof expected==="number") {
      const literal=literalNames.find(n=>literalMarkers[n]===expected);
      if(literal!==undefined) {
        const prior=literals.get(literal);
        if(prior!==undefined)return prior===actual;
        if(!word(actual,literal==="initialArgumentCount"?65535:65534))return false;
        literals.set(literal,actual);
        return true;
      }
      return expected===actual;
    }
    if(expected===null||typeof expected!=="object")return expected===actual;
    if(actual===null||typeof actual!=="object")return false;
    if(Array.isArray(expected))
      return Array.isArray(actual)&&expected.length===actual.length&&expected.every((entry,index)=>compare(entry,actual[index]));
    if(Array.isArray(actual))return false;
    const e=expected as Record<string,unknown>,a=actual as Record<string,unknown>;
    const keys=Object.keys(e).filter(k=>k!=="line");
    return keys.length===Object.keys(a).filter(k=>k!=="line").length&&
      keys.every(key=>Object.hasOwn(a,key)&&compare(e[key],a[key]));
  };
  if(!compare(shape,stmts)||alpha.size!==names.length||literals.size!==literalNames.length)
    return fail("the ordinary two-state byte cursor count loop with exact side effects");
  const initialArgumentCount=literals.get("initialArgumentCount")!,startOffset=literals.get("startOffset")!,
    segmentSlot=literals.get("segmentSlot")!;
  const p=labelPrefix,skip=p+"_skip",done=p+"_done";
  const mode=(quoted:boolean)=>quoted?p+"_quoted":p+"_unquoted";
  const rewind=(quoted:boolean)=>mode(quoted)+"_rewind";
  const run=(quoted:boolean)=>mode(quoted)+"_run";
  const slash=(quoted:boolean)=>mode(quoted)+"_slash";
  const quoteRun=(quoted:boolean)=>mode(quoted)+"_quote_run";
  const terminal=()=>["    cmp al, 0x0D",`    jz ${done}`,"    or.r al, al",`    jz ${done}`];
  const blanks=()=>["    cmp al, 0x20",`    jz ${skip}`,"    cmp al, 0x09",`    jz ${skip}`];
  const state=(quoted:boolean):string[]=>[
    `${rewind(quoted)}:`,"    dec si",`${mode(quoted)}:`,"    lodsb",
    ...(!quoted?blanks():[]),...terminal(),
    "    cmp al, 0x22",`    jz ${mode(!quoted)}`,
    "    cmp al, 0x5C",`    jz ${slash(quoted)}`,
    "    inc dx",`    jmp short ${mode(quoted)}`,
    `${slash(quoted)}:`,"    xor.r cx, cx",`${run(quoted)}:`,"    inc cx","    lodsb",
    "    cmp al, 0x5C",`    jz ${run(quoted)}`,
    "    cmp al, 0x22",`    jz ${quoteRun(quoted)}`,
    "    add.r dx, cx",`    jmp short ${rewind(quoted)}`,
    `${quoteRun(quoted)}:`,"    mov.r ax, cx","    shr cx, 1","    adc.r dx, cx",
    "    test al, 0x01",`    jnz ${mode(quoted)}`,`    jmp short ${mode(!quoted)}`,
  ];
  const lines=[
    `    mov di, ${hex(initialArgumentCount)}`,`    mov si, ${hex(startOffset)}`,
    `    mov ds, word [${hex(segmentSlot)}]`,
    `${skip}:`,"    lodsb",...blanks(),...terminal(),"    inc di",
    ...state(false),...state(true),`${done}:`,
  ];
  return Object.freeze({lines:Object.freeze(lines),argumentCount:argumentCount.name,byteCount:byteCount.name,
    virtualNames:Object.freeze(names.slice(2).map(name=>alpha.get(name)!)),initialArgumentCount,startOffset,segmentSlot,
    effect:Object.freeze({writes:Object.freeze([...effects]),memory:"none"}),
    requiresDirectionFlag:"clear",leavesDirectionFlag:"clear",usesInputByteCount:true,outputRegisters:Object.freeze(["di","dx"] as const)});
}
