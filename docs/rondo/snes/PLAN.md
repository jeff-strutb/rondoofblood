# Rondo of Blood on the SNES: plan

Target: SNES + SA-1 (10.74 MHz 65816) + MSU-1, ExHiROM-size cart. Branch `snes-port`.

**The architecture (Jeff's direction, 2026-11-28):** "The goal is not to make the SNES act like a PCE but to
port the pure game to the native power of an SNES." No imitation layer anywhere. The game logic comes from
the decompilation as native 65816 on the SA-1, with the typed C in `src/rondo` as its specification; every
hardware touch is rewritten for the SNES's own means, working from what each routine *does* (its C and its
header), not from its port writes. Code and data are placed and addressed at build time.

The palette and sprite census and the FXPak Pro check are in [CENSUS.md](CENSUS.md). Below, **measured**
means measured on this branch (how is given); everything else is a plan or an estimate and says so.

## 1. What the first prototype was, and what goes

The first prototype (commits `12be45e6`, `d01fa531`) translated every reached instruction of stage 0 and ran
it on an imitation of the PC Engine. It booted on bsnes, loaded stage 0 exactly as the original does
(bank for bank against the original's RAM), ran the stage's logic and drew its background. It also measured
why the imitation design cannot stand: **a stage frame took 2.7-5 frames of SA-1 time** (median 276-495% of a
frame; bsnes, SA-1 H/V counter, 64 frames each), and a timed build put **about 55% of that in the imitation
helpers**; PC samples put the rest mostly in the port traffic they serve (tile streaming and the sprite table
written a byte at a time through an imitated VDC port).

Under the new architecture these parts of the prototype are removed:

| Removed | What it imitated | Replaced by |
|---|---|---|
| VDC/VCE port emulation (`PortWrite`, `PortRead`, the lean VDC data-port helpers, `HwSt0-2`, register shadows) | the HuC6270/HuC6260 register protocol | native video routines (section 3) |
| The S-CPU's copy of PC Engine VRAM and colour table, the BAT/palette converters, the VRAM-write event ring | a PC Engine video chip on the S-CPU | buffers in the SNES's own formats (tilemap, OAM, CGRAM, HDMA tables) that the SA-1 fills and the S-CPU DMAs in vertical blank |
| TAM/TMA helpers, the MPR copy, `HwFar`, bank "homes" resolved at run time | the HuC6280 MMU | build-time placement (section 4) |
| Run-time overlay dispatch by first bytes (`Lookup` signatures), `HwJmpInd`/`HwCallInd`/`HwRtsDispatch` through an entry table | overlays at shared run addresses | jump tables and calls resolved at build time per scene; tables of code addresses rebuilt as 65816 addresses |
| `HwBlock` (byte-at-a-time TII/TIA/TAI through the ports) | block moves to ports | MVN or SA-1 DMA for memory, SNES DMA for video |
| `bios.s` (`cd_read` copying sectors, CD/ADPCM/backup answering "idle") | the System Card | build-time placement of scene data; MSU-1 for CD audio and ADPCM; SRAM for saves |
| PSG port writes (dropped in the prototype) | the HuC6280's PSG | an SPC700 driver (section 3) |

What stays: the translator's instruction-level work for pure logic (the 65C02 subset, BBR/BBS, RMB/SMB,
CLA/CLX/CLY, SAX/SAY/SXY, TST with the HuC6280's flags kept where they are read), the code map and
asmbuild's knowledge of what each scene loads where, the cart builder and the bsnes host and timing log.

## 2. The native machine

- **SA-1** runs all game logic, native mode, 8-bit A/X/Y where the 6502 semantics need it. Work RAM and the
  zero page/stack: zero page and stack in **I-RAM** (1-cycle) rather than BW-RAM (2-cycle), the two absolute
  aliases of the zero page rewritten (estimate: the largest single speed-up for the logic; to be measured).
- **S-CPU** owns the PPU: in vertical blank it DMAs the buffers the SA-1 filled (OAM, CGRAM, tilemap rows,
  tile blocks, HDMA tables) and reads the pads. It runs from WRAM so it does not hold the SA-1 off the ROM.
- **SPC700** runs a native sound driver; **MSU-1** streams CD audio and the ADPCM voices.

## 3. Each hardware routine family and its native replacement

Each family is identified in the filed assembly and C; the replacement is written from the routine's C and
header (what it does), and called where the translated logic calls the original.

| Family | Original (examples, filed names) | Native replacement |
|---|---|---|
| **Background map streaming** | `CopyTileBlockToVram`, `BlendStageTileRows`, `StageScrollStep`/`StreamScrollStep`, `RunTileScript`/`WriteTile`/`NextVramLine`, `DrawBlockColumn`/`DrawBlockRow`, `ClearStageBitRows`, `MaskVramRowsRandom` | the same map logic writing SNES tilemap entries (tile number, palette, priority, flips) into a WRAM-mirrored tilemap buffer; dirty rows/columns DMA'd in vblank. The PC Engine's 4bpp tile format is the SNES's, so tile data needs no conversion; the BAT layout (row-major 64 wide) becomes the SNES's 32x32 screens |
| **Tile and graphics loads** | `VramListRun`, `VramCommands*`, `CopyWordsToVdc`, the scene overlays' decompressors (the `call` ops of scene lists) | decompressed (or pre-converted at build time) into ROM in SNES order and DMA'd; decompressors that only produce VRAM data run at build time instead (estimate: most of them) |
| **Palettes** | `LoadPackedPalette`, the effect lists (`EffectList`/`Fade`/`Shade`/`Colour`/`Flash`, `EffectVceSave`/`Restore`) | the same effects on a CGRAM buffer in SNES colour; PC Engine palettes mapped to SNES slots by a per-scene plan from the census; scenes needing more than 8 BG palettes on screen use **mode 3's 8bpp BG1** (256 colours, tiles converted at build time) or a second layer, per scene |
| **Sprites** | `EmitObjectSprites` (frame descriptions: a count, then flags, Y, X, pattern, attributes per part; flags bit 0 is 32 wide, bits 4-5 the height, bit 3 / 7 the flips) and the sprite table address set each frame | **OAM built directly from the object slots and frame descriptions** each frame; the two SNES sprite sizes chosen per scene from the census; PC Engine 16x16 patterns become four SNES tiles by a byte permutation, done at build time for patterns in ROM and by a small per-frame upload for patterns the game streams (Richter's animation) |
| **Raster effects** | `RasterInterrupt` and the 30 `RasterEffectN` handlers, `WriteBandScroll`, the band tables | **HDMA** tables built each frame from the same band tables (scroll per band, background off below a line, sprite colours flattened = CGRAM writes by HDMA); **mode 7** where a stage's effect is a rotation or scale |
| **Display control and timing** | `FrameInterrupt`'s video part, `WriteScreenTiming`, `ResetDisplayControl`, `WaitVblankDisplayOff` | the SA-1's frame interrupt from the S-CPU's NMI; display on/off and layer enables as PPU register values in the vblank buffer |
| **Sound** | the PSG driver (`SoundFrameTick`, `sound_driver.s`), its data | an SPC700 driver playing the same sequence data: the PSG's 32-sample wavetables as BRR samples, its noise channel by the DSP's noise |
| **CD audio and voices** | `CdSearchTrack`, `cd_play`/`cd_fade`, `AdpcmLoad`/`ad_play` | MSU-1 tracks (CD-DA) and MSU-1 audio for the ADPCM voices (pre-converted at build time) |
| **Loading** | `LoadSceneScript`, `SceneReadSectors`, `StageLoad`, the scene lists | a build-time table of what each scene puts in each bank; "loading" becomes selecting that scene's code bank and data layout (section 4) |
| **Saves** | `bm_*` calls | BW-RAM/SRAM |

## 4. Memory and loading at build time

- **Code:** per scene combination (a stage's memory, as `codemap.py` builds it), its reached code translated
  into its own 65816 bank; the kernel is shared logic linked into each. Stage 0 with its boot phase measured
  at 56 KB of 65816 (one bank) in the first prototype; the native version drops the imitation sequences, so it
  is smaller (estimate).
- **Data:** each window access is resolved at build time from what the code map says is mapped there: in
  stage 0, 442 of 444 absolute window accesses have their bank known (measured, `inventory.py`), and become
  24-bit addresses into the scene's data in ROM, or BW-RAM for banks the game writes (measured: absolute
  stores only into banks $6A and $6E in stage 0).
- **Pointers:** stage 0 reads through 16-bit pointers 260 times (measured) whose bank the map does not know.
  Natively these become 24-bit pointers: the typed C names what each pointer points at (frame tables, map
  data, scripts), so the data tables holding such pointers are rebuilt at build time with 24-bit entries, and
  the code reads them with `[dp],Y`.
- **Runtime moves:** the code map models disc reads, but scene $12's overlay call moves code into bank $6C
  (found by the prototype; the original's RAM in the prologue confirms it). Each stage's phases are taken
  from the original's RAM at the stage (Beetle), as done for stage 0.

## 5. Work order for stage 0 (the next prototype)

1. Rebuild the translator's output without imitation: every window operand and pointer table resolved at
   build time for stage 0's two phases; jump tables rebuilt; the stage's scene data in ROM.
2. Background: the stage's map streaming writing an SNES tilemap; tiles DMA'd from ROM; CGRAM from the
   palette loaders; scroll bands by HDMA from the band tables.
3. Sprites: OAM from the object slots (`EmitObjectSprites`'s frame descriptions), Richter's streamed patterns
   uploaded; the two sizes for stage 0 chosen from the census.
4. Measure the SA-1's time per frame (the same H/V-counter log), screens against the original.

### 5.1 Step 1 as built: `tools/snes/native.py`

`python3 tools/snes/native.py [--stats]` writes `build/snes/native/game.s`, `stubs.s` and `game.json`
(untracked). One memory, stage00-R (the boot's scenes, Richter's, the stage's two, scene $12's move into
$6C): the boot phase's own code is only VRAM loads for the title, which go native, so there is no second
phase and no phase switch. Measured on this branch (the tool's output):

- **No MPRs at run time.** codemap follows every path with the banks it has mapped; `native.py` keeps its
  state per instruction (a node is disc address, run address, MPRs) and translates each instruction once for
  each set of banks that matters to it: the "live" windows, those it or the code it goes on to reads before
  they are mapped again (backward data flow over the node graph, calls included). 20,115 instructions become
  24,007 translated copies (1.19 each). TAM emits nothing (the next copy is the one for the new banks); TMA
  is the bank number codemap knows, a constant (the game stores it in RAM, so it stays exact).
- **Two refinements of codemap's state, in native.py, codemap.py unchanged:** a load from a bank the game
  never writes reads the stage's byte (codemap then knows banks the code takes from its own data:
  `StageStreamBankOffset`, `SetUpStageObjectsValues`); and the sound driver's three calls, which map its
  banks and put the caller's back, return the caller's banks (they go native).
- **Homes.** The game writes only work RAM, the kernel's $6A and $6E (every store the map reaches). BW-RAM
  bank $40 holds work RAM ($2000), $69, $6A, and $6B/$6D/$6E at $8000/$A000/$C000, their logical addresses;
  the data bank is $40, so 5,497 absolute operands are unchanged. Zero page and stack are in I-RAM (D = 0,
  S = $01xx). Every other bank is read only and lives in ROM from $C8 on, at the offset of the window it is
  read through (14 long operands, 141 with the data bank switched around one instruction).
- **Pointers.** (dp),Y reads the data bank at the pointer. Where the windows the pointer can reach are bank
  $40's, nothing changes (77 sites). Otherwise the windows are read from a ROM bank holding this copy's banks
  at $8000-$DFFF (20 sites), and where a pointer can be work RAM or a window (95 sites) its top bit chooses:
  below $8000 bank $40, at or above the ROM bank. `POINTERS` in native.py lists what a site's pointer can
  reach where it was read from the code (the tables it is loaded from, the routine's header).
- **Jumps.** 42 `JMP (abs,X)` tables are rebuilt in the code bank as translated addresses; 17 `JMP (abs)`
  through a pointer loaded from a table compare it with that table's words (codemap's list). Calls and
  jumps into another window go to the copy for the banks mapped there.
- **Hardware routines go native whole.** 163 routines (every one with an I/O operand, ST0-2, a block move to a
  port, an RTI, plus the PSG sound driver, ADPCM, CD audio, backup memory and disc loading) are not
  translated; their callers call `Native_<routine>` (`tools/snes/native/*.s`), and those not written yet are
  stubs that stop with their number (`game.json`: `natives_missing`).
- 57,258 bytes of 65816 (one bank, so JSR/RTS keep the original's two-byte frames, which the four routines
  that pull their caller's return address rely on).
- **50 sites stop** (`game.json`: `traps`), none yet known to be on the prologue's path: 17 are the end of a
  pointer jump's compare (no listed value matched), the rest are where codemap does not know a bank
  (`TerrainLookupB` and `SaveAndMapStageBanks` reached with MPR5-6 unknown; `DrawBlockColumn`/`Row`'s
  table read past $C000 with MPR6 $6E or unknown; the continue screen's fade) or a jump it did not follow
  (the calls through the stage overlay's vectors in the sound driver's banks, a codemap state the native
  sound calls no longer produce but whose copies are still translated).

## 5.2 Saves (Jeff's direction, 2026-11-28; design, not built)

The original keeps one backup file in the System Card's backup RAM through the card's `bm_*` calls:
`BackupRead` (0048:424) reads it to RAM at `SaveBuffer` ($7D00, kernel bank $6A), $90 bytes, under the file
name at $6C9A; `BackupWrite` (0048:443) deletes the old file and writes $7D00 back when `bm_free` leaves room
for $92 bytes; `BackupFormat` (0048:47A) formats the backup RAM. The game's own save code works only on the RAM
copy: `SaveProgress` (0045:3D7) reads the file, copies the character's progress into the slot `zSaveSlot`
names (`SaveSlotOffsets`, $53D4: where each slot lies in the file; `StagesReached` $3F43 and `StagesVisited`
$3F4D, stage bits by character, are what it copies) and writes it back; `SaveScore` (0045:3E1) first adds the
stage's score to the slot's BCD total (`SaveScoreTotal`, $7D1F), stopping at 999999.

Natively: the file is the same $90 bytes, kept in battery-backed BW-RAM at $43:F000-$43:F08F (outside every
home and buffer native.py and native.inc place), with a two-byte check word after it ($43:F090) standing for
the card's file header (present and whole). `Native_BackupRead` copies it to $40:7D00 (the game's
`SaveBuffer`, at its logical address in bank $40) and answers as `bm_read` does (found / not found, from the
check word); `Native_BackupWrite` copies $40:7D00 back and writes the check word, answering as the original's
path through `bm_delete`, `bm_free` and `bm_write` does with room always there; `Native_BackupFormat` clears the
file and its check word. `SaveProgress` and `SaveScore` stay translated logic. Nothing of the card's BRAM
format (its header, directory or free count) exists at run time. Cart header: map mode $23, cart type **$35**
(SA-1, RAM, battery) in place of $34, RAM size $08 (256 KB, all of BW-RAM, of which 146 bytes are the save).

## 5.3 Scenes and cutscenes (Jeff's direction, 2026-11-28; design, not built)

The opening, the endings and the in-stage scenes are drawn by the game's scene engine from disc data, with
ADPCM voices. They are ported as the stages are: the scene engine's code translated by native.py for each
scene's memory (codemap builds one per load sequence), its pictures through the SNES's own video (tilemaps,
OAM, CGRAM, HDMA, mode 3 where a scene needs more than eight background palettes: the opening's worst frame
needs 13, CENSUS.md), large graphics streamed through the **MSU-1 data port** (read by the S-CPU, which alone
reaches MSU-1: CENSUS.md) instead of placed in ROM, and the voices as MSU-1 audio through the sound agent's
mailbox.

What loads, from codemap's scene list (95 scenes; `Memories.layers`' sequences; measured with codemap, sizes
are the sectors each scene's ops read, 2 KB each): the boot's $04 (80 KB) and $06 (192 KB, one overlay call);
the scene sequences the mode code loads on the boot's: $05 (16 KB), $07-$09 (24 + 192 + 64 KB), $5C/$5D (192 +
24 KB), $5E (152 KB), $0E/$0F (192 + 32 KB), $0C/$0D (192 + 24 KB), $0A/$0B (192 + 24 KB), $02/$03 (192 + 24
KB), $58/$59 (192 + 88 KB), $5A/$5B (192 + 88 KB); each of the 96 KB-sector scenes ($02, $06, $08, $0A, $0C,
$0E, $58, $5A, $5C) makes the overlay call $82, which runs a VRAM list (graphics that native.py's build turns
into SNES data). The stages' scenes ($10-$57: 8 sectors for a stage's small part, 73-89 for its overlay,
calls $80/$81) are the stage path's.

Not yet established, and to be read from the scene engine's code before building: which sequence is which
scene (the opening, each ending, the in-stage scenes), what each draws per frame, and how much of its data the
scene engine reads while it plays (the bytes per frame the MSU-1 data port must stream), as opposed to what it
loads before. The numbers above are what is loaded before a scene runs.

## 6. Risks

1. **Pointer widths** (section 4): rebuilding pointer tables changes data layout; every reader must be
   found. The C's types are the inventory; a missed reader reads a wrong bank.
2. **Behaviour equivalence of rewritten hardware routines** cannot be judged at the port level any more
   (section 7).
3. **Palettes and sprite limits** beyond the SNES's (CENSUS.md).
4. **Code banks per stage**: whether every stage memory fits one bank is not measured.
5. **FXPak timing**: its SA-1 core is cycle-approximate (CENSUS.md); timings here are bsnes's.

## 7. Decisions needed from Jeff

1. **The bar a rewritten hardware routine is judged by.** The decomp's standard is behaviour exact at the
   level of memory and port accesses; a native video routine has no port accesses to compare. Proposal for
   your ruling: the game state (RAM) behaviour-exact as the C says, and the picture matched frame for frame
   against the original on Beetle from the same inputs. I have not adopted a standard myself.
2. **Pre-converting data at build time** (decompressed graphics, 24-bit pointer tables, mode 3 tiles, BRR
   samples): this changes the data the game reads from the disc's form to the SNES's. It follows "placed and
   addressed at build time", but confirm that data, not only code, may be transformed.
3. **Mode 3 versus palette merging** for the scenes with more than 8 BG palettes (CENSUS.md), per scene.

## 8. Reproducing what exists

```bash
python3 tools/snes/translate.py            # stage 0's code (still the imitation design's output)
python3 tools/snes/cart.py [--diag|--prof] # build/snes/proto/rondo-sa1.sfc (untracked)
build/snes/snesbox --core <srfx>/tools/toolchains/bsnes/bsnes_libretro.dylib --rom build/snes/proto/rondo-sa1.sfc --script S --out DIR
python3 tools/snes/look.py DIR NAME        # state, frame times
```

## Jeff's rulings (2026-11-28)

1. **The bar for a rewritten hardware routine:** game logic and game RAM stay behaviour-exact to the decomp's C. Each
   native video or sound routine is written to show the same thing (the same tiles, sprites, colours and scroll on
   each line), derived from what the routine does; no runner gates it. Screenshots beside the original are a demo,
   not a gate.
2. **Data is transformed at build time:** graphics pre-decompressed into ROM, pointer tables widened to 24-bit, mode
   3 tiles where a scene needs them, samples as BRR. The disc's bytes stay the source; the cart holds what the SNES
   uses directly.
3. Mode 3 or palette merging is decided per scene from the census.
