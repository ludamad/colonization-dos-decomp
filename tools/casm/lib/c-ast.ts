// Shared syntax tree for the CASM C subset.
import type { CIntegerType } from "./c-types.ts";

export type Hints = Record<string, string>;
export type Token = { value: string; line: number; hint?: boolean };
export type Expr =
  | { kind: "number"; value: number; sourceIntegerType?: CIntegerType }
  // Non-legacy typed C89 literal. Never treat it as a raw word immediate.
  | { kind: "integer-literal"; value: number; integerType: CIntegerType; callArgument?: true }
  | { kind: "name"; name: string }
  | { kind: "call"; name: string; args: Expr[] }
  | { kind: "index"; name: string; index: Expr }
  | { kind: "post-deref"; name: string; field?: string; op: "inc" | "dec" }
  | { kind: "member"; name: string; index: Expr; field: string; fieldIndex?:Expr }
  | { kind: "pointer-member"; name: string; field: string; index?: Expr; path?: string[] }
  | { kind: "neg"; value: Expr }
  | { kind: "address"; name: string }
  | { kind: "address-index"; name: string; index: number }
  | { kind: "address-array-difference"; name: string; pointer: string; sourceArray: string }
  | { kind: "address-member"; name: string; field: string }
  | { kind: "cast"; type: "int8_t" | "uint8_t" | "int16_t" | "uint16_t" | "int32_t" | "uint32_t"; value: Expr }
  | { kind: "struct-pair"; structName: string; fields: ReadonlyArray<{field: string; value: Expr}> }
  | { kind: "compare-value"; op: "<"; left: Expr; right: Expr }
  | { kind: "assign-expr"; name:string; op:"="|"+="|"-="; value:Expr }
  | { kind: "binary"; op: "+" | "-" | "*" | "/" | "%" | "&" | "|" | "^" | "<<" | ">>"; left: Expr; right: Expr };
export type MemoryExpr = Extract<Expr, { kind: "index" | "member" | "pointer-member" }>;
export type CompoundOp = "+=" | "-=" | "*=" | "&=" | "|=" | "^=" | "<<=" | ">>=";
export type Condition =
  | { kind: "compare"; left: Expr; op: string; right: Expr; hints: Hints; namedTruth?: boolean }
  | { kind: "and" | "or"; left: Condition; right: Condition };
export type ForAction = Extract<Stmt, {kind: "assign" | "inc" | "compound" | "call"}>;
export type ForInitializer = ForAction | Extract<Stmt, {kind: "declare"}>;
export type Stmt =
  | { kind: "assign"; dest: string; value: Expr; declare: boolean; declType?: string; indirect: boolean; indirectPost?: "inc" | "dec"; target?: MemoryExpr; hints: Hints; line: number }
  | { kind: "inc"; dest: string; target?: MemoryExpr; op: "inc" | "dec"; hints: Hints; line: number }
  | { kind: "compound"; dest: string; target?: MemoryExpr; op: CompoundOp; value: Expr; hints: Hints; line: number }
  | { kind: "call"; value: Extract<Expr, { kind: "call" }>; hints: Hints; line: number }
  | { kind: "block"; body: Stmt[]; hints: Hints; line: number }
  | { kind: "label"; name: string; hints: Hints; line: number }
  | { kind: "goto"; name: string; hints: Hints; line: number }
  | { kind: "break"; hints: Hints; line: number }
  | { kind: "continue"; hints: Hints; line: number }
  | { kind: "noop"; hints: Hints; line: number }
  | { kind: "declare"; names: string[]; declType: string; hints: Hints; line: number }
  | { kind: "if"; condition: Condition; body: Stmt[]; alternative?: Stmt[]; hints: Hints; line: number }
  | { kind: "do"; condition: Condition; body: Stmt[]; hints: Hints; line: number }
  | { kind: "while"; condition: Condition; body: Stmt[]; hints: Hints; line: number }
  | { kind: "for"; initializer?: ForInitializer; condition?: Condition; step?: ForAction; body: Stmt[]; hints: Hints; line: number }
  | { kind: "switch"; value: Expr; cases:Array<{value?:number;body:Stmt[];line:number}>; hints:Hints;line:number }
  | { kind: "return"; value?: Expr; hints: Hints; line: number };
