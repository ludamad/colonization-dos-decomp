#!/usr/bin/env python3
"""Compile-check all standalone portable src/overlays/ovl_*.c files with host clang."""
from __future__ import annotations

import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OVL_DIR = ROOT / "src/overlays"


def check_file(path: Path) -> tuple[bool, str]:
    src = path.read_text(encoding="utf-8")
    # For CASM-v2 dual-mode files that still include overlay_stubs.casm,
    # substitute overlay_stubs.h in a temp copy for host 64-bit clang checking.
    patched = re.sub(
        r'#\s*include\s+"overlay_stubs\.casm"',
        '#include "overlay_stubs.h"',
        src,
    )
    patched = re.sub(
        r'#\s*include\s+"\.\./defs/(?:types|enums)\.casm"',
        '/* covered by overlay_stubs.h */',
        patched,
    )
    if '#include "portable_casm.h"' not in patched and '#include "overlay_stubs.h"' not in patched:
        patched = '#include "overlay_stubs.h"\n' + patched
    with tempfile.NamedTemporaryFile(
        mode="w",
        suffix=".c",
        dir=str(OVL_DIR),
        prefix=f".hostcheck_{path.stem}_",
        delete=True,
    ) as tmp:
        tmp.write(patched)
        tmp.flush()
        cmd = [
            "clang",
            "-std=c99",
            "-fsyntax-only",
            "-I", str(OVL_DIR),
            "-I", str(ROOT / "src/defs"),
            "-Wall",
            "-Wno-unused-variable",
            "-Wno-unused-parameter",
            "-Wno-unused-label",
            "-Wno-unused-function",
            "-Wno-sign-compare",
            "-Wno-parentheses",
            "-Wno-sometimes-uninitialized",
            "-Wno-uninitialized",
            "-Wno-incompatible-library-redeclaration",
            "-Wno-unused-but-set-variable",
            "-Werror=int-conversion",
            "-Werror=int-to-pointer-cast",
            "-Werror=implicit-function-declaration",
            tmp.name,
        ]
        proc = subprocess.run(cmd, capture_output=True, text=True)
        out = (proc.stdout + proc.stderr).replace(tmp.name, str(path))
        return proc.returncode == 0, out.strip()


def main() -> int:
    targets = [Path(a) for a in sys.argv[1:]] if len(sys.argv) > 1 else sorted(OVL_DIR.glob("ovl_*.c"))
    if not targets:
        print("No overlay .c files found")
        return 1
    ok = 0
    bad = 0
    for p in targets:
        passed, out = check_file(p)
        if passed:
            ok += 1
            print(f"  PASS {p.name}")
        else:
            bad += 1
            print(f"  FAIL {p.name}")
            for line in out.splitlines()[:20]:
                print(f"    {line}")
    print(f"\nPortable 64-bit clang check: {ok}/{ok + bad} passed")
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
