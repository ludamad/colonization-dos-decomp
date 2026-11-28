import assert from "node:assert/strict";
import { CompileCtx, FuncContext } from "../lib/context.ts";
import { parse } from "../lib/parser.ts";
import { prePhaseNodes, emitNodes } from "../lib/codegen.ts";
import "../tags/func.ts";
import "../tags/func-stub.ts";
import "../tags/call-named.ts";
import "../tags/struct.ts";

const ctx = new CompileCtx(0);
ctx.registerSignature("pair",[],"struct Pair","dx:ax");
ctx.registerSignature("pair",[],undefined);
ctx.registerSignature("pair",[],"struct Pair","dx:ax");
assert.equal(ctx.funcReturnTypes.has("pair"),false);
assert.equal(ctx.funcFarPointerReturns.has("pair"),false);
assert.equal(ctx.funcNearPointerReturns.has("pair"),false);
assert.equal(ctx.funcNearStructPointerReturns.has("pair"),false);
for(const type of ["uint32_t","uint16_t","void","uint8_t *","uint8_t far *","struct Pair *"]) {
  assert.throws(()=>ctx.registerSignature("pair",[],type),/conflicting <return-type>/);
  const reverse = new CompileCtx(0);
  reverse.registerSignature("pair",[],type);
  assert.throws(()=>reverse.registerSignature("pair",[],"struct Pair","dx:ax"),/conflicting <return-type>/);
  assert.throws(()=>reverse.registerSignature("other",[],type,"dx:ax"),/<return-abi> requires/);
}
assert.throws(()=>ctx.registerSignature("pair",[],"struct Other","dx:ax"),/conflicting <return-type>/);
assert.throws(()=>ctx.registerSignature("other",[],"struct Pair"),/requires explicit <return-abi>/);
assert.throws(()=>ctx.registerSignature("other",[],"struct Pair","ax:dx"),/<return-abi> requires/);
assert.throws(()=>ctx.registerSignature("other",[],undefined,"dx:ax"),/<return-abi> requires/);
assert.throws(()=>ctx.validateEnumNames(),/unknown struct return type 'Pair'/);
ctx.validateEnumNames(false); // standalone pretty can omit type definitions
const fields = new Map([
  ["higher",{offset:"0x02",fieldSize:2,type:"int16"}],
  ["lower",{offset:"0",fieldSize:2,type:"uint16"}],
]);
ctx.structIndex.set("Pair",{size:4,fields});
ctx.validateEnumNames();
const pair=ctx.funcStructPairReturns.get("pair")!;
assert.deepEqual(pair,{kind:"struct-pair",structName:"Pair",nativeType:"struct Pair",abi:"dx:ax",fields:[
  {name:"lower",type:"uint16",offset:0,register:"ax"},
  {name:"higher",type:"int16",offset:2,register:"dx"},
]});
assert.deepEqual(new FuncContext("pair",[],[],0,"",true,[],[],[],[],undefined,undefined,undefined,[],pair).structPairReturn,pair);
assert.throws(()=>new FuncContext("pair",[],[],0,"",true,[],[],[],[],"uint32",undefined,undefined,[],pair),/conflicts/);
assert.throws(()=>new FuncContext("pair",[],[],0,"value",true,[],[],[],[],undefined,undefined,undefined,[],pair),/conflicts/);

const typeFixture=`<struct>
  <name>Pair</name>
  <size>4</size>
  <field>
    <name>higher</name>
    <offset>2</offset>
    <size>2</size>
    <type>int16</type>
  </field>
  <field>
    <name>lower</name>
    <offset>0</offset>
    <size>2</size>
    <type>uint16</type>
  </field>
</struct>`;
const fixture=`<func-stub>
  <name>other_pair</name>
  <addr>0x1234:0x5678</addr>
  <return-type>struct Pair</return-type>
  <return-abi>dx:ax</return-abi>
</func-stub>
<func-stub>
  <name>pair</name>
  <addr>0x0000</addr>
  <return-type>struct Pair</return-type>
  <return-abi>dx:ax</return-abi>
</func-stub>
<func>
  <name>pair</name>
  <addr>0x0000</addr>
  <call-named>
    <name>other_pair</name>
  </call-named>
  leave
  retf
</func>
${typeFixture}`;
function compileFixture(source:string) {
  const ast=parse(source);
  const context=new CompileCtx(0);
  prePhaseNodes(ast,context);
  context.validateEnumNames();
  return {context,asm:emitNodes(ast,context).join("\n")};
}
const built=compileFixture(fixture);
assert.match(built.asm,/call word 0x1234:word 0x5678/);
const artifacts=built.context.artifacts.filter(a=>a.kind==="func");
assert.equal(artifacts.length,3);
for(const artifact of artifacts) {
  assert.equal(artifact.returnType,"struct-pair");
  assert.deepEqual(artifact.structPairReturn,pair);
}
assert.throws(()=>compileFixture(fixture.replace("<name>other_pair</name>\n  </call-named>","<name>other_pair</name>\n    <dest>bx</dest>\n  </call-named>")),/requires explicit AX\/DX handling/);
assert.throws(()=>compileFixture(fixture.replace("<return-abi>dx:ax</return-abi>","<return-abi>dx:ax</return-abi>\n  <return-abi>dx:ax</return-abi>")),/<return-abi> requires one scalar value/);
assert.throws(()=>compileFixture(fixture.replace("<return-type>struct Pair</return-type>\n  <return-abi>dx:ax</return-abi>","<return-abi>dx:ax</return-abi>")),/<return-abi> requires one scalar value/);
for(const bad of [
  typeFixture.replace("<size>4</size>","<size>6</size>"),
  typeFixture.replace("<size>4</size>","<size>4junk</size>"),
  typeFixture.replace("<size>2</size>","<size>2junk</size>"),
  typeFixture.replace("<offset>2</offset>","<offset>0</offset>"),
  typeFixture.replace("<offset>2</offset>","<offset>2x</offset>"),
  typeFixture.replace("<name>higher</name>","<name>lower</name>"),
  typeFixture.replace("<type>int16</type>","<type>uint16*</type>"),
  typeFixture.replace("<type>int16</type>","<type>uint8[2]</type>"),
  typeFixture.replace("<size>2</size>","<size>1</size>"),
  typeFixture.replace("</struct>","<field>\n<name>lower</name>\n<offset>0</offset>\n<size>2</size>\n<type>uint16</type>\n</field>\n</struct>"),
]) assert.throws(()=>compileFixture(fixture.replace(typeFixture,bad)),/requires exactly two 16-bit scalar fields/);
console.log("typed struct pair return metadata validation passed");
