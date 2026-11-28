// Conservative direct-tail arithmetic-status flag observation. This is
// deliberately not a control-flow decoder: unknown instructions, tags,
// calls, indirect transfers and untracked branches cannot prove flags dead.
import type {ASTNode} from "./ast.ts";

export type RawFlagsUse="live"|"dead"|"unknown";
export interface RawFlagsConsumerOptions {
  /** A matching terminal return consumes no arithmetic status as part of
   * a declared ordinary C return ABI. No other ABI is inferred. */
  readonly terminalReturn?:Readonly<{kind:"near"|"far";stackBytes:number;flagsABI:"none"}>;
}

const CF=1,PF=2,AF=4,ZF=8,SF=16,OF=32,ALL=CF|PF|AF|ZF|SF|OF;
const logicDefined=CF|PF|ZF|SF|OF; // AF is undefined, not proved overwritten.
const lahfFlags=SF|ZF|AF|PF|CF;
const conditions:Readonly<Record<string,number>>=Object.freeze({
  o:OF,no:OF,b:CF,c:CF,nae:CF,ae:CF,nb:CF,nc:CF,
  e:ZF,z:ZF,ne:ZF,nz:ZF,be:CF|ZF,na:CF|ZF,a:CF|ZF,nbe:CF|ZF,
  s:SF,ns:SF,p:PF,pe:PF,np:PF,po:PF,
  l:SF|OF,nge:SF|OF,ge:SF|OF,nl:SF|OF,
  le:SF|OF|ZF,ng:SF|OF|ZF,g:SF|OF|ZF,nle:SF|OF|ZF,
});
function conditionalMask(op:string,prefix:string):number|undefined {
  const suffix=op.startsWith(prefix)?op.slice(prefix.length):"";
  return Object.hasOwn(conditions,suffix)?conditions[suffix]:undefined;
}
const instructionText=(text:string)=>text.replace(/;.*/,"").trim().toLowerCase().replace(/\s+/g," ");
const label=(line:string)=>/^\.?[a-z_]\w*:$/.test(line);
const registers=/^(?:[abcd][xlh]|[sd]i|[bs]p|[cdes]s|fs|gs|e(?:[abcd]x|[sd]i|[bs]p))$/;
const memory=/^(?:(?:byte|word|dword) )?(?:[cdesfg]s:)?\[[a-z0-9_:+\-\s*]+\]$/;
const literal=/^(?:(?:byte|word|dword) )?(?:-?(?:0x[0-9a-f]+|[0-9]+))$/;
const symbolic=/^(?:(?:byte|word|dword) )?[a-z_]\w*$/;
const operand=(value:string)=>registers.test(value)||memory.test(value)||literal.test(value)||symbolic.test(value);
const writable=(value:string)=>registers.test(value)||memory.test(value)||symbolic.test(value);
const unary=(ops:readonly string[])=>ops.length===1&&operand(ops[0]);
const binary=(ops:readonly string[])=>ops.length===2&&operand(ops[0])&&operand(ops[1]);
const binaryWrite=(ops:readonly string[])=>binary(ops)&&writable(ops[0]);
const noOperands=(ops:readonly string[])=>ops.length===0;
const branchOperand=(ops:readonly string[])=>ops.length===1&&ops[0].length>0;

function matchingReturn(op:string,ops:readonly string[],contract:RawFlagsConsumerOptions["terminalReturn"]):boolean {
  if(contract?.flagsABI!=="none"||!["near","far"].includes(contract.kind)||
     !Number.isSafeInteger(contract.stackBytes)||contract.stackBytes<0||contract.stackBytes>0xffff||
     op!==(contract.kind==="near"?"ret":"retf")||ops.length>1)return false;
  const amount=ops.length===0?0:/^(?:word )?(?:0x[0-9a-f]+|[0-9]+)$/.test(ops[0])?
    Number(ops[0].replace(/^word /,"")):NaN;
  return Number.isSafeInteger(amount)&&amount>=0&&amount<=0xffff&&amount===contract.stackBytes;
}

/** Classify whether arithmetic status at the end of a preceding C
 * fragment may be observed by its direct raw fallthrough tail.
 *
 * live: a recognized instruction reads at least one still-original status
 * bit before any proved overwrite (possibly on a conditional CPU path).
 * dead: all six original arithmetic status bits have definitely been
 * overwritten, or a matching declared no-flags-ABI return terminates the
 * path before any remaining original bit is read.
 * unknown: insufficient direct-tail evidence. Treat as live for choosing
 * a specialized lowering with no outgoing flag contract.
 *
 * Scan through comments, labels and recognized preserving instructions.
 * Track partial defined overwrites (INC/DEC, CLC/STC, logical operations,
 * SAHF); architecturally undefined flags are deliberately not counted as
 * overwritten. No proof crosses a branch except when its incoming status
 * was already proved dead, and no tags or opaque machine bytes are decoded.
 */
export function classifyRawFlagsConsumer(tail:readonly ASTNode[],
    options:RawFlagsConsumerOptions={}):RawFlagsUse {
  if(!Array.isArray(tail))return "unknown";
  let remaining=ALL;
  const read=(mask:number)=>!!(remaining&mask);
  const write=(mask:number)=>{remaining&=~mask;};
  for(const node of tail) {
    if(!node||node.kind!=="line")return "unknown";
    const line=instructionText(node.text);
    if(!line||label(line))continue;
    const match=/^([a-z][a-z0-9]*)(?:\.r)?(?: (.+))?$/.exec(line);
    if(!match)return "unknown";
    const op=match[1],ops=match[2]===undefined?[]:match[2].split(",").map(o=>o.trim());
    if(ops.some(o=>!o))return "unknown";

    const condition=conditionalMask(op,"j");
    if(condition!==undefined) {
      if(!branchOperand(ops))return "unknown";
      return read(condition)?"live":"unknown";
    }
    if(["loope","loopz","loopne","loopnz"].includes(op)) {
      if(!branchOperand(ops))return "unknown";
      return read(ZF)?"live":"unknown";
    }
    if(["jmp","call","loop","jcxz","jecxz","iret","iretd"].includes(op))
      return "unknown";
    if(op==="ret"||op==="retf")return matchingReturn(op,ops,options.terminalReturn)?"dead":"unknown";

    // These instructions consume original status without requiring the
    // classifier to model control flow, stack data, or a CPU exception.
    if(op==="adc"||op==="sbb") {
      if(!binaryWrite(ops))return "unknown";
      if(read(CF))return "live";
      write(ALL);
    } else if(op==="rcl"||op==="rcr") {
      if(!binaryWrite(ops))return "unknown";
      // A count can be zero or variable. If the operation executes, it
      // consumes carry; do not assert any replacement status afterward.
      if(read(CF))return "live";
    } else if(op==="cmc") {
      if(!noOperands(ops))return "unknown";
      if(read(CF))return "live";
      write(CF);
    } else if(op==="lahf") {
      if(!noOperands(ops))return "unknown";
      if(read(lahfFlags))return "live";
    } else if(op==="pushf"||op==="pushfd"||op==="into"||op==="int3") {
      if(!noOperands(ops))return "unknown";
      // INTO may push all remaining status on its exceptional path.
      if(read(ALL))return "live";
    } else if(op==="int") {
      if(!unary(ops))return "unknown";
      if(read(ALL))return "live";
    } else if(["daa","das","aaa","aas"].includes(op)) {
      if(!noOperands(ops))return "unknown";
      if(read(AF|CF))return "live";
      // These special instructions have additional undefined outputs.
      // Preserve any other unresolved bits conservatively.
    } else if(op==="salc") {
      if(!noOperands(ops))return "unknown";
      if(read(CF))return "live";
    } else if(conditionalMask(op,"set")!==undefined||conditionalMask(op,"cmov")!==undefined) {
      const set=conditionalMask(op,"set"),needed=set??conditionalMask(op,"cmov")!;
      if(set!==undefined?ops.length!==1||!writable(ops[0]):!binaryWrite(ops))return "unknown";
      if(read(needed))return "live";
    } else if(op==="add"||op==="sub"||op==="cmp") {
      if(!binaryWrite(ops))return "unknown";
      write(ALL);
    } else if(op==="neg") {
      if(ops.length!==1||!writable(ops[0]))return "unknown";
      write(ALL);
    } else if(op==="and"||op==="or"||op==="xor"||op==="test") {
      if(!binaryWrite(ops))return "unknown";
      write(logicDefined);
    } else if(op==="inc"||op==="dec") {
      if(ops.length!==1||!writable(ops[0]))return "unknown";
      write(ALL&~CF);
    } else if(op==="clc"||op==="stc") {
      if(!noOperands(ops))return "unknown";
      write(CF);
    } else if(op==="sahf") {
      if(!noOperands(ops))return "unknown";
      write(lahfFlags);
    } else if(op==="popf"||op==="popfd") {
      if(!noOperands(ops))return "unknown";
      write(ALL);
    } else if(["shl","sal","shr","sar","rol","ror"].includes(op)) {
      if(!binaryWrite(ops))return "unknown";
      // Variable/zero count may preserve flags; no overwrite proof.
    } else if(op==="mov"||op==="lea"||op==="xchg") {
      if(!binaryWrite(ops)||ops[0]==="cs"||
         op==="lea"&&(!registers.test(ops[0])||!memory.test(ops[1]))||
         op==="xchg"&&(!writable(ops[1])||ops[1]==="cs"))return "unknown";
    } else if(op==="push") {
      if(!unary(ops))return "unknown";
    } else if(op==="pop"||op==="not") {
      if(ops.length!==1||!writable(ops[0])||op==="pop"&&ops[0]==="cs")return "unknown";
    } else if(["nop","leave","cbw","cwd","cwde","cdq","cli","sti","cld","std"].includes(op)) {
      if(!noOperands(ops))return "unknown";
    } else return "unknown";
    if(remaining===0)return "dead";
  }
  return "unknown";
}
