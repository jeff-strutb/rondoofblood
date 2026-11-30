# Porting a stage: the playbook (lessons from stage 0)

Read [CLAUDE.md](../../../CLAUDE.md) first: a true native port, nothing imitating the PC Engine. This page is the
short method; the detail behind each line is in PLAN 4a-4c and HANDOVER-4c.

## Full analysis before any design (Jeff, 2026-11-29: "You should have to guess at NONE of this")

Stage 0's sprites took five layouts because each was proposed before the demand and the capacity were known in
full. Never again. Before proposing any design for a stage or a subsystem:
1. **The complete demand, from the decompilation** (C first): every object kind and how it is spawned, every frame
   its code can set, counts alive at once, lifetimes, the lines it can cover, which kinds can be on screen together.
   Runs confirm the analysis; they never stand in for it.
2. **The complete capacity, from the SNES documentation**, written down: 128 OAM entries, 32 sprites and 34 slivers
   a line, 128 cells a line can name (two 8 KB tables), OBSEL's bases and gaps, VRAM writable only in vblank, DMA
   bytes a line, HDMA, the SA-1's facilities.
3. **The costs that matter, measured once on bsnes** with a small test, not estimated: the vblank's usable lines,
   a DMA start's setup, bytes a line.
4. **Every candidate design computed against all of the demand** with a tool, worst case included, and the one that
   fits chosen. Present that one with its numbers; if none fits, say so with the numbers, once.
5. Then build it, once.

## The order, per stage

1. **Enumerate from the game's data, not from runs.** The stage's object bank's kind table (stage 0: bank $70, sector
   0259, $AB3A), each kind's handler, what spawns it (spawn tables, objects spawning objects, Richter's sub-weapons,
   item crash, pickups), its sprite set and the frames its code can set, how many can exist at once. Include the
   stage's ending and boss as parts of their own. Runs only validate.
2. **Split the kinds:** deterministic (a pure function of the game frame: check the code for pad, player-state or
   random reads) and input-driven.
3. **Plan sprite VRAM at build time** (`tools/snes/port/`): deterministic sets resident by stage part, animated by
   OBSEL name select per frame and band through HDMA (a repeating loop costs no uploads); input-driven kinds in fixed
   slots in the table every band shares (T2), sized from their frames. Report the fit per part and band before
   building; if it doesn't fit, stop and report by how much.
4. **Palettes, BG, raster** per stage from the census: more than 8 palettes on screen means HDMA palette bands or
   merging; check every candidate against the original's colours.
5. **Build, then check:** `sprcheck.py` sampled pictures pixel-identical; game RAM against the previous build with
   every difference explained; frames finished and the vblank counters.
6. **Stress test before calling it done:** random input, several seeds, long enough to reach the stage's end and
   boss. Counters: slot misses, late loads, unplaced objects, traps. Every trap there is unported code play reaches.
7. A 50 s video with sound (`snesbox --wav`).

## Rulings on the game code's port (Jeff, 2026-11-29)

- **Native SNES addressing**: the overlays' tables at fixed SNES places from the build; pointer fields in game RAM
  hold SNES addresses (24 bits where needed); routines that ran under several PC Engine bank states take the bank from
  their caller. Checked as game RAM equal apart from the pointer fields, compared through the build's PC Engine-to-SNES
  address map (ANALYSIS-NATIVE.md 2b).
- **Loads with the display off do not count** against the late-frame bar.
- **Controls**: the SNES's own layout, B jumps, Y whips, Start pauses; nothing custom.
- **Native game-RAM layout** (Jeff, 2026-11-30: "Approve"): object positions and velocities as 16-bit words, the ten
  hottest object arrays in I-RAM, the scroll layers' fraction/low/high interleaved; game state exact in value, checked
  through the build's field map as the pointers are (ANALYSIS-HOTLOOPS.md). A field moves only after its new place is
  written in the field map and the sprite writer's switch-over is agreed.
- **Colours in game RAM are BGR555** (the SNES form, CLAUDE.md; the coordinating session, 2026-11-30): a fade step
  gives exactly the colour the original's GRB333 step gives after the cart's 3-to-5-bit level mapping (a move to the
  next level's value, not a fixed subtract); every fade step's CGRAM checked against the build before.
- **Registers kept only where the C passes them on** (coordinating session, 2026-11-30): a native routine keeps A,
  the flags and the registers only where the decompilation's C shows a caller reads them, noted in its header.

## SNES budget facts (measured on stage 0)

- **The bar (Jeff, 2026-11-29): no late frames.** 0 late uploads and 0 game frames over budget, in every run; no DMA
  past line 262 with the display on. "The SNES is more than capable especially with the SA-1." Design to it: the
  SA-1 prepares the vblank's DMA list, the S-CPU runs chained channels with no per-load arithmetic.
  Frames with the display off for a load (a stage's start, a restart) are exempt, as the original's loads are (Jeff,
  2026-11-29); the bar applies to every frame with the display on.
- Sprites on one line see 16 KB: 128 cells of 16x16. The PC Engine's game expects far more; OBSEL name select by
  band is how the SNES reaches the rest of VRAM.
- VRAM is written only between frames: ~37 lines. Fixed costs were ~10 lines (OAM 3.8, map 4.6, raster 1.2, entry
  0.5). DMA moves ~170 bytes a line; each DMA start costs ~950 master clocks of setup.
- One DMA start writes one contiguous VRAM run (one $2116 address): a 16x16 cell is two 64-byte halves 256 words
  apart. Batch loads only where the planner placed them side by side.
- Send OAM, colours and the map only when they change.
- A BG layer suits one rigid object whose parts sit on the 8-pixel grid and use one palette per tile (Death and the
  carriage both failed this).
- The S-CPU must never block on the SPC700: queue and check back next frame.
- Input-driven objects use dynamic sprites (Jeff, 2026-11-29): on each frame change the frame's graphics are copied
  from ROM into free space in the shared table and OAM points at them; no residency lookup. Budget them by what is
  shown per frame and per line (stage 0's Death fight: 59 cells a frame, 21 a line), not by every frame they own.
- As built (Jeff's final ruling, "share loaded pieces"): a count per cell of the shown objects using it, missing
  cells loaded, a cell freed at zero. An upload into a place the screen may still show must wait until its own table
  is shown (a held ring entry), and those uploads need a ring of their own moved first, or the build's queued loads
  starve them.
- With OBSEL's base at T2 the second table can only be T3-T6 (name select 0-3): a fourth lower table at T7 is not
  reachable. Places kept free in every band table for a shared pool make a static loop reload: on stage 0, 24 places
  cost 404 cells a 130-frame loop (from 0), 8 places 80. Measure the loop's reload before choosing the reservation.
- Per-cell dynamic loads cost ~1 line a half against a whole-row DMA's ~0.4; place a frame's new cells side by side.
- Chained DMA (measured on bsnes, ANALYSIS-STAGE0.md 3.9): each half needs a channel for its VRAM word ($2116,
  mode 1) and one for its 64 bytes ($2118). Channel 7 carries the band line's HDMA, so at most three halves go per
  start (channels 0-5), with their modes, targets and banks set once at boot. That costs 698 clocks a half plus
  1,020 a vertical blank, against 1,243-1,575 a half in a per-load loop. Its floor is the bytes, 8.25 clocks each.
- Many-copy projectile kinds load all their frames once per kind while any copy is on screen, shared by every copy
  (Jeff, 2026-11-29).
- Where that still doesn't fit (stage 0's Death fight, worst case), input-driven objects share loaded cells: a count
  per cell of the shown objects using it, a frame change loads only the cells not already loaded, a cell is freed at
  count zero (Jeff, 2026-11-29: "Share loaded pieces"). Budget: the cells shown per frame.

## Bugs that cost the most time (check for them first)

- The planner's game frame and the cart's off by one: every frame drew the previous frame's sprites.
- A whole sprite record dropped when one piece was off screen.
- 8-bit A with 16-bit X: TAX takes B as X's high byte (MoveMap's garbage counts; a buffer index lost across a call).
- The S-CPU never unmasked interrupts: the line interrupt never fired, and a checker that modelled the design
  instead of reading the real picture could not see it.
- Routines reached only by play (the ending's Native_ClearStageBitRows) trap: the stress test finds them.

## How to work

- Read the decompilation's typed C first (`rondoofblood/src/rondo`): its named calls and fields are the map of what
  spawns what and which frames a kind sets; grep them to walk the call graph. Use the asm for exact bytes only.
- Write the expected numbers before each change; measure after; one change at a time.
- When Jeff has ruled headroom plus a stress test, don't go back to proofs.
- Work alone in one session (no subagents); compact rather than start a new session.
- Lead with the SNES's own technique when a budget doesn't fit, and check it against the original before using it.
