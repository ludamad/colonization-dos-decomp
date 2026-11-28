// Target integer model, independent of parsing, storage, and code generation.
// Model a C89 implementation with 8-bit char, 16-bit short/int, and 32-bit
// long. Distinct ranks matter even when short and int have the same width.
// Integer widths describe values, not stack slots or register allocation.

export type CIntegerType =
  | "signed-char" | "unsigned-char"
  | "short" | "unsigned-short"
  | "int" | "unsigned-int"
  | "long" | "unsigned-long";

export type FixedWidthInteger = "int8" | "uint8" | "int16" | "uint16" | "int32" | "uint32";

export interface CIntegerInfo {
  readonly bits: 8 | 16 | 32;
  readonly signed: boolean;
  readonly rank: 1 | 2 | 3 | 4;
  readonly min: bigint;
  readonly max: bigint;
}

function info(bits: CIntegerInfo["bits"], signed: boolean, rank: CIntegerInfo["rank"]): CIntegerInfo {
  const magnitude = 1n << BigInt(signed ? bits - 1 : bits);
  return Object.freeze({bits, signed, rank, min: signed ? -magnitude : 0n, max: magnitude - 1n});
}

const integers: Readonly<Record<CIntegerType, CIntegerInfo>> = Object.freeze({
  "signed-char": info(8, true, 1),
  "unsigned-char": info(8, false, 1),
  "short": info(16, true, 2),
  "unsigned-short": info(16, false, 2),
  "int": info(16, true, 3),
  "unsigned-int": info(16, false, 3),
  "long": info(32, true, 4),
  "unsigned-long": info(32, false, 4),
});

const unsignedOf: Readonly<Record<CIntegerInfo["rank"], CIntegerType>> = Object.freeze({
  1: "unsigned-char", 2: "unsigned-short", 3: "unsigned-int", 4: "unsigned-long",
});

const fixedWidthTypes: Readonly<Record<FixedWidthInteger, CIntegerType>> = Object.freeze({
  int8: "signed-char", uint8: "unsigned-char",
  // CASM fixed-width word aliases use the target's ordinary int rank. A
  // declaration that explicitly denotes short must retain its lower rank.
  int16: "int", uint16: "unsigned-int",
  int32: "long", uint32: "unsigned-long",
});

export function integerInfo(type: CIntegerType): CIntegerInfo {
  if (!Object.hasOwn(integers, type)) throw new Error(`unknown target integer type '${type}'`);
  return integers[type];
}

export function fixedWidthType(type: FixedWidthInteger): CIntegerType {
  if (!Object.hasOwn(fixedWidthTypes, type)) throw new Error(`unknown fixed-width integer type '${type}'`);
  return fixedWidthTypes[type];
}

function exactInteger(value: bigint | number): bigint {
  if (typeof value === "bigint") return value;
  if (!Number.isSafeInteger(value)) throw new Error("target integer value requires an exact integer");
  return BigInt(value);
}

export function integerRepresentable(value: bigint | number, type: CIntegerType): boolean {
  const n = exactInteger(value), {min, max} = integerInfo(type);
  return n >= min && n <= max;
}

// Target conversion policy: unsigned arithmetic conversion reduces modulo
// 2^bits, and out-of-range signed *conversions* reinterpret the low bits as
// two's complement. The latter is implementation-defined in C89. This is
// a value conversion rule, not permission to assume signed arithmetic wraps.
export function convertInteger(value: bigint | number, type: CIntegerType): bigint {
  const n = exactInteger(value), {bits, signed} = integerInfo(type);
  return signed ? BigInt.asIntN(bits, n) : BigInt.asUintN(bits, n);
}

export function integerPromotion(type: CIntegerType): CIntegerType {
  const t = integerInfo(type), int = integerInfo("int");
  if (t.rank >= int.rank) return type;
  // Both signed and unsigned 8-bit values fit in int on this target.
  // Unsigned short has 16 value bits, so its promotion is unsigned int.
  return t.min >= int.min && t.max <= int.max ? "int" : "unsigned-int";
}

export function usualArithmeticType(left: CIntegerType, right: CIntegerType): CIntegerType {
  const a = integerPromotion(left), b = integerPromotion(right);
  if (a === b) return a;
  const ai = integerInfo(a), bi = integerInfo(b);
  if (ai.signed === bi.signed) return ai.rank > bi.rank ? a : b;
  const s = ai.signed ? a : b, u = ai.signed ? b : a;
  const si = integerInfo(s), ui = integerInfo(u);
  if (ui.rank >= si.rank) return u;
  if (si.max >= ui.max) return s;
  return unsignedOf[si.rank];
}

export interface TypedInteger {
  readonly type: CIntegerType;
  readonly value: bigint;
}

export interface ArithmeticOperands {
  readonly type: CIntegerType;
  readonly left: bigint;
  readonly right: bigint;
}

export function usualArithmeticOperands(left: TypedInteger, right: TypedInteger): ArithmeticOperands {
  // Values associated with a source type must already be representable in
  // that type. Explicit casts/narrowing belong at their own conversion point.
  if (!integerRepresentable(left.value, left.type) || !integerRepresentable(right.value, right.type))
    throw new Error("source integer value outside its declared type");
  const type = usualArithmeticType(left.type, right.type);
  return {type, left: convertInteger(left.value, type), right: convertInteger(right.value, type)};
}

export interface CIntegerLiteral extends TypedInteger {
  readonly base: 8 | 10 | 16;
  readonly suffix: "" | "u" | "l" | "ul";
}

// C89 integer constant rules, including the unsigned-long fallback for
// unsuffixed decimal constants above LONG_MAX. No C99 long-long extension.
// A leading minus is a separate unary operator and must not affect the
// literal's type. Examples: 32768 is long, 0x8000 is unsigned int.
export function parseIntegerLiteral(spelling: string): CIntegerLiteral {
  const match = /^(0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*)([uUlL]*)$/.exec(spelling);
  // JS's $ also matches before a final line terminator; a literal API must
  // consume its whole token, not accept a trailing newline as part of it.
  if (!match || match[0] !== spelling) throw new Error(`invalid target integer literal '${spelling}'`);
  const [, digits, rawSuffix] = match;
  const suffixText = rawSuffix.toLowerCase();
  if (!["", "u", "l", "ul", "lu"].includes(suffixText))
    throw new Error(`invalid target integer literal suffix '${rawSuffix}'`);
  const suffix = (suffixText === "lu" ? "ul" : suffixText) as CIntegerLiteral["suffix"];
  const base: CIntegerLiteral["base"] = /^0[xX]/.test(digits) ? 16 : digits.startsWith("0") ? 8 : 10;
  const value = BigInt(base === 8 ? `0o${digits}` : digits);
  const candidates: readonly CIntegerType[] = suffix === "ul" ? ["unsigned-long"] :
    suffix === "l" ? ["long", "unsigned-long"] :
    suffix === "u" ? ["unsigned-int", "unsigned-long"] :
    base === 10 ? ["int", "long", "unsigned-long"] :
    ["int", "unsigned-int", "long", "unsigned-long"];
  const type = candidates.find(t => integerRepresentable(value, t));
  if (!type) throw new Error(`target integer literal outside 32-bit range '${spelling}'`);
  return {type, value, base, suffix};
}
