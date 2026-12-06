/*
 * stage7_tables.h: the tables of zStage 7's objects' overlay (the record's stage07_calls_c.c and stage07_more_c.c, sectors
 * 0BF9 to 0C00), held in data/stage7_data.h. A reader says which routine reads it.
 */
#ifndef RONDO_STAGE7_TABLES_H
#define RONDO_STAGE7_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

/* The sinking top (kind $21): its full height and its contact width, by its start argument (StartSinkingTop0BFB,
   SinkUnderPlayer0BFB); and how far it drops on each of the first eight frames stood on. */
uint8_t stage7_sink_full_height(unsigned arg);
uint8_t stage7_sink_width(unsigned arg);
uint8_t stage7_sink_first_drop(unsigned frame);

/* The shoved block (kind $26): its X speed (8.8) by the side of the player it is pushed from, 0 or 1 (ShoveToEdgeWhenHit0BFB). */
int16_t stage7_shove_speed(unsigned side);

/* The swinging pair (kind $2B): by its phase, the step of its frame counter, the step of its angle and the scale of its swing
   (SwingSlotsBySine0BFB). */
uint8_t stage7_swing_frame_step(unsigned phase);
uint8_t stage7_swing_angle_step(unsigned phase);
uint8_t stage7_swing_scale(unsigned phase);

/* The frame lists a routine steps that no table picks, by the routine. */
typedef enum Stage7List {
    STAGE7_LIST_RISE,                   /* RiseToListEnd0BFB */
    STAGE7_LIST_OPEN,                   /* OpenAndStartList0BFB */
    STAGE7_LIST_STEER,                  /* SteerTowardPlayer0BFB */
    STAGE7_LIST_ORBIT,                  /* OrbitSlot4C0BFC */
    STAGE7_LIST_SWING,                  /* SwingOnCosine */
    STAGE7_LIST_CRAWLER_RISE,           /* AnimateThenFrameRecord */
    STAGE7_LIST_CRAWLER_WALK,           /* WalkUntilProbeBit1_0BFC */
    STAGE7_LIST_CRAWLER_SINK            /* AnimateThenRemove */
} Stage7List;

/* The thrower of kind $36 (kind $35): its wait between throws, picked by two bits of the player's distance sum
   (CountTimerPairDownThenSpawn36). */
uint16_t stage7_thrower_wait(unsigned pick);

/* The crawler (kind $36): its first X speed's high byte, picked by three bits of the player's distance sum; its walking speed
   (8.8), picked by two bits of it (StartAtRandomSpeedTowardPlayer); its hit box's half width and half height by frame
   (SetHitboxSizeFromFrame). */
int16_t stage7_crawler_lunge(unsigned pick);
int16_t stage7_crawler_walk_speed(unsigned pick);
uint8_t stage7_crawler_half_width(uint8_t frame);
uint8_t stage7_crawler_half_height(uint8_t frame);

/* A crawler's piece (kind $37): by its piece number, its first rise (whole pixels, moved once), its frame and its X and Y
   speeds (StartWithRecordTableRow). */
typedef struct Stage7PieceStart {
    int16_t rise;                       /* its first rise, a speed (8.8) moved once */
    uint8_t frame;
    int16_t vx, vy;
} Stage7PieceStart;
Stage7PieceStart stage7_crawler_piece(unsigned piece);

/* The thrower (kind $38): its four frame lists, by what it is doing (FacePlayerPlayList0BFC); its step's X speed high byte by the
   way it walks (StepWalkByWorkE0BFC); its wait after a throw by the turn's low two bits (ThrowOnFrame47_0BFC); its leap's X speed
   high byte by its way (LeapAfterList0BFC); and its six pieces when beaten (BurstSixPieces0BFC). */
typedef enum Stage7ThrowerList {
    STAGE7_THROWER_WALK,
    STAGE7_THROWER_THROW,
    STAGE7_THROWER_LEAP,
    STAGE7_THROWER_LAND
} Stage7ThrowerList;
FrameList stage7_thrower_list(Stage7ThrowerList list);
int16_t stage7_thrower_step_speed(unsigned way);
uint8_t stage7_thrower_rest(unsigned turn);
int16_t stage7_thrower_leap_speed(unsigned way);
#define STAGE7_THROWER_PIECES 6
typedef struct Stage7Burst {
    uint8_t first, second;              /* the piece's own two values (its Faller view's first two places) */
    int16_t vx, vy;
} Stage7Burst;
Stage7Burst stage7_thrower_piece(unsigned piece);

/* (the thrown leaper's and the pieces' tables, kinds $39 and $3A, are data/lob_tables.h's) */

/* The hopper (kind $3B): its wobble's X speed high byte by step (eight steps), its leap's X speed (8.8) by the player's distance in
   steps of 32 pixels (WobbleThenLeap0BFB), and the list it plays in the air (AnimateUntilLanded0BFB). */
int16_t stage7_hopper_wobble(unsigned step);
int16_t stage7_hopper_leap_speed(unsigned distance);
FrameList stage7_hopper_list(void);

/* The column of throwers (kind $3C), the record's tables of sector 0BFD: its hit box's X offset by frame from $5C
   (HitBoxXByFrame0BFD); its first side step's X speed high byte by its start argument's bit 0 (SideStepByArg0BFD); its random
   waits and random step counts, one of four each (RandomWaitDE0BFD, RandomSpeedFG0BFD); its two standing lists, by its round's
   bit 0 (ListByWorkHThenState1_0BFD); the throws it picks from, the repeats for a pick, the way a throw goes by its round's bit 0,
   the kind thrown by pick and the throwing list by pick and way (PickThrow0BFD, ThrowKindByPick0BFD, ListByPickAndJ0BFD); and
   its two leaving lists (NumberKind3CThenClear0BFD). */
uint8_t stage7_column_hitbox_dx(uint8_t frame);
int16_t stage7_column_side_step(unsigned arg);
uint16_t stage7_column_wait(unsigned pick);
uint16_t stage7_column_steps(unsigned pick);
FrameList stage7_column_stand_list(unsigned round);
uint8_t stage7_column_throw_pick(unsigned pick);
uint8_t stage7_column_throw_repeats(unsigned index);
uint8_t stage7_column_throw_way(unsigned round);
uint8_t stage7_column_thrown_kind(unsigned pick);
FrameList stage7_column_throw_list(unsigned pick, unsigned way);
FrameList stage7_column_leave_list(unsigned round);

/* What the column throws (kinds $3D to $3F): a launch's speeds by its pick and facing (LaunchWithKind3F0BFD); the flight's list by
   its pick (FlyByListWorkD0BFD); the boxed thrown object's second step by facing, its list and its hit box by frame from $6E
   (StartWithKind3FAtOne0BFD, AnimateBoxedTimed0BFD, HitBoxByFrame0BFD); the trail's list by its pick (TimedListFollowOwner0BFD). */
typedef struct Stage7Launch {
    int16_t vx, vy;
} Stage7Launch;
Stage7Launch stage7_launch_speeds(unsigned pick, unsigned facing_left);
FrameList stage7_flight_list(unsigned pick);
int16_t stage7_boxed_step(unsigned facing_left);
FrameList stage7_boxed_list(void);
typedef struct Stage7Box {
    uint8_t dx, dy, half_w, half_h;
} Stage7Box;
Stage7Box stage7_boxed_box(uint8_t frame);
FrameList stage7_trail_list(unsigned pick);

/* The chain's tables (kinds $40, $41 and $42) are data/chain_tables.h's. */

/* The knight (kind $46), the record's tables of sector 0BFE: the states it faces the player in (FacePlayerInStates0BFE); its lists
   (ListThenBoxOn0BFE, StepWhileLanded0BFE, BackSlideListA0BFE, BackSlideListB0BFE, ListThenState3_0BFE, LandListThenWakeNext0BFE);
   its step's X speed high byte by its way (StepWhileLanded0BFE); its four attack phases, each a substate and a count
   (PickPhaseOfFour0BFE); its slide speed by facing (SlideByFacing0BFE, HoldFrame89ThenLeapBack0BFE) and the slide's slowing step by
   facing (SlideAndSlow0BFE); its jump's speeds and its hop's X speed by the player's distance in steps of 32 pixels
   (JumpAtPlayer0BFE, HopAtPlayer0BFE); and its air frames falling and rising (FrameBySignLand0BFE). Its weapon's (kind $47) hit boxes
   by the knight's frame (FollowPrevBoxByFrame0BFF). */
typedef enum Stage7KnightList {
    STAGE7_KNIGHT_RISE,
    STAGE7_KNIGHT_WALK,
    STAGE7_KNIGHT_SLIDE_A,
    STAGE7_KNIGHT_SLIDE_B,
    STAGE7_KNIGHT_RECOVER,
    STAGE7_KNIGHT_FALL
} Stage7KnightList;
bool stage7_knight_faces_player(unsigned state);
FrameList stage7_knight_list(Stage7KnightList list);
int16_t stage7_knight_step_speed(unsigned way);
uint8_t stage7_knight_phase_substate(unsigned phase);
uint8_t stage7_knight_phase_count(unsigned phase);
int16_t stage7_knight_slide_speed(unsigned facing_left);
int16_t stage7_knight_slide_slowing(unsigned facing_left);
Stage7Launch stage7_knight_jump(unsigned distance);
int16_t stage7_knight_hop_speed(unsigned distance);
uint8_t stage7_knight_air_frame(unsigned rising);
Stage7Box stage7_knight_weapon_box(unsigned row);

/* The stage's walls, doors and tiles (sector 0BFF): the animated tiles' eight destinations and the eight runs of sources picked by
   the scroll (CopyEightVramRows0BFF); the frames the tile swap shows when hit by its start argument (TileSwapOnHit0BFF); and the
   lists the door, the grabber, the sinking block, the gate and the waiting wall play (DropToRow7E0BFF, GrabAndSinkPlayer0BFF,
   LoadOrPlayList0BFF, TileGateBySaveByte0BFF, AwaitHitThenList0BFF, StartThenAnimate). */
TileWord stage7_tile_anim_destination(unsigned row);
TileWord stage7_tile_anim_source(unsigned run, unsigned row);
uint8_t stage7_tile_swap_frame(unsigned arg);
typedef enum Stage7WallList {
    STAGE7_WALL_DOOR_DROP,
    STAGE7_WALL_GRABBER,
    STAGE7_WALL_PLAIN,
    STAGE7_WALL_GATE,
    STAGE7_WALL_AWAIT,
    STAGE7_WALL_ANIMATED
} Stage7WallList;
FrameList stage7_wall_list(Stage7WallList list);

/* A guard's (kind $2D) fall: the eight counts of it that drop a piece (FallDroppingPieces0BFC). */
uint8_t stage7_guard_piece_count(unsigned index);

/* The orbiter (kind $2E): its starting angle by its start argument (StartAngleByArg0BFC). */
uint8_t stage7_orbit_start_angle(unsigned arg);

/* The spawner of kind $34 (kind $33): its wait between spawns by its start argument (StartKind34OnTimer0BFC). */
uint16_t stage7_spawn_wait(unsigned arg);
FrameList stage7_list(Stage7List list);

/* The opening object's (kind $2C) guards, started when it opens: record `index` of its list into `out`; false past the list's
   end (StartObjectsFromList0BFB). */
typedef struct Stage7Start {
    uint8_t slot;
    uint8_t kind;
    uint8_t start_arg;
} Stage7Start;
bool stage7_guard_start(unsigned index, Stage7Start *out);

/* The three guards' offsets from the opening object, in whole pixels (HoldGuardsAroundIt0BFB). */
int16_t stage7_guard_offset_x(unsigned guard);   /* as speeds (8.8): whole pixels a frame */
int16_t stage7_guard_offset_y(unsigned guard);

/* The pieces the beaten opening object drops: the eight counts of its fall that drop one, and each piece's speed in whole pixels
   (PieceOnCount0BFB). */
#define STAGE7_PIECE_COUNTS 8
uint8_t stage7_piece_count(unsigned index);
int16_t stage7_piece_speed_x(unsigned index);
int16_t stage7_piece_speed_y(unsigned index);

#endif
