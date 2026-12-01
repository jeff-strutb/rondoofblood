#!/usr/bin/env python3
"""hud.py -- what the game has drawn into the HUD's cells and colours, from its state in RAM.

The HUD is sprites over cells $180-$19F (VRAM $6000-$67FF). The game draws its numbers and its
health bar into that pattern memory itself, reading VRAM words back, masking and writing them,
and sets two of its colours with single-colour scripts. This module applies to a VRAM model
(video.py, after the stage's loads, the section's start list and the player's list) and a
palette model (palettes.py) the writes the game's routines leave, for each thing the HUD shows,
with its value as shown and no blend running. It follows the game's C (src/rondo/system/), and
every table and constant it uses is read from the loaded stage overlay, by the bytes of the
routine that uses it:

  - BlendStageTileRows (stage_tile_rows.c): a number's digit is a row of StageTileRows, five
    bytes; SetStageTileVramAddress (map_draw.c) points the VDC's read and write addresses at
    word StageTileVramAddress[step & $FE]; an even step writes each byte into five words
    (low byte: keep bits 0-3, OR the byte << 2; high byte: keep bits 2-7, the byte's top two
    bits in 0-1); an odd step writes the five words' high bytes (keep bits 0-3, OR the byte
    << 2), then at the next step's address the low bytes' bits 0-1 (the byte's top two bits).
    Both addresses step by the VDC's increment (zVdcCrHi bits 3-4) after each word.
  - The opening sequence (StepStageSequence, stage_sequence.c) runs a cycle of 27 counts: at
    each even count it starts a colour script in slots 2 and $0B and, from its table, a VRAM
    list ($61, $62, $63, and for $80 the list $64 plus the flag StageVar35BF); at count $11 it
    picks the numbers shown: with the flag clear the score (StageBlendOn+1 set,
    ClearStageStateBytes, BlendStageScoreRows), with it set the stock and the score to add
    (BlendStageStockRows, BlendStageScoreAddRows); at the last count the flag is toggled. The
    stage's start (SpawnStageObjectsRows01) starts list $65 first and sets the delay before
    the first cycle. The last cycle's lists cover every word the earlier ones and the start's
    list write, so the HUD's frame is that cycle's lists, whatever came before.
  - The numbers (StepStageFrame, stage_tick.c; stage_blend_steps.c, stage_blend_long.c,
    stock_display.c): with StageBlendOn+1 clear the stock is drawn at steps 0-1 and the score
    to add at steps 3-6 every frame (BlendStageRowPair); with it set the score's six nibbles go
    to steps 1-6 by BlendStageRowChanges, which draws a nibble only when it differs from the one
    shown, after ClearStageStateBytes has set those to 0: so a nibble that is 0 may never have
    been drawn, and is left as the list drew it (checked to be the digit 0's row, else it
    cannot be told). The hearts (zField94) are drawn at steps 8-9 when they change, so the
    value shown is zField95's.
  - The health bar (SetHealthBarAddress, StepStageFrame): each step of zField99 towards the
    health ORs $0F00 into the word of that level ($65xx: $5E minus the level, high nibble times
    8 plus low nibble) or ANDs it out; zField99 starts at 0 on entering a stage and the health is
    never more than $5C. So levels 1 to zField99 are set; a level above it, up to $5C, has been
    cleared or never set, which is the same when the lists left it clear (checked, else it
    cannot be told); the levels above $5C are never written.
  - The colours: StageScriptByWave starts the colour script its table names in slot 1 when it
    differs from StageVar3566+1, which keeps the one last started; a colour script (kind 4,
    EffectColour, effect_slots_census.c) writes one colour from a table of four bytes (VCE
    address, colour) through the pointer at $9406. The sequence's scripts in slots 2 and $0B
    are applied in the cycle's order, then the wave's.

What RAM alone does not say, and is taken as given: that a whole cycle of the opening sequence
has run since the stage started (StageSequenceDelay at 0 starts one; a pause also clears the
delay, and RAM does not tell those apart); and that the cycle's and the wave's colour scripts
ran after the section's own palette list played (true for a stage's first section, whose list
plays at the start, before the delay runs out). A state with the sequence or a score blend
running, or whose number mode does not match the last cycle's, raises ValueError.

    python3 tools/snes/assets/hud.py DUMPBASE STEP

applies the model to the disc's VRAM and palette (with the player's list when channel 7 is
idle) and compares with DUMPBASE.video the words of $6000-$67FF outside the player's cells
($6080-$61FF) and the colours of sprite palette 2 and of every address the model set.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import palettes  # noqa: E402
import video  # noqa: E402

OVERLAY = 0x6B
# BlendStageTileRows: stx zTemp04 / sta zTemp00 / asl / asl / adc zTemp00 / adc #lo / sta zTemp00 / cla / adc #hi
TILE_ROWS = re.compile(rb"\x86\x04\x85\x00\x0a\x0a\x65\x00\x69(.)\x85\x00\x62\x69(.)\x85\x01", re.S)
# SetStageTileVramAddress: lda zTemp04 / and #$FE / tax / lda T,x / ldy T+1,x / tax / jmp
TILE_ADDRESS = re.compile(rb"\xa5\x04\x29\xfe\xaa\xbd(..)\xbc..\xaa\x4c", re.S)
# SaveAndMapStageBanks, running into MapStageBanks: tma #$20 / sta / tma #$40 / sta / lda #offset / clc /
# adc zRamBaseBank / tam #$20 / inc a / tam #$40 (other routines map other banks the same way)
STAGE_BANKS = re.compile(rb"\x43\x20\x8d..\x43\x40\x8d..\xa9(.)\x18\x65\xdb\x53\x20\x1a\x53\x40", re.S)
# StepStageSequence's tables: slot 2's scripts, slot $0B's, the frames, the lists; then the list base
SEQUENCE = re.compile(rb"\xa6\x00\xbd(..)\xa2\x02\x20..\xa6\x00\xbd(..)\xa2\x0b\x20..\xa6\x00\xbd(..)\x8d..\xa6\x00"
                      rb"\xbd(..)\xf0.\x30.\xa2.\x4c..\xa9(.)\x18\x6d", re.S)
# SpawnStageObjectsRows01's end: stz StageShownStock / lda #$C0 / sta +1 / rmb5 zField8E / lda #list / ldx #ch / jmp
START_LIST = re.compile(rb"\x9c..\xa9\xc0\x8d..\x57\x8e\xa9(.)\xa2.\x4c", re.S)
# SetHealthBarAddress: lda zField99 / beq / lda #full / sec / sbc zField99 ... adc #high base / tay / jsr
HEALTH_BAR = re.compile(rb"\xa5\x99\xf0.\xa9(.)\x38\xe5\x99\x48\x29\x0f\x85\x00\x68\x29\xf0\x64\x01"
                        rb"(?:\x0a\x26\x01){3}\x18\x65\x00\xaa\xa5\x01\x69(.)\xa8\x20", re.S)
# StageScriptByWave: lda zWaveCounter / and #7 / and RichterItemReady / tax / lda T,x / cmp StageVar3566+1
WAVE = re.compile(rb"\xa5\x8b\x29\x07\x2d..\xaa\xbd(..)\xcd(..)", re.S)
COLOUR_POINTER = 0x9406         # EffectColour's table pointer, in the overlay at $8000 (bank $6C)
HEALTH_FULL = 0x5C              # the most health there is: RichterStart and MariaStart set it, the heals cap at it
                                # (richter_state.c, maria_frame.c, enemies_l8_st17.c, enemies_stage09_temp.c)
SEQUENCE_LAST = 0x1A            # StepStageSequence: the count that ends a cycle; the even counts before it are 0 to $18
STEPS_SCORE, STEP_STOCK, STEPS_ADD, STEP_HEARTS = (1, 3, 5), 0, (3, 5), 8

# Base RAM ($2000-$3FFF) offsets
R = {"score": (0x24, 0x25, 0x26), "vdc_cr_hi": 0x4B, "paused": 0x3B, "stock": 0x8D, "score_add": (0x96, 0x97),
     "hearts": 0x94, "hearts_shown": 0x95, "health": 0x98, "health_shown": 0x99,
     "count": 0x150F, "flag": 0x15BF, "shown_score": (0x150E, 0x1566, 0x15BE), "delay": 0x1617,
     "blend_on": 0x166E, "mode": 0x166F, "blend_step": 0x16C6}


class Vdc:
    """The VDC's VRAM ports as the HUD's routines use them: one read and one write address, each
    stepped by the increment after its word's high byte."""

    def __init__(self, vram, increment):
        self.vram, self.inc, self.unset = vram, increment, set()
        self.read_at = self.write_at = 0

    def set_addresses(self, address):
        """SetVramAddresses (map_draw.c): both addresses at one word."""
        self.read_at = self.write_at = address & 0x7FFF

    def read(self):
        w = self.vram[self.read_at]
        if w is None:
            self.unset.add(self.read_at)
            w = 0
        self.read_at = (self.read_at + self.inc) & 0x7FFF
        return w & 0xFF, w >> 8

    def write(self, lo, hi):
        self.vram[self.write_at] = lo | hi << 8
        self.write_at = (self.write_at + self.inc) & 0x7FFF


class Hud:
    def __init__(self, memory):
        self.m = memory
        code = bytes(memory.bank[OVERLAY])
        found = {name: pattern.search(code) for name, pattern in
                 (("rows", TILE_ROWS), ("address", TILE_ADDRESS), ("banks", STAGE_BANKS), ("sequence", SEQUENCE),
                  ("start", START_LIST), ("bar", HEALTH_BAR), ("wave", WAVE))}
        missing = [n for n, f in found.items() if not f]
        if missing:
            raise ValueError("the stage overlay has no " + ", ".join(missing) + " routine where the HUD's are expected")

        def word(g):
            return g[0] | g[1] << 8
        self.rows = found["rows"].group(2)[0] << 8 | found["rows"].group(1)[0]
        self.addresses = word(found["address"].group(1))
        self.stage_bank = found["banks"].group(1)[0]
        seq = found["sequence"]
        self.seq_scripts = (word(seq.group(1)), word(seq.group(2)))
        self.seq_lists = word(seq.group(4))
        self.list_base = seq.group(5)[0]
        self.start_list = found["start"].group(1)[0]
        self.bar_full, self.bar_base = found["bar"].group(1)[0], found["bar"].group(2)[0]

    def overlay(self, addr):
        return self.m.bank[OVERLAY][addr - 0x8000] if 0x8000 <= addr < 0xA000 else self._fail(addr)

    def _fail(self, addr):
        raise ValueError(f"the HUD's tables reach ${addr:04X}, outside the overlay")

    def stage_byte(self, addr):
        """A byte through MapStageBanks' mapping: zRamBaseBank + offset at $A000, the next at $C000."""
        bank = {5: 0x68 + self.stage_bank, 6: 0x68 + self.stage_bank + 1}.get(addr >> 13)
        if bank is None:
            raise ValueError(f"StageTileRows reaches ${addr:04X}, outside the stage banks")
        return self.m.bank[bank][addr & 0x1FFF]

    def tile_address(self, step):
        """SetStageTileVramAddress: the word StageTileVramAddress names for the step rounded down to even."""
        i = self.addresses + (step & 0xFE)
        return self.overlay(i) | self.overlay(i + 1) << 8

    def draw(self, vdc, step, row):
        """BlendStageTileRows with no blend running: row `row`'s five bytes at the step."""
        values = [self.stage_byte(self.rows + 5 * row + y) for y in range(5)]
        vdc.set_addresses(self.tile_address(step))
        if step & 1 == 0:
            for v in values:
                lo, hi = vdc.read()
                vdc.write((lo & 0x0F) | (v << 2) & 0xFF, (hi & 0xFC) | v >> 6)
            return
        for v in values:
            lo, hi = vdc.read()
            vdc.write(lo, (hi & 0x0F) | (v << 2) & 0xFF)
        vdc.set_addresses(self.tile_address(step + 1))
        for v in values:
            lo, hi = vdc.read()
            vdc.write((lo & 0xFC) | v >> 6, hi)

    def draw_pair(self, vdc, step, byte):
        """BlendStageRowPair: the low nibble's row at the step, the high nibble's at the next."""
        self.draw(vdc, step, byte & 0x0F)
        self.draw(vdc, step + 1, byte >> 4)

    def bar_address(self, level):
        """SetHealthBarAddress for zField99 = level."""
        value = (self.bar_full - level) & 0xFF
        lo = ((value & 0xF0) << 3) + (value & 0x0F)
        return (self.bar_base << 8) + lo

    def colour_script(self, number):
        """EffectColour (kind 4): (VCE address, colour) of script `number`."""
        if number & 0x80:
            raise ValueError(f"colour script {number:02X} is from the overlay's own table, which is not read")
        p = palettes.Palettes(self.m)
        at = p.word(COLOUR_POINTER) + ((number << 2) & 0xFF) + (1 if number & 0x40 else 0)
        return p.word(at) & 0x1FF, p.word(at + 2) & 0x1FF

    def apply(self, vram, colours, ram, idle_flag=0):
        """Apply the settled HUD to `vram` (0x8000 words) and `colours` (512) in place, from base RAM
        `ram`. Returns what was drawn and how many words read were unset in the model."""
        if ram[R["paused"]] & 0x02 or ram[R["count"]] != 0:
            raise ValueError("the HUD's opening sequence is running")
        if ram[R["delay"]] != 0:
            raise ValueError("no cycle of the HUD's opening sequence has run since the stage started")
        flag = ram[R["flag"]]
        cycle_flag = flag ^ 1
        score_mode = ram[R["mode"]] != 0
        if score_mode != (cycle_flag == 0):
            raise ValueError("the numbers shown are not the ones the last cycle of the sequence picked")
        vdc = Vdc(vram, (1, 32, 64, 128)[(ram[R["vdc_cr_hi"]] >> 3) & 3])
        notes = {}

        # The frame: the stage start's list, then the last cycle's lists in order.
        lists = [self.start_list]
        for i in range(SEQUENCE_LAST // 2):
            n = self.overlay(self.seq_lists + i)
            if n:
                lists.append((self.list_base + cycle_flag) & 0xFF if n & 0x80 else n)
        for n in lists:
            v = video.Video(self.m, idle_flag)
            self.m.on_call = None
            v.vram = vram
            video.run_numbered(v, self.m, n)
        notes["lists"] = [f"{n:02X}" for n in lists]

        # The numbers.
        if score_mode:
            if ram[R["blend_step"]] != 0 or any(ram[s] != ram[c] for s, c in zip(R["shown_score"], R["score"])):
                raise ValueError("the score's blend is running")
            for step, byte in zip(STEPS_SCORE, (ram[a] for a in R["score"])):
                for k, nibble in ((step, byte & 0x0F), (step + 1, byte >> 4)):
                    if nibble:
                        self.draw(vdc, k, nibble)
                    else:
                        before = list(vram)
                        self.draw(vdc, k, 0)
                        if vram != before:
                            raise ValueError(f"a 0 at score step {k} may never have been drawn, and the list's is not "
                                             "the digit 0's row: it cannot be told")
            notes["numbers"] = "score " + "".join(f"{ram[a]:02X}" for a in reversed(R["score"]))
        else:
            self.draw_pair(vdc, STEP_STOCK, ram[R["stock"]])
            for step, a in zip(STEPS_ADD, R["score_add"]):
                self.draw_pair(vdc, step, ram[a])
            notes["numbers"] = f"stock {ram[R['stock']]:02X}, score to add {ram[R['score_add'][1]]:02X}{ram[R['score_add'][0]]:02X}"
        self.draw_pair(vdc, STEP_HEARTS, ram[R["hearts_shown"]])
        notes["hearts"] = f"{ram[R['hearts_shown']]:02X}"

        # The health bar.
        shown = ram[R["health_shown"]]
        for level in range(1, self.bar_full + 1):
            vdc.set_addresses(self.bar_address(level))
            lo, hi = vdc.read()
            if level <= shown:
                vdc.write(lo | 0x00, hi | 0x0F)         # OrVramData $00, $0F
            elif level <= HEALTH_FULL and hi & 0x0F:
                raise ValueError(f"health bar level {level} is above the health shown and set in the lists: it cannot "
                                 "be told whether the game cleared it")
        notes["health_bar"] = shown

        # The colours: the last cycle's scripts in slots 2 and $0B, then the wave's.
        written = {}
        for i in range(SEQUENCE_LAST // 2):
            for table in self.seq_scripts:
                address, colour = self.colour_script(self.overlay(table + i))
                written[address] = ("sequence", colour)
        wave = ram[0x1567]                                  # StageVar3566+1
        address, colour = self.colour_script(wave)
        if address in written:
            raise ValueError(f"the wave's colour script and the sequence's both set colour ${address:03X}: their order cannot be told")
        written[address] = ("wave", colour)
        for address, (_, colour) in written.items():
            colours[address] = colour
        notes["colours"] = {f"{a:03X}": f"{c:03X} ({w})" for a, (w, c) in sorted(written.items())}
        notes["unset_words_read"] = len(vdc.unset)
        return notes


def main():
    import background
    import player
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    base, step = sys.argv[1], int(sys.argv[2])
    ram = open(base + ".ram", "rb").read()[32 * 8192:33 * 8192]
    m, s, vram, colours = background.section_view(ram[0x81] & 0x7F, step, ram[0x9F])
    if ram[player.CHANNEL_KIND] == 0:
        v = video.Video(m, 0)
        m.on_call = None
        v.vram = vram
        video.run_numbered(v, m, player.Player(m).list_for(ram[player.OBJ_FRAME]))
    notes = Hud(m).apply(vram, colours, ram)
    dv, dc = background.from_dump(base)
    hud_words = [a for a in range(0x6000, 0x6800) if a not in player.CELLS]
    bad = [a for a in hud_words if (vram[a] or 0) != dv[a]]
    hud_colours = sorted({int(a, 16) for a in notes["colours"]} | set(range(0x120, 0x130)))
    cbad = [i for i in hud_colours if colours[i] != dc[i]]
    print(f"{os.path.relpath(base)}: {notes}")
    print(f"  words of $6000-$67FF outside the player's cells that differ: {len(bad)}"
          + (f" ({' '.join(f'{a:04X}' for a in bad[:12])})" if bad else "")
          + f"; of sprite palette 2 and the colours set, differing: {len(cbad)}"
          + (f" ({' '.join(f'{a:03X}' for a in cbad[:12])})" if cbad else ""))
    return 1 if bad or cbad else 0


if __name__ == "__main__":
    sys.exit(main())
