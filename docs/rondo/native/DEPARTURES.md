# Departures from the record

Places where the native port deliberately does not do what the record does. There are two kinds, and each entry names its own:

- **Bug not reproduced.** The record does something that is plainly a bug (a hang, a freeze, a crash, an endless loop, a read of
  garbage) and the native port does not reproduce it. Each entry has its evidence. Where it is unclear whether the record's
  behaviour is a bug or intended, the port keeps the record's behaviour and the question goes to Jeff.
  Jeff, 2026-12-02: "Don't reproduce bugs."
- **Change by Jeff's choice.** The record's behaviour is intended, and Jeff has chosen, typed, that the native game does
  otherwise. Each entry quotes his words, says what the record does with its evidence, and where the port does it now.
  Jeff, 2026-12-03: "Pause it."

## 1. Maria's held landing froze the game (applied)

- Kind: bug not reproduced.
- Routines: MariaHurtHeldLanding 01DF:5F7 (src/rondo/object/maria_hurt.c:835-851) and MariaHurtHeldLandingFeet 01DF:601
  (maria_hurt.c:861-875).
- Record: when Maria is hit with the hold (bit 5) and the knock lands her on a marked floor, the routine stores her Y speed's
  high byte (2) and then does `JSR $B5F7`, a call to its own address, where Richter's twin plays the landing's sound. Each
  round pushes another return address and never returns; the BRA after it is never reached. The original game stops there.
- Native: the store of the Y speed's high byte (2), then the frame ends (`hurt_held_landing`, player/maria_hurt.c).
- Status: applied.

## Stage 5, the walker's hit box read past its table on its first frame (applied)

- Kind: bug not reproduced.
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

- Kind: bug not reproduced.
- Routine: SetHitboxDxFromFrame 093C:10A (src/rondo/object/enemies_stage05_temp.c:72-110), run by the group leader and followers
  (kind $26) every frame (src/rondo/object/stage05_objects_b.c:71).
- Record: the offset table has an entry for animation frames 1 to 6. Frames from 7 up clear the offset, but frame 0 passes the
  test and reads the byte before the table. Frame 0 is the object's first frame of life, before its record is loaded; the record
  load then resets the offset and the box, so the byte never shows.
- Native: frame 0 clears the box and the offset like the frames from 7 up (`stage5_set_hitbox_dx_from_frame`, object/stage5_shared.c).
- Status: applied.

## Stage 5, a group leader with no followers started 256 objects (applied)

- Kind: bug not reproduced.
- Routine: StartGroupThenThrow 093C:12E (src/rondo/object/enemies_stage05_temp.c, the routine's tag), run by the group leader (kind
  $26) when it starts.
- Record: the leader's start argument says how many followers to start. The record counts the followers down and only then tests
  for the end, so a count of zero wraps round and starts 256 objects, far past the object slots and over whatever lies beyond
  them. Whether any group in the stage's data has a count of zero could not be settled without the stage's data files; a group of
  zero would corrupt memory in the original.
- Native: a count of zero starts no follower (`stage5_start_group_then_throw`, object/stage5_shared.c).
- Status: applied.

## Stage 7, a column leader with no followers would start 256 objects (applied)

- Kind: bug not reproduced.
- Routine: LoadAndStartFollowers0BFD 0BFD:05F (src/rondo/object/stage07_more_c.c:713), run by the column of throwers (kind $3C)
  when it starts.
- Record: a start argument below $80 is the number of followers; the loop starts one, then counts the argument down and tests for
  0, so an argument of 0 wraps round and starts 256 objects over the slots after it.
- Native: a leader with an argument of 0 starts none (`start_column`, object/stage7_column.c).
- Status: applied.

## 6. The game's pause pauses the CD music (applied)

- Kind: change by Jeff's choice. Jeff, 2026-12-03, typed: "Pause it".
- Record: RUN pauses the stage without touching the CD audio, so the track plays on through the pause screen.
  - StagePauseToggle 024D:1A2 (asm/rondo/system/stage_flow.s:193) and StagePauseSet 024E:6D4 (stage_flow.s:621) only set
    zPaused ($3B); StagePausedStep 024E:6EA (stage_play.s:315) runs StepStageSequence 024E:6ED (stage_sequence.s), which clears
    zPaused's bits 1 and 0 on going on and starts only script slots, list channels and blends.
  - SoundCheckPause 0053:4D4 (asm/rondo/audio/sound_driver.s:2736), run each frame by SoundDriverTick 0053:521: on pausing,
    SoundSilenceAll (the six PSG channels and the PSG's main volume off), ad_stop and effect $53; on going on, effect channels 6
    and 7 let go, PSG channels 4 and 5 given their waves back, the main volume full. SoundSilenceAll writes the PSG only, ad_stop
    the ADPCM only.
  - No cd_pause ($E018), cd_fade ($E02D) or cd_play ($E012) on the pause's path anywhere in asm/rondo (system, object, menu and
    audio, the census files included). cd_pause's callers are EnterStageState (stage_state_start.s:21), StagePauseCdThenStock
    after a death (stage_steps.s:85), the disc loads (disc_load.s:122, 167, 233), the file menu's music select
    (file_menu.s:2155, 2157) and the stage census copies (stage_b_census.s:1428, 1519; stage_c_census.s:1971, 2005).
- Native: the PSG and ADPCM follow the record (`check_pause`, native/rondo/src/audio/driver.c:257). In addition the CD track is
  held where it is while g.paused bit 0 is set and plays on from there when it clears (`track_follow_pause`,
  native/rondo/src/audio/audio.c:180, called from `audio_update`, audio.c:93, once per update). A track the game held itself
  with cd_pause (`music_pause`, audio.c:262) is not let go by the pause's end; a track played while the game is paused is held
  at once (`music_track`, audio.c:236-238), and lets go when the pause ends.
- Status: applied.

## The bonus stage's end: stale slots through the ending copy's tables (applied)

- Kind: change by Jeff's choice. Jeff, 2026-12-05, on option 1 (clear the slots and channels when the bonus stage ends, before
  the $5C/$5D loads): "Yes, option 1".
- Routines: ModeStageDone 0045:229 (system/stage_modes.c stage_done), FrameInterrupt 0043:177 (src/rondo/system/interrupt.c:208-213:
  MPR4 mapped to bank 4, then OverlayEntry1 $8003 and OverlayEntry0 $8000 called), Scene5CBegin 25D3:00B (src/rondo/menu/scene_5c.c:
  ResetGameState first).
- Record: nothing on the bonus stage's end clears the script slots or the list channels. Once scene $5D's read has put its copy of
  the effect and list code (sector $25D7) in bank 4, the next frame's two calls run every slot and channel the stage left through
  that copy's tables, before Scene5CBegin's ResetGameState wipes them. That copy's low tables hold 2 palette lists and its $89C3
  holds no list words (zeros and picture bytes), so a leftover reads memory that is no table: the boss's script $82, for example,
  a list at $0000. Which slots are live is decided by play (kind 1 lists that repeat for ever, kind 2 channels started on the
  stage's last frame: an item, a boss cue, the player's animation sound).
- Native: the twelve script slots and the list channels are cleared when the bonus stage ends, before the loads (`stage_done`,
  native/rondo/src/system/stage_modes.c), as ResetGameState then did, one frame earlier. The stage's clear ($58/$5A) needs nothing:
  stage $10's tally runs ResetGameState before those loads (stage_tally.c tally_board).
- Status: applied.

## The terrain ring (applied)

- Kind: change by Jeff's choice. Jeff, 2026-12-09: "we need true terrain in the port so we can eventually add support for
  enhancements like widescreen and such. The port should not be replicating the original's arbitrary 64x64 restriction there."
- Routine: TerrainTileRead 050F:67F (src/rondo/object/terrain.c) and its copies with the same bytes in the other overlays
  (024F:67F, 05C0:191 and the rest), which every terrain probe of the player and the objects goes through.
- Record: the read adds the point to the scroll and reads the tile there from the picture's map in video memory, a ring of 64 by
  64 cells (512 by 512 pixels) that the camera draws the stage into as it moves. A point whose cell the camera has not drawn into
  the ring (far above or below the screen, or past its sides) reads whatever cell the ring holds at that place: a cell of the
  stage 512 pixels away along X, Y or both, or a cell left from an earlier room.
- Native: the read is of the stage's own cells at the point's place in the world (object/terrain_grid.h): the stage has terrain
  everywhere it has screens, and nothing (the empty screen's kind) where it has none, whatever the camera has drawn.
- Checked: `rondoplay trace --terrain` (runs.py traces) records every terrain read the original's logic made: the point, the ring
  place it read, the attribute it found. The port's test mode reads them (`RONDO_TRACE_TERRAIN`, system/dev_terrain.h) and compares
  each of its own reads. A read that differs is a **wrap** only when it is proven one: the original read the ring place of the
  port's own cell, and found there the attribute the port's terrain holds at a cell 512 pixels away. In the test mode only, a wrap
  gives the original's attribute to the game, so that the run is compared past it; the game itself never does. Any other
  difference is logged as unproven and the port's value is kept.
- Seen in the recorded runs (2026-12-09, both runs the same as the original end to end with them given): richter 170 wrap
  reads in 19 logic frames, from 55,760 (stage $06: an item drifting up 34 pixels above the screen met the ring's copy of a wall
  512 pixels below and was pushed 6 pixels aside); maria 64 in 30 logic frames, from 28,911. No read differs that is not a wrap
  (0 unproven in either run). Without the test mode's aid, a run differs from the original from its first wrap on, by what that
  read did: in the game the item drifts on up, where the original's was pushed by a wall that is not there.
- Status: applied.

## Stage 1 is one joined map, shown wide (in progress)

- Kind: change by Jeff's choice. Jeff, 2026-12: "go stage by stage, and integrate all of its screens as one complete cohesive
  map", "fillilng in 'empty' screen space in a way that organically fits the art and style of the original screens to properly
  support true widescreen. Start with Stage 1", and "when Ricther is standing in an identical place, the original's view and this
  view match 1:1".
- Record: the stage is three stage bytes ($02 the field, town and street; $82 the courtyard; $83 the shaft and bridge), each of
  rooms loaded one at a time behind a fade, 256 dots wide.
- Native: the rooms stand in one world (`world/rooms.c`) and each keeps its own state as he leaves and comes back
  (`world/place.c`), so an enemy beaten stays beaten, a broken wall stays broken and nothing starts again at an old room edge.
- **Every room in the picture is played.** Its enemies move, hit and are hit, and its walls and floors hold, wherever he stands; no
  old room edge is a line in the play. The player is never walked, stopped or frozen between two rooms, and there is no fade: he goes
  over in the middle of a step, a jump or a blow, and the view follows him as it does everywhere else.
- The view differs from the original's in two places. In the last half screen before an old open room end the original's view stops,
  and this one goes on following him. On the two stairs down from the upper street it stands still: the original's follows him the way
  the stair goes, and its fade hides that the room below has the view back where it was.
- **He jumps his full height under another room, and the view goes with him.** The original stops him at the top of its screen, as on the
  landings under the upper street. Where the map goes on over the screen he goes on, no nearer than 40 dots to the picture's top: the view
  rises with him dot for dot and comes down with him (`view_goes_on`, `world_goes_on_above` in `world/world.c`), and where he stands it is
  the original's again. He hits and is hit there as anywhere.
- In the lower hall the original's view stays shut until the wall is broken away whole, and he stops at the screen's edge if he climbs
  into the hole when only its upper block is gone. Here he goes on through, and the view with him.
- **The picture is as wide as the window is**, from 4 to 3 (the original's 256 dots) out to 32 to 9 (684, 214 more on each side;
  `video/view.h`). The middle 256 are the original's picture for the place he stands in, dot for dot.
- **An enemy is one enemy for the whole stage** (`object/residents.c`). It stands in its place, drawn, from the start, and does nothing
  until he is as near as the original would have had him to bring it in (its place within 64 dots of the original's 256), or hits it:
  the same at every width of the window. One he leaves behind rests where it was once it is out of the picture, and is neither cleared
  nor put back fresh; one he has beaten stays beaten. The original placed them at its screen's edge and cleared them behind him.
- The field's skeletons are eight, each in a place of its own (`Dweller`, `world/rooms.c`), at the distances the original's came in by.
  The original makes a new one ahead of him for as long as he walks right.
- What flies in (the medusa heads) comes from the picture's edge, and any other object is placed and lives by it.
- Nothing stands on what the original's memory holds under a room: an enemy that falls into the water is gone, as he would be. In the
  original's the next floor's ceiling is there, out of sight, and a skeleton walked on it.
- What the picture shows past a room's own level goes on from that level's own tiles (`Fill`, `Piece` and `Blend`, `world/rooms.h`),
  with pictures drawn for it in the rooms' own colours (`Drawing`, `world/stage1_art.c`): fires in the shapes of the courtyard's
  torches, the whole horse at the field's start, from stage 0's (`world/horse.c`), the courtyard's gates, a tower and a gate at
  the bridge's right end, and smoke and flames that move (`world/smoke.c`).
- The original left ground out between two of its rooms: 96 dots between the field and the town, where the town's first house
  burns: it stands higher than the ones after it, its end and its top broken away, with the flames on its walls and the smoke between the
  two skies, so that the field's ridge, which passes at half the ground's pace, goes behind it and nothing burns in the grass; and 128
  between the street and the courtyard. There the gate stands in the middle, as much of the one as of the other: the courtyard's wall
  goes on past it and lies broken in the street, lit by the fire, the cobbles run out between the paving stones, and
  its tower parts the two skies (`join_*` in `world/stage1_art.c`). The view changes height only inside the join. He
  walks across both himself, but not back into the street: a portcullis comes down behind him, and is down if he starts again there.
- The floors of two rooms that meet are one floor in the world: the field stands 8 dots higher than the town's rooms do, and the
  courtyard 24, by which the view glides on the way.
- The gates open as he touches them and stay open; only the one onto the bridge shuts behind him.
- **The wyvern is fought between two portcullises.** They stand on either side of the screen the original shuts him in, 256 dots wide.
  The first is open until he is through it and comes down behind him; the other never opens, and neither does the gate at the bridge's
  far end: the stage ends there. They stand clear of that screen, so at the original's width it looks as it did.
- **The yard's three gates are towers of its own wall**, put together dot for dot from the original's gatehouse and the wall beside it: the
  brick posts and courses, the rubble, the moulding, the battlements, and the iron of the wall's windows. They are built as the way out of
  the town's house is: the tower ends over his head, the way under it is open, and he goes through from side to side. The portcullis hangs
  raised in it and drops once he is past.
- **A boss waits for him.** Seen from the room before, neither moves. The wyvern's flight past the castle begins once he is in the
  courtyard, and its attack, like the serpent's rise, once the gate has shut behind him (`world_fight_waits`).
- **The music is the room's he is in** (`world/world_music.c`): it fades out as he leaves and the other's fades in, and a piece he comes
  back to goes on from where it was. The courtyard's own fades into the boss's as the original's does.
- What stands on a far layer is placed by that layer's own pace across the whole width, so the courtyard's castle, trees and pillars
  keep together. A wide picture sees such a piece long before the level comes to its place: it is there from then on, and does not
  appear in the open. The burning city behind the field goes on past both the ends the original drew of it.
- A flash of an item crash covers every room in the picture.
- The red sky's colours glow from one to the next (`video/glow.c`). The original changes them at once, several times a second, which
  over so much sky is a hard flicker.
- The field's end scene (stage 2's kind $48, which kills the enemies, fades and walks him out) is idle: he walks into the town
  himself.
- The shaft and bridge stand in the world where the street above them is, and only the town's lower hall is seen with either
  (`PART_ABOVE`, `PART_BELOW`), so the two are never in one picture.
- Every other stage is as the original's, 256 dots in the middle of the window. A traced run has the original's rooms.
- Status: in progress; Stage 1 only.
