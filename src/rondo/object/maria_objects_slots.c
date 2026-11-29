/*
 * Maria's objects (her overlay, bank $6E): the companions in slots 1 and 2, their handlers by kind, and the wait on
 * an object's animation that ends its caller.
 *
 * A handler reads its slot from zRichterObject, as the assembly's LDX does, and returns the X it leaves: the run of
 * the companions (and of the other objects, MariaRunObjects) goes on from it and reads nothing else.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, SLOT_FIRST_COMPANION = 1, SLOT_END_COMPANIONS = 3,
    STATE_HIT = 9, COMPANION_ANIMATION = 3, COMPANION_SPRITE_SET = 3, COMPANION_FOOT_ROWS = 0x10,
    COMPANION_ON_FLOOR = 0x08, COMPANION_HOLD = 0x10, COMPANION_END_SCRIPT = 8, COMPANION_HIT_TIMER = 8,
    SUB_MODE_ENDING = 3,
    KIND3_SPRITE_SET = 1, KIND3_FRAME = 0x2B, KIND3_TIMER = 0x80, KIND4_SPRITE_SET = 3, KIND4_ANIMATION = 0x13,
    HANDLER_NONE = 0xC703, HANDLER_KIND1 = 0xC58D, HANDLER_KIND3 = 0xC645, HANDLER_KIND4 = 0xC67A
};

#define MariaCompanionYOffsets_TBL MariaCompanionYOffsets
#define MariaCompanionXOffsets_TBL MariaCompanionXOffsets
#define MariaCompanionHandlers_TBL MariaCompanionHandlers

uint8_t MariaObjectTake2FE8(uint8_t object);                        /* object/richter_objects.c */


/*
 * @routine 01E4:584 MariaObjectAnimationWait
 * @run 6E:DD84
 * WHAT IT DOES: Steps an object's animation and, unless the tick left Z set (the animation stopped or a frame of 0),
 * returns to its caller's caller: the caller's own work waits for the animation.
 * HOW: MariaObjectAnimationTick; on Z clear the caller's return address is pulled (PLA PLA).
 * WAITS: no.
 * Entry: X the object. Exit: X kept. Returns true when it dropped the caller's return address (the tick left Z
 * clear): the caller then ends at once, and its caller (a run of the objects) reads X only. Its one caller
 * (MariaObjectKind1) loads A after a false.
 */
bool MariaObjectAnimationWait(uint8_t object)
{
    AnimationStep tick;

    JSR_AT(0xDD87, tick = MariaObjectAnimationTick(object));
    if (animation_z(tick)) {
        return false;
    }
    (void)pull8();
    (void)pull8();
    return true;
}

void abi_MariaObjectAnimationWait(void)
{
    (void)MariaObjectAnimationWait(cpu.x);
}


/*
 * @routine 01E1:52F MariaObjectAtPlayerPlace
 * @run 6E:C52F
 * WHAT IT DOES: RichterObjectAtPlayerPlace at her address, the same bytes: puts an object where she is.
 * HOW: RichterObjectAtPlayerPlace's body.
 * WAITS: no.
 * Entry: X the object. Exit: X and Y kept. Its callers read only X after it.
 */
void MariaObjectAtPlayerPlace(uint8_t object)
{
    uint8_t value;

    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->x_hi[OBJECT_PLAYER]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    WR8(ZP->temp02, value);
    value = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    WR8(ZP->temp03, value);
    value = RD8(ZP->temp00);
    WR8(OBJ->x_lo[object], value);
    value = RD8(ZP->temp01);
    WR8(OBJ->x_hi[object], value);
    value = RD8(ZP->temp02);
    WR8(OBJ->y_lo[object], value);
    value = RD8(ZP->temp03);
    WR8(OBJ->y_hi[object], value);
}

void abi_MariaObjectAtPlayerPlace(void)
{
    MariaObjectAtPlayerPlace(cpu.x);
}


/*
 * @routine 01E1:58D MariaObjectKind1
 * @run 6E:C58D
 * WHAT IT DOES: The handler of her companions of kinds 1 and 2. State 0: after OBJ_ANIM_TIMER runs out, animation 3,
 * sprite set 3, state 1, a place beside her by slot and the frame tick (OBJ_WORK_E, MariaCompanionYOffsets and
 * MariaCompanionXOffsets), and a terrain read $10 rows below her: on ground (bit 3) the timer is set to $10. State 1:
 * while its timer runs, rises from its place one row a frame more (OBJ_WORK_D counts the rows) as its animation runs;
 * it ends when its animation ends with her hit timer below 8, her invincibility on or the game in sub-mode 3; at the
 * end of its own timer it starts script 8 and is cleared.
 * HOW: The stage overlay's read at $8006; MariaObjectAnimationWait, which ends this handler while the animation runs.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
 */
uint8_t MariaObjectKind1(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index, value;
    Sum s;

    if (RD8(OBJ->state[slot]) != 0) {
        if (RD8(OBJ->anim_timer[slot]) != 0 && DEC8(OBJ->anim_timer[slot]) == 0) {
            push8(slot);
            JSR_AT(0xC606, MariaStartHitScript(COMPANION_END_SCRIPT));
            slot = pull8();
            ClearObject(slot);
            return slot;
        }
        index = RD8(OBJ->work_e[slot]);
        value = (uint8_t)(~RD8(OBJ->work_d[slot]) + 1);
        value = (uint8_t)(value + TBL8(MariaCompanionYOffsets, index));
        WR8(OBJ->y_lo[slot], (uint8_t)(value + RD8(OBJ->y_lo[OBJECT_PLAYER])));
        INC8(OBJ->work_d[slot]);
        jsr_push(0xC624);
        if (MariaObjectAnimationWait(slot)) {
            return slot;                                  /* the wait returned to the run of the companions */
        }
        jsr_pop();
        if (RD8(OBJ->anim_timer[OBJECT_PLAYER]) >= COMPANION_HIT_TIMER && RD8(PVARS->invincible_timer) == 0
            && RD8(ZP->game_sub_mode) != SUB_MODE_ENDING) {
            WR8(OBJ->work_d[slot], 0);
            WR8(OBJ->state[slot], 0);
            return slot;
        }
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0 && DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    JSR_AT(0xC5A3, (void)MariaObjectSetAnimation(slot, COMPANION_ANIMATION));
    WR8(OBJ->sprite_set[slot], COMPANION_SPRITE_SET);
    INC8(OBJ->state[slot]);
    WR8(ZP->temp00, (uint8_t)(slot - 1));
    index = (uint8_t)(RD8(ZP->frame_tick) & 0x02);
    index = (uint8_t)(index | RD8(ZP->temp00));
    WR8(OBJ->work_e[slot], index);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    s = add_bytes(value, TBL8(MariaCompanionYOffsets, index), false);
    WR8(OBJ->y_lo[slot], s.value);
    value = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    WR8(OBJ->y_hi[slot], add_bytes(0, value, s.carry).value);
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->x_lo[slot], (uint8_t)(value + TBL8(MariaCompanionXOffsets, index)));
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, value);
    WR8(ZP->temp01, 0);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    s = add_bytes(value, COMPANION_FOOT_ROWS, false);
    WR8(ZP->temp02, s.value);
    s = add_bytes(s.value, 0, s.carry);                   /* ADC #0 of the low byte: the high byte of the point */
    WR8(ZP->temp03, s.value);
    if (s.carry) {
        return slot;
    }
    jsr_push(0xC5EC);
    value = maria_tile_read(slot, s).answer;
    jsr_pop();
    if (value & COMPANION_ON_FLOOR) {
        WR8(OBJ->anim_timer[slot], COMPANION_HOLD);
    }
    return slot;
}

void abi_MariaObjectKind1(void)
{
    cpu.x = MariaObjectKind1();
}


/*
 * @routine 01E1:645 MariaObjectKind3
 * @run 6E:C645
 * WHAT IT DOES: The handler of her companion of kind 3: cleared when she is hit (her state 9). State 0: where she
 * is, OBJ_SPRITE_FLIP from hers, sprite set 1, frame $2B, timer $80, state 1. State 1: stays where she is, marked,
 * until its timer runs out, then is cleared.
 * HOW: MariaObjectTake2FE8, MariaObjectAtPlayerPlace, MariaObjectMarkOn; the tail JMPs to MariaObjectNextState and
 * MariaObjectClear.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
 */
uint8_t MariaObjectKind3(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
        MariaObjectClear(slot);
        return slot;
    }
    if (RD8(OBJ->state[slot]) == 0) {
        JSR_AT(0xC656, (void)MariaObjectTake2FE8(slot));
        JSR_AT(0xC659, MariaObjectAtPlayerPlace(slot));
        WR8(OBJ->sprite_set[slot], KIND3_SPRITE_SET);
        WR8(OBJ->frame[slot], KIND3_FRAME);
        WR8(OBJ->anim_timer[slot], KIND3_TIMER);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xC66E, MariaObjectAtPlayerPlace(slot));
    JSR_AT(0xC671, (void)MariaObjectMarkOn(slot));
    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        MariaObjectClear(slot);
    }
    return slot;
}

void abi_MariaObjectKind3(void)
{
    cpu.x = MariaObjectKind3();
}


/*
 * @routine 01E1:67A MariaObjectKind4
 * @run 6E:C67A
 * WHAT IT DOES: The handler of her companions of kinds 4 and 5: cleared when she is hit (her state 9). State 0:
 * from her (MariaObjectFromPlayer), marked, at its place beside her, sprite set 3, animation $13, state 1. State 1:
 * moves, and stays at its place while its animation runs; cleared when it ends.
 * HOW: MariaObjectPlaceByState (a BSR, then run on into at the end); MariaObjectMove, MariaObjectAnimationRunning.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); its caller reads nothing else.
 */
uint8_t MariaObjectKind4(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    AnimationStep running;

    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
        MariaObjectClear(slot);
        return slot;
    }
    if (RD8(OBJ->state[slot]) == 0) {
        JSR_AT(0xC68B, (void)MariaObjectFromPlayer(slot));
        JSR_AT(0xC68E, (void)MariaObjectMarkOn(slot));
        JSR_AT(0xC690, MariaObjectPlaceByState(slot));
        WR8(OBJ->sprite_set[slot], KIND4_SPRITE_SET);
        JSR_AT(0xC69A, (void)MariaObjectSetAnimation(slot, KIND4_ANIMATION));
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xC6A0, (void)MariaObjectMove(slot));
    JSR_AT(0xC6A3, running = MariaObjectAnimationRunning(slot));
    if (animation_z(running)) {
        MariaObjectClear(slot);
        return slot;
    }
    MariaObjectPlaceByState(slot);                        /* on into it */
    return slot;
}

void abi_MariaObjectKind4(void)
{
    cpu.x = MariaObjectKind4();
}


/*
 * @routine 01E1:6E3 MariaRunCompanions
 * @run 6E:C6E3
 * WHAT IT DOES: Runs her companions in slots 1 and 2.
 * HOW: zRichterObject the slot, a BSR to MariaRunCompanionKind; X as the handler left it, one up, until 3.
 * WAITS: no.
 * Entry: nothing. Exit: X 3; its one caller (MariaRunObjects) loads X next and reads nothing else.
 */
void MariaRunCompanions(void)
{
    uint8_t slot = SLOT_FIRST_COMPANION;

    do {
        WR8(ZP->richter_object, slot);
        JSR_AT(0xC6E9, slot = MariaRunCompanionKind(slot));
        slot++;
    } while (slot != SLOT_END_COMPANIONS);
}

void abi_MariaRunCompanions(void)
{
    MariaRunCompanions();
    cpu.x = SLOT_END_COMPANIONS;
}


/*
 * @routine 01E1:6EF MariaRunCompanionKind
 * @run 6E:C6EF
 * WHAT IT DOES: Runs a companion's handler by its kind (MariaCompanionHandlers: none, kinds 1 and 2, kind 3, kinds 4
 * and 5).
 * HOW: OBJ_KIND doubled; the JMP (table,X). A word past the four handlers goes to the routine at it.
 * WAITS: no.
 * Entry: X the slot. Exit: X (the result) as the handler leaves it.
 */
uint8_t MariaRunCompanionKind(uint8_t slot)
{
    uint8_t doubled = (uint8_t)(RD8(OBJ->kind[slot]) << 1);
    uint8_t lo;
    uint16_t target;

    lo = TBL8(MariaCompanionHandlers, doubled);
    target = (uint16_t)(lo | (TBL8(MariaCompanionHandlers, doubled + 1) << 8));
    switch (target) {
    case HANDLER_NONE:
        return MariaObjectSlot();
    case HANDLER_KIND1:
        return MariaObjectKind1();
    case HANDLER_KIND3:
        return MariaObjectKind3();
    case HANDLER_KIND4:
        return MariaObjectKind4();
    default:
        cpu.x = doubled;                                  /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaRunCompanionKind(void)
{
    cpu.x = MariaRunCompanionKind(cpu.x);
}
