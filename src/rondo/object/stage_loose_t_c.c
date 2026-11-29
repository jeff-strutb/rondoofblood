/*
 * Small states that stages' programs hold again at their own addresses: byte for byte (or instruction for instruction)
 * the code filed elsewhere, filed here because their calls push their own return addresses. One body per shape, told
 * its run address.
 */
#include "machine.h"
#include "access.h"
#include "ram.h"
#include "routines.h"
#include "richter.h"
#include "common_objects.h"
#include "stage_loose_t_c.h"

/* In state 0: the object's record, the frame its start argument names and sprite set 6. at: the routine's run address. */
static void frame_by_arg_at(uint16_t at, uint8_t slot)
{
    uint8_t state, a, last, nz;
    bool carry;

    state = RD8(OBJ->state[slot]);
    cpu.a = state;
    abi_nz(state);
    if (state != 0) {
        return;
    }
    jsr_push((uint16_t)(at + 8));
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
    a = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], a);
    cpu.a = 0x06;
    WR8(OBJ->sprite_set[slot], cpu.a);
    abi_nz(cpu.a);
}

/*
 * @routine 072D:0C0 StartFrameByArgSet6_072D
 * @run 71:C0C0
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 03's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_072D(uint8_t slot)
{
    frame_by_arg_at(0xC0C0, slot);
}

void abi_StartFrameByArgSet6_072D(void)
{
    StartFrameByArgSet6_072D(cpu.x);
}

/*
 * @routine 088C:592 StartFrameByArgSet6_088C
 * @run 70:BD92
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 04's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_088C(uint8_t slot)
{
    frame_by_arg_at(0xBD92, slot);
}

void abi_StartFrameByArgSet6_088C(void)
{
    StartFrameByArgSet6_088C(cpu.x);
}

/*
 * @routine 09EC:7A8 StartFrameByArgSet6_09EC
 * @run 70:BFA8
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 05's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_09EC(uint8_t slot)
{
    frame_by_arg_at(0xBFA8, slot);
}

void abi_StartFrameByArgSet6_09EC(void)
{
    StartFrameByArgSet6_09EC(cpu.x);
}

/*
 * @routine 0B4A:38B StartFrameByArgSet6_0B4A
 * @run 70:AB8B
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 06's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_0B4A(uint8_t slot)
{
    frame_by_arg_at(0xAB8B, slot);
}

void abi_StartFrameByArgSet6_0B4A(void)
{
    StartFrameByArgSet6_0B4A(cpu.x);
}

/*
 * @routine 0E0A:3D4 StartFrameByArgSet6_0E0A
 * @run 70:ABD4
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 08's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_0E0A(uint8_t slot)
{
    frame_by_arg_at(0xABD4, slot);
}

void abi_StartFrameByArgSet6_0E0A(void)
{
    StartFrameByArgSet6_0E0A(cpu.x);
}

/*
 * @routine 0F6B:1DF StartFrameByArgSet6_0F6B
 * @run 70:B1DF
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 09's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_0F6B(uint8_t slot)
{
    frame_by_arg_at(0xB1DF, slot);
}

void abi_StartFrameByArgSet6_0F6B(void)
{
    StartFrameByArgSet6_0F6B(cpu.x);
}

/*
 * @routine 10CD:4FD StartFrameByArgSet6_10CD
 * @run 71:C4FD
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0A's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_10CD(uint8_t slot)
{
    frame_by_arg_at(0xC4FD, slot);
}

void abi_StartFrameByArgSet6_10CD(void)
{
    StartFrameByArgSet6_10CD(cpu.x);
}

/*
 * @routine 13FD:444 StartFrameByArgSet6_13FD
 * @run 71:C444
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0C's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_13FD(uint8_t slot)
{
    frame_by_arg_at(0xC444, slot);
}

void abi_StartFrameByArgSet6_13FD(void)
{
    StartFrameByArgSet6_13FD(cpu.x);
}

/*
 * @routine 16CC:595 StartFrameByArgSet6_16CC
 * @run 70:BD95
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0E's overlay: in state 0 loads the record, takes
 * the frame the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_16CC(uint8_t slot)
{
    frame_by_arg_at(0xBD95, slot);
}

void abi_StartFrameByArgSet6_16CC(void)
{
    StartFrameByArgSet6_16CC(cpu.x);
}

/*
 * @routine 18DD:271 StartFrameByArgSet6_18DD
 * @run 71:C271
 * WHAT IT DOES: StartFrameByArgSet6_12DF's code in Stage 10's overlay: in state 0 loads the record, takes the frame
 * the start argument names and sprite set 6.
 * HOW: frame_by_arg_at.
 * WAITS: no.
 * Entry: X the object. Exit: A the state (not 0), or 6 after the load.
 */
void StartFrameByArgSet6_18DD(uint8_t slot)
{
    frame_by_arg_at(0xC271, slot);
}

void abi_StartFrameByArgSet6_18DD(void)
{
    StartFrameByArgSet6_18DD(cpu.x);
}

/*
 * @routine 05CB:47F StepListThenTurnAround05CB
 * @run 70:B47F
 * WHAT IT DOES: StepListThenTurnAround's code in secret stage 02's overlay: steps the list at $B411 and, when it
 * ends, takes frame 5, turns round and goes to the next substate.
 * HOW: StepObjectFrames, EOR, INC.
 * WAITS: no.
 * Entry: X the object. Exit: as the step, or A the new facing and N, Z from the substate.
 */
void StepListThenTurnAround05CB(uint8_t slot)
{
    FrameStep step;
    uint8_t y, facing;

    WR8(ZP->temp10, 0x11);
    WR8(ZP->temp11, 0xB4);
    cpu.a = 0xB4;
    abi_nz(cpu.a);
    jsr_push(0xB48A);
    y = cpu.y;
    step = StepObjectFrames(slot, &y);
    step_frames_exit_shim(step, y);
    jsr_pop();
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0x05);
    facing = (uint8_t)(RD8(OBJ->facing_left[slot]) ^ 0x01);
    cpu.a = facing;
    WR8(OBJ->facing_left[slot], facing);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_StepListThenTurnAround05CB(void)
{
    StepListThenTurnAround05CB(cpu.x);
}

/*
 * @routine 0EBE:4E7 NextSubstateOnLanding0EBE
 * @run 71:CCE7
 * WHAT IT DOES: NextSubstateOnLanding07DB's code in Stage 09's overlay: once landed, the next substate.
 * HOW: StopOnLanding, INC.
 * WAITS: no.
 * Entry: X the object. Exit: as StopOnLanding, N and Z from the substate after a landing.
 */
void NextSubstateOnLanding0EBE(uint8_t slot)
{
    cpu.a = 0x04;
    jsr_push(0xCCEC);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_NextSubstateOnLanding0EBE(void)
{
    NextSubstateOnLanding0EBE(cpu.x);
}

/*
 * @routine 0EBF:3A8 SoundEveryFourthFrame0EBF
 * @run 71:D3A8
 * WHAT IT DOES: SoundEveryFourthFrame's code in Stage 09's overlay: sound $22 while OBJ_WORK_H's low two bits are
 * 0.
 * HOW: AND, SoundCommand.
 * WAITS: no.
 * Entry: X the object. Exit: A the two bits, or as SoundCommand.
 */
void SoundEveryFourthFrame0EBF(uint8_t slot)
{
    CommandCall call;

    cpu.a = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x03);
    abi_nz(cpu.a);
    if (cpu.a != 0) {
        return;
    }
    cpu.a = 0x22;
    jsr_push(0xD3B4);
    call = SoundCommand(0x22, slot, cpu.y);
    sound_command_exit_shim(0x22, call);
    jsr_pop();
}

void abi_SoundEveryFourthFrame0EBF(void)
{
    SoundEveryFourthFrame0EBF(cpu.x);
}

/*
 * @routine 0EBF:49C LoadRecordStartAngle40_0EBF
 * @run 71:D49C
 * WHAT IT DOES: LoadRecordStartAngle40's code in Stage 09's overlay: loads the record, moves once and starts the
 * angle in OBJ_WORK_F at $40.
 * HOW: LoadObjectRecord, ApplyVelocity, STA.
 * WAITS: no.
 * Entry: X the object. Exit: A $40, N and Z from it.
 */
void LoadRecordStartAngle40_0EBF(uint8_t slot)
{
    uint8_t last, nz;
    bool carry;

    jsr_push(0xD49F);
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
    jsr_push(0xD4A2);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    cpu.a = 0x40;
    WR8(OBJ->work_f[slot], cpu.a);
    abi_nz(cpu.a);
}

void abi_LoadRecordStartAngle40_0EBF(void)
{
    LoadRecordStartAngle40_0EBF(cpu.x);
}

/*
 * @routine 0EBF:4B1 OrbitStepBack0EBF
 * @run 71:D4B1
 * WHAT IT DOES: OrbitStepBack's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
 * turns the angle back 4, and at $E0 restarts it at $40 and goes on a state.
 * HOW: SetVelocityFromAngle, ApplyVelocity, an add and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
 */
void OrbitStepBack0EBF(uint8_t slot)
{
    uint8_t angle;
    Sum sum;

    WR8(ZP->temp00, 0x00);
    cpu.a = 0x01;
    WR8(ZP->temp01, cpu.a);
    angle = RD8(OBJ->work_f[slot]);
    cpu.a = angle;
    abi_nz(angle);
    jsr_push(0xD4BD);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
    jsr_pop();
    jsr_push(0xD4C0);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    angle = RD8(OBJ->work_f[slot]);
    sum = add_bytes(angle, (uint8_t)~0x04, true);
    WR8(OBJ->work_f[slot], sum.value);
    cpu.a = sum.value;
    abi_flag(P_V, sum.overflow);
    abi_flag(P_C, sum.value >= 0xE0);
    abi_nz((uint8_t)(sum.value - 0xE0));
    if (sum.value != 0xE0) {
        return;
    }
    cpu.a = 0x40;
    WR8(OBJ->work_f[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_OrbitStepBack0EBF(void)
{
    OrbitStepBack0EBF(cpu.x);
}

/*
 * @routine 0EBF:4D6 OrbitStepForward0EBF
 * @run 71:D4D6
 * WHAT IT DOES: OrbitStepForward's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
 * turns the angle on 4, and at $A0 restarts it at $40 and goes back a state.
 * HOW: SetVelocityFromAngle, ApplyVelocity, an add and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
 */
void OrbitStepForward0EBF(uint8_t slot)
{
    uint8_t angle;
    Sum sum;

    WR8(ZP->temp00, 0x00);
    cpu.a = 0x01;
    WR8(ZP->temp01, cpu.a);
    angle = RD8(OBJ->work_f[slot]);
    cpu.a = angle;
    abi_nz(angle);
    jsr_push(0xD4E2);
    scale_exit_shim(SetVelocityFromAngle(angle, slot));
    jsr_pop();
    jsr_push(0xD4E5);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    angle = RD8(OBJ->work_f[slot]);
    sum = add_bytes(angle, 0x04, false);
    WR8(OBJ->work_f[slot], sum.value);
    cpu.a = sum.value;
    abi_flag(P_V, sum.overflow);
    abi_flag(P_C, sum.value >= 0xA0);
    abi_nz((uint8_t)(sum.value - 0xA0));
    if (sum.value != 0xA0) {
        return;
    }
    cpu.a = 0x40;
    WR8(OBJ->work_f[slot], cpu.a);
    abi_nz(DEC8(OBJ->state[slot]));
}

void abi_OrbitStepForward0EBF(void)
{
    OrbitStepForward0EBF(cpu.x);
}

/*
 * @routine 0EC0:493 FloatToLine0EC0
 * @run 71:DC93
 * WHAT IT DOES: FloatToLine0940's code in Stage 09's overlay: moves along Y; below the line in A (a larger Y) takes
 * $40/256 off the Y speed, else stands on the line.
 * HOW: ApplyVelocityY, a compare, a 16-bit subtract.
 * WAITS: no.
 * Entry: X the object, A the line. Exit: A the new speed high byte or the line.
 */
void FloatToLine0EC0(uint8_t slot, uint8_t line)
{
    uint8_t y, at;
    Sum sum;

    WR8(ZP->temp00, line);
    jsr_push(0xDC98);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    y = RD8(OBJ->y_lo[slot]);
    at = RD8(ZP->temp00);
    abi_flag(P_C, y >= at);
    if (y != at && y >= at) {
        sum = add_bytes(RD8(OBJ->vy_lo[slot]), (uint8_t)~0x40, true);
        WR8(OBJ->vy_lo[slot], sum.value);
        sum = add_bytes(RD8(OBJ->vy_hi[slot]), 0xFF, sum.carry);
        WR8(OBJ->vy_hi[slot], sum.value);
        cpu.a = sum.value;
        abi_flag(P_C, sum.carry);
        abi_flag(P_V, sum.overflow);
        abi_nz(sum.value);
        return;
    }
    cpu.a = RD8(ZP->temp00);
    WR8(OBJ->y_lo[slot], cpu.a);
    abi_nz(cpu.a);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_FloatToLine0EC0(void)
{
    FloatToLine0EC0(cpu.x, cpu.a);
}

/*
 * @routine 0ECC:2A5 ClearBannerArea0ECC
 * @run 74:DAA5
 * WHAT IT DOES: ClearBannerArea093A's code in Stage 09's overlay: writes $400 zero words from VRAM $0C00.
 * HOW: SelectVramWriteAddress, SelectVramData and a loop of ST1 and ST2.
 * WAITS: no.
 * Entry: nothing. Exit: Y 0; X kept, N and Z from it.
 */
void ClearBannerArea0ECC(uint8_t slot)
{
    uint8_t x, y;

    (void)slot;
    jsr_push(0xDAA8);
    abi_SelectVramWriteAddress();
    jsr_pop();
    WR8(VDC->data_lo, 0x00);
    cpu.a = 0x0C;
    WR8(VDC->data_hi, cpu.a);
    jsr_push(0xDAB5);
    abi_SelectVramData();
    jsr_pop();
    push8(cpu.x);
    y = 0x10;
    do {
        x = 0x40;
        do {
            st1(0x00);
            st2(0x00);
            x--;
        } while (x != 0);
        y--;
    } while (y != 0);
    cpu.y = y;
    cpu.x = pull8();
    abi_nz(cpu.x);
}

void abi_ClearBannerArea0ECC(void)
{
    ClearBannerArea0ECC(cpu.x);
}

/*
 * @routine 0F6D:2E4 DeathPointStep0F6D
 * @run 71:C2E4
 * WHAT IT DOES: RichterDeathPointStep's code in secret stage 09's overlay: clears the stage's bit rows ($8009),
 * steps zTemp08-09 on $40 and counts X down.
 * HOW: JSR $8009, a 16-bit add, DEX.
 * WAITS: no.
 * Entry: X the count. Exit: A the high byte, X one less, N and Z from it.
 */
void DeathPointStep0F6D(uint8_t count)
{
    uint8_t low;
    Sum high;
    unsigned total;

    cpu.x = count;
    call_routine(0xC2E7, 0x8009);
    low = RD8(ZP->temp08);
    total = (unsigned)low + 0x40;
    WR8(ZP->temp08, (uint8_t)total);
    high = add_bytes(0, RD8(ZP->temp09), total > 0xFF);
    WR8(ZP->temp09, high.value);
    cpu.a = high.value;
    abi_flag(P_C, high.carry);
    abi_flag(P_V, high.overflow);
    cpu.x--;
    abi_nz(cpu.x);
}

void abi_DeathPointStep0F6D(void)
{
    DeathPointStep0F6D(cpu.x);
}

/*
 * @routine 18DB:129 FlungObjectWait18DB
 * @run 70:B129
 * WHAT IT DOES: FlungObjectWait's code in Stage 10's overlay: counts OBJ_WORK_E down and goes on a state at 0.
 * HOW: DEC, INC.
 * WAITS: no.
 * Entry: X the object. Exit: N and Z from the count or the state.
 */
void FlungObjectWait18DB(uint8_t slot)
{
    uint8_t left = DEC8(OBJ->work_e[slot]);

    abi_nz(left);
    if (left != 0) {
        return;
    }
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_FlungObjectWait18DB(void)
{
    FlungObjectWait18DB(cpu.x);
}
