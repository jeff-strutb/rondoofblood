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
#include "calls_b36.h"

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

static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;
    bool marked;

    jsr_push(ret);
    marked = RecordObjectEvent(slot, &stored, &event, &byte);
    abi_ended(l8_of_event(marked, stored, event, byte));
    jsr_pop();
}

/* ROL of A through the carry. */
static void rol_a(void)
{
    bool out = (cpu.a & 0x80) != 0;

    lda((uint8_t)((cpu.a << 1) | ((cpu.p & P_C) != 0 ? 1 : 0)));
    abi_flag(P_C, out);
}

/* The count after either drift: at 0 the state goes on and bit 7 of zField8C is set. */
static void count_then_flag_(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    abi_nz(INC8(OBJ->state[slot]));
    lda(RD8(ZP->field8c));
    lda((uint8_t)(cpu.a | 0x80));
    WR8(ZP->field8c, cpu.a);
}

static void distance_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    distance_sum_exit_shim(PlayerDistanceSum(slot, (cpu.p & P_C) != 0));
    jsr_pop();
}

/* The shared end of the two launches: bit 0 of A picks the angle's centre. */
static void launch_at_angle10CC_(uint8_t slot)
{
    lda((uint8_t)(cpu.a & 0x01));
    cpu.y = cpu.a;
    random_a(0xBFD6);
    lda((uint8_t)(cpu.a & 0x3F));
    add_a((uint8_t)~0x20, true);
    add_a(rd8((uint16_t)(0xBFF0 + cpu.y)), false);
    push8(cpu.a);
    lda(0x40);
    WR8(ZP->temp00, cpu.a);
    lda(0x04);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xBFEC);
    abi_nz(INC8(OBJ->state[slot]));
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
 * @routine 0EBB:103 SoundWhenRouteTwo0EBB
 * @run 70:B103
 * @stop B112
 * WHAT IT DOES: When zField85 is 2: sound $C8 and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundWhenRouteTwo0EBB(uint8_t slot)
{
    lda(RD8(ZP->field85));
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        return;
    }
    sound(0xC8, 0xB10E);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_SoundWhenRouteTwo0EBB(void)
{
    SoundWhenRouteTwo0EBB(cpu.x);
}

/*
 * @routine 0EBB:112 DriftUpThenCount0EBB
 * @run 70:B112
 * @stop B117
 * WHAT IT DOES: A dot up, then the count CountedDrift0EBB ends with (its branch for zField82 3).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DriftUpThenCount0EBB(uint8_t slot)
{
    abi_nz(DEC8(OBJ->y_lo[slot]));
    count_then_flag_(slot);
}

void abi_DriftUpThenCount0EBB(void)
{
    DriftUpThenCount0EBB(cpu.x);
}

/*
 * @routine 0EBB:117 CountedDrift0EBB
 * @run 70:B117
 * @stop B12F
 * WHAT IT DOES: A dot down (up when zField82 is 3) for OBJ_WORK_D frames, then the state on and bit 7 of zField8C set.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountedDrift0EBB(uint8_t slot)
{
    lda(RD8(ZP->field82));
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        DriftUpThenCount0EBB(slot);
        return;
    }
    abi_nz(INC8(OBJ->y_lo[slot]));
    count_then_flag_(slot);
}

void abi_CountedDrift0EBB(void)
{
    CountedDrift0EBB(cpu.x);
}

/*
 * @routine 0EBE:0C3 ChooseByDistance0EBE
 * @run 71:C8C3
 * @stop C8D8
 * WHAT IT DOES: OBJ_WORK_D 0-3 by the low bits of the distance sum.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseByDistance0EBE(uint8_t slot)
{
    distance_(slot, 0xC8C6);
    lda((uint8_t)(cpu.a & 0x07));
    cmp(cpu.a, 0x02);
    if (cpu.a < 0x02) {
        lda(0x03);
    } else {
        cmp(cpu.a, 0x02);
        if (cpu.a == 0x02) {
            lda(0x02);
        } else {
            cmp(cpu.a, 0x03);
            if (cpu.a == 0x03) {
                lda(0x01);
            } else {
                WR8(OBJ->work_d[slot], 0);
                return;
            }
        }
    }
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_ChooseByDistance0EBE(void)
{
    ChooseByDistance0EBE(cpu.x);
}

/*
 * @routine 0EBE:0D8 ChooseByDistanceAndFacing0EBE
 * @run 71:C8D8
 * @stop C901
 * WHAT IT DOES: OBJ_WORK_D 0-3 by the distance sum, and for the other values by whether it faces as the player does.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseByDistanceAndFacing0EBE(uint8_t slot)
{
    distance_(slot, 0xC8DB);
    lda((uint8_t)(cpu.a & 0x07));
    if (cpu.a == 0) {
        lda(0x03);
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        lda(0x02);
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        lda(RD8(OBJ->facing_left[slot]));
        lda((uint8_t)(cpu.a ^ RD8(OBJ->facing_left[0])));
        if (cpu.a == 0) {
            lda(0x01);
            WR8(OBJ->work_d[slot], cpu.a);
            return;
        }
    }
    WR8(OBJ->work_d[slot], 0);
}

void abi_ChooseByDistanceAndFacing0EBE(void)
{
    ChooseByDistanceAndFacing0EBE(cpu.x);
}

/*
 * @routine 161F:1BD RecordWhenRouted161F
 * @run 71:D1BD
 * @stop D1D4
 * WHAT IT DOES: Once zField8C is set: zField83 from the start argument, the object's event recorded, and it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RecordWhenRouted161F(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda(RD8(ZP->field8c));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    WR8(ZP->field83, cpu.a);
    record_event(slot, 0xD1D1);
    ClearObject(slot);
}

void abi_RecordWhenRouted161F(void)
{
    RecordWhenRouted161F(cpu.x);
}

/*
 * @routine 088B:396 AimByPlayerSide088B
 * @run 70:B396
 * @stop B3B5
 * WHAT IT DOES: Faces the player and takes an X speed that way; then AccelUntilStill088B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimByPlayerSide088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        AccelUntilStill088B(slot);
        return;
    }
    jsr_push(0xB39E);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xB3B6 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8((uint16_t)(0xB3B5 + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimByPlayerSide088B(void)
{
    AimByPlayerSide088B(cpu.x);
}

/*
 * @routine 088B:3B9 AccelUntilStill088B
 * @run 70:B3B9
 * @stop B3EE
 * WHAT IT DOES: Frame list 12; except in frame 12, moves along X and changes the speed by facing until it is 0 (state 3), else on to $B141.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AccelUntilStill088B(uint8_t slot)
{
    ldy(0x0C);
    jsr_push(0xB3BE);
    abi_ended(frame_step_exit_shim(StepListByIndex088A(cpu.x, cpu.y)));
    jsr_pop();
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x0C);
    if (cpu.a == 0x0C) {
        return;
    }
    jsr_push(0xB3C8);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    word_index(cpu.a);
    lda(RD8(OBJ->vx_lo[slot]));
    add_a(rd8((uint16_t)(0xB3EE + cpu.y)), false);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(RD8(OBJ->vx_hi[slot]));
    add_a(rd8((uint16_t)(0xB3EF + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda((uint8_t)(cpu.a | RD8(OBJ->vx_lo[slot])));
    if (cpu.a != 0) {
        run_routine(0xB141);
        return;
    }
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_AccelUntilStill088B(void)
{
    AccelUntilStill088B(cpu.x);
}

/*
 * @routine 10CC:7A4 LaunchByArg10CC
 * @run 70:BFA4
 * @stop BFC9
 * WHAT IT DOES: Loads; with an argument thrown by its facing and a random angle by slot $10's, else as LaunchByMotion10CC; then ListThenFall10CC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LaunchByArg10CC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListThenFall10CC(slot);
        return;
    }
    load_record(slot, 0xBFAC);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a == 0) {
        LaunchByMotion10CC(slot);
        return;
    }
    ldy(RD8(OBJ->facing_left[slot]));
    lda(rd8((uint16_t)(0xBFC9 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(0xF4);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xBFC2);
    lda(RD8(OBJ->facing_left[0x10]));
    lda((uint8_t)(cpu.a ^ 0x01));
    launch_at_angle10CC_(slot);
}

void abi_LaunchByArg10CC(void)
{
    LaunchByArg10CC(cpu.x);
}

/*
 * @routine 10CC:7CB LaunchByMotion10CC
 * @run 70:BFCB
 * @stop BFF0
 * WHAT IT DOES: A random angle about the one for the sign of slot $10's X speed, and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LaunchByMotion10CC(uint8_t slot)
{
    lda(RD8(OBJ->vx_hi[0x10]));
    rol_a();
    rol_a();
    launch_at_angle10CC_(slot);
}

void abi_LaunchByMotion10CC(void)
{
    LaunchByMotion10CC(cpu.x);
}

/*
 * @routine 10CC:7F2 ListThenFall10CC
 * @run 70:BFF2
 * @stop C008
 * WHAT IT DOES: Plays the frame list at $C008, cleared at its end; falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenFall10CC(uint8_t slot)
{
    {
        uint8_t y = cpu.y;
        FrameStep step;

        lda(0x08);
        WR8(ZP->temp10, cpu.a);
        lda(0xC0);
        WR8(ZP->temp11, cpu.a);
        jsr_push(0xBFFD);
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xC005);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_ListThenFall10CC(void)
{
    ListThenFall10CC(cpu.x);
}

/*
 * @routine 161B:533 FallToFloorOne161B
 * @run 70:B533
 * @stop B555
 * WHAT IT DOES: Falls until a screen down, then cleared; with OBJ_WORK_E a multiple of 4 it starts kind $9D at its place on the way.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallToFloorOne161B(uint8_t slot)
{
    jsr_push(0xB536);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    jsr_push(0xB539);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(RD8(OBJ->y_hi[slot]));
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->work_e[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xB54D)) {
        return;
    }
    start_at_place(0x9D, 0xB554);
}

void abi_FallToFloorOne161B(void)
{
    FallToFloorOne161B(cpu.x);
}

/*
 * @routine 161B:555 ScatterByFacing161B
 * @run 70:B555
 * @stop B58D
 * WHAT IT DOES: Loads, steps out by its facing, takes a first angle and move, then its speed; then ListAndMove161B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterByFacing161B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListAndMove161B(slot);
        return;
    }
    load_record(slot, 0xB55D);
    ldy(RD8(OBJ->facing_left[slot]));
    lda(rd8((uint16_t)(0xB58D + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    jsr_push(0xB569);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    random_a(0xB56C);
    lda((uint8_t)(cpu.a & 0x1F));
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp00, 0);
    lda(rd8((uint16_t)(0xB58F + cpu.y)));
    velocity_from_a(slot, 0xB578);
    move(slot, 0xB57B);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x04);
    WR8(ZP->temp01, cpu.a);
    ldy(RD8(OBJ->facing_left[slot]));
    lda(rd8((uint16_t)(0xB591 + cpu.y)));
    velocity_from_a(slot, 0xB58C);
}

void abi_ScatterByFacing161B(void)
{
    ScatterByFacing161B(cpu.x);
}

/*
 * @routine 161B:593 ListAndMove161B
 * @run 70:B593
 * @stop B5A2
 * WHAT IT DOES: Plays the frame list at $B5A2 and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListAndMove161B(uint8_t slot)
{
    step_list(slot, 0xB5A2, true, 0xB59E);
    move(slot, 0xB5A1);
}

void abi_ListAndMove161B(void)
{
    ListAndMove161B(cpu.x);
}

/*
 * @routine 12D0:501 StruckDoor12D0
 * @run 6B:9D01
 * @stop 9D67
 * WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, the sub-step 3; the argument's high nibble starts a script, else arguments 2-5 fade the CD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StruckDoor12D0(uint8_t slot)
{
    lda(rd8(StageDoorHeld));
    lda((uint8_t)(cpu.a ^ 0x01));
    lda((uint8_t)(cpu.a & rd8(PlayerDoorReady)));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    if (cpu.a == 0) {
        return;
    }
    cmp(cpu.a, 0x03);
    if (cpu.a >= 0x03) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0x0F));
    lda((uint8_t)(cpu.a + 1));
    WR8(ZP->field8c, cpu.a);
    lda(rd8(CameraMode));
    cmp(cpu.a, 0x01);
    if (cpu.a != 0x01) {
        cmp(cpu.a, 0x18);
    }
    if (cpu.a == 0x01 || cpu.a == 0x18) {
        wr8(CameraMode, 0);
    }
    lda(0x03);
    WR8(ZP->sub_step, cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
    WR8(OBJ->work_e[slot], 0);
    lda(0x04);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0xF0));
    if (cpu.a != 0) {
        WR8(ZP->raster_effect, 0);
        wr8(CameraMode, 0);
        cmp(cpu.a, 0xF0);
        if (cpu.a == 0xF0) {
            return;
        }
        abi_flag(P_C, (cpu.a & 0x08) != 0);
        lda((uint8_t)(cpu.a >> 4));
        lda((uint8_t)(cpu.a | 0x80));
        push8(cpu.x);
        list_channel2(cpu.a, 0x06, 0x9D55);
        pull_x();
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a < 0x02) {
        return;
    }
    cmp(cpu.a, 0x06);
    if (cpu.a >= 0x06) {
        return;
    }
    lda(0x0C);
    (void)vec_cd_fade(0x0C);
    cd_fade_exit_shim(0x0C);
}

void abi_StruckDoor12D0(void)
{
    StruckDoor12D0(cpu.x);
}
