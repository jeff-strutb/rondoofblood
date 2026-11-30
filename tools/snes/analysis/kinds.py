#!/usr/bin/env python3
"""kinds.py -- stage 0's object kinds and the frames their code can set, from the decompilation (ANALYSIS-STAGE0.md
section 1.1), and each kind's per-frame demand from the game's sprite data: distinct 16 x 16 cells, SNES objects,
height, and on one line the most SNES objects and 8-pixel slivers, over all the frames the kind can show (both
facings). Prints a markdown table; demand.py uses KINDS.

    python3 tools/snes/analysis/kinds.py
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SNES = os.path.dirname(HERE)
sys.path[:0] = [os.path.join(SNES, "port"), SNES, os.path.join(os.path.dirname(os.path.dirname(SNES)), "tools", "rondo")]
import sprlayout as S

R = lambda a, b: list(range(a, b + 1))
# name, kind, set, frames, most at once, life (game frames; 0: until removed), phases, source (the C)
# phases: S start/carriage before Death (g 0-1121), D Death's fight (from g ~1122), E the ending, C the continue
KINDS = [
    ("HUD lamp, hearts, score", "0 ($54-$57)", 5, R(1, 4) + [21], 4, 0, "SDE", "stage set-up records; set 5 frames"),
    ("HUD frame piece", "0 ($56)", 3, [], 1, 0, "SDE", "set 3 frame 0: not drawn"),
    ("Richter", "slot 0", 0, R(1, 121), 1, 0, "SDEC", "richter_state.c: set 0, frame by state"),
    ("whip", "1 (slot 3)", 1, R(2, 7) + R(9, 14) + R(16, 21) + R(23, 28) + [30, 31] + R(142, 145), 1, 0, "SDE",
     "richter_*: whip animations by state; 142-145 charged"),
    ("whip spark", "$16 (slot 4)", 1, [125, 126], 1, 4, "SDE", "set 1 125-126"),
    ("landing dust", "4 (slots 1-2)", 3, R(37, 42), 2, 12, "SDE", "animation $1B"),
    ("Richter's death pieces", "1 (slots 1-15)", 1, R(98, 108), 15, 0, "SDEC", "his death: set 1 98-108"),
    ("debris", "$9A (slots $30-$3F)", 3, [21], 6, 0, "SDE", "richter_fall.c/debris_burst.c: marked floor only"),
    ("carriage pieces", "$21 (x10, more from $20)", 6, [9, 10], 18, 0, "S", "LoadRecordPlaceByKind st12.c:183"),
    ("horses", "$22 ($51-$52)", 6, R(1, 5) + R(19, 23), 2, 0, "SDE", "LoadRecordThenStepListByKind"),
    ("wheels", "$23 ($4B-$4E)", 6, [7, 8, 11, 12] + R(24, 27), 4, 0, "SDE", "LoadRecordSinkThenStepListByKind"),
    ("carriage rail", "$24 ($3B)", 6, [6], 1, 0, "SDE", "LoadRecordThenSinkByF3520"),
    ("driver", "$25 ($53)", 6, R(13, 18) + [28], 1, 0, "SD", "StateMachineWithSoundAndList"),
    ("rain/streaks", "$26 ($4F)", 6, [29], 1, 0, "SDE", "DriftRecordThenMoveWithJitter"),
    ("Death", "$27 ($19)", 4, R(1, 38), 1, 0, "D", "BossFrameRoutines st27.c"),
    ("scythe", "$28 ($18)", 8, R(1, 17) + R(47, 63) + R(106, 110), 1, 0, "D", "FollowObject19ThenStepListByMode st13.c"),
    ("$29 (Death's first form)", "$29 ($50)", 8, R(18, 39), 1, 0, "D", "SoundWhenHurtThenByStateBADE; then set 3"),
    ("$29 set 3", "$29 ($50)", 3, R(78, 101), 1, 0, "D", "its second state's set"),
    ("$2A ring of seven (set 8)", "$2A ($20-$26)", 8, R(40, 46), 7, 0, "D", "SpawnRingOfSeven; st13.c 025C:461"),
    ("$2A (set 3)", "$2A ($20-$26)", 3, R(56, 77), 7, 0, "D", "FallAlongListUntilGround/FallThenTurnAtTimerEnd"),
    ("$2D", "$2D ($50)", 8, R(64, 90) + R(93, 105), 1, 0, "D", "ScriptByWaveThenByStateBECE, states 0-3"),
    ("$2E", "$2E ($30)", 8, [111], 1, 0, "D", "StartAtX120OrApplyVelocity st11.c"),
    ("$2F", "$2F ($20-$3F)", 3, R(78, 101), 8, 49, "D", "SpawnType2FAtWaveMarks 025C:7ED; list $C076"),
    ("$30", "$30 ($20-$3F)", 8, R(64, 75) + R(79, 81) + [91, 92], 16, 62, "D", "SpawnType30EveryFourthFrame 025C:797; list $C0FC"),
    ("ending's Richter copy", "$53 then $31", 0, R(1, 121), 1, 0, "E", "the controller copies Richter's set 0 frame"),
    ("continue screen", "slots 0-7", 5, R(13, 20), 8, 0, "C", "after a game over"),
    ("continue screen", "slot 8", 3, [4], 1, 0, "C", ""),
]


def frame_stats(st, fr):
    """(cells, SNES objects, height, most objects a line, most slivers a line) of a frame, both facings' worst."""
    best = (0, 0, 0, 0, 0)
    for left in (0, 1):
        objs = S.frame_objects(st, fr, left)
        cells, lines_o, lines_s = set(), {}, {}
        top = bot = None
        for dy, dx, cell, big, hf, vf in objs:
            n = 32 if big else 16
            cells |= {cell + (k & 1) + 2 * (k >> 1) for k in ((0, 1, 2, 3) if big else (0,))}
            for y in range(dy, dy + n):
                lines_o[y] = lines_o.get(y, 0) + 1
                lines_s[y] = lines_s.get(y, 0) + n // 8
            top = dy if top is None else min(top, dy)
            bot = dy + n if bot is None else max(bot, dy + n)
        st_ = (len(cells), len(objs), (bot - top) if objs else 0, max(lines_o.values(), default=0),
               max(lines_s.values(), default=0))
        best = tuple(max(a, b) for a, b in zip(best, st_))
    return best


def kind_stats(st, frames):
    sets, _ = S.meta()
    fs = [f for f in frames if f in sets.get(st, {})]
    if not fs:
        return None
    rows = [frame_stats(st, f) for f in fs]
    union = set()
    for f in fs:
        for left in (0, 1):
            for dy, dx, cell, big, hf, vf in S.frame_objects(st, f, left):
                union |= {cell + (k & 1) + 2 * (k >> 1) for k in ((0, 1, 2, 3) if big else (0,))}
    return dict(frames=len(fs), cells=max(r[0] for r in rows), objs=max(r[1] for r in rows),
                height=max(r[2] for r in rows), line_objs=max(r[3] for r in rows), line_slivers=max(r[4] for r in rows),
                union=len(union))


def main():
    print("| kind | slot(s) | set | frames | at once | life | phases | largest frame: cells / SNES objects / height |"
          " most on a line: objects / slivers | all its frames: cells | source |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for name, kind, st, frs, n, life, ph, src in KINDS:
        k = kind_stats(st, frs)
        if not k:
            print("| %s | %s | %d | (frame 0: not drawn) | %d | | %s | | | | %s |" % (name, kind, st, n, ph, src))
            continue
        print("| %s | %s | %d | %d | %d | %s | %s | %d / %d / %d | %d / %d | %d | %s |" % (
            name, kind, st, k["frames"], n, life or "-", ph, k["cells"], k["objs"], k["height"], k["line_objs"],
            k["line_slivers"], k["union"], src))


if __name__ == "__main__":
    main()
