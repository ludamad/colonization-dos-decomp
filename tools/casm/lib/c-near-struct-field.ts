import { effectiveAddress16, type DisplacementEncoding16 } from "./c-effective-address.ts";
import { fixedWidthType, integerInfo, type FixedWidthInteger } from "./c-types.ts";

export type NearFieldBase = "bx" | "si" | "di";
export type NearFieldResource = "ax" | "bx" | "cx" | "dx" | "si" | "di" | "bp" | "sp" | "ds" | "es" | "ss" | "flags";
export type NearPointerSource =
  | {readonly kind:"register"; readonly register: Exclude<NearFieldResource,"ds"|"es"|"ss"|"flags">}
  | {readonly kind:"ds-slot"; readonly address:number}
  | {readonly kind:"stack-slot"; readonly displacement:number};
export interface NearStructLayout {
  readonly size:number;
  readonly fields:ReadonlyMap<string,{readonly offset:string; readonly fieldSize:number; readonly type:string}>;
}
export interface NearFieldOptions {
  readonly base?:NearFieldBase;
  readonly displacement?:DisplacementEncoding16;
  /** Materialize char as target int with extension determined by field signedness. */
  readonly promoteByte?:boolean;
  readonly liveAcross?:readonly NearFieldResource[];
  /** Inclusive range of possible DS offsets of the object. Omit only if caller proves entire object in segment.
   * Required for DS-slot stores to prove the store cannot overwrite its pointer slot. */
  readonly pointerRange?:{readonly min:number;readonly max:number};
  /** Establish that SS:[BP+displacement] and the written DS field do not physically overlap. */
  readonly stackSlotDisjoint?:boolean;
}
export interface NearFieldPlan {
  readonly lines:readonly string[];
  /** Effective operands for the field words, in low-to-high order. */
  readonly operands:readonly string[];
  readonly type:FixedWidthInteger;
  readonly width:8|16|32;
  readonly offset:number;
  readonly valueRegister:"al"|"ax"|"dx:ax";
  readonly base:NearFieldBase;
  readonly clobbers:readonly NearFieldResource[];
  readonly preserves:readonly NearFieldResource[];
  /** Field transfers only; the optional pointer-slot load precedes these. */
  readonly transactions:readonly {readonly mode:"read"|"write";readonly offset:number;readonly width:8|16}[];
}
const resources:readonly NearFieldResource[]=["ax","bx","cx","dx","si","di","bp","sp","ds","es","ss","flags"];
const hex=(n:number)=>`0x${n.toString(16).toUpperCase().padStart(4,"0")}`;
const within=(n:number,min:number,max:number)=>Number.isInteger(n)&&n>=min&&n<=max;

/** Lower one typed scalar access through a near DS pointer. Writes accept an
 * already converted value in AL, AX, or DX:AX; reads return the same registers.
 * A wide transfer consists of two non-atomic word accesses, low word first.
 * The caller proves the pointer refers to the declared live object in DS (and
 * any stack slot's validity) and owns all register allocation and ABI saves.
 * This does not support arrays, bitfields, unions, far pointers or volatile
 * atomic operations. No assumption of host pointer size or alignment is made.
 */
export function planNearStructField(layout:NearStructLayout, fieldName:string, pointer:NearPointerSource,
                                   mode:"read"|"write", options:NearFieldOptions={}):NearFieldPlan {
  if(mode!=="read"&&mode!=="write") throw new Error("invalid near field access mode");
  if(!within(layout.size,1,65536)) throw new Error("invalid near struct size");
  const field=layout.fields.get(fieldName);
  if(!field) throw new Error("unknown near struct field");
  if(!["int8","uint8","int16","uint16","int32","uint32"].includes(field.type))
    throw new Error("near struct field requires scalar integer type");
  const type=field.type as FixedWidthInteger;
  const {bits:width,signed}=integerInfo(fixedWidthType(type));
  if(!/^(?:0x)?[0-9a-f]+$/i.test(field.offset)) throw new Error("invalid near field offset");
  const offset=parseInt(field.offset,16);
  if(field.fieldSize!==width/8 || !within(offset,0,layout.size-field.fieldSize))
    throw new Error("near field size or offset out of bounds");
  if(options.promoteByte&&(mode!=="read"||width!==8)) throw new Error("byte promotion requires a byte read");
  const range=options.pointerRange;
  if(range&&(!within(range.min,0,65536-layout.size)||!within(range.max,range.min,65536-layout.size)))
    throw new Error("near struct object crosses segment boundary");
  const base=options.base??(pointer.kind==="register"&&(["bx","si","di"] as string[]).includes(pointer.register)?pointer.register as NearFieldBase:"bx");
  if(!(["bx","si","di"] as string[]).includes(base)) throw new Error("invalid near field address base");
  const lines:string[]=[];
  const clobbers:NearFieldResource[]=[];
  if(pointer.kind==="register") {
    if(!(["ax","bx","cx","dx","si","di","bp","sp"] as string[]).includes(pointer.register))
      throw new Error("invalid near pointer register");
    // AX/DX containing a store's input cannot simultaneously supply an address.
    if(mode==="write"&&(pointer.register==="ax"||width===32&&pointer.register==="dx"))
      throw new Error("near pointer register aliases store value");
    if(pointer.register!==base) {lines.push(`    mov.r ${base}, ${pointer.register}`);clobbers.push(base);}
  } else if(pointer.kind==="ds-slot") {
    if(!within(pointer.address,0,65534)) throw new Error("near pointer slot crosses segment boundary");
    if(mode==="write"&&(!range || range.min+offset<=pointer.address+1&&range.max+offset+field.fieldSize-1>=pointer.address))
      throw new Error("near field store may alias pointer slot");
    lines.push(`    mov ${base}, word [${hex(pointer.address)}]`);clobbers.push(base);
  } else if(pointer.kind==="stack-slot") {
    if(!within(pointer.displacement,-32768,32767)) throw new Error("invalid near pointer stack displacement");
    // DS and SS can overlap even when the numeric offsets differ.
    if(mode==="write"&&options.stackSlotDisjoint!==true)
      throw new Error("near field store may alias stack pointer slot");
    lines.push(`    mov ${base}, ${effectiveAddress16({base:"bp",width:2,displacement:pointer.displacement})}`);clobbers.push(base);
  } else throw new Error("invalid near pointer source");
  const operands:string[]=[];
  const transactions:{mode:"read"|"write";offset:number;width:8|16}[]=[];
  const transfer=(register:string,at:number,bits:8|16)=>{
    const operand=effectiveAddress16({base,width:bits===8?1:2,displacement:at,encoding:options.displacement});
    operands.push(operand);
    lines.push(mode==="read"?`    mov ${register}, ${operand}`:`    mov ${operand}, ${register}`);
    transactions.push({mode,offset:at,width:bits});
  };
  transfer(width===8?"al":"ax",offset,width===8?8:16);
  if(mode==="read") clobbers.push("ax");
  if(width===32) {transfer("dx",offset+2,16);if(mode==="read") clobbers.push("dx");}
  if(options.promoteByte) {lines.push(signed?"    cbw":"    sub.r ah, ah");if(!signed)clobbers.push("flags");}
  if(options.liveAcross?.some(r=>clobbers.includes(r)))
    throw new Error("near field access would overwrite live register or flags");
  return Object.freeze({lines:Object.freeze(lines),operands:Object.freeze(operands),type,width,offset,
    valueRegister:width===32?"dx:ax":width===8&&!options.promoteByte?"al":"ax",base,
    clobbers:Object.freeze(clobbers),preserves:Object.freeze(resources.filter(r=>!clobbers.includes(r))),
    transactions:Object.freeze(transactions.map(t=>Object.freeze(t)))});
}

/** A pointer-valued field occupies one target word. Its pointee identity is
 * kept separately from the representation; callers validate any struct tag
 * against their declaration registry and check source/target type equality. */
export function planNearStructPointerField(layout:NearStructLayout,fieldName:string,pointer:NearPointerSource,
                                          mode:"read"|"write",options:NearFieldOptions={}):NearFieldPlan & {readonly pointerType:string} {
  const field=layout.fields.get(fieldName);
  if(!field||!/^[A-Za-z_]\w*\*$/.test(field.type)||field.fieldSize!==2)
    throw new Error("near pointer field requires a declared two-byte pointer type");
  if(options.promoteByte)throw new Error("near pointer field cannot be byte-promoted");
  const typed={size:layout.size,fields:new Map([[fieldName,{...field,type:"uint16"}]])};
  const plan=planNearStructField(typed,fieldName,pointer,mode,options);
  return Object.freeze({...plan,pointerType:field.type});
}
