#!/usr/bin/env python3
"""colours_measure.py: per room load, the background entries (palette * 16 + index) the room draws, with the stage's effect frames and animated tiles.
Writes build/snes/native/colours/room_entries.json: {"SS_C": {"union": [...], "rooms": {"step,entry": [...]}}}.  Analysis input of colours_alloc.py."""
import json, os, sys, multiprocessing
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import rooms  # noqa


def one(args):
    sid, c = args
    st = rooms.Stage(sid, c)
    anim = {}
    pals = {}
    out = {}
    animall = st.anim_entries()
    for r in st.rooms:
        W, extra = st.room_info[(r[0], r[1])]
        view = st.view(r[0], r[1])
        ent = set()
        for w in W | extra:
            idx = view.idx(w)
            ent |= {(w >> 12) * 16 + i for i in idx if i}
            tc = st.dyn(w)
            if tc:
                cls, d = tc
                key = (w >> 12, d, view.pattern(w & 0xFFF))
                for g in st.fx.get((cls, key), []):
                    ent |= {(w >> 12) * 16 + i for i in g if i}
        out[f"{r[0]},{r[1]}"] = sorted(ent)
    return f"{sid:02X}_{c}", dict(union=sorted(st.entries | animall), core=sorted(st.entries_core), rooms=out)


if __name__ == "__main__":
    stages = [int(x, 16) for x in sys.argv[1].split(",")] if len(sys.argv) > 1 else list(rooms.B.NORMAL) + list(rooms.B.SECOND)
    jobs = [(s, c) for s in stages for c in (0, 1)]
    with multiprocessing.Pool(6) as p:
        res = dict(p.map(one, jobs))
    od = os.path.join(TOP, "build", "snes", "native", "colours")
    os.makedirs(od, exist_ok=True)
    json.dump(res, open(os.path.join(od, "room_entries.json"), "w"))
    for k, v in sorted(res.items()):
        m = max((len(x) for x in v["rooms"].values()), default=0)
        print(k, "rooms", len(v["rooms"]), "union", len(v["union"]), "max room", m)
