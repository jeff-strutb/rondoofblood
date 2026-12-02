#!/usr/bin/env python3
"""writers.py -- the background colours something can write while a stage is played, read from the game.

    python3 tools/snes/assets/writers.py [STAGE [CHARACTER]]

prints, for each stage (or the one given; STAGE hex), every play-time writer of background colour
found and the (palette, index) entries it writes, and the union: the entries room.py --pack mixed
keeps apart.

What writes the VCE's colours while a stage is played (asm/rondo; read, not sampled):

  - The script slots, run each frame by the stage overlay's RunScriptSlotsByPause at $829F
    (stage_script_slots.s; the same bytes in every stage overlay but four operand bytes) through
    the kind table at $82DB: kind 1 a list of palette loads (EffectList, as palettes.py reads it),
    2 a fade, 3 a shade, 4 one colour, 5 a flash, 6 and 7 a save and a restore of all 512 colours
    (the bodies are those of version 1A31 in effect_slots_census.s: EffectList1A31 $82E9,
    EffectFade1A31 $8362, EffectShade1A31 $840B, EffectColour1A31 $84FF, EffectFlash1A31 $8560,
    EffectVceSave1A31 $8539, EffectVceRestore1A31 $8543).
  - Nothing else in stage play writes background colour: the other VCE writes are ResetGameState
    (video.s, colours 0 and $100 set to 0 with the display off at a stage's start), raster effect
    8's colour change (raster.s, sprite palette 0 only), and menus (title, file, continue, ending).

Which scripts stage play starts (the call sites of StartScriptSlotKind1-4 and StartSoleScriptSlot,
channels.s; their vectors in vectors.s):

  - the object stream's handler 1 (StreamStartScript, object/stream.s:550), the script and slot
    from bytes 3 and 4 of a 10-byte record: every record of every stream an entry record of the
    stage names (SetUpStageObjects, system/stage_objects.s) is read here;
  - SITES below: each object or stage routine loaded in a stage that starts a script with a number
    from an operand or a table (file and line given for each);
  - in every stage: StageSubStepPlay's slow-timer script $09 (system/stage_play.s:194);
    StageScriptByWave (system/stage_tick.s:115-126) and StepStageSequence (system/stage_sequence.s:
    13-42), kind 4 from the tables at $8C3B and $8F64/$8F71 of bank $6B; the object loop's cue,
    kind 4 from the table at $A13C of bank $70 (object/object_loop.s:15, 160-170); the player's
    item, crash, hit and invincibility scripts, all list numbers below $80: every such list of the
    character's table at $9400 is taken (they set sprite colours only) except $0E, $0F and $10,
    which only the continue screen and the file menu start (menu/continue_screen.s:824,
    menu/file_menu.s:1301, 2306, 2319, 2770, 2897; stage_b_census.s:3601 is never loaded);
  - the flash (kind 5) of Richter's, Maria's and the stage's own objects (StartSoleScriptSlot).

How each kind changes colours, from the handlers' arithmetic:

  - kind 1 writes the colours its loads hold, at the loads' addresses;
  - kind 2 reads the 16 colours of each palette its list names and lowers each of the three
    components by one, not below 0, eight rounds: a function of the colour alone, so two equal
    colours both in its palettes stay equal; an entry in its palettes and one outside do not;
  - kind 3 (shade) is started by nothing in stage play (no call of StartScriptSlotKind3 is loaded);
  - kind 4 writes one colour at one address;
  - kind 5 saves the 256 background colours, writes one colour to every entry of each palette at
    $8692 for 15 frames, then writes the saved colours back: every background entry gets the same
    colour at the same time, so no two equal colours ever differ; it is not a reason to keep two
    entries apart unless its palettes leave some background palette out (checked here);
  - kinds 6 and 7 are started only by menus.

The set kept apart is: every background entry a started kind 1 list or kind 4 colour writes, and
every entry of a kind 2 fade's palettes. It is by stage and character, not by room: script slots
are not cleared when the room or the section changes (only ResetGameState at a stage's start
clears them, video.s), so a list started in one room keeps running in the next; and where in a
stage an object that starts a script is placed (its stream record, or the object that spawns it)
is not read here.

Not settled by this reading: stage $0C's scene $5E brings a second overlay in mid-play (its lists
and stream are taken, and the call sites of its object code that are listed below); a stream
record's handler 6 runs code the record points at (read for every such record of the measured
stages: each sets a flag or sends a sound, none starts a script or writes a colour).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import palettes  # noqa: E402
import sections  # noqa: E402

STAGES = (0x00, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x10)
KIND_STEPS = [0x82E9, 0x8362, 0x840B, 0x84FF, 0x8560, 0x8539, 0x8543]
MENU_LISTS = {0x0E, 0x0F, 0x10}
SETUP = re.compile(rb"\xa5\x83\x0a\x0a\xa8\xb9(..)\x8d\xd0\x26", re.S)          # SetUpStageObjects: lda zField83 ... lda RECORDS,y; sta LevelStreamLo
BANK_OFFSET = re.compile(rb"\x53\x20\x1a\x53\x40\xad(..)\x18\x65\xdb\x53\x20", re.S)  # tam #$20; inc; tam #$40; lda OFFSET; clc; adc zRamBaseBank; tam #$20

# Play-time call sites that start a script, by stage: (kind, numbers, where). Numbers are a list,
# or ("table", bank, address, count, or_mask, add) read from the stage's memory, or ("step", ...)
# for stage $02's table indexed by the section step and character.
SITES = {
    0x00: [
        (1, [0x82], "object/stage00_objects_a.s:87 FlyInAndAnnounce025B"),
        (2, [0x81, 0x82, 0x83], "object/stage00_objects_a.s:112,125,138 FlyInAndAnnounce025B"),
        (2, [0x80], "object/enemies_l8_st12.s:25 CountdownThenStartScript80"),
        (1, ("table", 0x70, 0xB4E9, 4, 0, 0), "object/enemies_l8_st12.s:375,392 StartRandomScriptWhenFlagged"),
        (1, [0x84, 0x86], "object/enemies_l8_st12.s:509,512 CountDownThenStartScripts"),
        (1, ("table", 0x70, 0xB64A, 8, 0, 0), "object/enemies_l8_st12.s:548,569 StartScriptAtTimerMarks"),
        (1, [0x8F, 0x90], "object/enemies_l8_st13.s:648 StartScriptByWaveBit"),
        (1, [0x8E], "object/enemies_l8_st11.s:78 StartBossWhenStageC0OrLoad"),
    ],
    0x02: [
        (4, ("table", 0x71, 0xC4B6, 16, 0x80, 0), "object/stage02_objects_d.s:224,235 FlickerColoursThenDrawWater051B (slot 8)"),
        (4, ("table", 0x71, 0xC4B6, 16, 0x80, 1), "object/stage02_objects_d.s:239 FlickerColoursThenDrawWater051B (slot 9)"),
        (1, ("step", 0x6B, 0x9C1A), "object/stage02_objects_d.s:476,494 StartScriptWhenOtherAdvances051B: the next step's start list"),
    ],
    0x04: [
        (4, [0x80, 0x81], "object/stage04_objects_a.s:352 PaletteSwapEveryThird07DA"),
        (1, [0x82], "object/stage04_objects_h.s:441 FallingSpikeTrap07E0"),
        (1, ("table", 0x71, 0xD8EA, 2, 0, 0), "object/stage04_objects_h.s:463,483 FlickeringTorch07E0"),
    ],
    0x05: [
        (1, [0x88], "object/stage05_objects_a.s:75 StartScriptAndVanish093A"),
        (1, [0x86], "object/stage05_objects_a.s:204 BannerSpelledOut093A"),
    ],
    0x09: [
        (1, [0x8D], "object/stage_loose_s_c.s:760 ShowMessage0ECC"),
    ],
    0x0A: [
        (1, [0x82], "object/calls_b15.s:273 ChannelScriptThenClear101F"),
        (1, [0x8A], "object/calls_b16.s:297 CloseDoorOnScreen7_101D"),
        (1, [0x87], "object/calls_b17.s:212 WakeOnRoute101F"),
        (1, [0x81], "object/calls_b40.s:361 SpillThenEnd101F"),
    ],
    0x0C: [
        (1, [0x8F], "object/calls_b12.s:308 LoadWithArmsAndScript12DD"),
        (1, [0x86], "object/calls_b19.s:396 CountThenFire12DB"),
        (1, [0x87], "object/calls_b5.s:502 SoundScriptEvery180_12DA"),
        (1, [0x86, 0x8A, 0x8F], "object/calls_b6.s:387,415,533"),
        (1, [0x8B, 0x8C, 0x8D, 0x8E], "object/calls_b8.s:463 ScriptsAtCounts12DC ($8B plus 0 to 3)"),
        (1, [0x16], "object/stage0c_objects_c.s:416 TallyBoard12CF"),
        (1, [0x88], "object/stage0c_objects_c.s:1028 StartSlot16KindByField92_12DA"),
        (1, ("table", 0x70, 0xB04C, 5, 0, 0), "object/stage0c_objects_c.s:1002,1036 StartSlot16KindByField92_12DA"),
        (1, [0x89], "object/stage0c_objects_c.s:1508 CountToSound12DF"),
        (1, [0x86, 0x87, 0x88], "object/stage_unreached_c.s:1381,1404,1456 (scene $5E's overlay)"),
        (1, [0x90], "object/calls_b5.s:591 LoadAboveAndScript13FB (scene $5E's overlay)"),
        (1, [0x89], "object/calls_b45.s:843 TimedCry13FD (scene $5E's overlay)"),
    ],
    0x10: [
        (1, [0x86, 0x88], "object/calls_b10.s:602,605 CountThenOutburst18DC"),
        (1, [0x83], "object/calls_b19.s:792 SwingThenScript18DB"),
        (1, [0x85], "object/calls_b19.s:898 MarkInPool18DD"),
        (1, [0x86, 0x84], "object/calls_b27.s:424,427 RaiseArmed18DB"),
        (1, [0x82], "object/calls_b4.s:624 LoadSpawnScript18DB"),
        (1, [0x85, 0x87], "object/calls_b7.s:900,903 ListThenTwoScripts18DC"),
        (1, list(range(0x89, 0x98)), "object/pickup_b.s:3846,3898,3927 SubStepPickup*18DA ($89, $8A on, $90 on)"),
    ],
}


class StageMemory:
    """One state of a stage's memory: the stage's load, or for stage $0C also after scene $5E."""

    def __init__(self, stage, character, scene=None):
        self.m = disc.Memory()
        self.m.start()
        self.m.stage(stage, character)
        if scene is not None:
            self.m.scene(scene)
        self.p = palettes.Palettes(self.m)
        b = self.m.bank[0x6C]
        kinds = [b[0x2DB + 2 * k] | b[0x2DC + 2 * k] << 8 for k in range(7)]
        if kinds != KIND_STEPS:
            raise ValueError(f"stage {stage:02X}: the script kinds at $82DB are not the stage overlay's ({kinds})")
        # The operands that differ between stage overlays: EffectFade's table for a negative number
        # (lda $xxxx,y at $837F), EffectColour's for a negative number (adc #lo at $8515, adc #hi at $851A).
        if b[0x37F] != 0xB9 or b[0x515] != 0x69 or b[0x51A] != 0x69:
            raise ValueError(f"stage {stage:02X}: the effect handlers' operands are not where the stage overlay has them")
        self.fade_neg = b[0x380] | b[0x381] << 8
        self.colour_neg = (b[0x516], b[0x51B])
        self.own_count = (self.fade_neg - self.p.own) // 2
        self.low_count = (self.p.word(0x9402) - self.p.word(0x9400)) // 2

    def byte(self, bank, addr):
        return self.m.bank[bank][addr & 0x1FFF]

    def list_entries(self, n):
        """Kind 1 list n: (timer, rounds, the VCE addresses its loads write)."""
        timer, rounds, loads = self.p.loads(n)
        return timer, rounds, sorted({(a + i) & 0x1FF for a, cs in loads for i in range(len(cs))})

    def fade_entries(self, n):
        """Kind 2 list n (EffectFade1A31): the 16 addresses of each palette it names."""
        y = (n << 1) & 0xFF
        table = self.fade_neg if n & 0x80 else self.p.word(0x9402)
        at = self.p.word(table + y) + 1
        out = []
        while self.p.byte(at) != 0xFF:
            base = self.p.word(at) & 0x1FF
            out += [(base + i) & 0x1FF for i in range(16)]
            at += 2
        return sorted(set(out))

    def colour_entry(self, n):
        """Kind 4 number n (EffectColour1A31): the one VCE address it writes."""
        a1 = (n << 1) & 0xFF                            # asl a; asl a: the second shift's carry goes into the add
        a2, c2 = (a1 << 1) & 0xFF, a1 >> 7
        if n & 0x80:
            lo, hi = self.colour_neg
        else:
            lo, hi = self.p.byte(0x9406), self.p.byte(0x9407)
        s = a2 + lo + c2
        at = (s & 0xFF) | ((hi + (s >> 8)) & 0xFF) << 8
        return self.p.word(at) & 0x1FF

    def flash_entries(self):
        """Kind 5's palettes (FlashPalettes1A31 at $8692): their addresses."""
        out, at = [], 0x8692
        while self.p.byte(at) != 0xFF:
            base = self.p.word(at) & 0x1FF
            out += [base + i for i in range(16)]
            at += 2
        return sorted(set(out))

    def streams(self, n_entries):
        """Every handler 1 record (script, slot, record address, position) of the streams the
        stage's entry records name."""
        code = bytes(self.m.bank[0x6B])
        a, b = SETUP.search(code), BANK_OFFSET.search(code)
        if not a or not b:
            raise ValueError("no SetUpStageObjects in bank $6B")
        rec_at = a.group(1)[0] | a.group(1)[1] << 8
        off_at = b.group(1)[0] | b.group(1)[1] << 8
        off = self.byte(0x70, off_at)
        banks = (0x68 + off, 0x69 + off)

        def byte(x):
            if 0x8000 <= x < 0xA000:
                return self.byte(0x6B, x)
            if 0xA000 <= x < 0xE000:
                return self.byte(banks[(x - 0xA000) >> 13], x)
            raise ValueError(f"a stream reads ${x:04X}")
        starts = set()
        for e in range(n_entries):
            q = rec_at + 4 * e
            ptr = byte(q) | byte(q + 1) << 8
            if not 0xA000 <= ptr < 0xE000:
                continue
            while not byte(ptr - 9) & 0x80:            # StreamWalkBack: the record before the start has bit 7 of its position's high byte set
                ptr -= 10
            starts.add(ptr)
        out = []
        for k in sorted(starts):
            while byte(k) & byte(k + 1) != 0xFF:        # StreamWalkForward: the end mark
                if byte(k + 2) == 1:
                    out.append((byte(k + 3), byte(k + 4), k, byte(k) | byte(k + 1) << 8))
                k += 10
        return out


def entry_count(s):
    """The stage's entry records: its table of pointers runs up to the first record."""
    at, low, n = s.entries_at, 0x10000, 0
    while at < low and n < 64:
        w = s.byte(at) | s.byte(at + 1) << 8
        if w > s.entries_at:
            low = min(low, w)
        at += 2
        n += 1
    return n


def starts(stage, character, mem, s):
    """Every (kind, number, where) stage play starts, read in `mem`."""
    out = []
    steps = sorted(s.maps())
    for script, slot, rec, pos in mem.streams(entry_count(s)):
        out.append((1, script, f"object/stream.s:550 StreamStartScript, record ${rec:04X} (position ${pos:04X}, slot {slot})"))
    for kind, numbers, where in SITES.get(stage, ()):
        if isinstance(numbers, tuple) and numbers[0] == "table":
            _, bank, addr, count, orm, add = numbers
            numbers = [((mem.byte(bank, addr + i) | orm) + add) & 0xFF for i in range(count)]
        elif isinstance(numbers, tuple) and numbers[0] == "step":
            _, bank, addr = numbers
            numbers = [mem.byte(bank, addr + (step + 1) * 2 + character) for step in steps
                       if (step + 1) * 2 + character < 6]
        for n in numbers:
            if n:
                out.append((kind, n, where))
    out.append((1, 0x09, "system/stage_play.s:194 StageSubStepPlay (slot 7)"))
    for addr, count, where in ((0x8C3B, 8, "system/stage_tick.s:115,126 StageScriptByWave"),
                               (0x8F64, 13, "system/stage_sequence.s:13,38 StepStageSequence"),
                               (0x8F71, 13, "system/stage_sequence.s:14,42 StepStageSequence")):
        out += [(4, mem.byte(0x6B, addr + i), where) for i in range(count)]
    out += [(4, mem.byte(0x70, 0xA13C + i), "object/object_loop.s:15,165 RunObjects' cue") for i in range(10)]
    out += [(1, n, "the player's scripts (object/player_input.s, richter_state.s, maria_*.s)")
            for n in range(mem.low_count) if n not in MENU_LISTS]
    return out


def writers(stage, character=0):
    """[(where, kind, number, background entries written, note)] and the union kept apart,
    a set of (palette, index)."""
    mems = [StageMemory(stage, character)]
    if stage == 0x0C:
        mems.append(StageMemory(stage, character, scene=0x5E))
    s = sections.Sections(mems[0].m)
    rows, keep = [], set()
    for mem in mems:
        tag = "" if mem is mems[0] else " [after scene $5E]"
        for kind, n, where in starts(stage, character, mem, s):
            note = ""
            if kind == 1:
                timer, rounds, addrs = mem.list_entries(n)
                note = f"timer {timer}, rounds ${rounds:02X}" + (" (for ever)" if rounds & 0x80 else "")
            elif kind == 2:
                addrs = mem.fade_entries(n)
                note = "fade: the same arithmetic on each colour of its palettes"
            elif kind == 4:
                addrs = [mem.colour_entry(n)]
            else:
                raise ValueError(f"kind {kind}")
            bg = sorted({(a >> 4, a & 15) for a in addrs if a < 256})
            rows.append((where + tag, kind, n, bg, note))
            keep |= set(bg)
        flash = mem.flash_entries()
        missing = sorted({(p, i) for p in range(16) for i in range(16)} - {(a >> 4, a & 15) for a in flash if a < 256})
        rows.append(("the flash (kind 5), FlashPalettes1A31 at $8692" + tag, 5, None, missing,
                     "every background palette, one colour each frame, then all restored" if not missing else
                     "leaves background palettes out: those kept apart"))
        keep |= set(missing)
    return rows, keep


def main():
    stages = [int(sys.argv[1], 16)] if len(sys.argv) > 1 else STAGES
    characters = [int(sys.argv[2])] if len(sys.argv) > 2 else (0, 1)
    for stage in stages:
        for character in characters:
            rows, keep = writers(stage, character)
            print(f"stage {stage:02X} character {character}: {len(keep)} background entries can be written in play")
            seen = set()
            for where, kind, n, bg, note in rows:
                if not bg and kind != 5:
                    continue
                key = (where, kind, n)
                if key in seen:
                    continue
                seen.add(key)
                pals = {}
                for p, i in bg:
                    pals.setdefault(p, []).append(i)
                desc = " ".join(f"{p}:" + ("all" if len(v) == 16 else "".join(f"{i:X}" for i in v)) for p, v in sorted(pals.items()))
                print(f"  kind {kind}" + (f" ${n:02X}" if n is not None else "") + f": {desc or 'none kept apart'}"
                      + (f" ({note})" if note else "") + f" -- {where}")


if __name__ == "__main__":
    main()
