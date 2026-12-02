# The object cases: written, not run (stage 6, n-object)

`cases/object/` is the object group of the unit harness (README, "The object units"): `unit_object.c` and `unit_object_native.c`
(units), `object.cases` (cases), `object_stubs.c` (native side: the stage's banks from the machine's memory, and no-op sound and list
channel starts), `sources.txt` (the native sources: `object/object.c`, `object/stage1_kinds.c`).

Units: the 12 small routines of the core (ClearObject, ClearObjectExceptPlace, ApplyVelocity X/Y/both, NegateVelocity X/Y,
CopyObjectPlace, StartObjectAtPlace, FindFreeSlotFrom30/20/50) and 12 of stage 1's kinds (21, 22, 23, 24, 26, 28, 2A, 2C, 2E, 2F, 30, 31).

Not in the harness, and why:
- the sequence object ($20), the boss ($27) with its death states, kind $25, the fireball ($29), the debris ($9B on): they call the sound
  driver, the script slots or the list channels, which the record reaches outside the stage's sectors for (a "reach", not a result);
- ObjectHit, the hit test, the stream and the terrain probes: they need the stage loaded and a map in video memory, and play sounds and
  add to the score through other areas' routines.
These are checked by the state comparison against a recording once stage 1 plays.

Written from the reading of the harness's README on branch claude/n-harness-d58148 (e0d75435); not built. The first build may find a
signature or a sector the harness refuses (024E crosses a page: the harness's own list says so); that is for n-verify to report.
