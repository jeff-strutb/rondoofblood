#!/usr/bin/env python3
"""enumerate.py: every sound command the game gives, and where (VERIFICATION and DOCUMENT, not part of the build).

    python3 tools/snes/sound/enumerate.py > build/snes/sound/commands.md

STATIC: each call of SoundCommand / VecSoundCommand in asm/rondo, with the immediate loaded into A just before it (the lines
before, back to the routine's label) and the routine it is in; a call whose A comes from elsewhere is listed as dynamic.
DYNAMIC: build/snes/measure/*/sound.csv (the commands the original's SoundCommand took in the repo's measured runs, each run's
first frame) and the original's tables, for the commands a table feeds."""
import collections, glob, os, re, sys
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
CALL = re.compile(r"^\s*(jsr|jmp|bsr)\s+(Vec)?SoundCommand\b")
CDCALL = re.compile(r"^\s*(jsr|jmp)\s+(Vec)?(CdPlayOnce|CdPlayRepeat|CdPlayAgain|PlayCdTrack)\b")
CDFADE = re.compile(r"^\s*(jsr|jmp)\s+(Vec)?(cd_fade|BiosCdFade|CdFade)\b|^\s*(jsr|jmp)\s+\$E02D")
LABEL = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*):")
LDA = re.compile(r"^\s*lda\s+#\$([0-9A-Fa-f]+)")
static = collections.defaultdict(list)
cdplay = collections.defaultdict(list)       # (routine, track or None) -> sites
cdfade = collections.defaultdict(list)
dynamic = []
for path in sorted(glob.glob(os.path.join(TOP, "asm", "rondo", "**", "*.s"), recursive=True)):
    lines = open(path, errors="replace").read().split("\n")
    label = "?"
    for i, l in enumerate(lines):
        m = LABEL.match(l)
        if m:
            label = m.group(1)
        m3 = CDCALL.match(l)
        if m3 or CDFADE.match(l):
            imm = None
            for j in range(i - 1, max(i - 8, -1), -1):
                m2 = LDA.match(lines[j])
                if m2:
                    imm = int(m2.group(1), 16)
                    break
                if LABEL.match(lines[j]) or re.match(r"^\s*(pla|txa|tya|tma)\b", lines[j]):
                    break
            rel = os.path.relpath(path, TOP)
            if m3:
                cdplay[(m3.group(3), imm)].append((rel, label, i + 1))
            else:
                cdfade[imm].append((rel, label, i + 1))
        if CALL.match(l):
            imm = None
            for j in range(i - 1, max(i - 8, -1), -1):
                if LABEL.match(lines[j]) and j != i:
                    break
                m2 = LDA.match(lines[j])
                if m2:
                    imm = int(m2.group(1), 16)
                    break
                if re.match(r"^\s*(lda|pla|txa|tya|tma)\b", lines[j]):
                    break
            rel = os.path.relpath(path, TOP)
            if imm is None:
                dynamic.append((rel, label, i + 1, lines[i - 1].strip() if i else ""))
            else:
                static[imm].append((rel, label, i + 1))
# the original's runs
runs = collections.defaultdict(set)
for f in glob.glob(os.path.join(TOP, "build", "snes", "measure", "*", "sound.csv")):
    name = os.path.basename(os.path.dirname(f))
    for l in open(f).read().split("\n")[1:]:
        p = l.split(",")
        if len(p) == 3 and p[2] == "1":
            runs[int(p[1], 16)].add(name)
def kind(c):
    if c == 0: return "none"
    if c <= 0x54: return "effect"
    if c <= 0x61: return "music"
    if c <= 0xE9: return "voice"
    return {0xFC: "balance table", 0xFD: "balance table", 0xFE: "fade", 0xFF: "stop all"}.get(c, "not a command")
print("# Sound commands: static call sites (asm/rondo) and the original's measured runs\n")
print("| command | kind | static call sites (routine, file:line) | measured runs (original) |\n|---|---|---|---|")
for c in sorted(set(static) | set(runs)):
    sites = "; ".join("%s (%s:%d)" % (r, os.path.basename(f), n) for f, r, n in static.get(c, [])[:6])
    more = len(static.get(c, [])) - 6
    if more > 0: sites += "; +%d more" % more
    rr = sorted(runs.get(c, []))
    print("| $%02X | %s | %s | %s |" % (c, kind(c), sites or "-", (", ".join(rr[:5]) + ("; +%d" % (len(rr) - 5) if len(rr) > 5 else "")) if rr else "-"))
print("\n## Calls whose A is not an immediate (%d)\n" % len(dynamic))
print("| routine | file:line | the line before |\n|---|---|---|")
for f, r, n, prev in dynamic:
    print("| %s | %s:%d | `%s` |" % (r, os.path.basename(f), n, prev))
print("\nCommands in the static list: %d; in the measured runs: %d; in the runs but not static: %s" % (
    len(static), len(runs), " ".join("$%02X" % c for c in sorted(set(runs) - set(static)))))

print("\n## CD tracks: the call and the track in A before it (None: not an immediate)\n")
print("| call | track | sites |\n|---|---|---|")
for (name, t), v in sorted(cdplay.items(), key=lambda kv: (kv[0][0], -1 if kv[0][1] is None else kv[0][1])):
    print("| %s | %s | %s |" % (name, "-" if t is None else "$%02X" % t, "; ".join("%s (%s:%d)" % (r, os.path.basename(f), n) for f, r, n in v[:6]) + ("; +%d" % (len(v) - 6) if len(v) > 6 else "")))
print("\n## cd_fade: the type in A (0 full volume, $0C 2.5 s, $08 6 s)\n")
print("| type | sites |\n|---|---|")
for t, v in sorted(cdfade.items(), key=lambda kv: -1 if kv[0] is None else kv[0]):
    print("| %s | %s |" % ("-" if t is None else "$%02X" % t, "; ".join("%s (%s:%d)" % (r, os.path.basename(f), n) for f, r, n in v[:8]) + ("; +%d" % (len(v) - 8) if len(v) > 8 else "")))
