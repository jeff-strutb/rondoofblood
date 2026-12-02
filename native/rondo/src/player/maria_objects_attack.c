/*
 * maria_objects_attack.c: kind 1, Maria's attack's object (maria_attack_slot starts it in slot 3 or 4), and kind 5, item 5 (the
 * throw puts it in slot 5, or 8; the second of its pair, in the next slot, flies the other way).
 *
 * The attack's object starts beside her, flies out falling and slowing, turns and falls, then homes back on her hitbox's middle;
 * it is emptied when it reaches her. Item 5's object is the same object with its own speeds, falls faster and has a sprite
 * attribute of its own. Each handler steps one object by its state: 0 start, 1 fly, 2 fall, 3 return.
 */
#include "player/maria_e2.h"
#include "player/maria_objects_internal.h"

enum {
    ITEM5_FIRST = 5, ITEM5_SECOND = 8, KIND_ITEM5 = 5,
    START_ACROSS = 0x0A, START_DOWN_STANDING = -13, START_DOWN_CROUCHING = 3,
    ATTACK_HALF = 8, ATTACK_HITBOX_DX = -4,
    ATTACK_VX_ENTRY = 0, ATTACK_VY_ENTRY = 1, ATTACK_FALL_START = 0xFFF0, ATTACK_POWER = 5,
    TURN_VY_ENTRY = 2, TURN_FALL = 0x0006,
    RETURN_SPEED = 0x0300, RETURN_STANDING_UP = 13,
    ITEM5_VX_ENTRY = 4, ITEM5_VY_ENTRY = 5, ITEM5_FALL = 0x0044, ITEM5_ATTRIBUTE = 0x85,
    ANIMATION_START = 0, ANIMATION_TURN = 1, ANIMATION_RETURN = 2
};

/*
 * @routine 01E1:77B MariaAttackStart
 * WHAT IT DOES: Starts her attack's object: takes her facing and sprite flip; $0A across and $0D up from her ($0A across and 3
 * down when she crouches); an 8 by 8 hitbox $04 to the left, live; its X speed from entry 0 of the speeds the way it faces, its Y
 * speed from entry 1; falling by $FFF0 a frame, attack power 5; then animation 0 and its next state.
 * WAITS: no.
 */
static void attack_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_from_player(slot);
    maria_object_at_player(slot, START_ACROSS, START_DOWN_STANDING);
    if (maria()->state == MARIA_STATE_CROUCH)
        maria_object_at_player(slot, START_ACROSS, START_DOWN_CROUCHING);
    o->hitbox_half_h = ATTACK_HALF;
    o->hitbox_half_w = ATTACK_HALF;
    o->hitbox_dx = (uint8_t)ATTACK_HITBOX_DX;
    o->hitbox_on = 1;
    maria_set_velocity_x_from_table(slot, ATTACK_VX_ENTRY);
    maria_object_facing_velocity(slot);
    maria_set_velocity_y_from_table(slot, ATTACK_VY_ENTRY);
    OBJECT_FALL_LO(o) = (uint8_t)ATTACK_FALL_START;
    OBJECT_FALL_HI(o) = (uint8_t)(ATTACK_FALL_START >> 8);
    OBJECT_ATTACK_POWER(o) = ATTACK_POWER;
    maria_object_start_animation(slot, ANIMATION_START);
}

/*
 * @routine 01E1:7DA MariaAttackFly
 * @routine 01E2:134 MariaItem5Fly
 * WHAT IT DOES: Her attack's object flying out (item 5's too): its animation runs, it moves with the scroll and falls, and it
 * slows; when its X speed changes sign it turns: Y speed from entry 2, falling by $0006 a frame, animation 1 and its next state.
 * WAITS: no.
 */
static void attack_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_animation_tick(slot);
    maria_object_move(slot);
    maria_object_fall_capped(slot);
    if (!maria_object_accelerate(slot))
        return;
    maria_set_velocity_y_from_table(slot, TURN_VY_ENTRY);
    OBJECT_FALL_LO(o) = (uint8_t)TURN_FALL;
    OBJECT_FALL_HI(o) = (uint8_t)(TURN_FALL >> 8);
    maria_object_start_animation(slot, ANIMATION_TURN);
}

/*
 * @routine 01E1:7FF MariaAttackFall
 * @routine 01E2:145 MariaItem5Fall
 * WHAT IT DOES: Her attack's object after its turn (item 5's too): emptied when it reaches her; otherwise it moves (not with the
 * scroll) and falls, and when its animation ends it takes the angle back toward her for the way it faces (work_d), animation 2
 * and its next state.
 * WAITS: no.
 */
static void attack_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (maria_object_near_player(slot)) {
        object_clear(slot);
        return;
    }
    maria_object_move_by_velocity(slot);
    maria_object_fall_capped(slot);
    if (!maria_object_animation_ended_after_tick(slot))
        return;
    o->work_d = maria_table8(MT_ATTACK_ANGLES, o->facing_left);
    maria_object_start_animation(slot, ANIMATION_RETURN);
}

/*
 * @routine 01E1:825 MariaAttackReturn
 * @routine 01E2:148 MariaItem5Return
 * WHAT IT DOES: Her attack's object homing back (item 5's too): emptied when it reaches her; otherwise it moves, its animation
 * runs, and it is pointed at speed $0300 at her hitbox's middle: her place moved by her hitbox's Y offset (signed) and $0D up
 * unless she crouches. (The original moves her Y to that point, aims, and puts it back; here the point is only computed.)
 * WAITS: no.
 */
static void attack_return(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *she = maria();
    uint16_t her_x = (uint16_t)(she->x_hi << 8 | she->x_lo);
    uint16_t aim_y = (uint16_t)((she->y_hi << 8 | she->y_lo) + (uint16_t)(int16_t)(int8_t)she->hitbox_dy);

    if (maria_object_near_player(slot)) {
        object_clear(slot);
        return;
    }
    maria_object_move_by_velocity(slot);
    maria_object_animation_tick(slot);
    if (she->state != MARIA_STATE_CROUCH)
        aim_y = (uint16_t)(aim_y - RETURN_STANDING_UP);
    object_set_velocity(o, velocity_from_angle(angle_between((uint16_t)(o->x_hi << 8 | o->x_lo),
                                                             (uint16_t)(o->y_hi << 8 | o->y_lo), her_x, aim_y),
                                               RETURN_SPEED));
}

/*
 * @routine 01E1:76D MariaAttackObject
 * WHAT IT DOES: The handler of kind 1, her attack's object: the step of its state (0 start, 1 fly, 2 fall, 3 return).
 * WAITS: no.
 */
void maria_attack_object(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: attack_start(slot); break;
    case 1: attack_fly(slot); break;
    case 2: attack_fall(slot); break;
    case 3: attack_return(slot); break;
    default:                                            /* the original's table has four words; no object has a later state */
        break;
    }
}

/*
 * @routine 01E1:8F6 MariaItem5Start
 * @routine 01E1:8ED MariaItem5Pair
 * WHAT IT DOES: Starts item 5 as her attack's object starts, with X speed from entry 4, Y speed from entry 5, falling by $0044 a
 * frame and sprite attribute $85. From slot 5 or 8 it is the first of a pair: it puts kind 5 in the next slot (the second, which
 * starts the ordinary way on its turn) and starts with her facing turned the other way, which it puts back afterwards.
 * WAITS: no.
 */
static void item5_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t facing = maria()->facing_left;

    if (slot == ITEM5_FIRST || slot == ITEM5_SECOND) {
        g.objects[slot + 1].kind = KIND_ITEM5;
        maria()->facing_left = (uint8_t)((facing ^ 0x01) & 0x01);
    }
    attack_start(slot);
    maria_set_velocity_x_from_table(slot, ITEM5_VX_ENTRY);
    maria_object_facing_velocity(slot);
    maria_set_velocity_y_from_table(slot, ITEM5_VY_ENTRY);
    OBJECT_FALL_LO(o) = (uint8_t)ITEM5_FALL;
    OBJECT_FALL_HI(o) = (uint8_t)(ITEM5_FALL >> 8);
    o->sprite_attr = ITEM5_ATTRIBUTE;
    maria()->facing_left = facing;
}

/*
 * @routine 01E1:8DF MariaItem5
 * WHAT IT DOES: The handler of kind 5, item 5: the step of its state (0 start, 1 fly, 2 fall, 3 return); fly, fall and return are
 * her attack's.
 * WAITS: no.
 */
void maria_item5(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: item5_start(slot); break;
    case 1: attack_fly(slot); break;
    case 2: attack_fall(slot); break;
    case 3: attack_return(slot); break;
    default:                                            /* the original's table has four words; no object has a later state */
        break;
    }
}
