# Rondo of Blood on the SNES: feasibility

**THE HARDEST RULE OF THIS PORT ([CLAUDE.md](../../../CLAUDE.md)):** a true native SNES port. Nothing imitates the PC Engine: no
static recompilation or translation (the game code is hand-ported from the decompilation's assembly and C), and no
layer that converts PC Engine-shaped output (sprite table, VRAM addresses, background map, palette or scroll writes,
PSG/ADPCM/CD) at runtime. Data is converted at build time; the code drives the SNES hardware directly. Jeff,
2026-11-29: "We are NOT building a static recombination here. We are NOT trying to imitate a PCE."

Status, 2026-11-28: **feasible**, on an SNES cart with the SA-1 and MSU-1. Every place the game goes over the
SNES's limits has a native fix (below), and the hardware it needs exists and runs on the FXPak Pro. One number is
still open: the SA-1's time per frame for the native design. It is being measured on bsnes as stage 0 is rebuilt
natively ([PLAN.md](PLAN.md), section 5).

This page sums up what is known and where it came from. The detail is in [PLAN.md](PLAN.md) (the design and its
work order) and [CENSUS.md](CENSUS.md) (the palette and sprite counts, scene by scene).

## The architecture (Jeff's direction, 2026-11-28)

A true native port of the game, built from the decompilation. Nothing imitates the PC Engine.

- **Game logic:** native 65816 on the SA-1 (10.74 MHz), hand-ported from the decompilation's assembly and typed C
  (no translation), written to drive the SNES hardware directly.
- **Loading:** each scene's code and data are placed in ROM (or BW-RAM where they really are RAM) and addressed when
  the cart is built. The decompilation's code map knows what every scene loads where.
- **Video:** the SNES's own means. Background modes and layers (mode 3's 8bpp layer where a scene needs it), OAM built
  from the game's object state, DMA for tiles, HDMA for raster scroll bands and palette changes, mode 7 where an
  effect suits it.
- **Sound:** a native SPC700 driver for the sound effects; CD audio and ADPCM voices from MSU-1.
- **Data** is transformed at build time from the disc's own bytes: graphics decompressed, pointer tables widened to
  24-bit, tiles in the form each scene's mode uses, samples as BRR.
- **Saves:** the original's persistent saves in the System Card's backup RAM (save slots, stages reached and
  visited, scores) go to the cart's battery-backed SRAM, through native save routines written from the game's.
- **Cutscenes:** the opening, the endings and the in-stage scenes, drawn by the game's scene engine with ADPCM voices,
  are ported natively like the stages: the scene engine as native code, its pictures through the SNES's video, the
  MSU-1 data port streaming their large graphics, and the voices as MSU-1 audio.
- **Everything the original does is ported** (Jeff, 2026-11-28): stages, menus, cutscenes, sound, music, voices and
  saves.

Jeff's rulings on how the port is judged:
- Game logic and game RAM stay behaviour-exact to the decompilation's C.
- Each native video or sound routine is written to show the same thing as the original (the same tiles, sprites,
  colours and scroll on each line), derived from what the routine does. No runner gates it; screenshots beside the
  original are a demonstration.

## What the SNES has to fit

From the census (counts measured on Beetle PCE over each stage's first 3,000 frames, plus a static walk of the
sprite definitions). Everything else is inside the SNES's limits.

| Over the limit | Worst case | Native fix |
|---|---|---|
| Background palettes, opening | 14 on screen; the SNES has 8 | The screen is in bands that each need 8 or fewer; HDMA rewrites a few palettes between bands |
| Background palettes, burning town (stage 02) | 13 | Only 31-35 distinct colours are used; they merge into 3-5 SNES palettes |
| Sprite palettes, stages 05 and 0B and the prologue | 9-10; the SNES has 8 | Merge per stage (0B's worst frame merges to 6) or reassign each frame in vertical blank |
| Sprite objects, the prologue | 135-137 SNES objects; the SNES has 128 | Two frames only: the foreground tree trunk, 28 tall sprites. Draw it on a background layer, or use the larger sprite size pair |

Comfortably inside the limits:
- at most 23 SNES objects on one line, against 32 (and 34 8-pixel slivers);
- all six PC Engine sprite shapes built from 16×16 and 32×32 objects;
- sprite tiles: at most 107 of the 128 16×16 cells.

Three stages (09, 0A, 0B) change sprite palette 0 below a scan line (raster effects 8, 14, 23, 25 and 29): one
extra sprite palette, and an HDMA write or a split for objects across the line.

Not yet covered: the secret stages (the continue route the census used can't reach them, so they are covered only
statically), and bosses and rooms past each stage's first 3,000 frames.

## Hardware

- **SA-1 with MSU-1 on the FXPak Pro / sd2snes:** supported. From the source and changelog (`mrehkopf/sd2snes`): the
  SA-1 FPGA core instantiates the MSU-1 module and decodes it at $2000-$2007; the MCU enables MSU-1 for any ROM with
  a `.msu` file; v1.9.0 "add SA-1 support", v1.10.2 "fixes MSU1 volume boost on ... SA-1". Not tested on hardware.
- **Only the main SNES CPU reaches the MSU-1 registers** (the SA-1 core has none), so the SA-1 passes its music and
  voice requests to it.

## CPU time

The first prototype imitated the PC Engine's video chip, and its numbers are why that design was dropped:

| Measured on bsnes, stage 0, first prototype | SA-1 time per frame |
|---|---|
| Median, by point in the run | 276% to 495% of one frame |
| Share spent in the imitation helpers | about 55% |

The native design removes that layer and the per-write work behind it. Its own number comes from the stage 0
rebuild now under way; this page will be updated with it.

## What has been built

- `tools/snes/translate.py`: the HuC6280-to-65816 translator (stage 0's 20,385 instructions become 56 KB of 65816).
- `tools/snes/inventory.py`, `census.py`, `spritedefs.py`, `palmerge.py`, `pcesnap/`: the census tools.
- `tools/snes/cart.py`, `runtime/`, `snesbox/`: the cart builder, the SA-1 runtime and the headless bsnes host.
- The first prototype booted on bsnes and drew stage 0's background. It is being rebuilt to the native design.

No game data is in the repository: carts are built into `build/` from your own disc.
