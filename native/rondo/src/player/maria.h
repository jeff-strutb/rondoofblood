/*
 * maria.h: Maria, as the stage and the object system call her (docs/rondo/native/STAGE1.md section 4; the twin of player.h).
 *
 * The original ran Maria as an overlay of her own at $A000, entered through the same table of jumps as Richter's. Each entry
 * is a function here. Slot 0 of g.objects is Maria; slots 1 and 2 are her companions and slots 3 to 15 her items and effects
 * (maria_objects*.c). The stage's flow picks her or Richter by g.character; that choice is the integrator's, not made here.
 *
 * Each declaration names the area that writes it (A state, B air, C hurt, D objects, E1/E2 twins of Richter's routines).
 * These fifteen are the only declarations of the table's entries: the owners' headers include this one and do not declare
 * them again. A routine of the same name that takes a slot is another function with its own name (see
 * maria_object_move_by_velocity in maria_e2.h).
 */
#ifndef RONDO_MARIA_H
#define RONDO_MARIA_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object.h"
#include "player/player_terrain.h"
#include "system/state.h"
#include "system/wait.h"

/* ---- the own state of her objects that several of their kinds share ---- */
/* A flying or falling object of hers: the angle its velocity is set along (items 3 and 8, kinds 15, 16 and 19), the speed (8.8)
   items 3 and 8 fly along it at, and the pull (8.8) MariaObjectFallCapped adds to its Y speed each frame. */
typedef OBJECT_OWN_VIEW {
    uint8_t fly_angle;
    uint16_t fly_speed;
    uint8_t unused;
    uint16_t fall_pull;
} MariaFlight;
OBJECT_OWN_FITS(MariaFlight);
/* Kinds 15 and 16 (the swoop): the same angle, and the speed (8.8) they swoop at one place on from items 3's and 8's. */
typedef OBJECT_OWN_VIEW {
    uint8_t fly_angle;
    uint8_t unused;
    uint16_t swoop_speed;
} MariaSwoop;
OBJECT_OWN_FITS(MariaSwoop);
#define OBJECT_FLY_ANGLE(o) (OBJECT_OWN(MariaFlight, o)->fly_angle)

/* The one-byte own state of her other objects, by kind. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t wall_turns;             /* kind 2: the turns left at walls; at 0 it goes to state 4 instead of 3 */
        uint8_t piece_next;             /* crash kind 0: its next piece's slot less 6 (0 to 8) */
        uint8_t kept_y;                 /* crash kind 1: her Y when it started (kept, not read again) */
        uint8_t attack_slot;            /* item 7's part: the slot of the attack's object it follows */
        uint8_t spawned;                /* kind 17: 0 until it has made kind 23 */
        uint8_t burst_value;            /* a burst piece (kind $9A): the value it is given */
        uint8_t companion_rows;         /* her companions: rows */
        uint8_t item4_tiles_done;       /* item 4: the tiles done */
    };
    union {
        uint8_t held_x_offset;          /* kind 12 (item 4's extra): her X less its own while caught above her */
        uint8_t piece_place;            /* crash kind 0: its next piece's place in the places table (0 to 15) */
        uint8_t kept_x;                 /* crash kind 1: her X when it started (kept, not read again) */
        uint8_t burst_number;           /* a burst piece: its number */
        uint8_t companion_index;        /* her companions: the index */
    };
    uint8_t unused[OWN_3670 - OWN_3568];
    uint8_t rain_count;                 /* kind 15: the kind 11 pieces it has dropped (its low three bits pick the next place) */
} MariaObjectOwn;
OBJECT_OWN_FITS(MariaObjectOwn);
#define MARIA_OBJECT_OWN(o) OBJECT_OWN(MariaObjectOwn, o)

static inline uint16_t object_fly_speed(Object *o) { return OBJECT_OWN(MariaFlight, o)->fly_speed; }
static inline void object_set_fly_speed(Object *o, uint16_t speed) { OBJECT_OWN(MariaFlight, o)->fly_speed = speed; }
static inline uint16_t object_swoop_speed(Object *o) { return OBJECT_OWN(MariaSwoop, o)->swoop_speed; }
static inline void object_set_swoop_speed(Object *o, uint16_t speed) { OBJECT_OWN(MariaSwoop, o)->swoop_speed = speed; }
static inline uint16_t object_fall_pull(Object *o) { return OBJECT_OWN(MariaFlight, o)->fall_pull; }
static inline void object_set_fall_pull(Object *o, uint16_t pull) { OBJECT_OWN(MariaFlight, o)->fall_pull = pull; }

/* ---- the table of jumps at the overlay's start ($A000 to $A02A), in order ---- */
/* @routine 01DD:000 MariaVecFrame ($A000, MariaFrame at $A050; StagePlayerFrame): one frame of Maria: the pad, the hit gate, the
   state's handler, the animation and the hitbox. Her movement is made later in the frame, by the camera. Area A. */
WaitRun maria_frame(void);
/* @routine 01DD:003 MariaVecStart ($A003, MariaStart at $A12A): starts her by g.stage_start (new run, health, stand, clear). Area A. */
void maria_start(void);
/* @routine 01DD:006 MariaVecApplyMove ($A006, MariaReadColumns): re-reads her columns after the camera moved her. Area E2. */
void maria_read_columns(void);
/* @routine 01DD:009 MariaVecRunObjects ($A009, MariaRunObjects at $C724; StagePlayerObjects): one frame of her objects,
   companions in slots 1 and 2 and the rest in slots 3 to 15 by kind. Area D1. */
WaitRun maria_run_objects(void);
/* @routine 01DD:00C MariaVecDeathLeap ($A00C, MariaDeathLeap at $C484): the death leap: slots 1 to 15 cleared, sounds and scripts
   started, the leap's speed by her facing, the leap animation. Area C. */
void maria_death_leap(void);
/* @routine 01DD:00F MariaVecDeathObjects ($A00F, MariaDeathObjects at $C39F): one frame of her death's objects. Area C. */
void maria_death_objects(void);
/* @routine 01DD:012 MariaVecAnimationSound ($A012, MariaAnimationSound at $A160): starts the sound list of the animation's frame
   when the frame changed. Area A. */
void maria_animation_sound(void);
/* @routine 01DD:015 MariaVecClearObjectsBut ($A015, MariaClearObjectsBut at $C4BE): slots 1 to 15 emptied except a kind 4 object and a kind $0C
   object in state 2 (item 4's); time back to normal, the pad's forced presses off. Area D1. */
void maria_clear_objects_but(void);
/* @routine 01DD:018 MariaVecSetAnimation ($A018, MariaSetAnimation at $B9A2): starts an animation from its first step. Area E1. */
void maria_set_animation(uint8_t animation);
/* @routine 01DD:01B MariaVecAnimationTick ($A01B, MariaAnimationTick at $B990): counts the frame on show down, moving on to the
   next step. False when stopped. Area E1. */
bool maria_animation_tick(void);
/* @routine 01DD:01E MariaVecObjectApplyVelocity ($A01E, MariaObjectApplyVelocity at $C361): moves Maria (slot 0, as the stage's
   flow calls it) by her velocity, Y then X: maria_object_move_by_velocity(PLAYER_SLOT). Area E2. */
void maria_object_apply_velocity(void);
/* @routine 01DD:021 MariaVecWall ($A021, MariaWall at $BE8A): does she run into a wall on `side` (0 right, 1 left): the camera's
   probe, with the contract of player_wall (player_terrain.h). Area E2. */
PlayerWallProbe maria_wall(uint8_t side);
/* @routine 01DD:024 MariaVecFloor ($A024, MariaFloor at $BEE5): the camera's floor probe, with the contract of player_floor. Area E2. */
bool maria_floor(void);
/* @routine 01DD:027 MariaVecApplyMoveAndPush ($A027, MariaApplyMoveAndPush at $A02A; the play step's last call): re-reads her
   columns and lets a push on the floor lift her. Area E1. */
WaitRun maria_apply_move_and_push(void);

#endif
