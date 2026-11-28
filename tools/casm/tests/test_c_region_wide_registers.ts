import assert from "node:assert/strict";
import {assemble} from "../lib/assemble.ts";
import {parseC} from "../lib/c-parse.ts";
import {RegionWideRegisters,type RegionWideRegistersOptions,type RegionWideRegisterBinding}
  from "../lib/c-region-wide-registers.ts";

const value:RegionWideRegisterBinding={name:"value",type:"uint32",highRegister:"dx",lowRegister:"ax",mode:"inout"};
const other:RegionWideRegisterBinding={name:"other",type:"uint32",highRegister:"bx",lowRegister:"cx",mode:"in"};
const options:RegionWideRegistersOptions={bindings:[value,other],scalarBindings:[{name:"scratch",register:"si"}],
  assigned:new Set<string>(),flagsDead:true,shadowed:()=>false,file:"wide-fixture"};
function setup(changes:Partial<RegionWideRegistersOptions>={}) {
  const opts={...options,assigned:new Set<string>(),...changes};
  return {frontend:new RegionWideRegisters(opts),assigned:opts.assigned};
}
function statements(source:string) {return parseC(source,1,"wide-fixture",new Map());}
function lower(frontend:RegionWideRegisters,source:string) {
  return statements(source).flatMap(stmt=>{
    const lines=frontend.lower(stmt);assert(lines!==undefined,source);return lines;
  });
}
function exact(source:string,bytes:string,changes:Partial<RegionWideRegistersOptions>={}) {
  const {frontend}=setup(changes);
  const result=assemble(lower(frontend,source).join("\n"),"wide-fixture");
  assert.equal(Buffer.from(result.bytes).toString("hex"),bytes,source);
  assert.deepEqual(result.offsetErrors,[]);
  assert.deepEqual(result.spanMismatches,[]);
  frontend.finish();
  return result.bytes;
}
exact("value >>= 1;","d1ead1d8");
exact("value = value << 3;","d1e0d1d2".repeat(3));
exact("// @casm shift=bit-pairs\nvalue=value>>31;","d1ead1d8".repeat(31));
exact("value>>=0;","",{flagsDead:false});
exact("value>>=1;","d1ebd1d9",{bindings:[{...value,highRegister:"bx",lowRegister:"cx"}]});
exact("value=0x5678;","b87856ba0000",{flagsDead:false,bindings:[{...value,mode:"out"}]});
exact("// @casm wide-order=high-low\nvalue=(uint32_t)-1;","baffffb8ffff",{flagsDead:false});
exact("value=other;","8bc18bd3",{flagsDead:false});
exact("// @casm move=rm wide-order=high-low\nvalue=other;","89da89c8",{flagsDead:false});
exact("value += other;","03c113d3");
exact("value=value-other;","2bc11bd3");
exact("// @casm arith=rm\nvalue^=other;","31c831da");
exact("// @casm arith=rm wide-order=high-low\nvalue &= other;","21da21c8");
exact("value |= other;","0bc10bd3");
exact("value += 2;","05020083d200");
exact("// @casm imm-low=byte imm-high=word\nvalue += (uint32_t)-1;","83c0ff81d2ffff");
exact("value++;","05010083d200");
exact("--value;","2d010083da00");

// Execute only the independent encoded register-register arithmetic, and
// compare against the exact unsigned 32-bit C operations. No source opcode
// strings are consumed by this interpreter.
const operations=[
  ["value+=other;",(a:bigint,b:bigint)=>a+b],
  ["value-=other;",(a:bigint,b:bigint)=>a-b],
  ["value&=other;",(a:bigint,b:bigint)=>a&b],
  ["value|=other;",(a:bigint,b:bigint)=>a|b],
  ["value^=other;",(a:bigint,b:bigint)=>a^b],
] as const;
const samples=[0,1,0xffff,0x10000,0x10001,0x7fffffff,0x80000000,0xffffffff,0x10325476,0xfedcba98];
function execute(bytes:Uint8Array,a:number,b:number,initialCarry:number) {
  const r=[a&0xffff,b&0xffff,a>>>16,b>>>16,0xdead,0xabcd,0x4242,0xffff],before=r.slice();
  let carry=initialCarry;
  for(let pc=0;pc<bytes.length;pc+=2) {
    const opcode=bytes[pc],modrm=bytes[pc+1];
    assert.equal(modrm>>>6,3);assert.equal(opcode&3,3);
    const dest=(modrm>>3)&7,src=modrm&7;
    let result:number;
    switch(opcode>>3){
      case 0:result=r[dest]+r[src];carry=Number(result>65535);break;
      case 2:result=r[dest]+r[src]+carry;carry=Number(result>65535);break;
      case 5:result=r[dest]-r[src];carry=Number(result<0);break;
      case 3:result=r[dest]-r[src]-carry;carry=Number(result<0);break;
      case 1:result=r[dest]|r[src];carry=0;break;
      case 4:result=r[dest]&r[src];carry=0;break;
      case 6:result=r[dest]^r[src];carry=0;break;
      default:assert.fail("unexpected arithmetic instruction");
    }
    r[dest]=result&0xffff;
  }
  for(let n=0;n<8;++n)if(n!==0&&n!==2)assert.equal(r[n],before[n]);
  return r[2]*65536+r[0];
}
for(const [source,oracle] of operations) {
  const {frontend}=setup(),bytes=assemble(lower(frontend,source).join("\n")).bytes;
  for(const a of samples)for(const b of samples)for(const carry of [0,1])
    assert.equal(BigInt(execute(bytes,a,b,carry)),BigInt.asUintN(32,oracle(BigInt(a),BigInt(b))));
}

const rejects:readonly [string,RegExp,Partial<RegionWideRegistersOptions>?][]=[
  ["value>>=1;",/flags-contract=dead/,{flagsDead:false}],
  ["value+=other;",/flags-contract=dead/,{flagsDead:false}],
  ["value>>=32;",/literal integer count in 0\.\.31/],
  ["value>>=scratch;",/literal integer count in 0\.\.31/],
  ["value>>=(uint16_t)1;",/literal integer count in 0\.\.31/],
  ["value=-1;",/unsigned 32-bit literal/],
  ["value=4294967296;",/signed word literal out of range/],
  ["value=scratch;",/matching typed uint32 register binding/],
  ["value*=other;",/unsupported wide register arithmetic/],
  ["value+=other;",/read before assignment/,{bindings:[{...value,mode:"out"},other]}],
  ["value=other;",/read before assignment/,{bindings:[value,{...other,mode:"out"}]}],
  ["value=0;",/read-only/,{bindings:[{...value,mode:"in"},other]}],
  ["other >>= 1;",/read-only/],
  ["// @casm wide-order=high-low\nvalue+=other;",/unsupported wide register binding lowering hint/],
  ["// @casm imm-low=byte\nvalue+=128;",/cannot preserve the word value/],
  ["// @casm shift=rotate\nvalue>>=1;",/unsupported exact encoding/],
  ["scratch=(uint16_t)value;",/unsupported use of a wide register binding/],
  ["dos_ds_store16(42,value);",/unsupported use of a wide register binding/],
  ["uint32_t value=0;",/direct undeclared scalar assignment/],
];
for(const [source,message,changes] of rejects) {
  const {frontend}=setup(changes);
  assert.throws(()=>lower(frontend,source),message,source);
}
for(const bindings of [
  [{...value,highRegister:"ax"}],
  [value,{...other,lowRegister:"ax"}],
  [value,{...other,highRegister:"dx"}],
  [value,{...other,lowRegister:"si"}],
] as const) assert.throws(()=>setup({bindings}),/aliases another lane/);
assert.throws(()=>setup({scalarBindings:[{name:"lane",register:"al"}]}),/aliases another lane/);
assert.throws(()=>setup({scalarBindings:[{name:"value",register:"si"}]}),/conflicting wide register binding/);
assert.throws(()=>setup({shadowed:n=>n==="value"}),/conflicting wide register binding/);

// The same assigned Set is deliberately used by scalar flow and wide
// lowering: restoring an entry snapshot removes newly assigned outputs.
const {frontend,assigned}=setup({bindings:[{...value,mode:"out"},other]});
assert(!assigned.has("value")&&assigned.has("other"));
assert.throws(()=>frontend.finish(),/out binding 'value' must be assigned/);
lower(frontend,"value=other; value>>=1;");frontend.finish();assert(assigned.has("value"));
assigned.delete("value");
assert.throws(()=>frontend.finish(),/out binding 'value' must be assigned/);
assert.throws(()=>frontend.rejectConditionName("value",statements("value=0;")[0]),/conditions are not supported/);
assert.equal(frontend.lower(statements("scratch=1;")[0]),undefined);
console.log("wide register frontend: ordinary C exact shifts, transfers and arithmetic, independent carry execution, flow/type/alias rejection");
