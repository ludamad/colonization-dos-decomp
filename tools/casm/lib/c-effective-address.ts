export type AddressBase16 = "bx" | "bp" | "si" | "di" | "bx+si" | "bx+di" | "bp+si" | "bp+di";
export type AddressSegment16 = "ds" | "ss" | "es" | "cs";
export type DisplacementEncoding16 = "byte" | "word";

// Build a typed 16-bit memory operand. The signed immediate form is a
// code-generation choice, independent of the C element's signedness.
export function effectiveAddress16(input: {
  base: AddressBase16; segment?: AddressSegment16; width: 1 | 2;
  displacement: number; encoding?: DisplacementEncoding16;
}): string {
  const {base, segment, width, displacement} = input;
  if (!(["bx","bp","si","di","bx+si","bx+di","bp+si","bp+di"] as const).includes(base) ||
      segment !== undefined && !(["ds","ss","es","cs"] as const).includes(segment) ||
      width !== 1 && width !== 2)
    throw new Error("invalid 16-bit effective address");
  if (!Number.isInteger(displacement) || displacement < -32768 || displacement > 65535)
    throw new Error("16-bit displacement out of range");
  const short = displacement >= -128 && displacement <= 127;
  const encoding = input.encoding ?? (short ? "byte" : "word");
  if (encoding !== "byte" && encoding !== "word") throw new Error("invalid displacement encoding");
  if (encoding === "byte" && !short) throw new Error("far pointer byte displacement out of range");
  const suffix = displacement === 0 && encoding !== "word" ? "" :
    `${displacement < 0 ? "-" : "+"}${encoding === "word" ? "word " : ""}0x${Math.abs(displacement).toString(16).toUpperCase().padStart(4,"0")}`;
  return `${width === 1 ? "byte" : "word"} [${segment ? segment + ":" : ""}${base}${suffix}]`;
}
