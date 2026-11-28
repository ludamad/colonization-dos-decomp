// Non-callable register-pair frontend. Physical lanes are supplied by typed
// region metadata, not inferred from a callable ABI or from assembly text.
import type { Expr, Stmt } from "./c-ast.ts";
import { planRegionWideShift, type RegionWideLane } from "./c-region-wide-shift.ts";

export interface RegionWideRegisterBinding {
  readonly name: string;
  readonly type: "uint32";
  readonly highRegister: RegionWideLane;
  readonly lowRegister: RegionWideLane;
  readonly mode: "in"|"out"|"inout";
}
export interface RegionWideRegistersOptions {
  readonly bindings: readonly RegionWideRegisterBinding[];
  readonly scalarBindings: readonly {readonly name:string;readonly register:string}[];
  /** Share with RegionRegisters so condition/loop joins need no new flow state. */
  readonly assigned: Set<string>;
  readonly flagsDead: boolean;
  /** Resolve collisions with globals, types, intrinsics, and region names. */
  readonly shadowed: (name:string)=>boolean;
  readonly file: string;
}
const LANES:ReadonlySet<string>=new Set(["ax","bx","cx","dx","si","di"]);
const parent=(reg:string)=>/^[abcd][lh]$/.test(reg)?reg[0]+"x":reg;
const hexWord=(n:number)=>"0x"+n.toString(16).toUpperCase().padStart(4,"0");
type Fail=(message:string)=>never;

export class RegionWideRegisters {
  private bindings=new Map<string,RegionWideRegisterBinding>();
  private readonly options:RegionWideRegistersOptions;
  constructor(options:RegionWideRegistersOptions) {
    this.options=options;
    const names=new Set(options.scalarBindings.map(b=>b.name));
    const registers=new Set(options.scalarBindings.map(b=>parent(b.register)));
    for(const b of options.bindings) {
      if(!/^[A-Za-z_]\w*$/.test(b.name)||b.type!=="uint32"||!["in","out","inout"].includes(b.mode)||
         names.has(b.name)||options.shadowed(b.name)||/^dos_/.test(b.name))
        throw new Error(`${options.file}: inline C region: invalid or conflicting wide register binding '${b.name}'`);
      if(!LANES.has(b.highRegister)||!LANES.has(b.lowRegister)||b.highRegister===b.lowRegister||
         registers.has(b.highRegister)||registers.has(b.lowRegister))
        throw new Error(`${options.file}: inline C region: wide register binding aliases another lane or has unsupported registers`);
      names.add(b.name);registers.add(b.highRegister);registers.add(b.lowRegister);
      this.bindings.set(b.name,b);
      if(b.mode!=="out")options.assigned.add(b.name);
    }
  }
  hasBinding(name:string):boolean {return this.bindings.has(name);}
  private fail(stmt:Stmt):Fail {return message=>{throw new Error(`${this.options.file}:${stmt.line}: inline C region: ${message}`);};}
  private read(name:string,fail:Fail):RegionWideRegisterBinding {
    const binding=this.bindings.get(name);
    if(!binding)return fail("wide operation requires a matching typed uint32 register binding");
    if(!this.options.assigned.has(name))return fail(`out binding '${name}' is read before assignment`);
    return binding;
  }
  private requireWritable(binding:RegionWideRegisterBinding,fail:Fail):void {
    if(binding.mode==="in")fail(`in binding '${binding.name}' is read-only`);
  }
  private hints(stmt:Stmt,allowed:readonly string[],fail:Fail):void {
    if(Object.keys(stmt.hints).some(h=>!allowed.includes(h)))
      fail("unsupported wide register binding lowering hint");
  }
  private literal(expr:Expr,fail:Fail):number {
    if(expr.kind==="cast"&&expr.type==="uint32_t"&&expr.value.kind==="number"&&Number.isSafeInteger(expr.value.value))
      return ((expr.value.value%0x100000000)+0x100000000)%0x100000000;
    if(expr.kind==="number"&&Number.isSafeInteger(expr.value)&&expr.value>=0&&expr.value<=0xffffffff)
      return expr.value;
    return fail("wide operation requires an unsigned 32-bit literal or exact uint32_t cast");
  }
  private otherRegisters(binding:RegionWideRegisterBinding):string[] {
    return [...this.options.scalarBindings.map(b=>b.register),...[...this.bindings.values()]
      .filter(b=>b.name!==binding.name).flatMap(b=>[b.highRegister,b.lowRegister])];
  }
  private order(stmt:Stmt,fail:Fail):readonly ["lowRegister"|"highRegister","lowRegister"|"highRegister"] {
    const order=stmt.hints["wide-order"]??"low-high";
    if(order==="low-high")return ["lowRegister","highRegister"];
    if(order==="high-low")return ["highRegister","lowRegister"];
    return fail("wide-order must be low-high or high-low");
  }
  private registerEncoding(stmt:Stmt,key:"move"|"arith",fail:Fail):string {
    const encoding=stmt.hints[key]??"reg";
    if(encoding==="rm")return "";
    if(encoding==="reg")return ".r";
    return fail(`${key} encoding must be reg or rm`);
  }
  private directAssignment(stmt:Stmt,dest:RegionWideRegisterBinding,value:Expr,fail:Fail):string[] {
    if(value.kind==="name") {
      const source=this.read(value.name,fail);
      this.hints(stmt,["move","wide-order"],fail);
      const suffix=this.registerEncoding(stmt,"move",fail);
      return this.order(stmt,fail).map(lane=>`    mov${suffix} ${dest[lane]}, ${source[lane]}`);
    }
    this.hints(stmt,["wide-order"],fail);
    const n=this.literal(value,fail),words={lowRegister:n&0xffff,highRegister:Math.floor(n/65536)};
    return this.order(stmt,fail).map(lane=>`    mov ${dest[lane]}, ${hexWord(words[lane])}`);
  }
  private immediate(n:number,hint:string|undefined,fail:Fail):string {
    const signed=n>=0x8000?n-0x10000:n;
    if(hint==="byte") {
      if(signed< -128||signed>127)return fail("wide immediate byte encoding cannot preserve the word value");
      return "byte "+String(signed);
    }
    if(hint==="word")return "word "+hexWord(n);
    if(hint!==undefined)return fail("wide immediate encoding must be byte or word");
    return hexWord(n);
  }
  private arithmetic(stmt:Stmt,binding:RegionWideRegisterBinding,operator:string,value:Expr|undefined,fail:Fail):string[] {
    const dest=this.read(binding.name,fail);
    if((operator==="<<"||operator===">>")&&value) {
      this.hints(stmt,["shift"],fail);
      if(value.kind!=="number")return fail("wide region shift requires a literal integer count in 0..31");
      try {
        const plan=planRegionWideShift({
          binding:{name:dest.name,type:dest.type,high:dest.highRegister,low:dest.lowRegister,initialized:true,writable:true},
          direction:operator==="<<"?"left":"right",count:value.value,flagsDead:this.options.flagsDead,
          liveRegisters:this.otherRegisters(dest),encoding:stmt.hints.shift as "bit-pairs"|undefined,
        });
        return [...plan.lines];
      } catch(err) {return fail(err instanceof Error?err.message:String(err));}
    }
    if(!this.options.flagsDead)return fail("wide register arithmetic requires flags-contract=dead");
    if((operator==="inc"||operator==="dec")&&!value) {
      operator=operator==="inc"?"+":"-";
      value={kind:"number",value:1};
    }
    const mnemonic=({"+":"add","-":"sub","&":"and","|":"or","^":"xor"} as Record<string,string>)[operator];
    if(!mnemonic||!value)return fail("unsupported wide register arithmetic operation");
    const carry=operator==="+"||operator==="-";
    const highMnemonic=operator==="+"?"adc":operator==="-"?"sbb":mnemonic;
    const order=carry?["lowRegister","highRegister"] as const:this.order(stmt,fail);
    const opcodes={lowRegister:mnemonic,highRegister:highMnemonic};
    if(value.kind==="name") {
      const source=this.read(value.name,fail);
      this.hints(stmt,carry?["arith"]:["arith","wide-order"],fail);
      const suffix=this.registerEncoding(stmt,"arith",fail);
      return order.map(lane=>`    ${opcodes[lane]}${suffix} ${dest[lane]}, ${source[lane]}`);
    }
    this.hints(stmt,carry?["imm-low","imm-high"]:["imm-low","imm-high","wide-order"],fail);
    const n=this.literal(value,fail);
    const words={lowRegister:n&0xffff,highRegister:Math.floor(n/65536)};
    const hints={lowRegister:stmt.hints["imm-low"],highRegister:stmt.hints["imm-high"]};
    return order.map(lane=>`    ${opcodes[lane]} ${dest[lane]}, ${this.immediate(words[lane],hints[lane],fail)}`);
  }
  /** Reject any unsupported expression mentioning a wide binding; do not
   * accidentally let it pass to scalar/memory lowering. */
  private references(value:unknown):boolean {
    if(!value||typeof value!=="object")return false;
    if(Array.isArray(value))return value.some(v=>this.references(v));
    const object=value as Record<string,unknown>;
    return Object.entries(object).some(([key,v])=>
      (["name","dest","pointer","sourceArray"].includes(key)&&typeof v==="string"&&this.hasBinding(v))||
      (key==="names"&&Array.isArray(v)&&v.some(n=>typeof n==="string"&&this.hasBinding(n)))||
      (key!=="hints"&&typeof v==="object"&&this.references(v)));
  }
  lower(stmt:Stmt):string[]|undefined {
    if(!this.bindings.size)return undefined;
    const fail=this.fail(stmt);
    if(stmt.kind==="assign"||stmt.kind==="inc"||stmt.kind==="compound") {
      const dest=this.bindings.get(stmt.dest);
      if(dest) {
        this.requireWritable(dest,fail);
        if(stmt.target||stmt.kind==="assign"&&(stmt.declare||stmt.declType||stmt.indirect||stmt.indirectPost))
          return fail("wide register binding requires a direct undeclared scalar assignment");
        let lines:string[];
        if(stmt.kind==="assign") {
          const value=stmt.value;
          if(value.kind==="binary"&&value.left.kind==="name"&&value.left.name===dest.name)
            lines=this.arithmetic(stmt,dest,value.op,value.right,fail);
          else lines=this.directAssignment(stmt,dest,value,fail);
        } else lines=this.arithmetic(stmt,dest,stmt.kind==="inc"?stmt.op:stmt.op.slice(0,-1),
          stmt.kind==="compound"?stmt.value:undefined,fail);
        this.options.assigned.add(dest.name);
        return lines;
      }
    }
    if(this.references(stmt))return fail("unsupported use of a wide register binding");
    return undefined;
  }
  /** Before scalar predicate lookup, reject names owned by wide bindings. */
  rejectConditionName(name:string,stmt:Stmt):void {
    if(this.hasBinding(name))this.fail(stmt)("wide register binding conditions are not supported");
  }
  finish():void {
    for(const b of this.bindings.values())if(b.mode==="out"&&!this.options.assigned.has(b.name))
      throw new Error(`${this.options.file}: inline C region: out binding '${b.name}' must be assigned`);
  }
}
