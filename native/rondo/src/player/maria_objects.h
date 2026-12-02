/*
 * maria_objects.h: the core of Maria's objects (slots 1 to 15 of g.objects, slot 0 is Maria herself): the frame's run of them,
 * her companions of slots 1 and 2, her attack's object (kind 1) and item 5 (kind 5), and the small steps every object of hers
 * shares (stops, frames, probes of the terrain around an object, the hit test's verdict).
 *
 * Files: maria_objects.c (the shared steps), maria_objects_slots.c (the companions and the animation wait), maria_objects_run.c
 * (the frame's run), maria_objects_probe.c (the terrain probes and the stage's point steps), maria_objects_attack.c (kinds 1 and 5).
 * The handlers of the other kinds are in maria_kinds.h, maria_d4.h and the files of the other Maria areas. None waits.
 */
#ifndef RONDO_MARIA_OBJECTS_H
#define RONDO_MARIA_OBJECTS_H

#include <stdbool.h>
#include <stdint.h>

/* ---- exported: the frame ---- */
/* @routine 01E1:724 MariaRunObjects: one frame of her objects: her companions in slots 1 and 2, then slots 3 to 15 by their kind. */
void maria_run_objects(void);
/* @routine 01E1:4BE MariaClearObjectsBut: slots 1 to 15 emptied but item 4's objects (kind 4, and kind $0C in state 2); time back
   to normal and the pad's forced presses off. */
void maria_clear_objects_but(void);
/* @routine 01E1:443 MariaStagePointFrame: one frame of the stage's point row in her death (step 2 of the state that runs it). */
void maria_stage_point_frame(void);

/* ---- exported: the steps her objects share (the kinds of the other areas call these) ---- */
/* @routine 01E1:30D MariaObjectStopX, 01E1:316 MariaObjectStopY, 01E1:314 MariaObjectStop: the object's speed along X, along Y, along both, cleared. */
void maria_object_stop_x(unsigned slot);
void maria_object_stop_y(unsigned slot);
void maria_object_stop(unsigned slot);
/* @routine 01E1:375 MariaObjectMarkOff: clears the mark (bit 4 of the object's sprite attribute). */
void maria_object_mark_off(unsigned slot);
/* @routine 01E1:52F MariaObjectAtPlayerPlace: puts the object exactly where she is. */
void maria_object_at_player_place(unsigned slot);
/* @routine 01E1:7CF MariaObjectStartAnimation: starts the object's animation, sprite set 1, and moves it to its next state. */
void maria_object_start_animation(unsigned slot, uint8_t animation);
/* @routine 01E4:584 MariaObjectAnimationWait: steps the object's animation. True when it has ended (or shows frame 0): the caller
   goes on. False while it runs: the caller returns at once (the original dropped its caller's return address). */
bool maria_object_animation_wait(unsigned slot);
/* @routine 01E1:706 MariaClaimKind3Slot: makes sure a companion of kind 3 is out: slot 1 when it is empty; nothing when slot 1
   holds kind 3; else slot 2 when it is empty. */
void maria_claim_kind3_slot(void);
/* @routine 01E3:26B MariaStartScriptSlot3: starts script `script` in script slot 3 as kind 5, unless slot 3 is in use. */
void maria_start_script_slot3(uint8_t script);
/* @routine 01E2:40B MariaObjectHitByChecked: whether the object takes the hit its hit test found (its hitbox goes off, its work_d
   counts one down: true); otherwise its work_p is cleared (false). Its hit-by slot is cleared either way. */
bool maria_object_hit_by_checked(unsigned slot);
/* @routine 01E2:616 MariaObjectAbovePlayer: puts the object's Y ten rows above hers, and three more unless her frame is $42. */
void maria_object_above_player(unsigned slot);
/* @routine 01E2:6D0 MariaObjectFrameFromPlayer: the object's frame from hers (less $45, plus $11), shown on odd counts of g.wave_counter. */
void maria_object_frame_from_player(unsigned slot);
/* @routine 01E2:7B5 MariaObjectVelocityFromWork: points the object along the angle in work_d at the speed work_f:work_e. */
void maria_object_velocity_from_work(unsigned slot);
/* @routine 01E3:33F MariaObjectFarOffScreen: true when the object is more than $30 pixels off the screen. */
bool maria_object_far_off_screen(unsigned slot);
/* @routine 01E3:35D MariaObjectFrame24Next: frame $24, g.crash_field_d2 cleared, the next state. */
void maria_object_frame24_next(unsigned slot);
/* @routine 01E3:38C MariaObjectFrameByPlayerFrame: the object's frame from the table by her frame less $53. */
void maria_object_frame_by_player_frame(unsigned slot);
/* @routine 01E3:3BE MariaObjectFrame25: frame $25. */
void maria_object_frame25(unsigned slot);

/* ---- exported: the terrain around an object (maria_objects_probe.c) ---- */
/* The probes read the stage's terrain at a point offset from the object. `depth` (may be NULL) gets how far into the tile the point
   lies (zTemp02 of the original); for a point past the bottom of the first screen (a carry out of the Y low byte, which a negative
   `down` also gives unless the Y low byte is smaller than its size) the read is nothing: the answer 0, and `depth` the low byte of
   the sum. */
/* @routine 01E2:451 MariaObjectProbe, 01E2:480 MariaObjectProbeAt: the whole answer of the tile at the object's place plus the signed offsets. */
uint8_t maria_object_probe_at(unsigned slot, int8_t across, int8_t down, uint8_t *depth);
/* @routine 01E2:476 MariaObjectProbeAtBit1: the answer's bit 1. */
uint8_t maria_object_probe_at_bit1(unsigned slot, int8_t across, int8_t down);
/* @routine 01E2:47B MariaObjectProbeAtSolid: the answer's bits 0 and 4. */
uint8_t maria_object_probe_at_solid(unsigned slot, int8_t across, int8_t down);
/* @routine 01E2:431 MariaObjectProbeBelow: straight below by `down` rows (0 to 255: not signed), the answer's bits 0 and 4, or 0 when
   the answer has bit 7 (a slope). */
uint8_t maria_object_probe_below(unsigned slot, int8_t down);
/* @routine 01E2:443 MariaObjectProbeBelowAny: straight below by `down` rows (0 to 255), the answer's bits 0, 4 and 5. */
uint8_t maria_object_probe_below_any(unsigned slot, int8_t down, uint8_t *depth);

/* ---- wanted from the other Maria areas (record names in snake_case; the prototypes are the ones their headers declare) ---- */
/* the stage overlay's vector at $8009 (ClearStageBitRowsFour and its copies): clears the stage's bit in four rows of the video
   memory words from `address`; `progress` goes in and what the stage leaves in it comes back. (The same as player_objects.h's.) */
uint8_t stage_clear_bit_rows(uint16_t address, uint8_t progress);
/* [E1/A] MariaSetVelocityXFromTable / MariaSetVelocityYFromTable: the object's X (Y) speed from entry `entry` of her table. */
void maria_set_velocity_x_from_table(unsigned slot, unsigned entry);
void maria_set_velocity_y_from_table(unsigned slot, unsigned entry);
/* [A] MariaStartHitScript: starts script `script` in the player's slot. */
void maria_start_hit_script(uint8_t script);
/* [D3] the handlers of kinds 11, 15, 16, 18, 19 and 22 (maria_objects_kind15.c, maria_objects_kind19.c; no header yet). */
void maria_kind11(unsigned slot);   /* @routine 01E4:1B3 MariaKind11 */
void maria_kind15(unsigned slot);   /* @routine 01E3:77D MariaKind15 */
void maria_kind16(unsigned slot);   /* @routine 01E3:5FD MariaKind16 */
void maria_kind18(unsigned slot);   /* @routine 01E4:225 MariaKind18 */
void maria_kind19(unsigned slot);   /* @routine 01E4:27D MariaKind19 */
void maria_kind22(unsigned slot);   /* @routine 01E3:71B MariaKind22 */

#endif
