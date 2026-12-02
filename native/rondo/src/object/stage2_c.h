/*
 * stage2_c.h: stage 2's objects of slice C: the broken pieces and pictures, the bubbles, the segmented creature with its
 * shots, and the flying head (the record's src/rondo/object/stage02_objects_e.c, _f.c and _g.c).
 * Each kind's function is the stage's dispatch by kind (object/stage2.c, which names them) and does the object's frame.
 *
 * The kinds' own bytes are the Object's work_* fields, named here by what these kinds keep in them (the record's
 * aliases): work_d the piece's hit count or a bubble's life, work_e the piece's place or the head's angle, work_f and
 * work_g a swing's speed word (low, high), work_h and work_i the head's two swing sizes, work_m a step.
 */
#ifndef RONDO_OBJECT_STAGE2_C_H
#define RONDO_OBJECT_STAGE2_C_H

#include <stdbool.h>
#include <stdint.h>

/* ---- the kinds, by the stage 2 dispatch's kind number ---- */
void stage2_kind_2c(unsigned slot);     /* @routine 051E:07C LoadPictureFrame0C_051B */
void stage2_kind_2e(unsigned slot);     /* @routine 051E:101 EmitBubbles051B */
void stage2_kind_2f(unsigned slot);     /* @routine 051E:17E BubbleRiseAndSway051B */
void stage2_kind_35(unsigned slot);     /* @routine 051E:754 SetUpSegmentChain051B (slots $10 to $17, one chain) */
void stage2_kind_3a(unsigned slot);     /* @routine 051F:2DE BouncingShot051B */
void stage2_kind_3b(unsigned slot);     /* @routine 051F:38E WobblingShot051B */
void stage2_kind_42(unsigned slot);     /* @routine 051E:30C PieceObjectInit051B */
void stage2_kind_49(unsigned slot);     /* @routine 051F:4EA ChainHeadByState051B (the flying head, with the body in the next slot) */
void stage2_kind_4a(unsigned slot);     /* @routine 0520:01B ClearWhenSlotBelowGone051B */
void stage2_kind_4b(unsigned slot);     /* @routine 0520:02C RisingBubblePicture051B */
void stage2_kind_4d(unsigned slot);     /* @routine 051E:02A LoadPieceBySlot051B */

/* ---- shared between the files of the slice (stage2_c_util.c) ---- */
/* @routine 051E:6C1 NegateSpeedIfFacingLeft051B: facing left, the X speed negated. */
void stage2_negate_speed_if_facing_left(unsigned slot);
/* @routine 051E:6DF CopyFacingToY051B: `to` takes the object's facing. */
void stage2_copy_facing(unsigned slot, unsigned to);
/* @routine 051E:6E6 PlaceAheadInY051B: `to` takes the object's X plus `distance`, taken the other way when it faces left;
   the sum's high byte (which the callers test). */
uint8_t stage2_place_ahead(unsigned slot, unsigned to, uint16_t distance);
/* @routine 051E:739 FacePlayerByPlace051B: faces left when the object is right of the player. */
void stage2_face_player_by_place(unsigned slot);
/* @routine 051E:711 StartEightState2WhenHit051B: slots $10 to $17 on to state 2 when slot's hit. */
void stage2_start_eight_state2_when_hit(unsigned slot);
/* @routine 051F:342 ClearOffFirstScreen051B */
void stage2_clear_off_first_screen(unsigned slot);

/* ---- wanted: owned by others, declared once for the files of the slice ---- */
/* wanted (stage 2 slice B, the record's stage02_objects_d.c): the piece that falls and is cleared below. */
void stage2_fall_and_clear_below(unsigned slot);        /* @routine 051E:009 FallAndClearBelow051B */
/* wanted (stage 2 slice B, the record's enemies_l6_stage04.c, the overlay's copy at 051E): a random wait of 1 to 16. */
void stage2_random_timer10(unsigned slot);              /* @routine 051E:109 RandomTimer10 */
/* wanted (stage 2 slice B, the same file): an object starts on a point from the stage's tables. */
void stage2_spawn_point_from_tables(unsigned slot);     /* @routine 051E:115 SpawnPointFromTables */
/* wanted (video, the tile script drawer): the tile script `script` of group `group` drawn. */
void draw_tile_script(uint8_t script, uint8_t group);   /* @routine DrawTileScript */
/* wanted (n-object, object/debris_burst): the burst of debris at the object in `slot` (the record's StartDebrisBurst,
   025A:10B); the player's copy has the same declaration. */
void start_debris_burst(unsigned slot, unsigned timer);

#endif
