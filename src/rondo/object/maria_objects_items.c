/*
 * Maria's objects (her overlay, bank $6E): item 4's object (kind 4, slot 5), item 7's part (kind 7, which follows
 * the attack's object in its OBJ_WORK_D), and the four pieces of kind 9 in slots 5 to 8.
 *
 * A handler reads its slot from zRichterObject, as the assembly's LDX does, and returns the X it leaves, which is all
 * MariaRunObjects reads.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, SLOT_FIRST_PIECE = 5, SLOT_LAST_PIECE = 8, KIND_PIECE = 9,
    PART_SPRITE_SET = 3, PART_FRAME = 0x13, PART_DOWN = 0x07, PART_HITBOX_DY = 0x06, PART_HALF = 0x08,
    PART_WORK_N = 0x0C,
    ITEM4_HALF_H = 0x10, ITEM4_HALF_W = 0x04, ITEM4_HITBOX_DY = 0x0E, ITEM4_WORK_N = 0x0D, PLAYER_LOW_SCREEN = 1,
    PIECE_TIMER = 0x20, PIECE_FIRST_FRAME = 0x0D, PIECE_SPRITE_SET = 1, PIECE_FALL = 0x38,
    KIND12_FALL_LO = 0x38, KIND12_ANIMATION = 7
};

#define MariaPieceSpeedsX_TBL MariaPieceSpeedsX

Sum RichterObjectSetFall(uint8_t object, uint8_t low, bool carry); /* object/richter_objects.c */


/*
 * @routine 01E1:31D MariaObjectSetFall
 * @run 6E:C31D
 * WHAT IT DOES: RichterObjectSetFall at her address, the same bytes: an object's Y speed low byte A, its high byte
 * plus the carry.
 * HOW: RichterObjectSetFall's body.
 * WAITS: no.
 * Entry: A the Y speed's new low byte, C the carry into its high byte, X the object. Exit: X kept; its one caller
 * (MariaObjectKind9) reads nothing else.
 */
void MariaObjectSetFall(uint8_t object, uint8_t low, bool carry)
{
    (void)RichterObjectSetFall(object, low, carry);
}

void abi_MariaObjectSetFall(void)
{
    MariaObjectSetFall(cpu.x, cpu.a, (cpu.p & P_C) != 0);
}


/*
 * @routine 01E2:497 MariaItem7Part
 * @run 6E:CC97
 * WHAT IT DOES: The handler of kind 7, item 7's part: while the attack's object in its OBJ_WORK_D is out, sits 7 rows
 * below it, as it faces and flips, sprite set 3 frame $13, an 8 by 8 hitbox 6 down, live, OBJ_WORK_N $0C. When the
 * attack's object is gone it makes sure her kind-3 companion is out (MariaClaimKind3Slot) and is cleared. With
 * PlayerKind7Caught set it is cleared at once, and zField93 (the item in hand) with it; PlayerKind7Caught is cleared.
 * HOW: The attack's slot in Y; the copies; MariaClaimKind3Slot; the tail JMPs to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaItem7Part(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t attack = RD8(OBJ->work_d[slot]);
    uint8_t value;
    Sum s;

    if (RD8_IDX(COL(OBJ->kind), attack) == 0) {
        if (RD8(PVARS2->kind7_caught) == 0) {
            JSR_AT(0xCCFB, MariaClaimKind3Slot(slot));
            WR8(PVARS2->kind7_caught, 0);
            ClearObject(slot);
            return slot;
        }
        WR8(PVARS2->kind7_caught, 0);
        WR8(ZP->field93, 0);
        ClearObject(slot);
        return slot;
    }
    WR8(OBJ->sprite_set[slot], PART_SPRITE_SET);
    WR8(OBJ->frame[slot], PART_FRAME);
    value = RD8_IDX(COL(OBJ->x_lo), attack);
    WR8(OBJ->x_lo[slot], value);
    value = RD8_IDX(COL(OBJ->x_hi), attack);
    WR8(OBJ->x_hi[slot], value);
    value = RD8_IDX(COL(OBJ->y_lo), attack);
    s = add_bytes(value, PART_DOWN, false);
    WR8(OBJ->y_lo[slot], s.value);
    value = RD8_IDX(COL(OBJ->y_hi), attack);
    WR8(OBJ->y_hi[slot], add_bytes(value, 0, s.carry).value);
    value = RD8_IDX(COL(OBJ->sprite_flip), attack);
    WR8(OBJ->sprite_flip[slot], value);
    value = RD8_IDX(COL(OBJ->facing_left), attack);
    WR8(OBJ->facing_left[slot], value);
    WR8(OBJ->hitbox_dy[slot], PART_HITBOX_DY);
    WR8(OBJ->hitbox_half_h[slot], PART_HALF);
    WR8(OBJ->hitbox_half_w[slot], PART_HALF);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], PART_WORK_N);
    if (RD8(PVARS2->kind7_caught) != 0) {
        WR8(PVARS2->kind7_caught, 0);
        WR8(ZP->field93, 0);
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaItem7Part(void)
{
    cpu.x = MariaItem7Part();
}


/*
 * @routine 01E2:509 MariaItem4Object
 * @run 6E:CD09
 * WHAT IT DOES: The handler of kind 4, item 4's object: where she is, with a hitbox $10 high, 4 wide and $0E down,
 * OBJ_WORK_N $0D; cleared once her Y's high byte is 1 (she is below the first screen).
 * HOW: The tail JMPs to MariaObjectAtPlayerPlace and ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaItem4Object(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    if ((uint8_t)(RD8(OBJ->y_hi[OBJECT_PLAYER]) - 1) == 0) {
        ClearObject(slot);
        return slot;
    }
    WR8(OBJ->hitbox_half_h[slot], ITEM4_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], ITEM4_HALF_W);
    WR8(OBJ->hitbox_dy[slot], ITEM4_HITBOX_DY);
    WR8(OBJ->work_n[slot], ITEM4_WORK_N);
    MariaObjectAtPlayerPlace(slot);
    return slot;
}

void abi_MariaItem4Object(void)
{
    cpu.x = MariaItem4Object();
}


/*
 * @routine 01E2:52B MariaObjectKind9
 * @run 6E:CD2B
 * WHAT IT DOES: The handler of kind 9, four pieces in slots 5 to 8. State 0: the piece in slot 5 makes slots 6 to 8
 * pieces too; each starts where she is, from her, facing right, with its X speed by slot (MariaPieceSpeedsX), the
 * even slots also Y speed entry 0, its animation timer $20, frame $0D on by slot, sprite set 1, state 1. State 1:
 * moves, falls by $38 a frame, and is cleared when its timer runs out.
 * HOW: ClearObject for the new slots; MariaObjectFromPlayer, MariaObjectAtPlayerPlace, MariaSetVelocityYFromTable;
 * MariaObjectMove, MariaObjectSetFall; the tail JMPs to MariaObjectNextState and ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaObjectKind9(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t piece, index, value;
    Sum s;

    if (RD8(OBJ->state[slot]) != 0) {
        JSR_AT(0xCD84, (void)MariaObjectMove(slot));
        value = RD8(OBJ->vy_lo[slot]);
        s = add_bytes(value, PIECE_FALL, false);
        JSR_AT(0xCD8D, MariaObjectSetFall(slot, s.value, s.carry));
        if (DEC8(OBJ->hurt_timer[slot]) == 0) {
            ClearObject(slot);
        }
        return slot;
    }
    if (slot == SLOT_FIRST_PIECE) {
        push8(slot);
        piece = slot;
        do {
            piece++;
            JSR_AT(0xCD3B, ClearObject(piece));
            WR8(OBJ->kind[piece], KIND_PIECE);
        } while (piece != SLOT_LAST_PIECE);
        slot = pull8();
    }
    JSR_AT(0xCD48, (void)MariaObjectFromPlayer(slot));
    WR8(OBJ->facing_left[slot], 0);
    JSR_AT(0xCD4E, MariaObjectAtPlayerPlace(slot));
    index = (uint8_t)((slot - SLOT_FIRST_PIECE) << 1);
    WR8(OBJ->vx_lo[slot], TBL8(MariaPieceSpeedsX, index));
    WR8(OBJ->vx_hi[slot], TBL8(MariaPieceSpeedsX, index + 1));
    if ((slot & 0x01) == 0) {
        JSR_AT(0xCD6A, (void)MariaSetVelocityYFromTable(slot, 0));
    }
    WR8(OBJ->hurt_timer[slot], PIECE_TIMER);
    WR8(OBJ->frame[slot], (uint8_t)(slot - SLOT_FIRST_PIECE + PIECE_FIRST_FRAME));
    WR8(OBJ->sprite_set[slot], PIECE_SPRITE_SET);
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaObjectKind9(void)
{
    cpu.x = MariaObjectKind9();
}


/*
 * @routine 01E2:59E MariaObjectClearAfterSpeeds
 * @run 6E:CD9E
 * WHAT IT DOES: Empties the object's slot. Nothing is known to reach it: it sits after MariaPieceSpeedsX and no call,
 * jump or table found goes to it.
 * HOW: The tail JMP to ClearObject (the kernel's vector at $4054).
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaObjectClearAfterSpeeds(uint8_t object)
{
    ClearObject(object);
}

void abi_MariaObjectClearAfterSpeeds(void)
{
    MariaObjectClearAfterSpeeds(cpu.x);
}


/*
 * @routine 01E2:5A1 MariaObjectFallStart7
 * @run 6E:CDA1
 * WHAT IT DOES: An object falls by $0038 a frame, with animation 7 and its next state.
 * HOW: The stores, then the tail JMP to MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its one caller (MariaItem4ExtraStart) reaches it by a tail JMP that ends the
 * handler.
 */
void MariaObjectFallStart7(uint8_t object)
{
    WR8(OBJ->fall_lo[object], KIND12_FALL_LO);
    WR8(OBJ->fall_hi[object], 0);
    MariaObjectStartAnimation(object, KIND12_ANIMATION);
}

void abi_MariaObjectFallStart7(void)
{
    MariaObjectFallStart7(cpu.x);
}
