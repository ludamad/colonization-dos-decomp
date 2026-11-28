// Typed C89 constant evaluation at verified non-callable assignment
// endpoints. Never normalize typed literals in an address, condition,
// compound update, opaque expression, or unallocated C declaration.
import type { Stmt } from "./c-ast.ts";
import type { CompileCtx } from "./context.ts";
import { containsTypedIntegerLiteral, convertTypedConstant, type ConstantDestination } from "./c-typed-constant-endpoint.ts";

type Destination = {
  readonly type: ConstantDestination;
  readonly writable: boolean;
  readonly requiresDirectDS?: true;
};

export function normalizeRegionTypedConstants(ast:Stmt[],ctx:CompileCtx,file:string):void {
  const region=ctx.codeRegion;
  if(!region)throw new Error("region typed constants require a non-callable code region");

  // The actual existing region lowerers own these exact storage endpoints.
  // Narrow byte assignments, wide DS stores, arbitrary addresses and calls
  // have not acquired typed-constant rules merely by parsing a C89 literal.
  const destination=(name:string):Destination|undefined=>{
    const scalar=region.regBindings.find(binding=>binding.name===name);
    if(scalar)return scalar.type==="uint16"?{type:scalar.type,writable:scalar.mode!=="in"}:undefined;
    const wide=region.wideBindings.find(binding=>binding.name===name);
    if(wide)return {type:wide.type,writable:wide.mode!=="in"};
    const global=ctx.memIndex.get(name);
    if(!global||global.addressSpace!==undefined||
       global.addr===undefined||!Number.isInteger(global.addr)||global.addr<0||global.addr>0xfffe||
       global.type!=="int16"&&global.type!=="uint16")return undefined;
    return {type:global.type,writable:true,requiresDirectDS:true};
  };
  // Preserve existing low-word schedules in unsupported expression
  // contexts. Direct assignments inspect the RHS itself so a C89 long
  // literal such as -32768 also receives the actual destination conversion.
  const regionWordDestination=(name:string):boolean=>{
    const dest=destination(name);
    return !!dest&&(!dest.requiresDirectDS||region.dsContract==="direct")&&
      (dest.type==="uint16"||dest.type==="int16");
  };
  const contains=(node:unknown)=>containsTypedIntegerLiteral(node,{regionWordDestination});
  const fail=(stmt:Stmt,message:string):never=>{
    throw new Error(`${file}:${stmt.line}: inline C region: ${message}`);
  };
  const reject=(stmt:Stmt):never=>fail(stmt,
    "signed word literal out of range or typed integer literal requires a checked direct region scalar assignment");

  const normalize=(stmt:Stmt):void=>{
    if(stmt.kind==="assign"&&!stmt.declare&&!stmt.declType&&!stmt.target&&!stmt.indirect&&!stmt.indirectPost&&contains(stmt.value)) {
      const dest=destination(stmt.dest);
      if(!dest)return reject(stmt);
      if(!dest.writable)return fail(stmt,`in binding '${stmt.dest}' is read-only`);
      if(dest.requiresDirectDS&&region.dsContract!=="direct")return fail(stmt,"DS scalar assignment requires ds-contract=direct");
      try {
        const converted=convertTypedConstant(stmt.value,dest.type,stmt.hints);
        // Only this validated assignment sink sees the normalized number.
        // All remaining instruction-selection hints and contracts are still
        // checked by the ordinary region lowerer. The value is exactly
        // representable in JS for every supported fixed-width destination.
        stmt.value={kind:"number",value:Number(converted.value),sourceIntegerType:converted.type};
      } catch(error) {return fail(stmt,error instanceof Error?error.message:String(error));}
      return;
    }
    if(stmt.kind==="if") {
      if(contains(stmt.condition))return reject(stmt);
      stmt.body.forEach(normalize);stmt.alternative?.forEach(normalize);return;
    }
    if(stmt.kind==="while"||stmt.kind==="do") {
      if(contains(stmt.condition))return reject(stmt);
      stmt.body.forEach(normalize);return;
    }
    if(stmt.kind==="block") {stmt.body.forEach(normalize);return;}
    if(contains(stmt))reject(stmt);
  };
  ast.forEach(normalize);
}
