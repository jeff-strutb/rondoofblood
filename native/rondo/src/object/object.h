/*
 * object.h: the object system's core, shared by every area that has objects (the stages' enemies, bosses and items,
 * Richter and Maria, the scenes' objects). An object is a slot of g.objects[] (state.h `Object`); a slot is an
 * `unsigned` index. The slots below OBJECT_FIRST_ENEMY belong to the player and what travels with it.
 * Written from src/rondo/object (lifecycle.c, motion.c, spawn.c).
 *
 * Routines of other areas this core calls, or that call it, are listed under "wanted" in their owner's header.
 */
#ifndef RONDO_OBJECT_H
#define RONDO_OBJECT_H

#include <stdbool.h>
#include <stdint.h>

#include "data/object_tables.h"
#include "object/object_own.h"
#include "system/state.h"
#include "system/wait.h"

#define OBJECT_FIRST_ENEMY 0x10u        /* the first slot the loop runs and the first ClearEnemySlots empties */
#define OBJECT_END_ENEMY 0x54u          /* one past the last slot ClearEnemySlots empties */
#define OBJECT_END 0x58u                /* one past the last slot the loop runs (OBJECT_SLOTS) */

/* The whole pixel of an object's position (16 bits: the position's bits 8 to 23), and setting it with the fraction kept. */
static inline uint16_t object_px_x(const Object *o) { return (uint16_t)(o->x >> 8); }
static inline uint16_t object_px_y(const Object *o) { return (uint16_t)(o->y >> 8); }
static inline void object_set_px_x(Object *o, uint16_t pixel) { o->x = (uint32_t)pixel << 8 | (o->x & 0xFFu); }
static inline void object_set_px_y(Object *o, uint16_t pixel) { o->y = (uint32_t)pixel << 8 | (o->y & 0xFFu); }

/* The bytes of an object's pixel, as the original's routines read and write them: the low byte alone (a write of it leaves
   the screen it lies on, the pixel's high byte, as it was: no carry or borrow reaches it). object_px_x and object_px_y give the
   whole pixel. */
static inline uint8_t object_x_low(const Object *o) { return (uint8_t)(o->x >> 8); }
static inline uint8_t object_y_low(const Object *o) { return (uint8_t)(o->y >> 8); }
static inline uint8_t object_x_screen(const Object *o) { return (uint8_t)(o->x >> 16); }
static inline uint8_t object_y_screen(const Object *o) { return (uint8_t)(o->y >> 16); }
static inline void object_set_x_low(Object *o, uint8_t low) { o->x = (o->x & ~0xFF00u) | (uint32_t)low << 8; }
static inline void object_set_y_low(Object *o, uint8_t low) { o->y = (o->y & ~0xFF00u) | (uint32_t)low << 8; }

/* Writes the high byte of an object's speed (8.8) alone, as the original does: the fraction stays. */
static inline void object_set_vx_high(Object *o, uint8_t high) { o->vx = (int16_t)((uint16_t)(o->vx & 0xFF) | (uint16_t)high << 8); }
static inline void object_set_vy_high(Object *o, uint8_t high) { o->vy = (int16_t)((uint16_t)(o->vy & 0xFF) | (uint16_t)high << 8); }

/* Writes the low byte of an object's speed (the fraction) alone: the high byte (the whole part) stays. */
static inline void object_set_vx_low(Object *o, uint8_t low) { o->vx = (int16_t)((uint16_t)(o->vx & ~0xFF) | low); }
static inline void object_set_vy_low(Object *o, uint8_t low) { o->vy = (int16_t)((uint16_t)(o->vy & ~0xFF) | low); }

/* An object's pixel low byte moved by `delta` alone, as the original's byte INC and DEC did: it wraps with no carry or borrow into
   the screen byte. */
static inline void object_add_x_low(Object *o, int delta) { object_set_x_low(o, (uint8_t)(object_x_low(o) + delta)); }
static inline void object_add_y_low(Object *o, int delta) { object_set_y_low(o, (uint8_t)(object_y_low(o) + delta)); }

/* Writes the screen of an object's X, the pixel's high byte, alone: the low byte and the fraction stay. */
static inline void object_set_x_screen(Object *o, uint8_t screen) { o->x = (o->x & ~0xFF0000u) | (uint32_t)screen << 16; }

/*
 * @routine 093D:016 HalveVelocity093D
 * WHAT IT DOES: Halves both speeds, keeping their signs (stage 4's walkers and stage 5's kinds both do it).
 */
static inline void object_halve_velocity(Object *o)
{
    o->vx = (int16_t)(o->vx >> 1);
    o->vy = (int16_t)(o->vy >> 1);
}

/* A 16-bit value from two table bytes, high and low (the tables of the kinds give speeds, places and counts so), and from a table's
   two bytes, low first. */
static inline uint16_t object_word(uint8_t high, uint8_t low) { return (uint16_t)(high << 8 | low); }
static inline uint16_t object_table_word(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

/* An object's Y speed pulled down by `pull` (8.8): at `top` pixels a frame or more going down, the fraction is dropped. */
static inline void object_pull_down(Object *o, uint16_t pull, int top)
{
    o->vy = (int16_t)(o->vy + pull);
    if (o->vy >= top * 0x100)
        o->vy = (int16_t)(o->vy & ~0xFF);
}

/* The hit tests' places in an object's own state, which they write whatever the kind (the original's columns $3828, $3880 and
   $38D8): on an object that hits (the player's attacks, the enemies' shots), the kind of hit it gives (from 1; 0 none); on the
   object hit, the slot of the object whose hit test found it; on an attack object, the side its hit report counts (1 or 2), which
   the stage's hit handler then turns into what it made of the strike (1 hit, 2 deflected). A kind that keeps its own state there
   shares those places with them. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[OWN_3828];
    uint8_t hit_kind;
    uint8_t hit_by_slot;
    uint8_t strike_report;
} ObjectHitOwn;
OBJECT_OWN_FITS(ObjectHitOwn);
static inline ObjectHitOwn *object_hit_own(Object *o) { return OBJECT_OWN(ObjectHitOwn, o); }

/* The fields by their use. */
#define ANIMATION(o) ((o)->animation)
#define HIT_KIND(o) (object_hit_own(o)->hit_kind)
#define HIT_BY_SLOT(o) (object_hit_own(o)->hit_by_slot)

/* What stepping an object's animation list did (StepObjectFrames). */
typedef enum FrameStep { FRAME_HELD, FRAME_CHANGED, FRAME_LIST_ENDED } FrameStep;

/* @routine 0046:1ED ClearObject, 0046:1E7 ClearObjectInY: empties a slot altogether, every field. */
void object_clear(unsigned slot);
/* @routine 0046:20B ClearObjectExceptPlace: empties a slot but leaves where it is (its identity, state, sprite set,
   frame and position stay; the rest, the facing and the attribute included, is zero). */
void object_clear_except_place(unsigned slot);
/* @routine 0046:28D ClearEnemySlots: empties the slots OBJECT_FIRST_ENEMY to OBJECT_END_ENEMY less one. */
void object_clear_enemies(void);

/* @routine 0045:61B ApplyVelocityX, 0045:5F6 ApplyVelocityY, 0045:5D2 ApplyVelocity: the 16.8 position moved by the
   8.8 velocity (sign extended). */
void object_apply_velocity_x(unsigned slot);
void object_apply_velocity_y(unsigned slot);
void object_apply_velocity(unsigned slot);
/* @routine 0047:3F6 ApplyGravityUnlimited, 0047:3ED ApplyGravity: $38/256 pixel a frame added to the Y speed (the second stops at 7). */
void object_apply_gravity_unlimited(unsigned slot);
void object_apply_gravity(unsigned slot);
/* @routine 0046:32D NegateVelocityX, 0046:343 NegateVelocityY: the velocity word replaced by its negative. */
void object_negate_velocity_x(unsigned slot);
void object_negate_velocity_y(unsigned slot);

/* @routine 0047:15F CopyObjectPlace, 0047:184 CopyObjectPlaceBack: the six position bytes of `from` into `to`. */
void object_copy_place(unsigned from, unsigned to);
/* @routine 0047:15C StartObjectAtPlace: a new object of `kind` in `to`, where `from` is. */
void object_start_at_place(uint8_t kind, unsigned from, unsigned to);

/* @routine 0047:18A StepObjectFrames: steps the object's animation along `list`, pairs of (frames to hold, frame)
   ended by a hold of 0; an ended list starts over from nothing. */
FrameStep object_step_frames(unsigned slot, const uint8_t *list);

/* @routine 0045:640 SetVelocityFromAngle: the object's velocity (8.8) along `angle` at `speed`. */
void object_set_velocity_from_angle(Object *o, uint8_t angle, uint16_t speed);

/* @routine 0047:3C8 FindFreeSlotFrom30, 0047:3DB FindFreeSlotFrom20, 0047:3DF FindFreeSlotFrom50: the first slot in
   [first, end) with no kind, emptied; -1 when there is none. The original's three ranges: 0x30-0x3F, 0x20-0x3F, 0x50-0x53. */
int object_find_free(unsigned first, unsigned end);

/* @routine 0047:0E6 LoadObjectRecord: starts the object of the kind already in the slot from the stage overlay's
   record for that kind, and moves it on one state. Returns the record's flag (bit 3 of its fourth byte). */
bool object_load_record(unsigned slot);
/* The start of most kinds: loads the record when the object has no state yet; true when it did (the object is new). */
bool object_load_if_new(unsigned slot);
bool object_load_then_record_event(unsigned slot);
bool object_load_then_frame_by_kind(unsigned slot);
void object_handler_nothing(void);
void stage_step_counters(void);


/* ---- the common items (items.c): the objects of the objects' overlay every stage carries ---- */
typedef void (*ItemHandler)(unsigned slot);
void item_enter_hurt_state_on_hit(unsigned slot);       /* @routine 0519:46A */
void item_set_blink_flash(unsigned slot);               /* @routine 0519:74E */
void item_animate_kind_88(unsigned slot);               /* @routine 0519:72C */
bool item_init_from_record(unsigned slot);              /* @routine 0519:482 */
void item_fall_and_bounce(unsigned slot);               /* @routine 0519:4BD */
void item_fall_until_floor(unsigned slot);              /* @routine 0519:519 */
void item_fall_then_wait(unsigned slot);                /* @routine 0519:508 */
void item_fall_then_clear(unsigned slot);               /* @routine 0519:53A */
void item_clear_on_landing(unsigned slot);              /* @routine 0519:49E */
void item_settle_on_landing(unsigned slot);             /* @routine 0519:7BE */
void item_land_then_wait(unsigned slot);                /* @routine 0519:7CE */
void item_land_then_clear(unsigned slot);               /* @routine 0519:7E6 */
void item_start_kind_from_character(unsigned slot);     /* @routine 0519:764 */
void item_change_kind_from_table(unsigned slot);        /* @routine 0519:5EF */
void item_collect_hearts(unsigned slot);                /* @routine 0519:58D */
void item_collect_score(unsigned slot);                 /* @routine 0519:5B4 */
void item_start_score_pickup(unsigned slot);            /* @routine 051A:1A8 */
void item_drop_off_screen(unsigned slot);               /* @routine 051A:180 */
void item_start_thrown(unsigned slot);                  /* @routine 051A:12E */
void item_fall_then_state(unsigned slot);               /* @routine 051A:1EB */
void item_clear_when_count_ends(unsigned slot);         /* @routine 051A:1FC */
void item_step_release_on_hit(unsigned slot);           /* @routine 0519:329 */
/* @routine 0519:703 RunObjectState: the common frame; `effect` is the stage's handler of state 5 (the item taken), `last` its
   handler of state 6. */
void item_run_state(unsigned slot, ItemHandler effect, ItemHandler last);
/* @routine 0519:449 HurtCheckThenJumpByState: the common states of a thing an enemy drops; `effect` is state 5's. */
void item_hurt_check_then_jump_by_state(unsigned slot, ItemHandler effect);
/* @routine 051A:190 JumpByStateTable051A190: the score marker (kind $9F): its start, its fall and its end. */
void item_score_marker(unsigned slot);
/* Stage 1's effects of an item taken, by the kind less $83 (the table at $A56B), and its handler of the state past it. */
void stage1_item_effect(unsigned slot);
void stage1_item_flash_end(unsigned slot);

/* ---- the ground (probe.c): what an object touches, and the movers built on it ---- */
#define PROBE_FLOOR 0x01u               /* the request bits and the answer's: floor, wall */
#define PROBE_WALL 0x02u
#define PROBE_FLOOR_PUSH 0x08u          /* request: lift the object out of the floor */
#define PROBE_SPIKES 0x10u              /* answer: deadly ground, which threw the object */
#define PROBE_WALL_PUSH 0x20u           /* request: push the object out of the wall */
typedef enum ProbeLook { PROBE_LOOK_PLAIN, PROBE_LOOK_ALT, PROBE_LOOK_FRONT_COLUMN } ProbeLook;
/* @routine 024F:5AB TerrainLookupB, 024F:60B TerrainLookupAltB: fills g.tile_hit, tile_depth_x and tile_depth_y from probe `probe`. */
void object_terrain_lookup(unsigned probe, unsigned slot, bool alt);
/* @routine 0047:1BC ProbeTerrain, 0047:282 ProbeTerrainAlt, 0047:295 ProbeTerrainFrontColumn: the answer's bits; `height` picks the probe. */
uint8_t object_probe_terrain(uint8_t request, unsigned slot, uint8_t height, ProbeLook look);
/* @routine 0047:32D MoveAndLand: bit 0 landed, bit 1 against a wall. */
unsigned object_move_and_land(unsigned slot, uint8_t height);
/* @routine 0047:367 StopOnLanding, 0047:375 StopOnLandingNoMove (move false), 0047:3AB StopOnLandingFrontColumn: bit 0 landed, bit 1 walled. */
unsigned object_stop_on_landing(unsigned slot, uint8_t height, bool move, bool front_column_only);
/* @routine 0940:320 MoveAgainstScrollBand0940 (object/stage5_e.c; stage 9's copy at $DD30): the object moved against its scroll
   band's movement this frame. */
void object_move_against_scroll_band(unsigned slot);
/* @routine 0A9A:33A BounceAtWalls (stage 6's and stage 8's overlays): moves along X and turns round at a ledge or a wall; `height`
   is the probe's height. True when it turned. (object/stage6_b_chain.c) */
bool object_bounce_at_walls(unsigned slot, uint8_t height);

/* ---- sensing the player (sense.c) ---- */
#define OBJECT_FAR_AWAY 0xFFu           /* the distance when either object is outside the first 256 pixels */
typedef struct ObjectDistance {
    uint8_t distance;                   /* |object - player| in pixels, or OBJECT_FAR_AWAY */
    bool far;                           /* either lies outside the first 256 pixels */
    bool further;                       /* the object's low position is not under the player's (valid when not far) */
} ObjectDistance;
/* @routine 0047:2CB DistanceXToPlayer, 0047:2E3 DistanceYToPlayer */
ObjectDistance object_distance_x(unsigned slot);
ObjectDistance object_distance_y(unsigned slot);
/* @routine 0047:2FB SideOfPlayer: bit 0 set when the object is left of the player, bit 1 when above. */
uint8_t object_side_of_player(unsigned slot);
/* @routine 072A:235 ContactWithPlayer (contact.c): the object as a block he stands on or is pushed by; true when he stands on its top. */
bool object_contact_with_player(unsigned slot, uint8_t width, uint8_t height);
/* @routine 0047:557 PlayerDistanceSum: the drop's roll (see sense.c). */
uint8_t object_player_distance_sum(unsigned slot, bool carry_in);

/* ---- hitboxes and hits (hit.c) ---- */
/* Where the hit object's hitbox centre lies (low bytes), as the hit test works it out for the handlers. */
typedef struct HitSpot {
    uint8_t x_low, y_low;
} HitSpot;
/* A hit handler: `object` was hit by the slot `hit` (of the other side). The handlers the stages' tables name by the
   hit's kind (the hitting slot's HIT_KIND, from 1). */
typedef void (*HitHandler)(unsigned object, unsigned hit, const HitSpot *spot);
/* @routine 024F:543 HitStoreHandler, 024F:568 HitReportHandler: the two handlers every stage's table has. */
void hit_store_handler(unsigned object, unsigned hit, const HitSpot *spot);
void hit_report_handler(unsigned object, unsigned hit, const HitSpot *spot);
/* @routine 024F:413 ComputeHitboxPositions */
void hitboxes_compute(void);
/* The handlers of the stage overlay's table (stage_hits.c), for hit_test_all and hit_test_object. */
HitHandler stage_hit_handler(uint8_t kind);
/* What the stage's play step calls: HitTestAllObjects with the stage overlay's handler table. Never waits. */
WaitRun objects_hit_tests(void);
/* @routine 024F:466 HitTestObject: `handler_of` gives the stage's handler for a hit kind (NULL: none). */
void hit_test_object(unsigned slot, HitHandler (*handler_of)(uint8_t kind));
/* @routine 024F:3F8 HitTestAllObjects */
void hit_test_all(HitHandler (*handler_of)(uint8_t kind));
/* @routine 0047:589 SoundIfOnFirstScreen */
void object_sound_if_on_first_screen(uint8_t command, unsigned slot);
/* @routine 0259:186 ObjectHit: the handler every enemy's state runs, with the object overlay's tables. */
void object_hit(unsigned slot, ObjectOverlay overlay);

/* ---- the loop (loop.c) ---- */
/* What differs between the original's copies of RunObjects: the overlay's tables and its dispatch by kind. `dispatch`
   runs one slot's code (the stage's kinds); it is called for slots whose kind is 0 after the hit handler cleared them,
   as the original's was, and must do nothing for them. */
typedef struct ObjectStage {
    ObjectOverlay overlay;
    void (*dispatch)(unsigned slot);
} ObjectStage;
/* @routine 0259:000 RunObjects (and its sixteen copies): runs every slot from OBJECT_FIRST_ENEMY once. */
void objects_run_with(const ObjectStage *stage);
/* What the stage frame calls: the loop with the stage chosen by objects_stage_set (the stage's overlay and its kinds). */
void objects_stage_set(const ObjectStage *stage);
/* What the stage load calls once its scenes are in: picks the stage's objects (stage 1 only so far). */
void objects_stage_bind(unsigned stage, bool secret);
WaitRun objects_run(void);   /* @routine 0259:000 RunObjects: never waits (WAIT_DONE) */

/* ---- stage 1 (stage1.c, stage1_kinds.c) ---- */
/* The stage 1 overlay's objects: its tables and its dispatch by kind. Give it to objects_stage_set. Kinds not converted yet
   print their number once on stderr and do nothing. */
extern const ObjectStage stage1_objects;
extern const ObjectStage stage2_objects;
extern const ObjectStage stage4_objects;
extern const ObjectStage stage8_objects;
extern const ObjectStage stage9_objects;
extern const ObjectStage stage10_objects;   /* zStage 10's main route: object/stage10.c */
extern const ObjectStage stage11_objects;   /* zStage 11's main route: object/stage11.c */
extern const ObjectStage stage12_objects;   /* zStage 12's main route: object/stage12.c */
extern const ObjectStage stage14_objects;   /* zStage 14's main route: object/stage14.c */
extern const ObjectStage stage16_objects;   /* zStage 16's main route: object/stage16.c */
extern const ObjectStage stage7_objects;
extern const ObjectStage stage6_objects;
extern const ObjectStage stage5_objects;   /* zStage 5: object/stage5.c */
extern const ObjectStage stage2s_objects;  /* zStage 2's secret route: object/stage2s.c */
extern const ObjectStage stage3s_objects;  /* zStage 3's secret route: object/stage3s.c */
extern const ObjectStage stage4s_objects;  /* zStage 4's secret route: object/stage4s.c */
extern const ObjectStage stage5s_objects;  /* zStage 5's secret route: object/stage5s.c */
extern const ObjectStage stage6s_objects;  /* zStage 6's secret route: object/stage6s.c */
extern const ObjectStage stage7s_objects;  /* zStage 7's secret route: object/stage7s.c */
extern const ObjectStage stage8s_objects;  /* zStage 8's secret route: object/stage8s.c */
extern const ObjectStage stage9s_objects;  /* zStage 9's secret route: object/stage9s.c */
extern const ObjectStage stage10s_objects;  /* zStage 10's secret route: object/stage10s.c */
extern const ObjectStage stage12s_objects;  /* zStage 12's secret route: object/stage12s.c */
extern const ObjectStage stage14s_objects;  /* zStage 14's secret route: object/stage14s.c */
void object_kind_20(unsigned slot);   /* @routine 025A:6FC ByState025AAEFC (the stage's sequence object) */
void object_kind_21(unsigned slot);   /* @routine 025B:148 LoadRecordPlaceByKind */
void object_kind_22(unsigned slot);   /* @routine 025B:1BC LoadRecordThenStepListByKind */
void object_kind_23(unsigned slot);   /* @routine 025B:229 LoadRecordSinkThenStepListByKind */
void object_kind_24(unsigned slot);   /* @routine 025B:1A1 LoadRecordThenSinkByF3520 */
void object_kind_25(unsigned slot);   /* @routine 025B:266 StateMachineWithSoundAndList */
void object_kind_26(unsigned slot);   /* @routine 025B:308 DriftRecordThenMoveWithJitter */
void object_kind_27(unsigned slot);   /* @routine 025B:471 BossFrameRoutines (stage 1's boss) */
void boss_substate(unsigned slot);    /* @routine 025C:068 JumpByPhaseTable025C068 (the boss's state $0B) */
void object_kind_28(unsigned slot);   /* @routine 025C:5F8 FollowObject19ThenStepListByMode */
void object_kind_2f(unsigned slot);   /* @routine 025D:040 LoadRecordFlashByNumberThenMoveOrClear */
void object_kind_30(unsigned slot);   /* @routine 025D:0C0 LoadRecordRandomLiftThenMoveOrClear */
void object_kind_2e(unsigned slot);   /* @routine 025A:6CF StartAtX120OrApplyVelocity */
void object_kind_31(unsigned slot);   /* @routine 025B:182 LoadRecordAtPlayerPlace */
void object_kind_29(unsigned slot);   /* @routine 025C:2C9 SoundWhenHurtThenByStateBADE (the boss's fireball) */
void object_kind_2a(unsigned slot);   /* @routine 025C:534 LoadRecordThrowByNumber (and states 1 and 2) */
void object_kind_debris(unsigned slot);   /* @routine 0519:36D StepFallingItem (kinds $9B on: what an enemy turns into) */
void object_kind_2c(unsigned slot);   /* @routine 025A:6BA LoadRecordOrCapPlayerX */
/* ---- the object stream (stream.c) ---- */
/* @routine 024E:25F SetUpStageObjects (its record part): the section's stream position, axis and event flags. */
void object_stream_section(unsigned section);
/* @routine 0046:53E StreamFullWalk: walks the stream across the screen and back, with the full-walk flag up. */
void object_stream_full_walk(void);
/* @routine 0046:62E StreamScrollStep: each frame, walks the stream at the screen edge the scroll moved toward. */
void object_stream_scroll_step(void);

/* ---- wanted: owned by system/ (n-kernel's progress and stock files); a stand-in in object/wanted.c names itself once
   on stderr until the owner implements it there and deletes the stand-in ---- */
/* @routine 0045:5A4 AddScoreWord: adds BCD points (up to 9999) to the score; true when the score crossed the mark that
   gives an extra life. */
bool score_add_word(uint16_t points);
/* @routine 0519:6EC GiveExtraLife: sound $52 and one more in the stock (decimal, at most 99), shown. */
void give_extra_life(void);
/* @routine 0046:319 RecordObjectEvent: when the object is one the save remembers (scroll_band bit 7), marks its event;
   true when it did. */
bool record_object_event(unsigned slot);
/* @routine 0046:323 RecordEvent: marks the event in the saved event flags. */
void record_event(uint8_t event);
/* @routine 024E:798 SpawnStageObjectsRows34: the stage start's second pair of rows (3 and 4) put in their slots, the two anchor
   objects set to move; the core owns it. */
void stage_spawn_rows_34(void);

#endif
