#!/usr/bin/env bash
# Build demo.casm with custom <inc>/<dec> tags and print the generated asm.
cd "$(dirname "$0")"
node --experimental-strip-types entry.ts demo.casm --asm /dev/stdout -o /dev/null
