// Sprint 9 whole-function exact-byte and invalid-source oracles.
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import { UINT8_TYPE, UINT16_TYPE, VOID_TYPE, makePtrType, makeStructType, type V2ExternFuncDecl } from "../lib/v2/ir.ts";

const farTarget={seg:0x0c28,off:0x100};
const mixed:V2ExternFuncDecl={name:"worker",params:[
  {name:"a",type:UINT16_TYPE},{name:"b",type:UINT16_TYPE},{name:"c",type:UINT16_TYPE},
  {name:"byte",type:UINT8_TYPE},{name:"d",type:UINT16_TYPE},{name:"e",type:UINT16_TYPE},
],returnType:UINT16_TYPE,regArgs:["ax","dx","bx"],convention:"far-callee",farTarget};
const cdecl:V2ExternFuncDecl={name:"worker",params:[{name:"x",type:UINT16_TYPE}],
  returnType:UINT16_TYPE,convention:"far-caller",farTarget};
const compile=(source:string,externs:V2ExternFuncDecl[]=[])=>compileV2(source,{defaultRegDir:"r",externs,
  globals:[{name:"desc",address:0x1234,type:makeStructType("Descriptor")}],
  structs:[{name:"Descriptor",size:4,fields:[{name:"a",offset:0,type:UINT16_TYPE},{name:"b",offset:2,type:UINT16_TYPE}]}]});
const hx=(result:{bytes:Uint8Array})=>Buffer.from(result.bytes).toString("hex");

for(const hint of ["","/* @casm form=sub-zero */ ","/* @casm form=sub-zero order=rtl */ "]){
  const f=compile(`uint16_t f(uint16_t r,uint8_t b){return ${hint}worker(0,0,r,b,desc.a,desc.b);}`,[mixed]);
  // BP frame; direct memory words (RTL); CL/CX padded push; SUB AX,AX;
  // CWD; BX register argument; immediate far call; pop BP; RET.
  assert.equal(hx(f),"558becff363612ff3634128a4e06512bc0998b5e049a0001280c5dc3",f.asm);
  const call=f.mir.blocks.flatMap(b=>b.insts).find(i=>i.op==="call")!;
  assert.equal(call.callLayout?.cleanup,"callee");
  assert.deepEqual(call.callStackArgBytes,[1,2,2]);
}
assert.throws(()=>compile("uint16_t f(void){return /* @casm form=sub-zero */ worker(1,2,3,4,5,6);}",[mixed]),/SELECT_ILLEGAL_FORM/);
assert.throws(()=>compile("uint16_t f(void){return /* @casm form=sub-zero */ worker(0,1,0,4,5,6);}",[mixed]),/SELECT_ILLEGAL_FORM/);
console.log("  PASS mixed callee-cleaned direct descriptor and CL/CX byte arguments");

const ptr:V2ExternFuncDecl={...mixed,regArgs:["ax"],params:[{name:"a",type:UINT16_TYPE},
  {name:"p",type:makePtrType(VOID_TYPE,false,"far")}]};
const far=compile("uint16_t f(void){uint16_t a=7;return worker(0,(void __far *)&a);}",[ptr]);
assert.equal(hx(far),"558bec83ec02c746fe07008d46fe1650b800009a0001280c8be55dc3",far.asm);
assert.doesNotMatch(far.asm,/add sp,/);
const mixedPtr:V2ExternFuncDecl={...mixed,params:[...mixed.params.slice(0,4),{name:"p",type:makePtrType(VOID_TYPE,false,"far")}]};
const mixedFar=compile("uint16_t f(uint16_t r,uint8_t b){uint16_t a=7;return /* @casm form=sub-zero */ worker(0,0,r,b,(void __far *)&a);}",[mixedPtr]);
assert.equal(hx(mixedFar),"558bec83ec02c746fe07008d46fe16508a4e06512bc0998b5e049a0001280c8be55dc3",mixedFar.asm);
assert.doesNotMatch(mixedFar.asm,/add sp,/);
console.log("  PASS local SS far-pointer LEA / segment / offset pushes");

const tail=compile("/* @casm frame=enter ret=leave */ uint16_t f(uint16_t x){uint16_t a[1];a[0]=x;return /* @casm form=reset-sp */ worker(a[0]);}",[cdecl]);
assert.equal(hx(tail),"c80200008b46048946fe8b46fe509a0001280cc9c3",tail.asm);
assert.equal(tail.mir.blocks.flatMap(b=>b.insts).find(i=>i.op==="call")!.callDeferredCleanup,true);
assert.throws(()=>compile("/* @casm frame=enter ret=leave */ uint16_t f(uint16_t x){uint16_t a[1];a[0]=x;/* @casm form=reset-sp */ worker(x);return a[0];}",[cdecl]),/SELECT_ILLEGAL_FORM/);
assert.throws(()=>compile("/* @casm frame=enter ret=leave */ uint16_t f(uint16_t x){return /* @casm form=reset-sp */ worker(x);}",[{...cdecl,convention:"far-callee"}]),/SELECT_ILLEGAL_FORM/);
assert.throws(()=>compile("/* @casm frame=none */ uint16_t f(void){return /* @casm form=reset-sp */ worker(1);}",[cdecl]),/SELECT_ILLEGAL_FORM/);
console.log("  PASS deferred cdecl cleanup, local frame, and unsafe-tail rejection");

const str=compile("uint32_t f(uint16_t off,uint16_t n,uint8_t v){dos_set_direction_flag(); uint32_t r=casm_repne_scasb(off,n,v);dos_clear_direction_flag();return r;}");
assert.match(str.asm,/std/); assert.match(str.asm,/repne\s+scasb/); assert.match(str.asm,/cld/);
assert.deepEqual(str.mir.blocks.flatMap(b=>b.insts).filter(i=>i.typedIntrinsic).map(i=>i.typedIntrinsic),["std","repne-scasb"]);
assert.throws(()=>compile("uint16_t f(uint16_t a){dos_set_direction_flag();return a;}"),/restore clear DF/);
assert.throws(()=>compile("uint16_t f(uint16_t a){return casm_stosb(a); }"),/wrong number of arguments/);
assert.throws(()=>compile("uint16_t f(uint16_t a){dos_clear_direction_flag();dos_int86_ax(0x21,0,0,0,0);return casm_stosw(a,1);}"),/ES is undefined/);
console.log("  PASS string direction and segment proof rejections");

for(const [name,args] of [["adc","a,b,1"],["sbb","a,b,1"],["rcl","a,1"],["rcr","a,1"]]){
  const f=compile(`uint16_t f(uint16_t a,uint16_t b){return casm_${name}16(${args});}`);
  const code=f.mir.blocks.flatMap(b=>b.insts), i=code.findIndex(x=>x.typedIntrinsic===name+"16");
  assert(i>0);assert.equal(code[i-1].op,"shr");assert.equal(code[i].op,name);
}
const exch=compile("uint16_t f(uint16_t *p,uint16_t v){return casm_xchg16(p,v);}");
assert(exch.mir.blocks.flatMap(b=>b.insts).some(i=>i.op==="xchg" && i.typedIntrinsic==="xchg16"));
assert.throws(()=>compile("uint16_t f(void){uint16_t local=3;return casm_xchg16(&local,4);}"),/provenance|pointer|type/i);
assert.throws(()=>compile("uint16_t f(uint16_t v){return casm_adc16(v,1);}"),/wrong number of arguments/);
for(const vector of [0x10,0x16,0x1a,0x21,0x33]){
  const f=compile(`uint16_t f(void){return dos_int86_ax(${vector},1,2,3,4);}`);
  const call=f.mir.blocks.flatMap(b=>b.insts).find(i=>i.op==="int")!;
  assert.equal(call.dosService,"int"+vector.toString(16));
  assert(Buffer.from(f.bytes).includes(Buffer.from([0xcd,vector])));
}
assert.throws(()=>compile("uint16_t f(uint16_t v){return dos_int86_ax(v,1,2,3,4);}"),/literal interrupt vector/);
assert.throws(()=>compile("uint16_t f(void){return dos_int86_ax(0x80,1,2,3,4);}"),/literal interrupt vector/);
console.log("  PASS exact typed arithmetic and interrupt opcodes, invalid-source diagnostics");

const compound=compile("uint16_t f(uint16_t a,uint16_t b){return ((/* @casm form=or */ a!=0) && (/* @casm form=test */ b!=0)) ? 1 : 2;}");
assert.match(compound.asm,/or(?:\.r)? /); assert.match(compound.asm,/test /);
for(const op of ["<","<=",">",">="]){
  const f=compile(`uint16_t f(uint8_t a,uint8_t b){return (a${op}b)?1:2;}`);
  assert.match(f.asm,/cmp [abcd][lh],/);
  assert.match(f.asm,/\bj(?:b|be|a|ae)\b/);
  assert.doesNotMatch(f.asm,/(?:sub|xor) ah, ah|mov ah, 0/);
}
assert.throws(()=>compile("uint16_t f(uint16_t a,uint16_t b){return ((/* @casm form=or */ a!=1) && b!=0)?1:2;}"),/SELECT_ILLEGAL_FORM/);
console.log("  PASS compound ternary OR/TEST hints and unsigned byte comparisons");
console.log("Sprint 9 whole-function compilation: 6 passed, 0 failed");
