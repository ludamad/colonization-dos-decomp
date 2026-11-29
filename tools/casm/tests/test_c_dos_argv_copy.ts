import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {assemble} from "../lib/assemble.ts";
import {parseC} from "../lib/c-parse.ts";
import {planDosArgvCopy,type DosArgvCopyOptions} from "../lib/c-dos-argv-copy.ts";

const body=readFileSync(new URL("./fixtures/dos_argv_copy_body.c",import.meta.url),"utf8");
const parse=(source:string)=>parseC(source,1,"DOS argv copy fixture",new Map());
const options:DosArgvCopyOptions={
  sourceOffset:{name:"source_offset",register:"si",type:"uint16"},
  destinationOffset:{name:"argc_or_vector_bytes",register:"di",type:"uint16"},
  vectorOffset:{name:"vector_offset",register:"bx",type:"uint16"},
  directionFlag:"clear",copyDomain:"terminated-nonvolatile-disjoint",destinationSegment:"ss",
  labelPrefix:".copy_fixture",liveAcross:["dx","es","ss","bp","sp"],
};
const plan=planDosArgvCopy(parse(body),options);
assert.deepEqual(plan.virtualNames,["ch","done","quoted","run","odd"]);
assert.equal(plan.tailOffset,0x81);
assert.equal(plan.selectorSlot,0x27b2);
assert.deepEqual(plan.effect,{writes:["ax","bx","cx","si","di","ds","flags"],memory:"shared"});
assert.deepEqual(plan.outputRegisters,["si","di","bx"]);
assert.equal(plan.leavesDs,"ss");
assert.equal(plan.requiresDirectionFlag,"clear");
assert.equal(plan.leavesDirectionFlag,"clear");
const records=readFileSync(new URL("../../../ref/VICEROY_ref.asm",import.meta.url),"utf8");
const START=0xe54a,END=0xe5ec;
const ref:number[]=[];
for(const match of records.matchAll(/;\s*(0x[0-9a-fA-F]{5})\s+([0-9a-fA-F]+)(?:\s|$)/g)) {
  const addr=Number(match[1]);
  if(addr<START||addr>=END)continue;
  assert.equal(addr,START+ref.length);
  ref.push(...Buffer.from(match[2],"hex"));
}
assert.equal(ref.length,END-START);
const result=assemble(plan.lines.join("\n"),"argv-copy-reference");
assert.deepEqual(result.offsetErrors,[]);
assert.deepEqual(result.spanMismatches,[]);
assert.equal(Buffer.from(result.bytes).toString("hex"),Buffer.from(ref).toString("hex"));

const names=new Map([["source_offset","input_at"],["argc_or_vector_bytes","output_at"],["vector_offset","slot_at"],
  ["ch","octet"],["done","finished"],["quoted","inside"],["run","slashes"],["odd","parity"]]);
const varied=body.replace(/\b(?:source_offset|argc_or_vector_bytes|vector_offset|ch|done|quoted|run|odd)\b/g,
  name=>names.get(name)!).replace("0x0081","0x0123").replace("0x27B2","0x2345");
const other=planDosArgvCopy(parse(varied),{...options,sourceOffset:{...options.sourceOffset,name:"input_at"},
  destinationOffset:{...options.destinationOffset,name:"output_at"},vectorOffset:{...options.vectorOffset,name:"slot_at"},
  labelPrefix:".other"});
assert.deepEqual(other.virtualNames,["octet","finished","inside","slashes","parity"]);
const alternate=Buffer.from(assemble(other.lines.join("\n"),"generic-copy-layout").bytes);
const changed=Buffer.from(ref);
changed.writeUInt16LE(0x2345,9);changed.writeUInt16LE(0x0123,12);
assert.deepEqual(alternate,changed);
const reject=(source:string,diagnostic:RegExp=/ordinary two-state/)=>assert.throws(()=>planDosArgvCopy(parse(source),options),diagnostic);
for(const [from,to] of [
  ["dos_es_store8(argc_or_vector_bytes, ch);","dos_ds_store8(argc_or_vector_bytes, ch);"],
  ["while (ch != '\\0');","while (ch != 0x0d);"],
  ["dos_set_ds(dos_ss_load16(0x27B2));","dos_set_ds(dos_ds_load16(0x27B2));"],
  ["ch == ' ' || ch == '\\t'","ch == 0x20 || ch == 0x0b"],
  ["dos_ss_store16(vector_offset, argc_or_vector_bytes);","dos_ss_store16(vector_offset, source_offset);"],
  ["vector_offset += 2;","vector_offset += 4;"],
  ["--source_offset;","++source_offset;"],
  ["uint16_t quoted = 0;","uint16_t quoted = 1;"],
  ["quoted ^= 1;","quoted = 1;"],
  ["while (ch == '\\\\');","while (ch == 0x22);"],
  ["dos_es_store8(argc_or_vector_bytes, '\\\\');","dos_es_store8(argc_or_vector_bytes, 0x22);"],
  ["uint16_t odd = run & 1;","uint16_t odd = run & 2;"],
  ["run >>= 1;","run >>= 2;"],
  ["if (odd == 0)","if (odd != 0)"],
  ["dos_es_store8(argc_or_vector_bytes, 0);","dos_es_store8(argc_or_vector_bytes, 1);"],
  ["dos_set_ds(dos_get_ss());","dos_set_ds(dos_get_es());"],
  ["dos_ds_store16(vector_offset, 0);","dos_ss_store16(vector_offset, 0);"],
  ["df=clear","df=set"],
  ["destination-segment=ss","destination-segment=ds"],
  ["copy-domain=terminated-nonvolatile-disjoint","copy-domain=unbounded"],
]){assert(body.includes(from),`mutation source missing: ${from}`);reject(body.replace(from,to));}
reject(body+"\nvector_offset=0;");
reject(body.replace(/\bquoted\b/g,"run"));
reject(body.replace(/\bquoted\b/g,"vector_offset"));
for(const r of ["ax","bx","cx","si","di","ds","flags"] as const)
  assert.throws(()=>planDosArgvCopy(parse(body),{...options,liveAcross:[r]}),/no live incoming/);
assert.throws(()=>planDosArgvCopy(parse(body),{...options,labelPrefix:"not_local"}),/unique local/);
assert.throws(()=>planDosArgvCopy(parse(body),{...options,sourceOffset:{...options.sourceOffset,register:"di"}}),/typed SI, DI and BX/);
console.log("DOS argv copy: 162 exact reference bytes, alpha-renamed variant, output/lexer shape and liveness rejections");
