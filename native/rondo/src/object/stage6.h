/*
 * stage6.h: stage 6's object kinds, one function for each handler its table (the objects' overlay at sector 0A99, the table at
 * $AB77) names. The files stage6_*.c hold them; stage6.c is the dispatch. A kind is added here and as a case in stage6.c.
 *
 * The first part (the record's stage06_calls_c.c, files stage6_a*.c and data/stage6_a_tables.c) is the kinds' handlers named
 * stage6_kind_XX and the routines the states of the stage's kinds call, one function each. The own bytes of those kinds are
 * named below by what each is; a 16-bit value in two bytes has one accessor pair.
 */
#ifndef RONDO_OBJECT_STAGE6_H
#define RONDO_OBJECT_STAGE6_H

#include <stdbool.h>

#include "object/object.h"

/* ---- the own state of the first part's kinds: one typed view a kind, its fields at the original's places; each name below is the
   view's field for the kinds' code ---- */

/* Kind $2F, which starts kind $2A when seven slots in a row are empty. */
typedef OBJECT_OWN_VIEW { uint8_t wait; /* frames to its next try */ } Stage6Spawner;
OBJECT_OWN_FITS(Stage6Spawner);
#define SPAWNER_WAIT(o) (OBJECT_OWN(Stage6Spawner, o)->wait)

/* Kind $2B, a part of the ring kind $2A starts. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* how far along the ring its swing is (the parts' are four apart) */
    uint8_t unused;
    uint8_t direction;                  /* the direction it moves along: its top four bits pick the frame, bit 7 reverses it */
    uint8_t unused2[2];
    uint8_t number;                     /* its place in the ring, 0 to 5; the last (5) turns on the player and drops */
    uint8_t last_pick;                  /* the last part's pick at random */
} Stage6RingPart;
OBJECT_OWN_FITS(Stage6RingPart);
OBJECT_OWN_PLACE(Stage6RingPart, number, 5);
OBJECT_OWN_PLACE(Stage6RingPart, last_pick, 6);
#define RING_PHASE(o) (OBJECT_OWN(Stage6RingPart, o)->phase)
#define RING_DIRECTION(o) (OBJECT_OWN(Stage6RingPart, o)->direction)
#define RING_NUMBER(o) (OBJECT_OWN(Stage6RingPart, o)->number)
#define RING_LAST_PICK(o) (OBJECT_OWN(Stage6RingPart, o)->last_pick)

/* Kind $45, which waits to be pushed. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits once pushed, counted down */
    uint8_t side;                       /* the side of it the player pushed from: picks the list it plays */
} Stage6Pushed;
OBJECT_OWN_FITS(Stage6Pushed);
#define PUSHED_WAIT(o) (OBJECT_OWN(Stage6Pushed, o)->wait)
#define PUSHED_SIDE(o) (OBJECT_OWN(Stage6Pushed, o)->side)

/* Kind $3D, which sets the level's Y word step by step. */
typedef OBJECT_OWN_VIEW { uint8_t step; /* the step it is at, 0 to 3; at 4 it removes itself */ } Stage6Level;
OBJECT_OWN_FITS(Stage6Level);
#define LEVEL_STEP(o) (OBJECT_OWN(Stage6Level, o)->step)

/* Kind $4D, the light the player lights. */
typedef OBJECT_OWN_VIEW {
    uint8_t hold;                       /* frames it waits */
    uint8_t rise;                       /* frames it rises before it becomes what it holds */
} Stage6Light;
OBJECT_OWN_FITS(Stage6Light);
#define LIGHT_HOLD(o) (OBJECT_OWN(Stage6Light, o)->hold)
#define LIGHT_RISE(o) (OBJECT_OWN(Stage6Light, o)->rise)

/* Kind $4A, the piece that arcs and sheds. */
typedef OBJECT_OWN_VIEW { uint8_t pick; /* which arc: its frame and its speeds */ } Stage6Arc;
OBJECT_OWN_FITS(Stage6Arc);
#define ARC_PICK(o) (OBJECT_OWN(Stage6Arc, o)->pick)

/* Kind $4B, the one that steers round a slot. The object it circles is its start argument. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it moves along, turned toward its point by $10 a frame */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t point;                      /* which of the eight points round the object it steers at */
    uint8_t wait;                       /* frames to its next point */
    uint8_t unused_5, unused_6, unused_7, unused_8, unused_9, unused_10, unused_11;
    uint8_t find_wait;                  /* place 12: WaitForSlotThenFind's count before it looks for a kind $C9 */
} Stage6Steerer;
OBJECT_OWN_FITS(Stage6Steerer);
#define STEER_ANGLE(o) (OBJECT_OWN(Stage6Steerer, o)->angle)
#define STEER_POINT(o) (OBJECT_OWN(Stage6Steerer, o)->point)
#define STEER_WAIT(o) (OBJECT_OWN(Stage6Steerer, o)->wait)
static inline uint16_t object_steer_speed(Object *o) { return OBJECT_OWN(Stage6Steerer, o)->speed; }
static inline void object_set_steer_speed(Object *o, uint16_t speed) { OBJECT_OWN(Stage6Steerer, o)->speed = speed; }

/* Kind $23, which waits for hits and spawns what comes next. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t hits;                       /* the hits it had when it was struck enough; $FF spawns the shard kind */
} Stage6HitSpawner;
OBJECT_OWN_FITS(Stage6HitSpawner);
#define SPAWN_HITS(o) (OBJECT_OWN(Stage6HitSpawner, o)->hits)

/* Kind $3C, the one that turns when hit. */
typedef OBJECT_OWN_VIEW { uint8_t wait; /* frames it waits turned round */ } Stage6Turner;
OBJECT_OWN_FITS(Stage6Turner);
#define TURNER_WAIT(o) (OBJECT_OWN(Stage6Turner, o)->wait)

/* Kind $27, the flier that bobs. The angle it bobs on runs on by $0280 a frame. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* the angle it bobs on, 8.8 */
    uint8_t variant;                    /* 1 for the one in the other colour */
} Stage6Flier;
OBJECT_OWN_FITS(Stage6Flier);
#define FLIER_VARIANT(o) (OBJECT_OWN(Stage6Flier, o)->variant)
static inline uint16_t object_flier_phase(Object *o) { return OBJECT_OWN(Stage6Flier, o)->phase; }
static inline void object_set_flier_phase(Object *o, uint16_t phase) { OBJECT_OWN(Stage6Flier, o)->phase = phase; }

/* Kinds that sound once (kind $3F, the pair that sinks, and its neighbours). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[2];
    uint8_t sound_made;                 /* 1 once the sound has been made */
} Stage6SoundsOnce;
OBJECT_OWN_FITS(Stage6SoundsOnce);
OBJECT_OWN_PLACE(Stage6SoundsOnce, sound_made, 2);
#define SOUND_MADE(o) (OBJECT_OWN(Stage6SoundsOnce, o)->sound_made)

/* Kind $29, the leaper. */
typedef OBJECT_OWN_VIEW { uint8_t action; /* the action it picked: which speeds its leap takes */ } Stage6Leaper;
OBJECT_OWN_FITS(Stage6Leaper);
#define LEAPER_ACTION(o) (OBJECT_OWN(Stage6Leaper, o)->action)

/* Kind $2E, a piece kind $2C bursts into. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* which list it plays */
    uint8_t life;                       /* frames it lives */
} Stage6ShardOwn;
OBJECT_OWN_FITS(Stage6ShardOwn);
#define SHARD_PICK(o) (OBJECT_OWN(Stage6ShardOwn, o)->pick)
#define SHARD_LIFE(o) (OBJECT_OWN(Stage6ShardOwn, o)->life)

/* Kind $30, the thrower of knives; its last slot stands at the hit tests' hit-kind place, which it shares with them. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t round;                      /* throws begun: its bit 0 picks the list of its walk */
    uint8_t pick;                       /* what it throws: its list and the kind thrown */
    uint8_t set;                        /* 0, or 6 when it throws reversed: the offset of the lists it plays */
    uint8_t repeats;                    /* throws it makes */
    uint8_t unused2;
    uint8_t first;                      /* the first slot of its pack */
    uint8_t last;                       /* the last slot of its pack */
} Stage6Thrower;
OBJECT_OWN_FITS(Stage6Thrower);
OBJECT_OWN_PLACE(Stage6Thrower, round, 4);
OBJECT_OWN_PLACE(Stage6Thrower, pick, 5);
OBJECT_OWN_PLACE(Stage6Thrower, set, 6);
OBJECT_OWN_PLACE(Stage6Thrower, repeats, 7);
OBJECT_OWN_PLACE(Stage6Thrower, first, 9);
OBJECT_OWN_PLACE(Stage6Thrower, last, 10);
#define THROWER_ROUND(o) (OBJECT_OWN(Stage6Thrower, o)->round)
#define THROWER_PICK(o) (OBJECT_OWN(Stage6Thrower, o)->pick)
#define THROWER_SET(o) (OBJECT_OWN(Stage6Thrower, o)->set)
#define THROWER_REPEATS(o) (OBJECT_OWN(Stage6Thrower, o)->repeats)
#define THROWER_FIRST(o) (OBJECT_OWN(Stage6Thrower, o)->first)
#define THROWER_LAST(o) (OBJECT_OWN(Stage6Thrower, o)->last)

/* What kind $30 throws (kinds $31, $32, $BD, $70, $36, $0A and $18 by pick), and the flames, kinds $31, $32 and $33, which follow the
   slot of the object that threw them in Y. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick it was thrown by; the flames' flight or list */
    uint8_t wait;                       /* the flames' frames of waiting or of life */
    uint8_t thrower;                    /* the slot of the object that threw it */
} Stage6Thrown;
OBJECT_OWN_FITS(Stage6Thrown);
#define THROWN_PICK(o) (OBJECT_OWN(Stage6Thrown, o)->pick)
#define THROWN_THROWER(o) (OBJECT_OWN(Stage6Thrown, o)->thrower)
#define OWNER_SLOT(o) (OBJECT_OWN(Stage6Thrown, o)->thrower)
#define FLAME_PICK(o) (OBJECT_OWN(Stage6Thrown, o)->pick)
#define FLAME_WAIT(o) (OBJECT_OWN(Stage6Thrown, o)->wait)

/* Kind $34, the walker that leaps. */
typedef OBJECT_OWN_VIEW {
    uint8_t row;                        /* the row of the walk's speeds */
    uint8_t carried;                    /* the slot of the object it carries, 0 for none */
    uint8_t steps;                      /* steps of its walk it has left */
    uint8_t beat;                       /* frames it has run: it picks a new row when the low seven bits are 0 */
    uint8_t round;                      /* cleared when it lands */
} Stage6LeapingWalker;
OBJECT_OWN_FITS(Stage6LeapingWalker);
#define WALKER_ROW(o) (OBJECT_OWN(Stage6LeapingWalker, o)->row)
#define WALKER_CARRIED(o) (OBJECT_OWN(Stage6LeapingWalker, o)->carried)
#define WALKER_STEPS(o) (OBJECT_OWN(Stage6LeapingWalker, o)->steps)
#define WALKER_BEAT(o) (OBJECT_OWN(Stage6LeapingWalker, o)->beat)
#define WALKER_ROUND(o) (OBJECT_OWN(Stage6LeapingWalker, o)->round)

/* Kind $36, the stage's boss. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of a wait, counted down */
    uint8_t round_wait;                 /* the wait its round takes */
    uint8_t bounce_side;                /* the side of its bounce: picks its X speed */
    uint8_t round;                      /* rounds begun */
    uint8_t unused;
    uint8_t beat;                       /* frames: it faces the player every sixteen (it turns to the player when the low four bits are 0) */
    uint8_t wipe_step;                  /* the step of the wipe, counted on a frame */
    uint8_t pattern_step;               /* the step of its eight-step pattern, counted up */
} Stage6Boss;
OBJECT_OWN_FITS(Stage6Boss);
#define BOSS_WAIT(o) (OBJECT_OWN(Stage6Boss, o)->wait)
#define BOSS_ROUND_WAIT(o) (OBJECT_OWN(Stage6Boss, o)->round_wait)
#define BOSS_ROUND(o) (OBJECT_OWN(Stage6Boss, o)->round)
#define BOSS_BEAT(o) (OBJECT_OWN(Stage6Boss, o)->beat)
#define BOSS_WIPE_STEP(o) (OBJECT_OWN(Stage6Boss, o)->wipe_step)
#define BOSS_BOUNCE_SIDE(o) (OBJECT_OWN(Stage6Boss, o)->bounce_side)
#define BOSS_PATTERN_STEP(o) (OBJECT_OWN(Stage6Boss, o)->pattern_step)

/* Kind $39, the boss's hand. */
typedef OBJECT_OWN_VIEW {
    uint8_t bounce;                     /* the bounce it is at (0 to 6) */
    uint8_t time;                       /* frames it lives; when it bounces: the frames it bounces for */
} Stage6Hand;
OBJECT_OWN_FITS(Stage6Hand);
#define HAND_TIME(o) (OBJECT_OWN(Stage6Hand, o)->time)
#define HAND_BOUNCE(o) (OBJECT_OWN(Stage6Hand, o)->bounce)

/* Kind $3B, the one that chases and backs away. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t angle;                      /* the angle it moves along */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t frames;                     /* frames it backs away for */
} Stage6Chaser;
OBJECT_OWN_FITS(Stage6Chaser);
#define CHASE_ANGLE(o) (OBJECT_OWN(Stage6Chaser, o)->angle)
#define CHASE_FRAMES(o) (OBJECT_OWN(Stage6Chaser, o)->frames)
static inline uint16_t object_chase_speed(Object *o) { return OBJECT_OWN(Stage6Chaser, o)->speed; }
static inline void object_set_chase_speed(Object *o, uint16_t speed) { OBJECT_OWN(Stage6Chaser, o)->speed = speed; }

/* ---- the first part's routines (the record's stage06_calls_c.c) ---- */

/* The handlers of the kinds, from the table at $AB77. */
void stage6_kind_21(unsigned slot);     /* @routine 0A9C:190 FlipPlayerBySide0A9C */
void stage6_kind_23(unsigned slot);     /* @routine 0A9C:1BE LoadAndLockScroll0A9C */
void stage6_kind_27(unsigned slot);     /* @routine 0A9D:62E EnterFromScreenEdge0A9D */
void stage6_kind_29(unsigned slot);     /* @routine 0A9D:716 FlipThenRunState0A9D */
void stage6_kind_2a(unsigned slot);     /* @routine 0A9A:70B PlaceAndStartSixKind2B0A9A */
void stage6_kind_2c(unsigned slot);     /* @routine 0A9E:0F5 HitCheckThenRunState0A9E */
void stage6_kind_2d(unsigned slot);     /* @routine 0A9E:395 LeapTowardPlayer0A9E */
void stage6_kind_2e(unsigned slot);     /* @routine 0A9E:3FF FlyThenBecomeKind9B0A9E */
void stage6_kind_2f(unsigned slot);     /* @routine 0A9A:6C4 SpawnKind2AWhenRoom0A9A */
void stage6_kind_30(unsigned slot);     /* @routine 0A9E:440 RunStateUnlessSlowed0A9E */
void stage6_kind_33(unsigned slot);     /* @routine 0A9F:1D5 TimedListFollowParent0A9F */
void stage6_kind_35(unsigned slot);     /* @routine 0A9F:536 StartHighThenRise0A9F */
void stage6_kind_37(unsigned slot);     /* @routine 0AA0:1BB FollowKind36HitBox0AA0 */
void stage6_kind_38(unsigned slot);     /* @routine 0AA0:142 HopTowardPlayer0AA0 */
void stage6_kind_3a(unsigned slot);     /* @routine 0A9C:26F BreakIntoArgKind0A9C */
void stage6_kind_3b(unsigned slot);     /* @routine 0AA0:4BD HitCheckThenRunState0AA0 */
void stage6_kind_3c(unsigned slot);     /* @routine 0A9C:2BF TurnOnFifthHit0A9C */
void stage6_kind_41(unsigned slot);     /* @routine 0A9C:31D FillSevenWithThreeThenClear0A9C (stage0607_ram_c.c: in neither half's files) */
void stage6_kind_48(unsigned slot);     /* @routine 0A9B:6E7 BreakAfterFiveHits0A9B */
void stage6_kind_4a(unsigned slot);     /* @routine 0A9B:7BD ArcAndShedKind9B0A9B */
void stage6_kind_4b(unsigned slot);     /* @routine 0A9C:01E SteerAroundSlotPoint0A9C */
void stage6_kind_4e(unsigned slot);     /* @routine 0A9B:52B KnockBackAndBurst0A9B */

/* 0A9A and 0A9B: the ring, the pushed block, the light. */
void stage6_load_and_arm_last_part(unsigned slot);              /* @routine 0A9A:7D1 LoadAndArmLastPart0A9A */
void stage6_follow_prev_then_move(unsigned slot);               /* @routine 0A9B:04A FollowPrevThenMove0A9B */
void stage6_move_by_direction_frame(unsigned slot);             /* @routine 0A9B:050 MoveByDirectionFrame0A9B */
void stage6_turn_and_drop_at_player(unsigned slot);             /* @routine 0A9B:0B7 TurnAndDropAtPlayer0A9B */
void stage6_become_kind_2c_in_y(unsigned slot, unsigned part);  /* @routine 0A9B:327 BecomeKind2CInY0A9B: the new kind $2C is in slot `part` */
void stage6_sound_when_slot_29_low(unsigned slot);              /* @routine 0A9B:397 SoundWhenSlot29Low0A9B */
void stage6_set_level_y_steps(unsigned slot);                   /* @routine 0A9B:3AC SetLevelYSteps0A9B */
void stage6_load_frame_by_arg(unsigned slot);                   /* @routine 0A9B:3E8 LoadFrameByArg0A9B */
void stage6_record_then_speed_by_arg(unsigned slot);            /* @routine 0A9B:3F5 RecordThenSpeedByArg0A9B */
void stage6_contact_while_player_moves_y(unsigned slot);        /* @routine 0A9B:433 ContactWhilePlayerMovesY0A9B */
void stage6_contact_then_count_down(unsigned slot);             /* @routine 0A9B:45B ContactThenCountDown0A9B */
void stage6_play_list_by_pushed_side(unsigned slot);                   /* @routine 0A9B:46F PlayListByWorkE0A9B */
void stage6_load_box_and_wait_by_arg(unsigned slot);            /* @routine 0A9B:578 LoadBoxAndWaitByArg0A9B */
void stage6_frame_and_wait_by_arg(unsigned slot);               /* @routine 0A9B:5EB FrameAndWaitByArg0A9B */
void stage6_rise_then_become_kind(unsigned slot);               /* @routine 0A9B:603 RiseThenBecomeKind0A9B */
void stage6_play_fixed_list(unsigned slot);                     /* @routine 0A9B:738 PlayFixedList0A9B */

/* 0A9C and 0A9D: the spawner of kind $23, the leaper's states. */
void stage6_wait_for_fifth_hit(unsigned slot);                  /* @routine 0A9C:1CE WaitForFifthHit0A9C */
void stage6_start_kind_in_y_guarded(unsigned slot, unsigned piece, uint8_t kind);   /* @routine 0A9C:1EC StartKindInYGuarded0A9C */
void stage6_step_state_on(unsigned slot);                       /* @routine 0A9C:1F9 StepStateOn0A9C */
void stage6_spawn_next_kind(unsigned slot);                     /* @routine 0A9C:1FD SpawnNextKind0A9C */
void stage6_play_list_sound_then_spawn(unsigned slot);          /* @routine 0A9C:21D PlayListSoundThenSpawn0A9C */
void stage6_start_random_kind(unsigned slot, unsigned piece);   /* @routine 0A9C:23F StartRandomKind0A9C */
int stage6_random_minus_one_to_one(void);                       /* @routine 0A9C:45A RandomMinusOneToOne0A9C: -1, 0 or 1 */
void stage6_sound_once(unsigned slot);                          /* @routine 0A9C:467 SoundOnce0A9C */
void stage6_return_after_sound(void);                           /* @routine 0A9C:474 ReturnAfterSound0A9C */
int stage6_random_minus_two_to_two(void);                       /* @routine 0A9C:522 RandomMinusTwoToTwo0A9C: -2 to 2 */
void stage6_bob_along_cosine(unsigned slot);                    /* @routine 0A9D:69F BobAlongCosine0A9D */
void stage6_load_then_state_by_arg(unsigned slot);              /* @routine 0A9D:76D LoadThenStateByArg0A9D */
void stage6_play_face_until_near(unsigned slot);                /* @routine 0A9D:79E PlayFaceUntilNear0A9D */
void stage6_move_until_far_and_past(unsigned slot);             /* @routine 0A9D:7C3 MoveUntilFarAndPast0A9D */
void stage6_choose_by_player_distance(unsigned slot);           /* @routine 0A9D:7FE ChooseByPlayerDistance0A9D */

/* 0A9E: the leaper's picks, the walker kind $2C's states, the knife thrower. */
void stage6_pick_action_by_chance(unsigned slot);               /* @routine 0A9E:03A PickWorkDByChance0A9E */
void stage6_pick_action_none(unsigned slot);                    /* @routine 0A9E:04B ClearWorkD0A9E */
void stage6_pick_action_by_chance_and_facing(unsigned slot);    /* @routine 0A9E:04F PickWorkDByChanceAndFacing0A9E */
void stage6_pick_action_1(unsigned slot);                       /* @routine 0A9E:066 SetWorkD1_0A9E */
void stage6_pick_action_2(unsigned slot);                       /* @routine 0A9E:06C SetWorkD2_0A9E */
void stage6_pick_action_3(unsigned slot);                       /* @routine 0A9E:072 SetWorkD3_0A9E */
void stage6_fall_frame_then_land(unsigned slot);                /* @routine 0A9E:0D5 FallFrameThenLand0A9E */
void stage6_state_6_when_hit_bit_7(unsigned slot);              /* @routine 0A9E:118 State6WhenHitBit7_0A9E */
void stage6_kind_2c_land_then_state_on(unsigned slot);             /* @routine 0A9E:134 LandThenStateOn0A9E */
FrameStep stage6_face_player_play_list(unsigned slot, unsigned list);   /* @routine 0A9E:16E FacePlayerPlayList0A9E: `list` 0 to 3 (the original passed it doubled) */
void stage6_land_then_substate_on(unsigned slot);               /* @routine 0A9E:2F9 LandThenSubstateOn0A9E */
void stage6_burst_into_six_kind_2e(unsigned slot);              /* @routine 0A9E:31A BurstIntoSixKind2E0A9E */
void stage6_kind_2d_fly_list_with_gravity(unsigned slot);          /* @routine 0A9E:3E0 FlyListWithGravity0A9E */
bool stage6_contact_box_14_by_20(unsigned slot);                /* @routine 0A9E:46E ContactBox14By20_0A9E */
void stage6_state_4_when_hit_bit_7(unsigned slot);              /* @routine 0A9E:479 State4WhenHitBit7_0A9E */
bool stage6_skip_frame_when_slowed(unsigned slot);              /* @routine 0A9E:493 SkipFrameWhenSlowed0A9E: true when time slowed skips this frame */
void stage6_play_alternate_list_then_state_1(unsigned slot);    /* @routine 0A9E:64F PlayAlternateListThenState1_0A9E */
void stage6_pick_move_at_random(unsigned slot);                 /* @routine 0A9E:69E PickMoveAtRandom0A9E */
void stage6_throw_picked_kind(unsigned slot);                  /* @routine 0A9E:704 ThrowKindByWorkI0A9E */
void stage6_play_list_by_work_ij(unsigned slot);           /* @routine 0A9E:749 PlayListByWorkIJ0A9E */
void stage6_stand_in_state_1(unsigned slot);                    /* @routine 0A9E:796 StandInState1_0A9E */
void stage6_renumber_kind_30_then_clear(unsigned slot);         /* @routine 0A9E:7AB RenumberKind30ThenClear0A9E */

/* 0A9F: the flames, the walker kind $34, the boss's states. */
void stage6_set_flight_and_spawn_kind_33(unsigned slot);        /* @routine 0A9F:028 SetFlightAndSpawnKind33_0A9F */
void stage6_wait_then_arm_follow_y(unsigned slot);              /* @routine 0A9F:085 WaitThenArmFollowY0A9F */
void stage6_follow_parent_y_or_clear(unsigned slot);            /* @routine 0A9F:0A0 FollowParentYOrClear0A9F */
void stage6_play_list_move_fall(unsigned slot);                 /* @routine 0A9F:0B4 PlayListMoveFall0A9F */
void stage6_move_and_spawn_kind_33(unsigned slot);              /* @routine 0A9F:10E MoveAndSpawnKind33_0A9F */
void stage6_play_boxed_list_then_clear(unsigned slot);          /* @routine 0A9F:15D PlayBoxedListThenClear0A9F */
void stage6_carry_held_slot(unsigned slot);                /* @routine 0A9F:24D CarrySlotInWorkE0A9F */
void stage6_random_work_d_on_zero_g(unsigned slot);             /* @routine 0A9F:2C0 RandomWorkDOnZeroG0A9F */
void stage6_spawn_drop_by_field_93(unsigned slot);              /* @routine 0A9F:2FF SpawnDropByField93_0A9F */
void stage6_land_then_state_on(unsigned slot);             /* @routine 0A9F:337 LandThenStateOn0A9F */
void stage6_play_face_then_walk(unsigned slot);                 /* @routine 0A9F:342 PlayFaceThenWalk0A9F */
void stage6_walk_until_edge(unsigned slot);                     /* @routine 0A9F:358 WalkUntilEdge0A9F */
void stage6_jump_at_random_then_land(unsigned slot);            /* @routine 0A9F:3C3 JumpAtRandomThenLand0A9F */
void stage6_play_list_until_landed(unsigned slot);              /* @routine 0A9F:40A PlayListUntilLanded0A9F */
void stage6_walk_right_counted(unsigned slot);                  /* @routine 0A9F:436 WalkRightCounted0A9F */
void stage6_kind_34_play_list_then_rise(unsigned slot);             /* @routine 0A9F:4B2 PlayListThenRise0A9F_4B2 */
void stage6_fly_list_then_spawn_kind_35(unsigned slot);         /* @routine 0A9F:4D7 FlyListThenSpawnKind35_0A9F */
void stage6_play_list_move_y_clear(unsigned slot);              /* @routine 0A9F:506 PlayListMoveYClear0A9F */
void stage6_move_y_clear_at_fe(unsigned slot);                  /* @routine 0A9F:511 MoveYClearAtFE0A9F */
void stage6_face_player_every_16(unsigned slot);                /* @routine 0A9F:57F FacePlayerEvery16_0A9F */
void stage6_state_8_when_hit(unsigned slot);                    /* @routine 0A9F:5D2 State8WhenHit0A9F */
void stage6_start_parts_hold_doors(unsigned slot);              /* @routine 0A9F:621 StartPartsHoldDoors0A9F */
void stage6_state_on_when_near_60(unsigned slot);               /* @routine 0A9F:647 StateOnWhenNear60_0A9F */
void stage6_kind_36_play_list_then_rise(unsigned slot);             /* @routine 0A9F:652 PlayListThenRise0A9F_652 */
void stage6_land_sound_arm(unsigned slot);                      /* @routine 0A9F:67E LandSoundArm0A9F */
void stage6_bounce_by_list_step(unsigned slot);                 /* @routine 0A9F:6AC BounceByListStep0A9F */
void stage6_bounce_at_walls_height_f(unsigned slot);            /* @routine 0A9F:6C2 BounceAtWallsHeightF0A9F */
void stage6_throw_kind_38_at_frame_c3(unsigned slot);           /* @routine 0A9F:750 ThrowKind38AtFrameC3_0A9F */
void stage6_next_round_to_state_4(unsigned slot);               /* @routine 0A9F:78D NextRoundToState4_0A9F */
void stage6_sound_a5_then_substate_on(unsigned slot);           /* @routine 0A9F:7B1 SoundA5ThenSubstateOn0A9F */
void stage6_leap_by_facing_with_sound(unsigned slot);           /* @routine 0A9F:7FE LeapByFacingWithSound0A9F */

/* 0AA0: the boss's states, the hand, the wipe. */
void stage6_wait_fall_land(unsigned slot);                      /* @routine 0AA0:022 WaitFallLand0AA0 */
void stage6_play_list_then_next_round(unsigned slot);           /* @routine 0AA0:085 PlayListThenNextRound0AA0 */
void stage6_quarter_work_e_then_state_5(unsigned slot);           /* @routine 0AA0:0BB QuarterWorkEThenState5_0AA0 */
void stage6_land_then_wipe(unsigned slot);                      /* @routine 0AA0:0ED LandThenWipe0AA0 */
void stage6_wipe_step_then_open_doors(unsigned slot);           /* @routine 0AA0:126 WipeStepThenOpenDoors0AA0 */
void stage6_kind_38_fly_list_with_gravity(unsigned slot);          /* @routine 0AA0:191 FlyListWithGravity0AA0 */
void stage6_follow_two_back_or_hand_off(unsigned slot);         /* @routine 0AA0:2B4 FollowTwoBackOrHandOff0AA0 */
void stage6_bounce_to_rest(unsigned slot);                      /* @routine 0AA0:357 BounceToRest0AA0 */
void stage6_wipe_vram_blocks(uint8_t step);                     /* @routine 0AA0:394 WipeVramBlocks0AA0 */
void stage6_play_list_then_arm(unsigned slot);                  /* @routine 0AA0:506 PlayListThenArm0AA0 */
void stage6_turn_toward_player_speed_up(unsigned slot);         /* @routine 0AA0:52D TurnTowardPlayerSpeedUp0AA0 */
void stage6_back_away_from_player(unsigned slot);               /* @routine 0AA0:592 BackAwayFromPlayer0AA0 */

/* ---- common routines of other overlays this part calls ---- */

/* ---- part B: the routines of the overlay's other record files (stage06_more_c.c, enemies_stage0a_temp.c, leaf_c.c, ...) this part calls ---- */
void stage6_hop_and_settle(unsigned slot);                      /* @routine 0A9E:4C3 HopAndSettle */
void stage6_set_hitbox_by_frame(unsigned slot);                 /* @routine 0A9E:51B SetHitboxByFrame */
void stage6_drift_with_scroll_speed(unsigned slot);             /* @routine 0A9A:794 DriftWithScrollSpeed0A9A */
void stage6_mark_and_sound_ab(unsigned slot);                   /* @routine 0A9C:46C MarkAndSoundAB0A9C */
void stage6_flip_below_row_50_at_right(unsigned slot);          /* @routine 0A9D:737 FlipBelowRow50AtRight0A9D */
void stage6_hit_box_from_frame_92(unsigned slot);                /* @routine 0A9F:197 HitBoxByFrame0A9F_197 */
void stage6_state_4_when_hit_twice(unsigned slot);              /* @routine 0AA0:4DC State4WhenHitTwice0AA0 */
void stage6_wait_for_slot_then_find(unsigned slot);             /* @routine 0A9C:118 WaitForSlotThenFind0A9C */
void stage6_face_player_then_choose(unsigned slot);             /* @routine 0A9D:7EC FacePlayerThenChoose0A9D */
void stage6_set_speed_by_facing_and_step(unsigned slot);        /* @routine 0A9E:07E SetSpeedByFacingAndStep0A9E */
void stage6_set_work_d4(unsigned slot);                         /* @routine 0A9E:078 SetWorkD4_0A9E */
void stage6_load_wait_and_clear_work(unsigned slot);            /* @routine 0A9E:125 LoadWaitAndClearWork0A9E */
void stage6_approach_until_near(unsigned slot);                 /* @routine 0A9E:13F ApproachUntilNear0A9E */
void stage6_back_away_until_far(unsigned slot);                 /* @routine 0A9E:22C BackAwayUntilFar0A9E */
void stage6_attack_list_spawn_2d(unsigned slot);                /* @routine 0A9E:248 AttackListSpawn2D0A9E */
void stage6_kind_2c_run_by_substate(unsigned slot);                 /* @routine 0A9E:297 RunBySubstate0A9E_297 */
void stage6_start_knife_thrower(unsigned slot);                 /* @routine 0A9E:53F StartKnifeThrower */
void stage6_count_both_waits(unsigned slot);                    /* @routine 0A9E:5EE CountBothWaits */
void stage6_kind_30_run_by_substate(unsigned slot);                 /* @routine 0A9E:684 RunBySubstate0A9E_684 */
void stage6_state_on_at_column(unsigned slot);                  /* @routine 0AA0:4F3 StateOnAtColumn0AA0 */

/* A state, substate or kind past its table: prints the routine, the value and the table's entry count to stderr and exits. */
void stage6_past_the_table(const char *routine, unsigned value, unsigned limit);

#endif
