/*
 * maria_internal.h: what the files of player/ that are Maria's share with each other and with nobody else.
 *
 * Maria is object 0 of g.objects, as Richter is: the stage runs one character's overlay at a time. Her routines use the same
 * columns of the player's slot for the same things as his (animation, step of the animation, state, step, the hit's
 * bookkeeping), so player_internal.h's names for the slot's columns hold for her and are taken from there; this file adds what
 * is hers: her states, her use of the slot's columns that are not his, the names of the columns her companions and objects
 * (slots 1 to 15) use for what their kinds keep, and the globals her code uses that state.h names by function.
 *
 * Including this header includes player_internal.h: ANIMATION, ANIMATION_AT, ANIMATION_TIMER, SUBSTATE, HIT_TIMER, HIT_DAMAGE,
 * CRASH_TIMER, FALL_DRIFT_DELAY, PAD_FORCE_FRAMES, PAD_FORCED, STATE_BEFORE_HIT, STEP_BEFORE_HIT, HIT_FRAMES, KNOCK_RIGHT,
 * HIT_BY_SLOT, ITEM_IN_HAND, HEARTS and the pad bits (PAD_*). Its PlayerState enum is Richter's: Maria's is MariaState below.
 */
#ifndef RONDO_MARIA_INTERNAL_H
#define RONDO_MARIA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/maria_tables.h"
#include "player/maria.h"
#include "player/player_internal.h"
#include "system/state.h"

/* ---- her states (OBJ_STATE of slot 0; MariaStateHandlers at $A2E3 maps each to its routine) ---- */
typedef enum MariaState {
    MARIA_STATE_STAND = 0,              /* MariaStateStand: standing, her attack, the item crash */
    MARIA_STATE_WALK = 1,               /* MariaStateWalk */
    MARIA_STATE_CROUCH = 2,             /* MariaStateCrouch */
    MARIA_STATE_JUMP = 3,               /* MariaStateJump: in the air */
    MARIA_STATE_FALL = 4,               /* MariaStateFall */
    MARIA_STATE_CLIMB_LOW_EDGE = 5,     /* MariaStateClimbLow, holding a low ledge's edge */
    MARIA_STATE_CLIMB_LOW_OPEN = 6,     /* MariaStateClimbLow, the other way */
    MARIA_STATE_CLIMB_HIGH_EDGE = 7,    /* MariaStateClimbHigh */
    MARIA_STATE_CLIMB_HIGH_OPEN = 8,    /* MariaStateClimbHigh, the other way */
    MARIA_STATE_HURT = 9,               /* MariaStateHurt (the record's STATE_HIT; also used while she dies) */
    MARIA_STATE_LANDED = 10,            /* MariaStateLanded */
    MARIA_STATE_JUMP_B = 11,            /* the jump's handler again (MariaStateJump) */
    MARIA_STATE_JUMP_C = 12,            /* the jump's handler again */
    MARIA_STATE_SLIDE_HELD = 13,        /* MariaStateSlideHeld */
    MARIA_STATE_SLIDE_AIR = 14,         /* MariaStateSlideAir */
    MARIA_STATE_SLIDE = 15,             /* MariaStateSlide */
    MARIA_STATE_ITEM4 = 16,             /* MariaStateItem4: item 4's throw (the record's STATE_ITEM4) */
    MARIA_STATE_SEQUENCE = 17,          /* MariaStateSequence ($B8EA) */
    MARIA_STATES = 18
} MariaState;

/* Her object (slot 0), the same slot as Richter's. */
static inline Object *maria(void)
{
    return &g.objects[PLAYER_SLOT];
}

/* ---- her use of the slot's columns that Richter's code does not use ---- */
#define KNOCK_FORWARD(o) ((o)->work_m)          /* OBJ_KNOCK_FORWARD: 1 when the hit knocks her the way she faces (added to her hurt animations) */

/* ---- globals her code uses, by their use (state.h names them by address-function) ---- */
#define JUMP_START_Y g.jump_start_y             /* PlayerJumpStartYLo/Hi: her Y on the map when the jump started */
#define FEET_ON_MARK g.feet_on_mark             /* PlayerFeetOnMark: 1 when one of her three columns 4 rows below reads bit 2 */
#define CRASH_KIND g.crash_kind                 /* zCrashKind: her item crash's kind less $0D */
#define CRASH_PHASE g.crash_phase               /* zCrashPhase */
#define CRASH_WAIT g.crash_field_d2             /* zFieldD2: cleared when the crash starts; its phases wait on it, its objects set it */
#define BURST_COUNT g.hit_slot                  /* zBurstCount: MariaStart9AObjects's use of zHitSlot: $9A objects started */
#define CLIMB_STEP_BEFORE g.richter_object      /* zClimbStepBefore: MariaClimbMove's use of zRichterObject: the step before the tick */

/* ---- the columns her companions and objects (slots 1 to 15) use for what their kinds keep ---- */
#define OBJECT_ANIMATION(o) ((o)->work_a)       /* OBJ_ANIMATION: the animation of an object of hers (MariaObjectAnimations) */
#define OBJECT_ANIMATION_AT(o) ((o)->scroll_band) /* OBJ_ANIMATION_AT: its step in the list */
#define OBJECT_ANIMATION_TIMER(o) ((o)->hurt_timer) /* OBJ_HURT_TIMER: frames left on the step */
#define OBJECT_FLY_ANGLE(o) ((o)->work_d)       /* items 3 and 8: the angle the velocity is set along */
#define OBJECT_FLY_SPEED_LO(o) ((o)->work_e)    /* item 3: the speed's low byte for SetVelocityFromAngle */
#define OBJECT_FLY_SPEED_HI(o) ((o)->work_f)    /* item 3: its high byte */
#define OBJECT_WALL_TURNS(o) ((o)->work_d)      /* kind 2: the turns left at walls; at 0 it goes to state 4 instead of 3 */
#define OBJECT_HELD_X_OFFSET(o) ((o)->work_e)   /* kind 12 (item 4's extra): her X less its own while caught above her */
#define OBJECT_PIECE_NEXT(o) ((o)->work_d)      /* crash kind 0: its next piece's slot less 6 (0 to 8) */
#define OBJECT_PIECE_PLACE(o) ((o)->work_e)     /* crash kind 0: its next piece's place in MT_CRASH0_PIECE_PLACES (0 to 15) */
#define OBJECT_SWOOP_SPEED_LO(o) ((o)->work_f)  /* kinds 15 and 16: the speed's low byte for SetVelocityFromAngle */
#define OBJECT_SWOOP_SPEED_HI(o) ((o)->work_g)  /* kinds 15 and 16: the high byte */
#define OBJECT_RAIN_COUNT(o) ((o)->work_i)      /* kind 15: the kind 11 pieces it has dropped (its low three bits pick the next place) */
#define OBJECT_FALL_LO(o) ((o)->work_h)         /* an object's fall: the low byte added to its Y speed each frame (MariaObjectFallCapped) */
#define OBJECT_FALL_HI(o) ((o)->work_i)         /* the high byte of that acceleration */
#define OBJECT_ATTACK_POWER(o) ((o)->work_n)    /* an attack object: the hit it gives the object it reports on */
#define OBJECT_ATTACK_SIDE(o) ((o)->work_p)     /* an attack object: which side its hit report counts, 1 or 2 */
#define OBJECT_HIT_BY_SLOT(o) ((o)->work_o)     /* a hit object: the slot of the object whose hit test found it */
#define OBJECT_DISSOLVE_PHASE(o) ((o)->work_k)  /* a dissolving object: the phase 0 to 63 */
#define OBJECT_DISSOLVE_CLOCK(o) ((o)->work_j)  /* a dissolving object: the count whose low bits say which frames dissolve */

/* ---- wanted from n-object (object/object.h): the declarations player_internal.h makes are Maria's too ---- */

#endif
