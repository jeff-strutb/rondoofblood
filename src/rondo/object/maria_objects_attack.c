/*
 * Maria's objects (her overlay, bank $6E): kind 1, her attack's object (MariaAttackSlot starts it in slot 3 or 4),
 * and kind 5, item 5 (MariaThrowItem puts it in slot 5, or 8; the second of its pair, in the next slot, flies the
 * other way).
 *
 * The attack's object starts beside her, flies out falling and slowing, turns and falls, then homes back on her
 * hitbox's middle; it is cleared when it reaches her.
 *
 * A handler and its state routines read the slot from zRichterObject, as the assembly's LDX does, and return the X
 * they leave, which is all MariaRunObjects reads.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, STATE_CROUCH = 2, ITEM5_FIRST = 5, ITEM5_SECOND = 8, KIND_ITEM5 = 5,
    START_ACROSS = 0x0A, START_DOWN = 0xF3, CROUCH_DOWN = 0x03, ATTACK_HALF = 0x08, ATTACK_DX = 0xFC,
    FALL_START_LO = 0xF0, FALL_START_HI = 0xFF, ATTACK_WORK_N = 5,
    TURN_VY = 2, TURN_FALL_LO = 0x06, RETURN_SPEED_HI = 0x03, RETURN_STANDING_DOWN = 0xF3,
    ITEM5_VX = 4, ITEM5_VY = 5, ITEM5_FALL_LO = 0x44, ITEM5_ATTR = 0x85, STATE2 = 2, STATE2_WORK_A = 6,
    ATTACK_START = 0xC77B, ATTACK_FLY = 0xC7DA, ATTACK_FALL = 0xC7FF, ATTACK_RETURN = 0xC825,
    ITEM5_START = 0xC8F6, ITEM5_FLY = 0xC934, ITEM5_FALL = 0xC945, ITEM5_RETURN = 0xC948
};

#define MariaAttackStates_TBL MariaAttackStates
#define MariaAttackAngles_TBL MariaAttackAngles
#define MariaItem5States_TBL MariaItem5States


/*
 * @routine 01E1:76D MariaAttackObject
 * @run 6E:C76D
 * WHAT IT DOES: The handler of kind 1, her attack's object: its state's step (MariaAttackStates: start, fly, fall,
 * return).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaAttackObject(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xC770, index = MariaStateDoubled().first);
    lo = TBL8(MariaAttackStates, index);
    target = (uint16_t)(lo | (TBL8(MariaAttackStates, index + 1) << 8));
    switch (target) {
    case ATTACK_START:
        return MariaAttackStart();
    case ATTACK_FLY:
        return MariaAttackFly();
    case ATTACK_FALL:
        return MariaAttackFall();
    case ATTACK_RETURN:
        return MariaAttackReturn();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaAttackObject(void)
{
    cpu.x = MariaAttackObject();
}


/*
 * @routine 01E1:77B MariaAttackStart
 * @run 6E:C77B
 * WHAT IT DOES: Starts her attack's object: from her (facing and sprite flip), $0A across and $0D up from her ($0A
 * across and 3 down when she crouches), an 8 by 8 hitbox $04 to the left, live; its X speed from entry 0 the way it
 * faces, Y speed entry 1, falling by $FFF0 a frame, OBJ_WORK_N 5; then animation 0 and its next state.
 * HOW: MariaObjectFromPlayer, MariaObjectAtPlayer, the velocity tables, MariaObjectFacingVelocity; on into
 * MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); its callers read only X after it.
 */
uint8_t MariaAttackStart(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xC780, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, START_ACROSS);
    WR8(ZP->temp06, START_DOWN);
    JSR_AT(0xC78B, (void)MariaObjectAtPlayer(slot));
    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_CROUCH) {
        WR8(ZP->temp04, START_ACROSS);
        WR8(ZP->temp06, CROUCH_DOWN);
        JSR_AT(0xC79D, (void)MariaObjectAtPlayer(slot));
    }
    WR8(OBJ->hitbox_half_h[slot], ATTACK_HALF);
    WR8(OBJ->hitbox_half_w[slot], ATTACK_HALF);
    WR8(OBJ->hitbox_dx[slot], ATTACK_DX);
    WR8(OBJ->hitbox_on[slot], 1);
    JSR_AT(0xC7B6, (void)MariaSetVelocityXFromTable(slot, 0));
    JSR_AT(0xC7B9, (void)MariaObjectFacingVelocity(slot));
    JSR_AT(0xC7BE, (void)MariaSetVelocityYFromTable(slot, 1));
    WR8(OBJ->fall_lo[slot], FALL_START_LO);
    WR8(OBJ->fall_hi[slot], FALL_START_HI);
    WR8(OBJ->work_n[slot], ATTACK_WORK_N);
    MariaObjectStartAnimation(slot, 0);                   /* on into it, A 0 */
    return slot;
}

void abi_MariaAttackStart(void)
{
    cpu.x = MariaAttackStart();
}


/*
 * @routine 01E1:7DA MariaAttackFly
 * @run 6E:C7DA
 * WHAT IT DOES: Her attack's object flying out: its animation runs, it moves and falls, and it slows; when its X
 * speed changes sign it turns: Y speed entry 2, falling by $0006 a frame, animation 1 and its next state.
 * HOW: MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped, MariaObjectAccelerate (Z clear on the sign's
 * change); the tail JMP to MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaAttackFly(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    Ended turned;

    JSR_AT(0xC7DF, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xC7E2, (void)MariaObjectMove(slot));
    JSR_AT(0xC7E5, (void)MariaObjectFallCapped(slot));
    JSR_AT(0xC7E8, turned = MariaObjectAccelerate(slot));
    if (turned.a == 0) {                                  /* its sign bit did not change */
        return slot;
    }
    JSR_AT(0xC7EF, (void)MariaSetVelocityYFromTable(slot, TURN_VY));
    WR8(OBJ->fall_lo[slot], TURN_FALL_LO);
    WR8(OBJ->fall_hi[slot], 0);
    MariaObjectStartAnimation(slot, 1);
    return slot;
}

void abi_MariaAttackFly(void)
{
    cpu.x = MariaAttackFly();
}


/*
 * @routine 01E1:7FF MariaAttackFall
 * @run 6E:C7FF
 * WHAT IT DOES: Her attack's object after its turn: cleared when it reaches her; otherwise it moves and falls, and
 * when its animation ends it takes the angle back toward her by its facing (MariaAttackAngles, into OBJ_WORK_D),
 * animation 2 and its next state.
 * HOW: MariaObjectNearPlayer (C set when it is at her), MariaObjectApplyVelocity, MariaObjectFallCapped,
 * MariaObjectAnimationRunning; the tail JMPs to ClearObject and MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaAttackFall(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    Ended near;
    AnimationStep running;

    JSR_AT(0xC804, near = MariaObjectNearPlayer(slot));
    if (near.c) {
        ClearObject(slot);
        return slot;
    }
    JSR_AT(0xC809, (void)MariaObjectApplyVelocity(slot));
    JSR_AT(0xC80C, (void)MariaObjectFallCapped(slot));
    JSR_AT(0xC80F, running = MariaObjectAnimationRunning(slot));
    if (!animation_z(running)) {
        return slot;
    }
    WR8(OBJ->work_d[slot], TBL8(MariaAttackAngles, RD8(OBJ->facing_left[slot])));
    MariaObjectStartAnimation(slot, 2);
    return slot;
}

void abi_MariaAttackFall(void)
{
    cpu.x = MariaAttackFall();
}


/*
 * @routine 01E1:825 MariaAttackReturn
 * @run 6E:C825
 * WHAT IT DOES: Her attack's object homing back: cleared when it reaches her; otherwise it moves, its animation
 * runs, and it is pointed at speed $0300 at her hitbox's middle (her Y moved by her OBJ_HITBOX_DY, and $0D up unless
 * she crouches, for the angle, then put back).
 * HOW: MariaObjectNearPlayer, MariaObjectApplyVelocity, MariaObjectAnimationTick; her Y on the stack around
 * AngleToPlayer and SetVelocityFromAngle (the kernel's vectors at $404B and $4048).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaAttackReturn(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value, angle;
    Ended near;
    Sum s;

    JSR_AT(0xC82A, near = MariaObjectNearPlayer(slot));
    if (near.c) {
        ClearObject(slot);
        return slot;
    }
    JSR_AT(0xC82F, (void)MariaObjectApplyVelocity(slot));
    JSR_AT(0xC832, (void)MariaObjectAnimationTick(slot));
    WR8(ZP->temp00, 0);
    if (RD8(OBJ->hitbox_dy[OBJECT_PLAYER]) & 0x80) {
        DEC8(ZP->temp00);
    }
    /* Her Y, kept on the stack while it is moved to her point for the aim. */
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    push8(value);
    s = add_bytes(value, RD8(OBJ->hitbox_dy[OBJECT_PLAYER]), false);
    WR8(OBJ->y_lo[OBJECT_PLAYER], s.value);
    value = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    push8(value);
    WR8(OBJ->y_hi[OBJECT_PLAYER], add_bytes(value, RD8(ZP->temp00), s.carry).value);
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_CROUCH) {
        value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
        s = add_bytes(value, RETURN_STANDING_DOWN, false);
        WR8(OBJ->y_lo[OBJECT_PLAYER], s.value);
        WR8(OBJ->y_hi[OBJECT_PLAYER], add_bytes(0xFF, RD8(OBJ->y_hi[OBJECT_PLAYER]), s.carry).value);
    }
    JSR_AT(0xC86A, angle = AngleToPlayer(slot).a);
    push8(angle);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, RETURN_SPEED_HI);
    angle = pull8();
    JSR_AT(0xC877, (void)SetVelocityFromAngle(angle, slot));
    WR8(OBJ->y_hi[OBJECT_PLAYER], pull8());
    WR8(OBJ->y_lo[OBJECT_PLAYER], pull8());
    return slot;
}

void abi_MariaAttackReturn(void)
{
    cpu.x = MariaAttackReturn();
}


/*
 * @routine 01E1:8DF MariaItem5
 * @run 6E:C8DF
 * WHAT IT DOES: The handler of kind 5, item 5: its state's step (MariaItem5States: start, fly, fall, return).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaItem5(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xC8E2, index = MariaStateDoubled().first);
    lo = TBL8(MariaItem5States, index);
    target = (uint16_t)(lo | (TBL8(MariaItem5States, index + 1) << 8));
    switch (target) {
    case ITEM5_START:
        return MariaItem5Start();
    case ITEM5_FLY:
        return MariaItem5Fly();
    case ITEM5_FALL:
        return MariaItem5Fall();
    case ITEM5_RETURN:
        return MariaItem5Return();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaItem5(void)
{
    cpu.x = MariaItem5();
}

/* $C906 on: her facing turned (when `turn`), then the attack's start and item 5's own speeds; her facing comes back
 * from the stack, where MariaItem5Start put it. */
static uint8_t item5_start_tail(uint8_t slot, bool turn)
{
    uint8_t value;

    if (turn) {
        value = (uint8_t)((RD8(OBJ->facing_left[OBJECT_PLAYER]) ^ 0x01) & 0x01);
        WR8(OBJ->facing_left[OBJECT_PLAYER], value);
    }
    JSR_AT(0xC913, slot = MariaAttackStart());
    JSR_AT(0xC918, (void)MariaSetVelocityXFromTable(slot, ITEM5_VX));
    JSR_AT(0xC91B, (void)MariaObjectFacingVelocity(slot));
    JSR_AT(0xC920, (void)MariaSetVelocityYFromTable(slot, ITEM5_VY));
    WR8(OBJ->fall_lo[slot], ITEM5_FALL_LO);
    WR8(OBJ->fall_hi[slot], 0);
    WR8(OBJ->sprite_attr[slot], ITEM5_ATTR);
    WR8(OBJ->facing_left[OBJECT_PLAYER], pull8());
    return slot;
}


/*
 * @routine 01E1:8ED MariaItem5Pair
 * @run 6E:C8ED
 * WHAT IT DOES: The first of item 5's pair (slot 5 or 8): puts the second in the next slot, then starts this one
 * facing the other way from her.
 * HOW: Entered by MariaItem5Start's branch, with her facing on the stack: OBJ_KIND 5 one slot up, her facing
 * flipped, then the start's tail.
 * WAITS: no.
 * Entry: X the slot; her facing on the stack (MariaItem5Start's PHA). Exit: X the slot (the result).
 */
uint8_t MariaItem5Pair(uint8_t slot)
{
    WR8(OBJ->kind[slot + 1], KIND_ITEM5);
    return item5_start_tail(slot, true);
}

void abi_MariaItem5Pair(void)
{
    cpu.x = MariaItem5Pair(cpu.x);
}


/*
 * @routine 01E1:8F6 MariaItem5Start
 * @run 6E:C8F6
 * WHAT IT DOES: Starts item 5 as her attack's object starts, with X speed entry 4, Y speed entry 5, falling by $0044
 * a frame and sprite attribute $85. From slot 5 or 8 it is the first of a pair (MariaItem5Pair).
 * HOW: Her facing on the stack; MariaAttackStart; the velocity tables and MariaObjectFacingVelocity.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem5Start(void)
{
    uint8_t slot;

    push8(RD8(OBJ->facing_left[OBJECT_PLAYER]));
    slot = RD8(ZP->richter_object);
    if (slot == ITEM5_FIRST || slot == ITEM5_SECOND) {
        return MariaItem5Pair(slot);
    }
    return item5_start_tail(slot, false);
}

void abi_MariaItem5Start(void)
{
    cpu.x = MariaItem5Start();
}


/*
 * @routine 01E2:134 MariaItem5Fly
 * @run 6E:C934
 * WHAT IT DOES: Item 5 flying out: as her attack's object.
 * HOW: The tail JMP to MariaAttackFly.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as MariaAttackFly: X the slot (the result).
 */
uint8_t MariaItem5Fly(void)
{
    return MariaAttackFly();
}

void abi_MariaItem5Fly(void)
{
    cpu.x = MariaItem5Fly();
}


/*
 * @routine 01E2:137 MariaObjectState2Work6
 * @run 6E:C937
 * WHAT IT DOES: In state 2, sets an object's OBJ_WORK_A to 6. Nothing is known to reach it: it follows
 * MariaItem5Fly's jump and no call, jump or table found goes to it.
 * HOW: A compare of OBJ_STATE with 2.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaObjectState2Work6(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == STATE2) {
        WR8(OBJ->work_a[slot], STATE2_WORK_A);
    }
}

void abi_MariaObjectState2Work6(void)
{
    MariaObjectState2Work6(cpu.x);
}


/*
 * @routine 01E2:145 MariaItem5Fall
 * @run 6E:C945
 * WHAT IT DOES: Item 5 after its turn: as her attack's object.
 * HOW: The tail JMP to MariaAttackFall.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as MariaAttackFall: X the slot (the result).
 */
uint8_t MariaItem5Fall(void)
{
    return MariaAttackFall();
}

void abi_MariaItem5Fall(void)
{
    cpu.x = MariaItem5Fall();
}


/*
 * @routine 01E2:148 MariaItem5Return
 * @run 6E:C948
 * WHAT IT DOES: Item 5 homing back: as her attack's object.
 * HOW: The tail JMP to MariaAttackReturn.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as MariaAttackReturn: X the slot (the result).
 */
uint8_t MariaItem5Return(void)
{
    return MariaAttackReturn();
}

void abi_MariaItem5Return(void)
{
    cpu.x = MariaItem5Return();
}
