// Dense Borland switch dispatch. Source-level case semantics determine the
// targets; only dispatch placement, code segment origin and branch encoding
// are layout decisions. Labels are assembler-local to the function span.

export interface DenseSwitchLayout {
  cases: ReadonlyArray<{value: number; label: string}>;
  defaultLabel: string;
  tableLabel: string;
  segmentImageBase: number;
  rangeBranch?: "short" | "near" | "inverted-near";
  /** Original head dispatch omits subtract by zero. */
  omitZeroBase?: boolean;
  tablePad?: boolean;
  baseAdjust?: "sub"|"dec";
}

const labelPattern = /^(?:\.[.\w]+|[A-Za-z_]\w*)$/;
const word = (value: number) => "0x" + (value & 0xFFFF).toString(16).padStart(4,"0").toUpperCase();

export function denseSwitchDispatch(layout: DenseSwitchLayout): string[] {
  const {cases,defaultLabel,tableLabel,segmentImageBase,rangeBranch="short",omitZeroBase=false,tablePad=false,baseAdjust="sub"} = layout;
  if (!Number.isSafeInteger(segmentImageBase) || segmentImageBase < 0 || segmentImageBase > 0xFFFFF || segmentImageBase % 16 !== 0)
    throw new Error("switch requires a paragraph-aligned code segment image base");
  if (!labelPattern.test(defaultLabel) || !labelPattern.test(tableLabel) || defaultLabel === tableLabel)
    throw new Error("invalid switch default/table labels");
  if (!["short","near","inverted-near"].includes(rangeBranch)) throw new Error("invalid switch range branch encoding");
  const values = new Map<number,string>();
  for (const {value,label} of cases) {
    if (!Number.isInteger(value) || value < -32768 || value > 32767) throw new Error("switch case outside signed word range");
    if (!labelPattern.test(label) || label === tableLabel) throw new Error("invalid switch case label");
    if (values.has(value)) throw new Error(`duplicate switch case ${value}`);
    values.set(value,label);
  }
  if (!values.size) throw new Error("dense switch requires at least one case");
  const min = Math.min(...values.keys()), max = Math.max(...values.keys());
  if(baseAdjust!=="sub"&&(baseAdjust!=="dec"||min!==1))throw new Error("switch-base=dec requires minimum case 1");
  const span = max-min;
  // A word index cannot address more than 32768 entries in one segment.
  // Leave space for the actual dispatch bytes and labels; the assembler
  // separately verifies that every target fits the selected segment.
  if (span > 32759) throw new Error("dense switch span exceeds code segment capacity");
  const origin = "0x" + segmentImageBase.toString(16).toUpperCase();
  const targets = Array.from({length:span+1},(_,i)=>`${values.get(min+i) ?? defaultLabel} - ${origin}`);
  return [
    ...(omitZeroBase&&min===0?[]:[baseAdjust==="dec"?"    dec ax":`    sub ax, ${word(min)}`]),
    `    cmp ax, ${word(span)}`,
    ...(rangeBranch==="inverted-near"?[
      `    jbe ${tableLabel}_in_range`,
      `    jmp ${defaultLabel}`,
      `${tableLabel}_in_range:`,
    ]:[`    ja${rangeBranch === "near" ? " near" : ""} ${defaultLabel}`]),
    "    shl ax, 1",
    "    xchg ax, bx",
    `    jmp word [cs:bx+word ${tableLabel} - ${origin}]`,
    ...(tablePad?["    nop"]:[]),
    `${tableLabel}:`,
    `    dw ${targets.join(", ")}`,
  ];
}

// Sparse equality dispatch. Keep the selector unchanged in AX and compare
// complete signed-word values. Sorting the comparisons is independent of
// source body order: the labels are entry points into the source-ordered
// bodies, and may be shared by grouped cases or by the default case.
export interface SparseSwitchCase {
  readonly value: number;
  readonly label: string;
}

export interface SparseSwitchSpec {
  readonly cases: readonly SparseSwitchCase[];
  readonly defaultLabel: string;
}

export interface SparseSwitchPlan {
  readonly comparisons: readonly SparseSwitchCase[];
  readonly defaultLabel: string;
}

export interface SparseSwitchLayout extends SparseSwitchSpec {
  readonly caseBranch?: "short" | "near" | "inverted-near";
  readonly defaultJump?: "short" | "near";
  // Inverted-near branches use inline skip labels. The caller owns a
  // unique prefix within the containing assembler span.
  readonly skipLabelPrefix?: string;
}

function signedWord(value: number): boolean {
  return Number.isInteger(value) && value >= -32768 && value <= 32767;
}

function sparseLabel(label: string): boolean {
  // A global symbol named like a register or operand qualifier would be
  // parsed as that operand, rather than as an immediate branch target.
  return typeof label === "string" && label.trim() === label && labelPattern.test(label) &&
    !/^(?:[abcd][hlx]|sp|bp|si|di|[cdefgs]s|byte|word|dword|short|near|far)$/i.test(label);
}

export function planSparseSwitch(spec: SparseSwitchSpec): SparseSwitchPlan {
  if (!sparseLabel(spec.defaultLabel)) throw new Error("invalid sparse switch default label");
  const seen = new Set<number>();
  const comparisons: SparseSwitchCase[] = [];
  for (const entry of spec.cases) {
    if (!entry || !signedWord(entry.value)) throw new Error("sparse switch case outside signed word range");
    if (!sparseLabel(entry.label)) throw new Error("invalid sparse switch case label");
    if (seen.has(entry.value)) throw new Error(`duplicate sparse switch case ${entry.value}`);
    seen.add(entry.value);
    // Canonicalize JavaScript -0 to the single source case value zero.
    comparisons.push(Object.freeze({value: entry.value === 0 ? 0 : entry.value, label: entry.label}));
  }
  comparisons.sort((a, b) => a.value - b.value);
  // An empty case set (default-only or empty switch body) needs only the
  // fallback transfer. The caller is still responsible for evaluating
  // the selector once, including any source-side effects.
  return Object.freeze({comparisons: Object.freeze(comparisons), defaultLabel: spec.defaultLabel});
}

// Select a source body entry, not the final result of executing its body.
// Any subsequent fallthrough is handled by the containing source CFG.
export function selectSparseSwitch(plan: SparseSwitchPlan, selector: number): string {
  if (!signedWord(selector)) throw new Error("sparse switch selector outside signed word range");
  for (const entry of plan.comparisons) if (entry.value === selector) return entry.label;
  return plan.defaultLabel;
}

export function sparseSwitchDispatch(layout: SparseSwitchLayout): string[] {
  const plan = planSparseSwitch(layout);
  const {caseBranch: branch = "short", defaultJump: fallback = "near"} = layout;
  if (!["short", "near", "inverted-near"].includes(branch)) throw new Error("invalid sparse switch case branch encoding");
  if (!["short", "near"].includes(fallback)) throw new Error("invalid sparse switch default branch encoding");
  const skipPrefix = layout.skipLabelPrefix;
  if (branch === "inverted-near") {
    if (skipPrefix === undefined || !sparseLabel(skipPrefix)) throw new Error("inverted sparse switch requires a valid skip label prefix");
  } else if (skipPrefix !== undefined) throw new Error("sparse switch skip label prefix requires inverted-near branches");

  // Every CMP AX,imm16 occupies three bytes; choose a fixed conditional
  // shape, rather than guessing target distance from the number of cases.
  // Actual local branch distances are validated by the assembler.
  const bytesPerCase = branch === "short" ? 5 : branch === "near" ? 7 : 8;
  const maxDispatchBytes = plan.comparisons.length * bytesPerCase + (fallback === "short" ? 2 : 3);
  if (maxDispatchBytes > 0x10000) throw new Error("sparse switch dispatch exceeds code segment capacity");

  const targets = new Set([plan.defaultLabel, ...plan.comparisons.map(c => c.label)]);
  const out: string[] = [];
  for (const [index, c] of plan.comparisons.entries()) {
    out.push(`    cmp ax, ${word(c.value)}`);
    if (branch === "inverted-near") {
      const skip = `${skipPrefix}_${index}`;
      if (targets.has(skip)) throw new Error("sparse switch skip label collides with a case/default target");
      out.push(`    jnz ${skip}`, `    jmp ${c.label}`, `${skip}:`);
    } else out.push(`    jz${branch === "near" ? " near" : ""} ${c.label}`);
  }
  out.push(`    jmp${fallback === "short" ? " short" : ""} ${plan.defaultLabel}`);
  return out;
}
