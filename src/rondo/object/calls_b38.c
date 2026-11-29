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
#include "calls_b38.h"
#include "calls_lift_c.h"
#include "calls_b5.h"
#include "calls_b9.h"
#include "calls_b11.h"
#include "calls_b14.h"
#include "calls_b22.h"
#include "calls_b26.h"
#include "calls_b34.h"
#include "calls_b37.h"
#include "leaf_b3.h"
#include "common_objects.h"
#include "hit_checks_b2.h"
#include "stage_enemies_l7.h"

enum {
    PUSH_LINE = 0x9A,
    CARRY_STATES = 0xC761, CHECK_STATES = 0xBF9B, HIT_STATES = 0xC18B,
    ACT_BY_DISTANCE = 0xC8AD, ACT_HANDLERS = 0xC8BD,
    COPY_FROM = 0xB3DC, COPY_TO = 0x7D00, COPY_FIRST = 0x10,
    FALL_HEIGHT = 0x04, FALL_GRAVITY = 0x20,
    LAND_ROW = 0x0C, FIRST_ROW = 0x0A, LAST_ROW = 0x0E, LAND_HEIGHT = 0x04,
    SPILL_KIND = 0x9C,
    BOB_STEP = 0x0B, BOB_LIST = 0xCB01,
    REARM_WAIT = 0xC0,
    AIM_LIST = 0xB901,
    THROW_0B4C_COUNTS = 0xBEC3, THROW_0B4C_SPEEDS = 0xBED3, THROW_117D_COUNTS = 0xC7D3, THROW_117D_SPEEDS = 0xC7DB,
    THROW_12DB_COUNTS = 0xB816, THROW_12DB_SPEEDS = 0xB81E,
    SHED_LIST = 0xB972, SHED_KIND = 0x9C,
    DRIP_LIST = 0xB682,
    WINDOW_LIST = 0xB8AB
};

/* The jump through a table of handlers by pick: the word read into zTemp00-01, then A its high byte, Y twice the
 * pick, C the pick's bit 7. */
static void jump_by_shim(uint8_t slot, uint8_t pick, uint16_t table)
{
    uint8_t index = (uint8_t)(pick << 1);
    uint8_t low, high;

    low = table_byte(table, index);
    WR8(ZP->temp00, low);
    high = table_byte((uint16_t)(table + 1), index);
    WR8(ZP->temp01, high);
    cpu.a = high;
    abi_nz(high);
    cpu.x = slot;
    cpu.y = index;
    abi_flag(P_C, (pick & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/* ListByRowThenBox101C leaves Y the hit box's row, which the landing test takes in. */
static uint8_t box_row_shim(void)
{
    return cpu.y;
}

static void restart_two_shim(uint8_t slot)
{
    cpu.x = slot;
    RestartIntoStateTwo101B(slot);                           /* a tail jump */
}

/* The C a move leaves. */
static bool move_carry_shim(AxisMove moved)
{
    axis_move_exit_shim(moved);
    return (cpu.p & P_C) != 0;
}

void throw_exit_shim(ThrowEnd end)
{
    cpu.x = end.slot;
    cpu.y = end.y;
    abi_flag(P_C, end.carry);
}

/* DebrisBelow0EBB (calls_b9.c) takes X from the registers. */
static void debris_below_shim(uint8_t slot, uint8_t y)
{
    cpu.x = slot;
    jsr_push(0xB3DD);
    DebrisBelow0EBB(slot, y);
    jsr_pop();
}

/* The piece thrown on a matched count: a free slot, the kind at this place, a sound when ret_sound is given, the
 * speeds of the entry, and a first move. X indexes the speeds and then the piece, the object's slot kept in
 * zRichterObject. */
static ThrowEnd throw_piece(uint8_t slot, uint8_t entry, uint8_t kind, uint16_t speeds, uint8_t command,
                            uint16_t ret_find, uint16_t ret_start, uint16_t ret_sound, uint16_t ret_move)
{
    uint8_t to, index, value;
    AxisMove moved;
    ThrowEnd end = { 0 };

    wr8(zRichterObject, slot);
    wr8(zHitSlot, entry);
    if (!find_slot(FindFreeSlotFrom30, &to, ret_find)) {
        end.slot = slot;
        end.y = to;
        return end;
    }
    start_at_place(kind, slot, to, ret_start);
    if (ret_sound != 0) {
        sound(command, slot, to, ret_sound);
    }
    index = (uint8_t)(rd8(zHitSlot) << 1);
    value = table_byte(speeds, index);
    WR8(OBJ->vx_hi[to], value);
    value = table_byte((uint16_t)(speeds + 1), index);
    WR8(OBJ->vy_hi[to], value);
    jsr_push(ret_move);
    moved = ApplyVelocity(to);
    jsr_pop();
    end.carry = move_carry_shim(moved);
    end.y = to;
    end.slot = rd8(zRichterObject);
    return end;
}

/*
 * @routine 0EBB:3CD FallToPushLine0EBB
 * @run 70:B3CD
 * @stop B3E4
 * WHAT IT DOES: Falls; from Y $9A the debris and the state on; pushes the player it hits.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (the debris keeps it). Exit: no caller reads a register after it.
 */
void FallToPushLine0EBB(uint8_t slot, uint8_t y)
{
    jsr_push(0xB3D0);
    FallUpToSpeed7_0EBB(slot);
    jsr_pop();
    move_y(slot, 0xB3D3);
    if (RD8(OBJ->y_lo[slot]) >= PUSH_LINE) {
        debris_below_shim(slot, y);
        INC8(OBJ->state[slot]);
    }
    jsr_push(0xB3E3);
    (void)PushOnWhenHit0EBC(slot);
    jsr_pop();
}

void abi_FallToPushLine0EBB(void)
{
    FallToPushLine0EBB(cpu.x, cpu.y);
}

/*
 * @routine 12DD:74C CarryThenByState12DD
 * @run 71:C74C
 * @stop C761
 * WHAT IT DOES: Carries the player, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void CarryThenByState12DD(uint8_t slot, uint8_t y)
{
    jsr_push(0xC74F);
    PlatformCarry12DD(slot, y);
    jsr_pop();
    jump_by_shim(slot, RD8(OBJ->state[slot]), CARRY_STATES);
}

void abi_CarryThenByState12DD(void)
{
    CarryThenByState12DD(cpu.x, cpu.y);
}

/*
 * @routine 161C:77D ChecksThenByState161C
 * @run 70:BF7D
 * @stop BF9B
 * WHAT IT DOES: Counts, the hit checks, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChecksThenByState161C(uint8_t slot)
{
    INC8(OBJ->work_e[slot]);
    jsr_push(0xBF83);
    HitCheckByState161C(slot);
    jsr_pop();
    jsr_push(0xBF86);
    StartByPlayerSide161D(slot);
    jsr_pop();
    jsr_push(0xBF89);
    HitStopToState5_161D(slot);
    jsr_pop();
    jump_by_shim(slot, RD8(OBJ->state[slot]), CHECK_STATES);
}

void abi_ChecksThenByState161C(void)
{
    ChecksThenByState161C(cpu.x);
}

/*
 * @routine 0EBD:173 HitCheckThenByState0EBD
 * @run 71:C173
 * @stop C18B
 * WHAT IT DOES: The hit check, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HitCheckThenByState0EBD(uint8_t slot)
{
    jsr_push(0xC176);
    HitBecomesKind38_0EBD(slot);
    jsr_pop();
    (void)RD8(OBJ->state[slot]);                             /* the original loads the state twice */
    jump_by_shim(slot, RD8(OBJ->state[slot]), HIT_STATES);
}

void abi_HitCheckThenByState0EBD(void)
{
    HitCheckThenByState0EBD(cpu.x);
}

/*
 * @routine 0EBE:087 ChooseActByDistance0EBE
 * @run 71:C887
 * @stop C8AD
 * WHAT IT DOES: A weak hit chooses 2; else by the distance along X in steps of 16, the table's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChooseActByDistance0EBE(uint8_t slot)
{
    uint8_t hit, act;

    hit = RD8(OBJ->hit_taken[slot]);
    if (hit != 0 && hit < 0x05) {
        WR8(OBJ->work_d[slot], 0x02);                        /* jumps into ChooseByDistanceAndFacing0EBE's store */
        return;
    }
    act = (uint8_t)(distance_x(slot, 0xC896).distance >> 4);
    act = table_byte(ACT_BY_DISTANCE, act);
    jump_by_shim(slot, act, ACT_HANDLERS);
}

void abi_ChooseActByDistance0EBE(void)
{
    ChooseActByDistance0EBE(cpu.x);
}

/*
 * @routine 117B:3C0 CopyRowsThenClear117B
 * @run 70:B3C0
 * @stop B3DC
 * WHAT IT DOES: Copies $B3EC-$B4DB to $7D10 and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CopyRowsThenClear117B(uint8_t slot)
{
    uint8_t at, value;

    WR8(ZP->temp00, (uint8_t)COPY_TO);
    WR8(ZP->temp01, (uint8_t)(COPY_TO >> 8));
    WR8(ZP->temp08, (uint8_t)COPY_FROM);
    WR8(ZP->temp09, (uint8_t)(COPY_FROM >> 8));
    at = COPY_FIRST;
    do {
        value = RD8_PTR_Y(ZP->temp08, at);
        WR8_PTR_Y(ZP->temp00, at, value);
        at++;
    } while (at != 0);
    ClearObject(slot);
}

void abi_CopyRowsThenClear117B(void)
{
    CopyRowsThenClear117B(cpu.x);
}

/*
 * @routine 0F6D:2F5 MoveFallLand0F6D
 * @run 71:C2F5
 * @stop C316
 * WHAT IT DOES: Moves, speeds the fall by $20 and stops on a landing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the caller holds it (the landing test takes it). Exit: C on landing, as StopOnLandingNoMove leaves it.
 */
bool MoveFallLand0F6D(uint8_t slot, uint8_t y)
{
    Sum low, high;
    Mover mover;

    WR8(ZP->product.mid, FALL_HEIGHT);
    move(slot, 0xC2FC);
    wr8(WorkByteA, 0);
    wr8(WorkByteB, 0);
    low = add_bytes(FALL_GRAVITY, RD8(OBJ->vy_lo[slot]), false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(0x00, RD8(OBJ->vy_hi[slot]), low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
    mover = StopOnLandingNoMove(slot, y, high.carry);        /* a tail jump */
    mover_exit_shim(mover, 0x01);
    return (mover.hits & 0x01) != 0;
}

void abi_MoveFallLand0F6D(void)
{
    (void)MoveFallLand0F6D(cpu.x, cpu.y);
}

/*
 * @routine 101B:7CC LandThenRestart101B
 * @run 70:B7CC
 * @stop B7D8
 * WHAT IT DOES: Row 12 of the lists until it lands, then goes on into RestartIntoStateTwo101B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the landing test or the restart.
 */
void LandThenRestart101B(uint8_t slot)
{
    FrameStep step;
    uint8_t row;
    Mover mover;

    jsr_push(0xB7D1);
    step = ListByRowThenBox101C(slot, LAND_ROW);
    jsr_pop();
    row = box_row_shim();
    jsr_push(0xB7D6);
    mover = StopOnLanding(LAND_HEIGHT, slot, row, step == FRAME_CHANGED);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    restart_two_shim(slot);
}

void abi_LandThenRestart101B(void)
{
    LandThenRestart101B(cpu.x);
}

/*
 * @routine 101B:5C6 PlayRow14ThenRestart101B
 * @run 70:B5C6
 * WHAT IT DOES: Plays list row 14; at its end restarts into state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PlayRow14ThenRestart101B(uint8_t slot)
{
    FrameStep step;

    jsr_push(0xB5CB);
    step = ListByRowThenBox101C(slot, LAST_ROW);
    jsr_pop();
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    restart_two_shim(slot);
}

void abi_PlayRow14ThenRestart101B(void)
{
    PlayRow14ThenRestart101B(cpu.x);
}

/*
 * @routine 101B:5B5 StopOnLandingThenStep101B
 * @run 70:B5B5
 * WHAT IT DOES: Stops on landing; once landed counts OBJ_SUBSTATE on and restarts the list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: as the landing test.
 */
void StopOnLandingThenStep101B(uint8_t slot, uint8_t y, bool carry)
{
    Mover mover;

    jsr_push(0xB5BA);
    mover = StopOnLanding(LAND_HEIGHT, slot, y, carry);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    INC8(OBJ->substate[slot]);
    restart_animation(slot);
}

void abi_StopOnLandingThenStep101B(void)
{
    StopOnLandingThenStep101B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 101B:5AB LandInTwoSteps101B
 * @run 70:B5AB
 * WHAT IT DOES: Lands with list row 10, then plays row 14 and restarts into state 2.
 * HOW: The calls in turn; runs into StopOnLandingThenStep101B.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LandInTwoSteps101B(uint8_t slot)
{
    FrameStep step;

    if (RD8(OBJ->substate[slot]) != 0) {
        PlayRow14ThenRestart101B(slot);
        return;
    }
    jsr_push(0xB5B5);
    step = ListByRowThenBox101C(slot, FIRST_ROW);
    jsr_pop();
    StopOnLandingThenStep101B(slot, box_row_shim(), step == FRAME_CHANGED);
}

void abi_LandInTwoSteps101B(void)
{
    LandInTwoSteps101B(cpu.x);
}

/*
 * @routine 101E:2DB BobWhileList101E
 * @run 71:CADB
 * @stop CB01
 * WHAT IT DOES: Plays the list at $CB01, bobbing from its step 11; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BobWhileList101E(uint8_t slot)
{
    uint8_t y = 0;

    if (RD8(OBJ->anim_step[slot]) >= BOB_STEP) {
        WR8(OBJ->work_m[slot], 0);
        jsr_push(0xCAE8);
        SteerAndBob101E(slot);
        jsr_pop();
    }
    if (step_list(slot, BOB_LIST, &y, 0xCAF3) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_m[slot], 0);
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_BobWhileList101E(void)
{
    BobWhileList101E(cpu.x);
}

/*
 * @routine 101F:6F7 RearmWhenAllStarted101F
 * @run 71:D6F7
 * @stop D721
 * WHAT IT DOES: Every 192 frames, once it has none, starts pieces in the next three slots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RearmWhenAllStarted101F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD6FF);
        WR8(OBJ->work_d[slot], REARM_WAIT);
        return;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        WR8(ZP->temp00, 0);
        jsr_push(0xD70E);
        StartInNextThree101F(slot);
        jsr_pop();
        if (RD8(ZP->temp00) != 0) {
            WR8(OBJ->work_d[slot], REARM_WAIT);
            return;
        }
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
    }
}

void abi_RearmWhenAllStarted101F(void)
{
    RearmWhenAllStarted101F(cpu.x);
}

/*
 * @routine 16CC:184 ListThenAimOnCount16CC
 * @run 70:B984
 * @stop B9BD
 * WHAT IT DOES: Plays the list at $B901; on its count aims 64 above the player and takes substate 1 or 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListThenAimOnCount16CC(uint8_t slot)
{
    uint8_t y = 0, angle, value;
    AngleExit aim;

    (void)step_list(slot, AIM_LIST, &y, 0xB98F);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    WR8(ZP->temp0a, 0x40);
    WR8(ZP->temp0b, 0);
    jsr_push(0xB9A1);
    aim = AngleToPlayerOffset(slot);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x04);
    angle = pull8();
    velocity_from(angle, slot, 0xB9AE);
    WR8(OBJ->work_d[slot], 0x60);
    value = (uint8_t)((RD8(OBJ->work_l[0x10]) & 0x01) + 1);
    WR8(OBJ->substate[slot], value);
}

void abi_ListThenAimOnCount16CC(void)
{
    ListThenAimOnCount16CC(cpu.x);
}

/*
 * @routine 088B:4A3 AimAtPoint088B
 * @run 70:B4A3
 * @stop B4DD
 * WHAT IT DOES: Speed 8 towards screen point ($80, $20), frame 8, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimAtPoint088B(uint8_t slot)
{
    uint8_t angle;
    AngleExit aim;
    Sum low, high;

    jsr_push(0xB4A6);
    (void)SetTimersOf12To15();
    jsr_pop();
    low = sub_bytes(0x80, RD8(OBJ->x_lo[slot]), true);
    WR8(ZP->temp00, low.value);
    high = sub_bytes(0x00, RD8(OBJ->x_hi[slot]), low.carry);
    WR8(ZP->temp01, high.value);
    low = sub_bytes(0x20, RD8(OBJ->y_lo[slot]), true);
    WR8(ZP->temp02, low.value);
    high = sub_bytes(0x00, RD8(OBJ->y_hi[slot]), low.carry);
    WR8(ZP->temp03, high.value);
    jsr_push(0xB4C7);
    aim = AngleFromDelta();
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp01, 0x08);
    WR8(ZP->temp00, 0x00);
    angle = pull8();
    velocity_from(angle, slot, 0xB4D4);
    WR8(OBJ->frame[slot], 0x08);
    INC8(OBJ->substate[slot]);
}

void abi_AimAtPoint088B(void)
{
    AimAtPoint088B(cpu.x);
}

/*
 * @routine 0B4C:689 ThrowOnCounts0B4C
 * @run 70:BE89
 * @stop BEC3
 * WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
 */
ThrowEnd ThrowOnCounts0B4C(uint8_t slot)
{
    uint8_t entry, count;
    ThrowEnd end = { 0 };

    for (entry = 0; entry < 0x10; entry++) {
        count = RD8(OBJ->work_d[slot]);                                  /* read again each time round */
        if (count == table_byte(THROW_0B4C_COUNTS, entry)) {
            return throw_piece(slot, entry, 0x9E, THROW_0B4C_SPEEDS, 0x18,
                               0xBE9F, 0xBEA6, 0xBEAB, 0xBEBF);
        }
    }
    end.slot = slot;
    end.y = 0x10;
    end.carry = true;
    return end;
}

void abi_ThrowOnCounts0B4C(void)
{
    throw_exit_shim(ThrowOnCounts0B4C(cpu.x));
}

/*
 * @routine 117D:799 ThrowOnCounts117D
 * @run 71:C799
 * @stop C7D3
 * WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
 */
ThrowEnd ThrowOnCounts117D(uint8_t slot)
{
    uint8_t entry, count;
    ThrowEnd end = { 0 };

    for (entry = 0; entry < 0x08; entry++) {
        count = RD8(OBJ->work_d[slot]);                                  /* read again each time round */
        if (count == table_byte(THROW_117D_COUNTS, entry)) {
            return throw_piece(slot, entry, 0x9C, THROW_117D_SPEEDS, 0x15,
                               0xC7AF, 0xC7B6, 0xC7BB, 0xC7CF);
        }
    }
    end.slot = slot;
    end.y = 0x08;
    end.carry = true;
    return end;
}

void abi_ThrowOnCounts117D(void)
{
    throw_exit_shim(ThrowOnCounts117D(cpu.x));
}

/*
 * @routine 12DB:7DF ThrowOnCounts12DB
 * @run 70:B7DF
 * @stop B816
 * WHAT IT DOES: When OBJ_WORK_F's low six bits are one of a table's counts, throws a kind $9E piece with that entry's speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
 */
ThrowEnd ThrowOnCounts12DB(uint8_t slot)
{
    uint8_t entry, count;
    ThrowEnd end = { 0 };

    for (entry = 0; entry < 0x08; entry++) {
        count = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x3F);                                  /* read again each time round */
        if (count == table_byte(THROW_12DB_COUNTS, entry)) {
            return throw_piece(slot, entry, 0x9E, THROW_12DB_SPEEDS, 0,
                               0xB7F7, 0xB7FE, 0, 0xB812);
        }
    }
    end.slot = slot;
    end.y = 0x08;
    end.carry = true;
    return end;
}

void abi_ThrowOnCounts12DB(void)
{
    throw_exit_shim(ThrowOnCounts12DB(cpu.x));
}

/*
 * @routine 0E0C:347 FallShedding0E0C
 * @run 70:BB47
 * @stop BB81
 * WHAT IT DOES: Every fourth frame plays its list and falls; every eighth sheds a kind $9C piece; cleared after OBJ_WORK_E frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FallShedding0E0C(uint8_t slot)
{
    uint8_t y = 0, to;

    if (DEC8(OBJ->work_e[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    if ((RD8(ZP->wave_counter) & 0x03) != 0) {
        return;
    }
    (void)step_list(slot, SHED_LIST, &y, 0xBB60);
    gravity(slot, 0xBB63);
    move_y(slot, 0xBB66);
    if ((RD8(ZP->wave_counter) & 0x07) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xBB6F)) {
        return;
    }
    start_at_place(SHED_KIND, slot, to, 0xBB76);
    WR8(OBJ->vy_hi[to], 0xF0);
    move_y(to, 0xBB7F);
}

void abi_FallShedding0E0C(void)
{
    FallShedding0E0C(cpu.x);
}

/*
 * @routine 12DB:6D1 DripThenAim12DB
 * @run 70:B6D1
 * @stop B70B
 * WHAT IT DOES: Plays the list at $B682, rasters and drips; on its count aims at point ($80, $70) and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DripThenAim12DB(uint8_t slot)
{
    uint8_t y = 0, angle;
    AngleExit aim;

    (void)step_list(slot, DRIP_LIST, &y, 0xB6DC);
    jsr_push(0xB6DF);
    RasterWhenLow12DB(slot);
    jsr_pop();
    jsr_push(0xB6E2);
    DripWhenLow12DB(slot);
    jsr_pop();
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(ZP->temp09, 0x00);
    WR8(ZP->temp08, 0x80);
    WR8(ZP->temp0b, 0x00);
    WR8(ZP->temp0a, 0x70);
    jsr_push(0xB6FA);
    aim = AngleToPoint(slot);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x02);
    angle = pull8();
    velocity_from(angle, slot, 0xB707);
    INC8(OBJ->substate[slot]);
}

void abi_DripThenAim12DB(void)
{
    DripThenAim12DB(cpu.x);
}

/*
 * @routine 101D:37B SpillThenClear101D
 * @run 71:C37B
 * @stop C3B4
 * WHAT IT DOES: Every 16 frames throws a kind $9C piece at random; cleared after OBJ_WORK_D frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpillThenClear101D(uint8_t slot)
{
    uint8_t to, speed;

    WR8(OBJ->sprite_attr[slot], 0x10);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    if ((RD8(ZP->wave_counter) & 0x0F) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC391)) {
        return;
    }
    start_at_place(SPILL_KIND, slot, to, 0xC398);
    speed = (uint8_t)((random_byte(0xC39B) & 0x0F) - 0x08);
    WR8(OBJ->vx_hi[to], speed);
    speed = (uint8_t)((random_byte(0xC3A6) & 0x0F) - 0x10);
    WR8(OBJ->vy_hi[to], speed);
    move(to, 0xC3B2);
}

void abi_SpillThenClear101D(void)
{
    SpillThenClear101D(cpu.x);
}

/*
 * @routine 0CAC:075 AimUntilInWindow0CAC
 * @run 70:B875
 * @stop B8AB
 * WHAT IT DOES: Plays its list flying to point ($80, $20); once in the window, OBJ_WORK_E 192 and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AimUntilInWindow0CAC(uint8_t slot)
{
    uint8_t y = 0, angle;
    AngleExit aim;
    bool inside;

    (void)step_list(slot, WINDOW_LIST, &y, 0xB880);
    WR8(ZP->temp09, 0);
    WR8(ZP->temp08, 0x80);
    WR8(ZP->temp0b, 0);
    WR8(ZP->temp0a, 0x20);
    jsr_push(0xB88F);
    aim = AngleToPoint(slot);
    jsr_pop();
    push8(aim.a);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x01);
    angle = pull8();
    velocity_from(angle, slot, 0xB89A);
    move(slot, 0xB89D);
    jsr_push(0xB8A0);
    inside = InWindow0CAC(slot);
    jsr_pop();
    if (!inside) {
        return;
    }
    WR8(OBJ->work_e[slot], 0xC0);
    INC8(OBJ->substate[slot]);
}

void abi_AimUntilInWindow0CAC(void)
{
    AimUntilInWindow0CAC(cpu.x);
}

/*
 * @routine 13FD:39D MoveTurningToSlot0_13FD
 * @run 71:C39D
 * @stop C3D5
 * WHAT IT DOES: Moves at its angle and turns it by up to 8 towards the point above slot 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void MoveTurningToSlot0_13FD(uint8_t slot)
{
    uint8_t value;
    AngleExit aim;

    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x01);
    velocity_from(RD8(OBJ->work_j[slot]), slot, 0xC3AB);
    move(slot, 0xC3AE);
    value = RD8(OBJ->x_lo[0]);
    WR8(ZP->temp08, value);
    value = RD8(OBJ->x_hi[0]);
    WR8(ZP->temp09, value);
    WR8(ZP->temp0a, 0x30);
    WR8(ZP->temp0b, 0);
    jsr_push(0xC3C1);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_j[slot]);
    WR8(ZP->temp01, value);
    value = (uint8_t)(turn_toward(0xC3CF) & 0xF8);
    WR8(OBJ->work_j[slot], value);
}

void abi_MoveTurningToSlot0_13FD(void)
{
    MoveTurningToSlot0_13FD(cpu.x);
}

/*
 * @routine 161E:53C FillFourColumns161E
 * @run 71:CD3C
 * @stop CD5A
 * WHAT IT DOES: Four rows of four cells of tile word $0110 at the address by its argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FillFourColumns161E(uint8_t slot)
{
    uint8_t i, low;

    WR8(ZP->temp00, 0x04);
    WR8(ZP->temp08, 0);
    do {
        jsr_push(0xCD45);
        VramWriteByArg161E(slot);
        jsr_pop();
        for (i = 0x04; i != 0; i--) {
            st1(0x10);
            st2(0x01);
        }
        low = RD8(ZP->temp08);
        WR8(ZP->temp08, (uint8_t)(low + 0x40));
    } while (DEC8(ZP->temp00) != 0);
}

void abi_FillFourColumns161E(void)
{
    FillFourColumns161E(cpu.x);
}
