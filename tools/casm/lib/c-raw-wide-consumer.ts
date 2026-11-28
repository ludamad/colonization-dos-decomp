// Conservative syntax evidence for a direct raw consumer immediately
// following a C island. This is not arbitrary raw-assembly dataflow:
// unsupported instructions and scope-changing tags prove nothing.
import type { ASTNode } from "./ast.ts";

export type RawWideExportConsumer = "lane-read" | "return-epilogue";

export interface RawWideConsumerFrame {
  readonly returnType?: string;
  readonly returnKind: "near" | "far";
  readonly returnStackBytes: number;
  readonly framed: boolean;
  readonly savedRegs: readonly string[];
  readonly localBytes: number;
  readonly spilledArgCount: number;
}

const instructionText=(text:string):string=>text.replace(/;.*/,"").trim().toLowerCase().replace(/\s+/g," ");
const lane=(operand:string):boolean=>/^(ax|dx)$/.test(operand);
const readModifyWrite=new Set(["add","adc","sub","sbb","and","or","xor","shl","sal","shr","sar","rol","ror","rcl","rcr"]);

/** Direct explicit reads of a full exported word. A destination-only
 * write, inert self-move/exchange, or constant-result zero idiom does
 * not prove that the exported value has a consumer. */
export function readsRawWideLane(text:string):boolean {
  const line=instructionText(text);
  const match=/^([a-z]+)(?:\.r)?\s+(.+)$/.exec(line);
  if(!match) return false;
  const op=match[1], operands=match[2].split(",").map(s=>s.trim());
  if(operands.some(s=>!s))return false;
  if(operands.length===1) {
    return ["push","inc","dec","neg","not"].includes(op)&&lane(operands[0]);
  }
  if(operands.length!==2)return false;
  const [dest,source]=operands;
  // Only a whole register operand proves a read. Lane-like substrings in
  // memory names, immediates and labels do not count.
  if(op==="mov")return lane(source)&&dest!==source;
  if(op==="xchg")return dest!==source&&(lane(dest)||lane(source));
  if(op==="cmp")return dest!==source&&(lane(dest)||lane(source));
  if(op==="test")return lane(dest)||lane(source);
  if(readModifyWrite.has(op)) {
    if((op==="xor"||op==="sub")&&dest===source)return false;
    return lane(dest)||lane(source);
  }
  return false;
}

function matchingReturn(line:string, frame:RawWideConsumerFrame):boolean {
  const m=/^(ret|retf)(?: (?:word )?(0x[0-9a-f]+|[0-9]+))?$/.exec(line);
  if(!m||m[1]!== (frame.returnKind==="near"?"ret":"retf"))return false;
  const bytes=m[2]===undefined?0:Number(m[2]);
  return Number.isSafeInteger(bytes)&&bytes>=0&&bytes<=0xffff&&bytes===frame.returnStackBytes;
}

function verifiedReturnSuffix(nodes:readonly ASTNode[],frame:RawWideConsumerFrame):boolean {
  // A wide integer result is distinct from far pointers and struct pairs,
  // even though all happen to use the same physical return registers.
  if(frame.returnType!=="uint32"&&frame.returnType!=="int32")return false;
  if(nodes.some(node=>node.kind!=="line"))return false;
  const lines=nodes.map(node=>instructionText((node as Extract<ASTNode,{kind:"line"}>).text));
  let at=0;
  if(frame.savedRegs.some(reg=>reg!=="si"&&reg!=="di")||
      new Set(frame.savedRegs).size!==frame.savedRegs.length)return false;
  for(const reg of [...frame.savedRegs].reverse())if(lines[at++]!==`pop ${reg}`)return false;
  if(frame.framed) {
    if(lines[at]==="leave")at++;
    else if(/^mov(?:\.r)? sp,\s*bp$/.test(lines[at]??"")&&lines[at+1]==="pop bp")at+=2;
    else if(frame.localBytes===0&&frame.spilledArgCount===0&&lines[at]==="pop bp")at++;
    else return false;
  }
  if(!matchingReturn(lines[at++]??"",frame))return false;
  // No executable suffix follows the return; plain NOP padding is allowed.
  return lines.slice(at).every(line=>line==="nop");
}

export function classifyRawWideExportConsumer(suffix:readonly ASTNode[],frame:RawWideConsumerFrame):RawWideExportConsumer|undefined {
  const significant=suffix.filter(node=>node.kind==="tag"||!!instructionText(node.text));
  const first=significant[0];
  if(!first||first.kind!=="line")return undefined;
  if(readsRawWideLane(first.text))return "lane-read";
  return verifiedReturnSuffix(significant,frame)?"return-epilogue":undefined;
}
