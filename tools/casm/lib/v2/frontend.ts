// C subset parser. Source hints are attached here, but interpreted only by
// their owning passes.
import { parseIntegerLiteral, type CIntegerLiteral } from "../c-types.ts";
import { failV2, type SourceSpan } from "./diagnostics.ts";
import { HintTable, parseHintPayload, type HintTargetKind, type ParsedHint } from "./hints.ts";
import {
  INT8_TYPE, UINT8_TYPE, INT16_TYPE, UINT16_TYPE, INT32_TYPE, UINT32_TYPE, VOID_TYPE,
  makePtrType, makeFunctionPtrType, makeStructType, typeWidthBytes,
  type AstBinaryOp, type AstCompoundOp, type AstExpr, type AstFunction,
  type AstLValue, type AstParam, type AstStmt, type AstSwitchCase, type AstUnaryOp, type V2Type,
} from "./ir.ts";

export interface ParsedCUnit {
  readonly func: AstFunction;
  readonly hints: HintTable;
}

type Token = {
  text: string;
  kind: "ident" | "number" | "char" | "symbol" | "eof";
  span: SourceSpan;
  hints: ParsedHint[];
};

function parseError(span: SourceSpan, message: string, code = "PARSE_SYNTAX"): never {
  return failV2({ pass: "parse", code, message, span });
}

function lex(source: string, file: string): Token[] {
  let offset = 0, line = 1, column = 1;
  const tokens: Token[] = [];
  let hints: ParsedHint[] = [];
  const advance = (length: number) => {
    for (let i = 0; i < length; i++) {
      const c = source[offset++];
      if (c === "\r" || (c === "\n" && source[offset - 2] !== "\r")) {
        line++; column = 1;
      } else if (c !== "\n") column++;
    }
  };
  while (offset < source.length) {
    const rest = source.slice(offset);
    const startLine = line, startColumn = column;
    const span = (): SourceSpan => ({ file, line: startLine, column: startColumn, endLine: line, endColumn: column });
    const space = /^\s+/.exec(rest);
    if (space) { advance(space[0].length); continue; }
    if (rest.startsWith("//")) {
      advance(/^\/\/[^\r\n]*/.exec(rest)![0].length); continue;
    }
    if (rest.startsWith("/*")) {
      const end = rest.indexOf("*/", 2);
      if (end < 0) parseError(span(), "unterminated block comment");
      advance(end + 2);
      const payload = /^\s*@casm\b([\s\S]*)$/.exec(rest.slice(2, end));
      if (payload) hints.push(...parseHintPayload(payload[1], span()));
      continue;
    }
    let kind: Token["kind"], text: string;
    const ident = /^[A-Za-z_][A-Za-z_0-9]*/.exec(rest);
    const number = /^\d[A-Za-z_0-9]*/.exec(rest);
    if (ident) { kind = "ident"; text = ident[0]; }
    else if (number) { kind = "number"; text = number[0]; }
    else if (rest.startsWith("'")) {
      const char = /^'(?:\\[^\r\n]|[^'\\\r\n])'/.exec(rest);
      if (!char) parseError(span(), "invalid character literal");
      kind = "char"; text = char[0];
    } else {
      const symbol = /^(?:<<=|>>=|\+\+|--|\+=|-=|&=|\|=|\^=|\*=|\/=|%=|->|<<|>>|<=|>=|==|!=|&&|\|\||[(){}\[\];,.:?=+*\/\-%~!&|^<>])/.exec(rest);
      if (!symbol) parseError(span(), `unexpected character '${rest[0]}'`);
      kind = "symbol"; text = symbol[0];
    }
    advance(text.length);
    tokens.push({ text, kind, span: span(), hints });
    hints = [];
  }
  tokens.push({ text: "<eof>", kind: "eof", span: { file, line, column, endLine: line, endColumn: column }, hints });
  return tokens;
}

const types = new Set([
  "void", "int8_t", "uint8_t", "int16_t", "uint16_t", "intptr_t", "uintptr_t", "far_uintptr_t", "int", "short", "unsigned", "signed", "const",
  "long", "int32_t", "uint32_t", "int64_t", "uint64_t", "struct", "union", "enum", "float", "double", "char",
  "volatile", "_Bool", "bool",
]);
const keywords = new Set([...types, "typedef", "if", "else", "while", "do", "for", "break", "continue", "return", "switch", "case", "default", "goto", "sizeof", "far", "__far"]);
const precedence: Readonly<Record<string, number>> = {
  "||": 1, "&&": 2, "|": 3, "^": 4, "&": 5, "==": 6, "!=": 6,
  "<": 7, "<=": 7, ">": 7, ">=": 7, "<<": 8, ">>": 8,
  "+": 9, "-": 9, "*": 10, "/": 10, "%": 10,
};
const compoundOps = new Set(["+=", "-=", "*=", "&=", "|=", "^=", "<<=", ">>="]);

function joinSpan(start: SourceSpan, end: SourceSpan): SourceSpan {
  return { ...start, endLine: end.endLine, endColumn: end.endColumn };
}

class Parser {
  private pos = 0;
  private nextId = 1;
  readonly hints = new HintTable();
  private readonly tokens: Token[];
  constructor(tokens: Token[]) { this.tokens = tokens; }

  private get token(): Token { return this.tokens[this.pos]; }
  private at(text: string): boolean { return this.token.text === text; }
  private takeHints(): ParsedHint[] { return this.token.hints.splice(0); }
  private take(): Token {
    const token = this.token;
    if (token.hints.length) parseError(token.hints[0].span, "@casm hint has no following AST node", "PARSE_UNATTACHED_HINT");
    if (token.kind !== "eof") this.pos++;
    return token;
  }
  private expect(text: string): Token {
    if (!this.at(text)) {
      if (this.token.hints.length) parseError(this.token.hints[0].span, "@casm hint has no following AST node", "PARSE_UNATTACHED_HINT");
      parseError(this.token.span, `expected '${text}', found '${this.token.text}'`);
    }
    return this.take();
  }
  private match(text: string): boolean { if (!this.at(text)) return false; this.take(); return true; }
  private name(): string {
    if (this.token.kind !== "ident" || keywords.has(this.token.text)) parseError(this.token.span, "expected identifier");
    return this.take().text;
  }
  private node(start: SourceSpan) {
    return { id: this.nextId++, span: joinSpan(start, this.tokens[this.pos - 1].span) };
  }
  private attach<T extends { id: number }>(node: T, kind: HintTargetKind, hints: readonly ParsedHint[]): T {
    this.hints.attach(kind, node.id, hints);
    return node;
  }

  // These call forms describe the actual call or intrinsic operation, not
  // the surrounding discarded expression or return statement. Preserve all
  // other statement-level hints and apply ordinary duplicate checking.
  private callStatementHints(expr: AstExpr | undefined, hints: readonly ParsedHint[]): ParsedHint[] {
    if (expr?.kind !== "call") return [...hints];
    const callHints = hints.filter(h =>
      (h.key === "form" && (h.value === "reset-sp" || h.value === "sub-zero" || h.value === "no-cld" || h.value === "unroll" || h.value === "unroll-no-cld" ||
        h.value === "shared-call-keep-sp" || h.value === "shared-call-reset-sp" ||
        (expr.callee === "dos_es_store16" && (h.value === "inc" || h.value === "dec")))) ||
      (h.key === "seg" && h.value === "reuse"));
    this.attach(expr, "expr", callHints);
    return hints.filter(h => !callHints.includes(h));
  }

  private typeSpecifiers(): { type: V2Type; isConst: boolean; start: SourceSpan } {
    const start = this.token.span;
    const unsupported = (): never => parseError(start, "unsupported C type", "PARSE_UNSUPPORTED_TYPE");
    const isConst = this.match("const");
    let type: V2Type;
    switch (this.take().text) {
      case "void": type = VOID_TYPE; break;
      case "int8_t": type = INT8_TYPE; break;
      case "uint8_t": type = UINT8_TYPE; break;
      case "int16_t": case "intptr_t": case "int": type = INT16_TYPE; break;
      case "uint16_t": case "uintptr_t": type = UINT16_TYPE; break;
      case "int32_t": type = INT32_TYPE; break;
      case "uint32_t": case "far_uintptr_t": type = UINT32_TYPE; break;
      case "long": this.match("int"); type = INT32_TYPE; break;
      case "struct": type = makeStructType(this.name()); break;
      case "char": type = INT8_TYPE; break;
      case "short": this.match("int"); type = { kind: "int", intType: "short" }; break;
      case "signed":
        if (this.match("char")) type = INT8_TYPE;
        else if (this.match("short")) { this.match("int"); type = { kind: "int", intType: "short" }; }
        else if (this.match("long")) { this.match("int"); type = INT32_TYPE; }
        else { this.match("int"); type = INT16_TYPE; }
        break;
      case "unsigned":
        if (this.match("char")) type = UINT8_TYPE;
        else if (this.match("short")) { this.match("int"); type = { kind: "int", intType: "unsigned-short" }; }
        else if (this.match("long")) { this.match("int"); type = UINT32_TYPE; }
        else { this.match("int"); type = UINT16_TYPE; }
        break;
      default: return unsupported();
    }
    return { type, isConst, start };
  }

  private declaratorType({ type, isConst, start }: ReturnType<Parser["typeSpecifiers"]>): V2Type {
    const unsupported = (): never => parseError(start, "unsupported C type", "PARSE_UNSUPPORTED_TYPE");
    const isFar = this.match("far") || this.match("__far");
    if (this.match("*")) {
      if (this.at("*") || this.at("const") || this.at("far") || this.at("__far")) return unsupported();
      return makePtrType(type, isConst, isFar ? "far" : "ds");
    }
    if (isConst || isFar || ["float", "double", "long"].includes(this.token.text)) return unsupported();
    return type;
  }

  private namedDeclarator(spec: ReturnType<Parser["typeSpecifiers"]>): {type: V2Type; name: string} {
    let retType = spec.type;
    let retIsConst = spec.isConst;
    let consumedRetPtr = false;
    if (this.at("*") || ((this.at("far") || this.at("__far")) && this.tokens[this.pos + 1]?.text === "*")) {
      const retIsFar = this.match("far") || this.match("__far");
      this.expect("*");
      retType = makePtrType(retType, retIsConst, retIsFar ? "far" : "ds");
      retIsConst = false;
      consumedRetPtr = true;
    }
    if (!this.at("(")) {
      if (consumedRetPtr) {
        if (this.at("*") || this.at("const") || this.at("far") || this.at("__far")) {
          failV2({ pass: "parse", code: "PARSE_UNSUPPORTED_TYPE", message: "unsupported type in CASM v2", span: spec.start });
        }
        return { type: retType, name: this.name() };
      }
      return {type:this.declaratorType(spec),name:this.name()};
    }
    this.expect("(");
    let far = false;
    let calleeCleanup = false;
    while (true) {
      if (!far && (this.match("far") || this.match("__far"))) far = true;
      else if (!calleeCleanup && (this.match("pascal") || this.match("__pascal"))) calleeCleanup = true;
      else break;
    }
    this.expect("*"); const name = this.name(); this.expect(")"); this.expect("(");
    const params: V2Type[] = [];
    if (this.at("void") && this.tokens[this.pos+1]?.text === ")") this.take();
    else if (!this.at(")")) do {
      const type = this.type();
      if (typeWidthBytes(type) === 0) parseError(spec.start,"invalid function pointer parameter type");
      params.push(type);
      if (this.token.kind === "ident" && !keywords.has(this.token.text)) this.name();
    } while (this.match(","));
    this.expect(")");
    if (retIsConst || retType.kind === "struct") parseError(spec.start,"unsupported function pointer result type");
    return {type:makeFunctionPtrType(retType,params,far,calleeCleanup),name};
  }

  private type(): V2Type { return this.declaratorType(this.typeSpecifiers()); }

  parse(): AstFunction {
    while (this.match("typedef")) {
      const span = this.token.span;
      const type = this.type();
      const alias = this.take().text;
      const valid = type.kind === "int" && (
        (alias === "int8_t" && type.intType === "signed-char") ||
        (alias === "uint8_t" && type.intType === "unsigned-char") ||
        (alias === "int16_t" && ["int", "short"].includes(type.intType)) ||
        (alias === "uint16_t" && ["unsigned-int", "unsigned-short"].includes(type.intType)) ||
        (alias === "int32_t" && type.intType === "long") ||
        (alias === "uint32_t" && type.intType === "unsigned-long"));
      if (!valid) parseError(span, "unsupported typedef", "PARSE_UNSUPPORTED_TYPE");
      this.expect(";");
    }
    const hints = this.takeHints(), start = this.token.span, id = this.nextId++;
    const returnType = this.type(), name = this.name();
    this.expect("(");
    const params: AstParam[] = [];
    if (this.at("void") && this.tokens[this.pos + 1]?.text === ")") this.take();
    else if (!this.at(")")) {
      do {
        const ph = this.takeHints(), ps = this.token.span;
        const {type,name} = this.namedDeclarator(this.typeSpecifiers());
        params.push(this.attach({ ...this.node(ps), type, name }, "decl", ph));
      } while (this.match(","));
    }
    this.expect(")"); this.expect("{");
    const body = this.statementList();
    this.expect("}");
    const func = this.attach({ id, span: joinSpan(start, this.tokens[this.pos - 1].span), returnType, name, params, body }, "function", hints);
    this.expect("<eof>");
    return func;
  }

  private statementList(): AstStmt[] {
    const body: AstStmt[] = [];
    while (!this.at("}")) {
      if (this.token.kind === "eof") this.expect("}");
      body.push(...this.statement());
    }
    return body;
  }

  // Preserve explicit block nodes (and their IDs) inside control bodies.
  private body(): AstStmt[] {
    const body = this.statement();
    while (body[body.length - 1].kind === "label") body.push(...this.statement());
    return body;
  }

  private statement(): AstStmt[] {
    const hints = this.takeHints(), start = this.token.span;
    let stmt: AstStmt;
    let target: HintTargetKind = "stmt";
    if (this.match("{")) {
      const body = this.statementList(); this.expect("}");
      stmt = { kind: "block", ...this.node(start), body };
    } else if (this.match("if")) {
      const condition = this.condition();
      const thenBody = this.body();
      const elseBody = this.match("else") ? this.body() : undefined;
      stmt = { kind: "if", ...this.node(start), condition, thenBody, elseBody }; target = "control";
    } else if (this.match("while")) {
      const condition = this.condition(), body = this.body();
      stmt = { kind: "while", ...this.node(start), condition, body }; target = "control";
    } else if (this.match("do")) {
      const body = this.body(); this.expect("while");
      const condition = this.condition(); this.expect(";");
      stmt = { kind: "do-while", ...this.node(start), body, condition }; target = "control";
    } else if (this.match("for")) {
      this.expect("(");
      const init = this.at(";") ? undefined : this.clause(";", true);
      this.expect(";");
      const condition = this.at(";") ? undefined : this.expression();
      this.expect(";");
      const step = this.at(")") ? undefined : this.clause(")", false);
      this.expect(")");
      const body = this.body();
      stmt = { kind: "for", ...this.node(start), init, condition, step, body }; target = "control";
    } else if (this.match("switch")) {
      const value = this.condition();
      this.expect("{");
      const cases: AstSwitchCase[] = [];
      while (!this.at("}")) {
        const caseStart = this.token.span;
        let value: number | undefined, expr: AstExpr | undefined;
        if (this.match("case")) {
          const constant = this.expression();
          if (constant.kind === "int-lit") value = constant.value;
          else expr = constant;
        } else this.expect("default");
        this.expect(":");
        const body: AstStmt[] = [];
        while (!this.at("case") && !this.at("default") && !this.at("}")) {
          if (this.token.kind === "eof") this.expect("}");
          body.push(...this.statement());
        }
        cases.push({ value, ...(expr ? { expr } : {}), body, span: joinSpan(caseStart, this.tokens[this.pos - 1].span) });
      }
      this.expect("}");
      stmt = { kind: "switch", ...this.node(start), value, cases }; target = "control";
    } else if (this.match("goto")) {
      const target = this.name(); this.expect(";");
      stmt = { kind: "goto", ...this.node(start), target };
    } else if (this.token.kind === "ident" && this.tokens[this.pos + 1]?.text === ":") {
      const name = this.name(); this.expect(":");
      stmt = { kind: "label", ...this.node(start), name };
    } else if (this.at("break") || this.at("continue")) {
      const kind = this.take().text as "break" | "continue"; this.expect(";");
      stmt = { kind, ...this.node(start) };
    } else if (this.match("return")) {
      const value = this.at(";") ? undefined : this.expression(); this.expect(";");
      stmt = { kind: "return", ...this.node(start), value };
    } else if (this.match(";")) {
      stmt = { kind: "block", ...this.node(start), body: [] };
    } else {
      return this.simpleStatement(start, hints, ";", true, true);
    }
    return [this.attach(stmt, target, stmt.kind === "return" ? this.callStatementHints(stmt.value, hints) : hints)];
  }

  private condition(): AstExpr { this.expect("("); const expr = this.expression(); this.expect(")"); return expr; }
  private clause(end: string, allowDecl: boolean): AstStmt {
    const start = this.token.span;
    const stmts = this.simpleStatement(start, this.takeHints(), end, allowDecl, false);
    // The for-init AST has one slot; HIR lowers this synthetic block in
    // the loop's scope so the declarators remain visible to condition/step.
    return stmts.length === 1 ? stmts[0] : { kind: "block", ...this.node(start), body: stmts };
  }

  private simpleStatement(start: SourceSpan, hints: ParsedHint[], end: string, allowDecl: boolean, consumeEnd: boolean): AstStmt[] {
    const finish = () => {
      if (consumeEnd) this.expect(end);
      else if (!this.at(end)) parseError(this.token.span, `expected '${end}'`);
    };
    if (allowDecl && (types.has(this.token.text) || (this.token.kind === "ident" && this.tokens[this.pos + 1]?.kind === "ident"))) {
      const spec = this.typeSpecifiers();
      const decls: AstStmt[] = [];
      let declStart = start, declHints = hints;
      do {
        const {type,name} = this.namedDeclarator(spec);
        let arrayCount: number | undefined;
        if (this.match("[")) {
          const count = this.primary();
          if (count.kind !== "int-lit" || count.value <= 0) parseError(count.span, "array size must be a positive integer constant");
          arrayCount = count.value;
          this.expect("]");
          if (this.at("=")) parseError(this.token.span, "array initialization is not supported");
        }
        const init = this.match("=") ? this.expression() : undefined;
        decls.push(this.attach({ kind: "decl", ...this.node(declStart), type, name, init,
          ...(arrayCount === undefined ? {} : { arrayCount }) }, "decl", declHints));
        if (!this.match(",")) break;
        declStart = this.token.span;
        declHints = this.takeHints();
      } while (true);
      finish();
      return decls;
    }
    const expr = this.expression();
    finish();
    const node = { id: expr.id, span: joinSpan(start, this.tokens[this.pos - 1].span) };
    let stmt: AstStmt;
    // Preserve statement-level nodes and hint targets for discarded results.
    switch (expr.kind) {
      case "assign-expr": stmt = { ...expr, ...node, kind: "assign" }; break;
      case "compound-expr": stmt = { ...expr, ...node, kind: "compound" }; break;
      case "update-expr": stmt = { ...expr, ...node, kind: "update" }; break;
      default: stmt = { kind: "expr-stmt", ...this.node(start), expr }; break;
    }
    return [this.attach(stmt, "stmt", stmt.kind === "expr-stmt" ? this.callStatementHints(stmt.expr, hints) : hints)];
  }

  private lvalue(expr: AstExpr): AstLValue {
    if (expr.kind === "var" || expr.kind === "deref" || expr.kind === "index" || expr.kind === "member" || expr.kind === "post-deref") return expr;
    return parseError(expr.span, "expected assignable expression");
  }

  private expression(min = 1, allowAssignment = true): AstExpr {
    // At an expression boundary a hint describes the complete expression,
    // not merely its first primary. Recursive RHS boundaries work likewise.
    const hints = this.takeHints();
    let left = this.unary();
    while ((precedence[this.token.text] ?? 0) >= min) {
      const op = this.take();
      const right = this.expression(precedence[op.text] + 1);
      left = { kind: "binary", ...this.node(left.span), op: op.text as AstBinaryOp, left, right };
    }
    if (min === 1 && this.match("?")) {
      const thenExpr = this.expression();
      this.expect(":");
      const elseExpr = this.expression(1, false);
      left = { kind: "ternary", ...this.node(left.span), condition: left, thenExpr, elseExpr };
    }
    if (min === 1 && allowAssignment) {
      if (this.match("=")) {
        const target = this.lvalue(left), value = this.expression();
        left = { kind: "assign-expr", ...this.node(left.span), target, value };
      } else if (compoundOps.has(this.token.text)) {
        const op = this.take().text as AstCompoundOp, target = this.lvalue(left), value = this.expression();
        left = { kind: "compound-expr", ...this.node(left.span), op, target, value };
      } else if (["/=", "%="].includes(this.token.text)) {
        parseError(this.token.span, `unsupported operator '${this.token.text}'`, "PARSE_UNSUPPORTED_OP");
      }
    }
    return this.attach(left, "expr", hints);
  }

  private unary(): AstExpr {
    const hints = this.takeHints(), start = this.token.span;
    let expr: AstExpr;
    if (this.at("++") || this.at("--")) {
      const op = this.take().text === "++" ? "inc" : "dec", target = this.lvalue(this.unary());
      expr = { kind: "update-expr", ...this.node(start), op, target, prefix: true };
    } else if (this.match("+")) {
      // The AST has no unary-plus tag; OR with integer zero implements
      // integer promotion without admitting a pointer operand.
      const operand = this.unary();
      const zero: AstExpr = { kind: "int-lit", id: this.nextId++, span: start, value: 0, intType: "int" };
      expr = { kind: "binary", ...this.node(start), op: "|", left: zero, right: operand };
    } else if (["-", "~", "!"].includes(this.token.text)) {
      const op = this.take().text as AstUnaryOp, operand = this.unary();
      expr = { kind: "unary", ...this.node(start), op, operand };
    } else if (this.match("*")) {
      const pointer = this.unary();
      expr = { kind: "deref", ...this.node(start), pointer };
    } else if (this.match("&")) {
      const target = this.lvalue(this.unary());
      expr = { kind: "addr-of", ...this.node(start), target };
    } else if (this.at("(") && types.has(this.tokens[this.pos + 1]?.text)) {
      this.take(); const targetType = this.type(); this.expect(")");
      const operand = this.unary(); expr = { kind: "cast", ...this.node(start), targetType, operand };
    } else {
      expr = this.primary();
      while (true) {
        if (this.match("[")) {
          const index = this.expression(); this.expect("]");
          expr = { kind: "index", ...this.node(start), base: expr, index };
        } else if (this.at(".") || this.at("->")) {
          const viaPointer = this.take().text === "->";
          const field = this.name();
          expr = { kind: "member", ...this.node(start), base: expr, field, viaPointer };
        } else if (this.match("(")) {
          const args: AstExpr[] = [];
          if (!this.at(")")) do { args.push(this.expression()); } while (this.match(","));
          this.expect(")");
          expr = {kind:"call",...this.node(start),callee:"<indirect>",target:expr.kind === "deref" ? expr.pointer : expr,args};
        } else if (this.at("++") || this.at("--")) {
          const op = this.take().text === "++" ? "inc" : "dec";
          expr = { kind: "update-expr", ...this.node(start), op, target: this.lvalue(expr), prefix: false };
        } else break;
      }
    }
    return this.attach(expr, "expr", hints);
  }

  private primary(): AstExpr {
    const start = this.token.span;
    if (this.match("(")) {
      const expr = this.expression(); this.expect(")");
      return { ...expr, span: joinSpan(start, this.tokens[this.pos - 1].span) };
    }
    const token = this.take();
    if (token.kind === "number") {
      let parsed: CIntegerLiteral;
      try { parsed = parseIntegerLiteral(token.text); }
      catch (error) {
        const message = String(error);
        return parseError(token.span, message, message.includes("outside 32-bit range") ? "PARSE_WIDE_LITERAL" : "PARSE_LITERAL");
      }
      return { kind: "int-lit", ...this.node(start), value: Number(parsed.value), intType: parsed.type };
    }
    if (token.kind === "char") {
      const char = token.text.slice(1, -1);
      const escapes: Record<string, number> = { "\\0": 0, "\\n": 10, "\\r": 13, "\\t": 9, "\\\\": 92, "\\'": 39, '\\"': 34 };
      const value = char.startsWith("\\") ? escapes[char] : char.charCodeAt(0);
      if (value === undefined || value > 127) parseError(token.span, "unsupported ASCII character literal", "PARSE_LITERAL");
      return { kind: "int-lit", ...this.node(start), value, intType: "int" };
    }
    if (token.kind === "ident" && !keywords.has(token.text)) {
      if (this.match("(")) {
        const args: AstExpr[] = [];
        if (!this.at(")")) { do { args.push(this.expression()); } while (this.match(",")); }
        this.expect(")");
        return { kind: "call", ...this.node(start), callee: token.text, args };
      }
      return { kind: "var", ...this.node(start), name: token.text };
    }
    return parseError(token.span, `expected expression, found '${token.text}'`);
  }
}

export function parseV2Function(source: string, fileName = "<v2>"): ParsedCUnit {
  const parser = new Parser(lex(source, fileName));
  const func = parser.parse();
  return { func, hints: parser.hints };
}

/** Decode a prototyped abstract function-pointer type from CASM metadata. */
export function parseFunctionPointerType(spelling: string): V2Type | undefined {
  const star = /\(\s*(?:(?:far|__far|pascal|__pascal)\s+)*\*\s*\)/;
  if (!star.test(spelling)) return undefined;
  const named = spelling.replace(star, m=>m.slice(0,-1).trimEnd()+" __callback)");
  return parseV2Function(`void __type(${named}) {}`).func.params[0].type;
}

/** Parse a named function-pointer declaration from frame metadata. */
export function parseFunctionPointerDeclaration(declaration: string): AstParam | undefined {
  if (!/\(\s*(?:(?:far|__far|pascal|__pascal)\s+)*\*\s*[A-Za-z_]\w*\s*\)\s*\(/.test(declaration)) return undefined;
  const param = parseV2Function(`void __type(${declaration}) {}`).func.params[0];
  if (param?.type.kind !== "ptr" || !param.type.signature) throw new Error("invalid function pointer declaration");
  return param;
}
