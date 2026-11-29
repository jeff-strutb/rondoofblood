/*
 * Stage 04's objects, runs BE5E-C219.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage04_objects_c.h"
#include "calls_b.h"

enum {
    ByState07DABE5EStates = 0xBE70,
    LaunchByKindOfShot07DASpeeds = 0xBEC9,      /* VX words by number */
    LaunchByKindOfShot07DAHops = 0xBECD,        /* VX words by distance / 32 */
    StartShotByNumber07DASpeeds = 0xBEF9,       /* VX high and VY high by number */
    ShotList07DA = 0xBF2F,                      /* a frame list */
    SteerBackUntilSpeed07DASteer = 0xBF78,      /* step word and limit word by direction */
    ByState07DABF8EStates = 0xBFA0,
    LeapByBodyFacing07DASpeeds = 0xC00C,        /* VX high by facing */
    HitsThenByState07DC014States = 0xC029,
    BossSetUp07DAPlaces = 0xC0D7,               /* X word by section from 1 */
    CircleBodyTwoBelow07DAList = 0xC11A,        /* a frame list */
    SparksAtCounts07DATimes = 0xC166,           /* sixteen counts */
    SparksAtCounts07DASpeeds = 0xC176,          /* VX high by count */
    CheckHeadThenByState07DAStates = 0xC19B,
    FlickerWaterThenNext07DAList = 0xC21A,      /* a frame list */
    FlickerWaterThenNext07DALevels = 0xC21F,    /* water level words */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 07DC:65E ByState07DABE5E
 * @run 70:BE5E
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $BE70.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DABE5E(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DABE5EStates);
}

void abi_ByState07DABE5E(void)
{
    ByState07DABE5E(cpu.x);
}

/*
 * @routine 07DC:678 LaunchByKindOfShot07DB
 * @run 70:BE78
 * WHAT IT DOES: Loads the record, starts it by its number ($BEDD) with a life of $48; numbers other than 2 fly level at the
 * speed the table gives, number 2 hops at a speed by the player's distance. Facing left turns it.
 * HOW: Speed tables.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LaunchByKindOfShot07DB(uint8_t slot)
{
    uint8_t number, row;

    load_record(slot, 0xBE7B);
    CALL(0xBE7E, StartShotByNumber07DB(slot));
    WR8(OBJ->swoop_speed_lo[slot], 0x48);
    number = RD8(OBJ->piece_place[slot]);
    if (number == 0x02) {
        row = (uint8_t)((distance_x(slot, 0xBEAF).distance >> 5) << 1);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LaunchByKindOfShot07DAHops + 1 + row)));
        WR8(OBJ->vx_lo[slot], rd8((uint16_t)(LaunchByKindOfShot07DAHops + row)));
        WR8(OBJ->vy_hi[slot], 0xFB);
    } else {
        row = (uint8_t)(number << 1);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LaunchByKindOfShot07DASpeeds + 1 + row)));
        WR8(OBJ->vx_lo[slot], rd8((uint16_t)(LaunchByKindOfShot07DASpeeds + row)));
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
    }
    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    negate_x(slot, 0xBEA6);
    WR8(OBJ->piece_next[slot], 0x01);
}

void abi_LaunchByKindOfShot07DB(void)
{
    LaunchByKindOfShot07DB(cpu.x);
}

/*
 * @routine 07DC:6DD StartShotByNumber07DB
 * @run 70:BEDD
 * WHAT IT DOES: Takes the speed high bytes the table gives for OBJ_PIECE_PLACE, turned when facing left, and moves one step.
 * HOW: A tail jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; LaunchByKindOfShot07DB reads no register after it.
 */
void StartShotByNumber07DB(uint8_t slot)
{
    uint8_t row;

    row = (uint8_t)(RD8(OBJ->piece_place[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartShotByNumber07DASpeeds + row)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(StartShotByNumber07DASpeeds + 1 + row)));
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xBEF6);
    }
    (void)ApplyVelocity(slot);
}

void abi_StartShotByNumber07DB(void)
{
    StartShotByNumber07DB(cpu.x);
}

/*
 * @routine 07DC:6FF FlyThenNextOrFall07DB
 * @run 70:BEFF
 * WHAT IT DOES: Steps the list at $BF2F and moves; number 2 falls by $1C, others count their life out to the next state.
 * HOW: StepObjectFrames and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyThenNextOrFall07DB(uint8_t slot)
{
    uint8_t lo, y = 0;
    bool carry;

    (void)step_list_high_first(slot, ShotList07DA, &y, 0xBF0A);
    move(slot, 0xBF0D);
    if (RD8(OBJ->piece_place[slot]) == 0x02) {
        lo = RD8(OBJ->vy_lo[slot]);
        carry = lo + 0x1Cu > 0xFF;
        WR8(OBJ->vy_lo[slot], (uint8_t)(lo + 0x1C));
        WR8(OBJ->vy_hi[slot], (uint8_t)(RD8(OBJ->vy_hi[slot]) + carry));
        return;
    }
    if (DEC8(OBJ->swoop_speed_lo[slot]) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_FlyThenNextOrFall07DB(void)
{
    FlyThenNextOrFall07DB(cpu.x);
}

/*
 * @routine 07DC:740 SteerBackUntilSpeed07DB
 * @run 70:BF40
 * WHAT IT DOES: Steps the list at $BF2F and moves, accelerating by the table until the speed reaches its limit, then goes on.
 * HOW: A 16-bit add and a compare of both bytes.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SteerBackUntilSpeed07DB(uint8_t slot)
{
    uint8_t row, lo, hi, step, y = 0;
    bool carry;

    (void)step_list_high_first(slot, ShotList07DA, &y, 0xBF4B);
    move(slot, 0xBF4E);
    row = (uint8_t)(RD8(OBJ->piece_next[slot]) << 2);
    lo = RD8(OBJ->vx_lo[slot]);
    step = rd8((uint16_t)(SteerBackUntilSpeed07DASteer + row));
    carry = lo + step > 0xFF;
    WR8(OBJ->vx_lo[slot], (uint8_t)(lo + step));
    hi = RD8(OBJ->vx_hi[slot]);
    hi = (uint8_t)(hi + rd8((uint16_t)(SteerBackUntilSpeed07DASteer + 1 + row)) + carry);
    WR8(OBJ->vx_hi[slot], hi);
    if (hi != rd8((uint16_t)(SteerBackUntilSpeed07DASteer + 3 + row))) {
        return;
    }
    if (RD8(OBJ->vx_lo[slot]) != rd8((uint16_t)(SteerBackUntilSpeed07DASteer + 2 + row))) {
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_SteerBackUntilSpeed07DB(void)
{
    SteerBackUntilSpeed07DB(cpu.x);
}

/*
 * @routine 07DC:780 StepAndMove07DBF80
 * @run 70:BF80
 * WHAT IT DOES: Steps the list at $BF2F and moves.
 * HOW: A tail jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepAndMove07DBF80(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, ShotList07DA, &y, 0xBF8B);
    (void)ApplyVelocity(slot);
}

void abi_StepAndMove07DBF80(void)
{
    StepAndMove07DBF80(cpu.x);
}

/*
 * @routine 07DC:78E ByState07DABF8E
 * @run 70:BF8E
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $BFA0.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState07DABF8E(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState07DABF8EStates);
}

void abi_ByState07DABF8E(void)
{
    ByState07DABF8E(cpu.x);
}

/*
 * @routine 07DC:7A8 FollowBodyUntilHurt07DB
 * @run 70:BFA8
 * WHAT IT DOES: Takes the next slot's attribute; once its health is under 8, clears its pace bits, this loop flag bit 1 and
 * attribute, and goes on.
 * HOW: Reads of slot X+1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FollowBodyUntilHurt07DB(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);

    WR8(OBJ->sprite_attr[slot], RD8(OBJ->sprite_attr[body]));
    if (RD8(OBJ->health[body]) >= 0x08) {
        return;
    }
    WR8(OBJ->pace[body], (uint8_t)(RD8(OBJ->pace[body]) & 0xFC));
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFD));
    WR8(OBJ->sprite_attr[slot], 0);
    INC8(OBJ->state[slot]);
}

void abi_FollowBodyUntilHurt07DB(void)
{
    FollowBodyUntilHurt07DB(cpu.x);
}

/*
 * @routine 07DC:7FA LeapByBodyFacing07DB
 * @run 70:BFFA
 * WHAT IT DOES: Rises at -2 with the X speed the next slot's facing picks, and goes on.
 * HOW: A table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LeapByBodyFacing07DB(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1), facing;

    WR8(OBJ->vy_hi[slot], 0xFE);
    facing = RD8(OBJ->facing_left[body]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LeapByBodyFacing07DASpeeds + facing)));
    INC8(OBJ->state[slot]);
}

void abi_LeapByBodyFacing07DB(void)
{
    LeapByBodyFacing07DB(cpu.x);
}

/*
 * @routine 07DD:014 HitsThenByState07DC014
 * @run 71:C014
 * WHAT IT DOES: Takes the hits ($C031) and goes to the state's handler.
 * HOW: A table of handlers at $C029.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (BossPartsWhenHit07DD's sound may take it). Exit: as the handler
 * leaves them.
 */
void HitsThenByState07DC014(uint8_t slot, uint8_t y)
{
    CALL(0xC017, BossPartsWhenHit07DD(slot, y));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, HitsThenByState07DC014States);
}

void abi_HitsThenByState07DC014(void)
{
    HitsThenByState07DC014(cpu.x, cpu.y);
}

/*
 * @routine 07DD:031 BossPartsWhenHit07DD
 * @run 71:C031
 * WHAT IT DOES: Under state 2: on section 2 at map X below $D0, or on status bit 7, records the event with sound $8D, drops the
 * three hit boxes, stops falling and goes to state 2 with a wait of $50. Else status bit 5 clears the water level
 * and puts this and the next two slots in states 3, 4 and 4.
 * HOW: A 16-bit map position and status tests.
 * WAITS: no.
 * Entry: X the object, Y the dispatch's (the sound's Y unless the event is marked). Exit: X kept;
 * HitsThenByState07DC014 reads no register after it. It runs on into NothingState07DD's RTS.
 */
void BossPartsWhenHit07DD(uint8_t slot, uint8_t y)
{
    unsigned one = slot + 1u, two = slot + 2u;            /* the boss's two parts: the ,X+1 and ,X+2 columns */
    uint8_t lo, hi, stored, event, byte;
    bool carry, hit = false;

    if (RD8(OBJ->state[slot]) >= 0x02) {
        return;
    }
    if (RD8(ZP->field83) == 0x02) {
        lo = RD8(OBJ->x_lo[slot]);
        hi = RD8(SCROLL->x_lo[0]);
        carry = lo + hi > 0xFF;
        WR8(ZP->temp00, (uint8_t)(lo + hi));
        lo = RD8(OBJ->x_hi[slot]);
        hi = (uint8_t)(lo + RD8(SCROLLE->x_hi_screen[0]) + carry);
        hit = hi == 0 && RD8(ZP->temp00) >= 0xD0;
    }
    if (!hit) {
        if ((RD8(OBJ->hit_status[slot]) & 0x20) != 0) {
            WR8(LEVELW->y.hi, 0);
            WR8(LEVELW->y.lo, 0);
            WR8(OBJ->state[slot], 0x03);
            WR8(OBJ->state[one], 0x04);
            WR8(OBJ->state[two], 0x04);
            return;
        }
        if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
            return;
        }
    }
    jsr_push(0xC07C);
    if (RecordObjectEvent(slot, &stored, &event, &byte)) {
        y = byte;
    }
    jsr_pop();
    sound(0x8D, slot, y, 0xC081);
    WR8(ZP->field92, 0x01);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->hitbox_on[one], 0);
    WR8(OBJ->hitbox_on[two], 0);
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFD));
    WR8(OBJ->piece_place[slot], 0x50);
}

void abi_BossPartsWhenHit07DD(void)
{
    BossPartsWhenHit07DD(cpu.x, cpu.y);
}

/*
 * @routine 07DD:0A6 NothingState07DD
 * @run 71:C0A6
 * WHAT IT DOES: Does nothing: the handler of the state the table at $C029 gives no work.
 * HOW: An RTS.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void NothingState07DD(uint8_t slot)
{
    (void)slot;
}

void abi_NothingState07DD(void)
{
    NothingState07DD(cpu.x);
}

/*
 * @routine 07DD:0A7 BossSetUp07DD
 * @run 71:C0A7
 * WHAT IT DOES: Once the boss is beaten clears the object. Else loads the record at the X the section gives and starts a kind $AB
 * and a kind $AC object in the next two slots.
 * HOW: ClearObjectInY and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BossSetUp07DD(uint8_t slot)
{
    uint8_t part, row;

    if (RD8(ZP->field92) != 0) {
        ClearObject(slot);
        return;
    }
    load_record(slot, 0xC0B1);
    row = (uint8_t)((uint8_t)(RD8(ZP->field83) - 1) << 1);
    WR8(OBJ->x_hi[slot], rd8((uint16_t)(BossSetUp07DAPlaces + 1 + row)));
    WR8(OBJ->x_lo[slot], rd8((uint16_t)(BossSetUp07DAPlaces + row)));
    part = (uint8_t)(slot + 1);
    clear_slot(part, 0xC0C8);
    start_at_place(0xAB, slot, part, 0xC0CD);
    part++;
    clear_slot(part, 0xC0D1);
    start_at_place(0xAC, slot, part, 0xC0D6);
}

void abi_BossSetUp07DD(void)
{
    BossSetUp07DD(cpu.x);
}

/*
 * @routine 07DD:0DB CircleBodyTwoBelow07DD
 * @run 71:C0DB
 * WHAT IT DOES: Steps the list at $C11A and places itself on a circle around the object two slots on, its height halved.
 * HOW: CopyObjectPlaceBack, ApplyVelocityX $34, SetVelocityFromAngle magnitude $0600, VX halved.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CircleBodyTwoBelow07DD(uint8_t slot)
{
    uint8_t y = 0;
    bool carry;

    (void)step_list_high_first(slot, CircleBodyTwoBelow07DAList, &y, 0xC0E6);
    copy_place_back((uint8_t)(slot + 2), slot, 0xC0ED);
    WR8(OBJ->vx_hi[slot], 0x34);
    move_x(slot, 0xC0F5);
    WR8(ZP->temp01, 0x06);
    WR8(ZP->temp00, 0x00);
    velocity_from_angle(RD8(OBJ->piece_next[slot]), slot, 0xC103);
    carry = (RD8(OBJ->vx_hi[slot]) & 0x80) != 0;           /* ASL: the sign into C, then the speed halved */
    carry = ROR8(OBJ->vx_hi[slot], carry);
    (void)ROR8(OBJ->vx_lo[slot], carry);
    move(slot, 0xC110);
    WR8(OBJ->piece_next[slot], (uint8_t)(RD8(OBJ->piece_next[slot]) + 2));
}

void abi_CircleBodyTwoBelow07DD(void)
{
    CircleBodyTwoBelow07DD(cpu.x);
}

/*
 * @routine 07DD:123 CountSparksThenFall07DD
 * @run 71:C123
 * WHAT IT DOES: Counts out sparks ($C12C), then falls.
 * HOW: ApplyGravityUnlimited and a tail jump to ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X as SparksAtCounts07DD leaves it; no caller reads more (it ends an object's handler).
 */
uint8_t CountSparksThenFall07DD(uint8_t slot)
{
    CALL(0xC126, slot = SparksAtCounts07DD(slot));
    (void)gravity_unlimited(slot, 0xC129);
    (void)ApplyVelocityY(slot);
    return slot;
}

void abi_CountSparksThenFall07DD(void)
{
    cpu.x = CountSparksThenFall07DD(cpu.x);
}

/*
 * @routine 07DD:12C SparksAtCounts07DD
 * @run 71:C12C
 * WHAT IT DOES: Counts OBJ_PIECE_PLACE down; at one of sixteen counts starts a kind $9D spark with sound $4E and that count's X
 * speed, and moves it.
 * HOW: A search of the table; X kept in zClimbStepBefore, the row in zBurstCount.
 * WAITS: no.
 * Entry: X the object. Exit: X the object, or, when a spark started, the byte read back from zClimbStepBefore (where
 * it was kept); CountSparksThenFall07DD goes on with it.
 */
uint8_t SparksAtCounts07DD(uint8_t slot)
{
    uint8_t i, to, count;

    if (RD8(OBJ->piece_place[slot]) == 0) {
        return slot;
    }
    DEC8(OBJ->piece_place[slot]);
    for (i = 0; i < 0x10; i++) {
        count = rd8((uint16_t)(SparksAtCounts07DATimes + i));
        if (count == RD8(OBJ->piece_place[slot])) {
            break;
        }
    }
    if (i == 0x10) {
        return slot;
    }
    WR8(ZP->climb_step_before, slot);
    WR8(ZP->burst_count, i);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xC14A)) {
        return slot;
    }
    start_at_place(0x9D, slot, to, 0xC151);
    sound(0x4E, slot, to, 0xC156);
    i = RD8(ZP->burst_count);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(SparksAtCounts07DASpeeds + i)));
    move(to, 0xC162);
    return RD8(ZP->climb_step_before);
}

void abi_SparksAtCounts07DD(void)
{
    cpu.x = SparksAtCounts07DD(cpu.x);
}

/*
 * @routine 07DD:186 CheckHeadThenByState07DD
 * @run 71:C186
 * WHAT IT DOES: Falls away when the part below is gone ($C1A5) and goes to the state's handler.
 * HOW: A table of handlers at $C19B.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void CheckHeadThenByState07DD(uint8_t slot)
{
    CALL(0xC189, FallWithoutHead07DD(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, CheckHeadThenByState07DAStates);
}

void abi_CheckHeadThenByState07DD(void)
{
    CheckHeadThenByState07DD(cpu.x);
}

/*
 * @routine 07DD:1A5 FallWithoutHead07DD
 * @run 71:C1A5
 * WHAT IT DOES: Once the slot below no longer holds kind $AA, goes to state 3 at rest (unless there) with pace bits 3-6 and loop
 * flag bit 1 cleared and a wait of $50.
 * HOW: The kind of slot X-1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; CheckHeadThenByState07DD reads no register after it.
 */
void FallWithoutHead07DD(uint8_t slot)
{
    uint8_t below = (uint8_t)(slot - 1);

    if (RD8(OBJ->kind[below]) == 0xAA) {
        return;
    }
    if (RD8(OBJ->state[slot]) == 0x03) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) & 0x87));
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) & 0xFD));
    WR8(OBJ->piece_place[slot], 0x50);
}

void abi_FallWithoutHead07DD(void)
{
    FallWithoutHead07DD(cpu.x);
}

/*
 * @routine 07DD:1D4 LoadWithWait20_07DD
 * @run 71:C1D4
 * WHAT IT DOES: Loads the record with a wait of $20.
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadWithWait20_07DD(uint8_t slot)
{
    load_record(slot, 0xC1D7);
    WR8(OBJ->piece_place[slot], 0x20);
}

void abi_LoadWithWait20_07DD(void)
{
    LoadWithWait20_07DD(cpu.x);
}

/*
 * @routine 07DD:1DD FlickerWaterThenNext07DD
 * @run 71:C1DD
 * WHAT IT DOES: Steps the list at $C21A, setting the water level by the player's distance and the count; at the count's end goes
 * on with a wait of $20 and $80.
 * HOW: A word table as in WaterLevelByDistance051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlickerWaterThenNext07DD(uint8_t slot)
{
    uint8_t row, y = 0;

    (void)step_list_high_first(slot, FlickerWaterThenNext07DAList, &y, 0xC1E8);
    WR8(ZP->temp00, (uint8_t)((RD8(OBJ->piece_place[slot]) & 0x07) << 1));
    row = (uint8_t)((distance_x(slot, 0xC1F3).distance >> 2) & 0xF0);
    row = (uint8_t)(row + RD8(ZP->temp00));
    WR8(LEVELW->y.lo, rd8((uint16_t)(FlickerWaterThenNext07DALevels + row)));
    WR8(LEVELW->y.hi, rd8((uint16_t)(FlickerWaterThenNext07DALevels + 1 + row)));
    if (DEC8(OBJ->piece_place[slot]) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->piece_place[slot], 0x20);
    WR8(OBJ->piece_next[slot], 0x80);
}

void abi_FlickerWaterThenNext07DD(void)
{
    FlickerWaterThenNext07DD(cpu.x);
}
