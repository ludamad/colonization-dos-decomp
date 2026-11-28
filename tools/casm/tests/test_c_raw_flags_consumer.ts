import assert from "node:assert/strict";
import {parse} from "../lib/parser.ts";
import {classifyRawFlagsConsumer,type RawFlagsConsumerOptions,type RawFlagsUse} from "../lib/c-raw-flags-consumer.ts";

const classify=(source:string,options:RawFlagsConsumerOptions={})=>classifyRawFlagsConsumer(parse(source),options);
const near:RawFlagsConsumerOptions={terminalReturn:{kind:"near",stackBytes:0,flagsABI:"none"}};
const far:RawFlagsConsumerOptions={terminalReturn:{kind:"far",stackBytes:8,flagsABI:"none"}};
let checks=0;
function check(source:string,wanted:RawFlagsUse,options:RawFlagsConsumerOptions={}) {
  assert.equal(classify(source,options),wanted,source);++checks;
}

// Every ordinary arithmetic conditional-branch spelling consumes an
// unresolved status bit, even after a known flag-preserving instruction.
for(const cc of ["o","no","b","c","nae","ae","nb","nc","e","z","ne","nz","be","na","a","nbe",
  "s","ns","p","pe","np","po","l","nge","ge","nl","le","ng","g","nle"]) {
  check(`mov bx,bx\n.name:\nJ${cc} .target`,"live");
  check(`set${cc} al`,"live");
  check(`cmov${cc} ax,bx`,"live");
  check(`cmp ax, word [bp-0x08]\nj${cc} .target`,"dead");
}
for(const branch of ["loope","loopz","loopne","loopnz"])check(`${branch} .again`,"live");
for(const consumer of [
  "adc word [bp-0x02], dx","sbb.r ax, ax","rcl bx, 1","rcr cx, cl",
  "cmc","lahf","pushf","pushfd","into","int3","int 0x21",
  "daa","das","aaa","aas","salc",
]) {
  check(consumer,"live");
  check("nop\nlea bx,[bp-2]\npush ds\npop es\n"+consumer,"live");
  check("cmp bx, byte 0\n"+consumer,"dead");
}
for(const overwrite of ["cmp bx, byte 0","cmp word [bp+0x06], byte 0","sub.r ax, ax",
  "add ax, 1","neg bx","popf","popfd"]) {
  check(overwrite,"dead");
  check("mov bx,bx\n"+overwrite+"\njz 0x20","dead");
}
for(const preserving of [
  "mov bx,bx","mov.r ax,dx","mov word [bp-0x04],ax","lea bx,[bp-4]",
  "push word [bp+4]","pop si","push ds","pop es","xchg ax,bx",
  "not bx","cbw","cwd","cli","sti","cld","std","nop","leave",".again:",
  "; comment","",
]) {
  check(preserving+"\njc .taken","live");
  check(preserving+"\nret","dead",near);
}

// Defined partial overwrites are useful, but undefined AF and the
// remaining carry/status bits do not silently become dead.
check("inc ax\njc .taken","live");
check("dec bx\njz .taken","unknown"); // ZF replaced; CF may be observed on either branch.
check("inc ax\nclc\njc .taken","dead");
check("clc\ninc bx\nlahf","dead");
check("xor.r ax,ax\npushf","live"); // AF undefined.
check("or.r ax,ax\njz .taken","unknown");
check("test ax,ax\nadd bx,1\njz .taken","dead");
check("and ax,0xff\nsahf\nlahf","dead");
check("sahf\njo .taken","live");
check("sahf\nlahf\nret","dead",near);
check("stc\nadc ax,bx\njz .taken","dead");
check("clc\nsbb ax,bx","dead");
check("clc\ncmc\njnc .taken","unknown");
check("shl ax,cl\njc .taken","live");
check("rcl ax,0","live"); // intentionally conservative: count-dependent flags not proved.
check("ror ax,1\npushf","live");
check("clc\nsetc al\nret","dead",near);
check("inc bx\nloopz .taken","unknown");

// A correctly typed return terminates the direct path without a flags
// ABI even if further raw entry code exists after it.
check("pop si\nleave\nretf 8","dead",far);
check("mov sp,bp\npop bp\nretf word 0x0008","dead",far);
check("retf 8\n.other:\njc .target","dead",far);
check("ret 0","dead",near);
check("retf", "dead",{terminalReturn:{kind:"far",stackBytes:0,flagsABI:"none"}});
for(const source of ["ret","retf","retf 8","pop si\nleave\nretf 8"])check(source,"unknown");
check("retf 6","unknown",far);
check("ret 8","unknown",far);
check("retf 8","unknown",{terminalReturn:{kind:"far",stackBytes:8,flagsABI:"dos" as never}});
check("ret","unknown",{terminalReturn:{kind:"near",stackBytes:-1,flagsABI:"none"}});
check("retf 8","unknown",{terminalReturn:{kind:"far",stackBytes:0x10000,flagsABI:"none"}});
check("retf 65536","unknown",far);

// Unknown and indirect control flow cannot be used to prove dead flags.
for(const opaque of [
  "jmp .target","jmp word [bx]","call .helper","call far dword [bx]",
  "loop .again","jcxz .skip","jecxz .skip","iret","iretd",
  "db 0x90","dw 0x1234","mul bx","div bx","rep movsb","unknown ax",
  "cmp","cmp ax","cmp ax,","cmp 1,ax","test 1,ax","add 1,ax","mov ax","adc","pushf ax","lea bx,1","pop 1","xchg ax,1",
  "retf word [bp+4]","mov cs,ax","pop cs","jmp",
  "<c>\nreturn;\n</c>","<call-named>\n<name>stub</name>\n</call-named>",
]) {
  check(opaque,"unknown");
  check("mov bx,bx\n"+opaque+"\njz .taken","unknown");
  check("cmp bx, byte 0\n"+opaque,"dead");
}
for(const empty of ["","; only comments","nop","mov bx,bx",".label:"])
  check(empty,"unknown");
console.log(`raw arithmetic flag use: ${checks} synthetic direct-tail classifications`);
