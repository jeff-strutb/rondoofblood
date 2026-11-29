/*
 * Richter's own objects, from his overlay at $C000 (sector $1BD on): the whip and what he throws,
 * placed by him, marked, and made to flash while charged. Each acts on the object in X; slot 0 is
 * Richter himself.
 *
 * A body returns plain values; its wrapper works out what the assembly leaves in the registers
 * and flags.
 */
#include "machine.h"
#include "ram.h"
#include "routines.h"
#include "access.h"
#include "enemy_objects.h"
#include "richter.h"
#include "maria.h"

Regs claim_kind3_slot(uint8_t object, uint16_t clear_ret);   /* object/maria_objects.c */

enum {
    OBJECT_MARK = 0x10, OBJECT_STATE_QUICK = 6, OBJECT_QUICKEN = 4, OBJECT_FLASH_FIRST = 0x8E,
    OBJECT_FLASH_BIT = 0x80, OBJECT_CHARGE_FROM = 0x0C, OBJECT_FLASH_BASE = 0x0E, PLAYER = 0,
    OBJECT_FALL = 6, OBJECT_FALL_SLOW = 3, OBJECT_ANIMATION_STOPPED = 0xFF, OBJECT_ANIMATION_LOOPS = 0xFE
};

/* A, N, Z, C and V as an add leaves them. */
static void abi_exit_sum(Sum sum)
{
    cpu.a = sum.value;
    abi_nz(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

/* A the byte loaded last, N and Z from it. */
static void abi_exit_loaded_object(uint8_t value)
{
    cpu.a = value;
    abi_nz(value);
}

/* The frames a charged object flashes in place of: one flash frame for each. */
static const uint8_t flash_frames[] = { 0x07, 0x0E, 0x15, 0x1C };

/*
 * @routine 01BD:238 RichterObjectMarkOn
 * @run 6E:C238
 * WHAT IT DOES: Sets bit 4 of an object's OBJ_SPRITE_ATTR.
 * HOW: ORed in.
 * WAITS: no.
 * Entry: X object. Exit: A the new OBJ_SPRITE_ATTR, N and Z from it. X, Y, C and V kept.
 */
static uint8_t object_mark_on_body(uint8_t object)
{
    uint8_t flags = (uint8_t)(rd8((uint16_t)(OBJ_SPRITE_ATTR + object)) | OBJECT_MARK);

    wr8((uint16_t)(OBJ_SPRITE_ATTR + object), flags);
    return flags;
}

uint8_t RichterObjectMarkOn(uint8_t object)
{
    return object_mark_on_body(object);
}

void abi_RichterObjectMarkOn(void)
{
    cpu.a = RichterObjectMarkOn(cpu.x);
    abi_nz(cpu.a);
}

/*
 * @routine 01E1:37C MariaObjectMarkOn
 * @run 6E:C37C
 * WHAT IT DOES: RichterObjectMarkOn in Maria's player overlay (01DD), the same instructions at her address.
 * HOW: RichterObjectMarkOn's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectMarkOn.
 */
uint8_t MariaObjectMarkOn(uint8_t object)
{
    return object_mark_on_body(object);
}

void abi_MariaObjectMarkOn(void)
{
    cpu.a = MariaObjectMarkOn(cpu.x);
    abi_nz(cpu.a);
}

/*
 * @routine 01BD:3EC RichterObjectMarkOff
 * @run 6E:C3EC
 * WHAT IT DOES: Clears bit 4 of an object's OBJ_SPRITE_ATTR.
 * HOW: ANDed out.
 * WAITS: no.
 * Entry: X object. Exit: A the new OBJ_SPRITE_ATTR, N and Z from it. X, Y, C and V kept.
 */
uint8_t RichterObjectMarkOff(uint8_t object)
{
    uint8_t flags = (uint8_t)(rd8((uint16_t)(OBJ_SPRITE_ATTR + object)) & ~OBJECT_MARK);

    wr8((uint16_t)(OBJ_SPRITE_ATTR + object), flags);
    return flags;
}

void abi_RichterObjectMarkOff(void)
{
    cpu.a = RichterObjectMarkOff(cpu.x);
    abi_nz(cpu.a);
}

/*
 * @routine 01BD:401 RichterObjectTake2FE8
 * @run 6E:C401
 * WHAT IT DOES: Gives an object Richter's OBJ_SPRITE_FLIP, doubled.
 * HOW: Shifted up a place.
 * WAITS: no.
 * Entry: X object. Exit: A the value, N and Z from it, C Richter's bit 7. X, Y and V kept.
 */
uint8_t RichterObjectTake2FE8(uint8_t object)
{
    uint8_t player = rd8(OBJ_SPRITE_FLIP + PLAYER);

    wr8((uint16_t)(OBJ_SPRITE_FLIP + object), (uint8_t)(player << 1));
    return player;
}

static void take_2fe8_exit_shim(uint8_t player)
{
    cpu.a = (uint8_t)(player << 1);
    abi_nz(cpu.a);
    abi_flag(P_C, (player & 0x80) != 0);
}

void abi_RichterObjectTake2FE8(void)
{
    take_2fe8_exit_shim(RichterObjectTake2FE8(cpu.x));
}

/*
 * @routine 01E1:397 MariaObjectTake2FE8
 * @run 6E:C397
 * WHAT IT DOES: RichterObjectTake2FE8 in Maria's player overlay (01DD), the same bytes.
 * HOW: RichterObjectTake2FE8's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectTake2FE8.
 */
uint8_t MariaObjectTake2FE8(uint8_t object)
{
    return RichterObjectTake2FE8(object);
}

void abi_MariaObjectTake2FE8(void)
{
    take_2fe8_exit_shim(MariaObjectTake2FE8(cpu.x));
}

/*
 * @routine 01E1:387 MariaObjectFromPlayer
 * @run 6E:C387
 * WHAT IT DOES: Gives an object Maria's OBJ_SPRITE_FLIP, doubled, and her facing; the doubled byte is written twice.
 * HOW: The doubling once inline, then on into the copy of RichterObjectFromPlayer at $C38E, which calls
 * MariaObjectTake2FE8 and copies the facing.
 * WAITS: no.
 * Entry: X object. Exit: as RichterObjectFromPlayer.
 */
ObjectFromPlayer MariaObjectFromPlayer(uint8_t object)
{
    ObjectFromPlayer from;
    uint8_t player = rd8(OBJ_SPRITE_FLIP + PLAYER);

    wr8((uint16_t)(OBJ_SPRITE_FLIP + object), (uint8_t)(player << 1));
    jsr_push(0xC390);
    from.player_2fe8 = MariaObjectTake2FE8(object);
    jsr_pop();
    from.facing = rd8(OBJ_FACING_LEFT + PLAYER);
    wr8((uint16_t)(OBJ_FACING_LEFT + object), from.facing);
    return from;
}

void abi_MariaObjectFromPlayer(void)
{
    ObjectFromPlayer from = MariaObjectFromPlayer(cpu.x);

    cpu.a = from.facing;
    abi_nz(from.facing);
    abi_flag(P_C, (from.player_2fe8 & 0x80) != 0);
}

/*
 * @routine 01BD:3F8 RichterObjectFromPlayer
 * @run 6E:C3F8
 * WHAT IT DOES: Gives an object Richter's facing and his OBJ_SPRITE_FLIP, doubled.
 * HOW: RichterObjectTake2FE8, then the facing copied.
 * WAITS: no.
 * Entry: X object. Exit: A the facing, N and Z from it, C as RichterObjectTake2FE8. X, Y and V
 * kept.
 */
ObjectFromPlayer RichterObjectFromPlayer(uint8_t object)
{
    ObjectFromPlayer from;

    jsr_push(0xC3FA);
    from.player_2fe8 = RichterObjectTake2FE8(object);
    jsr_pop();
    from.facing = rd8(OBJ_FACING_LEFT + PLAYER);
    wr8((uint16_t)(OBJ_FACING_LEFT + object), from.facing);
    return from;
}

void abi_RichterObjectFromPlayer(void)
{
    ObjectFromPlayer from = RichterObjectFromPlayer(cpu.x);

    cpu.a = from.facing;
    abi_nz(from.facing);
    abi_flag(P_C, (from.player_2fe8 & 0x80) != 0);
}

/*
 * @routine 01BD:409 RichterObjectSlot
 * @run 6E:C409
 * WHAT IT DOES: Gives the slot of the object being run.
 * HOW: zRichterObject.
 * WAITS: no.
 * Entry: nothing. Exit: X the slot, N and Z from it. A, Y, C and V kept.
 */
static uint8_t object_slot_body(void)
{
    return rd8(zRichterObject);
}

uint8_t RichterObjectSlot(void)
{
    return object_slot_body();
}

void abi_RichterObjectSlot(void)
{
    cpu.x = RichterObjectSlot();
    abi_nz(cpu.x);
}

/*
 * @routine 01E1:703 MariaObjectSlot
 * @run 6E:C703
 * WHAT IT DOES: RichterObjectSlot in Maria's player overlay (01DD), the same instructions at her address.
 * HOW: RichterObjectSlot's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectSlot.
 */
uint8_t MariaObjectSlot(void)
{
    return object_slot_body();
}

void abi_MariaObjectSlot(void)
{
    cpu.x = MariaObjectSlot();
    abi_nz(cpu.x);
}

/*
 * @routine 01BD:5C5 RichterObjectNextState
 * @run 6E:C5C5
 * WHAT IT DOES: Moves an object on to its next state.
 * HOW: OBJ_STATE counted up.
 * WAITS: no.
 * Entry: X object. Exit: N and Z from the new state. A, X, Y, C and V kept.
 */
static uint8_t object_next_state_body(uint8_t object)
{
    uint8_t state = (uint8_t)(rd8((uint16_t)(OBJ_STATE + object)) + 1);

    wr8((uint16_t)(OBJ_STATE + object), state);
    return state;
}

uint8_t RichterObjectNextState(uint8_t object)
{
    return object_next_state_body(object);
}

void abi_RichterObjectNextState(void)
{
    abi_nz(RichterObjectNextState(cpu.x));
}

/*
 * @routine 01E1:589 MariaObjectNextState
 * @run 6E:C589
 * WHAT IT DOES: RichterObjectNextState in Maria's player overlay (01DD), the same instructions at her address.
 * HOW: RichterObjectNextState's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectNextState.
 */
uint8_t MariaObjectNextState(uint8_t object)
{
    return object_next_state_body(object);
}

void abi_MariaObjectNextState(void)
{
    abi_nz(MariaObjectNextState(cpu.x));
}

/*
 * @routine 01BD:47C RichterObjectQuicken
 * @run 6E:C47C
 * WHAT IT DOES: Once, at its animation's step 6 and while PlayerWhipStruck is set, makes an object's
 * frame last 4 longer and Richter's one frame shorter than that.
 * HOW: OBJ_WORK_G marks it done; OBJ_2F38 the step; OBJ_HURT_TIMER the frame's time.
 * WAITS: no.
 * Entry: X object. Exit: X and Y kept. Stopped, A what was read last, N and Z from it, or from
 * comparing the step with 6 and C with it. Done, A Richter's new time, N and Z from the mark, C
 * and V from the add.
 */
Quicken RichterObjectQuicken(uint8_t object)
{
    Quicken quicken = { QUICKEN_DONE_BEFORE, 0, 0, { 0, false, false } };
    uint8_t time;

    quicken.value = rd8((uint16_t)(OBJ_WORK_G + object));
    if (quicken.value != 0)
        return quicken;
    quicken.value = rd8((uint16_t)(OBJ_ANIMATION_AT + object));
    quicken.how = QUICKEN_NOT_STEP;
    if (quicken.value != OBJECT_STATE_QUICK)
        return quicken;
    quicken.value = rd8(PlayerWhipStruck);
    quicken.how = QUICKEN_NOT_ASKED;
    if (quicken.value == 0)
        return quicken;
    quicken.sum = add_bytes(OBJECT_QUICKEN, rd8((uint16_t)(OBJ_HURT_TIMER + object)), false);
    wr8((uint16_t)(OBJ_HURT_TIMER + object), quicken.sum.value);
    time = (uint8_t)(quicken.sum.value - 1);
    wr8(OBJ_HURT_TIMER + PLAYER, time);
    quicken.value = time;
    quicken.mark = (uint8_t)(rd8((uint16_t)(OBJ_WORK_G + object)) + 1);
    wr8((uint16_t)(OBJ_WORK_G + object), quicken.mark);
    quicken.how = QUICKEN_DONE;
    return quicken;
}

static void quicken_exit(Quicken quicken)
{

    cpu.a = quicken.value;
    switch (quicken.how) {
    case QUICKEN_NOT_STEP:
        abi_nz((uint8_t)(quicken.value - OBJECT_STATE_QUICK));
        abi_flag(P_C, quicken.value >= OBJECT_STATE_QUICK);
        break;
    case QUICKEN_DONE:
        abi_nz(quicken.mark);
        abi_flag(P_C, quicken.sum.carry);
        abi_flag(P_V, quicken.sum.overflow);
        break;
    default:
        abi_nz(quicken.value);
        break;
    }
}

void abi_RichterObjectQuicken(void)
{
    quicken_exit(RichterObjectQuicken(cpu.x));
}

/*
 * @routine 01BD:49F RichterObjectFlash
 * @run 6E:C49F
 * WHAT IT DOES: While an object is charged, shows the flashing form of its frame, if it is one
 * of the four that have one, with its OBJ_SPRITE_ATTR for the flash.
 * HOW: OBJ_WORK_F is the charge; frames $07, $0E, $15 and $1C become $8E to $91; RichterFlashFlags
 * by OBJ_WORK_D less $0E, with bit 7.
 * WAITS: no.
 * Entry: X object. Exit: X kept. Not charged, A 0, Z set, Y $8E. Not one of the four, A the
 * frame, N, Z and C from comparing it with $1C, Y $91. Flashed, A the flags, N and Z from them, Y
 * OBJ_WORK_D less $0E, C and V from that subtract. V kept otherwise.
 */
Flash RichterObjectFlash(uint8_t object)
{
    Flash flash = { FLASH_NOT_CHARGED, 0, 0, 0 };

    flash.code = OBJECT_FLASH_FIRST;
    if (rd8((uint16_t)(OBJ_WORK_F + object)) == 0)
        return flash;
    flash.value = rd8((uint16_t)(OBJ_FRAME + object));
    flash.how = FLASH_OTHER_FRAME;
    for (unsigned i = 0; i < sizeof flash_frames; i++) {
        flash.code = (uint8_t)(OBJECT_FLASH_FIRST + i);
        if (flash.value == flash_frames[i]) {
            wr8((uint16_t)(OBJ_FRAME + object), flash.code);
            flash.base = rd8((uint16_t)(OBJ_WORK_D + object));
            flash.value = (uint8_t)(rd8((uint16_t)(RichterFlashFlags + (uint8_t)(flash.base - OBJECT_FLASH_BASE))) |
                                    OBJECT_FLASH_BIT);
            wr8((uint16_t)(OBJ_SPRITE_ATTR + object), flash.value);
            flash.how = FLASH_SHOWN;
            return flash;
        }
    }
    return flash;
}

static void flash_exit(Flash flash)
{
    uint8_t index = (uint8_t)(flash.base - OBJECT_FLASH_BASE);

    switch (flash.how) {
    case FLASH_NOT_CHARGED:
        cpu.a = 0;
        cpu.y = flash.code;
        abi_nz(0);
        break;
    case FLASH_OTHER_FRAME:
        cpu.a = flash.value;
        cpu.y = flash.code;
        abi_nz((uint8_t)(flash.value - flash_frames[sizeof flash_frames - 1]));
        abi_flag(P_C, flash.value >= flash_frames[sizeof flash_frames - 1]);
        break;
    case FLASH_SHOWN:
        cpu.a = flash.value;
        cpu.y = index;
        abi_nz(flash.value);
        abi_flag(P_C, flash.base >= OBJECT_FLASH_BASE);
        abi_flag(P_V, ((flash.base ^ OBJECT_FLASH_BASE) & (flash.base ^ index) & 0x80) != 0);
        break;
    }
}

void abi_RichterObjectFlash(void)
{
    flash_exit(RichterObjectFlash(cpu.x));
}

/*
 * @routine 01BD:4D1 RichterObjectCharge
 * @run 6E:C4D1
 * WHAT IT DOES: Charges an object from OBJ_WORK_D $0C on, the first time the way it faces is newly
 * pressed.
 * HOW: OBJ_WORK_F counted up; RichterChargePads by OBJ_FACING_LEFT against zPadPressed.
 * WAITS: no.
 * Entry: X object. Exit: X kept. Before $0C, A OBJ_WORK_D, N, Z and C from comparing it with $0C.
 * Charged already, A the charge, N and Z from it, C set. Not pressed, A 0, Z set, C set, Y the
 * facing. Charged now, A the press, N and Z from the charge, C set, Y the facing. V kept.
 */
Charge RichterObjectCharge(uint8_t object)
{
    Charge charge = { CHARGE_TOO_SOON, 0, 0, 0 };

    charge.value = rd8((uint16_t)(OBJ_WORK_D + object));
    if (charge.value < OBJECT_CHARGE_FROM)
        return charge;
    charge.value = rd8((uint16_t)(OBJ_WORK_F + object));
    charge.how = CHARGE_ALREADY;
    if (charge.value != 0)
        return charge;
    charge.facing = rd8((uint16_t)(OBJ_FACING_LEFT + object));
    charge.value = (uint8_t)(rd8(zPadPressed) & rd8((uint16_t)(RichterChargePads + charge.facing)));
    charge.how = CHARGE_NOT_PRESSED;
    if (charge.value == 0)
        return charge;
    charge.charge = (uint8_t)(rd8((uint16_t)(OBJ_WORK_F + object)) + 1);
    wr8((uint16_t)(OBJ_WORK_F + object), charge.charge);
    charge.how = CHARGE_NOW;
    return charge;
}

static void charge_exit(Charge charge)
{

    cpu.a = charge.value;
    switch (charge.how) {
    case CHARGE_TOO_SOON:
        abi_nz((uint8_t)(charge.value - OBJECT_CHARGE_FROM));
        abi_flag(P_C, false);
        return;
    case CHARGE_ALREADY:
        abi_nz(charge.value);
        break;
    case CHARGE_NOT_PRESSED:
        cpu.y = charge.facing;
        abi_nz(0);
        break;
    case CHARGE_NOW:
        cpu.y = charge.facing;
        abi_nz(charge.charge);
        break;
    }
    abi_flag(P_C, true);
}

void abi_RichterObjectCharge(void)
{
    charge_exit(RichterObjectCharge(cpu.x));
}

/*
 * @routine 01BE:67B RichterObjectAtPlayer
 * @run 6E:CE7B
 * WHAT IT DOES: Puts an object at Richter's place plus an offset, signed, the X offset turned
 * round when the object faces left.
 * HOW: zTemp04 and zTemp06 the offsets, made 16-bit in zTemp05 and zTemp07.
 * WAITS: no.
 * Entry: X object, zTemp04 and zTemp06. Exit: A the Y position's high byte, N, Z, C and V from its
 * add. X and Y kept.
 */
Sum RichterObjectAtPlayer(uint8_t object)
{
    uint8_t value, base;
    Sum sum;

    WR8(ZP->temp05, 0);
    WR8(ZP->temp07, 0);
    value = RD8(ZP->temp04);
    if (value & 0x80) {
        DEC8(ZP->temp05);
    }
    value = RD8(ZP->temp06);
    if (value & 0x80) {
        DEC8(ZP->temp07);
    }
    value = RD8(OBJ->facing_left[object]);
    if (value != 0) {
        value = RD8(ZP->temp04);
        sum = sub_bytes(0, value, true);
        WR8(ZP->temp04, sum.value);
        value = RD8(ZP->temp05);
        sum = sub_bytes(0, value, sum.carry);
        WR8(ZP->temp05, sum.value);
    }
    base = RD8(OBJ->x_lo[0]);
    value = RD8(ZP->temp04);
    sum = add_bytes(base, value, false);
    WR8(OBJ->x_lo[object], sum.value);
    base = RD8(OBJ->x_hi[0]);
    value = RD8(ZP->temp05);
    sum = add_bytes(base, value, sum.carry);
    WR8(OBJ->x_hi[object], sum.value);
    base = RD8(OBJ->y_lo[0]);
    value = RD8(ZP->temp06);
    sum = add_bytes(base, value, false);
    WR8(OBJ->y_lo[object], sum.value);
    base = RD8(OBJ->y_hi[0]);
    value = RD8(ZP->temp07);
    sum = add_bytes(base, value, sum.carry);
    WR8(OBJ->y_hi[object], sum.value);
    return sum;
}

void abi_RichterObjectAtPlayer(void)
{
    Sum high = RichterObjectAtPlayer(cpu.x);

    cpu.a = high.value;
    abi_nz(high.value);
    abi_flag(P_C, high.carry);
    abi_flag(P_V, high.overflow);
}

/*
 * @routine 01E1:4EC MariaObjectAtPlayer
 * @run 6E:C4EC
 * WHAT IT DOES: RichterObjectAtPlayer in Maria's player overlay (01DD), the same bytes.
 * HOW: RichterObjectAtPlayer's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectAtPlayer.
 */
Sum MariaObjectAtPlayer(uint8_t object)
{
    return RichterObjectAtPlayer(object);
}

void abi_MariaObjectAtPlayer(void)
{
    Sum high = MariaObjectAtPlayer(cpu.x);

    cpu.a = high.value;
    abi_nz(high.value);
    abi_flag(P_C, high.carry);
    abi_flag(P_V, high.overflow);
}

/*
 * @routine 01BD:00C RichterObjectAddXLow
 * @run 6E:C00C
 * WHAT IT DOES: Adds to an object's X position's low byte.
 * HOW: A plain add, the carry left for RichterObjectAddXHigh.
 * WAITS: no.
 * Entry: A the amount, X object. Exit: A the low byte, N, Z, C and V from the add. X and Y kept.
 */
static Sum object_add_x_low_body(uint8_t object, uint8_t amount)
{
    Sum sum = add_bytes(amount, rd8((uint16_t)(OBJ_X_LO + object)), false);

    wr8((uint16_t)(OBJ_X_LO + object), sum.value);
    return sum;
}

Sum RichterObjectAddXLow(uint8_t object, uint8_t amount)
{
    return object_add_x_low_body(object, amount);
}

void abi_RichterObjectAddXLow(void)
{
    abi_exit_sum(RichterObjectAddXLow(cpu.x, cpu.a));
}

/*
 * @routine 01E1:27C MariaObjectAddXLow
 * @run 6E:C27C
 * WHAT IT DOES: RichterObjectAddXLow in Maria's player overlay (01DD), the same instructions at her address.
 * HOW: RichterObjectAddXLow's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectAddXLow.
 */
Sum MariaObjectAddXLow(uint8_t object, uint8_t amount)
{
    return object_add_x_low_body(object, amount);
}

void abi_MariaObjectAddXLow(void)
{
    abi_exit_sum(MariaObjectAddXLow(cpu.x, cpu.a));
}

/*
 * @routine 01BD:014 RichterObjectAddXHigh
 * @run 6E:C014
 * WHAT IT DOES: Adds to an object's X position's high byte, with the carry from the low byte.
 * HOW: An add with the carry in.
 * WAITS: no.
 * Entry: A the amount, C the carry, X object. Exit: A the high byte, N, Z, C and V from the add.
 * X and Y kept.
 */
static Sum object_add_x_high_body(uint8_t object, uint8_t amount, bool carry)
{
    Sum sum = add_bytes(amount, rd8((uint16_t)(OBJ_X_HI + object)), carry);

    wr8((uint16_t)(OBJ_X_HI + object), sum.value);
    return sum;
}

Sum RichterObjectAddXHigh(uint8_t object, uint8_t amount, bool carry)
{
    return object_add_x_high_body(object, amount, carry);
}

void abi_RichterObjectAddXHigh(void)
{
    abi_exit_sum(RichterObjectAddXHigh(cpu.x, cpu.a, (cpu.p & P_C) != 0));
}

/*
 * @routine 01E1:284 MariaObjectAddXHigh
 * @run 6E:C284
 * WHAT IT DOES: RichterObjectAddXHigh in Maria's player overlay (01DD), the same instructions at her address.
 * HOW: RichterObjectAddXHigh's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectAddXHigh.
 */
Sum MariaObjectAddXHigh(uint8_t object, uint8_t amount, bool carry)
{
    return object_add_x_high_body(object, amount, carry);
}

void abi_MariaObjectAddXHigh(void)
{
    abi_exit_sum(MariaObjectAddXHigh(cpu.x, cpu.a, (cpu.p & P_C) != 0));
}

/*
 * @routine 01BD:1D5 RichterObjectSetFall
 * @run 6E:C1D5
 * WHAT IT DOES: Sets an object's Y speed's low byte, carrying into its high byte.
 * HOW: The carry added to OBJ_VY_HI.
 * WAITS: no.
 * Entry: A the low byte, C the carry, X object. Exit: A the high byte, N, Z, C and V from adding
 * the carry. X and Y kept.
 */
Sum RichterObjectSetFall(uint8_t object, uint8_t low, bool carry)
{
    Sum high;

    wr8((uint16_t)(OBJ_VY_LO + object), low);
    high = add_bytes(0, rd8((uint16_t)(OBJ_VY_HI + object)), carry);
    wr8((uint16_t)(OBJ_VY_HI + object), high.value);
    return high;
}

void abi_RichterObjectSetFall(void)
{
    abi_exit_sum(RichterObjectSetFall(cpu.x, cpu.a, (cpu.p & P_C) != 0));
}

/* An object's Y speed made larger by a pull. */
static Sum fall_by(uint8_t object, uint8_t pull)
{
    Sum low = add_bytes(rd8((uint16_t)(OBJ_VY_LO + object)), pull, false);

    return RichterObjectSetFall(object, low.value, low.carry);
}

/*
 * @routine 01BD:1CF RichterObjectFall
 * @run 6E:C1CF
 * WHAT IT DOES: Pulls an object down: its Y speed grows by 6.
 * HOW: Runs on into RichterObjectSetFall.
 * WAITS: no.
 * Entry: X object. Exit: as RichterObjectSetFall.
 */
Sum RichterObjectFall(uint8_t object)
{
    return fall_by(object, OBJECT_FALL);
}

void abi_RichterObjectFall(void)
{
    abi_exit_sum(RichterObjectFall(cpu.x));
}

/*
 * @routine 01BD:1E0 RichterObjectFallSlow
 * @run 6E:C1E0
 * WHAT IT DOES: Pulls an object down more gently: its Y speed grows by 3.
 * HOW: RichterObjectSetFall.
 * WAITS: no.
 * Entry: X object. Exit: as RichterObjectSetFall.
 */
Sum RichterObjectFallSlow(uint8_t object)
{
    return fall_by(object, OBJECT_FALL_SLOW);
}

void abi_RichterObjectFallSlow(void)
{
    abi_exit_sum(RichterObjectFallSlow(cpu.x));
}

/*
 * @routine 01BE:6BE RichterObjectAtPlayerPlace
 * @run 6E:CEBE
 * WHAT IT DOES: Puts an object exactly where Richter is.
 * HOW: His position into zTemp00 to 03; runs on into RichterObjectToPoint.
 * WAITS: no.
 * Entry: X object. Exit: as RichterObjectToPoint.
 */
uint8_t RichterObjectAtPlayerPlace(uint8_t object)
{
    wr8(zTemp00, rd8(OBJ_X_LO + PLAYER));
    wr8(zTemp01, rd8(OBJ_X_HI + PLAYER));
    wr8(zTemp02, rd8(OBJ_Y_LO + PLAYER));
    wr8(zTemp03, rd8(OBJ_Y_HI + PLAYER));
    return RichterObjectToPoint(object);
}

void abi_RichterObjectAtPlayerPlace(void)
{
    abi_exit_loaded_object(RichterObjectAtPlayerPlace(cpu.x));
}

/*
 * @routine 01BE:6D2 RichterObjectToPoint
 * @run 6E:CED2
 * WHAT IT DOES: Puts an object at the point in zTemp00 to 03.
 * HOW: X low and high, Y low and high.
 * WAITS: no.
 * Entry: X object. Exit: A the Y position's high byte, N and Z from it. X, Y, C and V kept.
 */
uint8_t RichterObjectToPoint(uint8_t object)
{
    uint8_t high;

    wr8((uint16_t)(OBJ_X_LO + object), rd8(zTemp00));
    wr8((uint16_t)(OBJ_X_HI + object), rd8(zTemp01));
    wr8((uint16_t)(OBJ_Y_LO + object), rd8(zTemp02));
    high = rd8(zTemp03);
    wr8((uint16_t)(OBJ_Y_HI + object), high);
    return high;
}

void abi_RichterObjectToPoint(void)
{
    abi_exit_loaded_object(RichterObjectToPoint(cpu.x));
}

/*
 * @routine 01C0:51B RichterObjectHitboxOff
 * @run 6E:DD1B
 * WHAT IT DOES: Takes an object's hitbox away.
 * HOW: OBJ_HITBOX_ON cleared.
 * WAITS: no.
 * Entry: X object. Exit: all registers and flags kept.
 */
void RichterObjectHitboxOff(uint8_t object)
{
    wr8((uint16_t)(OBJ_HITBOX_ON + object), 0);
}

void abi_RichterObjectHitboxOff(void)
{
    RichterObjectHitboxOff(cpu.x);
}

/*
 * @routine 01C0:52A RichterObjectHitboxFrom
 * @run 6E:DD2A
 * WHAT IT DOES: Gives an object the hitbox picked, or none.
 * HOW: Z from the caller says none; otherwise the hitbox's four bytes from RichterObjectHitboxes,
 * four bytes a hitbox.
 * WAITS: no.
 * Entry: A the hitbox, Z set for none, X object. Exit: none, as RichterObjectHitboxOff. Otherwise
 * A the last byte, N and Z from it, Y four times the hitbox, C its bit 6. X and V kept.
 */
Hitbox RichterObjectHitboxFrom(uint8_t object, uint8_t hitbox, bool none)
{
    Hitbox box = { false, 0, 0, 0 };
    uint8_t entry;

    if (none) {
        RichterObjectHitboxOff(object);
        return box;
    }
    box.given = true;
    box.hitbox = hitbox;
    entry = (uint8_t)(hitbox << 2);
    wr8((uint16_t)(OBJ_HITBOX_DX + object), rd8((uint16_t)(RichterObjectHitboxes + entry)));
    wr8((uint16_t)(OBJ_HITBOX_DY + object), rd8((uint16_t)(RichterObjectHitboxes + entry + 1)));
    wr8((uint16_t)(OBJ_HITBOX_HALF_W + object), rd8((uint16_t)(RichterObjectHitboxes + entry + 2)));
    box.last = rd8((uint16_t)(RichterObjectHitboxes + entry + 3));
    wr8((uint16_t)(OBJ_HITBOX_HALF_H + object), box.last);
    return box;
}

void hitbox_exit_shim(Hitbox box)
{
    if (!box.given)
        return;
    cpu.a = box.last;
    cpu.y = (uint8_t)(box.hitbox << 2);
    abi_nz(box.last);
    abi_flag(P_C, (box.hitbox & 0x40) != 0);
}

void abi_RichterObjectHitboxFrom(void)
{
    hitbox_exit_shim(RichterObjectHitboxFrom(cpu.x, cpu.a, (cpu.p & P_Z) != 0));
}

/*
 * @routine 01C0:524 RichterObjectHitboxByFrame
 * @run 6E:DD24
 * WHAT IT DOES: Gives an object the hitbox of the frame it shows, or none.
 * HOW: RichterFrameHitboxes by OBJ_FRAME; runs on into RichterObjectHitboxFrom.
 * WAITS: no.
 * Entry: X object. Exit: none, A 0, Z set, N clear, Y the frame. Otherwise as
 * RichterObjectHitboxFrom.
 */
Hitbox RichterObjectHitboxForFrame(uint8_t object)
{
    uint8_t frame = rd8((uint16_t)(OBJ_FRAME + object));
    uint8_t hitbox = rd8((uint16_t)(RichterFrameHitboxes + frame));
    Hitbox box = RichterObjectHitboxFrom(object, hitbox, hitbox == 0);

    box.frame = frame;
    return box;
}

static void hitbox_frame_exit(Hitbox box)
{

    if (!box.given) {
        cpu.a = 0;
        cpu.y = box.frame;
        abi_nz(0);
        return;
    }
    hitbox_exit_shim(box);
}

void abi_RichterObjectHitboxByFrame(void)
{
    hitbox_frame_exit(RichterObjectHitboxForFrame(cpu.x));
}

/*
 * @routine 01C0:51F RichterObjectHitboxOn
 * @run 6E:DD1F
 * WHAT IT DOES: Marks an object as having a hitbox and gives it its frame's.
 * HOW: OBJ_HITBOX_ON 1; runs on into RichterObjectHitboxByFrame.
 * WAITS: no.
 * Entry: X object. Exit: as RichterObjectHitboxByFrame.
 */
Hitbox RichterObjectHitboxOn(uint8_t object)
{
    wr8((uint16_t)(OBJ_HITBOX_ON + object), 1);
    return RichterObjectHitboxForFrame(object);
}

static void hitbox_on_exit(Hitbox box)
{

    if (!box.given) {
        cpu.a = 0;
        cpu.y = box.frame;
        abi_nz(0);
        return;
    }
    hitbox_exit_shim(box);
}

void abi_RichterObjectHitboxOn(void)
{
    hitbox_on_exit(RichterObjectHitboxOn(cpu.x));
}

/*
 * @routine 01C0:284 RichterObjectAnimationList
 * @run 6E:DA84
 * WHAT IT DOES: Points at an object's animation list and its step's entry.
 * HOW: RichterObjectAnimations by OBJ_ANIMATION into zTemp00 and 01; the step doubled.
 * WAITS: no.
 * Entry: X object. Exit: A and Y twice the step, N and Z from it, C the step's bit 7. X and V
 * kept.
 */
static ObjectListStep object_animation_list(uint8_t object, uint16_t lists)
{
    ObjectListStep r;
    uint8_t doubled = (uint8_t)(RD8(OBJ->animation[object]) << 1);
    uint8_t step;

    WR8(ZP->temp00, rd8((uint16_t)(lists + doubled)));
    WR8(ZP->temp01, rd8((uint16_t)(lists + 1 + doubled)));
    step = RD8(OBJ->animation_at[object]);
    r.y = (uint8_t)(step << 1);
    r.carry = (step & 0x80) != 0;
    return r;
}

ObjectListStep RichterObjectAnimationList(uint8_t object)
{
    return object_animation_list(object, RichterObjectAnimations);
}

/*
 * @routine 01E4:5C8 MariaObjectAnimationList
 * @run 6E:DDC8
 * WHAT IT DOES: RichterObjectAnimationList in Maria's player overlay (01DD).
 * HOW: The same instructions with her table of object animations at $DDDD, $344 above his.
 * WAITS: no.
 * Entry, exit: as RichterObjectAnimationList.
 */
ObjectListStep MariaObjectAnimationList(uint8_t object)
{
    return object_animation_list(object, RichterObjectAnimations + 0x344);
}

void abi_MariaObjectAnimationList(void)
{
    ObjectListStep r = MariaObjectAnimationList(cpu.x);

    cpu.a = r.y;
    cpu.y = r.y;
    abi_nz(r.y);
    abi_flag(P_C, r.carry);
}

void abi_RichterObjectAnimationList(void)
{
    ObjectListStep r = RichterObjectAnimationList(cpu.x);

    cpu.a = r.y;
    cpu.y = r.y;
    abi_nz(r.y);
    abi_flag(P_C, r.carry);
}

/* The exit state of an animation routine as the assembly leaves it. */
static AnimationStep object_animation_exit(uint8_t a, uint8_t nz, bool c, bool y_set, uint8_t y)
{
    AnimationStep r = { FRAME_STOPPED, false, false, 0, 0, true, a, nz, c, y_set, y };

    return r;
}

/*
 * Where one character's copy of the object animation routines lies: the return address each of its
 * calls pushes (the wait's, the running test's, the entry read's and the tick's), and its list
 * pointer. Maria's overlay (01DD) holds the same instructions at $DD84 to $DDC7.
 */
typedef struct {
    uint16_t wait_ret, running_ret, entry_ret, tick_ret;
    ObjectListStep (*list)(uint8_t object);
} ObjectAnimationLayout;

static const ObjectAnimationLayout RICHTER_OBJECT_ANIMATION = {
    0xDA43, 0xDA4B, 0xDA6B, 0xDA82, RichterObjectAnimationList
};
static const ObjectAnimationLayout MARIA_OBJECT_ANIMATION = {
    0xDD87, 0xDD8F, 0xDDAF, 0xDDC6, MariaObjectAnimationList
};

/* The entry of the object's step in play: how long, then which frame; a mark of $FE starts the list over. */
static AnimationStep object_read_entry(const ObjectAnimationLayout *layout, uint8_t object)
{
    AnimationStep result;
    ObjectListStep list;
    uint8_t time, frame, y;

    for (;;) {
        jsr_push(layout->entry_ret);
        list = layout->list(object);
        jsr_pop();
        y = list.y;
        time = RD8_PTR_Y(ZP->temp00, y);
        WR8(OBJ->hurt_timer[object], time);
        if (time == OBJECT_ANIMATION_STOPPED) {
            result = object_animation_exit(OBJECT_ANIMATION_STOPPED, 0, true, true, y);
            result.how = FRAME_END_MARK;
            return result;
        }
        if (time != OBJECT_ANIMATION_LOOPS) {
            break;
        }
        WR8(OBJ->scroll_band[object], 0);
    }
    y++;
    frame = RD8_PTR_Y(ZP->temp00, y);
    WR8(OBJ->frame[object], frame);
    result = object_animation_exit(frame, frame, false, true, y);
    result.how = FRAME_SHOWN;
    result.frame = frame;
    return result;
}

/*
 * @routine 01C0:263 RichterObjectSetAnimation
 * @run 6E:DA63
 * @stop DA84
 * WHAT IT DOES: Starts an object's animation from its first step.
 * HOW: The animation into OBJ_ANIMATION, step zero, and its first entry read.
 * WAITS: no.
 * Entry: A animation, X object. Exit: as RichterAnimationTick. Clobbers zTemp00-01.
 */
static AnimationStep object_set_animation(const ObjectAnimationLayout *layout, uint8_t object, uint8_t animation)
{
    WR8(OBJ->animation[object], animation);
    WR8(OBJ->animation_at[object], 0);
    return object_read_entry(layout, object);
}

AnimationStep RichterObjectSetAnimation(uint8_t object, uint8_t animation)
{
    return object_set_animation(&RICHTER_OBJECT_ANIMATION, object, animation);
}

void abi_RichterObjectSetAnimation(void)
{
    animation_exit_shim(RichterObjectSetAnimation(cpu.x, cpu.a));
}

/*
 * @routine 01C0:251 RichterObjectAnimationTick
 * @run 6E:DA51
 * WHAT IT DOES: Counts down an object's frame on show; at zero moves to the next step of its list.
 * A timer of $FF means its animation has stopped.
 * HOW: OBJ_HURT_TIMER the timer, OBJ_ANIMATION_AT the step, OBJ_FRAME the frame shown.
 * WAITS: no.
 * Entry: X object. Exit: as RichterAnimationTick.
 */
static AnimationStep object_animation_tick(const ObjectAnimationLayout *layout, uint8_t object)
{
    AnimationStep result;
    ObjectListStep list;
    uint8_t time = RD8(OBJ->hurt_timer[object]);
    uint8_t left, y, frame;

    if (time == OBJECT_ANIMATION_STOPPED) {
        return object_animation_exit(OBJECT_ANIMATION_STOPPED, 0, true, false, 0);
    }
    left = DEC8(OBJ->hurt_timer[object]);
    if (left == 0) {
        INC8(OBJ->animation_at[object]);
        return object_read_entry(layout, object);
    }
    jsr_push(layout->tick_ret);
    list = layout->list(object);
    jsr_pop();
    y = (uint8_t)(list.y + 1);
    frame = RD8_PTR_Y(ZP->temp00, y);
    WR8(OBJ->frame[object], frame);
    result = object_animation_exit(frame, frame, list.carry, true, y);
    result.how = FRAME_SHOWN;
    result.same_frame = true;
    result.frame = frame;
    return result;
}

AnimationStep RichterObjectAnimationTick(uint8_t object)
{
    return object_animation_tick(&RICHTER_OBJECT_ANIMATION, object);
}

void abi_RichterObjectAnimationTick(void)
{
    animation_exit_shim(RichterObjectAnimationTick(cpu.x));
}

/*
 * @routine 01C0:248 RichterObjectAnimationRunning
 * @run 6E:DA48
 * WHAT IT DOES: Steps an object's animation; its caller looks at whether it has ended.
 * HOW: RichterObjectAnimationTick, then the timer against $FF.
 * WAITS: no.
 * Entry: X object. Exit: A the timer, N, Z and C from comparing it with $FF. Y as the tick. X and
 * V kept. Clobbers zTemp00-01.
 */
static AnimationStep object_animation_running(const ObjectAnimationLayout *layout, uint8_t object)
{
    AnimationStep tick;
    uint8_t time;

    jsr_push(layout->running_ret);
    tick = object_animation_tick(layout, object);
    jsr_pop();
    time = RD8(OBJ->hurt_timer[object]);
    return object_animation_exit(time, (uint8_t)(time - OBJECT_ANIMATION_STOPPED), time >= OBJECT_ANIMATION_STOPPED, tick.y_set, tick.y);
}

AnimationStep RichterObjectAnimationRunning(uint8_t object)
{
    return object_animation_running(&RICHTER_OBJECT_ANIMATION, object);
}

void abi_RichterObjectAnimationRunning(void)
{
    animation_exit_shim(RichterObjectAnimationRunning(cpu.x));
}

/*
 * @routine 01C0:240 RichterObjectAnimationWait
 * @run 6E:DA40
 * WHAT IT DOES: Steps an object's animation and, unless it has ended or shows frame 0, returns to
 * its caller's caller, so the caller's own work waits for the end.
 * HOW: RichterObjectAnimationTick; Z from it; the assembly drops the return address with two pulls.
 * WAITS: no.
 * Entry: X object. Exit, Z set: as the tick. Otherwise the caller's return address is gone, A its
 * high byte, N and Z from it; its caller then ends at once.
 */
AnimationWaitEnd RichterObjectAnimationWait(uint8_t object)
{
    AnimationWaitEnd r = { { FRAME_STOPPED }, false, 0 };

    jsr_push(RICHTER_OBJECT_ANIMATION.wait_ret);
    r.step = object_animation_tick(&RICHTER_OBJECT_ANIMATION, object);
    jsr_pop();
    if (r.step.nz == 0) {
        return r;
    }
    pull8();
    r.high = pull8();
    r.dropped = true;
    r.step.a = r.high;
    r.step.nz = r.high;
    return r;
}

void abi_RichterObjectAnimationWait(void)
{
    animation_exit_shim(RichterObjectAnimationWait(cpu.x).step);
}

/*
 * @routine 01E4:58C MariaObjectAnimationRunning
 * @run 6E:DD8C
 * WHAT IT DOES: RichterObjectAnimationRunning in Maria's player overlay (01DD).
 * HOW: The same instructions with her tick, MariaObjectAnimationTick at $DD95.
 * WAITS: no.
 * Entry, exit: as RichterObjectAnimationRunning.
 */
AnimationStep MariaObjectAnimationRunning(uint8_t object)
{
    return object_animation_running(&MARIA_OBJECT_ANIMATION, object);
}

void abi_MariaObjectAnimationRunning(void)
{
    animation_exit_shim(MariaObjectAnimationRunning(cpu.x));
}

/*
 * @routine 01E4:595 MariaObjectAnimationTick
 * @run 6E:DD95
 * WHAT IT DOES: RichterObjectAnimationTick in Maria's player overlay (01DD), the same bytes.
 * HOW: RichterObjectAnimationTick's body with her layout: its calls go to MariaObjectAnimationList
 * at $DDC8, where his C would read his list.
 * WAITS: no.
 * Entry, exit: as RichterObjectAnimationTick.
 */
AnimationStep MariaObjectAnimationTick(uint8_t object)
{
    return object_animation_tick(&MARIA_OBJECT_ANIMATION, object);
}

void abi_MariaObjectAnimationTick(void)
{
    animation_exit_shim(MariaObjectAnimationTick(cpu.x));
}

/*
 * @routine 01E4:5A7 MariaObjectSetAnimation
 * @run 6E:DDA7
 * @stop DDC8
 * WHAT IT DOES: RichterObjectSetAnimation in Maria's player overlay (01DD), the same bytes.
 * HOW: RichterObjectSetAnimation's body with her layout: its calls go to MariaObjectAnimationList.
 * WAITS: no.
 * Entry, exit: as RichterObjectSetAnimation.
 */
AnimationStep MariaObjectSetAnimation(uint8_t object, uint8_t animation)
{
    return object_set_animation(&MARIA_OBJECT_ANIMATION, object, animation);
}

void abi_MariaObjectSetAnimation(void)
{
    animation_exit_shim(MariaObjectSetAnimation(cpu.x, cpu.a));
}


/*
 * Maria's own object code (her overlay 01DD, from $C000): routines with no copy in Richter's overlay. Tables of her
 * overlay are read by address: they have no row in config/rondo/tables.csv yet.
 */
enum {
    MARIA_OBJECT_FALL_LIMIT = 7, MARIA_ACCEL_TABLE = 0xC8A2, CAMERA_MODE_STILL = 0x17,
    NEAR_TOP_SCREEN = 1, NEAR_ACROSS_HALF = 4, NEAR_ACROSS = 8, NEAR_DOWN_HALF = 0x12, NEAR_DOWN = 0x24
};

/*
 * @routine 01E1:2CB MariaObjectFallCapped
 * @run 6E:C2CB
 * WHAT IT DOES: Adds an object's own pull (OBJ_WORK_H and OBJ_WORK_I) to its Y speed, held at $0700.
 * HOW: A word add into OBJ_VY_LO and OBJ_VY_HI; at 7 and up the speed is set to $0700.
 * Untraced: the hold at $0700 ($C2E4); no script let one of her objects fall that fast.
 * WAITS: no.
 * Entry: X object. Exit: A the speed's high byte, V from its add; rising, N, Z and C from the add; falling slower
 * than 7, N, Z and C from comparing it with 7; held, A 7, N and Z from it, C set. X and Y kept.
 */
Ended MariaObjectFallCapped(uint8_t object)
{
    Sum low, high;
    uint8_t pull;
    Ended e;

    pull = RD8(OBJ->work_h[object]);
    low = add_bytes(pull, RD8(OBJ->vy_lo[object]), false);
    WR8(OBJ->vy_lo[object], low.value);
    pull = RD8(OBJ->work_i[object]);
    high = add_bytes(pull, RD8(OBJ->vy_hi[object]), low.carry);
    WR8(OBJ->vy_hi[object], high.value);
    e = ended_of_sum(high);
    if (high.value & 0x80) {
        return e;
    }
    e = ended_then(e, ended_compare(high.value, MARIA_OBJECT_FALL_LIMIT));
    if (high.value < MARIA_OBJECT_FALL_LIMIT) {
        return e;
    }
    WR8(OBJ->vy_hi[object], MARIA_OBJECT_FALL_LIMIT);
    WR8(OBJ->vy_lo[object], 0);
    return ended_then(e, ended_load(MARIA_OBJECT_FALL_LIMIT));
}

void abi_MariaObjectFallCapped(void)
{
    abi_ended(MariaObjectFallCapped(cpu.x));
}

/* The negative of a scroll speed, and zTemp10 its sign byte ($FF for a negative). */
static uint8_t against_scroll(uint16_t speed_field)
{
    uint8_t value;

    WR8(ZP->temp10, 0);
    value = (uint8_t)((rd8(speed_field) ^ 0xFF) + 1);
    if (value & 0x80) {
        DEC8(ZP->temp10);
    }
    return value;
}

/*
 * @routine 01E1:328 MariaObjectAgainstScroll
 * @run 6E:C328
 * WHAT IT DOES: Moves an object by the negative of the frame's scroll on both axes, so it stays put on the map
 * while the screen moves.
 * HOW: ScrollSpeedX and ScrollSpeedY negated, signed into zTemp10; X through MariaObjectAddXLow and
 * MariaObjectAddXHigh, Y by a word add of its own.
 * Untraced: the sign byte of a negative scroll, $C332 and $C346 (the scroll's negative was never below zero).
 * WAITS: no.
 * Entry: X object. Exit: A the Y position's high byte, N, Z, C and V from its add. X and Y kept. Clobbers zTemp10.
 */
Sum MariaObjectAgainstScroll(uint8_t object)
{
    uint8_t amount, sign;
    Sum sum;

    amount = against_scroll(ScrollSpeedX);
    jsr_push(0xC337);
    sum = MariaObjectAddXLow(object, amount);
    jsr_pop();
    sign = RD8(ZP->temp10);
    jsr_push(0xC33C);
    MariaObjectAddXHigh(object, sign, sum.carry);
    jsr_pop();
    amount = against_scroll(ScrollSpeedY);
    sum = add_bytes(amount, RD8(OBJ->y_lo[object]), false);
    WR8(OBJ->y_lo[object], sum.value);
    sign = RD8(ZP->temp10);
    sum = add_bytes(sign, RD8(OBJ->y_hi[object]), sum.carry);
    WR8(OBJ->y_hi[object], sum.value);
    return sum;
}

void abi_MariaObjectAgainstScroll(void)
{
    abi_exit_sum(MariaObjectAgainstScroll(cpu.x));
}

/*
 * @routine 01E1:361 MariaObjectApplyVelocity
 * @run 6E:C361
 * WHAT IT DOES: Moves an object by its velocity, Y then X.
 * HOW: ApplyVelocityY, then a tail jump into ApplyVelocityX (through their kernel vectors).
 * WAITS: no.
 * Entry: X object. Exit: as ApplyVelocityX. Clobbers zTemp10.
 */
AxisMove MariaObjectApplyVelocity(uint8_t object)
{
    jsr_push(0xC364);
    ApplyVelocityY(object);
    jsr_pop();
    return ApplyVelocityX(object);
}

void abi_MariaObjectApplyVelocity(void)
{
    abi_ended(ended_of_axis_move(MariaObjectApplyVelocity(cpu.x)));
}

/*
 * @routine 01E1:358 MariaObjectMove
 * @run 6E:C358
 * WHAT IT DOES: Moves an object by its velocity, and against the scroll unless the camera holds still (mode $17).
 * HOW: CameraMode, MariaObjectAgainstScroll, then on into MariaObjectApplyVelocity.
 * Untraced: the camera's mode $17, which skips the scroll ($C35D taken).
 * WAITS: no.
 * Entry: X object. Exit: as MariaObjectApplyVelocity. Clobbers zTemp10.
 */
AxisMove MariaObjectMove(uint8_t object)
{
    if (rd8(CameraMode) != CAMERA_MODE_STILL) {
        jsr_push(0xC361);
        MariaObjectAgainstScroll(object);
        jsr_pop();
    }
    return MariaObjectApplyVelocity(object);
}

void abi_MariaObjectMove(void)
{
    abi_ended(ended_of_axis_move(MariaObjectMove(cpu.x)));
}

/*
 * @routine 01E1:369 MariaObjectFacingVelocity
 * @run 6E:C369
 * WHAT IT DOES: Turns an object's X velocity round when it faces left.
 * HOW: OBJ_FACING_LEFT, then NegateVelocityX (through its kernel vector).
 * WAITS: no.
 * Entry: X object. Exit: facing right, A 0, Z set; else as NegateVelocityX. X and Y kept.
 */
Ended MariaObjectFacingVelocity(uint8_t object)
{
    uint8_t facing = RD8(OBJ->facing_left[object]);
    Sum negated;

    if (facing == 0) {
        return ended_load(facing);
    }
    jsr_push(0xC371);
    negated = NegateVelocityX(object);
    jsr_pop();
    return ended_of_sum(negated);
}

void abi_MariaObjectFacingVelocity(void)
{
    abi_ended(MariaObjectFacingVelocity(cpu.x));
}

/*
 * @routine 01E1:677 MariaObjectClear
 * @run 6E:C677
 * WHAT IT DOES: Clears an object: the end her object handlers branch to.
 * HOW: A tail jump into ClearObject (through its kernel vector).
 * WAITS: no.
 * Entry: X object. Exit: every register and flag kept.
 */
void MariaObjectClear(uint8_t object)
{
    ClearObject(object);
}

void abi_MariaObjectClear(void)
{
    MariaObjectClear(cpu.x);
}

/*
 * @routine 01E2:080 MariaObjectAccelerate
 * @run 6E:C880
 * WHAT IT DOES: Adds to an object's X speed the step for the way it faces, and says whether the speed's sign
 * changed.
 * HOW: The word from her table at $C8A2 by OBJ_FACING_LEFT, added into OBJ_VX_LO and OBJ_VX_HI; the old high byte kept in
 * zTemp00 and its bit 7 compared.
 * WAITS: no.
 * Entry: X object. Exit: A $80 if the sign changed, else 0, N and Z from it; C and V from the high byte's add; Y
 * twice the facing. X kept.
 */
Ended MariaObjectAccelerate(uint8_t object)
{
    uint8_t y = (uint8_t)(RD8(OBJ->facing_left[object]) << 1);
    uint8_t step, before, changed;
    Sum low, high;

    step = rd8((uint16_t)(MARIA_ACCEL_TABLE + y));
    low = add_bytes(step, RD8(OBJ->vx_lo[object]), false);
    WR8(OBJ->vx_lo[object], low.value);
    before = RD8(OBJ->vx_hi[object]);
    WR8(ZP->temp00, before);
    step = rd8((uint16_t)(MARIA_ACCEL_TABLE + 1 + y));
    high = add_bytes(step, RD8(OBJ->vx_hi[object]), low.carry);
    WR8(OBJ->vx_hi[object], high.value);
    changed = (uint8_t)((high.value ^ RD8(ZP->temp00)) & 0x80);
    return ended_with_y(ended_with_overflow(ended_with_carry(ended_load(changed), high.carry), high.overflow), y);
}

void abi_MariaObjectAccelerate(void)
{
    abi_ended(MariaObjectAccelerate(cpu.x));
}

/*
 * @routine 01E2:0A6 MariaObjectNearPlayer
 * @run 6E:C8A6
 * WHAT IT DOES: Says whether an object is at Maria: within 4 across and $12 down of her point (her Y plus her
 * OBJ_HITBOX_DY), on the first screen; on the second screen down it counts as near at once.
 * HOW: OBJ_Y_HI against 1, OBJ_X_HI, the X difference plus 4 against 8, the Y difference plus $12 against $24.
 * Untraced: the second screen ($C8AB taken) and an object below the first screen ($C8CC taken).
 * WAITS: no.
 * Entry: X object. Exit: C set if near; A the last value tested, N and Z from its test; V from the last add. X and
 * Y kept. Clobbers zTemp00.
 */
Ended MariaObjectNearPlayer(uint8_t object)
{
    uint8_t value, point;
    Sum sum;
    Ended e;

    value = RD8(OBJ->y_hi[object]);
    if (value == NEAR_TOP_SCREEN) {
        return ended_with_carry(ended_compare(value, NEAR_TOP_SCREEN), true);
    }
    value = RD8(OBJ->y_lo[0]);
    sum = add_bytes(value, RD8(OBJ->hitbox_dy[0]), false);
    WR8(ZP->temp00, sum.value);
    e = ended_with_overflow(ended_kept(), sum.overflow);
    value = RD8(OBJ->x_hi[object]);
    if (value != 0) {
        return ended_with_carry(ended_then(e, ended_load(value)), false);
    }
    value = RD8(OBJ->x_lo[object]);
    sum = sub_bytes(value, RD8(OBJ->x_lo[0]), true);
    sum = add_bytes(sum.value, NEAR_ACROSS_HALF, false);
    e = ended_then(ended_with_overflow(e, sum.overflow), ended_compare(sum.value, NEAR_ACROSS));
    if (sum.value >= NEAR_ACROSS) {
        return ended_with_carry(e, false);
    }
    value = RD8(OBJ->y_hi[object]);
    if (value != 0) {
        return ended_with_carry(ended_then(e, ended_load(value)), false);
    }
    value = RD8(OBJ->y_lo[object]);
    point = RD8(ZP->temp00);
    sum = sub_bytes(value, point, true);
    sum = add_bytes(sum.value, NEAR_DOWN_HALF, false);
    e = ended_then(ended_with_overflow(e, sum.overflow), ended_compare(sum.value, NEAR_DOWN));
    return ended_with_carry(e, sum.value < NEAR_DOWN);
}

void abi_MariaObjectNearPlayer(void)
{
    abi_ended(MariaObjectNearPlayer(cpu.x));
}

enum { MARIA_SLOTS_B_FIRST = 0x0B, MARIA_SLOTS_B_END = 0x0F, MARIA_KIND_18 = 0x18, MARIA_KIND_4 = 4 };

/*
 * @routine 01DE:48B MariaClaimSlotsB
 * @run 6D:AC8B
 * WHAT IT DOES: Takes every free one of object slots $0B to $0E for an object of kind $18.
 * HOW: OBJ_KIND zero is free: ClearObject (through its kernel vector), then the kind.
 * Untraced: a slot already in use ($AC90 taken); no script had one taken when she jumped.
 * WAITS: no.
 * Entry: nothing. Exit: X $0F; A the last kind read or $18; N clear, Z and C set from the CPX. Y and V kept.
 */
uint8_t MariaClaimSlotsB(void)
{
    uint8_t slot, kind = 0;

    for (slot = MARIA_SLOTS_B_FIRST; slot != MARIA_SLOTS_B_END; slot++) {
        kind = RD8(OBJ->kind[slot]);
        if (kind != 0) {
            continue;
        }
        jsr_push(0xAC95);
        ClearObject(slot);
        jsr_pop();
        kind = MARIA_KIND_18;
        WR8(OBJ->kind[slot], kind);
    }
    return kind;
}

void abi_MariaClaimSlotsB(void)
{
    cpu.a = MariaClaimSlotsB();
    cpu.x = MARIA_SLOTS_B_END;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 01DE:7D7 MariaClearSlotAsKind
 * @run 6D:AFD7
 * WHAT IT DOES: Clears an object slot and gives it a kind.
 * HOW: ClearObject (through its kernel vector), then Y into OBJ_KIND.
 * WAITS: no.
 * Entry: X object, Y the kind. Exit: A the kind, N and Z from it. X, Y, C and V kept.
 */
uint8_t MariaClearSlotAsKind(uint8_t object, uint8_t kind)
{
    jsr_push(0xAFDA);
    ClearObject(object);
    jsr_pop();
    WR8(OBJ->kind[object], kind);
    return kind;
}

void abi_MariaClearSlotAsKind(void)
{
    cpu.a = MariaClearSlotAsKind(cpu.x, cpu.y);
    abi_nz(cpu.a);
}

/*
 * @routine 01DE:7BA MariaReplaceSlotsOneTwo
 * @run 6D:AFBA
 * WHAT IT DOES: Clears object slots 1 and 2 as kind 4, each unless it holds kind 1 or 2.
 * HOW: OBJ_KIND compared with 1 and 2; MariaClearSlotAsKind for slot 1, then a run on into it for slot 2.
 * Untraced: a slot of kind 1 or 2 ($AFC3, $AFC7, $AFD1 and $AFD5 taken); no script had one there.
 * WAITS: no.
 * Entry: nothing. Exit: Y 4, X 2; slot 2 kept, A its kind, N, Z and C from comparing it with 1 or 2; else A 4, N
 * and Z from it, C from comparing the kind with 2. V kept.
 */
Ended MariaReplaceSlotsOneTwo(void)
{
    uint8_t slot, kind;
    Ended e = ended_with_y(ended_kept(), MARIA_KIND_4);

    for (slot = 1; slot <= 2; slot++) {
        kind = RD8(OBJ->kind[slot]);
        e = ended_then(e, ended_compare(kind, 1));
        if (kind == 1) {
            continue;
        }
        e = ended_then(e, ended_compare(kind, 2));
        if (kind == 2) {
            continue;
        }
        if (slot == 1) {
            jsr_push(0xAFCB);
            MariaClearSlotAsKind(slot, MARIA_KIND_4);
            jsr_pop();
        } else {
            MariaClearSlotAsKind(slot, MARIA_KIND_4);
        }
        e = ended_then(e, ended_load(MARIA_KIND_4));
    }
    return e;
}

void abi_MariaReplaceSlotsOneTwo(void)
{
    abi_ended(MariaReplaceSlotsOneTwo());
    cpu.x = 2;
}

/*
 * @routine 01BC:7FC RichterObjectStopX
 * @run 6D:BFFC
 * WHAT IT DOES: Stops an object along X.
 * HOW: Zeroes OBJ_VX_LO and OBJ_VX_HI.
 * WAITS: no.
 * Entry: X object. Exit: all registers and flags kept.
 */
void RichterObjectStopX(uint8_t slot)
{
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
}

void abi_RichterObjectStopX(void)
{
    RichterObjectStopX(cpu.x);
}

/*
 * @routine 01BD:003 RichterObjectStop
 * @run 6E:C003
 * WHAT IT DOES: Stops an object along X and Y.
 * HOW: RichterObjectStopX, then runs on into RichterObjectStopY.
 * WAITS: no.
 * Entry: X object. Exit: all registers and flags kept.
 */
void RichterObjectStop(uint8_t slot)
{
    jsr_push(0xC005);
    RichterObjectStopX(slot);
    jsr_pop();
    RichterObjectStopY(slot);
}

void abi_RichterObjectStop(void)
{
    RichterObjectStop(cpu.x);
}

/*
 * @routine 01BD:005 RichterObjectStopY
 * @run 6E:C005
 * WHAT IT DOES: Stops an object along Y.
 * HOW: Zeroes OBJ_VY_LO and OBJ_VY_HI.
 * WAITS: no.
 * Entry: X object. Exit: all registers and flags kept.
 */
void RichterObjectStopY(uint8_t slot)
{
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_RichterObjectStopY(void)
{
    RichterObjectStopY(cpu.x);
}

/*
 * Richter's objects in bank $6E, from $C076 on: the pieces of his death, the dispatch of slots 1 to
 * 15 by kind (the 23 words at $C3BE), and each kind's handler. Their bodies take the slot and
 * return the one they leave; the _shim helpers set the registers where a value passes on: X and Y that a later
 * sound call pushes, and what the stage's code or a handler outside this C is entered with. Kinds are named by number
 * where the code does not settle what they are.
 */

static void start_animation_exit_shim(StartedAnimation started)
{
    animation_exit_shim(started.animation);
    cpu.a = 1;
    abi_nz(started.state);
}

/* What the object routines' typed C leaves, as their wrappers give it. */
static void from_player_exit(ObjectFromPlayer from)
{
    cpu.a = from.facing;
    abi_nz(from.facing);
    abi_flag(P_C, (from.player_2fe8 & 0x80) != 0);
}

static void sound_exit(uint8_t command)
{
    sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
}

/* RichterObjectAnimationWait at a JSR: true when it took the caller's return address (the caller ends). */
static bool object_wait(uint8_t slot, uint16_t ret)
{
    AnimationWaitEnd wait;

    jsr_push(ret);
    wait = RichterObjectAnimationWait(slot);
    animation_exit_shim(wait.step);
    if (wait.dropped) {
        return true;
    }
    jsr_pop();
    return false;
}

enum {
    SLOT_END = 0x10, DEATH_PIECE_KIND = 1, DEATH_PIECE_TIMER_STEP = 2, DEATH_ROW_COUNT = 0x60,
    DEATH_ROW_TOP = 0x41, DEATH_POINTS = 6, DEATH_X_MIN = 0x10, DEATH_X_MAX = 0xF0, SCRIPT_DEATH_PIECE = 8,
    PLAYER_STATE_HIT = 9, DEATH_POINT_GAP = 0x40, DEATH_PIECE_LAST = 0x0F, DEATH_PIECE_ANIMATION = 0x14,
    DEATH_END_ROW = 0x40, CAMERA_NO_SCROLL = 0x17
};

/* What the next call into the stage's code is entered with: the add's A, C and V, and X counted down from what
 * that code left. */
static uint8_t death_point_exit_shim(Sum high)
{
    abi_exit_sum(high);
    cpu.x--;
    abi_nz(cpu.x);
    return cpu.x;
}

/* The stage's code is entered with A the player's OBJ_WORK_K, N and Z from it. */
static void death_point_entry_shim(uint8_t value)
{
    cpu.a = value;
    abi_nz(value);
}

/* The registers a body's later calls read or push (SoundCommand pushes X and Y): set where the assembly sets them. */
static void x_shim(uint8_t x)
{
    cpu.x = x;
}

static void y_shim(uint8_t y)
{
    cpu.y = y;
}

/* LDX zRichterObject, as each kind's step begins. */
static uint8_t object_ldx_shim(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    cpu.x = slot;
    return slot;
}

/* A handler outside this C is entered with A and X the index of its word, N and Z from it. */
static void table_jump_shim(uint8_t index)
{
    cpu.a = index;
    cpu.x = index;
    abi_nz(index);
}

/* The row of points' first call into the stage's code is entered with the carry of the compare before it. */
static void row_entry_shim(bool carry)
{
    abi_flag(P_C, carry);
}

/* StageTileRead's registers and, from them, the attribute left in A. */
static uint8_t tile_attribute_shim(TileRead read)
{
    terrain_read_exit_shim(read);
    return cpu.a;
}

/*
 * @routine 01BD:11C RichterDeathPointStep
 * @run 6E:C11C
 * WHAT IT DOES: Gives the stage overlay's entry at $8009 the point in zTemp08-09, then moves the point $40
 * on and counts X down.
 * HOW: The JSR to $8009 (the C of the routine resident there), a 16-bit add of $0040, DEX.
 * WAITS: no.
 * Entry: X the count, the rest as the stage's code takes them. Exit: the count left (X, N and Z from it),
 * one below the X the stage's code left; A the point's high byte, C and V from its add (the next call to
 * the stage's code is entered with them); Y as the stage's code left it.
 */
uint8_t RichterDeathPointStep(uint8_t count)
{
    unsigned low;
    Sum high;

    cpu.x = count;
    call_routine(0xC11F, StageVecClearBitRows);
    low = (unsigned)RD8(ZP->temp08) + DEATH_POINT_GAP;
    WR8(ZP->temp08, (uint8_t)low);
    high = add_bytes(0, RD8(ZP->temp09), low > 0xFF);
    WR8(ZP->temp09, high.value);
    return death_point_exit_shim(high);
}

/*
 * @routine 01BD:100 RichterDeathPointRow
 * @run 6E:C100
 * WHAT IT DOES: Gives the stage overlay's entry at $8009 X points $40 apart from zTemp08-09, each with his
 * OBJ_WORK_K in A as zTemp0F; what the stage's code leaves in zTemp0F is his OBJ_WORK_K after; his OBJ_WORK_J
 * counts down, and at 0 his frame and kind go.
 * HOW: RichterDeathPointStep X times.
 * WAITS: no.
 * Entry: the count (X), zTemp08-09 the first point. Exit: X 0; Y as the stage's code left it; no caller
 * reads more.
 */
void RichterDeathPointRow(uint8_t count)
{
    uint8_t value, left;

    cpu.x = count;
    do {
        value = RD8(OBJ->work_k[0]);
        WR8(ZP->temp0f, value);
        death_point_entry_shim(value);
        jsr_push(0xC108);
        left = RichterDeathPointStep(cpu.x);
        jsr_pop();
    } while (left != 0);
    value = RD8(ZP->temp0f);
    WR8(OBJ->work_k[0], value);
    if (DEC8(OBJ->work_j[0]) != 0) {
        return;
    }
    WR8(OBJ->frame[0], 0);
    WR8(OBJ->kind[0], 0);
}

/*
 * @routine 01BD:090 RichterDeathFrame
 * @run 6E:C090
 * WHAT IT DOES: The player's object in his death (state 0 on the floor, then state 1): moved with the
 * scroll, held between $10 and $F0 across, falling; when the animation ends, slots 1 to 15 become pieces
 * (kind 1, a timer of four times the slot), the death's row of points starts ($60, OBJ_WORK_K 0), the
 * death's sound, state 1. In state 1, moved and falling on even frames; the row of points from $6080 once
 * OBJ_WORK_J is down to $40.
 * HOW: RichterObjectScrollAndMove, RichterObjectFall, RichterAnimationRunning, RichterDeathSound;
 * RichterDeathPointRow.
 * WAITS: no.
 * Entry: the player's slot, 0 (X). Exit: X 0; Y as the callees and the loop leave it (a later sound call
 * pushes it); no caller reads more.
 */
uint8_t RichterDeathFrame(uint8_t slot)
{
    AnimationStep running;
    uint8_t x, piece;

    if (RD8(OBJ->kind[slot]) == 0) {
        return slot;
    }
    if (RD8(OBJ->state[0]) != 0) {
        if ((RD8(ZP->frame_tick) & 0x01) == 0) {
            jsr_push(0xC0E8);
            axis_move_exit_shim(RichterObjectScrollAndMove(slot));
            jsr_pop();
            jsr_push(0xC0EB);
            abi_exit_sum(RichterObjectFall(slot));
            jsr_pop();
        }
        if (RD8(OBJ->work_j[0]) >= DEATH_ROW_TOP) {
            DEC8(OBJ->work_j[0]);
            return slot;
        }
        WR8(ZP->temp09, 0x60);
        WR8(ZP->temp08, 0x80);
        row_entry_shim(false);
        RichterDeathPointRow(DEATH_POINTS);
        return 0;
    }
    jsr_push(0xC09E);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    x = RD8(OBJ->x_lo[0]);
    if (x < DEATH_X_MIN) {
        WR8(OBJ->x_lo[0], DEATH_X_MIN);
    } else if (x >= DEATH_X_MAX) {
        WR8(OBJ->x_lo[0], DEATH_X_MAX);
    }
    jsr_push(0xC0B8);
    (void)RichterObjectFall(slot);
    jsr_pop();
    jsr_push(0xC0BB);
    running = RichterAnimationRunning();
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz != 0) {
        return slot;
    }
    piece = 1;
    do {
        WR8(OBJ->kind[piece], DEATH_PIECE_KIND);
        WR8(OBJ->anim_timer[piece], (uint8_t)(piece << 2));
        piece++;
    } while (piece != SLOT_END);
    WR8(OBJ->work_j[0], DEATH_ROW_COUNT);
    WR8(OBJ->work_k[0], 0);
    x_shim(slot);
    y_shim(piece);
    jsr_push(0xC0DB);
    death_exit_shim(RichterDeathSound(slot, piece));
    jsr_pop();
    INC8(OBJ->state[0]);
    return slot;
}

/*
 * @routine 01BD:12D RichterDeathPieceFrame
 * @run 6E:C12D
 * WHAT IT DOES: One of the death's pieces, slots 1 to 15: its state's handler, if the slot holds an object.
 * HOW: zRichterObject keeps the slot; the four words at $C13D by OBJ_STATE.
 * WAITS: no.
 * Entry: the slot (X). Exit: X the slot, as the handler leaves it from zRichterObject (the caller counts
 * on from it); Y as the handler leaves it.
 */
uint8_t RichterDeathPieceFrame(uint8_t slot)
{
    uint16_t entry, handler;
    uint8_t index, low;

    if (RD8(OBJ->kind[slot]) == 0) {
        return slot;
    }
    WR8(ZP->richter_object, slot);
    index = (uint8_t)(RD8(OBJ->state[slot]) << 1);
    entry = (uint16_t)(RichterDeathPieceStates + index);
    low = rd8(entry);
    handler = (uint16_t)(low | (rd8((uint16_t)(entry + 1)) << 8));
    switch (handler) {
    case 0xC145:
        return RichterDeathPieceStart();
    case 0xC187:
        return RichterDeathPieceFly();
    case 0xC190:
        return RichterDeathPieceFall();
    case 0xC1A5:
        return RichterDeathPieceEnd();
    default:
        table_jump_shim(index);
        run_routine(handler);
        return cpu.x;
    }
}

/*
 * @routine 01BD:076 RichterDeathObjects
 * @run 6E:C076
 * WHAT IT DOES: The frame of his death's objects: the player's object, the scroll's steps stopped, then
 * each of slots 1 to 15 as a piece.
 * HOW: RichterDeathFrame for slot 0; ScrollStep cleared; RichterDeathPieceFrame for X 1 to $0F.
 * WAITS: no.
 * Entry: nothing. Exit: X $10; Y as the last piece left it; no caller reads more.
 */
uint8_t RichterDeathObjects(void)
{
    uint8_t slot;

    jsr_push(0xC07A);
    slot = RichterDeathFrame(0);
    jsr_pop();
    WR8(SCROLLE->step_x_hi[0], 0);
    WR8(SCROLLE->step_x_lo[0], 0);
    WR8(SCROLLE->step_y_lo[0], 0);
    WR8(SCROLLE->step_y_hi[0], 0);
    slot++;
    do {
        jsr_push(0xC08A);
        slot = RichterDeathPieceFrame(slot);
        jsr_pop();
        slot++;
    } while (slot != SLOT_END);
    return slot;
}

/*
 * @routine 01BD:145 RichterDeathPieceStart
 * @run 6E:C145
 * WHAT IT DOES: A death piece's state 0: when its timer runs out, put at the player by the slot's offsets,
 * flung up and across by the slot's speeds, marked, animation $14.
 * HOW: The slot's bytes at $C218 and $C228 as RichterObjectAtPlayer's offsets; Y speed $FF and the byte at
 * $C1E8; X speed the word at $C1F8; RichterObjectMarkOn; a jump to RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as the animation's start leaves it once it starts;
 * no caller reads more.
 */
uint8_t RichterDeathPieceStart(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value, index;

    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    value = rd8((uint16_t)(RichterDeathPieceOffsetsX + slot));
    WR8(ZP->temp04, value);
    value = rd8((uint16_t)(RichterDeathPieceOffsetsY + slot));
    WR8(ZP->temp06, value);
    jsr_push(0xC15A);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    value = rd8((uint16_t)(RichterDeathPieceSpeedsY + slot));
    WR8(OBJ->vy_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFF);
    index = (uint8_t)(slot << 1);
    value = rd8((uint16_t)(RichterDeathPieceSpeedsX + index));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(RichterDeathPieceSpeedsX + 1 + index));
    WR8(OBJ->vx_hi[slot], value);
    jsr_push(0xC177);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
    y_shim(index);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, DEATH_PIECE_ANIMATION));
    return slot;
}

/*
 * @routine 01BD:17C RichterDeathPieceMove
 * @run 6E:C17C
 * WHAT IT DOES: A death piece moves with the scroll and falls slowly; then X against $0F.
 * HOW: RichterObjectScrollAndMove, RichterObjectFallSlow, CPX.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: the slot (X); Z set (with N and C of the compare) for the last
 * piece, which its callers branch on.
 */
uint8_t RichterDeathPieceMove(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    jsr_push(0xC181);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    jsr_push(0xC184);
    abi_exit_sum(RichterObjectFallSlow(slot));
    jsr_pop();
    return slot;
}

/*
 * @routine 01BD:187 RichterDeathPieceFly
 * @run 6E:C187
 * WHAT IT DOES: A death piece's state 1: moves until its animation ends, then the next state.
 * HOW: RichterDeathPieceMove, RichterObjectAnimationWait, a jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. Where the animation still runs,
 * RichterObjectAnimationWait drops this routine's return address.
 */
uint8_t RichterDeathPieceFly(void)
{
    uint8_t slot;

    jsr_push(0xC18A);
    slot = RichterDeathPieceMove();
    jsr_pop();
    x_shim(slot);
    if (object_wait(slot, 0xC18D)) {
        return slot;
    }
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BD:190 RichterDeathPieceFall
 * @run 6E:C190
 * WHAT IT DOES: A death piece's state 2: moves; the last piece (slot $0F), once the player's OBJ_WORK_J is
 * 0, starts the end's row ($40, OBJ_WORK_K 0) and goes on.
 * HOW: RichterDeathPieceMove; its RTS where it is not the last ($C186); RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
 */
uint8_t RichterDeathPieceFall(void)
{
    uint8_t slot;

    jsr_push(0xC193);
    slot = RichterDeathPieceMove();
    jsr_pop();
    if (slot != DEATH_PIECE_LAST || RD8(OBJ->work_j[0]) != 0) {
        return slot;
    }
    WR8(OBJ->work_j[0], DEATH_END_ROW);
    WR8(OBJ->work_k[0], 0);
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BD:1A5 RichterDeathPieceEnd
 * @run 6E:C1A5
 * WHAT IT DOES: A death piece's state 3: moves; the last piece gives the end's row of six points from $6C00,
 * and when the player's OBJ_WORK_J runs out clears slots 1 to 15 and sets zField89 to 1.
 * HOW: RichterDeathPieceMove; RichterDeathPointRow; ClearObject (through its kernel vector).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as the stage's code left it on the last piece; no
 * caller reads more.
 */
uint8_t RichterDeathPieceEnd(void)
{
    uint8_t slot, other;

    jsr_push(0xC1A8);
    slot = RichterDeathPieceMove();
    jsr_pop();
    if (slot != DEATH_PIECE_LAST) {
        return slot;
    }
    WR8(ZP->temp09, 0x6C);
    WR8(ZP->temp08, 0x00);
    row_entry_shim(true);
    jsr_push(0xC1B7);
    RichterDeathPointRow(DEATH_POINTS);
    jsr_pop();
    slot = RD8(ZP->richter_object);
    if (RD8(OBJ->work_j[0]) != 0) {
        return slot;
    }
    for (other = 1; other != SLOT_END; other++) {
        jsr_push(0xC1C3);
        ClearObject(other);
        jsr_pop();
    }
    WR8(ZP->field89, 1);
    return RD8(ZP->richter_object);
}

enum { COMPANION_FIRST = 1, COMPANION_END = 3, SPRITE_SET_COMPANION = 3, COMPANION_DROP = 0x10,
       COMPANION_MARK = 0x08, COMPANION_HOLD = 0x08, SUB_MODE_ENDING = 3,
       COMPANION_ANIMATION = 0x11 };

/*
 * @routine 01BD:241 RichterCompanionKind1
 * @run 6E:C241
 * WHAT IT DOES: Slot 1 or 2 holding kind 1 or 2. State 0: when its timer runs out (or was 0), animation
 * $11, sprite set 3, state 1, its place from the player's by the offsets at $C2EF and $C2F3 (by the slot
 * less 1 and bit 1 of zFrameTick, kept in OBJ_WORK_E), and the timer $10 when the stage's terrain $10 below
 * him has bit 3. State 1: when the timer runs out, script 8 and the slot emptied; otherwise it rises with
 * OBJ_WORK_D, and once the animation ends goes back to state 0 unless the player's OBJ_ANIM_TIMER is below
 * 8, his invincibility runs, or the game is in sub-mode 3 (then emptied).
 * HOW: RichterObjectSetAnimation; StageTileRead ($8006); RichterStartHitScript with X pushed;
 * RichterObjectAnimationWait; ClearObject (through its kernel vector).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterCompanionKind1(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, rise, value;
    unsigned sum;
    TileRead read;
    AnimationStep animation;

    if (RD8(OBJ->state[slot]) != 0) {
        if (RD8(OBJ->anim_timer[slot]) != 0 && DEC8(OBJ->anim_timer[slot]) == 0) {
            push8(slot);
            jsr_push(0xC2B8);
            RichterStartHitScript(SCRIPT_DEATH_PIECE);
            hit_script_exit_shim(SCRIPT_DEATH_PIECE);
            jsr_pop();
            slot = pull8();
            x_shim(slot);
            ClearObject(slot);
            return slot;
        }
        index = RD8(OBJ->work_e[slot]);
        y_shim(index);
        rise = (uint8_t)-RD8(OBJ->work_d[slot]);
        value = (uint8_t)(rise + rd8((uint16_t)(RichterCompanionOffsetsY + index)));
        value = (uint8_t)(value + RD8(OBJ->y_lo[0]));
        WR8(OBJ->y_lo[slot], value);
        INC8(OBJ->work_d[slot]);
        if (object_wait(slot, 0xC2D6)) {
            return slot;
        }
        if (RD8(OBJ->anim_timer[0]) < COMPANION_HOLD || RD8(PVARS->invincible_timer) != 0 ||
            RD8(ZP->game_sub_mode) == SUB_MODE_ENDING) {
            ClearObject(slot);
            return slot;
        }
        WR8(OBJ->work_d[slot], 0);
        WR8(OBJ->state[slot], 0);
        return slot;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0 && DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    jsr_push(0xC257);
    animation = RichterObjectSetAnimation(slot, COMPANION_ANIMATION);
    animation_exit_shim(animation);
    jsr_pop();
    WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
    INC8(OBJ->state[slot]);
    WR8(ZP->temp00, (uint8_t)(slot - 1));
    value = (uint8_t)(RD8(ZP->frame_tick) & 0x02);
    index = (uint8_t)(value | RD8(ZP->temp00));
    WR8(OBJ->work_e[slot], index);
    y_shim(index);
    value = RD8(OBJ->y_lo[0]);
    sum = (unsigned)value + rd8((uint16_t)(RichterCompanionOffsetsY + index));
    WR8(OBJ->y_lo[slot], (uint8_t)sum);
    value = (uint8_t)((sum >> 8) + RD8(OBJ->y_hi[0]));
    WR8(OBJ->y_hi[slot], value);
    value = RD8(OBJ->x_lo[0]);
    value = (uint8_t)(value + rd8((uint16_t)(RichterCompanionOffsetsX + index)));
    WR8(OBJ->x_lo[slot], value);
    value = RD8(OBJ->x_lo[0]);
    WR8(ZP->temp00, value);
    WR8(ZP->temp01, 0);
    sum = (unsigned)RD8(OBJ->y_lo[0]) + COMPANION_DROP;
    WR8(ZP->temp02, (uint8_t)sum);
    if (sum > 0xFF) {
        return slot;
    }
    WR8(ZP->temp03, 0);
    jsr_push(0xC29E);
    read = StageTileRead();
    value = tile_attribute_shim(read);
    jsr_pop();
    if ((value & COMPANION_MARK) != 0) {
        WR8(OBJ->anim_timer[slot], 0x10);
    }
    return slot;
}

/*
 * @routine 01BD:2F7 RichterCompanionKind3
 * @run 6E:C2F7
 * WHAT IT DOES: Slot 1 or 2 holding kind 3: emptied while the player is in state 9; state 0 takes his
 * sprite flip, goes to his place, sprite set 3, frame $14, timer $80; state 1 stays at his place, marked,
 * and is emptied when the timer runs out.
 * HOW: RichterObjectTake2FE8, RichterObjectAtPlayerPlace, RichterObjectNextState, RichterObjectMarkOn;
 * ClearObject (through its kernel vector).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
 */
uint8_t RichterCompanionKind3(void)
{
    uint8_t slot = object_ldx_shim();

    if (RD8(OBJ->state[0]) == PLAYER_STATE_HIT) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->state[slot]) != 0) {
        jsr_push(0xC320);
        (void)RichterObjectAtPlayerPlace(slot);
        jsr_pop();
        jsr_push(0xC323);
        (void)RichterObjectMarkOn(slot);
        jsr_pop();
        if (DEC8(OBJ->anim_timer[slot]) == 0) {
            ClearObject(slot);
        }
        return slot;
    }
    jsr_push(0xC308);
    (void)RichterObjectTake2FE8(slot);
    jsr_pop();
    jsr_push(0xC30B);
    (void)RichterObjectAtPlayerPlace(slot);
    jsr_pop();
    WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
    WR8(OBJ->frame[slot], 0x14);
    WR8(OBJ->anim_timer[slot], 0x80);
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BD:36E RichterCompanionAtPlayer
 * @run 6E:C36E
 * WHAT IT DOES: Puts a kind 4 companion at the player by the slot and the player's state: the offsets at
 * $C386, two bytes at twice the slot less 1 plus the byte at $C396 by his state.
 * HOW: A jump to RichterObjectAtPlayer with zTemp04 and zTemp06.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the offset into the places; no caller reads more.
 */
void RichterCompanionAtPlayer(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(slot - 1) << 1);
    uint8_t state = RD8(OBJ->state[0]);
    uint8_t value;

    index = (uint8_t)(index + rd8((uint16_t)(RichterCompanionPlaceByState + state)));
    y_shim(index);
    value = rd8((uint16_t)(RichterCompanionPlaces + index));
    WR8(ZP->temp04, value);
    value = rd8((uint16_t)(RichterCompanionPlaces + 1 + index));
    WR8(ZP->temp06, value);
    (void)RichterObjectAtPlayer(slot);
}

/*
 * @routine 01BD:34A RichterCompanionKind4
 * @run 6E:C34A
 * WHAT IT DOES: Slot 1 or 2 holding kind 4: state 0 takes the player's facing, marked, put at him,
 * sprite set 3, animation $1B, state 1; state 1 moves with the scroll and stays at him while the
 * animation runs, emptied at its end.
 * HOW: RichterObjectFromPlayer, RichterObjectMarkOn, RichterCompanionAtPlayer, RichterObjectSetAnimation,
 * RichterObjectNextState; RichterObjectScrollAndMove, RichterObjectAnimationRunning; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last call leaves it; no caller reads more.
 */
uint8_t RichterCompanionKind4(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;

    if (RD8(OBJ->state[slot]) != 0) {
        jsr_push(0xC369);
        axis_move_exit_shim(RichterObjectScrollAndMove(slot));
        jsr_pop();
        jsr_push(0xC36C);
        animation = RichterObjectAnimationRunning(slot);
        jsr_pop();
        animation_exit_shim(animation);
        if (animation.nz == 0) {
            ClearObject(slot);
            return slot;
        }
        RichterCompanionAtPlayer(slot);
        return slot;
    }
    jsr_push(0xC354);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    jsr_push(0xC357);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
    jsr_push(0xC359);
    RichterCompanionAtPlayer(slot);
    jsr_pop();
    WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
    jsr_push(0xC363);
    animation = RichterObjectSetAnimation(slot, 0x1B);
    animation_exit_shim(animation);
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BD:338 RichterCompanionByKind
 * @run 6E:C338
 * WHAT IT DOES: Runs slot 1's or 2's handler by its kind: none for 0, RichterCompanionKind1 for 1 and 2,
 * RichterCompanionKind3, RichterCompanionKind4.
 * HOW: The five words at $C340 by OBJ_KIND.
 * WAITS: no.
 * Entry: the slot (X). Exit: X as the handler leaves it (the slot, from zRichterObject, or for kind 0
 * zRichterObject); Y as the handler leaves it.
 */
uint8_t RichterCompanionByKind(uint8_t slot)
{
    uint16_t entry, handler;
    uint8_t index, low;

    index = (uint8_t)(RD8(OBJ->kind[slot]) << 1);
    entry = (uint16_t)(RichterCompanionKinds + index);
    low = rd8(entry);
    handler = (uint16_t)(low | (rd8((uint16_t)(entry + 1)) << 8));
    switch (handler) {
    case 0xC409:
        return RichterObjectSlot();
    case 0xC241:
        return RichterCompanionKind1();
    case 0xC2F7:
        return RichterCompanionKind3();
    case 0xC34A:
        return RichterCompanionKind4();
    default:
        table_jump_shim(index);
        run_routine(handler);
        return cpu.x;
    }
}

/*
 * @routine 01BD:32C RichterCompanions
 * @run 6E:C32C
 * WHAT IT DOES: Runs slots 1 and 2.
 * HOW: zRichterObject each slot; RichterCompanionByKind.
 * WAITS: no.
 * Entry: nothing. Exit: X 3; Y as the last handler left it; no caller reads more.
 */
uint8_t RichterCompanions(void)
{
    uint8_t slot = COMPANION_FIRST;

    do {
        WR8(ZP->richter_object, slot);
        x_shim(slot);
        jsr_push(0xC332);
        slot = RichterCompanionByKind(slot);
        jsr_pop();
        slot++;
    } while (slot != COMPANION_END);
    return slot;
}

/*
 * @routine 01BD:3B4 RichterObjectByKind
 * @run 6E:C3B4
 * WHAT IT DOES: Runs an object of slots 3 to 15 by its kind: the 23 handlers at $C3BE.
 * HOW: zRichterObject the slot; the jump by twice OBJ_KIND.
 * WAITS: no.
 * Entry: the slot (X). Exit: X and Y as the handler leaves them.
 */
uint8_t RichterObjectByKind(uint8_t slot)
{
    uint16_t entry, handler;
    uint8_t index, low;

    WR8(ZP->richter_object, slot);
    index = (uint8_t)(RD8(OBJ->kind[slot]) << 1);
    entry = (uint16_t)(RichterObjectKinds + index);
    low = rd8(entry);
    handler = (uint16_t)(low | (rd8((uint16_t)(entry + 1)) << 8));
    table_jump_shim(index);
    switch (handler) {
    case 0xC409: return RichterObjectSlot();
    case 0xC40C: return RichterWhipFrame();
    case 0xC57C: return RichterKind2Frame();
    case 0xC64D: return RichterKind3Frame();
    case 0xCB6C: return RichterKind4Frame();
    case 0xC858: return RichterKind5Frame();
    case 0xC991: return RichterKind6Frame();
    case 0xCB01: return RichterKind7Frame();
    case 0xD0BA: return RichterKind8Frame();
    case 0xC83B: return RichterKind9Frame();
    case 0xCE13: return RichterKind10Frame();
    case 0xCF0C: return RichterKind11Frame();
    case 0xD05F: return RichterKind12Frame();
    case 0xD2DE: return RichterKind13Frame();
    case 0xD41A: return RichterKind14Frame();
    case 0xD4DA: return RichterKind15Frame();
    case 0xD5AD: return RichterKind16Frame();
    case 0xD6A5: return RichterKind17Frame();
    case 0xD6EC: return RichterKind18Frame();
    case 0xD86F: return RichterKind19Frame();
    case 0xD945: return RichterKind20Frame();
    case 0xDA3D: return RichterObjectSlotLast();
    case 0xC56E: return RichterKind22Frame();
    default: run_routine(handler); break;
    }
    return cpu.x;
}

/*
 * @routine 01BD:3A7 RichterObjects
 * @run 6E:C3A7
 * WHAT IT DOES: Richter's objects' frame: slots 1 and 2, then each of slots 3 to 15 by its kind.
 * HOW: RichterCompanions; RichterObjectByKind for X 3 to $0F.
 * WAITS: no.
 * Entry: nothing. Exit: X $10; Y as the last handler left it; no caller reads more.
 */
uint8_t RichterObjects(void)
{
    uint8_t slot;

    jsr_push(0xC3AA);
    (void)RichterCompanions();
    jsr_pop();
    slot = 3;
    do {
        x_shim(slot);
        jsr_push(0xC3AE);
        slot = RichterObjectByKind(slot);
        jsr_pop();
        slot++;
    } while (slot != SLOT_END);
    return slot;
}

/*
 * @routine 01BD:3F5 RichterObjectMarkThenFromPlayer
 * @run 6E:C3F5
 * WHAT IT DOES: Marks the object on, then as RichterObjectFromPlayer.
 * HOW: RichterObjectMarkOn; runs on into RichterObjectFromPlayer.
 * WAITS: no.
 * Entry: the object (X). Exit: as RichterObjectFromPlayer.
 */
ObjectFromPlayer RichterObjectMarkThenFromPlayer(uint8_t slot)
{
    jsr_push(0xC3F8);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
    return RichterObjectFromPlayer(slot);
}

enum { WHIP_HIT_TIMER = 5, WHIP_ANIMATION_DONE = 0xFF, WHIP_STEP_ATTACK = 1, WHIP_CHARGED = 0x0E,
       WHIP_TOP = 0x28, ENEMY_SLOTS = 0x10, HITBOX_STRUCK = 2, KIND_SPARK = 0x16, FRAME_SPARK = 0x7D,
       ANIM_SPARK = 0x1A, SLOT_SPARK = 4 };

/*
 * @routine 01BD:52B RichterWhipSpark
 * @run 6E:C52B
 * WHAT IT DOES: A spark where the whip struck, unless slot 4 is in use: the middle of the stage's report of
 * the hit (StageHitReport's boxes), kind $16 in the next slot, frame $7D, sprite set 1, animation $1A.
 * HOW: Averages by ADC and ROR; ClearObject (through its kernel vector), RichterObjectSetAnimation; X back.
 * WAITS: no.
 * Entry: the whip's slot (X). Exit: X kept; Y as the spark's animation leaves it; no caller reads more.
 */
void RichterWhipSpark(uint8_t slot)
{
    uint8_t far, near, value;
    uint8_t spark;
    AnimationStep animation;

    far = RD8(STAGEHIT->bytes[2]);
    near = RD8(STAGEHIT->bytes[0]);
    value = (uint8_t)(((unsigned)far + near) >> 1);
    near = RD8(STAGEHIT->bytes[0]);
    value = (uint8_t)(((unsigned)value + near) >> 1);
    WR8(ZP->temp00, value);
    far = RD8(STAGEHIT->bytes[3]);
    near = RD8(STAGEHIT->bytes[1]);
    WR8(ZP->temp01, (uint8_t)(((unsigned)far + near) >> 1));
    if (RD8(OBJ->kind[SLOT_SPARK]) != 0) {
        return;
    }
    spark = (uint8_t)(slot + 1);
    x_shim(spark);
    jsr_push(0xC54E);
    ClearObject(spark);
    jsr_pop();
    WR8(OBJ->kind[spark], KIND_SPARK);
    value = RD8(ZP->temp00);
    WR8(OBJ->x_lo[spark], value);
    value = RD8(ZP->temp01);
    WR8(OBJ->y_lo[spark], value);
    WR8(OBJ->frame[spark], FRAME_SPARK);
    WR8(OBJ->sprite_set[spark], 1);
    jsr_push(0xC56C);
    animation = RichterObjectSetAnimation(spark, ANIM_SPARK);
    animation_exit_shim(animation);
    jsr_pop();
    x_shim(slot);
}

/*
 * @routine 01BD:512 RichterWhipStrike
 * @run 6E:C512
 * WHAT IT DOES: When the object that tested the whip is an enemy (slot $10 up) with OBJ_HITBOX_ON 2 or more:
 * the spark and PlayerWhipStruck; then OBJ_HIT_BY_SLOT is cleared.
 * HOW: RichterWhipSpark.
 * WAITS: no.
 * Entry: the whip's slot (X). Exit: X kept; Y the hitter's slot, or as the spark left it; no caller reads
 * more.
 */
void RichterWhipStrike(uint8_t slot)
{
    uint8_t hitter = RD8(OBJ->hit_by_slot[slot]);

    y_shim(hitter);
    if (hitter >= ENEMY_SLOTS && RD8(OBJ->hitbox_on[hitter]) >= HITBOX_STRUCK) {
        jsr_push(0xC522);
        RichterWhipSpark(slot);
        jsr_pop();
        WR8(PVARS->whip_struck, 1);
    }
    WR8(OBJ->hit_by_slot[slot], 0);
}

/*
 * @routine 01BD:40C RichterWhipFrame
 * @run 6E:C40C
 * WHAT IT DOES: The whip, kind 1: in state 0, hit timer 5, his facing and place, and the animation for his
 * state (the bytes at $C505) started. After: unmarked, his facing, its charge counted and checked, his place,
 * the animation by his state (none for $FF, emptied then); emptied unless he is at step 1 attacking and the
 * animation runs; quickened, its sprite flipped from the charge's 14th frame on, flashed, struck, hitbox
 * on; marked while it is above row $28.
 * HOW: RichterObjectFromPlayer, RichterObjectAtPlayerPlace, RichterObjectStartAnimation; RichterObjectMarkOff,
 * RichterObjectCharge, RichterObjectQuicken, RichterObjectAnimationRunning, RichterChargePads,
 * RichterObjectFlash, RichterWhipStrike, RichterObjectHitboxOn, RichterObjectMarkOn; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterWhipFrame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t state, animation, charged;
    AnimationStep running;

    if (RD8(OBJ->state[slot]) == 0) {
        WR8(OBJ->work_n[slot], WHIP_HIT_TIMER);
        jsr_push(0xC41B);
        (void)RichterObjectFromPlayer(slot);
        jsr_pop();
        jsr_push(0xC41E);
        (void)RichterObjectAtPlayerPlace(slot);
        jsr_pop();
        state = RD8(OBJ->state[0]);
        y_shim(state);
        animation = rd8((uint16_t)(RichterWhipAnimations + state));
        start_animation_exit_shim(RichterObjectStartAnimation(slot, animation));
        return slot;
    }
    jsr_push(0xC42A);
    (void)RichterObjectMarkOff(slot);
    jsr_pop();
    jsr_push(0xC42D);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    INC8(OBJ->work_d[slot]);
    jsr_push(0xC433);
    charge_exit(RichterObjectCharge(slot));
    jsr_pop();
    jsr_push(0xC436);
    (void)RichterObjectAtPlayerPlace(slot);
    jsr_pop();
    state = RD8(OBJ->state[0]);
    y_shim(state);
    animation = rd8((uint16_t)(RichterWhipAnimations + state));
    WR8(OBJ->animation[slot], animation);
    if (animation == WHIP_ANIMATION_DONE || RD8(OBJ->substate[0]) != WHIP_STEP_ATTACK) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xC44D);
    (void)RichterObjectQuicken(slot);
    jsr_pop();
    jsr_push(0xC450);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        ClearObject(slot);
        return slot;
    }
    charged = RD8(OBJ->work_d[slot]);
    if (charged >= WHIP_CHARGED) {
        charged = (uint8_t)(charged - WHIP_CHARGED);
        y_shim(charged);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(rd8((uint16_t)(RichterChargePads + 2 + charged)) | 0x80));
    }
    jsr_push(0xC468);
    flash_exit(RichterObjectFlash(slot));
    jsr_pop();
    jsr_push(0xC46B);
    RichterWhipStrike(slot);
    jsr_pop();
    jsr_push(0xC46E);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    if (RD8(OBJ->y_lo[slot]) < WHIP_TOP) {
        (void)RichterObjectMarkOn(slot);
    }
    return slot;
}

/*
 * @routine 01BD:56E RichterKind22Frame
 * @run 6E:C56E
 * WHAT IT DOES: Kind $16, the whip's spark: moves with the scroll until its animation ends, then is emptied.
 * HOW: RichterObjectScrollAndMove, RichterObjectAnimationRunning; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as the animation's step leaves it; no caller reads
 * more.
 */
uint8_t RichterKind22Frame(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep running;

    jsr_push(0xC573);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    jsr_push(0xC576);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        ClearObject(slot);
    }
    return slot;
}

/*
 * @routine 01BD:5BD RichterObjectStartAnimation
 * @run 6E:C5BD
 * WHAT IT DOES: Starts an object's animation, sprite set 1, and its next state.
 * HOW: RichterObjectSetAnimation; runs on into RichterObjectNextState.
 * WAITS: no.
 * Entry: the object and the animation (X, A). Exit: X kept; Y, C and V as RichterObjectSetAnimation left
 * them, A 1, N and Z from the new state.
 */
StartedAnimation RichterObjectStartAnimation(uint8_t slot, uint8_t animation)
{
    StartedAnimation started;

    jsr_push(0xC5C0);
    started.animation = RichterObjectSetAnimation(slot, animation);
    jsr_pop();
    animation_exit_shim(started.animation);
    WR8(OBJ->sprite_set[slot], 1);
    started.state = RichterObjectNextState(slot);
    return started;
}

enum { FALL_CAP = 7 };

/* The same leaves for the typed bodies: the registers they leave pass on (Y is pushed by a later sound call). */
static void velocity_x_shim(uint8_t slot, uint8_t entry)
{
    abi_ended(set_velocity_from_table_exit_shim(SetVelocityXFromTable(slot, entry)));
}

static void velocity_y_shim(uint8_t slot, uint8_t entry)
{
    abi_ended(set_velocity_from_table_exit_shim(SetVelocityYFromTable(slot, entry)));
}

static void negate_if_left_shim(uint8_t slot)
{
    abi_ended(negate_velocity_exit_shim(NegateVelocityXIfFacingLeft(slot)));
}

/* RichterFlagsAgainstFour: true when the player's animation is at step 4; slot becomes the zRichterObject it reads. */
static bool flags_against_four_shim(uint8_t *slot)
{
    ObjArm arm = RichterFlagsAgainstFour();
    EndedX r = richter_flags_against_four_exit_shim(arm);

    abi_ended(r.end);
    cpu.x = r.x;
    *slot = r.x;
    return arm.first == 4;
}

/* What RichterObjectFallCapped leaves: the add's flags, then the compare with the cap and the hold at it. */
static void fall_capped_exit_shim(Sum high)
{
    abi_exit_sum(high);
    if (!(high.value & 0x80)) {
        abi_nz((uint8_t)(high.value - FALL_CAP));
        abi_flag(P_C, high.value >= FALL_CAP);
        if (high.value >= FALL_CAP) {
            cpu.a = FALL_CAP;
            abi_nz(FALL_CAP);
        }
    }
}

/*
 * @routine 01BD:637 RichterObjectFallCapped
 * @run 6E:C637
 * WHAT IT DOES: Adds A to an object's Y speed as a fall, held at $0700.
 * HOW: RichterObjectSetFall; at 7 and up the speed is $0700.
 * WAITS: no.
 * Entry: the object and the pull (X, A). Exit: X kept; A, N, Z, C and V as RichterObjectSetFall left
 * them, or as the compare with 7 and the hold at it did; no caller reads more.
 */
Sum RichterObjectFallCapped(uint8_t slot, uint8_t pull)
{
    unsigned low = (unsigned)pull + RD8(OBJ->vy_lo[slot]);
    Sum high;

    jsr_push(0xC63E);
    high = RichterObjectSetFall(slot, (uint8_t)low, low > 0xFF);
    jsr_pop();
    if (!(high.value & 0x80) && high.value >= FALL_CAP) {
        WR8(OBJ->vy_hi[slot], FALL_CAP);
        WR8(OBJ->vy_lo[slot], 0);
    }
    return high;
}

/* RichterStateDoubled: the state of zRichterObject's slot doubled, left in X with the flags of its shift. */
static uint8_t state_doubled_shim(void)
{
    EndedX r = richter_state_doubled_exit_shim(RichterStateDoubled());

    abi_ended(r.end);
    cpu.x = r.x;
    return r.x;
}

/* A jump through a kind's table of state handlers: the two bytes of the word at the table plus the doubled state. */
static uint16_t state_handler(uint16_t table, uint8_t index)
{
    uint16_t entry = (uint16_t)(table + index);
    uint8_t low = rd8(entry);

    return (uint16_t)(low | (rd8((uint16_t)(entry + 1)) << 8));
}

enum { THROW_SOUND_EVERY = 0x07, SOUND_THROWN_ITEM = 0x06, SOUND_ITEM_DEFLECTED = 0x11,
       PLAYER_STATE_HURT = 9, ANIMATION_DEFLECTED = 0x1C };

/*
 * @routine 01BD:5C9 RichterKind2Fly
 * @run 6E:C5C9
 * WHAT IT DOES: Kind 2 in flight: with its hitbox on, sound 6 every eighth wave count; deflected (OBJ_WORK_P
 * 2), hitbox and mark off, the bounce's speeds (X entry 7 by facing, Y entry 2), animation $1C and sound $11;
 * animation 8 once its own ends; hitbox by frame; emptied below the map or off the screen's sides; else moved
 * with the scroll and falling at $44 a frame to $0700.
 * HOW: zWaveCounter; SoundCommand; SetVelocityXFromTable, NegateVelocityXIfFacingLeft, SetVelocityYFromTable;
 * RichterObjectSetAnimation, RichterObjectAnimationRunning, RichterObjectHitboxByFrame; ClearObject;
 * RichterObjectScrollAndMove; runs on into RichterObjectFallCapped.
 * WAITS: no.
 * Entry: the slot (X). Exit: X the slot; Y as its last call leaves it (its sounds push X and Y); no
 * caller reads more.
 */
uint8_t RichterKind2Fly(uint8_t slot)
{
    AnimationStep running, animation;
    uint8_t high;

    x_shim(slot);
    if (RD8(OBJ->hitbox_on[slot]) != 0 && (RD8(ZP->wave_counter) & THROW_SOUND_EVERY) == 0) {
        jsr_push(0xC5D9);
        sound_exit(SOUND_THROWN_ITEM);
        jsr_pop();
    }
    if (RD8(OBJ->work_p[slot]) == HITBOX_STRUCK) {
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->work_p[slot], 0);
        jsr_push(0xC5EB);
        velocity_x_shim(slot, 7);
        jsr_pop();
        jsr_push(0xC5EE);
        negate_if_left_shim(slot);
        jsr_pop();
        jsr_push(0xC5F3);
        velocity_y_shim(slot, 2);
        jsr_pop();
        jsr_push(0xC5F8);
        animation = RichterObjectSetAnimation(slot, ANIMATION_DEFLECTED);
        animation_exit_shim(animation);
        jsr_pop();
        jsr_push(0xC5FD);
        sound_exit(SOUND_ITEM_DEFLECTED);
        jsr_pop();
    }
    jsr_push(0xC600);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        jsr_push(0xC607);
        animation = RichterObjectSetAnimation(slot, 8);
        animation_exit_shim(animation);
        jsr_pop();
    }
    jsr_push(0xC60A);
    hitbox_frame_exit(RichterObjectHitboxForFrame(slot));
    jsr_pop();
    if (RD8(OBJ->y_hi[slot]) == 1) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->y_hi[slot]) != 0xFF && RD8(OBJ->y_lo[slot]) >= 0xF0) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->x_hi[slot]) != 0) {
        high = RD8(OBJ->x_lo[slot]);
        if (high >= 0x10 && high < 0xF0) {
            ClearObject(slot);
            return slot;
        }
    }
    jsr_push(0xC635);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    fall_capped_exit_shim(RichterObjectFallCapped(slot, 0x44));
    return slot;
}

/*
 * @routine 01BD:57C RichterKind2Frame
 * @run 6E:C57C
 * WHAT IT DOES: Kind 2, an item thrown in an arc: in flight, as RichterKind2Fly; at state 0, emptied while
 * the player is hurt; else, once RichterFlagsAgainstFour lets it, his facing, his place offset ($14, $E8),
 * the throw's speeds (X entry 0 by facing, Y entry 1), hit timer 8, hitbox on, animation 7 started.
 * HOW: RichterFlagsAgainstFour; RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft, SetVelocityYFromTable; runs on into RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last call leaves it; no caller reads more.
 */
uint8_t RichterKind2Frame(void)
{
    uint8_t slot = object_ldx_shim();
    bool at_four;

    if (RD8(OBJ->state[slot]) != 0) {
        return RichterKind2Fly(slot);
    }
    slot = object_ldx_shim();
    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xC595);
    at_four = flags_against_four_shim(&slot);
    jsr_pop();
    if (!at_four) {
        return slot;
    }
    jsr_push(0xC59B);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0x14);
    WR8(ZP->temp06, 0xE8);
    jsr_push(0xC5A6);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    jsr_push(0xC5AB);
    velocity_x_shim(slot, 0);
    jsr_pop();
    jsr_push(0xC5AE);
    negate_if_left_shim(slot);
    jsr_pop();
    jsr_push(0xC5B3);
    velocity_y_shim(slot, 1);
    jsr_pop();
    WR8(OBJ->work_n[slot], 8);
    INC8(OBJ->hitbox_on[slot]);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, 7));
    return slot;
}

/*
 * @routine 01BD:815 RichterKind3Trail
 * @run 6E:C815
 * WHAT IT DOES: Every eighth frame by OBJ_WORK_F, a kind 9 object at this one's place in the first free of
 * the next two slots.
 * HOW: ClearObjectInYAndCopyPlace.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the slot it looked at last, which a later sound call pushes; no
 * caller reads more.
 */
void RichterKind3Trail(uint8_t slot)
{
    uint8_t other;

    INC8(OBJ->work_f[slot]);
    if (RD8(OBJ->work_f[slot]) != 8) {
        return;
    }
    WR8(OBJ->work_f[slot], 0);
    other = (uint8_t)(slot + 1);
    y_shim(other);
    if (RD8(OBJ->kind[other]) != 0) {
        other++;
        y_shim(other);
        if (RD8(OBJ->kind[other]) != 0) {
            return;
        }
    }
    jsr_push(0xC835);
    abi_ended(clear_in_y_exit_shim(ClearObjectInYAndCopyPlace(slot, other)));
    jsr_pop();
    WR8(OBJ->kind[other], 9);
}

/*
 * @routine 01BD:794 RichterKind3Count
 * @run 6E:C794
 * WHAT IT DOES: Counts kind 3's OBJ_WORK_E up (emptied at $FF), its animation the byte at $C7FF by the count's
 * high nibble; sound 7 every sixteenth count, or with animation $0B sound 8 every fourth.
 * HOW: Tail jumps to SoundCommand; ClearObject at $FF.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the count's table index, or as its sound leaves it; no caller
 * reads more.
 */
void RichterKind3Count(uint8_t slot)
{
    uint8_t count = RD8(OBJ->work_e[slot]);
    uint8_t index, animation;

    if (count == 0xFF) {
        ClearObject(slot);
        return;
    }
    INC8(OBJ->work_e[slot]);
    index = (uint8_t)(count >> 4);
    y_shim(index);
    animation = rd8((uint16_t)(RichterKind3Animations + index));
    WR8(OBJ->animation[slot], animation);
    x_shim(slot);
    if (animation == 0x0B) {
        if ((RD8(OBJ->work_e[slot]) & 0x03) == 0) {
            sound_exit(8);
        }
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x0F) == 0) {
        sound_exit(7);
    }
}

/*
 * @routine 01BD:6EA RichterKind3Move
 * @run 6E:C6EA
 * WHAT IT DOES: Kind 3 on its way: the trail, the animation, the hitbox, moved with the scroll; its X speed
 * eased by the word at $C80F by facing until it is the byte at $C813, and the next state when the speed's
 * sign turns.
 * HOW: RichterKind3Trail, RichterObjectAnimationTick, RichterObjectHitboxOn, RichterObjectScrollAndMove.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y its last table index, or as its calls leave it; no caller reads
 * more.
 */
void RichterKind3Move(uint8_t slot)
{
    AnimationStep animation;
    uint8_t facing, index, value, before, high;
    unsigned sum;

    jsr_push(0xC6ED);
    RichterKind3Trail(slot);
    jsr_pop();
    jsr_push(0xC6F0);
    animation = RichterObjectAnimationTick(slot);
    animation_exit_shim(animation);
    jsr_pop();
    jsr_push(0xC6F3);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    jsr_push(0xC6F6);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    y_shim(facing);
    if (RD8(OBJ->vx_hi[slot]) == rd8((uint16_t)(RichterKind3TopSpeeds + facing))) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind3Eases + index));
    sum = (unsigned)value + RD8(OBJ->vx_lo[slot]);
    WR8(OBJ->vx_lo[slot], (uint8_t)sum);
    before = RD8(OBJ->vx_hi[slot]);
    WR8(ZP->temp00, before);
    value = rd8((uint16_t)(RichterKind3Eases + 1 + index));
    high = (uint8_t)(value + RD8(OBJ->vx_hi[slot]) + (sum >> 8));
    WR8(OBJ->vx_hi[slot], high);
    if (((high ^ RD8(ZP->temp00)) & 0x80) != 0) {
        INC8(OBJ->state[slot]);
    }
}

/*
 * @routine 01BD:6C0 RichterKind3Out
 * @run 6E:C6C0
 * WHAT IT DOES: Kind 3's first leg: deflected (OBJ_WORK_P 2), its count to $30, timer $40, X speed the byte at
 * $C7C7 by facing (both bytes), sound $11; then the count, and as RichterKind3Move.
 * HOW: SoundCommand; RichterKind3Count; runs on into RichterKind3Move.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind3Out(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t facing, speed;

    if (RD8(OBJ->work_p[slot]) == HITBOX_STRUCK) {
        WR8(OBJ->work_e[slot], 0x30);
        WR8(OBJ->anim_timer[slot], 0x40);
        facing = RD8(OBJ->facing_left[slot]);
        y_shim(facing);
        speed = rd8((uint16_t)(RichterKind3DeflectSpeeds + facing));
        WR8(OBJ->vx_lo[slot], speed);
        WR8(OBJ->vx_hi[slot], speed);
        WR8(OBJ->work_p[slot], 0);
        jsr_push(0xC6E7);
        sound_exit(SOUND_ITEM_DEFLECTED);
        jsr_pop();
    }
    jsr_push(0xC6EA);
    RichterKind3Count(slot);
    jsr_pop();
    RichterKind3Move(slot);
    return slot;
}

/*
 * @routine 01BD:729 RichterKind3Back
 * @run 6E:C729
 * WHAT IT DOES: Kind 3 coming back: deflected when its timer is out, the bounce (X speed by the facing turned,
 * Y entry 2), timer $60, animation $0A, hitbox off, sound $11, the next state; otherwise the count, and
 * emptied when it meets the player or reaches the screen's edge it was thrown from; else as
 * RichterKind3Move.
 * HOW: The words at $C98D; SetVelocityYFromTable; SoundCommand; RichterObjectNextState; RichterKind3Count;
 * ObjectTouchesPlayerBox; the X high bytes at $C7FD; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind3Back(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value, facing;
    bool deflect, touching;
    ObjArm touch;

    deflect = RD8(OBJ->anim_timer[slot]) == 0 || DEC8(OBJ->anim_timer[slot]) == 0;
    if (deflect && RD8(OBJ->work_p[slot]) == HITBOX_STRUCK) {
        index = (uint8_t)(((RD8(OBJ->facing_left[slot]) + 1) & 0x01) << 1);
        y_shim(index);
        value = rd8((uint16_t)(RichterBounceSpeedsX + index));
        WR8(OBJ->vx_lo[slot], value);
        value = rd8((uint16_t)(RichterBounceSpeedsX + 1 + index));
        WR8(OBJ->vx_hi[slot], value);
        jsr_push(0xC755);
        velocity_y_shim(slot, 2);
        jsr_pop();
        WR8(OBJ->anim_timer[slot], 0x60);
        WR8(OBJ->animation[slot], 0x0A);
        WR8(OBJ->hitbox_on[slot], 0);
        jsr_push(0xC767);
        sound_exit(SOUND_ITEM_DEFLECTED);
        jsr_pop();
        (void)RichterObjectNextState(slot);
        return slot;
    }
    WR8(OBJ->work_p[slot], 0);
    jsr_push(0xC770);
    RichterKind3Count(slot);
    jsr_pop();
    jsr_push(0xC773);
    touch = ObjectTouchesPlayerBox(slot);
    touching = object_touches_player_box_exit_shim(touch).a == 0;
    jsr_pop();
    if (touching) {
        ClearObject(slot);
        return slot;
    }
    facing = RD8(OBJ->facing_left[slot]);
    y_shim(facing);
    if (RD8(OBJ->x_hi[slot]) == rd8((uint16_t)(RichterKind3EdgeScreens + facing))) {
        ClearObject(slot);
        return slot;
    }
    RichterKind3Move(slot);
    return slot;
}

/*
 * @routine 01BD:786 RichterKind3Drop
 * @run 6E:C786
 * WHAT IT DOES: Kind 3 after a deflection: falls as RichterObjectFall38, emptied when its timer runs out.
 * HOW: RichterObjectFall38; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind3Drop(void)
{
    uint8_t slot;

    jsr_push(0xC789);
    slot = RichterObjectFall38();
    jsr_pop();
    if (RD8(OBJ->anim_timer[slot]) == 0 || DEC8(OBJ->anim_timer[slot]) == 0) {
        ClearObject(slot);
    }
    return slot;
}

/*
 * @routine 01BD:68F RichterKind3Rise
 * @run 6E:C68F
 * WHAT IT DOES: Kind 3's second state: its count up; emptied while the player is hurt; animated, moved with
 * the scroll, held $11 above his Y; the next state when the count reaches 2.
 * HOW: RichterObjectAnimationTick, RichterObjectScrollAndMove, RichterObjectNextState; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind3Rise(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;
    unsigned low;

    INC8(OBJ->work_e[slot]);
    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xC6A1);
    animation = RichterObjectAnimationTick(slot);
    animation_exit_shim(animation);
    jsr_pop();
    jsr_push(0xC6A4);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    low = (unsigned)RD8(OBJ->y_lo[0]) + 0xEF;
    WR8(OBJ->y_lo[slot], (uint8_t)low);
    WR8(OBJ->y_hi[slot], (uint8_t)(RD8(OBJ->y_hi[0]) + 0xFF + (low >> 8)));
    if (RD8(OBJ->work_e[slot]) == 2) {
        (void)RichterObjectNextState(slot);
    }
    return slot;
}

/*
 * @routine 01BD:65D RichterKind3Start
 * @run 6E:C65D
 * WHAT IT DOES: Kind 3's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, his
 * facing, his place offset ($0A, $EF), X speed entry 1 by facing, hit timer 9, animation 9 started.
 * HOW: RichterFlagsAgainstFour, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft; a jump to RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind3Start(void)
{
    uint8_t slot = object_ldx_shim();
    bool at_four;

    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xC66C);
    at_four = flags_against_four_shim(&slot);
    jsr_pop();
    if (!at_four) {
        return slot;
    }
    jsr_push(0xC672);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0x0A);
    WR8(ZP->temp06, 0xEF);
    jsr_push(0xC67D);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    jsr_push(0xC682);
    velocity_x_shim(slot, 1);
    jsr_pop();
    jsr_push(0xC685);
    negate_if_left_shim(slot);
    jsr_pop();
    WR8(OBJ->work_n[slot], 9);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, 9));
    return slot;
}

/*
 * @routine 01BD:64D RichterKind3Frame
 * @run 6E:C64D
 * WHAT IT DOES: Kind 3: runs its state's handler.
 * HOW: RichterStateDoubled; the five words at $C653.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind3Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xC650);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind3States, index);
    switch (handler) {
    case 0xC65D: return RichterKind3Start();
    case 0xC68F: return RichterKind3Rise();
    case 0xC6C0: return RichterKind3Out();
    case 0xC729: return RichterKind3Back();
    case 0xC786: return RichterKind3Drop();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01BE:03B RichterKind9Frame
 * @run 6E:C83B
 * WHAT IT DOES: Kind 9, kind 3's trail: state 0 takes the player's facing, Y speed entry 3, animation $0C
 * started; then moved with the scroll until its animation ends, and emptied.
 * HOW: RichterObjectFromPlayer, SetVelocityYFromTable, RichterObjectStartAnimation;
 * RichterObjectScrollAndMove, RichterObjectAnimationWait; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind9Frame(void)
{
    uint8_t slot = object_ldx_shim();

    if (RD8(OBJ->state[slot]) == 0) {
        jsr_push(0xC845);
        (void)RichterObjectFromPlayer(slot);
        jsr_pop();
        jsr_push(0xC84A);
        velocity_y_shim(slot, 3);
        jsr_pop();
        start_animation_exit_shim(RichterObjectStartAnimation(slot, 0x0C));
        return slot;
    }
    jsr_push(0xC852);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    if (object_wait(slot, 0xC855)) {
        return slot;
    }
    ClearObject(slot);
    return slot;
}

enum { KIND_THREE_WAY = 5, KIND5_FIRST_SLOTS_A = 5, KIND5_FIRST_SLOTS_B = 8, KIND5_FIRST_SLOTS_C = 0x0B,
       SOUND_KIND5 = 0x07, FRAME_KIND5 = 0x49, FRAME_KIND5_STOPPED = 0x3D, KIND5_STOP_FRAMES = 6,
       KIND5_STUCK_FRAMES = 4, KIND5_BOUNCE_STATE = 3, FALL_PULL_38 = 0x38 };

enum { CIRCLE_TIMER = 0x46 };

static void kind5_aim(uint8_t slot);

/* What RichterKind6CircleStart leaves: its last LDA. */
static void circle_start_exit_shim(void)
{
    cpu.a = CIRCLE_TIMER;
    abi_nz(CIRCLE_TIMER);
}

/* The slot after RichterClaimKind3Slot, which works on the register file. */
static uint8_t claimed_slot_shim(void)
{
    return cpu.x;
}

void RichterKind6CircleStep(uint8_t slot);
void RichterKind6CircleStart(uint8_t slot);
void RichterClaimKind3Slot(void);

/*
 * @routine 01BE:0B6 RichterKind5Throw
 * @run 6E:C8B6
 * WHAT IT DOES: Throws a kind 5: sound 7, the player's facing, his place offset ($0A, $F5), X speed entry 2
 * by facing, hit timer 6, animation 6 started, frame $49.
 * HOW: SoundCommand, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft, RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y as its calls leave it (its sound pushes X and Y); no caller reads
 * more.
 */
void RichterKind5Throw(uint8_t slot)
{
    x_shim(slot);
    jsr_push(0xC8BB);
    sound_exit(SOUND_KIND5);
    jsr_pop();
    jsr_push(0xC8BE);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0x0A);
    WR8(ZP->temp06, 0xF5);
    jsr_push(0xC8C9);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    jsr_push(0xC8CE);
    velocity_x_shim(slot, 2);
    jsr_pop();
    jsr_push(0xC8D1);
    negate_if_left_shim(slot);
    jsr_pop();
    WR8(OBJ->work_n[slot], 6);
    jsr_push(0xC8D9);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, 6));
    jsr_pop();
    WR8(OBJ->frame[slot], FRAME_KIND5);
}

/* $C8A6 on: kind 5's Y speed by its place among the three (the words at $C866), then the throw. */
static void kind5_aim(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(slot - KIND5_FIRST_SLOTS_A) << 1);
    uint8_t value;

    y_shim(index);
    value = rd8((uint16_t)(RichterKind5SpeedsY + index));
    WR8(OBJ->vy_lo[slot], value);
    value = rd8((uint16_t)(RichterKind5SpeedsY + 1 + index));
    WR8(OBJ->vy_hi[slot], value);
    RichterKind5Throw(slot);
}

/*
 * @routine 01BE:078 RichterKind5Spread
 * @run 6E:C878
 * WHAT IT DOES: The first of a kind 5 throw (slot 5, 8 or $0B) makes the next two slots kind 5 too, then aims
 * and throws as RichterKind5Start.
 * HOW: OBJ_KIND; RichterKind5Start's aim from $C8A6.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y as the throw leaves it; no caller reads more.
 */
void RichterKind5Spread(uint8_t slot)
{
    WR8(OBJ->kind[(uint8_t)(slot + 1)], KIND_THREE_WAY);
    WR8(OBJ->kind[(uint8_t)(slot + 2)], KIND_THREE_WAY);
    kind5_aim(slot);
}

/*
 * @routine 01BE:086 RichterKind5Start
 * @run 6E:C886
 * WHAT IT DOES: Kind 5's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, the
 * first of three (slots 5, 8, $0B) spreads to the next two; each is aimed by its place and thrown.
 * HOW: RichterFlagsAgainstFour; RichterKind5Spread; the words at $C866; runs on into RichterKind5Throw.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind5Start(void)
{
    uint8_t slot = object_ldx_shim();
    bool at_four;

    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xC895);
    at_four = flags_against_four_shim(&slot);
    jsr_pop();
    if (!at_four) {
        return slot;
    }
    if (slot == KIND5_FIRST_SLOTS_A || slot == KIND5_FIRST_SLOTS_B || slot == KIND5_FIRST_SLOTS_C) {
        RichterKind5Spread(slot);
    } else {
        kind5_aim(slot);
    }
    return slot;
}

/*
 * @routine 01BE:0DF RichterKind5Fly
 * @run 6E:C8DF
 * WHAT IT DOES: Kind 5 (and kind 12) in flight: emptied off range; while the object that tested it is not
 * striking (OBJ_HITBOX_ON 2) or nothing hit it, moved with the scroll, hitbox on, OBJ_WORK_P cleared. Hit
 * (OBJ_WORK_P 1): stopped, frame $3D for 6 frames, the next state, hitbox off, or for 4 frames with it on
 * when the hitter's is. Deflected (2): hitbox off, the bounce's X speed by facing, animation $0D, Y entry 2,
 * sound $11, state 3.
 * HOW: ClearObjectIfOffRange; OBJ_HIT_BY_SLOT; RichterObjectScrollAndMove, RichterObjectHitboxOn,
 * RichterObjectStopX; the words at $C98D; RichterObjectSetAnimation, SetVelocityYFromTable, SoundCommand.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
 * caller reads more.
 */
uint8_t RichterKind5Fly(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t hitter, how, index, value;
    AnimationStep animation;

    jsr_push(0xC8E4);
    (void)ClearObjectIfOffRange(slot);
    jsr_pop();
    hitter = RD8(OBJ->hit_by_slot[slot]);
    y_shim(hitter);
    if (RD8(OBJ->hitbox_on[hitter]) == HITBOX_STRUCK) {
        how = RD8(OBJ->work_p[slot]);
        if (how == 1) {
            jsr_push(0xC906);
            RichterObjectStopX(slot);
            jsr_pop();
            WR8(OBJ->frame[slot], FRAME_KIND5_STOPPED);
            WR8(OBJ->hurt_timer[slot], KIND5_STOP_FRAMES);
            INC8(OBJ->state[slot]);
            WR8(OBJ->hitbox_on[slot], 0);
            hitter = RD8(OBJ->hit_by_slot[slot]);
            y_shim(hitter);
            if (RD8(OBJ->hitbox_on[hitter]) != 0) {
                WR8(OBJ->hitbox_on[slot], 1);
                WR8(OBJ->hurt_timer[slot], KIND5_STUCK_FRAMES);
            }
            return slot;
        }
        if (how == 2) {
            WR8(OBJ->hitbox_on[slot], 0);
            index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
            y_shim(index);
            value = rd8((uint16_t)(RichterBounceSpeedsX + index));
            WR8(OBJ->vx_lo[slot], value);
            value = rd8((uint16_t)(RichterBounceSpeedsX + 1 + index));
            WR8(OBJ->vx_hi[slot], value);
            jsr_push(0xC942);
            animation = RichterObjectSetAnimation(slot, 0x0D);
            animation_exit_shim(animation);
            jsr_pop();
            jsr_push(0xC947);
            velocity_y_shim(slot, 2);
            jsr_pop();
            jsr_push(0xC94C);
            sound_exit(SOUND_ITEM_DEFLECTED);
            jsr_pop();
            WR8(OBJ->state[slot], KIND5_BOUNCE_STATE);
            return slot;
        }
    }
    jsr_push(0xC8FC);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    jsr_push(0xC8FF);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    WR8(OBJ->work_p[slot], 0);
    return slot;
}

/*
 * @routine 01BE:152 RichterKind5Stuck
 * @run 6E:C952
 * WHAT IT DOES: Kind 5 after a hit: moved with the scroll, emptied when its timer runs out.
 * HOW: RichterObjectScrollAndMove; ClearObjectIfOffRange's jump to ClearObject ($C98A).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
 */
uint8_t RichterKind5Stuck(void)
{
    uint8_t slot = object_ldx_shim();

    jsr_push(0xC957);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    if (DEC8(OBJ->hurt_timer[slot]) == 0) {
        ClearObject(slot);
    }
    return slot;
}

/*
 * @routine 01BE:160 RichterObjectFall38
 * @run 6E:C960
 * WHAT IT DOES: An object falls: emptied off range, moved with the scroll, $38 more Y speed, animated.
 * HOW: ClearObjectIfOffRange, RichterObjectScrollAndMove, RichterObjectSetFall, a tail jump to
 * RichterObjectAnimationTick.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; A, N, Z, C and Y as RichterObjectAnimationTick leaves
 * them.
 */
uint8_t RichterObjectFall38(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;
    unsigned low;

    jsr_push(0xC965);
    (void)ClearObjectIfOffRange(slot);
    jsr_pop();
    jsr_push(0xC968);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    low = (unsigned)RD8(OBJ->vy_lo[slot]) + FALL_PULL_38;
    jsr_push(0xC971);
    abi_exit_sum(RichterObjectSetFall(slot, (uint8_t)low, low > 0xFF));
    jsr_pop();
    animation = RichterObjectAnimationTick(slot);
    animation_exit_shim(animation);
    return slot;
}

/*
 * @routine 01BE:058 RichterKind5Frame
 * @run 6E:C858
 * WHAT IT DOES: Kind 5: runs its state's handler.
 * HOW: RichterStateDoubled; the four words at $C85E.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind5Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xC85B);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind5States, index);
    switch (handler) {
    case 0xC886: return RichterKind5Start();
    case 0xC8DF: return RichterKind5Fly();
    case 0xC952: return RichterKind5Stuck();
    case 0xC960: return RichterObjectFall38();
    default: run_routine(handler); return cpu.x;
    }
}

enum { KIND_STOPWATCH_FIRST = 4, SOUND_KIND6 = 0x5F, KIND6 = 6, KIND6_PLACE_FIRST = 4, ANIM_KIND6 = 0x16,
       KIND6_SPIN_END = 0x73, ANIM_KIND6_SPUN = 0x0E, ANIM_KIND6_END = 0x0F, KIND6_LAST_SLOT = 0x0F,
       KIND6_WAIT_STATE = 5, KIND6_END_STATE = 6, ANIM_KIND6_FADE = 0x10, FADE_OUT = 2 };

/*
 * @routine 01BE:1A5 RichterKind6Start
 * @run 6E:C9A5
 * WHAT IT DOES: Kind 6's state 0: the first (slot 4) sounds $5F, sets TimeSlowMode, zFadeCount and
 * zFadeActive, and makes slots 4 to 15 kind 6; each takes its place from the four bytes at $CA87 by four
 * times its slot less 4 (the first from its own), animation $16, sprite set 1, its circling start, the next
 * state.
 * HOW: SoundCommand; RichterObjectSetAnimation; RichterKind6CircleStart; a jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it (the sound pushes X and Y);
 * no caller reads more.
 */
uint8_t RichterKind6Start(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t place = (uint8_t)((uint8_t)(slot - KIND_STOPWATCH_FIRST) << 2);
    uint8_t other, value;
    AnimationStep animation;

    if (place == 4) {
        jsr_push(0xC9B6);
        sound_exit(SOUND_KIND6);
        jsr_pop();
        WR8(PVARS->time_slow_mode, 1);
        WR8(ZP->fade_count, 1);
        WR8(ZP->fade_active, 1);
        other = KIND6_PLACE_FIRST;
        do {
            WR8(OBJ->kind[other], KIND6);
            other++;
        } while (other != SLOT_END);
        place = 4;
    }
    y_shim(place);
    value = rd8((uint16_t)(RichterKind6Places + place));
    WR8(OBJ->x_lo[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 1 + place));
    WR8(OBJ->x_hi[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 2 + place));
    WR8(OBJ->y_lo[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 3 + place));
    WR8(OBJ->y_hi[slot], value);
    jsr_push(0xC9EB);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND6);
    animation_exit_shim(animation);
    jsr_pop();
    WR8(OBJ->sprite_set[slot], 1);
    jsr_push(0xC9F3);
    RichterKind6CircleStart(slot);
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BE:1F6 RichterKind6Circle
 * @run 6E:C9F6
 * WHAT IT DOES: Kind 6 circling: a step of the circle, the animation; when the step count reaches $73,
 * animation $0E and the next state.
 * HOW: RichterKind6CircleStep, RichterObjectAnimationTick; RichterKind6Count's RTS ($CA36) before then.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind6Circle(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;

    jsr_push(0xC9FB);
    RichterKind6CircleStep(slot);
    jsr_pop();
    jsr_push(0xC9FE);
    animation = RichterObjectAnimationTick(slot);
    animation_exit_shim(animation);
    jsr_pop();
    if (RD8(OBJ->anim_timer[slot]) == KIND6_SPIN_END) {
        WR8(OBJ->animation[slot], ANIM_KIND6_SPUN);
        (void)RichterObjectNextState(slot);
    }
    return slot;
}

/*
 * @routine 01BE:20D RichterKind6Hold
 * @run 6E:CA0D
 * WHAT IT DOES: Kind 6, once its animation ends: the two timers by its slot (the words at $CAB7), the next
 * state.
 * HOW: RichterObjectAnimationWait; a jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y the timers' index once they are loaded; no caller
 * reads more. While the animation runs, RichterObjectAnimationWait drops this routine's return address.
 */
uint8_t RichterKind6Hold(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value;

    if (object_wait(slot, 0xCA12)) {
        return slot;
    }
    index = (uint8_t)((uint8_t)(slot - KIND_STOPWATCH_FIRST) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind6Timers + index));
    WR8(OBJ->hurt_timer[slot], value);
    value = rd8((uint16_t)(RichterKind6Timers + 1 + index));
    WR8(OBJ->anim_timer[slot], value);
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BE:227 RichterKind6Count
 * @run 6E:CA27
 * WHAT IT DOES: Kind 6 waiting out its two timers, the second counted down each time the first runs out;
 * then animation $0F and the next state.
 * HOW: OBJ_HURT_TIMER and OBJ_ANIM_TIMER; RichterObjectSetAnimation, RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind6Count(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;

    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0) {
        DEC8(OBJ->anim_timer[slot]);
        return slot;
    }
    jsr_push(0xCA3C);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND6_END);
    animation_exit_shim(animation);
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BE:23F RichterKind6Wait
 * @run 6E:CA3F
 * WHAT IT DOES: Kind 6: the next state once its animation ends.
 * HOW: RichterObjectAnimationWait, a jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
 * RichterObjectAnimationWait drops this routine's return address.
 */
uint8_t RichterKind6Wait(void)
{
    uint8_t slot = object_ldx_shim();

    if (object_wait(slot, 0xCA44)) {
        return slot;
    }
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BE:247 RichterKind6Gather
 * @run 6E:CA47
 * WHAT IT DOES: Kind 6's state 5: the last (slot $0F), once slots 4 to 15 have all reached state 5, puts them
 * all in state 6 with animation $10 and sprite set 3.
 * HOW: OBJ_STATE of each; RichterObjectSetAnimation with X pushed.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y the slot looked at last, or as the last animation's
 * start leaves it; no caller reads more.
 */
uint8_t RichterKind6Gather(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t other;
    AnimationStep animation;

    if (slot != KIND6_LAST_SLOT) {
        return slot;
    }
    for (other = 4; other != SLOT_END; other++) {
        if (RD8(OBJ->state[other]) != KIND6_WAIT_STATE) {
            y_shim(other);
            return slot;
        }
    }
    y_shim(other);
    push8(slot);
    other = KIND6_PLACE_FIRST;
    do {
        WR8(OBJ->state[other], KIND6_END_STATE);
        jsr_push(0xCA69);
        animation = RichterObjectSetAnimation(other, ANIM_KIND6_FADE);
        animation_exit_shim(animation);
        jsr_pop();
        WR8(OBJ->sprite_set[other], SPRITE_SET_COMPANION);
        other++;
    } while (other != SLOT_END);
    slot = pull8();
    x_shim(slot);
    return slot;
}

/*
 * @routine 01BE:275 RichterKind6Fade
 * @run 6E:CA75
 * WHAT IT DOES: Kind 6's last state: rises a pixel a frame until its animation ends; then zFadeCount 2,
 * TimeSlowMode off, emptied.
 * HOW: RichterObjectAnimationWait; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
 * RichterObjectAnimationWait drops this routine's return address.
 */
uint8_t RichterKind6Fade(void)
{
    uint8_t slot = object_ldx_shim();

    DEC8(OBJ->y_lo[slot]);
    if (object_wait(slot, 0xCA7D)) {
        return slot;
    }
    WR8(ZP->fade_count, FADE_OUT);
    WR8(PVARS->time_slow_mode, 0);
    ClearObject(slot);
    return slot;
}

/*
 * @routine 01BE:191 RichterKind6Frame
 * @run 6E:C991
 * WHAT IT DOES: Kind 6: runs its state's handler.
 * HOW: RichterStateDoubled; the seven words at $C997.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind6Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xC994);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind6States, index);
    switch (handler) {
    case 0xC9A5: return RichterKind6Start();
    case 0xC9F6: return RichterKind6Circle();
    case 0xCA0D: return RichterKind6Hold();
    case 0xCA27: return RichterKind6Count();
    case 0xCA3F: return RichterKind6Wait();
    case 0xCA47: return RichterKind6Gather();
    case 0xCA75: return RichterKind6Fade();
    default: run_routine(handler); return cpu.x;
    }
}

enum { KIND7_HIT_FRAMES = 0x0D, KIND7_STEP = 5, PLAYER_STEP_ATTACK = 1, KIND_COMPANION3 = 3 };

/*
 * @routine 01BE:2CF RichterKind7End
 * @run 6E:CACF
 * WHAT IT DOES: Kind 7 ends: if a stage object caught it (PlayerKind7Caught), that is cleared with the item in
 * hand; else, unless it struck (OBJ_WORK_D), a kind 3 companion is made sure of; if it struck, the flag is
 * cleared and a kind 3 companion in slot 1 or 2 is emptied. Then it is emptied.
 * HOW: RichterClaimKind3Slot; ClearObjectInY (through its kernel vector); ClearObject.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the companion slot looked at; no caller reads more.
 */
uint8_t RichterKind7End(uint8_t slot)
{
    uint8_t companion;

    if (RD8(PVARS2->kind7_caught) != 0) {
        WR8(PVARS2->kind7_caught, 0);
        WR8(ZP->field93, 0);
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        x_shim(slot);
        jsr_push(0xCADC);
        RichterClaimKind3Slot();
        slot = claimed_slot_shim();
        jsr_pop();
        ClearObject(slot);
        return slot;
    }
    WR8(PVARS2->kind7_caught, 0);
    companion = 1;
    if (RD8(OBJ->kind[companion]) != KIND_COMPANION3) {
        companion = 2;
    }
    y_shim(companion);
    if (companion == 1 || RD8(OBJ->kind[companion]) == KIND_COMPANION3) {
        jsr_push(0xCAF7);
        ClearObjectInY(companion);
        jsr_pop();
    }
    ClearObject(slot);
    return slot;
}

/*
 * @routine 01BE:301 RichterKind7Frame
 * @run 6E:CB01
 * WHAT IT DOES: Kind 7, held by the player while he attacks: emptied while he is hurt; ended when his step
 * is not 1; at state 0, once his animation reaches step 5, the frame for his state (the bytes at $CB5F),
 * sprite set 1, his facing, hitbox on, hit timer $0D, his place, the next state; then the frame and his place
 * each frame, and OBJ_WORK_D set the first time an enemy (slot $10 up) with OBJ_HITBOX_ON 2 or more tested it.
 * HOW: RichterKind7End; RichterObjectFromPlayer, RichterObjectHitboxOn, RichterObjectAtPlayerPlace,
 * RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
 * caller reads more.
 */
uint8_t RichterKind7Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t state, frame, hitter;

    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->substate[0]) != PLAYER_STEP_ATTACK) {
        return RichterKind7End(slot);
    }
    if (RD8(OBJ->state[slot]) == 0) {
        if (RD8(OBJ->animation_at[0]) != KIND7_STEP) {
            return slot;
        }
        state = RD8(OBJ->state[0]);
        y_shim(state);
        frame = rd8((uint16_t)(RichterKind7Frames + state));
        WR8(OBJ->frame[slot], frame);
        WR8(OBJ->sprite_set[slot], 1);
        jsr_push(0xCB2F);
        (void)RichterObjectFromPlayer(slot);
        jsr_pop();
        jsr_push(0xCB32);
        hitbox_on_exit(RichterObjectHitboxOn(slot));
        jsr_pop();
        WR8(OBJ->work_n[slot], KIND7_HIT_FRAMES);
        jsr_push(0xCB3A);
        (void)RichterObjectAtPlayerPlace(slot);
        jsr_pop();
        (void)RichterObjectNextState(slot);
        return slot;
    }
    state = RD8(OBJ->state[0]);
    y_shim(state);
    frame = rd8((uint16_t)(RichterKind7Frames + state));
    WR8(OBJ->frame[slot], frame);
    if (RD8(OBJ->work_d[slot]) == 0) {
        hitter = RD8(OBJ->hit_by_slot[slot]);
        y_shim(hitter);
        if (hitter >= ENEMY_SLOTS && RD8(OBJ->hitbox_on[hitter]) >= HITBOX_STRUCK) {
            INC8(OBJ->work_d[slot]);
        }
    }
    (void)RichterObjectAtPlayerPlace(slot);
    return slot;
}

/*
 * @routine 01C0:045 RichterClaimKind3Slot
 * @run 6E:D845
 * WHAT IT DOES: MariaClaimKind3Slot in Richter's overlay, the same bytes at his address: a companion of kind
 * 3 in slot 1 when it is empty; nothing when slot 1 holds kind 3; else slot 2 when it is empty.
 * HOW: MariaClaimKind3Slot's body with his JSR's return.
 * WAITS: no.
 * Entry, exit: as MariaClaimKind3Slot.
 */
void RichterClaimKind3Slot(void)
{
    regs_exit(claim_kind3_slot(cpu.x, 0xD85C));
}

enum { KIND4_FLOOR_MARK = 0x20, KIND4_LANDED_BITS = 0x31, KIND4_WALL_BITS = 0x22, KIND4_STEP_BIT = 0x10,
       SOUND_KIND4_LAND = 0x05, FRAME_KIND4_LAND = 0x56, KIND4_LAND_FRAMES = 3, KIND4_BURN_STATE = 4,
       ANIM_KIND4_RUN = 0x12, ANIM_KIND4_SPLASH = 0x13, KIND4_FLAME_STEP = 0x0B, KIND_FLAME = 0x0A,
       KIND4_FLAMES = 2, KIND4_CLIMB_PULL = 0x28 };

/* The probe's way out off the map: the add's N, Z and V, C set, A cleared. */
static void probe_off_shim(Sum low)
{
    abi_exit_sum(low);
    cpu.a = 0;
}

static void kind4_land(uint8_t slot);
uint8_t RichterObjectProbe(uint8_t slot);
uint8_t RichterObjectProbeBelow(uint8_t slot, uint8_t below);
void RichterObjectHitAndMove(uint8_t slot);
void RichterKind4Spawn(uint8_t slot);
void RichterKind4LandMarked(uint8_t slot);

/*
 * @routine 01BE:3CC RichterObjectProbe
 * @run 6E:CBCC
 * WHAT IT DOES: Reads the stage's terrain at a point offset from an object (zTemp04-05 across, zTemp06-07
 * down); a point past the bottom of the first screen down reads as nothing.
 * HOW: The point to zTemp00-03 (Y first; a carry out of its low byte is past the bottom); a tail jump to the
 * stage overlay's read at $8006 (StageTileRead).
 * WAITS: no.
 * Entry: the slot (X); zTemp04-07 the point's offset. Exit: the attribute of the tile there (A), 0 off
 * the map; X kept; Y as the tile read leaves it; the callers mask A.
 */
uint8_t RichterObjectProbe(uint8_t slot)
{
    unsigned sum;
    uint8_t value;
    uint8_t attribute;
    Sum low;

    value = RD8(OBJ->y_lo[slot]);
    low = add_bytes(value, RD8(ZP->temp06), false);
    WR8(ZP->temp02, low.value);
    if (low.carry) {
        probe_off_shim(low);
        return 0;
    }
    value = RD8(OBJ->y_hi[slot]);
    WR8(ZP->temp03, (uint8_t)(value + RD8(ZP->temp07)));
    value = RD8(OBJ->x_lo[slot]);
    sum = (unsigned)value + RD8(ZP->temp04);
    WR8(ZP->temp00, (uint8_t)sum);
    value = RD8(OBJ->x_hi[slot]);
    WR8(ZP->temp01, (uint8_t)(value + RD8(ZP->temp05) + (sum >> 8)));
    attribute = tile_attribute_shim(StageTileRead());
    return attribute;
}

/*
 * @routine 01BE:3BE RichterObjectProbeBelow
 * @run 6E:CBBE
 * WHAT IT DOES: RichterObjectProbe straight below an object by A; its answer's bits 0, 4 and 5.
 * HOW: zTemp06 A, zTemp04, 05 and 07 zero; AND #$31.
 * WAITS: no.
 * Entry: the slot and the pixels below it (X, A). Exit: the tile's attribute masked with $31 (A, N and Z
 * from it); X kept.
 */
uint8_t RichterObjectProbeBelow(uint8_t slot, uint8_t below)
{
    uint8_t attribute;

    WR8(ZP->temp06, below);
    WR8(ZP->temp07, 0);
    WR8(ZP->temp04, 0);
    WR8(ZP->temp05, 0);
    jsr_push(0xCBC9);
    attribute = RichterObjectProbe(slot);
    jsr_pop();
    return (uint8_t)(attribute & KIND4_LANDED_BITS);
}

/*
 * @routine 01BE:428 RichterObjectHitAndMove
 * @run 6E:CC28
 * WHAT IT DOES: An object's hitbox on, then moved with the scroll.
 * HOW: RichterObjectHitboxOn, RichterObjectScrollAndMove.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; the rest as the scroll and move leave it.
 */
void RichterObjectHitAndMove(uint8_t slot)
{
    jsr_push(0xCC2B);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    jsr_push(0xCC2E);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
}

/* $CC33 on: kind 4 lands: sound 5, set on the floor by the read's row, stopped, frame $56 for 3 frames. */
static void kind4_land(uint8_t slot)
{
    uint8_t high;

    jsr_push(0xCC39);
    sound_exit(SOUND_KIND4_LAND);
    jsr_pop();
    high = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(high - RD8(ZP->temp02)));
    jsr_push(0xCC45);
    RichterObjectStop(slot);
    jsr_pop();
    WR8(OBJ->y_frac[slot], 0);
    WR8(OBJ->frame[slot], FRAME_KIND4_LAND);
    WR8(OBJ->hurt_timer[slot], KIND4_LAND_FRAMES);
    (void)RichterObjectNextState(slot);
}

/*
 * @routine 01BE:42F RichterKind4LandMarked
 * @run 6E:CC2F
 * WHAT IT DOES: Kind 4 lands on a marked floor: OBJ_WORK_D 1, then the landing.
 * HOW: The landing's stores from $CC33.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y as the sound leaves it; no caller reads more.
 */
void RichterKind4LandMarked(uint8_t slot)
{
    WR8(OBJ->work_d[slot], 1);
    kind4_land(slot);
}

/*
 * @routine 01BE:3F1 RichterKind4Fall
 * @run 6E:CBF1
 * WHAT IT DOES: Kind 4 in the air: emptied below the map; falling on the first screen, a floor 8 below lands
 * it (marked when the read has bit 5); else a floor at its feet or $10 below lands it; rising or above, a
 * marked floor at its feet lands it; otherwise hitbox on and moved.
 * HOW: RichterObjectProbeBelow; RichterKind4LandMarked and the landing; RichterObjectHitAndMove.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind4Fall(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t high, found;
    bool feet_only;

    high = RD8(OBJ->y_hi[slot]);
    if (high == 1) {
        ClearObject(slot);
        return slot;
    }
    feet_only = high == 0xFF || (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;
    if (!feet_only) {
        jsr_push(0xCC0B);
        found = RichterObjectProbeBelow(slot, 8);
        jsr_pop();
        if (found != 0) {
            if ((found & KIND4_FLOOR_MARK) != 0) {
                RichterKind4LandMarked(slot);
                return slot;
            }
            jsr_push(0xCC16);
            found = RichterObjectProbeBelow(slot, 0);
            jsr_pop();
            if (found == 0) {
                kind4_land(slot);
                return slot;
            }
            jsr_push(0xCC1D);
            found = RichterObjectProbeBelow(slot, 0x10);
            jsr_pop();
            if (found != 0) {
                RichterKind4LandMarked(slot);
                return slot;
            }
        }
    }
    jsr_push(0xCC24);
    found = RichterObjectProbeBelow(slot, 0);
    jsr_pop();
    if ((found & KIND4_FLOOR_MARK) != 0) {
        RichterKind4LandMarked(slot);
        return slot;
    }
    RichterObjectHitAndMove(slot);
    return slot;
}

/*
 * @routine 01BE:37E RichterKind4Start
 * @run 6E:CB7E
 * WHAT IT DOES: Kind 4's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, his
 * facing, his place offset ($0C, $EE), the throw's speeds (X entry 3 by facing, Y entry 4), hit timer 7,
 * sprite set 1, frame $55, the next state.
 * HOW: RichterFlagsAgainstFour, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft, SetVelocityYFromTable.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind4Start(void)
{
    uint8_t slot = object_ldx_shim();
    bool at_four;

    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xCB8D);
    at_four = flags_against_four_shim(&slot);
    jsr_pop();
    if (!at_four) {
        return slot;
    }
    jsr_push(0xCB93);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0x0C);
    WR8(ZP->temp06, 0xEE);
    jsr_push(0xCB9E);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    jsr_push(0xCBA3);
    velocity_x_shim(slot, 3);
    jsr_pop();
    jsr_push(0xCBA6);
    negate_if_left_shim(slot);
    jsr_pop();
    jsr_push(0xCBAB);
    velocity_y_shim(slot, 4);
    jsr_pop();
    WR8(OBJ->work_n[slot], 7);
    WR8(OBJ->sprite_set[slot], 1);
    WR8(OBJ->frame[slot], 0x55);
    INC8(OBJ->state[slot]);
    return slot;
}

/*
 * @routine 01BE:455 RichterKind4Landed
 * @run 6E:CC55
 * WHAT IT DOES: Kind 4 on the floor: hitbox and move; when its timer runs out, landed plain: animation $12, X
 * speed entry 6 by facing, its place kept in OBJ_WORK_F to H, state 4; landed marked: animation $13, the
 * next state.
 * HOW: RichterObjectHitAndMove; RichterObjectSetAnimation, SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft, RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind4Landed(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t value;
    AnimationStep animation;

    jsr_push(0xCC5A);
    RichterObjectHitAndMove(slot);
    jsr_pop();
    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        jsr_push(0xCC8F);
        animation = RichterObjectSetAnimation(slot, ANIM_KIND4_SPLASH);
        animation_exit_shim(animation);
        jsr_pop();
        (void)RichterObjectNextState(slot);
        return slot;
    }
    jsr_push(0xCC6A);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND4_RUN);
    animation_exit_shim(animation);
    jsr_pop();
    jsr_push(0xCC6F);
    velocity_x_shim(slot, 6);
    jsr_pop();
    jsr_push(0xCC72);
    negate_if_left_shim(slot);
    jsr_pop();
    value = RD8(OBJ->x_lo[slot]);
    WR8(OBJ->work_f[slot], value);
    value = RD8(OBJ->x_hi[slot]);
    WR8(OBJ->work_g[slot], value);
    value = RD8(OBJ->x_frac[slot]);
    WR8(OBJ->work_h[slot], value);
    WR8(OBJ->state[slot], KIND4_BURN_STATE);
    return slot;
}

/*
 * @routine 01BE:492 RichterKind4Splash
 * @run 6E:CC92
 * WHAT IT DOES: Kind 4 after a marked landing: hitbox and move until the animation ends, then emptied.
 * HOW: RichterObjectHitAndMove, RichterObjectAnimationWait, ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
 * RichterObjectAnimationWait drops this routine's return address.
 */
uint8_t RichterKind4Splash(void)
{
    uint8_t slot = object_ldx_shim();

    jsr_push(0xCC97);
    RichterObjectHitAndMove(slot);
    jsr_pop();
    if (object_wait(slot, 0xCC9A)) {
        return slot;
    }
    ClearObject(slot);
    return slot;
}

/*
 * @routine 01BE:58F RichterKind4Spawn
 * @run 6E:CD8F
 * WHAT IT DOES: At its animation's step $0B, the next slot copies this one as a flame (kind $0A, state 0,
 * animation $12, its count one more), up to two after the first.
 * HOW: The copy of the fields; RichterObjectSetAnimation on the new slot with X pushed.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the next slot, or as the new flame's animation leaves it; no
 * caller reads more.
 */
void RichterKind4Spawn(uint8_t slot)
{
    uint8_t flame = (uint8_t)(slot + 1);
    uint8_t value;
    AnimationStep animation;

    y_shim(flame);
    if (RD8(OBJ->animation_at[slot]) != KIND4_FLAME_STEP) {
        return;
    }
    value = RD8(OBJ->work_e[slot]);
    if (value == KIND4_FLAMES) {
        return;
    }
    WR8(OBJ->work_e[flame], (uint8_t)(value + 1));
    value = RD8(OBJ->sprite_flip[slot]);
    WR8(OBJ->sprite_flip[flame], value);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[flame], value);
    value = RD8(OBJ->work_f[slot]);
    WR8(OBJ->x_lo[flame], value);
    WR8(OBJ->work_f[flame], value);
    value = RD8(OBJ->work_g[slot]);
    WR8(OBJ->x_hi[flame], value);
    WR8(OBJ->work_g[flame], value);
    value = RD8(OBJ->x_frac[slot]);
    WR8(OBJ->x_frac[flame], value);
    WR8(OBJ->work_h[flame], value);
    value = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[flame], value);
    value = RD8(OBJ->y_hi[slot]);
    WR8(OBJ->y_hi[flame], value);
    value = RD8(OBJ->vx_hi[slot]);
    WR8(OBJ->vx_hi[flame], value);
    value = RD8(OBJ->vx_lo[slot]);
    WR8(OBJ->vx_lo[flame], value);
    value = RD8(OBJ->vy_hi[slot]);
    WR8(OBJ->vy_hi[flame], value);
    value = RD8(OBJ->vy_lo[slot]);
    WR8(OBJ->vy_lo[flame], value);
    value = RD8(OBJ->sprite_set[slot]);
    WR8(OBJ->sprite_set[flame], value);
    value = RD8(OBJ->work_n[slot]);
    WR8(OBJ->work_n[flame], value);
    push8(slot);
    x_shim(flame);
    jsr_push(0xCE05);
    animation = RichterObjectSetAnimation(flame, ANIM_KIND4_RUN);
    animation_exit_shim(animation);
    jsr_pop();
    WR8(OBJ->kind[flame], KIND_FLAME);
    WR8(OBJ->state[flame], 0);
    x_shim(pull8());
}

/*
 * @routine 01BE:49D RichterKind4Burn
 * @run 6E:CC9D
 * WHAT IT DOES: Kind 4 (and the flames, kind $0A) burning along the floor: emptied when its animation ends;
 * the flames spread; hitbox and move; its angle nudged; a floor 8 below with bit 4 sets Y speed entry 8,
 * otherwise it is raised; a wall at the side by facing (the words at $CE0F, bits 1 and 5) stops it; no floor
 * 8 below, the next state.
 * HOW: RichterObjectAnimationRunning; RichterKind4Spawn; RichterObjectHitAndMove;
 * NudgeAngleByVelocityAndScroll; RichterObjectProbeBelow, SetVelocityYFromTable, MoveObjectUpBySigned;
 * RichterObjectProbe; tail jumps to RichterObjectStopX and RichterObjectNextState; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind4Burn(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t found, index, value;
    AnimationStep running;

    jsr_push(0xCCA2);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xCCAA);
    RichterKind4Spawn(slot);
    jsr_pop();
    jsr_push(0xCCAD);
    RichterObjectHitAndMove(slot);
    jsr_pop();
    jsr_push(0xCCB0);
    abi_ended(nudge_angle_by_velocity_and_scroll_exit_shim(NudgeAngleByVelocityAndScroll(slot)));
    jsr_pop();
    jsr_push(0xCCB5);
    found = RichterObjectProbeBelow(slot, 8);
    jsr_pop();
    if (found == 0) {
        (void)RichterObjectNextState(slot);
        return slot;
    }
    if ((found & KIND4_STEP_BIT) != 0) {
        jsr_push(0xCCC0);
        velocity_y_shim(slot, 8);
        jsr_pop();
    } else {
        jsr_push(0xCCC5);
        abi_ended(move_object_up_exit_shim(MoveObjectUpBySigned(slot)));
        jsr_pop();
    }
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind4WallReach + index));
    WR8(ZP->temp04, value);
    value = rd8((uint16_t)(RichterKind4WallReach + 1 + index));
    WR8(ZP->temp05, value);
    WR8(ZP->temp06, 0);
    WR8(ZP->temp07, 0);
    jsr_push(0xCCDB);
    found = RichterObjectProbe(slot);
    jsr_pop();
    if ((found & KIND4_WALL_BITS) != 0) {
        RichterObjectStopX(slot);
    }
    return slot;
}

/*
 * @routine 01BE:531 RichterKind4Drop
 * @run 6E:CD31
 * WHAT IT DOES: A burning kind 4 or flame off the floor's edge: emptied when its animation ends; spread,
 * hitbox and move, angle nudged; a floor 8 below raises it, stops it falling and goes back a state; else it
 * falls at $28 a frame to $0700.
 * HOW: RichterObjectAnimationRunning, RichterKind4Spawn, RichterObjectHitAndMove,
 * NudgeAngleByVelocityAndScroll, RichterObjectProbe, MoveObjectUpBySigned, RichterObjectStopY; a jump to
 * RichterObjectFallCapped; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
 */
uint8_t RichterKind4Drop(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t found;
    AnimationStep running;

    jsr_push(0xCD36);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xCD3E);
    RichterKind4Spawn(slot);
    jsr_pop();
    jsr_push(0xCD41);
    RichterObjectHitAndMove(slot);
    jsr_pop();
    jsr_push(0xCD44);
    abi_ended(nudge_angle_by_velocity_and_scroll_exit_shim(NudgeAngleByVelocityAndScroll(slot)));
    jsr_pop();
    WR8(ZP->temp06, 8);
    WR8(ZP->temp07, 0);
    WR8(ZP->temp04, 0);
    WR8(ZP->temp05, 0);
    jsr_push(0xCD51);
    found = RichterObjectProbe(slot);
    jsr_pop();
    if ((found & KIND4_LANDED_BITS) == 0) {
        fall_capped_exit_shim(RichterObjectFallCapped(slot, KIND4_CLIMB_PULL));
        return slot;
    }
    jsr_push(0xCD58);
    abi_ended(move_object_up_exit_shim(MoveObjectUpBySigned(slot)));
    jsr_pop();
    WR8(OBJ->y_frac[slot], 0);
    jsr_push(0xCD5E);
    RichterObjectStopY(slot);
    jsr_pop();
    DEC8(OBJ->state[slot]);
    return slot;
}

/*
 * @routine 01BE:36C RichterKind4Frame
 * @run 6E:CB6C
 * WHAT IT DOES: Kind 4: runs its state's handler.
 * HOW: RichterStateDoubled; the six words at $CB72.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind4Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xCB6F);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind4States, index);
    switch (handler) {
    case 0xCB7E: return RichterKind4Start();
    case 0xCBF1: return RichterKind4Fall();
    case 0xCC55: return RichterKind4Landed();
    case 0xCC92: return RichterKind4Splash();
    case 0xCC9D: return RichterKind4Burn();
    case 0xCD31: return RichterKind4Drop();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01BE:613 RichterKind10Frame
 * @run 6E:CE13
 * WHAT IT DOES: Kind $0A, a flame of kind 4: runs its state's handler, kind 4's burning and dropping.
 * HOW: RichterStateDoubled; the two words at $CE19.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind10Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xCE16);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind10States, index);
    switch (handler) {
    case 0xCC9D: return RichterKind4Burn();
    case 0xCD31: return RichterKind4Drop();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01BE:673 RichterObjectApplyVelocity
 * @run 6E:CE73
 * WHAT IT DOES: Moves an object by its velocity, Y then X.
 * HOW: ApplyVelocityY, then a tail jump to ApplyVelocityX (through their kernel vectors).
 * WAITS: no.
 * Entry: the object (X). Exit: X and Y kept; A, N, Z, C and V as ApplyVelocityX leaves them.
 */
AxisMove RichterObjectApplyVelocity(uint8_t slot)
{
    jsr_push(0xCE76);
    (void)ApplyVelocityY(slot);
    jsr_pop();
    return ApplyVelocityX(slot);
}

/*
 * @routine 01BE:63D RichterObjectScrollAndMove
 * @run 6E:CE3D
 * WHAT IT DOES: Moves an object against the scroll (unless the camera is in mode $17), then by its velocity.
 * HOW: ScrollSpeedX and ScrollSpeedY negated and added with their signs (zTemp10 the high byte);
 * RichterObjectAddXLow and RichterObjectAddXHigh; runs on into RichterObjectApplyVelocity.
 * WAITS: no.
 * Entry: the object (X). Exit: as RichterObjectApplyVelocity.
 */
AxisMove RichterObjectScrollAndMove(uint8_t slot)
{
    uint8_t step, value;
    unsigned sum;
    Sum low;

    if (RD8(SCROLLLIM->camera_mode) != CAMERA_NO_SCROLL) {
        WR8(ZP->temp10, 0);
        step = (uint8_t)-rd8(ScrollSpeedX);
        if (step & 0x80) {
            DEC8(ZP->temp10);
        }
        jsr_push(0xCE53);
        low = RichterObjectAddXLow(slot, step);
        jsr_pop();
        value = RD8(ZP->temp10);
        jsr_push(0xCE58);
        (void)RichterObjectAddXHigh(slot, value, low.carry);
        jsr_pop();
        WR8(ZP->temp10, 0);
        step = (uint8_t)-rd8(ScrollSpeedY);
        if (step & 0x80) {
            DEC8(ZP->temp10);
        }
        sum = (unsigned)step + RD8(OBJ->y_lo[slot]);
        WR8(OBJ->y_lo[slot], (uint8_t)sum);
        value = RD8(ZP->temp10);
        value = (uint8_t)(value + RD8(OBJ->y_hi[slot]) + (sum >> 8));
        WR8(OBJ->y_hi[slot], value);
    }
    return RichterObjectApplyVelocity(slot);
}

AngleExit RichterAngleToObject(uint8_t slot, uint8_t target);
void RichterKind11Move(uint8_t slot);
void RichterKind8Fly(uint8_t slot);

/*
 * @routine 01BE:6E7 RichterAngleToObject
 * @run 6E:CEE7
 * WHAT IT DOES: The angle from object X to object Y: the deltas of their positions into zTemp00-03.
 * HOW: Two 16-bit subtracts; a tail jump to AngleFromDelta (through its kernel vector).
 * WAITS: no.
 * Entry: the two objects (X, Y). Exit: X kept; A, N, Z, C, V and Y as AngleFromDelta leaves them.
 */
AngleExit RichterAngleToObject(uint8_t slot, uint8_t target)
{
    uint8_t value;
    unsigned difference;

    value = RD8(OBJ->x_lo[target]);
    difference = (unsigned)value - RD8(OBJ->x_lo[slot]);
    WR8(ZP->temp00, (uint8_t)difference);
    value = RD8(OBJ->x_hi[target]);
    WR8(ZP->temp01, (uint8_t)(value - RD8(OBJ->x_hi[slot]) - ((difference >> 8) & 1)));
    value = RD8(OBJ->y_lo[target]);
    difference = (unsigned)value - RD8(OBJ->y_lo[slot]);
    WR8(ZP->temp02, (uint8_t)difference);
    value = RD8(OBJ->y_hi[target]);
    WR8(ZP->temp03, (uint8_t)(value - RD8(OBJ->y_hi[slot]) - ((difference >> 8) & 1)));
    return AngleFromDelta();
}

enum { KIND11_STEP = 2, KIND11_SOUND_OTHER = 0x3D, KIND11_SOUND = 0x3E, KIND_ELEVEN_B = 0x0D,
       KIND11_WOBBLE_FRAMES = 0x40, KIND11_ANGLE_STEP = 0x70, KIND11_TURN = 0x0F, KIND11_SCRIPT_KIND = 0x0C };

/*
 * @routine 01BE:716 RichterKind11Start
 * @run 6E:CF16
 * WHAT IT DOES: Kind $0B's state 0: once the player's animation reaches step 2, marked, his facing, his place
 * offset (0, $F8), its angle count up, its angle the byte at $CFFF by slot, hit timer 8, the wobble $40,
 * animation 8 started; sound $3D unless it is kind $0D, then sound $3E.
 * HOW: RichterObjectMarkThenFromPlayer, RichterObjectAtPlayer, RichterObjectStartAnimation, SoundCommand.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it (its sounds push X and Y); no
 * caller reads more.
 */
uint8_t RichterKind11Start(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t angle;

    if (RD8(OBJ->animation_at[0]) != KIND11_STEP) {
        return slot;
    }
    jsr_push(0xCF23);
    (void)RichterObjectMarkThenFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0);
    WR8(ZP->temp06, 0xF8);
    jsr_push(0xCF2E);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    INC8(OBJ->work_g[slot]);
    angle = rd8((uint16_t)(RichterKind11Angles + slot));
    WR8(OBJ->work_d[slot], angle);
    WR8(OBJ->work_n[slot], 8);
    WR8(OBJ->work_i[slot], KIND11_WOBBLE_FRAMES);
    jsr_push(0xCF46);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, 8));
    jsr_pop();
    if (RD8(OBJ->kind[slot]) != KIND_ELEVEN_B) {
        jsr_push(0xCF52);
        sound_exit(KIND11_SOUND_OTHER);
        jsr_pop();
    }
    sound_exit(KIND11_SOUND);
    return slot;
}

/*
 * @routine 01BE:7E6 RichterKind11Move
 * @run 6E:CFE6
 * WHAT IT DOES: Kind $0B on its way: animated, hitbox on, moved with the scroll, then its velocity from its
 * angle (OBJ_WORK_D) at the speed in OBJ_WORK_F and G.
 * HOW: RichterObjectAnimationTick, RichterObjectHitboxOn, RichterObjectScrollAndMove; zTemp00-01; a tail jump
 * to SetVelocityFromAngle (through its kernel vector).
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y as the velocity from the angle leaves it; no caller reads more.
 */
void RichterKind11Move(uint8_t slot)
{
    AnimationStep animation;
    uint8_t value, angle;

    jsr_push(0xCFE9);
    animation = RichterObjectAnimationTick(slot);
    animation_exit_shim(animation);
    jsr_pop();
    jsr_push(0xCFEC);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    jsr_push(0xCFEF);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp01, value);
    angle = RD8(OBJ->work_d[slot]);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
}

/*
 * @routine 01BE:76F RichterKind11Fly
 * @run 6E:CF6F
 * WHAT IT DOES: Kind $0B in flight: its angle wobbles by the byte at $CF57 (facing plus OBJ_WORK_J); while the
 * wobble count runs it is unmarked, and every sixteenth frame of it script 1 (3 for kind $0C) on slot 3; at
 * its end the speed grows by $70 (held at $0F00), OBJ_WORK_J the byte at $CF5F by it; emptied below the
 * map's second screen or off the screen's sides; else as RichterKind11Move.
 * HOW: RichterObjectMarkOff; StartSoleScriptSlot with X pushed; ClearObject; runs on into RichterKind11Move.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
 * caller reads more.
 */
uint8_t RichterKind11Fly(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value, script, high;
    unsigned sum;
    bool grow;

    index = RD8(OBJ->facing_left[slot]);
    index = (uint8_t)(index + RD8(OBJ->work_j[slot]));
    y_shim(index);
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], (uint8_t)(value + rd8((uint16_t)(RichterKind11Wobble + index))));
    grow = RD8(OBJ->work_i[slot]) == 0;
    if (!grow && DEC8(OBJ->work_i[slot]) == 0) {
        jsr_push(0xCF90);
        (void)RichterObjectMarkOff(slot);
        jsr_pop();
        if ((RD8(OBJ->work_i[slot]) & 0x0F) == 0) {
            push8(slot);
            script = 1;
            if (RD8(OBJ->kind[slot]) == KIND11_SCRIPT_KIND) {
                script = 3;
            }
            y_shim(script);
            x_shim(3);
            jsr_push(0xCFA9);
            sole_slot_exit_shim(StartSoleScriptSlot(script, 3));
            jsr_pop();
            slot = pull8();
            x_shim(slot);
        }
        grow = true;
    }
    if (grow) {
        sum = (unsigned)KIND11_ANGLE_STEP + RD8(OBJ->work_f[slot]);
        WR8(OBJ->work_f[slot], (uint8_t)sum);
        value = (uint8_t)((sum >> 8) + RD8(OBJ->work_g[slot]));
        WR8(OBJ->work_g[slot], value);
        if (value == KIND11_TURN) {
            WR8(OBJ->work_f[slot], 0);
        }
        y_shim(value);
        value = rd8((uint16_t)(RichterKind11WobbleSteps + value));
        WR8(OBJ->work_j[slot], value);
    }
    high = RD8(OBJ->y_hi[slot]);
    if (high == 2) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->x_hi[slot]) != 0) {
        value = RD8(OBJ->x_lo[slot]);
        if (value >= 0x20 && value < 0xE0) {
            ClearObject(slot);
            return slot;
        }
    }
    RichterKind11Move(slot);
    return slot;
}

/*
 * @routine 01BE:70C RichterKind11Frame
 * @run 6E:CF0C
 * WHAT IT DOES: Kind $0B: runs its state's handler.
 * HOW: RichterStateDoubled; the two words at $CF12.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind11Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xCF0F);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind11States, index);
    switch (handler) {
    case 0xCF16: return RichterKind11Start();
    case 0xCF6F: return RichterKind11Fly();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01BF:00F RichterKind6CircleStart
 * @run 6E:D00F
 * WHAT IT DOES: Starts kind 6's circle: speed $04E0, its angle the byte at $D025 by slot, the count $46.
 * HOW: Stores.
 * WAITS: no.
 * Entry: the slot (X). Exit: X and Y kept; A $46, N and Z from it.
 */
void RichterKind6CircleStart(uint8_t slot)
{
    uint8_t angle;

    WR8(OBJ->work_f[slot], 0xE0);
    WR8(OBJ->work_g[slot], 4);
    angle = rd8((uint16_t)(RichterKind6Angles + slot));
    WR8(OBJ->work_d[slot], angle);
    WR8(OBJ->anim_timer[slot], CIRCLE_TIMER);
    circle_start_exit_shim();
}

/*
 * @routine 01BF:035 RichterKind6CircleStep
 * @run 6E:D035
 * WHAT IT DOES: A step of kind 6's circle until the count reaches $73: moved, its angle 2 on, its velocity from
 * the angle at its speed, the count up.
 * HOW: RichterObjectApplyVelocity; zWaveCounter read; SetVelocityFromAngle (through its kernel vector).
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y 0 after the velocity from the angle; no caller reads more.
 */
void RichterKind6CircleStep(uint8_t slot)
{
    uint8_t value, angle;

    if (RD8(OBJ->anim_timer[slot]) == KIND6_SPIN_END) {
        return;
    }
    jsr_push(0xD040);
    axis_move_exit_shim(RichterObjectApplyVelocity(slot));
    jsr_pop();
    (void)RD8(ZP->wave_counter);              /* loaded and not used */
    WR8(OBJ->work_d[slot], (uint8_t)(RD8(OBJ->work_d[slot]) + 2));
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp01, value);
    angle = RD8(OBJ->work_d[slot]);
    jsr_push(0xD05B);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
    jsr_pop();
    INC8(OBJ->anim_timer[slot]);
}

/*
 * @routine 01BF:06D RichterKind12Start
 * @run 6E:D06D
 * WHAT IT DOES: Kind $0C's state 0: thrown as kind 5, then moved down by the word at $D0A4 by its place among
 * three, his facing, and across by the word at $D0A0 by his facing.
 * HOW: RichterKind5Throw; RichterObjectFromPlayer, RichterObjectAddXLow and RichterObjectAddXHigh.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y the facing's index; no caller reads more.
 */
uint8_t RichterKind12Start(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value;
    unsigned sum;
    Sum low;

    jsr_push(0xD072);
    RichterKind5Throw(slot);
    jsr_pop();
    index = (uint8_t)((uint8_t)(slot - KIND5_FIRST_SLOTS_A) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind12Drops + index));
    sum = (unsigned)value + RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)sum);
    value = rd8((uint16_t)(RichterKind12Drops + 1 + index));
    WR8(OBJ->y_hi[slot], (uint8_t)(value + RD8(OBJ->y_hi[slot]) + (sum >> 8)));
    jsr_push(0xD08E);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    index = (uint8_t)(RD8(OBJ->facing_left[0]) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind12Across + index));
    jsr_push(0xD099);
    low = RichterObjectAddXLow(slot, value);
    jsr_pop();
    value = rd8((uint16_t)(RichterKind12Across + 1 + index));
    jsr_push(0xD09F);
    (void)RichterObjectAddXHigh(slot, value, low.carry);
    jsr_pop();
    return slot;
}

/*
 * @routine 01BF:05F RichterKind12Frame
 * @run 6E:D05F
 * WHAT IT DOES: Kind $0C: runs its state's handler: its start, then kind 5's flight, stuck and fall.
 * HOW: RichterStateDoubled; the four words at $D065.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind12Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xD062);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind12States, index);
    switch (handler) {
    case 0xD06D: return RichterKind12Start();
    case 0xC8DF: return RichterKind5Fly();
    case 0xC952: return RichterKind5Stuck();
    case 0xC960: return RichterObjectFall38();
    default: run_routine(handler); return cpu.x;
    }
}

enum { KIND8_LEAD = 5, KIND8_FIRST_TAIL = 6, KIND_CHAIN = 8, KIND8_ANGLE = 0xA4, KIND8_HIT = 0x0A,
       ANIM_KIND8_TAIL = 6, SOUND_KIND8 = 0x09, ANIM_KIND8_LEAD = 0x19, KIND8_GROW = 0x18 };

/*
 * @routine 01BF:143 RichterKind8Fly
 * @run 6E:D143
 * WHAT IT DOES: Kind 8, a chain led by slot 5: each waits out its delay moving with the scroll; the lead
 * wobbles its angle (the byte at $CF57 by facing), grows its speed by $18, moves as kind $0B, and records its
 * velocity in the path at $D1DE by its count; emptied below the map's second screen or off $60-$9F of a
 * side screen. A tail link, while the one before it is out, takes the lead's velocity from the path its own
 * delay back and moves with the scroll; else it is emptied.
 * HOW: OBJ_WORK_I the delay, OBJ_WORK_J the count; RichterKind11Move; RichterObjectScrollAndMove; ClearObject.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y its last path index or as its calls leave it; no caller reads
 * more.
 */
void RichterKind8Fly(uint8_t slot)
{
    uint8_t facing, value, index;
    unsigned sum;

    x_shim(slot);
    if (RD8(OBJ->work_i[slot]) != 0) {
        DEC8(OBJ->work_i[slot]);
        axis_move_exit_shim(RichterObjectScrollAndMove(slot));
        return;
    }
    if (slot == KIND8_LEAD) {
        facing = RD8(OBJ->facing_left[slot]);
        y_shim(facing);
        value = RD8(OBJ->work_d[slot]);
        WR8(OBJ->work_d[slot], (uint8_t)(value + rd8((uint16_t)(RichterKind11Wobble + facing))));
        sum = (unsigned)KIND8_GROW + RD8(OBJ->work_f[slot]);
        WR8(OBJ->work_f[slot], (uint8_t)sum);
        value = (uint8_t)((sum >> 8) + RD8(OBJ->work_g[slot]));
        WR8(OBJ->work_g[slot], value);
        jsr_push(0xD172);
        RichterKind11Move(slot);
        jsr_pop();
        index = (uint8_t)(RD8(OBJ->work_j[slot]) << 2);
        y_shim(index);
        value = RD8(OBJ->vx_lo[slot]);
        wr8((uint16_t)(RichterKind8Path + index), value);
        value = RD8(OBJ->vx_hi[slot]);
        wr8((uint16_t)(RichterKind8Path + 1 + index), value);
        value = RD8(OBJ->vy_lo[slot]);
        wr8((uint16_t)(RichterKind8Path + 2 + index), value);
        value = RD8(OBJ->vy_hi[slot]);
        wr8((uint16_t)(RichterKind8Path + 3 + index), value);
        INC8(OBJ->work_j[slot]);
        if (RD8(OBJ->y_hi[slot]) == 2) {
            ClearObject(slot);
            return;
        }
        if (RD8(OBJ->x_hi[slot]) == 0) {
            return;
        }
        value = RD8(OBJ->x_lo[slot]);
        if (value >= 0x60 && value < 0xA0) {
            ClearObject(slot);
        }
        return;
    }
    if (RD8(OBJ->kind[(uint8_t)(slot - 1)]) == 0) {
        ClearObject(slot);
        return;
    }
    value = RD8(OBJ->work_j[KIND8_LEAD]);
    index = (uint8_t)((uint8_t)(value - RD8(OBJ->work_j[slot])) << 2);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind8Path + index));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(RichterKind8Path + 1 + index));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(RichterKind8Path + 2 + index));
    WR8(OBJ->vy_lo[slot], value);
    value = rd8((uint16_t)(RichterKind8Path + 3 + index));
    WR8(OBJ->vy_hi[slot], value);
    jsr_push(0xD1DD);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
}

/*
 * @routine 01BF:0BA RichterKind8Frame
 * @run 6E:D0BA
 * WHAT IT DOES: Kind 8: in flight, as RichterKind8Fly. At state 0: emptied while the player is hurt; once
 * RichterFlagsAgainstFour lets it, the lead (slot 5) makes slots 6 to 15 kind 8; each takes his facing, his
 * place offset (0, $E8), speed $0100 at angle $A4, hit timer $0A, its delay and count the byte at $D133 by
 * slot, marked, animation 6 started, hitbox on; the lead then unmarked, sound 9, sprite set 3, animation $19.
 * HOW: RichterFlagsAgainstFour; RichterObjectFromPlayer, RichterObjectAtPlayer, RichterObjectMarkOn,
 * RichterObjectStartAnimation, RichterObjectHitboxOn; RichterObjectMarkOff, SoundCommand, a tail jump to
 * RichterObjectSetAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last loop, table index or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind8Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t other, value;
    bool at_four;
    AnimationStep animation;

    if (RD8(OBJ->state[slot]) != 0) {
        RichterKind8Fly(slot);
        return slot;
    }
    slot = object_ldx_shim();
    if (RD8(OBJ->state[0]) == PLAYER_STATE_HURT) {
        ClearObject(slot);
        return slot;
    }
    jsr_push(0xD0D3);
    at_four = flags_against_four_shim(&slot);
    jsr_pop();
    if (!at_four) {
        return slot;
    }
    if (slot == KIND8_LEAD) {
        other = KIND8_FIRST_TAIL;
        do {
            WR8(OBJ->kind[other], KIND_CHAIN);
            other++;
        } while (other != SLOT_END);
        y_shim(other);
    }
    jsr_push(0xD0E9);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    WR8(ZP->temp04, 0);
    WR8(ZP->temp06, 0xE8);
    jsr_push(0xD0F4);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
    WR8(OBJ->work_f[slot], 0);
    WR8(OBJ->work_g[slot], 1);
    WR8(OBJ->work_d[slot], KIND8_ANGLE);
    WR8(OBJ->work_n[slot], KIND8_HIT);
    value = rd8((uint16_t)(RichterKind8Delays + slot));
    WR8(OBJ->work_i[slot], value);
    WR8(OBJ->work_j[slot], value);
    jsr_push(0xD114);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
    jsr_push(0xD119);
    start_animation_exit_shim(RichterObjectStartAnimation(slot, ANIM_KIND8_TAIL));
    jsr_pop();
    jsr_push(0xD11C);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    if (slot != KIND8_LEAD) {
        return slot;
    }
    jsr_push(0xD124);
    (void)RichterObjectMarkOff(slot);
    jsr_pop();
    jsr_push(0xD129);
    sound_exit(SOUND_KIND8);
    jsr_pop();
    WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND8_LEAD);
    animation_exit_shim(animation);
    return slot;
}

enum { KIND13_LEAD = 5, KIND13_PIECES = 6, KIND13_FIRST_PIECE = 6, KIND13_END_SLOT = 0x0F, KIND13_HIT = 0x0D,
       ANIM_KIND13_GROW = 0x17, ANIM_KIND13 = 0x15, KIND13_FIRST_FRAME = 0x6E, PLAYER_STATE_REACH_A = 0x0B,
       PLAYER_STATE_REACH_B = 0x0C };

void RichterKind13AtPlayer(uint8_t slot);
void RichterKind13Place(uint8_t slot);
void RichterKind18Pair(uint8_t slot);
void RichterKind18Mark(uint8_t slot);
void RichterKind18End(uint8_t slot);
void RichterKind19AtPlayer(uint8_t slot);
void RichterKind20Struck(uint8_t slot);
void RichterKind20Swing(uint8_t slot);
Sum RichterObjectNegateVelocityY(uint8_t slot);

/*
 * @routine 01BF:3B2 RichterKind13Pieces
 * @run 6E:D3B2
 * WHAT IT DOES: Places kind $0D's six pieces (slots 6 to 11) round slot 5 by the list at zTemp00-01: a count,
 * then for each its Y offset, its X offset (taken from the lead's X when he faces left), and its hitbox;
 * each with hit timer $0D and its hitbox on.
 * HOW: Reads through the zero page pointer; RichterObjectHitboxFrom with Y pushed. The Z it takes is that of the INY
 * after the hitbox byte, never set here, so a byte of 0 takes the table's first hitbox, not none.
 * WAITS: no.
 * Entry: zTemp00-01 the list of pieces. Exit: X one past the last piece, Y past the list; no caller reads
 * more.
 */
void RichterKind13Pieces(void)
{
    uint8_t piece = KIND13_PIECES;
    uint8_t at = 0;
    uint8_t value, hitbox;
    unsigned sum;

    value = RD8_PTR_Y(ZP->temp00, at);
    WR8(ZP->temp03, value);
    at++;
    do {
        value = RD8_PTR_Y(ZP->temp00, at);
        at++;
        sum = (unsigned)value + RD8(OBJ->y_lo[KIND13_LEAD]);
        WR8(OBJ->y_lo[piece], (uint8_t)sum);
        value = RD8_PTR_Y(ZP->temp00, at);
        WR8(OBJ->y_hi[piece], (uint8_t)(value + RD8(OBJ->y_hi[KIND13_LEAD]) + (sum >> 8)));
        at++;
        if (RD8(OBJ->facing_left[KIND13_LEAD]) == 0) {
            value = RD8_PTR_Y(ZP->temp00, at);
            at++;
            sum = (unsigned)value + RD8(OBJ->x_lo[KIND13_LEAD]);
            WR8(OBJ->x_lo[piece], (uint8_t)sum);
            value = RD8_PTR_Y(ZP->temp00, at);
            WR8(OBJ->x_hi[piece], (uint8_t)(value + RD8(OBJ->x_hi[KIND13_LEAD]) + (sum >> 8)));
            at++;
        } else {
            value = RD8_PTR_Y(ZP->temp00, at);
            WR8(ZP->temp04, value);
            at++;
            value = RD8_PTR_Y(ZP->temp00, at);
            WR8(ZP->temp05, value);
            at++;
            value = RD8(OBJ->x_lo[KIND13_LEAD]);
            sum = (unsigned)value - RD8(ZP->temp04);
            WR8(OBJ->x_lo[piece], (uint8_t)sum);
            value = RD8(OBJ->x_hi[KIND13_LEAD]);
            WR8(OBJ->x_hi[piece], (uint8_t)(value - RD8(ZP->temp05) - ((sum >> 8) & 1)));
        }
        hitbox = RD8_PTR_Y(ZP->temp00, at);
        at++;
        y_shim(at);
        push8(at);
        x_shim(piece);
        jsr_push(0xD409);
        /* The Z taken is the INY's, not the load's: a hitbox byte of 0 takes the table's first entry. */
        hitbox_exit_shim(RichterObjectHitboxFrom(piece, hitbox, at == 0));
        jsr_pop();
        at = pull8();
        y_shim(at);
        WR8(OBJ->work_n[piece], KIND13_HIT);
        WR8(OBJ->hitbox_on[piece], 1);
        piece++;
    } while (DEC8(ZP->temp03) != 0);
    x_shim(piece);
}

/*
 * @routine 01BF:39A RichterKind13Place
 * @run 6E:D39A
 * WHAT IT DOES: Places kind $0D's pieces by its frame: the list at $DD48 by twice the frame less $6E.
 * HOW: zTemp00-01; RichterKind13Pieces with X pushed.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y as the pieces leave it; no caller reads more.
 */
void RichterKind13Place(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - KIND13_FIRST_FRAME) << 1);
    uint8_t value;

    y_shim(index);
    value = rd8((uint16_t)(RichterKind13Lists + index));
    WR8(ZP->temp00, value);
    value = rd8((uint16_t)(RichterKind13Lists + 1 + index));
    WR8(ZP->temp01, value);
    push8(slot);
    jsr_push(0xD3B0);
    RichterKind13Pieces();
    jsr_pop();
    x_shim(pull8());
}

/*
 * @routine 01BF:344 RichterKind13AtPlayer
 * @run 6E:D344
 * WHAT IT DOES: Kind $0D at the player's place, moved further across by facing in his states $0B and $0C
 * (the words at $D392 and $D396).
 * HOW: RichterObjectAtPlayerPlace; RichterObjectAddXLow and RichterObjectAddXHigh.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the facing's index in the player's states $0B and $0C; no caller
 * reads more.
 */
void RichterKind13AtPlayer(uint8_t slot)
{
    uint8_t state, index, value;
    uint16_t table;
    Sum low;

    jsr_push(0xD347);
    (void)RichterObjectAtPlayerPlace(slot);
    jsr_pop();
    state = RD8(OBJ->state[0]);
    if (state == PLAYER_STATE_REACH_A) {
        table = RichterKind13ReachA;
    } else if (state == PLAYER_STATE_REACH_B) {
        table = RichterKind13ReachB;
    } else {
        return;
    }
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    y_shim(index);
    value = rd8((uint16_t)(table + index));
    jsr_push(table == RichterKind13ReachA ? 0xD35E : 0xD370);
    low = RichterObjectAddXLow(slot, value);
    jsr_pop();
    value = rd8((uint16_t)(table + 1 + index));
    jsr_push(table == RichterKind13ReachA ? 0xD364 : 0xD376);
    (void)RichterObjectAddXHigh(slot, value, low.carry);
    jsr_pop();
}

/*
 * @routine 01BF:2EC RichterKind13Start
 * @run 6E:D2EC
 * WHAT IT DOES: Kind $0D's state 0 as kind $0B's; once started, speed $0160, the wobble $3C, animation $17.
 * HOW: RichterKind11Start; a tail jump to RichterObjectSetAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind13Start(void)
{
    uint8_t slot;
    AnimationStep animation;

    jsr_push(0xD2EF);
    slot = RichterKind11Start();
    jsr_pop();
    if (RD8(OBJ->state[slot]) == 0) {
        return slot;
    }
    WR8(OBJ->work_f[slot], 0x60);
    WR8(OBJ->work_g[slot], 1);
    WR8(OBJ->work_i[slot], 0x3C);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND13_GROW);
    animation_exit_shim(animation);
    return slot;
}

/*
 * @routine 01BF:309 RichterKind13Fly
 * @run 6E:D309
 * WHAT IT DOES: Kind $0D in flight as kind $0B; when its wobble runs out, the next state, and all but the lead
 * (slot 5) are emptied.
 * HOW: RichterKind11Fly; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind13Fly(void)
{
    uint8_t slot;

    jsr_push(0xD30C);
    slot = RichterKind11Fly();
    jsr_pop();
    if (RD8(OBJ->work_i[slot]) != 0) {
        return slot;
    }
    INC8(OBJ->state[slot]);
    if (slot != KIND13_LEAD) {
        ClearObject(slot);
    }
    return slot;
}

/*
 * @routine 01BF:31C RichterKind13Hold
 * @run 6E:D31C
 * WHAT IT DOES: Kind $0D held by the player while he attacks (step 1): hit timer $0D, sprite set 1, his facing,
 * animation $15, the next state, at his place, its pieces placed.
 * HOW: RichterObjectFromPlayer, RichterObjectSetAnimation, RichterKind13AtPlayer; a jump to RichterKind13Place.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind13Hold(void)
{
    uint8_t slot = object_ldx_shim();
    AnimationStep animation;

    if (RD8(OBJ->substate[0]) != PLAYER_STEP_ATTACK) {
        return slot;
    }
    WR8(OBJ->work_n[slot], KIND13_HIT);
    WR8(OBJ->sprite_set[slot], 1);
    jsr_push(0xD333);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    y_shim(RD8(OBJ->state[0]));
    jsr_push(0xD33B);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND13);
    animation_exit_shim(animation);
    jsr_pop();
    INC8(OBJ->state[slot]);
    jsr_push(0xD341);
    RichterKind13AtPlayer(slot);
    jsr_pop();
    RichterKind13Place(slot);
    return slot;
}

/*
 * @routine 01BF:377 RichterKind13Swing
 * @run 6E:D377
 * WHAT IT DOES: Kind $0D swinging: his facing, at his place; its pieces placed while the animation runs; at its
 * end slots from this one to $0E are emptied.
 * HOW: RichterObjectFromPlayer, RichterKind13AtPlayer, RichterObjectAnimationRunning, RichterKind13Place;
 * ClearObject with X pushed.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind13Swing(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t other;
    AnimationStep running;

    jsr_push(0xD37C);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    jsr_push(0xD37F);
    RichterKind13AtPlayer(slot);
    jsr_pop();
    jsr_push(0xD382);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz != 0) {
        RichterKind13Place(slot);
        return slot;
    }
    push8(slot);
    other = slot;
    do {
        jsr_push(0xD38B);
        ClearObject(other);
        jsr_pop();
        other++;
    } while (other != KIND13_END_SLOT);
    slot = pull8();
    x_shim(slot);
    return slot;
}

/*
 * @routine 01BF:2DE RichterKind13Frame
 * @run 6E:D2DE
 * WHAT IT DOES: Kind $0D: runs its state's handler.
 * HOW: RichterStateDoubled; the four words at $D2E4.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind13Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xD2E1);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind13States, index);
    switch (handler) {
    case 0xD2EC: return RichterKind13Start();
    case 0xD309: return RichterKind13Fly();
    case 0xD31C: return RichterKind13Hold();
    case 0xD377: return RichterKind13Swing();
    default: run_routine(handler); return cpu.x;
    }
}

enum { KIND14_STEP = 2, KIND14_SCRIPT = 2, KIND14_SCRIPT_SLOT = 3, KIND14_FRAMES = 0xA0, SOUND_KIND14 = 0x33,
       KIND14_RASTER = 2, KIND14_FIRST_DROP = 6, KIND_DROP = 0x0F, FRAME_DROP = 0x61, KIND15_HIT = 0x0B,
       KIND15_SHOT = 0x9C, SHOT_FIRST = 0x30, SHOT_END = 0x40 };

/*
 * @routine 01BF:41A RichterKind14Frame
 * @run 6E:D41A
 * WHAT IT DOES: Kind $0E: at state 0, script 2 on slot 3 until the player's animation reaches step 2; then
 * $A0 frames, sound $33, the raster stage kept (PlayerKeptRasterStage) and set to 2, the next state. Then,
 * when its frames run out, the raster stage given back and it is emptied; on even wave counts, a drop (kind
 * $0F) in the slot 6 plus its count when free: its place from the four bytes at $D56D by its other count
 * (X wobbling by the wave counter's low bits), sprite set 1, frame $61, the speeds (X entry 4 by facing, Y
 * entry 5), hit timer $0B, hitbox on; the counts move on (the second in BCD, both kept below $10).
 * HOW: StartSoleScriptSlot with X pushed; SoundCommand; zRasterStage; SetVelocityXFromTable,
 * NegateVelocityXIfFacingLeft, SetVelocityYFromTable, RichterObjectHitboxOn with X pushed and swapped;
 * ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind14Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t piece, step, index, value;
    unsigned count;

    if (RD8(OBJ->state[slot]) == 0) {
        if (RD8(OBJ->animation_at[0]) != KIND14_STEP) {
            push8(slot);
            x_shim(KIND14_SCRIPT_SLOT);
            jsr_push(0xD430);
            sole_slot_exit_shim(StartSoleScriptSlot(KIND14_SCRIPT, KIND14_SCRIPT_SLOT));
            jsr_pop();
            slot = pull8();
            x_shim(slot);
            return slot;
        }
        WR8(OBJ->hurt_timer[slot], KIND14_FRAMES);
        jsr_push(0xD43C);
        sound_exit(SOUND_KIND14);
        jsr_pop();
        value = RD8(ZP->raster_stage);
        WR8(PVARS->kept_raster_stage, value);
        WR8(ZP->raster_stage, KIND14_RASTER);
        (void)RichterObjectNextState(slot);
        return slot;
    }
    if (DEC8(OBJ->hurt_timer[slot]) == 0) {
        value = RD8(PVARS->kept_raster_stage);
        WR8(ZP->raster_stage, value);
        ClearObject(slot);
        return slot;
    }
    if ((RD8(ZP->wave_counter) & 0x01) != 0) {
        return slot;
    }
    piece = (uint8_t)(RD8(OBJ->work_d[slot]) + KIND14_FIRST_DROP);
    y_shim(piece);
    if (RD8(OBJ->kind[piece]) != 0) {
        return slot;
    }
    WR8(OBJ->kind[piece], KIND_DROP);
    step = RD8(OBJ->work_e[slot]);
    push8(slot);
    x_shim(piece);
    index = (uint8_t)(step << 2);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind14Drops + index));
    WR8(ZP->temp00, value);
    value = rd8((uint16_t)(RichterKind14Drops + 1 + index));
    WR8(ZP->temp01, value);
    value = rd8((uint16_t)(RichterKind14Drops + 2 + index));
    WR8(ZP->temp02, value);
    value = rd8((uint16_t)(RichterKind14Drops + 3 + index));
    WR8(ZP->temp03, value);
    value = RD8(ZP->temp00);
    WR8(OBJ->y_lo[piece], value);
    value = RD8(ZP->temp01);
    WR8(OBJ->y_hi[piece], value);
    value = (uint8_t)(RD8(ZP->wave_counter) & 0x07);
    WR8(OBJ->x_lo[piece], (uint8_t)(value + RD8(ZP->temp02)));
    value = RD8(ZP->temp03);
    WR8(OBJ->x_hi[piece], value);
    WR8(OBJ->sprite_set[piece], 1);
    WR8(OBJ->frame[piece], FRAME_DROP);
    jsr_push(0xD4B2);
    velocity_x_shim(piece, 4);
    jsr_pop();
    jsr_push(0xD4B5);
    negate_if_left_shim(piece);
    jsr_pop();
    jsr_push(0xD4BA);
    velocity_y_shim(piece, 5);
    jsr_pop();
    WR8(OBJ->work_n[piece], KIND15_HIT);
    jsr_push(0xD4C2);
    hitbox_on_exit(RichterObjectHitboxOn(piece));
    jsr_pop();
    slot = pull8();
    x_shim(slot);
    WR8(OBJ->work_e[slot], (uint8_t)((RD8(OBJ->work_e[slot]) + 1) & 0x0F));
    /* a decimal add of one, then the low digit */
    count = (RD8(OBJ->work_d[slot]) & 0x0Fu) + 1;
    if (count >= 0x0A) {
        count += 6;
    }
    WR8(OBJ->work_d[slot], (uint8_t)(count & 0x0F));
    return slot;
}

/*
 * @routine 01BF:511 RichterKind15Shot
 * @run 6E:D511
 * WHAT IT DOES: When a drop is struck by an object whose OBJ_HITBOX_ON is 2 or more, a kind $9C object in the
 * first free slot from $30 to $3F at that object's place, $10 up and wobbling across by the wave counter.
 * HOW: The point in zTemp00-03; ClearObject, RichterObjectToPoint; X pushed.
 * WAITS: no.
 * Entry: the shot's slot and the slot that hit it (X, A). Exit: X kept; no caller reads more.
 */
void RichterKind15Shot(uint8_t slot, uint8_t other)
{
    uint8_t value, offset, target;
    unsigned sum;

    push8(slot);
    x_shim(other);
    if (RD8(OBJ->hitbox_on[other]) < HITBOX_STRUCK) {
        x_shim(pull8());
        return;
    }
    value = RD8(OBJ->x_lo[other]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->x_hi[other]);
    WR8(ZP->temp01, value);
    WR8(ZP->temp04, 0);
    offset = (uint8_t)(((RD8(ZP->wave_counter) >> 3) & 0x1F) - 0x10);
    if (offset & 0x80) {
        DEC8(ZP->temp04);
    }
    sum = (unsigned)offset + RD8(ZP->temp00);
    WR8(ZP->temp00, (uint8_t)sum);
    value = RD8(ZP->temp01);
    WR8(ZP->temp01, (uint8_t)(value + RD8(ZP->temp04) + (sum >> 8)));
    sum = (unsigned)RD8(OBJ->y_lo[other]) + 0xF0;
    WR8(ZP->temp02, (uint8_t)sum);
    value = RD8(OBJ->y_hi[other]);
    WR8(ZP->temp03, (uint8_t)(value + 0xFF + (sum >> 8)));
    for (target = SHOT_FIRST; RD8(OBJ->kind[target]) != 0;) {
        target++;
        if (target == SHOT_END) {
            x_shim(pull8());
            return;
        }
    }
    x_shim(target);
    jsr_push(0xD55F);
    ClearObject(target);
    jsr_pop();
    WR8(OBJ->kind[target], KIND15_SHOT);
    jsr_push(0xD567);
    (void)RichterObjectToPoint(target);
    jsr_pop();
    x_shim(pull8());
}

/*
 * @routine 01BF:4DA RichterKind15Frame
 * @run 6E:D4DA
 * WHAT IT DOES: Kind $0F, a drop of kind $0E: its frame by its slot's bit 0 and the wave counter (the four
 * bytes at $D569), marked, moved with the scroll; struck, a shot; emptied below the map; its hitbox on only
 * on every eighth wave count.
 * HOW: RichterObjectMarkOn, RichterObjectScrollAndMove, RichterKind15Shot; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind15Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, frame, hit;

    index = (uint8_t)(((slot & 0x01) ^ RD8(ZP->wave_counter)) & 0x03);
    y_shim(index);
    frame = rd8((uint16_t)(RichterKind15Frames + index));
    WR8(OBJ->frame[slot], frame);
    jsr_push(0xD4ED);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
    jsr_push(0xD4F0);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    hit = RD8(OBJ->hit_by_slot[slot]);
    if (hit != 0) {
        jsr_push(0xD4F8);
        RichterKind15Shot(slot, hit);
        jsr_pop();
    }
    if (RD8(OBJ->y_hi[slot]) == 1) {
        ClearObject(slot);
        return slot;
    }
    WR8(OBJ->hit_by_slot[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0);
    if ((RD8(ZP->wave_counter) & 0x07) == 0) {
        INC8(OBJ->hitbox_on[slot]);
    }
    return slot;
}

enum { KIND16 = 0x10, TIME_SLOW_TWO = 2, KIND16_ATTR = 0x85, KIND16_HIT = 0x0C, KIND16_AIM_FRAMES = 0x70,
       KIND16_TURN_AT = 0x38, ANIM_KIND16_STOP = 0x0F, TARGET_FIRST = 0x10, TARGET_END = 0x58,
       FRAME_KIND17 = 0x7A, PLAYER_STEP_KIND17_A = 2, PLAYER_STEP_KIND17_B = 3 };

/*
 * @routine 01BF:686 RichterFindTarget
 * @run 6E:D686
 * WHAT IT DOES: Finds the first enemy (slots $10 to $57) to aim at: OBJ_HITBOX_ON 2, its health's bit 7
 * clear, on the first screen across and down.
 * HOW: A scan by Y.
 * WAITS: no.
 * Entry: nothing. Exit: true (C set) with the target's slot in Y, or false (C clear) with Y past the last
 * slot.
 */
bool RichterFindTarget(uint8_t *target)
{
    uint8_t other = TARGET_FIRST;

    do {
        if (RD8(OBJ->hitbox_on[other]) == HITBOX_STRUCK && !(RD8(OBJ->health[other]) & 0x80)
            && (RD8(OBJ->x_hi[other]) | RD8(OBJ->y_hi[other])) == 0) {
            *target = other;
            y_shim(other);
            return true;
        }
        other++;
    } while (other != TARGET_END);
    *target = other;
    y_shim(other);
    return false;
}

/*
 * @routine 01BF:5C1 RichterKind16Start
 * @run 6E:D5C1
 * WHAT IT DOES: Kind $10's state 0: the first (slot 4) sounds $5F, sets TimeSlowMode 2 and zFadeCount 1, and
 * makes slots 4 to 15 kind $10; each takes its place as kind 6's does, sprite attribute $85, its circling
 * start, animation $16 started.
 * HOW: SoundCommand; RichterKind6Places; RichterKind6CircleStart; a jump to RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind16Start(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t place = (uint8_t)((uint8_t)(slot - KIND_STOPWATCH_FIRST) << 2);
    uint8_t other, value;

    if (place == 4) {
        jsr_push(0xD5D2);
        sound_exit(SOUND_KIND6);
        jsr_pop();
        WR8(PVARS->time_slow_mode, TIME_SLOW_TWO);
        WR8(ZP->fade_count, 1);
        other = KIND6_PLACE_FIRST;
        do {
            WR8(OBJ->kind[other], KIND16);
            other++;
        } while (other != SLOT_END);
        place = 4;
    }
    y_shim(place);
    value = rd8((uint16_t)(RichterKind6Places + place));
    WR8(OBJ->x_lo[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 1 + place));
    WR8(OBJ->x_hi[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 2 + place));
    WR8(OBJ->y_lo[slot], value);
    value = rd8((uint16_t)(RichterKind6Places + 3 + place));
    WR8(OBJ->y_hi[slot], value);
    WR8(OBJ->sprite_attr[slot], KIND16_ATTR);
    jsr_push(0xD60A);
    RichterKind6CircleStart(slot);
    jsr_pop();
    start_animation_exit_shim(RichterObjectStartAnimation(slot, ANIM_KIND6));
    return slot;
}

/*
 * @routine 01BF:60F RichterKind16Aim
 * @run 6E:D60F
 * WHAT IT DOES: Kind $10 waiting out its two timers as kind 6; then animation $16 and, with a target, flies at
 * it (speed $0380 at the angle to it), $70 frames, hit timer $0C, hitbox on; with none, animation $0F and the
 * timer cleared; the next state.
 * HOW: RichterObjectSetAnimation, RichterFindTarget, RichterAngleToObject, SetVelocityFromAngle with A pushed,
 * RichterObjectHitboxOn, RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind16Aim(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t target, angle;
    bool found;
    AnimationStep animation;
    AngleExit aim;

    if (DEC8(OBJ->hurt_timer[slot]) != 0) {
        return slot;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0) {
        DEC8(OBJ->anim_timer[slot]);
        return slot;
    }
    jsr_push(0xD625);
    animation = RichterObjectSetAnimation(slot, ANIM_KIND6);
    animation_exit_shim(animation);
    jsr_pop();
    jsr_push(0xD628);
    found = RichterFindTarget(&target);
    jsr_pop();
    if (!found) {
        jsr_push(0xD64F);
        animation = RichterObjectSetAnimation(slot, ANIM_KIND16_STOP);
        animation_exit_shim(animation);
        jsr_pop();
        WR8(OBJ->anim_timer[slot], 0);
        (void)RichterObjectNextState(slot);
        return slot;
    }
    jsr_push(0xD62D);
    aim = RichterAngleToObject(slot, target);
    angle_exit_shim(aim);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 3);
    angle = pull8();
    jsr_push(0xD63A);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
    jsr_pop();
    WR8(OBJ->anim_timer[slot], KIND16_AIM_FRAMES);
    WR8(OBJ->work_n[slot], KIND16_HIT);
    jsr_push(0xD647);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BF:655 RichterKind16Fly
 * @run 6E:D655
 * WHAT IT DOES: Kind $10 flying at its target: when its animation ends, hitbox and attribute off, the next
 * state; while its timer runs, moved, turned back both ways at $38; at its end stopped, hitbox off, animation
 * $0F.
 * HOW: RichterObjectAnimationRunning; NegateVelocityX ($D869) and RichterObjectNegateVelocityY; a jump to
 * RichterObjectApplyVelocity; RichterObjectStop.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind16Fly(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t timer;
    AnimationStep running;

    jsr_push(0xD65A);
    running = RichterObjectAnimationRunning(slot);
    jsr_pop();
    animation_exit_shim(running);
    if (running.nz == 0) {
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->sprite_attr[slot], 0);
        (void)RichterObjectNextState(slot);
        return slot;
    }
    timer = RD8(OBJ->anim_timer[slot]);
    if (timer == 0) {
        jsr_push(0xD674);
        RichterObjectStop(slot);
        jsr_pop();
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->animation[slot], ANIM_KIND16_STOP);
        return slot;
    }
    if (timer == KIND16_TURN_AT) {
        jsr_push(0xD668);
        negate_exit_shim(NegateVelocityX(slot));
        jsr_pop();
        jsr_push(0xD66B);
        negate_exit_shim(RichterObjectNegateVelocityY(slot));
        jsr_pop();
    }
    DEC8(OBJ->anim_timer[slot]);
    axis_move_exit_shim(RichterObjectApplyVelocity(slot));
    return slot;
}

/*
 * @routine 01BF:5AD RichterKind16Frame
 * @run 6E:D5AD
 * WHAT IT DOES: Kind $10: runs its state's handler, some of them kind 6's.
 * HOW: RichterStateDoubled; the seven words at $D5B3.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind16Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xD5B0);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind16States, index);
    switch (handler) {
    case 0xD5C1: return RichterKind16Start();
    case 0xC9F6: return RichterKind6Circle();
    case 0xCA0D: return RichterKind6Hold();
    case 0xD60F: return RichterKind16Aim();
    case 0xD655: return RichterKind16Fly();
    case 0xCA47: return RichterKind6Gather();
    case 0xCA75: return RichterKind6Fade();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01BF:6A5 RichterKind17Frame
 * @run 6E:D6A5
 * WHAT IT DOES: Kind $11, held by the player at his steps 2 and 3: otherwise a kind 3 companion is made sure
 * of and it is emptied. At state 0, once his animation reaches step 2, frame $7A, sprite set 1, his facing and
 * place, the next state; then at his place, its sprite attribute by bit 0 of the wave counter (the two bytes
 * at $D6EA).
 * HOW: RichterClaimKind3Slot, ClearObject; RichterObjectFromPlayer, RichterObjectAtPlayerPlace,
 * RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind17Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value;

    if (RD8(OBJ->substate[0]) != PLAYER_STEP_KIND17_A && RD8(OBJ->substate[0]) != PLAYER_STEP_KIND17_B) {
        jsr_push(0xD6B8);
        RichterClaimKind3Slot();
        slot = claimed_slot_shim();
        jsr_pop();
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->state[slot]) != 0) {
        jsr_push(0xD6DE);
        (void)RichterObjectAtPlayerPlace(slot);
        jsr_pop();
        index = (uint8_t)(RD8(ZP->wave_counter) & 0x01);
        y_shim(index);
        value = rd8((uint16_t)(RichterKind17Attributes + index));
        WR8(OBJ->sprite_attr[slot], value);
        return slot;
    }
    if (RD8(OBJ->animation_at[0]) != 2) {
        return slot;
    }
    WR8(OBJ->frame[slot], FRAME_KIND17);
    WR8(OBJ->sprite_set[slot], 1);
    jsr_push(0xD6D5);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    jsr_push(0xD6D8);
    (void)RichterObjectAtPlayerPlace(slot);
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

enum { KIND18_STEP = 2, KIND18_AIM_X = 0x80, KIND18_AIM_Y = 0x50, ANIM_KIND18 = 0x18, KIND18_BOX_LONG = 0x38,
       KIND18_BOX_SHORT = 0x18, KIND18_HIT = 0x0E, KIND18_HOLD = 0x10, KIND18_RISE = 0xFF, KIND18_FALL_AT = 0x80,
       KIND18_END_FRAMES = 0x24, KIND18_ROWS = 0x40, KIND18_POINTS = 0x0B };

/*
 * @routine 01BF:793 RichterKind18Pair
 * @run 6E:D793
 * WHAT IT DOES: The second half of kind $12 (the next slot) at its place.
 * HOW: OBJ_X_LO and OBJ_Y_LO copied.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; no caller reads more.
 */
void RichterKind18Pair(uint8_t slot)
{
    uint8_t next = (uint8_t)(slot + 1);
    uint8_t value = RD8(OBJ->x_lo[slot]);

    WR8(OBJ->x_lo[next], value);
    value = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[next], value);
}

/*
 * @routine 01BF:7F8 RichterKind18Mark
 * @run 6E:D7F8
 * WHAT IT DOES: Marks kind $12 on.
 * HOW: RichterObjectMarkOn.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; no caller reads more.
 */
void RichterKind18Mark(uint8_t slot)
{
    jsr_push(0xD7FB);
    (void)RichterObjectMarkOn(slot);
    jsr_pop();
}

/*
 * @routine 01BF:7FC RichterKind18End
 * @run 6E:D7FC
 * WHAT IT DOES: Kind $12's rise ends: $24 frames, the next state.
 * HOW: A jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; no caller reads more.
 */
void RichterKind18End(uint8_t slot)
{
    WR8(OBJ->anim_timer[slot], KIND18_END_FRAMES);
    (void)RichterObjectNextState(slot);
}

/*
 * @routine 01BF:700 RichterKind18Start
 * @run 6E:D700
 * WHAT IT DOES: Kind $12's state 0: once the player's animation reaches step 2, his facing and place, then
 * flies at the screen's point ($80, $50) at speed $0400, animation $18 started.
 * HOW: RichterObjectFromPlayer, RichterObjectAtPlayerPlace; the delta to zTemp00-03; AngleFromDelta,
 * SetVelocityFromAngle with A pushed; a jump to RichterObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind18Start(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t angle;
    unsigned difference;
    AngleExit aim;

    if (RD8(OBJ->animation_at[0]) != KIND18_STEP) {
        return slot;
    }
    jsr_push(0xD70D);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    jsr_push(0xD710);
    (void)RichterObjectAtPlayerPlace(slot);
    jsr_pop();
    difference = (unsigned)KIND18_AIM_X - RD8(OBJ->x_lo[slot]);
    WR8(ZP->temp00, (uint8_t)difference);
    WR8(ZP->temp01, (uint8_t)(0 - RD8(OBJ->x_hi[slot]) - ((difference >> 8) & 1)));
    difference = (unsigned)KIND18_AIM_Y - RD8(OBJ->y_lo[slot]);
    WR8(ZP->temp02, (uint8_t)difference);
    WR8(ZP->temp03, (uint8_t)(0 - RD8(OBJ->y_hi[slot]) - ((difference >> 8) & 1)));
    jsr_push(0xD72F);
    aim = AngleFromDelta();
    angle_exit_shim(aim);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 4);
    angle = pull8();
    jsr_push(0xD73C);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
    jsr_pop();
    start_animation_exit_shim(RichterObjectStartAnimation(slot, ANIM_KIND18));
    return slot;
}

/*
 * @routine 01BF:741 RichterKind18Fly
 * @run 6E:D741
 * WHAT IT DOES: Kind $12 flying to the screen's middle: moved; there ($7C-$83 across, $48-$57 down), stopped;
 * once its animation ends, script 2 on slot 3, both halves get a hitbox $38 by $18 (crossed), on, hit timer
 * $0E, $10 frames, the next state; the second half at its place.
 * HOW: RichterObjectApplyVelocity; RichterObjectStop, RichterObjectAnimationWait; StartSoleScriptSlot with X pushed;
 * runs on into RichterKind18Pair.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more. While the animation runs, RichterObjectAnimationWait drops this routine's return
 * address.
 */
uint8_t RichterKind18Fly(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t next, place;

    jsr_push(0xD746);
    axis_move_exit_shim(RichterObjectApplyVelocity(slot));
    jsr_pop();
    place = RD8(OBJ->x_lo[slot]);
    if (place >= 0x7C && place < 0x84) {
        place = RD8(OBJ->y_lo[slot]);
        if (place >= 0x48 && place < 0x58) {
            jsr_push(0xD75F);
            RichterObjectStop(slot);
            jsr_pop();
        }
    }
    if (object_wait(slot, 0xD762)) {
        return slot;
    }
    push8(slot);
    x_shim(KIND14_SCRIPT_SLOT);
    jsr_push(0xD76A);
    sole_slot_exit_shim(StartSoleScriptSlot(KIND14_SCRIPT, KIND14_SCRIPT_SLOT));
    jsr_pop();
    slot = pull8();
    x_shim(slot);
    next = (uint8_t)(slot + 1);
    WR8(OBJ->hitbox_half_w[slot], KIND18_BOX_LONG);
    WR8(OBJ->hitbox_half_h[next], KIND18_BOX_LONG);
    WR8(OBJ->hitbox_half_h[slot], KIND18_BOX_SHORT);
    WR8(OBJ->hitbox_half_w[next], KIND18_BOX_SHORT);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->hitbox_on[next], 1);
    WR8(OBJ->work_n[slot], KIND18_HIT);
    WR8(OBJ->work_n[next], KIND18_HIT);
    WR8(OBJ->anim_timer[slot], KIND18_HOLD);
    INC8(OBJ->state[slot]);
    RichterKind18Pair(slot);
    return slot;
}

/*
 * @routine 01BF:7A0 RichterKind18Hold
 * @run 6E:D7A0
 * WHAT IT DOES: Kind $12 holding in the middle, marked; when its frames run out, Y speed entry 6, $FF frames,
 * the next state.
 * HOW: RichterKind18Mark, SetVelocityYFromTable, RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind18Hold(void)
{
    uint8_t slot = object_ldx_shim();

    jsr_push(0xD7A5);
    RichterKind18Mark(slot);
    jsr_pop();
    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    jsr_push(0xD7B0);
    velocity_y_shim(slot, 6);
    jsr_pop();
    WR8(OBJ->anim_timer[slot], KIND18_RISE);
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BF:7B8 RichterKind18Rise
 * @run 6E:D7B8
 * WHAT IT DOES: Kind $12 rising: when its frames run out, as RichterKind18End; moved, its half paired; past $80
 * frames left, its Y speed $10 less a frame; off the first screen, back on it with a step of $40 across and
 * sound $35 or $36 by bit 7 of the step's sum, paired again; marked.
 * HOW: RichterObjectApplyVelocity, RichterKind18Pair, RichterObjectAddXLow, SoundCommand; runs on into
 * RichterKind18Mark.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind18Rise(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t side, command;
    unsigned sum;
    Sum moved;

    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        RichterKind18End(slot);
        return slot;
    }
    jsr_push(0xD7C2);
    axis_move_exit_shim(RichterObjectApplyVelocity(slot));
    jsr_pop();
    jsr_push(0xD7C5);
    RichterKind18Pair(slot);
    jsr_pop();
    if (RD8(OBJ->anim_timer[slot]) >= KIND18_FALL_AT) {
        sum = 0xF0u + RD8(OBJ->vy_lo[slot]);
        WR8(OBJ->vy_lo[slot], (uint8_t)sum);
        WR8(OBJ->vy_hi[slot], (uint8_t)(0xFF + RD8(OBJ->vy_hi[slot]) + (sum >> 8)));
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        WR8(OBJ->y_hi[slot], 0);
        jsr_push(0xD7EA);
        moved = RichterObjectAddXLow(slot, 0x40);
        jsr_pop();
        side = (uint8_t)(moved.value >> 7);
        y_shim(side);
        command = rd8((uint16_t)(RichterKind18Sounds + side));
        jsr_push(0xD7F5);
        sound_exit(command);
        jsr_pop();
        jsr_push(0xD7F8);
        RichterKind18Pair(slot);
        jsr_pop();
    }
    RichterKind18Mark(slot);
    return slot;
}

/*
 * @routine 01BF:804 RichterKind18Fade
 * @run 6E:D804
 * WHAT IT DOES: Kind $12's end begins: $40 rows of points, the count cleared, unmarked, the next state.
 * HOW: RichterObjectMarkOff; a jump to RichterObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind18Fade(void)
{
    uint8_t slot = object_ldx_shim();

    WR8(OBJ->work_d[slot], KIND18_ROWS);
    WR8(OBJ->work_e[slot], 0);
    jsr_push(0xD811);
    (void)RichterObjectMarkOff(slot);
    jsr_pop();
    (void)RichterObjectNextState(slot);
    return slot;
}

/*
 * @routine 01BF:814 RichterKind18Points
 * @run 6E:D814
 * WHAT IT DOES: Kind $12's end: eleven points from $6C00 to the stage overlay's entry at $8009 each frame, its
 * OBJ_WORK_E in zTemp0F for each and what the stage's code leaves there kept; when its rows run out, both
 * halves emptied.
 * HOW: RichterDeathPointStep; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind18Points(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t count, value;

    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp10, value);
    WR8(ZP->temp09, 0x6C);
    WR8(ZP->temp08, 0);
    count = KIND18_POINTS;
    x_shim(count);
    do {
        value = RD8(ZP->temp10);
        WR8(ZP->temp0f, value);
        death_point_entry_shim(value);
        jsr_push(0xD82C);
        count = RichterDeathPointStep(count);
        jsr_pop();
    } while (count != 0);
    value = RD8(ZP->temp0f);
    slot = object_ldx_shim();
    WR8(OBJ->work_e[slot], value);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return slot;
    }
    x_shim((uint8_t)(slot + 1));
    jsr_push(0xD83F);
    ClearObject((uint8_t)(slot + 1));
    jsr_pop();
    x_shim(slot);
    ClearObject(slot);
    return slot;
}

/*
 * @routine 01BF:6EC RichterKind18Frame
 * @run 6E:D6EC
 * WHAT IT DOES: Kind $12: runs its state's handler.
 * HOW: RichterStateDoubled; the seven words at $D6F2.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind18Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xD6EF);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind18States, index);
    switch (handler) {
    case 0xD700: return RichterKind18Start();
    case 0xD741: return RichterKind18Fly();
    case 0xD7A0: return RichterKind18Hold();
    case 0xD7B8: return RichterKind18Rise();
    case 0xD804: return RichterKind18Fade();
    case 0xD814: return RichterKind18Points();
    default: run_routine(handler); return cpu.x;
    }
}

/*
 * @routine 01C0:06C RichterObjectNegateVelocityY
 * @run 6E:D86C
 * WHAT IT DOES: Turns an object's vertical velocity round.
 * HOW: A tail jump to NegateVelocityY (through its kernel vector).
 * WAITS: no.
 * Entry: the slot (X). Exit: A, N, Z, C and V as NegateVelocityY leaves them.
 */
Sum RichterObjectNegateVelocityY(uint8_t slot)
{
    return NegateVelocityY(slot);
}

enum { KIND19_STEP = 2, FRAME_KIND19 = 0x12, KIND19_FIRST_LINK = 6, KIND19_LINK_END = 0x0E, KIND_LINK = 0x14,
       KIND19_STOPS = 8 };

/*
 * @routine 01C0:094 RichterKind19AtPlayer
 * @run 6E:D894
 * WHAT IT DOES: Kind $13 at the player, offset ($F2, $FB).
 * HOW: RichterObjectAtPlayer.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; no caller reads more.
 */
void RichterKind19AtPlayer(uint8_t slot)
{
    WR8(ZP->temp04, 0xF2);
    WR8(ZP->temp06, 0xFB);
    jsr_push(0xD89F);
    (void)RichterObjectAtPlayer(slot);
    jsr_pop();
}

/*
 * @routine 01C0:07B RichterKind19Start
 * @run 6E:D87B
 * WHAT IT DOES: Kind $13's state 0: once the player's animation reaches step 2, frame $12, sprite set 3, his
 * facing, the next state, at him.
 * HOW: RichterObjectFromPlayer, RichterObjectNextState; runs on into RichterKind19AtPlayer.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind19Start(void)
{
    uint8_t slot = object_ldx_shim();

    if (RD8(OBJ->animation_at[0]) != KIND19_STEP) {
        return slot;
    }
    WR8(OBJ->frame[slot], FRAME_KIND19);
    WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
    jsr_push(0xD891);
    (void)RichterObjectFromPlayer(slot);
    jsr_pop();
    jsr_push(0xD894);
    (void)RichterObjectNextState(slot);
    jsr_pop();
    RichterKind19AtPlayer(slot);
    return slot;
}

/*
 * @routine 01C0:0A0 RichterKind19Hold
 * @run 6E:D8A0
 * WHAT IT DOES: Kind $13 at the player; once his step is 0, X speed entry 5 by facing, frame 0, the next
 * state, and slots 6 to 13 copy its place as links (kind $14) with its facing and sprite flip.
 * HOW: RichterKind19AtPlayer, SetVelocityXFromTable, NegateVelocityXIfFacingLeft, RichterObjectNextState,
 * ClearObjectInYAndCopyPlace.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind19Hold(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t link, value;

    jsr_push(0xD8A5);
    RichterKind19AtPlayer(slot);
    jsr_pop();
    if (RD8(OBJ->substate[0]) != 0) {
        return slot;
    }
    jsr_push(0xD8AF);
    velocity_x_shim(slot, 5);
    jsr_pop();
    jsr_push(0xD8B2);
    negate_if_left_shim(slot);
    jsr_pop();
    WR8(OBJ->frame[slot], 0);
    jsr_push(0xD8B8);
    (void)RichterObjectNextState(slot);
    jsr_pop();
    link = KIND19_FIRST_LINK;
    do {
        y_shim(link);
        jsr_push(0xD8BD);
        abi_ended(clear_in_y_exit_shim(ClearObjectInYAndCopyPlace(slot, link)));
        jsr_pop();
        WR8(OBJ->kind[link], KIND_LINK);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[link], value);
        value = RD8(OBJ->sprite_flip[slot]);
        WR8(OBJ->sprite_flip[link], value);
        link++;
    } while (link != KIND19_LINK_END);
    y_shim(link);
    return slot;
}

/*
 * @routine 01C0:0D8 RichterKind19Fly
 * @run 6E:D8D8
 * WHAT IT DOES: Kind $13 flying: up to 8 times, a stop (OBJ_WORK_L) takes its X speed away; moved with the
 * scroll; its X speed grows by the word at $D8D4 by facing; emptied once it is $20 into a screen beside.
 * HOW: OBJ_WORK_M the stops; RichterObjectScrollAndMove; ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind19Fly(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t index, value, high;
    unsigned sum;

    if (RD8(OBJ->work_m[slot]) < KIND19_STOPS && RD8(OBJ->work_l[slot]) != 0) {
        WR8(OBJ->work_l[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->vx_hi[slot], 0);
        INC8(OBJ->work_m[slot]);
    }
    jsr_push(0xD8F5);
    axis_move_exit_shim(RichterObjectScrollAndMove(slot));
    jsr_pop();
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    y_shim(index);
    value = rd8((uint16_t)(RichterKind19Pulls + index));
    sum = (unsigned)value + RD8(OBJ->vx_lo[slot]);
    WR8(OBJ->vx_lo[slot], (uint8_t)sum);
    value = rd8((uint16_t)(RichterKind19Pulls + 1 + index));
    WR8(OBJ->vx_hi[slot], (uint8_t)(value + RD8(OBJ->vx_hi[slot]) + (sum >> 8)));
    high = RD8(OBJ->x_hi[slot]);
    if (high == 0) {
        return slot;
    }
    if (high & 0x80) {
        if (RD8(OBJ->x_lo[slot]) < 0xE0) {
            ClearObject(slot);
        }
    } else if (RD8(OBJ->x_lo[slot]) >= 0x20) {
        ClearObject(slot);
    }
    return slot;
}

/*
 * @routine 01C0:06F RichterKind19Frame
 * @run 6E:D86F
 * WHAT IT DOES: Kind $13: runs its state's handler.
 * HOW: RichterStateDoubled; the three words at $D875.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
 */
uint8_t RichterKind19Frame(void)
{
    uint16_t handler;
    uint8_t index;

    jsr_push(0xD872);
    index = state_doubled_shim();
    jsr_pop();
    handler = state_handler(RichterKind19States, index);
    switch (handler) {
    case 0xD87B: return RichterKind19Start();
    case 0xD8A0: return RichterKind19Hold();
    case 0xD8D8: return RichterKind19Fly();
    default: run_routine(handler); return cpu.x;
    }
}

enum { KIND20_LEAD = 5, KIND20_HEAD = 6, FRAME_KIND20 = 0x2C, FRAME_KIND20_HEAD = 0x12, SOUND_KIND20 = 0x09,
       KIND20_HIT = 0x0A, KIND20_REACH_MAX = 0x60, KIND20_WIDTH_MAX = 0x18 };

/*
 * @routine 01C0:182 RichterKind20Struck
 * @run 6E:D982
 * WHAT IT DOES: Notes on slot 5's OBJ_WORK_L whether the object that tested this link is striking
 * (OBJ_HITBOX_ON 2 or more), clearing OBJ_HIT_BY_SLOT then.
 * HOW: Stores.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y the slot that hit it; no caller reads more.
 */
void RichterKind20Struck(uint8_t slot)
{
    uint8_t hitter;

    WR8(OBJ->work_l[KIND20_LEAD], 0);
    hitter = RD8(OBJ->hit_by_slot[slot]);
    y_shim(hitter);
    if (RD8(OBJ->hitbox_on[hitter]) >= HITBOX_STRUCK) {
        WR8(OBJ->work_l[KIND20_LEAD], 1);
        WR8(OBJ->hit_by_slot[slot], 0);
    }
}

/*
 * @routine 01C0:198 RichterKind20Swing
 * @run 6E:D998
 * WHAT IT DOES: A link of kind $14 swinging round slot 5: the strike noted; its reach (OBJ_WORK_F-G) grows by
 * $0100 to $6000, its width (OBJ_WORK_H-I) by $40 to $1800; its angle (OBJ_WORK_E) 4 on; placed at slot 5
 * plus the reach by the angle's cosine across and the width by its sine down.
 * HOW: RichterKind20Struck; ScaleByCosine and ScaleBySine (through their kernel vectors), the product's high
 * byte with its sign.
 * WAITS: no.
 * Entry: the slot (X). Exit: X kept; Y 0 after the scales; no caller reads more.
 */
void RichterKind20Swing(uint8_t slot)
{
    uint8_t value, angle;
    unsigned sum;

    jsr_push(0xD99A);
    RichterKind20Struck(slot);
    jsr_pop();
    if (RD8(OBJ->work_g[slot]) < KIND20_REACH_MAX) {
        value = RD8(OBJ->work_f[slot]);
        WR8(OBJ->work_f[slot], value);
        WR8(OBJ->work_g[slot], (uint8_t)(1 + RD8(OBJ->work_g[slot])));
    }
    if (RD8(OBJ->work_i[slot]) < KIND20_WIDTH_MAX) {
        sum = 0x40u + RD8(OBJ->work_h[slot]);
        WR8(OBJ->work_h[slot], (uint8_t)sum);
        WR8(OBJ->work_i[slot], (uint8_t)(RD8(OBJ->work_i[slot]) + (sum >> 8)));
    }
    value = RD8(OBJ->work_d[slot]);
    WR8(OBJ->work_d[slot], value);
    WR8(OBJ->work_e[slot], (uint8_t)(4 + RD8(OBJ->work_e[slot])));
    value = RD8(OBJ->work_h[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    angle = RD8(OBJ->work_e[slot]);
    jsr_push(0xD9EC);
    scale_exit_shim(ScaleByCosine(angle));
    jsr_pop();
    WR8(ZP->temp00, 0);
    if (RD8(ZP->product.hi) & 0x80) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->x_lo[KIND20_LEAD]);
    sum = (unsigned)value + RD8(ZP->product.hi);
    WR8(OBJ->x_lo[slot], (uint8_t)sum);
    value = RD8(OBJ->x_hi[KIND20_LEAD]);
    WR8(OBJ->x_hi[slot], (uint8_t)(value + RD8(ZP->temp00) + (sum >> 8)));
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp01, value);
    angle = RD8(OBJ->work_e[slot]);
    jsr_push(0xDA15);
    scale_exit_shim(ScaleBySine(angle));
    jsr_pop();
    WR8(ZP->temp00, 0);
    if (RD8(ZP->product.hi) & 0x80) {
        DEC8(ZP->temp00);
    }
    value = RD8(OBJ->y_lo[KIND20_LEAD]);
    sum = (unsigned)value + RD8(ZP->product.hi);
    WR8(OBJ->y_lo[slot], (uint8_t)sum);
    value = RD8(OBJ->y_hi[KIND20_LEAD]);
    WR8(OBJ->y_hi[slot], (uint8_t)(value + RD8(ZP->temp00) + (sum >> 8)));
}

/*
 * @routine 01C0:145 RichterKind20Frame
 * @run 6E:D945
 * WHAT IT DOES: Kind $14, a link swinging round slot 5: emptied once slot 5 is empty; at state 0 its angle the
 * byte at $DA2F by slot, frame $2C, sprite set 1, the next state, the head (slot 6) frame $12, sprite set 3
 * and sound 9; hit timer $0A, hitbox on. Then as RichterKind20Swing.
 * HOW: RichterObjectNextState, SoundCommand, a tail jump to RichterObjectHitboxOn; RichterKind20Swing.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
 * caller reads more.
 */
uint8_t RichterKind20Frame(void)
{
    uint8_t slot = object_ldx_shim();
    uint8_t angle;

    if (RD8(OBJ->kind[KIND20_LEAD]) == 0) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->state[slot]) != 0) {
        RichterKind20Swing(slot);
        return slot;
    }
    angle = rd8((uint16_t)(RichterKind20Angles + slot));
    WR8(OBJ->work_e[slot], angle);
    WR8(OBJ->frame[slot], FRAME_KIND20);
    WR8(OBJ->sprite_set[slot], 1);
    jsr_push(0xD967);
    (void)RichterObjectNextState(slot);
    jsr_pop();
    if (slot == KIND20_HEAD) {
        WR8(OBJ->frame[slot], FRAME_KIND20_HEAD);
        WR8(OBJ->sprite_set[slot], SPRITE_SET_COMPANION);
        jsr_push(0xD97A);
        sound_exit(SOUND_KIND20);
        jsr_pop();
    }
    WR8(OBJ->work_n[slot], KIND20_HIT);
    hitbox_on_exit(RichterObjectHitboxOn(slot));
    return slot;
}

/*
 * @routine 01C0:23D RichterObjectSlotLast
 * @run 6E:DA3D
 * WHAT IT DOES: RichterObjectSlot again, kind $15's handler: the same bytes at this address.
 * HOW: RichterObjectSlot's body.
 * WAITS: no.
 * Entry, exit: as RichterObjectSlot.
 */
uint8_t RichterObjectSlotLast(void)
{
    return object_slot_body();
}

void abi_RichterObjectSlotLast(void)
{
    cpu.x = RichterObjectSlotLast();
    abi_nz(cpu.x);
}

/* The wrappers of the object routines. */
void abi_RichterDeathPointStep(void) { (void)RichterDeathPointStep(cpu.x); }
void abi_RichterDeathPointRow(void) { RichterDeathPointRow(cpu.x); }
void abi_RichterDeathFrame(void) { cpu.x = RichterDeathFrame(cpu.x); }
void abi_RichterDeathPieceFrame(void) { cpu.x = RichterDeathPieceFrame(cpu.x); }
void abi_RichterDeathObjects(void) { cpu.x = RichterDeathObjects(); }
void abi_RichterDeathPieceStart(void) { cpu.x = RichterDeathPieceStart(); }
void abi_RichterDeathPieceMove(void)
{
    cpu.x = RichterDeathPieceMove();
    abi_nz((uint8_t)(cpu.x - DEATH_PIECE_LAST));
    abi_flag(P_C, cpu.x >= DEATH_PIECE_LAST);
}
void abi_RichterDeathPieceFly(void) { cpu.x = RichterDeathPieceFly(); }
void abi_RichterDeathPieceFall(void) { cpu.x = RichterDeathPieceFall(); }
void abi_RichterDeathPieceEnd(void) { cpu.x = RichterDeathPieceEnd(); }
void abi_RichterCompanionKind1(void) { cpu.x = RichterCompanionKind1(); }
void abi_RichterCompanionKind3(void) { cpu.x = RichterCompanionKind3(); }
void abi_RichterCompanionAtPlayer(void) { RichterCompanionAtPlayer(cpu.x); }
void abi_RichterCompanionKind4(void) { cpu.x = RichterCompanionKind4(); }
void abi_RichterCompanionByKind(void) { cpu.x = RichterCompanionByKind(cpu.x); }
void abi_RichterCompanions(void) { cpu.x = RichterCompanions(); }
void abi_RichterObjectByKind(void) { cpu.x = RichterObjectByKind(cpu.x); }
void abi_RichterObjects(void) { cpu.x = RichterObjects(); }
void abi_RichterObjectMarkThenFromPlayer(void) { from_player_exit(RichterObjectMarkThenFromPlayer(cpu.x)); }
void abi_RichterWhipSpark(void) { RichterWhipSpark(cpu.x); }
void abi_RichterWhipStrike(void) { RichterWhipStrike(cpu.x); }
void abi_RichterWhipFrame(void) { cpu.x = RichterWhipFrame(); }
void abi_RichterKind22Frame(void) { cpu.x = RichterKind22Frame(); }
void abi_RichterObjectStartAnimation(void)
{
    start_animation_exit_shim(RichterObjectStartAnimation(cpu.x, cpu.a));
}
void abi_RichterObjectFallCapped(void) { fall_capped_exit_shim(RichterObjectFallCapped(cpu.x, cpu.a)); }
void abi_RichterKind2Fly(void) { cpu.x = RichterKind2Fly(cpu.x); }
void abi_RichterKind2Frame(void) { cpu.x = RichterKind2Frame(); }
void abi_RichterKind3Trail(void) { RichterKind3Trail(cpu.x); }
void abi_RichterKind3Count(void) { RichterKind3Count(cpu.x); }
void abi_RichterKind3Move(void) { RichterKind3Move(cpu.x); }
void abi_RichterKind3Out(void) { cpu.x = RichterKind3Out(); }
void abi_RichterKind3Back(void) { cpu.x = RichterKind3Back(); }
void abi_RichterKind3Drop(void) { cpu.x = RichterKind3Drop(); }
void abi_RichterKind3Rise(void) { cpu.x = RichterKind3Rise(); }
void abi_RichterKind3Start(void) { cpu.x = RichterKind3Start(); }
void abi_RichterKind3Frame(void) { cpu.x = RichterKind3Frame(); }
void abi_RichterKind9Frame(void) { cpu.x = RichterKind9Frame(); }
void abi_RichterKind5Throw(void) { RichterKind5Throw(cpu.x); }
void abi_RichterKind5Spread(void) { RichterKind5Spread(cpu.x); }
void abi_RichterKind5Start(void) { cpu.x = RichterKind5Start(); }
void abi_RichterKind5Fly(void) { cpu.x = RichterKind5Fly(); }
void abi_RichterKind5Stuck(void) { cpu.x = RichterKind5Stuck(); }
void abi_RichterObjectFall38(void) { (void)RichterObjectFall38(); }
void abi_RichterKind5Frame(void) { cpu.x = RichterKind5Frame(); }
void abi_RichterKind6Start(void) { cpu.x = RichterKind6Start(); }
void abi_RichterKind6Circle(void) { cpu.x = RichterKind6Circle(); }
void abi_RichterKind6Hold(void) { cpu.x = RichterKind6Hold(); }
void abi_RichterKind6Count(void) { cpu.x = RichterKind6Count(); }
void abi_RichterKind6Wait(void) { cpu.x = RichterKind6Wait(); }
void abi_RichterKind6Gather(void) { cpu.x = RichterKind6Gather(); }
void abi_RichterKind6Fade(void) { cpu.x = RichterKind6Fade(); }
void abi_RichterKind6Frame(void) { cpu.x = RichterKind6Frame(); }
void abi_RichterKind7End(void) { cpu.x = RichterKind7End(cpu.x); }
void abi_RichterKind7Frame(void) { cpu.x = RichterKind7Frame(); }
void abi_RichterClaimKind3Slot(void) { RichterClaimKind3Slot(); }
void abi_RichterObjectProbe(void) { (void)RichterObjectProbe(cpu.x); }
void abi_RichterObjectProbeBelow(void)
{
    cpu.a = RichterObjectProbeBelow(cpu.x, cpu.a);
    abi_nz(cpu.a);
}
void abi_RichterObjectHitAndMove(void) { RichterObjectHitAndMove(cpu.x); }
void abi_RichterKind4LandMarked(void) { RichterKind4LandMarked(cpu.x); }
void abi_RichterKind4Fall(void) { cpu.x = RichterKind4Fall(); }
void abi_RichterKind4Start(void) { cpu.x = RichterKind4Start(); }
void abi_RichterKind4Landed(void) { cpu.x = RichterKind4Landed(); }
void abi_RichterKind4Splash(void) { cpu.x = RichterKind4Splash(); }
void abi_RichterKind4Spawn(void) { RichterKind4Spawn(cpu.x); }
void abi_RichterKind4Burn(void) { cpu.x = RichterKind4Burn(); }
void abi_RichterKind4Drop(void) { cpu.x = RichterKind4Drop(); }
void abi_RichterKind4Frame(void) { cpu.x = RichterKind4Frame(); }
void abi_RichterKind10Frame(void) { cpu.x = RichterKind10Frame(); }
void abi_RichterObjectApplyVelocity(void) { axis_move_exit_shim(RichterObjectApplyVelocity(cpu.x)); }
void abi_RichterObjectScrollAndMove(void) { axis_move_exit_shim(RichterObjectScrollAndMove(cpu.x)); }
void abi_RichterAngleToObject(void) { angle_exit_shim(RichterAngleToObject(cpu.x, cpu.y)); }
void abi_RichterKind11Start(void) { cpu.x = RichterKind11Start(); }
void abi_RichterKind11Move(void) { RichterKind11Move(cpu.x); }
void abi_RichterKind11Fly(void) { cpu.x = RichterKind11Fly(); }
void abi_RichterKind11Frame(void) { cpu.x = RichterKind11Frame(); }
void abi_RichterKind6CircleStart(void) { RichterKind6CircleStart(cpu.x); }
void abi_RichterKind6CircleStep(void) { RichterKind6CircleStep(cpu.x); }
void abi_RichterKind12Start(void) { cpu.x = RichterKind12Start(); }
void abi_RichterKind12Frame(void) { cpu.x = RichterKind12Frame(); }
void abi_RichterKind8Fly(void) { RichterKind8Fly(cpu.x); }
void abi_RichterKind8Frame(void) { cpu.x = RichterKind8Frame(); }
void abi_RichterKind13Pieces(void) { RichterKind13Pieces(); }
void abi_RichterKind13Place(void) { RichterKind13Place(cpu.x); }
void abi_RichterKind13AtPlayer(void) { RichterKind13AtPlayer(cpu.x); }
void abi_RichterKind13Start(void) { cpu.x = RichterKind13Start(); }
void abi_RichterKind13Fly(void) { cpu.x = RichterKind13Fly(); }
void abi_RichterKind13Hold(void) { cpu.x = RichterKind13Hold(); }
void abi_RichterKind13Swing(void) { cpu.x = RichterKind13Swing(); }
void abi_RichterKind13Frame(void) { cpu.x = RichterKind13Frame(); }
void abi_RichterKind14Frame(void) { cpu.x = RichterKind14Frame(); }
void abi_RichterKind15Shot(void) { RichterKind15Shot(cpu.x, cpu.a); }
void abi_RichterKind15Frame(void) { cpu.x = RichterKind15Frame(); }
void abi_RichterFindTarget(void)
{
    uint8_t target;

    abi_flag(P_C, RichterFindTarget(&target));
}
void abi_RichterKind16Start(void) { cpu.x = RichterKind16Start(); }
void abi_RichterKind16Aim(void) { cpu.x = RichterKind16Aim(); }
void abi_RichterKind16Fly(void) { cpu.x = RichterKind16Fly(); }
void abi_RichterKind16Frame(void) { cpu.x = RichterKind16Frame(); }
void abi_RichterKind17Frame(void) { cpu.x = RichterKind17Frame(); }
void abi_RichterKind18Pair(void) { RichterKind18Pair(cpu.x); }
void abi_RichterKind18Mark(void) { RichterKind18Mark(cpu.x); }
void abi_RichterKind18End(void) { RichterKind18End(cpu.x); }
void abi_RichterKind18Start(void) { cpu.x = RichterKind18Start(); }
void abi_RichterKind18Fly(void) { cpu.x = RichterKind18Fly(); }
void abi_RichterKind18Hold(void) { cpu.x = RichterKind18Hold(); }
void abi_RichterKind18Rise(void) { cpu.x = RichterKind18Rise(); }
void abi_RichterKind18Fade(void) { cpu.x = RichterKind18Fade(); }
void abi_RichterKind18Points(void) { cpu.x = RichterKind18Points(); }
void abi_RichterKind18Frame(void) { cpu.x = RichterKind18Frame(); }
void abi_RichterObjectNegateVelocityY(void) { negate_exit_shim(RichterObjectNegateVelocityY(cpu.x)); }
void abi_RichterKind19AtPlayer(void) { RichterKind19AtPlayer(cpu.x); }
void abi_RichterKind19Start(void) { cpu.x = RichterKind19Start(); }
void abi_RichterKind19Hold(void) { cpu.x = RichterKind19Hold(); }
void abi_RichterKind19Fly(void) { cpu.x = RichterKind19Fly(); }
void abi_RichterKind19Frame(void) { cpu.x = RichterKind19Frame(); }
void abi_RichterKind20Struck(void) { RichterKind20Struck(cpu.x); }
void abi_RichterKind20Swing(void) { RichterKind20Swing(cpu.x); }
void abi_RichterKind20Frame(void) { cpu.x = RichterKind20Frame(); }
