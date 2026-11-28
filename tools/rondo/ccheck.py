#!/usr/bin/env python3
"""ccheck.py -- every C file of the game and the System Card compiles.

Each file under src/rondo/<area>/ and syscard/src/ is compiled on its own with the host's C compiler, to an
object file that is then thrown away: nothing is linked and nothing is run. C that does not compile cannot do
what its assembly does, so a routine is not finished until its file passes here.

It fails on any error, and on the warnings that mean a real fault rather than style: a function used with no
declaration, a function that can end without returning its value, an integer and a pointer mixed up, and a
variable read before anything is stored in it. The
other warnings are counted and listed, and do not fail.

It also checks that the files link: run on every file, it fails on a function or variable that one file uses
and no file defines, other than the machine's interface (the headers that stand for the CPU, its memory and the
original code: machine.h, ops6280.h, access.h, card.h, card_access.h) and the C library. A routine whose C body is
deleted while others still call it fails here, as compiling one file at a time cannot show.

    python3 tools/rondo/ccheck.py            every file, and the link; exit 1 if any fails
    python3 tools/rondo/ccheck.py FILE...    only these files (no link check)
"""
import collections
import glob
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
CC = os.environ.get("CC", "cc")
FLAGS = ["-std=c11", "-O2", "-Wall", "-Wextra",
         "-Werror=implicit-function-declaration", "-Werror=return-type", "-Werror=int-conversion",
         "-Werror=incompatible-pointer-types", "-Werror=uninitialized", "-Werror=sometimes-uninitialized",
         "-I", os.path.join(TOP, "src", "rondo", "include"), "-I", os.path.join(TOP, "syscard", "include")]
WARNING = re.compile(r"warning: .*\[(-W[\w-]+)\]")
INTERFACE = [os.path.join(TOP, "src", "rondo", "include", h) for h in ("machine.h", "ops6280.h", "access.h")] + \
            [os.path.join(TOP, "syscard", "include", h) for h in ("card.h", "card_access.h")]
LIBC = {"memcpy", "memset", "memmove", "memcmp", "bzero", "abort"}


def unlinked(objs):
    """{symbol: [object files]} used by some object and defined by none, outside the machine's interface."""
    defined, used = set(), collections.defaultdict(list)
    for o in objs:
        r = subprocess.run(["nm", "-g", o], capture_output=True, text=True, timeout=120)
        for ln in r.stdout.splitlines():
            f = ln.split()
            if len(f) == 2 and f[0] == "U":
                used[f[1]].append(os.path.basename(o))
            elif len(f) == 3:
                defined.add(f[2])
    words = set()
    for h in INTERFACE:
        if os.path.exists(h):
            words |= set(re.findall(r"\b\w+\b", open(h, encoding="utf-8").read()))
    out = {}
    for sym, where in used.items():
        name = sym[1:] if sym.startswith("_") else sym      # the platform's C symbol prefix
        if sym in defined or name in words or name in LIBC or name.startswith("_"):
            continue
        out[name] = where
    return out


def files(argv):
    if argv:
        return [os.path.abspath(a) for a in argv]
    return sorted(glob.glob(os.path.join(TOP, "src", "rondo", "*", "*.c")) +
                  glob.glob(os.path.join(TOP, "syscard", "src", "*.c")))


def compile_one(path, out):
    obj = os.path.join(out, os.path.relpath(path, TOP).replace(os.sep, "_") + ".o")
    r = subprocess.run([CC] + FLAGS + ["-c", path, "-o", obj], capture_output=True, text=True, timeout=300)
    return path, r.returncode, r.stderr


def main():
    todo = files(sys.argv[1:])
    failed, warns = [], collections.Counter()
    missing = {}
    with tempfile.TemporaryDirectory() as out, ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for path, rc, err in pool.map(lambda p: compile_one(p, out), todo):
            warns.update(WARNING.findall(err))
            if rc:
                failed.append(path)
                print(err.rstrip())
        if not sys.argv[1:]:
            missing = unlinked(glob.glob(os.path.join(out, "*.o")))
    rel = lambda p: os.path.relpath(p, TOP)
    print(f"ccheck: {len(todo)} files, {len(failed)} failed; {sum(warns.values())} other warnings"
          + (": " + ", ".join(f"{k} {v}" for k, v in warns.most_common()) if warns else ""))
    for p in failed:
        print(f"  FAILED {rel(p)}")
    for name, where in sorted(missing.items()):
        print(f"  UNDEFINED {name}: used by {', '.join(sorted(set(where))[:3])}")
    if not sys.argv[1:]:
        print(f"ccheck link: {len(missing)} used and never defined")
    return 1 if failed or missing else 0


if __name__ == "__main__":
    sys.exit(main())
