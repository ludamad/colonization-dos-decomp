// Exercise the live v2 relocation artifact and its exact immediate words.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const cli = fileURLToPath(new URL("../casm.ts", import.meta.url));
const repo = fileURLToPath(new URL("../../../", import.meta.url));
const dir = mkdtempSync(join(tmpdir(), "casm-relocated-v2-"));
const fixtures = [[0, 0], [0x1234, 0x56], [0xabcd, 0x8000], [0xffff, 0xffff]];
let checks = 0;
try {
  for (const [segment, offset] of fixtures) for (const framed of [false, true]) {
    const source = join(dir, "fixture.casm"), output = join(dir, "fixture.bin"), artifacts = join(dir, "artifacts");
    writeFileSync(source, `<func>
  <name>address_fixture</name>
  <addr>0x0000</addr>
  ${framed ? "" : "<no-prologue>1</no-prologue>"}
  <return-type>uint32_t</return-type>
  <c>
    return dos_relocated_address(0x${segment.toString(16)}, 0x${offset.toString(16)});
  </c>
</func>\n`);
    execFileSync(process.execPath, ["--experimental-strip-types", cli, source, "-o", output, "--artifacts", artifacts, "--quiet"], { cwd: dir, stdio: "pipe" });
    const bytes = readFileSync(output);
    const fragment = JSON.parse(readFileSync(join(artifacts, "index.json"), "utf8"))["casm-c-fragment"][0];
    assert.equal(fragment.backend, "v2");
    assert.deepEqual(fragment.relocatedAddressReturns, [{fragmentOffset: 0, linkSegment: segment, offset, order: "segment-first", byteLength: 6, segmentImmediateOffset: 1}]);
    const start = fragment.imageOffset;
    assert.deepEqual(bytes.subarray(start, start + 6), Buffer.from([0xba, segment & 255, segment >>> 8, 0xb8, offset & 255, offset >>> 8]));
    // Check the actual artifact against the independent MZ verification
    // implementation, including the legacy verifier's corruption cases.
    execFileSync("python3", ["-c", `
import json, sys
from pathlib import Path
from tools.verify_c_relocations import verify_returns
image = Path(sys.argv[1]).read_bytes()
metadata = json.loads(Path(sys.argv[2]).read_text())
start = int(sys.argv[3]); site = start + 1
assert verify_returns(image, metadata, [site]) == 1
for invalid in ([], [site, site], [site, start], [site, start + 4], [site, len(image) - 1], [-1, site]):
    try: verify_returns(image, metadata, invalid)
    except ValueError: pass
    else: raise AssertionError(f"accepted invalid relocation set {invalid}")
corrupt = bytearray(image); corrupt[start] ^= 1
try: verify_returns(bytes(corrupt), metadata, [site])
except ValueError: pass
else: raise AssertionError("accepted corrupt MOV bytes")
`, output, join(artifacts, "index.json"), String(start)], { cwd: repo, stdio: "pipe" });
    for (const base of [0, 1, 0x101, 0x7fff, 0xffff]) {
      const loaded = Buffer.from(bytes);
      loaded.writeUInt16LE((segment + base) & 0xffff, start + fragment.relocatedAddressReturns[0].segmentImmediateOffset);
      assert.equal(loaded.readUInt16LE(start + 1), (segment + base) & 0xffff);
      assert.equal(loaded.readUInt16LE(start + 4), offset);
      ++checks;
    }
  }
} finally { rmSync(dir, { recursive: true, force: true }); }
console.log(`v2 relocated returns: ${fixtures.length * 2} live artifacts and ${checks} synthetic loader cases and 56 invalid fixup/byte cases passed`);
