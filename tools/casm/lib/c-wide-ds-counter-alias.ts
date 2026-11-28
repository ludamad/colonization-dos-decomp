// A typed aggregate *view* of two existing canonical DS words. This does
// not allocate memory or create a third independent C object. In particular,
// it must not be inserted into the canonical memIndex/trace-name map.
export interface CanonicalDSStorage {
  readonly addr?:number;
  readonly type:string;
  readonly addressSpace?:"far";
  /** Optional exact extent for types not described by primitive metadata. */
  readonly byteSize?:number;
}
export interface WideDSCounterAliasDeclaration {
  readonly name:string;
  readonly type:"uint32";
  readonly lowWord:string;
  readonly highWord:string;
}
export interface CanonicalDSCounterWord {
  readonly name:string;
  readonly addr:number;
  readonly type:"uint16";
  readonly bytes:2;
  readonly byteOffset:0|2;
}
export interface WideDSCounterAlias {
  readonly kind:"ds-counter-view";
  readonly name:string;
  readonly type:"uint32";
  readonly addressSpace:"ds";
  readonly addr:number;
  readonly bytes:4;
  readonly canonicalWords:readonly [CanonicalDSCounterWord,CanonicalDSCounterWord];
  readonly storageIdentity:string;
  readonly ownsStorage:false;
  readonly tracePolicy:"canonical-words";
  /** Ordinary target word-pair accesses are not atomic or synchronized. */
  readonly atomicity:"none";
  readonly nativeRepresentation:"checked-little-endian-union";
}

const reserved=new Set(("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Complex _Generic _Imaginary _Noreturn _Static_assert _Thread_local").split(" "));
function identifier(value:unknown):value is string {
  return typeof value==="string" && /^[A-Za-z_]\w*$/.test(value) &&
    !reserved.has(value) && !/^__(?:.*)|^_[A-Z]/.test(value);
}
function offset(value:unknown):value is number {
  return typeof value==="number" && Number.isInteger(value) && value>=0 && value<=0xfffe;
}
function knownExtent(entry:CanonicalDSStorage):number|undefined {
  if(entry.byteSize!==undefined) {
    if(!Number.isSafeInteger(entry.byteSize)||entry.byteSize<1)
      throw new Error("canonical DS storage has an invalid explicit byte extent");
    return entry.byteSize;
  }
  const scalar=/^(?:u?int)(8|16|32)$/.exec(entry.type);
  if(scalar)return Number(scalar[1])/8;
  const array=/^(?:u?int)(8|16|32)\[(\d+)\]$/.exec(entry.type);
  if(array) {
    const size=Number(array[1])/8*Number(array[2]);
    if(Number.isSafeInteger(size)&&size>0)return size;
  }
  if(/^[A-Za-z_]\w*\*$/.test(entry.type))return entry.addressSpace==="far"?4:2;
  return undefined;
}
function intersects(first:number,firstBytes:number,second:number,secondBytes:number):boolean {
  return first<second+secondBytes&&second<first+firstBytes;
}

/** The canonical storage is passed in read-only. Both names must already
 * identify unsigned 16-bit DS words; adjacency is checked from addresses,
 * never inferred merely from naming convention. Known overlapping third
 * objects and duplicate trace addresses are rejected. Unknown extents
 * outside the view are not treated as evidence of unrelated storage size.
 *
 * Each pair has at most one aggregate alias so the native projection
 * cannot accidentally instantiate two union objects for the same bytes.
 */
export function createWideDSCounterAlias(declaration:WideDSCounterAliasDeclaration,
    canonical:ReadonlyMap<string,CanonicalDSStorage>,
    aliases:ReadonlyMap<string,WideDSCounterAlias>=new Map(),
    reservedSymbols:ReadonlySet<string>=new Set()):WideDSCounterAlias {
  const {name,type,lowWord,highWord}=declaration;
  if(type!=="uint32"||!identifier(name)||!identifier(lowWord)||!identifier(highWord)||
     new Set([name,lowWord,highWord]).size!==3)
    throw new Error("wide DS counter view requires distinct valid names and unsigned 32-bit type");
  if(canonical.has(name)||aliases.has(name)||reservedSymbols.has(name))
    throw new Error("wide DS counter view name conflicts with existing symbol");
  const low=canonical.get(lowWord),high=canonical.get(highWord);
  if(!low||!high||low.type!=="uint16"||high.type!=="uint16"||
     low.addressSpace!==undefined||high.addressSpace!==undefined||
     knownExtent(low)!==2||knownExtent(high)!==2)
    throw new Error("wide DS counter view requires two canonical uint16 DS words");
  const addr=low.addr,end=high.addr;
  if(!offset(addr)||!offset(end)||addr>0xfffc||end!==addr+2)
    throw new Error("wide DS counter view requires consecutive nonwrapping low/high words");
  for(const [otherName,other] of canonical) {
    if(otherName===lowWord||otherName===highWord||other.addr===undefined)continue;
    if(!Number.isSafeInteger(other.addr)||other.addr<0||other.addr>0xffff)continue;
    const size=knownExtent(other);
    // Even an untyped label inside the four-byte view would displace a
    // canonical address/name in trace output. For preceding typed objects
    // with known extents, reject overlap as well.
    if(intersects(addr,4,other.addr,size??1))
      throw new Error(`wide DS counter view conflicts with overlapping canonical storage '${otherName}'`);
  }
  for(const view of aliases.values())
    if(intersects(addr,4,view.addr,view.bytes))
      throw new Error("wide DS counter view overlaps an existing aggregate alias");
  const word=(canonicalName:string,wordAddr:number,byteOffset:0|2):CanonicalDSCounterWord=>
    Object.freeze({name:canonicalName,addr:wordAddr,type:"uint16",bytes:2,byteOffset});
  return Object.freeze({
    kind:"ds-counter-view",name,type,addressSpace:"ds",addr,bytes:4,
    canonicalWords:Object.freeze([word(lowWord,addr,0),word(highWord,end,2)] as const),
    storageIdentity:`ds:0x${addr.toString(16).toUpperCase().padStart(4,"0")}+4`,
    ownsStorage:false,tracePolicy:"canonical-words",atomicity:"none",
    nativeRepresentation:"checked-little-endian-union",
  });
}

function assertView(view:WideDSCounterAlias):void {
  const [low,high]=view.canonicalWords??[];
  if(view.kind!=="ds-counter-view"||view.type!=="uint32"||view.addressSpace!=="ds"||view.bytes!==4||
     view.ownsStorage!==false||view.tracePolicy!=="canonical-words"||view.atomicity!=="none"||
     view.nativeRepresentation!=="checked-little-endian-union"||
     !offset(view.addr)||view.addr>0xfffc||view.canonicalWords?.length!==2||
     !low||!high||!identifier(view.name)||!identifier(low.name)||!identifier(high.name)||
     new Set([view.name,low.name,high.name]).size!==3||
     low.addr!==view.addr||high.addr!==view.addr+2||low.byteOffset!==0||high.byteOffset!==2||
     low.type!=="uint16"||high.type!=="uint16"||low.bytes!==2||high.bytes!==2||
     view.storageIdentity!==`ds:0x${view.addr.toString(16).toUpperCase().padStart(4,"0")}+4`)
    throw new Error("invalid wide DS counter alias descriptor");
}

/** The only trace labels for an aggregate are its canonical word owners. */
export function wideDSCounterTraceNames(view:WideDSCounterAlias):readonly (readonly [number,string])[] {
  assertView(view);
  return Object.freeze(view.canonicalWords.map(word=>Object.freeze([word.addr,word.name] as const)));
}

/** Generic overlap relation useful for invalidation of either view after
 * a write through a canonical word or the aggregate. DS offsets, not
 * physical pointers or a guessed segment base, are the identity. */
export function wideDSCounterOverlaps(view:WideDSCounterAlias,addr:number,bytes:number):boolean {
  assertView(view);
  if(!Number.isInteger(addr)||!Number.isSafeInteger(bytes)||addr<0||bytes<1||addr+bytes>0x10000)
    throw new Error("wide DS counter overlap query requires a nonwrapping DS byte range");
  return intersects(view.addr,view.bytes,addr,bytes);
}

export interface NativeWideDSCounterProjection {
  readonly declarations:readonly string[];
  /** Each expression is an assignable direct union-member view of the
   * same storage. Emit bindings instead of three separate globals. */
  readonly bindings:readonly Readonly<{name:string;lvalue:string;type:"uint16_t"|"uint32_t"}>[];
  /** The native harness must call this before using the projection. */
  readonly representationCheck:string;
  readonly storageSymbol:string;
}
/** Native-only projection for ordinary direct C lvalue access. Uses a
 * single union rather than pointer reinterpretation/independent globals.
 * Compile-time layout checks and an explicit runtime endian/alias check
 * are mandatory. The integrating harness owns all generated symbols and
 * must not additionally declare the canonical word names as objects.
 * Emit all projections' declarations before introducing any name macros.
 * This does not certify escaped-pointer type punning or concurrency. */
export function planNativeWideDSCounterProjection(view:WideDSCounterAlias,storageSymbol:string,
    reservedSymbols:ReadonlySet<string>=new Set()):NativeWideDSCounterProjection {
  assertView(view);
  const [low,high]=view.canonicalWords;
  const typeName=storageSymbol+"_type",words=storageSymbol+"_words",wide=storageSymbol+"_wide";
  const lowMember=storageSymbol+"_lo",highMember=storageSymbol+"_hi",layout=storageSymbol+"_layout";
  const check=storageSymbol+"_representation_ok";
  const generated=[storageSymbol,typeName,words,wide,lowMember,highMember,layout,check];
  const userNames=new Set([view.name,low.name,high.name]);
  if(!identifier(storageSymbol)||generated.some(name=>userNames.has(name)||reservedSymbols.has(name)))
    throw new Error("native wide DS counter projection requires fresh storage and member symbols");
  const expressions=[
    {name:low.name,lvalue:`(${storageSymbol}.${words}.${lowMember})`,type:"uint16_t" as const},
    {name:high.name,lvalue:`(${storageSymbol}.${words}.${highMember})`,type:"uint16_t" as const},
    {name:view.name,lvalue:`(${storageSymbol}.${wide})`,type:"uint32_t" as const},
  ];
  return Object.freeze({
    declarations:Object.freeze([
      `typedef union { struct { uint16_t ${lowMember}; uint16_t ${highMember}; } ${words}; uint32_t ${wide}; } ${typeName};`,
      `typedef char ${layout}[(sizeof(${typeName}) == 4 && offsetof(${typeName}, ${words}.${lowMember}) == 0 && offsetof(${typeName}, ${words}.${highMember}) == 2 && offsetof(${typeName}, ${wide}) == 0) ? 1 : -1];`,
      `static ${typeName} ${storageSymbol};`,
      `static int ${check}(void) {`,
      `    ${typeName} probe; probe.${wide} = UINT32_C(0x12345678);`,
      `    return probe.${words}.${lowMember} == UINT16_C(0x5678) && probe.${words}.${highMember} == UINT16_C(0x1234) && (void *)&probe.${wide} == (void *)&probe.${words}.${lowMember} && (unsigned char *)&probe.${words}.${highMember} == (unsigned char *)&probe.${wide} + 2;`,
      "}",
    ]),
    bindings:Object.freeze(expressions.map(binding=>Object.freeze(binding))),
    representationCheck:check+"()",
    storageSymbol,
  });
}
