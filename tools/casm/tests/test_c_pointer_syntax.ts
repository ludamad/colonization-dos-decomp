// Independent parser checks: named-pointer dereference and discarded postfix updates.
import assert from "node:assert/strict";
import { parseC } from "../lib/c-parse.ts";

const parse = (source: string) => parseC(source, 1, "pointer-syntax", new Map());
for (const [ordinary, canonical] of [
  ["return *p;", "return p[0];"],
  ["return a * *p;", "return a * p[0];"],
  ["return *p + 1;", "return p[0] + 1;"],
  ["return (uint8_t)*p;", "return (uint8_t)p[0];"],
  ["return *(p);", "return p[0];"],
  ["p++;", "++p;"],
  ["p--;", "--p;"],
  ["while (*p) { p++; }", "while (p[0] != 0) { ++p; }"],
  ["while (*p != 0) { p++; }", "while (p[0] != 0) { ++p; }"],
]) assert.deepEqual(parse(ordinary), parse(canonical), ordinary);

// The old value of an evaluated postfix update is significant. Preserve
// both the old-address access and the pointer update in distinct AST nodes.
const postRead=parse("return *p++;")[0];
assert(postRead.kind==="return");
assert.deepEqual(postRead.value,{kind:"post-deref",name:"p",op:"inc"});
const postStore=parse("*p-- = *q++;")[0];
assert(postStore.kind==="assign"&&postStore.indirect&&postStore.indirectPost==="dec");
assert.deepEqual(postStore.value,{kind:"post-deref",name:"q",op:"inc"});

// Unsupported expression contexts must still fail, rather than ignoring
// an evaluated update or treating the updated pointer as the old value.
for (const source of [
  "return *p++ + 1;", "return *(p++);", "return p++;", "return *++p;",
  "return *(p + 1);", "return **p;", "*p[0] = 1;", "p[0]++;",
  "f(*p++);", "x += *p++;", "while (*p++ != 0) { p++; }", "a[*p++] = 0;",
]) assert.throws(() => parse(source), /inline C:/, source);

// The previously supported named indirect store retains its AST shape.
assert.equal(parse("*p = 1;")[0].kind, "assign");
const store = parse("*p = 1;")[0];
assert(store.kind === "assign" && store.indirect && store.dest === "p");

const pathRead=parse("return p->child->value;")[0];
assert(pathRead.kind==="return");
assert.deepEqual(pathRead.value,{kind:"pointer-member",name:"p",field:"child",index:undefined,path:["value"]});
const pathStore=parse("p->child->next->value = q->field;")[0];
assert(pathStore.kind==="assign");
assert.deepEqual(pathStore.target,{kind:"pointer-member",name:"p",field:"child",index:undefined,path:["next","value"]});
assert.deepEqual(pathStore.value,{kind:"pointer-member",name:"q",field:"field",index:undefined});
const address=parse("consume(&p->value);")[0];
assert(address.kind==="call");
assert.deepEqual(address.value.args,[{kind:"address-member",name:"p",field:"value"}]);
for(const source of [
  "return p->child[1]->value;", "return p->child->value[0];",
  "return *p->child->value++;", "return &p->child->value;",
  "return &p->value[0];",
]) assert.throws(()=>parse(source),/inline C:/,source);

const parallel=parse("return &destination[p - source];")[0];
assert(parallel.kind==="return");
assert.deepEqual(parallel.value,{kind:"address-array-difference",name:"destination",pointer:"p",sourceArray:"source"});
assert.deepEqual(parse("return &destination[(p) - (source)];"),parse("return &destination[p - source];"));
const oldAddress=parse("return &destination[3];")[0];
assert(oldAddress.kind==="return");
assert.deepEqual(oldAddress.value,{kind:"address-index",name:"destination",index:3});
for(const source of [
  "return &destination[p];", "return &destination[p + source];",
  "return &destination[p - 1];", "return &destination[1 - source];",
  "return &destination[p - source + 1];", "return &destination[p->field - source];",
  "return &destination[p - source[0]];", "return &destination[function_call() - source];",
  "return &destination[p - source].field;", "return &destination[-1];",
]) assert.throws(()=>parse(source),/inline C:/,source);
console.log("named-pointer syntax tests passed");
