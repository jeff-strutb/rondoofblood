/*
 * player_internal.h: what the files of player/ share with each other and with nobody else.
 *
 * Richter is object 0 of g.objects. The record names columns of the object table by several uses; here they have the names
 * of the use, as macros of a pointer to the object (richter()).
 */
#ifndef RONDO_PLAYER_INTERNAL_H
#define RONDO_PLAYER_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "data/player_tables.h"
#include "object/object.h"
#include "player/player.h"
#include "system/state.h"

/* ---- the object's columns by their use on slot 0 (docs: richter-survey.md section 0) ---- */
#define ANIMATION_AT(o) ((o)->scroll_band)      /* OBJ_ANIMATION_AT: the step in the animation's list */
#define ANIMATION_TIMER(o) ((o)->hurt_timer)    /* OBJ_HURT_TIMER: frames left on the step; $FF stopped */
#define SUBSTATE(o) ((o)->substate)             /* the step of the state */
#define HIT_TIMER(o) ((o)->anim_timer)          /* OBJ_ANIM_TIMER: the hit's invulnerability frames ($80 held off by a potion) */
#define HIT_DAMAGE(o) ((o)->health)             /* OBJ_HEALTH: the damage of the hit being taken (his health is g.player_health) */
#define CRASH_TIMER(o) ((o)->loop_flags)        /* OBJ_LOOP_FLAGS: the item crash's timer */
/* Slot 0's own state (player.h's PlayerOwn) by its fields. */
#define FALL_DRIFT_DELAY(o) (OBJECT_OWN(PlayerOwn, o)->fall_drift_delay)
#define PAD_FORCE_FRAMES(o) (OBJECT_OWN(PlayerOwn, o)->pad_force_frames)
#define PAD_FORCED(o) (OBJECT_OWN(PlayerOwn, o)->pad_forced)
#define STATE_BEFORE_HIT(o) (OBJECT_OWN(PlayerOwn, o)->state_before_hit)
#define STEP_BEFORE_HIT(o) (OBJECT_OWN(PlayerOwn, o)->step_before_hit)
#define HIT_FRAMES(o) (OBJECT_OWN(PlayerOwn, o)->hit_frames)
#define KNOCK_RIGHT(o) (OBJECT_OWN(PlayerOwn, o)->knock_right)

/* An object's angle in Richter's objects' use (the flames of the flask, the leaves' nudge): a 16.8 value (24 bits), one native field at the
   original's column $3568, which the original split over $3568 (the whole part's low byte), $35C0 and $3618 (the fraction). The field is
   four bytes and reaches the column $3670. Used only by kinds 4 and $0A (the flask and its flames) and the leaves' nudge; the views
   those kinds use are ThrownItemOwn (player_items_objects.c: columns 0 to 2; kind 4 and $0A use the first two, the third is kind 3's)
   and ObjectHitOwn (columns $3828 to $38D8): nothing of them is at $3670. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[OWN_3568];
    uint32_t angle;                     /* 24 bits: bits 8 to 23 the whole part, bits 0 to 7 the fraction */
} PlayerObjectAngle;
OBJECT_OWN_FITS(PlayerObjectAngle);

static inline uint32_t object_angle(Object *o)
{
    return OBJECT_OWN(const PlayerObjectAngle, o)->angle;
}

static inline void object_set_angle(Object *o, uint32_t angle)
{
    OBJECT_OWN(PlayerObjectAngle, o)->angle = angle & 0xFFFFFFu;       /* the original held 24 bits */
}

/* The record's zero-page bytes of the player's own state that state.h names by address: the item in hand and the hearts. */
#define ITEM_IN_HAND g.item_in_hand           /* zField93 ($2093): 0 and 1 the whip, 2 to 5 thrown, 6 to 8 special */
#define HEARTS g.hearts                         /* zField94 ($2094): a number 0 to 99 (the original kept it as BCD) */
#define ITEMS 9

typedef enum PlayerState {
    STATE_STAND = 0, STATE_WALK = 1, STATE_CROUCH = 2, STATE_AIR = 3, STATE_FALL = 4, STATE_CLIMB_LOW_EDGE = 5,
    STATE_CLIMB_LOW_OPEN = 6, STATE_CLIMB_HIGH_EDGE = 7, STATE_CLIMB_HIGH_OPEN = 8,
    STATE_HURT = 9,                     /* the record calls it STATE_DYING; it is the hurt state, also used while dying */
    STATE_LAND_CROUCH = 10, STATE_AIR_B = 11, STATE_AIR_C = 12, STATES = 13
} PlayerState;

/* The pad's bits as Richter's code uses them (richter-survey.md: the record's labels look swapped against the hardware's
   up and down, but this is how the code reads them): */
#define PAD_JUMP_BIT 0x01                       /* button I, in pad_pressed */
#define PAD_ATTACK_BIT 0x02                     /* button II */
#define PAD_SELECT_PLAYER 0x04                  /* the item crash button */
#define PAD_UP_HELD 0x40                        /* RichterUpHeld: crouch (the record's name) */
#define PAD_DOWN_HELD 0x10                      /* the direction held for an item's use */
#define PAD_RIGHT_BIT 0x20
#define PAD_LEFT_BIT 0x80
#define PAD_HORIZONTAL 0xA0

static inline Object *richter(void)
{
    return &g.objects[PLAYER_SLOT];
}

/* ---- the pad (player_input.c) ---- */
/* @routine 01BB:611 RichterReadPad: what is held, and what is newly pressed (bit 0 only when held three frames after up). */
void player_read_pad(void);
/* @routine 01BB:64C RichterClearPadOverrides: the four bytes that force the pad cleared. */
void player_clear_pad_overrides(void);

/* ---- the animation (player_input.c) ---- */
/* player_animation_tick and player_animation_set are in player.h (the stage's flow calls them). */
/* @routine 01BB:660 RichterAnimationRunning: steps the animation; true when it has ended. */
bool player_animation_ended_after_tick(void);
/* @routine 01BB:659 RichterAnimationWait: steps the animation. True when it has ended; false while it runs, and then the
   routine that called it returns at once (the original dropped its caller's return address). */
bool player_animation_wait(void);

/* @routine 01BB:7CA RichterFaceByPad: faces him the way the pad holds, left or right; with neither, as he is. */
void player_face_by_pad(void);
/* @routine 01BB:704 RichterCheckTurnWindow: g.door_ready for the state in play (first step only, facing away from the middle). */
void player_check_turn_window(void);
/* @routine 01BB:7E9 RichterCheckItemHearts: g.item_ready is $0F when he has the hearts the item in hand costs. */
void player_check_item_hearts(void);
/* @routine 01BB:7DD RichterNoteItemPress: notes that the item button was pressed. */
void player_note_item_press(void);

/* ---- wanted from n-object (object/object.h, not in this tree yet): declared here once, for every file of player/ ---- */
/* ClearObject: the slot emptied. */
void object_clear(unsigned slot);
/* @routine ObjectApplyVelocityX / Y: the object moved by its X (Y) speed. */
void object_apply_velocity_x(unsigned slot);
void object_apply_velocity_y(unsigned slot);
/* The object's X (Y) speed negated. */
void object_negate_velocity_x(unsigned slot);
void object_negate_velocity_y(unsigned slot);
/* The first empty slot from `first` up to (not including) `end`: its number, or -1 when none is free. */
int object_find_free(unsigned first, unsigned end);
/* StartDebrisBurst (and Richter's copy RichterStartDebrisBurst): the burst of debris at the object in `slot`. */
void start_debris_burst(unsigned slot, unsigned timer);

/* Hearts less a cost, in BCD (the processor's decimal subtract). */
uint8_t player_hearts_subtract(uint8_t hearts, uint8_t cost);

#endif
