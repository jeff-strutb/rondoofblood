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
#define KNOCK_FORWARD(o) (OBJECT_OWN(PlayerOwn, o)->knock_forward)

/* ---- globals her code uses, by their use (state.h names them by address-function) ---- */
#define JUMP_START_Y g.jump_start_y             /* PlayerJumpStartYLo/Hi: her Y on the map when the jump started */
#define FEET_ON_MARK g.feet_on_mark             /* PlayerFeetOnMark: 1 when one of her three columns 4 rows below reads bit 2 */
#define CRASH_KIND g.crash_kind                 /* zCrashKind: her item crash's kind less $0D */
#define CRASH_PHASE g.crash_phase               /* zCrashPhase */
#define CRASH_WAIT g.crash_meeting              /* zFieldD2: cleared when the crash starts; its phases wait on it, its objects set it */
#define BURST_COUNT g.hit_slot                  /* zBurstCount: MariaStart9AObjects's use of zHitSlot: $9A objects started */
#define CLIMB_STEP_BEFORE g.richter_object      /* zClimbStepBefore: MariaClimbMove's use of zRichterObject: the step before the tick */

/* ---- the columns her companions and objects (slots 1 to 15) use for what their kinds keep ---- */
#define OBJECT_ANIMATION(o) ANIMATION(o)       /* OBJ_ANIMATION: the animation of an object of hers (MariaObjectAnimations) */
#define OBJECT_ANIMATION_AT(o) ((o)->scroll_band) /* OBJ_ANIMATION_AT: its step in the list */
#define OBJECT_ANIMATION_TIMER(o) ((o)->hurt_timer) /* OBJ_HURT_TIMER: frames left on the step */
#define OBJECT_WALL_TURNS(o) (MARIA_OBJECT_OWN(o)->wall_turns)
#define OBJECT_ATTACK_SLOT(o) (MARIA_OBJECT_OWN(o)->attack_slot)
#define OBJECT_ATTACK_POWER(o) (object_hit_own(o)->hit_kind)       /* an attack object: the hit it gives the object it reports on */
#define OBJECT_ATTACK_SIDE(o) (object_hit_own(o)->strike_report)   /* an attack object: which side its hit report counts, 1 or 2 */
#define OBJECT_DISSOLVE_PHASE(o) (OBJECT_OWN(PlayerOwn, o)->death_progress) /* her dissolve: the phase 0 to 63 */
#define OBJECT_DISSOLVE_CLOCK(o) (OBJECT_OWN(PlayerOwn, o)->death_count)    /* her dissolve: the count whose low bits say which frames dissolve */

/* ---- wanted from n-object (object/object.h): the declarations player_internal.h makes are Maria's too ---- */

#endif
