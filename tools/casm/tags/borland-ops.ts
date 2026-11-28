// Byte-exact Borland C lowering idioms.
//
// These are executable operations, not comments. Each tag emits the exact raw
// instruction shape that has been observed in the shipped Colonization binary.

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag } from "../lib/registry.ts";

function resolve(ctx: Parameters<TagHandler>[1], value: string): string {
  return ctx.func ? ctx.func.resolve(value) : value;
}

// Borland absolute value of a small word expression:
//
//   tmp = abs(src - minus)
//
// Known shipped shape:
//   mov ax, src
//   dec ax                  ; repeated <minus> times
//   or.r ax, ax
//   jg done
//   mov ax, src
//   dec ax                  ; repeated <minus> times
//   not ax
//   inc ax
// done:
//   mov dest, ax
//
// The tag intentionally preserves the branch polarity and decrement spelling;
// this is not a generic optimizer.
const borlandAbsWord: TagHandler = (children, ctx) => {
  const src = resolve(ctx, childVal(children, "src"));
  const dest = resolve(ctx, childVal(children, "dest"));
  const minus = parseInt(childOpt(children, "minus") ?? "0", 10);
  const jcc = childOpt(children, "positive-jcc") ?? "jg";
  if (minus < 0 || minus > 8 || !Number.isFinite(minus)) {
    throw new Error(`<borland-abs-word>: unsupported <minus>${minus}</minus>`);
  }

  const id = ctx.func ? ctx.func.nextIfId() : 0;
  const done = `.borland_abs${id}_done`;
  const decs = Array.from({ length: minus }, () => `    dec ax`);
  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "borland-abs-word",
    func: ctx.func?.name ?? "",
    opKind: "borland-branch-abs",
    src,
    dest,
    minus,
    positiveJcc: jcc,
    compat: "byte-exact",
  });
  return [
    `    mov ax, ${src}`,
    ...decs,
    `    or.r ax, ax`,
    `    ${jcc} ${done}`,
    `    mov ax, ${src}`,
    ...decs,
    `    not ax`,
    `    inc ax`,
    `${done}:`,
    `    mov ${dest}, ax`,
  ];
};

registerTag("borland-abs-word", borlandAbsWord);

// Materialize a word boolean in the exact common Borland shape:
//
//   mov ax, 0x0001
//   jmp short done
//   [nop]
//   sub.r ax, ax
// done:
//   mov dest, ax
const borlandBoolWord: TagHandler = (children, ctx) => {
  const dest = resolve(ctx, childVal(children, "dest"));
  const falseFirst = childOpt(children, "false-first") === "1";
  const hasNop = children.some(c => c.kind === "tag" && c.name === "nop");
  const id = ctx.func ? ctx.func.nextIfId() : 0;
  const done = `.borland_bool${id}_done`;

  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "borland-bool-word",
    func: ctx.func?.name ?? "",
    opKind: "borland-bool-materialize",
    dest,
    falseFirst,
    compat: "byte-exact",
  });

  const trueLines = [`    mov ax, 0x0001`];
  const falseLines = [`    sub.r ax, ax`];
  return [
    ...(falseFirst ? falseLines : trueLines),
    `    jmp short ${done}`,
    ...(hasNop ? [`    nop`] : []),
    ...(falseFirst ? trueLines : falseLines),
    `${done}:`,
    `    mov ${dest}, ax`,
  ];
};

registerTag("borland-bool-word", borlandBoolWord);
registerTag("nop", () => [`    nop`]);

function emitUnitTypeStride14(typeReg: string, saveTypeTo: string): string[] {
  const out: string[] = [];
  if (saveTypeTo) out.push(`    mov.r ${saveTypeTo}, ${typeReg}`);
  out.push(`    mov.r ax, ${saveTypeTo || typeReg}`);
  out.push(`    shl bx, 1`);
  out.push(`    add.r bx, ax`);
  out.push(`    shl bx, 1`);
  out.push(`    add.r bx, ax`);
  out.push(`    shl bx, 1`);
  return out;
}

const unitTypePropRead: TagHandler = (children, ctx) => {
  const addr = childVal(children, "addr");
  const dest = childOpt(children, "dest") ?? "al";
  const size = childOpt(children, "size") ?? "byte";
  const typeReg = childOpt(children, "type-reg") ?? "bx";
  const saveTypeTo = childOpt(children, "save-type-to") ?? "";
  const field = childOpt(children, "field") ?? "";

  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "unit-type-prop-read",
    func: ctx.func?.name ?? "",
    opKind: "unit-type-table-stride14-read",
    addr,
    dest,
    size,
    typeReg,
    saveTypeTo,
    field,
    compat: "byte-exact",
  });

  return [
    ...emitUnitTypeStride14(typeReg, saveTypeTo),
    `    mov ${dest}, ${size} [bx+word ${addr}]`,
  ];
};

const unitTypePropTest: TagHandler = (children, ctx) => {
  const addr = childVal(children, "addr");
  const value = childOpt(children, "value") ?? "0x00";
  const size = childOpt(children, "size") ?? "byte";
  const typeReg = childOpt(children, "type-reg") ?? "bx";
  const field = childOpt(children, "field") ?? "";

  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "unit-type-prop-test",
    func: ctx.func?.name ?? "",
    opKind: "unit-type-table-stride14-test",
    addr,
    value,
    size,
    typeReg,
    field,
    compat: "byte-exact",
  });

  return [
    ...emitUnitTypeStride14(typeReg, ""),
    `    cmp ${size} [bx+word ${addr}], ${value}`,
  ];
};

registerTag("unit-type-prop-read", unitTypePropRead);
registerTag("unit-type-prop-test", unitTypePropTest);

// VROOMM overlay thunk call through the Borland overlay manager segment.
// Body children are emitted before the far call so the tag can own pushes.
const vroommCall: TagHandler = (children, ctx, emitChildren) => {
  const off = childVal(children, "off");
  const name = childOpt(children, "name") ?? "";
  const spAdj = childOpt(children, "sp-adj") ?? "0";
  const body = bodyNodes(children, "off", "name", "sp-adj");

  ctx.recordArtifact({
    kind: "casm-lowering",
    tag: "vroomm-call",
    func: ctx.func?.name ?? "",
    opKind: "vroomm-overlay-thunk-call",
    name,
    segment: "0x181F",
    off,
    spAdj: parseInt(spAdj, 10),
    compat: "byte-exact",
  });

  const out = [
    ...emitChildren(body, ctx),
    `    call word 0x181F:word ${off}`,
  ];
  const adj = parseInt(spAdj, 10);
  if (adj > 0) out.push(`    add sp, byte ${adj}`);
  return out;
};

registerTag("vroomm-call", vroommCall);
