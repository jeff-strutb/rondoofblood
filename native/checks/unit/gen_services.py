#!/usr/bin/env python3
"""gen_services.py: the logged services (services.csv) as C: wrappers for the record, stubs for the native game.

A service is a call into the game's own code that the harness cannot run and that is neither hardware nor the card, so
the record's routine reaches it and a case would end "reaches outside" (a sound request: SoundCommand drives the sound
driver in banks the case does not hold). Each row of services.csv names

    id             the service, as the logs print it (several rows may share one: sound requests have several callers)
    record_symbol  the record's function; its callers (in other files) are linked to a wrapper that logs and returns zero
    record_log     up to four C expressions over the wrapper's parameters p0, p1... (";" between) that make the logged arguments
    native_symbol  the native game's function the harness answers with a logging stub, when no real native source defines it
    native_log     the same over the stub's parameters
    what           a sentence

Written: services_record.gen.c (the wrappers, `__wrap_<symbol>`, to be linked with `-Wl,--wrap=<symbol>`, the symbols one
a line in services_wrap.txt), services_stubs.c (the native stubs: a name ending _stubs.c, so that a group's own no-op stub of
the same function is set aside in its favour), services_table.gen.c (the names). The wrapper's return value is zero of the
record's return type: what the caller reads of it (flags from a struct) is not modelled, and is said so in README.md.

    gen_services.py OUTDIR CSV NONSTUB_DEFINED.txt
"""
import csv
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
import gen_traps  # noqa: E402

SCALARS = {"void", "bool", "char", "short", "int", "long", "unsigned", "signed", "uint8_t", "uint16_t", "uint32_t",
           "int8_t", "int16_t", "int32_t", "const"}


def split_params(params):
    """[(type, name)] with every parameter named p0, p1..."""
    params = params.strip()
    if params in ("", "void"):
        return []
    out = []
    for i, p in enumerate(params.split(",")):
        p = p.strip()
        words = re.findall(r"\w+", p)
        if "*" not in p and (len(words) == 1 or words[-1] in SCALARS or
                             (len(words) == 2 and words[0] in ("struct", "enum", "const"))):
            typ = p
        else:
            typ = p[: p.rindex(words[-1])].rstrip()
        out.append((typ, f"p{i}"))
    return out


def native_find(name):
    pat = re.compile(r"^[ \t]*(?:extern[ \t]+)?([A-Za-z_][\w \t\*]*?[ \t\*])" + re.escape(name) +
                     r"[ \t]*\(([^)]*)\)[ \t]*;", re.M)
    for h in sorted(glob.glob(os.path.join(TOP, "native", "rondo", "src", "**", "*.h"), recursive=True)):
        m = pat.search(open(h, encoding="utf-8", errors="replace").read())
        if m:
            return m.group(1).strip(), m.group(2)
    return None


def logs(exprs):
    parts = [e.strip() for e in exprs.split(";") if e.strip()][:4]
    parts += ["0"] * (4 - len(parts))
    return ", ".join(f"(uint32_t)({e})" for e in parts)


def main():
    outdir, csvp, defined_file = sys.argv[1:4]
    defined = {s.strip() for s in open(defined_file) if s.strip()}
    rows = list(csv.DictReader(open(csvp, newline="")))
    ids = []
    for r in rows:
        if r["id"] not in ids:
            ids.append(r["id"])
    rec, nat, wrap, problems = [], [], [], []
    headers = set()
    for r in rows:
        ident = ids.index(r["id"])
        if r["record_symbol"]:
            found = gen_traps.find(r["record_symbol"])
            if not found:
                problems.append(f"{r['record_symbol']}: no prototype in the record's headers")
                continue
            header, ret, params = found
            ps = split_params(params)
            headers.add(header)
            sig = ", ".join(f"{t} {n}" for t, n in ps) or "void"
            body = f"    service_record({ident}, {logs(r['record_log'])});\n"
            if ret != "void":
                body = f"    {ret} zero;\n\n    memset(&zero, 0, sizeof zero);\n" + body + "    return zero;\n"
            rec.append(f"{ret} __wrap_{r['record_symbol']}({sig})\n{{\n{body}}}\n")
            wrap.append(r["record_symbol"])
        if r["native_symbol"] and r["native_symbol"] not in defined:
            found = native_find(r["native_symbol"])
            if not found:
                problems.append(f"{r['native_symbol']}: no prototype in native/rondo/src's headers")
                continue
            ret, params = found
            ps = split_params(params)
            if any(w not in SCALARS for t, _ in ps for w in re.findall(r"\w+", t)) or \
                    any(w not in SCALARS for w in re.findall(r"\w+", ret)) or "*" in ret:
                problems.append(f"{r['native_symbol']}: a stub is written only for integer and bool parameters and result")
                continue
            sig = ", ".join(f"{t} {n}" for t, n in ps) or "void"
            unused = "".join(f"    (void){n};\n" for _, n in ps)
            ret_line = "" if ret == "void" else "    return 0;\n"
            nat.append(f"{ret} {r['native_symbol']}({sig})\n{{\n    service_native({ident}, {logs(r['native_log'])});\n"
                       f"{unused}{ret_line}}}\n")
    if problems:
        for p in problems:
            print(f"gen_services: {p}")
        sys.exit(1)
    with open(os.path.join(outdir, "services_record.gen.c"), "w") as f:
        f.write("/* Written by gen_services.py from services.csv; do not edit. */\n#include <string.h>\n\n")
        f.write('#include "machine.h"\n#include "syscard.h"\n#include "routines.h"\n')
        for h in sorted(headers - {"machine.h", "syscard.h", "routines.h"}):
            f.write(f'#include "{h}"\n')
        f.write('#include "harness.h"\n\n' + "\n".join(rec))
    with open(os.path.join(outdir, "services_stubs.c"), "w") as f:
        f.write("/* Written by gen_services.py from services.csv; do not edit. */\n#include <stdbool.h>\n#include <stdint.h>\n\n")
        f.write('#include "harness.h"\n\n' + "\n".join(nat))
    with open(os.path.join(outdir, "services_table.gen.c"), "w") as f:
        f.write("/* Written by gen_services.py from services.csv; do not edit. */\n#include \"harness.h\"\n\n")
        f.write("const char *const service_names[] = { " + ", ".join(f'"{i}"' for i in ids) + " };\n")
        f.write(f"const unsigned service_name_count = {len(ids)};\n")
    with open(os.path.join(outdir, "services_wrap.txt"), "w") as f:
        f.write("\n".join(sorted(set(wrap))) + "\n")
    print(f"gen_services: {len(rec)} record wrappers, {len(nat)} native stubs, {len(ids)} services")


if __name__ == "__main__":
    main()
