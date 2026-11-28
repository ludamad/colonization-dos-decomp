# casm

Compiler for 16-bit x86 with raw assembly, structured macros, and inline C.
Compiles `.casm` → `.bin` using an integrated two-pass assembler, allowing
gradual migration toward recovered C with byte-exact lowering.

```
.asm ──→ --discover ──→ .casm ──→ compile ──→ .bin
(raw)    (auto-rewrite)  (macros)  (assemble)
```

## Usage

```bash
node --experimental-strip-types casm.ts <files...> [options]
```

| Flag | Description |
|------|-------------|
| `-o <file>` | Output binary (default: input with `.bin`) |
| `--asm <file>` | Dump intermediate asm (debugging) |
| `--discover` | Rewrite mode: raw asm → XML macros |
| `--no-artifacts` | Skip meta/ output |
| `--no-assemble` | Emit metadata and assembly without building a binary |
| `--unique-inputs` | With `--no-assemble`, visit each source once (including recursive includes). Useful when indexing the root and additional annotations together. Cannot be used for binary or emulator code generation. |
| `--source-overlay <file>` | Substitute hash-checked source text while parsing; do not edit source files. |
| `--source-inputs <file>` | Write the canonical path and original SHA-256 of each parsed source file. |
| `--load-base <hex>` | Image base address (default: 0x9F00) |

## Read-only candidate builds

A version-1 JSON overlay describes replacement text for existing files:

```json
{
  "version": 1,
  "entries": [{
    "path": "/absolute/path/to/example.casm",
    "sha256": "<64 lowercase hexadecimal digits for the original file>",
    "replacement": "nop\n"
  }]
}
```

The compiler checks the SHA-256 against the raw on-disk bytes before parsing
the replacement. Recursive includes resolve relative to the original source
path, and duplicate canonical paths, stale digests, and unused entries fail.
The optional input manifest records original bytes, not replacement text.
Both mechanisms operate on source reads only; explicitly select a private
output path and artifact directory when running concurrent builds.

From the repository root, the read-only verifier runs both builds in private
temporary directories and compares their load images:

```bash
python3 tools/casm_verify_candidate.py example.casm --manifest overlay.json
```

For full MZ verification also supply `--reference-exe reference.exe`. The
verifier checks the supplied reference image, complete executable bytes and
authoritative relocation table. Without that argument it verifies typed
relocation metadata only and makes no claim about the complete relocation
table. This is a byte-equivalence gate, not a functional test.

## Migration workflow

1. **Start with `.asm`** — raw disassembly is valid casm input (all lines pass through)
2. **Wrap functions** in `<func>` with `<name>`, `<addr>`, `<params>`, `<locals>`
3. **Run `--discover`** to auto-upgrade call sequences and loops to XML macros
4. **Hand-edit** remaining patterns: `<arr-read>`, `<zeroext>`, `<call-named>`, etc.
5. **Recover C** in `<c>` blocks where the behavior and lowering are known. Keep
   surrounding assembly and macros during the migration.

## Grammar

Two XML forms only — no attributes, no self-closing:

```xml
<block-tag>                    ; structural — children on following lines
  <key>value</key>             ; inline leaf — named parameter
  raw asm instruction          ; passthrough
</block-tag>
```

## Inline C

A `<c>` block inside a `<func>` contains ordinary C statements and comments.
The compiler parses the C and derives instructions. `@casm` comments select
Borland encoding and storage choices for the next statement. A native C
compiler ignores the comments. For example, the recovered colony tier rule:

```casm
<c>
  // @casm reg=ax push=byte
  int16_t tier = count_colony_flag_chain(10);
  // @casm cmp=word
  if (tier > 2) {
    tier = 2;
  }
  // @casm add=inc ret=far
  return tier + 2;
</c>
```

The surrounding `<func>`, `<params>`, `<locals>` and symbol declarations
supply DOS storage and calling context. Raw CASM or other tags may precede
or follow the fragment. Unsupported syntax or unused encoding hints fail
compilation. Details, supported forms, and a second example are in
[Inline C in CASM](../../docs/casm_inline_c.md).

## Tags

| Tag | Emits | Example |
|-----|-------|---------|
| `<func>` | SPAN, enter, push si, body, pop si, leave, retf, ENDSPAN | `<func><name>f</name><addr>0x1000</addr>...</func>` |
| `<c>` | Compile C statements with explicit target encoding hints | See inline C example above. |
| `<call>` | push args R→L, push cs, call, add sp, [mov dest,ax] | `<call><addr>0x8EA2</addr><args>a, b</args></call>` |
| `<call-named>` | Same as `<call>` but resolves name → addr from funcIndex | `<call-named><name>f</name><args>x</args></call-named>` |
| `<while>` | jmp short cond, nop, label, body, cond-label, cond | `<while><label>loop</label>...<cond>...</cond></while>` |
| `<do-while>` | label, body, cond-label, cond | `<do-while><label>loop</label>...<cond>...</cond></do-while>` |
| `<arr-read>` | imul bx, index, stride; mov dest, [bx+base] | `<arr-read><base>0x3150</base><index>i</index><stride>28</stride></arr-read>` |
| `<arr-write>` | imul bx, index, stride; mov [bx+base], src | `<arr-write><base>0x3150</base><index>i</index><stride>28</stride></arr-write>` |
| `<zeroext>` | sub.r Xh, Xh | `<zeroext><reg>ax</reg></zeroext>` |
| `<clear>` | sub.r X, X | `<clear><reg>ax</reg></clear>` |
| `<struct>` | (artifacts only) | `<struct><name>Colony</name><size>202</size>...</struct>` |

## Custom tags

Write a `.ts` file that calls `registerTag()`, then create an entry point that imports
casm's built-in tags plus your own. See [`examples/custom-tags/`](examples/custom-tags/)
for a working example:

```bash
cd examples/custom-tags && bash run.sh
```

## Testing

```bash
bash tests/run.sh     # or: make casm-test
```

Test fixtures cover function and call lowering, structured control flow, array
access, artifact generation, include deduplication, inline C and binary
roundtrips. From the repository root, `make roundtrip-image` independently
checks the full load image against the tracked reference. `make functional-test`
checks recovered behavior on isolated game states.
