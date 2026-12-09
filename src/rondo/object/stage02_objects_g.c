/*
 * Stage 02's objects, runs D4EA-D84F: the flying head and its body.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage02_objects_g.h"
#include "calls_b.h"

enum {
    ChainHeadByState051BStates = 0xD4FF,
    SetUpFlyingHead051BList = 0xD4C4,           /* a frame list */
    FlyingHeadParts051BList0 = 0xD4C4,          /* a frame list */
    FlyingHeadParts051BList1 = 0xD4C9,          /* a frame list */
    FlyingHeadParts051BList2 = 0xD4D0,          /* a frame list */
    DripFromBody051BOffsets = 0xD72C,           /* X offset words */
    FlyingHeadFall051BList = 0xD4D0,            /* a frame list */
    StepBubbleList051BList = 0xD4DB,            /* a frame list */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 051F:4EA ChainHeadByState051B
 * @run 71:D4EA
 * WHAT IT DOES: Checks the head for a hit ($D734) and goes to the state's handler.
 * HOW: A table of handlers at $D4FF.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y when the body is hit). Exit: as the handler leaves
 * them.
 */
void ChainHeadByState051B(uint8_t slot, uint8_t y)
{
    CALL(0xD4ED, KillHeadWhenBodyHit051B(slot, y));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ChainHeadByState051BStates);
}

void abi_ChainHeadByState051B(void)
{
    ChainHeadByState051B(cpu.x, cpu.y);
}

/*
 * @routine 051F:509 SetUpFlyingHead051B
 * @run 71:D509
 * WHAT IT DOES: State 0 of the two-slot flier: loads the record, starts the body's list in the next slot, sets the angle, swing
 * speed and counts, and makes the next slot kind $4A.
 * HOW: LoadObjectRecord, StepObjectFrames and ClearObject on slot X+1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetUpFlyingHead051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t y = 0;

    load_record(slot, 0xD50C);
    (void)step_list(body, SetUpFlyingHead051BList, &y, 0xD518);
    WR8(OBJ->piece_place[slot], 0xC0);
    WR8(OBJ->swoop_speed_lo[slot], 0x00);
    WR8(OBJ->swoop_speed_hi[slot], 0x20);
    WR8(OBJ->fall_lo[slot], 0x00);
    WR8(OBJ->rain_count[slot], 0x10);
    WR8(OBJ->knock_forward[slot], 0x40);
    WR8(OBJ->knock_forward[slot], 0x01);
    clear_object(body, 0xD540);
    WR8(OBJ->kind[body], 0x4A);
}

void abi_SetUpFlyingHead051B(void)
{
    SetUpFlyingHead051B(cpu.x);
}

/*
 * @routine 051F:547 AimFlyingHead051B
 * @run 71:D547
 * WHAT IT DOES: State 1: moves the parts ($D60E) unless the head is gone; with II newly pressed, copies the swing sizes to the
 * next slot, aims at the player from there, sets a velocity of $0140 that way, turns it back when rising leftward and
 * starts a count of $30. Then moves as $D59C.
 * HOW: AngleToPlayer from slot X+1, SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
 * PlaceFlyingBody051B.
 */
void AimFlyingHead051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    AngleExit angle;

    CALL(0xD54A, FlyingHeadParts051B(slot));
    if (RD8(OBJ->substate[slot]) == 0x02 || (RD8(ZP->pad_pressed) & 0x02) == 0) {
        PlaceFlyingBody051B(slot);
        return;
    }
    WR8(OBJ->swoop_speed_lo[body], RD8(OBJ->swoop_speed_lo[slot]));
    WR8(OBJ->swoop_speed_hi[body], RD8(OBJ->swoop_speed_hi[slot]));
    WR8(OBJ->fall_lo[body], RD8(OBJ->fall_lo[slot]));
    WR8(OBJ->rain_count[body], RD8(OBJ->rain_count[slot]));
    CALL(0xD572, angle = AngleToPlayer(body));
    WR8(OBJ->work_j[slot], angle.a);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x01);
    velocity_from_angle(RD8(OBJ->work_j[slot]), slot, 0xD584);
    if (RD8(OBJ->vx_hi[slot]) & 0x80) {
        negate_x(slot, 0xD58C);
    }
    if (RD8(OBJ->vx_hi[slot]) & 0x80) {                   /* the X speed again, as the bytes test it */
        CALL(0xD594, (void)NegateVelocityY(slot));
    }
    WR8(OBJ->work_k[slot], 0x30);
    INC8(OBJ->state[slot]);
    PlaceFlyingBody051B(slot);
}

void abi_AimFlyingHead051B(void)
{
    AimFlyingHead051B(cpu.x);
}

/*
 * @routine 051F:59C PlaceFlyingBody051B
 * @run 71:D59C
 * WHAT IT DOES: Places the next slot on the cosine and sine of the angle at the swing sizes from the head, after moving the head
 * with the camera, and advances the angle unless the head is gone.
 * HOW: ScaleByCosine and ScaleBySine into X+1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void PlaceFlyingBody051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t lo, add, next;
    bool carry;

    CALL(0xD5A0, MoveWithScroll051B(body));
    WR8(ZP->temp00, RD8(OBJ->swoop_speed_lo[slot]));
    WR8(ZP->temp01, RD8(OBJ->swoop_speed_hi[slot]));
    scale_by(ScaleByCosine, RD8(OBJ->piece_place[slot]), 0xD5B1);
    WR8(ZP->temp00, 0);
    if (RD8(ZP->plane_rows_left) & 0x80) {
        DEC8(ZP->temp00);
    }
    lo = RD8(OBJ->x_lo[slot]);
    add = RD8(ZP->plane_rows_left);
    carry = lo + add > 0xFF;
    WR8(OBJ->x_lo[body], (uint8_t)(lo + add));
    lo = RD8(OBJ->x_hi[slot]);
    add = RD8(ZP->temp00);
    WR8(OBJ->x_hi[body], (uint8_t)(lo + add + carry));
    WR8(ZP->temp00, RD8(OBJ->fall_lo[slot]));
    WR8(ZP->temp01, RD8(OBJ->rain_count[slot]));
    scale_by(ScaleBySine, RD8(OBJ->piece_place[slot]), 0xD5DA);
    WR8(ZP->temp00, 0);
    if (RD8(ZP->plane_rows_left) & 0x80) {
        DEC8(ZP->temp00);
    }
    lo = RD8(OBJ->y_lo[slot]);
    add = RD8(ZP->plane_rows_left);
    carry = lo + add > 0xFF;
    WR8(OBJ->y_lo[body], (uint8_t)(lo + add));
    lo = RD8(OBJ->y_hi[slot]);
    add = RD8(ZP->temp00);
    WR8(OBJ->y_hi[body], (uint8_t)(lo + add + carry));
    if (RD8(OBJ->substate[slot]) == 0x02) {
        return;
    }
    add = RD8(OBJ->knock_forward[slot]);
    next = RD8(OBJ->piece_next[slot]);
    carry = add + next > 0xFF;
    WR8(OBJ->piece_next[slot], (uint8_t)(add + next));
    add = RD8(OBJ->knock_forward[slot]);
    WR8(OBJ->piece_place[slot], (uint8_t)(add + RD8(OBJ->piece_place[slot]) + carry));
}

void abi_PlaceFlyingBody051B(void)
{
    PlaceFlyingBody051B(cpu.x);
}

/*
 * @routine 051F:60E FlyingHeadParts051B
 * @run 71:D60E
 * WHAT IT DOES: Drips ($D6E7). Substate 0 steps the body's list and, five hits taken, remembers the substate and goes to
 * substate 2, speeding the angle when health is low. Substate 1 steps another list the same way. Substate 2 steps
 * the third list and, at its end, goes back.
 * HOW: StepObjectFrames on slot X+1; the hit count of X+1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void FlyingHeadParts051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t substate, y = 0;

    CALL(0xD611, DripFromBody051B(slot));
    substate = RD8(OBJ->substate[slot]);
    if (substate >= 2) {
        if (step_list(body, FlyingHeadParts051BList2, &y, 0xD666) != FRAME_LIST_ENDED) {
            return;
        }
        WR8(OBJ->anim_timer[slot], 0);
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->substate[slot], RD8(OBJ->work_l[slot]));
        return;
    }
    (void)step_list(body, substate == 0 ? FlyingHeadParts051BList0 : FlyingHeadParts051BList1, &y, 0xD622);
    if (RD8(OBJ->hit_taken[body]) < 0x05) {
        return;
    }
    WR8(OBJ->work_l[slot], RD8(OBJ->substate[slot]));
    WR8(OBJ->substate[slot], 0x02);
    if (RD8(OBJ->health[body]) >= 0x04) {
        return;
    }
    WR8(OBJ->knock_forward[slot], 0xC0);
    WR8(OBJ->knock_forward[slot], 0x02);
    WR8(OBJ->work_l[slot], 0x01);
}

void abi_FlyingHeadParts051B(void)
{
    FlyingHeadParts051B(cpu.x);
}

/*
 * @routine 051F:678 FlyingHeadSwell051B
 * @run 71:D678
 * WHAT IT DOES: State 2: moves the parts and the body; unless the head is gone, grows the swing sizes by the velocity and, its
 * count over, turns the velocity back and goes on.
 * HOW: 16-bit adds of VX into the two swing words.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; FlyingHeadShrink051B reads no register after it.
 */
void FlyingHeadSwell051B(uint8_t slot)
{
    uint8_t add, to;
    bool carry;

    CALL(0xD67B, FlyingHeadParts051B(slot));
    CALL(0xD67E, PlaceFlyingBody051B(slot));
    if (RD8(OBJ->substate[slot]) == 0x02) {
        return;
    }
    add = RD8(OBJ->vx_lo[slot]);
    to = RD8(OBJ->swoop_speed_lo[slot]);
    carry = add + to > 0xFF;
    WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(add + to));
    add = RD8(OBJ->vx_hi[slot]);
    WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(add + RD8(OBJ->swoop_speed_hi[slot]) + carry));
    add = RD8(OBJ->vx_lo[slot]);
    to = RD8(OBJ->fall_lo[slot]);
    carry = add + to > 0xFF;
    WR8(OBJ->fall_lo[slot], (uint8_t)(add + to));
    add = RD8(OBJ->vx_hi[slot]);
    WR8(OBJ->rain_count[slot], (uint8_t)(add + RD8(OBJ->rain_count[slot]) + carry));
    if (DEC8(OBJ->work_k[slot]) != 0) {
        return;
    }
    negate_x(slot, 0xD6B3);
    CALL(0xD6B6, (void)NegateVelocityY(slot));
    WR8(OBJ->work_k[slot], 0x30);
    INC8(OBJ->state[slot]);
}

void abi_FlyingHeadSwell051B(void)
{
    FlyingHeadSwell051B(cpu.x);
}

/*
 * @routine 051F:6BF FlyingHeadShrink051B
 * @run 71:D6BF
 * WHAT IT DOES: State 3: as state 2 until the next, then back to state 1 with the swing sizes taken from the next slot.
 * HOW: A call and four copies.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyingHeadShrink051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);

    CALL(0xD6C2, FlyingHeadSwell051B(slot));
    if (RD8(OBJ->state[slot]) < 0x04) {
        return;
    }
    WR8(OBJ->state[slot], 0x01);
    WR8(OBJ->swoop_speed_lo[slot], RD8(OBJ->swoop_speed_lo[body]));
    WR8(OBJ->swoop_speed_hi[slot], RD8(OBJ->swoop_speed_hi[body]));
    WR8(OBJ->fall_lo[slot], RD8(OBJ->fall_lo[body]));
    WR8(OBJ->rain_count[slot], RD8(OBJ->rain_count[body]));
}

void abi_FlyingHeadShrink051B(void)
{
    FlyingHeadShrink051B(cpu.x);
}

/*
 * @routine 051F:6E7 DripFromBody051B
 * @run 71:D6E7
 * WHAT IT DOES: Every fourth frame, a kind $4B drop beside the next slot at one of eight offsets, 12 above.
 * HOW: FindFreeSlotFrom30 and NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void DripFromBody051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t to, row, lo, add;
    bool carry;

    if ((RD8(ZP->wave_counter) & 0x03) != 0) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xD6EF)) {
        return;
    }
    push8(to);
    row = (uint8_t)((random_byte(0xD6F5) & 0x07) << 1);
    WR8(ZP->temp00, rd8((uint16_t)(DripFromBody051BOffsets + row)));
    WR8(ZP->temp01, rd8((uint16_t)(DripFromBody051BOffsets + 1 + row)));
    to = pull8();
    WR8(OBJ->kind[to], 0x4B);
    lo = RD8(OBJ->x_lo[body]);
    add = RD8(ZP->temp00);
    carry = lo + add > 0xFF;
    WR8(OBJ->x_lo[to], (uint8_t)(lo + add));
    lo = RD8(OBJ->x_hi[body]);
    WR8(OBJ->x_hi[to], (uint8_t)(lo + RD8(ZP->temp01) + carry));
    lo = RD8(OBJ->y_lo[body]);
    carry = lo + 0xF4u > 0xFF;
    WR8(OBJ->y_lo[to], (uint8_t)(lo + 0xF4));
    WR8(OBJ->y_hi[to], (uint8_t)(0xFF + RD8(OBJ->y_hi[to]) + carry));
}

void abi_DripFromBody051B(void)
{
    DripFromBody051B(cpu.x);
}

/*
 * @routine 051F:734 KillHeadWhenBodyHit051B
 * @run 71:D734
 * WHAT IT DOES: Under state 4, a hit on the next slot sounds $83, records the event and goes to state 4 with the next slot's hit
 * box off.
 * HOW: SoundCommand and RecordObjectEvent.
 * WAITS: no.
 * Entry: X the object, Y the dispatch's (the sound's Y). Exit: X kept; ChainHeadByState051B reads no register after
 * it.
 */
void KillHeadWhenBodyHit051B(uint8_t slot, uint8_t y)
{
    uint8_t body = (uint8_t)(slot + 1);

    if (RD8(OBJ->state[slot]) >= 0x04) {
        return;
    }
    if ((RD8(OBJ->hit_status[body]) & 0x80) == 0) {
        return;
    }
    sound(0x83, slot, y, 0xD747);
    record_event(slot, 0xD74A);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->hitbox_on[body], 0);
}

void abi_KillHeadWhenBodyHit051B(void)
{
    KillHeadWhenBodyHit051B(cpu.x, cpu.y);
}

/*
 * @routine 051F:756 MoveWithScroll051B
 * @run 71:D756
 * WHAT IT DOES: Adds the camera's signed X speed to the object's X.
 * HOW: A signed 8-bit add to the 16-bit X.
 * WAITS: no.
 * Entry: X the object (the body). Exit: X kept; PlaceFlyingBody051B reads no register after it.
 */
void MoveWithScroll051B(uint8_t slot)
{
    uint8_t speed, lo;
    bool carry;

    WR8(ZP->temp00, 0);
    speed = RD8(SCROLLE->speed_x[0]);
    if (speed & 0x80) {
        DEC8(ZP->temp00);
    }
    lo = RD8(OBJ->x_lo[slot]);
    carry = speed + lo > 0xFF;
    WR8(OBJ->x_lo[slot], (uint8_t)(speed + lo));
    speed = RD8(ZP->temp00);
    WR8(OBJ->x_hi[slot], (uint8_t)(speed + RD8(OBJ->x_hi[slot]) + carry));
}

void abi_MoveWithScroll051B(void)
{
    MoveWithScroll051B(cpu.x);
}

/*
 * @routine 051F:76F FlyingHeadFall051B
 * @run 71:D76F
 * WHAT IT DOES: State 4: substate 0 starts the next slot falling at $0100 without loop flag bit 0. Then drips, splashes ($D7C6),
 * steps the next slot's list and moves it down, flickering; off the bottom both slots are cleared.
 * HOW: ApplyVelocityY on slot X+1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyingHeadFall051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t y = 0;

    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->anim_timer[body], 0);
        WR8(OBJ->anim_step[body], 0);
        WR8(OBJ->vy_lo[body], 0x00);
        WR8(OBJ->vy_hi[body], 0x01);
        INC8(OBJ->substate[slot]);
        WR8(OBJ->loop_flags[body], (uint8_t)(RD8(OBJ->loop_flags[body]) & 0xFE));
        return;
    }
    CALL(0xD793, DripFromBody051B(slot));
    CALL(0xD796, SplashBesideBody051B(slot));
    (void)step_list(body, FlyingHeadFall051BList, &y, 0xD7A2);
    move_y(body, 0xD7A5);
    WR8(OBJ->sprite_attr[body], (uint8_t)(0x10 | RD8(OBJ->sprite_attr[body])));
    if (RD8(OBJ->y_hi[body]) != 0x01 && RD8(OBJ->y_lo[body]) < 0xF0) {
        return;
    }
    clear_object(slot, 0xD7C0);
    clear_object(body, 0xD7C4);
}

void abi_FlyingHeadFall051B(void)
{
    FlyingHeadFall051B(cpu.x);
}

/*
 * @routine 051F:7C6 SplashBesideBody051B
 * @run 71:D7C6
 * WHAT IT DOES: One frame in eight, a kind $9D splash in a free slot within 8 of the next slot each way.
 * HOW: Two signed random offsets.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; FlyingHeadFall051B reads no register after it.
 */
void SplashBesideBody051B(uint8_t slot)
{
    uint8_t body = (uint8_t)(slot + 1);
    uint8_t to, offset, lo;
    bool carry;

    if ((RD8(ZP->wave_counter) & 0x07) != 0x06) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xD7D1)) {
        return;
    }
    WR8(ZP->temp01, 0);
    offset = (uint8_t)((random_byte(0xD7D8) & 0x0F) - 0x08);
    WR8(ZP->temp00, offset);
    if (offset & 0x80) {
        DEC8(ZP->temp01);
    }
    WR8(ZP->temp03, 0);
    offset = (uint8_t)((random_byte(0xD7E8) & 0x0F) - 0x08);
    WR8(ZP->temp02, offset);
    if (offset & 0x80) {
        DEC8(ZP->temp03);
    }
    lo = RD8(OBJ->x_lo[body]);
    offset = RD8(ZP->temp00);
    carry = lo + offset > 0xFF;
    WR8(OBJ->x_lo[to], (uint8_t)(lo + offset));
    lo = RD8(OBJ->x_hi[body]);
    WR8(OBJ->x_hi[to], (uint8_t)(lo + RD8(ZP->temp01) + carry));
    lo = RD8(OBJ->y_lo[body]);
    offset = RD8(ZP->temp02);
    carry = lo + offset > 0xFF;
    WR8(OBJ->y_lo[to], (uint8_t)(lo + offset));
    lo = RD8(OBJ->y_hi[body]);
    WR8(OBJ->y_hi[to], (uint8_t)(lo + RD8(ZP->temp03) + carry));
    WR8(OBJ->kind[to], 0x9D);
}

void abi_SplashBesideBody051B(void)
{
    SplashBesideBody051B(cpu.x);
}

/*
 * @routine 0520:01B ClearWhenSlotBelowGone051B
 * @run 71:D81B
 * WHAT IT DOES: State 0 loads the record; later clears the object once the slot below holds no object.
 * HOW: The kind of slot X-1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ClearWhenSlotBelowGone051B(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    if (RD8_IDX(COL(OBJ->kind) - 1, slot) == 0) {         /* OBJ_KIND-1,X: the byte before the column for slot 0 */
        ClearObject(slot);
    }
}

void abi_ClearWhenSlotBelowGone051B(void)
{
    ClearWhenSlotBelowGone051B(cpu.x);
}

/*
 * @routine 0520:02C RisingBubblePicture051B
 * @run 71:D82C
 * WHAT IT DOES: State 0 loads the record as sprite set 6, then steps ($D839); later rises ($D845).
 * HOW: A branch by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
 * StepBubbleList051B.
 */
void RisingBubblePicture051B(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        RiseAndClearAtListEnd051B(slot);
        return;
    }
    load_record(slot, 0xD834);
    WR8(OBJ->sprite_set[slot], 0x06);
    (void)StepBubbleList051B(slot);
}

void abi_RisingBubblePicture051B(void)
{
    RisingBubblePicture051B(cpu.x);
}

/*
 * @routine 0520:039 StepBubbleList051B
 * @run 71:D839
 * WHAT IT DOES: Steps the list at $D4DB.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: the step (Z the list ended); RiseAndClearAtListEnd051B tests only Z.
 */
FrameStep StepBubbleList051B(uint8_t slot)
{
    uint8_t y = 0;                                        /* the step's Y is read by no caller */

    return step_list(slot, StepBubbleList051BList, &y, 0xD844);
}

void abi_StepBubbleList051B(void)
{
    uint8_t y = cpu.y;
    FrameStep step = step_list(cpu.x, StepBubbleList051BList, &y, 0xD844);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 0520:045 RiseAndClearAtListEnd051B
 * @run 71:D845
 * WHAT IT DOES: Rises one dot, steps the list and clears the object at its end.
 * HOW: StepBubbleList051B.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RiseAndClearAtListEnd051B(uint8_t slot)
{
    FrameStep step;

    DEC8(OBJ->y_lo[slot]);
    CALL(0xD84A, step = StepBubbleList051B(slot));
    if (step == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_RiseAndClearAtListEnd051B(void)
{
    RiseAndClearAtListEnd051B(cpu.x);
}
