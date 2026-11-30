# Rondo of Blood on the SNES: plan

Target: SNES + SA-1 (10.74 MHz 65816) + MSU-1, ExHiROM-size cart. Branch `snes-port`.

**THE HARDEST RULE OF THIS PORT ([CLAUDE.md](../../../CLAUDE.md)):** a true native SNES port. Nothing imitates the PC Engine: no
static recompilation or translation (the game code is hand-ported from the decompilation's assembly and C), and no
layer that converts PC Engine-shaped output (sprite table, VRAM addresses, background map, palette or scroll writes,
PSG/ADPCM/CD) at runtime. Data is converted at build time; the code drives the SNES hardware directly. Jeff,
2026-11-29: "We are NOT building a static recombination here. We are NOT trying to imitate a PCE."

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
| **Sound** | the PSG driver (`SoundFrameTick`, `sound_driver.s`), its data | the game's driver hand-ported to the SPC700, writing the S-DSP where the original writes its chip: the notes as S-DSP pitches, the 32-sample waveforms as BRR instruments in six forms chosen per note, the balance as VOL, the noise as a recorded BRR sample, the sequences at SNES addresses (SOUND.md 2 and 9; built 2026-11-29) |
| **CD audio and voices** | `CdSearchTrack`, `cd_play`/`cd_fade`, `AdpcmLoad`/`ad_play` | MSU-1 tracks (CD-DA) and MSU-1 audio for the ADPCM voices (pre-converted at build time) |
| **Loading** | `LoadSceneScript`, `SceneReadSectors`, `StageLoad`, the scene lists | a build-time table of what each scene puts in each bank; "loading" becomes selecting that scene's code bank and data layout (section 4) |
| **Saves** | `bm_*` calls | BW-RAM/SRAM |

### 3.1 Scenes' data: ROM and MSU-1 (Jeff's ruling, 2026-11-29: "measure, then MSU-1 scene loads")

**How it meets the architecture:** code and the data code reads are placed in ROM at build time (one allocator,
layout.py); a scene's graphics, which only VRAM ever sees, are converted at build time and streamed from the MSU-1
data file into VRAM by the S-CPU when the scene loads (the SNES's own expansion port, DMA from $2001); nothing
imitates the disc or the PC Engine's memory.

**Measured (2026-11-29; codemap and native.py's graph for every one of codemap's 81 memories, vlists.py's runs of
every scene call and frame channel list; tools in the raster agent's scratch, reproducible from codemap.Memories):**
- Every scene load together: 7.5 MB read from the disc (7.17 MB of distinct sectors); 4.8 MB of it is what the 81
  memories hold when built.
- **Read by code** (executed, or read through an absolute operand, in any memory): **1.27 MB**; read only through
  pointers whose windows codemap does not know (conservatively any mapped bank): **0.57 MB** more.
- **Read only by the VRAM lists** (their sources, in no bank code reads): **3.39-3.67 MB** (the smaller excluding what
  pointers might reach); converted, the lists' output (distinct runs) is **4.5 MB** of VRAM words (409 runs of scene
  calls and frame channel lists; 9,760 channel-table entries did not convert: table reads past their end, which the
  next step separates from real lists).
- **Neither** (loaded, but in no memory's final banks read by code or lists): **2.2 MB**: data overwritten before any
  measured memory's end, lists not converted, or unused; not yet classified.
- The voices (the sound agent's BRR): 1.6 MB.

**Design.** ROM (4 MB, no MMC): the code banks, the banks code reads (1.27-1.84 MB of the disc's bytes, as window banks
by layout.py), the VRAM lists' descriptor tables. The MSU-1 data file: each scene's converted VRAM graphics (about 4.5
MB) as one run per scene load, which the native LoadSceneScript asks the S-CPU to stream into VRAM (seek, then DMA from
$2001 at the vertical blanks, the display off as the original's loads have it); and the voices, which the S-CPU feeds
the SPC700 from $2001. **Open before building:** the 2.2 MB "neither": if it is all VRAM-only or unused, ROM holds
about 1.3-1.9 MB of data plus the code; if all of it had to stay, about 4 MB of data, over with the code. The next step
classifies it (the memories at each scene load, not only at their end; the channel tables' real lengths).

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

## 4a. The native rule: what in the cart breaks it, and the native design (2026-11-29; design, not built)

CLAUDE.md's rule (Jeff: "We are NOT building a static recombination here. We are NOT trying to imitate a PCE. True
native snes port to true native snes hardware capabilities.") against the cart as it stands at 76225753. Shares are
of the SA-1's profile samples (`ncart.py --prof`, nprof.py, 55 frames a dump, the idle loop counted): normal play
(SA-1 frame ~1340), the opening frames (~90), the mask stretch (~1200).

| Part of the cart | What it takes in, and where | Imitation or build-time conversion | Profile share | The native replacement |
|---|---|---|---|---|
| The game code | native.py/translate.py: the HuC6280 code translated per bank copy (game.s) | Imitation: static recompilation | all of the game logic | Hand-ported 65816 from the decompilation's asm and C, routine by routine (FEASIBILITY "Game logic") |
| Sprites | the translated writer (loose_0261_000) builds a PCE SAT entry in zp $00-$07; sprites.s SatEntry, EmitCell, Piece16Tall, the slot cache (CellSlotW, SlotCellW, KeyW, FreeScan, Rehome, Plan*), PalSlot, SatDone turn it into OAM by PCE cell number | Imitation: a PCE SAT converted to OAM each frame, PCE cell numbers mapped to SNES VRAM at run time | 46.4% normal play, 39.7% opening, 23.0% mask stretch | Metasprites (below): the object code writes OAM from the object state; tiles placed at build time |
| In-place sprite graphics edits | vram.s NVReadWord/NVWriteWord/NVGetN/NVPutN/NVCellPlace/NVCellOwn, CellPool; AndVramData, OrVramData, MaskVramRowsRandom, BlendStageTileRows: PCE VRAM word addresses, PCE planar words, re-uploaded as SNES tiles | Imitation: PCE VRAM addressing and format at run time | 8.1% opening, 44.9% mask stretch | The edits retargeted at build time to the SNES tiles they change (tile, plane, row as SNES addresses); the hand-ported routines change SNES-format tiles in a BW-RAM copy and queue their DMA |
| Background map | map.s NativeMapWrite (BatWords shadow, MapFold, MapPut into MapBuf/MapCol), NativeBatRead (terrain reads the BAT back), CopyTileBlockToVram, NativeTileWord, NativeMapRebuild; vlist.s BAT ops | Imitation: the PCE BAT shadowed and folded | 1.3% / 0.7% / 0.4% | The stage's blocks converted at build time to SNES tilemap entries in the SNES map's layout; the hand-ported map streaming writes SNES entries; terrain from the game's own block data, not read back from a map |
| Colours | video.s NativeColour (GRB333 -> BGR555 each write), BgPalShadow, the palette 8-15 mapping; palette.s LoadPackedPalette, EffectColour/EffectFade reading colours back (NativeColourRead) | Imitation: PCE palette writes converted per write | under 0.1% | Palettes converted at build time to BGR555 with their SNES palette numbers; fades and flashes hand-ported to step BGR555 |
| Raster effects | raster.s: the PCE's per-band scroll writes and RCR steps turned into an HDMA table each frame | Imitation: PCE scroll writes to raster tables | 0.7% / 0.6% / 0.4% | The effects hand-ported to build their HDMA tables (and windows, colour math) from the game's state |
| Sound driver | spc/driver.asm before 2026-11-29: the game's PSG driver re-run on the SPC700 over PSG channel parameters (period, control, balance, 5-bit wave) that OutUpdate mapped to the S-DSP each tick; PITCHTAB by PSG period; the data at the PC Engine's addresses | Was imitation: a reproduction of the PSG (the rule's own example) | SA-1: 0.1% (the S-CPU and SPC700 carry it) | **Built (2026-11-29, Jeff's ruling 9: "Hand-port the game's driver"; noise ruling 10: "Recorded sample").** The game's driver hand-ported to the SPC700: where the original writes its chip it writes the S-DSP (pitch from SPitch/SStep by note and fine part, SRCN the waveform's BRR in the form SForm gives the note, GAIN by volume, VOL from BALVOL by pan; the noise the recorded sample at NOISEP's pitch); no PSG parameters or output pass; the sequences and tables moved to SNES addresses with every address in them relocated. Its whole state after every tick is the decompilation's driver's over the stage 0 run (2,924 ticks) and the test schedule (2,046), and every S-DSP value the conversion of the original's state: 0 differ (SOUND.md 7, 9) |
| CD audio, voices | snd.s/soundcall.s before 2026-11-29: mailbox entries named for the PCE calls (cd_play's track + 1, AdpcmLoad's image numbers, BIOS argument semantics); SoundCommand returning A = MPR4 | Was partly imitation: the MSU-1 and BRR voices are native, but the calls kept the PCE BIOS's shape and MPR4 | 0.1% | **Built (2026-11-29; Jeff, typed: "Port callers too").** The mailbox carries SNES requests (MSU-1 track played, looped, opened, faded over frames, stopped; the voices' context), the MSU-1 tracks fixed at build time (sndgame.py); no MPR4 in A; the ten game routines of stage 0 that read the PC Engine calls' returns or gave cd_fade its argument (callreaders.py) hand-ported (native/sndgame.s). The game's RAM after every game frame equal to the build before (1,677 frames; only zCdTrack, now the MSU-1 track, and the unused zCdPlayMode differ), the same requests and voice clips at the same game frames (SOUND.md 10) |
| Banks and memory | the PCE's logical map in BW-RAM bank $40 ($6A at $4000 ...), ROM_LAYOUT window banks, POINTERS, db_runs, snd_mprs, MPR save bytes | Imitation: MPR-style bank handling | inside the translated code | The cart's own layout: data at SNES addresses by rom_alloc, 24-bit pointers, no windows |
| The frame | frame.s FrameInterrupt/LateFrame: the VDC's vertical blank interrupt and the frame overlay's entries; sa1.s takes an S-CPU IRQ as the VDC's | Imitation: the PCE frame and vsync model | ~1% | An SNES frame: the S-CPU's NMI starts the SA-1's game frame; double-buffered OAM, CGRAM, tilemap and HDMA handed to the vertical blank |
| VRAM lists, scenes | vlist.s RunListChannel0251 and NativeVlScene run the game's list kinds; vlists.py converts the lists' graphics at build time | Mixed: the graphics are converted at build time (allowed), the list machinery keeps PCE VRAM addresses | small | The lists become build-time load records (SNES VRAM address, ROM source, length) the hand-ported loader DMAs |

**Jeff's answers (2026-11-29, typed):** the native design approved, except the run-time tile cache for interactive
stages (left out: "Then my answer will be true native": stage-part graphics sets and per-object dynamic VRAM slots,
both placed at build time, below). The sound driver: "Hand-port the game's driver" (SOUND.md, ruling 9). Noise:
"Recorded sample" (SOUND.md, ruling 10).

**The sprite design (native).**
- *Build time:* every stage's sprite sets (SpriteSetTable at $81A3 in the frame overlay, a word a set: the set's frame
  table; a frame: a count, then 5 bytes a part: SAT word 3's high byte (width, height, flips), Y and X offsets, the
  pattern's low byte, the pattern's high bits with priority and palette; spritedefs.py reads them all) become SNES
  metasprites: per frame, its SNES objects (16 x 16 and 32 x 32, a 32 x 64 as two, a 16 x 64 as four), each with its
  X/Y offset, its SNES tile, its flips and its palette bits; the mirrored form (SpriteMirrorWidth) made at build time.
  The pattern numbers (PCE VRAM cells) are resolved to SNES tiles by where the build places each cell's graphics: the
  lists that load sprite graphics (vlists.json; the cellog's load points: the entry, stage frames 11, 912, 1497,
  4652) give each stage part's cell contents, and the part plan (2b) gives each its SNES tile.
- *Run time:* the hand-ported object drawing (WriteObjectSprites/EmitObjectSprites' logic) takes each object's set,
  frame, position, facing and palette byte and copies its metasprite into OAM: X/Y added, flips applied, the
  palette (the object's palette byte replaces or adds, as EmitObjectSprites does) as the SNES palette the stage
  part's palette plan gives it. No SAT, no cell lookups, no slot cache.
- *What cannot be fixed at build time (evidence):* (1) the graphics a stage part needs in interactive play depend on
  the player (the prologue's run is input-free, later stages are not): the part plan covers the measured runs; for
  the rest, no run-time tile cache (Jeff: "Then my answer will be true native"): fixed per-stage-part graphics sets
  placed at build time, plus fixed per-object dynamic VRAM slots (Richter's, for one) whose current animation frame's
  tiles are DMA'd from SNES-format ROM when the frame changes, with no lookup; every part's and every slot's VRAM
  budget checked at build time; (2) Richter's streamed patterns (cells $182-$187,
  reloaded every few frames by the list channel: cellog 256-484 frames each in the prologue) are animation frames
  DMA'd into fixed SNES tiles, the source chosen by the hand-ported routine from build-time SNES-format graphics;
  (3) the masks and blends (MaskVramRowsRandom with zRandom, BlendStageTileRows by StageBlendStep) are computed at
  run time, on SNES tiles at build-time addresses; (4) frames with more than eight sprite palettes (two in the
  prologue's census, none in three cart runs) need the stage part's palette plan, decided at build time.
- *Expected* (from the profile and an estimate of the native path: ~40 SA-1 cycles an OAM object copied from a
  metasprite, ~100 an object, a frame's ~60 objects and ~30 objects): the sprite path from 46% of normal play's
  samples (about 30% of a frame) to about 3% of a frame; the opening frames from 103-112% to about 75-80% (one
  vertical blank each); the mask stretch's edits from ~45% of its samples to a few percent (whole tiles changed in
  SNES format, no per-word lookups); SA-1 frames finished of 3,000 from 2,627 to about 2,900 (the boot's ~85 and a few
  long frames remain).

## 4b. Phase 1: the build-time formats and the porters' interface (2026-11-29; in progress)

**Built: metasprites** (`tools/snes/port/metasprite.py`). Stage 0's sprite sets (SpriteSetTable $81A3; layer_draw.s
EmitObjectSprites) as SNES metasprites: per set, per frame, per facing, its SNES objects (16 x 16 / 32 x 32) with
their Y and X offsets from the object's place, their flips, the part's priority and palette, and the cell their
graphics come from (bound to an SNES tile by the placement below). Expected: spritedefs.py's stage00 count (578
distinct frames, 1,597 parts; 26 objects at most in a frame). Measured: 703 frames over the sets (578 distinct),
1,937 parts, 2,452 objects, 26 at most; **every part, both facings (3,874), drawn the PC Engine's way and from its
objects, pixel by pixel as (cell, pixel in the cell): 0 differ.** The palette byte of the object (replace or add) and
SAT word 3's priority flip from OBJ_SPRITE_FLIP stay run-time inputs of the object code, as in EmitObjectSprites.

**The placement (stage-part sets + per-object dynamic slots): measured, a decision needed before it is built.**
- Cells drawn per part of the prologue (Beetle, 4,841 frames; by set where a part's cells name one set): 20, 210,
  252, 258, 168 in all; set 6 (8 objects: the carriage and the horses) 126 of them in every part but the first; 194
  of the 399 cells the stage's frames use are in more than one set's frames (the sets share graphics).
- Per-object slots alone (each object's slot holding its current frame, the whole frame DMA'd on a change; the
  cart, 240 frames from power-on 2,400): 18 cells a frame on average (2.3 KB, ~14 lines of DMA), **55 at most**
  (7 KB: more than a vertical blank's ~3.7 KB), slots totalling 89 cells; set 6's objects change frame 772 times in
  240 frames, set 4's (Death) object 136 times with up to 23 new cells.
- Stage-part sets alone: the parts need up to 203 cells in window A (4a: more than 128 a band).
- **So a mix is needed**: the frames of an object's animation cycle that repeat (the gallop) resident in the part's
  set, the rest of the objects in slots, chosen at build time so every band's set and every vertical blank's slot
  uploads fit. The rule for choosing (which objects go to slots) is the open design point.

**The chooser** (`tools/snes/port/placement.py`, over the cart's 3,000-frame run traced every frame: snesbox `trace`
of the object tables and the zero page). Expected before it ran: the gallop's set 6 (the carriage and horses, 126
cells, 772 frame changes in 240 frames) resident; Death's set 4 (one object, 23-cell frames, 136 changes in 240) and
the rest in slots; the windows near full with set 6 resident (A ~100-125 of 128); slot uploads peaking at ~23-28 cells
in a game frame (Death's changes), against a room of 20 a vertical blank (2,560 bytes: ~15 of the ~22 lines the cart
left the cells): over in Death's change frames unless set 4 is resident too, which the windows may not hold.

**Measured: no assignment fits both budgets** (2,591 game frames; per part, every subset of its sets made resident
tried; windows 128 cells; room 20 cells a vertical blank, also tried at 24 and 29):

| part (run's stage frames) | best choice: resident / in slots | window A resident + slots | window B | windows fit | slot uploads a frame: most, median | frames over 20 (24, 29) |
|---|---|---|---|---|---|---|
| 0-10 | 5, 6 / - | 18 + 0 | 3 + 0 | yes | 0, 0 | 0 |
| 11-911 | - / 5, 6 | 0 + 134 | 0 + 99 | **no** | 62, 0 | 118 (84, 77) |
| 912-1496 | 4, 8 / 5, 6 | 86 + 40 | 0 + 41 | yes | 62, 8 | 152 (112, 112) |
| 1497-2591 | 0, 6 / 3, 4, 5, 8 | 77 + 46 | 118 + 5 | yes | 23, 12 | 5 (0, 0) |

Why: set 6 (the carriage and horses) alone needs 152 cells in window B in part 11-911 and 131 in 912-1496 (more than a
window as one resident set); as eight objects in slots it reserves 134 cells in A and its frame changes reach 62
cells in a game frame (7.9 KB: twice a vertical blank). Death's set 4 needs 85-99 cells in A resident, 23 a change in
a slot. Only the last part fits, with room 24. What would change the numbers (not built, a decision): parts finer than
the original's loads (the gallop's cycle resident per part, Death's frames by part), more bands than two (OBSEL's
name base switched at two lines), or the objects' slots sized and shared by part rather than one slot per object.

**Set 6 on BG2 (Jeff: "Is BG2 visually accurate to the game? If so that's fine"): measured from the trace, not
pixel-exact, stopped.** Expected before measuring: set 6's objects (the carriage, its wheels, the horses) moving
mostly together, a few relative layouts. Measured over the 2,591 game frames: 8-21 set 6 objects a frame; their
layout relative to each other changes in 2,442 of 2,590 frames (2,351 distinct layouts); the relative offsets take
all 64 (x mod 8, y mod 8) combinations (the most common (0, 7), (0, 0), (0, 4), (6, 0), (2, 0)). A BG layer moves
as one (one scroll, or one a line by HDMA) on an 8-pixel grid, so set 6 on BG2 pixel-identical needs its tiles
composed again each frame: the screen tiles it covers are a median 219 (7,008 bytes of 4bpp) and at most 648 (20,736
bytes) a frame, against ~3,700 bytes a vertical blank. Priorities, overlaps, palettes and the placement rerun (points
1, 2, 4, 5) were not measured: point 3 already rules out a pixel-exact BG2 within the vertical blank.

**Is the prologue input-free? No** (the question for an exact build-time schedule). Code: RichterFrame (01B9:04B,
asm/rondo/object/richter_state.s) gives Richter a forced pad while OBJ_WORK_E counts down, then calls RichterReadPad
and acts on zPadHeld/zPadPressed (RichterStateFrame, 01B9:1BE, reads zPadPressed). Measured: the cart's 3,000 frames
traced with no input and again with random presses from frame 300 (seed 5): the object tables equal up to game frame
1,541, then differ in 988 of the 2,522 game frames compared: Richter (slot 0, set 0) in 988, his weapon and
items (slots $50 and $18, set 8) in 315 and 159, Death (slot $19, set 4) in 152, and objects of sets 1 and 3 in 26-35.
So from game frame ~1,542 the prologue's object frames are not a function of the game frame alone: an exact schedule
built from one run does not hold for another; the placement for those objects needs a plan that holds for any input.

**The interface spec for porters (draft).** A hand-ported routine: reads and writes the game's RAM at the
decompilation's addresses (work RAM $2000-$3FFF as BW-RAM bank $40, zero page in I-RAM with D = 0: the game state
exact to the C); reads the stage's data from the build's SNES-form tables at 24-bit addresses (rom_alloc symbols: no
windows, no MPRs); writes video only through the SNES forms: OAM from metasprites (sprites), SNES tilemap entries
(background), BGR555 colours (palettes), HDMA tables (raster), SNES-tile edits (in-place graphics), each into the
frame's double buffers the NMI frame moves; sound through the hand-ported driver's command interface, CD audio and
voice lines through the MSU-1. Checked in place: the game's RAM against the decompilation's C (a RAM trace over the
3,000-frame run, frame by frame, of every byte the C writes) and the picture unchanged (0 of 20 dumps, nsat.py and
the screenshots). Not yet built: the tilemap, palette and memory-layout converters, the NMI frame.
## 4c. The sprite design that uses the SNES's capacity (2026-11-29; Jeff's rulings, not built)

**Where the time went.** The limit is the vertical blank's VRAM bandwidth, not the CPU. The cart sent 64-byte pieces,
each with its own register setup: 1,490 master clocks a piece, ~540 of them DMA. The DMA itself moves a byte per 8
master clocks (~165 bytes a line). And the sprites used two fixed 16 KB OBSEL windows of VRAM's 64 KB.

**The design.**
- **Full-strip uploads.** Sprite VRAM is laid out in full-width strips (16 tiles, 512 bytes a tile row). Each object
  frame's graphics are stored in ROM already in strip order, so a slot fills in one DMA (up to 28 cells, 3.5 KB).
  Expected room: ~40 cells a vertical blank with OAM, colours and map sent only when changed (~2.5x the cart's).
- **All of VRAM for sprites, by line.** OBSEL's name base and gap pick any two of the eight 8 KB tables. HDMA switches
  them by screen band, so every table the backgrounds don't use holds sprite graphics.
- **Residency by stage part** for the deterministic, repeating objects (the carriage, wheels, horses: set 6; set 5),
  their uploads scheduled ahead at build time.
- **Fixed per-object slots** for the objects that follow input (Death, set 4, kind $27 BossFrameRoutines 025B:471;
  its two objects of set 8, kinds $28 025C:5F8 and $29 025C:2C9; Richter's whip pieces, sets 1 and 3, kind 4;
  Richter, set 0, streamed by the game into fixed cells as the original does). Each slot is filled by one DMA when its
  object's frame changes; OAM is written from the metasprites and the slot's tile base. No lookup at run time.

**The input-driven demand (measured, both traces: no input, random input from frame 300).** New-frame cells a game
frame for these objects: max 23, 99th percentile 21, median 0. Largest frames: set 4 28 cells (frames 120-122),
set 8 28 (81-83), set 3 12, set 1 11, set 0 8; seen in the runs: set 4 23, set 8 6, set 3 1, set 1 3. All of them
changing at once to their largest frames: 87 cells. A code proof that they can't was judged too costly and may not
hold.

**Jeff's ruling, 2026-11-29: "Headroom + stress test."** Build with the ~40-cell headroom; the cart counts every
vertical blank whose uploads don't fit; a long automated random-input run searches for the worst case. Any overflow
is reported with its frame, and the fix is targeted residency for those objects. (An overflow would show one object's
graphics a frame late; game state is not affected.)

**Step 1's budget check, first result (2026-11-29, measured on the cart at cb35ec30).** The backgrounds use VRAM
tables T0 (BG1's map) and T1 (BG1's tiles) only; T2-T7 are free (384 cells). OBSEL can make one table common to every
band at most (base T2, the band's second table from T3-T6): 64 cells, 8 full-width rows. The input-driven objects
share lines with the gallop (Death -8..171, the gallop 128..207), so their slots go in the common table. By each
set's largest frame they need 96 cells (15 rows; kind $28 6 cells, proven from its table at $BE33 and lists at
$BE3C); the largest frames seen in the run ~46-50. Per frame at most 54 cells in a band. Held for a ruling; then
Jeff's question: Death on BG2 (below).

**Death on BG2 (Jeff: "Could Death be moved to the BG2 layer?"): analysis, not built. Expected before measuring:**
- (1) Priorities. Death (slot $19) is drawn after slots 84-87, 80-83 and 0-24 (the object list, $81BF) and before
  26-79, so the sprites in front of it are set 5, kind $29, the gallop ($22, $25), Richter, the whip and kind $28;
  behind it the carriage's kinds $21, $23, $24, $26. Expected: Death's parts all in front of the background (attribute
  bit 7), BG1's tiles all low priority, and every other sprite in front of the background. Then BG2 high priority for
  Death, OAM in SAT order, the sprites before Death S3 and after it S2, reproduce the PC Engine's order exactly (the
  SNES takes the first sprite in OAM order and then its level against the layers, as the PC Engine takes the first in
  SAT order and then its background bit). Overlaps with Death: kind $28 follows Death's place, so in most of Death's
  frames; Richter and the whip in some. Not exact if any part of Death or of an overlapping sprite is behind the
  background, if a frame's 64-sprite budget ends inside Death's parts, or if a line has more than 16 PC Engine sprites
  where Death is (the PC Engine drops sprites; BG2 drops none). Expected: none of these, or a handful of frames.
- (2) VRAM. Death's parts at offsets on the 8-pixel grid relative to each other would cost no tiles beyond its
  cells' (162 cells, 648 tiles, 20.7 KB over the stage; 85-99 cells a part, 10.9-12.7 KB); off the grid, each frame is
  cut again, ~60-110 tiles a frame. Expected: mostly on the grid, Death's tiles a part ~11-16 KB. Against VRAM: BG1's
  tiles and map 16 KB, BG2's map 8 KB (64 x 64), leaving 40 KB, of which sprites keep 24-32 KB (three to four
  tables): it fits only if a part's Death tiles are 8-16 KB, loaded at the part's start.
- (3) Palettes. Death's parts in one or two sprite palettes, its hit flash another (the palette byte, replace or add);
  BG palettes 3-7 free (stage 0's BG1 uses 0-2): expected to fit, if no 8 x 8 tile mixes pixels of two palettes.
- (4) Map and edges. Death's frames up to ~96 x 96: horizontally the screen shows all 256 columns of a 32-wide map, so
  a 64-wide map is needed; vertically 224 + the frame's height > 256, so 64 high. Expected: 64 x 64 (8 KB).
- (5) In-place edits. Expected: the mask stretch (power-on frames ~1125-1300, MaskVramRowsRandom) edits cells of
  Death's (its appearance). If so, the composed BG2 tiles need the same edits.

**Measured (the cart's 3,000 frames, 1,466 game frames with Death; the C's sprite writer modelled over the trace, each
pixel from the cells' graphics as CellSrc gave them that frame; scratch tools build/snes/s4c/tools): not pixel-exact,
and it does not fit VRAM. Not built.**
- (1) Priorities: exact. 0 pixels of Death's differ in all 1,466 frames, with the background opaque or not, under
  BG2 high priority for Death, BG1 all low (measured: 0 of its 4,096 map entries high), OAM in SAT order, the
  sprites before Death S3 and after it S2. Death's parts are all in front of the background; over Death's pixels the
  gallop ($22) and kinds $28, $29 and set 5 are in front, kind $26 behind. The 64-sprite budget never cut Death; 4
  frames have a line over the PC Engine's 16, none at Death. Better than expected (no exceptions).
- (2) VRAM: does not fit. Death's parts are off the 8-pixel grid relative to each other (15 of its 696 parts at an x
  and y offset that is a multiple of 8; the commonest (5, 2), (4, 0), (3, 0)), so each frame is cut into tiles of its
  own: the 26 frames shown in the run need **1,371** distinct tiles (43.9 KB, flips folded, the best grid offset per
  frame); all of set 4's frames, both facings, **2,196-2,326** a graphics version (70-74 KB), more than VRAM. Against
  the expectation (~11-16 KB a part): far over.
- (3) Palettes: not exact. Death draws in sprite palettes 9 and 10; both use colour indices 1-6 and 13-15, so they
  cannot share one BG palette, and 154 tiles in 8 of the frames shown (set 4 frames 7, 8, 15-20) hold pixels of both:
  a BG tile has one palette. Death's palette byte was 0 in every frame (no hit flash in this run).
- (4) Map: frames up to 13 x 13 tiles (104 pixels): a 64 x 64 map (8 KB), as expected.
- (5) In-place edits: none of Death's cells were edited in place in any frame Death shows (CellPool never holds one).
- **The slots' frames from the code** (after Death on BG2 was ruled out; every input-driven object seen in the no-input
  run and three random-input runs, seeds 1-3 from frame 300: sets 0, 1, 3, 4, 8):

  | object | slot | from the code | proven | cells (full rows) |
  |---|---|---|---|---|
  | Richter, set 0 | 0 | every set 0 frame draws from 10 cells ($182-$187 streamed, 4 in $1A0-$1A7): the game's own cells, fixed homes | yes | 10 (2) |
  | companions, kind 4 | 1, 2 | RichterCompanionKind4 (01BD:34A): set 3, animation $1B only (frames 37-42) | yes | 1 each (1 each) |
  | kind $28 | $18 | FollowObject19ThenStepListByMode: $BE33 by Death's mode 0-8, lists $BE3C 0-4; record frame 0 | yes | 6 (1) |
  | kind $29 | $50 | states 0-3 (025C:31B, 348, 376, 38F): list $BB69, set 8 frames 18-23 | states 0-3 | 3 (1) |
  | kind $29, state 4 | $50 | 025C:40D's phases: set 3, list $BCCC (frames 78-101), and seven kind $2A objects (slots $20-$26) | not excluded: nothing found sets its state 4, not proven | 12 (2), plus the seven |
  | Death, kind $27 | $19 | the lists loaded by constant pointers in overlays 025B and 025C: set 4 frames 1-110, largest 22 | no: three computed frame writes (025B FlyInAndAnnounce +$1E, LoadRecordPlaceByKind's table, 025C LoadRecordThrowByNumber +$28) and code outside the two overlays not covered | 23 (3); set max 28 (4) |
  | the whip, kind 1, set 1 | 3 | seen in the random runs (3 cells); not read yet. Richter's 29 object animations ($DA99) reach 11 cells in sets 1 and 3 | no | 3-11 (1-2) |
  | Richter's other objects | 3-15 | 23 kinds by RichterObjectKinds ($C3BE), sub-weapons among them: none seen; whether stage 0 can give an item is not proven | no | - |

  Total with the proven or scanned numbers: **47-55 cells** against the common table's 64, but **10-11 full rows** against
  its 8: it fits only with slots sharing cell rows (a slot in part of a row is two DMAs, its top and bottom tile rows).
  Not included: kind $29's state 4 (+9 cells and seven objects) and Richter's sub-weapons, which would not fit.
- **Step 1, the layout tool (`tools/snes/port/sprlayout.py`), first numbers (2026-11-29).** Measured first
  (`sprlayout.py measure`, traces of the cart: no input and two random-input seeds, 12,000 frames each):
  - Sets 5 and 6 and every cell's graphics are the same in every run by game frame g (the lists' loads at g 2, 836,
    900, 1485; Richter's $182-$187 apart), but for the wheels and three small objects (slots 59, 75-79: placed up to
    8 pixels differently) and the death sequence (sub-mode 4, from Richter's death: g 5,555 and 9,820 in the runs).
    From g 1,485 sets 5 and 6 repeat every 130 game frames until then.
  - The slots in T2 (Death 3 rows, Richter's 10 cells, kind $28 4 x 2, the whip 4 x 1, kind $29 4 x 2, the companions
    2 x 1 each): 6 cells of row 4 and row 7's first four spare.
  - Sets 5 and 6 at fixed places per epoch (one place a cell, the same in every band table it is drawn in, an
    upload whenever the place's content changes): placements exist for bands [0, 128), [128, 168), [168, 224)
    (T3, T4, T5) in 13-frame epochs, but they need **7,300-10,600 cell uploads in the first 1,741 game frames** (5-6 a
    frame) with **47-65 cells due in one vertical blank** at the gallop's steps; a single cell is two 64-byte DMAs
    (~2,900 master clocks), so ~7 fit the ~20,000 clocks a vertical blank leaves: 4,000-5,300 uploads late. The bound
    with places chosen freely each frame (Belady, which fixed metasprite tiles cannot use): 3,800-4,800 cells, 63-78
    in a frame on demand. The bottom bands' demand: 30-52 cells a frame, 94-180 distinct a part, against the 64 of the
    one table a band adds to the common one. **Stopped here: the gallop's residency does not fit the vertical blank
    (the brief's stop condition).**
  - Rerun as full-row uploads (`row_plan`: each band table 8 rows of 8 cells, a row written whole, 1 KB one DMA;
    places chosen as units come so the cells due together share rows; a unit's place the same in every band table
    it is drawn in; a place change is a new version of the frames that draw it). Band line 128: rows due a vertical
    blank median 0, 99th percentile 7, most 10 (241 of ~2,500 game frames over 4 rows, 360 over 3: the gallop's
    steps, from g ~400 on); 30 units with no place in their frame; ROM ~1.4 MB of row graphics for the frames
    before the loop and one period, 920 place changes. Bands at 128 and 168: 99th percentile 10, most 14, 5 without
    a place, ~1.7 MB. The greedy plan does not settle into the 130-frame loop (two periods differ), and its prefetch
    (rows of the next frames' units in spare room) made the peaks worse. Against an estimated 3-4 rows a vertical
    blank leaves (not measured yet: it needs the new vertical blank), the gallop's steps are 2-2.5 times over.
  - **OBSEL's name select per frame** (the coordinator's model; `tools/snes/port/plan4c/cover.py`, `windows.py`): the top
    band (above 128) on T3 (its cells 16-41 a part, the streamed and edited cells fixed there); below, each game frame
    picks one of T4-T6 by HDMA, each frame's cells all in the table it picks; cells drawn on both sides of the line,
    and the drifting ones, at the same index in every table (1-10 cells). **The loop (g 1,485 on) fits three static
    tables: 50, 35 and 52 cells (cut 128; 54, 54, 35 at cut 120), 20 duplicated, no uploads.** The parts before it do
    not fit static tables (56 maximal frame sets, 169 distinct cells in part 2-835), so they go in windows: two of the
    three tables a window, one kept, one filled during the window before. Cut 128: 192 windows (3-5 game frames the
    shortest), 1,016 row writes in g 0-1,484 (0.7 a frame), rows a vertical blank median 0, 99th percentile 4, most 4
    at a budget of 4, 7 rows late (the part starts at g 2, 836, 900); plus the loop's entry at g 1,485, where two of
    its three tables (~10 rows) can only be written once part 900's frames stop showing them. ROM estimated ~1.0 MB
    of row graphics (1 KB a write, before folding repeats) and ~0.4 MB of metasprite versions (192 windows + 3).
    Per cell instead of whole rows (`plan4c/percell.py`: a window's new table gets only the cells not already at
    their places): cut 128, 4,705 cells in g 0-1,484 (3.2 a frame), a vertical blank median 0, 99th percentile 7,
    most 7 at a room of 7, **239 cells late** (short windows and the part starts); the loop 0. Against the old cart
    (644ba83c + 03ae7cb1: under 2 cells a vertical blank on average, at most 7 a table, 5 cell-wait vertical blanks
    and 7 tables never shown in 3,000 frames): better in the loop, worse before it; the window planner extends each
    window as far as it can and does not minimise the changes, which is what a better planner would do next.
  - **The planner settled (`plan4c/tables.py` `plan`, band line 120)**: the lower band's T4-T6 seeded at each part's
    start from a greedy cover of its frames (645 cells, loaded in the 60 frames before the part: the stage's own
    loading time for g 2); each frame picks the table holding most of its cells; a missing cell goes into the place
    with the most room before it (last shown longest ago, up to 8 frames), then the one needed furthest ahead. Before
    the loop **1.36 cells a frame** (old cart: under 2), the loop **0** (its tables static after the first period);
    late cells at a room of 7, 10, 14 cells a vertical blank: 195, 7, **0**; 621 metasprite versions (~60 KB) and
    1,737 scheduled loads (~10 KB). Expected for step 2: per-cell uploads with up to eight DMA channels started
    together (~1,600 master clocks a cell), so 14 cells ~22,000 clocks beside OAM and colours.
- **Step 2-3 built (2026-11-29; work in progress).** `tools/snes/native/objsprites.s`: WriteObjectSprites and
  EmitObjectSprites hand-ported (the object list, each part's tests, the 64-sprite budget, the RAM the C leaves but
  zTemp00-07), OAM from the metasprites (`tools/snes/port/sprgen.py`: 0.83 MB: records, slot graphics, the sets 5 and
  6 states and loads, the fixed places, the palettes by part); `scpu.s` SprVblank/SprRing (OAM, sprite colours when
  changed, OBSEL by HDMA channel 7 at line 120, the slots by DMA, the cell ring); `vlist.s`'s cell ops and `vram.s`'s
  edits give the fixed places their graphics; `sprites.s` (the slot cache), the translated writer and its splices,
  the line interrupt at 160 gone. Counters always on ($42:1480: vertical blanks ending with loads waiting, the most
  waiting, objects with no slot or too large, frames with palettes 3 and 4, objects past OAM's 128, objects with no
  metasprite). **Measured** (bsnes, 3,000 frames from power-on, no input): **2,832 SA-1 frames finished** (old cart
  2,627); counters 338 / 191 / 0 / 0 / 14 / 1,913; the pending picture against the PC Engine's (`tools/snes/port/
  sprcheck.py`, 12 dumps 7 frames apart from frame 2,007): **10 of 12 pixel-identical**, 2 (game frames 1,840 and
  1,882: loop phases 95 and 7) with the horses (slots 81, 82) drawn from the wrong cells. Not done: why those two
  phases; the 1,913 objects with no metasprite and the 338 late vertical blanks; the RAM check; the stress test;
  the video. The planner's numbers with every game frame planned (`plan4c/tables.py`, band line 120): 1.45 cells a
  frame before the loop, 0 in the loop, 236 late cells at a room of 14 (230 of them the parts' seeds at g 0, 836,
  900, 1485).
- **The objects with no metasprite and the two bad phases (2026-11-29): one cause, fixed.** Traced (objects' sets
  and frames and the state every frame, 3,000 frames): of the 1,913, the ones before the game's frames had RAM not
  yet set up; the rest were sets 5 and 6 (the horses 81, 82, the wheels 75-78, 83), 690 of them with a part on the
  picture. Two causes. (1) The cart's g ran **one behind** the timeline's in every frame (2,803 of 2,803): the
  timeline's g 0 is the stage's first frame in mode $05 (sprlayout.py trace_frames), one tick before the first
  object write, where the cart started its count; each frame used the state of the frame before, so where the
  horses change frame the record was missing or its cells elsewhere (game frames 1,840 and 1,882). The count now
  starts at 1. (2) A record was left out when any of the frame's cells had no place in the state, though the planner
  places only the cells on the picture (an object off the screen's edge took the whole horse with it): the record
  is now kept, such an object flagged not drawn (flags bit 2) and counted when it is on the picture (+14).
  **Measured** (3,000 frames, no input): **12 of 12 sampled pictures pixel-identical**; objects with no metasprite
  **0**; flagged objects on the picture **1** (the planner's 3 cells with no room, g 873, 1,462, 1,467: item 3);
  counters 357 / 196 / 0 / 0 / 14 / 0 / 0 / 1; **2,759 SA-1 frames finished** (old cart 2,627; fewer than the
  2,832 before because the horses and wheels are drawn now).
- **The hearts' digits drawn as two blocks: vram.s, from before 4c.** NVGetN and NVPutN (the runs of words the
  stage's edits read and write) kept their buffer index in X across NVCellPlace, which leaves X the cell x 3: a
  run's five words were all read into and written from NVBuf + 3 x cell, so BlendStageTileRows wrote one word to
  all five rows (the hearts' cells $194-$195, rows 6-10, plane 0: solid blocks), and wrote past NVBuf.
  X is kept around the call now; the digits are right (the pool's cell matches the glyphs, sprcheck identical).
- **Loads late at the part starts, and the real vertical blank room (2026-11-29).** The old counter (+0, vertical
  blanks ending with loads queued) counted loads posted early as well. New, always on: each ring entry carries its
  due game frame (SdLoads' last byte: frames ahead; the cart's own uploads due at once), the hand-over the table's g;
  after the ring stops, entries due by the table shown are late (+16 vertical blanks, +18 halves, +24 the most at
  once); +20/+22 the fewest and most 64-byte halves moved when the line limit ended the ring. Measured before
  changes (3,000 frames): **291 late vertical blanks, 6,540 late halves**, 4,856 at g 828-937 and 777 at g
  1,483-1,499; the room **9-10 halves (~5 cells)** where the line ended it, 16% of those vertical blanks none (the
  planner had assumed 14 cells). Where the vertical blank goes (`ncart.py --diag`, NmiLines, median line): starts
  225, sprites' hand-over to 232, the map to 239, raster to 241, the ring to 250, background uploads to 250; lines
  254-261 unused. Three changes, each measured:
  1. The planner (`plan4c/tables.py`): a part's seeded units are loaded at their first use, not all at the part's
     start; the table holding most of the part's first 8 frames' units is kept off the picture the 30 frames before
     the part, so its seeds go up then. Planner: late cells at room 14 **236 -> 0**, 1.85 cells a frame before the
     loop, the loop 0. Cart: 6,540 -> 3,552 late halves (the g 1,485 burst gone).
  2. The ring may start loads until line 257 (was 250) when no background upload waits. Cart: 3,552 -> 323; the
     line-limited vertical blanks 370 -> 86, their room 14-16 halves.
  3. The ring's loop: channel 0's registers by direct page, the line read every second load, one width switch a
     load. Cart: **323 -> 120 late halves** (28 vertical blanks, 18 at most at once), the room **18-20 halves**
     (6-8 while background uploads wait: then the ring stops at 250). The schedule's room set to the measured 7
     cells (no change in the cart's lateness).
  **Now** (3,000 frames, no input): late **120 halves** (60 cells; 116 before the loop: g 836-901, where the part
  loads' background uploads hold the ring to line 250, and the cart's own uploads of streamed cells to their four
  fixed places, 8 halves a cell, add 8-10 halves a frame to the schedule's 12-28 there); 12 of 12 sampled pictures
  identical; counters 36 / 18 / 0 / 0 / 14 / 0 / 0 / 0 / 28 / 120 / 8 / 20 / 18; **2,756 SA-1 frames finished**.
  Not met: 0 late before the loop.
- **The RAM check, the stress test and the video (2026-11-29, at f1b9b191).** RAM (`tools/snes/port/sprram.py`:
  every frame traced on the cart before 4c and this one, 2,571 game frames compared by g): 229 addresses differ, all
  accounted for: zTemp00-07 (the SAT entry, not written by design); the stack page (other code, other return
  addresses); zFrameCount (vertical blanks: timing); zCdPlayMode, zCdTrack (the sound work, after the old cart was
  built); StageMaskBuffer from g 836 (MaskVramRowsRandom read its $40 words through NVGetN, which the old cart got
  wrong: the vram.s fix). Tables never shown in 3,000 frames: 12 (old cart 7); SA-1 frames finished 2,756 (old 2,627).
  **Stress** (`tools/snes/port/sprstress.py`: 4 seeds x 10,000 frames, random buttons held 1-30 frames, START never
  pressed, dumps every 1,000 frames checked by sprcheck): no objects with no metasprite in any; late halves 132-184 a
  run (18 at most at once). Failures, three of them:
  1. **The stage's ending** (seeds 1, 3, 4: Richter alive to g ~7,190): sets 5 and 6 draw objects the measured
     timeline never had (1,100-1,302 objects on the picture with no place: not drawn), and about 90 frames later
     the ending's edit stops the SA-1: trap $8001, `Native_ClearStageBitRows` not written (game.json
     natives_missing[1]; vram.s's family, not the sprite path).
  2. **Slot objects and frames the slots' proofs did not cover** (all seeds; 129-5,519 slot misses a run, the
     objects not drawn): set 1 frames 98-105 on objects 1-8 (5,197 frames in seed 2), set 1 frames 2-14 and 30-31 on
     object 3, set 3 frames 56-98 on objects 32-38 and 80, set 8 frames 24-111 on objects 32-48 and 80 (object 48
     frame 111: 3,093 frames). SdSlotOf gives slots to the proven objects only; these need slots (and sizes) by
     the headroom-and-stress ruling, a design decision for the slots' count and VRAM.
  3. The pictures that differ in the dumps (st1 d5-d7 after the trap; st2 d4-d6, st3 d6-d7, st4 d7) are those
     objects.
  **`Native_ClearStageBitRows` written** (vram.s, hand-ported from 024F:2DF: four words from zTemp08-09 + zTemp0F's
  high nibble, $10 apart, each ANDed with StageClearBitLo/Hi by zTemp0F's low nibble through NVReadWord/NVWriteWord,
  zTemp0F on by $23). Seed 1 again: no trap; 9,692 frames finished (7,280 before, stopped at g 7,276); the ending's
  objects still have no slot or place (slot misses 18,200, unplaced 28,254: the kinds' budget, next).
  **The vertical blank, step by step** (`tools/snes/port/sprvblank.py` over the `--diag` cart, 869 vertical blanks of
  3,000 frames, no input; lines of 1,364 master clocks from line 225, each step net of its mark's 0.77 line; median /
  90th percentile): entry 0.5 / 0.5 (the handler's first instruction); OAM (544 B by DMA, every new table) 3.8 / 3.8;
  sprite colours 0.1 / 1.9 (256 B when changed); slots 2.0 / 15.1 (a slot's graphics when its frame changes: up to
  3 KB, 18 lines, for a full-width slot of 3 rows); the hand-over's rest 0.05; background colours 0.1 / 1.9; the map
  (MoveMap) 4.6 / 4.6 every frame; raster's HDMA tables 1.0; registers 0.2; the ring 2.5 / 15.3; background uploads
  0.1 / 0.1; left before line 262 7.4 / 20.6 (the ring empty, or stopped at 257). The theoretical vertical blank: 37
  lines, ~6.3 KB of DMA at 8 master clocks a byte (~170 B a line). Where the time goes at the median: OAM 3.8 + map
  4.6 + raster and registers 1.2 + entry 0.5 = 10.1 lines fixed a frame; slots and the ring take what changes. What
  is left to win: the slots' peaks (a slot's whole frame every change, 90th percentile 15 lines: per-cell
  changes or smaller slots), the map's 4.6 lines every frame, OAM's full 544 B (the high table and the used
  entries only: up to ~3 lines on a light frame), and the per-load overhead of the ring (~0.55 line a 64-byte load
  against 0.38 for its bytes).
  **Video**: build/snes/shots/native-4c-50s.mp4 (50.0 s from power-on, 512 x 448, 60.0988 frames a second, sound at
  48 kHz from the core: snesbox `--wav`, `--raw` piped to ffmpeg).
- **Stage 0's object kinds from the code, and the sprite budget from them (2026-11-29).** The objects come from no
  spawn table (stage 0's StageSpawn A and B tables are empty) but from the object bank $70 (sector 0259: RunObjects
  from slot $10, DispatchByKind's table at $AB3A, kinds $01-$30), the level stream's records at set-up, and what those
  spawn. By kind (sets, frames the code can set; slots; who makes it):
  - The stream at set-up: $20 the controller (slot $10, set 3 frame 0); $21 x10 ($2E-$37, set 6 9-10); $22
    ($51-$52, set 6 1-5, 19-23); $23 ($4B-$4E, set 6 7-8, 11-12, 24-27); $24 ($3B, set 6 6); $25 ($53, set 6 13-18,
    28); $26 ($4F, set 6 29); $27 Death ($19, set 4 0-38); $2C ($3A, set 3 frame 0).
  - Death's: $28 ($18, set 8 0-17, 47-63, 106-110); $29 ($50, set 8 18-39, then set 3 78-101); $2A x7 ($20-$26,
    started by $29: set 8 40-46, then set 3 56-77, FallAlongListUntilGround 025C:461 and FallThenTurnAtTimerEnd
    025C:58E write set 3); $2D ($50, set 8 64-90, 93-105); $2E ($30, set 8 111); $2F (any free of $20-$3F, from
    Death and $2D: set 3 78-101); $30 ($20-$3F, from $2D: set 8 64-75, 79-81, 91-92). The controller: more $21 in
    $30-$3F; in the ending slot $53 copies Richter's set 0 and frame, then becomes $31 (set 6 frame 0).
  - $9A debris x6 ($30-$3F, set 3 frame 21) from Richter on a floor column with attribute bit 3 (whether stage 0 has
    one: not read); the HUD (kind 0, $54-$57: set 5 1-4, 21; set 3 frame 0 in $56).
  - Richter's slots 0-15: Richter (set 0); the whip (kind 1, slot 3: set 1 2-7, 9-14, 16-21, 23-28, 30-31, charged
    142-145); its spark (kind $16, slot 4: set 1 125-126); dust (kind 4, slots 1-2: set 3 37-42); his death pieces
    (kind 1, slots 1-15: set 1 98-108); the continue screen (slots 0-7 set 5 13-20, slot 8 set 3 frame 4).
  - None in stage 0: drops and pickups (every record's death number and drop 0), so no item in hand, no
    sub-weapon and no item crash (the hearts stay $10, the crash costs $21: every stress run ends with item 0 and
    hearts $10). The whip has no frames 32-39 (item kinds' animations); 125-126 are the spark's.
  - Every set/frame on an object in the four stress runs is one of these (set 1 98-105 on slots 1-8: the death
    pieces; set 3 56-98 on 32-38 and 80: $2A, $2F, $29; set 8 24-111 on 32-48 and 80: $29, $2A, $30, $2D, $2E).
  - Not narrowed: the counts of $2F and $30 (lifetimes not read: any free slot of $20-$3F), slot $53's ending frames
    (Richter's own), whether $29/$2A and $2D/$30/$2E overlap in time (the stress runs: $2A g 5,786-5,861, $2D
    6,472-6,722, $30 6,623-6,775, $2E from 6,660).
  **The budget** (`tools/snes/port/sprbudget.py`: each kind sized from its frames' cells; one shared resident copy
  (the union of its frames) where several objects or few frames, a slot (its largest frame in rows of 8) for one
  object with many frames): Richter 10 (resident), the whip 4, its spark 1, dust 3, death pieces 6, debris 1; Death
  24 (slot); $28 8 (slot); $29/$2D 32 (one slot: $2D's frames to 28 cells; $29's set 3 at most 12 fit it); $2A 8;
  $2E 6; $2F 27; $30 21. **Cells that follow input, by phase**: the carriage before Death 25; Death's fight with
  $29/$2A **124**; with $2D/$30/$2E **143**; the ending 25; the continue screen 17. **Room for them**: T2 (the one
  table every band sees) 64; the band tables beside sets 5 and 6 (in the fight: a frame needs at most 15 cells
  above the line and 42 below; the lower band's three tables, as the planner fills them for the loop, use 62, 61 and
  38 of their 64 places, the 5 shared included) about 2 more as shared cells (a place in T3 and in each lower
  table), about 10 with the loop's cells rebalanced across the three, about 22 with T7 as a fourth lower table.
  **Short in the fight by about 50 and 69 cells (38 and 57 with T7)**; the kinds that make it: the $29/$2D slot
  (32), Death (24), $2F (27), $30 (21). The other phases fit in T2.
  **Read further from the code (the coordinator's questions):** $30's list ($C0FC: 17 pairs) lives 61 frames + its
  start; $2D starts one every fourth wave-counter frame until it is hurt (SpawnType30EveryFourthFrame 025C:797), so
  16 at once. $2F's list ($C076: 24 pairs of 2 frames, 78-101) lives 48 frames + its start; $2D starts one at each of
  eight marks a 64-frame wave (SpawnType2FAtWaveMarks 025C:7ED), Death on hits. Every live copy plays the same
  list a few frames apart, so between them all its frames are on the picture: one shared copy (27, 21 cells) is the
  least either needs; a slot per object would be 16 x 8 cells for $30. Death ($27), $28 and $2D are drawn in the
  same frames (seed 2, g 6,472-6,722), and $29 and $2D share slot $50, so the fight's peak is the $2D half: 143.
  A pool of slots taken at spawn does not lower that peak (the single objects already have slots, the many-copy
  kinds one shared copy each), and it would assign at run time where Jeff's ruling places at build time.
  **The need per line and per frame** (`tools/snes/port/sprlines.py` over stress seed 2 traced with positions:
  every piece the C draws, its cells on the lines it covers; 9,741 game frames): the most distinct cells any line
  needs is **21** (g 6,668, line 146; a line can name 128: T2 and its band's second table; the hardware's own
  limit is 32 objects and 34 slivers a line). By window: Death's arrival g 1,122-1,719 14; to $2A 17; the $29/$2A half
  15; the $2D half 21; after 12. Per frame in the fight (1,600 frames): the top band at most 67 cells, the lower 75,
  the whole picture 106; everything that follows input at most **59** in one frame (g 6,676): Death 21, $2D 28,
  $2F and $30 together 19, $29 9, $28 6, $2A 5 at their own peaks; cells of those new from one frame to the next:
  0 in 1,329 frames, 1-4 in 249, at most 28 (one frame). The lines each kind covers: $27 0-171, $28 0-155,
  $29 41-200, $2A 30-170, $2D 1-223, $2E 32-79, $30 45-223 (only $2E stays above the gallop, which is on 128-207).
  So the hardware is far from its limit: the 143 comes from fixed places, each object's slot sized for its largest
  frame and each many-copy kind holding all its frames. What the frames actually show fits T2 (59 of 64), but only
  if the places follow the frames at run time (each frame's cells given places as they appear), which is the
  run-time tile placement Jeff's ruling excludes. Splitting by band gains little (only $2E is above the gallop).
  Stopped here for Jeff's decision: fixed places (short 50-69 cells in the fight) or places that follow the frames.
- **Jeff's ruling (2026-11-29, typed to the coordinating session): "Dynamic sprites".** As relayed: when an
  input-driven object's frame changes, its frame's graphics copied from ROM into free space in T2 (plus the shared
  band places and T7 where its lines allow) and its OAM written with those tiles; no lookup of what is already
  resident, every change a copy (copies of $2F/$30 changing to one frame in the same vertical blank may share the
  upload); space released when no shown object uses it; Richter's set 0 and what fits the fixed slots stay fixed,
  the carriage and gallop keep the build-time plan. **Expected numbers before building** (stress seed 2's trace
  with positions, 9,741 game frames; Richter's 10 cells fixed, 54 of T2's 64 free):
  - Copies needed (whole frames on each change, one table a game frame): 6.1 cells a game frame over the run, 11.3 in
    the fight (90th percentile 17, at most 40); Death 51,109 of the run's ~59,000 cells.
  - By the cell through the ring (`sprdyn.py`, each cell two 64-byte loads, ~1 line each): the ring is full nearly
    every vertical blank at 9 cells (6,520 of 9,918) and falls behind (6,499 tables with an object on its old frame);
    with unlimited room the space alone peaks at **71 cells** (g 6,711) of 54.
  - In half-row blocks (`sprdyn2.py`: a frame packed 4 wide, a half-row two 256-byte DMAs; 13 half-rows free): the
    bandwidth holds (at 8 half-rows a vertical blank 62 tables late, at 6: 171), but the space peaks at **41
    half-rows, 164 cells** (g 6,721): $30 25 of them (16 live copies, each on its own frame and its own copy), Death 6,
    $2D 6. With a frame already up used again (a lookup by set and frame, which the ruling excludes): 29 half-rows,
    116 cells, 5 tables late.
  - Keeping $30 as one fixed shared copy (21 cells) and the rest dynamic: 85 cells (73 with the lookup).
  - Only sharing by the cell (each cell given a place once while any shown object uses it, a lookup by cell: the
    run-time tile cache) reaches the frames' own need, 59 cells at most.
  So as ruled it does not fit T2 in the fight: short by 17 cells (by the cell, ring too slow) to 110 (half-rows).
  Not built; back to Jeff.
- **Jeff's ruling (2026-11-29): "Load per projectile type".** As relayed: each kind with several live copies has all
  its frames loaded once, one shared copy, while any of its objects is on the picture, released when none is left;
  single objects stay dynamic (a whole-frame copy on each change, no lookup); Richter's fixed cells and the
  carriage/gallop plan unchanged; spare room: T7 as a fourth lower table for the shared places, T3 for objects drawn
  wholly above the gallop. ($2A starts as seven copies, so it is a type here, by the ruling's words.) **Expected
  numbers before building** (`tools/snes/port/sprdyn3.py` over stress seed 2, half-row blocks, 8 a vertical blank):
  the types' copies $30 24 cells (its list's frames 64-75, 79-81, 91-92), $2F 28, $2A 8, death pieces 8, dust 4,
  debris 4; the peak 19 half-rows, 76 cells (g 6,710: $2D 24, Death 12, $2E 8, $28 4, $30 24, dust 4), 1 table late.
  By where they go: the single objects in T2 (52 free) peak at 56 (g 6,600, an old and a new frame held across a
  change); the types' copies in the shared places, about 22 with T7 a fourth lower table and the loop's cells
  rebalanced (a frame's lower cells at most 42 in one table), peak 28 in seed 2 and up to 56 by the code ($2D
  starts both $30 and $2F: 24 + 28 + dust 4) in the $2D half; T3 gains little (only $2E stays above line 128).
  **Short by about 10 cells as seed 2 ran, about 38 by the code.** Not built; back to Jeff.
  **The three layout levers, measured together** (the coordinator's: single objects replace their frame in place,
  their space following the current frame; the shared places freed by repacking the lower band over four tables;
  one pool of T2 and the shared places):
  - Shared places (`plan4c/tables.py` NT, RESERVE, RES_G: places kept free in every table from the loop, g 1,485,
    T4-T7): the loop still placed (2 units with no place, as now) with 16, 24 or 28 reserved, at 122, 202 and 318
    cells a loop period (0 now) and 0, 39 and 99 late cells at a room of 14; at 30, 108 units with no place in the
    loop. A frame's lower cells (34 at most in the loop) bound it.
  - The pool (`tools/snes/port/sprdyn4.py`): seed 2's peak 19 half-rows, 76 cells (g 6,710: $2D 24, Death 12, $2E 8,
    $28 4, $30 24, dust 4) against 13 + 4, 6, 7 half-rows: short by 2 with 16 reserved, fits with 24 (no margin)
    or 28 (one half-row). **The code's worst case** ($2F's copy alive with $30's, as $2D starts both): 26
    half-rows, 104 cells: **short by 6-7 half-rows, 24-28 cells**, with any of those reservations. Not modelled: a
    frame's 32 x 32 pieces need two half-rows one above the other, and the shared places' copies go to all five
    band tables (T3-T7), five uploads each.
  Not built; back to Jeff.
- **Jeff's ruling (2026-11-29): "Share loaded pieces".** As relayed: for the input-driven objects a count per cell of
  the shown objects using it; a frame change reuses the new frame's cells already loaded and loads only the missing
  ones; a cell freed at count 0; the pool T2 and the shared places; Richter's fixed cells and the carriage/gallop plan
  unchanged. **Expected numbers** (`tools/snes/port/sprshare.py`, seed 2; a cell a 16 x 16 unit, a 32 x 32 piece an
  aligned 2 x 2; the pool T2's 54 free first, then the shared places, five uploads each; the ring 18 halves a
  vertical blank): **peak 64 cells** (g 6,712) of 78 (24 shared places) or 82 (28): fits, 14-18 to spare; most
  cells loaded in one table 28 (g 6,600); 105 tables of 9,741 with a cell still waiting. **The code's worst case**:
  $2D starts $30 in state 2 until it is hit (StepListThenSpawnUntilHurt 025C:757), then $2F in state 3 every eighth
  frame (SpawnType2FAtWaveMarks 025C:7ED, marks 8 apart), so the two kinds overlap only after the hit, $30's copies
  dying out over 62 frames while $2F's build up: their cells together at most 48 (26 frames after the hit; either
  facing, the mirrored pieces using the same cells), against 21 and 27 apart. Seed 2's $2D never reached state 3
  (it left the picture still starting $30). The rest of the pool during $2D's life at most 45 (g 6,721: Death, $2D,
  $2E, $28). So the code's worst case, both peaks at once, is **93 cells: short by 15 (24 shared places) or 11
  (28)**. Not built; back to Jeff.
  **Built (the coordinator: the worst case is covered by the headroom-plus-stress-test ruling).** objsprites.s:
  sets 1, 3, 4, 8 dynamic. Each piece an object draws on the picture (a 16 x 16 cell, or an aligned 2 x 2 for a
  32 x 32 piece) gets a place the first time it is wanted (DynPlace: T2's 54 places but Richter's, then from the loop
  the shared places), is kept while a table draws it (a mark per table, TabGen) and freed at the end of the first
  table that does not (DynFree); its graphics from CellSrc, uploaded at the table's end into a ring of their own
  (CellRing2) moved first each vertical blank, each entry held until its table is on the picture (so a freed place
  still on the screen is never written early); a cell the lists or the edits change is uploaded again into its places
  (DynReup). The slots (SdSlotOf, SdSlot, SdSlotGfx, the S-CPU's slot DMAs) are gone. sprgen: the records of sets 1,
  3, 4, 8 name cells; SdT2Fixed, SdResG, SdReserve. **The reservation**: with OBSEL's base at T2 the second table can
  be T3-T6 only, so T7 is not a lower table; the loop on three tables with 24 places reserved reloads 404 cells a
  period (0 without), which measured in the cart as 2,584 late halves in 3,000 frames; with 8 (row 7 of T3-T6): 80 a
  period, 466 late halves. Built with 8: the pool 62 places (seed 2's peak 64 would miss 2 for a few frames).
  **Measured** (3,000 frames, no input): 12 of 12 sampled pictures identical; no piece without a place; the pool's peak
  39 places; 1,664 cell uploads; late 516 halves (60 vertical blanks), 352 of them the dynamic pieces' (+30), against
  120 with the slots; 2,742 SA-1 frames finished. **Stress** (4 seeds x 10,000, random input; no seed reached $2D,
  so the $2F/$30 overlap is not exercised): no trap, no piece without a place, the pool's peak 41 places, every
  sampled picture identical but seed 1's last four (the ending, below); late 1,500-2,274 halves a run (132-184 with
  the slots); the ending's sets 5 and 6 objects outside the measured timeline (seeds 1 and 4: 41,465 and 11,348
  pieces not drawn), and 118 objects with no metasprite in seed 3 (not yet looked at). Why later: a dynamic piece's
  cell goes up as two 64-byte loads (~1 line each), where a slot's frame went as one 1 KB DMA a row; Death's frame
  changes bring 6-15 new cells at once. Next: the dynamic pieces' cells placed side by side so each row of them is
  one DMA (the vertical blank item (c)).
- **Correction (2026-11-29, ANALYSIS-STAGE0.md):** what the stress runs reached at g ~7,190 and called "the stage's
  ending" above is **Richter's death**: his death pieces (set 1 98-108) stay while the gallop runs on, and his death's
  rows call ClearStageBitRows (trap $8001). The stage's own ending ($31) was reached by no run.
- **The full analysis** (demand, capacity, measured costs, candidates, recommendation): `ANALYSIS-STAGE0.md`.
- **A per-frame band line** (the OBSEL switch chosen each frame from where the objects are): in 799 of the 1,466
  frames the input-driven objects reach lines the gallop is on, so no line separates them; their slots still need
  the common table.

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

### 5.1.1 The native cart and the routines written so far

`python3 tools/snes/ncart.py` assembles game.s, stubs.s and `tools/snes/native/*.s` and lays the ROM out
(`build/snes/native/rondo-native.sfc`, untracked): bank $00 the S-CPU's and SA-1's own code, $C1 the code bank,
$C2:2000 bank $40's boot image (work RAM zero, $69, $6A, $6B, $6D, $6E at their logical addresses), $C8 on the
read-only banks at their windows' offsets (game.json `rom_layout`; the window states pointers are read under
are ROM banks of their own, game.json `states`). `python3 tools/snes/nlook.py DIR NAME` reads a snesbox dump:
where the SA-1 stopped (a trap's number or the native routine not written yet) and the frame times.

The machine (native.inc): the SA-1 runs the game with D = 0 (zero page in I-RAM), S = $01xx, the data bank $40;
the S-CPU (scpu.s) gives it an IRQ at each NMI (the VDC's vertical blank interrupt, sa1.s `Sa1Irq`, the time
logged around the outer one), and in vertical blank, once the SA-1 has finished a frame, DMAs CGRAM (`CgBuf`),
OAM (`OamBuf`) and up to six changed groups of four tilemap rows (`MapBuf`, BG1 64 x 64 in the SNES's screen
layout), and sets INIDISP, TM and BG1's scroll. Mode 1, BG1 tiles from word $1000 (the PC Engine's tile $100 is
the SNES's 0: the prologue's BAT uses tiles $110-$1E8 and background palettes 0-2, measured from pcesnap's
snapshots in build/snes/census/s0snap), objects 16 x 16 / 32 x 32 at word $4000.

Native routines written (each from its routine's assembly; every RAM write it makes, its exit registers):
`frame.s` KernelStart (with the prototype's way into stage 0), FrameInterrupt and LateFrame (the calls into
the game go to the copies for the banks the original maps), SelectVdcRegister, ResetDisplayControl,
ClearVdcControlHigh, WaitVblankDisplayOff, WriteBandScroll (band 0's scroll as BG1's), the card's
cd_pause/cd_fade/ex_scrsiz/ex_joysns; `video.s` ResetGameState, ClearScreenState, colours (GRB333 to
BGR555, palette p to SNES palette p AND 7) and BAT entries; `map.s` CopyTileBlockToVram and the tilemap
write; `palette.s` LoadPackedPalette, EffectColour0251, EffectFade0251 (colours read back from CgBuf, the
inverse of the conversion); `quiet.s` the sound calls, CD audio, AdpcmLoad and LoadSceneScript as their RAM
effects (nothing played: the SPC700 driver and the MSU-1 are not built; nothing loaded: the homes hold the
bytes); `sprites.s` the sprite table writer's three hardware acts (SPLICES: its logic stays translated) as
OAM objects; `helpers.s` TST and the block moves.

**Measured (bsnes, snesbox, `build/snes/nrun/go.sh g 300`):** the SA-1 boots, runs KernelStart, ModeEnding's
stage entry (ResetGameState, LoadSceneScript for scenes 5, $00, $10, $12, StageEnter, StageLoad, the stage's
set-up through its map drawing: CopyTileBlockToVram), takes the frame interrupts (LateFrame while the entry
runs, then FrameInterrupt with the frame overlay's entries, the mode's frame and the sprite writer: 121 objects
in OAM, 195 colours in CGRAM) and stops at the first native routine not written: **RunListChannel0251**, the
list channels that run VRAM lists during the stage. The picture is still forced blank (black,
build/snes/shots/native-s0-g.png); no stage frame has run, so **the SA-1's time for a stage frame is not
measured yet**.

## 5.1.2 Built since the handover: the VRAM lists, the in-place VRAM edits, the stage's memory

**VRAM lists at build time** (`tools/snes/native/vlists.py`, run by ncart.py; the blob at ROM $100000, SNES $D0
on; `vlists.inc` names its tables, `build/snes/native/vlists.json` reports every list). Each list is run as
VramListRun runs it, over the memory as the game has it then: the scene loads' overlay calls (scene $12's call $80:
lists $72DA and $72E9, over the memory its earlier ops leave) and the frame overlay's channel lists (111 lists below
$80 from the table at $9802's pointer, 7 from $80 from VramListFromTableC's $901F). Their words go by where they land
in stage 0's VRAM (`REGIONS`, from what the stage shows: BAT $0000-$0FFF, tiles $1000-$1FFF, sprite cells
$2000-$7FFF): BAT words through NativeMapWrite, tiles DMA'd by the S-CPU to the same word address (4bpp is the
SNES's format), sprite cells converted to four SNES tiles each and pointed at by `CellSrc`. **Checked against the
original:** the decoded tiles ($1100-$1FFF) and cells $2000-$3FFF equal VRAM in pcesnap's snapshots v16/v18 word for
word; the TC lists 0/1 and T2 list 14 match what those snapshots hold where they land.

Each list's own RAM (zp $08-$0A, $11-$13, $16-$17, its exit Y, X and V) is worked out at build time and written by
the native routine, so the game's RAM stays as the original leaves it (ruling 2: made exact rather than analysed).
LoadSceneScript's own RAM is made exact too: zTemp00-01 (the scene's record), zTemp02, zTemp08-09 (its end op),
zProduct1-2 (the last call's list), A the end op with its flags. The BIOS argument bytes it leaves (zBios*, the
card's cd_read arguments) are not written: whether anything reads them before writing is not yet checked.

Native routines (`vlist.s`): RunListChannel0251 (kinds 1, 2 and 3 as the original, every RAM write; kind 3's
VRAM-to-VRAM copy stops the SA-1, trap $FFFC: stage 0's $901F table holds VRAM lists, not copy records, so no kind-3
channel runs in it), VramListFromIndex/VramListFromTableC (now native whole: `FORCE_NATIVE`), the scene lists
(NativeVlScene). The S-CPU moves the tile uploads from a 16-entry ring in I-RAM (`VUpQueue`), 1 KB at a time while
the V counter is in the vertical blank (to line 200 of the next frame when forced blank).

**VRAM edited in place** (`vram.s`). The game reads VRAM back in two ways in stage 0: TerrainTileRead reads the
BAT entry under a point (terrain), and the gauge, the blend of tile colour rows (BlendStageTileRows) and the masks
AND/OR words in sprite cells. Natively: `BatWords` keeps the BAT as the game wrote it (the game reads it; MapBuf is
the picture), and TerrainTileRead's read is a splice (`NativeBatRead`), its logic translated. SetVramAddresses,
AndVramData, OrVramData and BlendStageTileRows are native, with the read and write places NVRd/NVWr; a sprite cell
written in place is copied first into `CellPool` (64 cells, BW-RAM $41:4000) and its OAM slot given up. The tile
scripts (RunTileScript, WriteTile, SetVramFromScript, NextVramLine) keep their logic translated with their VDC
stores spliced (the word at the write place, the write place). ClearStageBitRows and MaskVramRowsRandom are not
written yet.

**The stage's memory (ruling 4, measured).** codemap's stage00-R memory lacks scene $05, which ModeEnding loads
before StageLoad; it fills banks $78-$79, which BlendStageTileRows reads (its colour rows at $C534 under MPR6 $79).
With it (`native.SCENES`, `stage_memory`), every read-only bank $68-$87 equals the original's RAM in the prologue
(pcesnap dump d16) byte for byte; without it $78/$79 matched 280 and 404 of 8,192 bytes. Scene $12's move into $6C
is $1400 bytes (the TII's length), not three sectors: with three, $6C:1400-17FF (the effect lists at $9400) were
wrong and EffectList looped in a frame. **Not yet checked:** whether any code reads a window bank before the scene
that fills it has loaded (the boot's and title's code run before the stage's scenes; the prototype skips them).

**Zero page wrap (ruling 5).** The translated program has four zero page indexed accesses (`stz zPlayerPush,x` in
PlayerAndCameraFrame, X 0-6; three `zTemp08,x` in the continue screen's TransposeTile/TransposeTileMirrored/
StoreTileRows); none can carry past $FF from the code (X counts 0-6 there). Absolute accesses to $2000-$21FF stay
linear on both machines. **Not yet checked:** `(zp),y` with zp $FF.

**A bug found and fixed:** native routines after a 16-bit routine in the same file were assembled as 16-bit
(`lda #$0B` as three bytes: CopyTileBlockToVram, EffectColour0251); the S-CPU's BRK vector, an RTI, ran them on
misaligned. Every global label in tools/snes/native now starts at `.a8 .i8`, and the SA-1's BRK and COP vectors stop
it (`Sa1Brk`, trap $FFEC). Diagnosis kept in the cart, cheap: the stack depth checked around each frame call
(`CHKS`, frame.s) and each frame (sa1.s), each interrupt's PB:PC in a ring (`nlook.py DIR NAME --pcs`).

**Measured (bsnes, `build/snes/nrun/go.sh g 300`):** the stage runs: 141 stage frames in 300 (the rest the entry,
the display forced blank), the SA-1's frame time **median 14.0% of a frame** (min 3.4%, max 96.8%: the entry's
frames), with the diagnosis in. BG1 shows the prologue's sky and forest (build/snes/shots, below); no sprites yet
(the cell slots), no ground band (raster effect 12).

## 5.1.4 The raster interface (the raster effects are the raster agent's: `tools/snes/native/raster.s`)

- **Where the frame calls it.** `Native_FrameInterrupt` (frame.s), when `RasterEffectNow` is not zero, calls
  `R_RasterStart__6Axxxxxx` (translated: copies the game's scroll into the frame's bands) and then has the PC
  Engine's raster interrupt to come. The raster agent adds, right after that call, `jsr NativeRasterFrame`
  (raster.s, exported; entered and left with 8-bit A, X, Y, D 0, the data bank $40): it runs the effect's steps for
  the whole frame at once, as the raster interrupts would at their lines, and builds the frame's HDMA table. The
  RCR write before it (the first raster line) is RAM only: `RasterLine`, `RasterStep` (zero), `zVdcReg`.
  LateFrame (an overrun frame) does not call it: the last table stands, as the original keeps the bands it had.
- **Game RAM it reads:** `RasterEffectNow` ($3F31), `RasterLine` ($3F32), `RasterStep` ($3F33), the bands
  `ScrollBgxLo/Hi` ($3E39/$3E42), `ScrollBgyLo/Hi` ($3E54/$3E5D) (band 8 the working band), the effects' tables in
  the kernel (bank $69 at its logical $4000 in bank $40: Effect12Bands $4931, Effect12YAdds $4934, Effect12Lines
  $4935, and the other effects'), `zRasterArg`. **It writes** what the handlers write (`RasterStep`, band 8,
  `zVdcReg`, `RasterWaterLine` ...), each as the handler does, so the frame ends with the RAM the original's has.
- **What the S-CPU does with it** (native.inc): `VRaster` (I-RAM $02B4) non-zero means `RasterTable` ($40:1F00,
  256 bytes, an HDMA table for BG1HOFS/BG1VOFS, mode 3) is the frame's scroll by line; the S-CPU starts it in the
  vertical blank with the frame's other buffers (FrameReady), else BG1's scroll is `VBg1H`/`VBg1V` as now.
  `Native_WriteBandScroll` (band 0 at the frame's start) stays frame.s's.
- Sprite colour changes by line (effects 8, 14, 23, 25, 29: sprite palette 0 flattened below a line): raster.s gives
  the line (`RasterFlatLine`, $40:0E80); sprites.s draws the flatten in the OAM (5.1.6). The sprite colours travel with
  their table (`SprCg`, $42:1000 + 256 x buffer); the table on screen is `OamShownBuf` (I-RAM $02C2), its PC Engine ->
  SNES palette map `TablePalOf` ($42:1410 + 16 x buffer). Raster's buffers: `RasterTm` $40:0E00, `RasterPal` $40:0E80,
  `RasterTableBig` $42:2000 (1 KB).

## 5.1.3 Sprites, the MPR save bytes, the measurement (2026-11-29)

- **Sprites** (sprites.s): the cell slots and per-frame sprite palettes (commit 2600a891), and since then: OBSEL was
  $A2 (32 x 32 and 64 x 64 objects), now $62 (16 x 16 and 32 x 32, the pair the design names); NativeColour's
  sprite colours went to CgBuf directly (the offset compared with $200, not $100), now to `SprPalShadow`; a cell
  word written in place unchanged no longer re-uploads its cell; the cell uploads are a ring of 128 the S-CPU moves
  in every vertical blank as time allows (V counter), not only after a finished frame.
- **MPR save bytes (ruling 2), measured:** native.py finds them (`find_mpr_saves`: bytes a TMA is stored into and that
  nothing reads but an LDA straight into a TAM): $36C7 and $371F (SaveAndMapStageBanks/RestoreStageBanks). A TMA of
  a bank codemap does not know, stored into one, emits nothing, nor its store (four instructions; trap 31, met at
  frame ~1100 with MPR5-6 from the list channels' last list, is gone). game.json `mpr_saves`.
- **MaskVramRowsRandom** native (vram.s; its row masks MaskStageRowCopy/MaskStageRow stay translated).

**Measured (bsnes; `build/snes/nrun/m.txt`: twelve dumps 250 frames apart from power-on; the SA-1's H/V counters
from the frame interrupt's start to its end, plus the vertical blanks it ran past):** the stage runs 3,000 frames
with no stop. Stage frames take a **median of 59-91% of one frame** by part of the prologue (frames 500-3000:
59.3, 60.0, 80.7, 75.9, 78.8, 89.5, 82.3, 88.1, 89.5, 86.1, 91.1%), **the most 101.8%** (frames 1750 and 2500: a
frame now and then runs a little past the next vertical blank); the entry's frames ran to 126%. From 500 on the
SA-1 finishes one frame per frame (2,746 by frame 3,000). The first prototype's imitation took 276-495%. The
diagnosis in the cart (CHKS, the interrupt ring, the RTI/RTL checks) is under 300 SA-1 cycles a frame of 178,977.
Where the time goes is not measured yet: the interrupt ring samples one point a frame (the vertical blank).

**Screenshots** (snesbox, 512 x 448: bsnes's doubled output): build/snes/shots/native-s0-0900.png, -1500, -2100,
-3000 (frames from power-on), beside build/snes/shots/original-pce-stage0.png. BG1 (sky, forest) and the HUD
(hearts, score, health bar) show as the original; the horses and carriage show in part: some 32 x 32 pieces are
misplaced or missing (blue squares, the carriage body), cause not established; the ground band is missing (raster
effect 12: the raster agent's, 5.1.4).

## 5.1.6 Sprites by the merger's rulings, the frame, the vertical blank (2026-11-29, the sprite agent)

**Rulings 1-3 (the merger's).**
- *VRAM places:* the tile scripts' stores are paired: WriteTile, SetVramFromScript and NextVramLine are native whole,
  RunTileScript's op 0 one splice; each writes its word once, or sets the write place once (the script read through
  the caller copy's bank: native.py `SCRIPT_BANK`). Game RAM after 600/1200/1800 frames equals the earlier build's.
- *The ninth sprite palette:* no sharing. A table with more than eight merges each extra palette into a SNES palette
  whose colours agree on every colour index both use (the cells' index masks, `CELL_MASKS`, built by ncart.py), the
  extra palette's colours filling the indices only it uses: every pixel keeps the original's colour; none agreeing
  stops the SA-1 ($FFF4). The prologue's two 9-palette frames (census, an older run) did not recur in three runs
  (at most 7), so this path is built but not met in the cart.
- *Cell uploads:* the OAM waits for its cells. Each sprite table is built in one of two OAM buffers with its own 256
  sprite colours (`SprCg`, by version `TableCgVer`: moved only when they changed) and handed over at the table's end
  (`OamSeq`, `PendMark`); the S-CPU moves that OAM and those colours once the uploads up to the mark are done. A slot
  is reused only when the table being built, the last finished and the shown one do not use it.

**The 32 x 32 pieces (evidence: the cart's own table drawn the PC Engine's way, `nsat.py`, against the PPU's OAM and
VRAM):** the slot allocator evicted cells used the frame before, so nearly every cell was re-queued each frame and the
upload ring stayed full: 115 of 128 slots held other graphics. Fixed by the hand-over above and the slot rule.

**Two OBSEL windows (Jeff's ruling: analyse OBSEL bands first).** The original keeps its sprite cells resident (Beetle,
stage 0 frames 901-1200: sprite VRAM changes in 10 of 299 frames); it draws 168 cells there, more than the SNES's 128.
OBSEL's name base is switched at line 160 by the S-CPU's V counter interrupt ($4000 above, $6000 below; the vertical
blank sets $4000 back), each window with its own slot tables (`CellSlotW`, `SlotCellW`, `SlotFrameW`, `SlotUseW`); a
piece on or near the line (rows 158-161: the PPU fetches a line's sprite tiles during the line before, bsnes
object.cpp/main.cpp) is in both windows at one slot. A new cell takes an empty slot, else the free one unused longest.
Free VRAM (stage 0): words $2000-$3FFF and $6000-$7FFF; stages 02 and 0B leave $4000 and $6000 free; the opening (427
BG tiles) needs its own VRAM plan. **Sprite working sets (Beetle, every frame, satlog):**

| scene | frames | cells | distinct over 2/10/30/120 frames | best 2 windows (cut: A/B) | best 3 windows (cuts: A/B/C) |
|---|---|---|---|---|---|
| prologue, stage frames 901-1200 | 300 | 168 | 90/120/162/162 | 160: 101/108 (fits) | 152,168: 88/76/82 |
| prologue, whole (00) | 4,841 | 316 | 116/155/228/254 | 136: 210/213 (over) | 120,152: 188/164/174 (over) |
| burning town (02) | 2,967 | 98 | 52/61/72/79 | 120: 68/68 (fits) | - |
| stone bridge (05) | 2,967 | 160 | 60/75/89/123 | 88: 115/134 (over) | 88,120: 115/126/14 (fits) |
| pier, second (0B) | 2,967 | 159 | 56/72/87/123 | 104: 135/117 (over) | 72,104: 85/123/117 (fits) |

So a fixed cut per scene fits 02 (two windows) and 05, 0B (three); the whole prologue does not fit even three, but
its later parts (Death) replace the cells of its first part: the windows need refilling by part of the stage, not
one resident set (open). A cut chosen per frame is a later option (not built).

**The flatten (raster effects 8, 14, 23, 25, 29):** an object in sprite palette 0 wholly below `RasterFlatLine` uses a
SNES palette of the flat colours ($7C00) in that table's SprCg; one crossing it gets, before it in OAM, its pieces from
the line down in that palette, the crossing piece with a row-clipped copy of its cell (`ClipBuf`, 16 buffers).
Checked with a test build (`ncart.py --flattest 150 --flatpal 15`): pixel for pixel against the PC Engine rule.

**Stage 0's background palettes:** the stage loads all sixteen; 8-10 are zero and wrote over the SNES's 0-2 with "p AND
7" (the forest and the ground band black). Its BAT uses 0-2 only (census), so 0-7 go to the SNES's 0-7 and all sixteen
to a shadow (`BgPalShadow`) that the fades read back. Other scenes need their own plan from the census.

**Banks and layout.** The sprite writer is in its own bank (`SPRBANK`, placed by layout.py (the raster agent's allocator), behind
four JSR->JSL stubs in the code bank. The S-CPU's vertical blank runs from ROM at FastROM speed ($C0:0200, its copy in
work RAM at the same offset for its variables). The lists' sprite cells are in ROM in quad rows (vlists.py `quad_rows`):
a 32 x 32 quad goes up in four 128-byte transfers. The SA-1 queues each transfer (source, VRAM word, bytes) in
`CellUpList`; the S-CPU only loads registers and starts DMA. The map moves changed columns (`MapCol`) when cheaper than
row groups, and only entries that changed.

**Measured** (bsnes; `ncart.py --prof` + `tools/snes/nprof.py`: the SA-1's timer samples where it is at every line):
- The S-CPU runs ~35-45 instructions a line; a 1 KB DMA is 8.6 master clocks a byte from ROM or WRAM (no contention
  measured). A cell costs ~2.3 lines of vertical blank (two transfers' register loads cost as much as their DMA).
- Frame time (no --diag, 3,000 frames from power-on): medians 74% (frame 900), 84% (1500), 93% (2100), 104% (3000);
  2,322 SA-1 frames finished of 3,000. The sprite path is the cost: at frame 3,000 the samples put 12.5% in the
  translated sprite writer and ~25% in the sprite natives (of the busy ~56% over two frames a game frame).
- Tables: 229 of ~2,320 never shown (a newer one finished while their cells went up), 40 shown a vertical blank late:
  the gallop steps bring ~20+ new cells against ~7 a vertical blank.

**Screenshots** (build/snes/shots/pair-s0-900, -1500, -2100, -3000.png: native left, PC Engine right at the stage frame
whose SAT best matches the cart's OAM: 485, 1200, 2165, 2340): sky, forest, ground band, carriage, horses, Death,
Richter, HUD as the original. The lightning flash (1500) shows the sky white where the original shows light blue.

## 5.1.5 Handover: what is next, in order

1. **Done (2026-11-29): frame time under 100%.** Measured (bsnes, no --diag, 3,000 frames from power-on; medians of
   the last 64 frames): **66% (frame 900), 75% (1500), 76% (2100), 83% (3000)**, was 74/84/93/104; **2,594 SA-1 frames
   finished of 3,000** (was 2,322; the entry takes ~200). What changed, each from the profile (`ncart.py --prof`,
   `nprof.py`; ~900 SA-1 cycles an OAM object in the sprite natives, the writer's pointer reads ~45 cycles a byte):
   - *The slot hit inline* (sprites.s FastSingleA/B, FastQuadA/B): a piece needing one window whose cell (or 32 x 32
     quad) is in its slot there unchanged is looked up at the window's constant offsets, its slots marked used
     without SetWin, CellHit, HitUse, UseSlot; anything else goes the old way. SetWin returns at once when the
     window is set already.
   - *The free slot searches from keys* (BuildKeys, FreeScan1/2, KeyW at $42:0C00): SlotSingle's search ran SlotFree
     on all 128 slots for every new cell (~11,000 cycles; ~25,000 for a slot in both windows), so a gallop step's
     20 new cells took 1-3 frames (the profile: runs of 1,000+ lines in SlotFree). Each window's measures are worked
     out once a table, at its first search, and a slot's key zeroed when the table uses it; the choice is
     SlotFree's (an empty slot first, else the free one unused longest, first from the cursor) but for slots unused
     255+ tables (they tie) and one unused exactly 256 (counted busy). SlotQuad's search is unchanged (QuadFree).
   - *The writer's pointers* (native.py): POINTERS for the writer's three pointers is {3, 4, 5}, from the data (the
     object lists $81BF-$835F, the sprite sets $604E-$AAC4, every frame pointer $612E-$9F15, every (set, frame) in
     65 dumps in $6000-$BFFF), so they read the ROM bank with no test of the pointer's top bits (indirect_low).
     And `db_runs`: with_db's return to bank $40 after a read and its switch back before the next read through
     the same bank are dropped when everything between is data bank free (direct page, long, immediate, implied,
     unreferenced labels; not where PHP/PLP guard live flags): 30 places, five in the writer.
   Checked: the shown table drawn the PC Engine's way against the PPU's OAM, VRAM and CGRAM (scratch nsat, with the
   table's own colours) at frames 600-3000: 0 pixels differ; in 20 dumps 97 frames apart 4 differ, all at cells a
   list had just reloaded (Richter's streamed patterns, the carriage's): CellSrc already the new graphics, the slot
   not yet re-uploaded for the table on screen, as in the earlier build (1 in 20).
   Still there: frames of 100-145% where a table takes many new cells (the searches, and now the waits for room in
   the upload ring: 5,900 lines in 3,000 frames, most in the entry); 578 tables never shown, 34 late (item 2).
2. **Stopped (2026-11-29): the cell supply cannot be reached in one vertical blank; needs Jeff's ruling.** Measured
   (bsnes, frame 3000; `--diag` NmiLines/CellLog, the ready list and VTabLog):
   - A gallop step's table queues up to 52-54 transfers: 26-27 cell uploads, 3,328 bytes (14 of the 52 are 7 cells
     needed in both windows, pieces across line 160); the common tables 16-26 transfers (8-13 cells); every
     transfer 64 bytes (single cells: top and bottom halves, 16 tiles apart in VRAM, 128 bytes apart in ROM).
   - A transfer costs 1,490 master clocks (21 transfers in lines 229-252): ~540 the DMA, ~950 the S-CPU's setup.
     A rewritten loop (the ready list's words straight into the DMA registers through the direct page, one budget
     from the V counter instead of a line read each pair) measured the same rate, so it was not kept.
   - The time cells have: from the end of the map moves (line 228-244 measured) to the last line a transfer may
     start with a table waiting (252: its OAM and colours, 800 bytes, from 256), 8-24 lines, 21 transfers at best.
   - So 3,328 bytes need 19.5 lines of DMA alone (8 clocks a byte): at most 24 are there, and only when the map
     moves are short; with the setup, 54 lines. No register work makes a 26-cell step fit one vertical blank.
     What would: the constant one-frame display delay (needs Jeff), or fewer bytes (the split line per frame so few
     pieces need both windows: -27% here; still 14.5 lines of DMA). Tables of up to ~10 cells fit now when the map
     moves are short.
   - Counted (`CellWaitCount`, WRAM $7F1204, always on): vertical blanks that end with the last finished table
     still waiting for its cells: 1,060 by frame 3,000 (347 of them in the entry, to frame 900); tables never shown
     578, shown late 34. Many "never shown" are frames past ~88%: the SA-1's frame starts at the end of the S-CPU's
     vertical blank (line ~255) and a table finished after line 225 misses the next one.
2a. **Jeff's ruling (2026-11-29): load in place by stage part** (the cells each part uses placed at build time in
   the two OBSEL windows, loaded when the original loads its sprite VRAM, the windows refilled at each part
   boundary; the on-demand path kept for cells the measured runs never used; no one-frame delay). **Analysed, not
   built: the parts the original's loads make do not fit the windows; a ruling on how to split them is needed.**
   Measured (Beetle, the whole prologue, 4,841 stage frames, from stage frame 0 = PC Engine frame 12,796:
   `pcesnap cellog on`, new, logs every frame's changed 16 x 16 VRAM cells beside satlog's SAT;
   build/snes/census/ws00c):
   - **Where the original loads sprite VRAM.** Whole loads (8 cells or more in a frame): the stage's entry (frames
     -124 to -115: cells $080-$1FF, 384 cells), frames 11-13 ($100-$187, 135), 912 ($101-$10F, 15), 1497-1498
     ($111-$14B, 60), 4652 ($182-$1B5, 11). Besides these, 842 frames change 1-6 cells: Richter's streamed patterns
     ($182-$187, every few frames), $194-$19E and $1B0-$1BE now and then; these stay the in-place re-upload (a
     changed cell goes up again into its slot), 1-6 cells (128-768 bytes) a vertical blank.
   - **The parts those loads make, and what they use** (cells the SAT draws; window A for rows above line 162,
     B from line 158, as sprites.s PieceNeed):

     | stage frames | cells | window A | window B | in both |
     |---|---|---|---|---|
     | 0-10 | 20 | 18 | 3 | 1 |
     | 11-911 | 210 | **140** | **132** | 62 |
     | 912-1496 | 252 | **196** | 115 | 59 |
     | 1497-4651 | 258 | **203** | 111 | 56 |
     | 4652-4840 | 168 | 113 | 102 | 47 |

     A window holds 128 cells (512 tiles). Three of the five parts need more than 128 in a window. The best fixed cut
     per part (2 windows): 140/132 (at 160), 152/150 (144), 170/159 (144); with three windows (VRAM $2000-$7FFF is
     free: 384 cells) and the best two cuts: 131, 134 and 149 at most. **No placement of a part's cells holds the
     parts from frame 11 to 4651, so load-in-place at the original's load points alone cannot be built.**
   - **What would hold:** finer parts, refilled between the original's loads. Splitting greedily so each part fits
     128 + 128 at the split 160 gives 51 parts; at each boundary 5-45 cells are new in A and 0-34 in B (640-5,760
     bytes, 4-34 lines of DMA at 170 bytes a line; a vertical blank leaves cells 8-24 lines): the large ones need
     several vertical blanks, so each refill would go up ahead of its boundary into slots the frames before it do
     not use. The bound on that: with build-time knowledge of every frame's cells (optimal replacement, 128 slots a
     window), the whole prologue needs 992 cell uploads in A and 142 in B (1,134 x 128 bytes), in 207 and 41 frames,
     at most 20 in one frame, 83 in A in any 60 frames (1.4 a frame): spread ahead, under 2 cells a vertical blank
     against the ~10 one can carry. The gallop then uploads nothing at its steps. Keyed by the stage frame from the
     measured run (the prologue's frames are the same in the cart: game state exact); a frame whose cells differ
     from the run falls back to the on-demand path.
   - **To rule on:** (a) parts finer than the original's loads, with uploads scheduled ahead of each part at build
     time (the numbers above), or (b) another split (three windows by line, or a cut per part), which alone does
     not fit (149 at best).
   - **The wheels in pair-s0-3000.png** (the coordinator's question): not wrong cell contents. At the matched frame
     (PC Engine 15,196) the cart's table draws the wheels with exactly the SAT's entries (cells $0F8/$0FA, the same
     places and flips); cells $0F8-$0FF in the cart's ROM equal Beetle's VRAM pixel for pixel (0 of 256 differ each);
     sprite palette 15 equals the colour table's. The wheels change cells every frame (SAT 6641 $0F8/$0FA, 6642
     $0FC/$0FE, 6643 $0F9/$0FB, 6644 $0FC/$0FE/$0FF): the PC Engine's picture is a different turn of the wheel, a
     frame apart from the SAT it was matched by.
2b. **Jeff's ruling on 2a (2026-11-29): "Finer parts, uploads scheduled ahead". The build, and the numbers expected
   before it was made:**
   - `tools/snes/spriteplan.py` (new): from the measured run (build/snes/census/ws00c; pcesnap's census now logs
     zFrameTick, column frame_tick), the game's frames counted from the stage's first (g: zFrameTick unwrapped; on
     Beetle it steps 0, 1 or 2 a video frame: 407, 4,040 and 393 times), each window's cells at each g as sprites.s
     draws them. Per window: the cells a frame needs are there at it; ahead of that, at each g at most 3 cells needed
     within the next 30 game frames are brought in, each over the resident cell used again furthest ahead (only if
     that is later), never one g or g - 1 draws. Result: 1,625 loads in A (18 at g 0, then at most 3 a frame) and
     142 in B over 4,827 game frames; no cell needed late after g 0. `sprplan.bin` (10,604 bytes, ROM via
     rom_alloc.take): (g, cell | window, the cell replaced).
   - sprites.s (PlanStep, PlanLoad): at each table's end, after its hand-over (so its upload mark waits for none
     of them), its g (zFrameTick unwrapped from the first table in game mode $05) and the loads due by it: into the
     replaced cell's slot when it holds it and no table shown, finished or being built uses it, into the free slot
     SlotSingle would take when it replaces none, else not made (the cell then comes on demand when drawn). A 32 x 32
     piece not already in a quad is drawn as four 16 x 16 objects (no new quads: the plan is by cell). The in-place
     reloads (Richter's streamed patterns, $194-$19E, $1B0-$1BE) stay as they are.
   - Simulated beforehand (per video frame of the run, the plan replayed 3 frames late, on-demand as the oldest free
     slot): window A 0-6 cells on demand in the prologue, B none; 3 frames early: 353. So the cart's count was
     checked first: tables matched to the run by their whole SAT (rain left out) at cart g 855, 1391, 1923, 2391
     equal the run's at g + 1 every time; the loads due at a table's end are those up to its g + 1 (PLAN_AHEAD).
   - **Expected** (3,000 frames from power-on; before: 942 / 577 / 36 with the old counter): cells a vertical blank
     at most 6 after the stage's first frames, typically 0-1; cell-wait vertical blanks the entry's (~255 by frame
     900) and under 50 more; tables late under 10; never shown 300-450; medians within 2 points of 64/72/79/82%;
     frames finished 2,487 + 20-60.
   - **Measured** (bsnes; CellWaitCount now counts only tables finished before the vertical blank: the old count
     took tables the SA-1 finished during it too; the build without the plan, measured the same way: 793 / 573 / 35,
     2,487 frames). With the plan: medians **56/73/82/83%** at 900/1500/2100/3000; **2,544** frames finished;
     tables shown late **16**; never shown **607**; cell-wait vertical blanks **649** (150 by frame 900). The gallop's
     peaks are gone: transfers queued a table at most 14 (7 cells, every 12 frames) against 52-54 before; in 3,000
     frames (`--diag`, BW-RAM $42:1710) 695 planned loads made, 24 not made, 112 cells on demand in one window, 161
     taken into the other window for pieces on the split, 23 new in both. Correct: 0 pixels differ at 600, 1800,
     2400, 3000 (75 at 1200: cells $1B8-$1BA reloaded by a list that frame, the race seen before; 2 of 20 scanned).
   - **Against the expectation:** uploads and late tables as expected; cell-wait vertical blanks and never-shown
     tables not. Cause, measured (V counter at each step of the S-CPU's vertical blank, frames 2525-2565): in the
     frames where the SA-1 finished a frame, the background's moves (CGRAM and MoveMap) run from line 225 to 249-252,
     so MoveCells starts at 250-252 and moves 0-2 transfers before the OAM's deadline; one cell (2 transfers) then
     waits a vertical blank, and the table after it is shown instead (never shown). The waits come from the map
     moves' time, not from the number of cells. Next: what MoveMap moves in those frames (rows or columns, how many,
     why every frame) and whether it can be made smaller or moved after the cells.
2c. **The vertical blank's map moves (2026-11-29).** Measured (scratch builds logging the V counter around MoveMap and
   counting MoveMapColumn and MoveMapBlock, frames 2525-2545): in the frames the SA-1 finished, MoveMap runs from line
   226 to 249-251 and moves **nothing** (0 columns, 0 row blocks in 20 frames). Its counts of the marks are garbage
   (208 "columns", 52 "row groups" logged): Pop8 does `and #$0F / tax` and `lsr x4 / tax` with 8-bit A and 16-bit X,
   and TAX then takes B (the accumulator's high byte, whatever the code before left) as X's high byte, so it reads
   past Nib; a non-zero count skips the early return and the column loop walks all 64 columns (~23 lines) finding no
   mark. When B happens to be 0 the counts are right and MoveMap returns at once (those frames: line 232 -> 237).
   **Fix:** Pop8 clears B before each TAX. **Expected:** MoveCells starts at 228-240 in every frame (not 250-252);
   cell-wait vertical blanks 649 -> the entry's ~150 and under 50 more; tables never shown 607 -> 300-400 (those
   whose SA-1 frame ends after line 225 remain: the SA-1's frame interrupt comes at the end of the S-CPU's vertical
   blank, now ~20 lines earlier in those frames, so somewhat fewer); frames finished 2,544 or more.
   **Measured** (bsnes, 3,000 frames from power-on): medians 56/73/81/84% at 900/1500/2100/3000; **2,586** SA-1
   frames finished (2,544 before); tables never shown **7** (607), shown late **0** (16), cell-wait vertical blanks
   **5** (649); no wait for room in the upload ring. Better than expected on the never-shown tables: with the S-CPU's
   vertical blank ~20 lines shorter, the SA-1's frame interrupt comes that much earlier and its frames end before
   line 225. The shown table against the PPU: 0 pixels differ at 600, 1800, 2400; 75 at 1200 and 218 at 3000, both at
   cells a list reloaded that frame (the carriage's $1B8-$1BA, Richter's $182-$185), the race seen before.
2d. **The cell-reload race (2026-11-29).** Two causes, from the --diag dumps where the shown table differed:
   - *The checker's:* nsat drew the shown table from CellSrc as it is at the dump, but a list or an in-place write
     can change a cell's graphics for the table being built after the shown one was made (at 3000: Richter's
     $182-$187 had 14 transfers queued, VRAM still the shown table's). Now each --diag table records its objects'
     cells and their graphics then (VSatDone + $420; a cell the game edits in place, CellPool, copied to bank $43),
     and `tools/snes/nsat.py` (now in the tree) draws from those. Also its test for an object above the top: an
     object whose Y is 240-255 shows its last row on line 0. With both: 0 of 20 dumps 97 frames apart differ but
     one: q4 below.
   - *The cart's:* the carriage's $1B5 (a pool cell the game edits in place) at frame 1388: the next table's
     re-upload of the changed cell went into the slot the shown table draws it from (HitUse: "the same slot, its
     graphics up again"), and that table was not shown in the same vertical blank (it finished during it), so the
     shown table showed the new graphics for a frame (26 pixels). **Fix:** a changed cell whose slot a table other
     than the one being built uses (the other buffer's SlotUseW, ShownUseW) gives that slot up: the slot keeps the
     old graphics as no cell's ($FFFE) for the table that shows them, and the cell takes a new slot (Rehome).
     **Expected:** 0 of 20 dumps (97 frames apart from 1000) and 0 of 20 (61 apart from 1003) differ; uploads per
     table and the counts (never shown 7, late 0, cell waits 5, frames finished 2,586) within a few of before.
     A cell the game changes every frame or two (Richter's streamed patterns) would then search for a slot each
     time: the first build measured 2,505 frames finished. So the slot given up is kept (AltSlot, by cell and window)
     and taken back at the next change when no table uses it (255 of 286 in 3,000 frames); and Rehome returns at once
     when the cell has no changed slot in either window. **Measured:** 0 of 40 dumps differ (and 0 at 600-3000);
     medians 56/73/82/84%; frames finished **2,559** (27 fewer than before: the re-uploads into new slots and their
     TakeSlot); never shown 8, late 0, cell-wait vertical blanks 4.
2e. **The 441 SA-1 frames of 3,000 not finished (2026-11-29, at 2a78534d; measured, not fixed).** SA-1 frames finished
   every 25 frames from power-on (bsnes), and the profile (`ncart.py --prof`, nprof.py; 55 frames a dump):
   - **Power-on to ~125: 118.** The S-CPU uploads the SPC700 driver through the IPL with the SA-1 held (item 3).
   - **~125-450: 198.** The stage's first ~200 game frames run at half rate: every frame 110-120% (64 logged at 330),
     so each takes two vertical blanks. The profile there is the ordinary frame's (the sprite writer 11%, EmitCell
     11%, Piece16Tall 4%, SatEntry 4%) with the in-place VRAM edits' NVCellPlace 4% and NVWriteWord 2%: ~20% over.
   - **~1125-1300: 98.** Frames of 186-300% (SA-1 frames ~1150-1180 on): the profile is half in the in-place sprite
     VRAM edits: NVCellPlace 19.6%, NVWriteWord 11.5%, NVReadWord 9.5%, Native_MaskVramRowsRandom 5.8%,
     MaskStageRow 2.4%, MaskStageRowCopy 2.0% (51%). MaskVramRowsRandom masks sprite cells' rows word by word, and
     each word goes through NVReadWord/NVWriteWord, which work out the word's cell, its pool place and its byte place
     again (NVCellPlace) for every word.
   - **~1800-1875: 14; 2100-2175: 4; 2500-3000: 44.** Single frames over 100% (up to ~150%); the profile at 2,740 is
     the ordinary frame's (idle 42%).
   - **Next (not built):** the in-place edits' place worked out once per run of words in the same cell (the mask
     effect's words come in rows of a cell), which the 1125-1300 stretch needs most; then the entry's ~20%.
2f. **The in-place edits' cell place once per cell (2026-11-29).** NVCellPlace (vram.s) works out, for every word the
   game reads or writes in a sprite cell, its cell (address >> 6), the cell's graphics (CellSrc) and the word's two
   byte places (from address bits 0-5: five tests and shifts), ~110 SA-1 cycles; AndVramData and OrVramData read and
   write each word, so twice for the same place. **Fix:** the byte place from a 64-entry table by address AND 63, and
   the cell's graphics kept from the last call when the cell is the same and its CellSrc still says the same place
   (~65 cycles; ~45 on a repeat). **Expected:** NVCellPlace's share in the profile of power-on frames ~1205-1260
   from 19.6% to ~11%; the frames there (186-300%) ~8% shorter; SA-1 frames not finished in power-on 1125-1300 from
   98 to ~90, 3,000 in all from 441 to ~430 (frames finished ~2,567); nothing else changes (0 of 20 dumps differ).
   **Measured:** NVCellPlace 13.0% of the profile there (power-on 1260); not finished in 1125-1300 **64** (98), in
   125-450 159 (163), 406 in all (441): **2,594** frames finished; medians 56/76/80/87%; never shown 8, late 0,
   cell waits 4; 0 of 20 dumps and 0 at 600-3000 differ. Better than expected in frames: the edits' frames were
   longer than two vertical blanks by little, so a smaller cut brought many back to two.
2g. **The stage's first ~200 game frames (power-on ~125-450; measured, no fix yet).** Every frame there takes 110-120%
   (zFrameTick, SaFrames and the frame interrupts: 10 game frames, 10 SA-1 frames, 20 interrupts every 20 video
   frames: half rate). The profile there against later play, per game frame (busy lines a game frame: 364 against
   194): the sprite writer 56.6 / 33.1, EmitCell 56.8 / 28.9, Piece16Tall 23.7 / 5.8, SatEntry 21.0 / 15.2,
   FastSingleA/B 21.8 / 9.4, PieceNeed 11.1 / 6.5, the in-place edits (NVCellPlace, NVReadWord, NVWriteWord,
   BlendStageTileRows) 43.2 / 0, the game's objects (DispatchByKind0259, RunObjects) 26 / 13. The PC Engine draws
   17 sprites 16 x 64 and 5 of 16 x 32 a frame there (stage frames 0-200; later 1 and 4), so ~2x the pieces. A frame
   comes back to one vertical blank only under ~98%, so it needs ~20% of a frame (~36,000 SA-1 cycles) less; no one
   change measured here gives that: the in-place edits are ~16% of these frames, the 16-wide tall pieces' own work
   (Piece16Tall, the per-piece bounds and flat tests in EmitCell) ~5-6%. Both together would reach it.
2g'. **The first frames: (a) and (b) built (2026-11-29).** Expected beforehand (from 2g's profile): (a) the in-place
   edits per run of words ~5-10% of those frames off, (b) the 16-wide tall path ~5-6% off, together ~110-120% ->
   ~95-105%, about half the first ~200 game frames back to one vertical blank.
   - (a) NVGetN/NVPutN (vram.s): a run of words read into / written from NVBuf ($42:1800) with no per-word entry
     and exit, each word placed from NVCellPlace's kept cell; BlendStageTileRows (its five words) and
     MaskVramRowsRandom (its $40) go through them, their exit registers and flags as before.
   - (b) SatEntry's 16-wide path: the X bounds and the flat test once a sprite, then each piece's Y bounds and OAM
     room, and EmitCell from its slot (Placed); with sprite palette 0 flattened on the picture, piece by piece as
     before.
   - Found on the way (a 4-pixel HUD difference at frames ~270 and ~300, there in the earlier builds too): a 32 x 32
     quad still in its slots re-uploaded a changed cell in place (QuadUse) while the table on screen drew it. Now a
     quad with a changed cell whose slot another table draws is no hit: its four go as 16 x 16 objects, Rehome's way.
   - **Measured:** the first frames 110-120% -> **103-112%** (64 logged at power-on 330): still two vertical blanks
     each (159 of the 3,000 not finished there, as before); the mask stretch 1125-1300 64 -> **50**. Frames finished
     **2,591** (2,594): (a) and (b) gave 2,614, the quad change took 23 back (a quad that has lost a cell to Rehome
     goes as four objects from then on: no new quads). 0 of 79 dumps differ (20 from 1000 every 97, 19 from 150
     every 15, 20 from 1150 every 7, 20 from 1003 every 61) and 0 at 600-3000. **Against the expectation:** short;
     the in-place edits were a smaller part of these frames than the profile build's shares said (3 points of 7).
     Left there: the sprite writer 10.8%, EmitCell 9.1%, SatEntry 7.6%, the slot path ~6%, the in-place runs ~7%.
2h. **The boot's SPC700 upload (measured, no change yet).** The SA-1 starts at power-on frame ~119 (SaReady between
   117 and 121): the IPL takes 41,082 bytes in ~117 frames (~49 us a byte). What goes up (spc.img): the driver's
   code 4,504; output tables 432; the sample directory 1,024; PITCHTAB 8,192; the waveforms 1,530; the game's tables
   and sequences 9,271; the noise sample 16,128 (39%: the PSG's LFSR as BRR, which the SPC700 could make itself).
   Can the SA-1 run meanwhile: its posts go to a 64-entry ring that only SoundService drains, and the stage's first
   sound calls (the stage's CD track, voices $72 at its start) would wait or come all at once; the MSU-1 requests are
   in the same ring. Faster: a small loader through the IPL first, then three bytes a handshake (ports 1-3, port 0 a
   counter), the SPC700 storing through a pointer and Y: about 25 us a byte by the two loops' cycles -> ~60 frames;
   with the noise sample made by the SPC700 (25,000 bytes up) ~38 frames.
   **Built (a), the loader** (`tools/snes/sound/spc/loader.asm`, 158 bytes at $1C00 through the IPL; sound.s
   SpcUpload with FAST_LOAD, the image read through a long pointer and Y): the SA-1 starts at power-on frame **85**
   (119): the upload ~80 frames (~32 us a byte; the estimate said ~60: the S-CPU's side of each handshake is the
   longer). SA-1 frames finished **2,627** of 3,000 (2,591). The sound against the decompilation's driver with the
   game's own stream: 2,916 ticks, 0 differ; 19,536 S-DSP values, 0 differ. (b) not built (held: the native rule
   review below). With the hand-ported driver (ruling 9, 2026-11-29: no `PITCHTAB`, the waveforms in six forms) the
   image is 36,714 bytes and the driver starts at 1.212 s (72.8 frames; SOUND.md 9).
3. **Done (2026-11-29): the sound in the native cart.** The SA-1's calls (`native/snd.s`): SoundCommand,
   SoundFrameTick, SoundStopAll, AdpcmLoad, CdSearchTrack, CdPlayOnce/Repeat/Again, cd_pause and cd_fade post to the
   mailbox (BW-RAM $40:0700, the model's state at $40:07C0) through `tools/snes/sound/sa1/soundcall.s`, assembled
   into its own bank (`SNDBANK`, layout.CODE) with its tables (`native/sndtab.s`, soundcall.bin); SoundCommand
   returns the model's C and V and, in A with N and Z, the caller's MPR4: native.py gives each call's copy's MPR4
   (`snd_mprs`, I-RAM $03A8; 68 call sites through the kernel's vectors, MPR4 made live there; one site where codemap
   does not know it, StageEnter's SoundStopAll, is followed by an LDA). The MPR save bytes the original writes
   (SavedMprA-C, read by nothing but the sound calls) are not written (ruling 2). AdpcmLoad keeps zMusicWanted,
   zTemp00-01 and BiosAdpcmBusy; the card's argument bytes are not written, as LoadSceneScript's are not. The S-CPU
   (`native/sndscpu.s`: `tools/snes/sound/scpu/sound.s` with VOX_MSU) uploads the SPC700 image (ROM, `SPC_IMAGE`
   through rom_alloc.take) at boot before the SA-1 starts (the IPL, ~115 frames), and runs SoundService once a frame
   after the vertical blank; the in-game voices stream from the MSU-1 data file (`rondo-native.msu`, ncart.py: the
   voices from offset 0) through the data port into the SPC700. The CD tracks are `msu.py --base rondo-native`'s.
   **Checked** (bsnes, soundbox, 3,000 frames; `--diag` logs the mailbox's entries as the S-CPU takes them): the
   game's stream (2,880 ticks; stop, voices $72 $72 $72 $77 $74 $62 $62, effects $42 $43 $42 $02 $43 $02; AdpcmLoad
   $24, $0A; the stage's CD track 7 sought and played repeating) run through psgref (the decomp's own driver): every
   voice's parameters the same tick for tick (0 of 2,880 differ), and 21,260 S-DSP register values to the output
   law (0 differ); the MSU-1 plays track 8 ($32) from then on; voice 6 keyed for each voice, the last clip's 468 BRR
   bytes in the SPC700's ring equal to the file's. Frame time with it (frames from power-on now include the
   upload): medians 64/72/79/82% at 900/1500/2100/3000, 2,487 SA-1 frames finished.
4. **Done (2026-11-29): the lightning flash is the original's; the pair was a different moment.** Background
   palette 0 every frame through the flash on the cart (SA-1 frames 1022-1258, CgBuf) against Beetle's colour table
   every 8 stage frames (1030-1278, vdump), converted as NativeColour converts: each of the 32 PC Engine states is
   one the cart shows, in the same order. Both go up to white ($1FF in all sixteen) and hold it about 96 frames (PC
   Engine stage frames 1086-1174; the cart's SA-1 frames 1080-1175), then come down by the same steps. The earlier
   pair-s0-1500 matched the PC Engine by SAT to stage frame 1200, on the way down ($097..., light blue), while the
   cart's shot was in the white hold. The cart reaches the same states 6 frames before the stage frame on the way up
   and 3 on the way down (frames the cart ran late in the hold).
5. Refilling the OBSEL windows by part of the stage (the whole prologue does not fit one resident set).
6. Not yet checked (rulings 2, 4, 5): whether anything reads the BIOS argument bytes LoadSceneScript leaves; whether
   any code reads a window bank before its scene loads; `(zp),y` with zp $FF.

## 5.4 Raster effects (the raster agent's: `tools/snes/native/raster.s`)

**What the original does.** At the vertical blank the frame interrupt copies the game's scroll into the bands
(RasterStart), writes band 0's scroll and CR, and sets the first compare line (RasterLine + $40). Each raster
interrupt runs one step of the frame's effect (`RasterEffectNow`, 30 handlers, raster.c): it writes a band's scroll
(BXR/BYR, often through the working band 8), sometimes CR bit 6 (raster.c calls it "background"; the VDC draws sprites
only when CR bit 6 is set, mednafen vdc.cpp `CR_cache & 0x40`, so it is **sprites off below the line**), sometimes
sprite palette 0's colours $101-$10F (saved, made $007, put back at line 225), and the next compare value. No handler
writes anything else to the video chips: **no effect is a rotation or a scale**, so none takes mode 7.

**When a step shows (measured).** A step run at line L (compare value R, L = R - $40) writes during line L; its scroll
shows from line L + 1, and the first line after a BYR write shows row BYR + 1, so line n > L shows row BYR + (n - L).
Measured on Beetle PCE (the original's prologue, effect 12, `vdump` + `dump` + `shot` at consecutive frames: the shot of
frame k+1 uses the bands of frame k's dump): the model with the band from L + 1 matches 250/256 pixels at line 79
against 234 for a band from L, the same at line 183, and equal elsewhere. Read the same way, the game's own numbers
agree: effect 12 sets band 3's Y + $3F at line $3F, band 4's + $4F at $4F, band 1's + $7F at $7F, so each band shows
its scroll as if from the top (row = Y + n). A next compare fires only past the current line and up to line 225 (the
compare at 225 comes before the vertical blank's interrupt, mednafen `IncRCR`). On the SNES, line s shows row
VOFS + s, so a band is **BG1VOFS = BYR - L, BG1HOFS = BXR, from SNES line L + 1**; the SNES shows the PC Engine's
lines 1-224 (VDW $E0: 225 lines, 0-224) as its lines 1-224, as frame.s already has band 0 (BG1VOFS = BYR).

**Native form.** `NativeRasterFrame` (SA-1; called by the frame interrupt after the frame's logic, before the sprite
writer, and by LateFrame: the order below) runs
the effect's steps for the whole frame, each step making the RAM writes the handler makes (RasterStep, the working
band 8, band 1 or 2 where an effect writes them, SavedColours), and records what it shows from the next line:

- `RasterTableBig` ($42:2000, 1,024; its length at RasterPal+2): BG1HOFS/BG1VOFS, HDMA mode 3 (one entry a band, 127
  lines at most an entry). `RasterTable` ($40:1F00) is no longer used: effect 26 needs 561 bytes.
- `RasterTm` ($40:0E00, 128): TM by line (BG1 from CR bit 7, OBJ from bit 6), when a step writes CR.
- `RasterPal` ($40:0E80): +0 `RasterFlatLine`, the first SNES line sprite palette 0 is flat on ($FFFF none), for the
  sprite writer; +2 the scroll table's length; +$40 on, the builder's work bytes.
- `VRaster` bits 0/1/2: which of them the frame has.

The S-CPU (`RasterVblank`, in scpu.s's FrameReady block, after the buffers): latches the finished frame's tables into
WRAM ($7E:2000 scroll, $7E:2400 TM) by DMA through $2180 and runs them on HDMA channels **5** (BG1HOFS/VOFS, mode 3)
and **6** (TM, mode 0). An effect of 0 at the FrameReady, or VRaster 0, turns the channels off. Channel 0 stays the
vertical blank's DMA. Sprite palette 0's flatten is the sprite writer's (below).

| effect | what changes by line (PC Engine) | SNES | built |
|---|---|---|---|
| 1 | band 1 from the first line | ch 5 | yes |
| 2 | band 1, then from line $80 band 0's X at Y $7F (Y high band 0's) | ch 5 | yes |
| 3 | band 1 to a line from band 3's Y / 2; band 2 + $6F; band 0 at Y $BF | ch 5 | yes |
| 4 | band 0's X with band 1's Y | ch 5 | yes |
| 5 | bands 1, 2 (+$1F), 1 (+$3F), 0 (+$BF) at $1F, $3F, $BF | ch 5 | yes |
| 6, 7 | band 4; five table steps (Effect6Bands/YAdds or Effect7YAdds words/Lines); band 1 at Y $DB / $11B | ch 5 | yes |
| 8 | band 5 one line further; two table steps; band 0 at $6F; sprites off from $A0; palette 0 flat + sprites every other frame from $A2 | ch 5, 6; OAM | yes |
| 9, 10 | band 0; band 1 at $13F / $15F; band 0 at $7F / $9F | ch 5 | yes |
| 11 | sprites off below the first line | ch 6 | yes |
| **12** | **stage 0, the prologue: band 2 from line 1, band 3 from 64, band 4 from 80, band 1 from 128, band 5's X at row $B9 from 184** | ch 5 | **yes, run on bsnes** |
| 13 | band 4 one line further; four table steps (words); band 0 at $CF, sprites off when ScrollXLo+7 is not 0 | ch 5, 6 | yes |
| 14 | band 4; band 0 at $2F; palette 0 flat from line $D3 | ch 5, 6; OAM | yes |
| 15 | band 2 to the water line; 20 two-line bands from band 1 plus WaterWave by zFrameTick; band 0 at $1B7 | ch 5 | yes |
| 16, 17, 30 | a band; table steps; a last band | ch 5 | yes |
| 18 | a fixed band to band 2's Y; band 1 built from band 0 (RAM: band 1 written); the fixed band | ch 5 | yes |
| 19, 20 | bands 0/1/2 (19) or 3/0/1/6/4 (20) with sprites off between two moving lines | ch 5, 6 | yes |
| 21 | bands 2, 1, 3, 0; sprites off in the last when zRasterStage is 3 | ch 5, 6 | yes |
| 22 | band 2 at $110 to $67, band 0 + $27 | ch 5 | yes |
| 23, 29 | palette 0 flat from line $C3 / $DA (sprites every other frame) | ch 6; OAM | yes |
| 24 | band 0; 16 bands from band 1 plus DeepWave by zWaveCounter, two or three lines apart (RAM: band 2's X) | ch 5 | yes |
| 25 | palette 0 flat from the first line + 2 | ch 6; OAM | yes |
| 26, 27 | marked bands (RasterMarks) every 2 / 8 lines, still or DeepWave | ch 5 | yes (26: 112 bands, in RasterTableBig) |
| 28 | band 3; 11 two-line bands shaken by zRandom3; band 0 at $7F | ch 5 | yes |
| 31 | sprites off from the first line to line $17; then sprites on and band 1 at Y $17; band 0 at Y $A7 from line $A8 | ch 5, 6 | yes |

Effects 32-127 (the original jumps into the code after its table) stop with trap $FFD0.

**Measured (bsnes, `build/snes/rrun`, stage 0):** the frame's table for effect 12 is five bands, 63 + 16 + 48 + 56 + 41
lines; the bands move per frame as the original's do (Beetle r1-r4 against bsnes q0-q3: band 2 a pixel every two to
four frames, band 3 one, band 4 four, band 5 eight a frame); RasterStep ends at 4 as on the PC Engine; no stop in
3,000 frames. The ground band shows from line 184 (build/snes/shots/native-s0-raster-1500.png, -3000.png beside
original-pce-s0-raster.png). Effects other than 12 are written from raster.c but not run: no stage that uses them
runs yet.

**The order of the raster steps and the frame's logic (Jeff's ruling 1, measured).** The frame interrupt does its
video part (band 0, CR, RasterStart's band copy), turns interrupts on and runs the frame's logic (the overlay entries,
sound, the pad, NextRandom, FrameModeDispatch: zFrameTick, the stage's play step: zWaveCounter, the camera: ColumnDue
and RowDueAt reading bands 1 and 2, CameraMode06 writing band 1's X; then the sprite writer). The raster steps come at
their lines of the display. Measured on Beetle, stage $10, effect 24 (steps at lines 191-224, the wave by
zWaveCounter): over 11 consecutive frames rendered with zWaveCounter as the vertical blank leaves it (W) and as the
logic leaves it (W + 1), the two frames where W >> 3 changes (167 to 168, 175 to 176) match only with W + 1 (16,560
pixels against 14,025 and 14,221; the others are equal). So the logic's writes come before the steps, and natively
the order is: the video part with RasterStart, the frame's logic, then `NativeRasterFrame` (before the sprite writer,
which needs RasterFlatLine and writes nothing the steps read), then the sprite writer. Under it the logic reads the
bands RasterStart copied (effects 18, 24 and 31 write bands 1 and 2 after it), and the steps read zFrameTick,
zWaveCounter, zRandom3, ScrollXLo+7, zRasterStage, RasterMarks, zVdcCrLo and band 1 as the logic leaves them.
**Documented, not reproduced:** a step at an early line in a frame whose logic has not yet made its write reads the
old value on the PC Engine; that depends on how long the logic runs (and block moves hold interrupts off), not on the
code.

**The flatten's line (Jeff's ruling 3, measured).** Beetle, stage 9, effect 23 (compare $101: L = 193), 14 consecutive
frames, sprite palette 0 on Richter crossing the line: line 193 normal; line 194 (L + 1) mixed, the low colours flat
and colour 13 not yet (the fifteen writes land during that line); line 195 (L + 2) wholly flat, and the flicker's
control (sprites off every other frame) starts there too. So `RasterFlatLine` = L + 2 and the flicker's TM from L + 2.
The mixed line L + 1 is not reproduced (it depends on the pixel and the colour number). HDMA cannot write fifteen
colours in one hblank, so the flatten is made in the OAM (sprites.s, the stage 0 agent's): objects of PC Engine palette
0 wholly at or below the line take a flat copy of the palette (colours 1-15 the SNES's $7C00) in a spare SNES sprite
palette; an object crossing it gets, just before it in OAM, a copy at the same place with the flat palette and its
rows above the line transparent, which is in front and covers the original below the line exactly. raster.s's earlier stand-in, CGRAM
channels 2-4 one colour a line with the colours put back every vertical blank, is gone with it.

**Every stage's effects (checked 2026-11-29).** The census's stages use effects 3 (forest gate), 6 (stone bridge), 12
(prologue), 14 (piers), 16 (moonlit ruins), 19 and 20 (the opening), 21 (burning town), 23 (cave lake) and 24 (tower
stairs); the area records hold 0-$1D, so any of 1-29 can be met, and 30-31 are in the table. raster.s has all 31, each
written from its handler in raster.c, and all are covered by the tables above (scroll, TM, the flat line); none needs
mode 7 or another channel. `tools/snes/rastercheck.py` is a check that raster.s does what raster.c does: a reference
port of the handlers written from the C, run over the cart's RAM as NativeRasterFrame found it, compared with the cart's
tables and RAM. It is not a runner gate and does not stand in for deriving each routine from what it does (ruling 1).
Run on the cart with each effect 1-31 forced in stage 0 (snesbox `poke 00:3045 e`, the first line 0 and $10,
zRasterStage 3 for effect 21; dumps taken only between the SA-1's frames, InFrame 0): **every effect matches on all 224
lines (scroll, TM, the flat line) and in the RAM** (RasterStep, bands 0-8, SavedColours), with 1-10 judged dumps each.
The inputs are stage 0's bands; the effects' own stages' values are not yet reached. What is left for other stages is
not raster.s's: the sprite writer's flatten (sprites.s), and the BAT width of a stage whose map is not 64 x 64
(BXR wraps at the BAT's width; the SNES's BG1 is 64 x 64: frame.s/map.s).

**Still not the same as the original:**
1. Only BG off with sprites on: the PC Engine fills with colour $100 (sprite palette 0's colour 0), the SNES's TM 0
   shows CGRAM 0. No handler turns BG off (they all change bit 6), so only a CR from the game could.
2. CR writes that come after a band's scroll in the same step (effects 13 step 5, 19, 20) are taken from L + 1 like the
   scroll; on the PC Engine they come some 40 cycles after the BYR write, close to line L + 1's start (CR is latched at
   its HDS start, BYR a cycle later). Not measured: no stage reached so far runs them (19 and 20 are the opening's).

### For the later stages (what porting each stage must look at)

- **BAT width.** Stage 0's BAT is 64 x 64 (MWR $50), the SNES's BG1 64 x 64. A stage whose MWR gives a 32- or
  128-wide (or 32-tall) BAT wraps BXR/BYR at that size on the PC Engine; BG1's tilemap and its scroll (frame.s, map.s)
  must then wrap the same way, or the raster bands (whose BG1HOFS/VOFS are the BAT's X and Y) show the wrong columns.
- **The sprite flatten** (effects 8, 14, 23, 25, 29: stages 09, 0A, 0B and others) is the sprite writer's (5.4).
- **Effects 19 and 20** (the opening): their CR writes after a scroll are taken from L + 1, not measured (5.4).

## 5.5 The title and the file menu (plan, not built)

**What they load (codemap).** The title, its screens and the file menu (select, name entry, the save's read, write and
format) are disc sectors $C1-$C8 and $D5-$E0, both read by scene **$04** (title_steps.s, title.s, file_menu.s,
file_select.s, name_entry.s: routines filed at 00C1-00C4 and 00DD-00E0), with the boot's scene $06; their memory is
codemap's **boot04-06** (the kernel with scenes $04 and $06, before any stage scene). The modes: ModeBoot (0) to the
title (ModeAttract, 2, TitleSetUp: BackupRead, ex_scrsiz 3, raster effect 1 from line $10), ModeStageLoad (4, the
menu overlay's frame), then ModeEnding's stage entry (10), the path stage 0 already runs.

**Translated (measured: native.py's own run, MEMORY boot04-06, SCENES 04, 06, into a scratch directory, nothing in
the tree changed):** 14,271 nodes, 21,547 bytes of 65816 (one bank), 96 trap sites (68 are pointers in the kernel's
object stepping read under window states the title never makes; which are on the title's path is known only by
running it). It calls 95 native routines: 27 written already, **42 not written** (and 26 raster handler stubs that
are never called: NativeRasterFrame stands for them):
- title: TitleCycle, TitlePaletteRotate, TitleTileRows, MirrorVramBlock, SaveVramToRam, ClearVramRows;
- file menu and name entry (VRAM text and digits): BlankTextRow, DrawChosenItemDigit, DrawCursorRowDigit,
  DrawEntryName, DrawGlyphPair, DrawSelectedFileDigit, DrawSlotDetails, DrawSlotMark, DrawSlotName, DrawSlotPercent,
  DrawSlotRecord, DrawSlotScore, DrawUnknownName, RecolorTextRun, ShowNameCursor, WriteDigitTile,
  WriteGlyphMapRows, WriteGlyphRows, WriteLetterColumn, MariaLetterReveal;
- the menu overlay's copies of shared routines: EffectColour/Fade/Flash/Shade/VceSave/VceRestore00C5,
  RunListChannel00C5, LoadPackedPaletteB, VramListRun, VramCommandsFetch;
- the continue screen (same memory, not the file menu): ContinueShowMenu, ContinueWaitMaria (two entries);
- sound: AdpcmLoadFixed, AdpcmPlayFromDisc (the sound agent's family); one loose routine (0065:021).

**Past the SNES's limits.**
- **The BAT's shapes (measured, built).** Beetle, the new-game path from power-on, RAM every 4 frames over frames
  300-980 and video snapshots: only **mode 0** (ModeBoot, the boot overlay's logo screen) uses the **128 x 32** BAT
  (ex_scrsiz 3; MWR bits 4-6 = 011, syscard video.c); before it the card's 32 x 32; the attract (mode 2) and the file
  menu (mode 4) are 64 x 64 like the stages. Mode 0 runs raster effect 1: band 0 at X 0 above a line that moves from
  $10 to $FA (8 lines every 4 frames), band 1 below it at X $300 sliding to $200 ($20 every 4 frames), Y 0. Its BAT:
  columns 6-31 the logo (rows 0-25), columns 64-97 rows 0-2 (what band 1 shows), the rest fill ($0110). Columns modulo
  64 would collide (64-97 over 0-31 in rows 0-2), so **the fold**: the right half (columns 64-127) goes to rows 32-63
  of the SNES's 64 x 64 map (BAT (c, r) to (c - 64, r + 32)); a band whose BXR is 512-1023 is shown with BG1HOFS
  BXR - 512 and BG1VOFS (BYR - L) + 256. Static, no work a frame: map.s MapFold places each BAT write, NativeFoldHV
  turns a band's BXR/BYR into the SNES's registers (raster.s ScrollEv and band 0's start, frame.s WriteBandScroll),
  Bios_E069 (ex_scrsiz) keeps the shape in BatShape ($40:0EFE) and, when it changes, places the whole BAT again from
  BatWords (the PC Engine shows the same VRAM with the new shape). The game's RAM (BXR, BYR, the bands, the BAT
  address space, BatWords) is unchanged: only the SNES's places and registers are folded. The other shapes: 64 x 64 as
  it is; 64 x 32 written again 32 rows on, 32 x 64 again 32 columns on, 32 x 32 at all
  four corners, so the PC Engine's wrap at 256 is the SNES's at 512; 128 x 64 is past the SNES's map and stops (trap $FFD3).
  **The fold's two conditions:** a band's view stays within one half (BXR AND $1FF at most $100), and its rows within
  one 256 ((BYR - L + n) AND $1FF rising and below $100 over its lines). Enforced by tests, not only written down:
  `rastercheck.py --fold` runs the frame's raster steps (the reference port) over the original's frames and checks
  every band of every 128 x 32 frame: **133 frames of the mode 0 path (Beetle, frames 300-980 and the title run), 0
  bands across** (a frame changed to put band 1 at X $350 is caught); and a DIAG build's raster.s stops with trap
  $FFD2 on any band that breaks them (FoldCheck, in ScrollCloseTo).
  **Stage 0 unchanged:** the cart's bytes differ only in the code bank ($C1: the new code in frame.s, map.s and raster.s
  and everything after it moved) and the header's checksum; every data bank is the same. Behaviour: for shape 5
  MapFold gives the address itself and no second place, NativeFoldHV gives BXR/BYR themselves, and KernelStart sets
  BatShape 5 before anything is written, so ex_scrsiz 5 changes nothing. Checked on bsnes at frames 600, 1200 and 1800:
  in both builds every BAT word the game wrote is in MapBuf at its 64 x 64 place, as the SNES entry of it (4,096 of
  4,096). Dumps at the same console frame differ as a whole, because the new code's cycles move where the SA-1's
  frames end; no comparison at the same game frame was possible (the SA-1 is inside a frame at every frame boundary).
- Sprites and palettes: CENSUS.md's "menus (new game)" row: 46 sprites, 68 SNES objects, 4 sprite palettes, 5 BG
  palettes on screen (6 in the BAT); within the SNES's limits. The opening after the file menu (13-14 BG palettes) is
  5.3's, not this.

**The 96 trap sites (codemap, measured).** native.py's graph of boot04-06 walked from the title's and the menu's
entries: the mode handlers ModeBoot (0), ModeAttract (2) and ModeStageLoad (4) (FrameModeDispatch's table cut there:
the other modes run in other memories), the frame interrupt's calls under the title's banks (the frame overlay's two
entries, MPR4-6 $6C/$6F/$74; the sprite writer, MPR3-5 $68/$72/$6F; NextRandom), following every successor and call
codemap found. **50 are on that path:** DispatchSceneObject 1, EffectDispatch00C5 1, MenuStepDispatch 1, ScriptAdvance 1, ScriptPlaceObject 4, ScriptPlaceObjectFrame 3, ScriptPlaceObjectKind2 3, ScriptPlaceObjectState 2, ScriptPlaceObjectTimed 5, ScriptPlaceTitleObjectA 4, ScriptPlaceTitleObjectB 4, ScriptPlayAdpcm 1, ScriptPlayTrack 1, ScriptSound 1, ScriptStartList 1, ScriptStartListAndClear 1, ScriptStartSlotKind1 1, ScriptStartSlotKind2 1, ScriptStartSlotKind3 1, ScriptStep 3, StepObjectFrames 6, VramListFromIndex 4. They are pointers read through windows whose banks codemap does not know
at the site (the object scripts' interpreter, the title's object placing, VramListFromIndex) and three jumps through
tables or pointers; each needs its pointer's reach listed (native.py POINTERS, from the scripts' tables) or a native.
**46 are not reached** on codemap's graph from those entries: CameraModeVertical 2, ContinueFade 16, DrawGlyphText 15, JumpThroughRecord 1, LookUpTerrainBelow 1, LookUpTerrainBelowAlt 1, MoveOnMap 2, MovePlayerYIfMoving 1, PlaceObjectList 5, PlayerAndCameraFrame 1, RunStreamRecord 1. Not a proof beyond codemap's graph: past the
on-path jumps codemap could not follow (DispatchSceneObject's pointer jump, MenuStepDispatch's table, EffectDispatch00C5)
the graph has no edges, so those three must be resolved first and the walk run again before the 46 count as proven.

**Files.** New, the title/menu agent's: `tools/snes/native/title.s` (the title's natives), `menu.s` (the file menu's
text, glyphs and name entry), `menufx.s` (the C5 overlay's palette and list copies, from palette.s's and vlist.s's
logic). **Shared files that must change** (the stage 0 agent's; to be agreed before building):
1. **native.py:** a second memory, boot04-06, translated into its own code bank, and the switch between the two
   copies where the game changes memory (LoadSceneScript loading the stage's scenes: the code after it runs in the
   stage's copy); game.json and stubs per memory; SPLICES for the title memory's own copy of the sprite writer.
2. **ncart.py:** the second code bank in the ROM layout; vlists.py run over the title's VRAM lists too.
3. **vlists.py:** the title's and the menu's VRAM lists (scene $04's overlay calls, the C5 channel lists).
4. **frame.s:** KernelStart's boot route: today it goes straight into ModeEnding's stage entry. A build flag giving
   the real path (KernelIdle and the mode loop from ModeBoot) and one into the file menu (ModeStageLoad, mode 4, with
   the title's set-up done), and the frame interrupt's calls to the copy of the memory loaded.
5. **map.s:** the 128 x 32 BAT (above).
6. **sprites.s:** none expected beyond the SPLICES addresses, if the title's sprite writer is the same routine.

**The check that saves work.** A snesbox script: boot into the file menu, start a new slot, enter a name, confirm (the
menu writes the file: FileMenuLeaveStep's BackupWrite), dump BW-RAM; reset; boot again and open the file menu (it
reads the file: FileMenuReadSave's BackupRead), dump. Pass: $43:F000-$43:F08F equals the first dump's $40:7D00-$7D8F,
the check word holds the card's rule, and after the reset $40:7D00-$7D8F equals the region. snesbox needs a `reset`
command (retro_reset; BW-RAM kept as on a cart): the raster agent's, in a commit of its own.

### 5.6 Handover: the raster / saves / title agent's work (2026-11-29, held)

**Done (on snes-port):** raster effects as HDMA (raster.s, 5.4; every effect checked against raster.c by
tools/snes/rastercheck.py; the steps after the frame's logic; the flatten in the OAM, sprites.s); the BAT's shapes and
the 128 x 32 fold (map.s MapFold/NativeFoldHV/NativeMapRebuild, frame.s Bios_E069 and WriteBandScroll, 5.5); native
saves (save.s, header.s type $35, 5.2); NativeTileWord (menu.s, BG tile words through a shadow at $42:6000 and the
upload ring; vram.s calls it); the ROM allocator (tools/snes/layout.py, ncart.py, cart.cfg generated); snesbox `poke`
and `reset`; the title memory's plan (5.5) and the scenes' data measurement (3.1).

**Next, in order, when resumed:**
1. The 2.2 MB "neither" of 3.1. Measured again with every scene-load prefix (206 memories: each layered memory's
   prefixes, and the stages with ModeEnding's $05): of the 7.34 MB the scenes read, code 1.24 MB, pointer-only 0.56
   MB, VRAM-list-only 3.5 MB, **neither 2.04 MB** still. Next: the channel tables' real lengths (most of the 9,760
   failed entries are reads past a table's end) and which data the scenes' own overlay code reads before a later
   scene replaces it.
2. Multi-memory (Jeff's ruling, 3.1 and the merger's note): shared code once, a table of routine addresses for window
   code that differs by memory, each scene's data at its own ROM address reached through the data bank or a long
   pointer the scene load sets, BW-RAM homes filled by the native LoadSceneScript; stage 0 alone byte-identical.
3. The title's and menu's natives (5.5's list of 42; menu.s holds the BAT-only ones under TITLE_MEMORY, not yet
   built: they need the title memory's homes, MW5 = bank $6F's window-5 home, and its R_..._6A6B6Fxx labels), the
   card's font for DrawGlyphPair (ex_getfnt), the boot route into the file menu (frame.s flag), and the save check
   (snesbox: save, reset, read back).
4. The 96 trap sites: 50 on the title/menu path need pointer reaches or natives; then the walk again (5.5).
5. The title screen's VRAM plan (mode 2: tiles $110-$541, 714 on one frame, past the 1,024-tile window as mapped).

**Files:** raster.s, save.s, menu.s, layout.py, rastercheck.py are this agent's; the shared ones it changed (map.s,
frame.s, vram.s's one branch, sprites.s's two CELL_MASKS lines, ncart.py, native.py, cart.cfg, header.s, snesbox.c)
by agreement. Scratch tools (not in the tree): measure.py (3.1's measurement), reach.py (the trap walk), fit/e24/flat
scripts (the Beetle checks), all under the agent's scratch directory. Branch: snes-port only.

## 5.2 Saves (Jeff's direction, 2026-11-28; built: `tools/snes/native/save.s`)

**What the game saves.** One backup file in the System Card's backup RAM, $90 bytes, named by the 12 bytes at $6C9A
("X DRACULA X "), kept in RAM at `SaveBuffer` ($7D00, kernel bank $6A). It holds three slots of $30 bytes at the
offsets `SaveSlotOffsets` gives ($53D4: 0, $30, $60). In a slot, from the code that writes it (game_mode.s
SaveProgress/SaveScore/ModeScreen, file_menu.s): +0 the character (`ProgressCharacter`), +1 to +$14 the stage bits by
character, reached then visited (`StagesReached` $3F43, `StagesVisited` $3F4D, $14 bytes), +$1D-$1E the continues
used (BCD), +$1F-$21 the total score (BCD, held at 999999), +$25 the flag the bonus stage ($8A) sets; the rest of the
slot (its name, marks) is the file menu's.

**When it reads and writes.** The title's set-up reads it (TitleSetUp: whether it read without trouble). The file
menu reads it (FileMenuReadSave): 0 shows the slots; 1 (no file) clears $7D00-$7D8F and writes it; $FF (not
formatted) formats, then does the same; any other answer (2, a bad checksum) goes to page $0D. A write that answers 1
(no room) also goes to page $0D; any other non-zero answer spins. Leaving the file menu writes it
(FileMenuLeaveStep). A stage's end and a death write the slot (SaveProgress, SaveScore: read, change the slot,
write), and the bonus stage sets its flag the same way. The game uses only A from the calls (`tax`, `beq`, `dec`)
and the flags it sets; the registers after them are overwritten before use (checked at each caller).

**The card's calls, from syscard/src/backup.c.** BackupRead (0048:424) gives bm_read _AX $6C9A, _BX $7D00, _CX $90,
_DX 0: A 0 read, 1 no such file, 2 bad checksum (the bytes still copied), $FF not formatted; _CX the bytes read. 
BackupWrite (0048:443) gives _AX the name, runs bm_delete, then bm_free (_CX the bytes free: end less next free less
a $12-byte header, 0 if negative; untouched if not formatted), compares _CX with $92 (`cmp`, `sbc #0`, `bmi`: A 1 if
less), then gives bm_write _AX, _BX $7D00, _CX $90, _DX 0: A 0 written, 1 no room, $FF not formatted. The card's
checksum rule: a file's check word plus the 16-bit sum of its name and data is zero (bm_sum_file, bm_write).
BackupFormat (0048:47A) gives bm_format _AX $6C8F, the 11-byte password "!BM FORMAT!" (the card compares it with its
own): A 0, or 1 for a wrong one, which stops the game in BackupFailed. Every call ends with interrupts on (bm_close).

**Native (save.s).** The save region is **$43:F000-$43:F0FF** of the cart's battery-backed BW-RAM (cart type $35),
outside every work area (native.inc's homes and buffers, RasterPal, the sprite tables); only save.s touches it:
$43:F000-$43:F08F the file's bytes in the game's own layout, $43:F090 its check word (the card's rule), $43:F092
"RNDO" once formatted (standing for the card's signature), $43:F096 $5A while the file is there. The three natives
answer as the card's calls do, with the same _AX-_DX the game's routines leave: read copies the bytes to $40:7D00 and
checks the sum (2 on a mismatch); write deletes, answers bm_free's room as $0092 (the region holds the file: the $90
bytes and the closing zero length the game asks for), copies $40:7D00 in and writes the check word; format checks the
password and marks the region formatted with no file. Fresh SRAM reads as not formatted, so the file menu formats it
and writes a cleared file, as on a new System Card. Not written: the card's own work bytes (zero page $EC-$F1,
$22B3-$22B4), which the game never reads. `SaveProgress`, `SaveScore` and the file menu stay translated logic.
Cart header (header.s): map mode $23, type **$35** (SA-1, RAM, battery), RAM $08 (256 KB).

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
python3 tools/snes/native.py [--stats]     # the native translation: build/snes/native/{game.s,stubs.s,game.json}
python3 tools/snes/ncart.py                # build/snes/native/rondo-native.sfc (untracked)
build/snes/snesbox --core <srfx>/tools/toolchains/bsnes/bsnes_libretro.dylib --rom build/snes/native/rondo-native.sfc --script S --out DIR
python3 tools/snes/nlook.py DIR NAME       # where the SA-1 stopped, frame times
# the first prototype (imitation design, superseded; kept for its measurements in section 1):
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
