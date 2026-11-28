import type { Stmt as RegionStmt, Hints } from "../c-ast.ts";
import { parseC } from "../c-parse.ts";
import { assemble } from "../assemble.ts";
import { callLayout, type CallLayout } from "../call-layout.ts";
import type { Reg16, SegReg } from "../segmented-ir.ts";
import { failV2 } from "./diagnostics.ts";
import { parseV2Function } from "./frontend.ts";
import { formatMirInst } from "./emit.ts";
import { typeWidthBytes, isSignedType, INT16_TYPE, UINT8_TYPE, UINT16_TYPE, INT32_TYPE, UINT32_TYPE,
  type AstExpr, type AstStmt, type GeneralReg, type MirBlock,
  type MirInst, type MirMemOperand, type MirOperand, type MirOpcode, type ConditionCode, type V2GlobalDecl,
  type V2ArrayDecl, type V2StructDecl, type V2Type, type CmpOp, makePtrType } from "./ir.ts";
import { isReg16, lanesOfReg, REG16_LOW8, cmpOpToCc, invertCc, type RegLane, describeMirInst } from "./x86_table.ts";
import { verifyFragmentMir } from "./fragment_verify.ts";

/** Internal stack-role proof attached to emitted instructions. */
export type FragmentStackRole = "argument" | "staging" | "call" | "cleanup" | `save:${Reg16}` | `spill:${Reg16}`;
export type FragmentStackInst = MirInst & { readonly fragmentStackRole?: FragmentStackRole; readonly fragmentStackOwner?: number; readonly fragmentPreserves?: readonly Reg16[] };

export interface FragmentCall {
  name: string;
  target: Extract<MirOperand, {kind: "label" | "far" | "mem" | "reg16"}>;
  farIndirect?: boolean;
  layout: CallLayout;
  returnBytes: 0 | 1 | 2 | 4;
  sameSegmentFar?: boolean;
  paramTypes?: readonly V2Type[];
  returnType?: V2Type;
  /** Address-known C89 declaration without a prototype. */
  unprototyped?: boolean;
  farTarget?: Extract<MirOperand, {kind: "far"}>;
}
export interface FragmentReturn {
  framed: boolean;
  savedRegs: readonly Reg16[];
  kind: "ret" | "retf";
  stackBytes: number;
  returnBytes?: 0 | 1 | 2 | 4;
  frameExit?: "leave" | "reset-sp-pop-bp";
  localBytes?: number;
  spilledArgBytes?: number;
}
type Mode = "in" | "out" | "inout";
export interface FragmentContract {
  mode: "code-region" | "func-fragment";
  name: string;
  regBindings: readonly { name: string; width: 1 | 2; signed?: boolean; reg: GeneralReg; mode: Mode; type?: V2Type }[];
  wideBindings?: readonly { name: string; loReg: Reg16; hiReg: Reg16; signed?: boolean; mode: Mode }[];
  frameBindings?: readonly { name: string; bpOffset: number; width: 1 | 2 | 4; signed?: boolean; mode: Mode; type?: V2Type }[];
  /** Named far pointer whose two existing bindings are physically split. */
  splitFarPointers?: readonly { name:string; offsetBinding:string; segmentBinding:string; type:V2Type }[];
  frameArrays?: readonly (Omit<V2ArrayDecl, "address"> & { bpOffset: number; count: number })[];
  calls?: readonly FragmentCall[];
  allowReturn?: boolean;
  returnContract?: FragmentReturn;
  globals?: readonly V2GlobalDecl[];
  arrays?: readonly V2ArrayDecl[];
  structs?: readonly V2StructDecl[];
  enums?: ReadonlyMap<string, number>;
  scratchRegs?: readonly Reg16[];
  flagsContract: "preserve" | "dead";
  dfContract: "preserve" | "clear" | "establish-clear";
  /** Named DS storage requires stable DS; unknown permits explicit DS transfers. */
  dsContract?: "direct" | "unknown";
  /** Expected architectural SP change in bytes (push = -2). */
  stackDelta?: number;
  memoryContract?: "unspecified" | "ordinary";
  externalLabels?: readonly string[];
  allowExternalShortJumps?: boolean;
  allowFallthrough?: boolean;
  defaultRegDir?: "rm" | "r";
  /** Raw predecessor analysis proves a scratch register's incoming frame value. */
  rawFrameCache?: {name: string; reg: "bx"|"si"|"di"; scale: number};
  /** Compiler-owned scaled-index spill slots, undefined on fragment entry. */
  indexSpillSlots?: readonly {name: string; bpOffset: number}[];
  /** Typed segmented idioms may change DS and access caller-owned storage outside BP.
   * Supplied only after structural/domain validation by the bridge. */
  segmentedDomain?: {
    ds: "restore" | "replace";
    ssReadOffset?: number;
    ssWriteBase?: "bx";
  };
  /** Prefer compact two-word zero tests in module-relative payloads. */
  compactWideZero?: boolean;
  /** Automatic reuse is enabled for module payloads; explicit hints are independent. */
  reuseFarBase?: boolean;
  /** Typed BP pointer slots whose address has not escaped before or in this island. */
  privateFarPointerSlots?: ReadonlySet<string>;
  /** Raw-owned register bindings, distinct from function-wide C locals. */
  rawRegisterImports?: readonly string[];
  /** Proven raw-lane obligations, independent of writable storage bindings. */
  rawLiveOut?: { fallthrough: readonly RegLane[]; edges?: ReadonlyMap<string, readonly RegLane[]> };
  /** Mixed raw continuation observes the declared ABI result in its physical lanes. */
  rawResultExports?: boolean;
  /** Explicitly imported raw entry lanes, separate from storage and exits. */
  rawEntryInputs?: readonly RegLane[];
  /** All source-level symbols, including those not exposed as DS storage. */
  shadowedNames?: ReadonlySet<string>;
}

export interface V2FragmentResult {
  backend: "v2-fragment";
  mir: readonly MirBlock[];
  asm: string;
  bytes: Uint8Array;
  /** External relative branch/call fields must be linked before execution. */
  relocations: readonly { label: string; offset: number; relativeTo: number; width: 1 | 2 }[];
}

function reject(message: string): never {
  return failV2({ pass: "select", code: "SELECT_FRAGMENT", message });
}
const pendingDsPair = Symbol("scoped far pointer slot");
type PendingDsMemory = MirMemOperand & { [pendingDsPair]?: MirMemOperand };
type Place = { op: MirOperand; width: 1 | 2; signed: boolean; volatile?: boolean };
const reg = (r: GeneralReg): MirOperand => isReg16(r) ? { kind: "reg16", reg: r } : { kind: "reg8", reg: r };
const sreg = (r: SegReg): MirOperand => ({ kind: "sreg", reg: r });
const imm = (value: number): MirOperand => ({ kind: "imm", value });
const label = (name: string): MirOperand => ({ kind: "label", label: name });
const REG16_HIGH8: Readonly<Partial<Record<Reg16, GeneralReg>>> = { ax: "ah", bx: "bh", cx: "ch", dx: "dh" };
const alu: Readonly<Record<string, MirOpcode>> = { "+": "add", "-": "sub", "&": "and", "|": "or", "^": "xor", "<<": "shl", ">>": "shr" };
const comparisons = new Set(["==", "!=", "<", "<=", ">", ">="]);
const used = (o: MirOperand): readonly RegLane[] => o.kind === "reg16" || o.kind === "reg8" || o.kind === "sreg" ? lanesOfReg(o.reg)
  : o.kind === "mem" ? [...(o.base ? lanesOfReg(o.base) : []), ...(o.index ? lanesOfReg(o.index) : [])] : [];
const overlap = (a: MirOperand, b: MirOperand) => used(a).some(l => used(b).includes(l));
const same = (a: MirOperand, b: MirOperand) => JSON.stringify(a) === JSON.stringify(b);

function exprUsesVar(e: AstExpr, target: string): boolean {
  switch (e.kind) {
    case "var": return e.name === target;
    case "unary": return exprUsesVar(e.operand, target);
    case "binary": return exprUsesVar(e.left, target) || exprUsesVar(e.right, target);
    case "ternary": return exprUsesVar(e.condition, target) || exprUsesVar(e.thenExpr, target) || exprUsesVar(e.elseExpr, target);
    case "cast": return exprUsesVar(e.operand, target);
    case "deref": return exprUsesVar(e.pointer, target);
    case "post-deref": return e.pointerName === target;
    case "addr-of": return exprUsesVar(e.target, target);
    case "index": return exprUsesVar(e.base, target) || exprUsesVar(e.index, target);
    case "member": return exprUsesVar(e.base, target);
    case "call": return e.callee === target || !!e.target && exprUsesVar(e.target,target) || e.args.some(a => exprUsesVar(a, target));
    case "assign-expr": case "compound-expr": return exprUsesVar(e.target, target) || exprUsesVar(e.value, target);
    case "update-expr": return exprUsesVar(e.target, target);
    default: return false;
  }
}
/** Backward may-liveness over the fragment's source CFG. Physical lanes are
 * obtained from the typed binding, rather than from identifier spelling.
 * Calls have their own node after argument evaluation; assignment definitions
 * occur after the RHS. Unknown edges use the conservative supplied default. */
export function fragmentLiveness<L extends string>(body: readonly AstStmt[], bindings: ReadonlyMap<string, readonly L[]>,
    fallthrough: readonly L[], external: (name:string)=>readonly L[]) {
  type Flow = {use: Set<L>; def: Set<L>; next: number[]};
  const nodes: Flow[] = [], calls = new Map<number,number>(), labels = new Map<string,number>(), statementEntries=new Map<number,number>();
  const add = (next:number[], use:Iterable<L>=[], def:Iterable<L>=[]) => {
    const id=nodes.length; nodes.push({next,use:new Set(use),def:new Set(def)}); return id;
  };
  const reads = (e:AstExpr) => [...bindings].flatMap(([name,lanes])=>exprUsesVar(e,name)?lanes:[]);
  const defs = (e:AstExpr) => e.kind === "var" ? bindings.get(e.name)??[] : [];
  const leaf = (e:AstExpr,next:number) => add([next],reads(e));
  function expression(e:AstExpr,next:number):number {
    switch(e.kind) {
      case "call": {
        const n=add([next],e.target?reads(e.target):bindings.get(e.callee)??[]); calls.set(e.id,n);
        // The streaming argument path evaluates RTL. Register-only simple
        // arguments have no nested calls and may be scheduled in parallel.
        let entry=n; for (const arg of e.args) entry=expression(arg,entry); return entry;
      }
      case "binary": {
        const right=expression(e.right,next);
        if(e.op==="&&"||e.op==="||") return expression(e.left,add([right,next]));
        return expression(e.left,right);
      }
      case "ternary": return expression(e.condition,add([expression(e.thenExpr,next),expression(e.elseExpr,next)]));
      case "cast": {
        if(typeWidthBytes(e.targetType)===1&&e.operand.kind==="var") {
          const lanes=bindings.get(e.operand.name);
          if(lanes) return add([next],lanes.slice(0,1));
        }
        return expression(e.operand,next);
      }
      case "unary": return expression(e.operand,next);
      case "assign-expr": {
        const done=add([next],e.target.kind==="var"?[]:reads(e.target),defs(e.target));
        return expression(e.value,done);
      }
      case "compound-expr": return expression(e.value,add([next],reads(e.target),defs(e.target)));
      case "update-expr": return add([next],reads(e.target),defs(e.target));
      case "deref": return expression(e.pointer,next);
      case "index": return expression(e.base,expression(e.index,next));
      case "member": return expression(e.base,next);
      case "addr-of": return leaf(e,next);
      default: return leaf(e,next);
    }
  }
  function collect(stmts:readonly AstStmt[]):void { for(const s of stmts) {
    if(s.kind==="label") labels.set(s.name,add([]));
    else if(s.kind==="if") {collect(s.thenBody);collect(s.elseBody??[]);}
    else if(s.kind==="block"||s.kind==="while"||s.kind==="do-while"||s.kind==="for") collect(s.body);
    else if(s.kind==="switch") for(const c of s.cases)collect(c.body);
  }}
  collect(body);
  const terminal=add([]), fall=add([],fallthrough);
  function list(stmts:readonly AstStmt[],next:number,br=next,cont=next):number {
    for(let i=stmts.length-1;i>=0;i--){next=statement(stmts[i],next,br,cont);statementEntries.set(stmts[i].id,next);}return next;
  }
  function statement(s:AstStmt,next:number,br:number,cont:number):number {
    switch(s.kind) {
      case "block":return list(s.body,next,br,cont);
      case "label": {const n=labels.get(s.name)!;nodes[n].next=[next];return n;}
      case "goto":return labels.get(s.target)??add([],external(s.target));
      case "return":return s.value?expression(s.value,terminal):terminal;
      case "break":return br;
      case "continue":return cont;
      case "expr-stmt":return expression(s.expr,next);
      case "decl":return s.init?expression(s.init,add([next],[],bindings.get(s.name)??[])):next;
      case "assign":return expression(s.value,add([next],s.target.kind==="var"?[]:reads(s.target),defs(s.target)));
      case "compound":return expression(s.value,add([next],reads(s.target),defs(s.target)));
      case "update":return add([next],reads(s.target),defs(s.target));
      case "if":return expression(s.condition,add([list(s.thenBody,next,br,cont),list(s.elseBody??[],next,br,cont)]));
      case "while":case "do-while": {
        const test=add([]), b=list(s.body,test,next,test), cond=expression(s.condition,add([b,next]));
        nodes[test].next=[cond];return s.kind==="while"?test:b;
      }
      case "for": {
        const test=add([]),step=s.step?statement(s.step,test,next,test):test;
        const b=list(s.body,step,next,step), cond=s.condition?expression(s.condition,add([b,next])):b;
        nodes[test].next=[cond];return s.init?statement(s.init,test,br,cont):test;
      }
      case "switch": {
        let tail=next;const targets=[next];for(const c of [...s.cases].reverse()){tail=list(c.body,tail,next,cont);targets.push(tail);}
        return expression(s.value,add(targets));
      }
    }
  }
  const entry=list(body,fall), live=nodes.map(()=>new Set<L>());
  let changed=true;while(changed){changed=false;for(let i=nodes.length-1;i>=0;i--){const n=nodes[i];
    const set=new Set(n.use); for(const t of n.next)for(const k of live[t])if(!n.def.has(k))set.add(k);
    if(set.size!==live[i].size||[...set].some(k=>!live[i].has(k))){live[i]=set;changed=true;}
  }}
  return {entry:live[entry], statements:new Map([...statementEntries].map(([id,n])=>[id,live[n]])), calls:new Map([...calls].map(([id,n])=>[id,new Set(nodes[n].next.flatMap(t=>[...live[t]]))]))};
}

function stmtsUseVar(stmts: readonly AstStmt[], target: string): boolean {
  for (const s of stmts) {
    switch (s.kind) {
      case "block": if (stmtsUseVar(s.body, target)) return true; break;
      case "decl": if (s.init && exprUsesVar(s.init, target)) return true; if (s.name === target) return false; break;
      case "assign": case "compound": if (exprUsesVar(s.target, target) || exprUsesVar(s.value, target)) return true; break;
      case "update": if (exprUsesVar(s.target, target)) return true; break;
      case "expr-stmt": if (exprUsesVar(s.expr, target)) return true; break;
      case "return": if (s.value && exprUsesVar(s.value, target)) return true; break;
      case "if": if (exprUsesVar(s.condition, target) || stmtsUseVar(s.thenBody, target) || (s.elseBody && stmtsUseVar(s.elseBody, target))) return true; break;
      case "while": case "do-while": if (exprUsesVar(s.condition, target) || stmtsUseVar(s.body, target)) return true; break;
      case "for": if ((s.condition && exprUsesVar(s.condition, target)) || stmtsUseVar(s.body, target)) return true; break;
      case "switch": if (exprUsesVar(s.value, target) || s.cases.some(c => stmtsUseVar(c.body, target))) return true; break;
    }
  }
  return false;
}
function exprKey(e: AstExpr): string | undefined {
  if (e.kind === "var") return "v:" + e.name;
  if (e.kind === "int-lit") return "i:" + e.value;
  if (e.kind === "member") { const b = exprKey(e.base); return b ? `${b}.${e.field}` : undefined; }
  if (e.kind === "index") { const b = exprKey(e.base), ix = exprKey(e.index); return b && ix ? `${b}[${ix}]` : undefined; }
  if (e.kind === "cast") return exprKey(e.operand);
  return undefined;
}

export function compileV2Fragment(source: string, contract: FragmentContract, regionStatements?: readonly RegionStmt[]): V2FragmentResult {
  const functionMode = contract.mode === "func-fragment";
  // The C frontend accepts identifiers, whereas CASM raw local labels start with a dot.
  const gotoAliases = new Map<string, string>();
  const parseSource = functionMode ? source.replace(/\bgoto\s+(\.[A-Za-z_]\w*)\s*;/g, (_m, target: string) => {
    const alias = "__casm_external_" + gotoAliases.size;
    gotoAliases.set(alias, target); return "goto " + alias + ";";
  }) : source;
  // Fragment hints are the legacy encoding vocabulary, not whole-function
  // frontend hints. Preserve token positions while masking comments, then
  // associate each hint with the next token's AST span.
  const fragmentHints = new Map<number, Hints>();
  const wrapped = "void fragment(void) {\n" + parseSource + "\n}";
  const annotation: {end: number; hints: Hints}[] = [];
  const masked = functionMode ? wrapped.replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\*[\s\S]*?\*\/|\/\/[^\r\n]*/g, (comment, offset: number) => {
    if (!comment.startsWith("/")) return comment;
    const payload = /^\/\/\s*@casm\b(.*)$|^\/\*\s*@casm\b([\s\S]*?)\*\/$/.exec(comment);
    if (payload) {
      const h: Hints = {};
      for (const token of (payload[1] ?? payload[2]).trim().split(/\s+/)) {
        const pair = /^([\w-]+)=([^\s=]+)$/.exec(token);
        if (!pair || pair[1] in h) reject("invalid fragment encoding hint " + token);
        h[pair[1]] = pair[2];
      }
      annotation.push({end: offset + comment.length, hints: h});
    }
    return comment.replace(/[^\r\n]/g, " ");
  }) : wrapped;
  for (const a of annotation) {
    const next = a.end + (masked.slice(a.end).match(/^\s*/)?.[0].length ?? 0);
    fragmentHints.set(next, {...fragmentHints.get(next), ...a.hints});
  }
  const lineOffsets = [0];
  for (let i = 0; i < masked.length; i++) if (masked[i] === "\n") lineOffsets.push(i + 1);
  const hintsAt = (node: AstStmt | AstExpr): Hints => {
    const offset=lineOffsets[node.span.line-1]+node.span.column-1;
    const direct=fragmentHints.get(offset);if(direct)return direct;
    if(node.kind==="call"&&masked[offset]==="(") {
      const leading=/^[\s(]*/.exec(masked.slice(offset))![0].length;
      const nested=fragmentHints.get(offset+leading);
      // Parenthesized shared-tail requests are newly supported. Preserve
      // the legacy attachment of unrelated encoding forms.
      return nested&&(nested.form==="shared-call"||nested.form==="share-tail"||nested.order==="rtl")?nested:{};
    }
    return {};
  };
  const { func } = parseV2Function(masked, contract.name);
  // Existing region source uses line-comment hints and checked C89 constants.
  // Associate them with v2 AST nodes by structural statement order, not text
  // matching or a line-number heuristic (multiple statements may share a line).
  const metadata = new Map<number, RegionStmt>();
  const region = regionStatements !== undefined;
  const legacy = regionStatements ?? (!functionMode && /^\s*\/\/\s*@casm\b/m.test(source) ? parseC(source, 1, contract.name, contract.enums ?? new Map()) : undefined);
  const unwrapBody = (b: readonly AstStmt[]): readonly AstStmt[] =>
    b.length === 1 && b[0].kind === "block" ? b[0].body : b;
  function associate(body: readonly AstStmt[], old: readonly RegionStmt[]): void {
    if (body.length !== old.length) reject("region statement metadata does not match v2 AST");
    body.forEach((s, j) => {
      const r = old[j];
      const kind = r.kind === "inc" ? "update" : r.kind === "call" ? "expr-stmt" : r.kind === "do" ? "do-while" : r.kind === "noop" ? "block" : r.kind;
      if (s.kind !== kind) reject(s.kind === "decl" ? "binding assignment must be direct, undeclared scalar; only direct typed scalar assignments are supported" : "region statement metadata kind mismatch");
      metadata.set(s.id, r);
      if (s.kind === "if" && r.kind === "if") { associate(unwrapBody(s.thenBody), r.body); associate(unwrapBody(s.elseBody ?? []), r.alternative ?? []); }
      else if ((s.kind === "while" || s.kind === "do-while" || s.kind === "block") &&
               (r.kind === "while" || r.kind === "do" || r.kind === "block")) associate(s.kind === "block" ? s.body : unwrapBody(s.body), r.body);
    });
  }
  if (legacy) associate(func.body, legacy);
  const rawNames = new Map(contract.regBindings.filter(b=>contract.rawRegisterImports?.includes(b.name)).map(b=>[b.name,lanesOfReg(b.reg)]));
  const allRaw = [...rawNames.values()].flat();
  const rawInternalFlow = fragmentLiveness(func.body,rawNames,[],()=>[]);
  const bindingFlow = fragmentLiveness(func.body,new Map(contract.regBindings.map(b=>[b.name,lanesOfReg(b.reg)])),[],()=>[]);
  const lexicalNames=new Map<string,readonly string[]>();
  function collectLexical(node:unknown):void {
    if(!node||typeof node!=="object")return;
    if(Array.isArray(node)){node.forEach(collectLexical);return;}
    const n=node as Record<string,unknown>;
    if(n.kind==="decl"&&typeof n.name==="string")lexicalNames.set(n.name,[n.name]);
    for(const child of Object.values(n))collectLexical(child);
  }
  collectLexical(func.body);
  const lexicalFlow=fragmentLiveness(func.body,lexicalNames,[],()=>[]);
  const rawFlow = fragmentLiveness(func.body,rawNames,contract.rawLiveOut?.fallthrough??allRaw,
    name=>contract.rawLiveOut?.edges?.get(name)??contract.rawLiveOut?.edges?.get("."+name)??allRaw);
  const blocks: { label: string; insts: MirInst[] }[] = [];
  const places = new Map<string, Place>(), wide = new Map((contract.wideBindings ?? []).map(w => [w.name, w]));
  type WidePlace = { lo: MirOperand; hi: MirOperand; signed: boolean; isFarPtr: boolean; type: V2Type };
  const widePlaces = new Map<string, WidePlace>();
  const irqFlagsLocals = new Set<string>();
  const arrays = new Map((contract.arrays ?? []).map(a => [a.name, a]));
  const external = new Set(contract.externalLabels ?? []);
  const internalLabels = new Map<string, string>();
  function collectLabels(stmts: readonly AstStmt[]): void {
    for (const s of stmts) {
      if (s.kind === "label") {
        if (internalLabels.has(s.name)) reject("duplicate fragment label " + s.name);
        internalLabels.set(s.name, "__fragment_c_label_" + s.name);
      } else if (s.kind === "block" || s.kind === "while" || s.kind === "do-while" || s.kind === "for") collectLabels(s.body);
      else if (s.kind === "if") { collectLabels(s.thenBody); collectLabels(s.elseBody ?? []); }
    }
  }
  if (functionMode) collectLabels(func.body);
  const calls = new Map((contract.calls ?? []).map(c => [c.name, c]));
  const resolvedCalls = [...calls.values()];
  const frameArrays = new Map((contract.frameArrays ?? []).map(a => [a.name, a]));
  const types = new Map<string, V2Type>();
  const structs = new Map((contract.structs ?? []).map(s => [s.name, s]));
  const reserved = new Set<RegLane>(["sp", "bp"]);
  const held = new Set<RegLane>();
  const protectRegs = new Set<RegLane>();
  const lexicalLocalOwners = new Map<Reg16, { name: string; depth: number }>();
  type Spill = { reg: Reg16; prevReserved: RegLane[]; prevHeld: RegLane[] };
  const spills: Spill[] = [];
  const writableWordRegs: Reg16[] = functionMode ? [
    ...(contract.scratchRegs ?? []),
    ...contract.regBindings.filter(b => b.mode !== "in" && b.width === 2 && isReg16(b.reg) && b.reg !== "bp" && b.reg !== "sp").map(b => b.reg as Reg16),
  ].filter((r, i, a) => a.indexOf(r) === i) : [];
  type CachedReg = { reg: GeneralReg; width: 1 | 2; memKey?: string; zero?: boolean };
  const regCache = new Map<GeneralReg, CachedReg>();
  let indexCache: { reg: "bx" | "si" | "di"; exprKey: string; scale: number; kind: "reg" | "bp" | "mem"; memDisp?: number; dependencies?: readonly RegLane[]; reusable?: boolean; source?: MirOperand } | undefined;
  let baseCache: { reg: "bx" | "si" | "di"; ptrKey: string; kind: "reg" | "bp" | "mem"; memDisp?: number } | undefined;
  let farCache: {name:string; base:"bx"|"si"|"di"; lo:MirOperand; hi:MirOperand} | undefined;
  let farBaseHint: "bx"|"si"|"di"|undefined;
  let decCmpCache: { reg: "ax"; varName: string; delta: number } | undefined;
  let currentRemaining: readonly (readonly AstStmt[])[] = [];
  let currentAssignTargetReg: Reg16 | undefined;
  let currentStatement: AstStmt | undefined;
  let priorStatement: AstStmt | undefined;
  const breakTargets: string[] = [];
  const continueTargets: string[] = [];
  function clearCaches(): void { regCache.clear(); indexCache = undefined; baseCache = undefined; farCache = undefined; decCmpCache = undefined; }
  const sharedCalls = new Map<MirInst,string>();
  const sharedCallNodes = new Set<number>();
  const explicitStack = new Set<MirInst>(), interruptLocal = new Set<MirInst>(), spMasks = new Set<MirInst>();
  let hints: Hints = {};
  // This set is only an allocation aid; the CFG verifier independently
  // checks that every generated save reads a definitely defined register.
  const initialized = new Set<RegLane>(contract.regBindings.filter(b => b.mode !== "out").flatMap(b => lanesOfReg(b.reg).filter(l=>!contract.rawRegisterImports?.includes(b.name)||!contract.rawEntryInputs||contract.rawEntryInputs.includes(l))));

  if (contract.rawFrameCache) lanesOfReg(contract.rawFrameCache.reg).forEach(l => initialized.add(l));
  let serial = 0;
  const fresh = () => { let l: string; do { l = "__fragment_" + serial++; } while (external.has(l)); return l; };
  function start(name?: string): void {
    const isJoin = name !== undefined;
    blocks.push({ label: name ?? fresh(), insts: [] });
    if (isJoin) clearCaches();
  }
  function emit(op: MirOpcode, operands: MirOperand[] = [], cc?: ConditionCode, encoding?: MirInst["encoding"], dosService?:MirInst["dosService"]): MirInst {
    const scoped = operands.filter((o): o is PendingDsMemory => o.kind === "mem" && !!(o as PendingDsMemory)[pendingDsPair]);
    if (scoped.length) {
      if (scoped.length !== 1 || !["mov","add","sub","and","or","xor","cmp","test","inc","dec","neg","not"].includes(op))
        reject("scoped LDS requires one scalar access");
      const target = scoped[0], pair = target[pendingDsPair]!;
      if (!target.base || target.base === "bp" || target.index) reject("scoped LDS requires a simple offset address");
      const { [pendingDsPair]: _pair, seg: _seg, ...memory } = target;
      emit("push", [sreg("ds")]);
      emit("lds", [reg(target.base), pair]);
      const inst = emit(op, operands.map(o => o === target ? memory : o), cc, encoding);
      emit("pop", [sreg("ds")]);
      return inst;
    }
    const rr = operands.length === 2 && operands.every(o => o.kind === "reg16" || o.kind === "reg8");
    const inst: MirInst = { op, operands, ...(cc ? { cc } : {}),
      ...(dosService ? {dosService} : {encoding: { ...(rr && ["mov", "add", "sub", "adc", "sbb", "and", "or", "xor", "cmp"].includes(op)
        ? { dir: contract.defaultRegDir } : {}), ...encoding }}) };
    blocks[blocks.length - 1].insts.push(inst);
    if (functionMode) {
      const effects = describeMirInst(inst);
      if (farCache && (effects.writesRegs.some(l => [...lanesOfReg(farCache!.base), "es", "ds",
          ...used(farCache!.lo), ...used(farCache!.hi)].includes(l)) || op === "call")) farCache = undefined;
      if (farCache && (effects.memory === "write" || effects.memory === "read-write")) {
        const dst = operands[0];
        const disjoint = (p: MirOperand) => {
          if (p.kind !== "mem") return true;
          // A typed store cannot reach an unescaped caller-frame pointer
          // slot. All opaque or shared-memory cases still require the
          // conservative disjoint-address proof below.
          if (contract.privateFarPointerSlots?.has(farCache!.name) && p.base === "bp" && !p.index &&
              dst?.kind === "mem" && dst.seg === "es") return true;
          return dst?.kind === "mem" && !p.index && !dst.index &&
            p.base === dst.base && p.seg === dst.seg &&
            (p.base === "bp" || p.base === undefined) &&
            (p.disp + p.width <= dst.disp || dst.disp + dst.width <= p.disp);
        };
        if (!(disjoint(farCache.lo) && disjoint(farCache.hi))) farCache = undefined;
      }
      effects.writesRegs.forEach(l => {
        if(dosService && !lanesOfReg("ax").includes(l))initialized.delete(l);
        else initialized.add(l);
      });
      const sameRegOr = op === "or" && operands.length === 2 &&
        (operands[0].kind === "reg8" || operands[0].kind === "reg16") &&
        operands[1].kind === operands[0].kind && operands[1].reg === operands[0].reg;
      if (indexCache?.reusable && indexCache.kind !== "reg" && effects.writesRegs.some(l => l === "ds" || l === "ss" || l === "bp")) indexCache = undefined;
      if (!sameRegOr && effects.writesRegs.length) {
        const written = new Set(effects.writesRegs);
        for (const [k] of regCache) if (lanesOfReg(k).some(l => written.has(l))) regCache.delete(k);
        if (indexCache && [...lanesOfReg(indexCache.reg),...indexCache.dependencies ?? []].some(l => written.has(l))) indexCache = undefined;
        if (baseCache && lanesOfReg(baseCache.reg).some(l => written.has(l))) baseCache = undefined;
        if (decCmpCache && lanesOfReg(decCmpCache.reg).some(l => written.has(l))) decCmpCache = undefined;
      }
      if ((op === "sub" || op === "xor") && operands.length === 2 &&
          ((operands[0].kind === "reg8" && operands[1].kind === "reg8") ||
           (operands[0].kind === "reg16" && operands[1].kind === "reg16")) &&
          operands[0].reg === operands[1].reg) {
        regCache.set(operands[0].reg, { reg: operands[0].reg, width: operands[0].kind === "reg8" ? 1 : 2, zero: true });
      }
      if (effects.memory === "write" || effects.memory === "read-write") {
        const dstMem = operands[0]?.kind === "mem" ? operands[0] : undefined;
        const memOp = dstMem ? JSON.stringify(dstMem) : undefined;
        if (dstMem) {
          const writesBp = dstMem.base === "bp" || dstMem.seg === "ss";
          const writesDirectDs = !writesBp && !dstMem.base && !dstMem.index;
          for (const [k, v] of regCache) if (v.memKey) {
            const cached = JSON.parse(v.memKey) as MirMemOperand;
            if (v.memKey === memOp || cached.base === "bp" && writesBp &&
                (dstMem.base !== "bp" || !!dstMem.index || !!cached.index ||
                 cached.disp < dstMem.disp + dstMem.width && dstMem.disp < cached.disp + cached.width))
              regCache.delete(k);
          }
          const aliases = (c: { kind: "reg" | "bp" | "mem"; memDisp?: number }): boolean => {
            if (c.kind === "reg") return false;
            if (c.kind === "bp") return writesBp &&
              (dstMem.base !== "bp" || !!dstMem.index || c.memDisp === undefined ||
               c.memDisp < dstMem.disp + dstMem.width && dstMem.disp < c.memDisp + 2);
            // c.kind === "mem" (direct DS global)
            if (writesBp) return false;
            if (writesDirectDs && c.memDisp !== undefined && dstMem.disp !== c.memDisp) return false;
            return true;
          };
          if (indexCache && (aliases(indexCache) || indexCache.reusable && indexCache.kind !== "reg" &&
              // Unknown pointers (including ES) may alias the source word.
              (!(dstMem.base === "bp" && !dstMem.index || !dstMem.base && !dstMem.index && !dstMem.seg) ||
                indexCache.kind === "mem" && writesDirectDs && indexCache.memDisp !== undefined &&
                dstMem.disp < indexCache.memDisp + 2 && indexCache.memDisp < dstMem.disp + dstMem.width))) indexCache = undefined;
          if (baseCache && aliases(baseCache)) baseCache = undefined;
        }
      }
    }
    return inst;
  }
  function jump(to: string, cc?: ConditionCode, width?: "short" | "near"): void {
    // Borland targets the 80186: a long conditional transfer is an
    // inverted short conditional over an unconditional rel16 jump. Keep
    // both edges in MIR so the verifier sees the real control flow.
    if (functionMode && cc && external.has(to) && width === undefined && hints.branch !== undefined)
      width = branchHint("branch");
    if (functionMode && cc && width === "near") {
      const skip = fresh();
      emit("jcc", [label(skip)], invertCc(cc), {branchWidth: "short"});
      start();
      emit("jmp", [label(to)], undefined, {branchWidth: "near"});
      start(skip);
      return;
    }
    const bw = external.has(to)
      ? (functionMode && contract.allowExternalShortJumps && cc && width !== "near" && hints["wide-compare-layout"] !== "near-false"
          ? width
          : (functionMode && contract.allowExternalShortJumps && width === "short" ? "short" : "near"))
      : width;
    emit(cc ? "jcc" : "jmp", [label(to)], cc, { branchWidth: bw });
  }
  function branchHint(key: string): "short" | "near" | undefined {
    const h = hints[key];
    if (h !== undefined && h !== "short" && h !== "near") reject("invalid branch width hint " + key);
    return h;
  }
  function aluImmediate(op: MirOpcode, d: MirOperand, s: MirOperand, hint = hints.imm): void {
    const word = d.kind === "reg16" || d.kind === "mem" && d.width === 2;
    if (functionMode && hints.form === "imm16" && s.kind === "imm" && d.kind === "reg16") {
      emit(op, [d, imm(s.value & 0xffff)], undefined, d.kind === "reg16" && d.reg === "ax" ? undefined : { immWidth: 2 });
      return;
    }
    if (s.kind === "imm" && word && hint !== "word" && s.value >= 0xff80 && s.value <= 0xffff)
      s = imm(s.value - 0x10000);
    if (functionMode && hint === undefined && s.kind === "imm" && word) {
      const signed = (s.value << 16) >> 16;
      const isAcc = d.kind === "reg16" && d.reg === "ax";
      const force16 = hints.add === "imm16" || hints.and === "ax-imm16" || hints["sub-encoding"] === "accumulator" || hints.cmp === "mem16";
      if (!force16 && !isAcc && signed >= -128 && signed <= 127) {
        emit(op, [d, imm(signed)], undefined, { immWidth: 1, forceModRm: true });
        return;
      }
      if (force16) {
        emit(op, [d, imm(s.value & 0xffff)], undefined, isAcc ? undefined : { immWidth: 2 });
        return;
      }
    }
    if (hint === undefined || s.kind !== "imm") {
      const dir = op === "cmp" ? hints.cmp : hints.arith;
      if (dir && !["reg", "rm", "or", ...(functionMode ? ["direct", "mem8", "mem16", "al8", "or8", "dec", "test", "byte", "flags", "far-pair"] : [])].includes(dir)) reject("arith encoding must be reg or rm");
      emit(op, [d, s], undefined, dir && ["reg8", "reg16"].includes(d.kind) && ["reg8", "reg16"].includes(s.kind) ? { dir: dir === "rm" ? "rm" : "r" } : undefined); return;
    }
    if (hint !== "byte" && hint !== "word") reject("imm encoding must be byte or word");
    if (hint === "word" && !word) reject("imm=word cannot encode byte register arithmetic");
    const signed = (s.value << 16) >> 16;
    if (hint === "byte" && word && (signed < -128 || signed > 127)) reject("imm=byte cannot preserve the word literal (byte encoding cannot preserve)");
    if (functionMode && hint === "word" && d.kind === "reg16" && d.reg === "ax") {
      emit(op, [d, imm(s.value & 0xffff)]);
      return;
    }
    emit(op, [d, hint === "byte" && word ? imm(signed) : s], undefined,
      { immWidth: hint === "byte" ? 1 : 2, forceModRm: true });
  }
  const names = new Set<string>();
  const knownLiterals = new Map<string, number>();
  function name(n: string): void { if (names.has(n)) reject("duplicate fragment name " + n); names.add(n); }
  for (const b of contract.regBindings) {
    name(b.name); if (b.type) types.set(b.name, b.type); places.set(b.name, { op: reg(b.reg), width: b.width, signed: !!b.signed });
    lanesOfReg(b.reg).forEach(l => reserved.add(l));
  }
  for (const b of wide.values()) { name(b.name); [...lanesOfReg(b.loReg), ...lanesOfReg(b.hiReg)].forEach(l => reserved.add(l)); }
  for (const b of contract.frameBindings ?? []) {
    name(b.name); if (b.type) types.set(b.name, b.type);
    if (b.width === 4) {
      widePlaces.set(b.name, {
        lo: { kind: "mem", base: "bp", disp: b.bpOffset, width: 2 },
        hi: { kind: "mem", base: "bp", disp: b.bpOffset + 2, width: 2 },
        signed: !!b.signed, isFarPtr: b.type?.kind === "ptr" && b.type.provenance === "far",
        type: b.type ?? (b.signed ? INT32_TYPE : UINT32_TYPE),
      });
    } else {
      places.set(b.name, { op: { kind: "mem", base: "bp", disp: b.bpOffset, width: b.width }, width: b.width, signed: !!b.signed });
    }
  }
  if (contract.rawFrameCache) {
    const c = contract.rawFrameCache, p = places.get(c.name);
    if (!p || p.op.kind !== "mem" || p.op.base !== "bp" || p.width !== 2)
      reject("raw frame cache requires typed BP word");
    if (c.scale === 1) regCache.set(c.reg,{reg:c.reg,width:2,memKey:JSON.stringify(p.op)});
    else indexCache = {reg:c.reg,exprKey:"v:"+c.name,scale:c.scale,kind:"bp"};
  }
  for (const g of contract.globals ?? []) {
    name(g.name); types.set(g.name, g.type);
    const w = typeWidthBytes(g.type);
    if (w === 1 || w === 2) places.set(g.name, { op: { kind: "mem", disp: g.address, width: w }, width: w,
      signed: isSignedType(g.type), volatile: g.volatile });
    else if (w === 4 && functionMode) widePlaces.set(g.name, {
      lo: { kind: "mem", disp: g.address, width: 2 },
      hi: { kind: "mem", disp: (g.address + 2) & 0xffff, width: 2 },
      signed: isSignedType(g.type), isFarPtr: g.type.kind === "ptr" && g.type.provenance === "far",
      type: g.type,
    });
  }
  for (const split of contract.splitFarPointers ?? []) {
    const lo = places.get(split.offsetBinding), hi = places.get(split.segmentBinding);
    if (split.type.kind !== "ptr" || split.type.provenance !== "far" ||
        lo?.op.kind !== "reg16" || hi?.op.kind !== "mem" || hi.op.base !== "bp" ||
        lo.width !== 2 || hi.width !== 2) reject("invalid split far pointer binding");
    name(split.name); types.set(split.name, split.type);
    widePlaces.set(split.name, {lo:lo.op, hi:hi.op, signed:false, isFarPtr:true, type:split.type});
  }
  for (const a of contract.arrays ?? []) name(a.name);
  for (const a of frameArrays.values()) name(a.name);
  for (const n of contract.enums?.keys() ?? []) name(n);
  function role(i:MirInst, stackRole:FragmentStackRole, owner?:number):MirInst {
    Object.assign(i,{fragmentStackRole:stackRole,...(owner===undefined?{}:{fragmentStackOwner:owner})});return i;
  }
  function pushSpill(r: Reg16): void {
    const ls = lanesOfReg(r);
    for (const l of ls) if (!initialized.has(l)) emit("mov", [reg(l as GeneralReg), imm(0)]);
    role(emit("push", [reg(r)]),`spill:${r}`);
    spills.push({ reg: r, prevReserved: ls.filter(l => reserved.has(l)), prevHeld: ls.filter(l => held.has(l)) });
    ls.forEach(l => { reserved.delete(l); held.add(l); });
  }
  function releaseSpills(mark: number): void {
    while (spills.length > mark) {
      const s = spills.pop()!;
      const ls = lanesOfReg(s.reg);
      role(emit("pop", [reg(s.reg)]),`spill:${s.reg}`);
      ls.forEach(l => { held.delete(l); reserved.delete(l); });
      s.prevReserved.forEach(l => reserved.add(l));
      s.prevHeld.forEach(l => held.add(l));
    }
  }
  function scratch(w: 1 | 2, ea = false, byteAddressable = false, prefer?: Reg16, forbid?: ReadonlySet<RegLane>, bpIndex = false): Place {
    const ok = (r: Reg16): GeneralReg | undefined => {
      const rr = w === 1 ? REG16_LOW8[r] : r;
      if (!rr) return undefined;
      if (bpIndex && !["si", "di"].includes(rr)) return undefined;
      if (ea && !["bx", "si", "di"].includes(rr)) return undefined;
      if (byteAddressable && !REG16_LOW8[r]) return undefined;
      return rr;
    };
    const order: Reg16[] = [
      ...(prefer && (contract.scratchRegs ?? []).includes(prefer) ? [prefer] : []),
      ...(contract.scratchRegs ?? []),
    ];
    for (const r of order) {
      const rr = ok(r);
      if (!rr) continue;
      const ls = lanesOfReg(rr);
      if (ls.some(l => reserved.has(l) || held.has(l) || forbid?.has(l))) continue;
      ls.forEach(l => held.add(l));
      return { op: reg(rr), width: w, signed: false };
    }
    if (functionMode) {
      // Spill a writable register that is not currently protected or held.
      const spillOrder = [
        ...(prefer && writableWordRegs.includes(prefer) ? [prefer] : []),
        ...writableWordRegs,
      ];
      for (const allowHeld of [false, true]) {
        for (const r of spillOrder) {
          const rr = ok(r);
          if (!rr) continue;
          const ls = lanesOfReg(r);
          if (ls.some(l => protectRegs.has(l) || forbid?.has(l))) continue;
          if (!allowHeld && ls.some(l => held.has(l))) continue;
          if (spills.some(s => s.reg === r)) continue;
          pushSpill(r);
          return { op: reg(rr), width: w, signed: false };
        }
      }
    }
    return reject("no declared scratch register available for " + (ea ? "indexed address" : "expression"));
  }
  // Temporaries are scoped to a complete statement or condition. No implicit spills.
  function constant(e: AstExpr): number | undefined {
    if (e.kind === "int-lit") return e.value;
    if (e.kind === "var") return contract.enums?.get(e.name);
    if (e.kind === "unary") {
      const n = constant(e.operand);
      if (n !== undefined) return e.op === "-" ? -n : e.op === "~" ? ~n : +!n;
    }
    if (e.kind === "cast") {
      const n = constant(e.operand), w = typeWidthBytes(e.targetType);
      if (n !== undefined && (w === 1 || w === 2 || w === 4)) {
        const bits = w * 8, v = Number(BigInt.asUintN(bits, BigInt(n)));
        return isSignedType(e.targetType) && v >= 2 ** (bits - 1) ? v - 2 ** bits : v;
      }
    }
    return undefined;
  }
  type Call = Extract<AstExpr, { kind: "call" }>;
  const loadName = /^dos_(ds|cs|es|ss)_load(8|16)$/;
  const getName = /^dos_get_(ds|cs|es|ss)$/;
  const storeName = /^dos_(ds|cs|es|ss)_store(8|16)$/;
  const sprint9Wide = new Set(["casm_repne_scasb","casm_lodsb"]);
  const sprint9Word = new Set(["casm_stosb","casm_stosw","casm_adc16","casm_sbb16",
    "casm_rcr16","casm_rcl16","casm_xchg16","dos_int86_ax","dos_int_ax"]);
  function checkCall(e: Call, arity: number): void {
    if (names.has(e.callee) || contract.shadowedNames?.has(e.callee) || e.args.length !== arity)
      reject("requires an unshadowed intrinsic with the exact argument count: " + e.callee);
  }
  function segmentMemory(seg: SegReg, e: AstExpr, width: 1 | 2): Place {
    const n = constant(e);
    // Omitting a redundant DS override preserves the normal 8086 encoding.
    const op: MirMemOperand = { kind: "mem", width, disp: 0, ...(seg !== "ds" ? { seg } : {}) };
    if (n !== undefined) {
      if (!Number.isSafeInteger(n) || n < 0 || n + width > 65536)
        reject("segment access must fit in segment (must fit in the 64 KiB target segment)");
      return { op: { ...op, disp: n }, width, signed: false };
    }
    const regs: ("bx" | "si" | "di")[] = [];
    let disp = 0;
    function visit(a: AstExpr): void {
      const k = constant(a);
      if (k !== undefined) { disp += k; return; }
      if (a.kind === "binary" && a.op === "+") { visit(a.left); visit(a.right); return; }
      if (a.kind === "binary" && a.op === "-") {
        const k = constant(a.right);
        if (k !== undefined) { visit(a.left); disp -= k; return; }
      }
      if (a.kind === "var") {
        const p = places.get(a.name);
        if (p?.op.kind === "reg16" && ["bx", "si", "di"].includes(p.op.reg)) {
          regs.push(p.op.reg as typeof regs[number]); return;
        }
      }
      reject("indexed address requires BX, SI or DI and constant displacement");
    }
    if (region && e.kind === "binary") reject("indexed address arithmetic requires an outer uint16_t cast");
    if (region && (hints.load === "moffs" || hints.store === "moffs")) reject("indexed address requires modrm encoding");
    if (region && !contract.regBindings.length) reject("expected integer literal for segment offset");
    if (e.kind === "cast") {
      if (typeWidthBytes(e.targetType) !== 2) reject("indexed segment address requires a word offset");
      e = e.operand;
    }
    visit(e);
    regs.sort();
    if (regs.length === 0 || regs.length > 2 || regs.length === 2 && (regs[0] !== "bx" || regs[1] === "bx"))
      reject("invalid indexed segment register combination");
    disp = ((disp & 65535) << 16) >> 16;
    const dh = hints.disp;
    if (dh === "none" && disp !== 0) reject("disp=none requires zero displacement");
    if (dh === "byte" && (disp < -128 || disp > 127)) reject("disp=byte requires signed byte displacement");
    if (dh && !["none", "byte", "word"].includes(dh)) reject("disp encoding must be none, byte or word");
    return { op: { ...op, disp, ...(dh === "byte" ? {dispWidth: 1 as const} : dh === "word" ? {dispWidth: 2 as const} : {}), base: regs[0], ...(regs.length === 2 ? { index: regs[1] as "si" | "di" } : {}) },
      width, signed: false };
  }
  function segmentValue(e: Call): Place | undefined {
    const load = loadName.exec(e.callee), get = getName.exec(e.callee);
    if (load) {
      if (e.args.length !== 1) reject("segment load requires exactly one offset and the exact argument count");
      checkCall(e, 1);
      // An explicit load promises this exact transaction width, even when its
      // C result is subsequently narrowed.
      return { ...segmentMemory(load[1] as SegReg, e.args[0], load[2] === "8" ? 1 : 2), volatile: true };
    }
    if (get) { checkCall(e, 0); return { op: sreg(get[1] as SegReg), width: 2, signed: false }; }
    if (e.callee === "dos_get_sp") { checkCall(e, 0); return { op: reg("sp"), width: 2, signed: false }; }
    return undefined;
  }
  function stack(op: "push" | "pop", operand: MirOperand): void {
    const i = emit(op, [operand], undefined, operand.kind === "imm" ? { immWidth: 2 } : undefined);
    explicitStack.add(i);
  }
  function popInto(d: Place, e: Call): void {
    checkCall(e, 0);
    if (d.width !== 2) reject("stack pop requires a word destination");
    stack("pop", d.op);
  }
  function field(e: Extract<AstExpr, {kind: "member"}>) {
    let t = exprType(e.base);
    if (e.viaPointer && t?.kind === "ptr") t = t.pointee;
    return t?.kind === "struct" ? structs.get(t.name)?.fields.find(f => f.name === e.field) : undefined;
  }
  function exprType(e: AstExpr): V2Type | undefined {
    if (e.kind === "var") return types.get(e.name);
    if (e.kind === "call") {
      if (sprint9Wide.has(e.callee)) return UINT32_TYPE;
      if (sprint9Word.has(e.callee)) return UINT16_TYPE;
    }
    if (e.kind === "update-expr" || e.kind === "compound-expr" || e.kind === "assign-expr") return exprType(e.target);
    if (e.kind === "binary" && (e.op === "+" || e.op === "-")) {
      const t = exprType(e.left);
      if (t?.kind === "ptr" && t.provenance === "far") return t;
    }
    if (e.kind === "index") {
      if (e.base.kind === "var") {
        const a = arrays.get(e.base.name) ?? frameArrays.get(e.base.name);
        if (a) return a.elemType;
      }
      if (e.base.kind === "member") {
        const f = field(e.base);
        if (f?.elemStride !== undefined) return f.type;
      }
      const t = exprType(e.base);
      return t?.kind === "ptr" ? t.pointee : undefined;
    }
    if (e.kind === "deref") {
      const t = exprType(e.pointer);
      if (t?.kind === "ptr") return t.pointee;
      if (functionMode && t && typeWidthBytes(t) === 2) {
        if (hints.ptr === "near-word") return INT16_TYPE;
        if (hints.ptr === "near-byte") return UINT8_TYPE;
      }
      return undefined;
    }
    if (e.kind === "post-deref") {
      const t = types.get(e.pointerName);
      if (t?.kind === "ptr") return t.pointee;
      if (functionMode && t && typeWidthBytes(t) === 2) {
        if (hints.ptr === "near-word") return INT16_TYPE;
        if (hints.ptr === "near-byte") return UINT8_TYPE;
      }
      return undefined;
    }
    if (e.kind === "member") return field(e)?.type;
    if (e.kind === "cast") return e.targetType;
    return undefined;
  }
  function exprKind(e: AstExpr): "reg" | "bp" | "mem" {
    if (e.kind !== "var") return "mem";
    const p = places.get(e.name);
    if (!p) return "mem";
    if (p.op.kind === "reg16" || p.op.kind === "reg8") return "reg";
    if (p.op.kind === "mem" && p.op.base === "bp") return "bp";
    return "mem";
  }
  function exprMemDisp(e: AstExpr): number | undefined {
    if (e.kind !== "var") return undefined;
    const p = places.get(e.name);
    return p && p.op.kind === "mem" && (!p.op.base || p.op.base === "bp") && !p.op.index ? p.op.disp : undefined;
  }
  const directedScaleAdds = new WeakSet<MirInst>();
  function emitShiftAdd(dst: Reg16, scale: number, preferScratch?: Reg16, unscaledSource?: Place): void {
    // Binary double-and-add for constant multiply `dst *= scale` (scale >= 3).
    const bits = scale.toString(2);
    const trailingZeros = bits.length - bits.replace(/0+$/, "").length;
    const core = bits.slice(0, bits.length - trailingZeros);
    const canUsePreferAx = preferScratch === "ax" && dst !== "ax" &&
      (currentAssignTargetReg === "ax" || !lanesOfReg("ax").some(l => initialized.has(l)));
    const orig = canUsePreferAx
      ? { op: reg("ax"), width: 2 as const, signed: false }
      : scratch(2, false, false, preferScratch, new Set(lanesOfReg(dst)));
    move(orig,unscaledSource ?? {op:reg(dst),width:2,signed:false});
    let zeros = 0;
    for (let i = 1; i < core.length; i++) {
      if (core[i] === "0") { zeros++; continue; }
      emit("shl", [reg(dst), imm(zeros + 1)]);
      const stmt = currentStatement;
      const operand = stmt?.kind === "assign" || stmt?.kind === "compound" ? stmt.value : stmt?.kind === "decl" ? stmt.init : undefined;
      const direction = hints.form === "shift-add" && operand ? hintsAt(operand).form : undefined;
      const add = emit("add", [reg(dst), orig.op]);
      if (direction === "dir-r" || direction === "dir-rm") {
        applyDirection(add, direction);
        directedScaleAdds.add(add);
      }
      zeros = 0;
    }
    if (trailingZeros > 0) emit("shl", [reg(dst), imm(trailingZeros)]);
    used(orig.op).forEach(l => { if (!reserved.has(l)) held.delete(l); });
  }
  function stride(t: V2Type): number { return t.kind === "struct" ? structs.get(t.name)?.size ?? 0 : typeWidthBytes(t); }
  const spilledIndices = new Map<string,{name:string;scale:number;reg:"si"|"di"}>();
  const spillSlots = new Map((contract.indexSpillSlots ?? []).map(s => [s.name,s.bpOffset]));
  function mayWriteName(node: unknown, name: string): boolean {
    if (!node || typeof node !== "object") return false;
    if (Array.isArray(node)) return node.some(n => mayWriteName(n,name));
    const n = node as Record<string,unknown>;
    if (n.kind === "decl" && n.name === name ||
        ["assign","compound","update","assign-expr","compound-expr","update-expr"].includes(n.kind as string) &&
        (n.target as {kind?:string;name?:string}|undefined)?.kind === "var" &&
        (n.target as {name?:string}).name === name ||
        n.kind === "post-deref" && n.pointerName === name) return true;
    return Object.values(n).some(v => mayWriteName(v,name));
  }
  function proveSpill(slot: string, e: AstExpr, scale: number): void {
    const i = func.body.findIndex(s => hintsAt(s)["spill-index"] === slot);
    const b = e.kind === "var" ? contract.regBindings.find(b => b.name === e.name && (b.reg === "si" || b.reg === "di")) : undefined;
    // One dominating spill in straight-line entry code, using an unchanged
    // saved-register index. A later label cannot enter the prefix, and neither
    // calls nor writes to ordinary frame/DS storage can alter this register.
    if (!b || i < 0 || !func.body.slice(0,i+1).every(s => ["assign","update","compound","decl"].includes(s.kind)) ||
        func.body.slice(i).some(s => mayWriteName(s,b.name)) || spilledIndices.has(slot))
      reject("scaled-index spill requires a dominating invariant saved-register index");
    spilledIndices.set(slot,{name:b.name,scale,reg:b.reg as "si"|"di"});
  }
  function scaledIndex(e: AstExpr, scale: number, bpIndex = false, allowReuse = false): Place {
    if (!Number.isInteger(scale) || scale <= 0 || scale > 32768) reject("invalid array stride");
    const ek = exprKey(e);
    const cacheReg = hints.form === "cache-index" ? hints.loc : undefined;
    if (cacheReg && !["bx","si","di"].includes(cacheReg)) reject("cache-index loc must be an address register");
    const reload = hints["reload-index"];
    if (functionMode && reload) {
      const disp = spillSlots.get(reload), fact = spilledIndices.get(reload);
      if (disp === undefined || !fact || e.kind !== "var" || fact.name !== e.name || fact.scale !== scale || bpIndex)
        reject("scaled-index reload requires a live matching spill proof");
      const t = scratch(2,true,false,"bx");
      const r = (t.op as {reg:"bx"|"si"|"di"}).reg;
      move(t,{op:{kind:"mem",base:"bp",disp,width:2},width:2,signed:false});
      indexCache = {reg:r,exprKey:ek!,scale,kind:"reg",dependencies:lanesOfReg(fact.reg)};
      return t;
    }
    if (functionMode && !bpIndex && (hints.index === "reuse" || allowReuse || hints.form === "cache-index" || indexCache?.reusable) && ek && indexCache &&
        indexCache.exprKey === ek && indexCache.scale === scale && (!cacheReg || cacheReg === indexCache.reg) &&
        (!indexCache.reusable || e.kind === "var" && !!places.get(e.name) && same(places.get(e.name)!.op,indexCache.source!)) &&
        lanesOfReg(indexCache.reg).every(l => initialized.has(l))) {
      lanesOfReg(indexCache.reg).forEach(l => { if (!reserved.has(l)) held.add(l); });
      return { op: reg(indexCache.reg), width: 2, signed: false };
    }
    const heldBeforeSource = new Set(held);
    let src = value(e, 2);
    if (functionMode && hints["index-source"] && src.op.kind === "mem") {
      const r = hints["index-source"];
      if ((r === "ax" || r === "cx") && regCache.get(r)?.memKey === JSON.stringify(src.op) &&
          !lanesOfReg(r).some(l => heldBeforeSource.has(l)) && lanesOfReg(r).every(l => initialized.has(l))) {
        src = {op:reg(r),width:2,signed:src.signed};
        lanesOfReg(r).forEach(l => held.add(l));
      }
    }
    if (functionMode && scale === 1 && src.op.kind === "reg16" && (!cacheReg || cacheReg === src.op.reg) &&
        (bpIndex ? ["si", "di"].includes(src.op.reg) : ["bx", "si", "di"].includes(src.op.reg))) {
      return src;
    }
    // If src is a dead lexical local in BX (non-callee-saved), scale it in place only when not reused in this statement!
    let t: Place | undefined;
    if (functionMode && !bpIndex && e.kind === "var" && src.op.kind === "reg16" && src.op.reg === "bx") {
      const owner = lexicalLocalOwners.get("bx");
      if (owner && owner.name === e.name && !currentRemaining.some(sl => stmtsUseVar(sl, owner.name))) {
        lanesOfReg("bx").forEach(l => { reserved.delete(l); held.add(l); });
        lexicalLocalOwners.delete("bx");
        t = src;
      }
    }
    if (!t && functionMode && src.op.kind === "mem" && src.op.base === "bp" && src.op.index &&
        !lanesOfReg(src.op.index).some(l => reserved.has(l) || heldBeforeSource.has(l)) &&
        contract.scratchRegs?.includes(src.op.index)) {
      t = {op:reg(src.op.index),width:2,signed:false};
    }
    if (!t) {
      const prefReg = cacheReg ? cacheReg as "bx"|"si"|"di" : bpIndex ? "si" as const : hints["index-reg"] && isReg16(hints["index-reg"]) ? hints["index-reg"] as Reg16 : "bx" as const;
      t = scratch(2, true, false, prefReg, undefined, bpIndex);
    }
    const tReg = (t.op as { reg: "bx" | "si" | "di" }).reg;
    if (cacheReg && cacheReg !== tReg) reject("cache-index loc is not available");
    const isPow2 = Number.isInteger(Math.log2(scale));
    if (scale !== 1 && !isPow2 && functionMode && (hints.stride === "shiftadd" || hints.form === "shift-add")) {
      move(t, src);
      const ss = hints["stride-scratch"] && isReg16(hints["stride-scratch"]) ? hints["stride-scratch"] as Reg16 : "ax";
      emitShiftAdd(tReg, scale, ss, hints["index-source"] && src.op.kind === "reg16" ? src : undefined);
    } else if (scale !== 1 && (!isPow2 || functionMode && hints.form === "imul")) {
      if (src.op.kind === "imm" || src.op.kind === "sreg") { move(t, src); emit("imul", [t.op, t.op, imm(scale)]); }
      else emit("imul", [t.op, src.op, imm(scale)]);
    } else {
      move(t, src);
      if (scale > 1) emit("shl", [t.op, imm(Math.log2(scale))]);
    }
    // Release src's temporary register immediately once consumed by move/imul!
    if (functionMode && src.op.kind === "reg16" && src.op.reg !== tReg) {
      used(src.op).forEach(l => { if (!reserved.has(l)) held.delete(l); });
    }
    if (functionMode && hints["spill-index"]) {
      const slot = hints["spill-index"], disp = spillSlots.get(slot);
      if (disp === undefined) reject("undeclared scaled-index spill slot");
      proveSpill(slot,e,scale);
      emit("mov",[{kind:"mem",base:"bp",disp,width:2},reg(tReg)]);
    }
    if (functionMode && ek && !reserved.has(lanesOfReg(tReg)[0])) {
      const p = e.kind === "var" ? places.get(e.name) : undefined;
      const reusable = hints.form === "cache-index" && p?.width === 2 &&
        (p.op.kind === "reg16" || p.op.kind === "mem" && !p.op.index &&
          (!p.op.base || p.op.base === "bp") && !p.volatile);
      indexCache = { reg: tReg, exprKey: ek, scale, kind: exprKind(e), memDisp: exprMemDisp(e),
        dependencies:p?.op.kind === "reg16" ? lanesOfReg(p.op.reg) : undefined, reusable,
        source: reusable ? p!.op : undefined };
    }
    return t;
  }
  function farPointerForAccess(e: AstExpr): V2Type | undefined {
    const t = e.kind === "deref" ? exprType(e.pointer) :
      e.kind === "index" || e.kind === "member" && e.viaPointer ? exprType(e.base) : undefined;
    if (t?.kind === "ptr" && t.provenance === "far") return t;
    if (e.kind === "index" || e.kind === "member" && !e.viaPointer) return farPointerForAccess(e.base);
    return undefined;
  }
  function farPointerAddress(e: AstExpr, deadBases?: ReadonlySet<Reg16>): MirMemOperand {
    if (!functionMode || contract.dsContract !== "direct" || contract.memoryContract !== "ordinary" ||
        e.kind !== "var") reject("far access requires a named typed far pointer and ordinary memory");
    const p = widePlaces.get(e.name);
    if (!p?.isFarPtr) reject("far access requires a typed pointer pair");
    const segment = hints.seg;
    if (segment !== undefined && !["es","ds","reuse","reload"].includes(segment))
      reject("invalid segment encoding hint");
    const cached = farCache && farCache.name === e.name && same(farCache.lo,p.lo) && same(farCache.hi,p.hi) &&
      (!farBaseHint || farBaseHint === farCache.base);
    if (segment === "reuse" && !cached) reject("ES/base register reuse is not proven for this far pointer");
    if (cached && (segment === "reuse" || (contract.reuseFarBase ?? true) && segment === undefined)) {
      const base = farCache!.base;
      lanesOfReg(base).forEach(l => { if (!reserved.has(l)) held.add(l); });
      return {kind:"mem",width:2,seg:"es",base,disp:0};
    }
    if ((p.lo.kind === "mem" && !p.lo.base && !p.lo.index && p.lo.disp > 65532) ||
        [p.lo, p.hi].some(o => o.kind === "mem" && !o.base && !o.index &&
        (o.disp < 0 || o.disp + o.width > 65536)))
      reject("far pointer slot must fit in the 64 KiB target segment");
    const contiguous = p.lo.kind === "mem" && p.hi.kind === "mem" &&
      p.lo.width === 2 && p.hi.width === 2 && p.lo.base === p.hi.base &&
      !p.lo.index && !p.hi.index && p.lo.seg === p.hi.seg &&
      (p.lo.base === "bp" || p.lo.base === undefined && p.lo.disp >= 0 && p.lo.disp <= 65532) &&
      p.hi.disp === p.lo.disp + 2;
    if (segment === "ds" && !contiguous) reject("scoped LDS requires a contiguous far pointer slot");
    const resident = segment !== "ds" && p.lo.kind === "reg16" &&
      ["bx","si","di"].includes(p.lo.reg) && (!farBaseHint || farBaseHint === p.lo.reg) ? p.lo.reg : undefined;
    const base = resident ?? (farBaseHint ? [farBaseHint] : ["bx","si","di"]).find(r =>
      ((contract.scratchRegs ?? []).includes(r as Reg16) || deadBases?.has(r as Reg16)) &&
      lanesOfReg(r as Reg16).every(l => !reserved.has(l) && !held.has(l) && !protectRegs.has(l)));
    if (!base) reject("far pointer access requires a free BX/SI/DI address register");
    const b = base as "bx"|"si"|"di";
    lanesOfReg(b).forEach(l => { if (!reserved.has(l)) held.add(l); });
    if (segment === "ds") {
      const m: PendingDsMemory = {kind:"mem",width:2,seg:"ds",base:b,disp:0,
        [pendingDsPair]:p.lo as MirMemOperand};
      return m;
    }
    if (contiguous) emit("les",[reg(b),p.lo]);
    else {
      if (p.hi.kind !== "mem" && p.hi.kind !== "reg16") reject("invalid far segment word storage");
      // Load the segment before altering the offset register.
      emit("mov",[sreg("es"),p.hi]);
      if (!resident) emit("mov",[reg(b),p.lo]);
    }
    farCache = {name:e.name,base:b,lo:p.lo,hi:p.hi};
    return {kind:"mem",width:2,seg:"es",base:b,disp:0};
  }
  function pointerAddress(e: AstExpr): MirMemOperand {
    const inner = e.kind === "update-expr" && !e.prefix ? e.target : e;
    const t = exprType(inner);
    if (t?.kind === "ptr" && t.provenance === "far") {
      if (e !== inner) reject("far post-increment requires explicit pointer update support");
      if (inner.kind === "binary" && (inner.op === "+" || inner.op === "-")) {
        const n = constant(inner.right);
        if (n === undefined) reject("use indexed syntax for dynamic far pointer arithmetic");
        const base = farPointerAddress(inner.left);
        const bytes = n * stride(t.pointee) * (inner.op === "-" ? -1 : 1);
        return {...base,disp:(bytes << 16) >> 16};
      }
      return farPointerAddress(inner);
    }
    const hintedNear = functionMode && t && typeWidthBytes(t) === 2 && (hints.ptr === "near-word" || hints.ptr === "near-byte");
    if (!hintedNear && (t?.kind !== "ptr" || t.provenance !== "ds")) reject("requires a typed near DS pointer");
    const pk = exprKey(inner);
    if (functionMode && pk && baseCache && baseCache.ptrKey === pk &&
        lanesOfReg(baseCache.reg).every(l => initialized.has(l))) {
      lanesOfReg(baseCache.reg).forEach(l => { if (!reserved.has(l)) held.add(l); });
      return { kind: "mem", base: baseCache.reg, width: 2, disp: 0 };
    }
    const src = value(inner, 2);
    if (src.op.kind === "reg16" && ["bx","si","di"].includes(src.op.reg))
      return {kind: "mem", base: src.op.reg as "bx"|"si"|"di", width: 2, disp: 0};
    const p = scratch(2, true, false, "bx"); move(p, src);
    const pReg = (p.op as {reg: "bx"|"si"|"di"}).reg;
    if (functionMode && pk && !reserved.has(lanesOfReg(pReg)[0])) baseCache = { reg: pReg, ptrKey: pk, kind: exprKind(inner), memDisp: exprMemDisp(inner) };
    return { kind: "mem", base: pReg, width: 2, disp: 0 };
  }
  function address(e: AstExpr, allowIndexReuse = false): MirMemOperand {
    if (e.kind === "deref") return pointerAddress(e.pointer);
    if (e.kind === "post-deref") {
      const p = places.get(e.pointerName);
      if (!p) reject("unknown pointer " + e.pointerName);
      if (p.op.kind === "reg16" && ["bx", "si", "di"].includes(p.op.reg))
        return { kind: "mem", base: p.op.reg as "bx" | "si" | "di", width: 2, disp: 0 };
      const t = scratch(2, true, false, "bx"); move(t, p);
      return { kind: "mem", base: (t.op as { reg: "bx" | "si" | "di" }).reg, width: 2, disp: 0 };
    }
    if (e.kind === "member") {
      const f = field(e);
      if (!f) reject("unsupported struct field " + e.field);
      const a = e.viaPointer ? pointerAddress(e.base) : address(e.base, allowIndexReuse);
      return { ...a, disp: a.disp + f.offset };
    }
    if (e.kind === "var") {
      const p = places.get(e.name);
      if (p?.op.kind === "mem") return p.op;
      const g = contract.globals?.find(g => g.name === e.name), a = arrays.get(e.name), f = frameArrays.get(e.name);
      if (g || a) return {kind: "mem", width: 2, disp: (g ?? a)!.address};
      if (f) return {kind: "mem", base: "bp", width: 2, disp: f.bpOffset};
    }
    if (e.kind === "index" && functionMode && ["cache-index","imul"].includes(hintsAt(e).form ?? "") && hints.form !== hintsAt(e).form) {
      const before = hints;
      hints = {...hints,...hintsAt(e)};
      try { return address(e, allowIndexReuse); } finally { hints = before; }
    }
    if (e.kind === "index") {
      const a = e.base.kind === "var" ? arrays.get(e.base.name) : undefined;
      const f = e.base.kind === "var" ? frameArrays.get(e.base.name) : undefined;
      const member = e.base.kind === "member" ? field(e.base) : undefined;
      const t = exprType(e);
      if (!t) reject("unknown array or pointer");
      const scale = a?.elemStride ?? f?.elemStride ?? member?.elemStride ?? stride(t);
      const n = constant(e.index);
      // A byte field array inside a DS record may fold its independently
      // bound inner index into the scaled record address. Reuse that sum
      // across different fields of the same record, never across an index
      // change or a clobber of either input register.
      const recordIndex = e.base.kind === "member" && !e.base.viaPointer && e.base.base.kind === "index" ? e.base.base : undefined;
      const recordArray = recordIndex?.base.kind === "var" ? arrays.get(recordIndex.base.name) : undefined;
      const inner = e.index.kind === "var" ? places.get(e.index.name) : undefined;
      const foldKey = recordArray?.elemType.kind === "struct" && recordIndex?.index.kind === "var" &&
        member && scale === 1 && inner?.op.kind === "reg16" &&
        (inner.op.reg === "si" || inner.op.reg === "di") && exprKey(recordIndex!) && exprKey(e.index)
        ? "fold:" + exprKey(recordIndex!) + ":" + exprKey(e.index) : undefined;
      if (functionMode && foldKey && hints.index === "reuse" && indexCache?.exprKey === foldKey &&
          indexCache.reg === "bx" && lanesOfReg("bx").every(l => initialized.has(l))) {
        lanesOfReg("bx").forEach(l => held.add(l));
        return {kind:"mem",base:"bx",width:2,disp:recordArray!.address + member!.offset};
      }
      if (functionMode && a && scale === 1 && hints.index === "affine" && hints["index-reg"] === "si" &&
          e.index.kind === "binary" && e.index.op === "+" && e.index.left.kind === "binary" && e.index.left.op === "*" &&
          e.index.left.left.kind === "var" && e.index.right.kind === "var") {
        const stride = constant(e.index.left.right);
        if (stride === undefined || stride < 2 || stride > 32768) reject("affine index requires positive constant scale");
        const left = value(e.index.left.left,2), right = value(e.index.right,2);
        if (left.op.kind !== "mem" || right.op.kind !== "mem" || left.op.base !== "bp" || right.op.base !== "bp")
          reject("affine SI/BX index requires independent frame words");
        const si = scratch(2,true,false,"si"), bx = scratch(2,true,false,"bx");
        if (si.op.kind !== "reg16" || si.op.reg !== "si" || bx.op.kind !== "reg16" || bx.op.reg !== "bx")
          reject("affine SI/BX registers unavailable");
        move(si,left); emitShiftAdd("si",stride,"cx"); move(bx,right);
        return {kind:"mem",base:"bx",index:"si",width:2,disp:a.address};
      }
      if (f) {
        if (n !== undefined) {
          if (n < 0 || n >= f.count) reject("stack array requires a constant in-bounds index");
          return { kind: "mem", base: "bp", width: f.elemStride as 1 | 2, disp: f.bpOffset + n * scale };
        }
        if (!functionMode) reject("stack array requires a constant in-bounds index");
        const idx = scaledIndex(e.index, scale, true, allowIndexReuse);
        const ir = (idx.op as { reg: "si" | "di" }).reg;
        return { kind: "mem", base: "bp", index: ir, width: f.elemStride as 1 | 2, disp: f.bpOffset };
      }
      // index-order=first: compute scaled index into SI/DI before loading pointer base into BX.
      if (functionMode && n === undefined && hints["index-order"] === "first" && member?.elemStride !== undefined) {
        const idx = scaledIndex(e.index, scale, true, allowIndexReuse);
        const ir = (idx.op as { reg: "si" | "di" }).reg;
        const m = address(e.base, allowIndexReuse);
        if (m.base === "bx" && !m.index) return { ...m, index: ir };
        if (!m.base) return { ...m, base: ir };
        emit("add", [idx.op, reg(m.base)]);
        return { ...m, base: ir };
      }
      if (n === undefined && farPointerForAccess(e)) {
        if (hints.seg === "ds") reject("scoped LDS requires a constant displacement");
        const idx = scaledIndex(e.index, scale, false, false);
        const ir = (idx.op as {reg:"bx"|"si"|"di"}).reg;
        const m = member?.elemStride !== undefined ? address(e.base, allowIndexReuse) : pointerAddress(e.base);
        if (!m.base || m.base === "bp" || m.index) reject("unsupported dynamic far address");
        if (m.base === "bx" && ir !== "bx") return {...m,index:ir};
        if (ir === "bx" && m.base !== "bx") return {...m,base:"bx",index:m.base};
        const sum = scratch(2,true,false,undefined,new Set([...lanesOfReg(m.base),...lanesOfReg(ir)]));
        move(sum,{op:reg(m.base),width:2,signed:false});
        emit("add",[sum.op,idx.op]);
        return {...m,base:(sum.op as {reg:"bx"|"si"|"di"}).reg};
      }
      const m: MirMemOperand = a ? {kind: "mem", width: 2, disp: a.address} :
        member?.elemStride !== undefined ? address(e.base, allowIndexReuse) : pointerAddress(e.base);
      if (n !== undefined) {
        const disp = m.disp + n * scale;
        return {...m, disp: m.base ? ((disp << 16) >> 16) : disp & 65535};
      }
      const idx = scaledIndex(e.index, scale, false, allowIndexReuse);
      const ir = (idx.op as {reg: "bx"|"si"|"di"}).reg;
      if (!m.base) return {...m, base: ir};
      if (m.base === "bx" && ir !== "bx" && !m.index) {
        if (functionMode && !reserved.has(lanesOfReg("bx")[0]) && hints.stride === "imul") {
          const prior = indexCache;
          emit("add", [reg("bx"), reg(ir)]);
          if (foldKey && prior && recordIndex && prior.exprKey === exprKey(recordIndex.index) &&
              prior.reg === "bx" && prior.scale === recordArray!.elemStride)
            indexCache = {...prior,exprKey:foldKey,dependencies:[...prior.dependencies ?? [],...lanesOfReg(ir)]};
          return {...m, base: "bx"};
        }
        return {...m, index: ir};
      }
      if (ir === "bx" && (m.base === "si" || m.base === "di") && !m.index) return {...m, base: ir, index: m.base};
      if (m.base === "bp" || m.index) reject("unsupported compound indexed address");
      // Never change a pointer binding merely to form an address.
      if (!reserved.has(lanesOfReg(ir)[0])) {
        emit("add", [idx.op, reg(m.base)]);
        return {...m, base: ir};
      }
      if (!reserved.has(lanesOfReg(m.base)[0])) {
        emit("add", [reg(m.base), idx.op]);
        return {...m, base: m.base};
      }
      const sum = scratch(2, true);
      move(sum, { op: reg(m.base), width: 2, signed: false });
      emit("add", [sum.op, idx.op]);
      return {...m, base: (sum.op as { reg: "bx" | "si" | "di" }).reg};
    }
    return reject("unsupported fragment address " + e.kind);
  }
  function place(e: AstExpr, allowIndexReuse = false): Place {
    if (functionMode && ["index", "member", "deref", "post-deref"].includes(e.kind)) {
      const t = exprType(e), w = t && typeWidthBytes(t);
      if (e.kind === "member" && field(e)?.elemStride !== undefined) reject("array member requires an index");
      if (!t || (w !== 1 && w !== 2)) reject("unsupported indexed or member width");
      const far = farPointerForAccess(e);
      const oldHints = hints, oldBase = farBaseHint;
      if (far || ["cache-index","imul"].includes(hintsAt(e).form ?? "")) {
        const local = hintsAt(e);
        hints = {...hints,...local};
        const requested = local.loc;
        if (requested && ["bx","si","di"].includes(requested)) farBaseHint = requested as typeof farBaseHint;
      }
      try { return {op: {...address(e, allowIndexReuse), width: w}, width: w, signed: isSignedType(t)}; }
      finally { hints = oldHints; farBaseHint = oldBase; }
    }
    if (e.kind === "var") {
      if (wide.has(e.name)) reject("unsupported use of a wide register binding");
      const p = places.get(e.name);
      if (!p) reject(contract.dsContract !== "direct" && contract.shadowedNames?.has(e.name) ? "DS scalar access requires ds-contract=direct" : e.name + " is not a typed direct DS scalar");
      if (p.op.kind === "mem" && !p.op.base && p.op.disp + p.width > 65536) reject("load or store must fit in the 64 KiB target segment");
      return p;
    }
    if (e.kind === "index" && e.base.kind === "var") {
      const a = arrays.get(e.base.name) ?? reject("unknown DS array " + e.base.name);
      const w = typeWidthBytes(a.elemType);
      if (w !== 1 && w !== 2) reject("unsupported array element width");
      const n = constant(e.index);
      let base: "bx" | "si" | "di" | undefined;
      let disp = a.address;
      if (n !== undefined) disp = (disp + n * a.elemStride) & 0xffff;
      else {
        const idx = value(e.index, 2);
        if (idx.op.kind === "reg16" && ["bx", "si", "di"].includes(idx.op.reg) && a.elemStride === 1) base = idx.op.reg as typeof base;
        else {
          const tmp = scratch(2, true);
          move(tmp, idx);
          if (a.elemStride !== 1) {
            if (!Number.isInteger(Math.log2(a.elemStride)) || a.elemStride < 1 || a.elemStride > 32768) reject("array stride must be a power of two");
            for (let s = a.elemStride; s > 1; s /= 2) emit("shl", [tmp.op, imm(1)]);
          }
          base = (tmp.op as { reg: typeof base }).reg;
        }
      }
      return { op: { kind: "mem", width: w, disp, ...(base ? { base } : {}) }, width: w, signed: isSignedType(a.elemType) };
    }
    return reject("only direct typed scalar assignments are supported; unsupported fragment lvalue " + e.kind);
  }
  function typed(e: AstExpr): { width: 1 | 2; signed: boolean } {
    if (e.kind === "var" && places.has(e.name)) return places.get(e.name)!;
    if (e.kind === "call" && sprint9Word.has(e.callee)) return {width:2,signed:false};
    if (functionMode) {
      const t = exprType(e), w = t && typeWidthBytes(t);
      if (t && (w === 1 || w === 2)) return {width: w, signed: isSignedType(t)};
      if (e.kind === "call") {
        const c = calls.get(e.callee);
        const t = indirectType(e)?.signature?.returnType;
        if (t) return {width:typeWidthBytes(t) === 1 ? 1 : 2,signed:isSignedType(t)};
        if (c) return {width: c.returnBytes === 1 ? 1 : 2, signed: c.returnType ? isSignedType(c.returnType) : true};
      }
    }
    if (e.kind === "index" && e.base.kind === "var") {
      const a = arrays.get(e.base.name);
      if (a) { const w = typeWidthBytes(a.elemType); if (w === 1 || w === 2) return { width: w, signed: isSignedType(a.elemType) }; }
    }
    if (e.kind === "cast") {
      const w = typeWidthBytes(e.targetType);
      if (w === 1 || w === 2) return { width: w, signed: isSignedType(e.targetType) };
    }
    if (e.kind === "call") {
      const load = loadName.exec(e.callee);
      if (load) return { width: load[2] === "8" ? 1 : 2, signed: false };
      if (getName.test(e.callee) || ["dos_stack_pop16", "dos_get_sp"].includes(e.callee))
        return { width: 2, signed: false };
    }
    if (e.kind === "binary") {
      const l = typed(e.left), r = typed(e.right);
      return { width: 2, signed: e.op === "<<" || e.op === ">>" ? l.width === 1 || l.signed :
        (l.width === 1 || l.signed) && (r.width === 1 || r.signed) };
    }
    if (e.kind === "ternary") {
      const l = typed(e.thenExpr), r = typed(e.elseExpr);
      return {width: 2, signed: (l.width === 1 || l.signed) && (r.width === 1 || r.signed)};
    }
    if (e.kind === "int-lit") return { width: 2, signed: !e.intType.startsWith("unsigned") };
    if (e.kind === "unary") { const t = typed(e.operand); return { width: 2, signed: t.width === 1 || t.signed }; }
    return { width: 2, signed: true };
  }
  function applyDirection(inst: MirInst | undefined, form: string): void {
    const [d,src] = inst?.operands ?? [];
    const isReg = (o:MirOperand|undefined) => o?.kind==="reg8"||o?.kind==="reg16";
    if (!inst || !["mov","add","sub","and","or","xor","cmp","adc","sbb"].includes(inst.op) ||
        !(isReg(d)&&isReg(src) || form==="dir-r"&&isReg(d)&&src?.kind==="mem" || form==="dir-rm"&&d?.kind==="mem"&&isReg(src)))
      reject(form+" requires matching register or memory operand direction");
    if (isReg(d)&&isReg(src)) Object.assign(inst,{encoding:{...inst.encoding,dir:form==="dir-r"?"r":"rm"}});
  }
  function move(d: Place, s: Place): void {
    if (d.width !== s.width) reject("explicit width conversion required");
    if (same(d.op, s.op) && d.op.kind !== "mem") return;
    if (d.op.kind === "mem" && s.op.kind === "mem") {
      const pref = functionMode && (hints.load === "moffs" || hints.store === "moffs") ? "ax" as const : undefined;
      // The destination EA must survive the load, even when scratch() spills
      // a bound register. Reading [si+4] into SI before writing [si] is wrong.
      const tmp = scratch(d.width, false, false, pref, new Set(used(d.op))); move(tmp, s); move(d, tmp);
    } else if (d.op.kind === "sreg" && (s.op.kind === "imm" || s.op.kind === "sreg")) {
      const tmp = scratch(2); move(tmp, s); move(d, tmp);
    } else {
      const encoding = d.op.kind === "mem" ? hints.store : s.op.kind === "mem" ? hints.load : undefined;
      if (encoding !== undefined && encoding !== "moffs" && encoding !== "modrm" && !(functionMode && encoding === "reg")) reject("load/store encoding must be moffs or modrm");
      if (hints.move && !["reg", "rm"].includes(hints.move)) reject("move encoding must be reg or rm");
      if (encoding === "moffs") {
        const m = d.op.kind === "mem" ? d.op : s.op;
        const a = d.op.kind === "mem" ? s.op : d.op;
        const isDirect = m.kind === "mem" && !m.base && !m.index;
        const isAcc = ["reg8", "reg16"].includes(a.kind) && "reg" in a && ["al", "ax"].includes(a.reg);
        if (functionMode && isDirect && !isAcc) {
          const accName = d.width === 1 ? "al" : "ax";
          const accPlace: Place = { op: reg(accName), width: d.width, signed: d.signed };
          const mark = spills.length;
          if (lanesOfReg("ax").some(l => reserved.has(l) || held.has(l))) pushSpill("ax");
          if (d.op.kind === "mem") {
            emit("mov", [accPlace.op, s.op]);
            emit("mov", [d.op, accPlace.op]);
          } else {
            emit("mov", [accPlace.op, s.op]);
            emit("mov", [d.op, accPlace.op]);
          }
          releaseSpills(mark);
          return;
        }
        if (!isDirect || !isAcc) {
          if (!functionMode) reject("moffs requires an AL or AX binding and direct memory");
        }
      }
      const copied = (s.op.kind === "reg16" || s.op.kind === "reg8") ? regCache.get(s.op.reg) : undefined;
      emit("mov", [d.op, s.op], undefined, { forceModRm: encoding === "modrm",
        ...(hints.move ? { dir: hints.move === "rm" ? "rm" : "r" } : {}) });
      if (functionMode && (d.op.kind === "reg16" || d.op.kind === "reg8")) {
        if (s.op.kind === "mem" && s.op.base === "bp" && !s.op.index && !s.volatile)
          regCache.set(d.op.reg,{reg:d.op.reg,width:d.width,memKey:JSON.stringify(s.op)});
        else if (copied && copied.width === d.width)
          regCache.set(d.op.reg,{...copied,reg:d.op.reg});
      }
      if (functionMode && d.op.kind === "mem" && (s.op.kind === "reg16" || s.op.kind === "reg8")) {
        const prev = regCache.get(s.op.reg);
        regCache.set(s.op.reg, { reg: s.op.reg, width: s.width, memKey: JSON.stringify(d.op), zero: prev?.zero });
      }
    }
  }
  function convert(p: Place, w: 1 | 2, destReg?: Reg16): Place {
    if (p.width === w) return p;
    if (p.op.kind === "imm") {
      // Values are represented as width-sized bit patterns. Widen signed
      // bytes by sign extension, not by reinterpreting their unsigned bits.
      const n = p.width === 1 && p.signed ? (p.op.value << 24) >> 24 : p.op.value;
      return { ...p, width: w, op: imm(n & (w === 1 ? 255 : 65535)) };
    }
    if (w === 1) {
      if (p.op.kind === "mem" && !p.volatile) return { ...p, width: 1, op: { ...p.op, width: 1 } };
      if (p.op.kind === "reg16" && REG16_LOW8[p.op.reg])
        return { ...p, width: 1, op: reg(REG16_LOW8[p.op.reg]!) };
      const t = scratch(2, false, true); move(t, p);
      if (t.op.kind === "reg16" && REG16_LOW8[t.op.reg]) return { ...p, width: 1, op: reg(REG16_LOW8[t.op.reg]!) };
    } else {
      // In-place widening when value is already in AL/BL/CL/DL and high byte isn't reserved.
      if (functionMode && p.op.kind === "reg8") {
        const pReg = p.op.reg;
        const pair = (["ax", "bx", "cx", "dx"] as const).find(r => REG16_LOW8[r] === pReg);
        if (pair && !reserved.has(REG16_HIGH8[pair]! as RegLane)) {
          if (p.signed && pair === "ax") {
            emit("cbw");
            held.add("ah");
            return { op: reg("ax"), width: 2, signed: true };
          }
          if (!p.signed) {
            const hi = REG16_HIGH8[pair]!;
            if (!(regCache.get(hi)?.zero && initialized.has(hi as RegLane))) emit("sub", [reg(hi), reg(hi)]);
            held.add(hi as RegLane);
            return { op: reg(pair), width: 2, signed: false };
          }
        }
      }
      const canDirectDest = functionMode && destReg && REG16_LOW8[destReg] &&
        (!p.signed || destReg === "ax");
      const destUsable = canDirectDest && (
        destReg === currentAssignTargetReg ||
        !lanesOfReg(destReg).some(l => reserved.has(l) || (held.has(l) && !(p.op.kind === "mem" && used(p.op).includes(l))))
      );
      const axFree = functionMode && !lanesOfReg("ax").some(l => reserved.has(l) || held.has(l) || used(p.op).includes(l)) &&
        (contract.scratchRegs ?? []).includes("ax");
      if (functionMode && p.signed && (destReg === "ax" && destUsable || axFree)) {
        const t: Place = destReg === "ax" && destUsable ? { op: reg("ax"), width: 2, signed: true } : scratch(2, false, true, "ax");
        if (t.op.kind === "reg16" && t.op.reg === "ax") {
          move({ op: reg("al"), width: 1, signed: true }, p);
          emit("cbw");
          return { ...t, signed: true };
        }
      }
      const pref = canDirectDest ? destReg : functionMode ? "ax" as const : undefined;
      const t = destUsable
        ? (() => { lanesOfReg(destReg!).forEach(l => { if (!reserved.has(l)) held.add(l); }); return { op: reg(destReg!), width: 2 as const, signed: p.signed }; })()
        : scratch(2, false, true, pref);
      if (t.op.kind === "reg16" && REG16_LOW8[t.op.reg]) {
        const low: Place = { op: reg(REG16_LOW8[t.op.reg]!), width: 1, signed: p.signed };
        const high = REG16_HIGH8[t.op.reg]!;
        if (functionMode) {
          if (p.signed && t.op.reg === "ax") {
            move(low, p); emit("cbw");
          } else if (!p.signed) {
            if (hints["arg-byte-zero"] === "xor-reg") {
              emit("xor", [t.op, t.op]); move(low, p);
            } else {
              const highAlreadyZero = regCache.get(high)?.zero && initialized.has(high as RegLane);
              move(low, p);
              if (!highAlreadyZero) emit("sub", [reg(high), reg(high)]);
            }
          } else {
            move(low, p); emit("sub", [reg(high), reg(high)]);
            emit("cmp", [low.op, imm(0)]); const end = fresh(); jump(end, "ge");
            emit("or", [t.op, imm(0xff00)]); start(end);
          }
          return { ...t, signed: p.signed };
        }
        move(t, { op: imm(0), width: 2, signed: false }); move(low, p);
        if (p.signed) { emit("cmp", [low.op, imm(0)]); const end = fresh(); jump(end, "ge");
          emit("or", [t.op, imm(0xff00)]); start(end); }
        return { ...t, signed: p.signed };
      }
    }
    return reject("width conversion requires byte-addressable scratch");
  }
  function isWideExpr(e: AstExpr): boolean {
    if (!functionMode) return false;
    if (e.kind === "var") return widePlaces.has(e.name) || wide.has(e.name);
    if (e.kind === "index" && e.base.kind === "var") {
      const a = arrays.get(e.base.name);
      return !!a && a.elemStride === 4 && typeWidthBytes(a.elemType) === 4;
    }
    if (e.kind === "call") { const t = indirectType(e); return sprint9Wide.has(e.callee) || (t?.signature ? typeWidthBytes(t.signature.returnType) === 4 : calls.get(e.callee)?.returnBytes === 4); }
    if (e.kind === "cast") return typeWidthBytes(e.targetType) === 4;
    if (e.kind === "binary" && !comparisons.has(e.op) && e.op !== "&&" && e.op !== "||")
      return isWideExpr(e.left) || isWideExpr(e.right);
    return false;
  }
  function wideExprAddr(e: AstExpr): { lo: MirOperand; hi: MirOperand; signed: boolean } | undefined {
    if (e.kind === "var") {
      const wp = widePlaces.get(e.name);
      if (wp) return { lo: wp.lo, hi: wp.hi, signed: wp.signed };
      const w = wide.get(e.name);
      if (w) return { lo: reg(w.loReg), hi: reg(w.hiReg), signed: !!w.signed };
    }
    if (e.kind === "deref") {
      const t = exprType(e);
      if (t && typeWidthBytes(t) === 4) {
        if (farPointerForAccess(e)) reject("multiword far dereference is not supported in fragments");
        const m = pointerAddress(e.pointer);
        return { lo: { ...m, width: 2 }, hi: { ...m, disp: ((m.disp + 2) << 16) >> 16, width: 2 }, signed: isSignedType(t) };
      }
    }
    if (e.kind === "index" && e.base.kind === "var") {
      const a = arrays.get(e.base.name);
      if (a && a.elemStride === 4 && typeWidthBytes(a.elemType) === 4) {
        const m = address(e);
        return { lo: { ...m, width: 2 }, hi: { ...m, disp: m.base ? ((m.disp + 2) << 16) >> 16 : (m.disp + 2) & 0xffff, width: 2 }, signed: isSignedType(a.elemType) };
      }
    }
    // Recognize ((uint32_t)hi << 16) | (uint32_t)lo when both are direct scalar vars.
    if (e.kind === "binary" && e.op === "|") {
      const getHi = (x: AstExpr) => x.kind === "binary" && x.op === "<<" && constant(x.right) === 16
        ? (x.left.kind === "cast" ? x.left.operand : x.left) : undefined;
      const h = getHi(e.left) ?? getHi(e.right);
      const lr = getHi(e.left) ? e.right : getHi(e.right) ? e.left : undefined;
      const l = lr?.kind === "cast" ? lr.operand : lr;
      if (h?.kind === "var" && l?.kind === "var") {
        const hp = places.get(h.name), lp = places.get(l.name);
        if (hp && lp && hp.width === 2 && lp.width === 2) return { lo: lp.op, hi: hp.op, signed: false };
      }
    }
    return undefined;
  }
  function unwrapWideCast(e: AstExpr): AstExpr {
    while (e.kind === "cast" && typeWidthBytes(e.targetType) === 4 && isWideExpr(e.operand)) e = e.operand;
    return e;
  }
  function evalWideToDxAx(e: AstExpr): void {
    const n = constant(e);
    if (n !== undefined) {
      const lo = n & 0xffff, hi = (n >>> 16) & 0xffff;
      if (lo === 0) emit("sub", [reg("ax"), reg("ax")]); else emit("mov", [reg("ax"), imm(lo)]);
      if (hi === 0) emit("sub", [reg("dx"), reg("dx")]); else emit("mov", [reg("dx"), imm(hi)]);
      return;
    }
    const addr = wideExprAddr(e);
    if (addr) {
      if (!same(reg("ax"), addr.lo)) emit("mov", [reg("ax"), addr.lo]);
      if (!same(reg("dx"), addr.hi)) emit("mov", [reg("dx"), addr.hi]);
      return;
    }
    if (e.kind === "call") {
      if (sprint9Wide.has(e.callee)) { sprint9Operation(e); return; }
      const { call } = directCall(e, true);
      if (call.returnBytes === 4) return;
      if (call.returnBytes === 1) emit("sub", [reg("ah"), reg("ah")]);
      emit("sub", [reg("dx"), reg("dx")]);
      return;
    }
    if (e.kind === "cast") {
      if (isWideExpr(e.operand)) { evalWideToDxAx(e.operand); return; }
      const src = value(e.operand, 2);
      move({ op: reg("ax"), width: 2, signed: src.signed }, src);
      if (isSignedType(e.targetType) && src.signed) emit("cwd");
      else emit("sub", [reg("dx"), reg("dx")]);
      return;
    }
    // Unsigned/signed 16x16 -> 32 multiply: (uint32_t)a * (uint32_t)b -> mov ax, a; mul b
    if (e.kind === "binary" && e.op === "*") {
      const un = (x: AstExpr) => x.kind === "cast" && typeWidthBytes(x.targetType) === 4 ? x.operand : x;
      const ul = un(e.left), ur = un(e.right);
      if (!isWideExpr(ul) && !isWideExpr(ur)) {
        const isUnsigned = (e.left.kind === "cast" && !isSignedType(e.left.targetType)) ||
          (e.right.kind === "cast" && !isSignedType(e.right.targetType)) || (!typed(ul).signed && !typed(ur).signed);
        const lv = value(ul, 2, false, "ax");
        const rv = value(ur, 2);
        move({ op: reg("ax"), width: 2, signed: !isUnsigned }, lv);
        let opR = rv.op;
        if (opR.kind === "imm" || opR.kind === "sreg") {
          const t = scratch(2, false, false, "cx", new Set(lanesOfReg("ax")));
          move(t, rv); opR = t.op;
        }
        emit(isUnsigned ? "mul" : "imul", [opR]);
        return;
      }
    }
    // Pattern: ((uint32_t)hi << 16) | (uint32_t)lo
    if (e.kind === "binary" && e.op === "|") {
      const matchHi = (x: AstExpr): AstExpr | undefined =>
        x.kind === "binary" && x.op === "<<" && constant(x.right) === 16 ? (x.left.kind === "cast" ? x.left.operand : x.left) : undefined;
      const hiExpr = matchHi(e.left) ?? matchHi(e.right);
      const loRaw = matchHi(e.left) ? e.right : matchHi(e.right) ? e.left : undefined;
      if (hiExpr && loRaw && !isWideExpr(loRaw.kind === "cast" ? loRaw.operand : loRaw)) {
        const loExpr = loRaw.kind === "cast" ? loRaw.operand : loRaw;
        const loVal = value(loExpr, 2), hiVal = value(hiExpr, 2);
        move({ op: reg("ax"), width: 2, signed: false }, loVal);
        move({ op: reg("dx"), width: 2, signed: false }, hiVal);
        return;
      }
    }
    if (e.kind === "binary" && (e.op === "+" || e.op === "-")) {
      const ra = wideExprAddr(unwrapWideCast(e.right));
      const la = wideExprAddr(unwrapWideCast(e.left));
      if (ra) {
        // A lexical wide local already lives in DX:AX. Snapshot it before
        // evaluating an unrelated left operand into that same pair.
        let rhs = ra;
        if ([ra.lo,ra.hi].some(o=>overlap(o,reg("ax"))||overlap(o,reg("dx"))) &&
            !(la && same(la.lo,ra.lo) && same(la.hi,ra.hi))) {
          const forbid = new Set<RegLane>([...lanesOfReg("ax"),...lanesOfReg("dx"),...used(ra.lo),...used(ra.hi)]);
          const lo = scratch(2,false,false,undefined,forbid);
          used(lo.op).forEach(l=>forbid.add(l));
          const hi = scratch(2,false,false,undefined,forbid);
          move(lo,{op:ra.lo,width:2,signed:false}); move(hi,{op:ra.hi,width:2,signed:ra.signed});
          rhs = {lo:lo.op,hi:hi.op,signed:ra.signed};
        }
        evalWideToDxAx(e.left);
        emit(e.op === "+" ? "add" : "sub", [reg("ax"), rhs.lo]);
        emit(e.op === "+" ? "adc" : "sbb", [reg("dx"), rhs.hi]);
        return;
      }
      if (e.op === "+" && la && ![la.lo,la.hi].some(o=>overlap(o,reg("ax"))||overlap(o,reg("dx")))) {
        evalWideToDxAx(e.right);
        emit("add", [reg("ax"), la.lo]);
        emit("adc", [reg("dx"), la.hi]);
        return;
      }
      // General fallback: evaluate left into DX:AX, push DX:AX, evaluate right into DX:AX, combine.
      evalWideToDxAx(e.left);
      emit("push", [reg("dx")]); emit("push", [reg("ax")]);
      evalWideToDxAx(e.right);
      const tLo = scratch(2, false, false, "bx", new Set([...lanesOfReg("ax"), ...lanesOfReg("dx")]));
      const tHi = scratch(2, false, false, "cx", new Set([...lanesOfReg("ax"), ...lanesOfReg("dx"), ...used(tLo.op)]));
      emit("mov", [tLo.op, reg("ax")]); emit("mov", [tHi.op, reg("dx")]);
      emit("pop", [reg("ax")]); emit("pop", [reg("dx")]);
      emit(e.op === "+" ? "add" : "sub", [reg("ax"), tLo.op]);
      emit(e.op === "+" ? "adc" : "sbb", [reg("dx"), tHi.op]);
      return;
    }
    // Narrow expression widened to 32-bit.
    const src = value(e, 2);
    move({ op: reg("ax"), width: 2, signed: src.signed }, src);
    if (src.signed) emit("cwd"); else emit("sub", [reg("dx"), reg("dx")]);
  }
  function wideRmw(dst: {lo: MirOperand; hi: MirOperand}, op: "+" | "-", e: AstExpr): void {
    const mark = spills.length;
    const n = constant(e);
    let rhs = n === undefined ? wideExprAddr(unwrapWideCast(e)) : {lo:imm(n & 65535),hi:imm((n >>> 16) & 65535)};
    if (!rhs) {
      // Preserve a register-pair accumulator while evaluating its RHS.
      if (dst.lo.kind !== "mem" || dst.hi.kind !== "mem") reject("wide register update requires a direct pair or constant RHS");
      evalWideToDxAx(e); rhs = {lo:reg("ax"),hi:reg("dx")};
    }
    const stage = (src: MirOperand, dest: MirOperand, other: MirOperand): MirOperand => {
      if (src.kind === "mem" && dest.kind === "mem" || overlap(src, other)) {
        const tmp = scratch(2, false, false, undefined, new Set([...used(dst.lo),...used(dst.hi),...used(rhs!.lo),...used(rhs!.hi)]));
        move(tmp,{op:src,width:2,signed:false}); return tmp.op;
      }
      return src;
    };
    const low = stage(rhs.lo, dst.lo, dst.hi), high = stage(rhs.hi, dst.hi, dst.lo);
    emit(op === "+" ? "add" : "sub", [dst.lo, low]);
    emit(op === "+" ? "adc" : "sbb", [dst.hi, high]);
    releaseSpills(mark);
  }
  function wideAssign(dst: { lo: MirOperand; hi: MirOperand }, e: AstExpr): void {
    const u = unwrapWideCast(e);
    // In-place RMW: dst = dst + expr / dst - expr (e.g. offset += crt_ftell(record))
    if (dst.lo.kind === "mem" && dst.hi.kind === "mem" && u.kind === "binary" && (u.op === "+" || u.op === "-")) {
      const la = wideExprAddr(unwrapWideCast(u.left));
      if (la && same(la.lo, dst.lo) && same(la.hi, dst.hi)) {
        const mark = spills.length;
        evalWideToDxAx(u.right);
        emit(u.op === "+" ? "add" : "sub", [dst.lo, reg("ax")]);
        emit(u.op === "+" ? "adc" : "sbb", [dst.hi, reg("dx")]);
        releaseSpills(mark);
        return;
      }
    }
    const mark = spills.length;
    evalWideToDxAx(e);
    if (!same(dst.lo, reg("ax"))) emit("mov", [dst.lo, reg("ax")]);
    if (!same(dst.hi, reg("dx"))) emit("mov", [dst.hi, reg("dx")]);
    releaseSpills(mark);
  }
  function wideCondition(e: Extract<AstExpr, { kind: "binary" }>, target: string, sense: boolean): void {
    const condMark = spills.length;
    // OR is a complete null test: only a pair of zero words produces ZF.
    // Use a scratch destination when the pair itself may remain live.
    const zeroSide = constant(e.right) === 0 ? e.left : constant(e.left) === 0 ? e.right : undefined;
    if ((e.op === "==" || e.op === "!=") && zeroSide && isWideExpr(zeroSide) &&
        (hints.form === "or" || contract.compactWideZero && !hints.form && !hints.cmp && !hints["wide-compare-layout"])) {
      const a = wideExprAddr(unwrapWideCast(zeroSide));
      if (a) {
        const tmp = scratch(2, false, false, "ax", new Set([...used(a.lo), ...used(a.hi)]));
        move(tmp, {op:a.lo,width:2,signed:false});
        emit("or", [tmp.op,a.hi]);
      } else {
        evalWideToDxAx(zeroSide);
        emit("or", [reg("ax"),reg("dx")]);
      }
      releaseSpills(condMark);
      const cc: ConditionCode = e.op === "==" ? "e" : "ne";
      jump(target,sense ? cc : invertCc(cc),branchHint("branch"));
      start();
      return;
    }
    const isSigned = e.left.kind === "cast" ? isSignedType(e.left.targetType) :
      e.right.kind === "cast" ? isSignedType(e.right.targetType) :
      (wideExprAddr(e.left)?.signed ?? wideExprAddr(e.right)?.signed ?? true);
    const rhsAddr = wideExprAddr(unwrapWideCast(e.right));
    let rhsLo: MirOperand, rhsHi: MirOperand;
    if (rhsAddr) {
      evalWideToDxAx(e.left);
      rhsLo = rhsAddr.lo; rhsHi = rhsAddr.hi;
    } else {
      const rn = constant(e.right);
      if (rn !== undefined) {
        evalWideToDxAx(e.left);
        rhsLo = imm(rn & 0xffff); rhsHi = imm((rn >>> 16) & 0xffff);
      } else {
        evalWideToDxAx(e.right);
        const rLo = scratch(2, false, false, "bx", new Set([...lanesOfReg("ax"), ...lanesOfReg("dx")]));
        const rHi = scratch(2, false, false, "cx", new Set([...lanesOfReg("ax"), ...lanesOfReg("dx"), ...used(rLo.op)]));
        emit("mov", [rLo.op, reg("ax")]); emit("mov", [rHi.op, reg("dx")]);
        evalWideToDxAx(e.left);
        rhsLo = rLo.op; rhsHi = rHi.op;
      }
    }
    const op = e.op as CmpOp;
    const effOp: CmpOp = sense ? op : (op === "==" ? "!=" : op === "!=" ? "==" : op === "<" ? ">=" : op === "<=" ? ">" : op === ">" ? "<=" : "<");
    const fallthrough = fresh();
    if (effOp === "==") {
      emit("cmp", [reg("dx"), rhsHi]); releaseSpills(condMark); jump(fallthrough, "ne");
      emit("cmp", [reg("ax"), rhsLo]); jump(target, "e");
      start(fallthrough);
    } else if (effOp === "!=") {
      emit("cmp", [reg("dx"), rhsHi]); releaseSpills(condMark); jump(target, "ne");
      emit("cmp", [reg("ax"), rhsLo]); jump(target, "ne");
    } else {
      const hiYes: ConditionCode = (effOp === ">" || effOp === ">=") ? (isSigned ? "g" : "a") : (isSigned ? "l" : "b");
      const hiNo: ConditionCode = (effOp === ">" || effOp === ">=") ? (isSigned ? "l" : "b") : (isSigned ? "g" : "a");
      const loYes: ConditionCode = cmpOpToCc(effOp, false);
      emit("cmp", [reg("dx"), rhsHi]); releaseSpills(condMark);
      if (hints["wide-compare-layout"] === "near-false" && sense && external.has(target)) {
        const cont = fresh(), idx = indexCache, base = baseCache, regs = new Map(regCache);
        jump(cont, invertCc(hiYes));
        jump(target, undefined, "near");
        start(cont);
        jump(fallthrough, hiNo);
        emit("cmp", [reg("ax"), rhsLo]);
        jump(fallthrough, invertCc(loYes));
        jump(target, undefined, "near");
        start(fallthrough);
        indexCache = idx; baseCache = base;
        for (const [r,c] of regs) regCache.set(r,c);
        return;
      }
      jump(target, hiYes);
      jump(fallthrough, hiNo);
      emit("cmp", [reg("ax"), rhsLo]);
      jump(target, loYes);
      start(fallthrough);
    }
  }
  function indirectExpr(e: Call): AstExpr | undefined {
    return e.target ?? (types.has(e.callee) ? {kind:"var",name:e.callee,id:e.id,span:e.span} : undefined);
  }
  function indirectType(e: Call) {
    const target = indirectExpr(e), t = target && exprType(target);
    return t?.kind === "ptr" && t.signature ? t : undefined;
  }
  function directCall(e: Call, wantResult = false): {call: FragmentCall; result?: Place} {
    const indirect = indirectExpr(e), t = indirectType(e);
    let c = calls.get(e.callee);
    if (indirect && t?.signature) {
      const params = t.signature.params, far = t.provenance === "far";
      c = {name:e.callee,target:{kind:"label",label:"<indirect>"},layout:callLayout(e.callee,params.length,[],far ? "far-caller" : "near-caller",params.map(p=>typeWidthBytes(p) === 4 ? 4 : 2)),
        farIndirect:far,paramTypes:params,returnType:t.signature.returnType,returnBytes:typeWidthBytes(t.signature.returnType)};
    }
    if (!functionMode || !c || indirect && !t || !indirect && names.has(e.callee)) reject("undeclared fragment call " + e.callee);
    if (c.unprototyped) {
      const regs = hints.args?.split("-") ?? c.layout.registers;
      c = {...c, unprototyped: false, layout: callLayout(c.name, e.args.length, regs, c.layout.convention)};
      resolvedCalls.push(c);
    }
    const forceFar = hints.form === "far" || hintsAt(e).form === "far";
    // A statement-level segment hint on a far store belongs to its
    // destination, not to a helper invoked while evaluating the RHS.
    // Parentheses are erased by the frontend; casts contain no other operands.
    const isDirect = (expr: AstExpr | undefined): boolean => {
      while (expr?.kind === "cast") expr = expr.operand;
      return expr === e;
    };
    const directStmtCall = currentStatement?.kind === "expr-stmt" && isDirect(currentStatement.expr) ||
      (currentStatement?.kind === "assign" || currentStatement?.kind === "return") && isDirect(currentStatement.value) ||
      currentStatement?.kind === "decl" && isDirect(currentStatement.init);
    const segment = hintsAt(e).seg ?? (directStmtCall &&
      !(currentStatement?.kind === "assign" && farPointerForAccess(currentStatement.target)) ? hints.seg : undefined);
    if (forceFar && !c.farTarget && c.target.kind !== "far" && !c.sameSegmentFar && !c.farIndirect)
      reject("form=far requires a declared far address for " + e.callee);
    if (segment === "reuse" && !c.sameSegmentFar || segment === "reload" && c.sameSegmentFar && !c.farTarget)
      reject("seg=" + segment + " is not legal on this call");
    if (segment !== "reuse" && (forceFar || hints.call === "far" || segment === "reload") && c.farTarget) {
      c = {...c, target: c.farTarget, sameSegmentFar: false}; resolvedCalls.push(c);
    }
    if (e.args.length !== c.layout.stackParamCount + c.layout.registers.length)
      reject("unsupported call argument layout for " + e.callee);
    const before = new Set(held);
    const volatile = ["ax", "bx", "cx", "dx"] as const;
    const explicitPreserve = hints.preserve ? new Set(hints.preserve.split("-")) : undefined;
    const explicitClobber = hints["call-clobber"] ? new Set(hints["call-clobber"].split("-")) : undefined;
    const isRegDeadAfterCall = (r: Reg16): boolean => {
      const bind = contract.regBindings.find(b => b.reg === r && b.mode !== "in");
      const rawImport = bind && contract.rawRegisterImports?.includes(bind.name);
      if (explicitClobber?.has(r)) return true;
      if (rawImport && rawFlow.calls.has(e.id)) {
        const live = rawFlow.calls.get(e.id)!;
        const resultLanes = c!.returnBytes === 4 ? [...lanesOfReg("ax"),...lanesOfReg("dx")] :
          c!.returnBytes === 2 ? lanesOfReg("ax") : c!.returnBytes === 1 ? lanesOfReg("al") : [];
        const abiExport = contract.rawResultExports && !lanesOfReg(r).some(l=>rawInternalFlow.calls.get(e.id)?.has(l));
        return !lanesOfReg(r).some(l=>live.has(l)&&!(abiExport&&resultLanes.includes(l)));
      }
      // A later operand of the *same* statement can still read the old raw
      // word, even when no following statement names it. Only a complete
      // call expression consumes all such uses before the call completes.
      if (rawImport && currentStatement && !directStmtCall) {
        // A plain assignment destination is a definition, not a read. Still
        // protect a genuine RHS use (e.g. value = helper() + value).
        const stmt = currentStatement;
        const lhsOnly = stmt.kind === "assign" && stmt.target.kind === "var" &&
          stmt.target.name === bind.name && r === currentAssignTargetReg;
        if (lhsOnly ? exprUsesVar(stmt.value, bind.name) : stmtsUseVar([stmt], bind.name)) return false;
      }
      // An incoming register parameter is still a source value even when
      // the enclosing return expression will eventually overwrite AX.
      if(bind && !rawImport && lanesOfReg(r).some(l=>bindingFlow.calls.get(e.id)?.has(l))) return false;
      const lexOwner = lexicalLocalOwners.get(r);
      if(lexOwner&&lexicalFlow.calls.get(e.id)?.has(lexOwner.name))return false;
      if (r === currentAssignTargetReg) return true;
      if (lexOwner && !currentRemaining.some(sl => stmtsUseVar(sl, lexOwner.name))) return true;
      // Incoming caller-saved reg param that is not referenced after this statement:
      // A direct return call is a terminal edge: raw imports have no
      // outgoing obligation there (unlike a call followed by raw code).
      // Arguments consume their inputs before the call, and held temporaries
      // and explicit preserve hints are handled by the caller of this test.
      if (rawImport && currentStatement?.kind === "return" && isDirect(currentStatement.value)) return true;
      if (bind && !currentRemaining.some(sl => stmtsUseVar(sl, bind.name))) {
        // Only drop preservation if no other binding uses this reg and call either clobbers it or is returning/overwriting it
        if (explicitClobber?.has(r) || (wantResult && r === "ax") || (!explicitPreserve && !hints.preserve && r === "ax" && e.args.some(a => exprUsesVar(a, bind.name)))) return true;
      }
      return false;
    };
    const preserve = volatile.filter(r => {
      const lanes = lanesOfReg(r);
      const isInit = lanes.some(l => initialized.has(l));
      if (!isInit) return false;
      if (lanes.some(l => before.has(l))) return true;
      if (explicitPreserve) return explicitPreserve.has(r);
      if (!lanes.some(l => reserved.has(l))) return false;
      return !isRegDeadAfterCall(r);
    });
    // Save only live, initialized lanes; a byte temporary may occupy just
    // one lane of a word. Define its unused partner before the word push.
    for (const r of preserve) {
      for (const l of lanesOfReg(r)) if (!initialized.has(l)) emit("mov", [reg(l as GeneralReg), imm(0)]);
      role(emit("push", [reg(r)]),`save:${r}`,e.id);
    }
    held.clear();
    const regs = c.layout.registers;
    const pairRequested = hints.form === "sub-zero" || hintsAt(e).form === "sub-zero" ||
      regs.some((r,j) => (r === "ax" || r === "dx") && hintsAt(e.args[j]).form === "sub-zero");
    const zeroPair = pairRequested && c.layout.stackParamCount > 0 && regs.includes("ax") && regs.includes("dx") &&
      constant(e.args[regs.indexOf("ax")]) === 0 && constant(e.args[regs.indexOf("dx")]) === 0;
    const callLea = hints.form === "lea" || hintsAt(e).form === "lea";
    // Form=lea attaches to register parameters with declared near pointer
    // type. Direct address-of is now accepted in addition to the existing
    // numeric offsets and array-symbol spelling. Never reinterpret a
    // pointer-valued frame variable as the address of its storage.
    function registerLeaOffset(j: number, includeLegacy: boolean): number | undefined {
      const t = c!.paramTypes?.[j], a = e.args[j];
      if (t?.kind !== "ptr" || t.provenance === "far") return undefined;
      const raw = a.kind === "cast" && a.targetType.kind === "ptr" && a.targetType.provenance !== "far" ? a.operand : a;
      if (raw.kind === "addr-of" && raw.target.kind === "var") {
        const name = raw.target.name;
        const p = places.get(name)?.op;
        const m = arrays.get(name) ?? contract.globals?.find(x=>x.name===name);
        if (p?.kind === "mem" && !p.base && !p.index && !p.seg) return p.disp;
        if (m) return m.address;
      }
      if (includeLegacy) {
        const k = constant(a);
        if (k !== undefined) return k;
        if (raw.kind === "var") {
          const m = arrays.get(raw.name) ?? contract.globals?.find(x=>x.name===raw.name);
          if (m) return m.address;
        }
      }
      return undefined;
    }
    const registerLeaHint = (j:number): number | undefined => {
      const a=e.args[j], local=hintsAt(a).form === "lea";
      return local || callLea ? registerLeaOffset(j,local || a.kind === "var" && arrays.has(a.name)) : undefined;
    };
    const pushArg = (j: number, staging=false) => {
      const pushWord = (ops:MirOperand[],cc?:ConditionCode,encoding?:MirInst["encoding"]) => role(emit("push",ops,cc,encoding),staging?"staging":"argument",e.id);
      const stackIdx = j - regs.length;
      const expectedBytes = stackIdx >= 0 ? (c!.layout.stackParameterBytes?.[stackIdx] ?? 2) : 2;
      let argExpr = e.args[j];
      if (staging) {
        const off=registerLeaHint(j);
        if (off!==undefined) {
          const mark=spills.length;
          const t=scratch(2,false,false,regs[j] as Reg16);
          if (spills.length!==mark) reject("register address staging requires an unspilled scratch register");
          emit("lea",[t.op,{kind:"mem",width:2,disp:off & 65535}]);
          pushWord([t.op]); held.clear(); return;
        }
      }
      if (expectedBytes === 4) {
        const mark = spills.length;
        const paramType = c!.paramTypes?.[j];
        const farParam = paramType?.kind === "ptr" && paramType.provenance === "far";
        // A near pointer +/- an integer is the address of its indexed
        // element, not a numeric word cast. Reuse the typed address path so
        // both element stride and originating segment survive widening.
        const pointerAdd = (a: AstExpr): AstExpr | undefined => {
          const stable = (x:AstExpr):boolean => x.kind==="var" || x.kind==="int-lit" ||
            x.kind==="cast" && stable(x.operand) || x.kind==="unary" && stable(x.operand) ||
            x.kind==="binary" && stable(x.left) && stable(x.right) ||
            x.kind==="index" && stable(x.base) && stable(x.index) ||
            x.kind==="member" && stable(x.base) || x.kind==="deref" && stable(x.pointer);
          const split = (x: AstExpr): {base:AstExpr; index?:AstExpr} | undefined => {
            const t=exprType(x);
            const arr=x.kind==="var" ? arrays.get(x.name) ?? frameArrays.get(x.name) : undefined;
            if (arr || t?.kind==="ptr" && t.provenance==="ds") {
              if (!arr && t?.kind==="ptr" && stride(t.pointee)<1)
                reject("far conversion requires a complete near pointer element type");
              return {base:x};
            }
            if (x.kind!=="binary" || x.op!=="+" && x.op!=="-") return undefined;
            const l=split(x.left),r=split(x.right);
            if (!l && !r) return undefined;
            if (l && r || !l && x.op==="-") reject("far conversion requires a near pointer and a word element offset");
            const p=l??r!, y=l?x.right:x.left;
            if (exprType(y)?.kind==="ptr" || isWideExpr(y)) reject("far conversion requires a word element offset");
            const delta:AstExpr=x.op==="-" ? {kind:"unary",op:"-",operand:y,id:y.id,span:y.span} : y;
            const index:AstExpr=p.index ? {kind:"binary",op:"+",left:p.index,right:delta,id:x.id,span:x.span} : delta;
            return {base:p.base,index};
          };
          if (a.kind!=="binary") return undefined;
          const p=split(a);
          if (p?.index && (!stable(p.base)||!stable(p.index)))
            reject("computed near pointer conversion requires stable element expressions; use explicit segment/offset construction for calls");
          return p?.index ? {kind:"addr-of",target:{kind:"index",base:p.base,index:p.index,id:a.id,span:a.span},id:a.id,span:a.span} : undefined;
        };
        if (farParam && argExpr.kind === "cast" && argExpr.targetType.kind === "ptr" && argExpr.targetType.provenance === "far")
          argExpr = pointerAdd(argExpr.operand) ?? argExpr;
        else if (farParam) argExpr = pointerAdd(argExpr) ?? argExpr;
        // Preserve near-address provenance when explicitly converted to far.
        if (farParam && argExpr.kind === "cast" && argExpr.targetType.kind === "ptr" &&
            argExpr.targetType.provenance === "far" &&
            (argExpr.operand.kind === "addr-of" || exprType(argExpr.operand)?.kind === "ptr" ||
             argExpr.operand.kind === "call" && argExpr.operand.callee === "dos_make_far_ptr" ||
             argExpr.operand.kind === "var" && (arrays.has(argExpr.operand.name) || frameArrays.has(argExpr.operand.name))))
          argExpr = argExpr.operand;
        if (farParam && argExpr.kind === "call" && argExpr.callee === "dos_make_far_ptr") {
          checkCall(argExpr, 2);
          const hiExpr = argExpr.args[0], loExpr = argExpr.args[1];
          const pureWord = (a: AstExpr): boolean => constant(a) !== undefined ||
            a.kind === "var" && places.get(a.name)?.width === 2 ||
            a.kind === "call" && getName.test(a.callee) && a.args.length === 0;
          const stableSelector = hiExpr.kind === "call" && ["dos_get_ds","dos_get_ss"].includes(hiExpr.callee) && hiExpr.args.length === 0;
          // The ABI preserves DS/SS, and the getter has no side effect. For
          // a computed offset (including a nested word call), compute it
          // before consuming the selector and argument words. For arbitrary
          // selector expressions retain the independent scalar restriction;
          // a nested call could otherwise change ES or an input register.
          if (!pureWord(hiExpr) || !pureWord(loExpr) && !stableSelector || isWideExpr(loExpr))
            reject("far pointer constructor requires scalar word segment and offset");
          const computed = !pureWord(loExpr);
          const lo = computed ? value(loExpr, 2, false, "ax") : undefined;
          const hi = value(hiExpr, 2), off = lo ?? value(loExpr, 2);
          if (spills.length !== mark) reject("computed far argument requires an unspilled word offset");
          pushWord([hi.op]); pushWord([off.op]);
          releaseSpills(mark); held.clear(); return;
        }
        if (farParam && argExpr.kind === "member" && exprType(argExpr)?.kind === "ptr" &&
            typeWidthBytes(exprType(argExpr)!) === 4 && farPointerForAccess(argExpr)) {
          const p = packedFarWords(argExpr);
          pushWord([p.hi]); pushWord([p.lo]);
          releaseSpills(mark); held.clear(); return;
        }
        const wp = wideExprAddr(argExpr);
        if (wp) {
          const offsetReg = hints["far-offset-reg"];
          if (offsetReg) {
            if ((offsetReg !== "si" && offsetReg !== "di") || !contract.returnContract?.savedRegs.includes(offsetReg) ||
                !contract.scratchRegs?.includes(offsetReg) || argExpr.kind !== "var" ||
                types.get(argExpr.name)?.kind !== "ptr" || wp.lo.kind !== "mem" || wp.hi.kind !== "mem" ||
                c!.layout.stackParameterBytes?.filter(w => w === 4).length !== 1)
              reject("far-offset-reg requires a single far frame argument and free saved register");
            const dst = {op:reg(offsetReg),width:2 as const,signed:false};
            move(dst,{op:wp.lo,width:2,signed:false});
            pushWord([wp.hi]);
            pushWord([dst.op]);
          } else {
            pushWord([wp.hi]);
            pushWord([wp.lo]);
          }
          releaseSpills(mark); held.clear(); return;
        }
        // Passing a stack array / stack address to a far pointer parameter: push ss; push lea_ax
        if (argExpr.kind === "var" && frameArrays.has(argExpr.name)) {
          const fa = frameArrays.get(argExpr.name)!;
          const t = scratch(2, false, false, "ax");
          emit("lea", [t.op, { kind: "mem", base: "bp", disp: fa.bpOffset, width: 2 }]);
          pushWord([sreg("ss")]);
          pushWord([t.op]);
          releaseSpills(mark); held.clear(); return;
        }
        if (argExpr.kind === "addr-of") {
          const a = address(argExpr.target);
          if (a.seg === "es") {
            const {seg: _seg, ...offset} = a;
            const t = scratch(2, false, false, "ax", new Set(used(a)));
            emit("lea", [t.op, {...offset,width:2}]);
            pushWord([sreg("es")]); pushWord([t.op]);
          } else if (a.base === "bp") {
            // Do not add a temporary spill beneath the outgoing far pair:
            // popping it before the call would consume the offset word,
            // and popping it afterward would require a different ledger.
            // If no independent scratch is free, borrow a word whose old
            // value is already saved by this call, but only after every
            // pending argument/indirect target that reads it is excluded.
            const free = contract.scratchRegs?.some(r =>
              lanesOfReg(r).every(l => !reserved.has(l) && !held.has(l)));
            const pending = [...e.args.slice(0,j), ...(indirect ? [indirect] : [])];
            const borrowed = !free && !staging && preserve.find(r =>
              writableWordRegs.includes(r) && lanesOfReg(r).every(l=>!held.has(l)&&!protectRegs.has(l)) &&
              !pending.some(expr => [...places].some(([n,p])=>used(p.op).some(l=>lanesOfReg(r).includes(l))&&exprUsesVar(expr,n)) ||
                [...widePlaces].some(([n,p])=>[...used(p.lo),...used(p.hi)].some(l=>lanesOfReg(r).includes(l))&&exprUsesVar(expr,n))));
            const t = borrowed ? {op:reg(borrowed),width:2 as const,signed:false} : scratch(2, false, false, "ax");
            if (spills.length !== mark) reject("SS far-pointer argument requires an unspilled address register");
            emit("lea", [t.op, { ...a, width: 2 }]);
            pushWord([sreg("ss")]);
            pushWord([t.op]);
          } else if (!a.base && !a.index && hints.form !== "lea" && hintsAt(argExpr).form !== "lea") {
            pushWord([sreg("ds")]);
            pushWord([imm(a.disp)], undefined, { immWidth: 2 });
          } else {
            const t = scratch(2, false, false, "ax");
            emit("lea", [t.op, { ...a, width: 2 }]);
            pushWord([sreg("ds")]);
            pushWord([t.op]);
          }
          releaseSpills(mark); held.clear(); return;
        }
        if (argExpr.kind === "var" && arrays.has(argExpr.name)) {
          pushWord([sreg("ds")]);
          pushWord([imm(arrays.get(argExpr.name)!.address)], undefined, { immWidth: 2 });
          releaseSpills(mark); held.clear(); return;
        }
        const argType = exprType(argExpr);
        if (farParam && argType?.kind === "ptr" && argType.provenance !== "far") {
          const p = value(argExpr, 2);
          pushWord([sreg(argType.provenance)]);
          pushWord([p.op]);
          releaseSpills(mark); held.clear(); return;
        }
        const cn = constant(argExpr);
        if (cn !== undefined) {
          if (cn === 0 && hints["arg-wide-zero"] === "sub-reg") {
            const r = (hints["arg-wide-reg"] ?? "ax") as Reg16;
            if (!["ax","bx","cx","dx"].includes(r) || !contract.scratchRegs?.includes(r) ||
                reserved.has(lanesOfReg(r)[0]) || contract.rawFrameCache?.reg === r)
              reject("wide literal needs free caller-saved register");
            emit("sub", [reg(r), reg(r)]);
            pushWord([reg(r)]);
            pushWord([reg(r)]);
          } else {
            const hi = ((cn >>> 16) & 0xffff), lo = (cn & 0xffff);
            const hiS = (hi << 16) >> 16, loS = (lo << 16) >> 16;
            const shortHi = hints.push !== "word" && hiS >= -128 && hiS <= 127;
            const shortLo = hints.push !== "word" && loS >= -128 && loS <= 127;
            pushWord([shortHi ? imm(hiS) : imm(hi)], undefined, { immWidth: shortHi ? 1 : 2 });
            pushWord([shortLo ? imm(loS) : imm(lo)], undefined, { immWidth: shortLo ? 1 : 2 });
          }
          releaseSpills(mark); held.clear(); return;
        }
        evalWideToDxAx(argExpr);
        pushWord([reg("dx")]);
        pushWord([reg("ax")]);
        releaseSpills(mark); held.clear(); return;
      }
      const mark = spills.length;
      const byteLoc = hintsAt(argExpr).loc;
      const mixedByteLane = c!.layout.cleanup === "callee" && !regs.includes("cx") &&
        (zeroPair || byteLoc === "cx" || byteLoc === "cl");
      if (byteLoc === "cx" || byteLoc === "cl") {
        const t=c!.paramTypes?.[j];
        if (staging || !mixedByteLane || !t || t.kind!=="int" || typeWidthBytes(t)!==1 ||
            !contract.scratchRegs?.includes("cx") || reserved.has("cl") || held.has("cl"))
          reject("byte argument loc=cl requires a free CL on a typed callee-cleaned stack argument");
      }
      const argBytePref = hints["arg-byte-reg"] && isReg16(hints["arg-byte-reg"]) ? hints["arg-byte-reg"] as Reg16 :
        mixedByteLane && contract.scratchRegs?.includes("cx") ? "cx" : "ax";
      // Inside a call's argument push (after preserve pushed live regs), an uninitialized or clobbered/overwritten AX is free!
      const tempFreeAx = lanesOfReg("ax").some(l => reserved.has(l)) &&
        (preserve.includes("ax") || isRegDeadAfterCall("ax") || !lanesOfReg("ax").some(l => initialized.has(l)));
      const savedAxReserved = tempFreeAx ? lanesOfReg("ax").filter(l => reserved.has(l)) : [];
      const axNames = [contract.regBindings.find(b => b.reg === "ax")?.name, lexicalLocalOwners.get("ax")?.name]
        .filter((n): n is string => n !== undefined);
      if (tempFreeAx && !e.args.slice(0, j + 1).some(a => axNames.some(n => exprUsesVar(a, n)))) {
        savedAxReserved.forEach(l => reserved.delete(l));
      }
      const paramType = c!.paramTypes?.[j];
      // A prototyped C89 byte on the stack has a two-byte slot whose
      // upper lane is padding. Do not apply this to promoted/unprototyped
      // or register arguments, or to cleanup that would read the slot.
      const lowSource = argExpr.kind === "var" ? places.get(argExpr.name)?.op :
        argExpr.kind === "cast" && argExpr.operand.kind === "var" ? places.get(argExpr.operand.name)?.op : undefined;
      const directLow = lowSource?.kind === "reg8" && lowSource.reg.endsWith("l") || lowSource?.kind === "reg16" && !!REG16_LOW8[lowSource.reg];
      const freeLow = contract.scratchRegs?.some(r => REG16_LOW8[r] && !reserved.has(REG16_LOW8[r]! as RegLane) && !held.has(REG16_LOW8[r]! as RegLane));
      const simpleByte = (a: AstExpr): boolean => a.kind === "var" && !!places.get(a.name) || constant(a) !== undefined ||
        a.kind === "cast" && typeWidthBytes(a.targetType) === 1 && simpleByte(a.operand) ||
        a.kind === "call" && loadName.exec(a.callee)?.[2] === "8";
      const paddedByte = stackIdx >= 0 && !staging && !c!.unprototyped && paramType?.kind === "int" && typeWidthBytes(paramType) === 1 &&
        simpleByte(argExpr) && (directLow || freeLow || constant(argExpr) !== undefined) &&
        !hints["cleanup-pop"] && hints.cleanup !== "frame" && hints.form !== "shared-call" && hintsAt(e).form !== "shared-call" &&
        !sharedCallNodes.has(e.id) && !hints["arg-byte-zero"];
      if (paddedByte) {
        const byte = value(argExpr, 1, true, argBytePref);
        if (spills.length !== mark) reject("byte argument requires an unspilled scalar source");
        if (byteLoc === "cx" || byteLoc === "cl") {
          move({op:reg("cl"),width:1,signed:false},byte);
          Object.assign(pushWord([reg("cx")]),{byteArgumentPush:true});
        } else if (byte.op.kind === "imm") {
          const n = byte.op.value & 255;
          pushWord([imm(n)], undefined, {immWidth: n <= 127 ? 1 : 2});
        } else {
          let p = byte;
          let parent = byte.op.kind === "reg8" && byte.op.reg.endsWith("l") ? (byte.op.reg[0] + "x") as Reg16 : undefined;
          if (!parent) {
            p = scratch(1, false, true, argBytePref);
            if (spills.length !== mark || p.op.kind !== "reg8" || !p.op.reg.endsWith("l"))
              reject("byte argument requires an unspilled low-byte scratch register");
            move(p, byte);
            parent = (p.op.reg[0] + "x") as Reg16;
          }
          Object.assign(pushWord([reg(parent)]), {byteArgumentPush:true});
        }
        savedAxReserved.forEach(l => reserved.add(l));
        held.clear(); return;
      }
      if (byteLoc === "cx" || byteLoc === "cl") reject("byte argument loc=cl requires a simple padded byte argument");
      const arg = value(argExpr, 2, true, argBytePref);
      savedAxReserved.forEach(l => reserved.add(l));
      const n = arg.op.kind === "imm" ? (arg.op.value << 16) >> 16 : undefined;
      const short = n !== undefined && hints.push !== "word" && hints.imm !== "word" && n >= -128 && n <= 127;
      const rawCache = contract.rawFrameCache;
      const cached = rawCache?.scale === 1 && argExpr.kind === "var" && argExpr.name === rawCache.name &&
        arg.op.kind === "mem" && regCache.get(rawCache.reg)?.memKey === JSON.stringify(arg.op);
      if (n !== undefined && hints["arg-wide-zero"] === "sub-reg") {
        const r = (hints["arg-wide-reg"] ?? "ax") as Reg16;
        if (!["ax","bx","cx","dx"].includes(r) || !contract.scratchRegs?.includes(r) ||
            reserved.has(lanesOfReg(r)[0]) || rawCache?.reg === r) reject("wide literal requires free caller-saved register");
        emit("mov",[reg(r),imm(n & 65535)]);
        pushWord([reg(r)]);
      } else pushWord([cached ? reg(rawCache!.reg) : short ? imm(n!) : arg.op], undefined,
        n !== undefined ? {immWidth: short ? 1 : 2} : undefined);
      releaseSpills(mark);
      held.clear();
    };
    for (let j = e.args.length - 1; j >= regs.length; j--) pushArg(j);
    if (regs.length === 1) {
      const mark = spills.length;
      const dstReg = regs[0] as Reg16;
      const argExpr = e.args[0];
      const leaHint = callLea || hintsAt(argExpr).form === "lea";
      if (leaHint) {
        const offset = registerLeaOffset(0,true);
        if (offset === undefined)
          reject("form=lea requires a constant near pointer argument");
        emit("lea", [reg(dstReg), {kind:"mem", width:2, disp:offset & 65535}]);
      } else if (hints["arg-pointer-offset"] === "lea" && argExpr.kind === "binary" && (argExpr.op === "+" || argExpr.op === "-") &&
          constant(argExpr.right) !== undefined) {
        const baseVal = value(argExpr.left, 2);
        const off = constant(argExpr.right)! * (argExpr.op === "-" ? -1 : 1);
        if (baseVal.op.kind === "reg16" && ["bx", "si", "di"].includes(baseVal.op.reg)) {
          emit("lea", [reg(dstReg), { kind: "mem", base: baseVal.op.reg as "bx" | "si" | "di", disp: off, width: 2 }]);
          releaseSpills(mark);
        } else {
          const arg = value(argExpr, 2, false, dstReg);
          move({op: reg(dstReg), width: 2, signed: false}, arg);
          releaseSpills(mark);
        }
      } else {
        const arg = value(argExpr, 2, false, dstReg);
        move({op: reg(dstReg), width: 2, signed: false}, arg);
        releaseSpills(mark);
      }
    } else if (regs.length > 1) {
      const leaOffsets = regs.map((_,j)=>{
        const a=e.args[j], local = hintsAt(a).form === "lea";
        const v = registerLeaHint(j);
        // Old argument-local LEA on a BP-relative address uses the generic
        // address path below; preserve it. Other operands must be typed
        // near pointers and describe a static address.
        if (local && v === undefined) {
          const p=c!.paramTypes?.[j];
          // Frame-relative address-of already lowers directly to LEA in
          // the generic register setup path. No other undefined offset
          // can be treated as a static DS symbol.
          const frameAddress=a.kind==="addr-of" && a.target.kind==="var" &&
            (frameArrays.has(a.target.name) || places.get(a.target.name)?.op.kind==="mem" &&
             (places.get(a.target.name)!.op as MirMemOperand).base==="bp");
          if (p?.kind!=="ptr" || p.provenance==="far" || !frameAddress)
            reject("form=lea requires a near pointer address argument");
        }
        return v;
      });
      // Direct register moves when no later argument reads an earlier target register.
      const simpleDirect = regs.every((_, j) => {
        const ae = e.args[j];
        if (leaOffsets[j] !== undefined) return true;
        if (constant(ae) !== undefined) return true;
        if (ae.kind === "addr-of" && ae.target.kind === "var")
          return places.get(ae.target.name)?.op.kind === "mem" || arrays.has(ae.target.name) || frameArrays.has(ae.target.name);
        if (ae.kind !== "var") return false;
        const p = places.get(ae.name);
        if (!p || p.width !== 2) return false;
        if (p.op.kind === "mem") return true;
        if (p.op.kind === "reg16" && !regs.slice(0, j).includes(p.op.reg)) return true;
        return false;
      });
      // Stream independent byte memory loads directly into the ABI words.
      // All pending source lanes must survive each earlier destination.
      const pureOffset=(a:AstExpr):boolean=>a.kind==="var"||a.kind==="int-lit"||a.kind==="cast"&&pureOffset(a.operand)||
        a.kind==="binary"&&["+","-","&","|","*","<<"].includes(a.op)&&pureOffset(a.left)&&pureOffset(a.right);
      const byteDirect = !indirect && !!contract.rawLiveOut && regs.every((r,j)=>{
        const arg=e.args[j];
        return ["ax","bx","cx","dx"].includes(r) && arg.kind==="call" && loadName.test(arg.callee) && arg.args.length===1 &&
          typed(arg).width===1 && !typed(arg).signed && pureOffset(arg.args[0]) &&
          !e.args.slice(j+1,regs.length).some(a=>[...places].some(([name,p])=>used(p.op).some(l=>lanesOfReg(r as Reg16).includes(l))&&exprUsesVar(a,name)));
      }) && regs.every(r=>preserve.includes(r as typeof volatile[number]) || isRegDeadAfterCall(r as Reg16) || !lanesOfReg(r as Reg16).some(l=>reserved.has(l)));
      const pureSwap = !indirect && !!contract.rawLiveOut && regs.length===2 && e.args.slice(0,2).every((arg,j)=>arg.kind==="var"&&
        places.get(arg.name)?.width===2&&same(places.get(arg.name)!.op,reg(regs[1-j] as Reg16)));
      if (zeroPair) {
        // Evaluate independent nonzero register arguments before clearing
        // AX and DX so incoming values in either lane remain available.
        // Stack arguments have already been staged in ABI order.
        if (contract.flagsContract !== "dead") reject("zero-pair setup requires dead arithmetic flags");
        for (let j = 0; j < regs.length; j++) {
          const dst = regs[j] as Reg16;
          if (dst === "ax" || dst === "dx") continue;
          const src = e.args[j];
          if (!simpleDirect || regs.slice(j+1).some((r,k)=>r!=="ax"&&r!=="dx" && [...places].some(([n,p])=>
                overlap(p.op,reg(dst)) && exprUsesVar(e.args[j+1+k],n))))
            reject("zero-pair setup requires independent scalar register arguments");
          const mark = spills.length;
          const v = value(src, 2, false, dst);
          if (spills.length !== mark) reject("zero-pair setup requires an unspilled register argument");
          move({op:reg(dst),width:2,signed:false},v);
        }
        emit("sub",[reg("ax"),reg("ax")],undefined,{dir:"r"});
        emit("cwd");
      } else if (pairRequested && c.layout.stackParamCount > 0 && regs.includes("ax") && regs.includes("dx")) {
        reject("form=sub-zero on mixed register call requires AX=0 and DX=0");
      } else if (pureSwap) emit("xchg",[reg(regs[0] as Reg16),reg(regs[1] as Reg16)]);
      else if (byteDirect) {
        const temporaryProtection:RegLane[]=[];
        for(let j=0;j<regs.length;j++) {
          const dst=regs[j] as Reg16, arg=e.args[j], mark=spills.length;
          const low=REG16_LOW8[dst]!, high=REG16_HIGH8[dst]!;
          const src=value(arg,1);
          if(spills.slice(mark).some(s=>s.reg===dst))reject("byte argument staging aliases its destination spill");
          move({op:reg(low),width:1,signed:false},src);
          emit("sub",[reg(high),reg(high)]);
          releaseSpills(mark);
          for(const lane of lanesOfReg(dst))if(!protectRegs.has(lane)){protectRegs.add(lane);temporaryProtection.push(lane);}
        }
        for(const lane of temporaryProtection)protectRegs.delete(lane);
      } else if (simpleDirect) {
        // Borland commonly materializes independent address arguments before
        // the final scalar register loads (e.g. LEA BX, then MOV AX/DX). Only
        // reorder when the destination is not another argument's source.
        const positions = regs.map((_, j) => j);
        const earlyAddress = (j: number) => {
          const a = e.args[j];
          if (leaOffsets[j] === undefined && (a.kind !== "addr-of" || a.target.kind !== "var")) return false;
          return !e.args.slice(0, regs.length).some((other, k) => k !== j && other.kind === "var" &&
            places.get(other.name)?.op.kind === "reg16" &&
            same(places.get(other.name)!.op, reg(regs[j] as Reg16)));
        };
        const order = [...positions.filter(earlyAddress), ...positions.filter(j => !earlyAddress(j))];
        for (const j of order) {
          const dstReg = regs[j] as Reg16;
          const ae = e.args[j];
          // A simple scalar address has no register-dependent evaluation.
          // LEA straight into the ABI lane, rather than bouncing through AX.
          if (leaOffsets[j] !== undefined) {
            emit("lea",[reg(dstReg),{kind:"mem",width:2,disp:leaOffsets[j]! & 65535}]);
          } else if (ae.kind === "addr-of" && ae.target.kind === "var") {
            const a = address(ae.target);
            if (a.base || a.index || hintsAt(ae).form === "lea") emit("lea", [reg(dstReg), {...a, width: 2}]);
            else move({op: reg(dstReg), width: 2, signed: false}, {op: imm(a.disp), width: 2, signed:false});
          } else {
            const arg = value(ae, 2);
            move({op: reg(dstReg), width: 2, signed: false}, arg);
          }
        }
      } else {
        // Parallel register assignment without aliasing a later source.
        for (let j = regs.length - 1; j >= 0; j--) pushArg(j,true);
        for (const r of regs) role(emit("pop", [reg(r as Reg16)]),"staging",e.id);
      }
    }
    if (indirect) {
      const mark = spills.length;
      let target: MirOperand;
      if (c.farIndirect) {
        if (indirect.kind === "var") {
          const wp = widePlaces.get(indirect.name);
          if (!wp || wp.lo.kind !== "mem" || wp.hi.kind !== "mem" || wp.lo.base !== wp.hi.base || wp.lo.seg !== wp.hi.seg || wp.hi.disp !== wp.lo.disp + 2)
            reject("far indirect call requires a contiguous pointer slot");
          target = wp.lo;
        } else {
          if (farPointerForAccess(indirect)) reject("function pointer slot must be near data");
          target = {...address(indirect),width:2};
        }
      } else {
        if (farPointerForAccess(indirect)) reject("function pointer slot must be near data");
        target = place(indirect).op;
      }
      if (spills.length !== mark || (target.kind !== "mem" && target.kind !== "reg16"))
        reject("indirect target requires an unspilled word address");
      c = {...c,target}; resolvedCalls.push(c);
    }
    if (c.sameSegmentFar) emit("push", [sreg("cs")]);
    const i = emit("call", [c.target],undefined,c.farIndirect ? {farIndirect:true} : undefined);
    Object.assign(i, {callLayout: c.layout, callReturnBytes: c.returnBytes});
    role(i,"call",e.id);
    Object.assign(i,{fragmentPreserves:preserve});
    const sharedForm=[hints.form,hintsAt(e).form].find(f=>f==="shared-call"||f==="share-tail");
    if(sharedForm||sharedCallNodes.has(e.id))sharedCalls.set(i,sharedForm??"shared-call");
    const savedIndex = indexCache?.reusable && indexCache.kind === "reg" &&
      ["si", "di"].includes(indexCache.reg) && indexCache.dependencies?.every(l => l === "si" || l === "di") ? indexCache : undefined;
    clearCaches();
    indexCache = savedIndex;
    const resetHint = hints.form === "reset-sp" || hintsAt(e).form === "reset-sp";
    const canResetFrame = (hints.cleanup === "reset-frame" || resetHint) && !!contract.returnContract?.framed &&
      contract.returnContract.savedRegs.length === 0 && (contract.returnContract.localBytes ?? 0) === 0 &&
      (contract.returnContract.spilledArgBytes ?? 0) === 0 && !preserve.length && !spills.length;
    const ret = contract.returnContract;
    // A call-local return hint opts into the terminal shape. Keep the
    // statement-level return spelling's established MOV SP,BP encoding.
    const next = currentRemaining[0]?.[0];
    const terminalReturn = currentStatement?.kind === "return" && hintsAt(e).form === "reset-sp" ||
      currentStatement?.kind === "expr-stmt" && next?.kind === "return";
    const deferredCleanup = !!(resetHint && directStmtCall && terminalReturn && ret?.framed &&
      !ret.savedRegs.length && ret.frameExit !== "reset-sp-pop-bp" && !preserve.length && !spills.length &&
      c.layout.cleanup === "caller" && c.layout.stackBytes);
    if (deferredCleanup) Object.assign(i,{callDeferredCleanup:true});
    if (resetHint && !deferredCleanup && (!canResetFrame || c.layout.cleanup !== "caller" || !c.layout.stackBytes || !directStmtCall))
      reject("form=reset-sp requires a terminal caller-cleaned call before LEAVE or a direct call in an empty, unsaved BP frame");
    const sharedPop = sharedCalls.get(i)==="shared-call" && c.layout.stackBytes===2 && c.layout.cleanup==="caller" && contract.flagsContract==="dead" &&
      !before.has("cl")&&!before.has("ch")&&!preserve.includes("cx")&&
      (!lanesOfReg("cx").some(l=>reserved.has(l))||isRegDeadAfterCall("cx"))&&writableWordRegs.includes("cx");
    const cleanupPopReg = hints["cleanup-pop"] && isReg16(hints["cleanup-pop"]) &&
      writableWordRegs.includes(hints["cleanup-pop"] as Reg16) ? hints["cleanup-pop"] as Reg16 : sharedPop?"cx":undefined;
    if (c.layout.cleanup === "caller" && c.layout.stackBytes) {
      if (hints.cleanup === "frame" && contract.stackDelta === -c.layout.stackBytes &&
          contract.returnContract?.framed && !contract.returnContract.savedRegs.length && !wantResult) {
        // The caller-owned frame discards these argument words with LEAVE;
        // the verifier still requires the exact declared negative SP delta.
      } else if (deferredCleanup) {
        // The explicit ledger obligation is discharged by verified LEAVE.
      } else if (canResetFrame) emit("mov", [reg("sp"), reg("bp")]);
      else if (cleanupPopReg && c.layout.stackBytes === 2)
        role(emit("pop", [reg(cleanupPopReg)]),"cleanup");
      else emit("add", [reg("sp"), imm(c.layout.stackBytes)], undefined, {immWidth: c.layout.stackBytes <= 127 ? 1 : 2});
    }
    for (const r of volatile) lanesOfReg(r).forEach(l => initialized.delete(l));
    if (c.returnBytes) lanesOfReg(c.returnBytes === 1 ? "al" : "ax").forEach(l => initialized.add(l));
    if (c.returnBytes === 4) lanesOfReg("dx").forEach(l => initialized.add(l));
    if (cleanupPopReg && c.layout.cleanup === "caller" && c.layout.stackBytes === 2)
      lanesOfReg(cleanupPopReg).forEach(l => initialized.add(l));
    held.clear(); before.forEach(l => held.add(l));
    let result: Place | undefined;
    if (wantResult && c.returnBytes !== 4 && c.returnBytes !== 0) {
      const width = c.returnBytes;
      result = {op: reg(width === 1 ? "al" : "ax"), width, signed: c.returnType ? isSignedType(c.returnType) : true};
      if (preserve.includes("ax")) {
        const t = scratch(width); move(t, result); result = {...t, signed: result.signed};
      }
    } else if (wantResult && c.returnBytes === 4 && (preserve.includes("ax") || preserve.includes("dx")))
      reject("wide call result aliases preserved registers");
    for (const r of [...preserve].reverse()) role(emit("pop", [reg(r)]),`save:${r}`,e.id);
    return {call: c, result};
  }
  function callValue(e: Call, w: 1 | 2): Place {
    const {result} = directCall(e, true);
    if (!result) reject("call result requires matching scalar width");
    used(result.op).forEach(l => held.add(l));
    return convert(result, w);
  }
  function value(e: AstExpr, w: 1 | 2, allowIndexReuse = false, destReg?: Reg16): Place {
    if (!functionMode) return lowerValue(e, w, false, undefined);
    const before = new Set(held);
    const spillMark = spills.length;
    const result = lowerValue(e, w, allowIndexReuse, destReg);
    // If a temporary spill is no longer referenced by result.op, pop it promptly.
    while (spills.length > spillMark && !lanesOfReg(spills[spills.length - 1].reg).some(l => used(result.op).includes(l))) {
      releaseSpills(spills.length - 1);
    }
    held.clear(); before.forEach(l => held.add(l));
    for (const s of spills) lanesOfReg(s.reg).forEach(l => held.add(l));
    used(result.op).forEach(l => { if (!reserved.has(l)) held.add(l); });
    return result;
  }
  function byteProduct(e: AstExpr, w: 1 | 2, destReg?: Reg16): Place | undefined {
    if (!functionMode || e.kind !== "binary" || e.op !== "*" ||
        hints.mul && hints.mul !== "imul" || hints.form && hints.form !== "imul") return undefined;
    const byte = (x: AstExpr) => {
      if (x.kind === "cast" && typeWidthBytes(x.targetType) === 2 && typed(x.operand).width === 1) return x.operand;
      return typed(x).width === 1 ? x : undefined;
    };
    const l = byte(e.left), r = byte(e.right);
    if (!l || !r || typed(l).signed !== typed(r).signed ||
        (hints.mul === "imul" || hints.form === "imul") && !typed(l).signed) return undefined;
    const preserveAx = lanesOfReg("ax").some(l=>initialized.has(l) &&
      (held.has(l) || reserved.has(l) && currentAssignTargetReg !== "ax"));
    const a = value(l,1), b = value(r,1);
    let rhs = b;
    if (b.op.kind === "imm" || overlap(b.op,reg("al")) && !same(a.op,b.op)) {
      rhs = scratch(1,false,true,"cx",new Set([...used(a.op),...lanesOfReg("ax")])); move(rhs,b);
    }
    // Allocate any result temporary before saving AX, so its spill cannot
    // obstruct the restoration of AX after the product.
    const tmp = preserveAx ? scratch(2,false,false,destReg,new Set([...lanesOfReg("ax"),...used(a.op),...used(rhs.op)])) : undefined;
    const mark = spills.length;
    if (preserveAx) pushSpill("ax");
    move({op:reg("al"),width:1,signed:typed(l).signed},a);
    emit(typed(l).signed ? "imul" : "mul",[rhs.op]);
    const out: Place = {op:reg("ax"),width:2,signed:typed(l).signed};
    if (tmp) move(tmp,out);
    releaseSpills(mark);
    return convert(tmp ? {...tmp,signed:out.signed} : out,w,destReg);
  }
  function inputByte(e: Call, ownsAl: boolean, widenResult = false): Place {
    checkCall(e, 1);
    // IN AL modifies only AL. Saving AX around an assignment whose
    // destination is AL would restore the old value over the result.
    if (!ownsAl && (reserved.has("al") || held.has("al") ||
        widenResult && (reserved.has("ah") || held.has("ah")))) pushSpill("ax");
    const portConst = constant(e.args[0]);
    if (portConst !== undefined && portConst >= 0 && portConst <= 255) emit("in", [reg("al"), imm(portConst)]);
    else {
      const pv = value(e.args[0], 2);
      if (lanesOfReg("dx").some(l => reserved.has(l) || held.has(l)) && !same(pv.op,reg("dx"))) pushSpill("dx");
      move({op:reg("dx"),width:2,signed:false},pv);
      emit("in",[reg("al"),reg("dx")]);
    }
    held.add("al");
    return {op:reg("al"),width:1,signed:false};
  }
  /** Fixed-register operations use explicit C arguments and keep all
   * unrelated imported/lexical lanes intact. Never stage an argument by
   * overwriting one of the remaining source operands. */
  function sprint9Operation(e: Call, destinationReg?: Reg16): Place | undefined {
    const name = e.callee;
    const marked = (i: MirInst, typedIntrinsic: NonNullable<MirInst["typedIntrinsic"]>) => {
      if (i.encoding && Object.keys(i.encoding).length===0) delete (i as {encoding?:MirInst["encoding"]}).encoding;
      return Object.assign(i,{typedIntrinsic});
    };
    const wordReg = (r:Reg16): Place => ({op:reg(r),width:2,signed:false});
    const byteReg = (r:"al"): Place => ({op:reg(r),width:1,signed:false});
    const ordinary = () => {
      if (contract.memoryContract !== "ordinary") reject(name+" requires ordinary memory");
    };
    const deadFlags = () => {
      if (contract.flagsContract !== "dead") reject(name+" requires dead arithmetic flags");
    };
    const stable = (a:AstExpr):boolean => constant(a)!==undefined ||
      a.kind==="var" && places.has(a.name) ||
      a.kind==="cast" && typeWidthBytes(a.targetType)<=2 && stable(a.operand);
    const fixed = (r:Reg16):void => {
      const allowedDest = r === destinationReg && !contract.regBindings.some(b=>b.mode==="in"&&overlap(reg(b.reg),reg(r)));
      if (!allowedDest && (!contract.scratchRegs?.includes(r) ||
          lanesOfReg(r).some(l=>reserved.has(l)||held.has(l)||protectRegs.has(l))))
        reject(name+" requires free "+r.toUpperCase()+" clobber lanes");
    };
    const stage = (args:readonly AstExpr[], dsts:readonly Place[], clobbers:readonly Reg16[]):void => {
      if (!args.every(stable)) reject(name+" requires independent scalar input arguments");
      for (const r of clobbers) fixed(r);
      const mark=spills.length;
      const sources=args.map((a,j)=>value(a,dsts[j].width));
      if (spills.length!==mark) reject(name+" requires unspilled scalar input arguments");
      for (let j=0;j<dsts.length;j++) {
        if (sources.slice(j+1).some(src=>overlap(dsts[j].op,src.op)) && !same(dsts[j].op,sources[j].op))
          reject(name+" argument setup aliases a later input");
        move(dsts[j],sources[j]);
      }
    };
    if (name==="dos_set_direction_flag") {
      checkCall(e,0); marked(emit("std"),"std"); return;
    }
    if (name==="dos_int86_ax" || name==="dos_int_ax") {
      const axOnly = name === "dos_int_ax";
      checkCall(e, axOnly ? 2 : 5); ordinary(); deadFlags();
      const vector=constant(e.args[0]);
      const service = (axOnly
        ? ({0x21:"int21-ax",0x10:"int10-ax",0x16:"int16-ax",0x1a:"int1a-ax",0x33:"int33-ax"} as const)
        : ({0x21:"int21",0x10:"int10",0x16:"int16",0x1a:"int1a",0x33:"int33"} as const)
      )[vector as 0x21|0x10|0x16|0x1a|0x33];
      if (!service) reject(`${name} requires a supported constant DOS/BIOS interrupt vector`);
      const regs = axOnly ? (["ax"] as const) : (["ax","bx","cx","dx"] as const);
      stage(e.args.slice(1),regs.map(wordReg),["ax","bx","cx","dx"]);
      emit("int",[imm(vector!)],undefined,undefined,service);
      clearCaches();
      return wordReg("ax");
    }
    if (sprint9Wide.has(name) || name==="casm_stosb" || name==="casm_stosw") {
      ordinary();
      if (name==="casm_repne_scasb") {
        checkCall(e,3); deadFlags(); stage(e.args,[wordReg("di"),wordReg("cx"),byteReg("al")],["di","cx","ax","dx"]);
        marked(emit("scasb",[],undefined,{rep:"repne"}),"repne-scasb");
        emit("mov",[reg("ax"),reg("di")]); emit("mov",[reg("dx"),reg("cx")]);
        return;
      }
      if (name==="casm_lodsb") {
        checkCall(e,1); stage(e.args,[wordReg("si")],["si","ax","dx"]);
        marked(emit("lodsb"),"lodsb");
        // MOV preserves the arithmetic flags, unlike XOR AH,AH.
        emit("mov",[reg("ah"),imm(0)]); emit("mov",[reg("dx"),reg("si")]);
        return;
      }
      checkCall(e,2);
      const word=name==="casm_stosw";
      stage(e.args,[wordReg("di"),word?wordReg("ax"):byteReg("al")],["di","ax"]);
      marked(emit(word?"stosw":"stosb"),word?"stosw":"stosb");
      clearCaches(); return wordReg("di");
    }
    if (name==="casm_xchg16") {
      checkCall(e,2); ordinary();
      const a=e.args[0];
      let m:MirMemOperand;
      if (a.kind==="addr-of") {
        const t=exprType(a.target);
        if (!t || t.kind!=="int" || typeWidthBytes(t)!==2 || isSignedType(t) || farPointerForAccess(a.target))
          reject("casm_xchg16 requires a writable unsigned word target");
        m={...address(a.target),width:2};
        if ((m.seg ?? (m.base==="bp"?"ss":"ds"))!=="ds")
          reject("casm_xchg16 requires a near DS word target");
      } else {
        const t=exprType(a);
        if (t?.kind!=="ptr" || t.provenance!=="ds" || t.constPointee || t.pointee.kind!=="int" ||
            typeWidthBytes(t.pointee)!==2 || isSignedType(t.pointee))
          reject("casm_xchg16 requires a typed near unsigned word pointer");
        m={...pointerAddress(a),width:2};
      }
      // Keep the EA live across argument evaluation and the exact exchange.
      const mark=spills.length;
      const src=value(e.args[1],2);
      const t=scratch(2,false,false,destinationReg??"ax",new Set(used(m)));
      if (spills.length!==mark) reject("casm_xchg16 requires an unspilled exchange register");
      move(t,src); marked(emit("xchg",[m,t.op]),"xchg16"); clearCaches();
      return t;
    }
    const carryOp = /^casm_(adc|sbb|rcl|rcr)16$/.exec(name);
    if (carryOp) {
      const op=carryOp[1] as "adc"|"sbb"|"rcl"|"rcr";
      const rotate=op==="rcl"||op==="rcr";
      checkCall(e,rotate?2:3); deadFlags();
      const lhs=value(e.args[0],2);
      const rhs=rotate?undefined:value(e.args[1],2);
      const carry=value(e.args[rotate?1:2],2);
      const forbidden=new Set<RegLane>([...used(carry.op),...rhs?used(rhs.op):[]]);
      const t=scratch(2,false,false,destinationReg??"ax",forbidden);
      move(t,lhs);
      const avoidCarry=new Set<RegLane>([...forbidden,...used(t.op)]);
      const c=scratch(2,false,false,"cx",avoidCarry);
      move(c,carry);
      let operand=rhs?.op??imm(1);
      if (operand.kind==="sreg") {
        const tmp=scratch(2,false,false,undefined,new Set([...avoidCarry,...used(c.op)]));
        move(tmp,rhs!);operand=tmp.op;
      }
      emit("shr",[c.op,imm(1)]); // CF = caller's explicit carry bit.
      marked(emit(op,[t.op,operand]),`${op}16`);
      return t;
    }
    reject("unknown typed target intrinsic "+name);
  }

  function lowerValue(e: AstExpr, w: 1 | 2, allowIndexReuse = false, destReg?: Reg16): Place {
    if ((e.kind === "assign-expr" || e.kind === "compound-expr" || e.kind === "update-expr") && farPointerForAccess(e.target))
      reject("far writes must be explicit fragment statements");
    if (functionMode && e.kind === "assign-expr") {
      // Evaluate the RHS exactly once, then forward its converted value to
      // the enclosing expression instead of reading the destination again.
      // Only direct scalar memory is supported: a caller-saved register
      // target could otherwise be overwritten by an enclosing call's
      // preservation restore, losing the user-visible assignment.
      if (e.target.kind !== "var" || isWideExpr(e.value))
        reject("assignment expression requires direct scalar memory and a scalar value");
      const d = place(e.target);
      if (d.op.kind !== "mem" || d.op.index || (d.op.base && d.op.base !== "bp"))
        reject("assignment expression requires a writable direct frame or global scalar");
      let src:Place;
      if (d.width===2 && (hintsAt(e).form === "sub-zero" || hintsAt(e.value).form === "sub-zero") && constant(e.value)!==0) {
        src=scratch(2,false,true,destReg??"ax");
        if (!subZeroWiden(src,e.value)) reject("form=sub-zero assignment argument requires an unsigned byte source");
      } else src = value(e.value, d.width, false, destReg ?? "ax");
      if (src.op.kind === "mem" || src.op.kind === "sreg") {
        const t = scratch(d.width, false, d.width === 1, destReg ?? "ax");
        move(t,src); src = t;
      }
      move(d,src);
      knownLiterals.clear();
      return convert({...src,signed:d.signed},w,destReg);
    }
    if (functionMode && (e.kind === "compound-expr" || e.kind === "update-expr" && e.prefix)) {
      if (e.target.kind !== "var") reject("update expression requires a direct scalar target");
      const d = place(e.target);
      if (bindingFor(d)?.mode === "in") reject("update expression requires writable storage");
      const op = e.kind === "compound-expr" ? e.op.slice(0, -1) : e.op === "inc" ? "+" : "-";
      const src: Place = e.kind === "compound-expr" ? value(e.value, d.width) : {op:imm(1),width:d.width,signed:false};
      arithmetic(d, op, src);
      return convert(d, w, destReg);
    }
    const n = constant(e);
    if (n !== undefined) return { op: imm(n & (w === 1 ? 255 : 65535)), width: w, signed: typed(e).signed };
    if (e.kind === "cast") {
      const t = typed(e);
      if (functionMode && e.operand.kind === "binary" && e.operand.op === ">>" && constant(e.operand.right) === 16 && isWideExpr(e.operand.left)) {
        const wa = wideExprAddr(unwrapWideCast(e.operand.left));
        if (wa) return convert({ op: wa.hi, width: 2, signed: t.signed }, w, destReg);
        evalWideToDxAx(e.operand.left);
        return convert({ op: reg("dx"), width: 2, signed: t.signed }, w, destReg);
      }
      if (functionMode && isWideExpr(e.operand)) {
        const wa = wideExprAddr(unwrapWideCast(e.operand));
        if (wa) return convert({ op: wa.lo, width: 2, signed: t.signed }, w, destReg);
        evalWideToDxAx(e.operand);
        return convert({ op: reg("ax"), width: 2, signed: t.signed }, w, destReg);
      }
      return convert({ ...value(e.operand, t.width, allowIndexReuse, destReg), signed: t.signed }, w, destReg);
    }
    if (e.kind === "call") {
      if (sprint9Word.has(e.callee)) {
        const result=sprint9Operation(e);
        if (!result) reject("typed target intrinsic requires scalar result");
        return convert(result,w,destReg);
      }
      const p = segmentValue(e);
      if (p) return convert(p, w, destReg);
      if (e.callee === "dos_stack_pop16") {
        const tmp = scratch(2); popInto(tmp, e); return convert(tmp, w, destReg);
      }
      if (functionMode && e.callee === "dos_in8") return convert(inputByte(e,false,w===2),w,destReg);
      if (functionMode && e.callee === "dos_atomic_exchange8") {
        checkCall(e, 2);
        const targetExpr = e.args[0].kind === "addr-of" ? e.args[0].target : e.args[0];
        const m: MirMemOperand = { ...address(targetExpr), width: 1 };
        const prefReg = hints.reg && isReg16(hints.reg) ? hints.reg as Reg16 : destReg;
        const val = value(e.args[1], 1);
        const dst = scratch(1, false, true, prefReg);
        move(dst, val);
        emit("xchg", [m, dst.op]);
        return convert(dst, w, destReg);
      }
      if (functionMode) return callValue(e, w);
    }
    // Companion array pointer subtraction: &arrB[ptrA - arrA] when stride(arrA) === stride(arrB).
    if (functionMode && e.kind === "addr-of" && e.target.kind === "index" &&
        e.target.base.kind === "var" && arrays.has(e.target.base.name) &&
        e.target.index.kind === "binary" && e.target.index.op === "-" &&
        e.target.index.right.kind === "var" && arrays.has(e.target.index.right.name)) {
      const arrB = arrays.get(e.target.base.name)!;
      const arrA = arrays.get(e.target.index.right.name)!;
      if (arrB.elemStride === arrA.elemStride) {
        const ptrVal = value(e.target.index.left, 2);
        if (hints["array-layout"] === "target-base-offset" && destReg) {
          emit("mov", [reg(destReg), imm(arrB.address)]);
          const axOwner = contract.regBindings.find(b => b.reg === "ax" && b.mode !== "in");
          const axDead = axOwner && !currentRemaining.some(sl => stmtsUseVar(sl, axOwner.name));
          const t = axDead
            ? { op: reg("ax"), width: 2 as const, signed: false }
            : scratch(2, false, false, "ax", new Set(lanesOfReg(destReg)));
          move(t, ptrVal);
          emit("sub", [t.op, imm(arrA.address)]);
          emit("add", [reg(destReg), t.op]);
          return convert({ op: reg(destReg), width: 2, signed: false }, w, destReg);
        }
        const canUseDest = destReg && !overlap(reg(destReg), ptrVal.op) &&
          (destReg === currentAssignTargetReg || !lanesOfReg(destReg).some(l => reserved.has(l) || held.has(l)));
        const t = canUseDest
          ? (() => { lanesOfReg(destReg!).forEach(l => { if (!reserved.has(l)) held.add(l); }); return { op: reg(destReg!), width: 2 as const, signed: false }; })()
          : scratch(2, false, false, destReg ?? "ax");
        move(t, ptrVal);
        emit("sub", [t.op, imm(arrA.address)], undefined, t.op.kind === "reg16" && t.op.reg === "ax" ? undefined : { immWidth: 2 });
        emit("add", [t.op, imm(arrB.address)], undefined, t.op.kind === "reg16" && t.op.reg === "ax" ? undefined : { immWidth: 2 });
        return convert(t, w, destReg);
      }
    }
    if (functionMode && (e.kind === "addr-of" || e.kind === "var" && (arrays.has(e.name) || frameArrays.has(e.name)))) {
      if (e.kind === "addr-of" && farPointerForAccess(e.target))
        reject("far address-of requires a far pointer result");
      const a = address(e.kind === "addr-of" ? e.target : e);
      if (!a.base && !a.index) return convert({op: imm(a.disp), width: 2, signed: false}, w, destReg);
      const t = scratch(2, false, false, destReg ?? "ax"); emit("lea", [t.op, {...a, width: 2}]); return convert(t, w, destReg);
    }
    if (e.kind === "var" || e.kind === "index" || functionMode && (e.kind === "member" || e.kind === "deref" || e.kind === "post-deref")) {
      const p = place(e, allowIndexReuse);
      if (functionMode && !farPointerForAccess(e) && p.op.kind === "mem" && (hints.reuse === "ax" || hints.reuse === "al")) {
        const rName = hints.reuse === "al" ? "al" : "ax";
        const cached = regCache.get(rName);
        if (cached && cached.memKey === JSON.stringify(p.op) && lanesOfReg(rName).every(l => initialized.has(l))) {
          return convert({ op: reg(rName), width: cached.width, signed: p.signed }, w, destReg);
        }
      }
      let res: Place;
      if (farPointerForAccess(e) && p.op.kind === "mem") {
        // Consume the address before another operand can load ES or its base.
        // Never borrow a held operand or overwrite an enclosing assignment's
        // destination early (it can still be an input to the RHS).
        const tmp = scratch(p.width,false,p.width === 1,destReg ?? "ax",
          new Set([...held,...used(p.op)]));
        move(tmp,p);
        res = convert({...tmp,signed:p.signed}, w);
      } else res = convert(p, w, destReg);
      if (e.kind === "post-deref") {
        const ptrPlace = places.get(e.pointerName)!;
        const step = stride(exprType(e)!) || 1;
        if (step === 1) emit(e.op, [ptrPlace.op]);
        else aluImmediate(e.op === "inc" ? "add" : "sub", ptrPlace.op, imm(step));
      } else if (e.kind === "deref" && e.pointer.kind === "update-expr" && !e.pointer.prefix) {
        const ptrPlace = place(e.pointer.target);
        const step = stride(exprType(e)!) || 1;
        if (step === 1) emit(e.pointer.op, [ptrPlace.op]);
        else aluImmediate(e.pointer.op === "inc" ? "add" : "sub", ptrPlace.op, imm(step));
      }
      return res;
    }
    if (functionMode && (e.kind === "binary" && (comparisons.has(e.op) || ["&&", "||"].includes(e.op)) || e.kind === "unary" && e.op === "!")) {
      const t = scratch(w), yes = fresh(), end = fresh();
      // Reserve the destination only after condition evaluation, as it has
      // no value until the two paths assign it.
      used(t.op).forEach(l => held.delete(l));
      condition(e, yes, true);
      move(t, {op: imm(0), width: w, signed: false}); jump(end);
      start(yes); move(t, {op: imm(1), width: w, signed: false}); start(end);
      used(t.op).forEach(l => held.add(l)); return t;
    }
    if (functionMode && e.kind === "ternary") {
      // Both arms define one scratch result at the join. The condition and
      // each arm may call and spill; neither changes the incoming stack.
      const t = scratch(w, false, w === 1, destReg ?? "ax");
      const lanes = used(t.op), other = fresh(), end = fresh();
      lanes.forEach(l => held.delete(l));
      condition(e.condition, other, false);
      const initBefore = new Set(initialized), heldBefore = new Set(held);
      const mark = spills.length;
      const arm = (a: AstExpr) => {
        lanes.forEach(l => held.add(l));
        move(t, value(a, w, false, destReg));
        releaseSpills(mark);
      };
      arm(e.thenExpr);
      const initThen = new Set(initialized);
      jump(end);
      start(other);
      initialized.clear(); initBefore.forEach(l => initialized.add(l));
      held.clear(); heldBefore.forEach(l => held.add(l));
      arm(e.elseExpr);
      start(end);
      for (const l of initialized) if (!initThen.has(l)) initialized.delete(l);
      held.clear(); heldBefore.forEach(l => held.add(l)); lanes.forEach(l => held.add(l));
      return {...t, signed: typed(e).signed};
    }
    if (e.kind === "unary" && e.op !== "!") {
      // Evaluate operand FIRST so it can reuse AX without allocating a redundant outer temp!
      const inner = value(e.operand, w, allowIndexReuse, destReg ?? "ax");
      const canInPlace = (inner.op.kind === "reg16" || inner.op.kind === "reg8") && !used(inner.op).some(l => reserved.has(l));
      const tmp = canInPlace ? inner : scratch(w, false, false, destReg ?? "ax");
      if (!canInPlace) move(tmp, inner);
      emit(e.op === "-" && hints.neg !== "not-inc" ? "neg" : "not", [tmp.op]);
      if (e.op === "-" && hints.neg === "not-inc") emit("inc", [tmp.op]);
      return { ...tmp, signed: typed(e).signed };
    }
    const product = byteProduct(e,w,destReg);
    if (product) return product;
    if (e.kind === "binary" && (alu[e.op] || functionMode && ["*", "/", "%"].includes(e.op))) {
      // Right shifts need the promoted operand width before truncation.
      const width = e.op === ">>" ? 2 : w;
      const pref = (e.op === "/" || e.op === "%") ? "ax" as const : (destReg ?? "ax");
      if (functionMode) {
        if (e.op === "/" || e.op === "%") {
          const isSigned = typed(e.left).signed && typed(e.right).signed;
          const saveAx = !(destReg === "ax" || currentAssignTargetReg === "ax") && lanesOfReg("ax").some(l => (reserved.has(l) || held.has(l)) && initialized.has(l));
          const saveDx = !(e.op === "%" && !lanesOfReg("dx").some(l => reserved.has(l))) && lanesOfReg("dx").some(l => (reserved.has(l) || held.has(l)) && initialized.has(l));
          const left = value(e.left, 2, allowIndexReuse, "ax");
          const right = value(e.right, 2, true);
          let divisor = right.op;
          if (divisor.kind === "imm" || overlap(divisor, reg("ax")) || overlap(divisor, reg("dx")) || divisor.kind === "sreg") {
            const dt = scratch(2, false, false, "cx", new Set([...lanesOfReg("ax"), ...lanesOfReg("dx"), ...used(left.op)]));
            move(dt, right);
            divisor = dt.op;
          }
          if (saveAx) emit("push", [reg("ax")]);
          if (saveDx) emit("push", [reg("dx")]);
          if (!isSigned && hints["div-zero-order"] === "before-load" && !overlap(left.op, reg("dx"))) {
            emit("xor", [reg("dx"), reg("dx")]);
            move({ op: reg("ax"), width: 2, signed: false }, left);
          } else {
            move({ op: reg("ax"), width: 2, signed: isSigned }, left);
            if (isSigned) emit("cwd"); else emit("xor", [reg("dx"), reg("dx")]);
          }
          emit(isSigned ? "idiv" : "div", [divisor]);
          const resReg = e.op === "/" ? "ax" : "dx";
          let out: Place = { op: reg(resReg), width: 2, signed: typed(e).signed };
          if ((resReg === "ax" && saveAx) || (resReg === "dx" && saveDx)) {
            const t = scratch(2, false, false, destReg, new Set([...lanesOfReg("ax"), ...lanesOfReg("dx")]));
            move(t, out);
            out = { ...t, signed: typed(e).signed };
          }
          if (saveDx) emit("pop", [reg("dx")]);
          if (saveAx) emit("pop", [reg("ax")]);
          return convert(out, w, destReg);
        }
        const left = value(e.left, width, allowIndexReuse, pref);
        const right = e.op === "<<" || e.op === ">>" ? shiftSource({ op: reg("ax"), width, signed: false }, e.right) : value(e.right, width, true);
        const canInPlace = (left.op.kind === "reg16" || left.op.kind === "reg8") &&
          (!used(left.op).some(l => reserved.has(l)) || (left.op.kind === "reg16" && left.op.reg === currentAssignTargetReg)) &&
          !overlap(left.op, right.op);
        const tmp = canInPlace ? left : scratch(width, false, false, pref);
        if (!canInPlace) move(tmp, left);
        const isSigned = typed(e.left).signed && (e.op !== ">>" || typed(e.left).width !== 1) || e.op === ">>" && typed(e.left).width === 1;
        arithmetic(tmp, e.op, right, isSigned);
        return convert({ ...tmp, signed: typed(e).signed }, w, destReg);
      }
      const tmp = scratch(width); assign(tmp, e); return convert({ ...tmp, signed: typed(e).signed }, w, destReg);
    }
    return reject("unsupported fragment expression " + e.kind);
  }
  function shiftSource(d: Place, e: AstExpr): Place {
    const n = constant(e);
    if (region && n !== undefined && (!Number.isInteger(n) || n < 0 || n >= d.width * 8)) reject("invalid literal shift count");
    if (region && n === undefined && (e.kind !== "var" || places.get(e.name)?.width !== 1)) reject("variable shift requires an independent uint8 CL binding with a known in-width literal count");
    return value(e, 1);
  }
  function arithmetic(d: Place, op: string, s: Place, signed = d.signed): void {
    if (d.op.kind === "mem" && (contract.memoryContract !== "ordinary" || d.volatile)) reject("memory RMW requires nonvolatile ordinary memory");
    if (functionMode && op === "*") {
      if (d.width !== 2) reject("multiplication requires a promoted word");
      if (s.op.kind === "imm") {
        const n = s.op.value & 65535;
        if(hints.form === "shift-add" && n<2) reject("form=shift-add requires multiplier >= 2");
        if (n > 0 && Number.isInteger(Math.log2(n)) && hints.mul !== "imul" && hints.form !== "imul") {
          if (n > 1) emit("shl", [d.op, imm(Math.log2(n))]);
          return;
        }
        const t = d.op.kind === "reg16" ? d : scratch(2);
        move(t, d);
        if ((hints.mul === "shiftadd" || hints.form === "shift-add") && n >= 3) {
          emitShiftAdd((t.op as { reg: Reg16 }).reg, n, hints.form === "shift-add" ? "ax" : "cx");
        } else {
          emit("imul", [t.op, t.op, imm((n << 16) >> 16)]);
        }
        move(d, t); return;
      }
      if (hints.form === "shift-add") reject("form=shift-add requires a constant multiplier");
      const t = d.op.kind === "reg16" ? d : scratch(2);
      move(t, d);
      if (s.op.kind === "reg16" || s.op.kind === "mem") emit("imul", [t.op, s.op]);
      else reject("unsupported multiplication operand");
      move(d, t); return;
    }
    if (functionMode && (op === "/" || op === "%")) {
      if (d.width !== 2) reject("division requires a promoted word");
      const saveAx = !overlap(d.op, reg("ax")) && lanesOfReg("ax").some(l => (reserved.has(l) || held.has(l)) && initialized.has(l));
      const saveDx = !overlap(d.op, reg("dx")) && lanesOfReg("dx").some(l => (reserved.has(l) || held.has(l)) && initialized.has(l));
      const divMark = spills.length;
      // Ensure divisor is in a non-AX/DX reg16 or mem16 before clobbering AX/DX.
      let divisor = s.op;
      if (divisor.kind === "imm" || overlap(divisor, reg("ax")) || overlap(divisor, reg("dx")) || divisor.kind === "sreg") {
        const forbid = new Set<RegLane>([...lanesOfReg("ax"), ...lanesOfReg("dx"), ...used(d.op)]);
        const dt = scratch(2, false, false, "cx", forbid);
        move(dt, s);
        divisor = dt.op;
      }
      if (saveAx) emit("push", [reg("ax")]);
      if (saveDx) emit("push", [reg("dx")]);
      if (!signed && hints["div-zero-order"] === "before-load" && !overlap(d.op, reg("dx"))) {
        emit("xor", [reg("dx"), reg("dx")]);
        move({ op: reg("ax"), width: 2, signed: false }, d);
      } else {
        move({ op: reg("ax"), width: 2, signed }, d);
        if (signed) emit("cwd");
        else emit("xor", [reg("dx"), reg("dx")]);
      }
      emit(signed ? "idiv" : "div", [divisor]);
      const resReg = op === "/" ? "ax" : "dx";
      if (!overlap(d.op, reg(resReg))) {
        move(d, { op: reg(resReg), width: 2, signed });
      }
      if (saveDx) emit("pop", [reg("dx")]);
      if (saveAx) emit("pop", [reg("ax")]);
      releaseSpills(divMark);
      return;
    }
    let opcode = alu[op]; if (!opcode) reject("unsupported register arithmetic operator " + op);
    if (op === ">>" && signed) opcode = "sar";
    if (op === "<<" || op === ">>") {
      if (s.op.kind === "imm") {
        if (s.op.value < 0 || s.op.value >= d.width * 8) reject("invalid literal shift count");
        if (s.op.value) emit(opcode, [d.op, s.op]);
        return;
      }
      if (s.op.kind !== "reg8" || s.op.reg !== "cl" || overlap(d.op,s.op)) reject("variable shift requires an independent uint8 CL binding");
      if (region) {
        const b = contract.regBindings.find(b => b.reg === "cl");
        const n = b && knownLiterals.get(b.name);
        if (n === undefined || n < 0 || n >= d.width * 8) reject("variable shift requires a known in-width literal count");
      }
    }
    if (s.op.kind === "sreg" || s.op.kind === "mem" && d.op.kind === "mem") { const tmp = scratch(s.width); move(tmp, s); s = tmp; }
    if (functionMode && hints.rmw === "low" && d.op.kind === "mem" && d.width === 2 &&
        (op === "|" || op === "^") && s.op.kind === "imm" && (s.op.value & 0xff00) === 0) {
      emit(opcode, [{ ...d.op, width: 1 }, imm(s.op.value & 0xff)]);
      return;
    }
    if (functionMode && (op === "+" || op === "-") && s.op.kind === "imm" && (hints.add === "inc" || hints.add === "dec" || hints.form === "inc" || hints.form === "dec")) {
      const delta = (s.op.value * (op === "-" ? -1 : 1)) << (32 - d.width * 8) >> (32 - d.width * 8);
      const inc = hints.add === "inc" || hints.form === "inc";
      if (delta && Math.abs(delta) <= 8 && (delta > 0) === inc) {
        for (let i = 0; i < Math.abs(delta); i++) emit(inc ? "inc" : "dec", [d.op]);
        return;
      }
    }
    if (!["<<", ">>"].includes(op)) aluImmediate(opcode, d.op, s.op);
    else emit(opcode, [d.op, s.op]);
  }
  function bindingFor(p: Place) {
    return contract.regBindings.find(b => same(reg(b.reg), p.op));
  }
  function checkLiteral(e: AstExpr, d: Place): void {
    const n = constant(e);
    if (n === undefined) reject("expected integer literal or matching explicit unsigned literal cast");
    const bits = d.width * 8, mod = 2 ** bits;
    const exactCast = e.kind === "cast" && e.targetType.kind === "int" &&
      typeWidthBytes(e.targetType) === d.width && !isSignedType(e.targetType);
    if (e.kind === "cast" && !exactCast && bindingFor(d))
      reject(`register operation requires unsigned ${bits}-bit literal or exact unsigned cast`);
    if (!Number.isSafeInteger(n) || n < (d.signed ? -mod / 2 : 0) || n >= (d.signed ? mod / 2 : mod)) {
      if (bindingFor(d)) reject(`register operation requires unsigned ${bits}-bit literal or exact unsigned cast`);
      reject(`literal outside ${d.signed ? "int" : "uint"}${bits} range`);
    }
  }
  function checkSource(d: Place, e: AstExpr, arithmeticSource = false): void {
    if (!region) return;
    const b = bindingFor(d);
    if (e.kind === "call") {
      const load = loadName.exec(e.callee);
      const wordEffect = getName.test(e.callee) || e.callee === "dos_get_sp" || e.callee === "dos_stack_pop16";
      if (wordEffect && d.width !== 2) reject(d.op.kind === "mem" ? "word segment store requires matching width" : "segment read requires a word binding");
      if (load && Number(load[2]) !== d.width * 8)
        reject(d.op.kind === "sreg" ? "segment setter requires a word segment load" : "segment load and store widths must match; requires matching width");
      if (!load && !wordEffect) reject(b ? "register load requires matching width segment intrinsic" : "only direct segment-load intrinsics may supply a region store value");
      if (d.op.kind === "sreg" && (!load || Number(load[2]) !== 16) && !wordEffect) reject("segment setter requires a word segment load");
      if (load && d.op.kind === "sreg" && Number(load[2]) !== 16) reject("segment setter requires a word segment load");
      if (load && d.op.kind === "mem") {
        if (d.signed) reject("segment load requires an unsigned destination scalar");
        if (!contract.scratchRegs?.includes("ax")) reject("segment copy requires scratch-regs=ax");
        if (Object.keys(hints).some(k => !["load", "store"].includes(k))) reject("only load/store encoding hints are supported on region copies");
      }
      return;
    }
    if (e.kind === "var") {
      if (wide.has(e.name)) reject("unsupported use of a wide register binding");
      const src = places.get(e.name);
      if (b) {
        if (!src) place(e); // report missing DS contract or declaration
        if (src && (src.width !== d.width || src.signed))
          reject(src.op.kind === "mem" ? "requires a matching typed direct unsigned DS scalar" : "requires matching-width typed binding");
      } else if (d.op.kind === "mem") {
        if (!src || src.op.kind === "mem") reject("expected integer literal or matching explicit unsigned literal cast");
        if (src.width !== d.width || d.signed) reject("requires matching-width typed binding and matching typed direct unsigned DS scalar");
      }
      return;
    }
    if (constant(e) !== undefined) {
      checkLiteral(e, d);
      if (d.op.kind === "mem" && Object.keys(hints).length) reject("lowering hints are unsupported in a code region literal store");
      return;
    }
    if (arithmeticSource && b) reject(`register operation requires unsigned ${d.width * 8}-bit literal or exact unsigned cast`);
    if (d.op.kind === "mem") reject("expected integer literal or matching explicit unsigned literal cast");
  }
  // The shared form vocabulary applies to lexical initializers as well as
  // complete-function lowering. Reject illegal forms rather than silently
  // selecting an instruction with different semantics.
  // An assignment owns its destination. Select the address of a named
  // frame object directly into the word register, rather than borrowing
  // a scratch AX whose value might remain live. Only identity-width
  // conversions are transparent; a numeric value is not an address proof.
  function directFrameAddress(e: AstExpr): MirMemOperand | undefined {
    while (e.kind === "cast") {
      const t = e.targetType;
      if (typeWidthBytes(t) !== 2 || t.kind !== "int" && t.kind !== "ptr") return undefined;
      e = e.operand;
    }
    if (e.kind !== "addr-of" || e.target.kind !== "var") return undefined;
    const name = e.target.name;
    const b = contract.frameBindings?.find(b => b.name === name);
    if (b) return {kind:"mem", base:"bp", width:2, disp:b.bpOffset};
    const a = frameArrays.get(name);
    if (a) return {kind:"mem", base:"bp", width:2, disp:a.bpOffset};
    return undefined;
  }
  function initializeLexical(d: Place, e: AstExpr): void {
    const form = hints.form ?? hintsAt(e).form;
    if (form === "sub-zero" && mixedPairCall(e)) { assign(d,e); return; }
    if (form === "sub-zero" && constant(e) !== 0 && subZeroWiden(d, e)) return;
    if (form === "sub-zero" || form === "xor-zero") {
      if (constant(e) !== 0 || d.op.kind !== "reg16" && d.op.kind !== "reg8")
        reject("form=" + form + " requires a register initialized to zero");
      if (contract.flagsContract !== "dead") reject("zero form requires flags-contract=dead");
      emit(form === "sub-zero" ? "sub" : "xor", [d.op, d.op], undefined, { dir: "r" });
      return;
    }
    if (form === "lea" && e.kind !== "call" && e.kind !== "addr-of" && !directFrameAddress(e)) {
      const base = e.kind === "binary" && (e.op === "+" || e.op === "-") ? e.left : undefined;
      const offset = base && e.kind === "binary" ? constant(e.right) : undefined;
      const src = base?.kind === "var" ? places.get(base.name) : undefined;
      const disp = offset === undefined ? undefined : offset * (e.kind === "binary" && e.op === "-" ? -1 : 1);
      if (d.op.kind !== "reg16" || src?.op.kind !== "reg16" ||
          !["bx", "si", "di", "bp"].includes(src.op.reg) || base?.kind !== "var" || types.get(base.name)?.kind === "ptr" ||
          disp === undefined || !Number.isInteger(disp) || disp < -32768 || disp > 32767)
        reject("form=lea requires word scalar register plus signed displacement");
      emit("lea", [d.op, {kind: "mem", width: 2, base: src.op.reg as "bx"|"si"|"di"|"bp", disp}]);
      return;
    }
    assign(d, e);
  }
  // The explicit zero form can also describe the high lane of an unsigned
  // byte-to-word conversion. Load the byte first; the high lane may still
  // participate in the source effective address (e.g. BX from [BX+5]).
  function subZeroWiden(d: Place, e: AstExpr): boolean {
    const source = e.kind === "cast" && typeWidthBytes(e.targetType) === 2 ? e.operand : e;
    const t = typed(source);
    if (d.op.kind !== "reg16" || d.width !== 2 || !REG16_LOW8[d.op.reg] ||
        t.width !== 1 || t.signed || isWideExpr(source)) return false;
    if (contract.flagsContract !== "dead") reject("zero form requires flags-contract=dead");
    const lo = REG16_LOW8[d.op.reg]!, hi = REG16_HIGH8[d.op.reg]!;
    const src = value(source, 1, false, d.op.reg);
    move({op:reg(lo),width:1,signed:false}, src);
    emit("sub", [reg(hi), reg(hi)], undefined, {dir:"r"});
    return true;
  }
  function mixedPairCall(e:AstExpr):boolean {
    if (e.kind!=="call") return false;
    const layout=calls.get(e.callee)?.layout;
    return !!layout?.stackParamCount && layout.registers.includes("ax") && layout.registers.includes("dx");
  }
  function assign(d: Place, e: AstExpr): void {
    const destReg16 = d.op.kind === "reg16" ? d.op.reg : undefined;
    if (e.kind==="call" && sprint9Word.has(e.callee)) {
      const p=sprint9Operation(e,destReg16);
      if (!p) reject("typed target intrinsic requires scalar result");
      move(d,convert(p,d.width,destReg16)); return;
    }
    if (functionMode && (hints.form ?? hintsAt(e).form) === "sub-zero" && constant(e) !== 0 && !mixedPairCall(e)) {
      if (!subZeroWiden(d,e)) reject("form=sub-zero requires a zero literal or unsigned byte widened into a byte-addressable word register");
      return;
    }
    if (functionMode && d.width === 1 && d.op.kind === "reg8" && e.kind === "binary" && e.op === ">>" && typed(e.left).width === 1) {
      const count = constant(e.right);
      if (count !== undefined && count >= 0 && count < 8 && Number.isInteger(count)) {
        const src = value(e.left, 1);
        move(d, src);
        if (count) emit(typed(e.left).signed ? "sar" : "shr", [d.op, imm(count)]);
        return;
      }
    }
    if(functionMode&&e.kind==="call"&&e.callee==="dos_get_version") {
      checkCall(e,0);
      if(!same(d.op,reg("ax"))||contract.flagsContract!=="dead"||contract.memoryContract!=="ordinary")
        reject("DOS version service requires explicit AX word result, ordinary memory and dead flags");
      // No implicit register-save contract for interrupts: this restricted
      // intrinsic is only legal with independently available clobbered
      // caller-saved registers. AX is the explicit result binding.
      if((["bx","cx","dx"] as const).some(r=>!contract.scratchRegs?.includes(r)||
          lanesOfReg(r).some(l=>reserved.has(l)||held.has(l)||protectRegs.has(l))))
        reject("DOS version service requires free BX/CX/DX clobber lanes");
      emit("mov",[reg("ah"),imm(0x30)]);
      emit("int",[imm(0x21)],undefined,undefined,"get-version");
      return;
    }
    // Explicit ES transfer has two typed outputs: the returned far
    // offset assigned to a caller-owned EA register, and ES. This never
    // invents a pointer from an integer or silently clobbers a raw import.
    if (functionMode && e.kind==="call" && e.callee==="dos_load_es_offset") {
      checkCall(e,1);
      const arg=e.args[0];
      if (!destReg16 || !["bx","si","di"].includes(destReg16) || d.width!==2 ||
          contract.memoryContract!=="ordinary" || contract.dsContract!=="direct")
        reject("ES far transfer requires a word EA register destination and named typed far pointer");
      if ((hints.form??hintsAt(e).form)!==undefined || hints.seg!==undefined && hints.seg!=="es" && hints.seg!=="reload" &&
          !(hints.seg==="reuse" && arg.kind==="member"))
        reject("ES far transfer requires LES setup without unrelated forms");
      if (arg.kind === "member" && exprType(arg)?.kind === "ptr" && typeWidthBytes(exprType(arg)!) === 4 && farPointerForAccess(arg)) {
        // The assignment itself overwrites the destination, so it can be
        // the intermediate base too. The second LES consumes that address
        // before changing either its offset register or ES.
        const lanes = lanesOfReg(destReg16), oldBase = farBaseHint;
        const wasReserved = lanes.filter(l=>reserved.delete(l));
        const wasProtected = lanes.filter(l=>protectRegs.delete(l));
        try {
          farBaseHint = destReg16 as "bx"|"si"|"di";
          const p = packedFarWords(arg, new Set([destReg16]));
          emit("les", [d.op, p.lo]);
        } finally {
          farBaseHint = oldBase;
          wasReserved.forEach(l=>reserved.add(l));
          wasProtected.forEach(l=>protectRegs.add(l));
        }
        return;
      }
      if (arg.kind!=="var") reject("ES far transfer requires a named typed far pointer");
      const p=widePlaces.get(arg.name);
      if (!p?.isFarPtr || contract.globals?.some(g=>g.name===arg.name&&g.volatile) ||
          p.lo.kind!=="mem" || p.hi.kind!=="mem" || p.lo.width!==2 || p.hi.width!==2 ||
          p.lo.index || p.hi.index || p.lo.base!==p.hi.base || p.lo.seg!==p.hi.seg ||
          p.lo.base!=="bp" && (p.lo.base!==undefined || p.lo.disp<0 || p.lo.disp>65532) ||
          p.hi.disp!==p.lo.disp+2)
        reject("ES far transfer requires a nonvolatile contiguous typed far pointer pair");
      emit("les",[d.op,p.lo]);
      farCache={name:arg.name,base:destReg16 as "bx"|"si"|"di",lo:p.lo,hi:p.hi};
      return;
    }
    // Explicit word-pair OR exposes the real machine result to a typed
    // caller-owned destination. Read high then low with one ES base;
    // both operands must name the exact same packed scalar field.
    const orPair=packedFarOrPair(e);
    if(functionMode && orPair && d.op.kind==="reg16" && d.width===2) {
      const form=hints.form??hintsAt(e).form;
      if(form!==undefined&&form!=="or")reject("packed far word-pair OR requires form=or");
      const {lo,hi}=packedFarWords(orPair);
      if(overlap(d.op,lo)||overlap(d.op,hi))reject("packed word-pair OR destination aliases its address base");
      move(d,{op:hi,width:2,signed:false});
      emit("or",[d.op,lo]);return;
    }
    if (functionMode && (hints.form ?? hintsAt(e).form) === "moffs" && e.kind === "call" && loadName.test(e.callee)) {
      const src = segmentValue(e)!;
      if (src.width !== d.width || src.op.kind !== "mem" || src.op.base || src.op.index)
        reject("form=moffs requires a direct matching-width memory access");
      const before = hints; hints = {...hints,load:"moffs"};
      try { move(d,src); } finally { hints = before; }
      return;
    }
    if (functionMode && (same(d.op,reg("al")) || same(d.op,reg("ax")))) {
      let call = e;
      while (call.kind === "cast" && call.targetType.kind === "int" &&
          (typeWidthBytes(call.targetType) === 1 && !isSignedType(call.targetType) || typeWidthBytes(call.targetType) === 2))
        call = call.operand;
      if (call.kind === "call" && call.callee === "dos_in8" && hints.form === undefined && hintsAt(e).form === undefined) {
        inputByte(call,true);
        if (d.width === 2) emit("sub",[reg("ah"),reg("ah")]);
        return;
      }
    }
    if (functionMode && d.width === 2 && d.op.kind === "reg16") {
      const frameAddress = directFrameAddress(e), form = hints.form ?? hintsAt(e).form;
      if (frameAddress && (form === undefined || form === "lea")) { emit("lea", [d.op, frameAddress]); return; }
    }
    if (region && e.kind === "cast" && e.targetType.kind === "int" && !isSignedType(e.targetType) && typeWidthBytes(e.targetType) === 2 && d.width === 2 && d.op.kind === "reg16" && e.operand.kind === "binary" && ["+", "-"].includes(e.operand.op) && constant(e) === undefined) {
      const p = segmentMemory("ds", e, 2); emit("lea", [d.op, p.op]); return;
    }
    if (region && d.op.kind === "mem" && e.kind === "binary") reject("expected integer literal or matching explicit unsigned literal cast");
    if (region && (e.kind === "var" || e.kind === "call" || constant(e) !== undefined)) checkSource(d, e);
    if (region && e.kind === "var" && bindingFor(d)?.name === e.name) { emit("mov", [d.op, d.op]); return; }
    if (e.kind === "call" && e.callee === "dos_stack_pop16" && d.width === 2) {
      popInto(d, e); return;
    }
    if (d.op.kind === "sreg") { move(d, value(e, 2)); return; }
    if (functionMode && hints.zero === "reuse" && constant(e) === 0 && d.op.kind === "mem") {
      const acc = d.width === 1 ? "al" : "ax";
      const cached = regCache.get("ax");
      if (cached?.zero && lanesOfReg("ax").every(l => initialized.has(l))) {
        emit("mov", [d.op, reg(acc)]);
        return;
      }
    }
    if (functionMode && hints.zero === "clear" && constant(e) === 0) {
      const t = d.op.kind === "reg16" || d.op.kind === "reg8" ? d : scratch(d.width, false, false, "ax");
      emit("sub", [t.op, t.op]);
      if (t.op.kind === "reg16" && t.op.reg === "ax") regCache.set("ax", { reg: "ax", width: 2, zero: true });
      move(d, t); return;
    }
    if (hints.zero === "xor") {
      if (constant(e) !== 0 || (!functionMode && !["reg8", "reg16"].includes(d.op.kind))) reject("xor zero encoding requires a literal zero assignment");
      if (contract.flagsContract !== "dead") reject("xor zero encoding requires flags-contract=dead");
      if (d.op.kind === "mem") {
        const t = scratch(2, false, false, "ax");
        emit("xor", [t.op, t.op], undefined, { dir: hints.arith === "rm" ? "rm" : "r" });
        if (t.op.kind === "reg16" && t.op.reg === "ax") regCache.set("ax", { reg: "ax", width: 2, zero: true });
        move(d, d.width === 1 ? { op: reg(REG16_LOW8[(t.op as { reg: Reg16 }).reg]!), width: 1, signed: false } : t);
        return;
      }
      emit("xor", [d.op, d.op], undefined, { dir: hints.arith === "rm" ? "rm" : "r" });
      if (functionMode && d.op.kind === "reg16" && d.op.reg === "ax") regCache.set("ax", { reg: "ax", width: 2, zero: true });
      return;
    }
    // On the 286 the low word of an unsigned 32-bit literal shift with a
    // five-bit count is exactly a word SHL using CL. The explicit narrowing
    // and mask make the C operation defined even for counts 16..31.
    if (functionMode && d.op.kind === "reg16" && d.op.reg !== "cx" &&
        e.kind === "cast" && typeWidthBytes(e.targetType) === 2 &&
        e.operand.kind === "binary" && e.operand.op === "<<" &&
        e.operand.left.kind === "cast" && typeWidthBytes(e.operand.left.targetType) === 4 &&
        !isSignedType(e.operand.left.targetType) && constant(e.operand.left.operand) !== undefined &&
        e.operand.right.kind === "binary" && e.operand.right.op === "&" &&
        constant(e.operand.right.right) === 31 &&
        contract.scratchRegs?.includes("cx") && !lanesOfReg("cx").some(l => reserved.has(l) || held.has(l))) {
      const count = value(e.operand.right.left,1,false,"cx");
      move({op:reg("cl"),width:1,signed:false},count);
      emit("mov",[d.op,imm(constant(e.operand.left.operand)! & 65535)]);
      emit("shl",[d.op,reg("cl")]);
      return;
    }
    // Byte-swap idiom: x = (uint16_t)((x << 8) | (x >> 8)) -> xchg lo8, hi8
    if (functionMode && d.op.kind === "reg16" && REG16_LOW8[d.op.reg]) {
      const inner = e.kind === "cast" && typeWidthBytes(e.targetType) === 2 ? e.operand : e;
      if (inner.kind === "binary" && inner.op === "|") {
        const isSh = (x: AstExpr, op: "<<" | ">>") => x.kind === "binary" && x.op === op && constant(x.right) === 8 &&
          x.left.kind === "var" && same(place(x.left).op, d.op);
        if ((isSh(inner.left, "<<") && isSh(inner.right, ">>")) || (isSh(inner.left, ">>") && isSh(inner.right, "<<"))) {
          emit("xchg", [reg(REG16_LOW8[d.op.reg]!), reg(REG16_HIGH8[d.op.reg]!)]);
          return;
        }
      }
    }
    if (e.kind === "binary" && e.op === "-" && constant(e.left) === 65535 &&
        e.right.kind === "var" && same(place(e.right).op, d.op) && d.width === 2) {
      emit("not", [d.op]); return;
    }
    const imulForm = hints.form ?? hintsAt(e).form;
    if (functionMode && imulForm === "imul" && d.op.kind === "reg16" && d.width === 2 &&
        e.kind === "binary" && e.op === "*" && !isWideExpr(e)) {
      const leftConstant = constant(e.left), rightConstant = constant(e.right);
      const factor = rightConstant ?? leftConstant;
      if (factor !== undefined) {
        const src = value(rightConstant !== undefined ? e.left : e.right, 2, false, destReg16);
        if (src.op.kind === "mem" || src.op.kind === "reg16") {
          emit("imul", [d.op, src.op, imm((factor << 16) >> 16)]);
          return;
        }
      }
    }
    const product = byteProduct(e,d.width,destReg16);
    if (product) { move(d,product); return; }
    if (e.kind === "binary" && (alu[e.op] || functionMode && ["*", "/", "%"].includes(e.op)) && !(e.op === ">>" && d.width === 1)) {
      if (region && !["<<", ">>"].includes(e.op)) {
        if (e.left.kind !== "var" || !same(place(e.left).op,d.op)) reject(`register operation requires unsigned ${d.width * 8}-bit literal or exact unsigned cast`);
        checkSource(d,e.right,true);
      }
      if (functionMode && (e.op === "/" || e.op === "%")) {
        const left = value(e.left, d.width, false, "ax");
        const right = value(e.right, d.width, true);
        // A DX-pinned remainder is born in DX, but the dividend belongs
        // in AX. Avoid first copying it into the destination register.
        if (e.op === "%" && hints.loc === "dx" && d.op.kind === "reg16" && d.op.reg === "dx" &&
            d.width === 2 && right.op.kind === "imm" &&
            ["ax","cx"].every(r => contract.scratchRegs?.includes(r as Reg16) &&
              !lanesOfReg(r as Reg16).some(l => reserved.has(l) || held.has(l))) &&
            (left.op.kind === "mem" && !left.op.base && !left.op.index || left.op.kind === "imm")) {
          const signed = typed(e.left).signed && typed(e.right).signed;
          move({op:reg("ax"),width:2,signed},left);
          move({op:reg("cx"),width:2,signed},right);
          if (signed) emit("cwd"); else emit("sub",[reg("dx"),reg("dx")]);
          emit(signed ? "idiv" : "div",[reg("cx")]);
          return;
        }
        const direct = d.op.kind === "reg16" && (same(d.op, left.op) || !overlap(d.op, right.op));
        const reuseLeft = !direct && left.op.kind === "reg16" && !used(left.op).some(l => reserved.has(l)) && !overlap(left.op, right.op);
        const t = direct ? d : reuseLeft ? left : scratch(d.width, false, false, "ax");
        move(t, left); arithmetic(t, e.op, right, typed(e.left).signed && typed(e.right).signed);
        move(d, t); return;
      }
      const left = value(e.left, d.width, false, destReg16 ?? "ax"), right = e.op === "<<" || e.op === ">>" ? shiftSource(d,e.right) : value(e.right,d.width, true);
      // A copy into d must not destroy a still-needed RHS or its address.
      const direct = (d.op.kind === "reg16" || d.op.kind === "reg8") && (same(d.op, left.op) || !overlap(d.op, right.op));
      const reuseLeft = functionMode && !direct && (left.op.kind === "reg16" || left.op.kind === "reg8") &&
        !used(left.op).some(l => reserved.has(l)) && !overlap(left.op, right.op);
      const t = direct ? d : reuseLeft ? left : scratch(d.width, false, false, destReg16 ?? "ax");
      move(t, left); arithmetic(t, e.op, right, typed(e.left).signed && (e.op !== ">>" || typed(e.left).width !== 1) || e.op === ">>" && typed(e.left).width === 1);
      move(d, t); return;
    }
    if (e.kind === "unary" && e.op !== "!" && constant(e) === undefined) {
      if (functionMode) {
        if ((d.op.kind === "reg16" || d.op.kind === "reg8") && e.operand.kind === "binary") {
          assign(d, e.operand);
          emit(e.op === "-" && hints.neg !== "not-inc" ? "neg" : "not", [d.op]);
          if (e.op === "-" && hints.neg === "not-inc") emit("inc", [d.op]);
          return;
        }
        const inner = value(e.operand, d.width, false, destReg16 ?? "ax");
        const canInPlace = (d.op.kind === "reg16" || d.op.kind === "reg8")
          ? true
          : (inner.op.kind === "reg16" || inner.op.kind === "reg8") && !used(inner.op).some(l => reserved.has(l));
        const t = (d.op.kind === "reg16" || d.op.kind === "reg8") ? d : canInPlace ? inner : scratch(d.width, false, false, "ax");
        move(t, inner);
        emit(e.op === "-" && hints.neg !== "not-inc" ? "neg" : "not", [t.op]);
        if (e.op === "-" && hints.neg === "not-inc") emit("inc", [t.op]);
        move(d, t); return;
      }
      const t = d.op.kind === "mem" ? scratch(d.width, false, false, "ax") : d;
      move(t, value(e.operand, d.width, false, t.op.kind === "reg16" ? t.op.reg : undefined));
      emit(e.op === "-" && hints.neg !== "not-inc" ? "neg" : "not", [t.op]);
      if (e.op === "-" && hints.neg === "not-inc") emit("inc", [t.op]);
      move(d, t); return;
    }
    if (functionMode && d.op.kind === "mem" && hints.store === "reg") {
      const src = value(e, d.width);
      if (src.op.kind === "reg16" || src.op.kind === "reg8") { move(d, src); return; }
      const t = scratch(d.width, false, false, "ax", new Set(used(d.op))); move(t, src); move(d, t); return;
    }
    if (functionMode && d.op.kind === "mem" && hints.store === "moffs") {
      const src = value(e, d.width, false, "ax");
      if (src.op.kind === "reg16" && src.op.reg === "ax" || src.op.kind === "reg8" && src.op.reg === "al") {
        move(d, src); return;
      }
      move(d, src); return;
    }
    move(d, value(e, d.width, false, destReg16));
  }
  function wideOp(dst: string, op: string, expr: AstExpr): void {
    const d = wide.get(dst)!;
    const pair = (e: AstExpr): [MirOperand, MirOperand] => {
      const n = constant(e);
      if (n !== undefined) return [imm(n & 65535), imm((n >>> 16) & 65535)];
      if (functionMode) { const p = wideExprAddr(e); if (p) return [p.lo,p.hi]; }
      const r = e.kind === "var" ? wide.get(e.name) : undefined;
      if (!r) return reject("wide operation requires a matching typed uint32 register binding or constant");
      return [reg(r.loReg), reg(r.hiReg)];
    };
    const lo = reg(d.loReg), hi = reg(d.hiReg);
    if (d.mode === "in") reject("wide register binding is read-only");
    if (op === "=" && expr.kind === "binary" && expr.left.kind === "var" && expr.left.name === dst) { wideOp(dst, expr.op, expr.right); return; }
    if (op === "<<" || op === ">>") {
      const n = constant(expr);
      if (n === undefined || !Number.isInteger(n) || n < 0 || n > 31) reject("wide region shift requires a literal integer count in 0..31");
      if (hints.shift && hints.shift !== "bit-pairs") reject("wide shift requires shift=bit-pairs");
      for (let j = 0; j < n; j++) {
        emit(op === "<<" ? "shl" : d.signed ? "sar" : "shr", [op === "<<" ? lo : hi, imm(1)]);
        emit(op === "<<" ? "rcl" : "rcr", [op === "<<" ? hi : lo, imm(1)]);
      }
      return;
    }
    if (op === "=" && expr.kind === "binary" && ["+", "-"].includes(expr.op)) {
      const rhs = pair(expr.right);
      if (rhs.some(r => overlap(r, lo) || overlap(r, hi)) && !(expr.left.kind === "var" && expr.left.name === dst))
        reject("wide assignment aliases RHS");
      wideOp(dst, "=", expr.left); wideOp(dst, expr.op, expr.right); return;
    }
    const [l, h] = pair(expr);
    if (hints["wide-order"] && !["high-low","low-high"].includes(hints["wide-order"])) reject("wide-order must be low-high or high-low");
    if (op === "=") {
      const pairs = hints["wide-order"] === "high-low" ? [[hi, h], [lo, l]] : [[lo, l], [hi, h]];
      for (const [d, s] of pairs) if (!same(d, s)) emit("mov", [d, s], undefined, hints.move ? {dir: hints.move === "rm" ? "rm" : "r"} : undefined);
    } else if (op === "+" || op === "-") {
      aluImmediate(op === "+" ? "add" : "sub", lo, l, hints["imm-low"]);
      aluImmediate(op === "+" ? "adc" : "sbb", hi, h, hints["imm-high"]);
    }
    else if (["&","^","|"].includes(op)) {
      const pairs = hints["wide-order"] === "high-low" ? [[hi,h,hints["imm-high"]],[lo,l,hints["imm-low"]]] as const : [[lo,l,hints["imm-low"]],[hi,h,hints["imm-high"]]] as const;
      for (const [d,s,hint] of pairs) aluImmediate(alu[op], d, s, hint);
    } else reject("unsupported wide operator " + op);
  }
  // A four-byte packed member is one object, not two independently
  // evaluated pointers. Keep one ES/base proof throughout both reads.
  // Do not route this through the general wide expression evaluator:
  // evaluating a second far operand could invalidate the selected base.
  function packedFarMember(e: AstExpr): e is Extract<AstExpr, {kind:"member"}> {
    if (e.kind !== "member" || !farPointerForAccess(e)) return false;
    const f = field(e);
    return !!f && f.type.kind === "int" && typeWidthBytes(f.type) === 4;
  }
  function packedFarOrPair(e:AstExpr):Extract<AstExpr,{kind:"member"}>|undefined {
    if(e.kind!=="binary"||e.op!=="|")return undefined;
    const cast=(x:AstExpr)=>x.kind==="cast"&&x.targetType.kind==="int"&&typeWidthBytes(x.targetType)===2?x.operand:undefined;
    const h=cast(e.left),l=cast(e.right);
    if(h?.kind!=="binary"||h.op!==">>"||constant(h.right)!==16||!packedFarMember(h.left)||!l||!packedFarMember(l))return undefined;
    if(h.left.base.kind!=="var"||l.base.kind!=="var"||h.left.base.name!==l.base.name||h.left.field!==l.field||
        !h.left.viaPointer||!l.viaPointer)return undefined;
    const name=h.left.base.name;
    if(contract.globals?.some(g=>g.name===name&&g.volatile))
      reject("packed word-pair OR requires a nonvolatile pointer source");
    return h.left;
  }
  function packedFarWords(e: Extract<AstExpr, {kind:"member"}>, deadBases?: ReadonlySet<Reg16>): {lo:MirMemOperand;hi:MirMemOperand} {
    if (!e.viaPointer || e.base.kind !== "var") reject("packed far member requires a named typed far struct pointer");
    const t = exprType(e.base), f = field(e)!;
    if (t?.kind !== "ptr" || t.provenance !== "far" || t.pointee.kind !== "struct")
      reject("packed far member requires a typed far struct pointer");
    const struct = structs.get(t.pointee.name);
    // A valid C object fits in its segment. Reject impossible layouts or
    // wrapping displacements instead of manufacturing adjacent word EAs.
    if (!struct || !Number.isSafeInteger(struct.size) || struct.size <= 0 || struct.size > 65536 ||
        !Number.isSafeInteger(f.offset) || f.offset < 0 || f.offset + 4 > struct.size ||
        f.arrayCount !== undefined || f.elemStride !== undefined)
      reject("packed far field must fit within its declared 64 KiB object");
    if (hints.seg === "ds") reject("packed far field requires ES; scoped LDS supports one scalar access");
    const volatile=contract.globals?.some(g=>g.name===(e.base as Extract<AstExpr,{kind:"var"}>).name&&g.volatile);
    if(volatile&&hints.seg==="reuse")reject("volatile far pointer cannot reuse ES/base");
    const before=hints;
    if(volatile)hints={...hints,seg:"reload"};
    try {
      const a=farPointerAddress(e.base,deadBases);
      return {lo:{...a,width:2,disp:f.offset},hi:{...a,width:2,disp:f.offset+2}};
    } finally { hints=before; }

  }
  function packedFarZeroTest(e: Extract<AstExpr, {kind:"member"}>, target: string, cc: ConditionCode): void {
    if (hints.form !== undefined && hints.form !== "or") reject("packed far null test requires form=or");
    const mark=spills.length, incoming=new Set(held);
    // The proof includes the complete source-CFG statement and all raw
    // output obligations. Opaque successors conservatively demand every
    // imported lane and therefore prevent borrowing.
    const live=currentStatement&&rawFlow.statements.get(currentStatement.id);
    const dead=new Set<Reg16>(),borrowed=new Set<RegLane>();
    if(contract.rawLiveOut&&live)for(const r of ["bx","si","di","ax","cx","dx"] as const) {
      const binding=contract.regBindings.find(b=>b.reg===r&&b.width===2&&b.mode!=="in"&&contract.rawRegisterImports?.includes(b.name));
      if(!binding||lanesOfReg(r).some(l=>live.has(l)||held.has(l)||protectRegs.has(l)))continue;
      dead.add(r);
      for(const l of lanesOfReg(r))if(reserved.delete(l))borrowed.add(l);
    }
    const {lo,hi}=packedFarWords(e,dead);
    const forbidden=new Set([...used(lo),...used(hi)]);
    const dreg=(["ax","bx","cx","dx","si","di"] as const).find(r=>(dead.has(r)||contract.scratchRegs?.includes(r))&&
      lanesOfReg(r).every(l=>!forbidden.has(l)&&!reserved.has(l)&&!held.has(l)&&!protectRegs.has(l)));
    const tmp=dreg?{op:reg(dreg),width:2 as const,signed:false}:scratch(2,false,false,"ax",forbidden);
    move(tmp,{op:hi,width:2,signed:false});
    emit("or",[tmp.op,lo]);
    releaseSpills(mark);
    borrowed.forEach(l=>reserved.add(l));
    jump(target,cc,branchHint("branch"));start();
    held.clear();incoming.forEach(l=>held.add(l));
  }
  function condition(e: AstExpr, target: string, sense: boolean): void {
    if (region && contract.flagsContract !== "dead") reject("region conditional requires flags-contract=dead");
    if (region && e.kind === "binary" && ["&&","||"].includes(e.op)) reject("region conditional requires a simple comparison");
    if (region && (e.kind === "var" && wide.has(e.name) || e.kind === "binary" && [e.left,e.right].some(v => v.kind === "var" && wide.has(v.name)))) reject("wide register binding conditions are not supported");
    if (e.kind === "unary" && e.op === "!") { condition(e.operand, target, !sense); return; }
    if (e.kind === "binary" && (e.op === "&&" || e.op === "||")) {
      const matching = (e.op === "||") === sense, end = matching ? target : fresh();
      const savedHints = hints;
      const lh = hintsAt(e.left), rh = hintsAt(e.right);
      if (Object.keys(lh).length) hints = { ...savedHints, ...lh };
      condition(e.left, end, e.op === "||");
      hints = Object.keys(rh).length ? { ...savedHints, ...rh } : savedHints;
      condition(e.right, target, sense);
      hints = savedHints;
      if (!matching) start(end); return;
    }
    const condHints = hintsAt(e);
    if (functionMode && Object.keys(condHints).length) hints = { ...hints, ...condHints };
    if (functionMode && e.kind === "binary" && comparisons.has(e.op) &&
        (packedFarMember(e.left) || packedFarMember(e.right))) {
      const member = packedFarMember(e.left) ? e.left : e.right;
      const other = member === e.left ? e.right : e.left;
      if (!packedFarMember(member) || !["==","!="].includes(e.op) || constant(other) !== 0)
        reject("packed far member currently supports only equality with zero");
      const cc: ConditionCode = e.op === "==" ? "e" : "ne";
      packedFarZeroTest(member,target,sense ? cc : invertCc(cc)); return;
    }
    if (functionMode && packedFarMember(e)) {
      packedFarZeroTest(e,target,sense ? "ne" : "e"); return;
    }
    if (functionMode && e.kind === "binary" && comparisons.has(e.op) && (isWideExpr(e.left) || isWideExpr(e.right))) {
      wideCondition(e, target, sense);
      return;
    }
    const incoming = new Set(held);
    const condMark = spills.length;
    const comparison = e.kind === "binary" && comparisons.has(e.op);
    const l = comparison ? e.left : e, r = comparison ? e.right : undefined;
    // cmp=dec chain: if (v == 1) ... if (v == 2) ... when AX already holds v (or v - k)
    if (functionMode && hints.cmp === "dec" && comparison && (e.op === "==" || e.op === "!=") &&
        l.kind === "var" && r !== undefined && constant(r) !== undefined) {
      const want = constant(r)!;
      const p = places.get(l.name);
      const cached = p?.op.kind === "mem" ? regCache.get("ax") : undefined;
      const curDelta = decCmpCache && decCmpCache.varName === l.name ? decCmpCache.delta
        : cached && cached.memKey === JSON.stringify(p!.op) && lanesOfReg("ax").every(x => initialized.has(x)) ? 0 : undefined;
      if (curDelta !== undefined && want === curDelta + 1) {
        emit("dec", [reg("ax")]);
        const nextDelta = want;
        const cc: ConditionCode = e.op === "==" ? "e" : "ne";
        releaseSpills(condMark);
        jump(target, sense ? cc : invertCc(cc), branchHint("branch"));
        start();
        decCmpCache = { reg: "ax", varName: l.name, delta: nextDelta };
        held.clear(); incoming.forEach(x => held.add(x));
        return;
      }
    }
    const lt = typed(l), rt = r ? typed(r) : lt;
    // A masked zero test needs neither a temporary nor C's promoted word
    // arithmetic when the original operand is an unsigned byte (or 16-bit with cmp=test).
    if ((!r || constant(r) === 0 && e.kind === "binary" && ["==", "!="].includes(e.op)) &&
        l.kind === "binary" && l.op === "&") {
      const t = typed(l.left), mask = constant(l.right);
      if (functionMode && mask === undefined && l.left.kind === "var" && l.right.kind === "var" &&
          places.get(l.left.name)?.op.kind === "reg16" && places.get(l.right.name)?.op.kind === "reg16") {
        const a = places.get(l.left.name)!, b = places.get(l.right.name)!;
        emit("test",[a.op,b.op]);
        const cc = r && e.kind === "binary" && e.op === "==" ? "e" : "ne";
        releaseSpills(condMark);
        jump(target,sense ? cc : invertCc(cc),branchHint("branch"));
        start(); held.clear(); incoming.forEach(l => held.add(l)); return;
      }
      if (mask !== undefined && t.width === 1 && (!t.signed || functionMode && (hints.cmp === "test" || hints.form === "test") && (mask & 0xff00) === 0) && mask >= 0 && mask <= 65535) {
        const a = value(l.left, 1);
        if (a.op.kind !== "imm") {
          emit("test", [a.op, imm(mask & 255)]);
          const cc = r && e.kind === "binary" && e.op === "==" ? "e" : "ne";
          releaseSpills(condMark);
          jump(target, sense ? cc : invertCc(cc), branchHint("branch") ?? (region ? "short" : undefined)); start(); held.clear(); incoming.forEach(l => held.add(l)); return;
        }
      }
      if (functionMode && (hints.cmp === "test" || hints.form === "test" || hints.form === "imm16" || (!hints.cmp && !hints.form)) &&
          mask !== undefined && (t.width === 2 || t.width === 1 && t.signed && hints.form === "test") && mask >= -32768 && mask <= 65535) {
        const a = value(l.left, 2);
        if (a.op.kind !== "imm") {
          if (hints.form === "imm16") aluImmediate("test", a.op, imm(mask & 0xffff));
          else emit("test", [a.op, imm(mask & 0xffff)]);
          const cc = r && e.kind === "binary" && e.op === "==" ? "e" : "ne";
          releaseSpills(condMark);
          jump(target, sense ? cc : invertCc(cc), branchHint("branch")); start(); held.clear(); incoming.forEach(l => held.add(l)); return;
        }
      }
    }
    const rn = r ? constant(r) : undefined;
    const sameWidthByte = functionMode && !!r && lt.width === 1 && rt.width === 1 &&
      lt.signed === rt.signed;
    const narrow = !!r && lt.width === 1 && (sameWidthByte || (rn !== undefined &&
      (lt.signed ? rt.signed && rn >= -128 && rn <= 127 : rn >= 0 && rn <= 255)));
    const w = functionMode && hints.cmp === "or8" ? 1 : (r && !narrow ? 2 : lt.width);
    let a: Place, b: Place;
    // For cmp=mem8 / cmp=mem16 with mem vs mem, load RHS into AL/AX first.
    if (functionMode && r && ((w === 1 && (hints.cmp === "mem8" || sameWidthByte)) || (w === 2 && hints.cmp === "mem16")) &&
        ["index", "member", "deref"].includes(l.kind) && r.kind !== "int-lit" && constant(r) === undefined) {
      b = value(r, w);
      if (b.op.kind === "mem") {
        const prevB = b.op;
        const tb = scratch(w, false, w === 1, "ax");
        move(tb, b);
        used(prevB).forEach(x => { if (!reserved.has(x) && !used(tb.op).includes(x)) held.delete(x); });
        b = tb;
      }
      a = value(l, w);
    } else {
      a = value(l, w);
      b = r ? value(r, w) : { op: imm(0), width: w as 1 | 2, signed: false };
    }
    if (functionMode && a.op.kind === "mem" && (hints.reuse === "ax" || hints.reuse === "al" || hints.cmp === "al8")) {
      const rName = (hints.reuse === "al" || hints.cmp === "al8" || w === 1) ? "al" : "ax";
      const cached = regCache.get(rName);
      if (cached && cached.memKey === JSON.stringify(a.op) && lanesOfReg(rName).every(x => initialized.has(x))) {
        a = { op: reg(rName), width: w as 1 | 2, signed: a.signed };
      }
    }
    if (b.op.kind === "sreg") { const t = scratch(w); move(t, b); b = t; }
    if (a.op.kind === "sreg" || a.op.kind === "imm" || a.op.kind === "mem" && b.op.kind === "mem") { const t = scratch(w); move(t, a); a = t; }
    if (functionMode && (hints.cmp === "or" || hints.cmp === "or8") && a.op.kind === "mem" && b.op.kind === "imm" && b.op.value === 0) {
      const t = scratch(w); move(t, a); a = t;
    }
    const isSignedCmp = comparison ? (narrow ? lt.signed : (lt.width === 1 || lt.signed) && (rt.width === 1 || rt.signed)) : false;
    // The last instruction must have set flags for the entire value. The
    // arithmetic OF/CF bits cannot stand in for comparison-with-zero flags.
    const lastInst = blocks[blocks.length - 1].insts.at(-1);
    const comparisonOp = comparison ? e.op as CmpOp : "!=";
    const explicitUpdate = l.kind === "compound-expr" || l.kind === "update-expr" && l.prefix;
    // Keep ordinary assignment/declaration comparison layouts: unlike
    // an explicit RMW, their original form may require an independent test.
    // For a separated signed > / <= test, retain the established single
    // comparison-and-branch layout rather than replacing it by two jumps.
    const precedingRmw = !(isSignedCmp && (comparisonOp === ">" || comparisonOp === "<=")) &&
      !hints.cmp && !hints.form && (priorStatement?.kind === "compound" || priorStatement?.kind === "update") &&
      l.kind === "var" && priorStatement.target.kind === "var" && priorStatement.target.name === l.name;
    const arithmeticResult = (explicitUpdate || precedingRmw) && lastInst && ["add", "sub", "inc", "dec"].includes(lastInst.op);
    const logicalResult = lastInst && ["or", "and", "xor"].includes(lastInst.op);
    const alreadySetZeroFlags = functionMode && (explicitUpdate || !["imm16","imm8"].includes(hints.form ?? "")) && b.op.kind === "imm" && b.op.value === 0 &&
      (!comparison || comparisonOp === "==" || comparisonOp === "!=" || isSignedCmp || (arithmeticResult || logicalResult) && (comparisonOp === ">" || comparisonOp === "<=")) &&
      (a.op.kind === "reg8" || a.op.kind === "reg16" || (explicitUpdate || precedingRmw) && a.op.kind === "mem") &&
      (arithmeticResult || logicalResult) && same(lastInst!.operands[0], a.op);
    const direction = hints.form === "dir-r" || hints.form === "dir-rm" ? hints.form : undefined;
    if (direction) {
      aluImmediate("cmp",a.op,b.op); applyDirection(blocks.at(-1)!.insts.at(-1),direction);
      releaseSpills(condMark); jump(target,sense?cmpOpToCc(comparisonOp,isSignedCmp):invertCc(cmpOpToCc(comparisonOp,isSignedCmp)),branchHint("branch"));
      start(); held.clear(); incoming.forEach(l=>held.add(l)); return;
    }
    if (alreadySetZeroFlags && arithmeticResult && isSignedCmp && ["<", ">=", ">", "<="].includes(comparisonOp)) {
      releaseSpills(condMark);
      const bw = branchHint("branch");
      const op = sense ? comparisonOp : ({"<":">=", ">=":"<", ">":"<=", "<=":">"} as const)[comparisonOp as "<"|">="|">"|"<="];
      if (op === "<" || op === ">=") jump(target, op === "<" ? "s" : "ns", bw);
      else if (op === "<=") { jump(target, "s", bw); start(); jump(target, "e", bw); }
      else { const skip = fresh(); jump(skip, "s"); start(); jump(target, "ne", bw); start(skip); }
      start(); held.clear(); incoming.forEach(l => held.add(l)); return;
    }
    const canZeroOr = b.op.kind === "imm" && b.op.value === 0 && (a.op.kind === "reg8" || a.op.kind === "reg16") &&
      (hints.zero === "or" || hints.cmp === "or" || hints.cmp === "or8" ||
       (functionMode && !hints.imm && !["imm16","imm8"].includes(hints.form ?? "") && hints.cmp !== "mem16" && hints.cmp !== "byte" &&
        (!comparison || e.op === "==" || e.op === "!=" || isSignedCmp)));
    if (alreadySetZeroFlags) { /* ZF/SF/OF/CF already set by lastInst */ }
    else if (canZeroOr)
      emit("or", [a.op, a.op], undefined, { dir: hints.cmp === "rm" ? "rm" : "r" });
    else aluImmediate("cmp", a.op, b.op);
    const cc = alreadySetZeroFlags && !isSignedCmp && (comparisonOp === ">" || comparisonOp === "<=")
      ? (comparisonOp === ">" ? "ne" : "e") : comparison ? cmpOpToCc(e.op as CmpOp, isSignedCmp) : "ne";
    releaseSpills(condMark);
    jump(target, sense ? cc : invertCc(cc), branchHint("branch") ?? (region ? "short" : undefined)); start(); held.clear(); incoming.forEach(l => held.add(l));
  }
  function intrinsic(e: AstExpr): void {
    if (e.kind !== "call") reject("unsupported expression statement");
    const store = storeName.exec(e.callee);
    const setter = /^dos_set_(ds|es)$/.exec(e.callee);
    const irq = /^dos_(ds|cs|es)_irq_local_(or|and|xor|add|sub|inc|dec)(8|16)$/.exec(e.callee);
    if (store) {
      if (e.args.length !== 2) reject("segment store requires offset and value arguments");
      checkCall(e, 2);
      const d = segmentMemory(store[1] as SegReg, e.args[0], store[2] === "8" ? 1 : 2);
      const rhs = e.args[1];
      if (region && store[1] === "ss" && rhs.kind === "binary") reject("direct SS read-modify-write is not supported");
      if (region && rhs.kind === "binary" && rhs.left.kind === "call" && loadName.test(rhs.left.callee) &&
          (contract.flagsContract === "dead" || rhs.left.callee === `dos_${store[1]}_load${store[2]}`)) {
        if (contract.flagsContract !== "dead") reject("requires flags-contract=dead");
        if (contract.memoryContract !== "ordinary") reject("requires memory-contract=ordinary");
        if (!["+", "-", "&", "|", "^"].includes(rhs.op)) reject("requires load +/- literal or bitwise mask");
        if (rhs.left.callee !== `dos_${store[1]}_load${store[2]}`) reject("load and store must match segment and unsigned width");
        if (constant(rhs.left.args[0] ?? rhs.left) !== constant(e.args[0])) reject("load and store must match direct offset");
        if (constant(rhs.right) === undefined) reject(`requires unsigned ${d.width * 8}-bit literal`);
        checkLiteral(rhs.right, d);
      }
      // A matching explicit load/store pair denotes one ordinary RMW.
      // An unsigned result cast of the exact stored width is transparent
      // to that bit pattern. The EA parser accepts only bound address
      // registers and literal displacement arithmetic, never a call or
      // an update that can change the index between the two accesses.
      let candidate = rhs;
      if (functionMode && candidate.kind === "cast" && candidate.targetType.kind === "int" &&
          !isSignedType(candidate.targetType) && typeWidthBytes(candidate.targetType) === d.width)
        candidate = candidate.operand;
      const load = candidate.kind === "binary" && candidate.left.kind === "call" &&
        candidate.left.callee === `dos_${store[1]}_load${store[2]}` ? candidate.left : undefined;
      const right = candidate.kind === "binary" ? candidate.right : undefined;
      const directReg = right?.kind === "var" ? places.get(right.name) :
        right?.kind === "cast" && right.operand.kind === "var" ? places.get(right.operand.name) : undefined;
      const esRegisterSource = store[1] === "es" && right !== undefined && directReg &&
        (directReg.op.kind === "reg16" || directReg.op.kind === "reg8") && typed(right).width === d.width &&
        (directReg.width === d.width || directReg.width === 2 && d.width === 1 && directReg.op.kind === "reg16" && REG16_LOW8[directReg.op.reg]);
      if (functionMode && contract.memoryContract === "ordinary" && store[1] !== "ss" &&
          candidate.kind === "binary" && ["+","-","&","|","^"].includes(candidate.op) && load &&
          (constant(candidate.right) !== undefined || esRegisterSource) &&
          // Preserve the existing direct-offset encoding contract for its
          // previously-supported shape.
          (constant(e.args[0]) === undefined || candidate !== rhs || esRegisterSource)) {
        checkCall(load,1);
        const src = segmentMemory(store[1] as SegReg,load.args[0],d.width);
        if (same(src.op,d.op)) {
          const form = hints.form;
          if (form === "inc" || form === "dec") {
            const delta = constant(candidate.right)! * (candidate.op === "-" ? -1 : 1);
            if (contract.flagsContract !== "dead" || !["+","-"].includes(candidate.op) || delta !== (form === "inc" ? 1 : -1))
              reject("INC/DEC form requires a unit delta and dead flags");
            emit(form,[d.op]);
          } else arithmetic(d,candidate.op,value(candidate.right,d.width));
          return;
        }
      }
      if (rhs.kind === "binary" && ["+", "-", "&", "|", "^"].includes(rhs.op) &&
          rhs.left.kind === "call" && rhs.left.callee === `dos_${store[1]}_load${store[2]}` &&
          constant(e.args[0]) !== undefined && constant(rhs.left.args[0] ?? rhs.left) === constant(e.args[0]) &&
          constant(rhs.right) !== undefined && contract.memoryContract === "ordinary" && store[1] !== "ss") {
        checkCall(rhs.left, 1);
        const modulus = 2 ** (d.width * 8);
        const delta = ((constant(rhs.right)! * (rhs.op === "-" ? -1 : 1)) % modulus + modulus) % modulus;
        if (!hints.imm && contract.flagsContract === "dead" && (rhs.op === "+" || rhs.op === "-") && (delta === 1 || delta === modulus - 1))
          emit(delta === 1 ? "inc" : "dec", [d.op]);
        else arithmetic(d, rhs.op, value(rhs.right, d.width));
      } else assign(d, rhs);
    } else if (e.callee === "dos_set_sp") {
      checkCall(e, 1);
      const m = e.args[0];
      if (contract.mode !== "code-region" || m.kind !== "binary" || m.op !== "&" ||
          m.left.kind !== "call" || m.left.callee !== "dos_get_sp") reject("SP setter requires an explicit mask of the current target SP");
      checkCall(m.left, 0);
      if (contract.flagsContract !== "dead") reject("SP mask requires flags-contract=dead");
      const n = constant(m.right);
      if (n === undefined || n < 0 || n > 65535 || m.right.kind === "cast" &&
          (typeWidthBytes(m.right.targetType) !== 2 || isSignedType(m.right.targetType)))
        reject("SP mask requires an unsigned word literal or exact uint16_t cast");
      aluImmediate("and", reg("sp"), imm(n));
      spMasks.add(blocks.at(-1)!.insts.at(-1)!);
    } else if (/^dos_set_(ss|cs)$/.test(e.callee)) {
      reject(e.args[0]?.kind === "call" && e.args[0].callee === "dos_stack_pop16" ? "cannot pop into CS or SS" : "cannot write SS or CS");
    } else if (setter) {
      checkCall(e, 1);
      assign({ op: sreg(setter[1] as SegReg), width: 2, signed: false }, e.args[0]);
    } else if (e.callee === "dos_stack_push16") {
      checkCall(e, 1);
      if (region) {
        const a = e.args[0];
        if (a.kind === "call" && (!/^dos_(?:ds|cs|es|ss)_load16$/.test(a.callee) && !getName.test(a.callee))) reject("stack push requires a word segment load or getter");
        if (a.kind !== "call" && (a.kind !== "var" || places.get(a.name)?.width !== 2)) reject("stack push requires a word binding");
      }
      stack("push", value(e.args[0], 2).op);
    } else if (irq) {
      if (Object.keys(hints).some(k => k !== "imm")) reject("only imm encoding hint is supported on interrupt-local RMW");
      const unary = irq[2] === "inc" || irq[2] === "dec";
      if (names.has(e.callee) || contract.shadowedNames?.has(e.callee)) reject("requires unshadowed interrupt-local update");
      checkCall(e, unary ? 1 : 2);
      const width = irq[3] === "8" ? 1 : 2;
      // This intrinsic promises one instruction, never a load/ALU/store
      // sequence or interrupt masking. The legacy contract requires literals.
      if (constant(e.args[0]) === undefined) reject("interrupt-local RMW requires a constant offset");
      const d = segmentMemory(irq[1] as SegReg, e.args[0], width);
      const args = [d.op];
      if (!unary) {
        const n = constant(e.args[1]);
        if (n === undefined || !Number.isSafeInteger(n) || n < 0 || n >= 2 ** (width * 8))
          reject(`interrupt-local RMW requires an unsigned ${width * 8}-bit literal`);
        args.push(imm(n));
      }
      if (unary) interruptLocal.add(emit(irq[2] as MirOpcode, args));
      else {
        aluImmediate(irq[2] as MirOpcode, args[0], args[1]);
        interruptLocal.add(blocks.at(-1)!.insts.at(-1)!);
      }
    } else if (loadName.test(e.callee) || e.callee === "dos_stack_pop16") {
      if (region) reject("ordinary calls are unsupported in a code region");
      const t = scratch(typed(e).width); assign(t, e);
    } else if (e.callee === "dos_set_direction_flag" || sprint9Wide.has(e.callee) || sprint9Word.has(e.callee)) {
      sprint9Operation(e);
    } else if (e.callee === "dos_clear_direction_flag") { if (e.args.length || Object.keys(hints).length) reject("direction flag clear requires a zero-argument intrinsic and no hints"); checkCall(e, 0); emit("cld"); }
    else if ((e.callee === "casm_cli" || e.callee === "casm_sti" || functionMode && (e.callee === "dos_cli" || e.callee === "dos_sti")) && !e.args.length)
      emit(e.callee.endsWith("cli") ? "cli" : "sti");
    else if (functionMode && e.callee === "dos_out8") {
      checkCall(e, 2);
      const outMark = spills.length;
      const portConst = constant(e.args[0]);
      const valConst = constant(e.args[1]);
      const valAlreadyAl = (() => {
        const v = e.args[1].kind === "cast" ? e.args[1].operand : e.args[1];
        if (v.kind !== "var") return false;
        const p = places.get(v.name);
        return !!p && (p.op.kind === "reg8" && p.op.reg === "al" || p.op.kind === "reg16" && p.op.reg === "ax");
      })();
      if (!valAlreadyAl && lanesOfReg("ax").some(l => reserved.has(l) || held.has(l))) pushSpill("ax");
      if (valConst === 0 && hints["io-zero"] === "xor") {
        emit("xor", [reg("al"), reg("al")]);
      } else if (!valAlreadyAl) {
        const val = value(e.args[1], 1);
        move({ op: reg("al"), width: 1, signed: false }, val);
      }
      held.add("al");
      if (portConst !== undefined && portConst >= 0 && portConst <= 255) {
        emit("out", [imm(portConst), reg("al")]);
      } else {
        const pv = value(e.args[0], 2);
        if (lanesOfReg("dx").some(l => reserved.has(l) || held.has(l)) && !(pv.op.kind === "reg16" && pv.op.reg === "dx"))
          pushSpill("dx");
        move({ op: reg("dx"), width: 2, signed: false }, pv);
        emit("out", [reg("dx"), reg("al")]);
      }
      releaseSpills(outMark);
    } else if (functionMode && e.callee === "dos_in8") {
      checkCall(e, 1);
      value(e, 1);
    } else if (functionMode && e.callee === "dos_irq_restore") {
      checkCall(e, 1);
      emit("popf");
    } else if (functionMode && e.callee === "dos_atomic_exchange8") {
      checkCall(e, 2);
      value(e, 1);
    } else if (e.callee === "casm_memset_bytes" && e.args.length === 3 ||
        functionMode && ["casm_memset_words","casm_memcpy_bytes","casm_memcpy_words"].includes(e.callee)) {
      checkCall(e,3);
      const copy = e.callee.startsWith("casm_memcpy_");
      if (functionMode && contract.memoryContract !== "ordinary") reject("REP fill/copy requires ordinary memory");
      if (functionMode && contract.dfContract === "preserve") reject("REP fill/copy requires definitely clear or establish-clear DF");
      // The explicit mixed copy accepts already-staged scalar offsets and
      // count. Evaluating arbitrary calls or assignments before consuming
      // the earlier physical operands could change their values or ES.
      const stableScalar = (a: AstExpr): boolean => constant(a) !== undefined ||
        a.kind === "var" && !!places.get(a.name) ||
        a.kind === "cast" && typeWidthBytes(a.targetType) <= 2 && stableScalar(a.operand);
      if (copy && !e.args.every(stableScalar)) reject("REP copy requires stable staged scalar arguments");
      // Explicit ES-relative destination. A verified clear DF live-in
      // needs no redundant CLD when argument registers are already staged.
      // The copy source is explicitly DS-relative; no selector is inferred
      // or changed by this operation.
      const word = e.callee.endsWith("_words");
      const layout: readonly [Reg16 | "al",1|2][] = [["di",2],[copy?"si":word?"ax":"al",copy||word?2:1],["cx",2]];
      const moves = layout.map(([r, w], i) => ({ d: { op: reg(r), width: w, signed: false }, s: value(e.args[i], w) }));
      for (const [i, m] of moves.entries()) if (moves.slice(i + 1).some(n => overlap(m.d.op, n.s.op)) && !same(m.d.op, m.s.op))
        reject("string register setup aliases a later argument");
      moves.forEach(m => move(m.d, m.s));
      // Preserve established legacy fill behavior where no explicit CLD
      // has occurred. A prior CLD must be proved on every reaching path by
      // the verifier; never infer a clear DF merely from emitted text.
      if (!functionMode || !copy && contract.dfContract !== "clear" && !blocks.some(b=>b.insts.some(i=>i.op==="cld"))) emit("cld");
      emit(copy ? word?"movsw":"movsb" : word?"stosw":"stosb", [], undefined, { rep: "rep" });
      // The selected ES may alias any frame/global address. Do not reuse a
      // previously loaded memory/index/selector fact after the opaque write.
      if (functionMode) clearCaches();
    } else if (functionMode) directCall(e);
    else reject("ordinary calls are unsupported in a code region: " + e.callee);
  }
  function repStosb(s: Extract<AstStmt, {kind: "while"}>): void {
    if (Object.keys(hints).length !== 1) reject("REP STOSB requires only loop=rep-stosb hint");
    if (contract.memoryContract !== "ordinary") reject("REP STOSB requires memory-contract=ordinary");
    const c = s.condition;
    if (c.kind !== "binary" || c.op !== "!=" || c.left.kind !== "var" || constant(c.right) !== 0)
      reject("REP STOSB requires remaining-count != 0");
    const body = unwrapBody(s.body);
    if (body.length !== 3 || body.some(b => Object.keys(metadata.get(b.id)?.hints ?? {}).length))
      reject("REP STOSB requires exactly an unhinted byte store, offset increment, and count decrement");
    const [store, advance, consume] = body;
    if (store.kind !== "expr-stmt" || store.expr.kind !== "call" || store.expr.callee !== "dos_es_store8" ||
        store.expr.args.length !== 2 || store.expr.args[0].kind !== "var" || contract.shadowedNames?.has(store.expr.callee))
      reject("REP STOSB requires an unshadowed direct ES byte store");
    const offset = store.expr.args[0].name, count = c.left.name;
    if (advance.kind !== "update" || advance.op !== "inc" || advance.target.kind !== "var" || advance.target.name !== offset)
      reject("REP STOSB requires increment of stored offset");
    if (consume.kind !== "update" || consume.op !== "dec" || consume.target.kind !== "var" || consume.target.name !== count)
      reject("REP STOSB requires decrement of tested count");
    const binding = (name: string) => contract.regBindings.find(b => b.name === name);
    const cx = binding(count), di = binding(offset);
    if (cx?.reg !== "cx" || cx.width !== 2 || cx.mode === "in" || di?.reg !== "di" || di.width !== 2 || di.mode === "in")
      reject("REP STOSB requires writable uint16 CX count and DI offset");
    const fill = store.expr.args[1];
    if (fill.kind === "var") {
      if (binding(fill.name)?.width !== 1) reject("REP STOSB requires explicit (uint8_t) cast of AX fill");
      if (binding(fill.name)?.reg !== "al") reject("REP STOSB requires assigned uint8 AL fill");
    } else if (fill.kind !== "cast" || typeWidthBytes(fill.targetType) !== 1 || isSignedType(fill.targetType) ||
        fill.operand.kind !== "var" || binding(fill.operand.name)?.reg !== "ax")
      reject("REP STOSB requires assigned uint8 AL fill or explicit (uint8_t) cast of AX fill");
    emit("stosb", [], undefined, { rep: "rep" });
  }
  function intersectInit(target: Set<RegLane>, other: ReadonlySet<RegLane>): void {
    for (const l of [...target]) if (!other.has(l)) target.delete(l);
  }
  function statements(body: readonly AstStmt[], loopDepth = 0, outerRemaining: readonly (readonly AstStmt[])[] = []): void {
    const locals: string[] = [];
    const wideLocals: string[] = [];
    const matchPollLoop = (stmt: AstStmt): { port: number; mask: number; neq: boolean } | undefined => {
      if (stmt.kind !== "while" || unwrapBody(stmt.body).length !== 0) return undefined;
      const c = stmt.condition;
      if (c.kind !== "binary" || (c.op !== "!=" && c.op !== "==") || constant(c.right) !== 0) return undefined;
      const l = c.left;
      if (l.kind !== "binary" || l.op !== "&" || l.left.kind !== "call" || l.left.callee !== "dos_in8") return undefined;
      const port = constant(l.left.args[0]), mask = constant(l.right);
      if (port === undefined || mask === undefined) return undefined;
      return { port, mask, neq: c.op === "!=" };
    };
    for (let stmtIdx = 0; stmtIdx < body.length; stmtIdx++) {
      const s = body[stmtIdx];
      const remainingHere = [body.slice(stmtIdx + 1), ...outerRemaining];
      // Promptly retire dead lexical register locals (outside loops) so scratch regs like AX are freed.
      if (functionMode && loopDepth === 0) {
        const currentAndLater = [body.slice(stmtIdx), ...outerRemaining];
        for (const [r16, owner] of [...lexicalLocalOwners.entries()]) {
          if (owner.depth === 0 && !lexicalFlow.statements.get(s.id)?.has(owner.name) && !currentAndLater.some(sl => stmtsUseVar(sl, owner.name))) {
            lanesOfReg(r16).forEach(l => reserved.delete(l));
            places.delete(owner.name); types.delete(owner.name); names.delete(owner.name);
            lexicalLocalOwners.delete(r16);
          }
        }
      }
      currentRemaining = remainingHere;
      currentStatement = s;
      priorStatement = body[stmtIdx-1];
      currentAssignTargetReg = undefined;
      held.clear();
      protectRegs.clear();
      const stmtMark = spills.length;
      const overwriteNext = body[stmtIdx+1];
      const borrowed = new Set<RegLane>();
      if (functionMode && s.kind === "assign" && overwriteNext?.kind === "assign" && overwriteNext.target.kind === "var") {
        const local = overwriteNext.target.name;
        const owner = [...lexicalLocalOwners.entries()].find(([,o]) => o.name === local);
        if (owner && !exprUsesVar(s.target,local) && !exprUsesVar(s.value,local) && !exprUsesVar(overwriteNext.value,local)) {
          for (const l of lanesOfReg(owner[0])) if (reserved.delete(l)) borrowed.add(l);
        }
      }
      const r = metadata.get(s.id);
      hints = { ...hintsAt(s), ...r?.hints, ...(r && "condition" in r && r.condition?.kind === "compare" ? r.condition.hints : {}) };
      const dirForm = [hints.form, s.kind === "assign" || s.kind === "compound" ? hintsAt(s.value).form : s.kind === "decl"&&s.init ? hintsAt(s.init).form : undefined].find(f=>f==="dir-r"||f==="dir-rm");
      const dirBlock = blocks.length-1, dirStart = blocks[dirBlock].insts.length;
      // Exact pattern for VGA retrace polling: while ((dos_in8(p) & m) != 0) {} while ((dos_in8(p) & m) == 0) {}
      if (functionMode && hints.poll === "ah-mask-fragment" && stmtIdx + 1 < body.length) {
        const p1 = matchPollLoop(s), p2 = matchPollLoop(body[stmtIdx + 1]);
        if (p1 && p2 && p1.port === p2.port && p1.mask === p2.mask) {
          emit("mov", [reg("dx"), imm(p1.port)]);
          emit("mov", [reg("ah"), imm(p1.mask & 0xff)]);
          const l1 = fresh(); start(l1);
          emit("in", [reg("al"), reg("dx")]);
          emit("and", [reg("al"), reg("ah")]);
          jump(l1, p1.neq ? "ne" : "e", "short");
          const l2 = fresh(); start(l2);
          emit("in", [reg("al"), reg("dx")]);
          emit("and", [reg("al"), reg("ah")]);
          jump(l2, p2.neq ? "ne" : "e", "short");
          stmtIdx++;
          continue;
        }
      }
      switch (s.kind) {
        case "block": statements(s.body, loopDepth, remainingHere); break;
        case "decl": {
          if (!functionMode || s.arrayCount !== undefined) reject("unsupported fragment declaration");
          const w = typeWidthBytes(s.type);
          if (w === 4) {
            let wp = widePlaces.get(s.name);
            if (wp) {
              if (s.init) wideAssign(wp, s.init);
              break;
            }
            // Pattern: uint32_t sum = (((uint32_t)hi << 16) | (uint32_t)lo) + (uint32_t)addend;
            //          lo = (uint16_t)sum; hi = (uint16_t)(sum >> 16);
            if (s.init?.kind === "binary" && (s.init.op === "+" || s.init.op === "-") &&
                stmtIdx + 2 < body.length) {
              const s1 = body[stmtIdx + 1], s2 = body[stmtIdx + 2];
              const matchPair = (e: AstExpr): { lo: string; hi: string } | undefined => {
                if (e.kind !== "binary" || e.op !== "|") return undefined;
                const getHi = (x: AstExpr) => x.kind === "binary" && x.op === "<<" && constant(x.right) === 16
                  ? (x.left.kind === "cast" ? x.left.operand : x.left) : undefined;
                const h = getHi(e.left) ?? getHi(e.right);
                const lr = getHi(e.left) ? e.right : getHi(e.right) ? e.left : undefined;
                const l = lr?.kind === "cast" ? lr.operand : lr;
                return h?.kind === "var" && l?.kind === "var" ? { lo: l.name, hi: h.name } : undefined;
              };
              const mp = matchPair(s.init.left);
              const s1Lo = s1.kind === "assign" && s1.target.kind === "var" && mp && s1.target.name === mp.lo &&
                s1.value.kind === "cast" && s1.value.operand.kind === "var" && s1.value.operand.name === s.name;
              const s2Hi = s2.kind === "assign" && s2.target.kind === "var" && mp && s2.target.name === mp.hi &&
                s2.value.kind === "cast" && s2.value.operand.kind === "binary" && s2.value.operand.op === ">>" &&
                constant(s2.value.operand.right) === 16 && s2.value.operand.left.kind === "var" && s2.value.operand.left.name === s.name;
              if (mp && s1Lo && s2Hi) {
                const loP = places.get(mp.lo), hiP = places.get(mp.hi);
                if (loP && hiP && loP.op.kind === "mem" && hiP.op.kind === "mem") {
                  const rhsUn = s.init.right.kind === "cast" ? s.init.right.operand : s.init.right;
                  const rhsV = value(rhsUn, 2);
                  let rLo = rhsV.op;
                  if (rLo.kind === "mem") { const t = scratch(2); move(t, rhsV); rLo = t.op; }
                  // Reuse an already-zeroed register (e.g. DX or CX from preceding zero=clear) for high word!
                  const zeroReg = (["dx", "cx", "bx", "ax"] as const).find(r =>
                    regCache.get(r)?.zero && lanesOfReg(r).every(l => initialized.has(l)) && !overlap(reg(r), rLo));
                  let rHi: MirOperand;
                  if (zeroReg) {
                    rHi = reg(zeroReg);
                  } else {
                    const ht = scratch(2, false, false, "dx", new Set(used(rLo)));
                    emit("sub", [ht.op, ht.op]);
                    rHi = ht.op;
                  }
                  emit(s.init.op === "+" ? "add" : "sub", [loP.op, rLo]);
                  emit(s.init.op === "+" ? "adc" : "sbb", [hiP.op, rHi]);
                  stmtIdx += 2;
                  break;
                }
              }
            }
            // Fresh lexical 32-bit local: hold in DX:AX.
            name(s.name);
            const loReg: Reg16 = "ax", hiReg: Reg16 = "dx";
            wp = { lo: reg(loReg), hi: reg(hiReg), signed: isSignedType(s.type),
              isFarPtr: s.type.kind === "ptr" && s.type.provenance === "far", type: s.type };
            if (s.init) wideAssign(wp, s.init);
            widePlaces.set(s.name, wp); types.set(s.name, s.type); wideLocals.push(s.name);
            [...lanesOfReg(loReg), ...lanesOfReg(hiReg)].forEach(l => reserved.add(l));
            break;
          }
          if (w !== 1 && w !== 2) reject("unsupported fragment declaration width");
          // Special case: uint16_t prior_flags = dos_irq_save_disable();
          if (s.init?.kind === "call" && s.init.callee === "dos_irq_save_disable") {
            checkCall(s.init, 0);
            emit("pushf");
            emit("cli");
            irqFlagsLocals.add(s.name);
            name(s.name);
            locals.push(s.name);
            break;
          }
          let d = places.get(s.name);
          if (d) {
            if (d.op.kind !== "mem" || d.op.base !== "bp" || d.width !== w || d.signed !== isSignedType(s.type))
              reject("declaration conflicts with frame slot " + s.name);
            if (s.init) assign(d, s.init);
          } else {
            name(s.name);
            const requested = hints.loc ?? hints.reg;
            let retiredPrev: { name: string; reg: Reg16 } | undefined;
            if (requested && ["al","ah","bl","bh","cl","ch","dl","dh"].includes(requested)) {
              const lane = requested as RegLane & GeneralReg;
              const parent = (lane[0] + "x") as Reg16;
              if (w !== 1 || !writableWordRegs.includes(parent) || reserved.has(lane) || held.has(lane))
                reject("unavailable declared fragment byte register " + requested);
              d = { op: reg(lane), width: 1, signed: isSignedType(s.type) };
            } else if (requested && isReg16(requested) && (w === 2 || (w === 1 && REG16_LOW8[requested]))) {
              const targetOp = w === 1 ? reg(REG16_LOW8[requested]!) : reg(requested);
              const owner = lexicalLocalOwners.get(requested);
              const regBindOwner = contract.regBindings.find(b => b.reg === requested && b.mode !== "in");
              const isBusy = lanesOfReg(requested).some(l => reserved.has(l));
              if (isBusy && owner && owner.depth === loopDepth && !remainingHere.some(sl => stmtsUseVar(sl, owner.name))) {
                retiredPrev = { name: owner.name, reg: requested };
              } else if (isBusy && regBindOwner && loopDepth === 0 && !remainingHere.some(sl => stmtsUseVar(sl, regBindOwner.name))) {
                retiredPrev = { name: regBindOwner.name, reg: requested };
              } else if (!writableWordRegs.includes(requested) || isBusy) {
                reject("unavailable declared fragment register " + requested);
              }
              d = { op: targetOp, width: w, signed: isSignedType(s.type) };
            } else {
              d = scratch(w);
              d.signed = isSignedType(s.type);
            }
            if (retiredPrev) {
              const prevPlace = places.get(retiredPrev.name)!;
              if (s.init) {
                const initUsesPrev = exprUsesVar(s.init, retiredPrev.name);
                if (!initUsesPrev) {
                  used(prevPlace.op).forEach(l => reserved.delete(l));
                  initializeLexical(d, s.init);
                } else {
                  currentAssignTargetReg = d.op.kind === "reg16" ? d.op.reg : undefined;
                  if (["lea", "sub-zero", "xor-zero"].includes(hints.form ?? hintsAt(s.init).form ?? "")) {
                    initializeLexical(d, s.init);
                    used(prevPlace.op).forEach(l => reserved.delete(l));
                  } else {
                    const v = value(s.init, w, false, d.op.kind === "reg16" ? d.op.reg : undefined);
                    used(prevPlace.op).forEach(l => reserved.delete(l));
                    move(d, v);
                  }
                }
              } else {
                used(prevPlace.op).forEach(l => reserved.delete(l));
              }
              if (lexicalLocalOwners.get(retiredPrev.reg)?.name === retiredPrev.name) {
                places.delete(retiredPrev.name);
                types.delete(retiredPrev.name);
                names.delete(retiredPrev.name);
                lexicalLocalOwners.delete(retiredPrev.reg);
              }
            } else {
              // Do NOT reserve d before s.init so s.init can compute directly into d without spurious spills!
              used(d.op).forEach(l => held.delete(l));
              if (d.op.kind === "reg16") currentAssignTargetReg = d.op.reg;
              if (s.init) initializeLexical(d, s.init);
            }
            used(d.op).forEach(l => reserved.add(l));
            if (d.op.kind === "reg16") lexicalLocalOwners.set(d.op.reg, { name: s.name, depth: loopDepth });
            places.set(s.name, d); types.set(s.name, s.type); locals.push(s.name);
          }
          break;
        }
        case "return": {
          const ret = contract.returnContract;
          if (!functionMode) reject("return is unsupported in a code region");
          if (!contract.allowReturn || !ret) reject("return is forbidden in this fragment");
          const w = ret.returnBytes ?? (s.value ? 2 : 0);
          if (!!s.value !== (w !== 0)) reject("return value conflicts with enclosing function");
          if (s.value && w === 4) {
            evalWideToDxAx(s.value);
          } else if (s.value && (w === 1 || w === 2)) {
            lanesOfReg(w === 1 ? "al" : "ax").forEach(l => protectRegs.add(l));
            currentAssignTargetReg = "ax";
            assign({op: reg(w === 1 ? "al" : "ax"), width: w, signed: false}, s.value);
          }
          releaseSpills(stmtMark);
          for (const r of [...ret.savedRegs].reverse()) emit("pop", [reg(r)]);
          if (ret.framed) {
            if (ret.frameExit === "reset-sp-pop-bp" || hints.ret === "mov-pop") { emit("mov", [reg("sp"), reg("bp")]); emit("pop", [reg("bp")]); }
            else emit("leave");
          }
          emit(ret.kind, ret.stackBytes ? [imm(ret.stackBytes)] : []);
          start(); break;
        }
        case "assign": case "compound": case "update": {
          const expr = s.kind === "assign" && r?.kind === "assign" && r.value.kind === "number" && r.value.sourceIntegerType
            ? { kind: "int-lit" as const, id: s.value.id, span: s.value.span, value: r.value.value, intType: r.value.sourceIntegerType }
            : s.kind === "update" ? undefined : s.value;
          const op = s.kind === "assign" ? "=" : s.kind === "compound" ? s.op.slice(0, -1) : s.op === "inc" ? "+" : "-";
          if (s.target.kind === "var" && wide.has(s.target.name)) {
            wideOp(s.target.name, op, s.kind === "update" ? { kind: "int-lit", id: s.id, span: s.span, value: 1, intType: "int" } : expr!); break;
          }
          if (functionMode && s.kind !== "assign" && s.target.kind === "var") {
            const wp = widePlaces.get(s.target.name);
            if (wp && !wp.isFarPtr && (op === "+" || op === "-")) {
              wideRmw(wp, op, expr ?? {kind:"int-lit",id:s.id,span:s.span,value:1,intType:"int"});
              break;
            }
          }
          if (functionMode && s.kind === "assign") {
            // For indexed 4-byte array store (e.g. timer_slot_timestamps[i] = current_tick), load DX:AX before indexing BX!
            if (s.target.kind === "index" && s.target.base.kind === "var" && arrays.get(s.target.base.name)?.elemStride === 4 &&
                typeWidthBytes(arrays.get(s.target.base.name)!.elemType) === 4) {
              const mark = spills.length;
              evalWideToDxAx(expr!);
              [...lanesOfReg("ax"), ...lanesOfReg("dx")].forEach(l => { if (!reserved.has(l)) held.add(l); protectRegs.add(l); });
              const wt = wideExprAddr(s.target)!;
              emit("mov", [wt.lo, reg("ax")]);
              emit("mov", [wt.hi, reg("dx")]);
              releaseSpills(mark);
              break;
            }
            const wt = wideExprAddr(s.target);
            if (wt) { wideAssign(wt, expr!); break; }
          }
          if (region && s.target.kind !== "var") reject("only direct typed scalar assignments are supported");
          // Evaluate RHS before complex LHS address when RHS is a call, ptr=near-word, byte scalar store, or compound mem-var RMW.
          const complexTarget = functionMode && (s.kind === "assign" || s.kind === "compound") && ["index", "member", "deref"].includes(s.target.kind) &&
            !hints.zero && !hints.store;
          const exprUnwrapped = expr?.kind === "cast" ? expr.operand : expr;
          const farTarget = functionMode ? farPointerForAccess(s.target) : undefined;
          if (farTarget?.kind === "ptr" && farTarget.constPointee)
            reject("cannot write through a pointer to const");
          const rhsFirst = (farTarget && (s.kind === "assign" || s.kind === "compound")) || complexTarget && (
            (s.kind === "assign" && (
              exprUnwrapped?.kind === "call" || hints["value-load"] === "moffs" ||
              (hints.ptr === "near-word" && s.target.kind === "deref") ||
              (exprUnwrapped?.kind === "var" && places.get(exprUnwrapped.name)?.op.kind === "mem" &&
               exprType(s.target) && typeWidthBytes(exprType(s.target)!) === 1)
            )) ||
            (s.kind === "compound" && ["+", "-", "&", "|", "^"].includes(op) &&
              exprUnwrapped?.kind === "var" && places.get(exprUnwrapped.name)?.op.kind === "mem")
          );
          if (rhsFirst) {
            // Retire a dead lexical local in AX before loading RHS so we don't steal BX from place(s.target)!
            const axOwner = lexicalLocalOwners.get("ax");
            if (axOwner && !exprUsesVar(expr!, axOwner.name) && !exprUsesVar(s.target, axOwner.name) &&
                !remainingHere.some(sl => stmtsUseVar(sl, axOwner.name))) {
              lanesOfReg("ax").forEach(l => reserved.delete(l));
              places.delete(axOwner.name); types.delete(axOwner.name); names.delete(axOwner.name);
              lexicalLocalOwners.delete("ax");
            }
            const t = exprType(s.target), w = t && typeWidthBytes(t);
            if (!t || (w !== 1 && w !== 2)) reject("unsupported indexed or member width");
            const rhs = value(expr!, w, false, "ax");
            let rhsReg = rhs;
            if (rhs.op.kind === "mem") {
              // Avoid stealing BX when BX may be the only EA register for place(s.target).
              const nonEaForbid = new Set<RegLane>(lanesOfReg("bx"));
              const tmp = (contract.scratchRegs ?? []).some(r => r !== "bx" && !lanesOfReg(r).some(l => reserved.has(l) || held.has(l)) && (w === 2 || REG16_LOW8[r]))
                ? scratch(w, false, w === 1, "ax", nonEaForbid)
                : scratch(w, false, w === 1, "ax");
              const saved = hints;
              if (hints["value-load"] === "moffs") hints = {...hints,load:"moffs"};
              move(tmp, rhs);
              hints = saved;
              rhsReg = tmp;
            }
            used(rhsReg.op).forEach(l => { if (!reserved.has(l)) held.add(l); protectRegs.add(l); });
            const savedHints = hints;
            if (s.kind === "compound") { hints = { ...hints }; delete hints.load; }
            const d = place(s.target);
            if (s.kind === "compound") { hints = savedHints; arithmetic(d, op, rhsReg); }
            else move(d, rhsReg);
            knownLiterals.clear();
            break;
          }
          const d = place(s.target);
          if (d.op.kind === "reg16" || d.op.kind === "reg8") {
            used(d.op).forEach(l => protectRegs.add(l));
            if (d.op.kind === "reg16") currentAssignTargetReg = d.op.reg;
          }
          if (region && bindingFor(d)?.mode === "in") reject("in binding is read-only");
          if (region && d.op.kind === "mem" && s.kind !== "assign") reject("memory arithmetic is unsupported in a code region");
          if (s.kind === "assign") { if (hints.imm) reject("unsupported register binding lowering hint"); assign(d, expr!); }
          else if (s.kind === "update") {
            if (d.op.kind === "mem" && (contract.memoryContract !== "ordinary" || d.volatile)) reject("memory RMW requires nonvolatile ordinary memory");
            emit(s.op, [d.op]);
          } else {
            const shift = op === "<<" || op === ">>";
            if (functionMode && hints.form === "imm16" && d.width === 1 && !shift && constant(s.value) !== undefined)
              reject("form=imm16 requires a word immediate arithmetic operand");
            if (region && !shift) checkSource(d,s.value,true);
            arithmetic(d, op, shift ? shiftSource(d,s.value) : value(s.value,d.width));
          }
          if (s.target.kind === "post-deref") {
            const ptrPlace = places.get(s.target.pointerName)!;
            const step = stride(exprType(s.target)!) || 1;
            if (step === 1) emit(s.target.op, [ptrPlace.op]);
            else aluImmediate(s.target.op === "inc" ? "add" : "sub", ptrPlace.op, imm(step));
          } else if (s.target.kind === "deref" && s.target.pointer.kind === "update-expr" && !s.target.pointer.prefix) {
            const ptrPlace = place(s.target.pointer.target);
            const step = stride(exprType(s.target)!) || 1;
            if (step === 1) emit(s.target.pointer.op, [ptrPlace.op]);
            else aluImmediate(s.target.pointer.op === "inc" ? "add" : "sub", ptrPlace.op, imm(step));
          }
          if (d.op.kind === "mem") knownLiterals.clear();
          if (s.target.kind === "var" && bindingFor(d)) {
            const n = s.kind === "assign" ? constant(expr!) ?? (expr!.kind === "var" ? knownLiterals.get(expr!.name) : undefined) : undefined;
            if (n === undefined) knownLiterals.delete(s.target.name); else knownLiterals.set(s.target.name, n & (d.width === 1 ? 255 : 65535));
          }
          break;
        }
        case "if": { knownLiterals.clear();
          if (region && (!unwrapBody(s.thenBody).length || s.elseBody && !unwrapBody(s.elseBody).length)) reject("region conditional requires nonempty branches");
          if (region && hints["else-jump"] && !s.elseBody) reject("invalid conditional else-jump");
          // Direct conditional jump for `if (cond) goto label;`!
          const thenUnwrapped = unwrapBody(s.thenBody);
          if (functionMode && !s.elseBody && thenUnwrapped.length === 1 && thenUnwrapped[0].kind === "goto" &&
              hints.jump !== "near" && !hintsAt(thenUnwrapped[0]).pad) {
            const g = thenUnwrapped[0];
            const target = internalLabels.get(g.target) ?? gotoAliases.get(g.target) ?? (external.has("." + g.target) ? "." + g.target : g.target);
            if (!external.has(target) && !internalLabels.has(g.target)) reject("undeclared external goto " + target);
            if (!external.has(target) || contract.allowExternalShortJumps || hints.branch === "near") {
              condition(s.condition, target, true);
              break;
            }
          }
          const other = fresh(), end = fresh(), width = branchHint("else-jump"), savedIfHints = hints;
          if(functionMode && savedIfHints.form==="share-tail" && s.elseBody) {
            const armCall=(body:readonly AstStmt[])=>{
              const arm=unwrapBody(body);if(arm.length!==1)return undefined;
              const stmt=arm[0];let e=stmt.kind==="expr-stmt"?stmt.expr:stmt.kind==="return"||stmt.kind==="assign"?stmt.value:undefined;
              while(e?.kind==="cast")e=e.operand;return e?.kind==="call"?e:undefined;
            };
            const a=armCall(s.thenBody),b=armCall(s.elseBody);
            if(!a||!b)reject("form=share-tail requires two direct call arms");
            sharedCallNodes.add(a.id);sharedCallNodes.add(b.id);
          }
          const baseBeforeIf = baseCache ? { ...baseCache } : undefined;
          const idxBeforeIf = indexCache ? { ...indexCache } : undefined;
          condition(s.condition, other, false);
          const initAfterCond = new Set(initialized);
          const isShortCircuitCond = s.condition.kind === "binary" && (s.condition.op === "&&" || s.condition.op === "||");
          const baseBeforeThen = isShortCircuitCond ? baseBeforeIf : (baseCache ? { ...baseCache } : undefined);
          const idxBeforeThen = isShortCircuitCond ? idxBeforeIf : (indexCache ? { ...indexCache } : undefined);
          const regsBeforeThen = isShortCircuitCond ? new Map<GeneralReg,CachedReg>() : new Map(regCache);
          if (functionMode && !s.elseBody && thenUnwrapped.length === 1 && thenUnwrapped[0].kind === "goto" &&
              (savedIfHints.jump === "near" || savedIfHints["wide-compare-layout"] === "near-false")) {
            const g = thenUnwrapped[0];
            const target = internalLabels.get(g.target) ?? gotoAliases.get(g.target) ?? (external.has("." + g.target) ? "." + g.target : g.target);
            if (!external.has(target) && !internalLabels.has(g.target)) reject("undeclared external goto " + target);
            jump(target, undefined, "near");
            start();
          } else statements(s.thenBody, loopDepth, remainingHere);
          const initAfterThen = new Set(initialized);
          const baseStillValid = baseBeforeThen && baseCache &&
            baseBeforeThen.reg === baseCache.reg && baseBeforeThen.ptrKey === baseCache.ptrKey;
          const idxStillValid = idxBeforeThen && indexCache &&
            idxBeforeThen.reg === indexCache.reg && idxBeforeThen.exprKey === indexCache.exprKey && idxBeforeThen.scale === indexCache.scale;
          const regsAtJoin = [...regsBeforeThen].filter(([r,c]) => JSON.stringify(regCache.get(r)) === JSON.stringify(c));
          if (s.elseBody) {
            jump(end, undefined, width);
            if (functionMode && savedIfHints["else-pad"] === "nop") emit("nop");
            start(other); knownLiterals.clear();
            initialized.clear(); initAfterCond.forEach(l => initialized.add(l));
            statements(s.elseBody, loopDepth, remainingHere);
            intersectInit(initialized, initAfterThen);
            start(end);
          } else {
            intersectInit(initialized, initAfterCond);
            start(other);
            if (baseStillValid) baseCache = baseBeforeThen;
            if (idxStillValid) indexCache = idxBeforeThen;
            for (const [r,c] of regsAtJoin) if (lanesOfReg(r).every(l => initialized.has(l))) regCache.set(r,c);
          }
          knownLiterals.clear(); break; }
        case "while": {
          knownLiterals.clear();
          if (hints.loop === "rep-stosb") { repStosb(s); break; }
          const top = fresh(), testLbl = fresh(), end = fresh(), width = branchHint("loop-jump"), saved = hints;
          const initBefore = new Set(initialized);
          const useBottomTest = hints["loop-layout"] === "tail" ||
            (functionMode && hints["loop-layout"] !== "head" && hints.loop !== "head");
          if (useBottomTest) {
            jump(testLbl, undefined, width);
            if (functionMode && saved["loop-pad"] === "nop") emit("nop");
            start(top);
            breakTargets.push(end); continueTargets.push(testLbl);
            statements(s.body, loopDepth + 1, remainingHere);
            breakTargets.pop(); continueTargets.pop();
            start(testLbl); hints = saved; condition(s.condition, top, true);
            start(end);
          } else {
            start(top); condition(s.condition, end, false);
            breakTargets.push(end); continueTargets.push(top);
            statements(s.body, loopDepth + 1, remainingHere);
            breakTargets.pop(); continueTargets.pop();
            jump(top, undefined, width); start(end);
          }
          intersectInit(initialized, initBefore);
          knownLiterals.clear(); break;
        }
        case "do-while": {
          knownLiterals.clear();
          if (region && (hints["loop-layout"] || hints["loop-jump"])) reject("do loop has a fixed bottom-test layout");
          const top = fresh(), testLbl = fresh(), end = fresh(), saved = hints;
          start(top);
          breakTargets.push(end); continueTargets.push(testLbl);
          statements(s.body, loopDepth + 1, remainingHere);
          breakTargets.pop(); continueTargets.pop();
          start(testLbl); held.clear(); hints = saved; condition(s.condition, top, true); start(end);
          knownLiterals.clear(); break;
        }
        case "switch": {
          if (!functionMode) reject("unsupported in a code region: switch");
          knownLiterals.clear();
          const disc = value(s.value, 2, false, "ax");
          const end = fresh();
          const resolveGotoTarget = (st: readonly AstStmt[]): string | undefined => {
            const u = unwrapBody(st);
            if (u.length !== 1 || u[0].kind !== "goto") return undefined;
            const g = u[0];
            return internalLabels.get(g.target) ?? gotoAliases.get(g.target) ?? (external.has("." + g.target) ? "." + g.target : g.target);
          };
          // Exact sparse-byte Borland switch dispatch: cmp ax, max; jz max; ja default; sub al, c1; jz t1; ...
          const caseEntries = s.cases.map(c => ({
            val: c.value ?? (c.expr ? constant(c.expr) : undefined),
            body: c.body,
            gotoTarget: resolveGotoTarget(c.body),
            label: fresh(),
          }));
          const nonDefault = caseEntries.filter(c => c.val !== undefined);
          const defCase = caseEntries.find(c => c.val === undefined);
          if (hints["switch-dispatch"] === "sparse-byte" && nonDefault.length >= 2 &&
              nonDefault.every(c => c.gotoTarget && c.val! >= 0 && c.val! <= 127) &&
              (!defCase || defCase.gotoTarget)) {
            move({ op: reg("ax"), width: 2, signed: true }, disc);
            const sorted = [...nonDefault].sort((a, b) => a.val! - b.val!);
            const maxCase = sorted.pop()!;
            emit("cmp", [reg("ax"), imm(maxCase.val!)]);
            jump(maxCase.gotoTarget!, "e");
            if (defCase?.gotoTarget) jump(defCase.gotoTarget, "a");
            let prev = 0;
            for (const c of sorted) {
              emit("sub", [reg("al"), imm(c.val! - prev)]);
              jump(c.gotoTarget!, "e");
              prev = c.val!;
            }
            if (defCase?.gotoTarget && hints["switch-default-jump"] !== "fallthrough") jump(defCase.gotoTarget);
            start(end);
            break;
          }
          const dReg = disc.op.kind === "reg16" ? disc : (() => { const t = scratch(2, false, false, "ax"); move(t, disc); return t; })();
          for (const c of nonDefault) {
            emit("cmp", [dReg.op, imm(c.val! & 0xffff)]);
            jump(c.gotoTarget ?? c.label, "e");
          }
          jump(defCase ? (defCase.gotoTarget ?? defCase.label) : end);
          breakTargets.push(end);
          for (const c of caseEntries) {
            if (c.gotoTarget) continue;
            start(c.label);
            statements(c.body, loopDepth, remainingHere);
          }
          breakTargets.pop();
          start(end);
          knownLiterals.clear(); break;
        }
        case "break": {
          if (!functionMode || !breakTargets.length) reject("unsupported in a code region: break");
          releaseSpills(stmtMark);
          jump(breakTargets[breakTargets.length - 1]);
          start(); break;
        }
        case "continue": {
          if (!functionMode || !continueTargets.length) reject("unsupported in a code region: continue");
          releaseSpills(stmtMark);
          jump(continueTargets[continueTargets.length - 1]);
          start(); break;
        }
        case "label": { if (!functionMode) reject("label is forbidden in a code region"); start(internalLabels.get(s.name)!); break; }
        case "goto": {
          const target = internalLabels.get(s.target) ?? gotoAliases.get(s.target) ?? (functionMode && external.has("." + s.target) ? "." + s.target : s.target);
          if (!external.has(target) && !internalLabels.has(s.target)) reject("undeclared external goto " + target);
          releaseSpills(stmtMark);
          jump(target, undefined, branchHint("branch") ?? branchHint("jump") ?? (functionMode ? "short" : undefined));
          if (functionMode && hintsAt(s).pad === "nop") emit("nop");
          else if (functionMode && hintsAt(s).pad === "nop2") { emit("nop"); emit("nop"); }
          start(); break;
        }
        case "expr-stmt": intrinsic(s.expr); knownLiterals.clear(); break;
        default: reject("unsupported in a code region: " + s.kind);
      }
      if (dirForm && ["assign","compound","decl","update"].includes(s.kind)) {
        const emitted = blocks.slice(dirBlock).flatMap((b,i)=>i===0?b.insts.slice(dirStart):b.insts);
        if (!emitted.some(i=>directedScaleAdds.has(i))) {
        const requestedOp=s.kind==="compound"?alu[s.op.slice(0,-1)]:s.kind==="update"?s.op:undefined;
        const target=emitted.filter(i=>requestedOp?i.op===requestedOp:["mov","add","sub","and","or","xor"].includes(i.op)).at(-1);
        applyDirection(target,dirForm);
        if (target && (target.op === "add" || target.op === "sub")) {
          const next = emitted[emitted.indexOf(target) + 1];
          if (next?.op === (target.op === "add" ? "adc" : "sbb")) applyDirection(next, dirForm);
        }
        }
      }
      releaseSpills(stmtMark);
      borrowed.forEach(l => reserved.add(l));
      if (s.kind !== "goto") {
        const pad = hintsAt(s).pad;
        if (functionMode && pad === "nop") emit("nop");
        else if (functionMode && pad === "nop2") { emit("nop"); emit("nop"); }
      }
    }
    for (const n of locals) {
      if (irqFlagsLocals.has(n)) { irqFlagsLocals.delete(n); names.delete(n); continue; }
      const p = places.get(n);
      if (p) {
        if (p.op.kind === "reg16" && lexicalLocalOwners.get(p.op.reg)?.name === n) lexicalLocalOwners.delete(p.op.reg);
        used(p.op).forEach(l => reserved.delete(l));
        places.delete(n);
      }
      types.delete(n); names.delete(n);
    }
    for (const n of wideLocals) {
      const wp = widePlaces.get(n);
      if (wp) { [...used(wp.lo), ...used(wp.hi)].forEach(l => reserved.delete(l)); widePlaces.delete(n); }
      types.delete(n); names.delete(n);
    }
  }
  start(); statements(func.body);
  if (sharedCalls.size) {
    const sites=[...sharedCalls.keys()].map(call=>{
      const block=blocks.find(b=>b.insts.includes(call));if(!block)reject("missing shared call");
      const index=block.insts.indexOf(call);
      const first=index>0&&block.insts[index-1].op==="push"&&block.insts[index-1].operands[0]?.kind==="sreg"&&same(block.insts[index-1].operands[0],sreg("cs"))?index-1:index;
      return {call,block,first};
    });
    if(sites.length!==2)reject("shared call requires two compatible call tails");
    const [a,b]=sites.sort((a,b)=>blocks.indexOf(a.block)-blocks.indexOf(b.block));
    if(a.block===b.block) {
      // Explicit share-tail may combine two caller-owned cleanups, but only
      // across independent pushes and another ABI call, with dead flags.
      const list=a.block.insts, ca=list.indexOf(a.call), cb=list.indexOf(b.call);
      const cleanup=(i:MirInst|undefined,call:MirInst)=>i?.op==="add"&&i.operands[0]?.kind==="reg16"&&i.operands[0].reg==="sp"&&i.operands[1]?.kind==="imm"&&i.operands[1].value===call.callLayout?.stackBytes;
      const noSave=(i:MirInst)=>!(i as FragmentStackInst).fragmentPreserves?.length&&i.callLayout?.cleanup==="caller"&&i.callLayout.registers.length===0;
      if(sharedCalls.get(a.call)!=="share-tail"||sharedCalls.get(b.call)!=="share-tail"||contract.flagsContract!=="dead"||
         !noSave(a.call)||!noSave(b.call)||!cleanup(list[ca+1],a.call)||!cleanup(list[cb+1],b.call)||
         list.slice(ca+2,cb).some(i=>i.op!=="push"||((i as FragmentStackInst).fragmentStackRole!=="argument"&&i.operands[0]?.kind!=="sreg"))||
         list.slice(cb+2).some(i=>describeMirInst(i).readsFlags.length)||blocks.slice(blocks.indexOf(a.block)+1).some(b=>b.insts.some(i=>describeMirInst(i).readsFlags.length)))
        reject("incompatible delayed caller cleanup tails");
      const size=a.call.callLayout!.stackBytes+b.call.callLayout!.stackBytes;
      list[cb+1]={...list[cb+1],operands:[reg("sp"),imm(size)],encoding:{immWidth:size<=127?1:2}};
      list.splice(ca+1,1);
    } else {
    const tail=(site:typeof a)=>{
      const insts=site.block.insts.slice(site.first),last=insts.at(-1);
      const explicit=last?.op==="jmp"&&last.operands[0]?.kind==="label";
      const terminal=last?.op==="ret"||last?.op==="retf";
      const successor=terminal?"return":explicit?(last!.operands[0] as {kind:"label";label:string}).label:blocks[blocks.indexOf(site.block)+1]?.label;
      return {insts:explicit?insts.slice(0,-1):insts,successor};
    };
    const ta=tail(a),tb=tail(b);
    const ownerA=(a.call as FragmentStackInst).fragmentStackOwner,ownerB=(b.call as FragmentStackInst).fragmentStackOwner;
    const normalized=(insts:MirInst[])=>insts.map(i=>(i as FragmentStackInst).fragmentStackOwner===ownerA?{...i,fragmentStackOwner:ownerB}:i);
    if(ta.successor!==tb.successor||JSON.stringify(normalized(ta.insts))!==JSON.stringify(tb.insts))reject("incompatible shared call tails");
    // Both arms stage their own values for the same ABI positions. Give
    // the merged call one ledger owner, without changing either push order.
    for(const block of blocks)for(const inst of block.insts)if((inst as FragmentStackInst).fragmentStackOwner===ownerA)Object.assign(inst,{fragmentStackOwner:ownerB});
    const name=fresh(),suffix=b.block.insts.splice(b.first);
    a.block.insts.splice(a.first,Infinity,{op:"jmp",operands:[label(name)]});
    blocks.splice(blocks.indexOf(b.block)+1,0,{label:name,insts:suffix});
    }
  }
  verifyFragmentMir(blocks, {...contract, calls: resolvedCalls}, { explicitStack, interruptLocal, spMasks });
  // Format internal labels locally, but retain raw external asm targets. Assemble
  // with temporary zero-size definitions and report the exact rel16 patch sites.
  for (;;) {
  const lineInsts = new Map<number, { block: typeof blocks[number]; index: number }>();
  const lines: string[] = [], sites: { label: string; line: number }[] = [];
  for (const b of blocks) {
    lines.push("." + b.label + ":");
    for (const [index, inst] of b.insts.entries()) {
      lineInsts.set(lines.length + 2, { block: b, index });
      let formatted = formatMirInst(inst);
      const t = inst.operands[0];
      if (t?.kind === "label" && (external.has(t.label) || inst.op === "call")) {
        formatted = formatted.replace(/\.[^\s]+$/, t.label);
        sites.push({ label: t.label, line: lines.length + 2 });
      }
      lines.push(...("  " + formatted).split("\n"));
    }
  }
  const asm = lines.join("\n") + "\n";
  let result: ReturnType<typeof assemble>;
  try {
    result = assemble("; #c-fragment-start 1\n" + asm + "; #c-fragment-end 1\n" +
      [...new Set(sites.map(s => s.label))].map(l => l + ":\n").join(""), contract.name);
  } catch (err) {
    const line = err instanceof Error && /:(\d+): .*short branch out of range/.exec(err.message);
    const site = line && lineInsts.get(Number(line[1]));
    if (!site) throw err;
    const i = site.block.insts[site.index];
    if ((i.op !== "jmp" && i.op !== "jcc") || i.encoding?.branchWidth) throw err;
    site.block.insts[site.index] = { ...i, encoding: { ...i.encoding, branchWidth: "near" } };
    continue;
  }
  const relocations = sites.map(s => {
    const site = result.index.find(i => i.line === s.line) ?? reject("missing external relocation site");
    const opcode = result.bytes[site.offset];
    // A rel8 has only one displacement byte. A native near Jcc (0F 8x)
    // has a two-byte opcode. Never overwrite the following instruction.
    const width = opcode === 0xeb || (opcode >= 0x70 && opcode <= 0x7f) ? 1 as const : 2 as const;
    const offset = site.offset + (opcode === 0x0f ? 2 : 1);
    result.bytes.fill(0, offset, offset + width);
    return { label: s.label, offset, relativeTo: offset + width, width };
  });
  return { backend: "v2-fragment", mir: blocks, asm, bytes: result.bytes, relocations };
  }
}
