import assert from "node:assert/strict";
import {assemble} from "../lib/assemble.ts";
import {planRegionWideShift,type RegionWideShiftInput,type RegionWideLane,type RegionWideShiftBinding}
  from "../lib/c-region-wide-shift.ts";

// Machine ModRM register order is independent of the planner's lane order.
const words:readonly RegionWideLane[]=["ax","cx","dx","bx","si","di"];
const code:Record<RegionWideLane,number>={ax:0,cx:1,dx:2,bx:3,si:6,di:7};
const samples=[0,1,2,0xff,0x100,0x7fff,0x8000,0xffff,0x10000,0x10001,0x12345678,
  0x7fffffff,0x80000000,0x80000001,0xfedcba98,0xfffffffe,0xffffffff];
function execute(bytes:Uint8Array,high:number,low:number,value:number,initialCarry:number) {
  const registers=[0x4827,0xad12,0x7fc3,0x2313,0xffc0,0x8100,0x2627,0xbb29];
  registers[high]=value>>>16;registers[low]=value&0xffff;
  const before=registers.slice();let carry=initialCarry;
  for(let pc=0;pc<bytes.length;pc+=2) {
    // Independent decoder: only one-bit D1 register operations are legal.
    assert.equal(bytes[pc],0xd1);
    const modrm=bytes[pc+1],group=(modrm>>3)&7,r=modrm&7;
    assert.equal(modrm>>6,3);
    assert(r===high||r===low);
    const word=registers[r],previousCarry=carry;
    switch(group) {
      case 2: carry=word>>>15;registers[r]=((word*2)&0xffff)|previousCarry;break;
      case 3: carry=word&1;registers[r]=(word>>>1)|(previousCarry<<15);break;
      case 4: carry=word>>>15;registers[r]=(word*2)&0xffff;break;
      case 5: carry=word&1;registers[r]=word>>>1;break;
      default: assert.fail("unexpected shift operation");
    }
  }
  for(let r=0;r<8;r++)if(r!==high&&r!==low)assert.equal(registers[r],before[r]);
  return registers[high]*65536+registers[low];
}
const binding:RegionWideShiftBinding={name:"value",type:"uint32",high:"dx",low:"ax",initialized:true,writable:true};
for(const high of words)for(const low of words)if(high!==low)
for(const direction of ["left","right"] as const)for(let count=0;count<32;count++){
  const plan=planRegionWideShift({binding:{...binding,high,low},direction,count,flagsDead:count!==0,
    liveRegisters:words.filter(r=>r!==high&&r!==low),encoding:"bit-pairs"});
  const assembled=assemble(plan.lines.join("\n"),"synthetic-region-wide-shift");
  assert.deepEqual(assembled.offsetErrors,[]);
  assert.deepEqual(assembled.spanMismatches,[]);
  const hi=code[high],lo=code[low];
  const step=direction==="left"?[0xd1,0xe0+lo,0xd1,0xd0+hi]:[0xd1,0xe8+hi,0xd1,0xd8+lo];
  const expected=Buffer.from(Array.from({length:count},()=>step).flat());
  assert.deepEqual(Buffer.from(assembled.bytes),expected);
  assert.equal(plan.resultLanes,high+":"+low);
  assert.deepEqual(plan.resultRegisters,[high,low]);
  assert.deepEqual(plan.readRegisters,[high,low]);
  assert.deepEqual(plan.clobbers,count===0?[]:[low,high,"flags"]);
  assert.equal(plan.flags,count===0?"preserved":"undefined-for-wide-comparison");
  assert.equal(plan.resultType,"uint32");
  assert.equal(plan.memoryRead,null);
  assert.equal(plan.memoryWrite,"none");
  assert.equal(plan.stackDelta,0);
  for(const value of samples)for(const initialCarry of [0,1]){
    const expectedValue=Number(BigInt.asUintN(32,direction==="left"?BigInt(value)<<BigInt(count):BigInt(value)>>BigInt(count)));
    const actual=execute(assembled.bytes,hi,lo,value,initialCarry);
    assert.equal(actual,expectedValue,`${high}:${low} ${direction} ${count} ${value}`);
    assert(actual>=plan.resultRange[0]&&actual<=plan.resultRange[1]);
  }
}
const valid:RegionWideShiftInput={binding,direction:"right",count:1,flagsDead:true,liveRegisters:[]};
assert.deepEqual(planRegionWideShift(valid).lines,planRegionWideShift({...valid,encoding:"bit-pairs"}).lines);
assert.deepEqual(planRegionWideShift({...valid,count:0,flagsDead:false}).lines,[]);
for(const bad of [
  {...binding,type:"int32"},{...binding,type:"uint16"},{...binding,initialized:false},
  {...binding,writable:false},{...binding,name:"a[0]"},
]) assert.throws(()=>planRegionWideShift({...valid,binding:bad as RegionWideShiftBinding}),/initialized writable uint32/);
for(const bad of [
  {...binding,high:"ax"},{...binding,low:"dl"},{...binding,high:"sp"},{...binding,low:"bp"},
]) assert.throws(()=>planRegionWideShift({...valid,binding:bad as RegionWideShiftBinding}),/two distinct supported word/);
for(const live of [["ax"],["dx"],["al"],["ah"],["dl"],["dh"]])
  assert.throws(()=>planRegionWideShift({...valid,liveRegisters:live}),/live register alias/);
assert.throws(()=>planRegionWideShift({...valid,liveRegisters:["eax"]}),/valid independent register/);
assert.throws(()=>planRegionWideShift({...valid,flagsDead:false}),/flags-contract=dead/);
for(const count of [-1,32,1.5,NaN,Infinity])
  assert.throws(()=>planRegionWideShift({...valid,count}),/literal integer count in 0\.\.31/);
assert.throws(()=>planRegionWideShift({...valid,direction:"arithmetic-right"} as never),/logical right/);
assert.throws(()=>planRegionWideShift({...valid,encoding:"rotate"} as never),/unsupported exact encoding/);
console.log("region wide shift: all 30 arbitrary pairs, 32 counts, both directions; exact bytes, unsigned arithmetic and alias/flags rejection");
