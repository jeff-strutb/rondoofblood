# Known issues (the SNES port)

The one place for issues known and accepted for now, or open until later work: what happens, the numbers, what has
been tried, how it is measured, what might close it. Revisit each before calling a stage complete.

## 1. A sprite table shown a frame late at the heaviest frame changes (accepted: Jeff, 2026-11-30)

Jeff: "Accept the rare delay but document it in a doc called known issues md so we can revisit later."

**What happens.** A sprite table and its cell uploads go to the picture together in one vertical blank, or not at all
(the atomic show, ANALYSIS-STAGE0.md 3.15-3.16). At the heaviest frame changes of stage 0's Death fight (Death's own
frame changes, sometimes with the skulls' $2D/$2F/$30 changing in the same game frame) a table's uploads do not fit
the vertical blank. The table is then shown one vertical blank later, whole. The picture before it stays on screen,
its cells untouched, for one extra frame: nothing is torn or wrong, the motion holds one frame. In the rare case where
a table cannot fit a second vertical blank either, its list is split across two (the valve), also counted.

**How often.** No input: never. Random input (the stress runs, 10,000 frames each, step A's runs): 1-4 vertical
blanks a run, all in the Death fight. The scripted skull kills: 1-4 a run.

**The numbers** (ANALYSIS-STAGE0.md 3.15-3.19, on the cart's measured costs):
- the largest tables need **74-88 halves** (64 bytes each) in one vertical blank, about 34 lines of DMA, against
  about 32 lines of room after the vertical blank's fixed work;
- the shortfall is **1,695-9,037 clocks** in those vertical blanks (with blank-tile skipping; 1,695-10,885 without);
- of the largest seen (78 halves): 40 are pieces across the band line (each cell sent to both band tables) and 16
  are Richter's cells re-sent as his frame changes in the same game frame as Death's.

**The counters** (BW-RAM $42:1480 on, scpu.s SprShow):
- **+32**: vertical blanks where the newest table could not be shown (it waits a vertical blank). This is the delay.
- **+38**: tables whose list was split across two vertical blanks (the valve). Target 0.
- **+34**: lists that ran past line 262 with the display on. Target 0, and checked every vertical blank.
- **+4**: dynamic pieces with no place. Target 0.

**What was tried, and why each fell short** (ANALYSIS-STAGE0.md):

| section | what | why it fell short |
|---|---|---|
| 3.9 | chained DMA, the SA-1 building each table's list | needed, kept; alone, 62-66 halves at Death's frame 21 against room for 61 |
| 3.10-3.11 | the allocator: quads aligned, row runs, the old frame's places reused, Richter dynamic | kept; fixed the skull kill's unplaced pieces; the peaks remain |
| 3.12 | three halves a DMA start | channels 5-7 were HDMA's then; with channel 6 freed later, still 1 over a seed (3.15) |
| 3.14-3.15 | preloading Death's next frame from his animation list | the next frame is predicted exactly (4,181 of 4,181), but its band one table ahead is not: worse in every run |
| 3.15 | keeping units resident until their places are wanted | the pool fills, row runs break: worse |
| 3.16-3.17 | the tight form: the SA-1 prepares every DMA value and cost, the S-CPU stores and starts | kept: ~200 clocks a run, 3,051 a vertical blank; not enough alone |
| 3.15, 3.17 | the band line per table within the gallop's range | the gallop pins it within 4-16 lines of 120; 1-4 over a run |
| 3.17-3.18 | the band line free (anywhere 40-200) | clears with T2 at 62 of 64 places, but OBSEL reaches only two gallop tables from both bases; with two, the gallop's own loads (187 cells a loop period, bursts of 33 due at once) go late |
| 3.19 | blank-tile skipping | only 6-10% of the worst tables' tiles are blank: at most ~3,400 clocks saved; 8 x 8 objects exceed OAM (138 or 537 entries) or the line (38 objects) |
| (Jeff, coordinator) | a shorter picture | stage 0 draws to within 2 rows of the top and bottom: blanked lines would change the picture |

**What might close it later:**
- the sprite writer's speed work: none of it adds vertical-blank room, but a faster SA-1 changes which game frames
  coincide;
- fewer cells across the band line: a gallop plan built for a moving line with its line-near cells in both second
  tables, if a layout of the four second tables can be found within OBSEL's base + 1..4 rule;
- Richter's frame-change re-uploads timed apart from Death's (they need not land in the same table);
- a per-frame cap that lets the SA-1 spread a frame's new cells over two tables while the old frame is still valid
  (a design change: it would show part of a frame change a frame later, as the original's own sprite
  multiplexing sometimes does).

## 2. The decompilation's branch-target labels in five routines

In SwingAndPick, SoundReadCommand, RichterReadPad, and OrbitStepBack / OrbitStepForward, branch targets carry labels
from another overlay mapped at the same address. The code is right; the names are wrong, which misleads anyone
reading or porting them. Fix in the decompilation's labelling (the overlay a label belongs to), then re-check the
hand-ports that name them.

## 3. PC Engine BAT pieces left for the continue screen and the menu

The front end still uses PC Engine-shaped BAT handling: NativeMapWrite, BatWords, NativeBatEntry, MapFold and
NativeMapRebuild. Stage 0's own map is native; these remain only for the continue screen and the menu, to be replaced
when those are ported (CLAUDE.md: nothing imitating the PC Engine stays).

## 4. The continue screen is not ported

After a game over the continue screen traps (ClearVramRows is not written). Its demand is in ANALYSIS-STAGE0.md 1.6;
the port follows its design L2 (letter images built at build time), after the RAM rule on StageMaskBuffer is checked.

## 5. The stage's end restarts stage 0

Clearing stage 0 restarts stage 0, a marked stand-in until the next stage exists.
