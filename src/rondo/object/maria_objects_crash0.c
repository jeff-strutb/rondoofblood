/*
 * Maria's objects (her overlay, bank $6E): kind 13, crash kind 0's object ($0D, the first of MariaCrashKinds' kinds),
 * and kind 21, the pieces it drops. It rises from her at her crash's frame $52 with raster stage 2 (the stage it
 * found kept in PlayerKeptRasterStage), meets her (zFieldD2), hovers, rains pieces into slots 6 to 14 for a while,
 * and leaves upward, putting the raster stage back.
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
    OBJECT_PLAYER = 0, STATE_HIT = 9, CRASH_FRAME_HELD = 0x52, MET = 1, RELEASED = 2, BELOW_SCREEN = 1, ABOVE = 0xFF,
    K13_SCRIPT = 3, K13_RASTER = 2, K13_HALF = 0x20, K13_DY = 0x0C, K13_WORK_N = 0x0D, K13_SPRITE_SET = 1,
    K13_FRAME = 0x23, K13_VY = 8, K13_NEAR = 8, K13_NEAR_SPAN = 0x10, K13_LOW_Y = 0xC0, K13_HOVER_FRAME = 0x22,
    K13_HOVER_VY = 9, K13_HOVER_TIME = 0x20, K13_RAIN_TIME = 0x80, K13_RAIN_SOUND = 0x34, K13_SCRIPT_EVERY = 0x1F,
    K13_LEAVE_VY = 0x0A,
    PIECE_FIRST_SLOT = 6, KIND_PIECE = 0x15, PIECE_SPRITE_SET = 1, PIECE_FRAME = 0x31, PIECE_VX = 4, PIECE_VY = 0x0B,
    PIECE_WORK_N = 0x0B, PIECE_PLACES = 0x0F, PIECE_SLOTS = 9,
    P21_HALF_H = 0x60, P21_HALF_W = 0x70, P21_DY = 0x0C,
    K13_START = 0xD3E6, K13_RISE = 0xD442, K13_HOVER = 0xD498, K13_RAIN = 0xD4C0, K13_LEAVE = 0xD4EC
};

#define MariaCrash0States_TBL MariaCrash0States
#define MariaCrash0PieceFrames_TBL MariaCrash0PieceFrames
#define MariaCrash0PiecePlaces_TBL MariaCrash0PiecePlaces

/* Her hit, or her Y's high byte 1 (below the screen). */
static bool player_gone(void)
{
    return RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT || (uint8_t)(RD8(OBJ->y_hi[OBJECT_PLAYER]) - 1) == 0;
}


/*
 * @routine 01E3:3D3 MariaCrash0Object
 * @run 6E:D3D3
 * WHAT IT DOES: The handler of kind 13, crash kind 0's object: its state's routine from MariaCrash0States (start,
 * rise, hover, rain, leave).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaCrash0Object(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xD3D6, index = MariaStateDoubled().first);
    lo = TBL8(MariaCrash0States, index);
    target = (uint16_t)(lo | (TBL8(MariaCrash0States, index + 1) << 8));
    switch (target) {
    case K13_START:
        return MariaCrash0Start();
    case K13_RISE:
        return MariaCrash0Rise();
    case K13_HOVER:
        return MariaCrash0Hover();
    case K13_RAIN:
        return MariaCrash0Rain();
    case K13_LEAVE:
        return MariaCrash0Leave();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaCrash0Object(void)
{
    cpu.x = MariaCrash0Object();
}


/*
 * @routine 01E3:3E3 MariaCrash0Clear
 * @run 6E:D3E3
 * WHAT IT DOES: Clears crash kind 0's object when she is hit or below the screen before it starts.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaCrash0Clear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaCrash0Clear(void)
{
    MariaCrash0Clear(cpu.x);
}


/*
 * @routine 01E3:3E6 MariaCrash0Start
 * @run 6E:D3E6
 * WHAT IT DOES: State 0 of crash kind 0's object: cleared when she is hit or below the screen; at her crash's frame $52
 * it starts script 3 in slot 3, keeps the raster stage (PlayerKeptRasterStage) and sets stage 2, takes a hitbox $40
 * square at $20 across and $0C down, live, OBJ_WORK_N $0D, her facing and X, sprite set 1, frame $23, Y speed entry 8,
 * and its next state.
 * HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_FRAME; MariaStartScriptSlot3, MariaObjectFromPlayer, MariaSetVelocityYFromTable;
 * the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash0Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;

    if (player_gone()) {
        MariaCrash0Clear(slot);
        return slot;
    }
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != CRASH_FRAME_HELD) {
        return slot;
    }
    JSR_AT(0xD401, MariaStartScriptSlot3(slot, K13_SCRIPT));
    value = RD8(ZP->raster_stage);
    WR8(PVARS->kept_raster_stage, value);
    WR8(ZP->raster_stage, K13_RASTER);
    WR8(OBJ->hitbox_half_h[slot], K13_HALF);
    WR8(OBJ->hitbox_half_w[slot], K13_HALF);
    WR8(OBJ->hitbox_dx[slot], K13_HALF);
    WR8(OBJ->hitbox_dy[slot], K13_DY);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], K13_WORK_N);
    JSR_AT(0xD429, (void)MariaObjectFromPlayer(slot));
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->x_lo[slot], value);
    WR8(OBJ->sprite_set[slot], K13_SPRITE_SET);
    WR8(OBJ->frame[slot], K13_FRAME);
    JSR_AT(0xD43E, (void)MariaSetVelocityYFromTable(slot, K13_VY));
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaCrash0Start(void)
{
    cpu.x = MariaCrash0Start();
}


/*
 * @routine 01E3:442 MariaCrash0Rise
 * @run 6E:D442
 * WHAT IT DOES: State 1 of crash kind 0's object: it moves; released at the meeting (zFieldD2 2), it hovers: frame $22,
 * Y speed entry 9, $20 frames, its next state. Within 8 rows of her on the first screen it marks the meeting; when she
 * is hit or below the screen, or it is not near her, it is cleared once it is high on the screen below (Y under $C0 on
 * screen 1).
 * HOW: MariaObjectApplyVelocity; her OBJ_STATE and OBJ_Y_HI; zFieldD2; the Y difference plus 8 against $10; the tail
 * JMPs to MariaObjectNextState and ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash0Rise(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t y;

    JSR_AT(0xD447, (void)MariaObjectApplyVelocity(slot));
    if (!player_gone()) {
        if (RD8(ZP->fieldd2) == RELEASED) {
            WR8(OBJ->frame[slot], K13_HOVER_FRAME);
            WR8(ZP->fieldd2, 0);
            JSR_AT(0xD490, (void)MariaSetVelocityYFromTable(slot, K13_HOVER_VY));
            WR8(OBJ->anim_timer[slot], K13_HOVER_TIME);
            (void)MariaObjectNextState(slot);
            return slot;
        }
        if (RD8(OBJ->y_hi[slot]) == 0) {
            y = RD8(OBJ->y_lo[slot]);
            if ((uint8_t)(y - RD8(OBJ->y_lo[OBJECT_PLAYER]) + K13_NEAR) < K13_NEAR_SPAN) {
                WR8(ZP->fieldd2, MET);
                return slot;
            }
        }
    }
    if (RD8(OBJ->y_hi[slot]) == BELOW_SCREEN && RD8(OBJ->y_lo[slot]) < K13_LOW_Y) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaCrash0Rise(void)
{
    cpu.x = MariaCrash0Rise();
}


/*
 * @routine 01E3:498 MariaCrash0Hover
 * @run 6E:D498
 * WHAT IT DOES: State 2 of crash kind 0's object: it moves, no higher than the top of the map; when its timer runs
 * out it stops, sets $80 frames of rain with sound $34, and goes to its next state.
 * HOW: MariaObjectApplyVelocity; DEC of OBJ_ANIM_TIMER; MariaObjectStop, SoundCommand, the tail JMP to
 * MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot (the Y its sound pushes is not game state). Exit: X the slot (the result).
 */
uint8_t MariaCrash0Hover(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD49D, (void)MariaObjectApplyVelocity(slot));
    if (RD8(OBJ->y_hi[slot]) == ABOVE) {
        WR8(OBJ->y_lo[slot], 0);
        WR8(OBJ->y_hi[slot], 0);
    }
    if (DEC8(OBJ->anim_timer[slot]) != 0) {
        return slot;
    }
    JSR_AT(0xD4B3, MariaObjectStop(slot));
    WR8(OBJ->anim_timer[slot], K13_RAIN_TIME);
    /* SoundCommand and SoundDriverCommand only push Y and pull it back (and a paired effect's entry pushes it again
     * and drops it): nothing reads its value, so the Y given is not game state (PROCEDURE section 3). */
    JSR_AT(0xD4BD, (void)SoundCommand(K13_RAIN_SOUND, slot, 0));
    (void)MariaObjectNextState(slot);
    return slot;
}

void abi_MariaCrash0Hover(void)
{
    cpu.x = MariaCrash0Hover();
}


/*
 * @routine 01E3:4C0 MariaCrash0Rain
 * @run 6E:D4C0
 * WHAT IT DOES: State 3 of crash kind 0's object: it moves; every $20 frames script 3 starts again; each frame a piece
 * may drop (MariaCrash0Drop). When the rain's timer runs out it rises (Y speed entry $0A), marks the meeting again
 * (zFieldD2 1), shows frame $23 and goes to its next state.
 * HOW: MariaObjectApplyVelocity; DEC of OBJ_ANIM_TIMER and its low five bits; MariaStartScriptSlot3; the JMP to
 * MariaCrash0Drop; the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash0Rain(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD4C5, (void)MariaObjectApplyVelocity(slot));
    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        JSR_AT(0xD4E0, (void)MariaSetVelocityYFromTable(slot, K13_LEAVE_VY));
        WR8(ZP->fieldd2, MET);
        WR8(OBJ->frame[slot], K13_FRAME);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    if ((RD8(OBJ->anim_timer[slot]) & K13_SCRIPT_EVERY) == K13_SCRIPT_EVERY) {
        JSR_AT(0xD4D8, MariaStartScriptSlot3(slot, K13_SCRIPT));
    }
    return MariaCrash0Drop(slot);
}

void abi_MariaCrash0Rain(void)
{
    cpu.x = MariaCrash0Rain();
}


/*
 * @routine 01E3:4EC MariaCrash0Leave
 * @run 6E:D4EC
 * WHAT IT DOES: State 4 of crash kind 0's object: it moves; above the top of the map it puts the raster stage back
 * (PlayerKeptRasterStage) and is cleared.
 * HOW: MariaObjectMove; the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash0Leave(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;

    JSR_AT(0xD4F1, (void)MariaObjectMove(slot));
    if (RD8(OBJ->y_hi[slot]) != ABOVE) {
        return slot;
    }
    value = RD8(PVARS->kept_raster_stage);
    WR8(ZP->raster_stage, value);
    ClearObject(slot);
    return slot;
}

void abi_MariaCrash0Leave(void)
{
    cpu.x = MariaCrash0Leave();
}


/*
 * @routine 01E3:501 MariaCrash0Drop
 * @run 6E:D501
 * WHAT IT DOES: On even frames, drops a piece of kind 21 into the next of slots 6 to 14 (OBJ_PIECE_NEXT) if it is
 * empty: at the place OBJ_PIECE_PLACE picks in MariaCrash0PiecePlaces (Y, and X plus the frame count's low three
 * bits), sprite set 1, frame $31, X speed entry 4 the way it faces, Y speed entry $0B, OBJ_WORK_N $0B. The place
 * steps on through sixteen, the slot through nine.
 * HOW: zWaveCounter; the piece's slot in X by SXY while the object's is in Y and on the stack; the velocity tables and
 * MariaObjectFacingVelocity for the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X (the result) as it came: the PLX gives it back.
 */
uint8_t MariaCrash0Drop(uint8_t slot)
{
    uint8_t piece, place, value;

    if ((RD8(ZP->wave_counter) & 0x01) != 0) {
        return slot;
    }
    piece = (uint8_t)(RD8(OBJ->piece_next[slot]) + PIECE_FIRST_SLOT);
    if (RD8(OBJ->kind[piece]) != 0) {
        return slot;
    }
    WR8(OBJ->kind[piece], KIND_PIECE);
    value = RD8(OBJ->piece_place[slot]);
    push8(slot);
    place = (uint8_t)(value << 2);                        /* SXY: X the piece, Y the slot; then Y the place */
    WR8(OBJ->y_lo[piece], TBL8(MariaCrash0PiecePlaces, place));
    WR8(OBJ->y_hi[piece], TBL8(MariaCrash0PiecePlaces, place + 1));
    WR8(ZP->temp02, TBL8(MariaCrash0PiecePlaces, place + 2));
    WR8(ZP->temp03, TBL8(MariaCrash0PiecePlaces, place + 3));
    value = (uint8_t)(RD8(ZP->wave_counter) & 0x07);
    WR8(OBJ->x_lo[piece], (uint8_t)(value + RD8(ZP->temp02)));
    value = RD8(ZP->temp03);
    WR8(OBJ->x_hi[piece], value);
    WR8(OBJ->sprite_set[piece], PIECE_SPRITE_SET);
    WR8(OBJ->frame[piece], PIECE_FRAME);
    JSR_AT(0xD556, (void)MariaSetVelocityXFromTable(piece, PIECE_VX));
    JSR_AT(0xD559, (void)MariaObjectFacingVelocity(piece));
    JSR_AT(0xD55E, (void)MariaSetVelocityYFromTable(piece, PIECE_VY));
    WR8(OBJ->work_n[piece], PIECE_WORK_N);
    slot = pull8();
    value = (uint8_t)((RD8(OBJ->piece_place[slot]) + 1) & PIECE_PLACES);
    WR8(OBJ->piece_place[slot], value);
    value = (uint8_t)(RD8(OBJ->piece_next[slot]) + 1);
    WR8(OBJ->piece_next[slot], value);
    if (value >= PIECE_SLOTS) {
        WR8(OBJ->piece_next[slot], 0);
    }
    return slot;
}

void abi_MariaCrash0Drop(void)
{
    cpu.x = MariaCrash0Drop(cpu.x);
}


/*
 * @routine 01E3:5C0 MariaCrash0Piece
 * @run 6E:D5C0
 * WHAT IT DOES: The handler of kind 21, a piece crash kind 0's object drops: a hitbox $C0 by $E0 at $70 across and $0C
 * down, its frame by the frame count and its slot's low bit (MariaCrash0PieceFrames); it moves; below the screen it is
 * cleared; its hitbox is live one frame in eight.
 * HOW: The stores, MariaObjectMove, zWaveCounter; INC of OBJ_HITBOX_ON; the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaCrash0Piece(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index;

    WR8(OBJ->hitbox_half_h[slot], P21_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], P21_HALF_W);
    WR8(OBJ->hitbox_dx[slot], P21_HALF_W);
    WR8(OBJ->hitbox_dy[slot], P21_DY);
    index = (uint8_t)(((slot & 0x01) ^ RD8(ZP->wave_counter)) & 0x03);
    WR8(OBJ->frame[slot], TBL8(MariaCrash0PieceFrames, index));
    JSR_AT(0xD5E5, (void)MariaObjectMove(slot));
    if (RD8(OBJ->y_hi[slot]) == BELOW_SCREEN) {
        ClearObject(slot);
        return slot;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    if ((RD8(ZP->wave_counter) & 0x07) == 0) {
        INC8(OBJ->hitbox_on[slot]);
    }
    return slot;
}

void abi_MariaCrash0Piece(void)
{
    cpu.x = MariaCrash0Piece();
}
