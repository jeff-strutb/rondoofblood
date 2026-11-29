/*
 * Maria's objects (her overlay, bank $6E): the objects of her item crashes. MariaCrashStart puts the crash's object in
 * slot 5 with the kind MariaCrashKinds gives the item ($0D to $13); kind $0E (14) is crash kind 1's.
 *
 * zFieldD2 is the meeting of the crash and its object: the object sets it to 1 when it reaches her (within $10 across);
 * her crash phase (MariaCrashSignal) sets it to 2; at 2 the object goes on (MariaObjectFrame24Next clears it).
 *
 * A handler and its state routines read the slot from zRichterObject, as the assembly's LDX does, and return the X
 * they leave, which is all MariaRunObjects reads. The routines reached by a branch take the slot.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, STATE_HIT = 9, CRASH_FRAME_HELD = 0x52, MET = 1, RELEASED = 2, NEAR = 0x10, NEAR_SPAN = 0x20,
    K14_HALF_H = 0x20, K14_HALF_W = 0x10, K14_WORK_N = 0x0D, K14_SPRITE_SET = 1, K14_FRAME = 0x25, K14_VX = 8,
    K14_MIRROR = 0x68,
    K14_START = 0xD286, K14_COME = 0xD307, K14_CROSS = 0xD367, K14_GO = 0xD39A
};

#define MariaCrash1Sides_TBL MariaCrash1Sides
#define MariaCrash1Sounds_TBL MariaCrash1Sounds
#define MariaCrash1States_TBL MariaCrash1States

/* Her hit, or her Y's high byte 1 (below the screen): the tests the start and the coming clear by. */
static bool player_gone(void)
{
    return RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT || (uint8_t)(RD8(OBJ->y_hi[OBJECT_PLAYER]) - 1) == 0;
}

/* On the first screen within $10 across of her: the meeting the coming and the going set zFieldD2 for. */
static bool near_player(uint8_t slot)
{
    uint8_t x;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return false;
    }
    x = RD8(OBJ->x_lo[slot]);
    return (uint8_t)(x - RD8(OBJ->x_lo[OBJECT_PLAYER]) + NEAR) < NEAR_SPAN;
}


/*
 * @routine 01E3:273 MariaCrash1Object
 * @run 6E:D273
 * WHAT IT DOES: The handler of kind 14, crash kind 1's object: its state's routine from MariaCrash1States (start, come
 * to her, cross twice, go).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaCrash1Object(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xD276, index = MariaStateDoubled().first);
    lo = TBL8(MariaCrash1States, index);
    target = (uint16_t)(lo | (TBL8(MariaCrash1States, index + 1) << 8));
    switch (target) {
    case K14_START:
        return MariaCrash1Start();
    case K14_COME:
        return MariaCrash1Come();
    case K14_CROSS:
        return MariaCrash1Cross();
    case K14_GO:
        return MariaCrash1Go();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaCrash1Object(void)
{
    cpu.x = MariaCrash1Object();
}


/*
 * @routine 01E3:283 MariaCrash1Clear
 * @run 6E:D283
 * WHAT IT DOES: Clears crash kind 1's object when she is hit or below the screen.
 * HOW: The tail JMP to ClearObject through the kernel's vector.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaCrash1Clear(uint8_t slot)
{
    ClearObject(slot);
}

void abi_MariaCrash1Clear(void)
{
    MariaCrash1Clear(cpu.x);
}


/*
 * @routine 01E3:286 MariaCrash1Start
 * @run 6E:D286
 * WHAT IT DOES: State 0 of crash kind 1's object: when she is hit or below the screen it is cleared; it waits for her
 * crash's frame $52, then starts script 0 in slot 3, a hitbox $40 by $20, live, OBJ_WORK_N $0D, takes her facing and
 * her Y (kept in OBJ_WORK_D) and her X (kept in OBJ_WORK_E), sprite set 1, frame $25, and enters from the side.
 * HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_FRAME; MariaStartScriptSlot3, MariaObjectFromPlayer; on into MariaCrash1Enter.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash1Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;

    if (player_gone()) {
        MariaCrash1Clear(slot);
        return slot;
    }
    if (RD8(OBJ->frame[OBJECT_PLAYER]) != CRASH_FRAME_HELD) {
        MariaCrash1Wait(slot);
        return slot;
    }
    JSR_AT(0xD2A0, MariaStartScriptSlot3(slot, 0));
    WR8(OBJ->hitbox_half_h[slot], K14_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], K14_HALF_W);
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], K14_WORK_N);
    JSR_AT(0xD2C1, (void)MariaObjectFromPlayer(slot));
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    WR8(OBJ->y_lo[slot], value);
    WR8(OBJ->work_d[slot], value);
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(OBJ->work_e[slot], value);
    WR8(OBJ->sprite_set[slot], K14_SPRITE_SET);
    WR8(OBJ->frame[slot], K14_FRAME);
    MariaCrash1Enter(slot);                               /* on into it */
    return slot;
}

void abi_MariaCrash1Start(void)
{
    cpu.x = MariaCrash1Start();
}


/*
 * @routine 01E3:2DA MariaCrash1Enter
 * @run 6E:D2DA
 * WHAT IT DOES: Crash kind 1's object enters from the side it faces away from: its X at that edge (MariaCrash1Sides),
 * its next state, X speed entry 8 the way it faces, and its sound by the way it moves (MariaCrash1Sounds: $39 right,
 * $38 left).
 * HOW: The facing doubled; MariaObjectNextState, the velocity table, MariaObjectFacingVelocity; bit 7 of the X speed
 * rolled into bit 0; the tail JMP to SoundCommand.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers end their handler after it.
 */
void MariaCrash1Enter(uint8_t slot)
{
    uint8_t side, value;

    side = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->x_lo[slot], TBL8(MariaCrash1Sides, side));
    WR8(OBJ->x_hi[slot], TBL8(MariaCrash1Sides, side + 1));
    JSR_AT(0xD2EE, (void)MariaObjectNextState(slot));
    JSR_AT(0xD2F3, (void)MariaSetVelocityXFromTable(slot, K14_VX));
    JSR_AT(0xD2F6, (void)MariaObjectFacingVelocity(slot));
    value = (uint8_t)(RD8(OBJ->vx_hi[slot]) >> 7);       /* ASL, ROL, AND #1: the sign */
    (void)SoundCommand(TBL8(MariaCrash1Sounds, value), slot, value);
}

void abi_MariaCrash1Enter(void)
{
    MariaCrash1Enter(cpu.x);
}


/*
 * @routine 01E3:304 MariaCrash1Wait
 * @run 6E:D304
 * WHAT IT DOES: Crash kind 1's object waiting for her crash's frame: nothing more this frame.
 * HOW: RTS (the branch from MariaCrash1Start).
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaCrash1Wait(uint8_t slot)
{
    (void)slot;
}

void abi_MariaCrash1Wait(void)
{
    MariaCrash1Wait(cpu.x);
}


/*
 * @routine 01E3:307 MariaCrash1Come
 * @run 6E:D307
 * WHAT IT DOES: State 1 of crash kind 1's object: it moves toward her; when she is hit or below the screen, or it is on
 * another screen or not near her, it is cleared once far off the screen; at the meeting released (zFieldD2 2) it goes
 * on (MariaObjectFrame24Next); within $10 of her, it marks the meeting (zFieldD2 1).
 * HOW: MariaObjectMove; her OBJ_STATE and OBJ_Y_HI; zFieldD2; the X difference plus $10 against $20; a BSR to
 * MariaObjectFarOffScreen and the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash1Come(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    bool far;

    JSR_AT(0xD30C, (void)MariaObjectMove(slot));
    if (!player_gone()) {
        if (RD8(ZP->fieldd2) == RELEASED) {
            MariaObjectFrame24Next(slot);
            return slot;
        }
        if (near_player(slot)) {
            WR8(ZP->fieldd2, MET);
            return slot;
        }
    }
    JSR_AT(0xD339, far = MariaObjectFarOffScreen(slot));
    if (far) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaCrash1Come(void)
{
    cpu.x = MariaCrash1Come();
}


/*
 * @routine 01E3:367 MariaCrash1Cross
 * @run 6E:D367
 * WHAT IT DOES: States 2 and 3 of crash kind 1's object: its frame follows her frame (MariaObjectFrameByPlayerFrame);
 * it moves; once far off the screen it turns: its Y mirrored about $68, its facing the other way, and it enters again
 * (MariaCrash1Enter).
 * HOW: BSRs to MariaObjectFrameByPlayerFrame and MariaObjectFarOffScreen; MariaObjectMove; the JMP to MariaCrash1Enter.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash1Cross(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t value;
    bool far;

    JSR_AT(0xD36B, MariaObjectFrameByPlayerFrame(slot));
    JSR_AT(0xD36E, (void)MariaObjectMove(slot));
    JSR_AT(0xD370, far = MariaObjectFarOffScreen(slot));
    if (!far) {
        return slot;
    }
    value = (uint8_t)(K14_MIRROR - RD8(OBJ->y_lo[slot]) + K14_MIRROR);
    WR8(OBJ->y_lo[slot], value);
    value = (uint8_t)((RD8(OBJ->facing_left[slot]) ^ 0xFF) & 0x01);
    WR8(OBJ->facing_left[slot], value);
    MariaCrash1Enter(slot);
    return slot;
}

void abi_MariaCrash1Cross(void)
{
    cpu.x = MariaCrash1Cross();
}


/*
 * @routine 01E3:39A MariaCrash1Go
 * @run 6E:D39A
 * WHAT IT DOES: State 4 of crash kind 1's object: it moves with frame $25; until the meeting it follows her frame and,
 * within $10 of her on the first screen, marks the meeting (zFieldD2 1) and shows frame $25 again; otherwise it is
 * cleared once far off the screen (MariaCrash1Leave).
 * HOW: MariaObjectMove, BSRs to MariaObjectFrame25 and MariaObjectFrameByPlayerFrame; the X difference plus $10 against
 * $20; on into MariaObjectFrame25, or the branch to MariaCrash1Leave.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaCrash1Go(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xD39F, (void)MariaObjectMove(slot));
    JSR_AT(0xD3A1, MariaObjectFrame25(slot));
    if (RD8(ZP->fieldd2) != 0) {
        MariaCrash1Leave(slot);
        return slot;
    }
    JSR_AT(0xD3A7, MariaObjectFrameByPlayerFrame(slot));
    if (!near_player(slot)) {
        MariaCrash1Leave(slot);
        return slot;
    }
    WR8(ZP->fieldd2, MET);
    MariaObjectFrame25(slot);                             /* on into it */
    return slot;
}

void abi_MariaCrash1Go(void)
{
    cpu.x = MariaCrash1Go();
}


/*
 * @routine 01E3:3C4 MariaCrash1Leave
 * @run 6E:D3C4
 * WHAT IT DOES: Clears crash kind 1's object once it is far off the screen.
 * HOW: MariaObjectFarOffScreen's Z; the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaCrash1Leave(uint8_t slot)
{
    bool far;

    JSR_AT(0xD3C7, far = MariaObjectFarOffScreen(slot));
    if (far) {
        ClearObject(slot);
    }
}

void abi_MariaCrash1Leave(void)
{
    MariaCrash1Leave(cpu.x);
}
