/** Unsigned two-word code-region binding and its independently proved
 * initialization/liveness facts. High and low denote significance, not
 * x86 register number or memory order. */
export type RegionWideLane = "ax"|"bx"|"cx"|"dx"|"si"|"di";
export interface RegionWideShiftBinding {
  readonly name: string;
  readonly type: "uint32";
  readonly high: RegionWideLane;
  readonly low: RegionWideLane;
  readonly initialized: boolean;
  readonly writable: boolean;
}
export interface RegionWideShiftInput {
  readonly binding: RegionWideShiftBinding;
  readonly direction: "left"|"right";
  readonly count: number;
  readonly flagsDead: boolean;
  /** Independent live registers, excluding the pair's own binding.
   * Byte lanes overlap their parent word register. */
  readonly liveRegisters: readonly string[];
  /** Exact encoding of a repeated adjacent one-bit carry chain. */
  readonly encoding?: "bit-pairs";
}
const LANES:ReadonlySet<string>=new Set(["ax","bx","cx","dx","si","di"]);
const KNOWN_REGISTERS:ReadonlySet<string>=new Set([...LANES,"al","ah","bl","bh","cl","ch","dl","dh",
  "sp","bp","ip","cs","ds","es","ss"]);
const parent=(reg:string)=>/^[abcd][lh]$/.test(reg)?reg[0]+"x":reg;

/** A register-pair shift uses no scratch register, stack or memory. It
 * repeats a single-bit shift of the first lane and a carry rotate of the
 * other. An immediate shift of either lane by more than one would lose
 * the other crossing bits, so the count is expressed as a sequence of
 * adjacent pairs. This implements defined unsigned C shifts in 0..31
 * on both original 8086 and later x86 processors. For nonzero counts the
 * architectural flags are not a reliable full-width comparison result;
 * a dead-flags contract is required. */
export function planRegionWideShift(input:RegionWideShiftInput) {
  const {binding,direction,count,flagsDead,liveRegisters,encoding}=input;
  if(!binding||typeof binding.name!=="string"||!/^[A-Za-z_]\w*$/.test(binding.name)||
     binding.type!=="uint32"||binding.initialized!==true||binding.writable!==true)
    throw new Error("wide region shift requires an initialized writable uint32 binding");
  const {high,low}=binding;
  if(!LANES.has(high)||!LANES.has(low)||high===low)
    throw new Error("wide region shift requires two distinct supported word register lanes");
  if(!Array.isArray(liveRegisters)||!liveRegisters.every(r=>KNOWN_REGISTERS.has(r)))
    throw new Error("wide region shift requires explicit valid independent register liveness facts");
  if(liveRegisters.some(reg=>parent(reg)===high||parent(reg)===low))
    throw new Error("wide region shift conflicts with an independent live register alias");
  if(direction!=="left"&&direction!=="right")
    throw new Error("wide region shift requires left or logical right operation");
  if(!Number.isInteger(count)||count<0||count>31)
    throw new Error("wide region shift requires a literal integer count in 0..31");
  if(encoding!==undefined&&encoding!=="bit-pairs")
    throw new Error("wide region shift unsupported exact encoding");
  if(typeof flagsDead!=="boolean"||(count!==0&&!flagsDead))
    throw new Error("wide region shift requires flags-contract=dead for nonzero counts");

  const lines:string[]=[];
  for(let n=0;n<count;n++) {
    if(direction==="left")lines.push(`    shl ${low}, 1`,`    rcl ${high}, 1`);
    else lines.push(`    shr ${high}, 1`,`    rcr ${low}, 1`);
  }
  const max=direction==="right"?Math.floor(0xffffffff/2**count):0xffffffff-(2**count-1);
  return Object.freeze({
    lines:Object.freeze(lines),resultType:"uint32" as const,
    resultLanes:`${high}:${low}` as const,resultRegisters:Object.freeze([high,low] as const),
    readRegisters:Object.freeze([high,low] as const),
    clobbers:count===0?Object.freeze([] as const):Object.freeze([low,high,"flags"] as const),
    resultRange:Object.freeze([0,max] as const),
    stackDelta:0 as const,memoryRead:null,memoryWrite:"none" as const,
    flags:count===0?"preserved" as const:"undefined-for-wide-comparison" as const,
  });
}
