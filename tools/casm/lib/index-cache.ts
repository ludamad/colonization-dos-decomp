// Address-allocation facts for cached *scaled indices*, not semantic C
// pointers. A valid fact proves that the named compiler-only frame word
// contains the 16-bit result of index*scale for the current index value.
// Only the lowerer that emitted the actual computation and store may
// introduce a fact. Every potentially relevant write must invalidate it.

export interface IndexCacheFact {
  index: string;
  scale: number;
}

function equal(a: IndexCacheFact | undefined, b: IndexCacheFact | undefined): boolean {
  return !!a && !!b && a.index === b.index && a.scale === b.scale;
}

export class IndexCacheFacts {
  private readonly facts = new Map<string,Readonly<IndexCacheFact>>();

  spill(slot: string, fact: IndexCacheFact): void {
    if (!slot || !fact.index || !Number.isInteger(fact.scale) || fact.scale < 1 || fact.scale > 32767)
      throw new Error("invalid scaled index spill fact");
    this.facts.set(slot,Object.freeze({...fact}));
  }

  matches(slot: string, fact: IndexCacheFact): boolean { return equal(this.facts.get(slot),fact); }

  require(slot: string, fact: IndexCacheFact): void {
    if (!this.matches(slot,fact))
      throw new Error(`scaled-index cache '${slot}' has no live proof for ${fact.index} * ${fact.scale}`);
  }

  writeVariable(name: string): void { this.retain(fact=>fact.index !== name); }

  writeSlot(slot: string): void { this.facts.delete(slot); }

  // Calls can preserve facts only when the caller has independently
  // proved the index is stable (e.g. a preserved register or nonescaping
  // frame local) and the compiler-only spill word cannot be overwritten.
  retain(keep: (fact: Readonly<IndexCacheFact>, slot: string) => boolean): void {
    for (const [slot,fact] of this.facts) if (!keep(fact,slot)) this.facts.delete(slot);
  }

  forget(): void { this.facts.clear(); }

  clone(): IndexCacheFacts {
    const copy = new IndexCacheFacts();
    for (const [slot,fact] of this.facts) copy.facts.set(slot,fact);
    return copy;
  }

  // Must-facts valid on every incoming edge at a control-flow join.
  intersect(other: IndexCacheFacts): void {
    this.retain((fact,slot)=>equal(fact,other.facts.get(slot)));
  }
}
