/*
 * player_objects_internal.h: what the files of Richter's objects share (player_object_util.c holds the common routines).
 *
 * An object is a slot of g.objects, named by an `unsigned` index. Richter's objects are slots 1 to 15; slot 0 is Richter.
 * The record names columns by several uses; here they have the names of the use.
 */
#ifndef RONDO_PLAYER_OBJECTS_INTERNAL_H
#define RONDO_PLAYER_OBJECTS_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/player_object_tables.h"
#include "player/player_internal.h"
#include "player/player_objects.h"
#include "player/player_state.h"
#include "system/state.h"

/* ---- the object's columns by their use on Richter's objects ---- */
#define HIT_RESULT(o) (object_hit_own(o)->strike_report)       /* what the stage's hit handler made of its strike: 1 hit, 2 deflected */

/* The own state his objects share across their kinds. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t out_count;              /* charged by holding the attack (the whip and the thrown items): frames out, the charge's count */
        uint8_t struck;                 /* kind 7 (held out while he attacks): 1 once an enemy's striking hitbox tested it */
        uint8_t rise;                   /* the flash companions of slots 1 and 2 (kinds 1 and 2): frames it has risen */
    };
    uint8_t companion_place;            /* the flash companions: their place's index in the tables (bit 1 of the frame count, the slot less 1) */
    uint8_t charged;                    /* 1 once the pad's press has charged it */
    uint8_t quickened;                  /* 1 once its frame was made longer (player_object_quicken) */
} RichterObjectOwn;
OBJECT_OWN_FITS(RichterObjectOwn);
#define OUT_COUNT(o) (OBJECT_OWN(RichterObjectOwn, o)->out_count)
#define CHARGED(o) (OBJECT_OWN(RichterObjectOwn, o)->charged)
#define QUICKENED(o) (OBJECT_OWN(RichterObjectOwn, o)->quickened)
#define KIND7_STRUCK(o) (OBJECT_OWN(RichterObjectOwn, o)->struck)
#define COMPANION_RISE(o) (OBJECT_OWN(RichterObjectOwn, o)->rise)
#define COMPANION_PLACE(o) (OBJECT_OWN(RichterObjectOwn, o)->companion_place)
#define HIT_LANDED 1
#define HIT_DEFLECTED 2

enum {
    FIRST_OWN_SLOT = 1, END_OWN_SLOT = 16,          /* slots 1 to 15 */
    SLOT_WHIP = 3, SLOT_SPARK = 4,
    SLOT_FIRST_ENEMY = 0x10, SLOT_END_ENEMY = 0x58, /* the enemies' slots */
    SPRITE_SET_PLAYER_OBJECTS = 1,                  /* the sprite pattern set of the whip, the items and their effects */
    SPRITE_SET_COMPANION = 3,
    OBJECT_MARK = 0x10,                             /* bit 4 of OBJ_SPRITE_ATTR: the mark that flickers an object */
    STRIKING = 2,                                   /* OBJ_HITBOX_ON of an object that is striking (not merely hit-tested) */
    PLAYER_STEP_ATTACK = 1,                         /* the step of his states in which he attacks */
    SCRIPT_SLOT_EFFECTS = 3,                        /* the script slot the crashes' screen effects run in */
    SOUND_ITEM_DEFLECTED = 0x11
};

/* ---- shared routines (player_object_util.c) ---- */
/* The object's whole pixel, and setting it (the fraction stays). */
static inline uint16_t player_object_x(unsigned slot)
{
    return object_px_x(&g.objects[slot]);
}
static inline uint16_t player_object_y(unsigned slot)
{
    return object_px_y(&g.objects[slot]);
}
static inline void player_object_set_x(unsigned slot, uint16_t x)
{
    object_set_px_x(&g.objects[slot], x);
}
static inline void player_object_set_y(unsigned slot, uint16_t y)
{
    object_set_px_y(&g.objects[slot], y);
}
/* An object's speed set (8.8). */
static inline void player_object_set_vx(unsigned slot, uint16_t v)
{
    g.objects[slot].vx = (int16_t)v;
}
static inline void player_object_set_vy(unsigned slot, uint16_t v)
{
    g.objects[slot].vy = (int16_t)v;
}

/* @routine 01BD:238 RichterObjectMarkOn / 01BD:3EC RichterObjectMarkOff: sets / clears bit 4 of OBJ_SPRITE_ATTR. */
void player_object_mark_on(unsigned slot);
void player_object_mark_off(unsigned slot);
/* @routine 01BD:401 RichterObjectTake2FE8: gives an object Richter's sprite flip, doubled. */
void player_object_take_flip(unsigned slot);
/* @routine 01BD:3F8 RichterObjectFromPlayer: gives an object his facing and his sprite flip, doubled. */
void player_object_from_player(unsigned slot);
/* @routine 01BD:3F5 RichterObjectMarkThenFromPlayer: marks the object on, then as player_object_from_player. */
void player_object_mark_then_from_player(unsigned slot);
/* @routine 01BD:5C5 RichterObjectNextState: the object's state counted up. */
void player_object_next_state(unsigned slot);
/* @routine 01BD:47C RichterObjectQuicken: once, at its animation's step 6 while he has struck, lengthens the object's frame by
   4 and shortens his by one more. */
void player_object_quicken(unsigned slot);
/* @routine 01BD:49F RichterObjectFlash: while the object is charged, shows the flashing form of its frame (when it has one). */
void player_object_flash(unsigned slot);
/* @routine 01BD:4D1 RichterObjectCharge: charges the object, from its count of $0C on, when the way it faces is newly pressed. */
void player_object_charge(unsigned slot);
/* @routine 01BE:67B RichterObjectAtPlayer: puts the object at his place plus the signed offset (across turned round when the
   object faces left). */
void player_object_at_player(unsigned slot, int8_t across, int8_t down);
/* @routine 01BE:6BE RichterObjectAtPlayerPlace: puts the object exactly where he is. */
void player_object_at_player_place(unsigned slot);
/* @routine 01BE:6D2 RichterObjectToPoint: puts the object at the point (x, y). */
void player_object_to_point(unsigned slot, uint16_t x, uint16_t y);
/* @routine 01BD:00C RichterObjectAddXLow, 01BD:014 RichterObjectAddXHigh: the object's X moved by a word. */
void player_object_add_x(unsigned slot, uint16_t amount);
/* @routine 01BD:1CF RichterObjectFall (+6), 01BD:1E0 RichterObjectFallSlow (+3), 01BD:1D5 RichterObjectSetFall: the object's Y
   speed made larger by `pull`. */
void player_object_fall(unsigned slot, uint8_t pull);
/* @routine 01BD:637 RichterObjectFallCapped: the object's Y speed made larger by `pull`, held at $0700. */
void player_object_fall_capped(unsigned slot, uint8_t pull);
/* @routine 01BC:7FC RichterObjectStopX, 01BD:003 RichterObjectStop, 01BD:005 RichterObjectStopY */
void player_object_stop_x(unsigned slot);
void player_object_stop_y(unsigned slot);
void player_object_stop(unsigned slot);
/* @routine 01C0:51B RichterObjectHitboxOff: takes the object's hitbox away. */
void player_object_hitbox_off(unsigned slot);
/* @routine 01C0:52A RichterObjectHitboxFrom: gives the object hitbox number `hitbox` of the table. */
void player_object_hitbox_from(unsigned slot, uint8_t hitbox);
/* @routine 01C0:524 RichterObjectHitboxByFrame: gives the object the hitbox of the frame it shows, or none. */
void player_object_hitbox_by_frame(unsigned slot);
/* @routine 01C0:51F RichterObjectHitboxOn: marks the object as having a hitbox and gives it its frame's. */
void player_object_hitbox_on(unsigned slot);
/* @routine 01BE:673 RichterObjectApplyVelocity: moves the object by its speed, Y then X. */
void player_object_move_by_velocity(unsigned slot);
/* @routine 01BE:63D RichterObjectScrollAndMove: moves the object against the scroll (unless the camera holds still), then by
   its speed. */
void player_object_scroll_and_move(unsigned slot);
/* @routine 01BE:3CC RichterObjectProbe: the stage's tile attribute at the point offset from the object by (across, down);
   0 for a point past the bottom of the first screen. *depth gets how far into the tile the point lies. */
uint8_t player_object_probe(unsigned slot, uint16_t across, uint16_t down, uint8_t *depth);
/* @routine 01BE:3BE RichterObjectProbeBelow: the probe straight below by `below`, its bits 0, 4 and 5. */
uint8_t player_object_probe_below(unsigned slot, uint8_t below, uint8_t *depth);
/* @routine 01BE:428 RichterObjectHitAndMove: the object's hitbox on, then moved with the scroll. */
void player_object_hit_and_move(unsigned slot);
/* @routine 01BE:6E7 RichterAngleToObject: the angle from one object to another. */
uint8_t player_angle_to_object(unsigned slot, unsigned target);
/* @routine 01C0:284 RichterObjectAnimationList, 01C0:263 RichterObjectSetAnimation: starts the object's animation from its
   first step. */
void player_object_animation_set(unsigned slot, uint8_t animation);
/* @routine 01C0:251 RichterObjectAnimationTick: counts the object's frame on show down; at zero the next step of its list. */
void player_object_animation_tick(unsigned slot);
/* @routine 01C0:248 RichterObjectAnimationRunning: steps the object's animation; true when it has ended. */
bool player_object_animation_ended_after_tick(unsigned slot);
/* @routine 01C0:240 RichterObjectAnimationWait: steps the object's animation. True when it has ended (or shows frame 0): the
   caller goes on. False while it runs: the caller returns at once (the original dropped its caller's return address). */
bool player_object_animation_wait(unsigned slot);
/* @routine 01BD:5BD RichterObjectStartAnimation: starts the object's animation, sprite set 1, and moves it to its next state. */
void player_object_start_animation(unsigned slot, uint8_t animation);

/* ---- the kinds (each file's handlers, by what the kind byte holds) ---- */
/* @routine 01BD:409 RichterObjectSlot, 01C0:23D RichterObjectSlotLast: the handler of an empty slot and of kind $15. */
void player_object_empty(unsigned slot);

/* player_objects.c: companions */
void player_companion_by_kind(unsigned slot);

/* player_whip.c */
void player_whip_frame(unsigned slot);              /* kind 1 */
void player_kind22_frame(unsigned slot);            /* kind $16: the whip's spark */
void player_kind7_frame(unsigned slot);             /* kind 7 */
void player_claim_kind3_slot(void);

/* player_items_objects.c */
void player_kind2_frame(unsigned slot);
void player_kind3_frame(unsigned slot);
void player_kind4_frame(unsigned slot);
void player_kind5_frame(unsigned slot);
void player_kind9_frame(unsigned slot);
void player_kind10_frame(unsigned slot);
void player_kind12_frame(unsigned slot);
void player_kind5_throw(unsigned slot);             /* shared by kinds 5 and $0C */
void player_kind5_fly(unsigned slot);
void player_kind5_stuck(unsigned slot);
void player_object_fall38(unsigned slot);

/* player_crashes.c */
void player_kind6_frame(unsigned slot);
void player_kind8_frame(unsigned slot);
void player_kind11_frame(unsigned slot);
void player_kind13_frame(unsigned slot);
void player_kind14_frame(unsigned slot);
void player_kind15_frame(unsigned slot);
void player_kind16_frame(unsigned slot);
void player_kind17_frame(unsigned slot);
void player_kind18_frame(unsigned slot);
void player_kind19_frame(unsigned slot);
void player_kind20_frame(unsigned slot);

/* player_death.c */
/* @routine 01BD:11C RichterDeathPointStep: `count` points of the stage's picture from `address`, $40 apart, cleared by the
   stage; `progress` goes in for each and the last one's comes back. */
uint8_t player_death_points(uint16_t address, unsigned count, uint8_t progress);

#endif
