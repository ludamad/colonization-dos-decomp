import assert from "node:assert/strict";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { parseFarPointerReturn } from "../lib/c-far-return.ts";
import { parse } from "../lib/parser.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/call-named.ts";

const ctx = new CompileCtx(0);
const declaration = parseFarPointerReturn("uint8_t far *")!;
ctx.registerSignature("same_pointer",[],"uint8_t far *");
ctx.registerSignature("same_pointer",[],"uint8_t __far *");
ctx.registerSignature("same_pointer",[],undefined);
assert.deepEqual(ctx.funcFarPointerReturns.get("same_pointer"),declaration);
assert.equal(ctx.funcReturnTypes.has("same_pointer"),false);
for (const type of ["uint32_t", "uint16_t far *", "struct Other far *", "void", "uint8_t *"])
  assert.throws(()=>ctx.registerSignature("same_pointer",[],type),/conflicting <return-type>/);
ctx.registerSignature("scalar",[],"uint32_t");
assert.equal(ctx.funcReturnTypes.get("scalar"),"uint32");
assert.equal(ctx.funcFarPointerReturns.has("scalar"),false);
assert.throws(()=>ctx.registerSignature("scalar",[],"uint8_t far *"),/conflicting <return-type>/);
ctx.registerSignature("near_pointer",[],"uint8_t *");
assert.equal(ctx.funcNearPointerReturns.get("near_pointer"),"uint8");
assert.throws(()=>ctx.registerSignature("near_pointer",[],"uint16_t *"),/conflicting <return-type>/);
assert.throws(()=>ctx.registerSignature("near_pointer",[],"uint8_t far *"),/conflicting <return-type>/);
assert.throws(()=>ctx.registerSignature("near_pointer",[],"uint16_t"),/conflicting <return-type>/);
for (const type of ["void far *","uint8_t far **","uint8_t far *name"])
  assert.throws(()=>ctx.registerSignature("invalid",[],type),/unsupported <return-type>/);
ctx.registerSignature("record",[],"struct Record far *");
assert.throws(()=>ctx.validateEnumNames(),/unknown struct return type 'Record'/);
ctx.structIndex.set("Record",{size:2, fields:new Map()});
ctx.validateEnumNames();
const fn = new FuncContext("same_pointer",[],[],0,"",true,[],[],[],[],undefined,undefined,declaration);
assert.deepEqual(fn.farPointerReturn,declaration);
assert.equal(fn.returnType,undefined);
assert.throws(()=>new FuncContext("bad",[],[],0,"",true,[],[],[],[],"uint32",undefined,declaration),/conflicting scalar/);

const fixture=`
<func-stub>
  <name>other_pointer</name>
  <addr>0x1234:0x5678</addr>
  <return-type>uint8_t far *</return-type>
</func-stub>
<func-stub>
  <name>pointer</name>
  <addr>0x0000</addr>
  <return-type>uint8_t __far *</return-type>
</func-stub>
<func>
  <name>pointer</name>
  <addr>0x0000</addr>
  <call-named>
    <name>other_pointer</name>
  </call-named>
  leave
  retf
</func>`;
const compileFixture=(source:string)=>{
  const ast=parse(source);
  const context=new CompileCtx(0);
  prePhaseNodes(ast,context);
  context.validateEnumNames();
  return {context, asm:emitNodes(ast,context).join("\n")};
};
const built=compileFixture(fixture);
assert.match(built.asm,/call word 0x1234:word 0x5678/);
for(const artifact of built.context.artifacts.filter(a=>a.kind==="func")) {
  assert.equal(artifact.returnType,"far-pointer");
  assert.deepEqual(artifact.farPointerReturn,declaration);
}
assert.equal(built.context.artifacts.filter(a=>a.kind==="func").length,3);
assert.throws(()=>compileFixture(fixture.replace("<name>other_pointer</name>\n  </call-named>","<name>other_pointer</name>\n    <dest>bx</dest>\n  </call-named>")),/requires explicit AX\/DX handling/);
console.log("typed far pointer return metadata: stub/definition inheritance, scalar isolation, target validation and truncation rejection passed");
