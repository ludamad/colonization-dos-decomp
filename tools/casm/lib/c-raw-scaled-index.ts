// Must-proven register provenance at direct raw/C boundaries. The lattice
// describes equality to the *current* BP frame word, not merely a prior load.
// Unknown effects invalidate facts; an opaque C island never exports them.
import type { ASTNode } from "./ast.ts";
import { parseC } from "./c-parse.ts";

type WordRegister="ax"|"bx"|"cx"|"dx"|"si"|"di";
type IndexRegister="bx"|"si"|"di";
type Provenance={bpOffset:number;scale:1|2|4};
type State={frameLive:boolean;registers:Map<WordRegister,Provenance>};
export interface RawScaledIndexFact {readonly register:IndexRegister;readonly bpOffset:number;readonly scale:4;}

const words:readonly WordRegister[]=["ax","bx","cx","dx","si","di"];
const indexRegs:readonly IndexRegister[]=["bx","si","di"];
const code=(line:string):string=>line.replace(/;.*/,"").trim();
const localName=/^\.([A-Za-z_]\w*)$/;
const conditional=/^(?:ja|jae|jb|jbe|jc|je|jg|jge|jl|jle|jna|jnae|jnb|jnbe|jnc|jne|jng|jnge|jnl|jnle|jno|jnp|jns|jnz|jo|jp|jpe|jpo|js|jz|jcxz|loop|loope|loopne|loopz|loopnz)$/;
const ordinaryFramePreserving=new Set("mov xchg lea lds les add adc sub sbb and or xor inc dec neg not shl sal shr sar rol ror rcl rcr mul imul div idiv cbw cwd cmp test push pop pushf popf clc stc cmc cld std cli sti nop rep repe repne repz repnz movsb movsw lodsb lodsw stosb stosw cmpsb cmpsw scasb scasw in out xlat xlatb lahf sahf daa das aaa aas aam aad".split(" "));
const frameMutating=new Set(["enter","leave","lss"]);
const parentWord=(operand:string):WordRegister|undefined=>{
  const name=operand.trim().toLowerCase();
  if(words.includes(name as WordRegister))return name as WordRegister;
  return /^[abcd][lh]$/.test(name)?`${name[0]}x` as WordRegister:undefined;
};
const same=(a:Provenance|undefined,b:Provenance|undefined)=>!!a&&!!b&&a.bpOffset===b.bpOffset&&a.scale===b.scale;
function empty(frameLive:boolean):State{return {frameLive,registers:new Map()};}
function copy(state:State):State{return {frameLive:state.frameLive,registers:new Map(state.registers)};}
function sameState(a:State,b:State):boolean{return a.frameLive===b.frameLive&&a.registers.size===b.registers.size&&[...a.registers].every(([reg,fact])=>same(fact,b.registers.get(reg)));}
function meet(a:State,b:State):State {
  const frameLive=a.frameLive&&b.frameLive;
  return {frameLive,registers:frameLive?new Map([...a.registers].filter(([r,f])=>same(f,b.registers.get(r)))):new Map()};
}
function instruction(line:string):{op:string;operands:string[]}|undefined {
  const m=/^([A-Za-z]+)(?:\.r)?(?:\s+(.*))?$/.exec(line);
  if(!m)return undefined;
  return {op:m[1].toLowerCase(),operands:m[2]?.split(",").map(x=>x.trim())??[]};
}
function bpWord(operand:string):number|undefined {
  const m=/^word\s+\[\s*bp\s*([+-])\s*(0x[\da-f]+|\d+)\s*\]$/i.exec(operand);
  if(!m)return undefined;
  const offset=Number(m[2])*(m[1]==="-"?-1:1);
  return Number.isSafeInteger(offset)&&offset!==0&&offset>=-0x8000&&offset<=0x7fff?offset:undefined;
}

function applyRaw(line:string,input:State):State {
  const ins=instruction(line);
  if(!ins)return empty(false);
  const {op,operands}=ins,[dest,source]=operands.map(x=>x.toLowerCase());
  const result=copy(input);
  if(op==="jmp"||conditional.test(op)) {
    if(op.startsWith("loop"))result.registers.delete("cx");
    return result;
  }
  if(op==="cmp"||op==="test"||op==="nop")return result;
  if(op==="call"||frameMutating.has(op))return empty(false);
  if(!ordinaryFramePreserving.has(op))return empty(false);
  // A direct explicit BP/SS write breaks the frame identity. Push only
  // reads its operand; XCHG writes both. Other unsupported ordinary
  // instructions discard all value facts, but do not change BP/SS unless
  // the named destination actually denotes one of those registers.
  // The assembler also accepts redundant width qualifiers on register
  // operands, e.g. "pop word bp". Do not mistake those for memory.
  const frameWrite=(value:string|undefined)=>/^(?:(?:byte|word|dword)\s+)?(?:bp|ss)$/.test(value??"");
  if(op!=="push"&&frameWrite(dest)||op==="xchg"&&frameWrite(source))return empty(false);
  if(op==="mov"&&operands.length===2&&words.includes(dest as WordRegister)) {
    const reg=dest as WordRegister,offset=bpWord(source);
    if(offset!==undefined&&input.frameLive) {result.registers.set(reg,{bpOffset:offset,scale:1});return result;}
    if(words.includes(source as WordRegister)) {
      const prior=input.registers.get(source as WordRegister);
      if(prior)result.registers.set(reg,prior);else result.registers.delete(reg);
      return result;
    }
    // Immediate MOV cannot alter another register or frame storage.
    if(/^(?:0x[\da-f]+|-?\d+)$/.test(source)) {result.registers.delete(reg);return result;}
  }
  if((op==="shl"||op==="sal"||op==="add")&&operands.length===2&&words.includes(dest as WordRegister)) {
    const reg=dest as WordRegister,prior=input.registers.get(reg);
    const shift=op==="add"&&dest===source?1:op==="shl"||op==="sal"?Number(source):NaN;
    if(prior&&(shift===1||shift===2)) {
      const scale=prior.scale*2**shift;
      if(scale===2||scale===4)result.registers.set(reg,{bpOffset:prior.bpOffset,scale});
      else result.registers.delete(reg);
      return result;
    }
  }
  // Partial-register or unmodelled word writes cannot preserve the
  // associated provenance. For an unmodelled instruction, also discard
  // other facts (including any potentially aliased memory dependency).
  if(parentWord(dest??""))result.registers.delete(parentWord(dest)!);
  return empty(input.frameLive);
}

interface Node {bodyIndex:number;line?:string;tag?:Extract<ASTNode,{kind:"tag"}>;label?:string;address?:number;}
/** Analyze one function. An unsupported control-flow edge proves no
 * imported cache, rather than treating a raw hint as an assertion. */
export function analyzeRawScaledIndexFacts(body:readonly ASTNode[],framed:boolean,
  enumConstants:ReadonlyMap<string,number>=new Map()):ReadonlyMap<number,readonly RawScaledIndexFact[]> {
  if(!framed)return new Map();
  const nodes:Node[]=[],labels=new Map<string,number>(),addresses=new Map<number,number>();
  for(const [bodyIndex,node] of body.entries()) {
    if(node.kind==="tag") {
      // Known structured C and named calls are opaque, returning boundaries.
      // Unknown nested raw/control tags cannot contribute target evidence.
      if(node.name!=="c"&&node.name!=="call-named")return new Map();
      nodes.push({bodyIndex,tag:node});continue;
    }
    const line=code(node.text);if(!line)continue;
    const local=/^(\.[A-Za-z_]\w*):$/.exec(line);
    // Match the assembler's *validated* offset-comment grammar, rather
    // than treating informal comments as addresses.
    const offset=/;\s*(0x[\da-f]+)\s*(?:\[RELOC|$)/i.exec(node.text)?.[1];
    const address=offset===undefined?undefined:Number(offset);
    if(local) {
      if(labels.has(local[1]))return new Map();
      labels.set(local[1],nodes.length);
    } else if(!instruction(line)||/^(?:db|dw|dd|dq|dt|times|org|align|span|endspan|region|endregion)\b/i.test(line))return new Map();
    if(address!==undefined) {
      if(!Number.isSafeInteger(address)||addresses.has(address))return new Map();
      addresses.set(address,nodes.length);
    }
    nodes.push({bodyIndex,line,label:local?.[1],address});
  }
  const edges:Array<number[]>=[];
  const resolve=(operand:string):number|undefined=>{
    const target=operand.replace(/^(?:short|near)\s+/i,"").trim();
    if(localName.test(target))return labels.get(target);
    if(/^0x[\da-f]+$/i.test(target))return addresses.get(Number(target));
    return undefined;
  };
  for(let i=0;i<nodes.length;i++) {
    const n=nodes[i],next=i+1<nodes.length?[i+1]:[];
    if(n.tag) {
      const destinations=[...next];
      if(n.tag.name==="c") {
        // Parse goto statements rather than searching comments or guessing
        // targets. Internal C goto labels need no external edge.
        try {
          if(n.tag.children.some(child=>child.kind!=="line"))return new Map();
          const ast=parseC(n.tag.children.map(child=>(child as Extract<ASTNode,{kind:"line"}>).text).join("\n"),n.tag.lineNum,n.tag.sourceFile??"raw-cache",new Map(enumConstants));
          const visit=(value:unknown):void=>{
            if(!value||typeof value!=="object")return;
            const obj=value as {kind?:string;name?:string};
            if(obj.kind==="goto"&&obj.name) {const dest=labels.get("."+obj.name);if(dest!==undefined)destinations.push(dest);}
            for(const child of Object.values(value))visit(child);
          };
          visit(ast);
        } catch {return new Map();}
      }
      edges.push([...new Set(destinations)]);continue;
    }
    if(n.label){edges.push(next);continue;}
    const ins=instruction(n.line!)!;
    if(ins.op==="ret"||ins.op==="retf"||ins.op==="iret"){edges.push([]);continue;}
    if(ins.op==="jmp"||conditional.test(ins.op)) {
      if(ins.operands.length!==1)return new Map();
      const target=resolve(ins.operands[0]);
      // Unresolved indirect, numeric, or external branch targets could
      // re-enter any block. No proof is exported for this function.
      if(target===undefined)return new Map();
      edges.push(ins.op==="jmp"?[target]:[...new Set([...next,target])]);continue;
    }
    // A raw CALL lacks the caller/callee identity contract of <call-named>
    // and may target another instruction in this same function. Merely
    // clearing facts on the return edge would miss that possible entry.
    if(ins.op==="call")return new Map();
    if(ins.op.startsWith("j")||ins.op.startsWith("loop"))return new Map();
    edges.push(next);
  }
  if(!nodes.length)return new Map();
  const before=new Map<number,State>([[0,empty(true)]]),work=[0];
  for(let cursor=0;cursor<work.length;cursor++) {
    const i=work[cursor],input=before.get(i)!,node=nodes[i];
    const output=node.tag?empty(input.frameLive):node.label?input:applyRaw(node.line!,input);
    for(const target of edges[i]) {
      const old=before.get(target),joined=old?meet(old,output):copy(output);
      if(!old||!sameState(old,joined)){before.set(target,joined);work.push(target);}
    }
  }
  const facts=new Map<number,readonly RawScaledIndexFact[]>();
  for(const [i,node] of nodes.entries())if(node.tag?.name==="c") {
    const state=before.get(i);if(!state?.frameLive)continue;
    const proven:RawScaledIndexFact[]=[];
    for(const register of indexRegs) {
      const value=state.registers.get(register);
      if(value?.scale===4)proven.push({register,bpOffset:value.bpOffset,scale:4});
    }
    if(proven.length)facts.set(node.bodyIndex,proven);
  }
  return facts;
}
