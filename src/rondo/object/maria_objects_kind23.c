/*
 * Maria's objects (her overlay, bank $6E): kinds 17, 23 and 24. Kind 17 rides with her frames $50 to $52 and, at
 * $52, starts kind 23 in slots 6 to 14; kind 23 flies out by its slot's speeds and is held, then thrown; kind 24
 * flies out by its slot's speeds and animates until it ends.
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
    OBJECT_PLAYER = 0, STATE_HIT = 9,
    K17_FRAME_AT = 0x50, K17_HOLD_A = 0x51, K17_SPAWN_AT = 0x52, K17_FRAME = 0x2D, K17_DX = 9, K17_DY = 0xEF,
    K17_HELD_DX = 7, K17_HELD_DY = 0xE9, K17_SPAWN_KIND = 0x17, K17_SLOTS = 9, K17_SPAWN_FRAME = 0x30,
    K23_FIRST = 6, K23_FALL_LO = 6, K23_LAST_INDEX = 8, K23_ATTR = 0x85, K23_HELD_FRAME = 0x52, K23_VX_ENTRY = 0,
    K23_VY_ENTRY = 0x10, K23_THROWN_FALL_LO = 0xF0, K23_THROWN_FALL_HI = 0xFF, EDGE_LEFT = 0x10, EDGE_RIGHT = 0xF0,
    K24_FIRST = 0x0B, K24_DX = 0xFC, K24_DY = 0x17, K24_FALL_LO = 0x22, K24_ANIMATION = 0x14
};

#define MariaKind23SpeedsYLo_TBL MariaKind23SpeedsYLo
#define MariaKind23SpeedsYHi_TBL MariaKind23SpeedsYHi
#define MariaKind23SpeedsXLo_TBL MariaKind23SpeedsXLo
#define MariaKind23SpeedsXHi_TBL MariaKind23SpeedsXHi
#define MariaKind24Speeds_TBL MariaKind24Speeds

/* Kind 17 at its place beside her: the offsets to zTemp04 and zTemp06, MariaObjectAtPlayer with the frame ret. */
static void k17_at_player(uint8_t slot, uint8_t dx, uint8_t dy, uint16_t ret)
{
    WR8(ZP->temp04, dx);
    WR8(ZP->temp06, dy);
    JSR_AT(ret, (void)MariaObjectAtPlayer(slot));
}


/*
 * @routine 01E4:3DD MariaKind17
 * @run 6E:DBDD
 * WHAT IT DOES: The handler of kind 17. State 0: cleared when she is hit; at her frame $50 its next state, sprite set
 * 1, frame $2D, her flip and facing, her place plus (9, -$11). After: at her frame $50 the same place; at $51 her place
 * plus (7, -$17); at $52 the first time slots 6 to 14 become kind $17 at its place, then frame $30 and that place; at
 * any other frame it is cleared.
 * HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectNextState, MariaObjectFromPlayer, MariaObjectAtPlayer; OBJ_WORK_D as the
 * spawn's flag; ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind17(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t frame, value, i;

    if (RD8(OBJ->state[slot]) == 0) {
        if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
            ClearObject(slot);
            return slot;
        }
        if (RD8(OBJ->frame[OBJECT_PLAYER]) != K17_FRAME_AT) {
            return slot;
        }
        JSR_AT(0xDBF9, (void)MariaObjectNextState(slot));
        WR8(OBJ->sprite_set[slot], 1);
        WR8(OBJ->frame[slot], K17_FRAME);
        JSR_AT(0xDC06, (void)MariaObjectFromPlayer(slot));
        k17_at_player(slot, K17_DX, K17_DY, 0xDC11);
        return slot;
    }
    frame = RD8(OBJ->frame[OBJECT_PLAYER]);
    if (frame == K17_FRAME_AT) {
        JSR_AT(0xDC06, (void)MariaObjectFromPlayer(slot));
        k17_at_player(slot, K17_DX, K17_DY, 0xDC11);
        return slot;
    }
    if (frame == K17_HOLD_A) {
        k17_at_player(slot, K17_HELD_DX, K17_HELD_DY, 0xDC2F);
        (void)MariaObjectFromPlayer(slot);
        return slot;
    }
    if (frame != K17_SPAWN_AT) {
        ClearObject(slot);
        return slot;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        for (i = 0; i != K17_SLOTS; i++) {
            WR8(OBJ->kind[K23_FIRST + i], K17_SPAWN_KIND);
            value = RD8(OBJ->y_lo[slot]);
            WR8(OBJ->y_lo[K23_FIRST + i], value);
            value = RD8(OBJ->x_lo[slot]);
            WR8(OBJ->x_lo[K23_FIRST + i], value);
        }
        INC8(OBJ->work_d[slot]);
    }
    WR8(OBJ->frame[slot], K17_SPAWN_FRAME);
    k17_at_player(slot, K17_HELD_DX, K17_HELD_DY, 0xDC61);
    (void)MariaObjectFromPlayer(slot);
    return slot;
}

void abi_MariaKind17(void)
{
    cpu.x = MariaKind17();
}


/*
 * @routine 01E4:464 MariaKind23
 * @run 6E:DC64
 * WHAT IT DOES: The handler of kind 23. State 0: her flip and facing, a fall of $0006 a frame, its speeds by slot
 * (MariaKind23SpeedsY and X), slot 14 with sprite attribute $85, then its hitbox as item 6's pieces have it. State 1:
 * its animation, move and fall; once her frame is past $52, no Y speed, X speed entry 0 and Y entry $10 the way it
 * faces, a fall of $FFF0, and its next state. Later: the same, and cleared once on the next screen between $10 and $F0.
 * HOW: MariaObjectFromPlayer, the tables by slot less 6, the tail JMP to MariaItem6PieceHitbox; MariaObjectAnimationTick,
 * MariaObjectMove, MariaObjectFallCapped; MariaObjectStopY, the velocity tables, MariaObjectFacingVelocity,
 * MariaObjectNextState; ClearObject by the tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind23(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t state = RD8(OBJ->state[slot]);
    uint8_t index, x;

    if (state == 0) {
        JSR_AT(0xDC6E, (void)MariaObjectFromPlayer(slot));
        index = (uint8_t)(slot - K23_FIRST);
        WR8(OBJ->fall_lo[slot], K23_FALL_LO);
        WR8(OBJ->fall_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], TBL8(MariaKind23SpeedsYLo, index));
        WR8(OBJ->vy_hi[slot], TBL8(MariaKind23SpeedsYHi, index));
        WR8(OBJ->vx_lo[slot], TBL8(MariaKind23SpeedsXLo, index));
        WR8(OBJ->vx_hi[slot], TBL8(MariaKind23SpeedsXHi, index));
        if (index == K23_LAST_INDEX) {
            WR8(OBJ->sprite_attr[slot], K23_ATTR);
        }
        MariaItem6PieceHitbox(slot);
        return slot;
    }
    if (state == 1) {
        JSR_AT(0xDCA7, (void)MariaObjectAnimationTick(slot));
        JSR_AT(0xDCAA, (void)MariaObjectMove(slot));
        JSR_AT(0xDCAD, (void)MariaObjectFallCapped(slot));
        if (RD8(OBJ->frame[OBJECT_PLAYER]) == K23_HELD_FRAME) {
            return slot;
        }
        JSR_AT(0xDCB8, MariaObjectStopY(slot));
        JSR_AT(0xDCBD, (void)MariaSetVelocityXFromTable(slot, K23_VX_ENTRY));
        JSR_AT(0xDCC0, (void)MariaObjectFacingVelocity(slot));
        JSR_AT(0xDCC5, (void)MariaSetVelocityYFromTable(slot, K23_VY_ENTRY));
        WR8(OBJ->fall_lo[slot], K23_THROWN_FALL_LO);
        WR8(OBJ->fall_hi[slot], K23_THROWN_FALL_HI);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xDCD5, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xDCD8, (void)MariaObjectMove(slot));
    JSR_AT(0xDCDB, (void)MariaObjectFallCapped(slot));
    if (RD8(OBJ->x_hi[slot]) != 0) {
        x = RD8(OBJ->x_lo[slot]);
        if (x >= EDGE_LEFT && x < EDGE_RIGHT) {
            ClearObject(slot);
        }
    }
    return slot;
}

void abi_MariaKind23(void)
{
    cpu.x = MariaKind23();
}


/*
 * @routine 01E4:513 MariaKind24
 * @run 6E:DD13
 * WHAT IT DOES: The handler of kind 24. State 0: her flip and facing, her place plus (-4, $17), its speeds by slot
 * (MariaKind24Speeds) turned the way it faces, a fall of $0022 a frame, animation $14, and its animation's timer
 * lengthened by its slot less 11. After: it falls and moves, and is cleared when its animation has stopped.
 * HOW: MariaObjectFromPlayer, MariaObjectAtPlayer, the table by slot less 11 times four, MariaObjectFacingVelocity,
 * MariaObjectStartAnimation; MariaObjectFallCapped, MariaObjectMove, MariaObjectAnimationRunning's Z, ClearObject by the
 * tail JMP.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaKind24(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index, value;
    AnimationStep running;

    if (RD8(OBJ->state[slot]) != 0) {
        JSR_AT(0xDD68, (void)MariaObjectFallCapped(slot));
        JSR_AT(0xDD6B, (void)MariaObjectMove(slot));
        JSR_AT(0xDD6E, running = MariaObjectAnimationRunning(slot));
        if (animation_z(running)) {
            ClearObject(slot);
        }
        return slot;
    }
    JSR_AT(0xDD1D, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, K24_DX);
    WR8(ZP->temp06, K24_DY);
    JSR_AT(0xDD28, (void)MariaObjectAtPlayer(slot));
    index = (uint8_t)((slot - K24_FIRST) << 2);
    WR8(OBJ->vx_lo[slot], TBL8(MariaKind24Speeds, index));
    WR8(OBJ->vx_hi[slot], TBL8(MariaKind24Speeds, index + 1));
    WR8(OBJ->vy_lo[slot], TBL8(MariaKind24Speeds, index + 2));
    WR8(OBJ->vy_hi[slot], TBL8(MariaKind24Speeds, index + 3));
    JSR_AT(0xDD4A, (void)MariaObjectFacingVelocity(slot));
    WR8(OBJ->fall_lo[slot], K24_FALL_LO);
    WR8(OBJ->fall_hi[slot], 0);
    JSR_AT(0xDD59, MariaObjectStartAnimation(slot, K24_ANIMATION));
    value = RD8(OBJ->hurt_timer[slot]);
    WR8(OBJ->hurt_timer[slot], (uint8_t)(slot - K24_FIRST + value));
    return slot;
}

void abi_MariaKind24(void)
{
    cpu.x = MariaKind24();
}
