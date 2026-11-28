// Target call frame allocation, independent of source value semantics.
// Legacy routines model a far cdecl16 frame (including PUSH CS + near
// CALL), with either all word stack arguments or all declared registers.
// Explicit conventions enable the observed Borland register/stack mix.
export type CallConvention = "near-caller" | "near-callee" | "far-caller" | "far-callee";

export interface CallLayout {
  readonly convention: CallConvention;
  readonly registers: readonly string[];
  readonly stackParamCount: number;
  readonly stackBytes: number;
  /** Trailing stack-argument widths, present only if one occupies more than one word. */
  readonly stackParameterBytes?: readonly (2 | 4)[];
  readonly returnKind: "near" | "far";
  readonly cleanup: "caller" | "callee";
}

export function callLayout(name: string, arity: number, registers: readonly string[], explicit?: string, parameterBytes?: readonly (2 | 4)[]): CallLayout {
  const convention = explicit ?? "far-caller";
  if (!(["near-caller","near-callee","far-caller","far-callee"] as string[]).includes(convention))
    throw new Error(`${name}: unsupported <call-convention> '${convention}'`);
  // The declaration parser normally supplies dense arrays; copy by
  // iteration before validation so exported API callers cannot hide an
  // undefined register in an array hole (Array.some skips sparse holes).
  const registerList=[...registers];
  if (!Number.isSafeInteger(arity) || arity < 0 || arity > 32764 || registerList.length > arity ||
      new Set(registerList).size !== registerList.length || registerList.some(r=>!["ax","dx","bx","cx"].includes(r)) ||
      (!explicit && registerList.length !== 0 && registerList.length !== arity))
    throw new Error(`${name}: <reg-args> must name distinct AX/DX/BX/CX registers (one per parameter unless explicit mixed calling convention)`);
  if (parameterBytes && (parameterBytes.length !== arity || [...parameterBytes].some(n=>n!==2&&n!==4)))
    throw new Error(`${name}: invalid parameter byte widths`);
  if (parameterBytes?.slice(0,registerList.length).includes(4))
    throw new Error(`${name}: multiword (far-pointer or wide integer) parameters require stack slots, not argument registers`);
  const stackWidths = parameterBytes?.slice(registerList.length);
  const wide = stackWidths?.includes(4);
  const stackParamCount = arity-registerList.length;
  const stackBytes=wide ? stackWidths!.reduce<number>((sum,n)=>sum+n,0) : stackParamCount*2;
  const returnKind = convention.startsWith("near") ? "near" : "far";
  if (wide && stackBytes + (returnKind==="near" ? 4 : 6)>0x8000)
    throw new Error(`${name}: parameter frame exceeds signed BP displacement range`);
  return Object.freeze({convention:convention as CallConvention,registers:Object.freeze(registerList),stackParamCount,
    stackBytes,...(wide ? {stackParameterBytes:Object.freeze(stackWidths!)} : {}),returnKind,cleanup:convention.endsWith("callee")?"callee":"caller"});
}

export function stackParameterOffset(layout: CallLayout, parameterIndex: number): number | undefined {
  const index = parameterIndex-layout.registers.length;
  if (!Number.isInteger(index) || index < 0 || index >= layout.stackParamCount) return undefined;
  return (layout.returnKind === "near" ? 4 : 6) + (layout.stackParameterBytes ? layout.stackParameterBytes.slice(0,index).reduce<number>((sum,n)=>sum+n,0) : index*2);
}

export function sameCallLayout(a: CallLayout,b: CallLayout): boolean {
  return a.convention===b.convention && a.stackParamCount===b.stackParamCount && a.stackBytes===b.stackBytes &&
    a.returnKind===b.returnKind && a.cleanup===b.cleanup && a.registers.join(",")===b.registers.join(",") &&
    a.stackParameterBytes?.join(",")===b.stackParameterBytes?.join(",");
}
