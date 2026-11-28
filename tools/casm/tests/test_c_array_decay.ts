import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { localLayout, type StackArray } from "../lib/stack-layout.ts";
import { planArrayDecay, type ArrayDecayOptions, type DecayPointerTarget, type DecayArraySource } from "../lib/c-array-decay.ts";

const nearByte: DecayPointerTarget = {kind:"near",type:"uint8"};
const farByte: DecayPointerTarget = {kind:"far",target:{kind:"integer",type:"uint8",elementSize:1}};
const farLong: DecayPointerTarget = {kind:"far",target:{kind:"integer",type:"uint32",elementSize:4}};
const nearWord: DecayPointerTarget = {kind:"near",type:"int16"};
const shared: ArrayDecayOptions = {stackNearDataSegment:"same"};
const stack = (decl: string, prefix?: string) => {
  const layout = localLayout("synthetic_decay", prefix ? [prefix, decl] : [decl], []);
  const array = [...layout.arrays.values()].at(-1)!;
  return {kind:"stack" as const,array,frameBytes:layout.bytes};
};
const data = (name: string, address: number, count: number): DecayArraySource =>
  ({kind:"data",name,type:"uint8",elementSize:1,count,address});
const byteStack = stack("uint8_t local[20]");
const wordStack = stack("int16_t words[64]");
const dataByte = data("static_bytes",0x40,4);

// Independent x86 bytes: LEA AX,[BP+disp] is 8D 46/86;
// PUSH SS=16; PUSH DS=1E; PUSH AX=50; PUSH imm16=68.
const fixtures = [
  {source:byteStack, target:nearByte, options:shared, hex:"8D46EC50", bytes:2, segment:"ss", clobbers:["ax"], shared:true},
  {source:byteStack, target:farByte, options:{}, hex:"8D46EC1650", bytes:4, segment:"ss", clobbers:["ax"], shared:false},
  {source:wordStack, target:nearWord, options:shared, hex:"8D468050", bytes:2, segment:"ss", clobbers:["ax"], shared:true},
  {source:stack("uint8_t bytes[130]"), target:farByte, options:{}, hex:"8D867EFF1650", bytes:4, segment:"ss", clobbers:["ax"], shared:false},
  {source:stack("uint8_t bytes[8]", "uint8_t prefix[760]"), target:farByte, options:{}, hex:"8D8600FD1650", bytes:4, segment:"ss", clobbers:["ax"], shared:false},
  {source:dataByte, target:farByte, options:{liveAX:true}, hex:"1E684000", bytes:4, segment:"ds", clobbers:[], shared:false},
  {source:dataByte, target:nearByte, options:{liveAX:true}, hex:"684000", bytes:2, segment:"ds", clobbers:[], shared:false},
  {source:data("last_byte",0xffff,1), target:farByte, options:{}, hex:"1E68FFFF", bytes:4, segment:"ds", clobbers:[], shared:false},
  {source:{kind:"data",name:"longs",type:"uint32",elementSize:4,count:16,address:0xffc0} as const, target:farLong, options:{}, hex:"1E68C0FF", bytes:4, segment:"ds", clobbers:[], shared:false},
] as const;
for (const f of fixtures) {
  const plan = planArrayDecay(f.source,f.target,f.options);
  const result = assemble(plan.lines.join("\n"),"synthetic-array-decay");
  assert.equal(Buffer.from(result.bytes).toString("hex").toUpperCase(), f.hex);
  assert.deepEqual(result.offsetErrors, []);
  assert.deepEqual(result.spanMismatches, []);
  assert.equal(plan.stackBytes, f.bytes);
  assert.equal(plan.sourceSegment, f.segment);
  assert.deepEqual(plan.clobbers, f.clobbers);
  assert.equal(plan.requiresSharedDataStack, f.shared);
}
assert.throws(() => planArrayDecay(byteStack,nearByte), /shared DS\/SS/);
assert.throws(() => planArrayDecay(byteStack,farByte,{liveAX:true}), /live AX/);
assert.throws(() => planArrayDecay(byteStack,nearByte,{...shared,liveAX:true}), /live AX/);
assert.throws(() => planArrayDecay(byteStack,nearWord,shared), /matching integer pointee/);
assert.throws(() => planArrayDecay(byteStack,{kind:"far",target:{kind:"integer",type:"int8",elementSize:1}}), /matching integer pointee/);
assert.throws(() => planArrayDecay(byteStack,{kind:"far",target:{kind:"struct",structName:"Byte"}}), /matching integer pointee/);
assert.throws(() => planArrayDecay(byteStack,{kind:"far",target:{kind:"integer",type:"uint8",elementSize:2} as never}), /matching integer pointee/);
// Deliberately malformed source metadata, independent of localLayout.
for (const array of [
  {...byteStack.array,bpOffset:0},
  {...byteStack.array,bpOffset:1},
  {...byteStack.array,bpOffset:-21},
  {...byteStack.array,bpOffset:-19},
  {...byteStack.array,bpOffset:-20.5},
]) assert.throws(() => planArrayDecay({...byteStack,array},farByte), /allocated BP frame/);
for (const frameBytes of [0,1,0x8000,20.5])
  assert.throws(() => planArrayDecay({...byteStack,frameBytes},farByte), /allocated BP frame/);
for (const map of [
  {count:0}, {count:-1}, {count:1.5}, {count:Number.MAX_SAFE_INTEGER + 1}, {name:"invalid-name"}, {elementSize:2},
]) {
  const array = {...byteStack.array,...map} as StackArray;
  assert.throws(() => planArrayDecay({...byteStack,array},farByte), /valid typed array bounds/);
}
for (const [address,count] of [[-1,1],[0xffff,2],[0x10000,1],[0.5,1]])
  assert.throws(() => planArrayDecay(data("bad",address,count),farByte), /within DS/);
console.log(`array decay: ${fixtures.length} exact argument-push byte fixtures and 26 malformed/liveness/type checks`);
