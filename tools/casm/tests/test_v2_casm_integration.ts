// Integration test for CASM v2 inside the real VICEROY.casm build pipeline.
//
// Verifies:
// 1. Real `casm.ts` invocation compiles every opted-in v2 routine in
//    `src/routines/*.casm` with `backend: "v2"` (zero silent fallback).
// 2. Output `VICEROY.bin` is exact 123,493 bytes matching the tracked SHA256.
// 3. Hinted and hint-stripped CASM v2 compilations of the lifted routine fixtures
//    share identical observable behavior when executed as raw x86-16 machine
//    code on `v2_x86_sim.ts` (Contract 2 + Contract 3).

import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

import { parse } from "../lib/parser.ts";
import { childVal, childOpt, type ASTNode } from "../lib/ast.ts";
import { compileV2 } from "../lib/v2/driver.ts";
import {
  INT8_TYPE,
  INT16_TYPE,
  UINT16_TYPE,
  UINT32_TYPE,
  makeStructType,
  type V2CompileOptions,
} from "../lib/v2/ir.ts";
import { runX86_16 } from "./v2_x86_sim.ts";

const __dirname = dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = resolve(__dirname, "../../..");
const CASM_CLI = join(REPO_ROOT, "tools/casm/casm.ts");
const VICEROY_CASM = join(REPO_ROOT, "src/VICEROY.casm");
const EXPECTED_SHA256 = "cf1ffb2204272407e48af452b0260aea55b3286cc6018e3bee572df348583adf";
const EXPECTED_SIZE = 123493;

// Preserve the Wave 3C migration baseline, but discover future migrations
// directly from the <c> bodies that opt in to the v2 backend.
const WAVE_3C_V2_FUNCS = [
  "clamp_value", "drain_AE7_queue", "get_byte_02CA", "get_byte_0584",
  "get_colony_treasury", "get_game_timer_count", "get_player_status",
  "get_vsync_timer_count", "init_colony_state_full", "init_production_cache",
  "normalize_unit_type", "run_census_and_plan", "set_byte_0383",
  "set_quad_2CCA", "set_word_0098", "set_word_009A", "set_word_92F6",
  "swap_word_ptrs", "validate_range",
];
const V2_MARKER = /^\s*\/\*\s*@casm-backend\s+v2\s*\*\//;
const routinesDir = join(REPO_ROOT, "src/routines");
const expectedV2Fragments: string[] = [];
const expectedWholeBodies: string[] = [];
const metadata = new Set(["name","addr","size","seg","params","locals","returns","note","see","no-prologue",
  "overlay","thunk","reg-args","save-regs","spill-args","reg-locals","raw-reg-locals","return-type","return-abi",
  "call-convention","far-offset-cache","frame-prologue","c-draft"]);
function enumerate(nodes: readonly ASTNode[]): void {
  for (const node of nodes) {
    if (node.kind !== "tag" || node.name === "c-draft") continue;
    if (node.name !== "func") { enumerate(node.children); continue; }
    const name = childVal(node.children,"name");
    const body = node.children.filter(n => n.kind === "tag" ? !metadata.has(n.name) :
      !!n.text.replace(/;.*/,"").trim());
    const complete = childOpt(node.children,"addr") !== "overlay" &&
      body.length === 1 && body[0].kind === "tag" && body[0].name === "c";
    const collect = (children: readonly ASTNode[]) => {
      for (const n of children) {
        if (n.kind !== "tag" || n.name === "c-draft") continue;
        if (n.name !== "c") { collect(n.children); continue; }
        const source = n.children.map(x=>x.kind==="line"?x.text:"").join("\n");
        const optedIn = V2_MARKER.test(source);
        if (optedIn) expectedV2Fragments.push(name);
        if (optedIn || complete) expectedWholeBodies.push(name);
      }
    };
    collect(node.children);
  }
}
for (const file of readdirSync(routinesDir).filter(f => f.endsWith(".casm")))
  enumerate(parse(readFileSync(join(routinesDir,file),"utf8"),file));
const expectedV2Names = new Set(expectedV2Fragments);
for (const name of WAVE_3C_V2_FUNCS)
  assert(expectedV2Names.has(name), `Wave 3C routine lost its v2 opt-in: ${name}`);

// 1. End-to-end VICEROY.casm build & artifact verification
const workDir = mkdtempSync(join(tmpdir(), "casm-v2-integration-"));
let backendCounts = { v2: 0, fragments: 0, legacy: 0 };
try {
  const outBin = join(workDir, "VICEROY.bin");
  const artDir = join(workDir, "artifacts");

  execFileSync(
    process.execPath,
    ["--experimental-strip-types", CASM_CLI, VICEROY_CASM, "-o", outBin, "--artifacts", artDir, "--quiet"],
    { cwd: REPO_ROOT, stdio: "pipe" },
  );

  const built = readFileSync(outBin);
  assert.equal(built.length, EXPECTED_SIZE, `expected ${EXPECTED_SIZE} bytes, got ${built.length}`);
  const sha = createHash("sha256").update(built).digest("hex");
  assert.equal(sha, EXPECTED_SHA256, `VICEROY.bin SHA256 mismatch: ${sha}`);

  const index = JSON.parse(readFileSync(join(artDir, "index.json"), "utf8")) as {
    "casm-c-fragment"?: Array<{ func?: string; backend?: string; compat?: string; sourceFile?: string; source?: string }>;
  };
  const fragments = index["casm-c-fragment"] ?? [];
  const legacyFrags = fragments.filter(f => f.backend !== "v2" && f.backend !== "v2-fragment");
  assert.deepEqual(legacyFrags.map(f => ({ func: f.func, backend: f.backend })), [], "live image must have zero legacy C fragments");
  const v2Frags = fragments.filter((f) => f.backend === "v2");
  backendCounts = { v2: v2Frags.length, fragments: fragments.filter(f => f.backend === "v2-fragment").length, legacy: legacyFrags.length };
  const optedInFrags = fragments.filter(f => V2_MARKER.test(f.source ?? ""));
  assert.deepEqual(optedInFrags.map(f => f.func).sort(), expectedV2Fragments.sort(),
    "every source opt-in must produce a C fragment");
  for (const frag of optedInFrags)
    assert.equal(frag.backend, "v2", `${frag.func}: opted-in fragment fell back from v2`);
  assert.deepEqual(v2Frags.map(f => f.func).sort(), expectedWholeBodies.sort(),
    "expected every complete or opted-in C body to compile with v2");
  for (const frag of v2Frags) {
    assert.equal(frag.compat, "byte-exact-lowering", `unexpected compat for ${frag.func}: ${frag.compat}`);
  }
} finally {
  rmSync(workDir, { recursive: true, force: true });
}

// The relocation artifact must identify the actual segment word in the
// assembled load image, independently of any generated function prologue.
{
  const dir = mkdtempSync(join(tmpdir(), "casm-v2-relocation-"));
  try {
    for (const { framed, linkSegment, offset } of [
      { framed: false, linkSegment: 0x1234, offset: 0x5678 },
      { framed: true, linkSegment: 0xffff, offset: 0x0000 },
    ]) {
      const input = join(dir, "relocated.casm");
      const output = join(dir, "relocated.bin");
      const artifacts = join(dir, "artifacts");
      writeFileSync(input, `<func>
  <name>address_fixture</name>
  <addr>0x0000</addr>
  ${framed ? "" : "<no-prologue>1</no-prologue>"}
  <return-type>uint32_t</return-type>
  <c>
    /* @casm-backend v2 */
    return dos_relocated_address(0x${linkSegment.toString(16)}, 0x${offset.toString(16)});
  </c>
</func>
`);
      execFileSync(process.execPath,
        ["--experimental-strip-types", CASM_CLI, input, "-o", output, "--artifacts", artifacts, "--quiet"],
        { cwd: dir, stdio: "pipe" });
      const bytes = readFileSync(output);
      const frag = JSON.parse(readFileSync(join(artifacts, "index.json"), "utf8"))["casm-c-fragment"][0];
      assert.equal(frag.backend, "v2");
      assert.equal(frag.compat, "byte-exact-lowering");
      const start = frag.imageOffset;
      assert.deepEqual(bytes.subarray(start, start + 6), Buffer.from([
        0xba, linkSegment & 0xff, linkSegment >>> 8, 0xb8, offset & 0xff, offset >>> 8,
      ]));
      assert.equal(frag.byteSize, framed ? 8 : 7);
      assert.deepEqual(frag.relocatedAddressReturns, [{
        fragmentOffset: 0, linkSegment, offset,
        order: "segment-first", byteLength: 6, segmentImmediateOffset: 1,
      }]);
      assert.equal(bytes.readUInt16LE(start + frag.relocatedAddressReturns[0].segmentImmediateOffset), linkSegment);
    }
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

// 2. Hinted vs hint-stripped semantic equivalence for pure lifted routines
function writeU16(mem: Uint8Array, addr: number, val: number): void {
  mem[addr & 0xffff] = val & 0xff;
  mem[(addr + 1) & 0xffff] = (val >>> 8) & 0xff;
}
function readU16(mem: Uint8Array, addr: number): number {
  return mem[addr & 0xffff] | (mem[(addr + 1) & 0xffff] << 8);
}
function writeU32(mem: Uint8Array, addr: number, val: number): void {
  writeU16(mem, addr, val & 0xffff);
  writeU16(mem, addr + 2, (val >>> 16) & 0xffff);
}
function toS16(v: number): number {
  const u = v & 0xffff;
  return u >= 0x8000 ? u - 0x10000 : u;
}

function checkHintEquiv(
  name: string,
  source: string,
  options: V2CompileOptions,
  returnKind: "void" | "i16" | "i32",
  cases: Array<{
    args: number[];
    setupMem?: (mem: Uint8Array) => void;
    check: (res: { ax: number; dx: number; mem: Uint8Array }) => void;
  }>,
): number {
  const hinted = compileV2(source, { ...options, defaultRegDir: "r", stripHints: false });
  const stripped = compileV2(source, { ...options, defaultRegDir: "r", stripHints: true });
  assert.equal(hinted.backend, "v2");
  assert.equal(stripped.backend, "v2");

  const convention = options.convention ?? "far-caller";
  for (const tc of cases) {
    const memInit = new Uint8Array(65536);
    tc.setupMem?.(memInit);
    const dsInit = new Map<number, number>();
    for (let i = 0; i < memInit.length; i++) {
      if (memInit[i] !== 0) dsInit.set(i, memInit[i]);
    }
    const resH = runX86_16({
      bytes: hinted.bytes,
      convention,
      stackArgs: tc.args,
      dsInit,
    });
    const resS = runX86_16({
      bytes: stripped.bytes,
      convention,
      stackArgs: tc.args,
      dsInit,
    });
    if (returnKind === "i16" || returnKind === "i32") {
      assert.equal(resH.ax, resS.ax, `${name}: hinted vs stripped AX mismatch for args=${tc.args}`);
    }
    if (returnKind === "i32") {
      assert.equal(resH.dx, resS.dx, `${name}: hinted vs stripped DX mismatch for args=${tc.args}`);
    }
    assert.deepEqual(resH.ds, resS.ds, `${name}: hinted vs stripped DS memory mismatch for args=${tc.args}`);
    tc.check({ ax: resH.ax, dx: resH.dx, mem: resH.ds });
  }
  return cases.length;
}

let vectors = 0;

// validate_range
vectors += checkHintEquiv(
  "validate_range",
  `/* @casm ret=leave */
int16_t validate_range(int16_t value, int16_t limit) {
  /* @casm loc=dx */
  int16_t result = value;
  /* @casm form=or */
  if (result < 0) {
    result = limit;
    /* @casm form=dec */
    --result;
  }
  if (limit <= result) {
    /* @casm form=sub-zero */
    result = 0;
  }
  return result;
}`,
  { convention: "far-caller" },
  "i16",
  [
    { args: [0, 10], check: ({ ax }) => assert.equal(toS16(ax), 0) },
    { args: [5, 10], check: ({ ax }) => assert.equal(toS16(ax), 5) },
    { args: [-1, 10], check: ({ ax }) => assert.equal(toS16(ax), 9) },
    { args: [-300, 4], check: ({ ax }) => assert.equal(toS16(ax), 3) },
    { args: [10, 10], check: ({ ax }) => assert.equal(toS16(ax), 0) },
    { args: [42, 10], check: ({ ax }) => assert.equal(toS16(ax), 0) },
  ],
);

// get_colony_treasury (32-bit dx:ax return + 316-byte struct array)
vectors += checkHintEquiv(
  "get_colony_treasury",
  `/* @casm ret=leave */
uint32_t get_colony_treasury(int16_t colony_index) {
  return Nation[colony_index].gold;
}`,
  {
    convention: "far-caller",
    structs: [{ name: "Nation", size: 316, fields: [{ name: "gold", offset: 0x2a, type: UINT32_TYPE }] }],
    arrays: [{ name: "Nation", address: 0x8808, elemType: makeStructType("Nation"), elemStride: 316 }],
  },
  "i32",
  [
    {
      args: [0],
      setupMem: (m) => writeU32(m, 0x8808 + 0x2a, 123456),
      check: ({ ax, dx }) => assert.equal((((dx & 0xffff) << 16) | (ax & 0xffff)) >>> 0, 123456),
    },
    {
      args: [3],
      setupMem: (m) => writeU32(m, 0x8808 + 3 * 316 + 0x2a, 999999),
      check: ({ ax, dx }) => assert.equal((((dx & 0xffff) << 16) | (ax & 0xffff)) >>> 0, 999999),
    },
  ],
);

// swap_word_ptrs
vectors += checkHintEquiv(
  "swap_word_ptrs",
  `/* @casm ret=leave save=di */
void swap_word_ptrs(int16_t *first, int16_t *second) {
  /* @casm loc=di */
  int16_t *left = first;
  /* @casm loc=dx */
  int16_t temp = *left;
  /* @casm loc=bx */
  int16_t *right = second;
  *left = *right;
  *right = temp;
}`,
  { convention: "far-caller" },
  "void",
  [
    {
      args: [0x2000, 0x2004],
      setupMem: (m) => {
        writeU16(m, 0x2000, 0x1234);
        writeU16(m, 0x2004, 0xabcd);
      },
      check: ({ mem }) => {
        assert.equal(readU16(mem, 0x2000), 0xabcd);
        assert.equal(readU16(mem, 0x2004), 0x1234);
      },
    },
  ],
);

// get_byte_02CA
vectors += checkHintEquiv(
  "get_byte_02CA",
  `/* @casm ret=leave */
int16_t get_byte_02CA(int16_t index) {
  return signed_lookup_02ca[index];
}`,
  {
    convention: "far-caller",
    arrays: [{ name: "signed_lookup_02ca", address: 0x02ca, elemType: INT8_TYPE, elemStride: 1 }],
  },
  "i16",
  [
    {
      args: [0],
      setupMem: (m) => { m[0x02ca] = 0xff; },
      check: ({ ax }) => assert.equal(toS16(ax), -1),
    },
    {
      args: [5],
      setupMem: (m) => { m[0x02ca + 5] = 0x7f; },
      check: ({ ax }) => assert.equal(toS16(ax), 127),
    },
    {
      args: [9],
      setupMem: (m) => { m[0x02ca + 9] = 0x80; },
      check: ({ ax }) => assert.equal(toS16(ax), -128),
    },
  ],
);

// set_word_0098 and set_word_009A
vectors += checkHintEquiv(
  "set_word_0098",
  `/* @casm ret=leave */
void set_word_0098(int16_t value) {
  word_0098 = value;
}`,
  {
    convention: "far-caller",
    globals: [{ name: "word_0098", address: 0x0098, type: INT16_TYPE }],
  },
  "void",
  [
    {
      args: [0x1357],
      check: ({ mem }) => assert.equal(readU16(mem, 0x0098), 0x1357),
    },
  ],
);

vectors += checkHintEquiv(
  "set_word_009A",
  `/* @casm ret=leave */
void set_word_009A(int16_t value) {
  word_009A = value;
}`,
  {
    convention: "far-caller",
    globals: [{ name: "word_009A", address: 0x009a, type: INT16_TYPE }],
  },
  "void",
  [
    {
      args: [0x2468],
      check: ({ mem }) => assert.equal(readU16(mem, 0x009a), 0x2468),
    },
  ],
);

// get_game_timer_count & get_vsync_timer_count (frameless 32-bit dx:ax)
vectors += checkHintEquiv(
  "get_game_timer_count",
  `/* @casm frame=none */
uint32_t get_game_timer_count(void) {
  /* @casm loc=ax */
  int16_t low_word = timer_tick_lo;
  /* @casm loc=dx */
  int16_t high_word = timer_tick_hi;
  return ((uint32_t)(uint16_t)high_word << 16) | (uint16_t)low_word;
}`,
  {
    convention: "far-caller",
    globals: [
      { name: "timer_tick_lo", address: 0x92e8, type: UINT16_TYPE },
      { name: "timer_tick_hi", address: 0x92ea, type: UINT16_TYPE },
    ],
  },
  "i32",
  [
    {
      args: [],
      setupMem: (m) => writeU32(m, 0x92e8, 0x12345678),
      check: ({ ax, dx }) => assert.equal((((dx & 0xffff) << 16) | (ax & 0xffff)) >>> 0, 0x12345678),
    },
  ],
);

vectors += checkHintEquiv(
  "get_vsync_timer_count",
  `/* @casm frame=none */
uint32_t get_vsync_timer_count(void) {
  /* @casm loc=ax */
  int16_t low_word = raw_timer_tick_lo;
  /* @casm loc=dx */
  int16_t high_word = raw_timer_tick_hi;
  return ((uint32_t)(uint16_t)high_word << 16) | (uint16_t)low_word;
}`,
  {
    convention: "far-caller",
    globals: [
      { name: "raw_timer_tick_lo", address: 0x8338, type: UINT16_TYPE },
      { name: "raw_timer_tick_hi", address: 0x833a, type: UINT16_TYPE },
    ],
  },
  "i32",
  [
    {
      args: [],
      setupMem: (m) => writeU32(m, 0x8338, 0xdeadbeef),
      check: ({ ax, dx }) => assert.equal((((dx & 0xffff) << 16) | (ax & 0xffff)) >>> 0, 0xdeadbeef),
    },
  ],
);

console.log(
  `v2 CASM integration: PASS (VICEROY.bin exact ${EXPECTED_SIZE}B SHA256, ${backendCounts.v2} v2 routines, ${backendCounts.fragments} v2 fragments, ${backendCounts.legacy} legacy, ${vectors} hinted-vs-stripped x86-16 equivalence vectors)`,
);
