/*
 * Routines of Stage 0B's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "ops6280.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "stage0b_objects_c.h"

/*
 * @routine 116E:0FB SetUpStageScrollTwice116E
 * @run 6B:88FB
 * WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
 * column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
 * runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
 * StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryS (Stage 0B's
 * overlay).
 * HOW: TAI block clears from KernelZeros, LoadStageEntryS between a PHA and PLA of zField8E, MapOverlayBank7,
 * StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    SetUpStageScrollTwice116EEffects = 0x88CE,   /* 1 for each raster effect ($00 to $1D) that has the second set-up, else 0 */
};

void SetUpStageScrollTwice116E(void)
{
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    WR8(ZP->bios_a.lo, cpu.a);
    op_lda(RD8(SCROLL->x_lo[0x00]));
    WR8(ZP->bios_a.hi, cpu.a);
    op_tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0x00]), 0x0030);
    op_tai(KernelZeros, Scroll3E66, 0x0088);
    WR8(OBJ->sprite_flip[0x00], 0);
    op_lda(RD8(ZP->field8e));
    op_pha();
    call_routine(0x891B, 0x8952);
    op_pla();
    WR8(ZP->field8e, cpu.a);
    call_routine(0x8921, 0x80B7);
    call_routine(0x8924, 0xA94C);
    op_ldy(RD8(ZP->raster_effect));
    op_lda(rd8((uint16_t)(SetUpStageScrollTwice116EEffects + cpu.y)));
    if (!flag_z()) {
        op_tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0x00]), 0x0030);
        op_tai(KernelZeros, Scroll3E66, 0x0088);
        op_lda(RD8(ZP->field8e));
        op_pha();
        call_routine(0x893E, 0x8952);
        op_pla();
        WR8(ZP->field8e, cpu.a);
        call_routine(0x8944, 0xA9B1);
    }
    op_tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0x00]), 0x0030);
    op_tai(KernelZeros, Scroll3E66, 0x0088);
    /* falls into $8952 */
    run_routine(0x8952);
}

void abi_SetUpStageScrollTwice116E(void)
{
    SetUpStageScrollTwice116E();
}

/*
 * @routine 1173:110 RunThrowerByState1171
 * @run 6C:9110
 * WHAT IT DOES: In state 0 loads the object's record (LoadObjectRecordFromTable) and, for start argument 0, starts
 * two pieces (StartPieceInSlotsFrom28 for 0 and 1); otherwise runs WaitThenThrowByArg1171 (Stage 0B's bank-four
 * program).
 * HOW: A test of OBJ_STATE and a loop with Y kept on the stack.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void RunThrowerByState1171(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (!flag_z()) {
        WaitThenThrowByArg1171(cpu.x);
        return;
    }
    call_routine(0x911B, 0x912C);
    op_lda(RD8(OBJ->start_arg[cpu.x]));
    if (flag_z()) {
        op_cly();
        do {
            op_phy();
            call_routine(0x9125, 0x91D6);
            op_ply();
            op_iny();
            op_cpy(0x02);
        } while (!flag_c());
    }
}

void abi_RunThrowerByState1171(void)
{
    RunThrowerByState1171();
}

/*
 * @routine 1173:199 WaitThenThrowByArg1171
 * @run 6C:9199
 * WHAT IT DOES: Does nothing while slot $54 has frame 4. Counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down to 0; at 0
 * runs the routine the table gives for the start argument (Stage 0B's bank-four program).
 * HOW: A 16-bit SBC and a jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    WaitThenThrowByArg1171Jumps = 0x91CC,   /* the routine for each start argument 0 to 4 */
};

void WaitThenThrowByArg1171(uint8_t slot)
{
    op_lda(RD8(OBJ->frame[0x54]));
    op_cmp(0x04);
    if (!flag_z()) {
        op_lda(RD8(OBJ->work_d[slot]));
        op_ora(RD8(OBJ->work_e[slot]));
        if (flag_z()) {
            goto at_91BA;
        }
        op_lda(RD8(OBJ->work_e[slot]));
        op_sec();
        op_sbc(0x01);
        WR8(OBJ->work_e[slot], cpu.a);
        op_lda(RD8(OBJ->work_d[slot]));
        op_sbc(0x00);
        WR8(OBJ->work_d[slot], cpu.a);
    }
    return;
at_91BA:
    op_lda(RD8(OBJ->start_arg[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(WaitThenThrowByArg1171Jumps + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(WaitThenThrowByArg1171Jumps + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_WaitThenThrowByArg1171(void)
{
    WaitThenThrowByArg1171(cpu.x);
}

/*
 * @routine 1173:22A ThrowByArg1171
 * @run 6C:922A
 * WHAT IT DOES: With a slot from $30 free (FindFreeSlotFrom30), starts a kind $38 object in it at this place, gives
 * it the start argument less 2 and reloads OBJ_WORK_E with a random 0 to $7F plus the table's byte for that value
 * (Stage 0B's bank-four program).
 * HOW: StartObjectAtPlace, NextRandom and a table read.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
enum {
    ThrowByArg1171Waits = 0x924B,   /* the least wait for start argument 2 and 3: $48, $60 */
};

void ThrowByArg1171(uint8_t slot)
{
    {
        uint8_t a;
        bool found;
        uint8_t found_slot;

        jsr_push(0x922D);
        found_slot = FindFreeSlotFrom30(&a, &found);
        find_slot_exit_shim(found_slot, a, found);
        jsr_pop();
    }
    if (flag_c()) {
        op_lda(0x38);
        jsr_push(0x9234);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, slot, cpu.y));
        jsr_pop();
        op_lda(RD8(OBJ->start_arg[slot]));
        op_sec();
        op_sbc(0x02);
        WR8(OBJ->start_arg[cpu.y], cpu.a);
        op_tay();
        jsr_push(0x9241);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x7F);
        op_clc();
        op_adc(rd8((uint16_t)(ThrowByArg1171Waits + cpu.y)));
        WR8(OBJ->work_e[slot], cpu.a);
    }
}

void abi_ThrowByArg1171(void)
{
    ThrowByArg1171(cpu.x);
}

/*
 * @routine 1173:24D RunLeaperByState1171
 * @run 6C:924D
 * WHAT IT DOES: Checks the hit (KnockedUpWhenHitB) and runs the routine the table gives for the state (Stage 0B's
 * bank-four program).
 * HOW: A JSR and a jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    RunLeaperByState1171Jumps = 0x9262,   /* states 0 to 2: StartAtRandomSpeedAndHeight, SwingOnCosineThenLeapAtPlayer, FallAnimated1171 */
};

void RunLeaperByState1171(void)
{
    call_routine(0x9250, 0x926A);
    op_lda(RD8(OBJ->state[cpu.x]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(RunLeaperByState1171Jumps + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(RunLeaperByState1171Jumps + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_RunLeaperByState1171(void)
{
    RunLeaperByState1171();
}

/*
 * @routine 1173:36F FallAnimated1171
 * @run 6C:936F
 * WHAT IT DOES: Steps the frame list at $9346, lands or breaks (LandOnRowThenDebris117C), adds $20/256 to the Y
 * speed and moves (Stage 0B's bank-four program).
 * HOW: StepObjectFrames, a 16-bit add and ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void FallAnimated1171(void)
{
    op_lda(0x93);
    WR8(ZP->temp11, cpu.a);
    op_lda(0x46);
    WR8(ZP->temp10, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0x937A);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    call_routine(0x937D, 0xBBD8);
    op_lda(RD8(OBJ->vy_lo[cpu.x]));
    op_clc();
    op_adc(0x20);
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_hi[cpu.x]));
    op_adc(0x00);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_FallAnimated1171(void)
{
    FallAnimated1171();
}

/*
 * @routine 117A:3F8 RunLeaperInBank4_117A
 * @run 70:ABF8
 * WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs the stage's bank-four routine
 * RunLeaperByState1171, and maps bank three above zMmuBase back (Stage 0B's overlay).
 * HOW: TAM #$10 around a JSR.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void RunLeaperInBank4_117A(void)
{
    op_lda(0x04);
    op_clc();
    op_adc(RD8(ZP->ram_base_bank));
    op_tam(0x10);
    call_routine(0xAC02, 0x924D);
    /* falls into $AC02 */
    MapBankThreeBack117A();
}

void abi_RunLeaperInBank4_117A(void)
{
    RunLeaperInBank4_117A();
}

/*
 * @routine 117A:402 MapBankThreeBack117A
 * @run 70:AC02
 * WHAT IT DOES: Maps the bank three above zMmuBase back at $8000: the end of RunLeaperInBank4_117A and
 * RunThrowerInBank4_117A (Stage 0B's overlay).
 * HOW: LDA, ADC, TAM #$10.
 * WAITS: no.
 * Entry: D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void MapBankThreeBack117A(void)
{
    op_lda(0x03);
    op_clc();
    op_adc(RD8(ZP->ram_base_bank));
    op_tam(0x10);
}

void abi_MapBankThreeBack117A(void)
{
    MapBankThreeBack117A();
}

/*
 * @routine 117A:40A RunThrowerInBank4_117A
 * @run 70:AC0A
 * WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs RunThrowerByState1171 and goes on into
 * RunLeaperInBank4_117A's end, which maps bank three above zMmuBase back (Stage 0B's overlay).
 * HOW: TAM #$10, a JSR and a branch to $AC02.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void RunThrowerInBank4_117A(void)
{
    op_lda(0x04);
    op_clc();
    op_adc(RD8(ZP->ram_base_bank));
    op_tam(0x10);
    call_routine(0xAC14, 0x9110);
    MapBankThreeBack117A();
}

void abi_RunThrowerInBank4_117A(void)
{
    RunThrowerInBank4_117A();
}

/*
 * @routine 117B:722 HalveSpeeds117B
 * @run 70:B722
 * WHAT IT DOES: Halves the signed X and Y speeds (Stage 0B's overlay).
 * HOW: ASL of the high byte into C, then ROR of both bytes.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void HalveSpeeds117B(uint8_t slot)
{
    op_lda(RD8(OBJ->vx_hi[slot]));
    cpu.a = f_asl(cpu.a);
    RMW8(OBJ->vx_hi[slot], v, f_ror(v));
    RMW8(OBJ->vx_lo[slot], v, f_ror(v));
    op_lda(RD8(OBJ->vy_hi[slot]));
    cpu.a = f_asl(cpu.a);
    RMW8(OBJ->vy_hi[slot], v, f_ror(v));
    RMW8(OBJ->vy_lo[slot], v, f_ror(v));
}

void abi_HalveSpeeds117B(void)
{
    HalveSpeeds117B(cpu.x);
}

/*
 * @routine 117B:7CC ClampSpeedX117B
 * @run 70:B7CC
 * WHAT IT DOES: Keeps the X speed within -2 to 2 pixels: a high byte of 2 or more becomes 2, a negative one below
 * $FE becomes $FE, and then the low byte is cleared (Stage 0B's overlay).
 * HOW: Compares of OBJ_VX_HI by its sign.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ClampSpeedX117B(uint8_t slot)
{
    op_lda(RD8(OBJ->vx_hi[slot]));
    if (flag_n()) {
        goto at_B7E1;
    }
    op_lda(RD8(OBJ->vx_hi[slot]));
    op_cmp(0x02);
    if (flag_c()) {
        op_lda(0x02);
        WR8(OBJ->vx_hi[slot], cpu.a);
        WR8(OBJ->vx_lo[slot], 0);
    }
at_B7E0:
    return;
at_B7E1:
    op_lda(RD8(OBJ->vx_hi[slot]));
    op_cmp(0xFE);
    if (flag_c()) {
        goto at_B7E0;
    }
    op_lda(0xFE);
    WR8(OBJ->vx_hi[slot], cpu.a);
    WR8(OBJ->vx_lo[slot], 0);
}

void abi_ClampSpeedX117B(void)
{
    ClampSpeedX117B(cpu.x);
}

/*
 * @routine 117B:7F1 CapRiseSpeed117B
 * @run 70:B7F1
 * WHAT IT DOES: When OBJ_VY_HI is below $FE as an unsigned byte, sets the Y speed to $FD00 (Stage 0B's overlay).
 * HOW: A compare and two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CapRiseSpeed117B(uint8_t slot)
{
    op_lda(RD8(OBJ->vy_hi[slot]));
    op_cmp(0xFE);
    if (!flag_c()) {
        op_lda(0xFD);
        WR8(OBJ->vy_hi[slot], cpu.a);
        WR8(OBJ->vy_lo[slot], 0);
    }
}

void abi_CapRiseSpeed117B(void)
{
    CapRiseSpeed117B(cpu.x);
}

/*
 * @routine 117C:10A OrbitStepBack117C
 * @run 70:B90A
 * WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle back by 4; when it reaches $E0 it
 * starts again at $40 and the state steps on (Stage 0B's overlay).
 * HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, a subtract and a compare.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void OrbitStepBack117C(uint8_t slot)
{
    WR8(ZP->temp00, 0);
    op_lda(0x01);
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xB916);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xB919);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_f[slot]));
    op_sec();
    op_sbc(0x04);
    WR8(OBJ->work_f[slot], cpu.a);
    op_cmp(0xE0);
    if (flag_z()) {
        op_lda(0x40);
        WR8(OBJ->work_f[slot], cpu.a);
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_OrbitStepBack117C(void)
{
    OrbitStepBack117C(cpu.x);
}

/*
 * @routine 117C:12F OrbitStepForward117C
 * @run 70:B92F
 * WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle on by 4; when it reaches $A0 it
 * starts again at $40 and the state steps back (Stage 0B's overlay).
 * HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, an add and a compare.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void OrbitStepForward117C(uint8_t slot)
{
    WR8(ZP->temp00, 0);
    op_lda(0x01);
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xB93B);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xB93E);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_f[slot]));
    op_clc();
    op_adc(0x04);
    WR8(OBJ->work_f[slot], cpu.a);
    op_cmp(0xA0);
    if (flag_z()) {
        op_lda(0x40);
        WR8(OBJ->work_f[slot], cpu.a);
        RMW8(OBJ->state[slot], v, f_dec(v));
    }
}

void abi_OrbitStepForward117C(void)
{
    OrbitStepForward117C(cpu.x);
}

/*
 * @routine 117C:450 ToState3WhenOffFloor117C
 * @run 70:BC50
 * WHAT IT DOES: Probes the terrain with height 8 (floor and walls, lifted out and pushed out); with no floor under
 * it stops the object dead and puts it in state 3, then falls into NoOpStateA (Stage 0B's overlay).
 * HOW: ProbeTerrain with request $2B, a test of bit 0, four stores of 0 and a store.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void ToState3WhenOffFloor117C(uint8_t slot)
{
    op_lda(0x08);
    WR8(ZP->product.mid, cpu.a);
    op_lda(0x2B);
    jsr_push(0xBC59);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
    op_and(0x01);
    if (!flag_z()) {
        /* branches to the RTS at $BC6E */
        return;
    }
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    /* falls into $BC6E */
    run_routine(0xBC6E);
}

void abi_ToState3WhenOffFloor117C(void)
{
    ToState3WhenOffFloor117C(cpu.x);
}

/*
 * @routine 117C:46F StepAlongXUntilWorkE117C
 * @run 70:BC6F
 * @stop BC96
 * WHAT IT DOES: Plays the frame list at $BC47 and counts OBJ_WORK_E down; at 0 runs PickNextMoveByRandom117C;
 * otherwise moves along X by the speed its facing gives and checks the floor (ToState3WhenOffFloor117C) (Stage 0B's
 * overlay).
 * HOW: StepObjectFrames, DEC, a table read by twice OBJ_FACING_LEFT, ApplyVelocityX, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StepAlongXUntilWorkE117CSpeeds = 0xBC96,   /* the X speed for each facing, a word each: $FF40 facing right, $00C0 facing left */
};

void StepAlongXUntilWorkE117C(uint8_t slot)
{
    op_lda(0x47);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBC);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xBC7A);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    if (flag_z()) {
        PickNextMoveByRandom117C(slot);
        return;
    }
    op_lda(RD8(OBJ->facing_left[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StepAlongXUntilWorkE117CSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(StepAlongXUntilWorkE117CSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    jsr_push(0xBC93);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    ToState3WhenOffFloor117C(slot);
}

void abi_StepAlongXUntilWorkE117C(void)
{
    StepAlongXUntilWorkE117C(cpu.x);
}

/*
 * @routine 117C:49A PickNextMoveByRandom117C
 * @run 70:BC9A
 * WHAT IT DOES: Sets OBJ_FACING_LEFT from SideOfPlayer's bit 0, stops along X and picks by a random number: state
 * 6; state 4, substate 0; or a Y speed of -2, hit box half sizes $16 by 8, frame $16, OBJ_WORK_K 0 and state 7,
 * substate 0, falling into SetXSpeedFromFacing (Stage 0B's overlay).
 * HOW: SideOfPlayer, NextRandom shifted right four times indexing the table, a DEC to tell 1 from 2, stores.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    PickNextMoveByRandom117CChoices = 0xBCFF,   /* the choice for each of 16 random values: 0 state 6 (nine of them), 1 state 4 (three), 2 the rise into state 7 (four) */
};

void PickNextMoveByRandom117C(uint8_t slot)
{
    jsr_push(0xBC9D);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    jsr_push(0xBCAB);
    random_exit_shim(NextRandom());
    jsr_pop();
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(PickNextMoveByRandom117CChoices + cpu.y)));
    if (!flag_z()) {
        cpu.a = f_dec(cpu.a);
        if (flag_z()) {
            goto at_BCC0;
        }
        goto at_BCC9;
    }
    op_lda(0x06);
    WR8(OBJ->state[slot], cpu.a);
    return;
at_BCC0:
    op_lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    return;
at_BCC9:
    op_lda(0xFE);
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(0x00);
    WR8(OBJ->vy_lo[slot], cpu.a);
    op_lda(0x16);
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    op_lda(0x08);
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    op_lda(0x16);
    WR8(OBJ->frame[slot], cpu.a);
    WR8(OBJ->work_k[slot], 0);
    op_lda(0x07);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    /* falls into $BCED */
    run_routine(0xBCED);
}

void abi_PickNextMoveByRandom117C(void)
{
    PickNextMoveByRandom117C(cpu.x);
}

/*
 * @routine 117C:548 BounceTwiceOnLanding117C
 * @run 70:BD48
 * @stop BD77
 * WHAT IT DOES: In substate 0 falls and stops dead on landing with probe height $0A; on landing sets the X speed by
 * its facing (SetXSpeedFromFacing) and, for its first two landings, gives it the Y speed the table gives by
 * OBJ_WORK_K; after that steps the substate on. In any other substate runs SlowSlideThenState3_117C (Stage 0B's
 * overlay).
 * HOW: StopOnLanding's carry, a call, a compare of OBJ_WORK_K and a table read by twice it, INC.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
enum {
    BounceTwiceOnLanding117CSpeeds = 0xBD77,   /* the Y speed for each bounce, a word each: $FF00, then $FF80 */
};

void BounceTwiceOnLanding117C(void)
{
    op_lda(RD8(OBJ->substate[cpu.x]));
    if (!flag_z()) {
        SlowSlideThenState3_117C(cpu.x);
        return;
    }
    op_lda(0x0A);
    jsr_push(0xBD52);
    mover_exit_shim(StopOnLanding(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_FLOOR);
    jsr_pop();
    if (flag_c()) {
        call_routine(0xBD57, 0xBCED);
        op_lda(RD8(OBJ->work_k[cpu.x]));
        op_cmp(0x02);
        if (flag_c()) {
            goto at_BD73;
        }
        op_lda(RD8(OBJ->work_k[cpu.x]));
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(rd8((uint16_t)(BounceTwiceOnLanding117CSpeeds + 1 + cpu.y)));
        WR8(OBJ->vy_hi[cpu.x], cpu.a);
        op_lda(rd8((uint16_t)(BounceTwiceOnLanding117CSpeeds + cpu.y)));
        WR8(OBJ->vy_lo[cpu.x], cpu.a);
        RMW8(OBJ->work_k[cpu.x], v, f_inc(v));
    }
    return;
at_BD73:
    RMW8(OBJ->substate[cpu.x], v, f_inc(v));
}

void abi_BounceTwiceOnLanding117C(void)
{
    BounceTwiceOnLanding117C();
}

/*
 * @routine 117C:57B SlowSlideThenState3_117C
 * @run 70:BD7B
 * WHAT IT DOES: Adds the step its facing gives to the X speed; while the speed is not 0 moves and lands with probe
 * height $0A, and once off the floor stops dead in state 3, substate 0. When the speed reaches 0 or it meets a
 * wall, restarts its animation, stops along X, gets Y speed -3, hit box half sizes $0C by $10 and state 3 (Stage
 * 0B's overlay).
 * HOW: A 16-bit add from the table by twice OBJ_FACING_LEFT, MoveAndLand's carry and bit 0, stores.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    SlowSlideThenState3_117CSteps = 0xBDDD,   /* the X speed's step for each facing, a word each: $0004 facing right, $FFFC facing left */
};

void SlowSlideThenState3_117C(uint8_t slot)
{
    op_lda(RD8(OBJ->facing_left[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(RD8(OBJ->vx_lo[slot]));
    op_clc();
    op_adc(rd8((uint16_t)(SlowSlideThenState3_117CSteps + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(RD8(OBJ->vx_hi[slot]));
    op_adc(rd8((uint16_t)(SlowSlideThenState3_117CSteps + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_ora(RD8(OBJ->vx_lo[slot]));
    if (!flag_z()) {
        op_lda(0x0A);
        jsr_push(0xBD9D);
        mover_exit_shim(MoveAndLand(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_WALL);
        jsr_pop();
        if (!flag_c()) {
            op_and(0x01);
            if (flag_z()) {
                goto at_BDC8;
            }
            return;
        }
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    op_lda(0xFD);
    WR8(OBJ->vy_hi[slot], cpu.a);
    WR8(OBJ->vy_lo[slot], 0);
    op_lda(0x0C);
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    op_lda(0x10);
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    return;
at_BDC8:
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_SlowSlideThenState3_117C(void)
{
    SlowSlideThenState3_117C(cpu.x);
}

/*
 * @routine 117C:721 WalkForwardUntilNear117C
 * @run 70:BF21
 * WHAT IT DOES: Walks with the lists at offset 0 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing, goes to
 * state 3 once the player is less than $4C away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage 0B's
 * overlay).
 * HOW: CLY and a call, a store, DistanceXToPlayer and a compare, a jump.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkForwardUntilNear117C(void)
{
    op_cly();
    call_routine(0xBF25, 0xBF3A);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xBF2E);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x4C);
    if (!flag_c()) {
        op_lda(0x03);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    StopAtEdgeOrWall117C(cpu.x);
}

void abi_WalkForwardUntilNear117C(void)
{
    WalkForwardUntilNear117C();
}

/*
 * @routine 117C:775 StopAtEdgeOrWall117C
 * @run 70:BF75
 * WHAT IT DOES: Probes the floor with height $0C: unless all three columns under it are floor, and then the walls
 * with height $0C: if the side OBJ_WORK_E picks has a wall bit, restarts its animation in state 4, substate 0.
 * Otherwise counts OBJ_WORK_D down and at 0 restarts its animation in state 5, substate 0, falling into NoOpStateB
 * (Stage 0B's overlay).
 * HOW: ProbeTerrain with request 9 and an AND of TileHit's first three bytes, ProbeTerrain with request $22 and an
 * ORA of two TileHit bytes by twice OBJ_WORK_E, DEC.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void StopAtEdgeOrWall117C(uint8_t slot)
{
    op_lda(0x0C);
    WR8(ZP->product.mid, cpu.a);
    op_lda(0x09);
    jsr_push(0xBF7E);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
    op_lda(RD8(LEVEL->tile_hit[0]));
    op_and(RD8(LEVEL->tile_hit[1]));
    op_and(RD8(LEVEL->tile_hit[2]));
    op_and(0x01);
    if (!flag_z()) {
        op_lda(0x0C);
        WR8(ZP->product.mid, cpu.a);
        op_lda(0x22);
        jsr_push(0xBF94);
        probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
        jsr_pop();
        op_lda(RD8(OBJ->work_e[slot]));
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(RD8(LEVEL->tile_hit[cpu.y]));
        op_ora(RD8(LEVEL->tile_hit[cpu.y + 1]));
        op_and(0x02);
        if (flag_z()) {
            goto at_BFB2;
        }
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    return;
at_BFB2:
    RMW8(OBJ->work_d[slot], v, f_dec(v));
    if (!flag_z()) {
        /* branches to the RTS at $BFC5 */
        return;
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(0x05);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    /* falls into $BFC5 */
    run_routine(0xBFC5);
}

void abi_StopAtEdgeOrWall117C(void)
{
    StopAtEdgeOrWall117C(cpu.x);
}

/*
 * @routine 117C:7C6 WalkBackUntilFar117C
 * @run 70:BFC6
 * WHAT IT DOES: Walks with the lists at offset 2 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing flipped,
 * goes to state 2 once the player is $6C or more away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage
 * 0B's overlay).
 * HOW: LDY #2 and a call, an EOR and a store, DistanceXToPlayer and a compare, a jump.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkBackUntilFar117C(void)
{
    op_ldy(0x02);
    call_routine(0xBFCB, 0xBF3A);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    op_eor(0x01);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xBFD6);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x6C);
    if (flag_c()) {
        op_lda(0x02);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    StopAtEdgeOrWall117C(cpu.x);
}

void abi_WalkBackUntilFar117C(void)
{
    WalkBackUntilFar117C();
}

/*
 * @routine 117D:33E FrameByWorkDThenFall117D
 * @run 71:C33E
 * @stop C35A
 * WHAT IT DOES: In state 0 starts the object from its record with the frame the table gives by OBJ_WORK_D, its X
 * speed turned round when it is left of the player; in any other state runs FallThenBecomeKind9B117D (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord, a table read, SideOfPlayer, NegateVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    FrameByWorkDThenFall117DFrames = 0xC35A,   /* the frame for OBJ_WORK_D 0 to 4: $3C to $40 */
};

void FrameByWorkDThenFall117D(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        FallThenBecomeKind9B117D();
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xC346);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_ldy(RD8(OBJ->work_d[slot]));
    op_lda(rd8((uint16_t)(FrameByWorkDThenFall117DFrames + cpu.y)));
    WR8(OBJ->frame[slot], cpu.a);
    jsr_push(0xC352);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    if (!flag_z()) {
        jsr_push(0xC359);
        negate_exit_shim(NegateVelocityX(slot));
        jsr_pop();
    }
}

void abi_FrameByWorkDThenFall117D(void)
{
    FrameByWorkDThenFall117D(cpu.x);
}

/*
 * @routine 117D:35F FallThenBecomeKind9B117D
 * @run 71:C35F
 * WHAT IT DOES: Counts OBJ_WORK_E down; at 0 turns the object into kind $9B in state 0; otherwise runs
 * LandOnRowThenDebris117C and falls under gravity (Stage 0B's overlay).
 * HOW: DEC, stores, a call, ApplyGravity and ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FallThenBecomeKind9B117D(void)
{
    RMW8(OBJ->work_e[cpu.x], v, f_dec(v));
    if (flag_z()) {
        op_lda(0x9B);
        WR8(OBJ->kind[cpu.x], cpu.a);
        WR8(OBJ->state[cpu.x], 0);
        return;
    }
    call_routine(0xC370, 0xBBD8);
    jsr_push(0xC373);
    gravity_exit_shim(ApplyGravity(cpu.x));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_FallThenBecomeKind9B117D(void)
{
    FallThenBecomeKind9B117D();
}

/*
 * @routine 117D:376 BlinkWorkDFrameThenClear117D
 * @run 71:C376
 * WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_E $10; after that counts OBJ_WORK_E down
 * and clears the object at 0, otherwise shows frame 0, or frame OBJ_WORK_D on every fourth count (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord, DEC, ClearObject, an AND of the count.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void BlinkWorkDFrameThenClear117D(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xC37E);
            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_lda(0x10);
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    if (flag_z()) {
        ClearObject(slot);
        return;
    }
    WR8(OBJ->frame[slot], 0);
    op_lda(RD8(OBJ->work_e[slot]));
    op_and(0x03);
    if (flag_z()) {
        op_lda(RD8(OBJ->work_d[slot]));
        WR8(OBJ->frame[slot], cpu.a);
    }
}

void abi_BlinkWorkDFrameThenClear117D(void)
{
    BlinkWorkDFrameThenClear117D(cpu.x);
}

/*
 * @routine 117D:444 ActByStateHoldingKind33_117D
 * @run 71:C444
 * WHAT IT DOES: Counts OBJ_WORK_G up, faces the player in some states (FacePlayerInStates117D_496), handles a hit
 * (KnockedLoose117D), sets its hit box width (HitBoxWidthByFrame117D) and runs its state's routine
 * (JumpByStateTable117D4F7); then, while the slot before it holds kind $33 in state 0 or 1, puts that slot at its
 * place with its facing and moves it once by the X and Y speed high bytes the table gives by its frame less $42, X
 * turned round when facing left (Stage 0B's overlay).
 * HOW: INC, four calls, compares of the slot before, CopyObjectPlace, a table read by twice the frame less $42, an
 * 8-bit negate, ApplyVelocity with X and Y swapped.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    ActByStateHoldingKind33_117DOffsets = 0xC95B,   /* the X then Y speed high byte for each frame from $42, two bytes each, e.g. $F6 0 for $42, $F6 8 for $4B, $14 4 for $53 */
};

void ActByStateHoldingKind33_117D(void)
{
    RMW8(OBJ->work_g[cpu.x], v, f_inc(v));
    call_routine(0xC44A, 0xC496);
    call_routine(0xC44D, 0xC4AD);
    jsr_push(0xC450);
    HitBoxWidthByFrame117D(cpu.x);
    jsr_pop();
    call_routine(0xC453, 0xC4F7);
    op_lda(rd8((uint16_t)(COL(OBJ->kind) - 1 + cpu.x)));
    op_cmp(0x33);
    if (flag_z()) {
        op_lda(rd8((uint16_t)(COL(OBJ->state) - 1 + cpu.x)));
        op_cmp(0x02);
        if (!flag_c()) {
            op_txa();
            op_tay();
            op_dey();
            jsr_push(0xC467);
            copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
            jsr_pop();
            WR8(ZP->richter_object, cpu.x);
            op_lda(RD8(OBJ->frame[cpu.x]));
            op_sec();
            op_sbc(0x42);
            cpu.a = f_asl(cpu.a);
            op_tax();
            op_lda(rd8((uint16_t)(ActByStateHoldingKind33_117DOffsets + cpu.x)));
            WR8(OBJ->vx_hi[cpu.y], cpu.a);
            op_lda(rd8((uint16_t)(ActByStateHoldingKind33_117DOffsets + 1 + cpu.x)));
            WR8(OBJ->vy_hi[cpu.y], cpu.a);
            op_ldx(RD8(ZP->richter_object));
            op_lda(RD8(OBJ->facing_left[cpu.x]));
            wr8((uint16_t)(COL(OBJ->facing_left) - 1 + cpu.x), cpu.a);
            if (!flag_z()) {
                op_lda(RD8(OBJ->vx_hi[cpu.y]));
                op_eor(0xFF);
                cpu.a = f_inc(cpu.a);
                WR8(OBJ->vx_hi[cpu.y], cpu.a);
            }
            op_sxy();
            jsr_push(0xC494);
            axis_move_exit_shim(ApplyVelocity(cpu.x));
            jsr_pop();
            op_sxy();
        }
    }
}

void abi_ActByStateHoldingKind33_117D(void)
{
    ActByStateHoldingKind33_117D();
}

/*
 * @routine 117D:4E5 HitBoxWidthByFrame117D
 * @run 71:C4E5
 * WHAT IT DOES: Sets the object's hit box half width to 8, or to $13 at frame $53 (Stage 0B's overlay).
 * HOW: Stores and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void HitBoxWidthByFrame117D(uint8_t slot)
{
    op_lda(0x08);
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    op_lda(RD8(OBJ->frame[slot]));
    op_cmp(0x53);
    if (flag_z()) {
        op_lda(0x13);
        WR8(OBJ->hitbox_half_w[slot], cpu.a);
    }
}

void abi_HitBoxWidthByFrame117D(void)
{
    HitBoxWidthByFrame117D(cpu.x);
}

/*
 * @routine 117D:53D LandThenStateOn117D
 * @run 71:C53D
 * WHAT IT DOES: Falls and stops dead on landing with probe height 6; on landing steps the state on (Stage 0B's
 * overlay).
 * HOW: StopOnLanding and INC.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void LandThenStateOn117D(uint8_t slot)
{
    op_lda(0x06);
    jsr_push(0xC542);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_FLOOR);
    jsr_pop();
    if (flag_c()) {
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_LandThenStateOn117D(void)
{
    LandThenStateOn117D(cpu.x);
}

/*
 * @routine 117D:548 WalkForwardUntilNear117D
 * @run 71:C548
 * WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing for
 * the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 3 once the player
 * is less than $4E away along X (Stage 0B's overlay).
 * HOW: A call, a store, a call, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkForwardUntilNear117D(void)
{
    call_routine(0xC54B, 0xC563);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    WR8(OBJ->work_f[cpu.x], cpu.a);
    jsr_push(0xC554);
    WaitThenStepPattern117D(cpu.x);
    jsr_pop();
    if (!flag_c()) {
        jsr_push(0xC559);
        distance_exit_shim(DistanceXToPlayer(cpu.x));
        jsr_pop();
        op_cmp(0x4E);
        if (!flag_c()) {
            op_lda(0x03);
            WR8(OBJ->state[cpu.x], cpu.a);
        }
    }
}

void abi_WalkForwardUntilNear117D(void)
{
    WalkForwardUntilNear117D();
}

/*
 * @routine 117D:598 WaitThenStepPattern117D
 * @run 71:C598
 * WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is 0, takes the next wait from the table by
 * OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 0B's overlay).
 * HOW: DEC, or OBJ_WORK_I's low three bits indexing the waits.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the pattern stepped (A 4, Y the wait's index); C clear while waiting (A
 * OBJ_WORK_D before the count, N and Z from the DEC); X kept.
 */
enum {
    WaitThenStepPattern117DWaits = 0xC5BE,   /* eight waits for OBJ_WORK_D: $40, $28, $30, $20, $30, $28, $40, $30 */
};

void WaitThenStepPattern117D(uint8_t slot)
{
    op_lda(RD8(OBJ->work_d[slot]));
    if (!flag_z()) {
        RMW8(OBJ->work_d[slot], v, f_dec(v));
        op_clc();
        return;
    }
    op_lda(RD8(OBJ->work_i[slot]));
    op_and(0x07);
    op_tay();
    op_lda(rd8((uint16_t)(WaitThenStepPattern117DWaits + cpu.y)));
    WR8(OBJ->work_d[slot], cpu.a);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    op_sec();
}

void abi_WaitThenStepPattern117D(void)
{
    WaitThenStepPattern117D(cpu.x);
}

/*
 * @routine 117D:5C6 WalkBackUntilFar117D
 * @run 71:C5C6
 * WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing
 * flipped for the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 2 once
 * the player is $60 or more away along X (Stage 0B's overlay).
 * HOW: A call, an EOR and a store, a call, DistanceXToPlayer and a compare.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkBackUntilFar117D(void)
{
    call_routine(0xC5C9, 0xC563);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    op_eor(0x01);
    WR8(OBJ->work_f[cpu.x], cpu.a);
    jsr_push(0xC5D4);
    WaitThenStepPattern117D(cpu.x);
    jsr_pop();
    if (!flag_c()) {
        jsr_push(0xC5D9);
        distance_exit_shim(DistanceXToPlayer(cpu.x));
        jsr_pop();
        op_cmp(0x60);
        if (flag_c()) {
            op_lda(0x02);
            WR8(OBJ->state[cpu.x], cpu.a);
        }
    }
}

void abi_WalkBackUntilFar117D(void)
{
    WalkBackUntilFar117D();
}

/*
 * @routine 117D:668 PlayC684AndStartKind32_117D
 * @run 71:C668
 * WHAT IT DOES: Plays the frame list at $C684; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayC684AndStartKind32_117D(void)
{
    op_lda(0x84);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC6);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC673);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        ToState3_117D(cpu.x);
        return;
    }
    if (flag_c()) {
        StartKind32AtStep5_117D(cpu.x);
        return;
    }
}

void abi_PlayC684AndStartKind32_117D(void)
{
    PlayC684AndStartKind32_117D();
}

/*
 * @routine 117D:67B ToState3_117D
 * @run 71:C67B
 * WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0B's overlay).
 * HOW: Two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ToState3_117D(uint8_t slot)
{
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_ToState3_117D(void)
{
    ToState3_117D(cpu.x);
}

/*
 * @routine 117D:691 StartKind32AtStep5_117D
 * @run 71:C691
 * WHAT IT DOES: At step 5 of the object's frame list, plays sound 6 and starts an object of kind $32 at its place
 * in a free slot from $30, with its facing and the substate less 1 in OBJ_WORK_E (Stage 0B's overlay).
 * HOW: A compare, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, stores.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void StartKind32AtStep5_117D(uint8_t slot)
{
    op_lda(RD8(OBJ->anim_step[slot]));
    op_cmp(0x05);
    if (flag_z()) {
        op_lda(0x06);
        {
            uint8_t command;

            jsr_push(0xC69D);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, slot, cpu.y));
            jsr_pop();
        }
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xC6A0);
            found_slot = FindFreeSlotFrom30(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0x32);
            jsr_push(0xC6A7);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, slot, cpu.y));
            jsr_pop();
            op_lda(RD8(OBJ->facing_left[slot]));
            WR8(OBJ->facing_left[cpu.y], cpu.a);
            op_lda(RD8(OBJ->substate[slot]));
            cpu.a = f_dec(cpu.a);
            WR8(OBJ->work_e[cpu.y], cpu.a);
        }
    }
}

void abi_StartKind32AtStep5_117D(void)
{
    StartKind32AtStep5_117D(cpu.x);
}

/*
 * @routine 117D:6B5 PlayC6C8AndStartKind32_117D
 * @run 71:C6B5
 * WHAT IT DOES: Plays the frame list at $C6C8; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayC6C8AndStartKind32_117D(void)
{
    op_lda(0xC8);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC6);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC6C0);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        ToState3_117D(cpu.x);
        return;
    }
    if (flag_c()) {
        StartKind32AtStep5_117D(cpu.x);
        return;
    }
}

void abi_PlayC6C8AndStartKind32_117D(void)
{
    PlayC6C8AndStartKind32_117D();
}

/*
 * @routine 117D:6D3 PlayC6E6AndStartKind32_117D
 * @run 71:C6D3
 * WHAT IT DOES: Plays the frame list at $C6E6; when it ends goes to state 3 (ToState3_117D), and when the frame
 * changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
 * HOW: StepObjectFrames, then a jump or the piece.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayC6E6AndStartKind32_117D(void)
{
    op_lda(0xE6);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC6);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC6DE);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        ToState3_117D(cpu.x);
        return;
    }
    if (flag_c()) {
        StartKind32AtStep5_117D(cpu.x);
        return;
    }
}

void abi_PlayC6E6AndStartKind32_117D(void)
{
    PlayC6E6AndStartKind32_117D();
}

/*
 * @routine 117D:6F5 PlayC725MovingAlongX117D
 * @run 71:C6F5
 * WHAT IT DOES: Plays the frame list at $C725; when it ends goes to state 3 (ToState3_117D); otherwise sets the X
 * speed its facing gives and, from step 2 of the list, moves along X with probe height 6, turning round at walls
 * (BounceAtWalls) (Stage 0B's overlay).
 * HOW: StepObjectFrames, a table read by twice OBJ_FACING_LEFT, a compare of OBJ_ANIM_STEP, BounceAtWalls.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    PlayC725MovingAlongX117DSpeeds = 0xC73E,   /* the X speed for each facing, a word each: $FE00 facing right, $0200 facing left */
};

void PlayC725MovingAlongX117D(void)
{
    op_lda(0x25);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC7);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC700);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        ToState3_117D(cpu.x);
        return;
    }
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(PlayC725MovingAlongX117DSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(PlayC725MovingAlongX117DSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->anim_step[cpu.x]));
    op_cmp(0x02);
    if (flag_c()) {
        op_lda(0x06);
        WR8(ZP->product.mid, cpu.a);
        call_routine(0xC724, 0xAB3A);
    }
}

void abi_PlayC725MovingAlongX117D(void)
{
    PlayC725MovingAlongX117D();
}

/*
 * @routine 117E:189 LeapByNextFacing117E
 * @run 71:C989
 * WHAT IT DOES: Gives the object a Y speed high byte of -2 and an X speed high byte by the facing of the next slot,
 * and steps the state on (Stage 0B's overlay).
 * HOW: A store, a table read by the next slot's OBJ_FACING_LEFT, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    LeapByNextFacing117ESpeeds = 0xC99B,   /* the X speed's high byte for each facing of the next slot: 2 facing right, $FE facing left */
};

void LeapByNextFacing117E(uint8_t slot)
{
    op_lda(0xFE);
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_ldy(RD8(OBJ->facing_left[slot + 1]));
    op_lda(rd8((uint16_t)(LeapByNextFacing117ESpeeds + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    RMW8(OBJ->state[slot], v, f_inc(v));
}

void abi_LeapByNextFacing117E(void)
{
    LeapByNextFacing117E(cpu.x);
}

/*
 * @routine 117E:19D FallUnlimited117E
 * @run 71:C99D
 * WHAT IT DOES: Adds gravity to the object's Y speed with no limit and moves it by its speed (Stage 0B's overlay).
 * HOW: ApplyGravityUnlimited and ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FallUnlimited117E(void)
{
    jsr_push(0xC9A0);
    gravity_exit_shim(ApplyGravityUnlimited(cpu.x));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_FallUnlimited117E(void)
{
    FallUnlimited117E();
}

/*
 * @routine 117E:1A3 CountFaceBreakAndAct117E
 * @run 71:C9A3
 * WHAT IT DOES: Counts OBJ_WORK_D up, faces the player in some states (FacePlayerInStates117E_1AF), breaks once
 * dead (BreakWhenDead117E), then runs its state's routine (JumpByState117E) (Stage 0B's overlay).
 * HOW: INC, two calls, a jump.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountFaceBreakAndAct117E(void)
{
    RMW8(OBJ->work_d[cpu.x], v, f_inc(v));
    call_routine(0xC9A9, 0xC9AF);
    jsr_push(0xC9AC);
    BreakWhenDead117E();
    jsr_pop();
    JumpByState117E(cpu.x);
}

void abi_CountFaceBreakAndAct117E(void)
{
    CountFaceBreakAndAct117E();
}

/*
 * @routine 117E:1D0 BreakWhenDead117E
 * @run 71:C9D0
 * WHAT IT DOES: An object in a state below $0B with OBJ_HIT_STATUS bit 7 set clears the slot after it, stops being
 * hit-tested, restarts its animation, sets OBJ_WORK_L to $40 and goes to state $0B (Stage 0B's overlay).
 * HOW: A compare of the state, a test of bit 7, ClearObject on the next slot, stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void BreakWhenDead117E(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    op_cmp(0x0B);
    if (!flag_c()) {
        op_lda(RD8(OBJ->hit_status[cpu.x]));
        op_and(0x80);
        if (!flag_z()) {
            op_inx();
            jsr_push(0xC9E2);
            ClearObject(cpu.x);
            jsr_pop();
            op_dex();
            WR8(OBJ->hitbox_on[cpu.x], 0);
            WR8(OBJ->anim_step[cpu.x], 0);
            WR8(OBJ->anim_timer[cpu.x], 0);
            op_lda(0x40);
            WR8(OBJ->work_l[cpu.x], cpu.a);
            op_lda(0x0B);
            WR8(OBJ->state[cpu.x], cpu.a);
        }
    }
}

void abi_BreakWhenDead117E(void)
{
    BreakWhenDead117E();
}

/*
 * @routine 117E:1F7 JumpByState117E
 * @run 71:C9F7
 * WHAT IT DOES: Runs the routine the table gives for the object's state (Stage 0B's overlay).
 * HOW: A jump table by the state through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    JumpByState117EJumps = 0xCA09,   /* the routine for each state 0 to $0B, a word each: $CA21, $CA4B, $CA5C, $CB1F, $CB40 (GuardThenRush117E), $CB6D (ListCheckThenRush117E), $CBE6, $CC25, $CC5E, $CCD9, $CD21, $CD95 (ShedKind9CThenClear117E) */
};

void JumpByState117E(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(JumpByState117EJumps + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(JumpByState117EJumps + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_JumpByState117E(void)
{
    JumpByState117E(cpu.x);
}

/*
 * @routine 117E:2CF SlowToPlayer117E
 * @run 71:CACF
 * WHAT IT DOES: When the player is less than 5 pixels away along X, sets the X speed to that many pixels and
 * OBJ_WORK_H to SideOfPlayer's bit 0 flipped (Stage 0B's overlay).
 * HOW: DistanceXToPlayer and a compare, stores, SideOfPlayer and an EOR.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void SlowToPlayer117E(uint8_t slot)
{
    jsr_push(0xCAD2);
    distance_exit_shim(DistanceXToPlayer(slot));
    jsr_pop();
    op_cmp(0x05);
    if (!flag_c()) {
        WR8(OBJ->vx_hi[slot], cpu.a);
        WR8(OBJ->vx_lo[slot], 0);
        jsr_push(0xCADF);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        op_and(0x01);
        op_eor(0x01);
        WR8(OBJ->work_h[slot], cpu.a);
    }
}

void abi_SlowToPlayer117E(void)
{
    SlowToPlayer117E(cpu.x);
}

/*
 * @routine 117E:2EF State4Or7ByPlayerNear117E
 * @run 71:CAEF
 * WHAT IT DOES: When the player is less than $20 away along Y, restarts the animation with OBJ_WORK_K 1 in state 4;
 * else when less than $18 away along X, restarts it with OBJ_WORK_K 2 in state 7 (Stage 0B's overlay).
 * HOW: DistanceYToPlayer, DistanceXToPlayer, compares and stores.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void State4Or7ByPlayerNear117E(uint8_t slot)
{
    jsr_push(0xCAF2);
    distance_exit_shim(DistanceYToPlayer(slot));
    jsr_pop();
    op_cmp(0x20);
    if (!flag_c()) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        op_lda(0x01);
        WR8(OBJ->work_k[slot], cpu.a);
        op_lda(0x04);
        WR8(OBJ->state[slot], cpu.a);
        return;
    }
    jsr_push(0xCB0A);
    distance_exit_shim(DistanceXToPlayer(slot));
    jsr_pop();
    op_cmp(0x18);
    if (!flag_c()) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        op_lda(0x02);
        WR8(OBJ->work_k[slot], cpu.a);
        op_lda(0x07);
        WR8(OBJ->state[slot], cpu.a);
    }
}

void abi_State4Or7ByPlayerNear117E(void)
{
    State4Or7ByPlayerNear117E(cpu.x);
}

/*
 * @routine 117E:446 State8WhenWorkFEnds117E
 * @run 71:CC46
 * WHAT IT DOES: Counts OBJ_WORK_F down; at 0 restarts the animation, sets OBJ_WORK_I to SideOfPlayer's bit 1 (above
 * the player) and goes to state 8 (Stage 0B's overlay).
 * HOW: DEC, stores, SideOfPlayer and an LSR.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void State8WhenWorkFEnds117E(uint8_t slot)
{
    RMW8(OBJ->work_f[slot], v, f_dec(v));
    if (flag_z()) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        jsr_push(0xCC54);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        cpu.a = f_lsr(cpu.a);
        WR8(OBJ->work_i[slot], cpu.a);
        op_lda(0x08);
        WR8(OBJ->state[slot], cpu.a);
    }
}

void abi_State8WhenWorkFEnds117E(void)
{
    State8WhenWorkFEnds117E(cpu.x);
}

/*
 * @routine 117E:595 ShedKind9CThenClear117E
 * @run 71:CD95
 * @stop CDBC
 * WHAT IT DOES: Sets sprite attribute $8F, plays the frame list at $CDBC and counts OBJ_WORK_L down, clearing the
 * object at 0; when the count matches one of eight values runs StartKind9CByIndex117E (Stage 0B's overlay).
 * HOW: A store, StepObjectFrames, DEC, ClearObject, a search of the counts by Y.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    ShedKind9CThenClear117ECounts = 0xCDF6,   /* the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08 */
};

void ShedKind9CThenClear117E(uint8_t slot)
{
    op_lda(0x8F);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    op_lda(0xBC);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xCD);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xCDA5);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    RMW8(OBJ->work_l[slot], v, f_dec(v));
    if (flag_z()) {
        ClearObject(slot);
        return;
    }
    op_cly();
    do {
        op_lda(RD8(OBJ->work_l[slot]));
        op_cmp(rd8((uint16_t)(ShedKind9CThenClear117ECounts + cpu.y)));
        if (flag_z()) {
            StartKind9CByIndex117E();
            return;
        }
        op_iny();
        op_cpy(0x08);
    } while (!flag_c());
}

void abi_ShedKind9CThenClear117E(void)
{
    ShedKind9CThenClear117E(cpu.x);
}

/*
 * @routine 117E:5CB StartKind9CByIndex117E
 * @run 71:CDCB
 * WHAT IT DOES: Starts an object of kind $9C at the object's place in a free slot from $30, plays sound $15, gives
 * the new object the X and Y speed high bytes of the pair for index Y and moves it once by its speed (Stage 0B's
 * overlay).
 * HOW: FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the index, ApplyVelocity with X
 * and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StartKind9CByIndex117ESpeeds = 0xCDFE,   /* the X then Y speed high byte for each of the eight counts, two bytes each, e.g. $F8 $FC for the first */
};

void StartKind9CByIndex117E(void)
{
    WR8(ZP->richter_object, cpu.x);
    WR8(ZP->hit_slot, cpu.y);
    {
        uint8_t a;
        bool found;
        uint8_t found_slot;

        jsr_push(0xCDD2);
        found_slot = FindFreeSlotFrom30(&a, &found);
        find_slot_exit_shim(found_slot, a, found);
        jsr_pop();
    }
    if (flag_c()) {
        op_lda(0x9C);
        jsr_push(0xCDD9);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        op_lda(0x15);
        {
            uint8_t command;

            jsr_push(0xCDDE);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
            jsr_pop();
        }
        op_lda(RD8(ZP->hit_slot));
        cpu.a = f_asl(cpu.a);
        op_tax();
        op_lda(rd8((uint16_t)(StartKind9CByIndex117ESpeeds + cpu.x)));
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        op_lda(rd8((uint16_t)(StartKind9CByIndex117ESpeeds + 1 + cpu.x)));
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        op_sxy();
        jsr_push(0xCDF2);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_sxy();
        op_ldx(RD8(ZP->richter_object));
    }
}

void abi_StartKind9CByIndex117E(void)
{
    StartKind9CByIndex117E();
}

/*
 * @routine 117E:724 CrossScreenOnWave117E
 * @run 71:CF24
 * WHAT IT DOES: In state 0 starts the object from its record at Y $C0 (OBJ_START_ARG not 0) or the player's Y plus
 * $0C, and by the player's X and facing either at X $FFF0 facing left with X speed $0110 or at X $0110 with X speed
 * $FEF0; when PlayerDistanceSum's low two bits are 0 also sets OBJ_WORK_C $21, OBJ_WORK_F 1 and sprite attribute
 * $8C. After that plays the frame list at $CFF2 (2 added to a new frame while moving up), moves along X and along Y
 * by $0240 scaled by the cosine of OBJ_WORK_D, and adds $0280 to OBJ_WORK_D-E (Stage 0B's overlay).
 * HOW: LoadObjectRecord, reads of slot 0's Y, X and facing with compares of X against $78 and $88,
 * PlayerDistanceSum; then StepObjectFrames, ApplyVelocityX, ScaleByCosine, ApplyVelocityY and a 16-bit add.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void CrossScreenOnWave117E(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xCF2C);
            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_lda(RD8(OBJ->start_arg[slot]));
        if (!flag_z()) {
            WR8(OBJ->y_hi[slot], 0);
            op_lda(0xC0);
            WR8(OBJ->y_lo[slot], cpu.a);
        } else {
            op_lda(RD8(OBJ->y_lo[0x00]));
            op_clc();
            op_adc(0x0C);
            WR8(OBJ->y_lo[slot], cpu.a);
            op_lda(RD8(OBJ->y_hi[0x00]));
            op_adc(0x00);
            WR8(OBJ->y_hi[slot], cpu.a);
        }
        op_lda(RD8(OBJ->x_lo[0x00]));
        op_cmp(0x78);
        if (flag_c()) {
            op_cmp(0x88);
            if (!flag_c()) {
                op_lda(RD8(OBJ->facing_left[0x00]));
                if (flag_z()) {
                    goto at_CF77;
                }
            }
            op_lda(0x01);
            WR8(OBJ->facing_left[slot], cpu.a);
            op_lda(0xFF);
            WR8(OBJ->x_hi[slot], cpu.a);
            op_lda(0xF0);
            WR8(OBJ->x_lo[slot], cpu.a);
            op_lda(0x01);
            WR8(OBJ->vx_hi[slot], cpu.a);
            op_lda(0x10);
            WR8(OBJ->vx_lo[slot], cpu.a);
            goto at_CF8B;
        }
at_CF77:
        op_lda(0x01);
        WR8(OBJ->x_hi[slot], cpu.a);
        op_lda(0x10);
        WR8(OBJ->x_lo[slot], cpu.a);
        op_lda(0xFE);
        WR8(OBJ->vx_hi[slot], cpu.a);
        op_lda(0xF0);
        WR8(OBJ->vx_lo[slot], cpu.a);
at_CF8B:
        jsr_push(0xCF8E);
        distance_sum_exit_shim(PlayerDistanceSum(slot, (cpu.p & P_C) != 0));
        jsr_pop();
        op_and(0x03);
        if (flag_z()) {
            op_lda(0x21);
            WR8(OBJ->work_c[slot], cpu.a);
            op_lda(0x01);
            WR8(OBJ->work_f[slot], cpu.a);
            op_lda(0x8C);
            WR8(OBJ->sprite_attr[slot], cpu.a);
        }
        return;
    }
    op_lda(0xCF);
    WR8(ZP->temp11, cpu.a);
    op_lda(0xF2);
    WR8(ZP->temp10, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xCFAD);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_c()) {
        op_lda(RD8(OBJ->vy_hi[slot]));
        if (flag_n()) {
            op_lda(RD8(OBJ->frame[slot]));
            op_clc();
            op_adc(0x02);
            WR8(OBJ->frame[slot], cpu.a);
        }
    }
    jsr_push(0xCFC0);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    op_lda(0x40);
    WR8(ZP->temp00, cpu.a);
    op_lda(0x02);
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    jsr_push(0xCFCE);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    op_lda(RD8(ZP->product.hi));
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(RD8(ZP->product.mid));
    WR8(OBJ->vy_lo[slot], cpu.a);
    jsr_push(0xCFDB);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_f[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(RD8(OBJ->work_e[slot]));
    op_clc();
    op_adc(0x80);
    WR8(OBJ->work_e[slot], cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    op_adc(0x02);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_CrossScreenOnWave117E(void)
{
    CrossScreenOnWave117E(cpu.x);
}

/*
 * @routine 117F:152 StartFromRecord117F
 * @run 71:D152
 * WHAT IT DOES: Starts the object from its record (Stage 0B's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartFromRecord117F(void)
{
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xD155);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
}

void abi_StartFromRecord117F(void)
{
    StartFromRecord117F();
}

/*
 * @routine 117F:266 ActByStateThenHoldPrevious117F
 * @run 71:D266
 * WHAT IT DOES: Counts OBJ_WORK_I up, faces the player in some states (FacePlayerInStates117F_296), goes to state 5
 * once dead (State5WhenDead117F), takes its frame's hit box (HitBoxByFrameRow117F), runs its state's routine
 * (JumpByStateTable117F278) and then HoldPreviousWhileHealth17_117F (Stage 0B's overlay).
 * HOW: INC, four calls, a jump.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ActByStateThenHoldPrevious117F(void)
{
    RMW8(OBJ->work_i[cpu.x], v, f_inc(v));
    call_routine(0xD26C, 0xD296);
    jsr_push(0xD26F);
    State5WhenDead117F(cpu.x);
    jsr_pop();
    call_routine(0xD272, 0xD2D4);
    call_routine(0xD275, 0xD278);
    HoldPreviousWhileHealth17_117F();
}

void abi_ActByStateThenHoldPrevious117F(void)
{
    ActByStateThenHoldPrevious117F();
}

/*
 * @routine 117F:2B7 State5WhenDead117F
 * @run 71:D2B7
 * WHAT IT DOES: An object in a state below 5 with OBJ_HIT_STATUS bit 7 set restarts its animation in state 5,
 * substate 0 (Stage 0B's overlay).
 * HOW: A compare of the state, a test of bit 7, stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void State5WhenDead117F(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    op_cmp(0x05);
    if (!flag_c()) {
        op_lda(RD8(OBJ->hit_status[slot]));
        op_and(0x80);
        if (!flag_z()) {
            WR8(OBJ->anim_step[slot], 0);
            WR8(OBJ->anim_timer[slot], 0);
            op_lda(0x05);
            WR8(OBJ->state[slot], cpu.a);
            WR8(OBJ->substate[slot], 0);
        }
    }
}

void abi_State5WhenDead117F(void)
{
    State5WhenDead117F(cpu.x);
}

/*
 * @routine 117F:328 HoldPreviousWhileHealth17_117F
 * @run 71:D328
 * WHAT IT DOES: With OBJ_WORK_J 0: while its health is $17 or more, puts the slot before it at its place with its
 * facing and sprite attribute and moves that slot once by the X and Y speed high bytes the table gives by its frame
 * less 2 (X turned round when facing left); once its health is below $17, steps that slot's state on, sets
 * OBJ_WORK_J to 1 and clears bits 0 and 1 of its OBJ_PACE (Stage 0B's overlay).
 * HOW: A compare of OBJ_HEALTH, INC, an AND, CopyObjectPlace, a table read by twice the frame less 2,
 * NegateVelocityX and ApplyVelocity with X and Y swapped.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    HoldPreviousWhileHealth17_117FOffsets = 0xD810,   /* the X then Y speed high byte for each frame from 2, two bytes each, e.g. $F2 5 for frame 2, $FE 7 for frame 3 */
};

void HoldPreviousWhileHealth17_117F(void)
{
    op_lda(RD8(OBJ->work_j[cpu.x]));
    if (flag_z()) {
        op_lda(RD8(OBJ->health[cpu.x]));
        op_cmp(0x17);
        if (!flag_c()) {
            OP_MEM(f_inc, (uint16_t)(COL(OBJ->state) - 1 + cpu.x));
            RMW8(OBJ->work_j[cpu.x], v, f_inc(v));
            op_lda(RD8(OBJ->pace[cpu.x]));
            op_and(0xFC);
            WR8(OBJ->pace[cpu.x], cpu.a);
            return;
        }
        op_txa();
        op_tay();
        op_dey();
        jsr_push(0xD349);
        copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
        jsr_pop();
        op_lda(RD8(OBJ->facing_left[cpu.x]));
        WR8(OBJ->facing_left[cpu.y], cpu.a);
        op_lda(RD8(OBJ->sprite_attr[cpu.x]));
        WR8(OBJ->sprite_attr[cpu.y], cpu.a);
        op_phx();
        op_lda(RD8(OBJ->frame[cpu.x]));
        op_sec();
        op_sbc(0x02);
        cpu.a = f_asl(cpu.a);
        op_tax();
        op_lda(rd8((uint16_t)(HoldPreviousWhileHealth17_117FOffsets + cpu.x)));
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        op_lda(rd8((uint16_t)(HoldPreviousWhileHealth17_117FOffsets + 1 + cpu.x)));
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        op_plx();
        op_sxy();
        op_lda(RD8(OBJ->facing_left[cpu.x]));
        if (!flag_z()) {
            jsr_push(0xD374);
            negate_exit_shim(NegateVelocityX(cpu.x));
            jsr_pop();
        }
        jsr_push(0xD377);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_sxy();
    }
}

void abi_HoldPreviousWhileHealth17_117F(void)
{
    HoldPreviousWhileHealth17_117F();
}

/*
 * @routine 117F:3BE LockScrollAtScreen3_117F
 * @run 71:D3BE
 * WHAT IT DOES: Once ScrollXHiScreen is 3, sets the scroll's start along X (ScrollXMinHi) to 3, OBJ_WORK_D to $60
 * and HitAttackFlags to 2, and steps the substate on (Stage 0B's overlay).
 * HOW: A compare, stores, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void LockScrollAtScreen3_117F(uint8_t slot)
{
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    op_cmp(0x03);
    if (flag_z()) {
        op_lda(0x03);
        WR8(SCROLLLIM->x_min_hi, cpu.a);
        op_lda(0x60);
        WR8(OBJ->work_d[slot], cpu.a);
        op_lda(0x02);
        wr8((uint16_t)(HitAttackFlags), cpu.a);
        RMW8(OBJ->substate[slot], v, f_inc(v));
    }
}

void abi_LockScrollAtScreen3_117F(void)
{
    LockScrollAtScreen3_117F(cpu.x);
}

/*
 * @routine 117F:6AB PlayD6D2ShedKind9E117F
 * @run 71:D6AB
 * WHAT IT DOES: Sets sprite attribute $10 and plays the frame list at $D6D2; while it runs counts OBJ_WORK_D down
 * and starts its $9E objects on their counts (StartKind9EOnCount117F); when it ends clears the object with
 * OBJ_START_ARG not 0, or else sets frame 0 and steps the substate on (Stage 0B's overlay).
 * HOW: A store, StepObjectFrames, DEC and a jump, or ClearObject, or stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayD6D2ShedKind9E117F(void)
{
    op_lda(0x10);
    WR8(OBJ->sprite_attr[cpu.x], cpu.a);
    op_lda(0xD2);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xD6);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xD6BB);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (!flag_z()) {
        RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
        StartKind9EOnCount117F();
        return;
    }
    op_lda(RD8(OBJ->start_arg[cpu.x]));
    if (!flag_z()) {
        ClearObject(cpu.x);
        return;
    }
    WR8(OBJ->frame[cpu.x], 0);
    RMW8(OBJ->substate[cpu.x], v, f_inc(v));
}

void abi_PlayD6D2ShedKind9E117F(void)
{
    PlayD6D2ShedKind9E117F();
}

/*
 * @routine 117F:6DD StartKind9EOnCount117F
 * @run 71:D6DD
 * WHAT IT DOES: When OBJ_WORK_D matches one of eight counts, starts an object of kind $9E at the object's place in
 * a free slot from $30, plays sound $18, gives the new object the X and Y speed high bytes of that count's pair and
 * moves it once by its speed (Stage 0B's overlay).
 * HOW: A search of the counts by Y, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the
 * index, ApplyVelocity with X and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StartKind9EOnCount117FCounts = 0xD717,   /* the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08 */
    StartKind9EOnCount117FSpeeds = 0xD71F,   /* the X then Y speed high byte for each count, two bytes each, e.g. $F8 4 for $3F */
};

void StartKind9EOnCount117F(void)
{
    op_cly();
at_D6DE:
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_cmp(rd8((uint16_t)(StartKind9EOnCount117FCounts + cpu.y)));
    if (!flag_z()) {
        op_iny();
        op_cpy(0x08);
        if (!flag_c()) {
            goto at_D6DE;
        }
        return;
    }
    WR8(ZP->richter_object, cpu.x);
    WR8(ZP->hit_slot, cpu.y);
    {
        uint8_t a;
        bool found;
        uint8_t found_slot;

        jsr_push(0xD6F3);
        found_slot = FindFreeSlotFrom30(&a, &found);
        find_slot_exit_shim(found_slot, a, found);
        jsr_pop();
    }
    if (flag_c()) {
        op_lda(0x9E);
        jsr_push(0xD6FA);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        op_lda(0x18);
        {
            uint8_t command;

            jsr_push(0xD6FF);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
            jsr_pop();
        }
        op_lda(RD8(ZP->hit_slot));
        cpu.a = f_asl(cpu.a);
        op_tax();
        op_lda(rd8((uint16_t)(StartKind9EOnCount117FSpeeds + cpu.x)));
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        op_lda(rd8((uint16_t)(StartKind9EOnCount117FSpeeds + 1 + cpu.x)));
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        op_sxy();
        jsr_push(0xD713);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_sxy();
        op_ldx(RD8(ZP->richter_object));
    }
}

void abi_StartKind9EOnCount117F(void)
{
    StartKind9EOnCount117F();
}

/*
 * @routine 117F:764 StartOffsetByFacing117F
 * @run 71:D764
 * @stop D77E
 * WHAT IT DOES: In state 0 starts the object from its record, sets its X speed's high byte by its facing and its Y
 * speed's high byte to $1B, and moves it once by its speed; in any other state runs PlayD7B2HitBoxByFrame117F
 * (Stage 0B's overlay).
 * HOW: LoadObjectRecord, a table read by OBJ_FACING_LEFT, a store, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StartOffsetByFacing117FSpeeds = 0xD77E,   /* the X speed's high byte for each facing: $E0 facing right, $20 facing left */
};

void StartOffsetByFacing117F(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        PlayD7B2HitBoxByFrame117F(slot);
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xD76C);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_ldy(RD8(OBJ->facing_left[slot]));
    op_lda(rd8((uint16_t)(StartOffsetByFacing117FSpeeds + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(0x1B);
    WR8(OBJ->vy_hi[slot], cpu.a);
    jsr_push(0xD77D);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
}

void abi_StartOffsetByFacing117F(void)
{
    StartOffsetByFacing117F(cpu.x);
}

/*
 * @routine 117F:780 PlayD7B2HitBoxByFrame117F
 * @run 71:D780
 * WHAT IT DOES: Plays the frame list at $D7B2, clearing the object when it ends; otherwise gives it the hit box
 * offsets and half sizes of the record its frame less $2C picks (Stage 0B's overlay).
 * HOW: StepObjectFrames, ClearObject, four table reads by four times the frame less $2C.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    PlayD7B2HitBoxByFrame117FBoxes = 0xD966,   /* for each frame from $2C to $33, four bytes: OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H, e.g. 0 4 4 4 for $2C, $EF 4 $0B 4 for $2D */
};

void PlayD7B2HitBoxByFrame117F(uint8_t slot)
{
    op_lda(0xB2);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xD7);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xD78B);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        ClearObject(slot);
        return;
    }
    op_lda(RD8(OBJ->frame[slot]));
    op_sec();
    op_sbc(0x2C);
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + cpu.y)));
    WR8(OBJ->hitbox_dx[slot], cpu.a);
    op_lda(rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 1 + cpu.y)));
    WR8(OBJ->hitbox_dy[slot], cpu.a);
    op_lda(rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 2 + cpu.y)));
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    op_lda(rd8((uint16_t)(PlayD7B2HitBoxByFrame117FBoxes + 3 + cpu.y)));
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
}

void abi_PlayD7B2HitBoxByFrame117F(void)
{
    PlayD7B2HitBoxByFrame117F(cpu.x);
}

/*
 * @routine 117F:7DF LeapByFacing117F
 * @run 71:D7DF
 * @stop D806
 * WHAT IT DOES: In substate 0 sets the X speed its facing gives and the Y speed's high byte to -2, clears bit 1 of
 * OBJ_LOOP_FLAGS (so it can be cleared far off screen) and steps the substate on; in any other substate runs
 * FallUnderGravity1180 (Stage 0B's overlay).
 * HOW: A table read by twice OBJ_FACING_LEFT, stores, an AND, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    LeapByFacing117FSpeeds = 0xD806,   /* the X speed for each facing, a word each: $0180 facing right, $FE80 facing left */
};

void LeapByFacing117F(uint8_t slot)
{
    op_lda(RD8(OBJ->substate[slot]));
    if (!flag_z()) {
        FallUnderGravity1180();
        return;
    }
    op_lda(RD8(OBJ->facing_left[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(LeapByFacing117FSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(LeapByFacing117FSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(0xFE);
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(RD8(OBJ->loop_flags[slot]));
    op_and(0xFD);
    WR8(OBJ->loop_flags[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_LeapByFacing117F(void)
{
    LeapByFacing117F(cpu.x);
}

/*
 * @routine 1180:00A FallUnderGravity1180
 * @run 71:D80A
 * WHAT IT DOES: Adds gravity to the object's Y speed and moves it by its speed (Stage 0B's overlay).
 * HOW: ApplyGravity and ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FallUnderGravity1180(void)
{
    jsr_push(0xD80D);
    gravity_exit_shim(ApplyGravity(cpu.x));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_FallUnderGravity1180(void)
{
    FallUnderGravity1180();
}

/*
 * @routine 1180:18E FrameByStartArg1180
 * @run 71:D98E
 * WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6 (Stage 0B's
 * overlay).
 * HOW: LoadObjectRecord and stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FrameByStartArg1180(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD996);
            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_lda(RD8(OBJ->start_arg[slot]));
        WR8(OBJ->frame[slot], cpu.a);
        op_lda(0x06);
        WR8(OBJ->sprite_set[slot], cpu.a);
    }
}

void abi_FrameByStartArg1180(void)
{
    FrameByStartArg1180(cpu.x);
}
