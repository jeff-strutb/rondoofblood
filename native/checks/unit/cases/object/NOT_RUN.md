# The object core's cases: written, not run (stage 6, n-object)

`cases/object/unit_object.c`, `unit_object_native.c` and `object.cases` pair the object core's small routines
(`native/rondo/src/object/object.c`) with the record's `lifecycle.c`, `motion.c` and `spawn.c`. They are not wired into
`harness.h`, `run.c` or `build.py` (the harness's, as the system and video units were): `object_units` and
`object_unit_count` next to `system_units`, `HAVE_OBJECT`, and `native/rondo/src/object/object.c` with
`data/object_tables.c` in the native list (object.c includes `data/object_tables.h`; the units never call
`object_load_record`, but the file needs `object_record` to link: `data/object_tables.c` binds banks only at run time).

Units: ClearObject, ClearObjectExceptPlace, ApplyVelocityX, ApplyVelocityY, ApplyVelocity, NegateVelocityX,
NegateVelocityY, CopyObjectPlace, StartObjectAtPlace, FindFreeSlotFrom30, FindFreeSlotFrom20, FindFreeSlotFrom50: 12 units.

Not in the harness (reaches outside, or needs a stage loaded): `LoadObjectRecord` (reads the stage overlay's table: bank
loaded by a scene), `ObjectHit` and the hit test (their tables are in the object overlay's bank and they play sounds and
add to the score through other areas' routines), `RunObjects` (the stage's dispatch). Those are checked by the state
comparison against the recording once stage 1 plays.
