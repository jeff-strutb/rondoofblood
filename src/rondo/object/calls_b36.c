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
#include "calls_lift_c.h"

void abi_LeaveWhenOff088B(void);                           /* object/calls_b43.c */

enum {
    ROUTE_SOUND = 0xC8,
    AIM_SPEEDS = 0xB3B5, ACCEL_LIST = 0x0C, ACCEL_FRAME = 0x0C, ACCEL_STEPS = 0xB3EE,
    LAUNCH_SPEEDS = 0xBFC9, LAUNCH_CENTRES = 0xBFF0, FALL_LIST = 0xC008,
    FALL_KIND = 0x9D,
    SCATTER_STEPS = 0xB58D, SCATTER_ANGLES = 0xB58F, SCATTER_HEADINGS = 0xB591, SCATTER_LIST = 0xB5A2,
    DOOR_LIST_SLOT = 0x06, DOOR_FADE = 0x0C
};

/* The jump to LeaveWhenOff088B (calls_b43.c, still on the registers), with A, X and Y as the add left them. */
static void leave_when_off_shim(uint8_t slot, uint8_t a, uint8_t y)
{
    cpu.a = a;
    abi_nz(a);
    cpu.x = slot;
    cpu.y = y;
    abi_LeaveWhenOff088B();
}

static void velocity_from(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static uint8_t distance_sum(uint8_t slot, bool carry_in, uint16_t ret)
{
    Sum sum;

    jsr_push(ret);
    sum = PlayerDistanceSum(slot, carry_in);
    jsr_pop();
    return sum.value;
}

/* The count after either drift: at 0 the state goes on and bit 7 of zField8C is set. */
static void count_then_flag(uint8_t slot)
{
    uint8_t route;

    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    route = RD8(ZP->field8c);
    WR8(ZP->field8c, (uint8_t)(route | 0x80));
}

/* The shared end of the two launches: bit 0 of bits picks the angle's centre. */
static void launch_at_angle(uint8_t slot, uint8_t bits)
{
    uint8_t side, angle;

    side = (uint8_t)(bits & 0x01);
    angle = (uint8_t)((random_byte(0xBFD6) & 0x3F) - 0x20);
    angle = (uint8_t)(angle + table_byte(LAUNCH_CENTRES, side));
    push8(angle);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x04);
    angle = pull8();
    velocity_from(angle, slot, 0xBFEC);
    INC8(OBJ->state[slot]);
}

/* The registers' C and V as the last add left them, for the routine jumped to. */
static void add_exit_shim(Sum sum)
{
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

/*
 * @routine 0EBB:103 SoundWhenRouteTwo0EBB
 * @run 70:B103
 * @stop B112
 * WHAT IT DOES: When zField85 is 2: sound $C8 and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void SoundWhenRouteTwo0EBB(uint8_t slot, uint8_t y)
{
    if (RD8(ZP->field85) != 0x02) {
        return;
    }
    sound(ROUTE_SOUND, slot, y, 0xB10E);
    INC8(OBJ->state[slot]);
}

void abi_SoundWhenRouteTwo0EBB(void)
{
    SoundWhenRouteTwo0EBB(cpu.x, cpu.y);
}

/*
 * @routine 0EBB:112 DriftUpThenCount0EBB
 * @run 70:B112
 * @stop B117
 * WHAT IT DOES: A dot up, then the count CountedDrift0EBB ends with (its branch for zField82 3).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DriftUpThenCount0EBB(uint8_t slot)
{
    DEC8(OBJ->y_lo[slot]);
    count_then_flag(slot);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountedDrift0EBB(uint8_t slot)
{
    if (RD8(ZP->field82) == 0x03) {
        DriftUpThenCount0EBB(slot);
        return;
    }
    INC8(OBJ->y_lo[slot]);
    count_then_flag(slot);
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
 * Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
 */
void ChooseByDistance0EBE(uint8_t slot, bool carry)
{
    uint8_t pick = (uint8_t)(distance_sum(slot, carry, 0xC8C6) & 0x07);

    if (pick < 0x02) {
        WR8(OBJ->work_d[slot], 0x03);
    } else if (pick == 0x02) {
        WR8(OBJ->work_d[slot], 0x02);
    } else if (pick == 0x03) {
        WR8(OBJ->work_d[slot], 0x01);
    } else {
        WR8(OBJ->work_d[slot], 0);
    }
}

void abi_ChooseByDistance0EBE(void)
{
    ChooseByDistance0EBE(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 0EBE:0D8 ChooseByDistanceAndFacing0EBE
 * @run 71:C8D8
 * @stop C901
 * WHAT IT DOES: OBJ_WORK_D 0-3 by the distance sum, and for the other values by whether it faces as the player does.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
 */
void ChooseByDistanceAndFacing0EBE(uint8_t slot, bool carry)
{
    uint8_t pick, facing;

    pick = (uint8_t)(distance_sum(slot, carry, 0xC8DB) & 0x07);
    if (pick == 0) {
        WR8(OBJ->work_d[slot], 0x03);
        return;
    }
    if (pick == 0x01) {
        WR8(OBJ->work_d[slot], 0x02);
        return;
    }
    if (pick != 0x02) {
        facing = RD8(OBJ->facing_left[slot]);
        if ((uint8_t)(facing ^ RD8(OBJ->facing_left[0])) == 0) {
            WR8(OBJ->work_d[slot], 0x01);
            return;
        }
    }
    WR8(OBJ->work_d[slot], 0);
}

void abi_ChooseByDistanceAndFacing0EBE(void)
{
    ChooseByDistanceAndFacing0EBE(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 161F:1BD RecordWhenRouted161F
 * @run 71:D1BD
 * @stop D1D4
 * WHAT IT DOES: Once zField8C is set: zField83 from the start argument, the object's event recorded, and it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RecordWhenRouted161F(uint8_t slot)
{
    uint8_t arg, nz, stored, event, byte;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);           /* a tail jump */
        return;
    }
    if (RD8(ZP->field8c) == 0) {
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    WR8(ZP->field83, arg);
    jsr_push(0xD1D1);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimByPlayerSide088B(uint8_t slot)
{
    uint8_t facing, index, speed;

    if (RD8(OBJ->substate[slot]) != 0) {
        AccelUntilStill088B(slot);
        return;
    }
    facing = (uint8_t)(side_of_player(slot, 0xB39E) & 0x01);
    WR8(OBJ->facing_left[slot], facing);
    index = (uint8_t)(facing << 1);
    speed = table_byte(AIM_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], speed);
    speed = table_byte(AIM_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], speed);
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AccelUntilStill088B(uint8_t slot)
{
    uint8_t index, speed, either;
    Sum low, high;

    jsr_push(0xB3BE);
    (void)StepListByIndex088A(slot, ACCEL_LIST);
    jsr_pop();
    if (RD8(OBJ->frame[slot]) == ACCEL_FRAME) {
        return;
    }
    move_x(slot, 0xB3C8);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = RD8(OBJ->vx_lo[slot]);
    low = add_bytes(speed, table_byte(ACCEL_STEPS, index), false);
    WR8(OBJ->vx_lo[slot], low.value);
    speed = RD8(OBJ->vx_hi[slot]);
    high = add_bytes(speed, table_byte(ACCEL_STEPS + 1, index), low.carry);
    WR8(OBJ->vx_hi[slot], high.value);
    either = (uint8_t)(high.value | RD8(OBJ->vx_lo[slot]));
    if (either != 0) {
        add_exit_shim(high);
        leave_when_off_shim(slot, either, index);
        return;
    }
    WR8(OBJ->state[slot], 0x03);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LaunchByArg10CC(uint8_t slot)
{
    uint8_t facing, speed;

    if (RD8(OBJ->state[slot]) != 0) {
        ListThenFall10CC(slot);
        return;
    }
    load_record(slot, 0xBFAC);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        LaunchByMotion10CC(slot);
        return;
    }
    facing = RD8(OBJ->facing_left[slot]);
    speed = table_byte(LAUNCH_SPEEDS, facing);
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xF4);
    move(slot, 0xBFC2);
    facing = RD8(OBJ->facing_left[0x10]);
    launch_at_angle(slot, (uint8_t)(facing ^ 0x01));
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LaunchByMotion10CC(uint8_t slot)
{
    uint8_t speed = RD8(OBJ->vx_hi[0x10]);

    launch_at_angle(slot, (uint8_t)(speed >> 7));            /* two ROLs bring bit 7 down to bit 0 */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListThenFall10CC(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list(slot, FALL_LIST, &y, 0xBFFD) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    gravity(slot, 0xC005);
    (void)ApplyVelocity(slot);                               /* a tail jump */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallToFloorOne161B(uint8_t slot)
{
    uint8_t to;

    gravity(slot, 0xB536);
    move_y(slot, 0xB539);
    if (RD8(OBJ->y_hi[slot]) == 0x01) {
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x03) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB54D)) {
        return;
    }
    start_at_place(FALL_KIND, slot, to, 0xB554);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScatterByFacing161B(uint8_t slot)
{
    uint8_t facing, value;

    if (RD8(OBJ->state[slot]) != 0) {
        ListAndMove161B(slot);
        return;
    }
    load_record(slot, 0xB55D);
    facing = RD8(OBJ->facing_left[slot]);
    value = table_byte(SCATTER_STEPS, facing);
    WR8(OBJ->vx_hi[slot], value);
    move_x(slot, 0xB569);
    WR8(ZP->temp01, (uint8_t)(random_byte(0xB56C) & 0x1F));
    WR8(ZP->temp00, 0);
    value = table_byte(SCATTER_ANGLES, facing);
    velocity_from(value, slot, 0xB578);
    move(slot, 0xB57B);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x04);
    facing = RD8(OBJ->facing_left[slot]);
    value = table_byte(SCATTER_HEADINGS, facing);
    velocity_from(value, slot, 0xB58C);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListAndMove161B(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list(slot, SCATTER_LIST, &y, 0xB59E);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StruckDoor12D0(uint8_t slot)
{
    uint8_t value, ready, mode, arg, list;

    value = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    ready = rd8(PlayerDoorReady);
    if ((value & ready) == 0) {
        return;
    }
    value = RD8(OBJ->hit_taken[slot]);
    if (value == 0 || value >= 0x03) {
        return;
    }
    value = (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x0F) + 1);
    WR8(ZP->field8c, value);
    mode = rd8(CameraMode);
    if (mode == 0x01 || mode == 0x18) {
        wr8(CameraMode, 0);
    }
    WR8(ZP->sub_step, 0x03);
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_d[slot], 0x04);
    arg = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0xF0);
    if (arg != 0) {
        WR8(ZP->raster_effect, 0);
        wr8(CameraMode, 0);
        if (arg == 0xF0) {
            return;
        }
        list = (uint8_t)((arg >> 4) | 0x80);
        push8(slot);
        jsr_push(0x9D55);
        (void)StartListChannelKind2(list, DOOR_LIST_SLOT);
        jsr_pop();
        (void)pull8();                                       /* X, which nothing reads after */
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    if (arg < 0x02 || arg >= 0x06) {
        return;
    }
    (void)vec_cd_fade(DOOR_FADE);                            /* a tail jump */
}

void abi_StruckDoor12D0(void)
{
    StruckDoor12D0(cpu.x);
}
