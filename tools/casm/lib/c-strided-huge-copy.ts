import type { Condition, Expr, Stmt } from "./c-ast.ts";
import { farPointerWordAddress, validFarPointerStackPair, type FarPointerStackPair } from "./c-far-pointer.ts";

/** A word in the stable BP frame, including a parameter, spill or local. */
export interface StridedCopyWord {
  readonly name: string;
  readonly type: "uint16";
  readonly bpOffset: number;
}
export interface StridedHugeCopySide {
  readonly pointer: FarPointerStackPair;
  readonly stride: StridedCopyWord;
  /** Materialized unsigned (stride - width) in a stable independent slot. */
  readonly gap: StridedCopyWord;
}
export interface StridedHugeCopyOptions {
  readonly memoryModel: "disjoint-nonvolatile-20bit-nonwrapping";
  readonly indexing: "huge-linear";
  /** All touched bytes are valid ordinary storage and not frame/code aliases. */
  readonly storage: "valid-extents-disjoint-from-frame-stack-code";
  /** Both initial offsets are < 0x8000. */
  readonly initialOffsets: "low-half";
  /** Width <= each stride <= 0x8000, including zero width and zero rows. */
  readonly rowDomain: "width-le-strides-le-0x8000";
  /** The caller has established both gap words from the width and strides. */
  readonly gapRelation: "stride-minus-width";
  readonly directionFlag: "clear" | "establish-clear";
  readonly preservation: "frame-saved";
  readonly savedRegisters: readonly ("si" | "di")[];
  readonly liveAcross: readonly string[];
  readonly labelPrefix: string;
  readonly parityPadding?: "nop" | "none";
}
const clobbers = ["ax","bx","cx","dx","si","di","es","flags"] as const;
const preserves = ["bp","sp","ds","ss"] as const;
export interface StridedHugeCopyPlan {
  readonly lines: readonly string[];
  readonly clobbers: typeof clobbers;
  readonly preserves: typeof preserves;
  readonly requiresSavedRegisters: readonly ["si","di"];
  readonly requiresDirectionFlag: "clear" | "any";
  readonly leavesDirectionFlag: "clear";
  readonly maxRows: 65535;
  readonly maxWidth: 32768;
}
function identifier(name:string):boolean {
  return typeof name==="string" && /^[A-Za-z_]\w*$/.test(name) && name===name.trim();
}
function word(w:StridedCopyWord):void {
  const o=w?.bpOffset;
  if(!w||!identifier(w.name)||w.type!=="uint16"||!Number.isInteger(o)||
     o%2!==0||o< -0x8000||o>0x7ffe||(o>=0&&o<4))
    throw new Error("strided copy requires typed unsigned BP-relative words");
}
function pointer(p:FarPointerStackPair):void {
  if(!p||!identifier(p.name)||!validFarPointerStackPair(p)||
     p.target?.kind!=="integer"||p.target.elementSize!==1||
     (p.target.type!=="int8"&&p.target.type!=="uint8"))
    throw new Error("strided copy requires contiguous typed far byte pointers");
}

/** Recognize a pair of ordinary C nested indexed loops. The explicit
 * 32-bit row product is essential on a 16-bit-C target. This matcher
 * describes memory effects only; a frontend must independently prove
 * pointer and scalar types, the gap relations and the options contract.
 */
export interface StridedHugeCopyMatch {
  readonly row: string;
  readonly column: string;
  readonly rows: string;
  readonly width: string;
  readonly destination: string;
  readonly source: string;
  readonly destinationStride: string;
  readonly sourceStride: string;
}
const clean=(x:{hints:Record<string,string>}):boolean=>Object.keys(x.hints).length===0;
function initial(s:Stmt|undefined):s is Extract<Stmt,{kind:"assign"}> {
  return !!s&&s.kind==="assign"&&s.declare&&s.declType==="uint16_t"&&!s.target&&
    !s.indirect&&!s.indirectPost&&s.value.kind==="number"&&s.value.value===0&&clean(s);
}
function bound(c:Condition,name:string):string|undefined {
  return c.kind==="compare"&&c.op==="<"&&!c.namedTruth&&c.left.kind==="name"&&
    c.left.name===name&&c.right.kind==="name"&&clean(c)?c.right.name:undefined;
}
function increment(s:Stmt|undefined,name:string):boolean {
  return !!s&&s.kind==="inc"&&s.dest===name&&s.op==="inc"&&!s.target&&clean(s);
}
function stride(e:Expr,row:string,column:string):string|undefined {
  if(e.kind!=="binary"||e.op!=="+"||e.right.kind!=="name"||e.right.name!==column)return undefined;
  const mul=e.left;
  if(mul.kind!=="binary"||mul.op!=="*"||mul.left.kind!=="cast"||
     mul.left.type!=="uint32_t"||mul.left.value.kind!=="name"||mul.left.value.name!==row||
     mul.right.kind!=="name")return undefined;
  return mul.right.name;
}
export function matchStridedHugeCopy(stmts:readonly Stmt[]):StridedHugeCopyMatch {
  const error=()=>{throw new Error("strided copy requires complete uint16_t row/column loops and explicit uint32_t row-stride indexing");};
  const [r,outer]=stmts;
  if(stmts.length!==2||!initial(r)||outer?.kind!=="while"||outer.body.length!==3||!clean(outer))return error();
  const row=r.dest,rows=bound(outer.condition,row),[c,inner,rowStep]=outer.body;
  if(!rows||!initial(c)||inner?.kind!=="while"||inner.body.length!==2||!clean(inner)||!increment(rowStep,row))return error();
  const column=c.dest,width=bound(inner.condition,column),[store,colStep]=inner.body;
  if(!width||store.kind!=="assign"||store.declare||store.indirect||store.indirectPost||
     store.target?.kind!=="index"||store.target.name!==store.dest||store.value.kind!=="index"||
     !clean(store)||!increment(colStep,column))return error();
  const destination=store.dest,source=store.value.name,
    destinationStride=stride(store.target.index,row,column),sourceStride=stride(store.value.index,row,column);
  if(!destinationStride||!sourceStride||
     new Set([row,column,rows,width,destination,source,destinationStride,sourceStride]).size!==8)return error();
  return Object.freeze({row,column,rows,width,destination,source,destinationStride,sourceStride});
}

/** Emit a forward strided byte copy as two parity-specialized row loops.
 *
 * For each row the target copies floor(width/2) words followed by one byte
 * for an odd width, then advances each independent offset by stride-width.
 * Since initial offsets are in the low half and stride <= 0x8000, the
 * complete row advance is <= 0xffff before normalization: no accessed
 * byte wraps a 16-bit offset. If bit 15 is set, subtract 0x8000 from that
 * offset and add 0x0800 paragraphs to its segment. Both are the same
 * physical address; subsequent rows begin in the low half again.
 *
 * The caller proves ordinary, physically disjoint byte extents (including
 * segment aliases), no overlap with frame/stack/code, valid alignment for
 * the target's unaligned word operations, and no 20-bit wrap for accessed
 * bytes. These are explicit compile-time contracts, not runtime checks.
 * Zero rows or zero width makes no byte accesses. The fragment loads ES
 * even in those cases; only DS is restored. The last row also advances its
 * now-dead pointers. There is no returned pointer or artificial call ABI.
 */
export function planStridedHugeCopy(destination:StridedHugeCopySide,source:StridedHugeCopySide,
    width:StridedCopyWord,rows:StridedCopyWord,options:StridedHugeCopyOptions):StridedHugeCopyPlan {
  if(!destination||!source)throw new Error("strided copy requires two sides");
  pointer(destination.pointer);pointer(source.pointer);
  if(destination.pointer.target.kind!=="integer"||source.pointer.target.kind!=="integer"||
     destination.pointer.target.type!==source.pointer.target.type)
    throw new Error("strided copy requires matching byte pointer types");
  const words=[width,rows,destination.stride,source.stride,destination.gap,source.gap];
  words.forEach(word);
  const slots=[...words.map(w=>({name:w.name,offset:w.bpOffset,size:2})),
    ...[destination.pointer,source.pointer].map(p=>({name:p.name,offset:p.offsetWord,size:4}))];
  if(new Set(slots.map(s=>s.name)).size!==slots.length||
     slots.some((a,i)=>slots.slice(i+1).some(b=>a.offset<b.offset+b.size&&b.offset<a.offset+a.size)))
    throw new Error("strided copy requires nonoverlapping, independent frame storage");
  if(options?.memoryModel!=="disjoint-nonvolatile-20bit-nonwrapping"||options.indexing!=="huge-linear"||
     options.storage!=="valid-extents-disjoint-from-frame-stack-code")
    throw new Error("strided copy requires proved disjoint nonvolatile 20-bit nonwrapping huge-linear extents");
  if(options.initialOffsets!=="low-half"||options.rowDomain!=="width-le-strides-le-0x8000"||
     options.gapRelation!=="stride-minus-width")
    throw new Error("strided copy requires low-half offsets and width <= strides <= 0x8000 with proved stride-minus-width gaps");
  if(options.directionFlag!=="clear"&&options.directionFlag!=="establish-clear")
    throw new Error("strided copy requires clear direction flag contract");
  if(options.preservation!=="frame-saved"||!Array.isArray(options.savedRegisters)||
     options.savedRegisters.length!==2||new Set(options.savedRegisters).size!==2||
     !options.savedRegisters.includes("si")||!options.savedRegisters.includes("di"))
    throw new Error("strided copy requires frame-saved SI and DI");
  if(!Array.isArray(options.liveAcross)||
     options.liveAcross.some(r=>![...clobbers,...preserves].includes(r as never)))
    throw new Error("invalid strided copy live-across resource");
  if(options.liveAcross.some(r=>(clobbers as readonly string[]).includes(r)))
    throw new Error("strided copy would clobber a live value");
  if(!options.labelPrefix||!/^\.[A-Za-z_]\w*$/.test(options.labelPrefix)||
     options.labelPrefix.trim()!==options.labelPrefix)
    throw new Error("strided copy requires a local label prefix");
  if(options.parityPadding!==undefined&&options.parityPadding!=="none"&&options.parityPadding!=="nop")
    throw new Error("invalid strided copy parity padding");

  const bp=(o:number)=>"word "+farPointerWordAddress(o);
  const label=(suffix:string)=>options.labelPrefix+"_"+suffix;
  const done=label("done"),nonzero=label("nonzero"),even=label("even"),
    oddLoop=label("odd_loop"),oddByte=label("odd_byte"),evenLoop=label("even_loop");
  const advance=(parity:string):string[]=>{
    const sourceDone=label(parity+"_source"),destinationDone=label(parity+"_destination");
    return [
      "    add.r si, bx",`    jns ${sourceDone}`,
      "    sub si, word 0x8000","    mov cx, ds","    add cx, word 0x0800","    mov ds, cx",
      `${sourceDone}:`,`    add di, ${bp(destination.gap.bpOffset)}`,`    jns ${destinationDone}`,
      "    sub di, word 0x8000","    mov cx, es","    add cx, word 0x0800","    mov es, cx",
      `${destinationDone}:`,"    dec ax",
    ];
  };
  const lines=[
    ...(options.directionFlag==="establish-clear"?["    cld"]:[]),
    "    push ds",`    les di, ${bp(destination.pointer.offsetWord)}`,`    lds si, ${bp(source.pointer.offsetWord)}`,
    `    mov ax, ${bp(rows.bpOffset)}`,"    or.r ax, ax",`    jnz ${nonzero}`,`    jmp short ${done}`,
    `${nonzero}:`,`    mov dx, ${bp(width.bpOffset)}`,`    mov bx, ${bp(source.gap.bpOffset)}`,
    "    shr dx, 1",`    jnb ${even}`,
    `${oddLoop}:`,"    or.r dx, dx",`    jz ${oddByte}`,"    mov.r cx, dx","    rep","    movsw",
    `${oddByte}:`,"    movsb",...advance("odd"),`    jnz ${oddLoop}`,`    jmp short ${done}`,
    ...(options.parityPadding==="none"?[]:["    nop"]),
    `${even}:`,`    jz ${done}`,`${evenLoop}:`,"    mov.r cx, dx","    rep","    movsw",
    ...advance("even"),`    jnz ${evenLoop}`,`${done}:`,"    pop ds"
  ];
  return Object.freeze({lines:Object.freeze(lines),
    clobbers:Object.freeze(clobbers),preserves:Object.freeze(preserves),
    requiresSavedRegisters:Object.freeze(["si","di"] as const),
    requiresDirectionFlag:options.directionFlag==="clear"?"clear":"any",leavesDirectionFlag:"clear",
    maxRows:65535,maxWidth:32768});
}
