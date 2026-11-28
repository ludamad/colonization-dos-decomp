// Sprint 9: exercise the public CASM bridges, including actual <reg-args>
// and <call-convention> metadata, rather than only handcrafted compiler IR.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const cli = fileURLToPath(new URL("../casm.ts", import.meta.url));
const directory = mkdtempSync(join(tmpdir(), "casm-sprint9-"));
const stub = `<func-stub>
  <name>worker</name>
  <addr>0x1000:0x0100</addr>
  <params>uint16_t a, uint16_t d, uint16_t x, uint16_t y</params>
  <reg-args>ax,dx</reg-args>
  <call-convention>far-callee</call-convention>
  <return-type>uint16_t</return-type>
</func-stub>`;

function compile(body: string, fragment: boolean, declaration = stub,
    params = "uint16_t x, uint16_t y", returnType = "uint16_t") {
  const source = join(directory, "fixture.casm");
  const bin = join(directory, "fixture.bin");
  const asm = join(directory, "fixture.asm");
  const artifacts = join(directory, "artifacts");
  writeFileSync(source, `${declaration}
<func>
  <name>fixture</name>
  <addr>0x0000</addr>
  <seg>0</seg>
  <params>${params}</params>
  <return-type>${returnType}</return-type>
  ${fragment ? "nop" : ""}
  <c>
    ${fragment ? "" : "/* @casm-backend v2 */"}
    ${body}
  </c>
</func>`);
  execFileSync(process.execPath, ["--experimental-strip-types", cli, source,
    "--asm", asm, "--artifacts", artifacts, "-o", bin, "--quiet"], { stdio: "pipe" });
  const index = JSON.parse(readFileSync(join(artifacts, "index.json"), "utf8"));
  const entries = index["casm-c-fragment"];
  assert.equal(entries.length, 1);
  assert.equal(entries[0].backend, fragment ? "v2-fragment" : "v2");
  return { bytes: readFileSync(bin), asm: readFileSync(asm, "utf8") };
}

try {
  for (const fragment of [false, true]) {
    const result = compile("return /* @casm form=sub-zero */ worker(0, 0, x, y);", fragment);
    // The reset idiom is 2B C0 / 99, not two independently materialized zeros.
    assert(result.bytes.includes(Buffer.from([0x2b, 0xc0, 0x99])), result.asm);
    assert(result.bytes.includes(Buffer.from([0x9a, 0x00, 0x01, 0x00, 0x10])), result.asm);
    assert.doesNotMatch(result.asm, /add(?:\.r)? sp,/i);
    const pushes = [...result.asm.matchAll(/push word \[bp\+(\d+)\]/g)].map(m => Number(m[1]));
    assert.deepEqual(pushes, [8, 6]);
    console.log(`  PASS ${fragment ? "fragment" : "whole-body"} CASM mixed callee-cleaned register ABI`);
  }
  for (const fragment of [false, true]) {
    const mixed = stub.replace("uint16_t x, uint16_t y", "uint16_t b, uint8_t color, uint16_t width, uint16_t height")
      .replace("<reg-args>ax,dx", "<reg-args>ax,dx,bx");
    const result = compile("return /* @casm form=sub-zero */ worker(0, 0, x, color, width, height);", fragment,
      mixed, "uint16_t x, uint8_t color, uint16_t width, uint16_t height");
    // Descriptor words pushed first (rightmost argument first), then the
    // typed byte in CL/CX, then register setup and a callee-cleaned FAR call.
    assert.match(result.asm, /push word \[bp\+12\]\s+push word \[bp\+10\]\s+mov cl, \[bp\+8\]\s+push cx/);
    assert(result.bytes.includes(Buffer.from([0x2b, 0xc0, 0x99])), result.asm);
    assert.doesNotMatch(result.asm, /add(?:\.r)? sp,/i);
    console.log(`  PASS ${fragment ? "fragment" : "whole-body"} CASM descriptor-before-byte mixed arguments`);
  }
  for (const fragment of [false, true]) {
    const result = compile("dos_set_direction_flag(); dos_clear_direction_flag(); return x;", fragment, "");
    assert(result.bytes.includes(Buffer.from([0xfd, 0xfc])), result.asm);
    assert.throws(() => compile("dos_set_direction_flag(); return x;", fragment, ""));
    console.log(`  PASS ${fragment ? "fragment" : "whole-body"} CASM explicit direction establishment and rejection`);
  }
  for (const fragment of [false, true]) {
    const cdecl = stub.replace("far-callee", "far-caller");
    const result = compile("/* @casm form=reset-sp */ worker(x, y, x, y); return;", fragment,
      cdecl, "uint16_t x, uint16_t y", "void");
    assert(result.bytes.subarray(-2).equals(Buffer.from([0xc9, 0xcb])), result.asm);
    assert.doesNotMatch(result.asm, /(?:add(?:\.r)? sp,|mov(?:\.r)? sp, bp)/i);
    console.log(`  PASS ${fragment ? "fragment" : "whole-body"} CASM deferred terminal cdecl cleanup`);
  }
} finally {
  rmSync(directory, { recursive: true, force: true });
}
console.log("Sprint 9 CASM bridge: 8 verified integration cases");
