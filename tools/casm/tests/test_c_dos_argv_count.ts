import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {assemble} from "../lib/assemble.ts";
import {parseC} from "../lib/c-parse.ts";
import {planDosArgvCount,type DosArgvCountOptions} from "../lib/c-dos-argv-count.ts";

const body=readFileSync(new URL("./fixtures/dos_argv_count_body.c",import.meta.url),"utf8");
const parse=(source:string)=>parseC(source,1,"DOS argv count fixture",new Map());
const options:DosArgvCountOptions={
  argumentCount:{name:"argc_or_vector_bytes",register:"di",type:"uint16"},
  byteCount:{name:"byte_count",register:"dx",type:"uint16"},
  directionFlag:"clear",scanDomain:"terminated-nonvolatile",labelPrefix:".count_fixture",
  liveAcross:["bx","es","bp","ss","sp"],
};
const plan=planDosArgvCount(parse(body),options);
assert.deepEqual(plan.virtualNames,["cursor","ch","done","quoted","run"]);
assert.equal(plan.initialArgumentCount,1);
assert.equal(plan.startOffset,0x81);
assert.equal(plan.segmentSlot,0x27b2);
assert.deepEqual(plan.effect,{writes:["ax","cx","dx","si","di","ds","flags"],memory:"none"});
assert.deepEqual(plan.outputRegisters,["di","dx"]);
assert.equal(plan.requiresDirectionFlag,"clear");
assert.equal(plan.leavesDirectionFlag,"clear");
assert(plan.usesInputByteCount);
// The exact supplied reference instruction-byte records are the oracle.
// Do not copy opcode strings from the lowering or candidate C source.
const records=readFileSync(new URL("../../../ref/VICEROY_ref.asm",import.meta.url),"utf8");
const START=0xe49d,END=0xe523;
const ref:number[]=[];
for(const match of records.matchAll(/;\s*(0x[0-9a-fA-F]{5})\s+([0-9a-fA-F]+)(?:\s|$)/g)) {
  const addr=Number(match[1]);
  if(addr<START||addr>=END)continue;
  assert.equal(addr,START+ref.length);
  ref.push(...Buffer.from(match[2],"hex"));
}
assert.equal(ref.length,END-START);
const result=assemble(plan.lines.join("\n"),"argv-count-reference");
assert.deepEqual(result.offsetErrors,[]);
assert.deepEqual(result.spanMismatches,[]);
assert.equal(Buffer.from(result.bytes).toString("hex"),Buffer.from(ref).toString("hex"));

// All source variables can be alpha-renamed; the three source literals
// are independent semantic values and affect only their corresponding
// target MOV operands, not the lexer or its internal branch schedule.
const names=new Map([["argc_or_vector_bytes","arguments"],["byte_count","total"],["cursor","offset"],
  ["ch","octet"],["done","finished"],["quoted","inside"],["run","slashes"]]);
const varied=body.replace(/\b(?:argc_or_vector_bytes|byte_count|cursor|ch|done|quoted|run)\b/g,
  name=>names.get(name)!).replace("argv-count=offset","argv-count=cursor")
  .replace("arguments = 1;","arguments = 7;").replace("0x0081","0x0123").replace("0x27B2","0x2345");
const other=planDosArgvCount(parse(varied),{...options,argumentCount:{...options.argumentCount,name:"arguments"},
  byteCount:{...options.byteCount,name:"total"},labelPrefix:".other"});
assert.deepEqual(other.virtualNames,["offset","octet","finished","inside","slashes"]);
const alternate=Buffer.from(assemble(other.lines.join("\n"),"generic-count-layout").bytes);
const changed=Buffer.from(ref);
changed.writeUInt16LE(7,1);changed.writeUInt16LE(0x0123,4);changed.writeUInt16LE(0x2345,8);
assert.deepEqual(alternate,changed);

const reject=(source:string,diagnostic:RegExp=/ordinary two-state/)=>assert.throws(()=>planDosArgvCount(parse(source),options),diagnostic);
for(const [from,to] of [
  ["ch == ' ' || ch == '\\t'","ch == 0x20 || ch == 0x0b"],
  ["if (ch == '\\r' || ch == '\\0') break;","if (ch == 0x0d) break;"],
  ["++argc_or_vector_bytes;","--argc_or_vector_bytes;"],
  ["--cursor;","++cursor;"],
  ["uint16_t quoted = 0;","uint16_t quoted = 1;"],
  ["quoted ^= 1;","quoted = 1;"],
  ["while (ch == '\\\\');","while (ch == 0x22);"],
  ["byte_count += run;","byte_count += 1;"],
  ["(run >> 1) + (run & 1)","(run >> 1)"],
  ["if ((run & 1) == 0)","if ((run & 1) != 0)"],
  ["++byte_count;","byte_count += 2;"],
  ["uint8_t ch;","int8_t ch;"],
  ["dos_set_ds(dos_ds_load16(0x27B2));","dos_set_es(dos_ds_load16(0x27B2));"],
  ["uint16_t done = 0;","uint16_t done = 1;"],
  ["df=clear","df=set"],
  ["scan-domain=terminated-nonvolatile","scan-domain=unbounded"],
  ["argv-count=cursor","argv-count=other"],
  ["++cursor;","// @casm reg=si\n++cursor;"],
]){assert(body.includes(from),`mutation source missing: ${from}`);reject(body.replace(from,to));}
reject(body+"\nbyte_count=0;");
reject(body.replace(/\bquoted\b/g,"run"));
reject(body.replace(/\bquoted\b/g,"byte_count"));
for(const r of ["ax","cx","dx","si","di","ds","flags"] as const)
  assert.throws(()=>planDosArgvCount(parse(body),{...options,liveAcross:[r]}),/no live incoming/);
assert.throws(()=>planDosArgvCount(parse(body),{...options,labelPrefix:"not_local"}),/unique local/);
assert.throws(()=>planDosArgvCount(parse(body),{...options,argumentCount:{...options.argumentCount,register:"dx"}}),/typed DI and DX/);
console.log("DOS argv count: 134 exact reference bytes, alpha-renamed variant, lexer shape and liveness rejections");
