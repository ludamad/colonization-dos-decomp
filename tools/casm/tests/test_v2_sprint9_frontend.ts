// Sprint 9 frontend/IR proofs independent of physical selection.
import assert from "node:assert/strict";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { buildHir, type WholeBodyOptions } from "../lib/v2/hir.ts";
import { lowerToLir } from "../lib/v2/lir.ts";
import { ALL_HINT_KEYS } from "../lib/v2/hints.ts";
import { typeWidthBytes, type HirInst } from "../lib/v2/ir.ts";

function lower(source: string, options?: WholeBodyOptions) {
  const { func, hints } = parseV2Function(source);
  const hir = buildHir(func, options);
  return { hir, lir: lowerToLir(hir, hints), hints };
}

assert.deepEqual([...ALL_HINT_KEYS].sort(),
  ["frame","save","ret","loc","wide","seg","form","flags","stage","init","loop","polarity","switch","branch","order","pad","anchor"].sort());
for (const op of ["<","<=",">",">="]) {
  for (const [left, right, narrow] of [
    ["uint8_t","uint8_t",true], ["uint8_t","int8_t",false],
    ["uint8_t","uint16_t",false], ["int8_t","int8_t",true],
  ] as const) {
    const source = `int compare(${left} x,${right} y) { if (x ${op} y) return 1; return 0; }`;
    const {lir} = lower(source);
    const branch = [...lir.blocks.values()].find(b => b.term.kind === "branch-cmp")!.term;
    assert.equal(branch.kind, "branch-cmp");
    assert.equal(branch.left.width, narrow ? 1 : 2);
    assert.equal(branch.right.width, narrow ? 1 : 2);
    if (narrow) {
      assert.equal(branch.signed, left === "int8_t");
      const legacy = [...lower(source,{preserveLegacyBodyEncoding:true}).lir.blocks.values()].find(b=>b.term.kind==="branch-cmp")!.term;
      assert.equal(legacy.kind,"branch-cmp");
      assert.equal(legacy.left.width,2);
      assert.equal(legacy.signed,true);
      const value = [...lower(`int compare(${left} x,${right} y) { return x ${op} y; }`).lir.blocks.values()]
        .flatMap(b=>b.insts).find(i=>i.kind==="cmp-val")!;
      assert.equal(value.left.width,1);
      assert.equal(value.right.width,1);
      assert.equal(value.dst.width,2);
      assert.equal(value.signed, left === "int8_t");
    }
  }
}

const signatures = [
  ["dos_set_direction_flag", "", 0, 0],
  ["dos_clear_direction_flag", "", 0, 0],
  ["casm_repne_scasb", "1,2,3", 3, 4],
  ["casm_lodsb", "1", 1, 4],
  ["casm_stosb", "1,2", 2, 2],
  ["casm_stosw", "1,2", 2, 2],
  ["casm_adc16", "1,2,3", 3, 2],
  ["casm_sbb16", "1,2,3", 3, 2],
  ["casm_rcl16", "1,2", 2, 2],
  ["casm_rcr16", "1,2", 2, 2],
  ["casm_xchg16", "p,2", 2, 2],
  ...[0x10,0x16,0x1a,0x21,0x33].map(v=>["dos_int86_ax",`${v},1,2,3,4`,5,2] as const),
] as const;
for (const [name, args, argc, width] of signatures) {
  const type=width===4?"uint32_t":width===2?"uint16_t":"void";
  const {hir,lir}=lower(`${type} probe(uint16_t *p) { ${width?"return ":""}${name}(${args}); }`);
  const hi=hir.blocks.flatMap(b=>b.insts).filter((i):i is Extract<HirInst,{kind:"intrinsic"}>=>i.kind==="intrinsic");
  const lo=[...lir.blocks.values()].flatMap(b=>b.insts).filter(i=>i.kind==="intrinsic");
  assert.equal(hi.length,1);
  assert.equal(lo.length,1);
  assert.equal(hi[0].name,name);
  assert.equal(lo[0].name,name);
  assert.equal(hi[0].args.length,argc);
  assert.equal(typeWidthBytes(hi[0].returnType),width);
  assert.equal(lo[0].args.length,argc);
  assert.equal(lo[0].dst!==undefined,width!==0);
  assert.equal(lo[0].dstHi!==undefined,width===4);
  if(name==="dos_int86_ax") {
    assert.equal(lo[0].args[0].kind,"imm");
    assert.equal(lo[0].args[0].width,1);
  }
}

// A hint belongs to its subcondition rather than the whole expression.
const {lir,hints}=lower("int probe(uint16_t x,uint16_t y){return ((/* @casm form=or */ x!=0) && (/* @casm form=test */ y!=0)) ? 1 : 2;}");
const forms=[...lir.blocks.values()].flatMap(b=>b.term.kind==="branch-cmp" && b.term.compareNodeId!==undefined
  ? hints.listForNode(b.term.compareNodeId).filter(h=>h.key==="form").map(h=>h.value) : []);
assert.deepEqual(forms.sort(),["or","test"]);
for (const [source,form] of [
  ["void f(void) { /* @casm form=reset-sp */ worker(1); return; }","reset-sp"],
  ["int f(void) { /* @casm form=sub-zero */ return worker(0); }","sub-zero"],
] as const) {
  const {func,hints}=parseV2Function(source);
  const stmt=func.body[0];
  assert(stmt.kind==="expr-stmt" || stmt.kind==="return");
  const call=stmt.kind==="expr-stmt"?stmt.expr:stmt.value;
  assert.equal(call?.kind,"call");
  assert.equal(hints.listForNode(call!.id).find(h=>h.key==="form")?.value,form);
  assert(!hints.listForNode(stmt.id).some(h=>h.key==="form"));
}
assert.throws(()=>parseV2Function("void f(void) { /* @casm form=reset-sp */ (/* @casm form=sub-zero */ worker(1)); }"),/HINT_DUPLICATE/);


for (const source of [
  "uint16_t f(uint16_t v) { return dos_int86_ax(v,1,2,3,4); }",
  "uint16_t f(void) { return dos_int86_ax(0x20,1,2,3,4); }",
  "uint16_t f(void) { return dos_int86_ax(0x121,1,2,3,4); }",
  "uint16_t f(void) { return dos_int86_ax(0x21,1,2,3); }",
  "uint16_t f(void) { return casm_adc16(1,2); }",
  "uint16_t f(void) { return casm_xchg16(1,2); }",
  "uint16_t f(const uint16_t *p) { return casm_xchg16(p,2); }",
  "uint16_t f(uint16_t far *p) { return casm_xchg16(p,2); }",
  "uint16_t f(void) { uint16_t x=0; return casm_xchg16(&x,2); }",
  "void f(void) { dos_set_direction_flag(1); }",
]) assert.throws(()=>lower(source),/HIR_TYPE_ERROR/,source);
for (const source of [
  "void dos_set_direction_flag(void) {}",
  "void f(uint16_t casm_adc16) {}",
  "void f(void) { uint16_t casm_rcr16; }",
]) assert.throws(()=>lower(source),/HIR_DUPLICATE_DECL/);
assert.throws(()=>lower("void f(void) {}", {externs:[{
  name:"casm_lodsb",asmTarget:"stub",params:[],returnType:{kind:"void"},convention:"near-caller",
}]}),/HIR_DUPLICATE_DECL/);

console.log("Sprint 9 frontend: 13 hint keys, 16 comparison pairs, 16 typed intrinsic signatures, 15 rejections passed");
