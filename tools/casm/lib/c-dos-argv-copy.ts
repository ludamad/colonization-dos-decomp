import type {Stmt} from "./c-ast.ts";
import {parseC} from "./c-parse.ts";
import type {AbiEffect,EffectRegister} from "./segmented-ir.ts";

export interface DosArgvCopyBinding {
  readonly name:string;
  readonly register:"si"|"di"|"bx";
  readonly type:"uint16";
}
export interface DosArgvCopyOptions {
  readonly sourceOffset:DosArgvCopyBinding;
  readonly destinationOffset:DosArgvCopyBinding;
  readonly vectorOffset:DosArgvCopyBinding;
  readonly directionFlag:"clear";
  /** Program name and command tail readable through NUL and CR/NUL
   * respectively; input is nonvolatile. All output string and vector
   * extents are allocated, non-wrapping and physically disjoint from the
   * input, one another, selector storage and existing private frame.
   * A private temporary word below SP is available for the balanced
   * segment-register transfer at the end. */
  readonly copyDomain:"terminated-nonvolatile-disjoint";
  /** Entry ES equals SS, so near offset-vector slots name copied strings. */
  readonly destinationSegment:"ss";
  readonly labelPrefix:string;
  readonly liveAcross?:readonly EffectRegister[];
}
export interface DosArgvCopyPlan {
  readonly lines:readonly string[];
  readonly virtualNames:readonly string[];
  readonly sourceOffset:string;
  readonly destinationOffset:string;
  readonly vectorOffset:string;
  readonly tailOffset:number;
  readonly selectorSlot:number;
  readonly effect:AbiEffect;
  readonly requiresDirectionFlag:"clear";
  readonly leavesDirectionFlag:"clear";
  readonly outputRegisters:readonly ["si","di","bx"];
  readonly leavesDs:"ss";
}
const names=["shape_source","shape_destination","shape_vector","shape_ch","shape_done","shape_quoted","shape_run","shape_odd"] as const;
type ShapeName=typeof names[number];
const literalMarkers={tailOffset:0x7001,selectorSlot:0x7002} as const;
type LiteralName=keyof typeof literalMarkers;
// The first vector slot was already published by the caller. This C loop
// copies the program name (including NUL), then exactly the same quote
// grammar as the counting pass, writing one new vector slot per argument.
// Only the explicit current target segment operations are intrinsics.
const shapeSource=`
// @casm argv-copy=cursor df=clear copy-domain=terminated-nonvolatile-disjoint destination-segment=ss
uint8_t shape_ch;
do {
    shape_ch = dos_ds_load8(shape_source);
    ++shape_source;
    dos_es_store8(shape_destination, shape_ch);
    ++shape_destination;
} while (shape_ch != 0);
dos_set_ds(dos_ss_load16(0x7002));
shape_source = 0x7001;
uint16_t shape_done = 0;
while (shape_done == 0) {
    do {
        shape_ch = dos_ds_load8(shape_source);
        ++shape_source;
    } while (shape_ch == 0x20 || shape_ch == 0x09);
    if (shape_ch == 0x0d || shape_ch == 0) break;
    dos_ss_store16(shape_vector, shape_destination);
    shape_vector += 2;
    --shape_source;
    uint16_t shape_quoted = 0;
    while (1 != 0) {
        shape_ch = dos_ds_load8(shape_source);
        ++shape_source;
        if (shape_quoted == 0 && (shape_ch == 0x20 || shape_ch == 0x09)) {
            dos_es_store8(shape_destination, 0);
            ++shape_destination;
            break;
        }
        if (shape_ch == 0x0d || shape_ch == 0) {
            dos_es_store8(shape_destination, 0);
            ++shape_destination;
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
                shape_ch = dos_ds_load8(shape_source);
                ++shape_source;
            } while (shape_ch == 0x5c);
            if (shape_ch != 0x22) {
                while (shape_run != 0) {
                    dos_es_store8(shape_destination, 0x5c);
                    ++shape_destination;
                    --shape_run;
                }
                --shape_source;
                continue;
            }
            uint16_t shape_odd = shape_run & 1;
            shape_run >>= 1;
            while (shape_run != 0) {
                dos_es_store8(shape_destination, 0x5c);
                ++shape_destination;
                --shape_run;
            }
            if (shape_odd == 0) {
                shape_quoted ^= 1;
            } else {
                dos_es_store8(shape_destination, 0x22);
                ++shape_destination;
            }
            continue;
        }
        dos_es_store8(shape_destination, shape_ch);
        ++shape_destination;
    }
}
dos_set_ds(dos_get_ss());
dos_ds_store16(shape_vector, 0);
`;
const shape=parseC(shapeSource,1,"<generic DOS argv copy shape>",new Map());
const identifier=(name:unknown):name is string=>typeof name==="string"&&/^[A-Za-z_]\w*$/.test(name)&&
  !/^dos_|^__|^_[A-Z]/.test(name);
const word=(value:unknown):value is number=>typeof value==="number"&&Number.isInteger(value)&&value>=0&&value<=65534;
const resources:readonly EffectRegister[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","cs","flags"];
const effects:readonly EffectRegister[]=["ax","bx","cx","si","di","ds","flags"];
const hex=(n:number)=>`0x${n.toString(16).toUpperCase().padStart(4,"0")}`;

/** Match all ordinary C side effects, including source rewind and explicit
 * SS/ES/DS stores. Specialize the two quote states into control flow, fuse
 * adjacent cursor read/advance and write/advance into LODSB/STOSB, and
 * lower each repeated slash output loop to REP STOSB. The saved odd bit
 * remains in CF across REP STOSB; this is not a source-level flags value.
 *
 * The first program-name slot already exists at entry. Source, destination
 * and vector offsets are independent typed 16-bit target cursors, not host
 * pointers. The final null vector slot is stored after selecting DS=SS.
 * No hidden application behavior, frame allocation, or indirect transfer
 * is part of this planner.
 */
export function planDosArgvCopy(stmts:readonly Stmt[],options:DosArgvCopyOptions):DosArgvCopyPlan {
  const fail=(detail:string):never=>{throw new Error("DOS argv copy requires "+detail);};
  const {sourceOffset,destinationOffset,vectorOffset,directionFlag,copyDomain,destinationSegment,labelPrefix}=options;
  const bindings=[sourceOffset,destinationOffset,vectorOffset];
  if(bindings.some((binding,i)=>!binding||binding.register!==["si","di","bx"][i]||
    binding.type!=="uint16"||!identifier(binding.name))||new Set(bindings.map(b=>b.name)).size!==3)
    return fail("distinct typed SI, DI and BX word cursors");
  if(directionFlag!=="clear"||copyDomain!=="terminated-nonvolatile-disjoint"||destinationSegment!=="ss")
    return fail("DF clear, ES=SS and allocated disjoint terminated input/output extents");
  if(typeof labelPrefix!=="string"||!/^\.[A-Za-z_]\w*$/.test(labelPrefix))
    return fail("a unique local label prefix");
  if(options.liveAcross?.some(resource=>!resources.includes(resource)||effects.includes(resource)))
    return fail("no live incoming register or flag overwritten by cursor lowering");

  const alpha=new Map<ShapeName,string>([["shape_source",sourceOffset.name],["shape_destination",destinationOffset.name],
    ["shape_vector",vectorOffset.name]]);
  const used=new Set(alpha.values());
  const literals=new Map<LiteralName,number>();
  const literalNames=Object.keys(literalMarkers) as LiteralName[];
  const compare=(expected:unknown,actual:unknown):boolean=>{
    if(typeof expected==="string"&&names.includes(expected as ShapeName)) {
      const role=expected as ShapeName,prior=alpha.get(role);
      if(prior!==undefined)return prior===actual;
      if(!identifier(actual)||used.has(actual))return false;
      alpha.set(role,actual);used.add(actual);return true;
    }
    if(typeof expected==="number") {
      const literal=literalNames.find(n=>literalMarkers[n]===expected);
      if(literal!==undefined) {
        const prior=literals.get(literal);
        if(prior!==undefined)return prior===actual;
        if(!word(actual))return false;
        literals.set(literal,actual);return true;
      }
      return expected===actual;
    }
    if(expected===null||typeof expected!=="object")return expected===actual;
    if(actual===null||typeof actual!=="object")return false;
    if(Array.isArray(expected))return Array.isArray(actual)&&expected.length===actual.length&&expected.every((entry,i)=>compare(entry,actual[i]));
    if(Array.isArray(actual))return false;
    const e=expected as Record<string,unknown>,a=actual as Record<string,unknown>;
    const keys=Object.keys(e).filter(k=>k!=="line");
    return keys.length===Object.keys(a).filter(k=>k!=="line").length&&keys.every(key=>Object.hasOwn(a,key)&&compare(e[key],a[key]));
  };
  if(!compare(shape,stmts)||alpha.size!==names.length||literals.size!==literalNames.length)
    return fail("the ordinary two-state byte cursor copy loop with exact side effects");
  const tailOffset=literals.get("tailOffset")!,selectorSlot=literals.get("selectorSlot")!;
  const p=labelPrefix,program=p+"_program",skip=p+"_skip",close=p+"_close",finish=p+"_finish",done=p+"_done";
  const mode=(quoted:boolean)=>quoted?p+"_quoted":p+"_unquoted";
  const rewind=(quoted:boolean)=>mode(quoted)+"_rewind";
  const run=(quoted:boolean)=>mode(quoted)+"_run";
  const slash=(quoted:boolean)=>mode(quoted)+"_slash";
  const quoteRun=(quoted:boolean)=>mode(quoted)+"_quote_run";
  const terminal=(label:string)=>["    cmp al, 0x0D",`    jz ${label}`,"    or.r al, al",`    jz ${label}`];
  const blanks=(label:string)=>["    cmp al, 0x20",`    jz ${label}`,"    cmp al, 0x09",`    jz ${label}`];
  const state=(quoted:boolean):string[]=>[
    `${rewind(quoted)}:`,"    dec si",`${mode(quoted)}:`,"    lodsb",
    ...(!quoted?blanks(close):[]),...terminal(finish),
    "    cmp al, 0x22",`    jz ${mode(!quoted)}`,
    "    cmp al, 0x5C",`    jz ${slash(quoted)}`,
    "    stosb",`    jmp short ${mode(quoted)}`,
    `${slash(quoted)}:`,"    xor.r cx, cx",`${run(quoted)}:`,"    inc cx","    lodsb",
    "    cmp al, 0x5C",`    jz ${run(quoted)}`,
    "    cmp al, 0x22",`    jz ${quoteRun(quoted)}`,
    "    mov al, 0x5C","    rep","    stosb",`    jmp short ${rewind(quoted)}`,
    `${quoteRun(quoted)}:`,"    mov al, 0x5C","    shr cx, 1","    rep","    stosb",
    `    jnb ${mode(!quoted)}`,"    mov al, 0x22","    stosb",`    jmp short ${mode(quoted)}`,
  ];
  const lines=[
    `${program}:`,"    lodsb","    stosb","    or.r al, al",`    jnz ${program}`,
    `    mov ds, word [ss:${hex(selectorSlot)}]`,`    mov si, ${hex(tailOffset)}`,`    jmp short ${skip}`,
    `${close}:`,"    xor.r ax, ax","    stosb",
    `${skip}:`,"    lodsb",...blanks(skip),...terminal(done),"    mov word [ss:bx], di","    inc bx","    inc bx",
    ...state(false),...state(true),
    `${finish}:`,"    xor.r ax, ax","    stosb",`${done}:`,"    push ss","    pop ds","    mov word [bx], 0x0000",
  ];
  return Object.freeze({lines:Object.freeze(lines),virtualNames:Object.freeze(names.slice(3).map(name=>alpha.get(name)!)),
    sourceOffset:sourceOffset.name,destinationOffset:destinationOffset.name,vectorOffset:vectorOffset.name,tailOffset,selectorSlot,
    effect:Object.freeze({writes:Object.freeze([...effects]),memory:"shared"}),
    requiresDirectionFlag:"clear",leavesDirectionFlag:"clear",outputRegisters:Object.freeze(["si","di","bx"] as const),leavesDs:"ss"});
}
