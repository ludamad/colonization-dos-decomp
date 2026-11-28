// Forward must-analysis over the recovered C control-flow graph. A register
// explicitly allocated without an initializer may only be read when every
// reachable predecessor has assigned it. This is deliberately independent
// of physical x86 register allocation and instruction selection.
export interface FlowNode {
  line: number;
  successors: number[];
  reads: Set<string>;
  writes: Set<string>;
  clears: Set<string>;
}

// The analysis assumes dense node IDs with -1 as the only exit sentinel.
// Validate that contract even when there are no tracked variables: otherwise
// malformed edges can go unnoticed until a later change starts tracking one.
function validateFlow(nodes: FlowNode[], entry: number, tracked: ReadonlySet<string>): void {
  if (!Array.isArray(nodes)) throw new Error("control flow nodes must be an array");
  const validReference = (id: number) => Number.isSafeInteger(id) && id >= -1 && id < nodes.length;
  if (!validReference(entry)) throw new Error(`invalid control flow entry ${entry}`);
  const validateNames = (names: ReadonlySet<string>, description: string) => {
    if (!names || typeof names.has !== "function" || typeof names[Symbol.iterator] !== "function" ||
        !Number.isSafeInteger(names.size) || names.size < 0)
      throw new Error(`${description} must be a set`);
    for (const name of names) {
      if (typeof name !== "string" || name.length === 0)
        throw new Error(`${description} contains an invalid variable name`);
    }
  };
  validateNames(tracked, "tracked flow variables");
  for (let id = 0; id < nodes.length; id++) {
    const node = nodes[id];
    if (!Object.hasOwn(nodes, id) || !node || typeof node !== "object")
      throw new Error(`missing control flow node ${id}`);
    if (!Number.isSafeInteger(node.line) || node.line < 0)
      throw new Error(`invalid source line for control flow node ${id}`);
    if (!Array.isArray(node.successors)) throw new Error(`successors of control flow node ${id} must be an array`);
    for (let i = 0; i < node.successors.length; i++) {
      const successor = node.successors[i];
      if (!Object.hasOwn(node.successors, i) || !validReference(successor))
        throw new Error(`invalid successor ${String(successor)} of control flow node ${id}`);
    }
    validateNames(node.reads, `reads of control flow node ${id}`);
    validateNames(node.writes, `writes of control flow node ${id}`);
    validateNames(node.clears, `clears of control flow node ${id}`);
  }
}

export function analyzeRegisterFlow(nodes: FlowNode[], entry: number, tracked: ReadonlySet<string>) {
  validateFlow(nodes, entry, tracked);
  const liveIn=nodes.map(()=>new Set<string>());
  if (entry < 0 || !tracked.size) return {liveIn,error:undefined};
  const incoming: Array<Set<string>|undefined> = Array(nodes.length).fill(undefined);
  incoming[entry] = new Set();
  const queue = [entry];
  for (let i=0;i<queue.length;i++) {
    const id=queue[i], node=nodes[id], state=new Set(incoming[id]!);
    for (const name of node.clears) state.delete(name);
    for (const name of node.writes) if(tracked.has(name)) state.add(name);
    for (const successor of node.successors) {
      if(successor<0) continue;
      const previous=incoming[successor];
      const next=previous ? new Set([...previous].filter(name=>state.has(name))) : new Set(state);
      if (!previous || next.size !== previous.size) {
        incoming[successor]=next;
        queue.push(successor);
      }
    }
  }
  for(let i=0;i<nodes.length;i++) {
    const state=incoming[i];
    if(!state) continue; // unreachable statements have no execution path
    for(const name of nodes[i].reads)
      if(tracked.has(name) && !state.has(name)) return {liveIn,error:{line:nodes[i].line,name}};
  }
  return {liveIn:analyzeMayLiveness(nodes,tracked),error:undefined};
}

// Backward may-liveness over every requested source name. Keep this
// separate from definite assignment: incoming register parameters already
// have a value, but still need a proof before their register is clobbered.
export function analyzeMayLiveness(nodes: FlowNode[], tracked?: ReadonlySet<string>): Set<string>[] {
  const liveIn=nodes.map(()=>new Set<string>());
  let changed=true;
  while(changed) {
    changed=false;
    for(let i=nodes.length-1;i>=0;i--) {
      const node=nodes[i], next=new Set<string>();
      for(const successor of node.successors) if(successor>=0)
        for(const name of liveIn[successor]) if(!node.writes.has(name)&&!node.clears.has(name)) next.add(name);
      for(const name of node.reads) if(!tracked||tracked.has(name)) next.add(name);
      if(next.size!==liveIn[i].size || [...next].some(name=>!liveIn[i].has(name))) {
        liveIn[i]=next; changed=true;
      }
    }
  }
  return liveIn;
}
