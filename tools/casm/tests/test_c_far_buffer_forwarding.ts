import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";
import { parseC } from "../lib/c-parse.ts";
import { planFarBufferForwarding, matchFarBufferForwarding,
  type FarBufferCopyCallee, type FarBufferForwardingOptions } from "../lib/c-far-buffer-forwarding.ts";
import { createSplitFarPointerLocal } from "../lib/c-split-far-pointer.ts";
import { parseFarPointerParameter, type FarPointerParameter } from "../lib/c-far-pointer.ts";
import type { StackArray } from "../lib/stack-layout.ts";

// Synthetic storage and linked target, not the supplied application's ABI.
const declaration=parseFarPointerParameter("uint8_t far *dst")!;
const destination:FarPointerParameter={...declaration,stackBytes:4,stackSlots:2,bpOffset:12,
  offsetWord:12,segmentWord:14,pushOrder:["segment","offset"]};
const source=createSplitFarPointerLocal({...parseFarPointerParameter("uint8_t far *suffix")!,offsetRegister:"si"},-4,["si","di"]);
const buffer:StackArray={name:"temporary",type:"uint8",elementSize:1,count:292,bpOffset:-296};
const callee:FarBufferCopyCallee={name:"copy_string",segment:0x1234,offset:0x5678,imageOffset:0x179b8,
  convention:"far-caller",parameters:[destination.target,source.target],effect:"nul-terminated-byte-copy",
  preserves:["bp","sp","si","di","ds","ss"],directionFlag:"requires-clear-preserves-clear"};
const options:FarBufferForwardingOptions={frameBytes:296,savedRegisters:["si","di"],destinationOffsetRegister:"di",
  rawImports:"split-source-and-cached-destination",memoryModel:"bounded-nul-disjoint-staging-nonwrapping",
  bufferSegment:"ss",directionFlag:"clear",destinationSegmentPush:"via-ax",liveAcross:["ds","bp","sp","si","di"]};
const plan=planFarBufferForwarding(destination,source,buffer,callee,options);
const binary=assemble(plan.lines.join("\n"),"synthetic-far-buffer-forwarding");
const expected="ff76fc 56 8d86d8fe 16 50 9a78563412 83c408 8d86d8fe 16 50 8b460e 50 57 9a78563412 83c408".replace(/\s/g,"");
assert.equal(Buffer.from(binary.bytes).toString("hex"),expected);
assert.equal(binary.bytes.length,37);
assert.deepEqual(binary.offsetErrors,[]);
assert.deepEqual(binary.spanMismatches,[]);
assert.deepEqual(plan.frameReads,[-4,14]);
assert.deepEqual(plan.clobbers,["ax","bx","cx","dx","es","flags"]);
assert.deepEqual(plan.preserves,["bp","sp","si","di","ds","ss"]);
assert.deepEqual(plan.callSegmentRelocations,[{lineIndex:5,segment:0x1234},{lineIndex:13,segment:0x1234}]);
assert.equal(plan.argumentBytes,8);
assert.equal(plan.requiresDirectionFlag,"clear");

// Equivalent direct-memory segment push has a different exact encoding.
const direct=planFarBufferForwarding(destination,source,buffer,callee,{...options,destinationSegmentPush:"memory"});
assert.equal(Buffer.from(assemble(direct.lines.join("\n"),"memory-segment-push").bytes).toString("hex"),
  expected.replace("8b460e50","ff760e"));
assert.doesNotThrow(()=>planFarBufferForwarding(destination,source,buffer,callee,{...options,liveAcross:["ss"]}));

const reject=(opt:FarBufferForwardingOptions)=>planFarBufferForwarding(destination,source,buffer,callee,opt);
assert.throws(()=>reject({...options,rawImports:"unknown"} as never),/raw pointer imports/);
assert.throws(()=>reject({...options,memoryModel:"may-alias-buffer"} as never),/disjoint staging extents/);
assert.throws(()=>reject({...options,bufferSegment:"ds"} as never),/SS and clear DF/);
assert.throws(()=>reject({...options,directionFlag:"unknown"} as never),/clear DF/);
assert.throws(()=>reject({...options,liveAcross:["ax"]}),/clobber a live value/);
assert.throws(()=>reject({...options,liveAcross:["invalid"]}),/invalid.*resource/);
assert.throws(()=>reject({...options,savedRegisters:["si"]}),/distinct saved/);
assert.throws(()=>reject({...options,destinationOffsetRegister:"si"}),/distinct saved/);
assert.throws(()=>reject({...options,frameBytes:292}),/inside the allocated/);
assert.throws(()=>planFarBufferForwarding(destination,source,{...buffer,count:294},callee,options),/disjoint split-pointer/);
assert.throws(()=>planFarBufferForwarding(destination,{...source,segmentWord:-298,bpOffset:-298},buffer,callee,options),/disjoint split-pointer/);
assert.throws(()=>planFarBufferForwarding(destination,source,{...buffer,type:"int8"},callee,options),/matching integer pointee/);
assert.throws(()=>planFarBufferForwarding(destination,{...source,name:destination.name},buffer,callee,options),/independent named/);
assert.throws(()=>planFarBufferForwarding(destination,source,buffer,{...callee,convention:"far-callee"} as never,options),/caller cleanup/);
assert.throws(()=>planFarBufferForwarding(destination,source,buffer,{...callee,preserves:["si","di"]},options),/preserved frame/);
assert.throws(()=>planFarBufferForwarding(destination,source,buffer,{...callee,segment:0x1235},options),/resolved typed callee/);
assert.throws(()=>planFarBufferForwarding(destination,source,buffer,{...callee,effect:"unknown"} as never,options),/resolved typed callee/);
assert.throws(()=>planFarBufferForwarding(destination,source,buffer,{...callee,parameters:[destination.target,{kind:"integer",type:"uint16",elementSize:2}]},options),/matching byte-pointer/);

const text="copy_string(temporary,suffix); copy_string(dst,temporary);";
const match=(s:string)=>matchFarBufferForwarding(parseC(s,1,"synthetic-buffer-forwarding",new Map()));
assert.deepEqual(match(text),{callee:"copy_string",destination:"dst",source:"suffix",buffer:"temporary"});
for(const invalid of [
  "copy_string(temporary,suffix); copy_string(dst,suffix);",
  "copy_string(temporary,suffix); wrong_copy(dst,temporary);",
  "copy_string(temporary,suffix+1); copy_string(dst,temporary);",
  "copy_string(temporary,suffix); copy_string(suffix,temporary);",
  text+" return;",
  text.replace("copy_string(dst,temporary)","copy_string(dst,temporary,1)")
]) assert.throws(()=>match(invalid),/two matching typed string-copy/);

console.log("    far buffer forwarding: independent exact 37-byte fixture, alternate encoding, semantic/layout/contract rejections");
