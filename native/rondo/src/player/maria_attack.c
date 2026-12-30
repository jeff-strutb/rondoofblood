/*
 * maria_attack.c: Maria's attack and her items: what the attack button says (g.attack_kind: an attack, an item thrown, her
 * pad sequence's move), the item crash from the ground or in the air and its phases, and the jump and the ledge hold the crash
 * ends in.
 *
 * Her attack is an object: slot 3, or 4 when 3 is out, of kind 1, with sound 4. An item thrown is an object of the item's number
 * in slot 5 (8 when 5 is out); item 7 also takes an attack slot and an object of kind 7 in slots 5 to 14 that keeps the attack's
 * slot; item 4 is a state of its own ($10, maria_item4.c). The item crash puts the item's crash object in slot 5 (maria_crash_kind),
 * slows time (g.time_slow_mode 2) and runs a frame handler by its kind.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_tables.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_twins.h"
#include "system/fault.h"
#include "world/world.h"

enum {
    SLOT_ATTACK = 3, SLOT_ATTACK_SECOND = 4, SLOT_ITEM = 5, SLOT_ITEM_SECOND = 8, SLOT_ITEM4_EXTRA = 9, SLOT_SEQUENCE = 15,
    SLOT_ITEM7_END = 15,                /* item 7's part is put in the first empty slot from 5 up to (not including) this */
    KIND_ATTACK = 1, KIND_ITEM7_PART = 7, KIND_ITEM4 = 4, KIND_ITEM4_EXTRA = 0x0C, KIND_SEQUENCE = 0x0A,
    SOUND_ATTACK = 4, SOUND_THROW = 0x69, SOUND_SEQUENCE = 0x6A,
    ITEM_FOUR = 4, ITEM_SEVEN = 7,
    ITEM4_EXTRA_HEARTS = 50,            /* hearts from which item 4 also puts its second object in slot 9 */
    ITEM4_NOT_NOW = 2,                  /* maria_item4_throw's answer for a state item 4 cannot be thrown in */
    ATTACK_SEQUENCE = 0x80,             /* g.attack_kind's bit 7: her pad sequence's move */
    STEP_ATTACK = 1, STEP_CRASH = 2, STEP_CRASH_AIR = 5,
    ANIM_ATTACK = 0x20, ANIM_CRASH = 0x2A, ANIM_CRASH_AIR = 0x2B, ANIM_SEQUENCE = 0x29,
    ANIM_ITEM4 = 0x26, ANIM_ITEM4_WALK = 0x27, ANIM_CRASH_RISE = 0x2C, ANIM_CRASH_LAND = 0x2D, ANIM_CRASH_TURN = 0x2F,
    ANIM_JUMP_UP = 0x0A, ANIM_JUMP_ACROSS = 0x0B,
    CRASH_KIND_BASE = 0x0D, CRASH_KINDS = 7, CRASH_SLOW = 2, CRASH_FRAME_HELD = 0x52, CRASH_SCRIPT = 0x1B, CRASH_SIGNALLED = 2,
    TIMER_STOPPED = 0xFF,
    JUMP_VY = -0x380 /* $FC80 */, LIFT_ROWS = 3,
    RISE_ROW_LIMIT = 0x10               /* the rise's jump is made from row 0 when she is higher than this */
};

/* The crash's start, once the state and step are set: the crash's animation, all speed gone, the crash's object in slot 5 by the
   item in hand, its sound, the phase and the signal cleared, time slowed, the hit timer stopped, the forced presses off. */
static void crash_start(uint8_t animation)
{
    uint8_t kind, index, sound;

    maria_animation_set(animation);
    maria_stop_moving();
    object_clear(SLOT_ITEM);
    kind = maria_crash_kind(ITEM_IN_HAND);
    g.objects[SLOT_ITEM].kind = kind;
    index = (uint8_t)(kind - CRASH_KIND_BASE);
    /* MariaCrashKinds ($A3AD, read from the disc) gives 0D 00 0E 10 0F 0D 11 12 13 by item: item 1's 0 is no crash kind of the table's
       seven ($0D to $13, MariaCrashSounds $A3B6 and MariaCrashHandlers $A4F9 hold seven entries); the original takes it as kind less
       $0D in a byte (243) and reads past both tables */
    index = (uint8_t)fault_index("crash_start", "crash kind less $0D", index, CRASH_KINDS);
    CRASH_KIND = index;
    sound = maria_crash_sound(index);
    if (sound != 0)
        sound_play(sound);
    CRASH_PHASE = 0;
    CRASH_WAIT = 0;
    g.time_slow_mode = CRASH_SLOW;
    HIT_TIMER(maria()) = TIMER_STOPPED;
    maria_pad_forces_off();
}

/*
 * @routine 01DD:366 MariaCrashInAir
 * WHAT IT DOES: Starts her item crash in the air: step 5 of the state she is in, animation $2B, then as MariaCrashOnGround.
 * WAITS: no.
 */
void maria_crash_in_air(void)
{
    SUBSTATE(maria()) = STEP_CRASH_AIR;
    crash_start(ANIM_CRASH_AIR);
}

/*
 * @routine 01DD:36F MariaCrashOnGround
 * WHAT IT DOES: Starts her item crash from the ground: state 0 step 2, animation $2A, then the crash's object, kind, sound and
 * slowed time.
 * WAITS: no.
 */
void maria_crash_on_ground(void)
{
    Object *o = maria();

    o->state = MARIA_STATE_STAND;
    SUBSTATE(o) = STEP_CRASH;
    crash_start(ANIM_CRASH);
}

/*
 * @routine 01DD:3C0 MariaSequenceMoveStart
 * WHAT IT DOES: Starts the move of her pad sequence: sound $6A, state $11 step 0, an object of kind $0A in slot 15, animation
 * $29, the forced presses off, all speed gone.
 * WAITS: no.
 * Returns the record's Z, which maria_attack passes on: the flag MariaSetAnimation leaves. That is "the animation did not start
 * on a frame to show": animation $29's list starts with the step 07 45 (read from the disc at $C165), a frame to show, so false.
 */
bool maria_sequence_move_start(void)
{
    Object *o = maria();

    sound_play(SOUND_SEQUENCE);
    o->state = MARIA_STATE_SEQUENCE;
    SUBSTATE(o) = 0;
    object_clear(SLOT_SEQUENCE);
    g.objects[SLOT_SEQUENCE].kind = KIND_SEQUENCE;
    maria_animation_set(ANIM_SEQUENCE);
    maria_pad_forces_off();
    maria_stop_moving();
    return false;
}

/*
 * @routine 01DD:3EB MariaAttackSlot
 * WHAT IT DOES: Starts her attack's object: the first of slots 3 and 4 that is empty becomes kind 1, with sound 4, and
 * g.forced_press_b is cleared. With both out, nothing. *slot the slot looked at last.
 * WAITS: no.
 */
bool maria_attack_slot(uint8_t *slot)
{
    uint8_t at = SLOT_ATTACK;

    if (g.objects[at].kind != 0) {
        at = SLOT_ATTACK_SECOND;
        if (g.objects[at].kind != 0) {
            *slot = at;
            return false;
        }
    }
    *slot = at;
    object_clear(at);
    g.objects[at].kind = KIND_ATTACK;
    sound_play(SOUND_ATTACK);
    g.forced_press_b = 0;
    return true;
}

/*
 * @routine 01DD:3E4 MariaAttack
 * WHAT IT DOES: Does what the attack button said (g.attack_kind): her pad sequence's move (bit 7), the item thrown (not 0), or
 * her attack's object (0). Returns the record's Z: true when her attack's object started, or as the throw left it (maria_throw_item).
 * WAITS: no.
 */
bool maria_attack(void)
{
    uint8_t slot;

    if (g.attack_kind & ATTACK_SEQUENCE)
        return maria_sequence_move_start();
    if (g.attack_kind != 0)
        return maria_throw_item();
    return maria_attack_slot(&slot);
}

/*
 * @routine 01DD:41B MariaStandAttack
 * WHAT IT DOES: Puts her in the standing attack: state 0, step 1, animation $20.
 * WAITS: no.
 */
void maria_stand_attack(void)
{
    Object *o = maria();

    o->state = MARIA_STATE_STAND;
    maria_animation_set(ANIM_ATTACK);
    SUBSTATE(o) = STEP_ATTACK;
}

/*
 * @routine 01DD:42B MariaAttackAndThrow
 * WHAT IT DOES: The standing attack, then the item thrown.
 * WAITS: no.
 */
void maria_attack_and_throw(void)
{
    maria_stand_attack();
    (void)maria_throw_item();
}

/*
 * @routine 01DD:40D MariaAttackFromUse
 * WHAT IT DOES: The attack button's press as maria_use_item left it: her pad sequence's move; or the standing attack with the item
 * thrown; or the attack's object and, if it started, the standing attack.
 * WAITS: no.
 */
void maria_attack_from_use(void)
{
    if (g.attack_kind & ATTACK_SEQUENCE) {
        (void)maria_sequence_move_start();
        return;
    }
    if (g.attack_kind != 0) {
        maria_attack_and_throw();
        return;
    }
    if (!maria_attack())
        return;
    maria_stand_attack();
}

/*
 * @routine 01DD:42D MariaThrowItem
 * WHAT IT DOES: Throws the item in hand, with sound $69. Item 7 starts her attack and, with it, an object of kind 7 in the first
 * empty slot of 5 to 14 that keeps the attack's slot (OBJ_WORK_D). Item 4 is a state of its own: state $10 with animation $26
 * standing or $27 walking (nothing in a state maria_item4_throw gives 2), no speed, an object of kind 4 in slot 5 and, with $50
 * hearts or more, one of kind $0C in slot 9. Any other item is an object of the item's number in slot 5, or in 8 when 5 is out,
 * and g.forced_press_b is cleared.
 * WAITS: no.
 * Returns the record's Z as its last step left it: true where the standing attack should go on (the plain item, item 4 refused,
 * and item 7 when no slot is free); false when her attack's slots were out, and for items 7 and 4 started.
 */
bool maria_throw_item(void)
{
    Object *o = maria();
    uint8_t item, slot, attack, choice;

    sound_play(SOUND_THROW);
    item = ITEM_IN_HAND;
    if (item == ITEM_SEVEN) {
        if (!maria_attack_slot(&attack))
            return false;
        for (slot = SLOT_ITEM; slot != SLOT_ITEM7_END; slot++) {
            if (g.objects[slot].kind == 0) {
                object_clear(slot);
                g.objects[slot].kind = KIND_ITEM7_PART;
                OBJECT_ATTACK_SLOT(&g.objects[slot]) = attack;
                return false;           /* the record answers by the attack's slot, 3 or 4: never zero */
            }
        }
        return true;
    }
    if (item == ITEM_FOUR) {
        choice = maria_item4_throw(o->state);
        if (choice == ITEM4_NOT_NOW)
            return true;
        maria_animation_set(choice == 0 ? ANIM_ITEM4 : ANIM_ITEM4_WALK);
        ITEM4_TILES_DONE(o) = 0;
        o->state = MARIA_STATE_ITEM4;
        SUBSTATE(o) = 0;
        object_clear(SLOT_ITEM);
        g.objects[SLOT_ITEM].kind = KIND_ITEM4;
        maria_stop_moving();
        if (HEARTS >= ITEM4_EXTRA_HEARTS) {
            object_clear(SLOT_ITEM4_EXTRA);
            g.objects[SLOT_ITEM4_EXTRA].kind = KIND_ITEM4_EXTRA;
        }
        return false;
    }
    slot = g.objects[SLOT_ITEM].kind != 0 ? SLOT_ITEM_SECOND : SLOT_ITEM;
    object_clear(slot);
    g.objects[slot].kind = item;
    g.forced_press_b = 0;
    return true;
}

/*
 * @routine 01DD:522 MariaCrashRecover
 * WHAT IT DOES: The end of a crash for her: the item's first use to come again, and no hit timer. (The record stores $20 in the hit
 * timer and then 0.)
 * WAITS: no.
 */
void maria_crash_recover(void)
{
    g.item_first_use = 1;
    HIT_TIMER(maria()) = 0;
}

/* The crash's end for her: the recovery, then she stands (state 0), or is back in the hold of the ledge she was on. */
static void crash_over(void)
{
    Object *o = maria();

    maria_crash_recover();
    if (o->state == MARIA_STATE_STAND) {
        g.may_leave_top = 0;
        maria_stand();
        return;
    }
    SUBSTATE(o) = 0;
    maria_climb_hold();
}

/*
 * @routine 01DD:507 MariaCrashEnd
 * WHAT IT DOES: The crash frame of kinds 4 and 5: time back to normal; when her animation has stopped, the crash's end.
 * WAITS: no.
 */
void maria_crash_end(void)
{
    g.time_slow_mode = 0;
    if (!maria_animation_ended_after_tick())
        return;
    crash_over();
}

/*
 * @routine 01DD:559 MariaCrashWait
 * WHAT IT DOES: A crash's first phase: her animation runs until frame $52, then script $1B starts and the phase goes on.
 * WAITS: no.
 */
void maria_crash_wait(void)
{
    maria_animation_tick();
    if (maria()->frame != CRASH_FRAME_HELD)
        return;
    maria_start_hit_script(CRASH_SCRIPT);
    CRASH_PHASE++;
}

/*
 * @routine 01DD:530 MariaCrashTurn
 * WHAT IT DOES: The crash frame of kind 6: in phase 0 her animation runs until frame $52, then turns to animation $2F and the
 * phase goes on; after that, when the animation has stopped, the crash's end.
 * WAITS: no.
 */
void maria_crash_turn(void)
{
    if (CRASH_PHASE == 0) {
        maria_animation_tick();
        if (maria()->frame != CRASH_FRAME_HELD)
            return;
        maria_animation_set(ANIM_CRASH_TURN);
        CRASH_PHASE++;
        return;
    }
    if (!maria_animation_ended_after_tick())
        return;
    crash_over();
}

/*
 * @routine 01DD:56B MariaCrashSignal
 * WHAT IT DOES: A crash's phase that waits on g.crash_meeting: once it is set, animation $2C, the signal 2, her animation
 * stopped, time back to normal, she may leave the top of the map with no push, and the phase goes on.
 * WAITS: no.
 */
void maria_crash_signal(void)
{
    if (CRASH_WAIT == 0)
        return;
    maria_animation_set(ANIM_CRASH_RISE);
    CRASH_WAIT = CRASH_SIGNALLED;
    HIT_TIMER(maria()) = TIMER_STOPPED;
    g.time_slow_mode = 0;
    g.may_leave_top = 1;
    g.player_push = 0;
    CRASH_PHASE++;
}

/*
 * @routine 01DD:58B MariaCrashRise
 * WHAT IT DOES: A crash's last phase: her animation runs and she may leave the top of the map; once g.crash_meeting is set, the
 * crash's end for her and a jump, from row 0 when she is higher than $10.
 * WAITS: no.
 */
void maria_crash_rise(void)
{
    Object *o = maria();

    maria_animation_tick();
    g.may_leave_top = 1;
    g.player_push = 0;
    if (CRASH_WAIT == 0)
        return;
    maria_crash_recover();
    g.may_leave_top = 0;
    if (object_px_y_in_screen(o) < RISE_ROW_LIMIT)
        object_set_px_y_in_screen(o, 0);   /* the low byte alone: her Y fraction (she is moving) and screen number are live, kept */
    maria_jump();
}

/*
 * @routine 01DD:54C MariaCrashPhase
 * WHAT IT DOES: The crash frame of kind 1: its phase's handler (the three words of the original's table: wait, signal, rise).
 * WAITS: no.
 */
void maria_crash_phase(void)
{
    switch (CRASH_PHASE) {
    case 0:
        maria_crash_wait();
        break;
    case 1:
        maria_crash_signal();
        break;
    case 2:
        maria_crash_rise();
        break;
    default:
        /* MariaCrashPhases ($A553, read from the disc) has three words, $A559, $A56B and $A58B; what follows ($9020, $ADB9) is not
           entries: a phase from 3 on has no routine in the original */
        fault("maria_crash_phase", "crash phase", CRASH_PHASE, 3);
        break;
    }
}

/*
 * @routine 01DD:5CD MariaCrashLand
 * WHAT IT DOES: Phase 1 of crash kind 0: maria_crash_signal, and once that has moved the phase on, animation $2D.
 * WAITS: no.
 */
void maria_crash_land(void)
{
    maria_crash_signal();
    if (CRASH_PHASE == 1)
        return;
    maria_animation_set(ANIM_CRASH_LAND);
}

/*
 * @routine 01DD:5C0 MariaCrashPhaseB
 * WHAT IT DOES: The crash frame of kind 0: its phase's handler (the three words of the original's second table: wait, land, rise).
 * WAITS: no.
 */
void maria_crash_phase_b(void)
{
    switch (CRASH_PHASE) {
    case 0:
        maria_crash_wait();
        break;
    case 1:
        maria_crash_land();
        break;
    case 2:
        maria_crash_rise();
        break;
    default:
        /* MariaCrashPhasesB ($A5C7, read from the disc) has three words, $A559, $A5CD and $A58B; what follows ($6B20, $A5A5) is not
           entries: a phase from 3 on has no routine in the original */
        fault("maria_crash_phase_b", "crash phase", CRASH_PHASE, 3);
        break;
    }
}

/*
 * @routine 01DD:5AD MariaCrashFall
 * WHAT IT DOES: The crash frame of kinds 2 and 3: phase 0 as maria_crash_wait; after it, when her animation has stopped, time
 * back to normal and the crash's end.
 * WAITS: no.
 */
void maria_crash_fall(void)
{
    if (CRASH_PHASE == 0) {
        maria_crash_wait();
        return;
    }
    if (!maria_animation_ended_after_tick())
        return;
    g.time_slow_mode = 0;
    crash_over();
}

/*
 * @routine 01DD:4E7 MariaCrashFrame
 * WHAT IT DOES: A frame of her item crash (state 0 step 2, or step 5 of the ledge's states): the columns under her, a landing when
 * she has footing, then the crash's frame handler by its kind (the seven words of the original's table by g.crash_kind: 0
 * MariaCrashPhaseB, 1 MariaCrashPhase, 2 and 3 MariaCrashFall, 4 and 5 MariaCrashEnd, 6 MariaCrashTurn).
 * WAITS: no.
 */
void maria_crash_frame(void)
{
    maria_read_columns();
    if (!maria_has_no_footing())
        (void)maria_land_on_floor();
    switch (CRASH_KIND) {
    case 0:
        maria_crash_phase_b();
        break;
    case 1:
        maria_crash_phase();
        break;
    case 2:
    case 3:
        maria_crash_fall();
        break;
    case 4:
    case 5:
        maria_crash_end();
        break;
    case 6:
        maria_crash_turn();
        break;
    default:
        /* MariaCrashHandlers ($A4F9, read from the disc) has seven words, $A5C0, $A54C, $A5AD, $A5AD, $A507, $A507 and $A530; what
           follows ($D89C, $203B) is not entries: a kind from 7 on has no routine in the original */
        fault("maria_crash_frame", "crash kind", CRASH_KIND, CRASH_KINDS);
        break;
    }
}

/*
 * @routine 01DD:6AD MariaSetAnimationZero
 * WHAT IT DOES: Sets her animation 0.
 * WAITS: no.
 */
void maria_set_animation_zero(void)
{
    maria_animation_set(0);
}

/*
 * @routine 01DD:6B2 MariaSpeedWalk
 * WHAT IT DOES: Gives her the walking speed the way she faces ($0160 right, $FEA0 left).
 * WAITS: no.
 */
void maria_speed_walk(void)
{
    Object *o = maria();
    o->vx = maria_walk_speed(o->facing_left);
}

/*
 * @routine 01DD:729 MariaLiftThree
 * WHAT IT DOES: Moves her up three rows, no higher than the top of the map (Y $0000).
 * WAITS: no.
 */
void maria_lift_three(void)
{
    Object *o = maria();
    int16_t y = (int16_t)(object_px_y(o) - LIFT_ROWS);

    if (y >= -0x100 && y < 0 && !world_goes_on_above())     /* the original puts a Y whose high byte is $FF back to 0 */
        y = 0;
    object_set_px_y(o, (uint16_t)y);
}

/*
 * @routine 01DD:70A MariaJumpSpeed
 * WHAT IT DOES: Starts her jump's rise: she is stopped, given the Y speed $FC80 (up), and lifted three rows. (The original also
 * keeps her Y on the map, her Y plus the scroll's, in PlayerJumpStartY; nothing reads it.)
 * WAITS: no.
 */
void maria_jump_speed(void)
{
    Object *o = maria();

    maria_stop_moving();
    o->vy = JUMP_VY;
    maria_lift_three();
}

/*
 * @routine 01DD:6C8 MariaJump
 * WHAT IT DOES: Starts her jump (state 3, step 0): she may not leave the top, g.forced_press_b and g.air_turn_count are cleared,
 * the rise begun. With right or left held she takes the walking speed that way and animation $0B; jumping the way she did not
 * face she keeps her facing and the animation is $0A, as for a jump straight up. (She does not mark the jump's kind, as Richter
 * does.)
 * WAITS: no.
 */
void maria_jump(void)
{
    Object *o = maria();
    uint8_t facing, before;

    g.may_leave_top = 0;
    g.forced_press_b = 0;
    g.air_turn_count = 0;
    o->state = MARIA_STATE_JUMP;
    SUBSTATE(o) = 0;
    maria_jump_speed();
    if (g.pad_held & PAD_RIGHT_BIT) {
        facing = 0;
    } else if (g.pad_held & PAD_LEFT_BIT) {
        facing = 1;
    } else {
        maria_animation_set(ANIM_JUMP_UP);
        return;
    }
    before = o->facing_left;
    o->facing_left = facing;
    maria_animation_set(ANIM_JUMP_ACROSS);
    maria_speed_walk();
    o->facing_left = before;
    if (before != facing)
        maria_animation_set(ANIM_JUMP_UP);
}

/*
 * @routine 01DE:707 MariaClimbHold
 * WHAT IT DOES: Puts her back in her ledge's hold (states 5 to 8): the attack button's outcome cleared, her frame and animation
 * number by low or high ledge, her animation stopped, step 0.
 * WAITS: no.
 */
void maria_climb_hold(void)
{
    Object *o = maria();
    unsigned high = (unsigned)(o->state - 5) >> 1;

    g.attack_kind = 0;
    o->frame = maria_climb_hold_frame(high);
    o->animation = maria_climb_hold_animation(high);
    ANIMATION_TIMER(o) = TIMER_STOPPED;
    SUBSTATE(o) = 0;
}
