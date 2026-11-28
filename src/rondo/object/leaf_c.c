/*
 * Routines of the overlays of stages 06, 07 and 08 that call nothing: hit boxes and speeds by frame or step, counters
 * that step a state, checks of other slots' states, and the steps of the stage's scroll byte.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "leaf_c.h"

enum {
    HIT_BY_ANY = 0xE0,              /* OBJ_HIT_STATUS bits 5 to 7 */
    HIT_STATUS_HIT = 0x80,          /* OBJ_HIT_STATUS bit 7 */
    RECORD_ARG_MASK = 0x7F,         /* OBJ_START_ARG without its top bit */
    PACE_KEEP = 0x87,               /* OBJ_PACE with bits 3 to 6 cleared */
    HITBOX_ON_X_ONLY = 0x02,        /* OBJ_HITBOX_ON for the boxes moved by frame */
    KIND_BROKEN = 0x9C,             /* the kind a broken part of Stage 08 becomes */
    PIECES_AFTER = 9,               /* the slots after the object's that Stage 07 drives */
    KIND_STAGE06_PART = 0x2B,
    KIND_STAGE06_2C = 0x2C,
    KIND_STAGE07_GUARD = 0x2D,
    KIND_STAGE08_LEADER = 0x22
};

/* The four bytes of a frame's record, read and stored one by one: X offset, Y offset, half width, half height. */
static void hit_box_from(uint16_t table, uint8_t index, uint8_t slot)
{
    uint8_t value = rd8((uint16_t)(table + index));

    WR8(OBJ->hitbox_dx[slot], value);
    value = rd8((uint16_t)(table + 1 + index));
    WR8(OBJ->hitbox_dy[slot], value);
    value = rd8((uint16_t)(table + 2 + index));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(table + 3 + index));
    WR8(OBJ->hitbox_half_h[slot], value);
}

/* A speed record (X low, high, Y low, high) into the object's speeds, each high byte before its low byte. */
static void speeds_from(uint16_t table, uint8_t index, uint8_t slot)
{
    uint8_t value = rd8((uint16_t)(table + 1 + index));

    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(table + index));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(table + 3 + index));
    WR8(OBJ->vy_hi[slot], value);
    value = rd8((uint16_t)(table + 2 + index));
    WR8(OBJ->vy_lo[slot], value);
}

/* OBJ_WORK_F:OBJ_WORK_G one step toward the high byte target of OBJ_WORK_J's step, by that step's speed. */
static void ease_toward(uint16_t targets, uint16_t speeds, uint8_t slot)
{
    uint8_t index = (uint8_t)(RD8(OBJ->work_j[slot]) << 1);
    uint8_t high = RD8(OBJ->work_f[slot]);
    uint8_t target = rd8((uint16_t)(targets + index));
    bool down = high > target;
    uint8_t low, speed;
    unsigned sum;

    if (high == target) {
        down = RD8(OBJ->work_g[slot]) != 0;
        if (!down) {
            return;
        }
    }
    if (!down) {
        low = RD8(OBJ->work_g[slot]);
        speed = rd8((uint16_t)(speeds + index));
        sum = (unsigned)low + speed;
        WR8(OBJ->work_g[slot], (uint8_t)sum);
        high = RD8(OBJ->work_f[slot]);
        speed = rd8((uint16_t)(speeds + 1 + index));
        high = (uint8_t)(high + speed + (sum >> 8));
        WR8(OBJ->work_f[slot], high);
        if (high == rd8((uint16_t)(targets + index))) {
            WR8(OBJ->work_g[slot], 0);
        }
        return;
    }
    low = RD8(OBJ->work_g[slot]);
    speed = rd8((uint16_t)(speeds + index));
    sum = (unsigned)low - speed;
    WR8(OBJ->work_g[slot], (uint8_t)sum);
    high = RD8(OBJ->work_f[slot]);
    speed = rd8((uint16_t)(speeds + 1 + index));
    high = (uint8_t)(high - speed - ((sum >> 8) & 1));
    WR8(OBJ->work_f[slot], high);
    if (high >= rd8((uint16_t)(targets + index))) {
        return;
    }
    high = rd8((uint16_t)(targets + index));
    WR8(OBJ->work_f[slot], high);
    WR8(OBJ->work_g[slot], 0);
}

/* The next byte of an overlay's table by zField82, stepped on first, into zField83. */
static LeafTableStep step_field82(uint16_t table)
{
    LeafTableStep result;

    INC8(ZP->field82);
    result.step = RD8(ZP->field82);
    result.value = rd8((uint16_t)(table + result.step));
    WR8(ZP->field83, result.value);
    return result;
}

/* The registers the stage's flow reads: A the byte (stored on in zField86), Y the step, N and Z from the byte. */
static void table_step_shim(LeafTableStep result)
{
    cpu.a = result.value;
    cpu.y = result.step;
    abi_nz(result.value);
}

/* DEC OBJ_WORK_K; while it runs, the animation restarted in substate 1. False once it has run out. */
static bool repeat_again(uint8_t slot)
{
    if (DEC8(OBJ->work_k[slot]) == 0) {
        return false;
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->substate[slot], 0x01);
    return true;
}

/* The hit box on with the frame's X offset, for frames below end; from end on, off. */
static void hit_box_x_by_frame(uint16_t offsets, uint8_t first, uint8_t end, uint8_t slot)
{
    uint8_t frame, offset;

    WR8(OBJ->hitbox_on[slot], HITBOX_ON_X_ONLY);
    frame = RD8(OBJ->frame[slot]);
    if (frame < end) {
        offset = rd8((uint16_t)(offsets + (uint8_t)(frame - first)));
        WR8(OBJ->hitbox_dx[slot], offset);
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->hitbox_dx[slot], 0);
}

/* The speeds of OBJ_WORK_K's record, the hit box off, OBJ_PACE bits 3 to 6 cleared, the substate stepped. */
static void launch_by_step(uint16_t speeds, uint8_t slot)
{
    uint8_t index = (uint8_t)(RD8(OBJ->work_k[slot]) << 2);

    speeds_from(speeds, index, slot);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) & PACE_KEEP));
    INC8(OBJ->substate[slot]);
}

/* OBJ_WORK_I from the table by OBJ_WORK_K, the substate stepped. */
static void work_i_by_step(uint16_t values, uint8_t slot)
{
    uint8_t step = RD8(OBJ->work_k[slot]);
    uint8_t value = rd8((uint16_t)(values + step));

    WR8(OBJ->work_i[slot], value);
    INC8(OBJ->substate[slot]);
}

/*
 * @routine 0A8D:66A StepField82Table0A8D
 * @run 6B:866A
 * WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 06's
 * $8000 overlay).
 * HOW: INC, then a table read by the new step.
 * WAITS: no.
 * Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's flow
 * stores A).
 */
enum {
    StepField82Table0A8DBytes = 0x9CAC,   /* the byte for each step of zField82 */
};

LeafTableStep StepField82Table0A8D(void)
{
    return step_field82(StepField82Table0A8DBytes);
}

void abi_StepField82Table0A8D(void)
{
    table_step_shim(StepField82Table0A8D());
}

/*
 * @routine 0A99:6BD BecomeKindInA0A99
 * @run 70:A6BD
 * WHAT IT DOES: Turns the object into the kind in A, with OBJ_WORK_D 3 and its state back to 0 (Stage 06's
 * overlay).
 * HOW: Three stores.
 * WAITS: no.
 * Entry: the object and the new kind (X and A). Exit: X kept; no caller reads more.
 */
void BecomeKindInA0A99(uint8_t slot, uint8_t kind)
{
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->work_d[slot], 0x03);
    WR8(OBJ->state[slot], 0);
}

void abi_BecomeKindInA0A99(void)
{
    BecomeKindInA0A99(cpu.x, cpu.a);
}

/*
 * @routine 0A9A:794 DriftWithScrollSpeed0A9A
 * @run 70:AF94
 * WHAT IT DOES: While the scroll moves (ScrollSpeedX not 0), moves the object's X by a step chosen by the speed's
 * sign (Stage 06's overlay).
 * HOW: Bit 7 of the speed rolled down to bit 1 gives the word's index; a 16-bit add to the X position.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    DriftWithScrollSpeed0A9ASteps = 0xAFB3,   /* two X steps, a word each: for a speed of 0 to $7F, then for $80 up */
};

void DriftWithScrollSpeed0A9A(uint8_t slot)
{
    uint8_t speed = RD8(SCROLLE->speed_x[0x00]);
    uint8_t index, position, step;
    unsigned sum;

    if (speed == 0) {
        return;
    }
    index = (speed & 0x80) ? 2 : 0;
    position = RD8(OBJ->x_lo[slot]);
    step = rd8((uint16_t)(DriftWithScrollSpeed0A9ASteps + index));
    sum = (unsigned)position + step;
    WR8(OBJ->x_lo[slot], (uint8_t)sum);
    position = RD8(OBJ->x_hi[slot]);
    step = rd8((uint16_t)(DriftWithScrollSpeed0A9ASteps + 1 + index));
    WR8(OBJ->x_hi[slot], (uint8_t)(position + step + (sum >> 8)));
}

void abi_DriftWithScrollSpeed0A9A(void)
{
    DriftWithScrollSpeed0A9A(cpu.x);
}

/*
 * @routine 0A9A:7F9 CountDownThenState0A9A
 * @run 70:AFF9
 * WHAT IT DOES: Counts OBJ_WORK_D down; once it is zero, steps the object's state on (Stage 06's overlay).
 * HOW: A load, then DEC or INC.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void CountDownThenState0A9A(uint8_t slot)
{
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_CountDownThenState0A9A(void)
{
    CountDownThenState0A9A(cpu.x);
}

/*
 * @routine 0A9B:312 CountKind2CFrom30_0A9B
 * @run 70:B312
 * WHAT IT DOES: Counts the objects of kind $2C in slots $30 to $3F into zTemp00 and leaves the count in A (Stage
 * 06's overlay).
 * HOW: A loop over the slots with a compare of each kind.
 * WAITS: no.
 * Entry: nothing. Exit: the count (A, N and Z from it); Y $40, C set; X kept.
 */
uint8_t CountKind2CFrom30_0A9B(void)
{
    uint8_t slot;

    WR8(ZP->temp00, 0);
    for (slot = 0x30; slot < 0x40; slot++) {
        if (RD8(OBJ->kind[slot]) == KIND_STAGE06_2C) {
            INC8(ZP->temp00);
        }
    }
    return RD8(ZP->temp00);
}

void abi_CountKind2CFrom30_0A9B(void)
{
    uint8_t count = CountKind2CFrom30_0A9B();

    cpu.a = count;
    cpu.y = 0x40;
    abi_nz(count);
    abi_flag(P_C, true);
}

/*
 * @routine 0A9B:33F CheckPartnerOrHit0A9B
 * @run 70:B33F
 * WHAT IT DOES: With OBJ_WORK_I not 5, puts the object in state 3 unless the slot 5 less OBJ_WORK_I after it holds
 * kind $2B; with 5, once it has been hit (OBJ_HIT_STATUS bits 5 to 7) it becomes kind $2C in state 0 (Stage 06's
 * overlay).
 * HOW: A compare of OBJ_WORK_I; the slot found by an add of X; stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void CheckPartnerOrHit0A9B(uint8_t slot)
{
    uint8_t partner;

    if (RD8(OBJ->work_i[slot]) != 0x05) {
        WR8(ZP->temp00, (uint8_t)(0x05 - RD8(OBJ->work_i[slot])));
        partner = (uint8_t)(slot + RD8(ZP->temp00));
        if (RD8(OBJ->kind[partner]) != KIND_STAGE06_PART) {
            WR8(OBJ->state[slot], 0x03);
        }
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & HIT_BY_ANY) != 0) {
        WR8(OBJ->kind[slot], KIND_STAGE06_2C);
        WR8(OBJ->state[slot], 0);
    }
}

void abi_CheckPartnerOrHit0A9B(void)
{
    CheckPartnerOrHit0A9B(cpu.x);
}

/*
 * @routine 0A9C:118 WaitForSlotThenFind0A9C
 * @run 70:B918
 * WHAT IT DOES: In substate 0 waits for the slot in OBJ_START_ARG to be empty, then counts OBJ_WORK_P down from 0;
 * when the count runs out looks in slots $10 to $4F for kind $C9 and keeps its slot in OBJ_START_ARG (Stage 06's
 * overlay).
 * HOW: Two arms by the substate; a search loop.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void WaitForSlotThenFind0A9C(uint8_t slot)
{
    uint8_t other;

    if (RD8(OBJ->substate[slot]) == 0) {
        other = RD8(OBJ->start_arg[slot]);
        if (RD8(OBJ->kind[other]) == 0) {
            WR8(OBJ->start_arg[slot], 0);
            WR8(OBJ->work_p[slot], 0);
            INC8(OBJ->substate[slot]);
        }
        return;
    }
    if (DEC8(OBJ->work_p[slot]) != 0) {
        return;
    }
    for (other = 0x10; other != 0x50; other++) {
        if (RD8(OBJ->kind[other]) == 0xC9) {
            WR8(OBJ->start_arg[slot], other);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
}

void abi_WaitForSlotThenFind0A9C(void)
{
    WaitForSlotThenFind0A9C(cpu.x);
}

/*
 * @routine 0A9D:737 FlipBelowRow50AtRight0A9D
 * @run 71:C737
 * WHAT IT DOES: Clears OBJ_SPRITE_FLIP unless the object is at Y $50 or more and its screen X is $830 or more; then
 * sets it from a table by the state (Stage 06's overlay).
 * HOW: A compare of Y, a 16-bit screen X from the scroll and two compares, a table read.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    FlipBelowRow50AtRight0A9DFlips = 0xC767,   /* the sprite flip byte by state */
};

void FlipBelowRow50AtRight0A9D(uint8_t slot)
{
    uint8_t position, scroll, screen, state, flip;
    unsigned sum;

    if (RD8(OBJ->y_lo[slot]) >= 0x50) {
        position = RD8(OBJ->x_lo[slot]);
        scroll = RD8(SCROLL->x_lo[0x00]);
        sum = (unsigned)position + scroll;
        WR8(ZP->temp00, (uint8_t)sum);
        position = RD8(OBJ->x_hi[slot]);
        scroll = RD8(SCROLLE->x_hi_screen[0x00]);
        screen = (uint8_t)(position + scroll + (sum >> 8));
        if (screen >= 0x08 && (screen != 0x08 || RD8(ZP->temp00) >= 0x30)) {
            state = RD8(OBJ->state[slot]);
            flip = rd8((uint16_t)(FlipBelowRow50AtRight0A9DFlips + state));
            WR8(OBJ->sprite_flip[slot], flip);
            return;
        }
    }
    WR8(OBJ->sprite_flip[slot], 0);
}

void abi_FlipBelowRow50AtRight0A9D(void)
{
    FlipBelowRow50AtRight0A9D(cpu.x);
}

/*
 * @routine 0A9E:07E SetSpeedByFacingAndStep0A9E
 * @run 71:C87E
 * WHAT IT DOES: Sets the object's X and Y speeds from a table of four-byte records chosen by its facing and
 * OBJ_WORK_D, then steps the state on (Stage 06's overlay).
 * HOW: The facing's base plus four times OBJ_WORK_D indexes the records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    SetSpeedByFacingAndStep0A9EBases = 0xC8AB,   /* the record index for each facing */
    SetSpeedByFacingAndStep0A9ESpeeds = 0xC8AD,   /* X speed low, high, Y speed low, high per record */
};

void SetSpeedByFacingAndStep0A9E(uint8_t slot)
{
    uint8_t facing = RD8(OBJ->facing_left[slot]);
    uint8_t base = rd8((uint16_t)(SetSpeedByFacingAndStep0A9EBases + facing));
    uint8_t index;

    WR8(ZP->temp00, base);
    index = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    index = (uint8_t)(index + RD8(ZP->temp00));
    speeds_from(SetSpeedByFacingAndStep0A9ESpeeds, index, slot);
    INC8(OBJ->state[slot]);
}

void abi_SetSpeedByFacingAndStep0A9E(void)
{
    SetSpeedByFacingAndStep0A9E(cpu.x);
}

/*
 * @routine 0A9E:785 RepeatOrStand0A9E
 * @run 71:CF85
 * WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
 * at $CF96, the stand that another routine jumps to as well (Stage 06's overlay).
 * HOW: DEC; at zero a tail into the routine at $CF96, else three stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void RepeatOrStand0A9E(uint8_t slot)
{
    if (!repeat_again(slot)) {
        run_routine(0xCF96);
    }
}

void abi_RepeatOrStand0A9E(void)
{
    RepeatOrStand0A9E(cpu.x);
}

/*
 * @routine 0A9F:197 HitBoxByFrame0A9F_197
 * @run 71:D197
 * WHAT IT DOES: Gives the object the hit box of its frame from $92 on (Stage 06's overlay).
 * HOW: Four times the frame less $92 indexes four-byte records: X and Y offset, half width, half height.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxByFrame0A9F_197Boxes = 0xD1B9,   /* X offset, Y offset, half width, half height per frame */
};

void HitBoxByFrame0A9F_197(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x92) << 2);

    hit_box_from(HitBoxByFrame0A9F_197Boxes, index, slot);
}

void abi_HitBoxByFrame0A9F_197(void)
{
    HitBoxByFrame0A9F_197(cpu.x);
}

/*
 * @routine 0A9F:5A7 StaggerWhenHit0A9F
 * @run 71:D5A7
 * WHAT IT DOES: In the states a table marks, an object hit 5 times or more restarts its animation in state 7 (Stage
 * 06's overlay).
 * HOW: A table read by the state, a compare of OBJ_HIT_TAKEN, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    StaggerWhenHit0A9FStates = 0xD5C2,   /* nonzero for the states in which a hit counts */
};

void StaggerWhenHit0A9F(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (rd8((uint16_t)(StaggerWhenHit0A9FStates + state)) != 0 && RD8(OBJ->hit_taken[slot]) >= 0x05) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        WR8(OBJ->state[slot], 0x07);
    }
}

void abi_StaggerWhenHit0A9F(void)
{
    StaggerWhenHit0A9F(cpu.x);
}

/*
 * @routine 0A9F:5F4 HitBoxByFrame0A9F_5F4
 * @run 71:D5F4
 * WHAT IT DOES: Gives the object the hit box of its frame $AD to $CC; from frame $CD on it has none (Stage 06's
 * overlay).
 * HOW: A compare, then four times the frame less $AD indexes four-byte records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxByFrame0A9F_5F4Boxes = 0xDC3D,   /* X offset, Y offset, half width, half height per frame */
};

void HitBoxByFrame0A9F_5F4(uint8_t slot)
{
    uint8_t frame = RD8(OBJ->frame[slot]);

    if (frame >= 0xCD) {
        WR8(OBJ->hitbox_half_w[slot], 0);
        WR8(OBJ->hitbox_half_h[slot], 0);
        return;
    }
    hit_box_from(HitBoxByFrame0A9F_5F4Boxes, (uint8_t)((uint8_t)(frame - 0xAD) << 2), slot);
}

void abi_HitBoxByFrame0A9F_5F4(void)
{
    HitBoxByFrame0A9F_5F4(cpu.x);
}

/*
 * @routine 0A9F:726 NextPatternStep0A9F
 * @run 71:D726
 * WHAT IT DOES: Restarts the animation and takes the next step of an eight-step pattern: its substate and
 * OBJ_WORK_C by OBJ_WORK_K (Stage 06's overlay).
 * HOW: OBJ_WORK_K's low three bits index the substates; the substate indexes OBJ_WORK_C's values.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    NextPatternStep0A9FSubstates = 0xD743,   /* the substate for each of the eight steps */
    NextPatternStep0A9FWorkC = 0xD74B,   /* OBJ_WORK_C for each substate */
};

void NextPatternStep0A9F(uint8_t slot)
{
    uint8_t step, substate, value;

    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    step = (uint8_t)(RD8(OBJ->work_k[slot]) & 0x07);
    substate = rd8((uint16_t)(NextPatternStep0A9FSubstates + step));
    WR8(OBJ->substate[slot], substate);
    value = rd8((uint16_t)(NextPatternStep0A9FWorkC + substate));
    WR8(OBJ->work_c[slot], value);
    INC8(OBJ->work_k[slot]);
}

void abi_NextPatternStep0A9F(void)
{
    NextPatternStep0A9F(cpu.x);
}

/*
 * @routine 0AA0:4DC State4WhenHitTwice0AA0
 * @run 71:DCDC
 * WHAT IT DOES: Puts an object hit twice or more in state 4, substate 0, unless it is in state 4 already (Stage
 * 06's overlay).
 * HOW: Two compares, two stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void State4WhenHitTwice0AA0(uint8_t slot)
{
    if (RD8(OBJ->hit_taken[slot]) >= 0x02 && RD8(OBJ->state[slot]) != 0x04) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_State4WhenHitTwice0AA0(void)
{
    State4WhenHitTwice0AA0(cpu.x);
}

/*
 * @routine 0AA0:4F3 StateOnAtColumn0AA0
 * @run 71:DCF3
 * WHAT IT DOES: Steps the state on when the object stands in the first screen column its OBJ_START_ARG names (X
 * high byte 0, X low byte's top four bits equal to it) (Stage 06's overlay).
 * HOW: Two compares and INC.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void StateOnAtColumn0AA0(uint8_t slot)
{
    uint8_t column;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    column = (uint8_t)(RD8(OBJ->x_lo[slot]) & 0xF0);
    if (column == RD8(OBJ->start_arg[slot])) {
        INC8(OBJ->state[slot]);
    }
}

void abi_StateOnAtColumn0AA0(void)
{
    StateOnAtColumn0AA0(cpu.x);
}

/*
 * @routine 0BED:66A StepField82Table0BED
 * @run 6B:866A
 * WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 07's
 * $8000 overlay).
 * HOW: INC, then a table read by the new step.
 * WAITS: no.
 * Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's flow
 * stores A).
 */
enum {
    StepField82Table0BEDBytes = 0x9CC4,   /* the byte for each step of zField82 */
};

LeafTableStep StepField82Table0BED(void)
{
    return step_field82(StepField82Table0BEDBytes);
}

void abi_StepField82Table0BED(void)
{
    table_step_shim(StepField82Table0BED());
}

/*
 * @routine 0BFB:006 ReturnCarrySet0BFB
 * @run 70:B006
 * WHAT IT DOES: Returns with the carry set (Stage 07's overlay).
 * HOW: SEC.
 * WAITS: no.
 * Entry: nothing. Exit: true (C set); A, X, Y and the other flags kept.
 */
bool ReturnCarrySet0BFB(void)
{
    return true;
}

void abi_ReturnCarrySet0BFB(void)
{
    abi_flag(P_C, ReturnCarrySet0BFB());
}

/*
 * @routine 0BFB:51F OpenWhenGuardsDown0BFB
 * @run 70:B51F
 * WHAT IT DOES: In states 4 and 5, once no object of kind $2D in slots $49 to $4B is in a state other than 2, takes
 * the hit box off, steps the next three slots' states on and goes to state 6, substate 0 (Stage 07's overlay).
 * HOW: Two compares of the state, a search loop, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void OpenWhenGuardsDown0BFB(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);
    uint8_t guard;

    if (state < 0x04 || state >= 0x06) {
        return;
    }
    for (guard = 0x49; guard < 0x4C; guard++) {
        if (RD8(OBJ->kind[guard]) == KIND_STAGE07_GUARD && RD8(OBJ->state[guard]) != 0x02) {
            return;
        }
    }
    WR8(OBJ->hitbox_on[slot], 0);
    INC8(OBJ->state[slot + 1]);
    INC8(OBJ->state[slot + 2]);
    INC8(OBJ->state[slot + 3]);
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_OpenWhenGuardsDown0BFB(void)
{
    OpenWhenGuardsDown0BFB(cpu.x);
}

/*
 * @routine 0BFB:555 State5WhenHitInState4_0BFB
 * @run 70:B555
 * WHAT IT DOES: An object hit twice or more while in state 4 goes to state 5, substate 0 (Stage 07's overlay).
 * HOW: Two compares, two stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void State5WhenHitInState4_0BFB(uint8_t slot)
{
    if (RD8(OBJ->hit_taken[slot]) >= 0x02 && RD8(OBJ->state[slot]) == 0x04) {
        WR8(OBJ->state[slot], 0x05);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_State5WhenHitInState4_0BFB(void)
{
    State5WhenHitInState4_0BFB(cpu.x);
}

/*
 * @routine 0BFB:570 RiseAtScreen3_0BFB
 * @run 70:B570
 * WHAT IT DOES: When the scroll reaches screen 3, holds the scroll's X limits at screen 3, starts the object rising
 * at -$60 a frame and steps its state on (Stage 07's overlay).
 * HOW: A compare of ScrollXHiScreen, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void RiseAtScreen3_0BFB(uint8_t slot)
{
    if (RD8(SCROLLE->x_hi_screen[0x00]) != 0x03) {
        return;
    }
    WR8(SCROLLLIM->x_min_hi, 0x03);
    WR8(SCROLLLIM->x_max.hi, 0x03);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0xA0);
    INC8(OBJ->state[slot]);
}

void abi_RiseAtScreen3_0BFB(void)
{
    RiseAtScreen3_0BFB(cpu.x);
}

/*
 * @routine 0BFB:732 CountThenFall0BFB
 * @run 70:B732
 * WHAT IT DOES: Counts OBJ_WORK_H down; when it runs out, starts the object falling at 1 pixel a frame and steps
 * the substate on (Stage 07's overlay).
 * HOW: DEC, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void CountThenFall0BFB(uint8_t slot)
{
    if (DEC8(OBJ->work_h[slot]) == 0) {
        WR8(OBJ->vy_hi[slot], 0x01);
        WR8(OBJ->vy_lo[slot], 0);
        INC8(OBJ->substate[slot]);
    }
}

void abi_CountThenFall0BFB(void)
{
    CountThenFall0BFB(cpu.x);
}

/*
 * @routine 0BFD:03B HitBoxXByFrame0BFD
 * @run 71:C03B
 * WHAT IT DOES: Turns the hit box on with an X offset by frame for frames up to $61; from $62 on, the box is off
 * (Stage 07's overlay).
 * HOW: A compare of the frame, a table read by the frame less $5C.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxXByFrame0BFDOffsets = 0xC059,   /* the hit box's X offset for frames $5C to $61 */
};

void HitBoxXByFrame0BFD(uint8_t slot)
{
    hit_box_x_by_frame(HitBoxXByFrame0BFDOffsets, 0x5C, 0x62, slot);
}

void abi_HitBoxXByFrame0BFD(void)
{
    HitBoxXByFrame0BFD(cpu.x);
}

/*
 * @routine 0BFD:2A5 RepeatOrStand0BFD
 * @run 71:C2A5
 * WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
 * at $C2B6, the stand that another routine jumps to as well (Stage 07's overlay).
 * HOW: DEC; at zero a tail into the routine at $C2B6, else three stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void RepeatOrStand0BFD(uint8_t slot)
{
    if (!repeat_again(slot)) {
        run_routine(0xC2B6);
    }
}

void abi_RepeatOrStand0BFD(void)
{
    RepeatOrStand0BFD(cpu.x);
}

/*
 * @routine 0BFD:4B7 HitBoxByFrame0BFD
 * @run 71:C4B7
 * WHAT IT DOES: Gives the object the hit box of its frame from $6E on (Stage 07's overlay).
 * HOW: Four times the frame less $6E indexes four-byte records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxByFrame0BFDBoxes = 0xC4D9,   /* X offset, Y offset, half width, half height per frame */
};

void HitBoxByFrame0BFD(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x6E) << 2);

    hit_box_from(HitBoxByFrame0BFDBoxes, index, slot);
}

void abi_HitBoxByFrame0BFD(void)
{
    HitBoxByFrame0BFD(cpu.x);
}

/*
 * @routine 0BFD:57D MarkPartsByBlink0BFD
 * @run 71:C57D
 * WHAT IT DOES: In state 1 writes 2 (while OBJ_INVULN_TIMER runs) or 0 into OBJ_WORK_J of the object's slot and the
 * nine after it, and halves OBJ_WORK_O once it has been hit 5 times or more (Stage 07's overlay).
 * HOW: A loop of ten stores from Y = X; a compare and LSR.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void MarkPartsByBlink0BFD(uint8_t slot)
{
    uint8_t part, mark;

    if (RD8(OBJ->state[slot]) != 0x01) {
        return;
    }
    WR8(ZP->temp00, 0);
    if (RD8(OBJ->invuln_timer[slot]) != 0) {
        WR8(ZP->temp00, 0x02);
    }
    part = slot;
    WR8(ZP->temp01, PIECES_AFTER + 1);
    do {
        mark = RD8(ZP->temp00);
        WR8(OBJ->work_j[part], mark);
        part++;
    } while (DEC8(ZP->temp01) != 0);
    if (RD8(OBJ->hit_taken[slot]) >= 0x05) {
        (void)LSR8(OBJ->work_o[slot]);
    }
}

void abi_MarkPartsByBlink0BFD(void)
{
    MarkPartsByBlink0BFD(cpu.x);
}

/*
 * @routine 0BFD:77B EaseWorkFToTarget0BFD
 * @run 71:C77B
 * WHAT IT DOES: Moves the 16-bit value OBJ_WORK_F:OBJ_WORK_G toward the target of its step (OBJ_WORK_J) by that
 * step's speed, up or down, and stops on the target (Stage 07's overlay).
 * HOW: Twice OBJ_WORK_J indexes the targets and the speeds; a compare picks the direction; 16-bit adds or
 * subtracts.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    EaseWorkFToTarget0BFDTargets = 0xC7CF,   /* the target high byte per step, two bytes apart */
    EaseWorkFToTarget0BFDSpeeds = 0xC7D4,   /* the speed per step, a word each */
};

void EaseWorkFToTarget0BFD(uint8_t slot)
{
    ease_toward(EaseWorkFToTarget0BFDTargets, EaseWorkFToTarget0BFDSpeeds, slot);
}

void abi_EaseWorkFToTarget0BFD(void)
{
    EaseWorkFToTarget0BFD(cpu.x);
}

/*
 * @routine 0BFE:02D SetNineAfterToState2_0BFE
 * @run 71:C82D
 * WHAT IT DOES: Puts the nine slots after the object's in state 2, substate 0 (Stage 07's overlay).
 * HOW: A loop from Y = X + 1.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void SetNineAfterToState2_0BFE(uint8_t slot)
{
    uint8_t part = (uint8_t)(slot + 1);

    WR8(ZP->temp01, PIECES_AFTER);
    do {
        WR8(OBJ->state[part], 0x02);
        WR8(OBJ->substate[part], 0);
        part++;
    } while (DEC8(ZP->temp01) != 0);
}

void abi_SetNineAfterToState2_0BFE(void)
{
    SetNineAfterToState2_0BFE(cpu.x);
}

/*
 * @routine 0BFE:096 ClampA50ToB0_0BFE
 * @run 71:C896
 * WHAT IT DOES: Clamps A to $50 to $B0 (Stage 07's overlay).
 * HOW: Two compares.
 * WAITS: no.
 * Entry: the value (A). Exit: the value clamped (A); N, Z and C from the last compare or load; X and Y kept.
 */
uint8_t ClampA50ToB0_0BFE(uint8_t value)
{
    if (value < 0x50) {
        return 0x50;
    }
    return value < 0xB0 ? value : 0xB0;
}

void abi_ClampA50ToB0_0BFE(void)
{
    uint8_t value = cpu.a;

    cpu.a = ClampA50ToB0_0BFE(value);
    if (value < 0x50) {
        abi_nz(0x50);
        abi_flag(P_C, false);
    } else if (value < 0xB0) {
        abi_nz((uint8_t)(value - 0xB0));
        abi_flag(P_C, false);
    } else {
        abi_nz(0xB0);
        abi_flag(P_C, true);
    }
}

/*
 * @routine 0BFE:124 SetNineAfterToState3_0BFE
 * @run 71:C924
 * WHAT IT DOES: Puts the nine slots after the object's in state 3 with the object's OBJ_START_ARG in their
 * OBJ_WORK_L (Stage 07's overlay).
 * HOW: Y = X + 1, then the loop that follows.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void SetNineAfterToState3_0BFE(uint8_t slot)
{
    /* falls into $C927 */
    SetNineFromYToState3_0BFE(slot, (uint8_t)(slot + 1));
}

void abi_SetNineAfterToState3_0BFE(void)
{
    SetNineAfterToState3_0BFE(cpu.x);
}

/*
 * @routine 0BFE:127 SetNineFromYToState3_0BFE
 * @run 71:C927
 * WHAT IT DOES: Puts nine slots from Y on in state 3, substate 0, with the object's OBJ_START_ARG in their
 * OBJ_WORK_L (Stage 07's overlay).
 * HOW: A loop of nine.
 * WAITS: no.
 * Entry: the object and the first slot (X and Y). Exit: X kept; no caller reads more.
 */
void SetNineFromYToState3_0BFE(uint8_t slot, uint8_t part)
{
    uint8_t arg;

    WR8(ZP->temp01, PIECES_AFTER);
    do {
        WR8(OBJ->state[part], 0x03);
        arg = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->work_l[part], arg);
        WR8(OBJ->substate[part], 0);
        part++;
    } while (DEC8(ZP->temp01) != 0);
}

void abi_SetNineFromYToState3_0BFE(void)
{
    SetNineFromYToState3_0BFE(cpu.x, cpu.y);
}

/*
 * @routine 0BFE:1E6 WorkIByStep0BFE
 * @run 71:C9E6
 * WHAT IT DOES: Sets OBJ_WORK_I from a table by OBJ_WORK_K and steps the substate on (Stage 07's overlay).
 * HOW: A table read.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    WorkIByStep0BFEValues = 0xC9F3,   /* OBJ_WORK_I for each value of OBJ_WORK_K */
};

void WorkIByStep0BFE(uint8_t slot)
{
    work_i_by_step(WorkIByStep0BFEValues, slot);
}

void abi_WorkIByStep0BFE(void)
{
    WorkIByStep0BFE(cpu.x);
}

/*
 * @routine 0BFE:229 CountThenRewind0BFE
 * @run 71:CA29
 * WHAT IT DOES: Counts OBJ_WORK_I down; when it runs out, reloads it with $30, sets OBJ_WORK_J and steps the
 * substate on (Stage 07's overlay).
 * HOW: DEC, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void CountThenRewind0BFE(uint8_t slot)
{
    if (DEC8(OBJ->work_i[slot]) == 0) {
        WR8(OBJ->work_i[slot], 0x30);
        WR8(OBJ->work_j[slot], 0x01);
        INC8(OBJ->substate[slot]);
    }
}

void abi_CountThenRewind0BFE(void)
{
    CountThenRewind0BFE(cpu.x);
}

/*
 * @routine 0BFE:27C LaunchByStep0BFE
 * @run 71:CA7C
 * WHAT IT DOES: Sets the object's X and Y speeds from a four-byte record by OBJ_WORK_K, takes its hit box off,
 * clears OBJ_PACE bits 3 to 6 and steps the substate on (Stage 07's overlay).
 * HOW: Four times OBJ_WORK_K indexes the records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    LaunchByStep0BFESpeeds = 0xCAA9,   /* X speed low, high, Y speed low, high per step */
};

void LaunchByStep0BFE(uint8_t slot)
{
    launch_by_step(LaunchByStep0BFESpeeds, slot);
}

void abi_LaunchByStep0BFE(void)
{
    LaunchByStep0BFE(cpu.x);
}

/*
 * @routine 0BFE:58A PickPhaseOfFour0BFE
 * @run 71:CD8A
 * WHAT IT DOES: Takes the substate and OBJ_WORK_H of the next of four phases by OBJ_WORK_F, and steps OBJ_WORK_F on
 * (Stage 07's overlay).
 * HOW: OBJ_WORK_F's low two bits index two tables.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    PickPhaseOfFour0BFESubstates = 0xCDA0,   /* the substate of each phase */
    PickPhaseOfFour0BFEWorkH = 0xCDA4,   /* OBJ_WORK_H of each phase */
};

void PickPhaseOfFour0BFE(uint8_t slot)
{
    uint8_t phase = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x03);
    uint8_t value = rd8((uint16_t)(PickPhaseOfFour0BFESubstates + phase));

    WR8(OBJ->substate[slot], value);
    value = rd8((uint16_t)(PickPhaseOfFour0BFEWorkH + phase));
    WR8(OBJ->work_h[slot], value);
    INC8(OBJ->work_f[slot]);
}

void abi_PickPhaseOfFour0BFE(void)
{
    PickPhaseOfFour0BFE(cpu.x);
}

/*
 * @routine 0BFE:5A8 SetFrame89Wait28_0BFE
 * @run 71:CDA8
 * WHAT IT DOES: Sets frame $89 and a wait of $28 in OBJ_WORK_D, and steps the substate on (Stage 07's overlay).
 * HOW: Stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void SetFrame89Wait28_0BFE(uint8_t slot)
{
    WR8(OBJ->work_d[slot], 0x28);
    WR8(OBJ->frame[slot], 0x89);
    INC8(OBJ->substate[slot]);
}

void abi_SetFrame89Wait28_0BFE(void)
{
    SetFrame89Wait28_0BFE(cpu.x);
}

/*
 * @routine 0BFE:785 HitBoxOffWait40_0BFE
 * @run 71:CF85
 * WHAT IT DOES: Takes the hit box off, sets OBJ_WORK_K to $40 and steps the substate on (Stage 07's overlay).
 * HOW: Stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void HitBoxOffWait40_0BFE(uint8_t slot)
{
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_k[slot], 0x40);
    INC8(OBJ->substate[slot]);
}

void abi_HitBoxOffWait40_0BFE(void)
{
    HitBoxOffWait40_0BFE(cpu.x);
}

/*
 * @routine 0BFF:4C1 StateOnAndMarkField8C0BFF
 * @run 71:D4C1
 * WHAT IT DOES: Steps the state on and sets bit 7 of zField8C, then returns through ReturnFromStep0BFF (Stage 07's
 * overlay).
 * HOW: INC, ORA; it runs into the RTS other steps jump to.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void StateOnAndMarkField8C0BFF(uint8_t slot)
{
    INC8(OBJ->state[slot]);
    WR8(ZP->field8c, (uint8_t)(RD8(ZP->field8c) | 0x80));
    /* falls into $D4CA */
    run_routine(0xD4CA);
}

void abi_StateOnAndMarkField8C0BFF(void)
{
    StateOnAndMarkField8C0BFF(cpu.x);
}

/*
 * @routine 0D2D:29C SetUpByStartArg0D2D
 * @run 81:C29C
 * WHAT IT DOES: Starts the object: sprite set 3, hit box on, health $80, state on; the record five on when
 * zCharacter is not 0, or when it is 0 and zField93's byte (by a table) is the record's key; then its hit box,
 * OBJ_WORK_D and OBJ_WORK_E from the record of OBJ_START_ARG (Stage 08's overlay).
 * HOW: The record index in OBJ_START_ARG; a compare through two tables; table reads by twice the index and by the
 * index.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    SetUpByStartArg0D2DWaits = 0xC1BC,   /* OBJ_WORK_D and OBJ_WORK_E per record */
    SetUpByStartArg0D2DKeys = 0xC1D0,   /* the byte each record is kept for */
    SetUpByStartArg0D2DSizes = 0xC1E4,   /* half width, half height per record */
    SetUpByStartArg0D2DOffsets = 0xC20C,   /* X offset, Y offset per record */
    SetUpByStartArg0D2DByField93 = 0xC374,   /* the byte compared for each value of zField93 */
};

void SetUpByStartArg0D2D(uint8_t slot)
{
    uint8_t record, key, index, value;
    bool plus_five = true;

    WR8(OBJ->sprite_set[slot], 0x03);
    WR8(OBJ->hitbox_on[slot], 0x01);
    WR8(OBJ->health[slot], 0x80);
    INC8(OBJ->state[slot]);
    if (RD8(ZP->character) == 0) {
        record = RD8(OBJ->start_arg[slot]);
        push8(slot);
        key = RD8(ZP->field93);
        key = rd8((uint16_t)(SetUpByStartArg0D2DByField93 + key));
        slot = pull8();
        plus_five = key == rd8((uint16_t)(SetUpByStartArg0D2DKeys + record));
    }
    if (plus_five) {
        WR8(OBJ->start_arg[slot], (uint8_t)(RD8(OBJ->start_arg[slot]) + 0x05));
    }
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = rd8((uint16_t)(SetUpByStartArg0D2DSizes + index));
    WR8(OBJ->hitbox_half_w[slot], value);
    value = rd8((uint16_t)(SetUpByStartArg0D2DSizes + 1 + index));
    WR8(OBJ->hitbox_half_h[slot], value);
    value = rd8((uint16_t)(SetUpByStartArg0D2DOffsets + index));
    WR8(OBJ->hitbox_dx[slot], value);
    value = rd8((uint16_t)(SetUpByStartArg0D2DOffsets + 1 + index));
    WR8(OBJ->hitbox_dy[slot], value);
    record = RD8(OBJ->start_arg[slot]);
    value = rd8((uint16_t)(SetUpByStartArg0D2DWaits + record));
    WR8(OBJ->work_d[slot], value);
    WR8(OBJ->work_e[slot], value);
}

void abi_SetUpByStartArg0D2D(void)
{
    SetUpByStartArg0D2D(cpu.x);
}

/*
 * @routine 0D4D:66A StepField82Table0D4D
 * @run 6B:866A
 * WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 08's
 * $8000 overlay).
 * HOW: INC, then a table read by the new step.
 * WAITS: no.
 * Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's flow
 * stores A).
 */
enum {
    StepField82Table0D4DBytes = 0x9CE7,   /* the byte for each step of zField82 */
};

LeafTableStep StepField82Table0D4D(void)
{
    return step_field82(StepField82Table0D4DBytes);
}

void abi_StepField82Table0D4D(void)
{
    table_step_shim(StepField82Table0D4D());
}

/*
 * @routine 0D5B:312 State4WhenHit0D5B
 * @run 70:B312
 * WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) in a state below 4, puts it in state 4, substate 0
 * (Stage 08's overlay).
 * HOW: Two tests, two stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void State4WhenHit0D5B(uint8_t slot)
{
    if ((RD8(OBJ->hit_status[slot]) & HIT_STATUS_HIT) != 0 && RD8(OBJ->state[slot]) < 0x04) {
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_State4WhenHit0D5B(void)
{
    State4WhenHit0D5B(cpu.x);
}

/*
 * @routine 0D5B:527 EaseWorkFToTarget0D5B
 * @run 70:B527
 * WHAT IT DOES: Moves the 16-bit value OBJ_WORK_F:OBJ_WORK_G toward the target of its step (OBJ_WORK_J) by that
 * step's speed, up or down, and stops on the target (Stage 08's overlay).
 * HOW: Twice OBJ_WORK_J indexes the targets and the speeds; a compare picks the direction; 16-bit adds or
 * subtracts.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    EaseWorkFToTarget0D5BTargets = 0xB57B,   /* the target high byte per step, two bytes apart */
    EaseWorkFToTarget0D5BSpeeds = 0xB580,   /* the speed per step, a word each */
};

void EaseWorkFToTarget0D5B(uint8_t slot)
{
    ease_toward(EaseWorkFToTarget0D5BTargets, EaseWorkFToTarget0D5BSpeeds, slot);
}

void abi_EaseWorkFToTarget0D5B(void)
{
    EaseWorkFToTarget0D5B(cpu.x);
}

/*
 * @routine 0D5B:79B WorkIByStep0D5B
 * @run 70:B79B
 * WHAT IT DOES: Sets OBJ_WORK_I from a table by OBJ_WORK_K and steps the substate on (Stage 08's overlay).
 * HOW: A table read.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    WorkIByStep0D5BValues = 0xB7A8,   /* OBJ_WORK_I for each value of OBJ_WORK_K */
};

void WorkIByStep0D5B(uint8_t slot)
{
    work_i_by_step(WorkIByStep0D5BValues, slot);
}

void abi_WorkIByStep0D5B(void)
{
    WorkIByStep0D5B(cpu.x);
}

/*
 * @routine 0D5C:031 LaunchByStep0D5C
 * @run 70:B831
 * WHAT IT DOES: Sets the object's X and Y speeds from a four-byte record by OBJ_WORK_K, takes its hit box off,
 * clears OBJ_PACE bits 3 to 6 and steps the substate on (Stage 08's overlay).
 * HOW: Four times OBJ_WORK_K indexes the records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    LaunchByStep0D5CSpeeds = 0xB85E,   /* X speed low, high, Y speed low, high per step */
};

void LaunchByStep0D5C(uint8_t slot)
{
    launch_by_step(LaunchByStep0D5CSpeeds, slot);
}

void abi_LaunchByStep0D5C(void)
{
    LaunchByStep0D5C(cpu.x);
}

/*
 * @routine 0D5C:0BC BecomeWorkLKind0D5C
 * @run 70:B8BC
 * WHAT IT DOES: Turns the object into the kind in its OBJ_WORK_L, state 0 (Stage 08's overlay).
 * HOW: Two stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void BecomeWorkLKind0D5C(uint8_t slot)
{
    uint8_t kind = RD8(OBJ->work_l[slot]);

    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], 0);
}

void abi_BecomeWorkLKind0D5C(void)
{
    BecomeWorkLKind0D5C(cpu.x);
}

/*
 * @routine 0D5C:0E8 BreakUnlessLeaderAlive0D5C
 * @run 70:B8E8
 * WHAT IT DOES: Unless the slot in OBJ_WORK_D holds a kind $22 in a state other than 4, turns the object into kind
 * $9C, state 0, and returns with C set; else with C clear (Stage 08's overlay).
 * HOW: Two compares, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: true (C set) when the object was turned; X kept; the caller reads C alone.
 */
bool BreakUnlessLeaderAlive0D5C(uint8_t slot)
{
    uint8_t leader = RD8(OBJ->work_d[slot]);

    if (RD8(OBJ->kind[leader]) == KIND_STAGE08_LEADER && RD8(OBJ->state[leader]) != 0x04) {
        return false;
    }
    WR8(OBJ->kind[slot], KIND_BROKEN);
    WR8(OBJ->state[slot], 0);
    return true;
}

void abi_BreakUnlessLeaderAlive0D5C(void)
{
    abi_flag(P_C, BreakUnlessLeaderAlive0D5C(cpu.x));
}

/*
 * @routine 0D5C:20E BreakUpWhenHit0D5C
 * @run 70:BA0E
 * WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) outside state 4: the next slot becomes kind $9C, the
 * six after it get OBJ_WORK_N from a table, their hit boxes off and OBJ_PACE bits 3 to 6 cleared; the object loses
 * its hit box and frame and goes to state 4 (Stage 08's overlay).
 * HOW: Two tests, then a loop of six over X with Y the table's index, X kept on the stack.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    BreakUpWhenHit0D5CWorkN = 0xBA4C,   /* OBJ_WORK_N for each of the six pieces */
};

void BreakUpWhenHit0D5C(uint8_t slot)
{
    uint8_t part, piece, value;

    if ((RD8(OBJ->hit_status[slot]) & HIT_STATUS_HIT) == 0 || RD8(OBJ->state[slot]) == 0x04) {
        return;
    }
    push8(slot);
    part = (uint8_t)(slot + 1);
    WR8(OBJ->kind[part], KIND_BROKEN);
    WR8(OBJ->state[part], 0);
    part++;
    for (piece = 0; piece < 0x06; piece++) {
        value = rd8((uint16_t)(BreakUpWhenHit0D5CWorkN + piece));
        WR8(OBJ->work_n[part], value);
        WR8(OBJ->hitbox_on[part], 0);
        WR8(OBJ->pace[part], (uint8_t)(RD8(OBJ->pace[part]) & PACE_KEEP));
        part++;
    }
    slot = pull8();
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->state[slot], 0x04);
}

void abi_BreakUpWhenHit0D5C(void)
{
    BreakUpWhenHit0D5C(cpu.x);
}

/*
 * @routine 0D5C:28B TurnBackPastColumn0D5C
 * @run 70:BA8B
 * WHAT IT DOES: On the first screen, once the object's X reaches the column of the record in slot Y's
 * OBJ_START_ARG, sets its X speed to -$20 and steps the substate on (Stage 08's overlay).
 * HOW: A table read by the record's low seven bits, a compare, stores.
 * WAITS: no.
 * Entry: the object and the slot whose record counts (X and Y). Exit: X kept; no caller reads more.
 */
enum {
    TurnBackPastColumn0D5CColumns = 0xBAAC,   /* the X where the object turns, by record */
};

void TurnBackPastColumn0D5C(uint8_t slot, uint8_t owner)
{
    uint8_t record, column;

    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    record = (uint8_t)(RD8(OBJ->start_arg[owner]) & RECORD_ARG_MASK);
    column = RD8(OBJ->x_lo[slot]);
    if (column >= rd8((uint16_t)(TurnBackPastColumn0D5CColumns + record))) {
        WR8(OBJ->vx_hi[slot], 0xFF);
        WR8(OBJ->vx_lo[slot], 0xE0);
        INC8(OBJ->substate[slot]);
    }
}

void abi_TurnBackPastColumn0D5C(void)
{
    TurnBackPastColumn0D5C(cpu.x, cpu.y);
}

/*
 * @routine 0D5C:577 SetFrame60_0D5C
 * @run 70:BD77
 * WHAT IT DOES: Sets frame $60 and clears OBJ_WORK_C (Stage 08's overlay).
 * HOW: Two stores, then the RTS at $BD7F, which other code branches to as well.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void SetFrame60_0D5C(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x60);
    WR8(OBJ->work_c[slot], 0);
    /* falls into $BD7F */
    run_routine(0xBD7F);
}

void abi_SetFrame60_0D5C(void)
{
    SetFrame60_0D5C(cpu.x);
}

/*
 * @routine 0D5D:145 WakeSlotInStartArg0D5D
 * @run 71:C145
 * WHAT IT DOES: Steps the slot named by OBJ_START_ARG's low seven bits from state 1 to state 2 (Stage 08's
 * overlay).
 * HOW: A test, a compare, INC A and a store.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void WakeSlotInStartArg0D5D(uint8_t slot)
{
    uint8_t other = (uint8_t)(RD8(OBJ->start_arg[slot]) & RECORD_ARG_MASK);

    if (other != 0 && RD8(OBJ->state[other]) == 0x01) {
        WR8(OBJ->state[other], 0x02);
    }
}

void abi_WakeSlotInStartArg0D5D(void)
{
    WakeSlotInStartArg0D5D(cpu.x);
}

/*
 * @routine 0D5D:27F OthersInState2_0D5D
 * @run 71:C27F
 * WHAT IT DOES: For an object in slot $33, $34 or $35, tests whether the other two of those slots are in state 2;
 * returns Z set when one is (Stage 08's overlay).
 * HOW: Two compares of X choose the slots; compares of their states.
 * WAITS: no.
 * Entry: the slot (X). Exit: the state last looked at, 2 when another of slots $33 to $35 is in it (A; Z and C from
 * its compare with 2); X and Y kept.
 */
uint8_t OthersInState2_0D5D(uint8_t slot)
{
    uint8_t state;

    if (slot == 0x34) {
        state = RD8(OBJ->state[0x33]);
        if (state != 0x02) {
            state = RD8(OBJ->state[0x35]);
        }
        return state;
    }
    state = slot == 0x33 ? RD8(OBJ->state[0x35]) : RD8(OBJ->state[0x33]);
    if (state != 0x02) {
        state = RD8(OBJ->state[0x34]);
    }
    return state;
}

void abi_OthersInState2_0D5D(void)
{
    uint8_t state = OthersInState2_0D5D(cpu.x);

    cpu.a = state;
    abi_nz((uint8_t)(state - 0x02));
    abi_flag(P_C, state >= 0x02);
}

/*
 * @routine 0D5D:2A6 PassRecordFromState2_0D5D
 * @run 71:C2A6
 * WHAT IT DOES: For slot $35 with OBJ_START_ARG set: finds the first of slots $33 to $35 in state 2 and gives its
 * OBJ_START_ARG to the occupied slots from $10 on, up to $1A (Stage 08's overlay).
 * HOW: Three compares, then a copy loop that stops at an empty slot.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void PassRecordFromState2_0D5D(uint8_t slot)
{
    uint8_t source, target, record;

    if (slot != 0x35 || RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    for (source = 0x33; RD8(OBJ->state[source]) != 0x02; source++) {
        if (source == 0x35) {
            return;
        }
    }
    record = RD8(OBJ->start_arg[source]);
    WR8(ZP->temp00, record);
    for (target = 0x10; target != 0x1B; target++) {
        if (RD8(OBJ->kind[target]) == 0) {
            return;
        }
        (void)RD8(OBJ->start_arg[slot]);       /* the assembly loads it, then zTemp00 over it */
        record = RD8(ZP->temp00);
        WR8(OBJ->start_arg[target], record);
    }
}

void abi_PassRecordFromState2_0D5D(void)
{
    PassRecordFromState2_0D5D(cpu.x);
}

/*
 * @routine 0D5D:44A HitBoxWidthByFrame0D5D
 * @run 71:C44A
 * WHAT IT DOES: Sets the hit box's half width to 8, or $13 for frame $2F (Stage 08's overlay).
 * HOW: A compare, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void HitBoxWidthByFrame0D5D(uint8_t slot)
{
    WR8(OBJ->hitbox_half_w[slot], 0x08);
    if (RD8(OBJ->frame[slot]) == 0x2F) {
        WR8(OBJ->hitbox_half_w[slot], 0x13);
    }
}

void abi_HitBoxWidthByFrame0D5D(void)
{
    HitBoxWidthByFrame0D5D(cpu.x);
}

/*
 * @routine 0D5D:4FD WaitThenStepPattern0D5D
 * @run 71:C4FD
 * WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is zero, takes the next wait from the table
 * by OBJ_START_ARG and OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 08's
 * overlay).
 * HOW: DEC, or eight times OBJ_START_ARG plus OBJ_WORK_I's low three bits indexing the waits.
 * WAITS: no.
 * Entry: the object (X). Exit: true (C set) when the pattern stepped, false while waiting; X kept; the callers read
 * C alone.
 */
enum {
    WaitThenStepPattern0D5DWaits = 0xC52E,   /* eight waits for each record */
};

bool WaitThenStepPattern0D5D(uint8_t slot)
{
    uint8_t row, index, wait;

    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return false;
    }
    row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 3);
    WR8(ZP->temp00, row);
    index = (uint8_t)(RD8(OBJ->work_i[slot]) & 0x07);
    index = (uint8_t)(index + RD8(ZP->temp00));
    wait = rd8((uint16_t)(WaitThenStepPattern0D5DWaits + index));
    WR8(OBJ->work_d[slot], wait);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
    return true;
}

void abi_WaitThenStepPattern0D5D(void)
{
    abi_flag(P_C, WaitThenStepPattern0D5D(cpu.x));
}

/*
 * @routine 0D5E:112 LeapByNextFacing0D5E
 * @run 71:C912
 * WHAT IT DOES: Starts the object upward at -2 with an X speed by the facing of the next slot, and steps the state
 * on (Stage 08's overlay).
 * HOW: A table read by the next slot's OBJ_FACING_LEFT.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    LeapByNextFacing0D5EXSpeeds = 0xC924,   /* the X speed high byte for each facing */
};

void LeapByNextFacing0D5E(uint8_t slot)
{
    uint8_t facing, speed;

    WR8(OBJ->vy_hi[slot], 0xFE);
    facing = RD8(OBJ->facing_left[slot + 1]);
    speed = rd8((uint16_t)(LeapByNextFacing0D5EXSpeeds + facing));
    WR8(OBJ->vx_hi[slot], speed);
    INC8(OBJ->state[slot]);
}

void abi_LeapByNextFacing0D5E(void)
{
    LeapByNextFacing0D5E(cpu.x);
}

/*
 * @routine 0D5F:255 HitBoxXByFrame0D5F
 * @run 71:D255
 * WHAT IT DOES: Turns the hit box on with an X offset by frame for frames up to $8F; from $90 on, the box is off
 * (Stage 08's overlay).
 * HOW: A compare of the frame, a table read by the frame less $8A.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxXByFrame0D5FOffsets = 0xD273,   /* the hit box's X offset for frames $8A to $8F */
};

void HitBoxXByFrame0D5F(uint8_t slot)
{
    hit_box_x_by_frame(HitBoxXByFrame0D5FOffsets, 0x8A, 0x90, slot);
}

void abi_HitBoxXByFrame0D5F(void)
{
    HitBoxXByFrame0D5F(cpu.x);
}

/*
 * @routine 0D5F:4BF RepeatOrStand0D5F
 * @run 71:D4BF
 * WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
 * at $D4D0, the stand that another routine jumps to as well (Stage 08's overlay).
 * HOW: DEC; at zero a tail into the routine at $D4D0, else three stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void RepeatOrStand0D5F(uint8_t slot)
{
    if (!repeat_again(slot)) {
        run_routine(0xD4D0);
    }
}

void abi_RepeatOrStand0D5F(void)
{
    RepeatOrStand0D5F(cpu.x);
}

/*
 * @routine 0D5F:6D1 HitBoxByFrame0D5F
 * @run 71:D6D1
 * WHAT IT DOES: Gives the object the hit box of its frame from $9C on (Stage 08's overlay).
 * HOW: Four times the frame less $9C indexes four-byte records.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
enum {
    HitBoxByFrame0D5FBoxes = 0xD6F3,   /* X offset, Y offset, half width, half height per frame */
};

void HitBoxByFrame0D5F(uint8_t slot)
{
    uint8_t index = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x9C) << 2);

    hit_box_from(HitBoxByFrame0D5FBoxes, index, slot);
}

void abi_HitBoxByFrame0D5F(void)
{
    HitBoxByFrame0D5F(cpu.x);
}

/*
 * @routine 0D60:27E FallFasterTo4_0D60
 * @run 71:DA7E
 * WHAT IT DOES: Adds $10 to the object's Y speed, up to 4 pixels a frame (Stage 08's overlay).
 * HOW: A 16-bit add and a clamp.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void FallFasterTo4_0D60(uint8_t slot)
{
    unsigned sum = (unsigned)RD8(OBJ->vy_lo[slot]) + 0x10;
    uint8_t high;

    WR8(OBJ->vy_lo[slot], (uint8_t)sum);
    high = (uint8_t)(RD8(OBJ->vy_hi[slot]) + (sum >> 8));
    WR8(OBJ->vy_hi[slot], high);
    if (high >= 0x04) {
        WR8(OBJ->vy_lo[slot], 0);
        WR8(OBJ->vy_hi[slot], 0x04);
    }
}

void abi_FallFasterTo4_0D60(void)
{
    FallFasterTo4_0D60(cpu.x);
}

/*
 * @routine 0D60:30E RiseByTemp02_0D60
 * @run 71:DB0E
 * WHAT IT DOES: Moves the object up by zTemp02 pixels and clears its Y fraction (Stage 08's overlay).
 * HOW: A 16-bit subtract.
 * WAITS: no.
 * Entry: the object (X); zTemp02 the pixels. Exit: X kept; no caller reads more.
 */
void RiseByTemp02_0D60(uint8_t slot)
{
    uint8_t position = RD8(OBJ->y_lo[slot]);
    unsigned difference = (unsigned)position - RD8(ZP->temp02);

    WR8(OBJ->y_lo[slot], (uint8_t)difference);
    position = RD8(OBJ->y_hi[slot]);
    WR8(OBJ->y_hi[slot], (uint8_t)(position - ((difference >> 8) & 1)));
    WR8(OBJ->y_frac[slot], 0);
}

void abi_RiseByTemp02_0D60(void)
{
    RiseByTemp02_0D60(cpu.x);
}

/*
 * @routine 0D6C:256 StartWhenWorkH0D6C
 * @run 74:DA56
 * WHAT IT DOES: Once OBJ_WORK_H is set, sets OBJ_WORK_F to $FF, OBJ_WORK_E to $0C and steps the state on (Stage
 * 08's overlay).
 * HOW: A test, stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void StartWhenWorkH0D6C(uint8_t slot)
{
    if (RD8(OBJ->work_h[slot]) != 0) {
        WR8(OBJ->work_f[slot], 0xFF);
        WR8(OBJ->work_e[slot], 0x0C);
        INC8(OBJ->state[slot]);
    }
}

void abi_StartWhenWorkH0D6C(void)
{
    StartWhenWorkH0D6C(cpu.x);
}

/*
 * @routine 0D6C:546 SetUpSmallPiece0D6C
 * @run 74:DD46
 * WHAT IT DOES: Sets sprite set 6, frame $62 and a 4 by 4 hit box offset by -$0C and 8 (Stage 08's overlay).
 * HOW: Stores.
 * WAITS: no.
 * Entry: the object (X). Exit: X kept; no caller reads more.
 */
void SetUpSmallPiece0D6C(uint8_t slot)
{
    WR8(OBJ->sprite_set[slot], 0x06);
    WR8(OBJ->frame[slot], 0x62);
    WR8(OBJ->hitbox_half_w[slot], 0x04);
    WR8(OBJ->hitbox_half_h[slot], 0x04);
    WR8(OBJ->hitbox_dx[slot], 0xF4);
    WR8(OBJ->hitbox_dy[slot], 0x08);
    INC8(OBJ->state[slot]);
}

void abi_SetUpSmallPiece0D6C(void)
{
    SetUpSmallPiece0D6C(cpu.x);
}
