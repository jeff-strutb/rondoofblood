/*
 * More calling routines of stages $09 to $10 and the secret stages.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"
#include "calls_b43.h"
#include "calls_lift_c.h"
#include "leaf_b4.h"
#include "calls_b14.h"
#include "calls_b4.h"
#include "calls_b5.h"
#include "calls_b15.h"
#include "calls_b38.h"
#include "calls_b42.h"
#include "common_objects.h"

void ClearStageTimers(void);                               /* object/stage_triggers.c */

enum {
    PIECE_KINDS = 0xD542,
    ROW_LANDING = 4, LANDING_HEIGHT = 0x04,
    HEADINGS_BY_ARG = 0xBDA1, ARG_LIST = 0xBDB7,
    FRAMES_BY_CHOICE = 0xC0CE,
    CUE_COUNTS = 0xB42D, CUE_SCRIPTS = 0xB432, CUE_COUNT = 5,
    DROP_STEPS = 0xBF39, DROP_SPEEDS = 0xBF3B, DROP_ACCEL = 0xBF3F, DROP_LIST = 0xBF8F,
    ORBIT_LIST = 0xBAF7, SWOOP_LIST = 0xBCE9,
    SCATTER_SPEEDS = 0xC1D0, SCATTER_LIST = 0xC1F8,
    ORBITER_HEADINGS = 0xC054, ORBITER_PLACES = 0xC058, ORBITER_SIDES = 0xC0C1,
    BY_WORK_HANDLERS = 0xB6BF
};

/* The bank base + zRamBaseBank mapped at $C000 by TAM; the add's A and flags reach the bank's routine. */
static void map_bank_shim(uint8_t base)
{
    Sum bank = add_bytes(base, RD8(ZP->ram_base_bank), false);

    cpu.a = bank.value;
    abi_nz(bank.value);
    abi_flag(P_C, bank.carry);
    abi_flag(P_V, bank.overflow);
    tam(0x40, bank.value);
}

/* A bank of the stage's set mapped, the routine at `to` there (JSR, ret after it), then bank 9's back. */
static void in_bank12(uint16_t to, uint16_t ret)
{
    map_bank_shim(0x0C);
    call_routine(ret, to);
    map_bank_shim(0x09);
}

/* JMP (zTemp00) to a handler, with the registers the table lookup leaves: A its high byte, Y the word index, C the
 * bit the index's shift lost. */
static void by_work_shim(uint8_t slot, uint8_t work, uint8_t high, uint16_t target)
{
    cpu.x = slot;
    cpu.y = (uint8_t)(work << 1);
    cpu.a = high;
    abi_nz(high);
    abi_flag(P_C, (work & 0x80) != 0);
    run_routine(target);
}

/* The animation restarted and the state set. */
static void set_state_restarted(uint8_t slot, uint8_t state)
{
    restart_animation(slot);
    WR8(OBJ->state[slot], state);
}

static void set_shared(uint8_t top, uint8_t up, uint8_t down)
{
    wr8(WorkByteA, top);
    wr8(WorkByteB, up);
    wr8(StreamStepLo, down);
}

/* JSR HomeAroundSlot16_13FC+$51, its tail from the compare of the angles: heading is within 4 of zTemp02 - speed up
 * to WorkByteA; else slow down by StreamStepLo. */
static void home_tail(uint8_t heading, uint8_t slot)
{
    uint8_t aim, speed, top;
    Sum low, high;

    aim = RD8(ZP->temp02);
    if ((uint8_t)(heading - aim + 0x04) < 0x08) {
        speed = RD8(OBJ->work_e[slot]);
        top = rd8(WorkByteA);
        if (speed >= top) {
            top = rd8(WorkByteA);
            WR8(OBJ->work_e[slot], top);
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        speed = RD8(OBJ->work_f[slot]);
        low = add_bytes(speed, rd8(WorkByteB), false);
        WR8(OBJ->work_f[slot], low.value);
        speed = RD8(OBJ->work_e[slot]);
        high = add_bytes(speed, 0x00, low.carry);
        WR8(OBJ->work_e[slot], high.value);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == 0) {
        return;
    }
    speed = RD8(OBJ->work_f[slot]);
    low = sub_bytes(speed, rd8(StreamStepLo), true);
    WR8(OBJ->work_f[slot], low.value);
    speed = RD8(OBJ->work_e[slot]);
    high = sub_bytes(speed, 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
}

/* The swoop's turn toward the point beside the player (offset in zTemp08-0B), the shared tail, and its 16-bit time
 * in OBJ_WORK_H-I counted down: at 0 the hit box goes off and the substate steps. */
static void swoop_turn(uint8_t slot, uint16_t ret_aim, uint16_t ret_turn, uint16_t ret_tail)
{
    AngleExit aim;
    uint8_t value, heading;
    Sum low, high;

    jsr_push(ret_aim);
    aim = AngleToPlayerOffset(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x02);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    heading = (uint8_t)(turn_toward(ret_turn) & 0xFE);
    WR8(OBJ->work_d[slot], heading);
    jsr_push(ret_tail);
    home_tail(heading, slot);
    jsr_pop();
    value = RD8(OBJ->work_i[slot]);
    low = sub_bytes(value, 0x01, true);
    WR8(OBJ->work_i[slot], low.value);
    value = RD8(OBJ->work_h[slot]);
    high = sub_bytes(value, 0x00, low.carry);
    WR8(OBJ->work_h[slot], high.value);
    if ((uint8_t)(high.value | RD8(OBJ->work_i[slot])) != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_c[slot], 0x02);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

/* The velocity of OBJ_WORK_D's heading at the speed in OBJ_WORK_E-F, and the move. */
static void fly_by_works(uint8_t slot, uint16_t ret_velocity, uint16_t ret_move)
{
    uint8_t value;

    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, ret_velocity);
    move(slot, ret_move);
}

/* Once slot $10's OBJ_WORK_I is set it is taken into OBJ_WORK_L: state 3. */
static void act_when_called(uint8_t slot)
{
    uint8_t value = RD8(OBJ->work_i[0x10]);

    if (value == 0) {
        return;
    }
    WR8(OBJ->work_l[slot], value);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

/*
 * @routine 0EBB:22B LoadFrameByArgSet6_0EBB
 * @run 70:B22B
 * @stop B23F
 * WHAT IT DOES: Once: loads, takes the frame from the start argument, sprite set 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadFrameByArgSet6_0EBB(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xB233);
    value = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], value);
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_LoadFrameByArgSet6_0EBB(void)
{
    LoadFrameByArgSet6_0EBB(cpu.x);
}

/*
 * @routine 0EBC:2F9 BobByScrollBit0EBC
 * @run 70:BAF9
 * @stop BB0A
 * WHAT IT DOES: Shows its frame, a dot higher when bit 6 of the scroll Y differs from $3E54.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BobByScrollBit0EBC(uint8_t slot)
{
    uint8_t differs;

    jsr_push(0xBAFC);
    LoadFrameByArgSet6_0EBB(slot);
    jsr_pop();
    differs = rd8(ScrollYLo);
    differs ^= rd8(ScrollBgyLo);
    if ((differs & 0x40) != 0) {
        DEC8(OBJ->y_lo[slot]);
    }
}

void abi_BobByScrollBit0EBC(void)
{
    BobByScrollBit0EBC(cpu.x);
}

/*
 * @routine 0EBA:419 CallD400InBank12_0EBA
 * @run 70:AC19
 * @stop AC2B
 * WHAT IT DOES: The routine at $D400 of the stage's bank 12 in MPR6, then bank 9 again.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
 */
void CallD400InBank12_0EBA(void)
{
    in_bank12(0xD400, 0xAC23);
}

void abi_CallD400InBank12_0EBA(void)
{
    CallD400InBank12_0EBA();
}

/*
 * @routine 0EBA:42B CallD403InBank12_0EBA
 * @run 70:AC2B
 * @stop AC3D
 * WHAT IT DOES: The routine at $D403 of the stage's bank 12 in MPR6, then bank 9 again.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
 */
void CallD403InBank12_0EBA(void)
{
    in_bank12(0xD403, 0xAC35);
}

void abi_CallD403InBank12_0EBA(void)
{
    CallD403InBank12_0EBA();
}

/*
 * @routine 0EBA:43D CallD406InBank12_0EBA
 * @run 70:AC3D
 * @stop AC4F
 * WHAT IT DOES: The routine at $D406 of the stage's bank 12 in MPR6, then bank 9 again.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
 */
void CallD406InBank12_0EBA(void)
{
    in_bank12(0xD406, 0xAC47);
}

void abi_CallD406InBank12_0EBA(void)
{
    CallD406InBank12_0EBA();
}

/*
 * @routine 0EBD:0BA StateThenFrameByWork0EBD
 * @run 71:C0BA
 * @stop C0BD
 * WHAT IT DOES: The state for FrameByWorkOrRun0EBD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StateThenFrameByWork0EBD(uint8_t slot)
{
    FrameByWorkOrRun0EBD(slot, RD8(OBJ->state[slot]) == 0);
}

void abi_StateThenFrameByWork0EBD(void)
{
    StateThenFrameByWork0EBD(cpu.x);
}

/*
 * @routine 0EBD:0BD FrameByWorkOrRun0EBD
 * @run 71:C0BD
 * @stop C0CE
 * WHAT IT DOES: Z set: loads with the frame by OBJ_WORK_D; else CountThenKind9B_0EBD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Z set for a new object. Exit: no caller reads a register after it.
 */
void FrameByWorkOrRun0EBD(uint8_t slot, bool fresh)
{
    uint8_t frame;

    if (!fresh) {
        CountThenKind9B_0EBD(slot);
        return;
    }
    load_record(slot, 0xC0C2);
    frame = table_byte(FRAMES_BY_CHOICE, RD8(OBJ->work_d[slot]));
    WR8(OBJ->frame[slot], frame);
    LoopFlagBit00EBC_183(slot);
}

void abi_FrameByWorkOrRun0EBD(void)
{
    FrameByWorkOrRun0EBD(cpu.x, (cpu.p & P_Z) != 0);
}

/*
 * @routine 0EBD:0D9 CountThenKind9B_0EBD
 * @run 71:C0D9
 * @stop C0ED
 * WHAT IT DOES: Falls until OBJ_WORK_E runs out, then becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountThenKind9B_0EBD(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    jsr_push(0xC0EA);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_CountThenKind9B_0EBD(void)
{
    CountThenKind9B_0EBD(cpu.x);
}

/*
 * @routine 16CC:286 CountThenHold16CC
 * @run 70:BA86
 * @stop BA97
 * WHAT IT DOES: OBJ_WORK_D on by 2; slot $11 also runs HoldPlayer16CC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountThenHold16CC(uint8_t slot)
{
    Sum count = add_bytes(RD8(OBJ->work_d[slot]), 0x02, false);

    WR8(OBJ->work_d[slot], count.value);
    if (slot != 0x11) {
        return;
    }
    jsr_push(0xBA96);
    HoldPlayer16CC(slot);
    jsr_pop();
}

void abi_CountThenHold16CC(void)
{
    CountThenHold16CC(cpu.x);
}

/*
 * @routine 0EBE:075 FaceThenChoose0EBE
 * @run 71:C875
 * @stop C887
 * WHAT IT DOES: Faces the player, chooses an act and steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FaceThenChoose0EBE(uint8_t slot)
{
    uint8_t side = side_of_player(slot, 0xC878) & 0x01;

    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_d[slot], 0);
    jsr_push(0xC883);
    ChooseActByDistance0EBE(slot);
    jsr_pop();
    INC8(OBJ->state[slot]);
}

void abi_FaceThenChoose0EBE(void)
{
    FaceThenChoose0EBE(cpu.x);
}

/*
 * @routine 088B:0D3 RandomRowThenFall088B
 * @run 70:B0D3
 * @stop B0E8
 * WHAT IT DOES: Sets the timers, takes a speed from a random row; substate on, then LandWithRow4_088B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RandomRowThenFall088B(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) != 0) {
        LandWithRow4_088B(slot);
        return;
    }
    jsr_push(0xB0DB);
    (void)SetTimersOf12To15();
    jsr_pop();
    jsr_push(0xB0DE);
    (void)SpeedFromRandomRow(slot);
    jsr_pop();
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_RandomRowThenFall088B(void)
{
    RandomRowThenFall088B(cpu.x);
}

/*
 * @routine 088B:129 LandWithRow4_088B
 * @run 70:B129
 * @stop B141
 * WHAT IT DOES: Falls on list row 4; on landing clears the timers, state 3 and two sounds; else LeaveWhenOff088B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LandWithRow4_088B(uint8_t slot)
{
    ObjArm row;
    Mover mover;
    uint8_t column;

    jsr_push(0xB12E);
    row = StepListByIndex088A(slot, ROW_LANDING);
    jsr_pop();
    column = row.y;
    jsr_push(0xB133);
    mover = StopOnLanding(LANDING_HEIGHT, slot, column, false);        /* the carry is not read */
    jsr_pop();
    column = mover.wall.column;
    if ((mover.hits & 0x01) == 0) {
        LeaveWhenOff088B(slot, column);
        return;
    }
    jsr_push(0xB138);
    ClearStageTimers();
    jsr_pop();
    WR8(OBJ->state[slot], 0x03);
    jsr_push(0xB140);
    (void)PlaySoundTwo(slot, column);
    jsr_pop();
}

void abi_LandWithRow4_088B(void)
{
    LandWithRow4_088B(cpu.x);
}

/*
 * @routine 088B:141 LeaveWhenOff088B
 * @run 70:B141
 * @stop B179
 * WHAT IT DOES: Once off the screen: sounds $54 and 2, the timers cleared, state 10.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the sound commands). Exit: no caller reads a register after it.
 */
void LeaveWhenOff088B(uint8_t slot, uint8_t y)
{
    uint8_t high, place;

    high = RD8(OBJ->x_hi[slot]);
    high |= RD8(OBJ->y_hi[slot]);
    if (high == 0 && RD8(OBJ->y_lo[slot]) >= 0x10) {
        place = RD8(OBJ->x_lo[slot]);
        if (place >= 0x10 && place < 0xF0) {
            return;
        }
    }
    sound(0x54, slot, y, 0xB160);
    sound(0x02, slot, y, 0xB165);
    jsr_push(0xB168);
    ClearStageTimers();
    jsr_pop();
    restart_animation(slot);
    WR8(OBJ->work_e[slot], 0x10);
    WR8(OBJ->state[slot], 0x0A);
}

void abi_LeaveWhenOff088B(void)
{
    LeaveWhenOff088B(cpu.x, cpu.y);
}

/*
 * @routine 0E0C:587 LoadHeadingByArg0E0C
 * @run 70:BD87
 * @stop BDA1
 * WHAT IT DOES: Loads and takes a heading by the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadHeadingByArg0E0C(uint8_t slot)
{
    uint8_t heading;

    if (RD8(OBJ->state[slot]) != 0) {
        ListAndMove0E0C_5A8(slot);
        return;
    }
    load_record(slot, 0xBD8F);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x03);
    heading = table_byte(HEADINGS_BY_ARG, RD8(OBJ->start_arg[slot]));
    velocity_from(heading, slot, 0xBDA0);
}

void abi_LoadHeadingByArg0E0C(void)
{
    LoadHeadingByArg0E0C(cpu.x);
}

/*
 * @routine 0E0C:5A8 ListAndMove0E0C_5A8
 * @run 70:BDA8
 * @stop BDB7
 * WHAT IT DOES: Plays the list at $BDB7 and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListAndMove0E0C_5A8(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, ARG_LIST, &y, 0xBDB3);
    move(slot, 0xBDB6);
}

void abi_ListAndMove0E0C_5A8(void)
{
    ListAndMove0E0C_5A8(cpu.x);
}

/*
 * @routine 0EBE:357 ChaseNear0EBE
 * @run 71:CB57
 * @stop CB71
 * WHAT IT DOES: Drifts toward the player; within 76 dots state 3; then TurnAtEdges0EBE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChaseNear0EBE(uint8_t slot)
{
    uint8_t y, side, distance;

    jsr_push(0xCB5A);
    y = AnimateThenDrift0EBE(slot);
    jsr_pop();
    side = (uint8_t)((side_of_player(slot, 0xCB5D) & 0x01));
    WR8(OBJ->work_e[slot], side);
    distance = distance_x(slot, 0xCB65).distance;
    if (distance < 0x4C) {
        WR8(OBJ->state[slot], 0x03);
    }
    TurnAtEdges0EBE(slot, y, distance >= 0x4C);                      /* the compare's carry */
}

void abi_ChaseNear0EBE(void)
{
    ChaseNear0EBE(cpu.x);
}

/*
 * @routine 0EBE:444 RetreatFar0EBE
 * @run 71:CC44
 * @stop CC60
 * WHAT IT DOES: Drifts away from the player; from 108 dots state 2; then TurnAtEdges0EBE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RetreatFar0EBE(uint8_t slot)
{
    uint8_t y, side, distance;

    jsr_push(0xCC47);
    y = AnimateThenDrift0EBE(slot);
    jsr_pop();
    side = (uint8_t)((side_of_player(slot, 0xCC4A) & 0x01) ^ 0x01);
    WR8(OBJ->work_e[slot], side);
    distance = distance_x(slot, 0xCC54).distance;
    if (distance >= 0x6C) {
        WR8(OBJ->state[slot], 0x02);
    }
    TurnAtEdges0EBE(slot, y, distance >= 0x6C);                      /* the compare's carry */
}

void abi_RetreatFar0EBE(void)
{
    RetreatFar0EBE(cpu.x);
}

/*
 * @routine 0EBE:401 TurnAtEdges0EBE
 * @run 71:CC01
 * @stop CC44
 * WHAT IT DOES: State 5 at a ledge or wall; else state 4 once OBJ_WORK_D runs out.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y and C (they reach the terrain probe). Exit: no caller reads a register after it.
 */
void TurnAtEdges0EBE(uint8_t slot, uint8_t y, bool carry)
{
    Probe probe;
    uint8_t tiles;

    WR8(ZP->product.mid, 0x04);
    jsr_push(0xCC0A);
    probe = ProbeTerrain(0x09, slot, y, carry);
    jsr_pop();
    tiles = rd8(TileHit);
    tiles &= rd8(TileHit + 1);
    tiles &= rd8(TileHit + 2);
    if ((tiles & 0x01) != 0) {
        carry = probe_carry_out(probe, carry);
        WR8(ZP->product.mid, 0x04);
        jsr_push(0xCC20);
        probe = ProbeTerrain(0x22, slot, probe.column, carry);
        jsr_pop();
        if ((probe.answer & 0x02) == 0) {
            if (DEC8(OBJ->work_d[slot]) != 0) {
                return;
            }
            set_state_restarted(slot, 0x04);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->state[slot], 0x05);
}

void abi_TurnAtEdges0EBE(void)
{
    TurnAtEdges0EBE(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 13FD:37E MoveUntilBothReady13FD
 * @run 71:C37E
 * @stop C39D
 * WHAT IT DOES: Moves until slots $11 and $12 are both at substate 2, then the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void MoveUntilBothReady13FD(uint8_t slot)
{
    jsr_push(0xC381);
    MoveTurningToSlot0_13FD(slot);
    jsr_pop();
    if (RD8(OBJ->substate[0x11]) != 0x02) {
        return;
    }
    if (RD8(OBJ->substate[0x12]) != 0x02) {
        return;
    }
    WR8(OBJ->work_d[slot], 0x00);
    WR8(OBJ->work_e[slot], 0x80);
    INC8(OBJ->state[slot]);
}

void abi_MoveUntilBothReady13FD(void)
{
    MoveUntilBothReady13FD(cpu.x);
}

/*
 * @routine 16CB:56F HomeSpawningThenRest16CB
 * @run 70:B56F
 * @stop B58F
 * WHAT IT DOES: Homes and spawns; after OBJ_WORK_D with slot $16 empty goes back to state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeSpawningThenRest16CB(uint8_t slot)
{
    jsr_push(0xB572);
    SpawnFromCount32_16CB(slot);
    jsr_pop();
    jsr_push(0xB575);
    (void)HomeOnPoint16CB(slot);
    jsr_pop();
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    if (RD8(OBJ->kind[0x16]) != 0) {
        return;
    }
    DEC8(OBJ->work_h[slot]);
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_HomeSpawningThenRest16CB(void)
{
    HomeSpawningThenRest16CB(cpu.x);
}

/*
 * @routine 0EBF:504 FourPiecesThenCount0EBF
 * @run 71:D504
 * @stop D521
 * WHAT IT DOES: Loads and runs PieceWhenDue0EBF four times; later runs it each time OBJ_WORK_D is 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FourPiecesThenCount0EBF(uint8_t slot)
{
    uint8_t i;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD50C);
        i = 0;
        do {
            push8(i);                                   /* the count is kept on the stack (PHY, PLY) */
            jsr_push(0xD511);
            PieceWhenDue0EBF(slot);
            jsr_pop();
            i = (uint8_t)(pull8() + 1);
        } while (i < 0x04);
        return;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        PieceWhenDue0EBF(slot);
        return;
    }
    DEC8(OBJ->work_d[slot]);
}

void abi_FourPiecesThenCount0EBF(void)
{
    FourPiecesThenCount0EBF(cpu.x);
}

/*
 * @routine 0EBF:521 PieceWhenDue0EBF
 * @run 71:D521
 * @stop D542
 * WHAT IT DOES: Starts the next kind of eight in a free slot of $20-$27 (argument 0), else PieceAtLevelEnd0EBF.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PieceWhenDue0EBF(uint8_t slot)
{
    uint8_t to, kind;
    bool found;

    if (RD8(OBJ->start_arg[slot]) != 0) {
        PieceAtLevelEnd0EBF(slot);
        return;
    }
    INC8(OBJ->work_e[slot]);
    jsr_push(0xD52C);
    found = ClearOneEmptyOf20to27_0EBF(&to);
    jsr_pop();
    if (!found) {
        return;
    }
    push8(to);                                          /* the slot is kept on the stack around the lookup */
    kind = table_byte(PIECE_KINDS, RD8(OBJ->work_e[slot]) & 0x07);
    to = pull8();
    start_at_place(kind, slot, to, 0xD53C);
    WR8(OBJ->work_d[slot], 0x80);
}

void abi_PieceWhenDue0EBF(void)
{
    PieceWhenDue0EBF(cpu.x);
}

/*
 * @routine 0EBF:54A PieceAtLevelEnd0EBF
 * @run 71:D54A
 * @stop D57F
 * WHAT IT DOES: Short of the level's end: starts kind $38 in a free slot of $10-$12.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PieceAtLevelEnd0EBF(uint8_t slot)
{
    uint8_t screen, last, to;
    Sum left;

    screen = rd8(ScrollXHiScreen);
    if (screen == rd8(ScrollXMaxHi)) {
        return;
    }
    last = rd8(ScrollXMaxHi);
    left = sub_bytes(last, rd8(ScrollXHiScreen), true);
    if (left.value == 0x01 && rd8(ScrollXLo) >= 0xC0) {
        return;
    }
    to = 0x10;
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x13) {
            return;
        }
    }
    clear_slot(to, 0xD574);
    start_at_place(0x38, slot, to, 0xD579);
    WR8(OBJ->work_d[slot], 0xF8);
}

void abi_PieceAtLevelEnd0EBF(void)
{
    PieceAtLevelEnd0EBF(cpu.x);
}

/*
 * @routine 16CB:40B HomeWithCues16CB
 * @run 70:B40B
 * @stop B42D
 * WHAT IT DOES: Homes; on five counts starts a script; at 0, EndHoming16CB.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeWithCues16CB(uint8_t slot)
{
    uint8_t y, count, i;

    jsr_push(0xB40E);
    y = HomeOnPoint16CB(slot);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) == 0) {
        EndHoming16CB(slot, y);
        return;
    }
    i = 0;
    count = RD8(OBJ->work_d[slot]);
    while (count != table_byte(CUE_COUNTS, i)) {
        i++;
        if (i >= CUE_COUNT) {
            return;
        }
    }
    push8(slot);                                        /* PHX around the script's start, X its slot */
    count = table_byte(CUE_SCRIPTS, i);
    jsr_push(0xB42B);
    (void)StartScriptSlotKind1(count, 0x05);
    jsr_pop();
    (void)pull8();
}

void abi_HomeWithCues16CB(void)
{
    HomeWithCues16CB(cpu.x);
}

/*
 * @routine 16CB:437 EndHoming16CB
 * @run 70:B437
 * @stop B453
 * WHAT IT DOES: Changes the bits of zField8E, plays the track again, hit box on, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (kept on the stack by the CD play). Exit: no caller reads a register after it.
 */
void EndHoming16CB(uint8_t slot, uint8_t y)
{
    uint8_t value;

    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xB43E);
    (void)CdPlayAgain(slot, y);                         /* X and Y are kept on the stack across the play */
    jsr_pop();
    value = RD8(ZP->field8e);
    WR8(ZP->field8e, (uint8_t)(value | 0x04));
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0x02);
    INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_EndHoming16CB(void)
{
    EndHoming16CB(cpu.x, cpu.y);
}

/*
 * @routine 18DC:710 LoadAimByFacing18DC
 * @run 70:BF10
 * @stop BF39
 * WHAT IT DOES: Loads, steps by facing and takes a speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAimByFacing18DC(uint8_t slot)
{
    uint8_t value, index;

    INC8(OBJ->work_d[slot]);
    if (RD8(OBJ->state[slot]) != 0) {
        FlyAccelDropping18DC(slot);
        return;
    }
    load_record(slot, 0xBF1B);
    value = table_byte(DROP_STEPS, RD8(OBJ->facing_left[slot]));
    WR8(OBJ->vx_hi[slot], value);
    move_x(slot, 0xBF27);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(DROP_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    value = table_byte(DROP_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
}

void abi_LoadAimByFacing18DC(void)
{
    LoadAimByFacing18DC(cpu.x);
}

/*
 * @routine 18DC:743 FlyAccelDropping18DC
 * @run 70:BF43
 * @stop BF8F
 * WHAT IT DOES: Flies speeding up with a list channel; every other count drops a kind $2A piece.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlyAccelDropping18DC(uint8_t slot)
{
    uint8_t y = 0, value, index, to;
    Sum low, high;

    (void)step_list(slot, DROP_LIST, &y, 0xBF4E);
    move(slot, 0xBF51);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = RD8(OBJ->vx_lo[slot]);
    low = add_bytes(value, table_byte(DROP_ACCEL, index), false);
    WR8(OBJ->vx_lo[slot], low.value);
    value = RD8(OBJ->vx_hi[slot]);
    high = add_bytes(value, table_byte(DROP_ACCEL + 1, index), low.carry);
    WR8(OBJ->vx_hi[slot], high.value);
    push8(slot);                                        /* PHX around the list's start, X its channel */
    jsr_push(0xBF71);
    (void)StartListChannelKind2(0x8E, 0x05);
    jsr_pop();
    (void)pull8();
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xBF7C)) {
        return;
    }
    start_at_place(0x2A, slot, to, 0xBF83);
    WR8(OBJ->start_arg[to], 0x01);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
}

void abi_FlyAccelDropping18DC(void)
{
    FlyAccelDropping18DC(cpu.x);
}

/*
 * @routine 13FC:2C9 OrbitThenAct13FC
 * @run 70:BAC9
 * @stop BAF7
 * WHAT IT DOES: Orbits with top speed 6; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitThenAct13FC(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, ORBIT_LIST, &y, 0xBAD4);
    set_shared(0x06, 0x20, 0x20);
    jsr_push(0xBAE6);
    TimeThenOrbit13FC(slot);
    jsr_pop();
    act_when_called(slot);
}

void abi_OrbitThenAct13FC(void)
{
    OrbitThenAct13FC(cpu.x);
}

/*
 * @routine 13FD:1B3 OrbitThenAct13FD
 * @run 71:C1B3
 * @stop C1E1
 * WHAT IT DOES: Orbits with top speed 4; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitThenAct13FD(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, ORBIT_LIST, &y, 0xC1BE);
    set_shared(0x04, 0x40, 0x20);
    jsr_push(0xC1D0);
    TimeThenOrbit13FC(slot);
    jsr_pop();
    act_when_called(slot);
}

void abi_OrbitThenAct13FD(void)
{
    OrbitThenAct13FD(cpu.x);
}

/*
 * @routine 13FC:543 OrbitCountThenRaster13FC
 * @run 70:BD43
 * @stop BD86
 * WHAT IT DOES: Orbits for OBJ_WORK_I counts, then raster effect $0B from line $BF, hit box on, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitCountThenRaster13FC(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, ORBIT_LIST, &y, 0xBD4E);
    WR8(OBJ->work_g[slot], 0x08);
    set_shared(0x02, 0x04, 0x04);
    jsr_push(0xBD65);
    HomeAroundSlot16_13FC(slot);
    jsr_pop();
    if (DEC8(OBJ->work_i[slot]) != 0) {
        return;
    }
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xBF);
    WR8(OBJ->hitbox_on[slot], 0x02);
    restart_animation(slot);
    WR8(OBJ->work_i[slot], 0x03);
    INC8(OBJ->substate[slot]);
}

void abi_OrbitCountThenRaster13FC(void)
{
    OrbitCountThenRaster13FC(cpu.x);
}

/*
 * @routine 13FC:468 SwoopWhileTimed13FC
 * @run 70:BC68
 * @stop BCE9
 * WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SwoopWhileTimed13FC(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, SWOOP_LIST, &y, 0xBC73);
    jsr_push(0xBC76);
    KnockAwayWhenHit13FC(slot);
    jsr_pop();
    fly_by_works(slot, 0xBC86, 0xBC89);
    set_shared(0x02, 0x0C, 0x04);
    WR8(ZP->temp08, 0x10);
    WR8(ZP->temp09, 0x00);
    WR8(ZP->temp0a, 0xE0);
    WR8(ZP->temp0b, 0xFF);
    swoop_turn(slot, 0xBCAB, 0xBCB9, 0xBCC1);
}

void abi_SwoopWhileTimed13FC(void)
{
    SwoopWhileTimed13FC(cpu.x);
}

/*
 * @routine 13FD:208 SwoopWhileTimed13FD
 * @run 71:C208
 * @stop C289
 * WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SwoopWhileTimed13FD(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, SWOOP_LIST, &y, 0xC213);
    jsr_push(0xC216);
    KnockAwayWhenHit13FC(slot);
    jsr_pop();
    fly_by_works(slot, 0xC226, 0xC229);
    set_shared(0x02, 0x0A, 0x02);
    WR8(ZP->temp08, 0xF0);
    WR8(ZP->temp09, 0xFF);
    WR8(ZP->temp0a, 0x20);
    WR8(ZP->temp0b, 0x00);
    swoop_turn(slot, 0xC24B, 0xC259, 0xC261);
}

void abi_SwoopWhileTimed13FD(void)
{
    SwoopWhileTimed13FD(cpu.x);
}

/*
 * @routine 10CD:1A1 LoadAimScattered10CD
 * @run 71:C1A1
 * @stop C1D0
 * WHAT IT DOES: Loads and heads for the player, off by a random angle, at a random speed of four.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAimScattered10CD(uint8_t slot)
{
    uint8_t aim, index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListMoveUntil10CD(slot);
        return;
    }
    load_record(slot, 0xC1A9);
    push8(angle_to_player(slot, 0xC1AC));               /* PHA: the aim waits on the stack */
    index = (uint8_t)((random_byte(0xC1B0) & 0x03) << 1);
    value = table_byte(SCATTER_SPEEDS, index);
    WR8(ZP->temp00, value);
    value = table_byte(SCATTER_SPEEDS + 1, index);
    WR8(ZP->temp01, value);
    value = (uint8_t)((random_byte(0xC1C1) & 0x3F) - 0x20);
    WR8(ZP->temp02, value);
    aim = pull8();
    value = (uint8_t)(aim + RD8(ZP->temp02));
    velocity_from(value, slot, 0xC1CF);
}

void abi_LoadAimScattered10CD(void)
{
    LoadAimScattered10CD(cpu.x);
}

/*
 * @routine 10CD:1D8 ListMoveUntil10CD
 * @run 71:C1D8
 * @stop C1F8
 * WHAT IT DOES: Plays the list at $C1F8 and moves; hit box on at frame $70; cleared at its end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListMoveUntil10CD(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, SCATTER_LIST, &y, 0xC1E3) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    move(slot, 0xC1EB);
    if (RD8(OBJ->frame[slot]) == 0x70) {
        WR8(OBJ->hitbox_on[slot], 0x02);
    }
}

void abi_ListMoveUntil10CD(void)
{
    ListMoveUntil10CD(cpu.x);
}

/*
 * @routine 0EBC:024 SpawnByScreenSide0EBC
 * @run 70:B824
 * @stop B860
 * WHAT IT DOES: Sets the raster by the screen's side; every 128 frames starts a kind $A3 piece to the left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpawnByScreenSide0EBC(uint8_t slot)
{
    uint8_t nz, to;
    bool carry;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);      /* a tail jump */
        return;
    }
    jsr_push(0xB82E);
    RasterByScreenSide0EBC(slot);
    jsr_pop();
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB836)) {
        return;
    }
    clear_slot(to, 0xB83B);
    start_at_place(0xA3, slot, to, 0xB840);
    WR8(OBJ->y_lo[to], 0xB8);
    low = add_bytes(0xC0, RD8(OBJ->x_lo[to]), false);
    WR8(OBJ->x_lo[to], low.value);
    high = add_bytes(0xFF, RD8(OBJ->x_hi[to]), low.carry);
    WR8(OBJ->x_hi[to], high.value);
    WR8(OBJ->work_d[slot], 0x80);
}

void abi_SpawnByScreenSide0EBC(void)
{
    SpawnByScreenSide0EBC(cpu.x);
}

/*
 * @routine 0F6B:698 ListThenScatter0F6B
 * @run 70:B698
 * @stop B6D4
 * WHAT IT DOES: Steps its list; every eighth frame starts a kind $9C piece in slots $12-$1F scattered around.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: Y the list index, or the slot searched or filled (a caller sounds with it).
 */
uint8_t ListThenScatter0F6B(uint8_t slot)
{
    L8NumberStep list;
    uint8_t to, value;

    jsr_push(0xB69B);
    list = StepListByNumberTable(slot, 0);              /* the entry Y is not read */
    jsr_pop();
    if ((RD8(ZP->wave_counter) & 0x07) != 0) {
        return list.y;
    }
    to = 0x12;
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to == 0x20) {
            return to;
        }
    }
    clear_slot(to, 0xB6B0);
    start_at_place(0x9C, slot, to, 0xB6B5);
    value = (uint8_t)((random_byte(0xB6B9) & 0x1F) - 0x0F);     /* SXY: X the piece until the end */
    WR8(OBJ->vx_hi[to], value);
    move_x(to, 0xB6C4);
    value = (uint8_t)((random_byte(0xB6C7) & 0x1F) - 0x0F);
    WR8(OBJ->vy_hi[to], value);
    move_y(to, 0xB6D2);
    return to;
}

void abi_ListThenScatter0F6B(void)
{
    (void)ListThenScatter0F6B(cpu.x);
}

/*
 * @routine 10CD:39D RearmWhileLow10CD
 * @run 71:C39D
 * @stop C3D9
 * WHAT IT DOES: While the player is low, starts copies of its works as its delay runs out.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RearmWhileLow10CD(uint8_t slot)
{
    uint8_t high, value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC3A5);
        return;
    }
    high = RD8(OBJ->y_hi[0]);
    if ((high & 0x80) == 0 && (high != 0 || RD8(OBJ->y_lo[0]) >= 0xF0) && RD8(OBJ->work_d[slot]) == 0) {
        WR8(ZP->temp00, 0);
        jsr_push(0xC3BD);
        StartCopyOfWorks10CD_3D9(slot);
        jsr_pop();
        if (RD8(ZP->temp00) != 0) {
            value = (uint8_t)((random_byte(0xC3C4) & 0x0F) + 0x06);
            WR8(OBJ->work_d[slot], value);
            INC8(OBJ->work_f[slot]);
            return;
        }
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
    }
}

void abi_RearmWhileLow10CD(void)
{
    RearmWhileLow10CD(cpu.x);
}

/*
 * @routine 16CC:02E DripAbove16CC
 * @run 70:B82E
 * @stop B86E
 * WHAT IT DOES: Every fourth count starts a kind $9A drop at a random place across, with sound $19 every sixteenth.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the sound command). Exit: no caller reads a register after it.
 */
void DripAbove16CC(uint8_t slot, uint8_t y)
{
    uint8_t to, value;

    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    /* The AND #$0F and BNE that follow test the 0 the AND #$03 left, so the sound always plays. */
    sound(0x19, slot, y, 0xB83E);
    /* The search leaves Z set found or not, so the BNE after it never leaves: with no slot free, to is $40. */
    (void)find_slot(FindFreeSlotFrom30, &to, 0xB841);
    start_at_place(0x9A, slot, to, 0xB848);
    WR8(OBJ->y_lo[to], 0xC2);
    WR8(OBJ->work_d[to], 0x01);
    value = random_byte(0xB855) & 0x07;
    WR8(OBJ->work_e[to], value);
    value = (uint8_t)((random_byte(0xB85E) & 0x1F) - 0x08);     /* SXY: X the drop until the end */
    WR8(OBJ->vx_hi[to], value);
    move_x(to, 0xB869);
    WR8(OBJ->vx_hi[to], 0);
}

void abi_DripAbove16CC(void)
{
    DripAbove16CC(cpu.x, cpu.y);
}

/*
 * @routine 18DD:017 LoadOrbiter18DD
 * @run 71:C017
 * @stop C054
 * WHAT IT DOES: Loads a piece at its place by slot, then OrbitSlot16_18DD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadOrbiter18DD(uint8_t slot)
{
    uint8_t index, value;

    if (RD8(OBJ->state[slot]) != 0) {
        OrbitSlot16_18DD(slot);
        return;
    }
    load_record(slot, 0xC01F);
    index = (uint8_t)(slot - 0x11);
    value = table_byte(ORBITER_HEADINGS, index);
    WR8(OBJ->work_d[slot], value);
    index = (uint8_t)(index << 1);
    value = table_byte(ORBITER_PLACES, index);
    WR8(OBJ->x_lo[slot], value);
    value = table_byte(ORBITER_PLACES + 1, index);
    WR8(OBJ->y_lo[slot], value);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->work_f[slot], 0x00);
    WR8(OBJ->work_e[slot], 0x00);
    WR8(OBJ->sprite_attr[slot], 0x10);
    WR8(OBJ->frame[slot], 0x12);
}

void abi_LoadOrbiter18DD(void)
{
    LoadOrbiter18DD(cpu.x);
}

/*
 * @routine 18DD:060 OrbitSlot16_18DD
 * @run 71:C060
 * @stop C0C1
 * WHAT IT DOES: Spirals toward slot $10 ever faster; cleared once on the other side of it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitSlot16_18DD(uint8_t slot)
{
    AngleExit aim;
    uint8_t value, side;
    Sum low, high;

    fly_by_works(slot, 0xC070, 0xC073);
    value = RD8(OBJ->work_f[slot]);
    low = add_bytes(value, 0x08, false);
    WR8(OBJ->work_f[slot], low.value);
    value = RD8(OBJ->work_e[slot]);
    high = add_bytes(value, 0x00, low.carry);
    WR8(OBJ->work_e[slot], high.value);
    value = RD8(OBJ->x_lo[0x10]);
    WR8(ZP->temp08, value);
    value = RD8(OBJ->x_hi[0x10]);
    WR8(ZP->temp09, value);
    value = RD8(OBJ->y_lo[0x10]);
    WR8(ZP->temp0a, value);
    value = RD8(OBJ->y_hi[0x10]);
    WR8(ZP->temp0b, value);
    jsr_push(0xC09B);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, (uint8_t)(aim.a & 0xF8));
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    value = turn_toward(0xC0AB);
    WR8(OBJ->work_d[slot], value);
    jsr_push(0xC0B1);
    side = LeftOfSlot16_18DD(slot);
    jsr_pop();
    push8(side);                                        /* PHA around the index's subtraction */
    value = (uint8_t)(slot - 0x11);
    side = pull8();
    if (side == table_byte(ORBITER_SIDES, value)) {
        return;
    }
    ClearObject(slot);
}

void abi_OrbitSlot16_18DD(void)
{
    OrbitSlot16_18DD(cpu.x);
}

/*
 * @routine 088B:68F LoadThenByWorkOverOrigin088B
 * @run 70:B68F
 * @stop B6BF
 * WHAT IT DOES: While slot $10 is on the first screen runs its handler by OBJ_WORK_D; else ClearFrame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadThenByWorkOverOrigin088B(uint8_t slot)
{
    uint8_t high, work, low_byte, high_byte, index;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB697);
        WR8(OBJ->work_e[slot], (uint8_t)(slot - 0x12));
        return;
    }
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    high = RD8(OBJ->x_hi[0x10]);
    high |= RD8(OBJ->y_hi[0x10]);
    if (high != 0) {
        (void)ClearFrame(slot);                         /* a branch there */
        return;
    }
    work = RD8(OBJ->work_d[slot]);
    index = (uint8_t)(work << 1);
    low_byte = table_byte(BY_WORK_HANDLERS, index);
    WR8(ZP->temp00, low_byte);
    high_byte = table_byte(BY_WORK_HANDLERS + 1, index);
    WR8(ZP->temp01, high_byte);
    by_work_shim(slot, work, high_byte, RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_LoadThenByWorkOverOrigin088B(void)
{
    LoadThenByWorkOverOrigin088B(cpu.x);
}
