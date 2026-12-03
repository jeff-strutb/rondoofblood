#!/usr/bin/env python3
"""equiv.py -- prove each converted routine computes what its original computes, from the bytes of both, with z3.

    python3 tools/snes/logic/equiv.py snes/game/FILE.s [more files] [--routine Name] [--all]

For every routine with a `; @original Name BB:AAAA` header: both sides are executed symbolically from the same
starting state (registers, flags, every byte of base RAM). Each path's observable events are compared: every call
(which routine, the registers and flags that routine reads, and every byte of game memory written so far) and the
exit (the registers and flags the original's callers read, and memory). Verdicts:
  PROVED    the same for every input;
  DIFFERS   z3 gives an input where they differ (printed: the event, what differs, the input);
  UNPROVED  the model cannot decide it (the reason is printed).
Nothing is run. build/snes/equiv/<file>.txt holds the report.
"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import z3  # noqa: E402

import equiv_sym as S  # noqa: E402
import equiv_orig as O  # noqa: E402
import equiv_conv as C  # noqa: E402
import equiv_cpu as P  # noqa: E402

TOP = O.TOP
OUT = os.path.join(TOP, "build", "snes", "equiv")
_ix = None
_live = None
_lcache = {}


def index():
    global _ix, _live
    if _ix is None:
        _ix = O.Index()
        _live = O.Liveness(_ix)
    return _ix, _live


def live(key):
    if key not in _lcache:
        try:
            _lcache[key] = _live.solve(key)
        except Exception:
            _lcache[key] = (O.LIVE_ALL, frozenset(), O.LIVE_ALL)
    return _lcache[key]


_rcache = {}
_reads_lv = None


def callee_reads(ident):
    """Registers and flags a callee reads for its own work (its live-in when nothing is needed after it returns)."""
    global _reads_lv
    if not isinstance(ident, int) or _cur_blk[0] is None:
        return O.LIVE_ALL
    k0 = (_cur_blk[0].idx, ident)
    if k0 in _rcache:
        return _rcache[k0]
    if _reads_lv is None:
        _reads_lv = O.Liveness(_ix)
        _reads_lv.out_for = lambda key, table: frozenset()
    ents = _ix.resolve(_cur_blk[0], ident)
    s = set()
    try:
        for e in ents:
            s |= _reads_lv.solve(O.Liveness.key(e))[0]
    except Exception:
        s = set(O.LIVE_ALL)
    if not ents:
        s = set(O.LIVE_ALL)
    _rcache[k0] = frozenset(s)
    return _rcache[k0]


_cur_blk = [None]
P.READS = callee_reads


def callee_live_in(blk, addr):
    if not isinstance(addr, int):
        return O.LIVE_ALL
    ents = _ix.resolve(blk, addr)
    if not ents:
        return O.LIVE_ALL
    s = set()
    for e in ents:
        s |= live(O.Liveness.key(e))[0]
    return frozenset(s)


def init_state(side):
    st = S.State()
    st.r = {"A": z3.BitVec("A0", 8), "X": z3.BitVec("X0", 8), "Y": z3.BitVec("Y0", 8)}
    if side == "conv":
        st.r["B"] = z3.BitVec("B0_conv", 8)
    st.f = {k: z3.Bool(k + "0") for k in "NVZC"}
    st.D = False
    st.M = st.Xf = True
    return st


def val_mem(ev, k):
    v = ev[4].get(k)
    return v if v is not None else S.init_mem_sym(ev[6], k)


def pair_differs(op, cp):
    """A Bool: this pair of paths can both be taken and their observable results differ (no solver call)."""
    oe, ce = op.events, cp.events
    both = z3.And(op.cond + cp.cond) if (op.cond or cp.cond) else z3.BoolVal(True)
    if len(oe) != len(ce) or any(a[0] != b[0] or (a[0] == "call" and a[1] != b[1]) for a, b in zip(oe, ce)):
        return both, "the calls or their order differ"
    ds = []
    for i, (a, b) in enumerate(zip(oe, ce)):
        want = callee_reads(a[1]) if a[0] == "call" else _live_out[0]
        for reg in "AXY":
            if reg in want:
                ds.append(a[2][reg] != b[2][reg])
        for fl in "NVZC":
            if fl in want:
                ds.append(a[3][fl] != b[3][fl])
        for k in set(a[4]) | set(b[4]):
            ds.append(val_mem(a, k) != val_mem(b, k))
    if not ds:
        return None, ""
    return z3.And(both, z3.Or(ds)), "a value differs"


_live_out = [O.LIVE_ALL]


def one_query(opaths, cpaths):
    """The routine's one check: is there an input for which the original and the port differ?"""
    terms = []
    for op in opaths:
        for cp in cpaths:
            t, why = pair_differs(op, cp)
            if t is not None:
                terms.append((t, why, op, cp))
    if not terms:
        return None
    s = z3.Solver()
    s.set("timeout", 120000)
    s.add(z3.Or([t for t, _, _, _ in terms]))
    r = s.check()
    if r == z3.unsat:
        return None
    if r == z3.unknown:
        raise S.Unproved("the solver did not decide within its time limit", "timeout")
    m = s.model()
    for t, why, op, cp in terms:
        if z3.is_true(m.eval(t, model_completion=True)):
            ev = " ".join(f"{e[0]}:{fmt_id(e[1])}" for e in op.events)
            ec = " ".join(f"{e[0]}:{fmt_id(e[1])}" for e in cp.events)
            inp = ", ".join(f"{dcl.name()}={m[dcl]}" for dcl in m.decls() if dcl.arity() == 0)[:300]
            return f"{why}: original {ev} | port {ec}. input: {inp}"
    return "differs"


def fmt_id(x):
    if isinstance(x, int):
        return f"${x:04X}"
    return str(x)


def check_file(path, only=None, out=None, quiet=False):
    ix, lv = index()
    t0 = time.time()
    try:
        cv_ = C.Conv(path)
    except C.BuildError as e:
        print(f"{os.path.basename(path)}: BUILD ERROR {e}")
        return {}
    labs = sorted(set(cv_.labels[r["label"]] for r in cv_.routines if r["label"] in cv_.labels))
    seg_end = C.BASE + len(cv_.rom)

    def end_of(a):
        for x in labs:
            if x > a:
                return x
        return seg_end

    def orig_addr_of(name):
        f = ix.find(name)
        return f[1] if f else None

    res = {}
    lines = []
    for r in cv_.routines:
        if r["kind"] != "original":
            continue
        name = r["name"]
        if only and name not in only:
            continue
        f = ix.find(name)
        if f is None or r["label"] not in cv_.labels:
            res[name] = ("UNPROVED", "no original found")
            continue
        blk, ea = f
        key = (blk.idx, ea)
        _cur_blk[0] = blk
        try:
            live_out = live(key)[2]
            om = P.Orig(ix, blk, ea, cv_, assume=True)
            s0 = init_state("orig"); s0.pc = ea
            opaths = om.explore(s0)
            cm = P.Conv(cv_, r["label"], end_of(cv_.labels[r["label"]]), orig_addr_of, assume=True)
            s1 = init_state("conv"); s1.pc = cv_.labels[r["label"]]
            cpaths = cm.explore(s1)
            _live_out[0] = live_out
            d = one_query(opaths, cpaths)
            if d:
                verdict = ("DIFFERS", d)
            else:
                asm = sorted(set(x for p in opaths + cpaths for x in p.assumed))
                verdict = ("PROVED", ("assuming: " + "; ".join(asm[:3]) + (" ..." if len(asm) > 3 else "")) if asm else "")
        except S.Differs as e:
            verdict = ("DIFFERS", e.reason)
        except S.Unproved as e:
            verdict = ("UNPROVED", e.reason)
        except Exception as e:  # a fault of this tool, not a verdict on the routine
            verdict = ("UNPROVED", f"tool error: {type(e).__name__}: {e}")
        res[name] = verdict
        lines.append(f"{verdict[0]:9} {name}  {verdict[1]}")
    stem = os.path.basename(path)[:-2]
    os.makedirs(OUT, exist_ok=True)
    if not quiet:
      with open(os.path.join(OUT, stem + ".txt"), "w") as fo:
        fo.write("\n".join(lines) + "\n")
    cnt = {}
    for v in res.values():
        cnt[v[0]] = cnt.get(v[0], 0) + 1
    if not quiet:
        print(f"{stem}: {cnt}  ({time.time() - t0:.1f}s)")
    if out is not None:
        out.extend((stem, n, v) for n, v in res.items())
    return res


def main():
    args = sys.argv[1:]
    only = None
    if "--routine" in args:
        i = args.index("--routine")
        only = {args[i + 1]}
        del args[i:i + 2]
    files = args
    if not files or files == ["--all"]:
        files = sorted(os.path.join(TOP, "snes", "game", f) for f in os.listdir(os.path.join(TOP, "snes", "game")) if f.endswith(".s"))
    allres = []
    for p in files:
        check_file(p if os.path.isabs(p) else os.path.join(TOP, p), only, allres)
    tot = {}
    for _, _, v in allres:
        tot[v[0]] = tot.get(v[0], 0) + 1
    print("total:", tot)


if __name__ == "__main__":
    main()
