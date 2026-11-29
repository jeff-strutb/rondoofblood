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

static void lda(uint8_t value) { cpu.a = value; abi_nz(value); }

static void cmp(uint8_t reg, uint8_t value)
{
    abi_flag(P_C, reg >= value);
    abi_nz((uint8_t)(reg - value));
}

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz, last;
    bool carry;

    jsr_push(ret);
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
}

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint16_t ret)
{
    CommandCall call;

    lda(command);
    jsr_push(ret);
    call = SoundCommand(command, cpu.x, cpu.y);
    sound_command_exit_shim(command, call);
    jsr_pop();
}

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
static void step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    if (low_first) {
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
    } else {
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    step_frames_exit_shim(step, y);
    jsr_pop();
}

static void clear_slot_in_y(uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(cpu.y);
    jsr_pop();
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint16_t ret)
{
    lda(kind);
    jsr_push(ret);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
}

/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static bool find_from30(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom30(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
}
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    lda(number);
    cpu.x = at_slot;
    abi_nz(at_slot);
    jsr_push(ret);
    list_channel_exit_shim(StartListChannelKind2(cpu.a, cpu.x));
    jsr_pop();
}

static void add_a(uint8_t value, bool carry_in)
{
    Sum sum = add_bytes(cpu.a, value, carry_in);

    lda(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

static void random_a(uint16_t ret)
{
    jsr_push(ret);
    random_exit_shim(NextRandom());
    jsr_pop();
}

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    lda(number);
    cpu.x = at_slot;
    abi_nz(at_slot);
    jsr_push(ret);
    script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
    jsr_pop();
}

static void pull_x(void)
{
    cpu.x = pull8();
    abi_nz(cpu.x);
}

static void ldy(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

/* LDA, ASL, TAY: a word index from an object column. */
static void word_index(uint8_t value)
{
    abi_flag(P_C, (value & 0x80) != 0);
    lda((uint8_t)(value << 1));
    cpu.y = cpu.a;
}

static void velocity_from_a(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
}

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
}
#include "ops6280.h"
#include "leaf_b4.h"
#include "calls_b14.h"
#include "calls_b4.h"
#include "calls_b5.h"
#include "calls_b15.h"
#include "calls_b38.h"
#include "calls_b42.h"
#include "common_objects.h"

/* Resident routines on the registers. */
void abi_SetTimersOf12To15(void);
void abi_SpeedFromRandomRow(void);
void abi_PlaySoundTwo(void);
void abi_ClearStageTimers(void);
void abi_StepListByNumberTable(void);
void abi_ClearFrame(void);

/* A routine of the same overlay called by the JSR whose return address is ret - 1. */
static void sub_(void (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    to(slot);
    jsr_pop();
}

static void put_(uint16_t column, uint8_t slot, uint8_t value)
{
    lda(value);
    WR8_IDX(column, slot, cpu.a);
}

/* Byte `at` + Y of a table to a column. */
static void from_(uint16_t column, uint8_t slot, uint16_t at)
{
    lda(rd8((uint16_t)(at + cpu.y)));
    WR8_IDX(column, slot, cpu.a);
}

static void asl_(void)
{
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
}

static void tay_(void)
{
    cpu.y = cpu.a;
}

static void state_(uint8_t slot, uint8_t state)
{
    put_(COL(OBJ->state), slot, state);
}

static void angle_to_player_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(AngleToPlayer(slot));
    jsr_pop();
}

static void turn_(uint16_t ret)
{
    TurnAngleResult turned;

    jsr_push(ret);
    turned = TurnAngleToward();
    turn_angle_exit_shim(turned);
    jsr_pop();
}

static void y_from_arg_(uint8_t base)
{
    cpu.a = cpu.x;
    add_a((uint8_t)~base, true);
}

static void sxy_(void)
{
    uint8_t t = cpu.x;

    cpu.x = cpu.y;
    cpu.y = t;
}

/* JSR to a vector for an angle: what it leaves on the registers. */
static void angle_(AngleExit (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(to(slot));
    jsr_pop();
}

static void stop_here_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* The state's handler from the word table at `table`, through zTemp00-zTemp01. */
static void run_by_a_(uint16_t table)
{
    word_index(cpu.a);
    lda(rd8((uint16_t)(table + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(table + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/* JSR to a routine on the registers. */
static void abi_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void find_(uint16_t ret)
{
    (void)find_from30(ret);
}

static void probe_(uint8_t slot, uint8_t height, uint8_t request, uint16_t ret)
{
    lda(height);
    WR8(ZP->product.mid, cpu.a);
    lda(request);
    jsr_push(ret);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
}

/* The tail of HomeAroundSlot16_13FC (its code from the compare of the angles on, A the new angle). */
static void home_tail_(uint8_t slot)
{
    add_a((uint8_t)~RD8(ZP->temp02), true);
    add_a(0x04, false);
    cmp(cpu.a, 0x08);
    if (cpu.a < 0x08) {
        lda(RD8(OBJ->work_e[slot]));
        cmp(cpu.a, rd8(WorkByteA));
        if ((cpu.p & P_C) != 0) {
            lda(rd8(WorkByteA));
            WR8(OBJ->work_e[slot], cpu.a);
            WR8(OBJ->work_f[slot], 0);
            return;
        }
        lda(RD8(OBJ->work_f[slot]));
        add_a(rd8(WorkByteB), false);
        WR8(OBJ->work_f[slot], cpu.a);
        lda(RD8(OBJ->work_e[slot]));
        add_a(0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->work_f[slot]));
    add_a((uint8_t)~rd8(StreamStepLo), true);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
}

static void shared3_(uint8_t a, uint8_t b, uint8_t c)
{
    lda(a);
    wr8(WorkByteA, cpu.a);
    lda(b);
    wr8(WorkByteB, cpu.a);
    lda(c);
    wr8(StreamStepLo, cpu.a);
}

static void temps_(uint8_t t8, uint8_t t9, uint8_t ta, uint8_t tb)
{
    lda(t8);
    WR8(ZP->temp08, cpu.a);
    lda(t9);
    WR8(ZP->temp09, cpu.a);
    lda(ta);
    WR8(ZP->temp0a, cpu.a);
    lda(tb);
    WR8(ZP->temp0b, cpu.a);
}

/* A DB bank of the stage's set in MPR6, the routine at `to` there, then bank 9's back. */
static void in_bank12_(uint16_t to, uint16_t ret)
{
    lda(0x0C);
    add_a(RD8(ZP->ram_base_bank), false);
    tam(0x40, cpu.a);
    call_routine(ret, to);
    lda(0x09);
    add_a(RD8(ZP->ram_base_bank), false);
    tam(0x40, cpu.a);
}

/* A tail JMP to LoadObjectRecord's vector. */
static void load_record_tail_(uint8_t slot)
{
    uint8_t nz, last;
    bool carry;

    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
}

/*
 * @routine 0EBB:22B LoadFrameByArgSet6_0EBB
 * @run 70:B22B
 * @stop B23F
 * WHAT IT DOES: Once: loads, takes the frame from the start argument, sprite set 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFrameByArgSet6_0EBB(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        return;
    }
    load_record(slot, 0xB233);
    lda(RD8(OBJ->start_arg[slot]));
    WR8(OBJ->frame[slot], cpu.a);
    put_(COL(OBJ->sprite_set), slot, 0x06);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobByScrollBit0EBC(uint8_t slot)
{
    sub_(LoadFrameByArgSet6_0EBB, slot, 0xBAFC);
    lda(rd8(ScrollYLo));
    lda((uint8_t)(cpu.a ^ rd8(0x3E54)));
    lda((uint8_t)(cpu.a & 0x40));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->y_lo[slot]));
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
 * Entry: Exit: as the last call, compare or load left them.
 */
void CallD400InBank12_0EBA(void)
{
    in_bank12_(0xD400, 0xAC23);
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
 * Entry: Exit: as the last call, compare or load left them.
 */
void CallD403InBank12_0EBA(void)
{
    in_bank12_(0xD403, 0xAC35);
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
 * Entry: Exit: as the last call, compare or load left them.
 */
void CallD406InBank12_0EBA(void)
{
    in_bank12_(0xD406, 0xAC47);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StateThenFrameByWork0EBD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    FrameByWorkOrRun0EBD(slot);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FrameByWorkOrRun0EBD(uint8_t slot)
{
    if ((cpu.p & P_Z) == 0) {
        CountThenKind9B_0EBD(slot);
        return;
    }
    load_record(slot, 0xC0C2);
    ldy(RD8(OBJ->work_d[slot]));
    from_(COL(OBJ->frame), slot, 0xC0CE);
    LoopFlagBit00EBC_183(slot);
}

void abi_FrameByWorkOrRun0EBD(void)
{
    FrameByWorkOrRun0EBD(cpu.x);
}

/*
 * @routine 0EBD:0D9 CountThenKind9B_0EBD
 * @run 71:C0D9
 * @stop C0ED
 * WHAT IT DOES: Falls until OBJ_WORK_E runs out, then becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenKind9B_0EBD(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        put_(COL(OBJ->kind), slot, 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    jsr_push(0xC0EA);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(slot));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenHold16CC(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    add_a(0x02, false);
    WR8(OBJ->work_d[slot], cpu.a);
    cmp(cpu.x, 0x11);
    if (cpu.x != 0x11) {
        return;
    }
    sub_(HoldPlayer16CC, slot, 0xBA96);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceThenChoose0EBE(uint8_t slot)
{
    jsr_push(0xC878);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    WR8(OBJ->work_d[slot], 0);
    sub_(ChooseActByDistance0EBE, slot, 0xC883);
    abi_nz(INC8(OBJ->state[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RandomRowThenFall088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        LandWithRow4_088B(slot);
        return;
    }
    abi_(abi_SetTimersOf12To15, 0xB0DB);
    abi_(abi_SpeedFromRandomRow, 0xB0DE);
    stop_here_(slot);
    abi_nz(INC8(OBJ->substate[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandWithRow4_088B(uint8_t slot)
{
    ldy(0x04);
    jsr_push(0xB12E);
    abi_ended(frame_step_exit_shim(StepListByIndex088A(cpu.x, cpu.y)));
    jsr_pop();
    lda(0x04);
    jsr_push(0xB133);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        LeaveWhenOff088B(slot);
        return;
    }
    abi_(abi_ClearStageTimers, 0xB138);
    state_(slot, 0x03);
    abi_(abi_PlaySoundTwo, 0xB140);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeaveWhenOff088B(uint8_t slot)
{
    lda(RD8(OBJ->x_hi[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[slot])));
    if (cpu.a == 0) {
        lda(RD8(OBJ->y_lo[slot]));
        cmp(cpu.a, 0x10);
        if (cpu.a >= 0x10) {
            lda(RD8(OBJ->x_lo[slot]));
            cmp(cpu.a, 0x10);
            if (cpu.a >= 0x10) {
                cmp(cpu.a, 0xF0);
                if (cpu.a < 0xF0) {
                    return;
                }
            }
        }
    }
    sound(0x54, 0xB160);
    sound(0x02, 0xB165);
    abi_(abi_ClearStageTimers, 0xB168);
    stop_here_(slot);
    put_(COL(OBJ->work_e), slot, 0x10);
    state_(slot, 0x0A);
}

void abi_LeaveWhenOff088B(void)
{
    LeaveWhenOff088B(cpu.x);
}

/*
 * @routine 0E0C:587 LoadHeadingByArg0E0C
 * @run 70:BD87
 * @stop BDA1
 * WHAT IT DOES: Loads and takes a heading by the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadHeadingByArg0E0C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListAndMove0E0C_5A8(slot);
        return;
    }
    load_record(slot, 0xBD8F);
    lda(0x80);
    WR8(ZP->temp00, cpu.a);
    lda(0x03);
    WR8(ZP->temp01, cpu.a);
    ldy(RD8(OBJ->start_arg[slot]));
    lda(rd8((uint16_t)(0xBDA1 + cpu.y)));
    velocity_from_a(slot, 0xBDA0);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListAndMove0E0C_5A8(uint8_t slot)
{
    step_list(slot, 0xBDB7, true, 0xBDB3);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChaseNear0EBE(uint8_t slot)
{
    sub_(AnimateThenDrift0EBE, slot, 0xCB5A);
    jsr_push(0xCB5D);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->work_e[slot], cpu.a);
    near_x(slot, 0xCB65);
    cmp(cpu.a, 0x4C);
    if (cpu.a < 0x4C) {
        state_(slot, 0x03);
    }
    TurnAtEdges0EBE(slot);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RetreatFar0EBE(uint8_t slot)
{
    sub_(AnimateThenDrift0EBE, slot, 0xCC47);
    jsr_push(0xCC4A);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_e[slot], cpu.a);
    near_x(slot, 0xCC54);
    cmp(cpu.a, 0x6C);
    if (cpu.a >= 0x6C) {
        state_(slot, 0x02);
    }
    TurnAtEdges0EBE(slot);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnAtEdges0EBE(uint8_t slot)
{
    probe_(slot, 0x04, 0x09, 0xCC0A);
    lda(rd8(0x26F3));
    lda((uint8_t)(cpu.a & rd8(0x26F4)));
    lda((uint8_t)(cpu.a & rd8(0x26F5)));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        probe_(slot, 0x04, 0x22, 0xCC20);
        lda((uint8_t)(cpu.a & 0x02));
        if (cpu.a == 0) {
            abi_nz(DEC8(OBJ->work_d[slot]));
            if ((cpu.p & P_Z) == 0) {
                return;
            }
            stop_here_(slot);
            state_(slot, 0x04);
            return;
        }
    }
    stop_here_(slot);
    WR8(OBJ->substate[slot], 0);
    state_(slot, 0x05);
}

void abi_TurnAtEdges0EBE(void)
{
    TurnAtEdges0EBE(cpu.x);
}

/*
 * @routine 13FD:37E MoveUntilBothReady13FD
 * @run 71:C37E
 * @stop C39D
 * WHAT IT DOES: Moves until slots $11 and $12 are both at substate 2, then the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveUntilBothReady13FD(uint8_t slot)
{
    sub_(MoveTurningToSlot0_13FD, slot, 0xC381);
    lda(RD8(OBJ->substate[0x11]));
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        return;
    }
    lda(RD8(OBJ->substate[0x12]));
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        return;
    }
    put_(COL(OBJ->work_d), slot, 0x00);
    put_(COL(OBJ->work_e), slot, 0x80);
    abi_nz(INC8(OBJ->state[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeSpawningThenRest16CB(uint8_t slot)
{
    sub_(SpawnFromCount32_16CB, slot, 0xB572);
    sub_(HomeOnPoint16CB, slot, 0xB575);
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        return;
    }
    lda(RD8(OBJ->kind[0x16]));
    if (cpu.a != 0) {
        return;
    }
    abi_nz(DEC8(OBJ->work_h[slot]));
    state_(slot, 0x02);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FourPiecesThenCount0EBF(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xD50C);
        cpu.y = 0;
        do {
            push8(cpu.y);
            sub_(PieceWhenDue0EBF, slot, 0xD511);
            cpu.y = pull8();
            cpu.y = (uint8_t)(cpu.y + 1);
            cmp(cpu.y, 0x04);
        } while (cpu.y < 0x04);
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a == 0) {
        PieceWhenDue0EBF(slot);
        return;
    }
    abi_nz(DEC8(OBJ->work_d[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PieceWhenDue0EBF(uint8_t slot)
{
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        PieceAtLevelEnd0EBF(slot);
        return;
    }
    abi_nz(INC8(OBJ->work_e[slot]));
    jsr_push(0xD52C);
    abi_ClearOneEmptyOf20to27_0EBF();
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        push8(cpu.y);
        lda(RD8(OBJ->work_e[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        tay_();
        lda(rd8((uint16_t)(0xD542 + cpu.y)));
        cpu.y = pull8();
        jsr_push(0xD53C);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        put_(COL(OBJ->work_d), slot, 0x80);
    }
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PieceAtLevelEnd0EBF(uint8_t slot)
{
    lda(rd8(ScrollXHiScreen));
    cmp(cpu.a, rd8(ScrollXMaxHi));
    if ((cpu.p & P_Z) != 0) {
        return;
    }
    lda(rd8(ScrollXMaxHi));
    add_a((uint8_t)~rd8(ScrollXHiScreen), true);
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        lda(rd8(ScrollXLo));
        cmp(cpu.a, 0xC0);
        if (cpu.a >= 0xC0) {
            return;
        }
    }
    cpu.y = 0x10;
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        if (cpu.a == 0) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x13);
        if (cpu.y >= 0x13) {
            return;
        }
    }
    clear_slot_in_y(0xD574);
    start_at_place(0x38, 0xD579);
    put_(COL(OBJ->work_d), slot, 0xF8);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeWithCues16CB(uint8_t slot)
{
    sub_(HomeOnPoint16CB, slot, 0xB40E);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) != 0) {
        EndHoming16CB(slot);
        return;
    }
    cpu.y = 0;
    for (;;) {
        lda(RD8(OBJ->work_d[slot]));
        cmp(cpu.a, rd8((uint16_t)(0xB42D + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB42D + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x05);
        if (cpu.y >= 0x05) {
            return;
        }
    }
    push8(cpu.x);
    lda(rd8((uint16_t)(0xB432 + cpu.y)));
    script_at(cpu.a, 0x05, 0xB42B);
    pull_x();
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void EndHoming16CB(uint8_t slot)
{
    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xB43E);
    play_track_exit_shim(CdPlayAgain(cpu.x, cpu.y));
    jsr_pop();
    lda(RD8(ZP->field8e));
    lda((uint8_t)(cpu.a | 0x04));
    WR8(ZP->field8e, cpu.a);
    WR8(OBJ->work_e[slot], 0);
    put_(COL(OBJ->hitbox_on), slot, 0x02);
    abi_nz(INC8(OBJ->state[slot]));
    WR8(OBJ->substate[slot], 0);
}

void abi_EndHoming16CB(void)
{
    EndHoming16CB(cpu.x);
}

/*
 * @routine 18DC:710 LoadAimByFacing18DC
 * @run 70:BF10
 * @stop BF39
 * WHAT IT DOES: Loads, steps by facing and takes a speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAimByFacing18DC(uint8_t slot)
{
    abi_nz(INC8(OBJ->work_d[slot]));
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FlyAccelDropping18DC(slot);
        return;
    }
    load_record(slot, 0xBF1B);
    ldy(RD8(OBJ->facing_left[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xBF39);
    jsr_push(0xBF27);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vx_lo), slot, 0xBF3B);
    from_(COL(OBJ->vx_hi), slot, 0xBF3C);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyAccelDropping18DC(uint8_t slot)
{
    step_list(slot, 0xBF8F, true, 0xBF4E);
    move(slot, 0xBF51);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    lda(RD8(OBJ->vx_lo[slot]));
    add_a(rd8((uint16_t)(0xBF3F + cpu.y)), false);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(RD8(OBJ->vx_hi[slot]));
    add_a(rd8((uint16_t)(0xBF40 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(0x8E);
    push8(cpu.x);
    list_channel2(cpu.a, 0x05, 0xBF71);
    pull_x();
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xBF7C)) {
        return;
    }
    start_at_place(0x2A, 0xBF83);
    lda(0x01);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->facing_left[cpu.y], cpu.a);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitThenAct13FC(uint8_t slot)
{
    step_list(slot, 0xBAF7, true, 0xBAD4);
    shared3_(0x06, 0x20, 0x20);
    sub_(TimeThenOrbit13FC, slot, 0xBAE6);
    lda(RD8(OBJ->work_i[0x10]));
    if (cpu.a == 0) {
        return;
    }
    WR8(OBJ->work_l[slot], cpu.a);
    state_(slot, 0x03);
    WR8(OBJ->substate[slot], 0);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitThenAct13FD(uint8_t slot)
{
    step_list(slot, 0xBAF7, true, 0xC1BE);
    shared3_(0x04, 0x40, 0x20);
    sub_(TimeThenOrbit13FC, slot, 0xC1D0);
    lda(RD8(OBJ->work_i[0x10]));
    if (cpu.a == 0) {
        return;
    }
    WR8(OBJ->work_l[slot], cpu.a);
    state_(slot, 0x03);
    WR8(OBJ->substate[slot], 0);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitCountThenRaster13FC(uint8_t slot)
{
    step_list(slot, 0xBAF7, true, 0xBD4E);
    put_(COL(OBJ->work_g), slot, 0x08);
    shared3_(0x02, 0x04, 0x04);
    sub_(HomeAroundSlot16_13FC, slot, 0xBD65);
    abi_nz(DEC8(OBJ->work_i[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(0x0B);
    WR8(ZP->raster_effect, cpu.a);
    lda(0xBF);
    WR8(ZP->raster_arg, cpu.a);
    put_(COL(OBJ->hitbox_on), slot, 0x02);
    stop_here_(slot);
    put_(COL(OBJ->work_i), slot, 0x03);
    abi_nz(INC8(OBJ->substate[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopWhileTimed13FC(uint8_t slot)
{
    step_list(slot, 0xBCE9, true, 0xBC73);
    sub_(KnockAwayWhenHit13FC, slot, 0xBC76);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xBC86);
    move(slot, 0xBC89);
    shared3_(0x02, 0x0C, 0x04);
    temps_(0x10, 0x00, 0xE0, 0xFF);
    angle_(AngleToPlayerOffset, slot, 0xBCAB);
    WR8(ZP->temp02, cpu.a);
    lda(0x02);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBCB9);
    lda((uint8_t)(cpu.a & 0xFE));
    WR8(OBJ->work_d[slot], cpu.a);
    jsr_push(0xBCC1);
    home_tail_(slot);
    jsr_pop();
    lda(RD8(OBJ->work_i[slot]));
    add_a((uint8_t)~0x01, true);
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_h[slot], cpu.a);
    lda((uint8_t)(cpu.a | RD8(OBJ->work_i[slot])));
    if (cpu.a != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    put_(COL(OBJ->work_c), slot, 0x02);
    stop_here_(slot);
    abi_nz(INC8(OBJ->substate[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopWhileTimed13FD(uint8_t slot)
{
    step_list(slot, 0xBCE9, true, 0xC213);
    sub_(KnockAwayWhenHit13FC, slot, 0xC216);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC226);
    move(slot, 0xC229);
    shared3_(0x02, 0x0A, 0x02);
    temps_(0xF0, 0xFF, 0x20, 0x00);
    angle_(AngleToPlayerOffset, slot, 0xC24B);
    WR8(ZP->temp02, cpu.a);
    lda(0x02);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC259);
    lda((uint8_t)(cpu.a & 0xFE));
    WR8(OBJ->work_d[slot], cpu.a);
    jsr_push(0xC261);
    home_tail_(slot);
    jsr_pop();
    lda(RD8(OBJ->work_i[slot]));
    add_a((uint8_t)~0x01, true);
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_h[slot], cpu.a);
    lda((uint8_t)(cpu.a | RD8(OBJ->work_i[slot])));
    if (cpu.a != 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    put_(COL(OBJ->work_c), slot, 0x02);
    stop_here_(slot);
    abi_nz(INC8(OBJ->substate[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAimScattered10CD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListMoveUntil10CD(slot);
        return;
    }
    load_record(slot, 0xC1A9);
    angle_to_player_(slot, 0xC1AC);
    push8(cpu.a);
    random_a(0xC1B0);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xC1D0 + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(0xC1D1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    random_a(0xC1C1);
    lda((uint8_t)(cpu.a & 0x3F));
    add_a((uint8_t)~0x20, true);
    WR8(ZP->temp02, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    add_a(RD8(ZP->temp02), false);
    velocity_from_a(slot, 0xC1CF);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveUntil10CD(uint8_t slot)
{
    step_list(slot, 0xC1F8, true, 0xC1E3);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    move(slot, 0xC1EB);
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x70);
    if (cpu.a == 0x70) {
        put_(COL(OBJ->hitbox_on), slot, 0x02);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnByScreenSide0EBC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    sub_(RasterByScreenSide0EBC, slot, 0xB82E);
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        return;
    }
    if (!find_from30(0xB836)) {
        return;
    }
    clear_slot_in_y(0xB83B);
    start_at_place(0xA3, 0xB840);
    lda(0xB8);
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    lda(0xC0);
    add_a(RD8(OBJ->x_lo[cpu.y]), false);
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    lda(0xFF);
    add_a(RD8(OBJ->x_hi[cpu.y]), (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    put_(COL(OBJ->work_d), slot, 0x80);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenScatter0F6B(void)
{
    abi_(abi_StepListByNumberTable, 0xB69B);
    op_tst(0x07, RD8(ZP->wave_counter));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    cpu.y = 0x12;
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        if (cpu.a == 0) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x20);
        if (cpu.y == 0x20) {
            return;
        }
    }
    clear_slot_in_y(0xB6B0);
    start_at_place(0x9C, 0xB6B5);
    sxy_();
    random_a(0xB6B9);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x0F, true);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    jsr_push(0xB6C4);
    axis_move_exit_shim(ApplyVelocityX(cpu.x));
    jsr_pop();
    random_a(0xB6C7);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x0F, true);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xB6D2);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    sxy_();
}

void abi_ListThenScatter0F6B(void)
{
    ListThenScatter0F6B();
}

/*
 * @routine 10CD:39D RearmWhileLow10CD
 * @run 71:C39D
 * @stop C3D9
 * WHAT IT DOES: While the player is low, starts copies of its works as its delay runs out.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RearmWhileLow10CD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xC3A5);
        return;
    }
    lda(RD8(OBJ->y_hi[0]));
    if ((cpu.p & P_N) == 0) {
        bool low = cpu.a != 0;

        if (!low) {
            lda(RD8(OBJ->y_lo[0]));
            cmp(cpu.a, 0xF0);
            low = cpu.a >= 0xF0;
        }
        if (low) {
            lda(RD8(OBJ->work_d[slot]));
            if (cpu.a == 0) {
                WR8(ZP->temp00, 0);
                sub_(StartCopyOfWorks10CD_3D9, slot, 0xC3BD);
                lda(RD8(ZP->temp00));
                if (cpu.a != 0) {
                    random_a(0xC3C4);
                    lda((uint8_t)(cpu.a & 0x0F));
                    add_a(0x06, false);
                    WR8(OBJ->work_d[slot], cpu.a);
                    abi_nz(INC8(OBJ->work_f[slot]));
                    return;
                }
            }
        }
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripAbove16CC(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a != 0) {
        return;
    }
    lda((uint8_t)(cpu.a & 0x0F));
    if (cpu.a == 0) {
        sound(0x19, 0xB83E);
    }
    find_(0xB841);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    start_at_place(0x9A, 0xB848);
    lda(0xC2);
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    lda(0x01);
    WR8(OBJ->work_d[cpu.y], cpu.a);
    random_a(0xB855);
    lda((uint8_t)(cpu.a & 0x07));
    WR8(OBJ->work_e[cpu.y], cpu.a);
    sxy_();
    random_a(0xB85E);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x08, true);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    jsr_push(0xB869);
    axis_move_exit_shim(ApplyVelocityX(cpu.x));
    jsr_pop();
    WR8(OBJ->vx_hi[cpu.x], 0);
    sxy_();
}

void abi_DripAbove16CC(void)
{
    DripAbove16CC(cpu.x);
}

/*
 * @routine 18DD:017 LoadOrbiter18DD
 * @run 71:C017
 * @stop C054
 * WHAT IT DOES: Loads a piece at its place by slot, then OrbitSlot16_18DD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOrbiter18DD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        OrbitSlot16_18DD(slot);
        return;
    }
    load_record(slot, 0xC01F);
    y_from_arg_(0x11);
    tay_();
    from_(COL(OBJ->work_d), slot, 0xC054);
    lda(cpu.y);
    asl_();
    tay_();
    from_(COL(OBJ->x_lo), slot, 0xC058);
    from_(COL(OBJ->y_lo), slot, 0xC059);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    put_(COL(OBJ->work_f), slot, 0x00);
    put_(COL(OBJ->work_e), slot, 0x00);
    put_(COL(OBJ->sprite_attr), slot, 0x10);
    put_(COL(OBJ->frame), slot, 0x12);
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitSlot16_18DD(uint8_t slot)
{
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC070);
    move(slot, 0xC073);
    lda(RD8(OBJ->work_f[slot]));
    add_a(0x08, false);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->x_lo[0x10]));
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0x10]));
    WR8(ZP->temp09, cpu.a);
    lda(RD8(OBJ->y_lo[0x10]));
    WR8(ZP->temp0a, cpu.a);
    lda(RD8(OBJ->y_hi[0x10]));
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xC09B);
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(ZP->temp02, cpu.a);
    lda(0x08);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC0AB);
    WR8(OBJ->work_d[slot], cpu.a);
    jsr_push(0xC0B1);
    left_of_slot16_exit_shim(LeftOfSlot16_18DD(slot));
    jsr_pop();
    push8(cpu.a);
    y_from_arg_(0x11);
    tay_();
    cpu.a = pull8();
    abi_nz(cpu.a);
    cmp(cpu.a, rd8((uint16_t)(0xC0C1 + cpu.y)));
    if ((cpu.p & P_Z) != 0) {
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
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenByWorkOverOrigin088B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB697);
        y_from_arg_(0x12);
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    lda(RD8(OBJ->x_hi[0x10]));
    lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[0x10])));
    if (cpu.a != 0) {
        abi_ClearFrame();
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    run_by_a_(0xB6BF);
}

void abi_LoadThenByWorkOverOrigin088B(void)
{
    LoadThenByWorkOverOrigin088B(cpu.x);
}
