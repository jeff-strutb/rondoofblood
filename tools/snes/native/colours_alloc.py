#!/usr/bin/env python3
"""colours_alloc.py -- the CGRAM allocator (docs/INTERFACE_colours.md).

    python3 tools/snes/native/colours_alloc.py        # reads build/snes/native/colours/room_entries.json (colours_measure.py), writes alloc.json

allocate(entry_sets, reserve) is the pure function; layouts(stage, character) the per-stage form."""
import json, os, sys, math
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "native", "colours")

# OBJ palettes a stage's sprites need (lower bound: most distinct sprite colours in one recorded frame / 15, at least 4; docs/INTERFACE_colours.md 2 and 4)
RNEED_DEFAULT = 4
RNEED = {0x04: 5, 0x05: 5, 0x0B: 5, 0x88: 5, 0x89: 5, 0x8A: 5, 0x83: 6}

BG_SLOTS = list(range(1, 128)) + [128 + 16 * p for p in range(7, -1, -1)] + [128 + 16 * p + i for p in range(7, -1, -1) for i in range(1, 16)]


def groups_taken(n):
    return 0 if n <= 135 else -(-(n - 135) // 15)


def allocate(entries):
    """{original entry (palette*16+index): CGRAM entry} (0 -> 0 included) and the OBJ groups taken."""
    order = sorted(e for e in entries if e & 15)
    if len(order) > len(BG_SLOTS):
        raise ValueError(f"{len(order)} background entries do not fit")
    mp = {0: 0}
    for e, s in zip(order, BG_SLOTS):
        mp[e] = s
    return mp, groups_taken(len(order))


def rneed(stage):
    return RNEED.get(stage & 0xFF, RNEED_DEFAULT)


def plan(stage, union, rooms):
    """-> (mode, {unit name: (entries, [room keys])}). rooms: {(step, entry): entries}. One unit `S` for the stage when its union leaves the sprite reserve, else one
    unit per distinct room set, named u0, u1 ... in the order of their first room key."""
    if groups_taken(len([e for e in union if e & 15])) <= 8 - rneed(stage):
        return "stage", {"S": (sorted(union), sorted(rooms))}
    units = {}
    for k in sorted(rooms):
        units.setdefault(tuple(sorted(rooms[k])), []).append(k)
    return "room", {f"u{n}": (list(e), ks) for n, (e, ks) in enumerate(units.items())}


def room_entry_sets(st):
    """{(step, entry): sorted original background entries the room can show} for a rooms.Stage-like object `st` (attributes rooms, room_info, view(), dyn(), fx,
    lists.listed, entries): the tiles' indices of the room's words (screens, script words, lists' map words, rows words), the frames of every tile effect those words use,
    and the indices the lists' written patterns draw with the palettes the room's words give those tiles. Plus the union (st.entries) for the stage."""
    out = {}
    for r in st.rooms:
        W, extra = st.room_info[(r[0], r[1])]
        view = st.view(r[0], r[1])
        ent, pals = set(), {}
        for w in W | extra:
            ent |= {(w >> 12) * 16 + i for i in view.idx(w) if i}
            if w in W:
                pals.setdefault(w & 0xFFF, set()).add(w >> 12)
            tc = st.dyn(w)
            if tc:
                cls, d = tc
                for g in st.fx.get((cls, (w >> 12, d, view.pattern(w & 0xFFF))), []):
                    ent |= {(w >> 12) * 16 + i for i in g if i}
        for t, idxs in st.lists.listed.items():
            for p in pals.get(t, ()):
                ent |= {p * 16 + i for i in idxs if i}
        out[(r[0], r[1])] = sorted(ent)
    return out


def layouts(stage, character, data=None):
    data = data or json.load(open(os.path.join(OUT, "room_entries.json")))
    d = data[f"{stage:02X}_{character}"]
    mode, units = plan(stage, d["union"], {tuple(int(x) for x in k.split(",")): v for k, v in d["rooms"].items()})
    out = {}
    for u, (ent, ks) in units.items():
        mp, g = allocate(ent)
        if 8 - g < rneed(stage):
            raise SystemExit(f"stage {stage:02X} unit {u}: {g} groups leave {8 - g} OBJ palettes, the sprites need {rneed(stage)}")
        out[u] = dict(bg={f"{e:03X}": c for e, c in sorted(mp.items())}, groups=g, obj_palettes=8 - g, rooms=ks)
    return mode, out


def main():
    data = json.load(open(os.path.join(OUT, "room_entries.json")))
    res = {}
    for key in sorted(data):
        sid, ch = key.split("_")
        mode, out = layouts(int(sid, 16), int(ch), data)
        res[key] = dict(mode=mode, units=out)
        print(key, mode, "units", len(out), "groups", max(u["groups"] for u in out.values()), "R", min(u["obj_palettes"] for u in out.values()))
    json.dump(res, open(os.path.join(OUT, "alloc.json"), "w"), indent=0)


if __name__ == "__main__":
    main()
