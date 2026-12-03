# Departures from the record

Places where the record does something that is plainly a bug (a hang, a freeze, a crash, an endless loop, a read of garbage)
and the native port does not reproduce it. Each entry has its evidence. Where it is unclear whether the record's behaviour is a
bug or intended, the port keeps the record's behaviour and the question goes to Jeff.

Jeff, 2026-12-02: "Don't reproduce bugs."

## 1. Maria's held landing froze the game (applied)

- Routines: MariaHurtHeldLanding 01DF:5F7 (src/rondo/object/maria_hurt.c:835-851) and MariaHurtHeldLandingFeet 01DF:601
  (maria_hurt.c:861-875).
- Record: when Maria is hit with the hold (bit 5) and the knock lands her on a marked floor, the routine stores her Y speed's
  high byte (2) and then does `JSR $B5F7`, a call to its own address, where Richter's twin plays the landing's sound. Each
  round pushes another return address and never returns; the BRA after it is never reached. The original game stops there.
- Native: the store of the Y speed's high byte (2), then the frame ends (`hurt_held_landing`, player/maria_hurt.c).
- Status: applied.

## Stage 5, the walker's hit box read past its table on its first frame (applied)

- Routine: SetHitboxFromFrameRowsIndirect 093D:2D7 (src/rondo/object/enemies_stage05_temp.c:268-300), run by the stage 5 walker (kind
  $2C) every frame before its state (src/rondo/object/stage05_objects_b.c:701).
- Record: the hit box comes from a table of 25 entries, one for each of the walker's animation frames from the first. The routine
  takes the frame less the first with no range check, so a frame outside the 25 reads whatever bytes lie after the table. The
  walker's lists and the frames its routines set (the walk, the slash, the landing and the hop) all lie inside the 25. The one
  outside is the walker's first frame of life: it runs this routine with animation frame 0, before its start routine loads its
  record, and the record load then replaces the hit box, so the garbage never shows. Which frame the record gives the walker could
  not be read: its stage's overlay is not among the data files, so a frame outside the table after the start is not ruled out.
- Native: a frame outside the 25 leaves the hit box as it is (`stage5_set_hitbox_from_frame_rows_indirect`, object/stage5_shared.c).
- Status: applied.

## Stage 5, the marked object's hit box offset read before its table on its first frame (applied)

- Routine: SetHitboxDxFromFrame 093C:10A (src/rondo/object/enemies_stage05_temp.c:72-110), run by the group leader and followers
  (kind $26) every frame (src/rondo/object/stage05_objects_b.c:71).
- Record: the offset table has an entry for animation frames 1 to 6. Frames from 7 up clear the offset, but frame 0 passes the
  test and reads the byte before the table. Frame 0 is the object's first frame of life, before its record is loaded; the record
  load then resets the offset and the box, so the byte never shows.
- Native: frame 0 clears the box and the offset like the frames from 7 up (`stage5_set_hitbox_dx_from_frame`, object/stage5_shared.c).
- Status: applied.

## Stage 5, a group leader with no followers started 256 objects (applied)

- Routine: StartGroupThenThrow 093C:12E (src/rondo/object/enemies_stage05_temp.c, the routine's tag), run by the group leader (kind
  $26) when it starts.
- Record: the leader's start argument says how many followers to start. The record counts the followers down and only then tests
  for the end, so a count of zero wraps round and starts 256 objects, far past the object slots and over whatever lies beyond
  them. Whether any group in the stage's data has a count of zero could not be settled without the stage's data files; a group of
  zero would corrupt memory in the original.
- Native: a count of zero starts no follower (`stage5_start_group_then_throw`, object/stage5_shared.c).
- Status: applied.

## Stage 7, a column leader with no followers would start 256 objects (applied)

- Routine: LoadAndStartFollowers0BFD 0BFD:05F (src/rondo/object/stage07_more_c.c:713), run by the column of throwers (kind $3C)
  when it starts.
- Record: a start argument below $80 is the number of followers; the loop starts one, then counts the argument down and tests for
  0, so an argument of 0 wraps round and starts 256 objects over the slots after it.
- Native: a leader with an argument of 0 starts none (`start_column`, object/stage7_column.c).
- Status: applied.
