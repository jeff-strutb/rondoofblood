# The hottest game-logic routines as native 65816/SA-1 designs (2026-11-29)

Requested by the coordinating session for Jeff: the ten hottest game-logic routines, each one's cost in today's
layout against a native layout (16-bit where the C's values are 16-bit, the hot arrays in I-RAM, the SA-1's
multiply, 65816 loop structure), and the RAM layout change each would need. Game state stays exact in value. A
layout change would be checked through a mapping, as the pointers are. **A layout change is Jeff's call.** Nothing
here is built.

## The measured base
- **Profile:** profile.py, whip run, 759,106 SA-1 samples, one a line. 512,336 of them are busy (outside the idle
  loop); there are 2,850 vertical blanks. "Lines/frame" below is a routine's samples over 2,850.
- **Memory cost** (measured): an SA-1 data byte from BW-RAM (bank $40, where the object arrays live) costs 1 cycle
  more than one from I-RAM.
- **Cycles:** a line is 682 SA-1 cycles.
- **I-RAM:** 930 bytes free ($045E-$07FF), never nonzero in 120 dumps across both runs.
- **The workload:** counted from the trace of every settled game frame (2,751). The hit test looks at 165
  player-side slots a frame (mean), but only 1.1 of them are active (at most 2). It compares 11.5 pairs. 13.6 of the
  72 objects $10-$57 are in use; 10.3 of those are tested.
- **Cycle models:** counted by instruction for each path and checked against the profile. The hit test's model gives
  7,800 cycles a frame against 6,400 measured, so it is about 20% high. The others are scaled to their measured
  samples.

## The decisive number: how far over the late frames are
Today (dffe9916), whip run: 98 late frames out of 2,751. They are over the 262-line budget by:

| over by | ≤5 | ≤10 | ≤15 | ≤25 | ≤50 | more |
|---|---|---|---|---|---|---|
| frames | 6 | 12 | 15 | 18 | 24 | 74 |

The median late frame is **188 lines over** (about 450 lines). With no input: 68 late, 56 of them more than 50 over,
median 182 over. The ten routines below together come to about 11 lines a frame of possible saving. Taken off every
frame, that clears the late frames within 10-15 lines of the budget: about 12-15 of 98 whip, 2-5 of 68 no input. The
rest are frames far over the budget. Earlier frame-by-frame analysis (ANALYSIS-NATIVE.md 3, frameprof.py) puts them
in the sprite writer, the VRAM edits and the loads. In the whole-run profile the sprite writer's units are about 60%
of busy time: Objects 18.8%, Emit 8.8%, OamHigh 8.1%, Finish 5.5%, WriteObjectSpritesFar 4.7%, Shown 2.7%,
NextPart 2.6%, and the Dyn* units. The ten game-logic routines are about 12%.

**So:** the native designs below are worth having for efficiency and are in Jeff's direction. They cannot reach the
bar on their own. The bar depends on the sprite writer and the VRAM edits.

## The routines

| # | Routine | Today, lines/frame | What its time is | Native design | Native, lines/frame (est.) | Layout change |
|---|---|---|---|---|---|---|
| 1 | Hit test: HitTestAllObjects + HitTestObject (+ its stub) | 9.4 (26,751 samples) | 72 calls a frame (59 return at once). For each of ~10 tested enemies, a scan of 16 player-side slots for ~1.1 active ones (165 slot looks: about 13 cycles each, about 2,150 cycles). Then 8-bit hi/lo position math | Once a frame, after ComputeHitboxPositions, build an ordered list of the active player-side boxes (slot, X, Y, half sizes). Rebuild it after any hit handler runs (handlers may change those slots). Enemies come from a list of objects with a hitbox, not all 72. 16-bit position and offset math | 3.5 (3.2 of the 6 saved need no layout change: the list alone gives 4.7) | **none needed for the main saving**; optional: X/Y as words, hitbox arrays in I-RAM (another ~1.2) |
| 2 | RunObjects | 5.6 (15,903) | 58 empty slots stepped through (about 17 cycles each, about 1,000). ~13.6 objects: scroll by band (8-bit lo/hi with sign extension, about 60 cycles), the screen and wrap checks, the slow-time mode | Skip empty slots with a tight I-RAM test (or keep a list of slots in use, kept by the spawns and ClearObject). Subtract the scroll with 16-bit words | 2.9 | X_LO/X_HI and Y_LO/Y_HI as words (each pair interleaved), KIND/STATE/LOOP_FLAGS/SCROLL_BAND in I-RAM |
| 3 | ObjectHit | 1.3 (3,793) | ~13 calls; mostly the first flag tests (HIT_STATUS, HIT_REACTION) on BW-RAM | The same in I-RAM; the early exit (nothing to do) in a few cycles | 0.7 | HIT_STATUS, HIT_REACTION, HIT_TAKEN in I-RAM |
| 4 | AdvanceScrollX | 1.1 (3,188) | ~9 calls; a 24-bit add over three separate arrays (frac, lo, hi) and the screen byte | One 16-bit add of frac:lo and an 8-bit add of hi with carry | 0.35 | ScrollXFrac/Lo/Hi interleaved per layer (frac, lo, hi) |
| 5 | StepObjectFrames | 1.07 (3,042) | ~14 calls; already native (24-bit list pointer) | ANIM_STEP/ANIM_TIMER in I-RAM | 0.9 | 2 arrays to I-RAM |
| 6 | RichterReadColumns (+ RichterColumnOffset, the terrain read) | 1.4 (3,986 + 455) before step 3 | 5 terrain reads a frame; the read was 290 cycles, now about 130 (step 3, native) | Done in step 3; could be cut further by computing the five cells in one pass (one row, five columns) | about 0.9 now; 0.5 with one pass | none |
| 7 | ComputeHitboxPositions | 0.46 (1,303) | 16 slots a frame for ~1.1 active | Only the active ones; this is where #1's list is made | 0.1 | none |
| 8 | ScrollSpeedsFromBands | 0.42 (share 0.148%) | per-band speed from two arrays | 16-bit | 0.2 | the band arrays as words |
| 9 | MultiplyBySineWord | 0.40 (0.143%) | a software multiply (shift and add) | **The SA-1's hardware multiply** (signed 16 x 16, 5 cycles) | 0.05 | none |
| 10 | PlayerAndCameraFrame | 0.38 (0.137%) | push velocities, add pushes, camera dispatch | 16-bit velocity adds | 0.25 | VX/VY lo/hi as words |

**Totals:**
- **Today:** about 21.4 lines a frame (4.2% of busy). That counts row 6 at its pre-step-3 1.4; it is about 0.9 since step 3 (row 6), which makes about 20.9 today.
- **The native designs:** about 9.6, a saving of about **11 lines a frame**.
- **Without any layout change:** about 7 of the 11: #1's list, #9's hardware multiply, #7, the 16-bit math in registers.

## The layout change, if Jeff wants it
- **Object positions and velocities as words:** OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, each an 88-word array (lo, hi
  interleaved) instead of two 88-byte arrays.
- **The hottest arrays in I-RAM**, in the 930 free bytes: KIND, STATE, LOOP_FLAGS, SCROLL_BAND, HITBOX_ON, HALF_W,
  HALF_H, HIT_STATUS, HIT_TAKEN, ANIM_TIMER (880 bytes).
- **The scroll layers' frac/lo/hi interleaved.**
- **Cost of doing it:**
  - Every routine that touches those arrays changes: the hand-ported ones, and the translated ones until they are
    ported.
  - So does the sprite writer, which reads the same arrays.
  - The checks compare game RAM through the mapping (position word = hi:lo).
  - The sprite session's I-RAM plans (VCgDirty and the rest) compete for the same 930 bytes.

## Recommendation
1. Build the layout-free parts first, in Jeff's direction (native 65816/SA-1, not a transcription):
   - #1's active-box list and enemy list,
   - #9 on the SA-1 multiply,
   - #7,
   - 16-bit math in registers.
   They are about 7 lines a frame and clear about 8-10 late frames.
2. Put the layout change to Jeff with the numbers above (about 4 more lines a frame), weighed against touching the
   sprite writer.
3. The bar itself needs the sprite writer's and the VRAM edits' frames. That is where the 450-line frames are.

## Correction before any field moves (2026-11-30): what the layout change costs and buys

Writing the field map showed two constraints this analysis had not counted. Jeff's approval rested on the numbers
above, so they are corrected here first.

**1. I-RAM is not in the data bank.** The SA-1 runs the game with the data bank $40 (BW-RAM), and I-RAM is not
visible in bank $40. An array moved to I-RAM can be reached three ways:
- *With long addressing* (`lda f:$00xxxx,x`): 5 cycles. That is exactly today's BW-RAM access (4 cycles, plus 1 wait
  cycle), so nothing is lost and nothing gained. This is how the translated code and most native code would reach it.
- *From a routine that switches the data bank to $00* for its loop: 4 cycles, the 1-cycle gain. Its BW-RAM fields
  then need long addressing (one more cycle each), and the switch costs about 10 cycles a call.
- *Through the direct page:* this clashes with the game's zero page (D = 0 throughout).

So the gain comes only inside native loops that switch the bank, and only for their I-RAM accesses. After the
hit-test list (0934f1a6), the hot loops make roughly 500-1,000 such accesses a frame: about 1-1.5 lines a frame, not
the ~4 lines in the table above (rows 1-3).

**2. Words need a doubled index.** The object arrays are indexed by the object number (0-$57) in X. A word array
(lo and hi interleaved) is indexed by twice that. The 65816 cannot load a word from two separate byte arrays. Every
routine that touches a position or velocity must therefore be rewritten for the doubled index before the layout can
switch:
- 226 of stage 0's routines touch OBJ_X/Y/VX/VY (and the fractions).
- 122 of those are still translated, and 60 run under several bank states.
- The native ones are in nine files, objsprites.s among them.

The translation cannot double an index on its own, so the word layout has to wait until those routines are native.
What it buys is the 16-bit arithmetic in rows 2, 4, 8 and 10: about 1.5 lines a frame.

**Revised:**
| Change | Gain, lines/frame | Precondition | Routines it touches |
|---|---|---|---|
| Ten hot arrays to I-RAM (long addressing elsewhere: neutral; the bank switched in the hot loops) | ~1-1.5 | native.py addresses the moved arrays long; the hot loops switch the data bank | 220 (89 translated: an address change only) |
| Positions and velocities as words | ~1.5 | every routine touching them native (122 left, 60 under several bank states) | 226 |
| Scroll layers interleaved (frac, lo, hi per layer) | ~0.75 (row 4) | the same, for the scroll arrays (fewer routines) | ~20 |

Together that is about 3-4 lines a frame, clearing about 3-6 late frames. The layout-free parts are about 7 lines,
and the hit-test list (4 of them) is built.

**Recommendation:**
- **Scroll interleave and I-RAM:** possible now. I-RAM is an address change for the translation, plus the bank
  switch in the native hot loops.
- **Positions and velocities as words:** do it as the last step of the ports, once the 122 remaining routines are
  native (they are owed anyway). It then switches in one commit with the sprite writer.
- **The ask:** Jeff confirms the approval still stands on these numbers before any field moves.

## The field map (proposed; nothing moved)
| Field(s) | Today (bank $40) | Native |
|---|---|---|
| OBJ_X_LO/HI, OBJ_X_FRAC | $2BC8 / $2B70, $2C20: three 88-byte arrays | OBJ_X: 88 words at $2B70 (lo, hi), index 2n; the fraction stays at $2C20 |
| OBJ_Y_LO/HI, OBJ_Y_FRAC | $2CD0 / $2C78, $2D28 | OBJ_Y: 88 words at $2C78; the fraction stays |
| OBJ_VX_LO/HI | $2DD8 / $2D80 | OBJ_VX: 88 words at $2D80 |
| OBJ_VY_LO/HI | $2E88 / $2E30 | OBJ_VY: 88 words at $2E30 |
| KIND, STATE, LOOP_FLAGS, SCROLL_BAND, HITBOX_ON, HITBOX_HALF_W, HITBOX_HALF_H, HIT_STATUS, HIT_TAKEN, ANIM_TIMER | 88 bytes each in $2000-$3FFF | I-RAM $0460-$07CF, 88 bytes each in that order |
| ScrollX/YFrac, Lo, Hi (8 layers each) | $3E00-$3E2F, six arrays of 8 | per layer: frac, lo, hi (24 bytes for X, 24 for Y) at $3E00 |

Each word sits where the field's high-byte array was today: the two arrays are adjacent, hi first, so the word array
fills both. The checks compare game RAM through this map (a position = hi:lo).

**objsprites.s** reads OBJ_X_LO/HI and OBJ_Y_LO/HI (moved to words), plus OBJ_FRAME, OBJ_SPRITE_SET,
OBJ_SPRITE_ATTR, OBJ_SPRITE_FLIP and OBJ_FACING_LEFT (not moved). None of the ten I-RAM arrays is among them, so its
switch-over is the positions alone.
