/*
 * stage8_tables.h: the tables of stage 8's objects' overlay (the record's stage08_calls_c.c, stage08_more_c.c and
 * enemies_stage08_temp.c, sectors 0D59 to 0D60), held in data/stage8_data.h. A reader says which routine reads it.
 */
#ifndef RONDO_STAGE8_TABLES_H
#define RONDO_STAGE8_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

/* The leaper (kind $21): the list it plays while it waits (AnimateThenCountToState3); which of its three choices its distance to
   the player picks, by the distance in steps of 16 pixels (ActByDistanceToPlayer0D5B: 0 PickPhaseAtRandomA, 1 PickPhaseAtRandomB,
   2 SetPhase4); its leap's speeds (8.8) by its facing and its leap, 0 to 4 (SetSpeedFromPhaseTable); and its frame falling and
   rising (FallFrameThenLand0D5B). */
typedef struct Stage8Speed {
    int16_t vx, vy;
} Stage8Speed;
FrameList stage8_leaper_list(void);
uint8_t stage8_leaper_choice(unsigned distance_step);
Stage8Speed stage8_leaper_leap(unsigned facing_left, unsigned leap);
uint8_t stage8_leaper_frame(bool rising);

/* (the chain's tables, kinds $22 to $24, are data/chain_tables.h's) */

/* The nest (kind $25): the X it turns back at, by a record's start argument (TurnBackPastColumn0D5C); the Y speed (8.8) of each of
   its three bounces (BounceThreeTimes0D5C); the list it plays before it starts its whip (SpawnSixKind27AfterAnim0D5C) and the list
   it plays as it homes (HomeOnPlayerWavering0D5C); and the frames each piece of its broken whip waits before it bursts
   (BreakUpWhenHit0D5C). */
#define STAGE8_WHIP_PIECES 6
uint8_t stage8_nest_turn_column(unsigned arg);
int16_t stage8_nest_bounce(unsigned bounce);
FrameList stage8_nest_open_list(void);
FrameList stage8_nest_home_list(void);
uint8_t stage8_nest_burst_wait(unsigned piece);
/* The whip's pieces (kind $27): the frame of each when it is let go (RideLeaderThenRelease0D5C), and the step of its swing's phase
   by its phase's low two bits (SwingAndSpeedUp0D5C). */
uint8_t stage8_whip_frame(unsigned piece);
uint16_t stage8_whip_phase_step(unsigned phase);

/* The list the animated decoration (kind $3C) plays (StartAndAnimate0D5C). */
FrameList stage8_decoration_list(void);

/* The grower (kind $2D), whose hit box grows and shrinks with its frame: its list, and its hit box's half height by its frame from
   3 (AnimateWithHeightByFrame0D5D). */
FrameList stage8_grower_list(void);
uint8_t stage8_grower_half_height(uint8_t frame);
/* The rider (kind $2E): its list (RideAboveOwner0D60). */
FrameList stage8_rider_list(void);

/* The thrower (kind $36) and its part (kind $38) and its axe (kind $37). */
typedef enum Stage8ThrowerList {
    STAGE8_THROWER_WALK,                /* WalkBySpeedIndex0D5D */
    STAGE8_THROWER_THROW_A,             /* PlayListC60FAndShoot0D5D */
    STAGE8_THROWER_THROW_B,             /* PlayListC653AndShoot0D5D */
    STAGE8_THROWER_THROW_C,             /* PlayListC671AndShoot0D5D */
    STAGE8_THROWER_STRIDE,              /* WalkByFacing0D5D */
    STAGE8_THROWER_DYING,               /* BounceAndShootThenClear0D5D */
    STAGE8_AXE_SPIN,                    /* FlyListOrFall0D5E, SpeedXToTarget0D5E, FlyWithList0D5E */
    STAGE8_THROWER_LISTS
} Stage8ThrowerList;
FrameList stage8_thrower_list(Stage8ThrowerList list);
/* Whether it turns to face the player in a state (FacePlayerInStates0D5D). */
bool stage8_thrower_faces_in_state(uint8_t state);
/* Its walk's X speed (8.8) by the way it walks, 0 right or 1 left (WalkBySpeedIndex0D5D, WalkByFacing0D5D). */
int16_t stage8_thrower_walk_speed(unsigned left);
int16_t stage8_thrower_stride_speed(unsigned left);
/* Its waits by its start argument and its count's low three bits (WaitThenStepPattern0D5D), and its moves by its start argument
   and its count's low four bits (PickMoveByPattern0D5D). */
uint8_t stage8_thrower_wait(uint8_t arg, uint8_t count);
uint8_t stage8_thrower_move(uint8_t arg, uint8_t count);
/* Its part's X and Y speeds (8.8, whole pixels a frame) by its frame from $1E (ActAndThrowPartBelow0D5D). */
typedef struct Stage8Kick {
    int16_t vx, vy;
} Stage8Kick;
Stage8Kick stage8_thrower_part_kick(uint8_t frame);
/* Dying: its bounce's Y speed (8.8) by its bounce, 0 to 6 (BounceAndShootThenClear0D5D); the eight counts at which it throws a piece
   and each piece's speeds' high bytes (ShootKind9COnCount0D5D). */
#define STAGE8_DYING_PIECES 8
int16_t stage8_thrower_bounce(unsigned bounce);
uint8_t stage8_thrower_piece_count(unsigned index);
Stage8Kick stage8_thrower_piece_kick(unsigned index);
/* The axe: its first speeds' high bytes by its throw (MoveByDirectionIndex0D5D); its X speed (8.8) by its throw, or for the lob by
   the player's distance in steps of 32 pixels (StartWithSpeedByWorkE0D5D); its X speed's step and target (8.8) by its facing
   (SpeedXToTarget0D5E). */
Stage8Kick stage8_axe_first_kick(unsigned throw_kind);
int16_t stage8_axe_speed(unsigned throw_kind);
int16_t stage8_axe_lob_speed(unsigned distance_step);
typedef struct Stage8Ease {
    int16_t step, target;
} Stage8Ease;
Stage8Ease stage8_axe_return(unsigned left);
/* The part, kicked loose: its X speed's high byte by the thrower's facing (LeapByNextFacing0D5E). */
int16_t stage8_part_leap_speed(unsigned left);   /* an X speed, 8.8 */

/* The section an object of kind $56 sets by its side of the player: right, then left (SetSectionBySide0D5B). */
uint8_t stage8_section_by_side(unsigned left);

/* Kind $51's wait (frames) after it starts a kind $4F, and when no group of slots was free, by its start argument
   (SpawnKind4FOnTimer0D5F). */
uint16_t stage8_spawner_wait(uint8_t arg);
uint16_t stage8_spawner_retry(uint8_t arg);
/* Kind $55's list by its pick (AnimateFollowingYForCount0D5F). */
FrameList stage8_follower_list(uint8_t pick);
/* Kind $46, which sends kind $C5 (SpawnKindC5WhenClear0D60): the X and Y every kind $C5 on the first screen must have reached
   first, by its start argument; and the new one's X, Y (a Y with bit 7 of its low byte clear is `below_scroll_top`: $40 below the
   scroll's top, and the Y is then not used) and start argument by the scroll's Y over 8. */
uint8_t stage8_sender_min_x(uint8_t arg);
uint8_t stage8_sender_min_y(uint8_t arg);
typedef struct Stage8SendPlace {
    uint8_t x_in_screen;
    bool below_scroll_top;              /* the original's Y byte had bit 7 clear: the new one is $40 below the scroll's top */
    int16_t y;                          /* otherwise the new one's Y pixel, signed */
    uint8_t arg;
} Stage8SendPlace;
Stage8SendPlace stage8_sender_place(uint8_t row);

/* The roamer (kind $4F): the eight points near the player it turns toward, as offsets from him (TurnTowardPlayerOffset0D5F); and how
   many frames behind it each of its seven parts (kind $50) moves (MoveByOwnerBuffers0D5F). */
#define STAGE8_ROAMER_PARTS 7
typedef struct Stage8Offset {
    uint16_t x, y;
} Stage8Offset;
Stage8Offset stage8_roamer_offset(unsigned pick);
uint8_t stage8_roamer_part_delay(unsigned part);

/* ---- the lift's program, the stage's bank four (the record's stage08_bank4_objects.c, sectors 0D52 and 0D53) ---- */
/* The twelve-byte record its kinds load in place of the objects' common one (LoadOwnRecord0D52, by kind from the objects'
   overlay's table at $AD92). */
typedef struct Stage8OwnRecord {
    uint8_t touch_hit, touch_value, health, hitbox_on, damage_row, half_w, half_h, sprite_set, frame, loop_flags, pace, hit_status,
        hit_reaction;
} Stage8OwnRecord;
Stage8OwnRecord stage8_own_record(uint8_t kind);
/* The carrier (kind $3F): its four lists (CarrierFrames0D52, Y 0, 2, 4, 6 halved), and by its frame from $43 its hit box's offsets
   and its touch's hit and value. */
FrameList stage8_carrier_list(unsigned list);
typedef struct Stage8CarrierBox {
    uint8_t dx, dy, touch_hit, touch_value;
} Stage8CarrierBox;
Stage8CarrierBox stage8_carrier_box(uint8_t frame);
/* The lift (kind $47): its speeds by its state (PlatformSpeedByState0D53: X speed's fraction, Y speed's fraction and whole pixels)
   and the list it plays once it has swung (PlatformStepList0D53). The X speed is a fraction alone (0 to $FF): its whole pixels are 0. */
typedef struct Stage8LiftSpeed {
    int16_t vx, vy;                     /* 8.8 */
} Stage8LiftSpeed;
Stage8LiftSpeed stage8_lift_speed(uint8_t state);
FrameList stage8_lift_list(void);
/* The lift room (kind $49): each of the sixteen lifts it places in slots $10 to $1F: its X, its Y on the level and its start argument
   (SetUpLiftRoom0D52). */
typedef struct Stage8LiftPiece {
    uint8_t x_in_screen;
    uint16_t level_y;
    uint8_t arg;
} Stage8LiftPiece;
Stage8LiftPiece stage8_lift_room_piece(unsigned slot);
/* The falling block (kind $5D) by its number: the line it lands on, its wait before the next fall (BlockFall0D53), and the map place
   of the two tiles it draws there (BlockDrawTiles0D53). */
uint8_t stage8_block_line(uint8_t number);
uint8_t stage8_block_wait(uint8_t number);
MapPlace stage8_block_tiles_place(uint8_t number);
uint8_t stage8_block_tile_kind(unsigned which);          /* the terrain kind of the block's tile A (0) or B (1) */

/* ---- the stage's bank $19 (the record's sector 0D2D), which the objects' overlay's stubs map at $C000 ---- */
/* The swinging chain (kinds $43 and $44): the frames each link (0 to 7, the head 7) waits by its start argument
   (StartSevenLinks0D2D, StartLinkByIndex0D2D); the speed's whole pixels each link follows the one below at
   (FollowLinkAtAngle0D2D); the size (8.8) of the swing by its start argument (MoveAndSwingByCosine0D2D); and the Y speed's whole
   pixels each link drops at as it starts (StartLinkByIndex0D2D). */
uint8_t stage8_chain_wait(uint8_t arg, uint8_t link);
uint16_t stage8_chain_follow_speed(uint8_t link);   /* 8.8 */
uint16_t stage8_chain_swing(uint8_t arg);
int16_t stage8_chain_drop(uint8_t link);   /* a Y speed, 8.8 */
/* The hidden item (kind $5F) by its record (its start argument, five on when the player may not have the first): its hit box's
   half width and height and offsets, the frames it waits for the player, the kind it becomes and the key that picks it
   (SetUpByStartArg0D2D, RiseThenBecomeKind0D2D); the frame it shows and the frames it rises as it appears
   (FrameAndTimerByArgSound0D2D); the key of each item in hand; and whether the player must kneel for it rather than stand still
   (HitRoutineByArg0D2D's table: $C3C0 or $C39D). */
typedef struct Stage8HiddenRecord {
    uint8_t half_w, half_h, dx, dy, wait, kind, frame, rise;
    bool kneel;
} Stage8HiddenRecord;
Stage8HiddenRecord stage8_hidden_record(uint8_t record);
uint8_t stage8_hidden_key_of_item(uint8_t item);

/* ---- the stage's bank $0C (the record's sector 0D6C), which the objects' overlay's stub at $AC4D maps at $C000 ---- */
/* A block list (DrawBlockListToVram0D6C, CopyBlockToVram0D6C): every map entry it writes, in order, at its place; the original's
   runs of 4 by 4 blocks from the bank's block store, with its address arithmetic (a block's next column on by 4 in the address's low
   byte alone, its rows $40 on, kept below $1000). Returns how many, up to `max`. */
typedef struct Stage8MapCell {
    MapPlace place;
    npce_map_entry entry;
    uint8_t kind;                       /* the terrain kind of the entry's tile */
} Stage8MapCell;
#define STAGE8_BLOCK_LIST_CELLS_MAX 256u
unsigned stage8_block_list_cells(unsigned list, Stage8MapCell *out, unsigned max);
/* The tile words a mask of record `record` covers and the mask they are ANDed with (MaskTilesByRecord0D6C's three masks, `which` 0
   to 2, and MaskVramWords0D6C's four words $10 apart): `used` false where the record's third mask is $FF. */
typedef struct Stage8TileMask {
    TileWord words[4];
    uint16_t mask;
    bool used;
} Stage8TileMask;
Stage8TileMask stage8_tile_mask(uint8_t record, unsigned which);
/* The level word (the water line wanted) by a count's low three bits, and whether its step 0 sounds (LevelWordByStep0D6C: the
   table's first byte only, as the original's shifts left it). */
uint16_t stage8_scene_level_word(unsigned step);
bool stage8_scene_step_sounds(void);
/* Kind $9E's X step by its start argument's low four bits (SpawnKind9EScattered0D6C); kind $5C's speeds (8.8) by its slot's low two
   bits (FlyAndFallKind5C0D6C); and kind $5C's first move by the row (StartKind5CByWorkL0D6C). */
int16_t stage8_scene_debris_step(uint8_t arg);
Stage8Speed stage8_scene_piece_speed(unsigned slot);
typedef struct Stage8Step {
    int16_t x, y;                       /* speeds (8.8): whole pixels a frame */
} Stage8Step;
Stage8Step stage8_scene_piece_step(uint8_t row);

/* The cart (kind $45): how far it pushes itself back out of a wall it hits moving left, by the pixel into the tile
   (MoveXAndBounceOffWalls0D60); and the height of its top above $16 by the player's distance less 6, 0 to 15
   (CarryPlayerByHeightTable0D60). */
uint8_t stage8_cart_wall_push(uint8_t across);
uint8_t stage8_cart_height(unsigned distance_step);

/* The bone pillar (kind $52), a stack of heads: the hit box's X offset by its frame from $8A to $8F (HitBoxXByFrame0D5F); its X step
   by its start argument's bit 0 (ShiftOnceByArg0D5F); its two waits (frames) picked at random from four each (RandomWaitDE0D5F,
   RandomWordFG0D5F); its two turning lists (AlternateListThenState1_0D5F); its breath picked from 16 at random, its repeats from four
   by the breath, and its variant by its turns' bit 0 (PickMoveWhenFacing0D5F); the kind each breath starts
   (StartChildByWorkI0D5F); the list each breath plays, by twice the breath plus the variant, a byte offset (PlayChosenList0D5F); and
   its two dying lists (RenumberKind52ThenClear0D5F). */
#define STAGE8_PILLAR_FIRST_BOX_FRAME 0x8A
#define STAGE8_PILLAR_END_BOX_FRAME 0x90
uint8_t stage8_pillar_hit_dx(uint8_t frame);
int16_t stage8_pillar_shift(unsigned bit);   /* an X speed, 8.8 */
uint16_t stage8_pillar_wait(unsigned pick);
uint16_t stage8_pillar_turn_wait(unsigned pick);
FrameList stage8_pillar_turn_list(unsigned bit);
uint8_t stage8_pillar_breath(unsigned pick);
uint8_t stage8_pillar_repeats(uint8_t index);
uint8_t stage8_pillar_variant(unsigned bit);
uint8_t stage8_pillar_breath_kind(uint8_t breath);
FrameList stage8_pillar_breath_list(unsigned entry);
FrameList stage8_pillar_dying_list(unsigned bit);

/* Kind $53, the flier: its speeds (8.8) by its pick and its facing (StartWithKind55AndSpeed0D5F) and its list by its pick
   (FlyListByWorkD0D5F). Kind $54, the burner: its step's X speed high byte by its facing (StartWithKind55Step0D5F), its list and
   its hit box by its frame from $9C (AnimateHitBoxForCount0D5F, HitBoxByFrame0D5F). */
Stage8Speed stage8_flier_speed(uint8_t pick, unsigned left);
FrameList stage8_flier_list(uint8_t pick);
int16_t stage8_burner_step(unsigned left);   /* an X speed, 8.8 */
FrameList stage8_burner_list(void);
#define STAGE8_BURNER_BOX_FIRST_FRAME 0x9C  /* stage8_burner_box, after Stage8Box below */

/* The lobber (kind $40), which walks to and from the player, throws the lob (kind $41) and bursts into six fallers (kind $42). Its
   first steps by its start argument (StartWithTimerByNextKind); its step's X speed's high byte by the way it walks
   (WalkWhileFrameChangesC); its four lists (StepFramesFacingPlayerE); its steps after a throw by its throws' low two bits
   (AnimateAndSpawnThenPause); its leap's X speed (8.8) by the way it walks (JumpAfterList0D5E); and each piece of its burst
   (BurstIntoSixKind42_0D5E). */
typedef enum Stage8LobberList {
    STAGE8_LOBBER_WALK,
    STAGE8_LOBBER_THROW,
    STAGE8_LOBBER_LEAP,
    STAGE8_LOBBER_LAND
} Stage8LobberList;
uint8_t stage8_lobber_first_wait(uint8_t arg);
int16_t stage8_lobber_step_speed(unsigned way);   /* an X speed, 8.8 */
FrameList stage8_lobber_list(Stage8LobberList list);
uint8_t stage8_lobber_rest(unsigned throws);
int16_t stage8_lobber_leap_speed(unsigned way);
#define STAGE8_LOBBER_PIECES 6
typedef struct Stage8LobberPiece {
    uint8_t list, wait;                 /* the faller's own state (lob.h Faller) */
    int16_t vx, vy;
} Stage8LobberPiece;
Stage8LobberPiece stage8_lobber_piece(unsigned piece);

/* The bone pile (kind $3E), which rises into a walker and falls back to bones when struck. By its start argument's bit 4: its first
   frame (StartWithFrameByNextKind) and its rising list (AnimateByKindThenNextState). By its start argument's low four bits: its
   walk's X speed (8.8) by the way it walks (WalkOnFloorOrFall0D5E), its fall to bones and its rise again (ListThenArm0D5E,
   ReverseListWhenStruck0D5E). Its walk; and its hit box by its frame from $5A (SetHitboxFromFrameRowsB). */
uint8_t stage8_bones_first_frame(bool bit4);
FrameList stage8_bones_rise_list(bool bit4);
int16_t stage8_bones_walk_speed(uint8_t arg, unsigned left);
FrameList stage8_bones_fall_list(uint8_t arg);
FrameList stage8_bones_rise_again_list(uint8_t arg);
FrameList stage8_bones_walk_list(void);
#define STAGE8_BONES_BOX_FIRST_FRAME 0x5A
typedef struct Stage8Box {
    uint8_t dx, dy, half_w, half_h;
} Stage8Box;
Stage8Box stage8_bones_box(uint8_t frame);
Stage8Box stage8_burner_box(uint8_t frame);

#endif
