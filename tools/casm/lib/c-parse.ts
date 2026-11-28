// Lexer and parser for the CASM C subset.
import type { Token, Expr, Hints, Condition, Stmt, MemoryExpr, CompoundOp, ForAction, ForInitializer } from "./c-ast.ts";
import { parseIntegerLiteral } from "./c-types.ts";

const C_KEYWORDS = new Set(("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local").split(" "));

function lex(source: string, startLine: number, file: string): Token[] {
  // C preprocessing changes these before comments are recognized. This
  // frontend intentionally has no preprocessing phase, so reject them.
  if (/\\(?:\r\n|\r|\n)|\?\?[=\/'()!<>-]/.test(source))
    throw new Error(`${file}:${startLine}: unsupported C line splice or trigraph`);
  const tokens: Token[] = [];
  let i = 0, line = startLine;
  while (i < source.length) {
    const rest = source.slice(i);
    const whitespace = /^\s+/.exec(rest);
    if (whitespace) { line += whitespace[0].split("\n").length - 1; i += whitespace[0].length; continue; }
    if (rest.startsWith("//") || rest.startsWith("/*")) {
      const block = rest.startsWith("/*");
      const end = block ? rest.indexOf("*/", 2) : rest.indexOf("\n");
      if (block && end < 0) throw new Error(`${file}:${line}: unterminated C comment`);
      const length = end < 0 ? rest.length : end + (block ? 2 : 0);
      const comment = rest.slice(2, end < 0 ? rest.length : end).trim();
      if (/^@casm\b/.test(comment)) tokens.push({ value: comment.slice(5).trim(), line, hint: true });
      line += rest.slice(0, length).split("\n").length - 1;
      i += length;
      continue;
    }
    if(rest.startsWith("'")) {
      // The target's basic ASCII execution character set is stable. Do
      // not infer a DOS code page or an implementation-defined multi-byte
      // C character constant. Explicit single-byte escapes are portable.
      const character=/^'(?:[\x20-\x26\x28-\x5B\x5D-\x7E]|\\[0abfnrtv\\'\"])'/.exec(rest);
      if(!character)throw new Error(`${file}:${line}: unsupported C character literal (requires one basic ASCII character or escape)`);
      tokens.push({value:character[0],line});i+=character[0].length;continue;
    }
    const token = /^(?:(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*|[A-Za-z_][A-Za-z0-9_]*|<<=|>>=|<<|>>|<=|>=|==|!=|\+\+|--|\+=|-=|\*=|&=|\|=|\^=|&&|\|\||->|[+*/%&|^!\-<>=;:(),.{}\[\]])/.exec(rest);
    if (!token) throw new Error(`${file}:${line}: unsupported C token near ${JSON.stringify(rest.slice(0, 24))}`);
    tokens.push({ value: token[0], line });
    i += token[0].length;
  }
  return tokens;
}

class Parser {
  private at = 0;
  private tokens: Token[];
  private file: string;
  private startLine: number;
  private enumConstants: ReadonlyMap<string,number>;
  constructor(tokens: Token[], file: string, startLine: number, enumConstants: ReadonlyMap<string,number>) {
    this.tokens = tokens; this.file = file; this.startLine = startLine; this.enumConstants=enumConstants;
  }
  private peek() { return this.tokens[this.at]; }
  private take() { return this.tokens[this.at++]; }
  private fail(message: string, line = this.peek()?.line ?? this.tokens.at(-1)?.line ?? this.startLine): never {
    throw new Error(`${this.file}:${line}: inline C: ${message}`);
  }
  private accept(value: string) {
    if (this.peek()?.value === value && !this.peek()?.hint) { this.take(); return true; }
    return false;
  }
  private expect(value: string) { if (!this.accept(value)) this.fail(`expected '${value}', got '${this.peek()?.value ?? "end of block"}'`); }
  private ident(): string {
    const t = this.peek();
    if (!t || t.hint || !/^[A-Za-z_][A-Za-z0-9_]*$/.test(t.value)) this.fail("expected identifier");
    if (C_KEYWORDS.has(t.value)) this.fail(`reserved C keyword '${t.value}' cannot be an identifier`, t.line);
    return this.take()!.value;
  }
  private mutableIdent(): string {
    const name=this.ident();
    if(this.enumConstants.has(name)) this.fail(`enum constant '${name}' cannot be assigned, declared or called`);
    return name;
  }
  private hints(): Hints {
    const result: Hints = Object.create(null);
    while (this.peek()?.hint) {
      const t = this.take()!;
      if (!t.value) this.fail("empty @casm comment", t.line);
      for (const item of t.value.split(/\s+/)) {
        const m = /^([a-z][a-z0-9_-]*)=([a-zA-Z0-9_-]+)$/.exec(item);
        if (!m || m[1] in result) this.fail(`invalid or repeated lowering hint '${item}'`, t.line);
        result[m[1]] = m[2];
      }
    }
    return result;
  }
  private atom(): Expr {
    if (this.accept("(")) {
      const type = this.peek()?.value;
      if (type && ["int8_t", "uint8_t", "int16_t", "uint16_t","int32_t","uint32_t"].includes(type) && this.tokens[this.at + 1]?.value === ")") {
        this.take(); this.expect(")");
        return { kind: "cast", type: type as "int8_t" | "uint8_t" | "int16_t" | "uint16_t" | "int32_t" | "uint32_t", value: this.atom() };
      }
      const e = this.expression();
      // A value comparison is intentionally limited to this parenthesized
      // form with an explicitly typed unsigned left operand. General
      // relational-expression precedence is not implemented yet.
      if(this.accept("<")) {
        if(e.kind!=="cast"||e.type!=="uint16_t")this.fail("comparison value requires an explicitly unsigned word operand");
        const right=this.expression();
        this.expect(")");
        return {kind:"compare-value",op:"<",left:e,right};
      }
      this.expect(")"); return e;
    }
    if (this.accept("&")) {
      const name=this.ident();
      if(this.enumConstants.has(name)) this.fail("cannot take the address of an enum constant");
      if(this.accept("->")) {
        const field=this.ident();
        if(["[","->"].includes(this.peek()?.value??""))
          this.fail("field address requires a single unindexed pointer member");
        return {kind:"address-member",name,field};
      }
      if(this.accept("[")) {
        const index=this.expression();
        this.expect("]");
        // This specific parallel-array address shape records three named
        // values for later typed layout validation. Arbitrary computed
        // indices remain unsupported at the address-of boundary.
        if(index.kind==="binary"&&index.op==="-"&&index.left.kind==="name"&&index.right.kind==="name")
          return {kind:"address-array-difference",name,pointer:index.left.name,sourceArray:index.right.name};
        if(index.kind!=="number"||!Number.isInteger(index.value)||index.value<0)
          this.fail("indexed address requires a nonnegative constant index");
        return {kind:"address-index",name,index:index.value};
      }
      return {kind:"address",name};
    }
    if (this.accept("*")) {
      // In the supported named-pointer subset, *p and p[0] denote the
      // same lvalue. Preserve that equivalence without broadening the
      // indexed-memory AST to arbitrary computed pointers.
      const pointer = this.atom();
      if (pointer.kind === "pointer-member" && !pointer.index && !pointer.path && ["++", "--"].includes(this.peek()?.value ?? ""))
        return {kind:"post-deref",name:pointer.name,field:pointer.field,op:this.take()!.value==="++"?"inc":"dec"};
      if (pointer.kind !== "name") this.fail("dereference requires a named pointer");
      if (["++", "--"].includes(this.peek()?.value ?? ""))
        return {kind:"post-deref",name:pointer.name,op:this.take()!.value==="++"?"inc":"dec"};
      return {kind:"index",name:pointer.name,index:{kind:"number",value:0}};
    }
    const neg = this.accept("-");
    const t = this.peek();
    if(t&&!t.hint&&t.value.startsWith("'")) {
      this.take();const payload=t.value.slice(1,-1);
      const escapes:Record<string,number>={"0":0,a:7,b:8,f:12,n:10,r:13,t:9,v:11,"\\":92,"'":39,'"':34};
      const value=payload.startsWith("\\")?escapes[payload[1]]:payload.charCodeAt(0);
      if(value===undefined)this.fail("unsupported C character escape",t.line);
      return {kind:"number",value:neg?-value:value};
    }
    if (t && !t.hint && /^(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*$/.test(t.value)) {
      this.take();
      try {
        const parsed=parseIntegerLiteral(t.value),n=Number(parsed.value);
        // Preserve the historical signed-word AST for ordinary small int
        // constants (and the prior signed-min spelling); keep all other
        // constants typed until a destination or expression owns conversion.
        if(!parsed.suffix&&parsed.type==="int")return {kind:"number",value:neg?-n:n};
        if(!parsed.suffix&&neg&&t.value==="32768")
          return {kind:"number",value:-n,sourceIntegerType:"long"};
        const literal:Expr={kind:"integer-literal",value:n,integerType:parsed.type};
        return neg?{kind:"neg",value:literal}:literal;
      } catch(error) {
        this.fail("signed word literal out of range or invalid target integer literal: "+(error instanceof Error?error.message:String(error)),t.line);
      }
    }
    if (neg) {
      const value=this.atom();
      if(value.kind==="number") {
        if(value.sourceIntegerType&&value.sourceIntegerType!=="int")return {kind:"neg",value};
        const n=-value.value;
        if(n < -32768 || n > 32767) this.fail("signed word literal out of range");
        return {kind:"number",value:n};
      }
      return {kind:"neg",value};
    }
    const name = this.ident();
    const enumValue=this.enumConstants.get(name);
    if(enumValue!==undefined) {
      if(["(","[","->"].includes(this.peek()?.value ?? "")) this.fail(`enum constant '${name}' is not callable or addressable`);
      return {kind:"number",value:enumValue};
    }
    if (this.accept("(")) {
      const args: Expr[] = [];
      if (!this.accept(")")) {
        do { args.push(this.expression()); } while (this.accept(","));
        this.expect(")");
      }
      return { kind: "call", name, args };
    }
    return this.memorySuffix(name) ?? { kind: "name", name };
  }
  private memorySuffix(name: string): MemoryExpr | undefined {
    if (this.accept("[")) {
      const index = this.expression(); this.expect("]");
      if (this.accept(".")) {
        const field=this.ident();
        let fieldIndex:Expr|undefined;
        if(this.accept("[")){fieldIndex=this.expression();this.expect("]");}
        return {kind:"member",name,index,field,fieldIndex};
      }
      return { kind: "index", name, index };
    }
    if (this.accept("->")) {
      const field = this.ident();
      const path:string[]=[];
      while (this.accept("->")) path.push(this.ident());
      let index: Expr | undefined;
      if (this.accept("[")) { index = this.expression(); this.expect("]"); }
      if(path.length&&index)this.fail("nested pointer member requires an unindexed path");
      return { kind: "pointer-member", name, field, index, ...(path.length?{path}:{}) };
    }
    return undefined;
  }
  private multiplicative(): Expr {
    let expr = this.atom();
    while (this.peek() && ["*", "/", "%"].includes(this.peek()!.value)) {
      const op = this.take()!.value as "*" | "/" | "%";
      expr = { kind: "binary", op, left: expr, right: this.atom() };
    }
    return expr;
  }
  private additive(): Expr {
    let expr = this.multiplicative();
    while (this.peek() && ["+", "-"].includes(this.peek()!.value)) {
      const op = this.take()!.value as "+" | "-";
      expr = { kind: "binary", op, left: expr, right: this.multiplicative() };
    }
    return expr;
  }
  private shift(): Expr {
    let expr = this.additive();
    while (this.peek() && ["<<", ">>"].includes(this.peek()!.value)) {
      const op = this.take()!.value as "<<" | ">>";
      expr = { kind: "binary", op, left: expr, right: this.additive() };
    }
    return expr;
  }
  private bitand(): Expr {
    let expr = this.shift();
    while (this.accept("&")) expr = { kind: "binary", op: "&", left: expr, right: this.shift() };
    return expr;
  }
  private bitxor(): Expr {
    let expr = this.bitand();
    while (this.accept("^")) expr = { kind: "binary", op: "^", left: expr, right: this.bitand() };
    return expr;
  }
  private expression(): Expr {
    let expr = this.bitxor();
    while (this.accept("|")) expr = { kind: "binary", op: "|", left: expr, right: this.bitxor() };
    if(["=","+=","-="].includes(this.peek()?.value??"")) {
      const op=this.take()!.value as "="|"+="|"-=";
      if(expr.kind!=="name")this.fail("computed assignment requires named word variable");
      return {kind:"assign-expr",name:expr.name,op,value:this.expression()};
    }
    return expr;
  }
  // Only the complete return value may be a compound literal. The
  // two designated members name existing scalar values (or explicit
  // word casts of them); we do not evaluate new expressions in unspecified
  // initializer order or introduce general aggregate expressions/storage.
  private structPairReturn(): Extract<Expr, {kind:"struct-pair"}> {
    this.expect("("); this.expect("struct");
    const structName = this.ident();
    this.expect(")"); this.expect("{");
    const fields: Array<{field:string;value:Expr}> = [];
    for (let i=0; i<2; i++) {
      if (i) this.expect(",");
      this.expect(".");
      const field = this.ident();
      if (fields.some(previous=>previous.field===field))
        this.fail("struct pair return requires distinct designated fields");
      this.expect("=");
      const value = this.expression();
      if (value.kind!=="name" && !(value.kind==="cast" &&
          (value.type==="int16_t" || value.type==="uint16_t") && value.value.kind==="name"))
        this.fail("struct pair return requires a named word or explicit 16-bit cast of a name");
      fields.push({field,value});
    }
    // A C99 trailing comma is harmless; a third initializer is not.
    this.accept(",");
    this.expect("}");
    return {kind:"struct-pair",structName,fields};
  }
  private conditionDelimiter(value: string | undefined): boolean {
    return value === "&&" || value === "||" || value === ")";
  }
  // A leading parenthesis can introduce either an arithmetic expression or
  // a complete condition. Only a group followed by a condition delimiter
  // is eligible for the latter; e.g. (x + y) > z stays an arithmetic operand.
  private isConditionGroup(): boolean {
    if (this.peek()?.value !== "(") return false;
    let depth = 0;
    for (let i = this.at; i < this.tokens.length; ++i) {
      const token = this.tokens[i];
      if (token.hint) continue;
      if (token.value === "(") ++depth;
      else if (token.value === ")" && --depth === 0)
        return this.conditionDelimiter(this.tokens[i + 1]?.value);
    }
    return false;
  }
  private negateCondition(condition: Condition): Condition {
    if (condition.kind === "compare") {
      const inverse: Record<string, string> = {"==":"!=", "!=":"==", "<":">=", ">=":"<", "<=":">", ">":"<="};
      return {...condition, op:inverse[condition.op]};
    }
    return {kind:condition.kind === "and" ? "or" : "and", left:this.negateCondition(condition.left), right:this.negateCondition(condition.right)};
  }
  private compare(): Condition {
    const hints = this.hints();
    const negated = this.accept("!");
    if (this.isConditionGroup()) {
      this.expect("(");
      const condition = this.condition();
      this.expect(")");
      if (Object.keys(hints).length) {
        if (condition.kind !== "compare") this.fail("grouped compound condition requires per-comparison hints");
        if (Object.keys(hints).some(key=>key in condition.hints)) this.fail("duplicate grouped comparison hint");
        condition.hints = {...hints,...condition.hints};
      }
      return negated ? this.negateCondition(condition) : condition;
    }
    // A leading ! may also negate a standalone scalar. Reject other unary
    // expressions for now rather than silently applying ! at the wrong level.
    if (negated) {
      if (this.peek()?.value === "(") this.fail("negated condition group must be standalone");
      const name = this.ident();
      if (!this.conditionDelimiter(this.peek()?.value))
        this.fail("logical negation requires a standalone named scalar condition");
      if (this.enumConstants.has(name)) this.fail("logical negation requires a named scalar variable");
      return {kind:"compare", left:{kind:"name",name}, op:"==", right:{kind:"number",value:0}, hints, namedTruth:true};
    }
    const left = this.expression();
    if (left.kind === "name" && this.conditionDelimiter(this.peek()?.value))
      return {kind:"compare", left, op:"!=", right:{kind:"number",value:0}, hints,namedTruth:true};
    if (left.kind === "number" && this.conditionDelimiter(this.peek()?.value))
      return {kind:"compare", left, op:"!=", right:{kind:"number",value:0}, hints};
    if (left.kind === "index" && this.conditionDelimiter(this.peek()?.value))
      return {kind:"compare", left, op:"!=", right:{kind:"number",value:0}, hints};
    const op = this.take()?.value;
    if (!op || !["<", "<=", ">", ">=", "==", "!="].includes(op))
      this.fail("expected simple comparison");
    return { kind: "compare", left, op, right: this.expression(), hints };
  }
  private conjunction(): Condition {
    let condition = this.compare();
    while (this.accept("&&")) condition = { kind: "and", left: condition, right: this.compare() };
    return condition;
  }
  private condition(): Condition {
    let condition = this.conjunction();
    while (this.accept("||")) condition = { kind: "or", left: condition, right: this.conjunction() };
    return condition;
  }
  private forClause(end: ";" | ")", declaration: boolean): ForInitializer | undefined {
    if (this.accept(end)) return undefined;
    const hints = this.hints(), line = this.peek()?.line ?? this.startLine;
    const stmt = this.simpleStatement(hints, line, end);
    if (stmt.kind === "declare" || stmt.kind === "assign" && stmt.declare) {
      if (!declaration) this.fail("for step cannot declare a variable", line);
    }
    return stmt;
  }
  private statement(): Stmt {
    const hints = this.hints();
    const line = this.peek()?.line ?? this.startLine;
    if (this.accept(";")) return {kind:"noop",hints,line};
    if (this.accept("goto")) {
      const name=this.ident(); this.expect(";");
      return {kind:"goto",name,hints,line};
    }
    if (this.accept("break")) {this.expect(";");return {kind:"break",hints,line};}
    if (this.accept("continue")) {this.expect(";");return {kind:"continue",hints,line};}
    if(this.accept("switch")) {
      this.expect("(");const value=this.expression();this.expect(")");this.expect("{");
      const cases:Array<{value?:number;body:Stmt[];line:number}>=[];
      const values=new Set<number>();let seenDefault=false;
      while(!this.accept("}")) {
        const caseLine=this.peek()?.line??line;
        let caseValue:number|undefined;
        if(this.accept("case")) {
          const expr=this.expression();
          if(expr.kind!=="number")this.fail("switch case requires literal or enum constant",caseLine);
          caseValue=expr.value;
          if(values.has(caseValue))this.fail("duplicate switch case",caseLine);
          if(seenDefault&&hints["switch-layout"]!=="head")this.fail("tail switch requires default last",caseLine);
          values.add(caseValue);
        } else if(this.accept("default")) {
          if(seenDefault)this.fail("duplicate switch default",caseLine);
          seenDefault=true;
        } else this.fail("expected switch case/default",caseLine);
        this.expect(":");
        const body:Stmt[]=[];
        while(this.peek()&&!["case","default","}"].includes(this.peek()!.value))body.push(this.statement());
        const first=body[0];
        if(first&&(first.kind==="declare"||first.kind==="assign"&&first.declare))
          this.fail("switch label requires a statement before declarations (use a block)",caseLine);
        cases.push({value:caseValue,body,line:caseLine});
      }
      if(!values.size)this.fail("switch requires at least one case",line);
      if(!cases.at(-1)?.body.length)this.fail("last switch label requires a following statement",line);
      return {kind:"switch",value,cases,hints,line};
    }
    if (this.peek() && this.tokens[this.at+1]?.value===":") {
      const name=this.ident(); this.expect(":");
      return {kind:"label",name,hints,line};
    }
    if (this.accept("{")) {
      const body: Stmt[] = [];
      while (!this.accept("}")) {
        if (!this.peek()) this.fail("missing '}'", line);
        body.push(this.statement());
      }
      return { kind: "block", body, hints, line };
    }
    if (this.accept("for")) {
      this.expect("(");
      const initializer = this.forClause(";", true);
      const condition = this.accept(";") ? undefined : this.condition();
      if (condition !== undefined) this.expect(";");
      const step = this.forClause(")", false) as ForAction | undefined;
      const statement = this.statement();
      if (statement.kind === "declare" || statement.kind === "assign" && statement.declare || statement.kind === "label")
        this.fail("for body requires a statement (use a block for declarations)", line);
      const body = statement.kind === "block" && !Object.keys(statement.hints).length ? statement.body : [statement];
      return {kind:"for", initializer, condition, step, body, hints, line};
    }
    if (this.accept("do")) {
      this.expect("{");
      const body: Stmt[] = [];
      while (!this.accept("}")) {
        if (!this.peek()) this.fail("missing '}'", line);
        body.push(this.statement());
      }
      this.expect("while"); this.expect("(");
      const condition = this.condition();
      this.expect(")"); this.expect(";");
      return { kind: "do", body, condition, hints, line };
    }
    const isIf = this.accept("if");
    if (isIf || this.accept("while")) {
      this.expect("(");
      const condition = this.condition();
      this.expect(")");
      const body: Stmt[] = [];
      if (isIf && !this.accept("{")) {
        const single=this.statement();
        if (!["goto","break","continue","return"].includes(single.kind))
          this.fail("unbraced if body must be an explicit control transfer",line);
        body.push(single);
      } else {
        if (!isIf) this.expect("{");
        while (!this.accept("}")) {
          if (!this.peek()) this.fail("missing '}'", line);
          body.push(this.statement());
        }
      }
      if (isIf) {
        let alternative: Stmt[] | undefined;
        if (this.accept("else")) {
          alternative = [];
          this.expect("{");
          while (!this.accept("}")) {
            if (!this.peek()) this.fail("missing '}'", line);
            alternative.push(this.statement());
          }
        }
        return { kind: "if", condition, body, alternative, hints, line };
      }
      return { kind: "while", condition, body, hints, line };
    }
    if (this.accept("return")) {
      if (this.accept(";")) return { kind: "return", hints, line };
      const pair = this.peek()?.value==="(" && this.tokens[this.at+1]?.value==="struct";
      const value = pair ? this.structPairReturn() : this.expression(); this.expect(";");
      return { kind: "return", value, hints, line };
    }
    return this.simpleStatement(hints, line, ";");
  }
  private simpleStatement(hints: Hints, line: number, end: ";" | ")"): ForInitializer {
    const increment = this.accept("++");
    if (increment || this.accept("--")) {
      const dest = this.mutableIdent(), target = this.memorySuffix(dest); this.expect(end);
      return { kind: "inc", dest, target, op: increment ? "inc" : "dec", hints, line };
    }
    const declarationType = this.peek()?.value;
    const declare = !!declarationType && ["int8_t","uint8_t","int16_t","uint16_t","int32_t","uint32_t"].includes(declarationType);
    if (declare) this.take();
    const star = this.accept("*");
    const indirect = !declare && star;
    const declaredType = declare && star ? declarationType + " *" : declarationType;
    const dest = this.mutableIdent();
    if (declare && [",", end].includes(this.peek()?.value ?? "")) {
      const names = [dest];
      while (this.accept(",")) names.push(this.mutableIdent());
      this.expect(end);
      if(star&&names.length!==1)this.fail("pointer declarations require one name",line);
      return { kind: "declare", names, declType: declaredType!, hints, line };
    }
    if (!declare && !indirect && this.accept("(")) {
      const args: Expr[] = [];
      if (!this.accept(")")) {
        do { args.push(this.expression()); } while (this.accept(","));
        this.expect(")");
      }
      this.expect(end);
      return { kind: "call", value: { kind: "call", name: dest, args }, hints, line };
    }
    const target = this.memorySuffix(dest);
    if (target && (declare || indirect)) this.fail("invalid declaration or indirect store to memory field", line);
    const indirectPost=indirect&&["++","--"].includes(this.peek()?.value??"") ?
      (this.take()!.value==="++"?"inc":"dec") : undefined;
    if (!declare && !indirect && !target && ["++", "--"].includes(this.peek()?.value ?? "")) {
      // Standalone postfix updates discard their value, so they share the
      // prefix statement AST. Embedded postfix updates are not normalized.
      const op = this.take()!.value === "++" ? "inc" : "dec";
      this.expect(end);
      return {kind:"inc",dest,target,op,hints,line};
    }
    if (!declare && !indirect && ["+=", "-=", "*=", "&=", "|=", "^=", "<<=", ">>="].includes(this.peek()?.value ?? "")) {
      const op = this.take()!.value as CompoundOp;
      const value = this.expression(); this.expect(end);
      return { kind: "compound", dest, target, op, value, hints, line };
    }
    this.expect("=");
    const value = this.expression(); this.expect(end);
    if(indirectPost)return {kind:"assign",dest,value,declare,indirect,indirectPost,hints,line};
    return { kind: "assign", dest, value, declare, declType: declare ? declaredType : undefined, indirect, target, hints, line };
  }
  parse(): Stmt[] {
    const out: Stmt[] = []; while (this.peek()) out.push(this.statement());
    // The evaluated update is accepted only as an entire scalar RHS,
    // indirect-store RHS, or return value. Other expression contexts need
    // explicit sequencing/effect planning before lowering them safely.
    const hasPost=(node:unknown):boolean=>!!node&&typeof node==="object"&&
      ((node as {kind?:string}).kind==="post-deref"||Object.values(node).some(hasPost));
    const validate=(stmt:Stmt):void=>{
      if(stmt.kind==="assign") {
        if(stmt.value.kind==="post-deref"&&stmt.value.field&&stmt.indirect)
          this.fail("pointer-field post-dereference requires a scalar RHS or return value",stmt.line);
        if(hasPost(stmt.target)||hasPost(stmt.value)&&stmt.value.kind!=="post-deref"||
           stmt.value.kind==="post-deref"&&stmt.target)
          this.fail("post-dereference requires an entire scalar or indirect-store RHS",stmt.line);
      } else if(stmt.kind==="return") {
        if(hasPost(stmt.value)&&stmt.value?.kind!=="post-deref")
          this.fail("post-dereference requires an entire return value",stmt.line);
      } else if(stmt.kind==="for") {
        if(hasPost(stmt.condition))this.fail("post-dereference in a condition is not supported",stmt.line);
        if(stmt.initializer)validate(stmt.initializer);
        if(stmt.step)validate(stmt.step);
      } else if(stmt.kind==="if"||stmt.kind==="while"||stmt.kind==="do") {
        if(hasPost(stmt.condition))this.fail("post-dereference in a condition is not supported",stmt.line);
        if(stmt.kind==="if")stmt.alternative?.forEach(validate);
      } else if(stmt.kind==="switch") {
        if(hasPost(stmt.value))this.fail("post-dereference in a switch is not supported",stmt.line);
        stmt.cases.forEach(candidate=>candidate.body.forEach(validate));
      } else if(stmt.kind!=="block"&&hasPost(stmt))
        this.fail("post-dereference requires an entire scalar RHS or return value",stmt.line);
      if("body" in stmt)stmt.body.forEach(validate);
    };
    out.forEach(validate);return out;
  }
}

export function parseC(source: string, line: number, file: string, enumConstants: ReadonlyMap<string,number>): Stmt[] {
  return new Parser(lex(source, line, file), file, line, enumConstants).parse();
}
