/*
 * Maria's objects (her overlay, bank $6E): the frame's run of them, her companions in slots 1 and 2 and then every
 * object of slots 3 to 15 by its kind (MariaObjectHandlers, 25 kinds); and two pieces of her object code that nothing
 * is known to reach.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, SLOT_FIRST_OBJECT = 3, SLOT_END = 0x10,
    KIND_NONE = 0xC703, KIND_1 = 0xC76D, KIND_2 = 0xC94B, KIND_3 = 0xCF3B, KIND_4 = 0xCD09, KIND_5 = 0xC8DF,
    KIND_6 = 0xD00A, KIND_7 = 0xCC97, KIND_8 = 0xD182, KIND_9 = 0xCD2B, KIND_10 = 0xCE71, KIND_11 = 0xD9B3,
    KIND_12 = 0xCDB0, KIND_13 = 0xD3D3, KIND_14 = 0xD273, KIND_15 = 0xD77D, KIND_16 = 0xD5FD, KIND_17 = 0xDBDD,
    KIND_18 = 0xDA25, KIND_19 = 0xDA7D, KIND_20 = 0xD107, KIND_21 = 0xD5C0, KIND_22 = 0xD71B, KIND_23 = 0xDC64,
    KIND_24 = 0xDD13
};

#define MariaObjectHandlers_TBL MariaObjectHandlers


/*
 * @routine 01E1:731 MariaRunObjectSlot
 * @run 6E:C731
 * WHAT IT DOES: Runs one object: zRichterObject its slot, then its kind's handler from MariaObjectHandlers (kind 0
 * ends at once).
 * HOW: OBJ_KIND doubled, the JMP (table,X).
 * WAITS: no.
 * Entry: X the slot. Exit: X (the result) as the handler leaves it, which MariaRunObjects steps on.
 */
uint8_t MariaRunObjectSlot(uint8_t slot)
{
    uint8_t doubled, lo;
    uint16_t target;

    WR8(ZP->richter_object, slot);
    doubled = (uint8_t)(RD8(OBJ->kind[slot]) << 1);
    lo = TBL8(MariaObjectHandlers, doubled);
    target = (uint16_t)(lo | (TBL8(MariaObjectHandlers, doubled + 1) << 8));
    switch (target) {
    case KIND_NONE:
        return MariaObjectSlot();
    case KIND_1:
        return MariaAttackObject();
    case KIND_2:
        return MariaKind2();
    case KIND_3:
        return MariaItem3();
    case KIND_4:
        return MariaItem4Object();
    case KIND_5:
        return MariaItem5();
    case KIND_6:
        return MariaItem6();
    case KIND_7:
        return MariaItem7Part();
    case KIND_8:
        return MariaItem8();
    case KIND_9:
        return MariaObjectKind9();
    case KIND_10:
        return MariaSequenceObject();
    case KIND_11:
        return MariaKind11();
    case KIND_12:
        return MariaItem4Extra();
    case KIND_13:
        return MariaCrash0Object();
    case KIND_14:
        return MariaCrash1Object();
    case KIND_15:
        return MariaKind15();
    case KIND_16:
        return MariaKind16();
    case KIND_17:
        return MariaKind17();
    case KIND_18:
        return MariaKind18();
    case KIND_19:
        return MariaKind19();
    case KIND_20:
        return MariaItem6Piece();
    case KIND_21:
        return MariaCrash0Piece();
    case KIND_22:
        return MariaKind22();
    case KIND_23:
        return MariaKind23();
    case KIND_24:
        return MariaKind24();
    default:
        cpu.x = doubled;                                 /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaRunObjectSlot(void)
{
    cpu.x = MariaRunObjectSlot(cpu.x);
}


/*
 * @routine 01E1:724 MariaRunObjects
 * @run 6E:C724
 * WHAT IT DOES: A frame of her objects: her companions in slots 1 and 2, then the objects of slots 3 to 15.
 * HOW: MariaRunCompanions; a BSR to MariaRunObjectSlot for each slot, X as the handler left it, one up, until $10.
 * WAITS: no.
 * Entry: nothing. Exit: X $10. Its callers (the stage programs, through PlayerProgramObjects and
 * PlayerProgramDeathObjects, and MariaDeathObjects) read nothing it leaves: every path from each of them writes A, Y
 * and V before it reads them, and the run's X is reloaded.
 */
void MariaRunObjects(void)
{
    uint8_t slot;

    JSR_AT(0xC727, MariaRunCompanions());
    slot = SLOT_FIRST_OBJECT;
    do {
        JSR_AT(0xC72B, slot = MariaRunObjectSlot(slot));
        slot++;
    } while (slot != SLOT_END);
}

void abi_MariaRunObjects(void)
{
    MariaRunObjects();
    cpu.x = SLOT_END;
}

/* ------------------------------------------------------------------------------------------------ unreached */


/*
 * @routine 01E1:385 MariaObjectMarkFromPlayer
 * @run 6E:C385
 * WHAT IT DOES: Marks an object on (sprite attribute bit 4), then gives it her flip and facing. Nothing is known to
 * reach it: the code map follows no path into $C385.
 * HOW: A BSR to MariaObjectMarkOn, then on into MariaObjectFromPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaObjectMarkFromPlayer(uint8_t object)
{
    JSR_AT(0xC387, (void)MariaObjectMarkOn(object));
    (void)MariaObjectFromPlayer(object);
}

void abi_MariaObjectMarkFromPlayer(void)
{
    MariaObjectMarkFromPlayer(cpu.x);
}


/*
 * @routine 01E1:558 MariaObjectAddPlayerHitbox
 * @run 6E:C558
 * WHAT IT DOES: Moves an object by her hitbox's offsets: her OBJ_HITBOX_DX added to its X and her OBJ_HITBOX_DY to its
 * Y, each sign-extended to 16 bits. Nothing is known to reach it: the code map follows no path into $C558.
 * HOW: zTemp00 the high byte ($FF for a negative offset), the 16-bit adds.
 * WAITS: no.
 * Entry: X the object. Exit: X and Y kept.
 */
void MariaObjectAddPlayerHitbox(uint8_t object)
{
    uint8_t value;
    Sum s;

    WR8(ZP->temp00, 0);
    value = RD8(OBJ->hitbox_dx[OBJECT_PLAYER]);
    if (value & 0x80) {
        DEC8(ZP->temp00);
    }
    s = add_bytes(value, RD8(OBJ->x_lo[object]), false);
    WR8(OBJ->x_lo[object], s.value);
    value = RD8(ZP->temp00);
    WR8(OBJ->x_hi[object], add_bytes(value, RD8(OBJ->x_hi[object]), s.carry).value);
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->hitbox_dy[OBJECT_PLAYER]);
    if (value & 0x80) {
        DEC8(ZP->temp00);
    }
    s = add_bytes(value, RD8(OBJ->y_lo[object]), false);
    WR8(OBJ->y_lo[object], s.value);
    value = RD8(ZP->temp00);
    WR8(OBJ->y_hi[object], add_bytes(value, RD8(OBJ->y_hi[object]), s.carry).value);
}

void abi_MariaObjectAddPlayerHitbox(void)
{
    MariaObjectAddPlayerHitbox(cpu.x);
}
