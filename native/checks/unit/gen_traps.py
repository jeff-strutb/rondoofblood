#!/usr/bin/env python3
"""gen_traps.py: a trap for every function the record's C calls that the machine does not provide.

The record's C reaches the System Card through functions its headers declare (`vec_cd_read`, `vec_ex_getver`, and the
rest of syscard.h) and the machine does not define them. build.py links the record's objects, lists the symbols still
undefined, and gives that list to this tool, which finds each one's prototype in the record's own headers and writes a
function with that signature that reports the reach (harness_reach: the case ends "reaches outside", naming the routine
and the entry). A trap returns nothing, ever: the routine is not answered, so it is never silently stubbed.

A symbol with no prototype in a header is not stubbed: it is printed, and the build fails. That is a data symbol or an
interface the machine lacks, and it needs reading, not a stub.

    gen_traps.py OUT.c UNDEFINED.txt     (one symbol a line)
"""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
HEADERS = sorted(glob.glob(os.path.join(TOP, "src", "rondo", "include", "*.h")) +
                 glob.glob(os.path.join(TOP, "syscard", "include", "*.h")))
TYPE_WORDS = {"void", "char", "short", "int", "long", "unsigned", "signed", "float", "double", "bool", "const",
              "volatile", "struct", "enum", "union", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t",
              "int32_t", "int64_t", "size_t", "uintptr_t"}


def named(params):
    """The parameter list with every parameter given a name (a definition needs them)."""
    params = params.strip()
    if params in ("", "void"):
        return "void"
    out = []
    for i, p in enumerate(params.split(",")):
        p = p.strip()
        words = re.findall(r"\w+", p)
        if "*" not in p and (not words or words[-1] in TYPE_WORDS or len(words) == 1 or
                             (len(words) == 2 and words[0] in ("struct", "enum", "const"))):
            p = f"{p} trap_arg{i}"
        out.append(p)
    return ", ".join(out)


def find(name):
    pat = re.compile(r"^[ \t]*(?:extern[ \t]+)?((?:const[ \t]+)?[A-Za-z_][\w \t\*]*?[ \t\*])" + re.escape(name) +
                     r"[ \t]*\(([^)]*)\)[ \t]*;", re.M)
    for h in HEADERS:
        text = open(h, encoding="utf-8", errors="replace").read()
        m = pat.search(text)
        if m and "static" not in m.group(1).split():
            return os.path.basename(h), m.group(1).strip(), m.group(2)
    return None


def main():
    out, symfile = sys.argv[1], sys.argv[2]
    symbols = [s.strip() for s in open(symfile) if s.strip()]
    found, missing = [], []
    for s in symbols:
        r = find(s)
        (found if r else missing).append((s, r))
    with open(out, "w") as f:
        f.write("/* Written by gen_traps.py: the record's calls the machine does not answer; do not edit. */\n")
        f.write('#include "machine.h"\n#include "syscard.h"\n#include "routines.h"\n#include "harness.h"\n')
        for h in sorted({r[0] for _, r in found} - {"machine.h", "syscard.h", "routines.h"}):
            f.write(f'#include "{h}"\n')
        f.write("\n")
        for s, (h, ret, params) in found:
            f.write(f'{ret} {s}({named(params)})\n{{\n    harness_reach("{s} (declared in {h}): a call into the System Card '
                    f'or hardware routine the harness does not run");\n}}\n\n')
    print(f"gen_traps: {len(found)} traps written")
    for s, _ in missing:
        print(f"gen_traps: UNDEFINED {s}: no prototype in the record's headers; the machine's interface lacks it")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
