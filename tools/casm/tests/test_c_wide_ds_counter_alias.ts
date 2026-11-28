import assert from "node:assert/strict";
import {createWideDSCounterAlias,wideDSCounterTraceNames,wideDSCounterOverlaps,
  planNativeWideDSCounterProjection,type CanonicalDSStorage,type WideDSCounterAliasDeclaration,
  type WideDSCounterAlias} from "../lib/c-wide-ds-counter-alias.ts";

const canonical=new Map<string,CanonicalDSStorage>([
  ["ticks_lo",{addr:0x1234,type:"uint16"}],
  ["ticks_hi",{addr:0x1236,type:"uint16"}],
  ["previous",{addr:0x1230,type:"uint32"}],
  ["following",{addr:0x1238,type:"uint16"}],
  ["second_lo",{addr:0xfffc,type:"uint16"}],
  ["second_hi",{addr:0xfffe,type:"uint16"}],
]);
const declaration:WideDSCounterAliasDeclaration={name:"ticks",type:"uint32",lowWord:"ticks_lo",highWord:"ticks_hi"};
const canonicalSnapshot=[...canonical.entries()];
const view=createWideDSCounterAlias(declaration,canonical);
assert.deepEqual(view,{
  kind:"ds-counter-view",name:"ticks",type:"uint32",addressSpace:"ds",addr:0x1234,bytes:4,
  canonicalWords:[
    {name:"ticks_lo",addr:0x1234,type:"uint16",bytes:2,byteOffset:0},
    {name:"ticks_hi",addr:0x1236,type:"uint16",bytes:2,byteOffset:2},
  ],
  storageIdentity:"ds:0x1234+4",ownsStorage:false,tracePolicy:"canonical-words",atomicity:"none",
  nativeRepresentation:"checked-little-endian-union",
});
assert.deepEqual(wideDSCounterTraceNames(view),[[0x1234,"ticks_lo"],[0x1236,"ticks_hi"]]);
assert(!canonical.has("ticks"));
assert.deepEqual([...canonical.entries()],canonicalSnapshot);
assert(Object.isFrozen(view)&&Object.isFrozen(view.canonicalWords)&&view.canonicalWords.every(Object.isFrozen));
const aliases=new Map([[view.name,view]]);
const second=createWideDSCounterAlias({name:"second",type:"uint32",lowWord:"second_lo",highWord:"second_hi"},canonical,aliases);
assert.equal(second.addr,0xfffc);
assert.equal(second.storageIdentity,"ds:0xFFFC+4");
assert.deepEqual(wideDSCounterTraceNames(second),[[0xfffc,"second_lo"],[0xfffe,"second_hi"]]);

for(const [addr,bytes,overlap] of [
  [0x1234,2,true],[0x1236,2,true],[0x1235,1,true],[0x1237,1,true],
  [0x1233,2,true],[0x1232,8,true],[0x1230,4,false],[0x1238,2,false],[0,1,false]
] as const) assert.equal(wideDSCounterOverlaps(view,addr,bytes),overlap);
for(const [addr,bytes] of [[-1,1],[0x10000,1],[0xffff,2],[0x1234,0],[1.5,1],[0,NaN]])
  assert.throws(()=>wideDSCounterOverlaps(view,addr,bytes),/nonwrapping DS byte range/);

const variant=(name:string,entry:CanonicalDSStorage)=>new Map([...canonical,[name,entry]]);
for(const bad of [
  {...declaration,name:"ticks_lo"},
  {...declaration,name:"ticks[0]"},
  {...declaration,name:"while"},
  {...declaration,name:"__internal"},
  {...declaration,name:"_Reserved"},
  {...declaration,type:"int32"},
  {...declaration,highWord:"ticks_lo"},
]) assert.throws(()=>createWideDSCounterAlias(bad as WideDSCounterAliasDeclaration,canonical),/distinct valid names/);
assert.throws(()=>createWideDSCounterAlias({...declaration,name:"previous"},canonical),/conflicts with existing symbol/);
assert.throws(()=>createWideDSCounterAlias(declaration,canonical,aliases),/conflicts with existing symbol/);
assert.throws(()=>createWideDSCounterAlias(declaration,canonical,new Map(),new Set(["ticks"])),/conflicts with existing symbol/);
for(const bad of [
  {...declaration,lowWord:"missing"},
  {...declaration,highWord:"missing"},
]) assert.throws(()=>createWideDSCounterAlias(bad,canonical),/canonical uint16 DS words/);
for(const bad of [
  {addr:0x1234,type:"int16"},
  {addr:0x1234,type:"uint32"},
  {addr:0x1234,type:"uint16[1]"},
  {addr:0x1234,type:"uint16",addressSpace:"far" as const},
  {addr:0x1234,type:"uint16",byteSize:4},
]) assert.throws(()=>createWideDSCounterAlias(declaration,variant("ticks_lo",bad)),/canonical uint16 DS words/);
for(const bad of [
  {addr:0x1238,type:"uint16"},
  {addr:0x1234,type:"uint16"},
  {addr:-1,type:"uint16"},
  {addr:4662.5,type:"uint16"},
  {type:"uint16"},
]) assert.throws(()=>createWideDSCounterAlias(declaration,variant("ticks_hi",bad)),/consecutive nonwrapping/);
assert.throws(()=>createWideDSCounterAlias({...declaration,lowWord:"ticks_hi",highWord:"ticks_lo"},canonical),/consecutive nonwrapping/);
for(const bad of [
  {addr:0x1234,type:"uint16"},
  {addr:0x1236,type:"uint8"},
  {addr:0x1237,type:""},
  {addr:0x1232,type:"uint16[2]"},
  {addr:0x1230,type:"Opaque",byteSize:6},
]) assert.throws(()=>createWideDSCounterAlias(declaration,variant("overlap",bad)),/overlapping canonical storage/);
assert.throws(()=>createWideDSCounterAlias({...declaration,name:"other_ticks"},canonical,aliases),/overlaps an existing aggregate alias/);

const projection=planNativeWideDSCounterProjection(view,"synthetic_counter_storage");
assert.equal(projection.storageSymbol,"synthetic_counter_storage");
assert.equal(projection.representationCheck,"synthetic_counter_storage_representation_ok()");
assert.deepEqual(projection.bindings,[
  {name:"ticks_lo",type:"uint16_t",lvalue:"(synthetic_counter_storage.synthetic_counter_storage_words.synthetic_counter_storage_lo)"},
  {name:"ticks_hi",type:"uint16_t",lvalue:"(synthetic_counter_storage.synthetic_counter_storage_words.synthetic_counter_storage_hi)"},
  {name:"ticks",type:"uint32_t",lvalue:"(synthetic_counter_storage.synthetic_counter_storage_wide)"},
]);
assert.equal(projection.declarations.filter(line=>line.startsWith("static synthetic_counter_storage_type ")).length,1);
assert(!projection.declarations.some(line=>/^static (uint16_t|uint32_t) (ticks|ticks_lo|ticks_hi)\b/.test(line)));
assert(Object.isFrozen(projection)&&Object.isFrozen(projection.declarations)&&projection.bindings.every(Object.isFrozen));
for(const symbol of ["ticks","ticks_lo","ticks_hi","int","bad-name"])
  assert.throws(()=>planNativeWideDSCounterProjection(view,symbol),/fresh storage and member symbols/);
assert.throws(()=>planNativeWideDSCounterProjection(view,"generated",new Set(["generated_words"])),/fresh storage and member symbols/);
for(const bad of [
  {...view,ownsStorage:true},
  {...view,bytes:2},
  {...view,storageIdentity:"different"},
  {...view,canonicalWords:[view.canonicalWords[0],{...view.canonicalWords[1],addr:0x1238}]},
]) {
  assert.throws(()=>planNativeWideDSCounterProjection(bad as WideDSCounterAlias,"generated"),/invalid wide DS counter alias descriptor/);
  assert.throws(()=>wideDSCounterTraceNames(bad as WideDSCounterAlias),/invalid wide DS counter alias descriptor/);
}
console.log("wide DS counter alias: canonical identity, trace preservation, overlap invalidation, one-union native projection, malformed metadata rejections");
