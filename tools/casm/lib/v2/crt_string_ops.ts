// Whole-function CRT idiom selection. Match typed AST structure, not names,
// source hints, addresses, or reference bytes. A failed match is a normal
// request to continue through the generic selector.
//
// Survey (27 files, 26 structured bodies in this checkout):
// strlen: crt_memcpy_near, crt_far_strlen_and_helpers
// reverse search: crt_strlen, crt_far_strrchr; forward search:
// crt_file_error_check, crt_far_strchr_and_helpers
// lowercase: crt_strlen_far; uppercase: crt_strupr, crt_far_strupr
// copy/append/pad/compare: near/far strcpy, strcat, strncpy, strcmp, strncmp
// bounded append: crt_strncat; ASCII comparison: crt_stricmp, crt_strnicmp
// counted copy/fill: crt_memcpy, crt_memset_and_labs; huge linear variants:
// crt_far_memcpy, crt_far_memset. crt_far_stricmp is still assembly-only
// (its entry includes padding); the equivalent structural idiom is supported.

import { assemble } from "../assemble.ts";
import { callLayout, stackParameterOffset, type CallConvention } from "../call-layout.ts";
import { formatMirInst } from "./emit.ts";
import { parseV2Function } from "./frontend.ts";
import { describeMirInst, isReg16, isReg8, lanesOfReg, validateMirEffectiveAddress, type RegLane } from "./x86_table.ts";
import { typeWidthBytes, type AstFunction, type ConditionCode, type MirBlock,
  type MirInst, type MirOperand, type MirMemOperand, type MirOpcode } from "./ir.ts";

export type CrtStringKind = "strlen" | "strchr" | "strrchr" | "strcpy" | "strcat" |
  "strncpy" | "strncat" | "strcmp" | "strncmp" | "stricmp" | "strnicmp" |
  "strupr" | "strlwr" | "memcpy" | "memset" | "lmul" | "ldiv" | "atol";

/** Proofs supplied by analysis or a trusted calling contract, never inferred
 * from a spelling of a function or a code-generation hint.
 * Inspected byte extents must be valid and nonvolatile, and disjoint from the
 * private frame/stack/code. Segment scans include a NUL within 65535 bytes;
 * bounded scans need only be readable up to count or NUL. A prescan of a
 * comparison operand needs that operand's full bounded/unbounded extent
 * readable even if the other operand mismatches early.
 * "huge-linear" allows offset crossing for counted copy/fill only, with
 * physical extents below 1 MiB. "segment" excludes offset/physical wrapping
 * within every accessed extent. */
export interface CrtStringDomain {
  readonly entryDfClear: boolean;
  readonly nonvolatile: boolean;
  readonly validExtents: boolean;
  readonly indexing: "segment" | "huge-linear";
  readonly scanReadable?: boolean;
  /** Near bounded append follows the lifted CRT's nonzero destination
   * terminator contract by default (a valid non-null near pointer plus a
   * nonwrapping extent). Raw segment models allowing a terminator at offset
   * zero must explicitly select "may-be-zero" for the guarded lowering. */
  readonly destinationEnd?: "nonzero" | "may-be-zero";
  /** Disjoint PHYSICAL extents (not merely different segment selectors).
   * Required for prescan/copy and word copying. Without this proof a counted
   * segment copy retains the original forward byte-by-byte semantics. */
  readonly disjoint?: boolean;
}
export interface CrtStringOptions {
  readonly domain: CrtStringDomain;
  readonly convention?: CallConvention;
  readonly regArgs?: readonly string[];
}
export interface CrtStringMatch {
  readonly kind: CrtStringKind;
  readonly far: boolean;
  readonly huge: boolean;
}
export interface CrtStringLowering extends CrtStringMatch {
  readonly blocks: readonly MirBlock[];
}
export interface CrtStringCompilation extends CrtStringLowering {
  readonly asm: string;
  readonly bytes: Uint8Array;
}

// Canonical ASTs use alpha-renaming of parameters and declarations. Reject
// shadowing rather than pretending two lexical bindings are interchangeable.
// All other fields (casts, signedness, stride, control, side effects) remain
// significant. This deliberately conservative matcher is easy to extend with
// more equivalent structured loop forms independently of machine selection.
function signature(func: AstFunction): string | undefined {
  const names = new Map<string, number>();
  let valid = true;
  function bind(name: string): number {
    if (names.has(name)) valid = false;
    const id = names.size;
    names.set(name, id);
    return id;
  }
  const params = func.params.map(p => ({ name: bind(p.name), type: p.type }));
  function visit(value: unknown): unknown {
    if (Array.isArray(value)) return value.map(visit);
    if (value === null || typeof value !== "object") return value;
    const record = value as Record<string, unknown>;
    const out: Record<string, unknown> = {};
    if (record.kind === "decl") bind(record.name as string);
    for (const key of Object.keys(record).sort()) {
      if (key === "id" || key === "span") continue;
      if ((key === "name" && (record.kind === "var" || record.kind === "decl")) || key === "pointerName") {
        const n = names.get(record[key] as string);
        if (n === undefined) valid = false;
        out[key] = n;
      } else if (key === "constPointee") {
        // Read-only qualifiers do not change machine semantics. Writable
        // destinations are validated separately before selecting.
        out[key] = false;
      } else out[key] = visit(record[key]);
    }
    return out;
  }
  const shape = visit({ params, returnType: func.returnType, body: func.body });
  return valid ? JSON.stringify(shape) : undefined;
}

const scan = "uint16_t i=0; while(p[i]!=0) { ++i; }";
const destScan = "uint16_t i=0; while(d[i]!=0) { ++i; }";
const copy = "while(1) { d[i]=s[i]; if(s[i]==0) break; ++i; }";
const bounded = "while(i<n && s[i]!=0) { d[i]=s[i]; ++i; }";
const fold = (v: string) => `if(${v}>=65 && ${v}<=90) { ${v}=(uint8_t)(${v}+32); }`;
const cmp = (bounded: boolean, folded: boolean) =>
  `uint16_t i=0; while(${bounded ? "i<n" : "1"}) {
    uint8_t a=p[i]; uint8_t b=q[i]; ${folded ? fold("a")+fold("b") : ""}
    if(a<b) return -1; if(a>b) return 1; if(a==0) return 0; ++i;
  } ${bounded ? "return 0;" : ""}`;

const patterns = new Map<string, Omit<CrtStringMatch, "huge">>();
for (const far of [false, true]) {
  const p = far ? "uint8_t far *" : "uint8_t *";
  const add = (kind: CrtStringKind, result: string, params: string, body: string) => {
    const key = signature(parseV2Function(`${result} f(${params}) { ${body} }`).func)!;
    patterns.set(key, { kind, far });
  };
  add("strlen", "uint16_t", p+"p", scan+"return i;");
  const hit = "if(p[i]==(uint8_t)c) return p+i;";
  add("strchr", p, p+"p, int16_t c", "uint16_t i=0; while(1) {"+hit+"if(p[i]==0) return 0; ++i; }");
  add("strrchr", p, p+"p, int16_t c", scan+"while(1) {"+hit+"if(i==0) return 0; --i; }");
  add("strcpy", p, p+"d, "+p+"s", "uint16_t i=0; "+copy+"return d;");
  add("strcat", p, p+"d, "+p+"s", destScan+"uint16_t j=0; while(1) { d[i]=s[j]; if(s[j]==0) break; ++i; ++j; } return d;");
  add("strncpy", p, p+"d, "+p+"s, uint16_t n", "uint16_t i=0; "+bounded+"while(i<n) { d[i]=0; ++i; } return d;");
  add("strncat", p, p+"d, "+p+"s, uint16_t n", destScan+"uint16_t j=0; while(j<n && s[j]!=0) { d[i]=s[j]; ++i; ++j; } d[i]=0; return d;");
  for (const [kind, b, f] of [["strcmp",false,false],["strncmp",true,false],["stricmp",false,true],["strnicmp",true,true]] as const)
    add(kind, "int16_t", p+"p, "+p+"q"+(b?", uint16_t n":""), cmp(b,f));
  for (const [kind, lo, hi, op] of [["strupr",97,122,"-"],["strlwr",65,90,"+"]] as const)
    add(kind,p,p+"p", `uint16_t i=0; while(p[i]!=0) { uint8_t ch=p[i]; if(ch>=${lo} && ch<=${hi}) { p[i]=(uint8_t)(ch${op}32); } ++i; } return p;`);
  add("memcpy",p,p+"d, "+p+"s, uint16_t n","uint16_t i=0; while(i<n) { d[i]=s[i]; ++i; } return d;");
  add("memset",p,p+"d, int16_t v, uint16_t n","uint16_t i=0; while(i<n) { d[i]=(uint8_t)v; ++i; } return d;");
}
{
  const addCrt = (kind: CrtStringKind, result: string, params: string, body: string) => {
    const key = signature(parseV2Function(`${result} f(${params}) { ${body} }`).func)!;
    patterns.set(key, { kind, far: false });
  };
  addCrt("lmul", "uint32_t", "uint16_t a_low, uint16_t a_high, uint16_t b_low, uint16_t b_high",
    "return (((uint32_t)(uint16_t)a_high << 16) | (uint16_t)a_low) * (((uint32_t)(uint16_t)b_high << 16) | (uint16_t)b_low);");
  addCrt("ldiv", "int32_t", "int32_t dividend, int32_t divisor", "return dividend / divisor;");
  addCrt("atol", "int32_t", "uint8_t *text",
    "uint16_t index = 0; uint32_t value = 0; uint16_t negative = 0;" +
    "while (text[index] == 32 || text[index] == 9) { ++index; }" +
    "if (text[index] == 45) { negative = 1; ++index; } else { if (text[index] == 43) { ++index; } }" +
    "while (text[index] >= 48 && text[index] <= 57) { value = value * 10 + (uint32_t)(text[index] - 48); ++index; }" +
    "if (negative != 0) { value = -value; } return (int32_t)value;");
}

const transfers = new Set<CrtStringKind>(["strcpy","strcat","strncpy","strncat"]);
const scans = new Set<CrtStringKind>(["strlen","strchr","strrchr","strcpy","strcat","strncpy","strncat","strcmp","strncmp","stricmp","strnicmp","strupr","strlwr","atol"]);
export function recognizeCrtStringOp(func: AstFunction, options: CrtStringOptions): CrtStringMatch | undefined {
  const key = signature(func);
  const match = key === undefined ? undefined : patterns.get(key);
  const d = options.domain;
  if (!match || options.regArgs?.length || !d.entryDfClear || !d.nonvolatile || !d.validExtents) return;
  const { kind, far } = match;
  const huge = d.indexing === "huge-linear";
  if (huge && (!far || (kind !== "memcpy" && kind !== "memset"))) return;
  if (scans.has(kind) && !d.scanReadable) return;
  if ((transfers.has(kind) || (huge && kind === "memcpy")) && !d.disjoint) return;
  if (transfers.has(kind) || ["memcpy","memset","strupr","strlwr"].includes(kind)) {
    const dest = func.params[0].type;
    if (dest.kind !== "ptr" || dest.constPointee) return;
  }
  return { ...match, huge };
}

type R16 = Extract<MirOperand,{kind:"reg16"}>["reg"];
type R8 = Extract<MirOperand,{kind:"reg8"}>["reg"];
type SR = Extract<MirOperand,{kind:"sreg"}>["reg"];
const w = (reg:R16): MirOperand => ({kind:"reg16",reg});
const b = (reg:R8): MirOperand => ({kind:"reg8",reg});
const s = (reg:SR): MirOperand => ({kind:"sreg",reg});
const imm = (value:number,width?:1|2): MirOperand => ({kind:"imm",value,width});
const mem = (base:MirMemOperand["base"],disp=0,width:1|2=2,seg?:SR): MirMemOperand => ({kind:"mem",base,disp,width,seg});
const target = (label:string): MirOperand => ({kind:"label",label});
const ax=w("ax"), bx=w("bx"), cx=w("cx"), dx=w("dx"), si=w("si"), di=w("di"), bp=w("bp"), sp=w("sp");
const al=b("al"), ah=b("ah"), cl=b("cl"), ds=s("ds"), es=s("es");

/** Returns complete ABI-framed MIR blocks, or undefined for generic lowering.
 * ES and caller-saved AX/BX/CX/DX may change; SI/DI/BP/DS and stack are
 * preserved. The input contract requires DF clear; reverse scan restores it.
 * No register allocation or external calls are required. */
export function lowerCrtStringOp(func: AstFunction, options: CrtStringOptions): CrtStringLowering | undefined {
  const match = recognizeCrtStringOp(func, options);
  if (!match) return;
  const {kind,far,huge}=match;
  const layout=callLayout(func.name,func.params.length,[],options.convention??"far-caller",
    func.params.map(p=>typeWidthBytes(p.type)===4?4:2));
  const blocks: {label:string;insts:MirInst[]}[]=[];
  let cur: MirInst[] = [];
  const label=(name:string)=>{cur=[];blocks.push({label:name,insts:cur});};
  function op(op:MirOpcode,...operands:MirOperand[]) { cur.push({op,operands}); }
  function rr(op:MirOpcode,a:MirOperand,b:MirOperand) {
    cur.push({op,operands:[a,b],...((a.kind==="reg16"||a.kind==="reg8")&&(b.kind==="reg16"||b.kind==="reg8")?{encoding:{dir:"r" as const}}:{})});
  }
  const general=(r:MirOperand)=>r.kind==="reg16"||r.kind==="reg8";
  const mov=(a:MirOperand,b:MirOperand)=>general(a)&&general(b) ? rr("mov",a,b):op("mov",a,b);
  const j=(cc:ConditionCode,l:string)=>cur.push({op:"jcc",cc,operands:[target(l)]});
  const jump=(l:string)=>op("jmp",target(l));
  const repeat=(op:MirOpcode,rep:"rep"|"repne"="rep")=>cur.push({op,operands:[],encoding:{rep}});
  const arg=(i:number,offset=0,width:1|2=2)=>mem("bp",stackParameterOffset(layout,i)!+offset,width);
  const load=(r:MirOperand,i:number,seg:"ds"|"es")=>far?op(seg==="ds"?"lds":"les",r,arg(i)):mov(r,arg(i));
  const nearEs=(scratch=false)=>{if(!far){if(scratch){mov(ax,ds);mov(es,ax);}else{op("push",ds);op("pop",es);}}};
  const zero=(r:MirOperand)=>rr("xor",r,r);
  const scanNul=()=>{zero(ax);mov(cx,imm(65535));repeat("scasb","repne");};
  const savePair=()=>{mov(dx,di);mov(bx,si);};
  const restorePair=()=>{mov(si,bx);mov(di,dx);};
  const pushPair=()=>{op("push",di);op("push",si);if(far)op("push",ds);};
  const popPair=()=>{if(far)op("pop",ds);op("pop",si);op("pop",di);};
  const saveDs=()=>{if(far)op("push",ds);};
  const restoreDs=()=>{if(far)op("pop",ds);};
  const tail=(reset=false)=>{if(reset)mov(sp,bp);op("pop",bp);op(layout.returnKind==="far"?"retf":"ret",...(layout.cleanup==="callee"?[imm(layout.stackBytes)]:[]));};
  const wordTail=(fill=false)=>{op("shr",cx,imm(1));repeat(fill?"stosw":"movsw");rr("adc",cx,cx);repeat(fill?"stosb":"movsb");};
  const align=(r:MirOperand,fill=false)=>{op("test",r,imm(1));j("e","aligned");op(fill?"stosb":"movsb");op("dec",cx);label("aligned");wordTail(fill);};
  const returnDest=()=>{mov(ax,arg(0));if(far)mov(dx,arg(0,2));};
  label("entry");op("push",bp);mov(bp,sp);
  if(kind==="strlen"){
    mov(dx,di);nearEs(true);load(di,0,"es");scanNul();op("not",cx);op("dec",cx);op("xchg",ax,cx);mov(di,dx);tail();
  }else if(kind==="strchr"||kind==="strrchr"){
    const reverse=kind==="strrchr";
    op("push",di);if(reverse)nearEs();load(di,0,"es");if(!reverse){nearEs();mov(bx,di);}
    scanNul();op("inc",cx);op("neg",cx);
    if(reverse)op("dec",di);
    mov(al,arg(1,0,1));
    if(reverse)op("std");else mov(di,bx);
    repeat("scasb","repne");op(reverse?"inc":"dec",di);
    op("cmp",mem("di",0,1,far?"es":undefined),al);j("e","found");
    if(reverse){zero(ax);if(far)mov(dx,ax);jump("done");}
    else{zero(di);if(far)mov(es,di);}
    label("found");mov(ax,di);if(far)mov(dx,es);
    label("done");if(reverse)op("cld");op("pop",di);tail(true);
  }else if(kind==="strupr"||kind==="strlwr"){
    if(far)mov(cx,ds);load(bx,0,"ds");mov(dx,bx);jump("read");
    label("convert");op("sub",al,imm(kind==="strupr"?97:65));op("cmp",al,imm(26));j("ae","next");op("add",al,imm(kind==="strupr"?65:97));op("mov",mem("bx",0,1),al);
    label("next");op("inc",bx);label("read");mov(al,mem("bx",0,1));rr("or",al,al);j("ne","convert");op("xchg",ax,dx);if(far){mov(dx,ds);mov(ds,cx);}tail();
  }else if(kind==="strcpy"||kind==="strcat"){
    savePair();saveDs();
    if(kind==="strcpy"){
      load(si,1,"ds");mov(di,si);mov(ax,ds);mov(es,ax);scanNul();op("not",cx);load(di,0,"es");mov(ax,di);align(al);
    }else{
      nearEs(true);load(di,0,"es");scanNul();op("lea",si,mem("di",-1));load(di,1,"es");mov(cx,imm(65535));repeat("scasb","repne");op("not",cx);rr("sub",di,cx);
      if(far){mov(ax,es);mov(ds,ax);mov(es,arg(0,2));}op("xchg",si,di);mov(ax,arg(0));align(si);
    }
    restorePair();restoreDs();if(far)mov(dx,es);tail();
  }else if(kind==="strncpy"){
    pushPair();nearEs();load(di,0,"es");load(si,1,"ds");mov(bx,di);mov(cx,arg(2));op("jcxz",target("done"));
    label("copy");op("lodsb");rr("or",al,al);j("e","pad");op("stosb");op("loop",target("copy"));
    label("pad");zero(al);repeat("stosb");label("done");mov(ax,bx);if(far)mov(dx,es);popPair();tail(true);
  }else if(kind==="strncat"&&!far&&options.domain.destinationEnd!=="may-be-zero"){
    // DEC DI clears ZF under the nonzero destination-end contract. Thus a
    // zero count (REPNE does nothing) skips INC CX just like count exhaustion;
    // a source NUL instead leaves ZF set and is excluded from the copy count.
    pushPair();nearEs();load(di,0,"es");mov(dx,di);scanNul();op("dec",di);mov(si,di);
    load(di,1,"es");mov(bx,di);mov(cx,arg(2));repeat("scasb","repne");j("ne","measured");op("inc",cx);
    label("measured");op("sub",cx,arg(2));op("neg",cx);mov(di,si);mov(si,bx);repeat("movsb");op("stosb");mov(ax,dx);popPair();tail();
  }else if(kind==="strncat"){
    // Unlike the historical zero-count path, do not consume stale ZF after
    // REP with CX=0. If DEC DI left ZF set (terminator at offset 0),
    // the original prescan can turn a zero count into 65535 copied bytes.
    // Use an explicit count guard and always write the destination NUL.
    pushPair();nearEs();load(di,0,"es");scanNul();op("dec",di);load(si,1,"ds");mov(cx,arg(2));op("jcxz",target("terminate"));
    label("copy");op("lodsb");rr("or",al,al);j("e","terminate");op("stosb");op("loop",target("copy"));
    label("terminate");op("xor",al,al);op("stosb");returnDest();popPair();tail();
  }else if(kind==="strcmp"){
    savePair();saveDs();nearEs(true);load(si,0,"ds");load(di,1,"es");scanNul();op("not",cx);rr("sub",di,cx);repeat("cmpsb");j("e","done");rr("sbb",ax,ax);op("sbb",ax,imm(65535));
    label("done");restoreDs();restorePair();tail();
  }else if(kind==="strncmp"){
    pushPair();nearEs();mov(cx,arg(2));op("jcxz",target("done"));mov(bx,cx);load(di,0,"es");mov(si,di);zero(ax);repeat("scasb","repne");op("neg",cx);rr("add",cx,bx);mov(di,si);load(si,1,"ds");repeat("cmpsb");
    // CMPSB stopped at the decisive byte, with the right operand in DS:SI.
    // Right > left maps 0 to -1 via NOT; right < left maps -2 to +1.
    // Both decrements must be skipped on the less-than path.
    mov(al,mem("si",-1,1));zero(cx);rr("cmp",al,mem("di",-1,1,far?"es":undefined));j("a","less");j("e","done");op("dec",cx);op("dec",cx);label("less");op("not",cx);
    label("done");mov(ax,cx);popPair();tail(true);
  }else if(kind==="stricmp"){
    mov(dx,si);saveDs();load(si,1,"ds");load(bx,0,"es");mov(al,imm(255));
    label("check");rr("or",al,al);j("e","done");op("lodsb");mov(ah,mem("bx",0,1,far?"es":undefined));op("inc",bx);rr("cmp",ah,al);j("e","check");
    const lowerAl=()=>{op("sub",al,imm(65));op("cmp",al,imm(26));rr("sbb",cl,cl);op("and",cl,imm(32));rr("add",al,cl);op("add",al,imm(65));};
    lowerAl();op("xchg",al,ah);lowerAl();rr("cmp",al,ah);j("e","check");rr("sbb",al,al);op("sbb",al,imm(255));
    label("done");op("cbw");restoreDs();mov(si,dx);tail();
  }else if(kind==="strnicmp"){
    pushPair();load(si,0,"ds");load(di,1,"es");nearEs();mov(cx,arg(2));op("jcxz",target("done"));
    mov(b("bh"),imm(65));mov(b("bl"),imm(90));mov(b("dh"),imm(32));
    label("compare");mov(ah,mem("si",0,1));mov(al,mem("di",0,1,far?"es":undefined));rr("or",ah,ah);j("e","compareEnd");rr("or",al,al);j("e","compareEnd");op("inc",si);op("inc",di);
    for(const [v,l] of [[ah,"foldRight"],[al,"foldDone"]] as const){rr("cmp",v,b("bh"));j("b",l);rr("cmp",v,b("bl"));j("a",l);rr("add",v,b("dh"));label(l);}
    rr("cmp",ah,al);j("ne","mismatch");op("loop",target("compare"));label("compareEnd");zero(cx);rr("cmp",ah,al);j("e","done");label("mismatch");mov(cx,imm(0));j("b","less");op("dec",cx);op("dec",cx);label("less");op("not",cx);label("done");mov(ax,cx);popPair();tail(true);
  }else if(kind==="memcpy"&&huge){
    // Partition the remaining count at the first source or destination
    // offset boundary; SHR/ADC retain the odd trailing byte. Advance each
    // segment by 0x1000 paragraphs only when its offset actually wrapped.
    mov(cx,arg(2));op("push",ds);op("push",di);op("push",si);op("jcxz",target("done"));load(si,1,"ds");load(di,0,"es");
    label("chunk");mov(ax,cx);op("dec",ax);
    for(const r of [di,si]){mov(dx,r);op("not",dx);rr("sub",ax,dx);rr("sbb",bx,bx);rr("and",ax,bx);rr("add",ax,dx);}
    op("inc",ax);op("xchg",ax,cx);rr("sub",ax,cx);wordTail();op("xchg",ax,cx);op("jcxz",target("done"));
    rr("or",si,si);j("ne","dest");mov(ax,ds);op("add",ax,imm(4096));mov(ds,ax);
    label("dest");rr("or",di,di);j("ne","chunk");mov(ax,es);op("add",ax,imm(4096));mov(es,ax);jump("chunk");
    label("done");returnDest();op("pop",si);op("pop",di);op("pop",ds);tail();
  }else if(kind==="memset"&&huge){
    mov(cx,arg(2));op("jcxz",target("done"));op("push",di);load(di,0,"es");mov(dx,di);op("neg",dx);j("e","fill");
    rr("sub",dx,cx);rr("sbb",bx,bx);rr("and",dx,bx);rr("add",dx,cx);op("xchg",cx,dx);rr("sub",dx,cx);
    label("fill");mov(ax,arg(1));mov(ah,al);wordTail(true);op("xchg",cx,dx);op("jcxz",target("restore"));mov(bx,es);op("add",bx,imm(4096,2));mov(es,bx);wordTail(true);
    label("restore");op("pop",di);label("done");returnDest();tail();
  }else if(kind==="memcpy"){
    savePair();saveDs();nearEs(true);load(si,1,"ds");load(di,0,"es");mov(ax,di);mov(cx,arg(2));op("jcxz",target("done"));
    if(options.domain.disjoint)align(al);else repeat("movsb");
    label("done");restorePair();restoreDs();if(far)mov(dx,es);tail();
  }else if(kind==="memset"){
    // Preserve BX's destination even for a zero count.
    mov(dx,di);nearEs(true);load(di,0,"es");mov(bx,di);mov(cx,arg(2));op("jcxz",target("done"));mov(al,arg(1,0,1));mov(ah,al);align(di,true);label("done");mov(di,dx);op("xchg",ax,bx);if(far)mov(dx,es);tail();
  }else if(kind==="lmul"){
    mov(ax,arg(1));mov(cx,arg(3));rr("or",cx,ax);mov(cx,arg(2));j("ne","general");
    mov(ax,arg(0));op("mul",cx);tail();
    label("general");op("push",bx);op("mul",cx);mov(bx,ax);mov(ax,arg(0));op("mul",arg(3));
    rr("add",bx,ax);mov(ax,arg(0));op("mul",cx);rr("add",dx,bx);op("pop",bx);tail();
  }else if(kind==="ldiv"){
    const sbbW=(r:MirOperand)=>op("sbb",r,imm(0));
    const sbbB=(r:MirOperand)=>cur.push({op:"sbb",operands:[r,imm(0)],encoding:{immWidth:1}});
    op("push",di);op("push",si);op("push",bx);zero(di);
    mov(ax,arg(0,2));rr("or",ax,ax);j("ge","a_mag");
    op("inc",di);mov(dx,arg(0));op("neg",ax);op("neg",dx);sbbW(ax);mov(arg(0,2),ax);mov(arg(0),dx);
    label("a_mag");
    mov(ax,arg(1,2));rr("or",ax,ax);j("ge","b_mag");
    op("inc",di);mov(dx,arg(1));op("neg",ax);op("neg",dx);sbbW(ax);mov(arg(1,2),ax);mov(arg(1),dx);
    label("b_mag");
    rr("or",ax,ax);j("ne","wide");
    mov(cx,arg(1));mov(ax,arg(0,2));zero(dx);op("div",cx);mov(bx,ax);mov(ax,arg(0));op("div",cx);mov(dx,bx);
    cur.push({op:"jmp",operands:[target("sign")],encoding:{branchWidth:"short"}});
    label("wide");
    mov(bx,ax);mov(cx,arg(1));mov(dx,arg(0,2));mov(ax,arg(0));
    label("norm");
    op("shr",bx,imm(1));op("rcr",cx,imm(1));op("shr",dx,imm(1));op("rcr",ax,imm(1));rr("or",bx,bx);j("ne","norm");
    op("div",cx);mov(si,ax);op("mul",arg(1,2));op("xchg",ax,cx);mov(ax,arg(1));op("mul",si);
    rr("add",dx,cx);j("b","correct");op("cmp",dx,arg(0,2));j("a","correct");j("b","est");
    op("cmp",ax,arg(0));j("be","est");
    label("correct");op("dec",si);
    label("est");zero(dx);op("xchg",ax,si);
    label("sign");op("dec",di);j("ne","done");op("neg",dx);op("neg",ax);sbbB(dx);
    label("done");op("pop",bx);op("pop",si);op("pop",di);tail();
  }else if(kind==="atol"){
    op("push",di);op("push",si);mov(si,arg(0));zero(ax);op("cwd");zero(bx);
    label("spaces");op("lodsb");op("cmp",al,imm(0x20));j("e","spaces");op("cmp",al,imm(9));j("e","spaces");
    op("push",ax);op("cmp",al,imm(0x2D));j("e","read");op("cmp",al,imm(0x2B));j("ne","test");
    label("read");op("lodsb");
    label("test");op("cmp",al,imm(0x39));j("a","done");op("sub",al,imm(0x30));j("b","done");
    op("shl",bx,imm(1));op("rcl",dx,imm(1));mov(cx,bx);mov(di,dx);
    op("shl",bx,imm(1));op("rcl",dx,imm(1));op("shl",bx,imm(1));op("rcl",dx,imm(1));
    rr("add",bx,cx);rr("adc",dx,di);rr("add",bx,ax);cur.push({op:"adc",operands:[dx,imm(0)],encoding:{immWidth:1}});
    cur.push({op:"jmp",operands:[target("read")],encoding:{branchWidth:"short"}});
    label("done");op("pop",ax);op("cmp",al,imm(0x2D));op("xchg",ax,bx);j("ne","pos");
    op("neg",ax);cur.push({op:"adc",operands:[dx,imm(0)],encoding:{immWidth:1}});op("neg",dx);
    label("pos");op("pop",si);op("pop",di);tail();
  }
  // The compact builders above place labels only where the original assembly
  // needs them. Make fallthroughs explicit MIR blocks without emitting bytes.
  const split: MirBlock[] = [];
  for (const block of blocks) {
    let name = block.label, insts: MirInst[] = [];
    for (const inst of block.insts) {
      insts.push(inst);
      if (describeMirInst(inst).isTerminator) {
        split.push({label:name,insts});
        name = `${block.label}_fallthrough_${split.length}`;
        insts = [];
      }
    }
    if (insts.length) split.push({label:name,insts});
  }
  verifyCrtStringBlocks(split, layout);
  return {...match,blocks:split};
}

/** CRT-specific structural verifier. The general allocator verifier models
 * stack saves, not Borland's scratch-register saves, and treats REP compare
 * flags conservatively. Check this closed, call-free instruction family using
 * the shared x86 effects table and track entry-value provenance on every path.
 * The assembler additionally checks instruction encoding. */
export function verifyCrtStringBlocks(blocks: readonly MirBlock[], layout: ReturnType<typeof callLayout>): void {
  const fail = (why:string):never => { throw new Error(`CRT MIR: ${why}`); };
  const labels = new Map<string,number>();
  const insts: MirInst[] = [];
  for (const block of blocks) {
    if (labels.has(block.label) || !block.insts.length) fail(`invalid block ${block.label}`);
    labels.set(block.label,insts.length);
    for (const [i,inst] of block.insts.entries()) {
      // Typed general C operations belong to the general MIR verifier;
      // the CRT planner has a smaller closed instruction contract.
      if (inst.typedIntrinsic !== undefined || inst.callDeferredCleanup !== undefined || inst.dosService !== undefined)
        fail("general typed intrinsic or call metadata is not valid in a CRT string plan");
      if (describeMirInst(inst).isTerminator && i !== block.insts.length-1) fail("instruction after terminator");
      for (const operand of inst.operands) {
        if (operand.kind==="reg16" && !isReg16(operand.reg) || operand.kind==="reg8" && !isReg8(operand.reg)) fail("invalid register");
        if (operand.kind==="sreg" && !["cs","ds","es","ss"].includes(operand.reg)) fail("invalid segment register");
        if (operand.kind==="mem") {
          const error=validateMirEffectiveAddress(operand);
          if (error) fail(error);
        }
      }
      if (inst.encoding?.dir==="r" && (inst.operands.length!==2 || !inst.operands.every(o=>o.kind==="reg16"||o.kind==="reg8"))) fail("invalid direction encoding");
      const width=(o:MirOperand|undefined)=>o?.kind==="reg8"?1:o?.kind==="reg16"||o?.kind==="sreg"?2:o?.kind==="mem"?o.width:undefined;
      const [dst,src]=inst.operands;
      if (["mov","xchg","cmp","test","add","sub","adc","sbb","and","or","xor"].includes(inst.op)) {
        if (!dst||!src||dst.kind==="mem"&&src.kind==="mem"||width(dst)!==undefined&&width(src)!==undefined&&width(dst)!==width(src)) fail("invalid operand widths");
      }
      const effects=describeMirInst(inst);
      const paramBase = layout.returnKind === "far" ? 6 : 4;
      if (dst?.kind==="mem" && dst.base==="bp" && (effects.memory==="write"||effects.memory==="read-write") &&
          (dst.disp < paramBase || dst.disp + dst.width > paramBase + layout.stackBytes)) fail("write to private frame");
      insts.push(inst);
    }
  }
  const saved = ["bp","si","di","ds","ss","cs"] as const;
  type Value = string | null;
  // The shared effects table treats index/segment registers as whole
  // words. Expand those to byte identities so partial writes to a scratch
  // register cannot masquerade as restoration of the original word.
  const atomicLanes = (lane: RegLane): string[] =>
    ["al","ah","bl","bh","cl","ch","dl","dh"].includes(lane) ? [lane] : [`${lane}.lo`,`${lane}.hi`];
  const wordLanes = (reg: R16|R8|SR): string[] => lanesOfReg(reg).flatMap(atomicLanes);
  type State = { regs: Record<string,Value>; stack: Value[][]; df: boolean };
  const initial:State={regs:{},stack:[],df:false};
  for(const reg of saved) for(const lane of wordLanes(reg)) initial.regs[lane]=lane;
  const lanes=(o:MirOperand|undefined):readonly string[]=>o?.kind==="reg16"||o?.kind==="reg8"||o?.kind==="sreg"?wordLanes(o.reg):[];
  const pending:{pc:number,state:State}[]=[{pc:0,state:initial}];
  const visited=new Set<string>();
  let returns=0;
  while(pending.length){
    const {pc,state}=pending.pop()!;
    if(pc<0||pc>=insts.length) fail("control falls out of function");
    const key=JSON.stringify([pc,Object.entries(state.regs).sort(),state.stack,state.df]);
    if(visited.has(key))continue;
    visited.add(key);
    const inst=insts[pc], eff=describeMirInst(inst), [dst,src]=inst.operands;
    const regs={...state.regs}, stack=[...state.stack];
    const read=(o:MirOperand|undefined)=>lanes(o).map(l=>state.regs[l]??null);
    const write=(o:MirOperand|undefined,v:Value[])=>lanes(o).forEach((l,i)=>regs[l]=v[i]??null);
    const isSp=dst?.kind==="reg16"&&dst.reg==="sp";
    const isBp=src?.kind==="reg16"&&src.reg==="bp";
    const isFrame=inst.op==="mov"&&dst?.kind==="reg16"&&dst.reg==="bp"&&src?.kind==="reg16"&&src.reg==="sp";
    for(const lane of eff.writesRegs.flatMap(atomicLanes))regs[lane]=null;
    if(inst.op==="push") {
      if(lanes(dst).length===0)fail("unsupported stack save");
      stack.push(read(dst));
      if(stack.length>16)fail("unbalanced stack growth");
    }else if(inst.op==="pop"){
      const value=stack.pop();
      if(!value||isSp)fail("invalid stack restore");
      write(dst,value!);
    }else if(isFrame){
      if(stack.length!==1||stack[0][0]!=="bp.lo"||stack[0][1]!=="bp.hi")fail("invalid BP frame");
      write(dst,["frame.lo","frame.hi"]);
    }else if(inst.op==="mov"&&isSp&&isBp){
      if(state.regs["bp.lo"]!=="frame.lo"||state.regs["bp.hi"]!=="frame.hi"||stack.length!==1)fail("frame reset would discard saved registers");
    }else if(inst.op==="mov")write(dst,read(src));
    else if(inst.op==="xchg"){write(dst,read(src));write(src,read(dst));}
    else if(eff.stackDelta!==0&&eff.stackDelta!=="return")fail("unsupported stack operation");
    if(eff.writesRegs.includes("sp")&&!(isSp&&inst.op==="mov"&&isBp)&&!["push","pop","ret","retf"].includes(inst.op))fail("unexpected SP write");
    if(inst.op==="call"||inst.op==="int")fail("external control transfer");
    const df=inst.op==="std"?true:inst.op==="cld"?false:state.df;
    if(inst.op==="ret"||inst.op==="retf"){
      const expected=layout.cleanup==="callee"?layout.stackBytes:0;
      if(inst.op!==(layout.returnKind==="far"?"retf":"ret")||inst.operands.length!==(expected?1:0)||(expected&&(dst?.kind!=="imm"||dst.value!==expected)))fail("wrong return convention");
      if(stack.length||df||saved.some(r=>wordLanes(r).some(l=>regs[l]!==l)))fail("return does not preserve frame, SI/DI/DS or clear DF");
      returns++;continue;
    }
    const next:State={regs,stack,df};
    if(eff.isTerminator){
      const target=eff.branchTarget===undefined?undefined:labels.get(eff.branchTarget);
      if(target===undefined)fail("invalid branch target");
      pending.push({pc:target!,state:next});
      if(inst.op==="jmp")continue;
    }
    pending.push({pc:pc+1,state:next});
  }
  if(!returns)fail("no reachable return");
}

/** Standalone entry point, using the same typed blocks and assembler as v2. */
export function compileCrtStringOp(source: string | AstFunction, options: CrtStringOptions): CrtStringCompilation | undefined {
  const func=typeof source==="string"?parseV2Function(source).func:source;
  const result=lowerCrtStringOp(func,options);
  if(!result)return;
  const asm=["crt_string_op:",...result.blocks.flatMap(block=>["."+block.label+":",...block.insts.map(i=>"  "+formatMirInst(i))])].join("\n")+"\n";
  return {...result,asm,bytes:assemble(asm,"crt_string_op").bytes};
}
