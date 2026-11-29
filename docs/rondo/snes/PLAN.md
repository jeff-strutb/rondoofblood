# Rondo of Blood on the SNES: feasibility probe and plan

Target: SNES + SA-1 (10.74 MHz 65816) + MSU-1, ExHiROM-size cart, the game's own code translated from the
filed HuC6280 assembly (asm/rondo), the C (src/rondo) as its specification. Probe of 2026-11-28, branch
`snes-port`. Everything below says whether it was **measured** (and how) or is an **estimate**.

## 1. What was built

| Piece | Where | What it does |
|---|---|---|
| inventory | `tools/snes/inventory.py` | For one memory of the code map (default stage 0): the routines reached, each operand's region, whether the bank behind a window is known, TAM sites, I/O ports |
| translator | `tools/snes/translate.py` | HuC6280 to 65816 for every instruction the code map reaches in a memory (section 4) |
| runtime | `tools/snes/runtime/` | SA-1 side (`sa1.s`: boot, frame interrupt, MMU, ports, block moves, dispatch; `bios.s`: the System Card calls) and S-CPU side (`scpu.s`: boot, the PC Engine's VRAM and colour table kept in work RAM, converted and moved to the PPU) |
| cart | `tools/snes/cart.py` | Links it into a 4 MB SA-1 cart (`build/snes/proto/rondo-sa1.sfc`, untracked: it holds the disc's bytes). `--diag` adds PC sampling and helper traces, `--prof` times the helpers |
| bsnes host | `tools/snes/snesbox/snesbox.c`, `tools/snes/look.py` | Runs the cart on the cycle-accurate bsnes core from the Stunt Race FX repo (speed shortcuts off: accurate PPU, DSP, coprocessor sync), saves frames, I-RAM, BW-RAM, VRAM; `look.py` reads the SA-1's state and frame-time log |

## 2. Census and the FXPak Pro check

The palette and sprite census of the original (and its Beetle cross-check) and the FXPak Pro SA-1 + MSU-1
check are in [CENSUS.md](CENSUS.md), kept by the census work on this branch. This page covers the cart, the
prototype and the CPU measurement.

## 4. The translation (measured on stage 0)

The code map's stage 0 memory (the boot's scenes 4 and 6, Richter's scene 0, stage scenes $10 and $12) plus
the boot's own phase: **20,385 HuC6280 instructions, 1,173 units (filed routines and code no routine
holds), translated to 56,053 bytes of 65816**, one 64 KB bank, no instruction refused except two
fall-throughs off a window's end into code the map never reached.

Machine model (each choice with its reason in `translate.py`'s header):

- SA-1 native mode, A/X/Y 8-bit throughout; data bank $40 = BW-RAM laid out as the HuC6280's fixed logical map
  ($2000-$3FFF work RAM, $4000-$7FFF the kernel's banks $69/$6A); direct page $6000 and stack $61xx are the
  work RAM's first two pages seen through the SA-1's BW-RAM window (BMAP 1), so zero-page and absolute
  operands into the fixed map are unchanged (4,840 absolute, 2,581 zero page).
- **TAM/TMA:** every physical 8 KB bank has a fixed home (BW-RAM $40-$43; ROM for the boot-only banks
  $75-$77). An operand into a window whose bank the code map knows becomes a home address (295 moved within
  bank $40, 12 long, 133 through a data-bank switch); unknown or path-dependent banks (6) and pointer
  operands go through `HwFar`, which resolves the window through the MPR copy TAM keeps. Indirect reads test
  the pointer first (70 inline, 195 through the helper).
- **Block moves** (TII 1, TIA 5, TAI 24) go through `HwBlock` a byte at a time, so a block to the VDC or VCE
  port behaves as on the HuC6280.
- **BBR/BBS (52), RMB/SMB (31), CLA/CLX/CLY (246), SAX/SAY/SXY, TST (64), ST0/ST1/ST2** become 65816 sequences
  or helpers that keep the HuC6280's flags where a later instruction can read them (forward liveness).
- **Calls:** JSR/RTS/JMP as they are (one bank: the original's two-byte frames, so code that pulls its
  return address works). Jump tables (58), RTS to a pushed table address (1) and calls whose bank differs by
  path go through an entry table keyed by (bank, run address); since a bank holds different code over time
  (bank $6C: the boot's effect overlay, then stage 0's code moved there by scene $12's overlay call, as the
  original's RAM in the prologue shows), each entry carries its first two disc bytes and the runtime picks
  the one loaded. Pushed return addresses (`LDA #>x/PHA/LDA #<x/PHA`) are translated.
- **I/O:** VDC/VCE ports through the hardware layer; the data port's stores (147 sites) through lean helpers.
  The System Card's 24 calls are SNES routines (`bios.s`): `cd_read` copies sectors from ROM, ADPCM, CD-DA
  and backup memory answer idle/empty.

## 5. What the prototype shows (measured on bsnes)

- **It boots**: the S-CPU starts the SA-1, which loads the kernel from ROM as the boot program would, runs
  the translated `KernelStart` (RAM cleared, the card's setup, scenes 4 and 6 loaded and their overlay's
  decompressor run, the interrupt handlers set), then the harness enters stage 0 as the opening's last mode
  does (`ModeEnding_at0` with zStage $40, Richter, inside the frame with zFrameBusy set). The loads match
  the original's RAM bank for bank (checked against Beetle's dump of the prologue).
- **It draws stage 0's background**: the prologue's sky and forest, from the game's own VRAM and colour
  writes converted by the S-CPU. Screens (not tracked):
  `build/snes/shots/proto-s2.png`, `proto-s3.png`, `proto-s5.png` (frames 1000, 1300, 2320; the pad held
  right and B between them), and the original for comparison, `build/snes/shots/original-pce-stage0.png`.
- **The game logic runs**: mode 5 (the stage) every frame, Richter's object code, the stage's scroll and
  tile streaming, the effect lists. Nothing traps.
- **Not shown:** sprites (the S-CPU does not yet convert the SAT and sprite patterns: no Richter on screen),
  raster bands (one scroll for the whole screen, so the playfield does not scroll and the parallax bands are
  not split), PC Engine palettes 8-15, sound, CD audio. The trees look darker than the original's: palettes
  a raster effect sets mid-frame are not carried.

## 6. SA-1 CPU load (measured on bsnes)

From the SA-1's H/V counter, latched at the frame interrupt's entry and at its handler's return
(`Sa1Irq`/`Sa1FrameEnd`), plus whole frames for each vertical blank the frame ran past. 64 consecutive
frames each, stage 0, non-diagnostic build:

| point (SNES frame) | game frames done | min | median | p75 | max | median SA-1 cycles |
|---|---|---|---|---|---|---|
| 1300 (just after the stage starts) | 351 | 478% | 495% | 514% | 696% | 884,420 |
| 1720 (pad right) | 425 | 407% | 483% | 596% | 714% | 862,406 |
| 2320 (idle) | 590 | 262% | 276% | 312% | 407% | 492,834 |
| during loads: the late-frame path only (video and sound kept up) | | 5.3% | 5.3% | | | ~9,500 |

(100% = one NTSC frame, 357,368 master clocks, 178,684 SA-1 cycles.) **As built, a stage frame takes 2.7-5
frames of SA-1 time: the prototype runs stage 0 at roughly 12-20 game frames a second.**

Where the time goes (measured): a `--prof` build that times every full helper puts **about 55% of the frame
in the hardware-layer helpers** (338% of 620% at the same point; that build is slower by its own timing).
PC samples of a `--diag` build (one sample a frame at a moving line, 300 frames) put most samples in the
port helpers (VDC register and data stores, TMA), the ring buffer waiting for the S-CPU, and block moves;
the callers are the stage's tile streaming (`CopyTileBlockToVram`, `BlendStageTileRows`), the sprite
builder (code at $8000 in bank $72) writing the SAT through the VDC's port, and `FrameInterruptExit`'s TAMs.
Making the data-port stores lean (one change, measured) took the median from 565% to 483% at the same point.

What is measured and what is not: the totals and the helper share are measured. What the translated game
logic alone costs is not separated: "the rest" (about 45%) still holds the lean port helpers, the nested
late frames that a long frame takes, and the BW-RAM wait states. **Estimate, from the samples:** the game
logic is a minority of the frame; the cost is the PC Engine's hardware protocol emulated a byte at a time.

## 7. Risks left

1. **The video protocol is the bottleneck (measured).** Emulating VDC/VCE port writes byte by byte on the
   SA-1 costs 2-5 frames per frame. A native port must not emulate the port: the routines that stream tiles,
   build the SAT and load palettes need SNES versions writing tilemap/OAM/CGRAM buffers directly (the C
   decomp names them; about a dozen routines). This is the largest change to the "translate everything"
   approach and needs Jeff's decision (section 9).
2. **BW-RAM speed.** Zero page, stack and work RAM live in BW-RAM (2 SA-1 cycles an access). Moving the zero
   page and stack to I-RAM (1 cycle) needs the 2 absolute aliases rewritten; not measured.
3. **Memory.** 256 KB BW-RAM holds the 29 banks that change plus work RAM, with 16 KB left (now the event
   ring and the diagnostic trace). No room for a PC Engine VRAM copy on the SA-1 side; VRAM reads are asked
   of the S-CPU (it keeps the copy in work RAM).
4. **Code banks.** Stage 0 with its boot phase is 56 KB of 65816, one bank. The whole game is about 309 KB of
   HuC6280 code (codemap). One bank per stage memory (kernel duplicated in each) keeps JSR/RTS; whether
   every stage fits 64 KB is not measured.
5. **The static model misses runtime moves.** codemap models disc reads; scene $12's overlay moves code into
   bank $6C. Each stage needs its phases checked against the original's RAM (as done here with Beetle).
6. **Palettes and sprites over the SNES's limits** in some frames: see [CENSUS.md](CENSUS.md).
7. **Raster effects**: 30 raster handlers in the kernel; SNES HDMA can do scroll bands and colour changes,
   but each handler needs a native equivalent.
8. **Not checked**: audio (PSG driver to SPC700, CD-DA and ADPCM to MSU-1), the timing of CD waits, the
   FXPak's own SA-1 timing.

## 8. Plan for the full port (estimates)

1. **Video layer native, not emulated** (decision needed): SNES versions of the tile streaming, SAT builder,
   palette loaders and raster effects, called where the translated code calls the originals. Keep the
   S-CPU as the PPU's owner (it already converts tiles, BAT and colours); move the SAT to an OAM builder with
   a sprite-pattern cache (PC Engine 16x16 patterns map to four SNES tiles by a byte permutation, no bit
   shuffling). Target: frame time from 2.7-5 frames to under one (estimate; to be measured stage by stage).
2. **Zero page and stack in I-RAM**, the window homes chosen by access counts (measure with `--prof`).
3. **Per-stage memories**: run `translate.py` per stage memory, check each phase against the original's RAM
   (Beetle dump at the stage, as section 4 did for bank $6C), one code bank each.
4. **Palettes**: a per-stage palette plan from the census ([CENSUS.md](CENSUS.md)): 8 BG and 8 sprite slots.
5. **Audio**: the PSG driver on the SPC700 (it is data-driven and decompiled); CD-DA and ADPCM to MSU-1.
6. **Front end**: title, menus, opening and endings, after the stages.

## 9. Decisions for Jeff

- **Emulate or replace the video protocol?** Measured: emulating the PC Engine's VDC port on the SA-1 is
  2-5 frames per frame. Replacing the dozen video routines with native SNES ones departs from "translate
  the filed assembly" for those routines. Needs your call.
- **Palette limits:** where the census ([CENSUS.md](CENSUS.md)) finds more palettes in a frame than the
  SNES has, the allocation is your call per stage.
- **The prototype's entry harness** enters stage 0 the way the opening's last mode does, skipping the title,
  menus and opening (section 5).

## 10. Reproducing

```bash
python3 tools/snes/translate.py            # build/snes/proto/game.s
python3 tools/snes/cart.py [--diag|--prof] # build/snes/proto/rondo-sa1.sfc
cc -O2 -I <libretro.h dir> -o build/snes/snesbox tools/snes/snesbox/snesbox.c
build/snes/snesbox --core <srfx>/tools/toolchains/bsnes/bsnes_libretro.dylib --rom build/snes/proto/rondo-sa1.sfc --script S --out DIR
python3 tools/snes/look.py DIR NAME        # state, trap, frame times
```
