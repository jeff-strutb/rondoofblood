/*
 * player_stand.c: Richter's standing (state 0), walking (state 1) and crouching (state 2) states, with the attacks that start from
 * them. A state runs the handler of its step (the object's substate): the stand's steps are the still stand (0), the attack
 * (1) and the item crash (2); the crouch's are the crouch (0), its attack (1), the crouch's end (3) and the rise (4).
 *
 * A step that waits for the animation to end (`if (!player_animation_wait()) return;`) returns at once while it runs; that is
 * the original's animation wait, which dropped the step's return address.
 *
 * The pad bits are named as player_internal.h names them: PAD_ATTACK_BIT is button II (the record's PAD_JUMP, 2), PAD_JUMP_BIT
 * button I (the record's PAD_ATTACK, 1), PAD_UP_HELD (bit 6) the crouch direction, PAD_DOWN_HELD (bit 4) the look direction.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "player/player_internal.h"
#include "player/player_state.h"
#include "player/player_terrain.h"

enum {
    FACING_RIGHT = 0,
    FACING_LEFT = 1,
    STAND_STEP_STILL = 0,
    STAND_STEP_ATTACK = 1,
    STAND_STEP_CRASH = 2,
    CROUCH_STEP_DOWN = 0,
    CROUCH_STEP_ATTACK = 1,
    CROUCH_STEP_NOTHING = 2,            /* the table's entry is A8AA, an RTS */
    CROUCH_STEP_END = 3,
    CROUCH_STEP_RISE = 4,
    ANIM_WALK = 0x00,
    ANIM_WALK_BACK = 0x32,
    ANIM_RISE = 0x0D,
    ANIM_CROUCHED = 0x0E,               /* the frame a crouch attack ends on */
    ANIM_CROUCH_ATTACK = 6,
    ANIM_LOOK = 0x47,                   /* the frame shown looking up or at the start */
    ATTACK_STAND_ANIMATION = 3,         /* the animation a crouch attack let go of up goes on in, standing */
    ATTACK_TURN_UNTIL = 3,              /* a press turns him while the attack's step is below this */
    ATTACK_CROUCH_UNTIL = 6,            /* up held crouches the whip's attack while the step is below this */
    ATTACK_CROUCH_ANIMATION = 6,
    WHIP_KIND = 1,                      /* object 3, the whip, is out when its kind is 1 */
    OBJECT_WHIP = 3,
    SOUND_WHIP = 0x03,
    ITEM_SLOT_A = 5,                    /* the thrown items' slots: 5, then 8, then 11 */
    ITEM_SLOT_B = 8,
    ITEM_SLOT_C = 11,
    CRASH_OBJECT = 0x0C,                /* the object kind the item crash spawns */
    OWN_OBJECTS_END = 16,
    FIRST_RIGHT_WHIP_STATE = 7          /* the climb states from this one use the second up-whip */
};

/* ---- the turn and the stops ---- */

/*
 * @routine 01B9:2E4 RichterTurnOnPress
 * WHAT IT DOES: Turns him to face the way just pressed: a left press when facing right, a right press when facing left.
 * WAITS: no.
 */
bool player_turn_on_press(void)
{
    Object *o = richter();
    bool turned = (g.pad_pressed & (o->facing_left == FACING_RIGHT ? PAD_LEFT_BIT : PAD_RIGHT_BIT)) != 0;

    if (turned)
        o->facing_left = o->facing_left == FACING_RIGHT ? FACING_LEFT : FACING_RIGHT;
    return turned;
}

/*
 * @routine 01B9:34C RichterClearWhip
 * WHAT IT DOES: Empties object 3, the whip.
 * WAITS: no.
 */
void player_clear_whip(void)
{
    object_clear(OBJECT_WHIP);
}

/* ---- attacks ---- */

/*
 * @routine 01B9:4E4 RichterAttackWithAnimation
 * WHAT IT DOES: An attack from its animation on: the animation set, step 1, then the whip (cleared, set to kind 1, with its
 * sound) when g.attack_kind is 0, otherwise the item in hand as an object in the first free slot of 5, 8 and 11 (the last when
 * both are taken, cleared first). The standing attack, the crouch's and the attack in the air all go on into it.
 * WAITS: no.
 */
void player_attack_with_animation(uint8_t animation)
{
    unsigned slot;

    player_animation_set(animation);
    SUBSTATE(richter()) = 1;
    if (g.attack_kind == 0) {
        player_clear_whip();
        g.objects[OBJECT_WHIP].kind = WHIP_KIND;
        sound_play(SOUND_WHIP);
        return;
    }
    slot = ITEM_SLOT_A;
    if (g.objects[ITEM_SLOT_A].kind != 0)
        slot = g.objects[ITEM_SLOT_B].kind == 0 ? ITEM_SLOT_B : ITEM_SLOT_C;
    object_clear(slot);
    g.objects[slot].kind = ITEM_IN_HAND;
}

/*
 * @routine 01B9:4CD RichterAttack
 * WHAT IT DOES: Starts an attack standing: overrides off, the whip not yet struck, turned the way the pad holds, state 0,
 * stopped, the animation by the attack's kind (g.attack_kind), then as RichterAttackWithAnimation.
 * WAITS: no.
 */
void player_attack(void)
{
    player_pad_overrides_off();
    g.whip_struck = 0;
    player_face_by_pad();
    richter()->state = STATE_STAND;
    player_stop_moving();
    player_attack_with_animation(player_attack_animation(g.attack_kind));
}

/*
 * @routine 01B9:8B6 RichterCrouchAttack
 * WHAT IT DOES: Starts an attack from the crouch: overrides off, the whip not yet struck, turned the way the pad holds,
 * stopped, animation 6, then as RichterAttackWithAnimation, with the crouch state kept.
 * WAITS: no.
 */
void player_crouch_attack(void)
{
    player_pad_overrides_off();
    g.whip_struck = 0;
    player_face_by_pad();
    player_stop_moving();
    player_attack_with_animation(ANIM_CROUCH_ATTACK);
}

/* ---- walking and crouching start ---- */

/*
 * @routine 01B9:442 RichterStartWalk
 * WHAT IT DOES: Starts walking the way the pad says (facing 0 right, 1 left): his facing is kept as the pad says unless button II
 * is held (a backward step); nothing starts while button I is held. State 1, step 0, animation 0, or $32 (the back step) with
 * button II held.
 * WAITS: no.
 */
void player_start_walk(uint8_t facing)
{
    player_pad_overrides_off();
    if (!(g.pad_held & PAD_ATTACK_BIT))
        richter()->facing_left = facing;
    if (g.pad_held & PAD_JUMP_BIT)
        return;
    player_set_state(STATE_WALK, 0);
    player_animation_set((g.pad_held & PAD_ATTACK_BIT) ? ANIM_WALK_BACK : ANIM_WALK);
}

/* ---- state 0: standing ---- */

/*
 * @routine 01B9:3E1 RichterStandStep0
 * WHAT IT DOES: Standing still: reads the ground he moved onto, then the first thing that applies: nothing below is a fall; a
 * jump; the item crash; an item or the whip; a ledge to climb; up (the crouch direction) crouches; otherwise the look
 * frame ($47) when the look direction is held or the start pose is on, else the animation steps; left or right start
 * walking.
 * WAITS: no.
 */
static void stand_step_still(void)
{
    Object *o = richter();
    Ledge ledge;

    player_read_columns();
    if (player_has_no_footing()) {
        player_to_fall();
        return;
    }
    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    player_land_on_floor();
    if (player_try_item_crash()) {
        player_to_hurt_air();
        return;
    }
    if (player_use_item()) {
        player_attack();
        return;
    }
    ledge = player_ledge_check();
    if (ledge.kind != LEDGE_NONE) {
        player_climb_start(&ledge);
        return;
    }
    if (player_up_held()) {
        player_crouch();
        return;
    }
    if ((g.pad_held & PAD_DOWN_HELD) || g.start_pose != 0)
        o->frame = ANIM_LOOK;
    else
        player_animation_tick();
    if (g.pad_held & PAD_RIGHT_BIT)
        player_start_walk(FACING_RIGHT);
    else if (g.pad_held & PAD_LEFT_BIT)
        player_start_walk(FACING_LEFT);
}

/*
 * @routine 01B9:2FD RichterStandStep1
 * WHAT IT DOES: The standing state's attacking step: reads the ground, falls attacking if nothing is below; turns with a press while
 * the attack is young; with the whip out and up held early, crouches (animation 6, state 2); otherwise waits for the animation's
 * end, then stands.
 * WAITS: no. (The animation's wait returns past this routine while it runs.)
 */
static void stand_step_attack(void)
{
    Object *o = richter();

    player_read_columns();
    if (player_has_no_footing()) {
        player_fall_attacking();
        return;
    }
    player_land_on_floor();
    if (ANIMATION_AT(o) < ATTACK_TURN_UNTIL)
        player_turn_on_press();
    if (g.attack_kind == 0 && g.objects[OBJECT_WHIP].kind == WHIP_KIND && ANIMATION_AT(o) < ATTACK_CROUCH_UNTIL &&
        player_up_held()) {
        o->animation = ATTACK_CROUCH_ANIMATION;
        player_animation_tick();
        o->state = STATE_CROUCH;
        return;
    }
    if (!player_animation_wait())
        return;
    g.attack_kind = 0;
    player_stand();
}

/*
 * @routine 01B9:358 RichterStandStep2
 * WHAT IT DOES: The standing state's item-crash step: turned by the pad (held left while facing right, or held right while facing
 * left), then as RichterStandStep2Timer.
 * WAITS: no.
 */
static void stand_step_crash(void)
{
    Object *o = richter();

    if (o->facing_left == FACING_RIGHT && (g.pad_held & PAD_LEFT_BIT))
        o->facing_left = FACING_LEFT;
    else if (o->facing_left != FACING_RIGHT && (g.pad_held & PAD_RIGHT_BIT))
        o->facing_left = FACING_RIGHT;
    player_stand_step2_timer();
}

/*
 * @routine 01B9:371 RichterStandStep2Timer
 * WHAT IT DOES: The item crash's timer (CRASH_TIMER, set to $60 when the crash starts): while it runs, reads the ground (in
 * state 0) and falls if nothing is below, jumps on a press (or goes up the ledge, by the first up-whip below state 7, the
 * second from it), or steps the animation and spawns object $0C in the first free slot from 5. When it has run out, stands, or
 * ends the item crash outside state 0. Falling, jumping and ending count g.item_first_use up. The climb's crash steps
 * jump to it.
 * WAITS: no.
 */
void player_stand_step2_timer(void)
{
    Object *o = richter();
    unsigned slot;

    if (CRASH_TIMER(o) == 0) {
        g.item_first_use++;
        if (o->state == STATE_STAND)
            player_stand();
        else
            player_end_item_crash();
        return;
    }
    CRASH_TIMER(o)--;
    if (o->state == STATE_STAND) {
        player_read_columns();
        if (player_has_no_footing()) {
            g.item_first_use++;
            player_to_fall();
            return;
        }
    }
    if (player_jump_pressed()) {
        g.item_first_use++;
        if (o->state == STATE_STAND)
            player_to_air();
        else if (o->state < FIRST_RIGHT_WHIP_STATE)
            player_up_whip_left();
        else
            player_up_whip_right();
        return;
    }
    player_animation_tick();
    for (slot = ITEM_SLOT_A; slot < OWN_OBJECTS_END; slot++) {
        if (g.objects[slot].kind == 0) {
            g.objects[slot].kind = CRASH_OBJECT;
            return;
        }
    }
}

/*
 * @routine 01B9:3D6 RichterStateStand
 * @routine 01B9:3D0 RichterStepIndex
 * WHAT IT DOES: State 0, standing: runs the step's handler (the record's table of three words by the step): still, attacking, or
 * the item crash. (RichterStepIndex only gave the step to index the table with: a switch here.)
 * WAITS: no.
 */
void player_state_stand(void)
{
    switch (SUBSTATE(richter())) {
    case STAND_STEP_STILL:
        stand_step_still();
        break;
    case STAND_STEP_ATTACK:
        stand_step_attack();
        break;
    case STAND_STEP_CRASH:
        stand_step_crash();
        break;
    default:
        /* PlayerStandHandlers (0xA3DB, sector $1B9 off $3DB) has three words, steps 0 to 2: A3E1 A2FD A358; the word after them
         * (2320) is not code. */
        fprintf(stderr, "player_state_stand: step %u, the table has 3 steps (0 to 2)\n", SUBSTATE(richter()));
        exit(1);
    }
}

/* ---- state 1: walking ---- */

/*
 * @routine 01B9:739 RichterStateWalk
 * WHAT IT DOES: State 1, walking: a floor under him, or one pixel lower, or he falls; then the first that applies of a jump, the
 * item crash, an item or the whip, a ledge to climb, up (crouch). Otherwise the animation steps, and the pad held his way keeps him
 * walking; held the other way with button II, he steps back; else he stands.
 * WAITS: no.
 */
void player_state_walk(void)
{
    Object *o = richter();
    Ledge ledge;
    uint8_t held;

    player_read_columns();
    if (!player_floor_check(NULL)) {
        object_add_px_y_in_screen(o, 1);
        player_read_columns();
        if (!player_floor_check(NULL)) {
            player_to_fall();
            return;
        }
    }
    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    player_land_on_floor();
    if (player_try_item_crash()) {
        player_to_hurt_air();
        return;
    }
    if (player_use_item()) {
        player_attack();
        return;
    }
    ledge = player_ledge_check();
    if (ledge.kind != LEDGE_NONE) {
        player_climb_start(&ledge);
        return;
    }
    if (player_up_held()) {
        player_crouch();
        return;
    }
    player_animation_tick();
    held = g.pad_held;
    if (held & (o->facing_left == FACING_RIGHT ? PAD_RIGHT_BIT : PAD_LEFT_BIT)) {
        o->animation = ANIM_WALK;
        player_speed_walk();
        return;
    }
    if ((g.pad_held & PAD_ATTACK_BIT) && (g.pad_held & (o->facing_left == FACING_RIGHT ? PAD_LEFT_BIT : PAD_RIGHT_BIT))) {
        o->animation = ANIM_WALK_BACK;
        player_speed_backstep();
        return;
    }
    player_stand();
}

/* ---- state 2: crouching ---- */

/*
 * @routine 01B9:86E RichterCrouchStep0
 * WHAT IT DOES: Crouched: reads the ground, falls if nothing is below; then a jump, the item crash, an item or the whip from
 * the crouch; with up let go he starts to rise (animation $0D, step 4); held, a left or right press alone turns him that way
 * (both or neither leave him).
 * WAITS: no.
 */
static void crouch_step_down(void)
{
    bool right_pressed, left_pressed;

    player_read_columns();
    if (player_has_no_footing()) {
        player_to_fall();
        return;
    }
    player_land_on_floor();
    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    if (player_try_item_crash()) {
        player_to_hurt_air();
        return;
    }
    if (player_use_item()) {
        player_crouch_attack();
        return;
    }
    if (!player_up_held()) {
        player_animation_set(ANIM_RISE);
        SUBSTATE(richter()) = CROUCH_STEP_RISE;
        return;
    }
    /* RichterCrouchStep0: a press of right alone or of left alone turns him (both or neither leave him) */
    right_pressed = (g.pad_pressed & PAD_RIGHT_BIT) != 0;
    left_pressed = (g.pad_pressed & PAD_LEFT_BIT) != 0;
    if (right_pressed != left_pressed)
        richter()->facing_left = left_pressed ? FACING_LEFT : FACING_RIGHT;
}

/*
 * @routine 01B9:8C7 RichterCrouchStep1
 * WHAT IT DOES: Attacking from the crouch: reads the ground (nothing below falls attacking); turns with a press while the attack
 * is young; with up let go before it is far along, stands (state 0, animation 3, the animation steps); else waits for the
 * animation's end, then is down again (frame $0E, step 0).
 * WAITS: no. (The animation's wait returns past this routine while it runs.)
 */
static void crouch_step_attack(void)
{
    Object *o = richter();

    player_read_columns();
    if (player_has_no_footing()) {
        player_fall_attacking();
        return;
    }
    player_land_on_floor();
    if (ANIMATION_AT(o) < ATTACK_TURN_UNTIL)
        player_turn_on_press();
    if (ANIMATION_AT(o) < ATTACK_CROUCH_UNTIL && !player_up_held()) {
        o->state = STATE_STAND;
        o->animation = ATTACK_STAND_ANIMATION;
        player_animation_tick();
        return;
    }
    if (!player_animation_wait())
        return;
    g.attack_kind = 0;
    o->frame = ANIM_CROUCHED;
    SUBSTATE(o) = CROUCH_STEP_DOWN;
}

/*
 * @routine 01B9:907 RichterCrouchStep3
 * WHAT IT DOES: The crouch's end: overrides off; reads the ground, falls if nothing is below; a jump, the item crash, an item
 * or the whip; else waits for the animation's end and goes back to step 0.
 * WAITS: no. (The animation's wait returns past this routine while it runs.)
 */
static void crouch_step_end(void)
{
    player_pad_overrides_off();
    player_read_columns();
    if (player_has_no_footing()) {
        player_to_fall();
        return;
    }
    player_land_on_floor();
    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    if (player_try_item_crash()) {
        player_to_hurt_air();
        return;
    }
    if (player_use_item()) {
        player_crouch_attack();
        return;
    }
    if (!player_animation_wait())
        return;
    SUBSTATE(richter()) = CROUCH_STEP_DOWN;
}

/*
 * @routine 01B9:937 RichterCrouchStep4
 * WHAT IT DOES: Rising from the crouch: reads the ground, falls if nothing is below; a jump, the item crash, a standing attack; else
 * waits for the animation's end and stands.
 * WAITS: no. (The animation's wait returns past this routine while it runs.)
 */
static void crouch_step_rise(void)
{
    player_read_columns();
    if (player_has_no_footing()) {
        player_to_fall();
        return;
    }
    player_land_on_floor();
    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    if (player_try_item_crash()) {
        player_to_hurt_air();
        return;
    }
    if (player_use_item()) {
        player_attack();
        return;
    }
    if (!player_animation_wait())
        return;
    player_stand();
}

/*
 * @routine 01B9:85E RichterStateCrouch
 * WHAT IT DOES: State 2, crouching: runs the step's handler (the record's table of five words by the step): down, attacking,
 * nothing (step 2), the crouch's end, or rising.
 * WAITS: no.
 */
void player_state_crouch(void)
{
    switch (SUBSTATE(richter())) {
    case CROUCH_STEP_DOWN:
        crouch_step_down();
        break;
    case CROUCH_STEP_ATTACK:
        crouch_step_attack();
        break;
    case CROUCH_STEP_NOTHING:
        break;   /* RichterStateCrouch: the table's word for step 2 is A8AA, an RTS */
    case CROUCH_STEP_END:
        crouch_step_end();
        break;
    case CROUCH_STEP_RISE:
        crouch_step_rise();
        break;
    default:
        /* RichterCrouchHandlers (0xA864, sector $1BA off $064) has five words, steps 0 to 4: A86E A8C7 A8AA A907 A937; the word
         * after them (2320) is not code. */
        fprintf(stderr, "player_state_crouch: step %u, the table has 5 steps (0 to 4)\n", SUBSTATE(richter()));
        exit(1);
    }
}
