/*
 * stage6_a_tables.h: the tables of zStage 6's first part of the objects' overlay (the record's stage06_calls_c.c: the routines of
 * sectors 0A9A to 0AA0 that the kinds' tables and states call, runs $AF00 to $DDFF), read from the objects' overlay
 * (data_internal.h overlay_bytes). Each lies at the address the original's code read it at; a reader says which routine reads it.
 * A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE6_A_TABLES_H
#define RONDO_STAGE6_A_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* The frame lists a routine steps that no table picks, by the routine. */
typedef enum Stage6AList {
    STAGE6_A_LIST_FIXED,                /* PlayFixedList0A9B */
    STAGE6_A_LIST_STEER,                /* SteerAroundSlotPoint0A9C */
    STAGE6_A_LIST_SPAWN_SOUND,          /* PlayListSoundThenSpawn0A9C */
    STAGE6_A_LIST_BREAK,                /* BreakIntoArgKind0A9C */
    STAGE6_A_LIST_BOB,                  /* BobAlongCosine0A9D */
    STAGE6_A_LIST_FACE_UNTIL_NEAR,      /* PlayFaceUntilNear0A9D */
    STAGE6_A_LIST_LEAP_FLY,             /* FlyListWithGravity0A9E */
    STAGE6_A_LIST_BOXED,                /* PlayBoxedListThenClear0A9F */
    STAGE6_A_LIST_FACE_WALK,            /* PlayFaceThenWalk0A9F */
    STAGE6_A_LIST_UNTIL_LANDED,         /* PlayListUntilLanded0A9F */
    STAGE6_A_LIST_WALK_RIGHT,           /* WalkRightCounted0A9F */
    STAGE6_A_LIST_RISE_FIRST,           /* PlayListThenRise0A9F_4B2 */
    STAGE6_A_LIST_FLY_SPAWN,            /* FlyListThenSpawnKind35_0A9F */
    STAGE6_A_LIST_MOVE_Y,               /* PlayListMoveYClear0A9F */
    STAGE6_A_LIST_RISE_SECOND,          /* PlayListThenRise0A9F_652 */
    STAGE6_A_LIST_BOUNCE,               /* BounceByListStep0A9F */
    STAGE6_A_LIST_THROW_FRAME,          /* ThrowKind38AtFrameC3_0A9F */
    STAGE6_A_LIST_WAIT_FALL,            /* WaitFallLand0AA0 */
    STAGE6_A_LIST_NEXT_ROUND,           /* PlayListThenNextRound0AA0 */
    STAGE6_A_LIST_QUARTER,              /* QuarterWorkEThenState5_0AA0 */
    STAGE6_A_LIST_LAND_WIPE,            /* LandThenWipe0AA0 */
    STAGE6_A_LIST_HOP_FLY,              /* FlyListWithGravity0AA0 */
    STAGE6_A_LIST_ARM,                  /* PlayListThenArm0AA0 */
    STAGE6_A_LIST_TURN_CHASE            /* TurnTowardPlayerSpeedUp0AA0 */
} Stage6AList;
const uint8_t *stage6_a_list(Stage6AList list);

/* The frame lists a table of the overlay picks, by what picks. */
const uint8_t *stage6_side_list(unsigned side);                 /* $B489 (PlayListByWorkE0A9B): by the side the player pushed from */
const uint8_t *stage6_face_list(unsigned list);                 /* $C983 (FacePlayerPlayList0A9E): four lists */
const uint8_t *stage6_shard_list(unsigned pick);                /* $CC38 (FlyThenBecomeKind9B0A9E): by the piece's pick */
const uint8_t *stage6_alternate_list(unsigned round);           /* $CE6E (PlayAlternateListThenState1_0A9E): the round's two lists */
const uint8_t *stage6_throw_list(uint8_t pick, uint8_t set);    /* $CF65 (PlayListByWorkIJ0A9E): a word at the pick doubled plus the set (0 or 6) */
const uint8_t *stage6_group_list(unsigned round);               /* $CFF6 (RenumberKind30ThenClear0A9E): the round's two lists */
const uint8_t *stage6_fall_list(unsigned pick);                 /* $D0E2 (PlayListMoveFall0A9F) */
const uint8_t *stage6_timed_list(unsigned pick);                /* $D209 (TimedListFollowParent0A9F) */

/* ---- 0A9A and 0A9B ---- */
typedef struct Stage6Place {            /* $AF74 (PlaceAndStartSixKind2B0A9A): eight places of four bytes */
    uint8_t x_low;
    uint16_t y;                         /* its Y pixel, high byte then low in the table */
    uint8_t direction;                  /* the first direction the ring's parts take */
} Stage6Place;
Stage6Place stage6_ring_place(unsigned pick);
uint8_t stage6_last_part_pick(unsigned pick);                   /* $AFF5 (LoadAndArmLastPart0A9A): four values */
int16_t stage6_direction_speed_x(uint8_t direction);            /* $B0D8 and $B1D8 (MoveByDirectionFrame0A9B): the speed by direction, X then Y at the byte after */
int16_t stage6_direction_speed_y(uint8_t direction);
uint8_t stage6_direction_round(unsigned bit);                   /* $B0B5: the rounding added to the direction, by its bit 6 */
uint8_t stage6_drop_speed(unsigned facing);                     /* $B0D6 (TurnAndDropAtPlayer0A9B): the X speed high byte by facing */
uint16_t stage6_level_y_step(unsigned step);                    /* $B3C8 (SetLevelYSteps0A9B): the level's Y word for steps 0 to 3 */
uint8_t stage6_start_speed(uint8_t arg);                        /* $B411 (RecordThenSpeedByArg0A9B): the X speed high byte by start argument */
uint8_t stage6_light_frame(uint8_t arg);                        /* $B554 (FrameAndWaitByArg0A9B): the frame by start argument */
uint8_t stage6_light_frame_wait(uint8_t arg);                   /* $B555: and the wait, at the byte after */
uint8_t stage6_light_wait(uint8_t arg);                         /* $B556 (LoadBoxAndWaitByArg0A9B): the wait by start argument */
uint8_t stage6_light_become_kind(uint8_t arg);                  /* $B557 (RiseThenBecomeKind0A9B): the kind it becomes by start argument */
typedef struct Stage6HitBox {
    uint8_t half_width, half_height, x_offset, y_offset;
} Stage6HitBox;
Stage6HitBox stage6_light_box(uint8_t arg);                     /* $B558 (LoadBoxAndWaitByArg0A9B): four bytes at twice the argument */
uint8_t stage6_arc_frame(uint8_t pick);                         /* $B80F (ArcAndShedKind9B0A9B) */
int16_t stage6_arc_speed_x(uint8_t pick);                       /* $B812 */
int16_t stage6_arc_speed_y(uint8_t pick);                       /* $B818 */

/* ---- 0A9C and 0A9D ---- */
typedef struct Stage6Point {            /* $B950 (SteerAroundSlotPoint0A9C): sixteen points round a place, an X and a Y offset each */
    int16_t x_offset, y_offset;
} Stage6Point;
Stage6Point stage6_steer_point(unsigned point);
uint8_t stage6_flip_by_side(unsigned side);                     /* $B9A8 (FlipPlayerBySide0A9C): the player's sprite flip by side */
uint8_t stage6_random_kind(unsigned pick);                      /* $BA54 (StartRandomKind0A9C): eight kinds */
uint8_t stage6_action_by_distance(unsigned band);               /* $C824 (ChooseByPlayerDistance0A9D): the choice by band of 16 pixels */

/* ---- 0A9E ---- */
uint8_t stage6_fall_frame(unsigned rising);                     /* $C8F3 (FallFrameThenLand0A9E): the frame falling (0), rising (1) */
typedef struct Stage6Shard {            /* $CB65 (BurstIntoSixKind2E0A9E): six pieces of eight bytes (the last two unused) */
    uint8_t pick, life;
    int16_t vx, vy;
} Stage6Shard;
Stage6Shard stage6_burst_shard(unsigned number);
int16_t stage6_leap_speed(unsigned band);                       /* $CBD0 (LeapTowardPlayer0A9E): the X speed by 32 pixels of distance */
uint8_t stage6_throw_pick(unsigned pick);                       /* $CEE6 (PickMoveAtRandom0A9E): sixteen values */
uint8_t stage6_throw_repeats(unsigned index);                   /* $CEF6: four values by pick */
uint8_t stage6_throw_set(unsigned round);                       /* $CF02: the set (0 or 6) by the round's bit 0 */
uint8_t stage6_thrown_kind(unsigned pick);                      /* $CF46 (ThrowKindByWorkI0A9E): the kind thrown by pick */

/* ---- 0A9F ---- */
int16_t stage6_flight_speed_x(uint8_t pick, unsigned facing);   /* $D075 (SetFlightAndSpawnKind33_0A9F): four bytes, X then Y, by pick doubled and facing */
int16_t stage6_flight_speed_y(uint8_t pick, unsigned facing);
uint8_t stage6_shot_speed(unsigned facing);                     /* $D143 (MoveAndSpawnKind33_0A9F): the X speed high byte by facing */
uint8_t stage6_carry_offset_x(uint8_t frame);                   /* $D2A0 (CarrySlotInWorkE0A9F): the X and Y offsets high bytes by frame from $9C, X then Y */
uint8_t stage6_carry_offset_y(uint8_t frame);
uint8_t stage6_drop_kind(uint8_t item);                         /* $D328 (SpawnDropByField93_0A9F): the kind by the item in hand */
int16_t stage6_walk_speed(uint8_t row, unsigned facing);        /* $D3AC (WalkUntilEdge0A9F): the X speed by row and facing */
int16_t stage6_jump_speed_x(unsigned pick);                     /* $D3FA (JumpAtRandomThenLand0A9F): four jumps, X then Y */
int16_t stage6_jump_speed_y(unsigned pick);
uint8_t stage6_faces_player_in_state(uint8_t state);            /* $D597 (FacePlayerEvery16_0A9F) */
uint8_t stage6_bounce_speed_high(unsigned side);                /* $D6CA (BounceByListStep0A9F): the X speed high byte by side */
uint8_t stage6_round_wait(unsigned round);                      /* $D7AD (NextRoundToState4_0A9F): the wait by round */
uint8_t stage6_leap_facing_speed(unsigned facing);              /* $D820 (LeapByFacingWithSound0A9F): the X speed high byte by facing */

/* ---- 0AA0 ---- */
uint8_t stage6_hop_first_speed(unsigned facing);                /* $D97F (HopTowardPlayer0AA0): the first X speed high byte by facing */
int16_t stage6_hop_speed(unsigned band);                        /* $D981: the X speed by 32 pixels of distance */
Stage6HitBox stage6_follow_box(uint8_t frame);                  /* $DA18 (FollowKind36HitBox0AA0): by frame less $AD (four bytes: X offset, Y offset, half width, half height) */
uint8_t stage6_hand_offset_x(uint8_t frame);                    /* $DB17 (FollowTwoBackOrHandOff0AA0): the X and Y speed high bytes by frame less $AD, X then Y */
uint8_t stage6_hand_offset_y(uint8_t frame);
int16_t stage6_bounce_rest_speed(unsigned bounce);             /* $DB85 (BounceToRest0AA0): the Y speed by bounce */
TileWord stage6_wipe_block(unsigned block);                     /* $DBDF (WipeVramBlock0AA0): where each of ten blocks of tiles starts */

#endif
