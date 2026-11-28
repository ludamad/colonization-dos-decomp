// Struct and memory address declarations.
// These emit no asm — they populate ctx.structIndex and ctx.memIndex,
// which are dumped into the artifacts JSON and consumed by visualization tools.
//
// ── struct declaration ────────────────────────────────────────────────────────
//
//   <struct>
//     <name>Colony</name>
//     <size>202</size>                ; 0xCA bytes per record
//     <note>One entry per colony in the save file</note>
//     <field>
//       <name>name</name>
//       <offset>0x00</offset>
//       <size>24</size>
//       <type>str</type>
//       <note>Colony name, null-padded</note>
//     </field>
//     <field>
//       <name>population</name>
//       <offset>0x18</offset>
//       <size>2</size>
//       <type>uint16</type>
//     </field>
//   </struct>
//
// ── memory address label ──────────────────────────────────────────────────────
//
//   <mem>
//     <name>colony_array</name>
//     <sav-offset>0x0186</sav-offset>   ; byte offset in save file
//     <type>Colony[]</type>             ; type reference
//     <note>Start of colony array</note>
//   </mem>
//
//   <mem>
//     <name>sorted_list_count</name>
//     <addr>0x3150</addr>               ; image-relative address
//     <type>uint8[28]</type>
//     <note>Per-colony entry count for the sorted display list</note>
//   </mem>

import type { TagHandler } from "../lib/registry.ts";
import { childVal, childOpt, bodyNodes } from "../lib/ast.ts";
import { registerTag, registerPreTag } from "../lib/registry.ts";

// ── struct sub-tags (consumed by <struct> handler, registered to silence warnings)
registerTag("field",  () => []);
registerTag("base",   () => []);
registerTag("count",  () => []);

// ── struct ────────────────────────────────────────────────────────────────────
function parseField(fieldNode: import("../lib/ast.ts").ASTNode): Record<string, unknown> | null {
  if (fieldNode.kind !== "tag" || fieldNode.name !== "field") return null;
  const ch = fieldNode.children;
  return {
    name:   childVal(ch, "name"),
    offset: childOpt(ch, "offset"),
    size:   childOpt(ch, "size") ? parseInt(childOpt(ch, "size")!, 10) : undefined,
    type:   childOpt(ch, "type") ?? "bytes",
    note:   childOpt(ch, "note") ?? "",
  };
}

const structHandler: TagHandler = (children, ctx) => {
  const name  = childVal(children, "name");
  const size  = childOpt(children, "size") ? parseInt(childOpt(children, "size")!, 10) : undefined;
  const note  = childOpt(children, "note") ?? "";
  const fields = children
    .filter(c => c.kind === "tag" && c.name === "field")
    .map(parseField)
    .filter(Boolean);

  ctx.recordArtifact({ kind: "struct", name, size, note, fields });
  return [];
};

registerTag("struct", structHandler);

function inferBorland16TypeSize(typeStr: string, structIndex: ReadonlyMap<string, { size: number }>): number | undefined {
  const clean = typeStr.trim();
  const arr = /^(.+?)\[\s*(\d+)\s*\]$/.exec(clean);
  if (arr) {
    const elemSize = inferBorland16TypeSize(arr[1], structIndex);
    return elemSize !== undefined ? elemSize * parseInt(arr[2], 10) : undefined;
  }
  if (clean.includes("*")) {
    return /\b(?:__)?far\b/.test(clean) ? 4 : 2;
  }
  const normalized = clean.replace(/\s+/g, " ");
  if (/^(?:uint8_t|int8_t|uint8|int8|char|unsigned char|signed char)$/.test(normalized)) return 1;
  if (/^(?:uint16_t|int16_t|uint16|int16|short|int|unsigned|unsigned short|unsigned int|signed short|signed int)$/.test(normalized)) return 2;
  if (/^(?:uint32_t|int32_t|uint32|int32|long|unsigned long|signed long)$/.test(normalized)) return 4;
  const st = /^(?:struct\s+)?([A-Za-z_]\w*)$/.exec(normalized);
  if (st) {
    const def = structIndex.get(st[1]);
    if (def && def.size > 0) return def.size;
  }
  return undefined;
}

registerPreTag("struct", (children, ctx) => {
  const name = childOpt(children, "name");
  if (!name) return;
  const sizeStr = childOpt(children, "size");
  const explicitSize = sizeStr ? parseInt(sizeStr, 10) : 0;
  const baseStr = childOpt(children, "base");
  const base = baseStr ? parseInt(baseStr, 16) : undefined;
  const countStr = childOpt(children, "count");
  const count = countStr ? parseInt(countStr, 10) : 0;
  const fields = new Map<string, { offset: string; fieldSize: number; type: string }>();
  let runningOffset = 0;
  let allFieldsExact = true;
  for (const c of children) {
    if (c.kind !== "tag" || c.name !== "field") continue;
    const fn = childOpt(c.children, "name");
    const fo = childOpt(c.children, "offset");
    const fs = childOpt(c.children, "size");
    const ft = childOpt(c.children, "type") ?? "";
    if (!fn) continue;
    const inferredSize = fs ? parseInt(fs, 10) : inferBorland16TypeSize(ft, ctx.structIndex);
    const fieldSize = inferredSize ?? 1;
    if (inferredSize === undefined) allFieldsExact = false;
    const offsetNum = fo !== undefined ? parseInt(fo, 0) : runningOffset;
    const offsetStr = fo ?? `0x${offsetNum.toString(16)}`;
    fields.set(fn, { offset: offsetStr, fieldSize, type: ft });
    runningOffset = offsetNum + fieldSize;
  }
  const size = explicitSize > 0 ? explicitSize : runningOffset;
  // Preserve declaration facts needed by strict aggregate-return validation
  // without changing permissive legacy struct metadata for unrelated uses.
  const declaredFields = children.filter(c=>c.kind==="tag"&&c.name==="field");
  const exactlyOneScalar = (nodes: typeof children, key: string): boolean => {
    const values = nodes.filter(c=>c.kind==="tag"&&c.name===key);
    return values.length===1&&values[0].kind==="tag"&&values[0].children.length===1&&values[0].children[0].kind==="line";
  };
  const declaredLayoutExact = (size > 0 && allFieldsExact && declaredFields.length > 0 && (
    exactlyOneScalar(children,"size") && /^\d+$/.test(sizeStr??"") && declaredFields.every(c=>
      c.kind==="tag"&&["name","offset","size","type"].every(k=>exactlyOneScalar(c.children,k))&&
      /^\d+$/.test(childOpt(c.children,"size")??""))
    || (sizeStr===undefined&&declaredFields.every(c=>c.kind==="tag"&&exactlyOneScalar(c.children,"name")&&exactlyOneScalar(c.children,"type")&&childOpt(c.children,"size")===undefined))
  ));
  ctx.structIndex.set(name, { size, base, count, fields, declaredFieldCount: declaredFields.length, declaredLayoutExact } as Parameters<typeof ctx.structIndex.set>[1] & { count: number });
});

// ── mem ───────────────────────────────────────────────────────────────────────
// A far DS pointer is a four-byte offset/segment pair. Keep its
// native C pointee type distinct from the target address-space metadata.
function memoryAddressSpace(name: string, type: string, addr: number | undefined, value: string | undefined): "far" | undefined {
  if (value === undefined) return undefined;
  if (value !== "far" || !/^[A-Za-z_]\w*\*$/.test(type) || addr === undefined || !Number.isInteger(addr) || addr < 0 || addr > 0xFFFC)
    throw new Error(`${name}: far address-space requires a DS struct pointer with four-byte storage`);
  return value;
}

const memHandler: TagHandler = (children, ctx) => {
  const name      = childVal(children, "name");
  const addrStr   = childOpt(children, "addr");
  const savOff    = childOpt(children, "sav-offset");
  const type      = childOpt(children, "type") ?? "";
  const note      = childOpt(children, "note") ?? "";

  const addr = addrStr ? parseInt(addrStr, 16) : undefined;

  const addressSpace = memoryAddressSpace(name,type,addr,childOpt(children,"address-space"));
  ctx.checkWideDSCounterCanonicalStorage(name,{addr,type,addressSpace});
  ctx.memIndex.set(name, { addr, savOffset: savOff, type, note, addressSpace });
  ctx.recordArtifact({ kind: "mem", name, addr, savOffset: savOff, type, note, ...(addressSpace ? {addressSpace,pointerBytes:4} : {}) });
  return [];
};

registerTag("mem", memHandler);

registerPreTag("mem", (children, ctx) => {
  const name    = childOpt(children, "name");
  const addrStr = childOpt(children, "addr");
  if (name) {
    const addressSpace = childOpt(children,"address-space");
    if (addressSpace !== undefined) {
      const addr = addrStr ? parseInt(addrStr,16) : undefined;
      const type = childOpt(children,"type") ?? "";
      ctx.memIndex.set(name,{addr,type,note:"",addressSpace:memoryAddressSpace(name,type,addr,addressSpace)});
    } else if (addrStr) ctx.memIndex.set(name,{addr:parseInt(addrStr,16),type:childOpt(children,"type")??"",note:""});
  }
});
