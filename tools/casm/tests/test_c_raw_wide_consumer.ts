import assert from "node:assert/strict";
import { classifyRawWideExportConsumer, readsRawWideLane, type RawWideConsumerFrame } from "../lib/c-raw-wide-consumer.ts";
import { parse } from "../lib/parser.ts";

const frame:RawWideConsumerFrame={
  returnType:"uint32",returnKind:"far",returnStackBytes:0,framed:true,savedRegs:[],localBytes:0,spilledArgCount:0,
};
const classify=(source:string,overrides:Partial<RawWideConsumerFrame>={})=>
  classifyRawWideExportConsumer(parse(source),{...frame,...overrides});

for(const source of [
  "mov bx, ax","mov.r si, dx","mov word [bp-0x02], ax",
  "push dx","cmp dx, 0","test ax, ax","add bx, dx","adc dx, 0",
  "or dx, dx","inc ax","dec dx","neg ax","not dx","xchg ax, dx",
  "shr dx, 1","mov DX, AX ; read lower lane",
]) {
  assert(readsRawWideLane(source),source);
  assert.equal(classify(` ; comment\n  ${source}\nretf`),"lane-read",source);
}
for(const source of [
  "mov ax, bx","mov.r dx, bx","mov ax, 0","pop dx","mov dx, dx",
  "xor ax, ax","sub dx, dx","cmp ax, ax","xchg dx, dx","nop","retf",
  "mov bx, word [ax_value]","mov dx, word [result_ax]","db 0x50","dw ax",
  "call ax_handler","jmp dx_label","ax:","push ax_value","mov bx, al",
  "mov bx, dx, ax","mov bx,","mov ax",
]) assert(!readsRawWideLane(source),source);

assert.equal(classify("leave\nretf"),"return-epilogue");
assert.equal(classify("mov.r sp,bp\npop bp\nretf"),"return-epilogue");
assert.equal(classify("pop bp\nretf"),"return-epilogue");
assert.equal(classify("pop di\npop si\nleave\nretf\nnop",{savedRegs:["si","di"],localBytes:8,spilledArgCount:1}),"return-epilogue");
assert.equal(classify("retf",{framed:false}),"return-epilogue");
assert.equal(classify("pop si\nretf",{framed:false,savedRegs:["si"]}),"return-epilogue");
assert.equal(classify("leave\nret 4",{returnType:"int32",returnKind:"near",returnStackBytes:4}),"return-epilogue");
assert.equal(classify("leave\nretf 0x0008",{returnStackBytes:8}),"return-epilogue");

for(const [source,overrides] of [
  ["leave\nretf",{returnType:undefined}],["leave\nretf",{returnType:"uint16"}],
  ["leave\nretf",{returnStackBytes:4}],["leave\nretf 2",{}],
  ["leave\nret",{returnKind:"far"}],["retf",{}],["leave\nretf",{framed:false}],
  ["pop bp\nretf",{localBytes:2}],["pop bp\nretf",{spilledArgCount:1}],
  ["pop si\npop di\nleave\nretf",{savedRegs:["si","di"]}],
  ["leave\nretf",{savedRegs:["si"]}],["pop dx\nleave\nretf",{}],
  ["leave\nmov dx,0\nretf",{}],["leave\nretf\nmov ax,1",{}],
  ["leave\nretf\ndb 0x90",{}],["leave\nreturn_label:\nretf",{}],
  ["nop\nmov bx,ax",{}],["mov ax,1\nmov bx,ax",{}],["db 0\nmov bx,ax",{}],
  ["<c>\nreturn;\n</c>\nmov bx,ax",{}],["; comments only",{}],
] as const) assert.equal(classify(source,overrides),undefined,source);

console.log("raw wide export consumer: explicit lane reads and matching return suffixes passed");
