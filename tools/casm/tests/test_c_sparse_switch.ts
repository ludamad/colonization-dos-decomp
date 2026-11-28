import assert from "node:assert/strict";
import {assemble} from "../lib/assemble.ts";
import {
  planSparseSwitch, selectSparseSwitch, sparseSwitchDispatch,
  type SparseSwitchCase, type SparseSwitchLayout,
} from "../lib/switch-layout.ts";

// Cases deliberately arrive in an order that differs both from numeric
// order and from the order of the destination bodies. Two cases share one
// entry point; one explicitly selects the same body as the default.
const cases: SparseSwitchCase[] = [
  {value:32767, label:".last"}, {value:0, label:".first"},
  {value:-32768, label:".first"}, {value:127, label:".mid"},
  {value:-1, label:".default"},
];
const layout: SparseSwitchLayout = {cases, defaultLabel:".default", defaultJump:"short"};
const plan = planSparseSwitch(layout);
assert.deepEqual(plan.comparisons, [
  {value:-32768, label:".first"}, {value:-1, label:".default"},
  {value:0, label:".first"}, {value:127, label:".mid"}, {value:32767, label:".last"},
]);
assert.deepEqual(cases.map(c => c.value), [32767, 0, -32768, 127, -1]);
assert.equal(plan.defaultLabel, ".default");
assert.deepEqual(planSparseSwitch({cases:[{value:-0,label:".zero"}],defaultLabel:".done"}).comparisons,
  [{value:0,label:".zero"}]);

const expectedInstructions = [
  "    cmp ax, 0x8000", "    jz .first",
  "    cmp ax, 0xFFFF", "    jz .default",
  "    cmp ax, 0x0000", "    jz .first",
  "    cmp ax, 0x007F", "    jz .mid",
  "    cmp ax, 0x7FFF", "    jz .last",
  "    jmp short .default",
];
assert.deepEqual(sparseSwitchDispatch(layout), expectedInstructions);

// Body positions are independently fixed at 27,28,29,30. The emitted
// branch offsets must target them even when comparison order differs from
// source body order; adjacent body labels can represent C fallthrough.
const source = [
  "SPAN sparse_fixture", "; #c-fragment-start 0", ...sparseSwitchDispatch(layout),
  ".first:", "db 0x11", ".mid:", "db 0x22", ".last:", "db 0x33", ".default:", "db 0x44",
  "; #c-fragment-end 0", "ENDSPAN sparse_fixture",
].join("\n");
const expectedHex = [
  "3d00807416", // CMP AX,8000h; JE byte position 27
  "3dffff7414", // CMP AX,FFFFh; JE default position 30
  "3d0000740c", // CMP AX,0; JE byte position 27
  "3d7f007408", // CMP AX,007Fh; JE byte position 28
  "3dff7f7404", // CMP AX,7FFFh; JE byte position 29
  "eb03", "11223344",
].join("");
const bytes = assemble(source).bytes;
assert.equal(Buffer.from(bytes).toString("hex"), expectedHex);

// Every possible source selector value. This oracle is specified as an
// ordinary switch statement, independent of the comparison planner.
function expectedTarget(value: number): string {
  switch (value) {
    case -32768: case 0: return ".first";
    case 127: return ".mid";
    case 32767: return ".last";
    case -1: default: return ".default";
  }
}
for (let selector = -32768; selector <= 32767; selector++)
  assert.equal(selectSparseSwitch(plan, selector), expectedTarget(selector));

// Determinism does not depend on the supplied list order. Every permutation
// of the five source edges must select the same comparison sequence.
let permutationChecks = 0;
function permute(prefix: SparseSwitchCase[], remaining: SparseSwitchCase[]): void {
  if (!remaining.length) {
    assert.deepEqual(sparseSwitchDispatch({...layout, cases:prefix}), expectedInstructions);
    permutationChecks++;
  } else for (let i = 0; i < remaining.length; i++)
    permute([...prefix, remaining[i]], [...remaining.slice(0,i), ...remaining.slice(i+1)]);
}
permute([], cases);

// Distant target branches have explicit encodings. The same synthetic
// source body is 200 bytes past each dispatch end; relative word offsets
// are 203 for the case branch, 201 for the default branch.
const distant: SparseSwitchLayout = {cases:[{value:-32768,label:".hit"}], defaultLabel:".miss"};
function distantBytes(layout: SparseSwitchLayout): Uint8Array {
  return assemble([
    "SPAN sparse_distant", "; #c-fragment-start 1", ...sparseSwitchDispatch(layout),
    "resb 200", ".hit:", "db 0x11", ".miss:", "db 0x22", "; #c-fragment-end 1", "ENDSPAN sparse_distant",
  ].join("\n")).bytes;
}
assert.throws(() => distantBytes(distant), /inline C short branch out of range/);
const nearBytes = distantBytes({...distant,caseBranch:"near"});
assert.equal(Buffer.from(nearBytes.slice(0,10)).toString("hex"), "3d00800f84cb00e9c900");
const invertedBytes = distantBytes({...distant,caseBranch:"inverted-near",skipLabelPrefix:".skip"});
assert.equal(Buffer.from(invertedBytes.slice(0,11)).toString("hex"), "3d00807503e9cb00e9c900");
// JNZ skips the near jump for a nonmatching selector; matching falls
// through that short conditional and takes the near case transfer.

const defaultOnly = {cases:[], defaultLabel:".empty", defaultJump:"short"} as const;
assert.deepEqual(sparseSwitchDispatch(defaultOnly), ["    jmp short .empty"]);
assert.equal(selectSparseSwitch(planSparseSwitch(defaultOnly),-32768), ".empty");
assert.equal(selectSparseSwitch(planSparseSwitch(defaultOnly),32767), ".empty");
assert.equal(Buffer.from(assemble([...sparseSwitchDispatch(defaultOnly), ".empty:", "retf"].join("\n")).bytes).toString("hex"), "eb00cb");

// Returned plans own their comparison records rather than aliasing mutable
// source arrays or objects that might subsequently be rearranged.
const temporary = [{value:1,label:".original"}];
const snapshot = planSparseSwitch({cases:temporary,defaultLabel:".done"});
temporary[0].label = ".changed";
temporary.push({value:2,label:".added"});
assert.equal(selectSparseSwitch(snapshot,1), ".original");
assert.equal(selectSparseSwitch(snapshot,2), ".done");

for (const value of [-32769,32768,1.5,Infinity,NaN]) {
  assert.throws(() => planSparseSwitch({cases:[{value,label:".x"}],defaultLabel:".default"}), /outside signed word range/);
  assert.throws(() => selectSparseSwitch(plan,value), /outside signed word range/);
}
assert.throws(() => planSparseSwitch({cases:[{value:1,label:".x"},{value:1,label:".y"}],defaultLabel:".default"}), /duplicate sparse switch case 1/);
assert.throws(() => planSparseSwitch({cases:[{value:0,label:".x"},{value:-0,label:".y"}],defaultLabel:".default"}), /duplicate sparse switch case 0/);
assert.throws(() => planSparseSwitch({cases:[{value:0,label:".x"}],defaultLabel:"AX"}), /invalid sparse switch default label/);
for (const label of ["", "bad label", ".x\n", "123abc", "ax", "WORD", "near"])
  assert.throws(() => planSparseSwitch({cases:[{value:0,label}],defaultLabel:".default"}), /invalid sparse switch case label/);
assert.throws(() => sparseSwitchDispatch({...distant,caseBranch:"bogus" as "short"}), /invalid sparse switch case branch encoding/);
assert.throws(() => sparseSwitchDispatch({...distant,defaultJump:"far" as "short"}), /invalid sparse switch default branch encoding/);
assert.throws(() => sparseSwitchDispatch({...distant,caseBranch:"inverted-near"}), /requires a valid skip label prefix/);
assert.throws(() => sparseSwitchDispatch({...distant,caseBranch:"short",skipLabelPrefix:".skip"}), /requires inverted-near branches/);
assert.throws(() => sparseSwitchDispatch({...distant,caseBranch:"inverted-near",skipLabelPrefix:".skip",defaultLabel:".skip_0"}), /collides with a case\/default target/);
// A chain with 13,107 short comparisons takes 65,535 bytes before its
// default transfer, and cannot be emitted within a single code segment.
assert.throws(() => sparseSwitchDispatch({cases:Array.from({length:13107},(_,i)=>({value:i,label:".x"})),defaultLabel:".done"}), /dispatch exceeds code segment capacity/);

console.log(`sparse C switch: 65,536 selector checks, ${permutationChecks} input permutations, ${bytes.length + 10 + 11 + 3} independent exact bytes; rejection checks passed`);
