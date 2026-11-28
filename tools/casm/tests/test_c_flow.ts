// Independent control-flow and cache contracts for the generic C frontend.
// Run: node --experimental-strip-types tools/casm/tests/test_c_flow.ts
import assert from "node:assert/strict";
import { analyzeRegisterFlow, type FlowNode } from "../lib/definite-assignment.ts";
import { IndexCacheFacts, type IndexCacheFact } from "../lib/index-cache.ts";

function node(line: number, successors: number[], reads: string[] = [], writes: string[] = [], clears: string[] = []): FlowNode {
  return {line, successors, reads:new Set(reads), writes:new Set(writes), clears:new Set(clears)};
}

// Explicitly enumerate reachable (node, set of initialized values) states.
// Unlike the production must-analysis, this does not intersect states at a
// join. It keeps conflicting predecessor states until all reachable states
// have been explored, including paths that revisit loops.
function enumerateAssignments(nodes: FlowNode[], entry: number, names: string[]) {
  const initializedStates = nodes.map(() => new Set<number>());
  const bit = (name:string) => {
    const index = names.indexOf(name);
    return index < 0 ? 0 : 1 << index;
  };
  const queue: [number,number][] = entry < 0 ? [] : [[entry,0]];
  while (queue.length) {
    const [id, mask] = queue.pop()!;
    if (initializedStates[id].has(mask)) continue;
    initializedStates[id].add(mask);
    const n = nodes[id];
    let next = mask;
    for (const name of n.clears) next &= ~bit(name);
    for (const name of n.writes) next |= bit(name);
    for (const successor of n.successors) if (successor !== -1) queue.push([successor,next]);
  }
  for (let id = 0; id < nodes.length; id++) {
    for (const name of nodes[id].reads) {
      const flag = bit(name);
      if (flag && [...initializedStates[id]].some(mask => !(mask & flag)))
        return {line:nodes[id].line, name};
    }
  }
}

// Independently determine each value's liveness by searching individual
// paths to a read. A read wins over a write/clear at the same node; either
// write or clear kills the incoming value for all successor paths.
function hasReadBeforeKill(nodes:FlowNode[], start:number, name:string):boolean {
  const seen = new Set<number>();
  const todo = [start];
  while(todo.length) {
    const id = todo.pop()!;
    if (id < 0 || seen.has(id)) continue;
    seen.add(id);
    const n = nodes[id];
    if (n.reads.has(name)) return true;
    if (!n.writes.has(name) && !n.clears.has(name)) todo.push(...n.successors);
  }
  return false;
}

let compared = 0;
function checkGraph(nodes:FlowNode[], entry:number, names:string[]):void {
  const expectedError = enumerateAssignments(nodes,entry,names);
  const expectedLive = nodes.map((_,id) => new Set(names.filter(name =>
    entry >= 0 && !expectedError && hasReadBeforeKill(nodes,id,name))));
  const actual = analyzeRegisterFlow(nodes,entry,new Set(names));
  assert.deepEqual(actual.error,expectedError,`definite assignment mismatch in graph ${compared}`);
  assert.deepEqual(actual.liveIn,expectedLive,`liveness mismatch in graph ${compared}`);
  compared++;
}

// Every two-node graph with zero or more edges to either node or the exit;
// every combination of reads, writes and clears for one tracked value;
// either entry. Includes irreducible cycles, self edges and dead nodes.
const namesFrom = (mask:number, bit:number) => mask & bit ? ["x"] : [];
const successorsFrom = (mask:number) => [-1,0,1].filter((_,i) => mask & (1 << i));
for(let edges0=0;edges0<8;edges0++) for(let edges1=0;edges1<8;edges1++) {
  for(let effects0=0;effects0<8;effects0++) for(let effects1=0;effects1<8;effects1++) {
    const graph = [node(10,successorsFrom(edges0),namesFrom(effects0,1),namesFrom(effects0,2),namesFrom(effects0,4)),
      node(20,successorsFrom(edges1),namesFrom(effects1,1),namesFrom(effects1,2),namesFrom(effects1,4))];
    checkGraph(graph,0,["x"]);
    checkGraph(graph,1,["x"]);
  }
}

// Reproducible larger graphs exercise correlated values, mixed tracked and
// untracked reads, and duplicate successor references. Vary the entry node.
let seed = 0x3a901b37;
function random(limit:number):number {
  seed = (Math.imul(seed,1664525) + 1013904223) >>> 0;
  return (seed >>> 8) % limit;
}
const vars = ["x", "y", "z", "untracked"];
for(let trial = 0; trial < 5000; trial++) {
  const size = 1 + random(6);
  const values = () => vars.filter(() => random(2) === 1);
  const graph = Array.from({length:size},(_,id) => node(id + 1,
    Array.from({length:random(5)},() => random(size+1)-1), values(),values(),values()));
  checkGraph(graph,random(size+1)-1,vars.slice(0,random(4)));
}
checkGraph([], -1, ["x"]);

// Malformed graphs must fail even when unreachable or no variable is tracked.
const good = node(1,[]);
function reject(nodes:FlowNode[], entry:number, diagnostic:RegExp):void {
  for(const tracked of [new Set<string>(),new Set(["x"])]) {
    assert.throws(() => analyzeRegisterFlow(nodes,entry,tracked),diagnostic);
  }
}
for(const entry of [-2,1,1.5,NaN,Infinity]) reject([good],entry,/invalid control flow entry/);
reject([],0,/invalid control flow entry/);
reject(new Array<FlowNode>(1),0,/missing control flow node/);
reject([good,undefined as unknown as FlowNode],0,/missing control flow node/);
for(const successor of [-2,2,0.25,NaN,Infinity,undefined]) {
  reject([good,node(2,[successor as number])],0,/invalid successor/);
}
reject([node(1,new Array<number>(1))],0,/invalid successor/);
reject([node(1,[0.5])],-1,/invalid successor/);
reject([node(-1,[])],0,/invalid source line/);
reject([{...good,successors:null as unknown as number[]}],0,/successors.*must be an array/);
reject([{...good,reads:[] as unknown as Set<string>}],0,/reads.*must be a set/);
reject([{...good,writes:new Set(["", "valid"])}],0,/writes.*invalid variable name/);
assert.throws(() => analyzeRegisterFlow([good],0,null as unknown as Set<string>),/tracked flow variables.*must be a set/);
assert.throws(() => analyzeRegisterFlow([good],0,new Set(["", "x"])),/tracked flow variables.*invalid variable name/);

// Explicit cache invalidation and join semantics. Independent branch-local
// mutations must not change the source state or another predecessor's proof.
const cache = new IndexCacheFacts();
const fact = {index:"x",scale:4};
cache.spill("a",fact);
fact.scale = 5;
cache.require("a",{index:"x",scale:4});
cache.spill("b",{index:"x",scale:8});
cache.spill("c",{index:"y",scale:4});
const branch = cache.clone();
branch.writeVariable("x");
assert(!branch.matches("a",{index:"x",scale:4}));
assert(!branch.matches("b",{index:"x",scale:8}));
branch.require("c",{index:"y",scale:4});
cache.require("a",{index:"x",scale:4});
cache.require("b",{index:"x",scale:8});
branch.writeSlot("c");
assert.throws(() => branch.require("c",{index:"y",scale:4}),/no live proof/);
cache.require("c",{index:"y",scale:4});
const afterCall = cache.clone();
afterCall.retain((proof,slot) => proof.index === "x" && slot === "a");
afterCall.require("a",{index:"x",scale:4});
assert(!afterCall.matches("b",{index:"x",scale:8}));
assert(!afterCall.matches("c",{index:"y",scale:4}));
afterCall.forget();
assert(!afterCall.matches("a",{index:"x",scale:4}));
cache.require("a",{index:"x",scale:4});

// Exhaustively join independent branch states containing zero or one fact
// in each of two slots. The expected proof exists iff both branches contain
// the same index and scale in that slot; the right-hand state is unchanged.
const proofs:(IndexCacheFact|undefined)[] = [undefined,{index:"x",scale:1},{index:"x",scale:4},{index:"y",scale:4}];
let joins=0;
for(const leftA of proofs) for(const leftB of proofs) for(const rightA of proofs) for(const rightB of proofs) {
  const left = new IndexCacheFacts(), right = new IndexCacheFacts();
  if (leftA) left.spill("a",leftA);
  if (leftB) left.spill("b",leftB);
  if (rightA) right.spill("a",rightA);
  if (rightB) right.spill("b",rightB);
  left.intersect(right);
  for(const [slot,l,r] of [["a",leftA,rightA],["b",leftB,rightB]] as const) {
    for(const p of proofs) if(p) {
      assert.equal(left.matches(slot,p),!!l && !!r && l.index===p.index && r.index===p.index && l.scale===p.scale && r.scale===p.scale);
      assert.equal(right.matches(slot,p),!!r && r.index===p.index && r.scale===p.scale);
    }
  }
  joins++;
}
for(const scale of [-1,0,1.25,32768,NaN,Infinity]) assert.throws(() => new IndexCacheFacts().spill("slot",{index:"x",scale}),/invalid scaled index/);
assert.throws(() => new IndexCacheFacts().spill("",{index:"x",scale:1}),/invalid scaled index/);
assert.throws(() => new IndexCacheFacts().spill("slot",{index:"",scale:1}),/invalid scaled index/);

console.log(`generic control flow: ${compared} graph comparisons, malformed graph rejection, ${joins} cache joins and invalidation checks passed`);
