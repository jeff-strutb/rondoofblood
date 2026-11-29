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
#include "calls_b49.h"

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

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocity(slot));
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
#include "ops6280.h"
#include "leaf_b3.h"
#include "calls_b45.h"
#include "calls_b48.h"
#include "leaf_b4.h"
#include "stage_enemies_l7.h"
#include "stage_flow_b.h"
#include "stage_map.h"
#include "common_objects.h"

/* Routines of the mapped overlays on the registers. */
void abi_LevelXBefore150_0EBE(void);
void abi_SpawnInFreeSlotEvery30(void);
void abi_StageSectionNext10BD(void);
void abi_StartStageListsR(void);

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

static void lsr_(void)
{
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
}

static void tay_(void)
{
    cpu.y = cpu.a;
}

static void mirror_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    negate_exit_shim(NegateVelocityX(slot));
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

/* SMB of a zero page bit, no flags. */
static void RMW8_set_(uint16_t at, uint8_t bits)
{
    uint8_t v = rd8(at);

    wr8(at, (uint8_t)(v | bits));
}

static void eor1_(uint16_t column, uint8_t slot)
{
    lda(RD8_IDX(column, slot));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8_IDX(column, slot, cpu.a);
}

void abi_AdpcmLoad(void);

static void void_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void move_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
}

static void find_other_(uint8_t (*to)(uint8_t *, bool *), uint16_t ret)
{
    uint8_t found_a, slot;
    bool found;

    jsr_push(ret);
    slot = to(&found_a, &found);
    find_slot_exit_shim(slot, found_a, found);
    jsr_pop();
}

static void word16_(uint8_t slot, uint16_t lo_col, uint16_t hi_col, uint8_t lo, uint8_t hi, bool carry)
{
    lda(RD8_IDX(lo_col, slot));
    add_a(lo, carry);
    WR8_IDX(lo_col, slot, cpu.a);
    lda(RD8_IDX(hi_col, slot));
    add_a(hi, (cpu.p & P_C) != 0);
    WR8_IDX(hi_col, slot, cpu.a);
}


/*
 * @routine 0EBD:66D LoadHanger0EBD
 * @run 71:C66D
 * @stop C69F
 * WHAT IT DOES: Loads, plays its list and hangs under the previous slot.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadHanger0EBD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        HangerLater0EBD(slot);
        return;
    }
    load_record(slot, 0xC678);
    put_(COL(OBJ->hitbox_dy), slot, 0x14);
    put_(COL(OBJ->sprite_set), slot, 0x06);
    lda(RD8(OBJ->loop_flags[slot]));
    lda((uint8_t)(cpu.a | 0x01));
    WR8(OBJ->loop_flags[slot], cpu.a);
    step_list(slot, 0xC767, true, 0xC695);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        put_(COL(OBJ->frame), slot, 0x15);
    }
    PlaceUnderPrevious0EBD(slot);
}

void abi_LoadHanger0EBD(void)
{
    LoadHanger0EBD(cpu.x);
}

/*
 * @routine 0EBD:69F PlaceUnderPrevious0EBD
 * @run 71:C69F
 * @stop C6C5
 * WHAT IT DOES: Placed 16 dots under the previous slot.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlaceUnderPrevious0EBD(uint8_t slot)
{
    lda(cpu.x);
    tay_();
    cpu.y = (uint8_t)(cpu.y - 1);
    abi_nz(cpu.y);
    lda(RD8(OBJ->x_lo[cpu.y]));
    abi_flag(P_C, false);
    add_a(0x00, false);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(RD8(OBJ->x_hi[cpu.y]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[slot], cpu.a);
    lda(RD8(OBJ->y_lo[cpu.y]));
    abi_flag(P_C, false);
    add_a(0x10, false);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(RD8(OBJ->y_hi[cpu.y]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->y_hi[slot], cpu.a);
}

void abi_PlaceUnderPrevious0EBD(void)
{
    PlaceUnderPrevious0EBD(cpu.x);
}

/*
 * @routine 0EBD:6C5 HangerLater0EBD
 * @run 71:C6C5
 * @stop C714
 * WHAT IT DOES: While the previous slot holds an object hangs under it, shedding pieces when struck; else HangerFalls0EBD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HangerLater0EBD(uint8_t slot)
{
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        lda(RD8(OBJ->kind[(uint8_t)(slot - 1)]));
        if (cpu.a == 0) {
            ClearObject(slot);
            return;
        }
        sub_(PlaceUnderPrevious0EBD, slot, 0xC6D2);
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a != 0) {
            return;
        }
        step_list(slot, 0xC767, true, 0xC6E3);
        lda(RD8(OBJ->hit_taken[slot]));
        if (cpu.a == 0) {
            return;
        }
        cmp(cpu.a, 0x05);
        if (cpu.a < 0x05) {
            return;
        }
        put_(COL(OBJ->invuln_timer), slot, 0x10);
        find_other_(FindFreeSlotFrom20, 0xC6F4);
        if ((cpu.p & P_C) == 0) {
            return;
        }
        wr8(zHitSlot, cpu.y);
        random_a(0xC6FB);
        lsr_();
        lsr_();
        lsr_();
        lsr_();
        tay_();
        lda(rd8((uint16_t)(0xC770 + cpu.y)));
        ldy(rd8(zHitSlot));
        jsr_push(0xC708);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        jsr_push(0xC70A);
        LowerSlotInY20_0EBD(cpu.y);
        jsr_pop();
        find_other_(FindFreeSlotFrom50, 0xC70D);
        if ((cpu.p & P_C) == 0) {
            return;
        }
        start_at_place(0x9B, 0xC714);
        LowerSlotInY20_0EBD(cpu.y);
        return;
    }
    HangerFalls0EBD(slot);
}

void abi_HangerLater0EBD(void)
{
    HangerLater0EBD(cpu.x);
}

/*
 * @routine 0EBD:71E HangerFalls0EBD
 * @run 71:C71E
 * @stop C767
 * WHAT IT DOES: Falls to the floor under it; there leaves a kind $C7 in slot $48 and rests; off the screen it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HangerFalls0EBD(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->y_lo[slot]));
    abi_flag(P_C, false);
    add_a(0x1C, false);
    WR8(ZP->temp02, cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    call_routine(0xC744, 0x8006);
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        jsr_push(0xC74B);
        gravity_exit_shim(ApplyGravity(slot));
        jsr_pop();
        axis_move_exit_shim(ApplyVelocityY(slot));
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    add_a((uint8_t)~RD8(ZP->temp02), true);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(RD8(OBJ->kind[0x48]));
    if (cpu.a != 0) {
        return;
    }
    ldy(0x48);
    clear_slot_in_y(0xC761);
    start_at_place(0xC7, 0xC766);
}

void abi_HangerFalls0EBD(void)
{
    HangerFalls0EBD(cpu.x);
}

/*
 * @routine 0EBE:226 PacingDiver0EBE
 * @run 71:CA26
 * @stop CB0A
 * WHAT IT DOES: Paces back and forth (hopping with argument 1); with argument 0 dives at a near player past the level's start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PacingDiver0EBE(uint8_t slot)
{
    lda(0x20);
    WR8(ZP->temp10, cpu.a);
    lda(0xCB);
    WR8(ZP->temp11, cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a == 0) {
        lda(0x29);
        WR8(ZP->temp10, cpu.a);
        lda(0xCB);
        WR8(ZP->temp11, cpu.a);
    }
    {
        uint8_t y = cpu.y;
        FrameStep step;

        jsr_push(0xCA3E);
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if ((cpu.p & P_C) != 0) {
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a != 0) {
            ldy(RD8(OBJ->work_h[slot]));
            lda(rd8((uint16_t)(0xCB36 + cpu.y)));
            WR8(OBJ->vy_hi[slot], cpu.a);
            jsr_push(0xCA51);
            axis_move_exit_shim(ApplyVelocityY(slot));
            jsr_pop();
            abi_nz(INC8(OBJ->work_h[slot]));
        }
    } else if ((cpu.p & P_Z) != 0) {
        put_(COL(OBJ->frame), slot, 0x41);
        ldy(RD8(OBJ->facing_left[slot]));
        from_(COL(OBJ->vx_hi), slot, 0xCB32);
        move_x_(slot, 0xCA69);
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a != 0) {
            abi_nz(INC8(OBJ->work_g[slot]));
            lda(RD8(OBJ->work_g[slot]));
            cmp(cpu.a, 0x05);
            if (cpu.a >= 0x05) {
                from_(COL(OBJ->vx_hi), slot, 0xCB34);
                move_x_(slot, 0xCA81);
                put_(COL(OBJ->y_lo), slot, 0x78);
                WR8(OBJ->work_g[slot], 0);
                WR8(OBJ->work_h[slot], 0);
                eor1_(COL(OBJ->facing_left), slot);
            }
        }
    }
    lda(RD8(OBJ->frame[slot]));
    add_a((uint8_t)~0x41, true);
    asl_();
    tay_();
    from_(COL(OBJ->hitbox_dx), slot, 0xCB0A);
    from_(COL(OBJ->hitbox_dy), slot, 0xCB0B);
    put_(COL(OBJ->hitbox_half_w), slot, 0x04);
    put_(COL(OBJ->hitbox_half_h), slot, 0x0F);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        return;
    }
    jsr_push(0xCABA);
    leaf_b3_carry_exit_shim(LevelXBefore150_0EBE(slot));
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        near_x(slot, 0xCABF);
        cmp(cpu.a, 0x30);
        if (cpu.a >= 0x30) {
            return;
        }
        random_a(0xCAC6);
        if ((cpu.p & P_C) != 0) {
            return;
        }
    }
    lda(RD8(OBJ->frame[slot]));
    add_a((uint8_t)~0x41, true);
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xCB53);
    put_(COL(OBJ->vy_hi), slot, 0x20);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xCAE2);
    }
    move(slot, 0xCAE5);
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    put_(COL(OBJ->hitbox_half_w), slot, 0x08);
    put_(COL(OBJ->hitbox_half_h), slot, 0x12);
    put_(COL(OBJ->frame), slot, 0x22);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_PacingDiver0EBE(void)
{
    PacingDiver0EBE(cpu.x);
}

/*
 * @routine 0EBF:7BE AppearThenWalk0EBF
 * @run 71:D7BE
 * @stop D81A
 * WHAT IT DOES: Stands (cleared when far off screen), then walks until OBJ_WORK_E and turns to the player with the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AppearThenWalk0EBF(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        stop_here_(slot);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        put_(COL(OBJ->work_e), slot, 0x20);
        abi_nz(INC8(OBJ->substate[slot]));
        lda(RD8(OBJ->x_hi[slot]));
        if (cpu.a == 0) {
            return;
        }
        if ((cpu.p & P_N) == 0) {
            lda(RD8(OBJ->x_lo[slot]));
            cmp(cpu.a, 0x40);
            if (cpu.a < 0x40) {
                return;
            }
        } else {
            lda(RD8(OBJ->x_lo[slot]));
            cmp(cpu.a, 0xC0);
            if (cpu.a >= 0xC0) {
                return;
            }
        }
        ClearObject(slot);
        return;
    }
    step_list(slot, 0xD81A, true, 0xD7FF);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        jsr_push(0xD807);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        WR8(OBJ->facing_left[slot], cpu.a);
        put_(COL(OBJ->work_e), slot, 0x40);
        abi_nz(INC8(OBJ->state[slot]));
        WR8(OBJ->substate[slot], 0);
    }
    StopAtWall0EC0(slot, cpu.y, (cpu.p & P_C) != 0);
}

void abi_AppearThenWalk0EBF(void)
{
    AppearThenWalk0EBF(cpu.x);
}

/*
 * @routine 0ECC:2C6 DrawGlyph0ECC
 * @run 74:DAC6
 * @stop DB53
 * WHAT IT DOES: Fetches the glyph whose code the pointer in zTemp00 holds from the system card and writes it to VRAM, thinned.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DrawGlyph0ECC(uint8_t slot)
{
    cpu.y = 0;
    lda(rd8((uint16_t)(RD16_LH2(ZP->temp00, ZP->temp01) + cpu.y)));
    WR8(ZP->bios_a.hi, cpu.a);
    cpu.y = (uint8_t)(cpu.y + 1);
    abi_nz(cpu.y);
    lda(rd8((uint16_t)(RD16_LH2(ZP->temp00, ZP->temp01) + cpu.y)));
    WR8(ZP->bios_a.lo, cpu.a);
    lda(0x42);
    WR8(ZP->bios_b.lo, cpu.a);
    lda(0x3B);
    WR8(ZP->bios_b.hi, cpu.a);
    lda(0x01);
    WR8(ZP->bios_d.hi, cpu.a);
    push8(cpu.x);
    call_routine(0xDAE0, 0xE060);
    pull_x();
    void_(abi_SelectVramWriteAddress, 0xDAE4);
    lda(RD8(OBJ->work_d[slot]));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xDB53 + cpu.y)));
    wr8(VDC_DATA_LO, cpu.a);
    lda(rd8((uint16_t)(0xDB54 + cpu.y)));
    wr8(VDC_DATA_HI, cpu.a);
    void_(abi_SelectVramData, 0xDAF8);
    wr8(0x3B40, 0);
    wr8(0x3B41, 0);
    push8(cpu.x);
    cpu.x = 0;
    do {
        uint8_t k;

        for (k = 0; k < 3; k++) {
            abi_flag(P_C, lsr_mem((uint16_t)(0x3B40 + cpu.x)));
            abi_flag(P_C, ror_mem((uint16_t)(0x3B41 + cpu.x), (cpu.p & P_C) != 0));
        }
        cpu.x = (uint8_t)(cpu.x + 2);
        cmp(cpu.x, 0x20);
    } while (cpu.x != 0x20);
    cpu.x = 0;
    do {
        lda(rd8((uint16_t)(0x3B41 + cpu.x)));
        wr8(VDC_DATA_LO, cpu.a);
        lda(rd8((uint16_t)(0x3B40 + cpu.x)));
        wr8(VDC_DATA_HI, cpu.a);
        cpu.x = (uint8_t)(cpu.x + 2);
        cmp(cpu.x, 0x20);
    } while (cpu.x != 0x20);
    st1(0x00);
    st2(0x00);
    cpu.x = (uint8_t)(cpu.x + 2);
    do {
        lda(rd8((uint16_t)(0x3B1E + cpu.x)));
        abi_flag(P_C, (cpu.a & 0x01) != 0);
        lda((uint8_t)(cpu.a >> 1));
        push8(cpu.a);
        lda(rd8((uint16_t)(0x3B1F + cpu.x)));
        {
            bool out = (cpu.a & 0x01) != 0;

            lda((uint8_t)((cpu.a >> 1) | ((cpu.p & P_C) != 0 ? 0x80 : 0)));
            abi_flag(P_C, out);
        }
        wr8(VDC_DATA_LO, cpu.a);
        cpu.a = pull8();
        abi_nz(cpu.a);
        wr8(VDC_DATA_HI, cpu.a);
        cpu.x = (uint8_t)(cpu.x + 2);
        cmp(cpu.x, 0x40);
    } while (cpu.x != 0x40);
    do {
        st1(0x00);
        st2(0x00);
        cpu.x = (uint8_t)(cpu.x + 2);
        cmp(cpu.x, 0x80);
    } while (cpu.x != 0x80);
    pull_x();
}

void abi_DrawGlyph0ECC(void)
{
    DrawGlyph0ECC(cpu.x);
}

/*
 * @routine 10BD:513 NextSectionByRoute10BD
 * @run 6B:8513
 * @stop 85DB
 * WHAT IT DOES: Moves to the next section or stage by the route in zField8C, with its sound or cry, and restarts the sub-mode.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void NextSectionByRoute10BD(void)
{
    lda(RD8(ZP->field8c));
    lda((uint8_t)(cpu.a - 1));
    lda((uint8_t)(cpu.a & 0x01));
    tay_();
    lda(rd8((uint16_t)(0x843C + cpu.y)));
    wr8(ScrollStepXHi, cpu.a);
    wr8(ScrollStepXLo, 0);
    lda(RD8(OBJ->x_lo[0]));
    abi_flag(P_C, false);
    add_a(rd8((uint16_t)(0x843E + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->x_lo[0], cpu.a);
    jsr_push(0x852F);
    MapThenFadeB10BD();
    jsr_pop();
    call_routine(0x8532, 0x8A4F);
    lda(rd8(ScrollXLo));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(ZP->field8c));
    cmp(cpu.a, 0x07);
    if (cpu.a < 0x07) {
        void_(abi_StageSectionNext10BD, 0x8541);
        WR8(ZP->field86, cpu.a);
    } else {
        abi_nz(INC8(ZP->field83));
        lda(RD8(ZP->stage));
        cmp(cpu.a, 0x83);
        if (cpu.a != 0x83) {
            cmp(cpu.a, 0x89);
            if (cpu.a != 0x89) {
                cmp(cpu.a, 0x0C);
                if (cpu.a == 0x0C) {
                    lda(RD8(ZP->field92));
                    cmp(cpu.a, 0x04);
                    if (cpu.a != 0x04) {
                        lda(0x1C);
                        abi_flag(P_C, false);
                        add_a(rd8(zCharacter), (cpu.p & P_C) != 0);
                        void_(abi_AdpcmLoad, 0x8574);
                    }
                    lda(0x5B);
                    wr8(zFadeSound, cpu.a);
                    sound(0x5B, 0x857B);
                } else {
                    cmp(cpu.a, 0x8C);
                    if (cpu.a == 0x8C) {
                        lda(0x5B);
                        wr8(zFadeSound, cpu.a);
                        sound(0x5B, 0x857B);
                    } else {
                        cmp(cpu.a, 0x8E);
                        if (cpu.a != 0x8E) {
                            RMW8_set_(0x208E, 0x10);
                            sound(0xFE, 0x8564);
                        }
                    }
                }
            }
        }
    }
    RMW8_set_(0x208E, 0x02);
    lda(RD8(ZP->field8c));
    cmp(cpu.a, 0x07);
    if (cpu.a < 0x07) {
        void_(abi_StartStageListsR, 0x8586);
    }
    call_routine(0x8589, 0x8882);
    op_tai(KernelZeros, 0x3E00, 0x0030);
    op_tai(KernelZeros, 0x3E66, 0x0088);
    lda(RD8(ZP->field8e));
    push8(cpu.a);
    call_routine(0x859D, 0x8952);
    cpu.a = pull8();
    abi_nz(cpu.a);
    WR8(ZP->field8e, cpu.a);
    lda(RD8(ZP->raster_effect));
    cmp(cpu.a, 0x0E);
    if (cpu.a != 0x0E) {
        cmp(cpu.a, 0x0F);
    }
    if (cpu.a == 0x0E || cpu.a == 0x0F) {
        call_routine(0x85AD, 0x88FB);
    } else {
        lda(rd8(CameraMode));
        cmp(cpu.a, 0x0D);
        if (cpu.a != 0x0D) {
            cmp(cpu.a, 0x11);
        }
        if (cpu.a == 0x0D || cpu.a == 0x11) {
            call_routine(0x85BD, 0x80B7);
            call_routine(0x85C0, 0xACDC);
            call_routine(0x85C3, 0x8952);
        }
    }
    RMW8(ZP->field8e, old, old & 0xFD);
    lda(RD8(ZP->field8c));
    cmp(cpu.a, 0x09);
    if (cpu.a >= 0x09 || cpu.a < 0x07) {
        call_routine(0x85D2, 0x8A5F);
    }
    WR8(ZP->field8c, 0);
    WR8(ZP->paused, 0);
    lda(0x01);
    WR8(ZP->game_sub_mode, cpu.a);
}

void abi_NextSectionByRoute10BD(void)
{
    NextSectionByRoute10BD();
}

/*
 * @routine 10CB:4B3 HomeOnPointSpawning10CB
 * @run 70:B4B3
 * @stop B580
 * WHAT IT DOES: Flies turning toward a point chosen at random now and then, spawning; a hit of 5 steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeOnPointSpawning10CB(uint8_t slot)
{
    step_list(slot, 0xB580, true, 0xB4BE);
    lda(RD8(OBJ->hit_taken[slot]));
    cmp(cpu.a, 0x05);
    if (cpu.a >= 0x05) {
        abi_nz(INC8(OBJ->state[slot]));
        WR8(OBJ->substate[slot], 0);
        return;
    }
    void_(abi_SpawnInFreeSlotEvery30, 0xB4CF);
    lda(RD8(OBJ->work_k[slot]));
    if (cpu.a == 0) {
        random_a(0xB4D7);
        lda((uint8_t)(cpu.a & 0x3F));
        abi_flag(P_C, false);
        add_a(0x30, false);
        WR8(OBJ->work_k[slot], cpu.a);
        random_a(0xB4E2);
        lda((uint8_t)(cpu.a & 0x07));
        WR8(OBJ->work_j[slot], cpu.a);
    }
    abi_nz(DEC8(OBJ->work_k[slot]));
    lda(RD8(OBJ->work_i[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    velocity_from_a(slot, 0xB4FA);
    move(slot, 0xB4FD);
    lda(RD8(OBJ->work_j[slot]));
    asl_();
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB58B + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    lda(rd8((uint16_t)(0xB58C + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    lda(rd8((uint16_t)(0xB58D + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    lda(rd8((uint16_t)(0xB58E + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPoint, slot, 0xB51A);
    WR8(ZP->temp02, cpu.a);
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xB528);
    lda((uint8_t)(cpu.a & 0xFC));
    WR8(OBJ->work_g[slot], cpu.a);
    add_a((uint8_t)~RD8(ZP->temp02), true);
    abi_flag(P_C, false);
    add_a(0x04, false);
    cmp(cpu.a, 0x08);
    if (cpu.a < 0x08) {
        lda(RD8(OBJ->work_h[slot]));
        cmp(cpu.a, 0x02);
        if (cpu.a >= 0x02) {
            lda(RD8(OBJ->work_i[slot]));
            cmp(cpu.a, 0x40);
            if (cpu.a >= 0x40) {
                put_(COL(OBJ->work_h), slot, 0x02);
                put_(COL(OBJ->work_i), slot, 0x40);
                return;
            }
        }
        word16_(slot, COL(OBJ->work_i), COL(OBJ->work_h), 0x10, 0x00, false);
        return;
    }
    lda(RD8(OBJ->work_h[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->work_i[slot]));
        cmp(cpu.a, 0xE0);
        if (cpu.a < 0xE0) {
            return;
        }
    }
    word16_(slot, COL(OBJ->work_i), COL(OBJ->work_h), (uint8_t)~0x10, (uint8_t)~0x00, true);
}

void abi_HomeOnPointSpawning10CB(void)
{
    HomeOnPointSpawning10CB(cpu.x);
}

/*
 * @routine 0EBC:7E5 ChainHop0EBC
 * @run 70:BFE5
 * @stop BFFF
 * WHAT IT DOES: State 2 hopping back to the left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChainHop0EBC(uint8_t slot)
{
    put_(COL(OBJ->state), slot, 0x02);
    put_(COL(OBJ->vy_lo), slot, 0x80);
    put_(COL(OBJ->vy_hi), slot, 0xFB);
    put_(COL(OBJ->vx_lo), slot, 0x80);
    put_(COL(OBJ->vx_hi), slot, 0xFF);
}

void abi_ChainHop0EBC(void)
{
    ChainHop0EBC(cpu.x);
}
