/*
 * Stage 04's objects, runs CC92-D01C.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage_enemies_l7.h"
#include "stage04_objects_g.h"
#include "calls_b.h"

enum {
    PictureByRise07DEList = 0xCCD6,             /* a frame list */
    GhoulWalkList07DE = 0xCD4C,                 /* a frame list */
    WalkThenChoose07DESpeeds = 0xCD9B,          /* VX words by facing */
    ChooseGhoulAttack07DEChoices = 0xCE04,      /* sixteen choices */
    WalkSpeedByFacing07DESpeeds = 0xCE14,       /* VX words by facing */
    ThrowAtListEnd07DEList = 0xCE40,            /* a frame list */
    LeapAndBounce07DEBounces = 0xCE7C,          /* VY words by bounce */
    SlowAndLandAfterLeap07DESlows = 0xCEE2,     /* X words by facing */
    SinkPaleAndClear07DEList = 0xCF27,          /* a frame list */
    DroppedBoneRise07DESpeeds = 0xCF8D,         /* VX words by facing */
    DroppedBoneRise07DEList = 0xCF91,           /* a frame list */
    DieCheckThenByState07DEStates = 0xCFAB,
    EnterAtRandomEdge07DESides = 0xD01D,        /* VX word and X word by side */
    EnterAtRandomEdge07DERows = 0xD025,         /* four Y */
    DEBRIS_NO_SLOT = 0,                         /* StartDebrisBurst's arm when a search found no slot (debris_burst.c) */
};

/* JSR to a routine of this file. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/* The C SideOfPlayer leaves: its compare's when it made one, else the C it was entered with. */
static bool side_carry(SideResult side, bool before)
{
    return side.carry_set ? side.carry : before;
}

/*
 * @routine 07DE:492 FallPaleAndLand07DE
 * @run 71:CC92
 * WHAT IT DOES: While OBJ_WORK_H counts down, a palette from $8C by it. At Y $D0-$DF bursts debris ($CCE7). Lands (height 8) to
 * the next state; then shows frame $79 or steps ($CCC0).
 * HOW: StopOnLanding with SpriteFlipMask 8.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (StopOnLanding's column when it is not falling pale). Exit: X kept;
 * no caller reads more (it ends an object's handler). It runs on into PictureByRise07DE.
 */
void FallPaleAndLand07DE(uint8_t slot, uint8_t y)
{
    uint8_t fall;
    bool carry;
    Mover m;

    fall = RD8(OBJ->fall_lo[slot]);
    if (fall != 0) {
        y = (uint8_t)(fall >> 4);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(y + 0x8C));
        DEC8(OBJ->fall_lo[slot]);
    }
    fall = (uint8_t)(RD8(OBJ->y_lo[slot]) & 0xF0);
    carry = fall >= 0xD0;
    if (fall == 0xD0) {
        CALL(0xCCB1, carry = DebrisWithSound07DE(slot, y));
    }
    WR8(ZP->sprite_flip_mask, 0x08);
    CALL(0xCCB8, m = StopOnLanding(0x08, slot, y, carry));
    if ((m.hits & 0x01) != 0) {
        WR8(OBJ->substate[slot], 0);
        INC8(OBJ->state[slot]);
    }
    PictureByRise07DE(slot);
}

void abi_FallPaleAndLand07DE(void)
{
    FallPaleAndLand07DE(cpu.x, cpu.y);
}

/*
 * @routine 07DE:4C0 PictureByRise07DE
 * @run 71:CCC0
 * WHAT IT DOES: Frame $79 while falling; while rising, steps the list at $CCD6.
 * HOW: The sign of the Y speed.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PictureByRise07DE(uint8_t slot)
{
    uint8_t y = 0;

    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0) {
        WR8(OBJ->frame[slot], 0x79);
        return;
    }
    WR8(ZP->temp10, (uint8_t)PictureByRise07DEList);
    WR8(ZP->temp11, (uint8_t)(PictureByRise07DEList >> 8));
    (void)StepObjectFrames(slot, &y);
}

void abi_PictureByRise07DE(void)
{
    PictureByRise07DE(cpu.x);
}

/*
 * @routine 07DE:4E7 DebrisWithSound07DE
 * @run 71:CCE7
 * WHAT IT DOES: Sound $23 on the first screen and a debris burst with count 0.
 * HOW: A tail jump to StartDebrisBurst.
 * WAITS: no.
 * Entry: X the object, Y kept through the calls. Exit: as StartDebrisBurst (a tail jump) with A 0: true (C set) when
 * all six started; Y kept.
 */
bool DebrisWithSound07DE(uint8_t slot, uint8_t y)
{
    ObjArm burst;

    sound_on_screen(0x23, slot, y, 0xCCEC);
    burst = StartDebrisBurst(slot, 0x00, y);
    return burst.arm != DEBRIS_NO_SLOT && burst.fourth >= 6;
}

void abi_DebrisWithSound07DE(void)
{
    abi_flag(P_C, DebrisWithSound07DE(cpu.x, cpu.y));
}

/*
 * @routine 07DE:4F0 RestThenRise07DE
 * @run 71:CCF0
 * WHAT IT DOES: Substate 0: stops with a wait of $20 and clears the object far off the screen. Then steps the list at $CD4C and,
 * the wait over, faces the player and goes on; checks the ground ($CD55).
 * HOW: Substate branches.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and it reaches the
 * probe). Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RestThenRise07DE(uint8_t slot, uint8_t y)
{
    FrameStep step;
    SideResult side;
    uint8_t high;
    bool carry;

    if (RD8(OBJ->substate[slot]) == 0) {
        restart_animation(slot);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->piece_place[slot], 0x20);
        INC8(OBJ->substate[slot]);
        high = RD8(OBJ->x_hi[slot]);
        if (high == 0) {
            return;
        }
        if (high & 0x80) {
            if (RD8(OBJ->x_lo[slot]) >= 0xC0) {
                return;
            }
        } else if (RD8(OBJ->x_lo[slot]) < 0x40) {
            return;
        }
        ClearObject(slot);
        return;
    }
    step = step_list(slot, GhoulWalkList07DE, &y, 0xCD31);
    carry = step == FRAME_CHANGED;
    if (DEC8(OBJ->piece_place[slot]) == 0) {
        CALL(0xCD39, side = SideOfPlayer(slot));
        carry = side_carry(side, carry);
        WR8(OBJ->facing_left[slot], (uint8_t)(side.sides & 0x01));
        WR8(OBJ->piece_place[slot], 0x40);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
    }
    RestOffEdge07DE(slot, y, carry);
}

void abi_RestThenRise07DE(void)
{
    RestThenRise07DE(cpu.x, cpu.y);
}

/*
 * @routine 07DE:555 RestOffEdge07DE
 * @run 71:CD55
 * WHAT IT DOES: Without ground below (probe $2B), stops and goes to state 3.
 * HOW: ProbeTerrain with SpriteFlipMask 8.
 * WAITS: no.
 * Entry: X the object; Y and C as the step before left them (the probe's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void RestOffEdge07DE(uint8_t slot, uint8_t y, bool carry)
{
    WR8(ZP->sprite_flip_mask, 0x08);
    if ((probe_terrain(0x2B, slot, y, carry, 0xCD5E).answer & 0x01) != 0) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->state[slot], 0x03);
}

void abi_RestOffEdge07DE(void)
{
    RestOffEdge07DE(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DE:574 WalkThenChoose07DE
 * @run 71:CD74
 * @stop CD9B
 * WHAT IT DOES: Steps the list at $CD4C and walks the way it faces while OBJ_PIECE_PLACE counts; at zero chooses ($CD9F).
 * HOW: A speed table by facing; then the ground check.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkThenChoose07DE(uint8_t slot)
{
    AxisMove moved;
    uint8_t row, y = 0;

    (void)step_list(slot, GhoulWalkList07DE, &y, 0xCD7F);
    if (DEC8(OBJ->piece_place[slot]) == 0) {
        ChooseGhoulAttack07DE(slot);
        return;
    }
    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(WalkThenChoose07DESpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(WalkThenChoose07DESpeeds + row)));
    CALL(0xCD98, moved = ApplyVelocityX(slot));
    RestOffEdge07DE(slot, row, move_carry(moved));
}

void abi_WalkThenChoose07DE(void)
{
    WalkThenChoose07DE(cpu.x);
}

/*
 * @routine 07DE:59F ChooseGhoulAttack07DE
 * @run 71:CD9F
 * WHAT IT DOES: Faces the player, stops, and by a random table goes to state 6, to state 4, or leaps (state 7) walking on
 * ($CDF2).
 * HOW: NextRandom's high bits.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). For a leap it runs on into
 * WalkSpeedByFacing07DE.
 */
void ChooseGhoulAttack07DE(uint8_t slot)
{
    uint8_t choice;

    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xCDA2) & 0x01));
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    choice = (uint8_t)(random_byte(0xCDB0) >> 4);
    choice = rd8((uint16_t)(ChooseGhoulAttack07DEChoices + choice));
    if (choice == 0) {
        WR8(OBJ->state[slot], 0x06);
        return;
    }
    if (choice == 1) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->hitbox_half_w[slot], 0x16);
    WR8(OBJ->hitbox_half_h[slot], 0x08);
    WR8(OBJ->frame[slot], 0x74);
    WR8(OBJ->work_k[slot], 0);
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->substate[slot], 0);
    WalkSpeedByFacing07DE(slot);
}

void abi_ChooseGhoulAttack07DE(void)
{
    ChooseGhoulAttack07DE(cpu.x);
}

/*
 * @routine 07DE:5F2 WalkSpeedByFacing07DE
 * @run 71:CDF2
 * WHAT IT DOES: The X speed the table gives for the facing.
 * HOW: Two loads.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it.
 */
void WalkSpeedByFacing07DE(uint8_t slot)
{
    uint8_t row;

    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(WalkSpeedByFacing07DESpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(WalkSpeedByFacing07DESpeeds + row)));
}

void abi_WalkSpeedByFacing07DE(void)
{
    WalkSpeedByFacing07DE(cpu.x);
}

/*
 * @routine 07DE:618 ThrowAtListEnd07DE
 * @run 71:CE18
 * WHAT IT DOES: Steps the list at $CE40; at its end starts a kind $2F object facing the same way and goes to state 4. Then the
 * ground check.
 * HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void ThrowAtListEnd07DE(uint8_t slot, uint8_t y)
{
    FrameStep step;
    uint8_t to;
    bool carry;

    step = step_list(slot, ThrowAtListEnd07DEList, &y, 0xCE23);
    if (step != FRAME_LIST_ENDED) {
        RestOffEdge07DE(slot, y, step == FRAME_CHANGED);
        return;
    }
    carry = find_slot(FindFreeSlotFrom30, &to, 0xCE28);
    if (carry) {
        start_at_place(0x2F, slot, to, 0xCE2F);
        WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
    }
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
    RestOffEdge07DE(slot, to, carry);
}

void abi_ThrowAtListEnd07DE(void)
{
    ThrowAtListEnd07DE(cpu.x, cpu.y);
}

/*
 * @routine 07DE:64D LeapAndBounce07DE
 * @run 71:CE4D
 * @stop CE7C
 * WHAT IT DOES: Substate 0: on landing takes the walking speed and bounces up to twice by the table; then substate 1 ($CE80).
 * HOW: StopOnLanding with height $0A.
 * WAITS: no.
 * Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
 * reads more (it ends an object's handler).
 */
void LeapAndBounce07DE(uint8_t slot, uint8_t y, bool carry)
{
    Mover m;
    uint8_t bounce, row;

    if (RD8(OBJ->substate[slot]) != 0) {
        SlowAndLandAfterLeap07DE(slot);
        return;
    }
    CALL(0xCE57, m = StopOnLanding(0x0A, slot, y, carry));
    if ((m.hits & 0x01) == 0) {
        return;
    }
    CALL(0xCE5C, WalkSpeedByFacing07DE(slot));
    bounce = RD8(OBJ->work_k[slot]);
    if (bounce >= 0x02) {
        INC8(OBJ->substate[slot]);
        return;
    }
    row = (uint8_t)(RD8(OBJ->work_k[slot]) << 1);
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(LeapAndBounce07DEBounces + 1 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(LeapAndBounce07DEBounces + row)));
    INC8(OBJ->work_k[slot]);
}

void abi_LeapAndBounce07DE(void)
{
    LeapAndBounce07DE(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 07DE:680 SlowAndLandAfterLeap07DE
 * @run 71:CE80
 * WHAT IT DOES: Slows the X speed and moves with the ground. Stopped, hit a wall or fallen off: hops up in state 3 ($CEA9) or
 * rests ($CECD).
 * HOW: MoveAndLand with height $0A.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SlowAndLandAfterLeap07DE(uint8_t slot)
{
    Mover m;
    uint8_t row, lo, hi, step;
    unsigned sum;
    bool carry;

    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    lo = RD8(OBJ->vx_lo[slot]);
    step = rd8((uint16_t)(SlowAndLandAfterLeap07DESlows + row));
    carry = lo + step > 0xFF;
    WR8(OBJ->vx_lo[slot], (uint8_t)(lo + step));
    hi = RD8(OBJ->vx_hi[slot]);
    sum = (unsigned)hi + rd8((uint16_t)(SlowAndLandAfterLeap07DESlows + 1 + row)) + carry;
    WR8(OBJ->vx_hi[slot], (uint8_t)sum);
    carry = sum > 0xFF;
    if (((uint8_t)sum | RD8(OBJ->vx_lo[slot])) != 0) {
        CALL(0xCEA2, m = MoveAndLand(0x0A, slot, row, carry));
        if ((m.hits & 0x02) == 0) {
            if ((m.hits & 0x01) != 0) {
                return;
            }
            WR8(OBJ->vx_hi[slot], 0);
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vy_hi[slot], 0);
            WR8(OBJ->vy_lo[slot], 0);
            WR8(OBJ->state[slot], 0x03);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->hitbox_half_w[slot], 0x0C);
    WR8(OBJ->hitbox_half_h[slot], 0x10);
    WR8(OBJ->state[slot], 0x03);
}

void abi_SlowAndLandAfterLeap07DE(void)
{
    SlowAndLandAfterLeap07DE(cpu.x);
}

/*
 * @routine 07DE:6E6 DieRisingThenFall07DE
 * @run 71:CEE6
 * WHAT IT DOES: Substate 0 starts a rise of -4; later bursts at Y $D0-$DF, falls, and shows the falling picture.
 * HOW: Into PictureByRise07DE.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the debris sound's Y). Exit: X kept; no caller reads more (it ends
 * an object's handler). It runs on into PictureByRise07DE.
 */
void DieRisingThenFall07DE(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->vy_hi[slot], 0xFC);
        WR8(OBJ->vy_lo[slot], 0x00);
        INC8(OBJ->substate[slot]);
        return;
    }
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == 0xD0) {
        CALL(0xCF05, (void)DebrisWithSound07DE(slot, y));
    }
    (void)gravity_unlimited(slot, 0xCF08);
    move(slot, 0xCF0B);
    PictureByRise07DE(slot);
}

void abi_DieRisingThenFall07DE(void)
{
    DieRisingThenFall07DE(cpu.x, cpu.y);
}

/*
 * @routine 07DE:70E SinkPaleAndClear07DE
 * @run 71:CF0E
 * WHAT IT DOES: Palette $8B, moves down the Y speed and clears the object when the list at $CF27 ends.
 * HOW: ApplyVelocityY and StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SinkPaleAndClear07DE(uint8_t slot)
{
    uint8_t y = 0;

    WR8(OBJ->sprite_attr[slot], 0x8B);
    move_y(slot, 0xCF16);
    if (step_list(slot, SinkPaleAndClear07DEList, &y, 0xCF21) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_SinkPaleAndClear07DE(void)
{
    SinkPaleAndClear07DE(cpu.x);
}

/*
 * @routine 07DE:758 DroppedBoneRise07DE
 * @run 71:CF58
 * WHAT IT DOES: State 0: sound $25, loads the record, rises one step and takes the X speed by facing. Later steps the list at
 * $CF91 and moves sideways.
 * HOW: Stores and tail jumps.
 * WAITS: no.
 * Entry: X the object, Y as the dispatch left it (the sound's Y in state 0). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void DroppedBoneRise07DE(uint8_t slot, uint8_t y)
{
    uint8_t row;

    if (RD8(OBJ->state[slot]) != 0) {
        (void)step_list(slot, DroppedBoneRise07DEList, &y, 0xCF8A);
        (void)ApplyVelocityX(slot);
        return;
    }
    sound_on_screen(0x25, slot, y, 0xCF62);
    load_record(slot, 0xCF65);
    WR8(OBJ->vy_hi[slot], 0xF5);
    move_y(slot, 0xCF6D);
    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DroppedBoneRise07DESpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(DroppedBoneRise07DESpeeds + row)));
}

void abi_DroppedBoneRise07DE(void)
{
    DroppedBoneRise07DE(cpu.x, cpu.y);
}

/*
 * @routine 07DE:796 DieCheckThenByState07DE
 * @run 71:CF96
 * WHAT IT DOES: Takes a killing hit ($CFB3) and goes to the state's handler.
 * HOW: A table of handlers at $CFAB.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void DieCheckThenByState07DE(uint8_t slot)
{
    CALL(0xCF99, DieWhenHit07DECFB3(slot));
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, DieCheckThenByState07DEStates);
}

void abi_DieCheckThenByState07DE(void)
{
    DieCheckThenByState07DE(cpu.x);
}

/*
 * @routine 07DE:7B3 DieWhenHit07DECFB3
 * @run 71:CFB3
 * WHAT IT DOES: A hit under state 3 turns it into sprite set 3 rising slowly, without a hit box, in state 3.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; DieCheckThenByState07DE reads no register after it.
 */
void DieWhenHit07DECFB3(uint8_t slot)
{
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    if (RD8(OBJ->state[slot]) >= 0x03) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation(slot);
    WR8(OBJ->sprite_set[slot], 0x03);
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0xFE);
    WR8(OBJ->state[slot], 0x03);
}

void abi_DieWhenHit07DECFB3(void)
{
    DieWhenHit07DECFB3(cpu.x);
}

/*
 * @routine 07DE:7E2 EnterAtRandomEdge07DE
 * @run 71:CFE2
 * WHAT IT DOES: Loads the record; a random speed and X from one of two sides, a random Y, facing the player.
 * HOW: Tables by NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void EnterAtRandomEdge07DE(uint8_t slot)
{
    uint8_t r, row;

    load_record(slot, 0xCFE5);
    r = random_byte(0xCFE8);
    WR8(OBJ->piece_next[slot], r);
    row = (uint8_t)((r & 0x01) << 2);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(EnterAtRandomEdge07DESides + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(EnterAtRandomEdge07DESides + row)));
    WR8(OBJ->x_hi[slot], rd8((uint16_t)(EnterAtRandomEdge07DESides + 3 + row)));
    WR8(OBJ->x_lo[slot], rd8((uint16_t)(EnterAtRandomEdge07DESides + 2 + row)));
    row = (uint8_t)(random_byte(0xD00B) & 0x03);
    WR8(OBJ->y_lo[slot], rd8((uint16_t)(EnterAtRandomEdge07DERows + row)));
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xD017) & 0x01));
}

void abi_EnterAtRandomEdge07DE(void)
{
    EnterAtRandomEdge07DE(cpu.x);
}
