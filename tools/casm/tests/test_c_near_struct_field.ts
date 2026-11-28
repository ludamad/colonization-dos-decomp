import assert from "node:assert/strict";
import {assemble} from "../lib/assemble.ts";
import {planNearStructField, planNearStructPointerField, type NearStructLayout, type NearPointerSource, type NearFieldOptions} from "../lib/c-near-struct-field.ts";

const layout:NearStructLayout={size:132,fields:new Map([
  ["tag",{offset:"0",fieldSize:1,type:"uint8"}],
  ["signed",{offset:"01",fieldSize:1,type:"int8"}],
  ["word",{offset:"03",fieldSize:2,type:"int16"}],
  ["wide",{offset:"7E",fieldSize:4,type:"uint32"}],
])};
const bx={kind:"register",register:"bx"} as const;
const si={kind:"register",register:"si"} as const;
const di={kind:"register",register:"di"} as const;
const fixtures:{field:string;source:NearPointerSource;mode:"read"|"write";options?:NearFieldOptions;hex:string;clobbers:string[]}[]=[
  // MOV AL,[BX]; MOV AL,[SI+1]; CBW; MOV AL,[DI]; SUB AH,AH.
  {field:"tag",source:bx,mode:"read",hex:"8A07",clobbers:["ax"]},
  {field:"signed",source:si,mode:"read",options:{promoteByte:true},hex:"8A440198",clobbers:["ax"]},
  {field:"tag",source:di,mode:"read",options:{promoteByte:true},hex:"8A052AE4",clobbers:["ax","flags"]},
  // MOV AX,[BX+3]; MOV [SI+3],AX; MOV [DI],AL.
  {field:"word",source:bx,mode:"read",hex:"8B4703",clobbers:["ax"]},
  {field:"word",source:si,mode:"write",hex:"894403",clobbers:[]},
  {field:"tag",source:di,mode:"write",hex:"8805",clobbers:[]},
  // Two words straddle the disp8/disp16 encoding boundary.
  {field:"wide",source:bx,mode:"read",hex:"8B477E8B978000",clobbers:["ax","dx"]},
  {field:"wide",source:bx,mode:"write",hex:"89477E89978000",clobbers:[]},
  {field:"wide",source:di,mode:"write",options:{displacement:"word"},hex:"89857E0089958000",clobbers:[]},
  // Reload BX from a direct DS pointer word, or DI from caller's SS:[BP+4].
  {field:"tag",source:{kind:"ds-slot",address:0x1234},mode:"read",hex:"8B1E34128A07",clobbers:["bx","ax"]},
  {field:"word",source:{kind:"stack-slot",displacement:4},mode:"read",options:{base:"di"},hex:"8B7E048B4503",clobbers:["di","ax"]},
  {field:"word",source:{kind:"stack-slot",displacement:-2},mode:"write",options:{stackSlotDisjoint:true},hex:"8B5EFE894703",clobbers:["bx"]},
  {field:"tag",source:{kind:"register",register:"cx"},mode:"write",hex:"8BD98807",clobbers:["bx"]},
  {field:"tag",source:{kind:"ds-slot",address:0x1234},mode:"write",options:{pointerRange:{min:0x2000,max:0x2100}},hex:"8B1E34128807",clobbers:["bx"]},
];
for(const f of fixtures){
  const p=planNearStructField(layout,f.field,f.source,f.mode,f.options);
  const result=assemble(p.lines.join("\n"),"synthetic-near-field");
  assert.equal(Buffer.from(result.bytes).toString("hex").toUpperCase(),f.hex, p.lines.join("\n"));
  assert.deepEqual(result.offsetErrors,[]);assert.deepEqual(result.spanMismatches,[]);
  assert.deepEqual(p.clobbers,f.clobbers);
  assert.deepEqual(p.transactions,p.width===32?[{mode:f.mode,offset:p.offset,width:16},{mode:f.mode,offset:p.offset+2,width:16}]:[{mode:f.mode,offset:p.offset,width:p.width}]);
  assert.equal(p.valueRegister,p.width===32?"dx:ax":p.width===8&&!f.options?.promoteByte?"al":"ax");
  assert(!p.preserves.some(r=>p.clobbers.includes(r)));
  assert.equal(p.preserves.length+p.clobbers.length,12);
}
assert.throws(()=>planNearStructField(layout,"wide",bx,"read",{displacement:"byte"}),/byte displacement/);
assert.throws(()=>planNearStructField(layout,"wide",bx,"read",{liveAcross:["dx"]}),/live register/);
assert.throws(()=>planNearStructField(layout,"tag",bx,"read",{promoteByte:true,liveAcross:["flags"]}),/live register/);
assert.throws(()=>planNearStructField(layout,"tag",{kind:"register",register:"ax"},"write"),/aliases/);
assert.throws(()=>planNearStructField(layout,"wide",{kind:"register",register:"dx"},"write"),/aliases/);
assert.throws(()=>planNearStructField(layout,"tag",{kind:"register",register:"cx"},"write",{liveAcross:["bx"]}),/live register/);
assert.throws(()=>planNearStructField(layout,"tag",{kind:"ds-slot",address:65535},"read"),/segment boundary/);
assert.throws(()=>planNearStructField(layout,"tag",{kind:"ds-slot",address:100},"write"),/alias/);
assert.throws(()=>planNearStructField(layout,"tag",{kind:"stack-slot",displacement:4},"write"),/alias/);
assert.throws(()=>planNearStructField(layout,"word",{kind:"ds-slot",address:100},"write",{pointerRange:{min:96,max:97}}),/alias/);
assert.throws(()=>planNearStructField(layout,"tag",bx,"read",{pointerRange:{min:65534,max:65534}}),/segment boundary/);
assert.throws(()=>planNearStructField(layout,"tag",bx,"write",{promoteByte:true}),/byte promotion/);
assert.throws(()=>planNearStructField(layout,"word",bx,"read",{promoteByte:true}),/byte promotion/);
for(const offset of ["-1","1oops","10000","0x", "7F\n"]) {
  assert.throws(()=>planNearStructField({size:132,fields:new Map([["bad",{offset,fieldSize:4,type:"uint32"}]])},"bad",bx,"read"),/offset/);
}
assert.throws(()=>planNearStructField({size:3,fields:new Map([["bad",{offset:"0",fieldSize:2,type:"uint32"}]])},"bad",bx,"read"),/size/);
assert.throws(()=>planNearStructField({size:8,fields:new Map([["bad",{offset:"0",fieldSize:4,type:"uint8[4]"}]])},"bad",bx,"read"),/scalar/);
assert.throws(()=>planNearStructField(layout,"missing",bx,"read"),/unknown/);
// Boundary is valid when the full object ends precisely at 0x10000.
assert.equal(planNearStructField(layout,"wide",bx,"read",{pointerRange:{min:65536-132,max:65536-132}}).offset,126);
const pointerLayout:NearStructLayout={size:132,fields:new Map([["pointer",{offset:"80",fieldSize:2,type:"uint8*"}]])};
for(const mode of ["read","write"] as const){
  const plan=planNearStructPointerField(pointerLayout,"pointer",bx,mode);
  assert.equal(plan.pointerType,"uint8*");
  assert.equal(Buffer.from(assemble(plan.lines.join("\n"),"pointer-field").bytes).toString("hex"),mode==="read"?"8b878000":"89878000");
  assert.equal(plan.valueRegister,"ax");
}
assert.throws(()=>planNearStructPointerField(layout,"wide",bx,"read"),/pointer type/);
assert.throws(()=>planNearStructPointerField(pointerLayout,"pointer",bx,"read",{promoteByte:true}),/cannot be byte-promoted/);
console.log(`near struct scalar fields: ${fixtures.length} exact byte fixtures, liveness, alias and bounds checks`);
