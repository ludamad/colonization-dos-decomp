// Synthetic, independent checks of the target C integer semantics.
import assert from "node:assert/strict";
import {
  convertInteger, fixedWidthType, integerInfo, integerPromotion,
  integerRepresentable, parseIntegerLiteral, usualArithmeticOperands,
  usualArithmeticType, type CIntegerType,
} from "../lib/c-types.ts";

const types: readonly CIntegerType[] = [
  "signed-char", "unsigned-char", "short", "unsigned-short",
  "int", "unsigned-int", "long", "unsigned-long",
];

const ranges: readonly (readonly [bigint, bigint])[] = [
  [-128n, 127n], [0n, 255n], [-32768n, 32767n], [0n, 65535n],
  [-32768n, 32767n], [0n, 65535n], [-2147483648n, 2147483647n], [0n, 4294967295n],
];
const widths = [8, 8, 16, 16, 16, 16, 32, 32];
const promotion: readonly CIntegerType[] = [
  "int", "int", "int", "unsigned-int", "int", "unsigned-int", "long", "unsigned-long",
];
for (let i = 0; i < types.length; i++) {
  const type = types[i], [min, max] = ranges[i], model = integerInfo(type);
  assert.equal(model.bits, widths[i]);
  assert.equal(model.signed, i % 2 === 0);
  assert.equal(model.rank, Math.floor(i / 2) + 1);
  assert.equal(model.min, min);
  assert.equal(model.max, max);
  assert.equal(integerPromotion(type), promotion[i]);
  for (const n of [min, max, 0n]) {
    assert(integerRepresentable(n, type));
    assert.equal(convertInteger(n, type), n);
  }
  assert(!integerRepresentable(min - 1n, type));
  assert(!integerRepresentable(max + 1n, type));
  assert.equal(convertInteger(max + 1n, type), min);
  assert.equal(convertInteger(min - 1n, type), max);
}

// Independent expected full usual-arithmetic-type matrix, with every
// unpromoted pair retained even when its operand types share a width.
const I = "int", U = "unsigned-int", L = "long", UL = "unsigned-long";
const resultTypes: readonly (readonly CIntegerType[])[] = [
  [I, I, I, U, I, U, L, UL],
  [I, I, I, U, I, U, L, UL],
  [I, I, I, U, I, U, L, UL],
  [U, U, U, U, U, U, L, UL],
  [I, I, I, U, I, U, L, UL],
  [U, U, U, U, U, U, L, UL],
  [L, L, L, L, L, L, L, UL],
  [UL, UL, UL, UL, UL, UL, UL, UL],
];

let pairChecks = 0;
for (let a = 0; a < types.length; a++) {
  for (let b = 0; b < types.length; b++) {
    const expected = resultTypes[a][b];
    assert.equal(usualArithmeticType(types[a], types[b]), expected);
    assert.equal(usualArithmeticType(types[b], types[a]), expected);
    const boundaryValues = (i: number) => [...new Set([ranges[i][0], ranges[i][1], 0n, 1n,
      ...(ranges[i][0] < 0n ? [-1n] : [])])];
    for (const x of boundaryValues(a)) {
      for (const y of boundaryValues(b)) {
        // Independent value oracle for usual conversions: a negative
        // operand keeps its value if the common type is signed, otherwise
        // add the positive modulus. No input is wider than the common type.
        const expectedValue = (v: bigint) => v < 0n && expected === U ? v + 65536n :
          v < 0n && expected === UL ? v + 4294967296n : v;
        assert.deepEqual(usualArithmeticOperands({type: types[a], value: x}, {type: types[b], value: y}),
          {type: expected, left: expectedValue(x), right: expectedValue(y)});
        pairChecks++;
      }
    }
  }
}

// Every two-byte operand combination must preserve its mathematical value
// after promotion to int. A byte interpreted as signed is not equivalent
// to a uint8_t of the same bits. Exercise both operand orders, each sign.
let byteChecks = 0;
for (const a of ["signed-char", "unsigned-char"] as const) {
  for (const b of ["signed-char", "unsigned-char"] as const) {
    for (let x = 0; x < 256; x++) {
      const xv = BigInt(a === "signed-char" && x >= 128 ? x - 256 : x);
      assert.equal(convertInteger(x, a), xv);
      for (let y = 0; y < 256; y++) {
        const yv = BigInt(b === "signed-char" && y >= 128 ? y - 256 : y);
        const converted = usualArithmeticOperands({type: a, value: xv}, {type: b, value: yv});
        assert.equal(converted.type, "int");
        assert.equal(converted.left, xv);
        assert.equal(converted.right, yv);
        byteChecks++;
      }
    }
  }
}

// C89 nondecimal constants may become unsigned int before long, unlike
// unsuffixed decimal constants. Check aliases, radix, suffix order/case,
// transitions between each target rank, and both unsigned-long fallbacks.
const literals: readonly (readonly [string, CIntegerType, bigint, 8 | 10 | 16, "" | "u" | "l" | "ul"])[] = [
  ["0", I, 0n, 8, ""], ["1", I, 1n, 10, ""], ["32767", I, 32767n, 10, ""],
  ["32768", L, 32768n, 10, ""], ["65535", L, 65535n, 10, ""],
  ["2147483647", L, 2147483647n, 10, ""], ["2147483648", UL, 2147483648n, 10, ""],
  ["4294967295", UL, 4294967295n, 10, ""],
  ["0x7fff", I, 32767n, 16, ""], ["0X8000", U, 32768n, 16, ""],
  ["0xFFFF", U, 65535n, 16, ""], ["0x10000", L, 65536n, 16, ""],
  ["0x7fffffff", L, 2147483647n, 16, ""], ["0x80000000", UL, 2147483648n, 16, ""],
  ["0xffffffff", UL, 4294967295n, 16, ""],
  ["077777", I, 32767n, 8, ""], ["0100000", U, 32768n, 8, ""],
  ["0177777", U, 65535n, 8, ""], ["0200000", L, 65536n, 8, ""],
  ["037777777777", UL, 4294967295n, 8, ""],
  ["0u", U, 0n, 8, "u"], ["32768u", U, 32768n, 10, "u"],
  ["65535U", U, 65535n, 10, "u"], ["65536u", UL, 65536n, 10, "u"],
  ["0x1l", L, 1n, 16, "l"], ["1L", L, 1n, 10, "l"],
  ["2147483648L", UL, 2147483648n, 10, "l"],
  ["1Lu", UL, 1n, 10, "ul"], ["0XffffUl", UL, 65535n, 16, "ul"],
  ["4294967295UL", UL, 4294967295n, 10, "ul"],
];
for (const [spelling, type, value, base, suffix] of literals)
  assert.deepEqual(parseIntegerLiteral(spelling), {type, value, base, suffix});

for (const spelling of ["", "-1", "+1", "0x", "08", "09L", "0b101", "1.0", "1e2", "1_000", " 1", "1 ", "1\n", "1L\n",
  "1UU", "1LL", "1ULU", "1lLu", "1ULl", "4294967296", "4294967296U", "0x100000000", "040000000000"])
  assert.throws(() => parseIntegerLiteral(spelling), /invalid target integer literal|outside 32-bit range/);

assert.equal(fixedWidthType("int8"), "signed-char");
assert.equal(fixedWidthType("uint8"), "unsigned-char");
assert.equal(fixedWidthType("int16"), I);
assert.equal(fixedWidthType("uint16"), U);
assert.equal(fixedWidthType("int32"), L);
assert.equal(fixedWidthType("uint32"), UL);
assert.throws(() => fixedWidthType("int64" as "int8"));
assert.throws(() => integerInfo("toString" as CIntegerType));
assert.throws(() => convertInteger(1.5, I), /exact integer/);
assert.throws(() => convertInteger(Number.MAX_SAFE_INTEGER + 1, I), /exact integer/);
assert.throws(() => integerRepresentable(Infinity, I), /exact integer/);
assert.throws(() => usualArithmeticOperands({type: "unsigned-char", value: 256n}, {type: I, value: 0n}), /declared type/);

console.log(`target C types: ${byteChecks} exhaustive byte-pair promotions, ${pairChecks} mixed-type boundary combinations, ${literals.length} valid literal cases; rejection checks passed`);
