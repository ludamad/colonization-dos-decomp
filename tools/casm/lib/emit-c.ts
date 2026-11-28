// emit-c.ts — Stub: C emitter for x86 emulator (to be implemented)
//
// This file was recreated as a stub to unblock the CASM toolchain.
// The actual implementation generates giant switch(ip) C files from
// assembled x86 source, using macros from emulator/emu_x86.h.
//
// TODO: Reverse-engineer from the 58K lines of generated output in
// emulator/gen/emu_chunk_*.c to recreate the full emitter.

export function emitCFromSource(asmSource: string, funcNames?: string[]): string {
  throw new Error("emit-c.ts: emitCFromSource not yet implemented. Use --no-emit-emu or implement the C emitter.");
}

export function emitCChunked(
  asmSource: string,
  opts?: { funcNames?: string[]; binaryPath?: string },
): Map<string, string> {
  throw new Error("emit-c.ts: emitCChunked not yet implemented. Use --no-emit-emu or implement the C emitter.");
}
