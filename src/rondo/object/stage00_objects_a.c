/*
 * Stage 00's last objects: the gate and boss dispatchers and the fly-in at 025B.
 */
#include "stage_obj_ops.h"
#include "stage_regs.h"
#include "stage00_objects_a.h"
#include "calls_b.h"

enum {
    STAGE_GATE_HANDLERS = 0x99CD, STAGE_GATE_NOTHING = 0x99EA,    /* a handler per state; the RTS ending StageGateShow */
    FLY_IN_X = 0xB44E, FLY_IN_Y = 0xB453, FLY_IN_X_HI = 0xB458, FLY_IN_Y_HI = 0xB45D,
    FLY_IN_VX = 0xB462, FLY_IN_VY = 0xB467, FLY_IN_FRAMES = 0xB46C,
    FLY_IN_PLACE = 0, FLY_FLYING, FLY_WAIT, FLY_SECOND_SCRIPT, FLY_THIRD_SCRIPT,
    FLY_IN_FIRST_FRAME = 0x1E, FLY_ANNOUNCER = 0x04, PAD_RUN = 0x08, FADE_CD = 0x0C
};

bool HoldByWorkD025B(uint8_t slot);
bool HoldByWorkE025B(uint8_t slot);

/* PLA, PLA: the caller's return address is taken off the stack, so the RTS goes back to the caller's caller. */
static void drop_return(void)
{
    (void)pull8();
    (void)pull8();
}

/* A script in slot 5 with the object's slot kept on the stack. */
static void script_in_slot5(uint8_t (*start)(uint8_t, uint8_t), uint8_t slot, uint8_t script, uint16_t ret)
{
    push8(slot);
    jsr_push(ret);
    (void)start(script, 0x05);
    jsr_pop();
    (void)pull8();
}

/*
 * @routine 0250:1BB StageGateByState
 * @run 6B:99BB
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $99CD.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void StageGateByState(uint8_t slot)
{
    StageGateByStateAt(slot, STAGE_GATE_HANDLERS, STAGE_GATE_NOTHING);
}

/* StageGateByState's body, with a build's handler table and the address of its handler that only returns. */
void StageGateByStateAt(uint8_t slot, uint16_t handlers, uint16_t nothing)
{
    uint8_t state, offset, lo, hi;
    uint16_t handler;

    state = RD8(OBJ->state[slot]);
    offset = (uint8_t)(state << 1);
    lo = rd8((uint16_t)(handlers + offset));
    WR8(ZP->temp00, lo);
    hi = rd8((uint16_t)(handlers + 1 + offset));
    WR8(ZP->temp01, hi);
    handler = (uint16_t)(lo | (hi << 8));
    if (handler != nothing) {
        /* the handler is entered with X the object, Y the doubled state, A the address's high byte */
        cpu.x = slot;
        cpu.y = offset;
        cpu.a = hi;
        abi_nz(hi);
        abi_flag(P_C, (state & 0x80) != 0);
        run_routine(handler);
    }
}

void abi_StageGateByState(void)
{
    StageGateByState(cpu.x);
}

/*
 * @routine 025A:6FC ByState025AAEFC
 * @run 70:AEFC
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $AF0E.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void ByState025AAEFC(uint8_t slot)
{
    jump_by_state(slot, 0xAF0E);
}

void abi_ByState025AAEFC(void)
{
    ByState025AAEFC(cpu.x);
}

/*
 * @routine 025B:36F FlyInAndAnnounce025B
 * @run 70:B36F
 * WHAT IT DOES: Pieces flying in to their places with the fade held: after the flight, number 4 starts script $82, then $81..$83 in turn by state, and the last wait sets sub-step 3 and zField8C $83.
 * HOW: Tables by the argument; the holds drop out of this routine ($B441, $B446) until their counts end.
 * WAITS: no.
 * Entry: X the object. Exit: no caller reads a register (it ends an object's handler).
 */
void FlyInAndAnnounce025B(uint8_t slot)
{
    uint8_t state, arg;
    bool carry;
    uint8_t nz;

    cpu.x = slot;                                       /* the resident routine takes the object in X */
    call_routine(0xB372, 0xAF22);
    slot = cpu.x;
    WR8(ZP->fade_active, 0x01);
    state = RD8(OBJ->state[slot]);
    if (state == FLY_IN_PLACE) {
        jsr_push(0xB37E);
        (void)LoadObjectRecord(slot, &nz, &carry);
        jsr_pop();
        arg = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->frame[slot], (uint8_t)(arg + FLY_IN_FIRST_FRAME));
        WR8(OBJ->x_lo[slot], rd8((uint16_t)(FLY_IN_X + arg)));
        WR8(OBJ->x_hi[slot], rd8((uint16_t)(FLY_IN_X_HI + arg)));
        WR8(OBJ->y_lo[slot], rd8((uint16_t)(FLY_IN_Y + arg)));
        WR8(OBJ->y_hi[slot], rd8((uint16_t)(FLY_IN_Y_HI + arg)));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(FLY_IN_VX + arg)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(FLY_IN_VY + arg)));
        WR8(OBJ->work_d[slot], rd8((uint16_t)(FLY_IN_FRAMES + arg)));
        return;
    }
    if (state == FLY_FLYING) {
        jsr_push(0xB3B9);
        (void)ApplyVelocity(slot);
        jsr_pop();
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
        if (RD8(OBJ->start_arg[slot]) == FLY_ANNOUNCER) {
            script_in_slot5(StartScriptSlotKind1, slot, 0x82, 0xB3CD);
        }
        INC8(OBJ->state[slot]);
        WR8(OBJ->work_e[slot], 0x05);
        return;
    }
    if (state == FLY_WAIT) {
        if (RD8(OBJ->start_arg[slot]) != FLY_ANNOUNCER) {
            return;
        }
        if ((rd8(BiosJoyTrigger) & PAD_RUN) == 0) {
            jsr_push(0xB3EB);
            if (HoldByWorkD025B(slot)) {
                return;                                 /* it pulled that return */
            }
            jsr_pop();
            jsr_push(0xB3EE);
            if (HoldByWorkE025B(slot)) {
                return;
            }
            jsr_pop();
        }
        jsr_push(0xB3F3);
        (void)vec_cd_fade(FADE_CD);
        jsr_pop();
        script_in_slot5(StartScriptSlotKind2, slot, 0x81, 0xB3FB);
        WR8(OBJ->work_d[slot], 0x50);
        INC8(OBJ->state[slot]);
        return;
    }
    if (state == FLY_SECOND_SCRIPT || state == FLY_THIRD_SCRIPT) {
        bool second = state == FLY_SECOND_SCRIPT;

        jsr_push(second ? 0xB40B : 0xB423);
        if (HoldByWorkD025B(slot)) {
            return;
        }
        jsr_pop();
        script_in_slot5(StartScriptSlotKind2, slot, second ? 0x82 : 0x83, second ? 0xB413 : 0xB42B);
        INC8(OBJ->state[slot]);
        WR8(OBJ->work_d[slot], 0x80);
        return;
    }
    jsr_push(0xB438);
    if (HoldByWorkD025B(slot)) {
        return;
    }
    jsr_pop();
    WR8(ZP->sub_step, 0x03);
    WR8(ZP->field8c, 0x83);
}

void abi_FlyInAndAnnounce025B(void)
{
    FlyInAndAnnounce025B(cpu.x);
}

/*
 * @routine 025B:441 HoldByWorkE025B
 * @run 70:B441
 * WHAT IT DOES: As HoldByWorkD025B on OBJ_PIECE_PLACE.
 * HOW: A DEC, then a branch into HoldByWorkD025B's test.
 * WAITS: no.
 * Entry: X the object. Exit: true when it dropped its caller's return (A then the second byte pulled, in the wrapper); false,
 * Z set, once the count ends.
 */
bool HoldByWorkE025B(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) == 0) {
        return false;
    }
    drop_return();
    return true;
}

void abi_HoldByWorkE025B(void)
{
    if (DEC8(OBJ->work_e[cpu.x]) != 0) {
        (void)pull8();
        cpu.a = pull8();
        abi_nz(cpu.a);
    } else {
        abi_nz(0);
    }
}

/*
 * @routine 025B:446 HoldByWorkD025B
 * @run 70:B446
 * WHAT IT DOES: Counts the object's hold down; while it lasts the caller is not returned to: the return goes to the caller's caller.
 * HOW: DEC OBJ_PIECE_NEXT; not zero, two PLA before the RTS.
 * WAITS: no.
 * Entry: X the object. Exit: true when it dropped its caller's return (A then the second byte pulled, in the wrapper); false,
 * Z set, once the count ends.
 */
bool HoldByWorkD025B(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) == 0) {
        return false;
    }
    drop_return();
    return true;
}

void abi_HoldByWorkD025B(void)
{
    if (DEC8(OBJ->work_d[cpu.x]) != 0) {
        (void)pull8();
        cpu.a = pull8();
        abi_nz(cpu.a);
    } else {
        abi_nz(0);
    }
}

/*
 * @routine 025C:2C9 SoundWhenHurtThenByStateBADE
 * @run 70:BAC9
 * WHAT IT DOES: Plays the hurt sound in states 1 to 3, then goes to the state's handler.
 * HOW: SoundWhenHurtInStatesOneToThree, then a table at $BADE.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void SoundWhenHurtThenByStateBADE(uint8_t slot)
{
    cpu.x = slot;                                       /* the resident routine takes the object in X */
    call_routine(0xBACC, 0xBAEA);
    jump_by_state(cpu.x, 0xBADE);
}

void abi_SoundWhenHurtThenByStateBADE(void)
{
    SoundWhenHurtThenByStateBADE(cpu.x);
}

/*
 * @routine 025C:6B9 ScriptByWaveThenByStateBECE
 * @run 70:BEB9
 * WHAT IT DOES: Starts the wave bit's script, then goes to the state's handler.
 * HOW: StartScriptByWaveBit, then a table at $BECE.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void ScriptByWaveThenByStateBECE(uint8_t slot)
{
    cpu.x = slot;                                       /* the resident routine takes the object in X */
    call_routine(0xBEBC, 0xBED6);
    jump_by_state(cpu.x, 0xBECE);
}

void abi_ScriptByWaveThenByStateBECE(void)
{
    ScriptByWaveThenByStateBECE(cpu.x);
}
