/*
 * Stage 04's objects, runs C25F-C543.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage04_objects_d.h"
#include "calls_b.h"

enum {
    SwingAroundNextAndSound07DAList = 0xC21A,   /* a frame list */
    CountHitsThenByState07DAStates = 0xC2C6,
    HurtTimeByHit07DATimes = 0xA27D,            /* hurt time by hit type */
    TailByBodyState07DABobs = 0xC360,           /* Y step by phase */
    TailByBodyState07DASpeeds = 0xC362,         /* VX words by screen side */
    TailByBodyState07DAList = 0xC366,           /* a frame list */
    BurningWaterAtCounts07DAList = 0xC3B4,      /* a frame list */
    BurningWaterAtCounts07DALevels = 0xC3C1,    /* water level words */
    BurningWaterAtCounts07DATimes = 0xC3F5,     /* eight counts */
    ThrowEmberOfRow07DASpeeds = 0xC3FD,         /* VX high and VY high by row */
    SpawnWhenSlotsFree07DAWaits = 0xC445,       /* four waits per argument */
    ByState07DAC45DStates = 0xC46F,
    EnterFromRandomSide07DAPlaces = 0xC4C6,     /* X words by number and facing */
    WalkOnLanding07DASpeeds = 0xC4EA,           /* VX words by facing */
    WalkUntilNearSlot4D07DALists = 0xC544,      /* list addresses */
    SLOT_4D_NEAR = 3,                           /* RightOfObject4DWithin's arm with C set: S4_RO_LT, enemies_stage04_temp.c */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 07DD:25F SwingAroundNextAndSound07DD
 * @run 71:C25F
 * WHAT IT DOES: Steps the list at $C21A and circles the object in the next slot, its height halved; each full turn sounds $4A and
 * goes back a state.
 * HOW: CopyObjectPlaceBack, ApplyVelocityY $23, SetVelocityFromAngle magnitude $1000.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SwingAroundNextAndSound07DD(uint8_t slot)
{
    uint8_t angle, y = 0;
    bool carry;

    (void)step_list_high_first(slot, SwingAroundNextAndSound07DAList, &y, 0xC26A);
    copy_place_back((uint8_t)(slot + 1), slot, 0xC270);
    WR8(OBJ->vy_hi[slot], 0x23);
    move_y(slot, 0xC278);
    WR8(ZP->temp01, 0x10);
    WR8(ZP->temp00, 0x00);
    velocity_from_angle(RD8(OBJ->piece_next[slot]), slot, 0xC286);
    carry = (RD8(OBJ->vy_hi[slot]) & 0x80) != 0;          /* ASL: the sign into C, then the speed halved */
    carry = ROR8(OBJ->vy_hi[slot], carry);
    (void)ROR8(OBJ->vy_lo[slot], carry);
    move(slot, 0xC293);
    angle = RD8(OBJ->piece_next[slot]);
    WR8(OBJ->piece_next[slot], (uint8_t)(angle + 0x08));
    if (angle + 0x08u <= 0xFF) {
        return;
    }
    sound(0x4A, slot, 0, 0xC2A3);                         /* SetVelocityFromAngle leaves Y 0 */
    DEC8(OBJ->state[slot]);
}

void abi_SwingAroundNextAndSound07DD(void)
{
    SwingAroundNextAndSound07DD(cpu.x);
}

/*
 * @routine 07DD:2AB CountHitsThenByState07DD
 * @run 71:C2AB
 * WHAT IT DOES: Counts, takes the hurt time ($C2D0), drops without the arm ($C2E2) and goes to the state's handler.
 * HOW: A table of handlers at $C2C6.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CountHitsThenByState07DD(uint8_t slot)
{
    INC8(OBJ->piece_next[slot]);
    CALL(0xC2B1, HurtTimeByHit07DD(slot));
    CALL(0xC2B4, DropWithoutBase07DD(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CountHitsThenByState07DAStates);
}

void abi_CountHitsThenByState07DD(void)
{
    CountHitsThenByState07DD(cpu.x);
}

/*
 * @routine 07DD:2D0 HurtTimeByHit07DD
 * @run 71:C2D0
 * WHAT IT DOES: Sets the hurt time the table gives for a hit's type and $18 frames of invulnerability.
 * HOW: OBJ_HIT_TAKEN indexes the table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountHitsThenByState07DD reads no register after it.
 */
void HurtTimeByHit07DD(uint8_t slot)
{
    uint8_t hit;

    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0) {
        return;
    }
    WR8(OBJ->hurt_timer[slot], rd8((uint16_t)(HurtTimeByHit07DATimes + hit)));
    WR8(OBJ->invuln_timer[slot], 0x18);
}

void abi_HurtTimeByHit07DD(void)
{
    HurtTimeByHit07DD(cpu.x);
}

/*
 * @routine 07DD:2E2 DropWithoutBase07DD
 * @run 71:C2E2
 * WHAT IT DOES: Under state 2, once the slot below no longer holds kind $AB, goes to state 2 with pace bits 3-6 cleared, the
 * animation restarted, no hit box and a wait of $30.
 * HOW: The kind of slot X-1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CountHitsThenByState07DD reads no register after it.
 */
void DropWithoutBase07DD(uint8_t slot)
{
    uint8_t below = (uint8_t)(slot - 1);

    if (RD8(OBJ->state[slot]) >= 0x02) {
        return;
    }
    if (RD8(OBJ->kind[below]) == 0xAB) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) & 0x87));
    restart_animation(slot);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->piece_place[slot], 0x30);
}

void abi_DropWithoutBase07DD(void)
{
    DropWithoutBase07DD(cpu.x);
}

/*
 * @routine 07DD:30C TailByBodyState07DD
 * @run 71:C30C
 * WHAT IT DOES: Steps the list at $C366; frame $59 unless the body two slots below is alive. While the slot below is in state 1,
 * bobs and drifts by screen side; else sits at Y $8E.
 * HOW: Reads of slots X-2 and X-1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void TailByBodyState07DD(uint8_t slot)
{
    uint8_t phase, row, y = 0;

    (void)step_list_high_first(slot, TailByBodyState07DAList, &y, 0xC317);
    if (RD8_IDX(COL(OBJ->kind) - 2, slot) != 0xAA || RD8_IDX(COL(OBJ->state) - 2, slot) >= 0x02) {   /* -2,X */
        WR8(OBJ->frame[slot], 0x59);
    }
    if (RD8_IDX(COL(OBJ->state) - 1, slot) != 0x01) {    /* OBJ_STATE-1,X */
        WR8(OBJ->y_lo[slot], 0x8E);
        return;
    }
    phase = (uint8_t)((RD8(OBJ->piece_next[slot]) >> 2) & 0x01);
    row = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(row + rd8((uint16_t)(TailByBodyState07DABobs + phase))));
    row = (uint8_t)((RD8(OBJ->x_hi[slot]) & 0x01) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(TailByBodyState07DASpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(TailByBodyState07DASpeeds + row)));
    move_x(slot, 0xC359);
}

void abi_TailByBodyState07DD(void)
{
    TailByBodyState07DD(cpu.x);
}

/*
 * @routine 07DD:36B NextStateAfterWait30_07DD
 * @run 71:C36B
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE out, reloads $30 and goes on.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void NextStateAfterWait30_07DD(uint8_t slot)
{
    if (DEC8(OBJ->piece_place[slot]) != 0) {
        return;
    }
    WR8(OBJ->piece_place[slot], 0x30);
    INC8(OBJ->state[slot]);
}

void abi_NextStateAfterWait30_07DD(void)
{
    NextStateAfterWait30_07DD(cpu.x);
}

/*
 * @routine 07DD:379 BurningWaterAtCounts07DD
 * @run 71:C379
 * @stop C3B4
 * WHAT IT DOES: Steps the list at $C3B4; at its end clears the water level and the object. Meanwhile flickers the water level,
 * counts down, and at eight counts throws embers ($C3D1).
 * HOW: A search of the counts.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count in its table it
 * goes on into ThrowEmberOfRow07DD with Y the row.
 */
void BurningWaterAtCounts07DD(uint8_t slot)
{
    uint8_t row, count, y = 0;

    if (step_list_high_first(slot, BurningWaterAtCounts07DAList, &y, 0xC384) == FRAME_LIST_ENDED) {
        WR8(LEVELW->y.lo, 0);
        WR8(LEVELW->y.hi, 0);
        ClearObject(slot);
        return;
    }
    row = (uint8_t)((RD8(OBJ->piece_place[slot]) & 0x07) << 1);
    WR8(LEVELW->y.lo, rd8((uint16_t)(BurningWaterAtCounts07DALevels + row)));
    WR8(LEVELW->y.hi, rd8((uint16_t)(BurningWaterAtCounts07DALevels + 1 + row)));
    DEC8(OBJ->piece_place[slot]);
    for (row = 0; row < 0x08; row++) {
        count = RD8(OBJ->piece_place[slot]);
        if (count == rd8((uint16_t)(BurningWaterAtCounts07DATimes + row))) {
            ThrowEmberOfRow07DD(slot, row);
            return;
        }
    }
}

void abi_BurningWaterAtCounts07DD(void)
{
    BurningWaterAtCounts07DD(cpu.x);
}

/*
 * @routine 07DD:3D1 ThrowEmberOfRow07DD
 * @run 71:C3D1
 * WHAT IT DOES: Starts a kind $9E ember with the speed pair Y picks and moves it.
 * HOW: The row doubled kept in zBurstCount.
 * WAITS: no.
 * Entry: X the object, Y the row of the count that matched. Exit: X kept (pushed and pulled); no caller reads more (it
 * ends an object's handler).
 */
void ThrowEmberOfRow07DD(uint8_t slot, uint8_t row)
{
    uint8_t to, index;

    WR8(ZP->burst_count, (uint8_t)(row << 1));
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC3D8)) {
        return;
    }
    start_at_place(0x9E, slot, to, 0xC3DF);
    push8(slot);
    index = RD8(ZP->burst_count);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(ThrowEmberOfRow07DASpeeds + index)));
    WR8(OBJ->vy_hi[to], rd8((uint16_t)(ThrowEmberOfRow07DASpeeds + 1 + index)));
    slot = pull8();
    (void)slot;
    move(to, 0xC3F3);
}

void abi_ThrowEmberOfRow07DD(void)
{
    ThrowEmberOfRow07DD(cpu.x, cpu.y);
}

/*
 * @routine 07DD:40D SpawnWhenSlotsFree07DD
 * @run 71:C40D
 * WHAT IT DOES: Counts OBJ_WORK_D out, then, a slot of $30-$34 free, starts a kind $29 object there with this argument and picks
 * the next wait from the table.
 * HOW: FindEmptyOf30to34_07DD and NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SpawnWhenSlotsFree07DD(uint8_t slot)
{
    uint8_t to, arg, row, nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (RD8(OBJ->piece_next[slot]) != 0) {
        DEC8(OBJ->piece_next[slot]);
        return;
    }
    CALL(0xC421, carry = FindEmptyOf30to34_07DD(&to));
    if (!carry) {
        return;
    }
    clear_slot(to, 0xC426);
    start_at_place(0x29, slot, to, 0xC42B);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->start_arg[to], arg);
    WR8(ZP->temp00, (uint8_t)(arg << 2));
    row = (uint8_t)(random_byte(0xC438) & 0x03);
    row = (uint8_t)(row + RD8(ZP->temp00));
    WR8(OBJ->piece_next[slot], rd8((uint16_t)(SpawnWhenSlotsFree07DAWaits + row)));
}

void abi_SpawnWhenSlotsFree07DD(void)
{
    SpawnWhenSlotsFree07DD(cpu.x);
}

/*
 * @routine 07DD:44D FindEmptyOf30to34_07DD
 * @run 71:C44D
 * WHAT IT DOES: Y the first of slots $30-$34 holding no object, carry set; carry clear when none is.
 * HOW: A walk of the kinds.
 * WAITS: no.
 * Entry: nothing. Exit: true (C set) with Y the first empty slot of $30 to $34; else C clear, Y $35.
 */
bool FindEmptyOf30to34_07DD(uint8_t *found)
{
    uint8_t slot;

    for (slot = 0x30; slot < 0x35; slot++) {
        if (RD8(OBJ->kind[slot]) == 0) {
            *found = slot;
            return true;
        }
    }
    *found = slot;
    return false;
}

void abi_FindEmptyOf30to34_07DD(void)
{
    uint8_t found;
    bool empty = FindEmptyOf30to34_07DD(&found);

    cpu.y = found;
    abi_flag(P_C, empty);
}

/*
 * @routine 07DD:45D ByState07DAC45D
 * @run 71:C45D
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $C46F.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DAC45D(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DAC45DStates);
}

void abi_ByState07DAC45D(void)
{
    ByState07DAC45D(cpu.x);
}

/*
 * @routine 07DD:477 EnterFromRandomSide07DD
 * @run 71:C477
 * WHAT IT DOES: Loads the record; number 0 faces right, others at random, but half the time not at all while one of slots $14,
 * $1C or $24 holds kind $35 (then cleared). Takes the X for number and facing.
 * HOW: NextRandom and the kinds of three slots.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EnterFromRandomSide07DD(uint8_t slot)
{
    uint8_t facing, row;

    load_record(slot, 0xC47A);
    facing = RD8(OBJ->start_arg[slot]);
    if (facing != 0) {
        if ((random_byte(0xC483) & 0x01) != 0) {
            if (RD8(OBJ->kind[20]) == 0x35 || RD8(OBJ->kind[28]) == 0x35 || RD8(OBJ->kind[36]) == 0x35) {
                ClearObject(slot);
                return;
            }
        }
        facing = (uint8_t)(random_byte(0xC4A8) & 0x01);
    }
    WR8(OBJ->facing_left[slot], facing);
    WR8(ZP->temp00, (uint8_t)(facing << 1));
    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    row = (uint8_t)(row + RD8(ZP->temp00));
    WR8(OBJ->x_hi[slot], rd8((uint16_t)(EnterFromRandomSide07DAPlaces + 1 + row)));
    WR8(OBJ->x_lo[slot], rd8((uint16_t)(EnterFromRandomSide07DAPlaces + row)));
}

void abi_EnterFromRandomSide07DD(void)
{
    EnterFromRandomSide07DD(cpu.x);
}

/*
 * @routine 07DD:4CE WalkOnLanding07DD
 * @run 71:C4CE
 * WHAT IT DOES: On landing, takes the walking speed for the facing and goes on.
 * HOW: StopOnLanding with height $0C.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void WalkOnLanding07DD(uint8_t slot, uint8_t y, bool carry)
{
    Mover m;
    uint8_t row;

    CALL(0xC4D3, m = StopOnLanding(0x0C, slot, y, carry));
    if ((m.hits & 0x01) == 0) {
        return;
    }
    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(WalkOnLanding07DASpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(WalkOnLanding07DASpeeds + row)));
    INC8(OBJ->state[slot]);
}

void abi_WalkOnLanding07DD(void)
{
    WalkOnLanding07DD(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DD:4EE WalkUntilNearSlot4D07DD
 * @run 71:C4EE
 * WHAT IT DOES: Within $60 of the object in slot $4D becomes kind $9C with sound $8E. Else steps the list for its argument,
 * moves and lands: a wall sends it to state 3, off the ground to state 1.
 * HOW: RightOfObject4DWithin, MoveAndLand with height $0C.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
void WalkUntilNearSlot4D07DD(uint8_t slot, uint8_t y)
{
    ObjArm near;
    FrameStep step;
    Mover m;
    uint8_t row, column;

    CALL(0xC4F3, near = RightOfObject4DWithin(slot, 0x60));
    if (near.arm == SLOT_4D_NEAR) {
        sound(0x8E, slot, y, 0xC4FA);
        WR8(OBJ->kind[slot], 0x9C);
        WR8(OBJ->state[slot], 0);
        return;
    }
    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(WalkUntilNearSlot4D07DALists + row)));
    WR8(ZP->temp11, rd8((uint16_t)(WalkUntilNearSlot4D07DALists + 1 + row)));
    column = row;
    CALL(0xC515, step = StepObjectFrames(slot, &column));
    CALL(0xC51A, m = MoveAndLand(0x0C, slot, column, step == FRAME_CHANGED));
    if ((m.hits & 0x02) != 0) {
        restart_animation(slot);
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if ((m.hits & 0x01) != 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->state[slot], 0x01);
}

void abi_WalkUntilNearSlot4D07DD(void)
{
    WalkUntilNearSlot4D07DD(cpu.x, cpu.y);
}
