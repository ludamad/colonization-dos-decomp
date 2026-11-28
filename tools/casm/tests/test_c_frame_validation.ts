// Standalone validation of typed-vs-legacy frame declarations.
// Run: node --experimental-strip-types tools/casm/tests/test_c_frame_validation.ts
import assert from "node:assert/strict";
import {localLayout, parameterLayout, stackArrayAddress} from "../lib/stack-layout.ts";

const params = parameterLayout("fixture",[
  "legacy", "uint8_t code", "int8_t delta", "int16_t count", "uint16_t mask",
  "enum Mode choice", "uint8_t *data", "struct Record *record",
]);
assert.deepEqual(params.names,["legacy","code","delta","count","mask","choice","data","record"]);
assert.deepEqual([...params.scalars.values()],[
  {name:"code",type:"uint8",elementSize:1,bpOffset:8},
  {name:"delta",type:"int8",elementSize:1,bpOffset:10},
  {name:"count",type:"int16",elementSize:2,bpOffset:12},
  {name:"mask",type:"uint16",elementSize:2,bpOffset:14},
  {name:"choice",type:"int16",elementSize:2,bpOffset:16,enumName:"Mode"},
]);
assert.deepEqual(params.pointers.get("data"),{name:"data",type:"uint8",elementSize:1});
assert.deepEqual(params.structPointers.get("record"),{name:"record",structName:"Record"});

const local = localLayout("fixture",[
  "scratch", "uint8_t tag", "int8_t high @bp-3", "uint8_t payload[3]", "int16_t values[2]",
  "uint16_t *dest", "struct Record *item", "enum Mode mode", "@cache scaled", "0x46",
],params.names);
assert.equal(local.bytes,22);
assert.deepEqual(local.names,["scratch","tag","high","payload","values","dest","item","mode","0x46"]);
assert.deepEqual([...local.scalars],[
  ["scratch",-2],["tag",-4],["high",-3],["dest",-14],["item",-16],["mode",-18],["0x46",-22],
]);
assert.deepEqual(local.typedScalars.get("high"),{name:"high",type:"int8",elementSize:1,bpOffset:-3});
assert.deepEqual(local.arrays.get("payload"),{name:"payload",type:"uint8",elementSize:1,count:3,bpOffset:-8});
assert.deepEqual(local.arrays.get("values"),{name:"values",type:"int16",elementSize:2,count:2,bpOffset:-12});
assert.deepEqual(local.pointers.get("dest"),{name:"dest",type:"uint16",elementSize:2});
assert.deepEqual(local.structPointers.get("item"),{name:"item",structName:"Record"});
assert.deepEqual(local.typedScalars.get("mode"),{name:"mode",type:"int16",elementSize:2,bpOffset:-18,enumName:"Mode"});
assert.deepEqual(local.indexCacheSlots.get("scaled"),{name:"scaled",bpOffset:-20,operand:"word [bp-0x14]"});
assert.equal(stackArrayAddress(local.arrays.get("payload")!,2),"[bp-0x06]");
assert.equal(stackArrayAddress(local.arrays.get("values")!,1),"[bp-0x0A]");

// Preserve legacy duplicate word slots and the first-name lookup. An
// unadorned identifier does not claim a C type even if its spelling looks
// like a type name. Historical local hex tokens remain one word each.
assert.deepEqual(parameterLayout("legacy",["same","same","_tmp1","uint32_t"]).names,["same","same","_tmp1","uint32_t"]);
const legacy=localLayout("legacy",["same","same","_tmp1","0x46","0X7A"],[]);
assert.equal(legacy.bytes,10);
assert.deepEqual(legacy.names,["same","same","_tmp1","0x46","0X7A"]);
assert.deepEqual([...legacy.scalars],[["same",-2],["_tmp1",-6],["0x46",-8],["0X7A",-10]]);
assert.equal(localLayout("empty",[],[]).bytes,0);
assert.deepEqual(parameterLayout("empty",[]).names,[]);

let rejected=0;
function badParam(declaration:string,diagnostic:RegExp):void {
  assert.throws(()=>parameterLayout("fixture",[declaration]),diagnostic);
  rejected++;
}
function badLocal(declaration:string,diagnostic:RegExp):void {
  assert.throws(()=>localLayout("fixture",[declaration],[]),diagnostic);
  rejected++;
}

// These used to become a single legacy word named by their entire source
// spelling. Unsupported sizes, qualifiers, declarators and initializers
// must be explicit errors instead of an accidental wrong frame layout.
for(const declaration of [
  "uint64_t count", "int64_t total", "unsigned int count", "long result", "float gain",
  "const int16_t value", "volatile uint8_t flag", "uint16_t 8bad", "uint8_t first second",
  "uint16_t value = 1", "name-with-hyphen", "name.field", "", "  ", "42",
]) {
  badParam(declaration,/unsupported parameter declaration/);
  badLocal(declaration,/unsupported local declaration/);
}
badLocal("uint32_t count[2]",/stack-array/);
badLocal("int32_t total = 1",/unsupported local declaration/);
badParam("0x46",/unsupported parameter declaration/);
badLocal("0x",/unsupported local declaration/);
for(const declaration of ["uint8_t data[5]","uint8_t data[]","data[3]"])
  badParam(declaration,/unsupported parameter declaration/);
const wideParams=parameterLayout("wide",["uint32_t *count","int32_t *total","next"]);
assert.deepEqual([...wideParams.pointers.values()],[
  {name:"count",type:"uint32",elementSize:4},
  {name:"total",type:"int32",elementSize:4},
]);
assert.deepEqual(wideParams.names,["count","total","next"]);
const wideLocals=localLayout("wide",["int32_t *a","uint32_t *b","next"],[]);
assert.equal(wideLocals.bytes,6);
assert.deepEqual([...wideLocals.scalars],[["a",-2],["b",-4],["next",-6]]);
assert.deepEqual([...wideLocals.pointers.values()],[
  {name:"a",type:"int32",elementSize:4},
  {name:"b",type:"uint32",elementSize:4},
]);
for(const declaration of ["uint64_t *count","const int16_t *dest","unknown *value"]) {
  badParam(declaration,/invalid near-pointer parameter/);
  badLocal(declaration,/invalid near-pointer local/);
}
const vectorParams=parameterLayout("vector",["int16_t **extra","uint16_t next"]);
assert.deepEqual(vectorParams.names,["extra","next"]);
assert.equal(vectorParams.vectors.get("extra")?.pointerBytes,2);
assert.equal(vectorParams.vectors.get("extra")?.pointee,"int16");
assert.equal(vectorParams.pointers.has("extra"),false);
badLocal("int16_t **extra",/near pointer vector locals are not supported/);
badParam("int16_t ***extra",/unsupported nested pointer declaration/);
badLocal("int16_t ***extra",/unsupported nested pointer declaration/);
for(const declaration of ["enum Mode","enum Mode value extra"]) {
  badParam(declaration,/invalid enum parameter/);
  badLocal(declaration,/invalid enum local/);
}
for(const declaration of ["struct Record","struct Record value"]) {
  badParam(declaration,/invalid near struct-pointer parameter/);
  badLocal(declaration,/invalid near struct-pointer local/);
}
badParam("uint8_t tag @bp-2",/unsupported parameter declaration/);
badLocal("uint16_t tag @bp-2",/explicit local offsets require/);
badLocal("@cache invalid-name",/explicit local offsets require/);
for(const declaration of ["uint8_t data[0]","int16_t values[16384]","uint8_t data[32767]","uint8_t data[-1]","uint8_t data[x]"])
  badLocal(declaration,/stack-array/);
for(const declaration of ["uint8_t tag @bp-0","int8_t tag @bp-0x7fff","int8_t tag @bp-65536"])
  badLocal(declaration,/outside BP frame range/);
assert.throws(()=>parameterLayout("fixture",new Array<string>(1)),/invalid parameter declaration/);
assert.throws(()=>localLayout("fixture",new Array<string>(1),[]),/invalid local declaration/);

// Boundary size, alignment and nonoverlap still hold after the new syntax
// checks. A packed byte can explicitly occupy unused alignment padding.
assert.equal(localLayout("bound",["uint8_t bytes[32765]"],[]).bytes,32766);
assert.equal(localLayout("bound",["int16_t words[16383]"],[]).bytes,32766);
assert.equal(localLayout("bound",["uint8_t last @bp-0x7ffe"],[]).bytes,32766);
assert.throws(()=>localLayout("bound",["int16_t words[16383]","next"],[]),/frame exceeds/);
assert.equal(localLayout("packing",["uint8_t lo","uint8_t hi @bp-1"],[]).bytes,2);
assert.throws(()=>localLayout("overlap",["scratch","uint8_t hi @bp-1"],[]),/overlaps/);
assert.throws(()=>localLayout("overlap",["uint8_t bytes[3]","uint8_t tag @bp-2"],[]),/overlaps/);
assert.throws(()=>parameterLayout("duplicate",["tag","uint8_t tag"]),/duplicate typed parameter/);
assert.throws(()=>localLayout("duplicate",["tag","uint8_t tag"],[]),/duplicate typed scalar local/);
assert.throws(()=>localLayout("duplicate",["uint8_t tag","tag"],[]),/duplicate typed local/);
assert.throws(()=>localLayout("duplicate",["@cache offset","offset"],[]),/conflicts with another frame variable/);

console.log(`generic frame validation: supported layouts and legacy storage preserved; ${rejected} malformed declarations rejected; packing and boundary checks passed`);
