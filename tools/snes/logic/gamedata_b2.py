"""gamedata_b2.py -- the constant tables of the stage 0 overlay that snes/game/enemies_l8_st13.s, spawn.s,
stream.s, stage_ending.s and stage00_objects_a.s read, taken from the user's disc at build time (called by
gamedata.py, which hands it the replayed memory).

Written to build/snes/logic/gen/batch2_data.inc, for snes/game/batch2_data.s:

  the animation lists   each list StepObjectFrames walks, as the disc has them (pairs of frames to hold and a
                        graphic, ended by a zero), one label each: AnimList_<address>
  the byte tables       as the disc has them, under the original's names (one block where the original's
                        tables are neighbours and an index may run from one into the next)
  the object records    the table of record pointers (ObjectRecordTable, 49 entries) turned into the
                        records' own addresses on the SNES, and each 12 byte record (ObjectRecord_<address>);
                        StageObjectRecords is the word the overlay holds at $8012 (OverlayObjectRecords)
  the handler tables    the object handlers the three dispatch routines jump through by state: the disc's
                        words are checked against the targets the port is written for, and the table is
                        written with the routines' own addresses
  the object stream     StreamData, the first 32 bytes of the stage's object stream (where LevelStream points; its
                        header is what StreamScrollStep reads), the pointer compared through the table's translation

The addresses a routine leaves in a pointer word (zTemp00-01 the handler, zTemp10-11 a list or a record,
zMultiplierLo-Hi the record table, LevelStream the stream) are original addresses; the proofs compare them
through the pointers returned here (gamedata.py writes them to pointers.json): one entry for each, the label
the address becomes and the original address it stood for.
"""
import os

OVERLAY = 0x70                  # stage 0's overlay: banks $70 at $A000 and $71 at $C000

LISTS = [0xB6DA, 0xB995, 0xBA0E, 0xBA9A, 0xBB69, 0xBC98, 0xBCCC, 0xBDCB, 0xBF16, 0xBF8E,
         0xBE46, 0xBE69, 0xBE84, 0xBE9D, 0xBEA4,
         # the lists the other objects of the stage hand StepObjectFrames in Stage 0's play (the cases' zTemp10-11)
         0xB1FD, 0xB208, 0xB213, 0xB21E, 0xB254, 0xB25D, 0xB2FA, 0xB2FF, 0xB612, 0xB6A4, 0xB79A, 0xC0FC]
# (name, bank, address, count, what it is); neighbours are one block, the first name leading
BYTES = [
    ("SeekObject19ThenHitAndClearTables", 0x70, 0xBBE5, 4, "the Y speeds' picks of SeekObject19ThenHitAndClear"),
    ("LoadRecordThrowByNumberVxLos", 0x70, 0xBD66, 40, "four bytes a throw (X speed, Y speed, low then high), then eight timers"),
    ("FollowObject19ThenStepListByModeFrames", 0x70, 0xBE33, 9, "the frame by slot $19's mode"),
    ("StageEndingSpeeds", 0x6B, 0x9049, 29, "the ending's speeds by step, from 1; its timers; its fade rows"),
]
NAMES_AT = {("LoadRecordThrowByNumberWorkEs", 0x70, 0xBD66 + 32), ("StageEndingTimers", 0x6B, 0x904F),
            ("StageEndingFadeRows", 0x6B, 0x9056)}
LIST_TABLE = ("FollowObject19ThenStepListByModeLists", 0xBE3C, 5)      # five list addresses, after the frames
RECORD_TABLE, RECORD_COUNT = 0xAC96, 49
RECORD_POINTER = (0x6B, 0x8012)
STREAM_AT, STREAM_END, STREAM_BANK = 0xAE56, 0xAE56 + 32, 0x6F
# the dispatch tables: name, address, [(the target the disc must hold, the routine it is)]
HANDLERS = [
    ("ByState025AAEFCHandlers", 0xAF0E, [
        (0xAF30, "StartBossWhenStageC0OrLoad"), (0xAF76, "CountdownThenNextState"), (0xAF95, "CountdownThenSpawnPieces"),
        (0xAFC1, "HoldScrollStepThenNextState"), (0xB09F, "SpawnRowsWhenScrollAtZero"),
        (0xB0CA, "StartChannel81OnceThenStepScrollTable"), (0xB0E7, "NextStateThenStepScrollTable"),
        (0xB0ED, "StageScrollTableVector"), (0xAFDE, "StepScrollThenMoveOrFadeOut"), (0xB068, "CountdownThenStartScript80")]),
    ("SoundWhenHurtThenByStateBADEHandlers", 0xBADE, [
        (0xBB1B, "LoadRecordAimAtPlayer"), (0xBB48, "StepListThenCountdownNextState"), (0xBB76, "StepListThenSound43AtZero"),
        (0xBB8F, "SeekObject19ThenHitAndClear"), (0xBC0D, "JumpByPhaseTable025C40D"), (0xBCFD, "StageFlyerSlow")]),
    ("ScriptByWaveThenByStateBECEHandlers", 0xBECE, [
        (0xBEE5, "LoadRecordWithSound1C"), (0xBEEE, "FollowObject19ThenLaunch"), (0xBF57, "StepListThenSpawnUntilHurt"),
        (0xBFA8, "StepListSlowSideways")]),
]


def build(m, gen):
    """Writes batch2_data.inc; returns (the pointer entries for pointers.json, 1 if a check failed)."""
    bad = 0

    def rd(b, a):
        return m.bank[b][a & 0x1FFF]

    def word(b, a):
        return rd(b, a) | rd(b, a + 1) << 8

    def bank(a):
        return OVERLAY if a < 0xC000 else OVERLAY + 1

    def block(b, a, n):
        return [rd(b, a + i) for i in range(n)]

    def rows(label, data):
        out = []
        for i in range(0, len(data), 16):
            out.append("    .byte " + ", ".join(f"${v:02X}" for v in data[i:i + 16]) + "\n")
        return out

    ptrs = []

    def pointer(label, lo, hi, values):
        ptrs.append({"label": label, "orig_lo": lo, "orig_hi": hi, "values": sorted(set(values))})

    out = ["; Made by tools/snes/logic/gamedata_b2.py from the disc (Stage 0's overlay, banks $6B, $6F, $70 and $71). Do not edit.\n"]
    for a in LISTS:
        data, i = [], 0
        while True:
            t = rd(bank(a), a + i)
            data.append(t)
            if t == 0:
                break
            data.append(rd(bank(a), a + i + 1))
            i += 2
        out.append(f".export AnimList_{a:04X}\nAnimList_{a:04X}:                ; ${a:04X}, {len(data)} bytes: pairs of frames to hold and a graphic, a zero ends it\n")
        out += rows("", data)
        pointer(f"AnimList_{a:04X}", a, a + len(data), [a])
    for name, b, a, n, what in BYTES:
        out.append(f".export {name}\n{name}:                    ; ${a:04X}, {n} bytes: {what}\n")
        data = block(b, a, n)
        cut = sorted(aa - a for nm, bb, aa in NAMES_AT if bb == b and a < aa < a + n)
        prev = 0
        for c in cut + [n]:
            if prev:
                nm = [nm for nm, bb, aa in NAMES_AT if bb == b and aa == a + prev][0]
                out.append(f".export {nm}\n{nm}:                    ; ${a + prev:04X}\n")
            out += rows("", data[prev:c])
            prev = c
    name, at, n = LIST_TABLE
    out.append(f".export {name}\n{name}:                ; ${at:04X}: {n} list addresses, the lists' own addresses on the SNES\n")
    got = [word(OVERLAY, at + 2 * i) for i in range(n)]
    for g in got:
        if g not in LISTS:
            print(f"gamedata: the list address ${g:04X} of {name} is not a list the port holds")
            bad = 1
    out.append("    .addr " + ", ".join(f"AnimList_{g:04X}" for g in got) + "\n")
    # the object records
    table = [word(OVERLAY, RECORD_TABLE + 2 * i) for i in range(RECORD_COUNT)]
    if word(*RECORD_POINTER) != RECORD_TABLE or table[0] != 0xAA11:
        print("gamedata: the overlay's object record table is not the one the port is written for")
        bad = 1
    recs = sorted(set(table))
    for r in recs:
        if not (0xAA05 <= r < 0xAA35 or 0xACF8 <= r < 0xAD40) or (r - (0xAA05 if r < 0xAB00 else 0xACF8)) % 12:
            print(f"gamedata: the object record ${r:04X} is not on a 12 byte boundary of the two runs the port holds")
            bad = 1
    out.append(f".export ObjectRecordTable, StageObjectRecords\nObjectRecordTable:                ; ${RECORD_TABLE:04X}: {RECORD_COUNT} record addresses, by type less one\n")
    for i in range(0, RECORD_COUNT, 8):
        out.append("    .addr " + ", ".join(f"ObjectRecord_{t:04X}" for t in table[i:i + 8]) + "\n")
    out.append(f"StageObjectRecords:                ; ${RECORD_POINTER[1]:04X} of bank ${RECORD_POINTER[0]:02X}: OverlayObjectRecords\n    .addr ObjectRecordTable\n")
    pointer("ObjectRecordTable", RECORD_TABLE, RECORD_TABLE + 2 * RECORD_COUNT, [RECORD_TABLE])
    for r in recs:
        out.append(f".export ObjectRecord_{r:04X}\nObjectRecord_{r:04X}:                ; ${r:04X}, 12 bytes: one type's record\n")
        out += rows("", block(OVERLAY, r, 12))
        pointer(f"ObjectRecord_{r:04X}", r, r + 12, [r])
    # the handler tables
    for name, at, want in HANDLERS:
        got = [word(OVERLAY, at + 2 * i) for i in range(len(want))]
        if got != [w for w, _ in want]:
            print(f"gamedata: {name} at ${at:04X} is {[hex(x) for x in got]}, not the targets the port is written for")
            bad = 1
        out.append(f".export {name}\n{name}:                ; ${at:04X}: the routine each state jumps to\n")
        out.append("    .addr " + ", ".join(nm for _, nm in want) + "\n")
        for addr, nm in want:
            pointer(nm, addr, addr + 1, [addr])
    # the object stream
    out.append(f".export StreamData\nStreamData:                ; bank ${STREAM_BANK:02X} ${STREAM_AT:04X}-${STREAM_END - 1:04X}: the head of the stage's object stream (its header, which StreamScrollStep reads; the walks that read the rest are not converted)\n")
    out += rows("", block(STREAM_BANK, STREAM_AT, STREAM_END - STREAM_AT))
    pointer("StreamData", STREAM_AT, STREAM_END, [STREAM_AT])
    os.makedirs(gen, exist_ok=True)
    with open(os.path.join(gen, "batch2_data.inc"), "w") as f:
        f.write("".join(out))
    return ptrs, bad
