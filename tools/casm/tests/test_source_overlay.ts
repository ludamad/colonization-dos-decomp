import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { mkdtempSync, mkdirSync, readFileSync, realpathSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";
import { createSourceReader } from "../lib/source-overlay.ts";

const dir = mkdtempSync(join(tmpdir(), "casm-overlay-"));
const compiler = fileURLToPath(new URL("../casm.ts", import.meta.url));
const root = join(dir, "root.casm");
const sub = join(dir, "sub dir");
const nested = join(sub, "bytes.casm");
const alias = join(dir, "alias.casm");
const unused = join(dir, "unused.casm");
const manifest = join(dir, "overlay.json");
const output = join(dir, "output.bin");
const inputs = join(dir, "inputs.json");
const hash = (path: string) => createHash("sha256").update(readFileSync(path)).digest("hex");
const entry = (path: string, replacement: string) => ({ path, sha256: hash(path), replacement });
function run(entries?: unknown, version = 1) {
  if (entries !== undefined) writeFileSync(manifest, JSON.stringify({ version, entries }));
  rmSync(output, { force: true });
  return spawnSync(process.execPath, ["--experimental-strip-types", compiler, root, "--quiet", "--no-artifacts", "-o", output, "--source-inputs", inputs,
    ...(entries === undefined ? [] : ["--source-overlay", manifest])], { encoding: "utf8" });
}
function success(entries: unknown, expected: string) {
  const result = run(entries);
  assert.equal(result.status, 0, result.stderr);
  assert.equal(readFileSync(output).toString("hex"), expected);
}
function reject(entries: unknown, regex: RegExp, version = 1) {
  const result = run(entries, version);
  assert.notEqual(result.status, 0);
  assert.match(result.stderr, regex);
}
try {
  mkdirSync(sub);
  const originalRoot = "<include>sub dir/bytes.casm</include>\r\n<include>sub dir/bytes.casm</include>\r\n";
  const originalNested = "db 0x90\r\n";
  writeFileSync(root, originalRoot);
  writeFileSync(nested, originalNested);
  writeFileSync(unused, "db 0x50\n");
  symlinkSync(nested, alias);
  const reader = createSourceReader();
  assert.equal(reader.read(nested), originalNested);
  writeFileSync(nested, "db 0xcc\n");
  assert.throws(() => reader.read(alias), /source changed during compilation/);
  writeFileSync(nested, originalNested);
  success(undefined, "9090");
  success([entry(nested, "nop\n")], "9090");
  const observed = JSON.parse(readFileSync(inputs, "utf8"));
  assert.equal(observed.version, 1);
  assert.deepEqual(observed.entries, [root, nested].map(path => ({path: realpathSync(path), sha256: hash(path)})).sort((a,b) => a.path < b.path ? -1 : 1));
  success([entry(nested, "db 0xcc\n")], "cccc");
  success([entry(alias, "db 0xcc\n")], "cccc");
  success([entry(root, "<include>sub dir/bytes.casm</include>\ndb 0x01\n"), entry(nested, "db 0x02\n")], "0201");
  reject([entry(nested, "nop\n"), entry(alias, "nop\n")], /duplicate source/);
  reject([{ ...entry(nested, "nop\n"), sha256: "0".repeat(64) }], /stale source/);
  reject([entry(unused, "nop\n")], /unused source/);
  reject([entry(root, "nop\n"), entry(nested, "nop\n")], /unused source/);
  reject([{ ...entry(nested, "nop\n"), path: "sub dir/bytes.casm" }], /absolute path/);
  reject([{ ...entry(nested, "nop\n"), replacement: 7 }], /replacement text/);
  reject([{ ...entry(nested, "nop\n"), sha256: "bad" }], /SHA-256/);
  reject([], /expected version 1/, 2);
  reject({}, /entries array/);
  reject([entry(nested, "</missing>\n")], /bytes\.casm:1: unexpected/);
  assert.equal(readFileSync(root, "utf8"), originalRoot);
  assert.equal(readFileSync(nested, "utf8"), originalNested);
  success(undefined, "9090");
  console.log("source overlay: root and nested replacements, duplicate aliases, stale/unused input rejection, unchanged original bytes");
} finally {
  rmSync(dir, { recursive: true, force: true });
}
