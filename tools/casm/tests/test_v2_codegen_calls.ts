// Isolated tests for Category E: Call staging, N-way/multi-group shared-call,
// nested RTL calls, and ovl_28 open_packed_resource staging patterns.
import assert from "node:assert/strict";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT16_TYPE, UINT8_TYPE, UINT16_TYPE, INT32_TYPE, VOID_TYPE,
  makePtrType, type V2ExternFuncDecl,
} from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

let passed = 0;
let failed = 0;
function test(name: string, fn: () => void): void {
  try {
    fn();
    passed++;
    console.log("  PASS " + name);
  } catch (err) {
    failed++;
    console.log("  FAIL " + name + ": " + (err instanceof Error ? err.message.split("\n")[0] : String(err)));
  }
}

const u8Far = makePtrType(UINT8_TYPE, false, "far");
const ps = (...types: readonly V2ExternFuncDecl["params"][number]["type"][]) =>
  types.map((type, idx) => ({ name: "a" + idx, type }));

// E1a: ovl_28 Spot 1 — order=rtl pair-var absorption (`mov ax, di; mov dx, [bp+6]; add ax, 26; push dx; push ax`)
test("E1a: order=rtl pair-var absorption emits push rhs then mov ax,di; mov dx,[bp+N]; add ax,26; push dx; push ax", () => {
  const cmpDecl: V2ExternFuncDecl = {
    name: "far_strncmp",
    farTarget: { seg: 0x0d1d, off: 0x1084 },
    convention: "far-caller",
    params: ps(UINT16_TYPE, UINT16_TYPE, u8Far, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(uint16_t hdr_off_arg, uint16_t hdr_seg_arg) {
       /* @casm loc=di */ uint16_t hdr_off = hdr_off_arg;
       /* @casm loc=ax */ uint16_t p_off = hdr_off;
       /* @casm loc=dx */ uint16_t p_seg = hdr_seg_arg;
       p_off += 26;
       return (/* @casm order=rtl */ far_strncmp(p_off, p_seg, g_sig, 12));
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_sig", address: 0x240a, elemType: UINT8_TYPE, elemStride: 1, count: 12 }],
      externs: [cmpDecl],
    },
  );
  assert.match(
    f.asm,
    /push\s+byte\s+12[\s\S]*push\s+ds[\s\S]*push\s+9226[\s\S]*mov(?:\.r)?\s+ax,\s*di[\s\S]*mov\s+dx,\s*\[bp\+6\][\s\S]*add\s+ax,\s*(?:byte\s+)?26[\s\S]*push\s+dx[\s\S]*push\s+ax/,
    f.asm,
  );
});

// E1b: ovl_28 Spot 2 — deferredEsSaveBeforeCall for dos_get_es + mov reg, reg + lea prepended to ES slice
test("E1b: order=rtl call with dos_get_es defers mov si,ax; mov [bp-N],si; mov [bp-M],es; mov si,es after pushes", () => {
  const cpyDecl: V2ExternFuncDecl = {
    name: "far_strcpy",
    farTarget: { seg: 0x0d1d, off: 0x117e },
    convention: "far-caller",
    params: ps(UINT16_TYPE, UINT16_TYPE, u8Far),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `uint16_t f(uint16_t hdr_off_arg, uint16_t hdr_seg_arg) {
       /* @casm loc=stack */ uint16_t prefix_seg;
       /* @casm loc=stack */ uint16_t prefix_off;
       /* @casm loc=di */ uint16_t hdr_off = hdr_off_arg;
       dos_set_es(hdr_seg_arg);
       /* @casm loc=ax form=lea */ uint16_t p_off = (uint16_t)(hdr_off + 26);
       /* @casm loc=si */ uint16_t p_si = p_off;
       prefix_off = p_si;
       prefix_seg = dos_get_es();
       /* @casm loc=si */ uint16_t saved_es = dos_get_es();
       (/* @casm order=rtl */ far_strcpy(p_off, dos_get_es(), g_sig));
       dos_set_es(saved_es);
       return prefix_off + prefix_seg;
     }`,
    {
      defaultRegDir: "r",
      arrays: [{ name: "g_sig", address: 0x2418, elemType: UINT8_TYPE, elemStride: 1, count: 12 }],
      externs: [cpyDecl],
    },
  );
  assert.match(
    f.asm,
    /push\s+ds[\s\S]*push\s+9240[\s\S]*lea\s+ax,\s*\[di\+26\][\s\S]*push\s+es[\s\S]*push\s+ax[\s\S]*mov(?:\.r)?\s+si,\s*ax[\s\S]*mov\s+\[bp-\d+\],\s*si[\s\S]*mov\s+\[bp-\d+\],\s*es[\s\S]*mov\s+si,\s*es[\s\S]*call/,
    f.asm,
  );
});

// E1c: ovl_28 Spot 3 — deferred multi-op reg-arg setup (es=dx; si=di; ax=es[si+40]*10; sub dx,dx; bx=es[si+6])
test("E1c: far-callee mixed-ABI defers multi-op ES/shift/alu reg-arg setup past stack pushes", () => {
  const rdDecl: V2ExternFuncDecl = {
    name: "read_items",
    farTarget: { seg: 0x1a1f, off: 0x0cb4 },
    convention: "far-callee",
    regArgs: ["bx", "dx", "ax"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: INT32_TYPE,
  };
  const f = compileV2(
    `int32_t f(uint16_t hdr_off_arg, uint16_t hdr_seg_arg) {
       /* @casm loc=di */ uint16_t hdr_off = hdr_off_arg;
       /* @casm loc=ax */ uint16_t e_off = hdr_off;
       /* @casm loc=dx */ uint16_t e_seg = hdr_seg_arg;
       e_off += 42;
       dos_set_es(e_seg);
       /* @casm loc=si */ uint16_t base_si = hdr_off;
       /* @casm loc=ax */ uint16_t cnt = dos_es_load16((uint16_t)(base_si + 40));
       /* @casm loc=dx */ uint16_t cnt_copy = cnt;
       cnt <<= 2;
       /* @casm form=dir-r */ cnt += cnt_copy;
       cnt <<= 1;
       /* @casm loc=dx form=sub-zero */ int16_t z_hi = 0;
       /* @casm loc=bx */ uint16_t sh = dos_es_load16((uint16_t)(base_si + 6));
       return read_items((int16_t)sh, z_hi, (int16_t)cnt, 1, 0, (int16_t)e_off, (int16_t)e_seg);
     }`,
    { defaultRegDir: "r", externs: [rdDecl] },
  );
  assert.match(
    f.asm,
    /mov(?:\.r)?\s+ax,\s*di[\s\S]*mov\s+dx,\s*\[bp\+6\][\s\S]*add\s+ax,\s*(?:byte\s+)?42[\s\S]*push\s+dx[\s\S]*push\s+ax[\s\S]*push\s+byte\s+0[\s\S]*push\s+byte\s+1[\s\S]*mov\s+es,\s*dx[\s\S]*mov(?:\.r)?\s+si,\s*di[\s\S]*mov\s+ax,\s*\[es:si\+40\][\s\S]*shl\s+ax,\s*2[\s\S]*add\.r\s+ax,\s*dx[\s\S]*shl\s+ax,\s*1[\s\S]*sub\.r\s+dx,\s*dx[\s\S]*mov\s+bx,\s*\[es:si\+6\][\s\S]*call/,
    f.asm,
  );
});

// E2 (Cluster #2): N-way (3+ arms) AND multi-group form=shared-call in a single function!
test("E2a: N-way (3-arm) form=shared-call shares single call+cleanup tail", () => {
  const drawDecl: V2ExternFuncDecl = {
    name: "draw_msg",
    asmTarget: "0x0070",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t mode, int16_t y) {
       if (mode == 0) {
         (/* @casm form=shared-call */ draw_msg(10, y));
       } else if (mode == 1) {
         (/* @casm form=shared-call */ draw_msg(20, y));
       } else {
         (/* @casm form=shared-call */ draw_msg(30, y));
       }
       return y + 1;
     }`,
    { defaultRegDir: "r", externs: [drawDecl] },
  );
  const calls = f.asm.match(/\bcall\b/g) ?? [];
  assert.equal(calls.length, 1, `expected 1 shared call, got ${calls.length}:\n${f.asm}`);
  for (const [mode, expArg0] of [[0, 10], [1, 20], [2, 30]]) {
    let gotArg0 = -1;
    let gotArg1 = -1;
    const res = runX86_16({
      bytes: f.bytes,
      convention: "near-caller",
      stackArgs: [mode, 7],
      externs: [{
        address: 0x0070,
        convention: "near-caller",
        stackBytes: 4,
        fn: (ctx) => {
          gotArg0 = ctx.readStack16(0);
          gotArg1 = ctx.readStack16(2);
        },
      }],
    });
    assert.equal(gotArg0, expArg0, f.asm);
    assert.equal(gotArg1, 7, f.asm);
    assert.equal(res.ax, 8, f.asm);
  }
});

test("E2b: multi-group form=shared-call (2 distinct shared pairs in 1 function)", () => {
  const fnADecl: V2ExternFuncDecl = {
    name: "fn_a",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: ps(INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const fnBDecl: V2ExternFuncDecl = {
    name: "fn_b",
    asmTarget: "0x0084",
    convention: "near-caller",
    params: ps(INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t c1, int16_t c2) {
       if (c1) (/* @casm form=shared-call */ fn_a(1));
       else (/* @casm form=shared-call */ fn_a(2));
       if (c2) (/* @casm form=shared-call */ fn_b(3));
       else (/* @casm form=shared-call */ fn_b(4));
       return 9;
     }`,
    { defaultRegDir: "r", externs: [fnADecl, fnBDecl] },
  );
  const calls = f.asm.match(/\bcall\b/g) ?? [];
  assert.equal(calls.length, 2, `expected 2 shared calls (1 per group), got ${calls.length}:\n${f.asm}`);
  let gotA = 0, gotB = 0;
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [0, 1],
    externs: [
      { address: 0x0080, convention: "near-caller", stackBytes: 2, fn: (ctx) => { gotA = ctx.readStack16(0); } },
      { address: 0x0084, convention: "near-caller", stackBytes: 2, fn: (ctx) => { gotB = ctx.readStack16(0); } },
    ],
  });
  assert.equal(gotA, 2, f.asm);
  assert.equal(gotB, 3, f.asm);
  assert.equal(res.ax, 9, f.asm);
});

// E3 (Cluster #6): Nested call inside order=rtl with non-empty right slice & post-call +1
test("E3: order=rtl nested call with non-empty pure right slice and post-call +1", () => {
  const innerDecl: V2ExternFuncDecl = {
    name: "inner_fn",
    asmTarget: "0x0090",
    convention: "near-caller",
    params: ps(INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const outerDecl: V2ExternFuncDecl = {
    name: "outer_fn",
    asmTarget: "0x0094",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t x, int16_t y) {
       return (/* @casm order=rtl */ outer_fn(inner_fn(x) + 1, y + 5));
     }`,
    { defaultRegDir: "r", externs: [innerDecl, outerDecl] },
  );
  assert.match(f.asm, /add\s+ax,\s*(?:byte\s+)?5[\s\S]*push\s+ax[\s\S]*call\s+0x0090[\s\S]*(?:inc\s+ax|add\s+ax,\s*(?:byte\s+)?1)[\s\S]*push\s+ax[\s\S]*call\s+0x0094/, f.asm);
  const res = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [10, 3],
    externs: [
      { address: 0x0090, convention: "near-caller", stackBytes: 2, fn: (ctx) => ctx.readStack16(0) * 2 },
      { address: 0x0094, convention: "near-caller", stackBytes: 4, fn: (ctx) => ctx.readStack16(0) * 100 + ctx.readStack16(2) },
    ],
  });
  assert.equal(res.ax, 2108, f.asm);
});

test("E3b: order=rtl nested 32-bit call with load-global arg after right-side borrow mask", () => {
  const lookupDecl: V2ExternFuncDecl = {
    name: "lookup_str",
    asmTarget: "0x0090",
    convention: "near-caller",
    params: ps(INT16_TYPE),
    returnType: INT32_TYPE,
  };
  const drawDecl: V2ExternFuncDecl = {
    name: "draw_text",
    asmTarget: "0x0094",
    convention: "near-caller",
    params: ps(INT32_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(void) {
       (/* @casm order=rtl */ draw_text(
         lookup_str(g_fmt),
         g_y,
         (-(int16_t)(/* @casm form=imm16 */ g_mode >= 1)) & 15));
     }`,
    {
      defaultRegDir: "r",
      compactWordArgs: true,
      globals: [
        { name: "g_fmt", type: INT16_TYPE, address: 0x2dbe },
        { name: "g_y", type: INT16_TYPE, address: 0x9e56 },
        { name: "g_mode", type: UINT16_TYPE, address: 0x929c },
      ],
      externs: [lookupDecl, drawDecl],
    },
  );
  // Borrow mask and g_y must be pushed BEFORE calling lookup_str(g_fmt)
  assert.match(f.asm, /cmp\s+word\s+\[37532\][\s\S]*cmc[\s\S]*sbb\.r\s+ax,\s*ax[\s\S]*and\s+ax,[\s\S]*push\s+ax[\s\S]*push\s+word\s+\[40534\][\s\S]*push\s+word\s+\[11710\][\s\S]*call\s+0x0090[\s\S]*push\s+(?:dx|cx)[\s\S]*push\s+(?:ax|dx)[\s\S]*call\s+0x0094/, f.asm);
});

test("E3c: order=rtl call with post-inc global assignment pushes pure right arg first and emits mov ax, [g]; inc word [g]; mov [bp-N], ax; push ax", () => {
  const setDecl: V2ExternFuncDecl = {
    name: "set_unit_owner",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: ps(INT16_TYPE, UINT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(uint16_t owner) {
       /* @casm loc=stack */ int16_t new_unit;
       (/* @casm order=rtl */ set_unit_owner((new_unit = unit_count++), owner));
       return new_unit;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "unit_count", address: 0x539c, type: INT16_TYPE }],
      externs: [setDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+4\][\s\S]*mov\s+ax,\s*\[21404\][\s\S]*inc\s+word\s+\[21404\][\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*push\s+ax[\s\S]*call\s+0x0080/, f.asm);
  let gotUnit = -1, gotOwner = -1;
  const r = runX86_16({
    bytes: f.bytes,
    convention: "near-caller",
    stackArgs: [3],
    dsWords: new Map([[0x539c, 42]]),
    externs: [{
      address: 0x0080,
      convention: "near-caller",
      stackBytes: 4,
      fn: (ctx) => {
        gotUnit = ctx.readStack16(0);
        gotOwner = ctx.readStack16(2);
      },
    }],
  });
  assert.equal(gotUnit, 42, f.asm);
  assert.equal(gotOwner, 3, f.asm);
  assert.equal(r.ax, 42, f.asm);
});

test("E1d: mixed-ABI call folds near-to-far stack array across trailing dos_es_load16 stack args and defers reg arg ax", () => {
  const measureDecl: V2ExternFuncDecl = {
    name: "measure_fn",
    asmTarget: "0x0088",
    convention: "near-callee",
    regArgs: ["ax"],
    params: ps(UINT16_TYPE, u8Far, UINT16_TYPE, UINT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(uint16_t style_seg, uint16_t style_off) {
       uint8_t buf[16];
       /* @casm loc=bx */ uint16_t b = style_off;
       buf[0] = 65;
       dos_set_es(style_seg);
       return measure_fn(
         dos_es_load16(b),
         (uint8_t far *)buf,
         dos_es_load16((uint16_t)(b + 8)),
         dos_es_load16((uint16_t)(b + 10)));
     }`,
    { defaultRegDir: "r", externs: [measureDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[es:bx\+10\][\s\S]*push\s+word\s+\[es:bx\+8\][\s\S]*lea\s+ax,\s*\[bp-16\][\s\S]*push\s+ss[\s\S]*push\s+ax[\s\S]*mov\s+ax,\s*\[es:bx\][\s\S]*call\s+0x0088/, f.asm);
});

test("E1e: order=rtl defers loc=si/di register copy past stack pushes even with loc hint", () => {
  const checkDecl: V2ExternFuncDecl = {
    name: "check_ocean",
    asmTarget: "0x0090",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t x, int16_t y, int16_t idx) {
       /* @casm loc=bx */ int16_t off = idx + idx;
       /* @casm loc=si */ int16_t saved = off;
       int16_t r = (/* @casm order=rtl */ check_ocean(x, y));
       return r + saved;
     }`,
    { defaultRegDir: "r", externs: [checkDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+6\][\s\S]*push\s+word\s+\[bp\+4\][\s\S]*mov(?:\.r)?\s+si,\s*bx[\s\S]*call\s+0x0090/, f.asm);
});

test("E1f: far-callee mixed-ABI defers global ax/dx reg-arg loads past push ax of prior call return", () => {
  const validateDecl: V2ExternFuncDecl = {
    name: "validate_area",
    asmTarget: "0x0090",
    convention: "near-caller",
    params: [],
    returnType: INT16_TYPE,
  };
  const readLayerDecl: V2ExternFuncDecl = {
    name: "read_layer",
    asmTarget: "0x0094",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t handle) {
       int16_t validation = validate_area();
       (/* @casm order=ltr */ read_layer(g_area_lo, g_area_hi, handle, validation, g_layer_lo, g_layer_hi));
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_area_lo", address: 0x85a4, type: INT16_TYPE },
        { name: "g_area_hi", address: 0x85a6, type: INT16_TYPE },
        { name: "g_layer_lo", address: 0x8598, type: INT16_TYPE },
        { name: "g_layer_hi", address: 0x859a, type: INT16_TYPE },
      ],
      externs: [validateDecl, readLayerDecl],
    },
  );
  assert.match(f.asm, /call\s+0x0090[\s\S]*push\s+word\s+\[34202\][\s\S]*push\s+word\s+\[34200\][\s\S]*push\s+ax[\s\S]*mov\s+ax,\s*\[34212\][\s\S]*mov\s+dx,\s*\[34214\][\s\S]*mov\s+bx,\s*\[bp\+4\][\s\S]*call\s+0x0094/, f.asm);
});

test("E2c: form=shared-call order=rtl emits direct immediate pushes and add sp, 2 instead of mov ax + pop cx", () => {
  const dlgDecl: V2ExternFuncDecl = {
    name: "show_dlg",
    asmTarget: "0x0098",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t mode) {
       if (mode == 0) (/* @casm form=shared-call order=rtl */ show_dlg(0x13cb, 1));
       else (/* @casm form=shared-call order=rtl */ show_dlg(0x13d7, 2));
       return mode;
     }`,
    { defaultRegDir: "r", externs: [dlgDecl] },
  );
  assert.match(f.asm, /push\s+(?:byte\s+)?1[\s\S]*push\s+(?:word\s+)?5067/, f.asm);
  assert.doesNotMatch(f.asm, /mov\s+ax,\s*1/, f.asm);
  assert.equal((f.asm.match(/\bcall\b/g) ?? []).length, 1, f.asm);
});

test("E3d: order=rtl absorbs (g = 0) global store and (local = imm) assign-push in exact RTL order", () => {
  const loadDecl: V2ExternFuncDecl = {
    name: "load_asset",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, u8Far),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(void) {
       /* @casm loc=stack */ int16_t width;
       uint8_t pal[16];
       (/* @casm order=rtl */ load_asset(10, (width = 68), (g_cur = 0), (uint8_t far *)pal));
       return width;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_cur", address: 0xa60a, type: INT16_TYPE }],
      externs: [loadDecl],
    },
  );
  assert.match(f.asm, /lea\s+ax,\s*\[bp-18\][\s\S]*push\s+ss[\s\S]*push\s+ax[\s\S]*sub\.r\s+ax,\s*ax[\s\S]*mov\s+\[42506\],\s*ax[\s\S]*push\s+ax[\s\S]*mov\s+ax,\s*68[\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*push\s+ax[\s\S]*push\s+(?:byte\s+)?10[\s\S]*call\s+0x0080/, f.asm);
});

test("E1g: order=rtl call with regArgs slides independent mov si, cx past reg-arg setup right before call", () => {
  const allocDecl: V2ExternFuncDecl = {
    name: "alloc_mem",
    asmTarget: "0x0090",
    convention: "near-callee",
    regArgs: ["ax", "dx"],
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t lo, int16_t hi, int16_t tag) {
       /* @casm loc=cx */ int16_t t = tag;
       /* @casm loc=si */ int16_t saved = t;
       int16_t r = (/* @casm order=rtl */ alloc_mem(lo, hi));
       return r + saved;
     }`,
    { defaultRegDir: "r", externs: [allocDecl] },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[bp\+4\][\s\S]*mov\s+dx,\s*\[bp\+6\][\s\S]*mov(?:\.r)?\s+si,\s*cx[\s\S]*call\s+0x0090/, f.asm);
});

test("F13a: parallelMoves reuses register already loaded from identical [bp+disp] slot", () => {
  const clipDecl: V2ExternFuncDecl = {
    name: "restore_clip",
    asmTarget: "0x00e2",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t a, int16_t b) {
       /* @casm loc=stack */ int16_t x = a;
       /* @casm loc=stack */ int16_t y = b;
       restore_clip(x, y, x, 48, 72, y);
     }`,
    { defaultRegDir: "r", externs: [clipDecl] },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[bp-2\][\s\S]*mov\s+dx,\s*\[bp-4\][\s\S]*mov(?:\.r)?\s+bx,\s*ax[\s\S]*call\s+0x00e2/, f.asm);
});

test("E1h: deferredCalleeRegSetupStart cooperates with order=rtl stack-arg slices", () => {
  const rectDecl: V2ExternFuncDecl = {
    name: "draw_rect",
    asmTarget: "0x00ce",
    convention: "near-callee",
    regArgs: ["ax", "bx", "dx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, UINT8_TYPE, INT16_TYPE, UINT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t a, int16_t b, uint8_t c) {
       /* @casm loc=stack */ int16_t x = a;
       /* @casm loc=stack */ int16_t y = b;
       /* @casm loc=stack */ uint8_t color = c;
       /* @casm loc=ax */ int16_t rx = x;
       /* @casm loc=bx */ int16_t r2 = rx + 67;
       (/* @casm order=rtl */ draw_rect(rx, r2, y, color, y + 89, g_h));
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_h", address: 0x2da8, type: UINT16_TYPE }],
      externs: [rectDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[11688\][\s\S]*mov\s+ax,\s*\[bp-4\][\s\S]*add\s+ax,\s*89[\s\S]*push\s+ax[\s\S]*mov\s+al,\s*\[bp-6\][\s\S]*push\s+ax[\s\S]*mov\s+ax,\s*\[bp-2\][\s\S]*mov(?:\.r)?\s+bx,\s*ax[\s\S]*add\s+bx,\s*67[\s\S]*mov\s+dx,\s*\[bp-4\][\s\S]*call\s+0x00ce/, f.asm);
});

test("F15a: order=rtl nested 32-bit call taking global arg allocates DX:AX directly without mov cx, dx; mov dx, ax", () => {
  const findDecl: V2ExternFuncDecl = {
    name: "find_str",
    asmTarget: "0x0022",
    convention: "near-caller",
    params: ps(UINT16_TYPE),
    returnType: u8Far,
  };
  const drawDecl: V2ExternFuncDecl = {
    name: "draw_dlg",
    asmTarget: "0x01c8",
    convention: "near-caller",
    params: ps(u8Far, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t y) {
       (/* @casm order=rtl */ draw_dlg(find_str(g_id), 23, y));
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_id", address: 0x2efe, type: UINT16_TYPE }],
      externs: [findDecl, drawDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+4\][\s\S]*push\s+(?:byte\s+)?23[\s\S]*push\s+word\s+\[12030\][\s\S]*call\s+0x0022[\s\S]*add\s+sp,\s*2[\s\S]*push\s+dx[\s\S]*push\s+ax[\s\S]*call\s+0x01c8/, f.asm);
});

test("F15b: B3 order=rtl near-to-far fast path handles stack array decay into loc=cx directly", () => {
  const textDecl: V2ExternFuncDecl = {
    name: "draw_text",
    asmTarget: "0x0100",
    convention: "near-caller",
    params: ps(u8Far, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t x) {
       uint8_t text[16];
       text[0] = 0;
       /* @casm loc=cx */ uint8_t *p = text;
       (/* @casm order=rtl */ draw_text(dos_make_far_ptr(dos_get_ss(), (uint16_t)p), x));
     }`,
    { defaultRegDir: "r", externs: [textDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+4\][\s\S]*lea\s+cx,\s*\[bp-16\][\s\S]*push\s+ss[\s\S]*push\s+cx[\s\S]*call\s+0x0100/, f.asm);
});

test("F15c: deferredCalleeRegSetupStart steps past live-across-call mov si, ax save copy", () => {
  const spriteDecl: V2ExternFuncDecl = {
    name: "draw_sprite",
    asmTarget: "0x0254",
    convention: "near-callee",
    regArgs: ["ax", "bx", "dx"],
    params: ps(INT16_TYPE, makePtrType(UINT8_TYPE), INT16_TYPE, INT16_TYPE, UINT16_TYPE, UINT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t base, int16_t delta, int16_t x, int16_t y) {
       /* @casm loc=ax */ int16_t id = base + delta;
       /* @casm loc=si */ int16_t saved = id;
       (/* @casm order=rtl form=lea */ draw_sprite(id, &g_screen, x, y, g_lo, g_hi));
       return saved;
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_lo", address: 0x083e, type: UINT16_TYPE },
        { name: "g_hi", address: 0x0840, type: UINT16_TYPE },
        { name: "g_screen", address: 0x2da8, type: UINT8_TYPE },
      ],
      externs: [spriteDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[2112\][\s\S]*push\s+word\s+\[2110\][\s\S]*push\s+word\s+\[bp\+10\][\s\S]*add\s+ax,\s*\[bp\+6\][\s\S]*lea\s+bx,\s*\[11688\][\s\S]*mov\s+dx,\s*\[bp\+8\][\s\S]*mov(?:\.r)?\s+si,\s*ax[\s\S]*call\s+0x0254/, f.asm);
});

test("F15d: order=rtl absorbs load-far byte read into stack-arg slice", () => {
  const copyDecl: V2ExternFuncDecl = {
    name: "copy_img",
    asmTarget: "0x00e2",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(void) {
       (/* @casm order=rtl */ copy_img(241, g_y, 241, (uint8_t)/* @casm seg=es */ g_font[0], 79, g_y));
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_y", address: 0x9e56, type: INT16_TYPE },
        { name: "g_font", address: 0x089e, type: u8Far },
      ],
      externs: [copyDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[40534\][\s\S]*push\s+(?:byte\s+)?79[\s\S]*les\s+bx,\s*\[2206\][\s\S]*mov\s+al,\s*\[es:bx\][\s\S]*sub(?:\.r)?\s+ah,\s*ah[\s\S]*push\s+ax[\s\S]*mov\s+dx,\s*\[40534\][\s\S]*mov\s+ax,\s*241[\s\S]*mov(?:\.r)?\s+bx,\s*ax[\s\S]*call\s+0x00e2/, f.asm);
});

test("F16a: form=keep-sp preserves caller add sp, N before leave/retf", () => {
  const showDecl: V2ExternFuncDecl = {
    name: "show_info",
    asmTarget: "0x0100",
    convention: "near-caller",
    params: ps(INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `/* @casm frame=enter ret=leave */
     int16_t f(int16_t x) {
       /* @casm loc=stack */ int16_t res = x;
       (/* @casm form=keep-sp */ show_info(x));
       return res;
     }`,
    { defaultRegDir: "r", externs: [showDecl] },
  );
  assert.match(f.asm, /call\s+0x0100[\s\S]*add\s+sp,\s*2[\s\S]*mov\s+ax,\s*\[bp-2\][\s\S]*leave/, f.asm);
});

test("F16c: order=rtl nested call post-chain absorbs cbw + frame store + sub imm before outer push", () => {
  const readDecl: V2ExternFuncDecl = {
    name: "read_nibble",
    asmTarget: "0x0040",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: { kind: "int", intType: "signed-char" },
  };
  const tblDecl: V2ExternFuncDecl = {
    name: "get_tbl",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t dx, int16_t dy, int16_t owner) {
       /* @casm loc=stack */ int16_t saved = 0;
       int16_t v = (/* @casm order=rtl */ get_tbl((saved = (int16_t)read_nibble(dx, dy)) - 4, owner));
       return v + saved;
     }`,
    { defaultRegDir: "r", externs: [readDecl, tblDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+8\][\s\S]*push\s+word\s+\[bp\+6\][\s\S]*push\s+word\s+\[bp\+4\][\s\S]*call\s+0x0040[\s\S]*add\s+sp,\s*4[\s\S]*cbw[\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*sub\s+ax,\s*4[\s\S]*push\s+ax[\s\S]*call\s+0x0080/, f.asm);
});

test("F17a: init=uninit hint suppresses HIR_UNINITIALIZED_READ on path-sensitive stack local", () => {
  const f = compileV2(
    `int16_t f(int16_t cond, int16_t v) {
       /* @casm loc=stack init=uninit */ int16_t best;
       if (cond != 0) best = v;
       return best;
     }`,
    { defaultRegDir: "r" },
  );
  assert.match(f.asm, /mov\s+ax,\s*\[bp-2\]/, f.asm);
});

test("F17b: deferredCalleeRegSetupStart allows store-global of a reg-arg value", () => {
  const matchDecl: V2ExternFuncDecl = {
    name: "find_match",
    asmTarget: "0x0000",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, makePtrType(INT16_TYPE), INT16_TYPE, makePtrType(INT16_TYPE)),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t val, int16_t sea) {
       /* @casm loc=ax */ int16_t cx = (g_ref << 2) + 1;
       g_cur_x = cx;
       (/* @casm order=rtl form=lea */ find_match(cx, val, &g_cur_x, sea, &g_cur_y));
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_ref", address: 0xa572, type: INT16_TYPE },
        { name: "g_cur_x", address: 0xa14e, type: INT16_TYPE },
        { name: "g_cur_y", address: 0xa14c, type: INT16_TYPE },
      ],
      externs: [matchDecl],
    },
  );
  assert.match(f.asm, /push\s+41292[\s\S]*push\s+word\s+\[bp\+6\][\s\S]*mov\s+ax,\s*\[42354\][\s\S]*shl\s+ax,\s*2[\s\S]*(?:inc\s+ax|add\s+ax,\s*1)[\s\S]*mov\s+\[41294\],\s*ax[\s\S]*lea\s+bx,\s*\[41294\][\s\S]*call\s+0x0000/, f.asm);
});

test("F17d: form=shared-call shares lea ax, [bp-N] prefix across arms", () => {
  const fmtDecl: V2ExternFuncDecl = {
    name: "append_fmt",
    asmTarget: "0x016e",
    convention: "near-caller",
    params: ps(makePtrType(UINT8_TYPE), UINT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t mode) {
       uint8_t buf[16];
       buf[0] = 0;
       if (mode == 0) (/* @casm form=shared-call order=rtl */ append_fmt(buf, 10));
       else (/* @casm form=shared-call order=rtl */ append_fmt(buf, 20));
     }`,
    { defaultRegDir: "r", externs: [fmtDecl] },
  );
  assert.equal((f.asm.match(/\blea\s+ax,\s*\[bp-16\]/g) ?? []).length, 1, f.asm);
});

test("F18a: deferredCalleeRegSetupStart defers widening16 mul-wide past stack pushes", () => {
  const copyDecl: V2ExternFuncDecl = {
    name: "copy_block",
    asmTarget: "0x033a",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t tx, int16_t ty, int16_t x_out) {
       int16_t py = (int16_t)((int32_t)(ty - g_top) * (int32_t)g_th);
       int16_t px = (int16_t)((int32_t)(tx - g_left) * (int32_t)g_tw);
       copy_block(px, py, x_out, g_th, g_tw);
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_top", address: 0x1000, type: INT16_TYPE },
        { name: "g_left", address: 0x1002, type: INT16_TYPE },
        { name: "g_th", address: 0x8326, type: INT16_TYPE },
        { name: "g_tw", address: 0x5ad4, type: INT16_TYPE },
      ],
      externs: [copyDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[23252\][\s\S]*push\s+word\s+\[33574\][\s\S]*imul\s+word\s+\[33574\][\s\S]*imul\s+word\s+\[23252\][\s\S]*call\s+0x033a/, f.asm);
});

test("F18b+c: order=rtl absorbs chained local1 = local2 = imm and slides mov si, [bp-N] past pushes", () => {
  const drawDecl: V2ExternFuncDecl = {
    name: "draw_title",
    asmTarget: "0x0100",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t a) {
       /* @casm loc=stack */ int16_t saved_h = a;
       /* @casm loc=stack */ int16_t dx = 0;
       /* @casm loc=stack */ int16_t cx = 0;
       /* @casm loc=si */ int16_t keep = saved_h;
       (/* @casm order=rtl */ draw_title((cx = dx = 56), 208, a));
       return keep + dx + cx;
     }`,
    { defaultRegDir: "r", externs: [drawDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+4\][\s\S]*push\s+208[\s\S]*mov\s+ax,\s*56[\s\S]*mov\s+\[bp-4\],\s*ax[\s\S]*mov\s+\[bp-6\],\s*ax[\s\S]*push\s+ax[\s\S]*mov\s+si,\s*\[bp-2\][\s\S]*call\s+0x0100/, f.asm);
});

test("F18d: deferredByteRegArgs cooperates with order=rtl + form=shared-call", () => {
  const sprDecl: V2ExternFuncDecl = {
    name: "draw_spr",
    asmTarget: "0x0254",
    convention: "near-callee",
    regArgs: ["ax", "bx", "dx"],
    params: ps(UINT16_TYPE, makePtrType(UINT16_TYPE), INT16_TYPE, INT16_TYPE, UINT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t flag, int16_t tx, int16_t ty) {
       if (flag != 0) (/* @casm form=shared-call order=rtl */ draw_spr((uint16_t)g_spr_a, /* @casm form=lea */ &g_surf, tx, ty, g_seg));
       else (/* @casm form=shared-call order=rtl */ draw_spr((uint16_t)g_spr_b, /* @casm form=lea */ &g_surf, tx, ty, g_seg));
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_spr_a", address: 0x532e, type: UINT8_TYPE },
        { name: "g_spr_b", address: 0x52cc, type: UINT8_TYPE },
        { name: "g_surf", address: 0x2da8, type: UINT16_TYPE },
        { name: "g_seg", address: 0x0840, type: UINT16_TYPE },
      ],
      externs: [sprDecl],
    },
  );
  assert.match(f.asm, /mov\s+al,\s*\[21294\][\s\S]*\.shared_call_\d+:[\s\S]*sub(?:\.r)?\s+ah,\s*ah[\s\S]*lea\s+bx,\s*\[11688\][\s\S]*mov\s+dx,\s*\[bp\+6\][\s\S]*call\s+0x0254[\s\S]*mov\s+al,\s*\[21196\][\s\S]*jmp\s+short\s+\.shared_call_\d+/, f.asm);
});

test("F19: order=rtl nested-call post-chain absorbs var-typed argument with live SI save", () => {
  const readDecl: V2ExternFuncDecl = {
    name: "read_nibble",
    asmTarget: "0x0040",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: { kind: "int", intType: "signed-char" },
  };
  const tblDecl: V2ExternFuncDecl = {
    name: "get_tbl",
    asmTarget: "0x0080",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t dx, int16_t dy, int16_t owner) {
       /* @casm loc=stack */ int16_t target_owner = 0;
       /* @casm loc=ax */ int16_t r_ax = 0;
       /* @casm loc=si */ int16_t r_si = 0;
       r_ax = (/* @casm order=rtl */ get_tbl((r_si = (r_ax = (target_owner = (r_ax = (int16_t)read_nibble(dx, dy))) - 4)), owner));
       return r_ax + r_si + target_owner;
     }`,
    { defaultRegDir: "r", externs: [readDecl, tblDecl] },
  );
  assert.match(f.asm, /push\s+word\s+\[bp\+8\][\s\S]*push\s+word\s+\[bp\+6\][\s\S]*push\s+word\s+\[bp\+4\][\s\S]*call\s+0x0040[\s\S]*add\s+sp,\s*4[\s\S]*cbw[\s\S]*mov\s+\[bp-2\],\s*ax[\s\S]*sub\s+ax,\s*4[\s\S]*push\s+ax[\s\S]*mov(?:\.r)?\s+si,\s*ax[\s\S]*call\s+0x0080/, f.asm);
});

test("F20: deferredCalleeRegSetupStart allows address-of local (lea reg, [bp-N]) as reg arg", () => {
  const matchDecl: V2ExternFuncDecl = {
    name: "find_match",
    asmTarget: "0x0000",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, makePtrType(INT16_TYPE), INT16_TYPE, makePtrType(INT16_TYPE)),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t bx0, int16_t by0, int16_t sea) {
       /* @casm init=uninit */ int16_t cx;
       /* @casm init=uninit */ int16_t cy;
       /* @casm loc=ax */ int16_t sx = (bx0 << 2) + 1;
       /* @casm loc=dx */ int16_t sy = (by0 << 2) + 1;
       return (/* @casm order=rtl */ find_match(sx, sy, &cx, sea, &cy)) + cx + cy;
     }`,
    { defaultRegDir: "r", externs: [matchDecl] },
  );
  assert.match(f.asm, /lea\s+ax,\s*\[bp-4\][\s\S]*push\s+ax[\s\S]*push\s+word\s+\[bp\+8\][\s\S]*mov\s+ax,\s*\[bp\+4\][\s\S]*shl\s+ax,\s*2[\s\S]*(?:inc\s+ax|add\s+ax,\s*1)[\s\S]*mov\s+dx,\s*\[bp\+6\][\s\S]*shl\s+dx,\s*2[\s\S]*(?:inc\s+dx|add\s+dx,\s*1)[\s\S]*lea\s+bx,\s*\[bp-2\][\s\S]*call\s+0x0000/, f.asm);
});

test("F21b: deferredRegArgSetup preserves foldedAlu global memory operands before mul-wide", () => {
  const copyDecl: V2ExternFuncDecl = {
    name: "copy_block",
    asmTarget: "0x033a",
    convention: "near-callee",
    regArgs: ["ax", "dx", "bx"],
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t ty, int16_t x_out) {
       /* @casm loc=ax */ int16_t p = ty;
       p -= g_top;
       p += g_adj;
       p = (int16_t)((int32_t)p * (int32_t)g_th);
       copy_block(p, x_out, x_out, g_th);
     }`,
    {
      defaultRegDir: "r",
      globals: [
        { name: "g_top", address: 0x832e, type: INT16_TYPE },
        { name: "g_adj", address: 0x832c, type: INT16_TYPE },
        { name: "g_th", address: 0x8326, type: INT16_TYPE },
      ],
      externs: [copyDecl],
    },
  );
  assert.match(f.asm, /push\s+word\s+\[33574\][\s\S]*mov\s+ax,\s*\[bp\+4\][\s\S]*sub\s+ax,\s*\[33582\][\s\S]*add\s+ax,\s*\[33580\][\s\S]*imul\s+word\s+\[33574\][\s\S]*call\s+0x033a/, f.asm);
});

test("F21c: E1e slides mov si, cx before nested call in order=rtl via copy-equivalent source", () => {
  const u8Far = makePtrType(UINT8_TYPE, false, "far");
  const findDecl: V2ExternFuncDecl = {
    name: "find_str",
    asmTarget: "0x0022",
    convention: "near-caller",
    params: ps(UINT16_TYPE),
    returnType: u8Far,
  };
  const drawDecl: V2ExternFuncDecl = {
    name: "draw_hdr",
    asmTarget: "0x0100",
    convention: "near-caller",
    params: ps(u8Far, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t y0) {
       /* @casm loc=si */ int16_t saved = y0;
       /* @casm loc=ax */ int16_t oy = saved + 3;
       /* @casm loc=cx */ int16_t hy;
       (/* @casm order=rtl */ draw_hdr(find_str(g_id), 56, /* @casm form=imm16 */ ((saved = (hy = oy)) + 6)));
       return saved;
     }`,
    {
      defaultRegDir: "r",
      globals: [{ name: "g_id", address: 0x2e50, type: UINT16_TYPE }],
      externs: [findDecl, drawDecl],
    },
  );
  assert.match(f.asm, /mov(?:\.r)?\s+cx,\s*ax[\s\S]*add\s+ax,\s*6[\s\S]*push\s+ax[\s\S]*push\s+(?:byte\s+)?56[\s\S]*push\s+word\s+\[11856\][\s\S]*mov(?:\.r)?\s+si,\s*cx[\s\S]*call\s+0x0022/, f.asm);
});

test("F21a: byte-mul memory fold emits mov al, imm; mul byte [si+disp] inside order=rtl", () => {
  const appDecl: V2ExternFuncDecl = {
    name: "app",
    asmTarget: "0x0182",
    convention: "near-caller",
    params: ps(makePtrType(UINT8_TYPE), INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `void f(int16_t si_in) {
       uint8_t buf[8];
       /* @casm loc=si */ int16_t sp = si_in;
       (/* @casm order=rtl */ app(buf, (int16_t)((uint8_t)100 * *(uint8_t *)(sp + 0x3150)) >> 3));
     }`,
    { defaultRegDir: "r", externs: [appDecl] },
  );
  assert.match(f.asm, /mov\s+al,\s*100[\s\S]*mul\s+byte\s+\[si\+12624\][\s\S]*sar\s+ax,\s*3[\s\S]*push\s+ax/, f.asm);
});

test("F22: caller-cleanup jump to leave epilogue shares fallthrough predecessor's mov sp, bp", () => {
  const fnA: V2ExternFuncDecl = {
    name: "fn_a",
    asmTarget: "0x016e",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const fnB: V2ExternFuncDecl = {
    name: "fn_b",
    asmTarget: "0x07e4",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `/* @casm frame=bp ret=leave */
     void f(int16_t mode, int16_t x) {
       if (mode == 0) {
         (/* @casm form=shared-call order=rtl */ fn_a(x, 1));
       done:
         return;
       }
       if (mode == 1) {
         (/* @casm form=shared-call order=rtl */ fn_a(x, 2));
         goto done;
       }
       fn_b(x, 3);
       goto done;
     }`,
    { defaultRegDir: "r", externs: [fnA, fnB] },
  );
  assert.match(f.asm, /call\s+0x016e[\s\S]*\.label_done_\d+:[\s\S]*mov(?:\.r)?\s+sp,\s*bp[\s\S]*leave[\s\S]*ret[\s\S]*call\s+0x07e4[\s\S]*jmp\s+short\s+\.label_done_\d+/, f.asm);
});

test("F23f: form=shared-call shares post-call add sp, N cleanup across distinct callees", () => {
  const fnA: V2ExternFuncDecl = {
    name: "fn_a",
    asmTarget: "0x0110",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const fnB: V2ExternFuncDecl = {
    name: "fn_b",
    asmTarget: "0x0220",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: VOID_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t mode, int16_t x) {
       /* @casm loc=stack */ int16_t tmp = x;
       if (mode != 0) goto arm_b;
       (/* @casm form=shared-call order=rtl */ fn_a(tmp, 1, 2));
       goto done;
     arm_b:
       (/* @casm form=shared-call order=rtl */ fn_b(tmp, 3, 4));
     done:
       fn_a(tmp, 5, 6);
       return tmp + 1;
     }`,
    { defaultRegDir: "r", externs: [fnA, fnB] },
  );
  assert.match(f.asm, /call\s+0x0110[\s\S]*jmp\s+short\s+\.shared_cleanup_\d+[\s\S]*call\s+0x0220[\s\S]*\.shared_cleanup_\d+:[\s\S]*add\s+sp,\s*6/, f.asm);
});

test("F23g: order=rtl does not double-slice a preceding order=rtl call into an outer call", () => {
  const findColony: V2ExternFuncDecl = {
    name: "find_colony",
    asmTarget: "0x0722",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const scoreTile: V2ExternFuncDecl = {
    name: "score_tile",
    asmTarget: "0x0800",
    convention: "near-caller",
    params: ps(INT16_TYPE, INT16_TYPE, INT16_TYPE),
    returnType: INT16_TYPE,
  };
  const f = compileV2(
    `int16_t f(int16_t tx, int16_t ty) {
       /* @casm loc=stack */ int16_t saved = 0;
       /* @casm loc=bx */ int16_t off = /* @casm form=imul */ ty * 28;
       /* @casm loc=ax */ int16_t v = (/* @casm order=rtl */ find_colony(g_ux[off], g_uy[off]));
       saved = v;
       v = (/* @casm order=rtl */ score_tile(tx, ty, v));
       return v + saved;
     }`,
    {
      defaultRegDir: "r",
      arrays: [
        { name: "g_ux", address: 0x3144, elemType: UINT8_TYPE, elemStride: 1 },
        { name: "g_uy", address: 0x3145, elemType: UINT8_TYPE, elemStride: 1 },
      ],
      externs: [findColony, scoreTile],
    },
  );
  const uxLoads = f.asm.match(/\[bx\+12612\]/g) ?? [];
  const uyLoads = f.asm.match(/\[bx\+12613\]/g) ?? [];
  assert.equal(uxLoads.length, 1, f.asm);
  assert.equal(uyLoads.length, 1, f.asm);
});

console.log(`test_v2_codegen_calls: ${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);
