// Unit tests for CASM v2 hint schema, pass ownership, frontend parsing, and HIR diagnostics.

import assert from "node:assert/strict";
import { V2CompileError } from "../lib/v2/diagnostics.ts";
import { ALL_HINT_KEYS, HINT_SCHEMA, HintTable, parseHintPayload } from "../lib/v2/hints.ts";
import { parseV2Function } from "../lib/v2/frontend.ts";
import { buildHir } from "../lib/v2/hir.ts";

const SPAN = { file: "test.c", line: 1, column: 1, endLine: 1, endColumn: 10 };

function expectV2Error(fn: () => unknown, expectedPass: string, expectedCode: string): V2CompileError {
  try {
    fn();
  } catch (err) {
    assert(err instanceof V2CompileError, `expected V2CompileError, got ${String(err)}`);
    assert.equal(err.diagnostic.pass, expectedPass, `wrong pass for ${expectedCode}: ${err.message}`);
    assert.equal(err.diagnostic.code, expectedCode, `wrong code: ${err.message}`);
    return err;
  }
  assert.fail(`expected V2CompileError [${expectedPass}/${expectedCode}] but succeeded`);
}

// 1. Schema sanity: compact orthogonal vocabulary, every key has one owning pass.
assert(ALL_HINT_KEYS.length <= 16, `hint vocabulary should stay small, got ${ALL_HINT_KEYS.length}`);
for (const key of ALL_HINT_KEYS) {
  assert(HINT_SCHEMA[key].owner.length > 0);
  assert(HINT_SCHEMA[key].targets.length > 0);
  assert(HINT_SCHEMA[key].values.length > 0);
}

// 2. Hint parsing valid & negative checks
const parsed = parseHintPayload("loc=si form=xor-zero", SPAN);
assert.equal(parsed.length, 2);
assert.equal(parsed[0].key, "loc");
assert.equal(parsed[0].value, "si");

expectV2Error(() => parseHintPayload("   ", SPAN), "hints", "HINT_EMPTY");
expectV2Error(() => parseHintPayload("not_key_value", SPAN), "hints", "HINT_SYNTAX");
expectV2Error(() => parseHintPayload("bogus=1", SPAN), "hints", "HINT_UNKNOWN_KEY");
expectV2Error(() => parseHintPayload("loc=eax", SPAN), "hints", "HINT_INVALID_VALUE");
expectV2Error(() => parseHintPayload("loc=si loc=di", SPAN), "hints", "HINT_DUPLICATE");

// 3. HintTable attachment, ownership, and consumption checks
{
  const table = new HintTable();
  const h = parseHintPayload("loc=si", SPAN);
  // Misattached: loc cannot attach to stmt or control
  expectV2Error(() => table.attach("stmt", 1, h), "hints", "HINT_MISATTACHED");
  expectV2Error(() => table.attach("control", 1, h), "hints", "HINT_MISATTACHED");
  // Valid attachment on decl
  table.attach("decl", 7, h);
  // Duplicate key on same node
  expectV2Error(() => table.attach("decl", 7, parseHintPayload("loc=di", SPAN)), "hints", "HINT_DUPLICATE");
  // Wrong pass owner cannot read or consume
  expectV2Error(() => table.peek("select", 7, "loc"), "select", "HINT_WRONG_OWNER");
  expectV2Error(() => table.consume("hir", 7, "loc"), "hir", "HINT_WRONG_OWNER");
  // Unconsumed hint triggers assertAllConsumed
  expectV2Error(() => table.assertAllConsumed(), "hints", "HINT_UNCONSUMED");
  // Owning pass consumes cleanly
  assert.equal(table.consume("allocate", 7, "loc"), "si");
  table.assertAllConsumed();
}

// 4. Frontend parsing & node-scoped expression hints
{
  const unit = parseV2Function(`
    typedef unsigned short uint16_t;
    /* @casm frame=bp save=si ret=leave */
    uint16_t f(/* @casm loc=di */ uint16_t a, uint16_t b) {
      /* @casm loc=si form=xor-zero */
      uint16_t acc = 0;
      uint16_t x = (/* @casm order=rtl */ a + b);
      /* @casm loop=bottom-test branch=short */
      while (/* @casm form=test */ x != 0) {
        acc += x;
        /* @casm form=dec */
        x--;
      }
      return acc;
    }
  `, "scoped.c");
  assert.equal(unit.func.name, "f");
  // 3 on function + 1 on param + 2 on acc decl + 1 on expr + 2 on while + 1 on compare + 1 on x-- = 11 hints
  assert.equal(unit.hints.count(), 11);
  // Verify distinct node attachment
  const owners = new Set(unit.hints.all().map((h) => h.owner));
  assert(owners.has("allocate") && owners.has("lir") && owners.has("select"));
}

// 5. Frontend negative checks
expectV2Error(() => parseV2Function("float bad(float x) { return x; }"), "parse", "PARSE_UNSUPPORTED_TYPE");
expectV2Error(() => parseV2Function("uint16_t bad(uint16_t **p) { return 0; }"), "parse", "PARSE_UNSUPPORTED_TYPE");
expectV2Error(() => parseV2Function("uint16_t bad(uint16_t x) { return x + 4294967296; }"), "parse", "PARSE_WIDE_LITERAL");
expectV2Error(() => parseV2Function("uint16_t bad(uint16_t x) { /* @casm form=inc */ }"), "parse", "PARSE_UNATTACHED_HINT");

// 6. HIR semantic checks (C89 promotions, const-write, definite assignment, missing return, loop ctrl)
{
  // C89 promotion: uint8_t + uint8_t promotes to int (16-bit)
  const unit = parseV2Function(`
    uint16_t promo(uint8_t a, uint8_t b) {
      return a + b;
    }
  `);
  const hir = buildHir(unit.func);
  const bin = hir.blocks[0].insts.find((i) => i.kind === "binary");
  assert(bin && bin.kind === "binary");
  assert.deepEqual(bin.operandType, { kind: "int", intType: "int" });

  // C89 usual arithmetic conversion: int16_t < uint16_t -> unsigned-int
  const cmpUnit = parseV2Function(`
    uint16_t mixed_cmp(int16_t s, uint16_t u) {
      if (s < u) return 1;
      return 0;
    }
  `);
  const cmpHir = buildHir(cmpUnit.func);
  const term = cmpHir.blocks[0].term;
  assert(term.kind === "branch" && term.cond.kind === "cmp");
  assert.deepEqual(term.cond.operandType, { kind: "int", intType: "unsigned-int" });
}

// Negative HIR checks
expectV2Error(() => {
  const u = parseV2Function("void bad(const uint16_t *p) { *p = 1; }");
  buildHir(u.func);
}, "hir", "HIR_CONST_WRITE");

expectV2Error(() => {
  const u = parseV2Function("uint16_t bad(uint16_t c) { uint16_t x; if (c) { x = 1; } return x; }");
  buildHir(u.func);
}, "hir", "HIR_UNINITIALIZED_READ");

expectV2Error(() => {
  const u = parseV2Function("uint16_t bad(uint16_t c) { if (c) { return 1; } }");
  buildHir(u.func);
}, "hir", "HIR_MISSING_RETURN");

expectV2Error(() => {
  const u = parseV2Function("void bad(void) { break; }");
  buildHir(u.func);
}, "hir", "HIR_LOOP_CTRL");

expectV2Error(() => {
  const u = parseV2Function("uint16_t bad(void) { return missing_var; }");
  buildHir(u.func);
}, "hir", "HIR_UNDECLARED");

console.log("v2 hints & frontend/HIR: PASS (all schema, scoping, promotion, and 15 negative checks)");
