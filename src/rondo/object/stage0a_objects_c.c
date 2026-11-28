/*
 * Routines of Stage 0A's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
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
#include "stage0a_objects_c.h"

/*
 * @routine 100E:0FB SetUpStageScrollTwice100E
 * @run 6B:88FB
 * WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
 * column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
 * runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
 * StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryQ (Stage 0A's
 * overlay).
 * HOW: TAI block clears from KernelZeros, LoadStageEntryQ between a PHA and PLA of zField8E, MapOverlayBank7,
 * StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    SetUpStageScrollTwice100EEffects = 0x88CE,   /* 1 for each raster effect ($00 to $1D) that has the second set-up, else 0 */
};

void SetUpStageScrollTwice100E(void)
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
    op_lda(rd8((uint16_t)(SetUpStageScrollTwice100EEffects + cpu.y)));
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

void abi_SetUpStageScrollTwice100E(void)
{
    SetUpStageScrollTwice100E();
}

/*
 * @routine 101B:4F0 SlowPlayB971AndLand101B
 * @run 70:B4F0
 * WHAT IT DOES: Takes the facing's step off the X speed (SlowByFacing101B) and plays the frame list at $B971
 * (ListByRowThenBox101C); when it ends restarts in state 2 (RestartIntoStateTwo101B), else moves and lands with
 * probe height 4 (Stage 0A's overlay).
 * HOW: Two calls, then a jump or MoveAndLand.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void SlowPlayB971AndLand101B(void)
{
    call_routine(0xB4F3, 0xB580);
    op_ldy(0x14);
    call_routine(0xB4F8, 0xB87C);
    if (flag_z()) {
        run_routine(0xB7D8);
        return;
    }
    op_lda(0x04);
    jsr_push(0xB502);
    mover_exit_shim(MoveAndLand(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_WALL);
    jsr_pop();
}

void abi_SlowPlayB971AndLand101B(void)
{
    SlowPlayB971AndLand101B();
}

/*
 * @routine 101B:56D LandSlowPlayB913_101B
 * @run 70:B56D
 * WHAT IT DOES: Moves and lands with probe height 4, takes the facing's step off the X speed (SlowByFacing101B) and
 * plays the frame list at $B913; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage 0A's overlay).
 * HOW: MoveAndLand, two calls, a call on Z.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
void LandSlowPlayB913_101B(void)
{
    op_lda(0x04);
    jsr_push(0xB572);
    mover_exit_shim(MoveAndLand(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_WALL);
    jsr_pop();
    call_routine(0xB575, 0xB580);
    op_ldy(0x08);
    call_routine(0xB57A, 0xB87C);
    if (flag_z()) {
        call_routine(0xB57F, 0xB7D8);
    }
}

void abi_LandSlowPlayB913_101B(void)
{
    LandSlowPlayB913_101B();
}

/*
 * @routine 101B:59F LandByRow16ThenLand101B
 * @run 70:B59F
 * WHAT IT DOES: In substate 0 plays list row $10 and lands as LandInTwoSteps101B does from $B5B5; in any other
 * substate runs PlayRow14ThenRestart101B (Stage 0A's overlay).
 * HOW: A test of OBJ_SUBSTATE and a branch into LandInTwoSteps101B's pieces.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void LandByRow16ThenLand101B(void)
{
    op_lda(RD8(OBJ->substate[cpu.x]));
    if (!flag_z()) {
        run_routine(0xB5C6);
        return;
    }
    op_ldy(0x10);
    call_routine(0xB5A9, 0xB87C);
    run_routine(0xB5B5);
}

void abi_LandByRow16ThenLand101B(void)
{
    LandByRow16ThenLand101B();
}

/*
 * @routine 101B:5D0 FacePlayerIntoState8_101B
 * @run 70:B5D0
 * WHAT IT DOES: Sets OBJ_WORK_E 6, faces the player with that side's X speed (SpeedByPlayerSide101B) and starts
 * state 8 with its animation from the start (Stage 0A's overlay).
 * HOW: A store, a call, stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FacePlayerIntoState8_101B(void)
{
    op_lda(0x06);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    call_routine(0xB5D8, 0xB73B);
    op_lda(0x08);
    WR8(OBJ->state[cpu.x], cpu.a);
    WR8(OBJ->substate[cpu.x], 0);
    WR8(OBJ->anim_step[cpu.x], 0);
    WR8(OBJ->anim_timer[cpu.x], 0);
}

void abi_FacePlayerIntoState8_101B(void)
{
    FacePlayerIntoState8_101B();
}

/*
 * @routine 101B:657 PlayB8E2ThenRestart101B
 * @run 70:B657
 * WHAT IT DOES: Plays the frame list at $B8E2; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage
 * 0A's overlay).
 * HOW: ListByRowThenBox101C, then a call on Z.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayB8E2ThenRestart101B(void)
{
    op_ldy(0x06);
    call_routine(0xB65C, 0xB87C);
    if (flag_z()) {
        call_routine(0xB661, 0xB7D8);
    }
}

void abi_PlayB8E2ThenRestart101B(void)
{
    PlayB8E2ThenRestart101B();
}

/*
 * @routine 101B:67A LandTwiceThenChoose101B
 * @run 70:B67A
 * WHAT IT DOES: Plays list row 0; when it ends counts OBJ_SUBSTATE up and, at 2, OBJ_WORK_E and sets the speed
 * again; then moves on as LandThenChoose101B does (Stage 0A's overlay).
 * HOW: CLY, the list, compares and branches into LandThenChoose101B's pieces.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void LandTwiceThenChoose101B(void)
{
    op_cly();
    call_routine(0xB67E, 0xB87C);
    if (!flag_z()) {
        if (!flag_c()) {
            run_routine(0xB6B6);
            return;
        }
        run_routine(0xB6AA);
        return;
    }
    RMW8(OBJ->substate[cpu.x], v, f_inc(v));
    op_lda(RD8(OBJ->substate[cpu.x]));
    op_cmp(0x02);
    if (!flag_z()) {
        run_routine(0xB6AA);
        return;
    }
    RMW8(OBJ->work_e[cpu.x], v, f_inc(v));
    call_routine(0xB694, 0xB73B);
    run_routine(0xB6AA);
}

void abi_LandTwiceThenChoose101B(void)
{
    LandTwiceThenChoose101B();
}

/*
 * @routine 101B:725 PlayerMovesAsFacing101B
 * @run 70:B725
 * WHAT IT DOES: Says whether the player (slot 0) has an X speed and whether its sign matches the object's facing
 * (Stage 0A's overlay).
 * HOW: An ORA of slot 0's X speed bytes, two ROLs of the high byte, an EOR with OBJ_FACING_LEFT, AND #$01.
 * WAITS: no.
 * Entry: X the object; C as the caller left it. Exit: C clear when the player's X speed is 0; else C set and A 0 (Z
 * set) when the speed is negative and the object faces left or the speed is positive and it faces right, A 1 (Z
 * clear) otherwise.
 */
void PlayerMovesAsFacing101B(uint8_t slot)
{
    op_lda(RD8(OBJ->vx_lo[0x00]));
    op_ora(RD8(OBJ->vx_hi[0x00]));
    if (!flag_z()) {
        op_lda(RD8(OBJ->vx_hi[0x00]));
        cpu.a = f_rol(cpu.a);
        cpu.a = f_rol(cpu.a);
        op_eor(RD8(OBJ->facing_left[slot]));
        op_and(0x01);
        op_sec();
        return;
    }
    op_clc();
}

void abi_PlayerMovesAsFacing101B(void)
{
    PlayerMovesAsFacing101B(cpu.x);
}

/*
 * @routine 101C:310 FacePlayerNextIfNear101C
 * @run 70:BB10
 * WHAT IT DOES: Turns the object to face the player; with the player less than $50 away steps the state on, else
 * runs CountWorkFThenState3_101C (Stage 0A's overlay).
 * HOW: SideOfPlayer's bit 0 into OBJ_FACING_LEFT, DistanceXToPlayer and a compare, INC or a jump.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void FacePlayerNextIfNear101C(uint8_t slot)
{
    jsr_push(0xBB13);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
    jsr_push(0xBB1B);
    distance_exit_shim(DistanceXToPlayer(slot));
    jsr_pop();
    op_cmp(0x50);
    if (flag_c()) {
        CountWorkFThenState3_101C(slot);
        return;
    }
    RMW8(OBJ->state[slot], v, f_inc(v));
}

void abi_FacePlayerNextIfNear101C(void)
{
    FacePlayerNextIfNear101C(cpu.x);
}

/*
 * @routine 101C:326 WalkOnFrameChange101C
 * @run 70:BB26
 * @stop BB62
 * WHAT IT DOES: Plays the frame list at $BB62; on each frame change sets the X speed its facing gives and moves
 * with BounceAtWalls (zProduct1 6); on turning at a wall goes to state 3 (ToState3_101C), and once the player is
 * $5C or more away shows frame $74, sets OBJ_WORK_F $10 and steps the state back (Stage 0A's overlay).
 * HOW: StepObjectFrames, a speed read by twice the facing, BounceAtWalls, DistanceXToPlayer, stores and DEC.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    WalkOnFrameChange101CSpeeds = 0xBB6B,   /* the X speed for facing right ($0400) and left ($FC00), a word each */
};

void WalkOnFrameChange101C(void)
{
    op_lda(0x62);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBB);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xBB31);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_c()) {
        op_lda(RD8(OBJ->facing_left[cpu.x]));
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(rd8((uint16_t)(WalkOnFrameChange101CSpeeds + 1 + cpu.y)));
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        op_lda(rd8((uint16_t)(WalkOnFrameChange101CSpeeds + cpu.y)));
        WR8(OBJ->vx_lo[cpu.x], cpu.a);
        op_lda(0x06);
        WR8(ZP->product.mid, cpu.a);
        call_routine(0xBB4B, 0xAB3A);
        if (flag_c()) {
            ToState3_101C(cpu.x);
            return;
        }
        jsr_push(0xBB50);
        distance_exit_shim(DistanceXToPlayer(cpu.x));
        jsr_pop();
        op_cmp(0x5C);
        if (flag_c()) {
            op_lda(0x74);
            WR8(OBJ->frame[cpu.x], cpu.a);
            op_lda(0x10);
            WR8(OBJ->work_f[cpu.x], cpu.a);
            RMW8(OBJ->state[cpu.x], v, f_dec(v));
        }
    }
}

void abi_WalkOnFrameChange101C(void)
{
    WalkOnFrameChange101C();
}

/*
 * @routine 101C:36F CountWorkFThenState3_101C
 * @run 70:BB6F
 * WHAT IT DOES: Counts OBJ_WORK_F down (CountDownWorkF101C); when it is already 0 falls into ToState3_101C (Stage
 * 0A's overlay).
 * HOW: A test, then one of the two pieces.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountWorkFThenState3_101C(uint8_t slot)
{
    op_lda(RD8(OBJ->work_f[slot]));
    if (!flag_z()) {
        CountDownWorkF101C(slot);
        return;
    }
    /* falls into $BB74 */
    ToState3_101C(slot);
}

void abi_CountWorkFThenState3_101C(void)
{
    CountWorkFThenState3_101C(cpu.x);
}

/*
 * @routine 101C:374 ToState3_101C
 * @run 70:BB74
 * WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0A's overlay).
 * HOW: Two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ToState3_101C(uint8_t slot)
{
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_ToState3_101C(void)
{
    ToState3_101C(cpu.x);
}

/*
 * @routine 101C:37D CountDownWorkF101C
 * @run 70:BB7D
 * WHAT IT DOES: Counts OBJ_WORK_F down by one (Stage 0A's overlay).
 * HOW: DEC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountDownWorkF101C(uint8_t slot)
{
    RMW8(OBJ->work_f[slot], v, f_dec(v));
}

void abi_CountDownWorkF101C(void)
{
    CountDownWorkF101C(cpu.x);
}

/*
 * @routine 101C:686 BySubstateUnlessWorkL101C
 * @run 70:BE86
 * WHAT IT DOES: With OBJ_WORK_L not 0 runs FacePlayerNextIfNear101C; else runs the routine for the object's
 * substate (Stage 0A's overlay).
 * HOW: A test, then a jump or a jump table by the substate.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    BySubstateUnlessWorkL101CJumps = 0xBEA0,   /* the routine for each substate 0 to 3, a word each ($BEA8, $BEC0, $BEED, $BF02) */
};

void BySubstateUnlessWorkL101C(uint8_t slot)
{
    op_lda(RD8(OBJ->work_l[slot]));
    if (!flag_z()) {
        FacePlayerNextIfNear101C(slot);
        return;
    }
    op_lda(RD8(OBJ->substate[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(BySubstateUnlessWorkL101CJumps + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(BySubstateUnlessWorkL101CJumps + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_BySubstateUnlessWorkL101C(void)
{
    BySubstateUnlessWorkL101C(cpu.x);
}

/*
 * @routine 101C:702 CountAnimTimerThenNextState101C
 * @run 70:BF02
 * WHAT IT DOES: Counts OBJ_ANIM_TIMER down; at zero sets OBJ_WORK_L 1 and steps the state on with substate 0 and
 * the animation from the start (Stage 0A's overlay).
 * HOW: DEC, then stores and INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountAnimTimerThenNextState101C(uint8_t slot)
{
    RMW8(OBJ->anim_timer[slot], v, f_dec(v));
    if (!flag_z()) {
        /* branches to the RTS at $BF01 */
        return;
    }
    op_lda(0x01);
    WR8(OBJ->work_l[slot], cpu.a);
    RMW8(OBJ->state[slot], v, f_inc(v));
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

void abi_CountAnimTimerThenNextState101C(void)
{
    CountAnimTimerThenNextState101C(cpu.x);
}

/*
 * @routine 101C:719 HopBackOrWalk101C
 * @run 70:BF19
 * WHAT IT DOES: In substate 0: with the X low byte from $18 to $E7, faces the player and runs
 * WalkOnFrameChange101C; else sets a Y speed of $FA00 and an X speed of $FE40 (turned round when facing left),
 * frame $81, and steps the substate on. In substate 1 runs LandThenFrame74_101C; later counts OBJ_ANIM_TIMER down
 * and at zero goes back to substate 0 with the animation from the start (Stage 0A's overlay).
 * HOW: Compares of OBJ_X_LO, SideOfPlayer, a jump; stores and NegateVelocityX; DEC and stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void HopBackOrWalk101C(void)
{
    op_lda(RD8(OBJ->substate[cpu.x]));
    if (flag_z()) {
        op_lda(RD8(OBJ->x_lo[cpu.x]));
        op_cmp(0xE8);
        if (!flag_c()) {
            op_cmp(0x18);
            if (flag_c()) {
                jsr_push(0xBF2C);
                side_of_player_exit_shim(SideOfPlayer(cpu.x));
                jsr_pop();
                op_and(0x01);
                WR8(OBJ->facing_left[cpu.x], cpu.a);
                WalkOnFrameChange101C();
                return;
            }
        }
        op_lda(0x00);
        WR8(OBJ->vy_lo[cpu.x], cpu.a);
        op_lda(0xFA);
        WR8(OBJ->vy_hi[cpu.x], cpu.a);
        op_lda(0x40);
        WR8(OBJ->vx_lo[cpu.x], cpu.a);
        op_lda(0xFE);
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        op_lda(RD8(OBJ->facing_left[cpu.x]));
        if (!flag_z()) {
            jsr_push(0xBF50);
            negate_exit_shim(NegateVelocityX(cpu.x));
            jsr_pop();
        }
        op_lda(0x81);
        WR8(OBJ->frame[cpu.x], cpu.a);
        RMW8(OBJ->substate[cpu.x], v, f_inc(v));
        return;
    }
    cpu.a = f_dec(cpu.a);
    if (flag_z()) {
        run_routine(0xBEED);
        return;
    }
    RMW8(OBJ->anim_timer[cpu.x], v, f_dec(v));
    if (flag_z()) {
        WR8(OBJ->substate[cpu.x], 0);
        WR8(OBJ->anim_step[cpu.x], 0);
        WR8(OBJ->anim_timer[cpu.x], 0);
    }
}

void abi_HopBackOrWalk101C(void)
{
    HopBackOrWalk101C();
}

/*
 * @routine 101D:58A SetSpeedAwayFromPlayer101D
 * @run 71:C58A
 * @stop C5B9
 * WHAT IT DOES: Plays the frame list at $C5F0; in substate 0 keeps the side of the player in OBJ_WORK_H, takes an X
 * speed of 4 pixels away from the player, sets OBJ_WORK_G $40 and steps the substate on; in any other substate runs
 * MoveXAndAccelerate101D (Stage 0A's overlay).
 * HOW: StepObjectFrames, SideOfPlayer's bit 0, a word read by it, stores and INC; or the piece.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    SetSpeedAwayFromPlayer101DSpeeds = 0xC5B9,   /* the X speed when right of the player ($0400) and when left ($FC00), a word each */
};

void SetSpeedAwayFromPlayer101D(uint8_t slot)
{
    op_lda(0xF0);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC5);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC595);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->substate[slot]));
    if (!flag_z()) {
        MoveXAndAccelerate101D(slot);
        return;
    }
    jsr_push(0xC59D);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->work_h[slot], cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(SetSpeedAwayFromPlayer101DSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(rd8((uint16_t)(SetSpeedAwayFromPlayer101DSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(0x40);
    WR8(OBJ->work_g[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_SetSpeedAwayFromPlayer101D(void)
{
    SetSpeedAwayFromPlayer101D(cpu.x);
}

/*
 * @routine 101D:5BD MoveXAndAccelerate101D
 * @run 71:C5BD
 * WHAT IT DOES: Moves the object along X and adds to its X speed the step its side of the player (OBJ_WORK_H)
 * gives, back toward the player; when OBJ_WORK_G counts to zero sets OBJ_HITBOX_ON 2, restarts the animation and
 * steps the state back (Stage 0A's overlay).
 * HOW: ApplyVelocityX, a 16-bit add of a word by twice OBJ_WORK_H, DEC, stores.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    MoveXAndAccelerate101DSteps = 0xC5EC,   /* the X speed step when right of the player (-$0020) and when left (+$0020), a word each */
};

void MoveXAndAccelerate101D(uint8_t slot)
{
    jsr_push(0xC5C0);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_h[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(RD8(OBJ->vx_lo[slot]));
    op_clc();
    op_adc(rd8((uint16_t)(MoveXAndAccelerate101DSteps + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(RD8(OBJ->vx_hi[slot]));
    op_adc(rd8((uint16_t)(MoveXAndAccelerate101DSteps + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    RMW8(OBJ->work_g[slot], v, f_dec(v));
    if (flag_z()) {
        op_lda(0x02);
        WR8(OBJ->hitbox_on[slot], cpu.a);
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        RMW8(OBJ->state[slot], v, f_dec(v));
    }
}

void abi_MoveXAndAccelerate101D(void)
{
    MoveXAndAccelerate101D(cpu.x);
}

/*
 * @routine 101D:6F3 StartBySlotThenFall101D
 * @run 71:C6F3
 * WHAT IT DOES: In state 0 starts the object from its record, moves it once by the offset its slot ($10 to $18)
 * gives, which sets the nine slots in a three by three square, and gives it the speed its slot gives; in any other
 * state runs PlayC792AndFall101D (Stage 0A's overlay).
 * HOW: LoadObjectRecord, four reads by four times the slot less $10, ApplyVelocity, four more reads.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StartBySlotThenFall101DOffsets = 0xC739,   /* the first move's X then Y (8.8 words) for each slot $10 to $18: X -6, 0 or 6 and Y -8, 0 or 8 */
    StartBySlotThenFall101DSpeeds = 0xC75D,   /* the X then Y speed (8.8 words) for each slot $10 to $18, e.g. $FED0,$FE00 for slot $10 */
};

void StartBySlotThenFall101D(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (!flag_z()) {
        PlayC792AndFall101D();
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xC6FE);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_txa();
    op_sec();
    op_sbc(0x10);
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DOffsets + 1 + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DOffsets + cpu.y)));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DOffsets + 3 + cpu.y)));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DOffsets + 2 + cpu.y)));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    jsr_push(0xC720);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 3 + cpu.y)));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotThenFall101DSpeeds + 2 + cpu.y)));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
}

void abi_StartBySlotThenFall101D(void)
{
    StartBySlotThenFall101D();
}

/*
 * @routine 101D:781 PlayC792AndFall101D
 * @run 71:C781
 * WHAT IT DOES: Plays the frame list at $C792, then falls under gravity and moves (Stage 0A's overlay).
 * HOW: StepObjectFrames, ApplyGravity, then a jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PlayC792AndFall101D(void)
{
    op_lda(0x92);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC7);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC78C);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    jsr_push(0xC78F);
    gravity_exit_shim(ApplyGravity(cpu.x));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_PlayC792AndFall101D(void)
{
    PlayC792AndFall101D();
}

/*
 * @routine 101D:7D1 StartInState0_101D
 * @run 71:C7D1
 * WHAT IT DOES: In state 0 starts the object from its record; in any other state does nothing (Stage 0A's overlay).
 * HOW: A test and a jump to LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartInState0_101D(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
        }
        return;
    }
}

void abi_StartInState0_101D(void)
{
    StartInState0_101D(cpu.x);
}

/*
 * @routine 101E:24E RestartAndCountWorkN101E
 * @run 71:CA4E
 * WHAT IT DOES: Restarts the animation, clears OBJ_WORK_P, steps the substate and OBJ_WORK_N on and sets OBJ_WORK_M
 * 1 (Stage 0A's overlay).
 * HOW: Stores and two INCs.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void RestartAndCountWorkN101E(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->work_p[slot], 0);
    RMW8(OBJ->substate[slot], v, f_inc(v));
    RMW8(OBJ->work_n[slot], v, f_inc(v));
    op_lda(0x01);
    WR8(OBJ->work_m[slot], cpu.a);
}

void abi_RestartAndCountWorkN101E(void)
{
    RestartAndCountWorkN101E(cpu.x);
}

/*
 * @routine 101E:385 ByStateWhileSlot10IsC1_101E
 * @run 71:CB85
 * WHAT IT DOES: While slot $10 holds kind $C1 runs the routine for the object's state; else turns the object into
 * kind $9C in state 0 (Stage 0A's overlay).
 * HOW: A compare of slot $10's kind, two stores or a jump table by the state.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    ByStateWhileSlot10IsC1_101EJumps = 0xCBA7,   /* the routine for each state 0 to 3, a word each ($CBAF, $CBE5, $CCA5, $CCF5) */
};

void ByStateWhileSlot10IsC1_101E(uint8_t slot)
{
    op_lda(RD8(OBJ->kind[0x10]));
    op_cmp(0xC1);
    if (!flag_z()) {
        op_lda(0x9C);
        WR8(OBJ->kind[slot], cpu.a);
        WR8(OBJ->state[slot], 0);
        return;
    }
    op_lda(RD8(OBJ->state[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(ByStateWhileSlot10IsC1_101EJumps + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(ByStateWhileSlot10IsC1_101EJumps + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_ByStateWhileSlot10IsC1_101E(void)
{
    ByStateWhileSlot10IsC1_101E(cpu.x);
}

/*
 * @routine 101E:579 StartBySlotFrom11_101E
 * @run 71:CD79
 * WHAT IT DOES: In state 0 starts the object from its record with sprite set 7, sprite attribute $10 and frame $14
 * plus its slot less $11, moves it once by the speed high bytes its slot gives, then gives it the full speed its
 * slot gives; in any other state runs SpawnInTurnAndFall101E (Stage 0A's overlay).
 * HOW: LoadObjectRecord, stores, two reads by twice the slot less $11, ApplyVelocity, four reads by four times it.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StartBySlotFrom11_101EMoves = 0xCC82,   /* the first move's X speed high byte then Y speed high byte for each slot from $11, two bytes each (nine pairs stand before the code at $CC94) */
    StartBySlotFrom11_101ESpeeds = 0xCDCB,   /* the X then Y speed (8.8 words) for each slot $11 to $18, e.g. $FF20,$FE00 for slot $11 */
};

void StartBySlotFrom11_101E(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (!flag_z()) {
        SpawnInTurnAndFall101E();
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xCD84);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0x07);
    WR8(OBJ->sprite_set[cpu.x], cpu.a);
    op_lda(0x10);
    WR8(OBJ->sprite_attr[cpu.x], cpu.a);
    op_txa();
    op_sec();
    op_sbc(0x11);
    op_pha();
    op_clc();
    op_adc(0x14);
    WR8(OBJ->frame[cpu.x], cpu.a);
    op_pla();
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101EMoves + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101EMoves + 1 + cpu.y)));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xCDAB);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_txa();
    op_sec();
    op_sbc(0x11);
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + cpu.y)));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 3 + cpu.y)));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(rd8((uint16_t)(StartBySlotFrom11_101ESpeeds + 2 + cpu.y)));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
}

void abi_StartBySlotFrom11_101E(void)
{
    StartBySlotFrom11_101E();
}

/*
 * @routine 101E:5EB SpawnInTurnAndFall101E
 * @run 71:CDEB
 * WHAT IT DOES: Runs SpawnInTurn101E, then falls under gravity and moves (Stage 0A's overlay).
 * HOW: A call, ApplyGravity, then a jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void SpawnInTurnAndFall101E(void)
{
    call_routine(0xCDEE, 0xCDF4);
    jsr_push(0xCDF1);
    gravity_exit_shim(ApplyGravity(cpu.x));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_SpawnInTurnAndFall101E(void)
{
    SpawnInTurnAndFall101E();
}

/*
 * @routine 101F:047 ShiftAwayFromPlayer101F
 * @run 71:D047
 * WHAT IT DOES: In state 0 starts the object from its record, counts OBJ_WORK_E up, sets OBJ_WORK_F from a table by
 * OBJ_START_ARG and draws tile script OBJ_WORK_F plus 1. In state 1, with its X from -$40 on, draws tile script
 * OBJ_WORK_F plus OBJ_WORK_E; then, when the object is on the side of the player OBJ_START_ARG gives, less than $10
 * away in Y and $46 to $51 in X, with the player in state 1, counts OBJ_WORK_D up, and at $10 sets X speed high
 * bytes $F8, counts OBJ_WORK_E and steps states on for this slot and its neighbours (the slot after it for
 * OBJ_START_ARG 0, the slot before it otherwise), then moves them along X with ApplyVelocityX (only itself when the
 * next slot's state is 2 or more): with OBJ_START_ARG 0 only while OBJ_WORK_E is below the limit the table gives by
 * the slot below's OBJ_WORK_D (by 2 when bit 2 of zField8F is set), with it not 0 only while OBJ_WORK_E is not 0;
 * any failed test clears OBJ_WORK_D. In state 2 draws tile script $0F (OBJ_START_ARG 0) and tile script OBJ_WORK_F
 * plus OBJ_WORK_E, and steps the state back (Stage 0A's overlay).
 * HOW: LoadObjectRecord and DrawTileScript; compares of the X bytes, SideOfPlayer, DistanceYToPlayer,
 * DistanceXToPlayer, a compare of slot 0's state, INC and DEC of the slots' OBJ_WORK_E and states, X speed high
 * bytes of $08 or $F8, ApplyVelocityX on each slot.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    ShiftAwayFromPlayer101FLimits = 0xD145,   /* the highest OBJ_WORK_E for OBJ_START_ARG 0, by the slot below's OBJ_WORK_D 0 to 2: 0, 2, 4 */
    ShiftAwayFromPlayer101FScripts = 0xD148,   /* OBJ_WORK_F, the first tile script, for OBJ_START_ARG 0 ($0A) and 1 ($10) */
};

void ShiftAwayFromPlayer101F(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (!flag_z()) {
        goto at_D07D;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xD04F);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    RMW8(OBJ->work_e[cpu.x], v, f_inc(v));
    op_ldy(RD8(OBJ->start_arg[cpu.x]));
    op_lda(rd8((uint16_t)(ShiftAwayFromPlayer101FScripts + cpu.y)));
    WR8(OBJ->work_f[cpu.x], cpu.a);
    cpu.a = f_inc(cpu.a);
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
    }
    return;
at_D060:
    goto at_D141;
at_D063:
    op_lda(RD8(OBJ->start_arg[cpu.x]));
    if (flag_z()) {
        op_lda(0x0F);
        op_cly();
        {
            uint8_t item;
            uint8_t group;

            jsr_push(0xD06E);
            item = cpu.a;
            group = cpu.y;
            abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
            jsr_pop();
        }
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_clc();
    op_adc(RD8(OBJ->work_e[cpu.x]));
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        jsr_push(0xD079);
        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
        jsr_pop();
    }
    RMW8(OBJ->state[cpu.x], v, f_dec(v));
at_D07C:
    return;
at_D07D:
    cpu.a = f_dec(cpu.a);
    if (!flag_z()) {
        goto at_D063;
    }
    op_lda(RD8(OBJ->x_hi[cpu.x]));
    if (flag_n()) {
        op_cmp(0xFF);
        if (!flag_z()) {
            goto at_D07C;
        }
        op_lda(RD8(OBJ->x_lo[cpu.x]));
        op_cmp(0xC0);
        if (!flag_c()) {
            goto at_D07C;
        }
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_clc();
    op_adc(RD8(OBJ->work_e[cpu.x]));
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        jsr_push(0xD09B);
        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
        jsr_pop();
    }
    jsr_push(0xD09E);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x01);
    op_cmp(RD8(OBJ->start_arg[cpu.x]));
    if (!flag_z()) {
        goto at_D060;
    }
    jsr_push(0xD0A8);
    distance_exit_shim(DistanceYToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x10);
    if (flag_c()) {
        goto at_D060;
    }
    jsr_push(0xD0AF);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x46);
    if (!flag_c()) {
        goto at_D060;
    }
    op_cmp(0x52);
    if (flag_c()) {
        goto at_D060;
    }
    op_lda(RD8(OBJ->state[0x00]));
    op_cmp(0x01);
    if (!flag_z()) {
        goto at_D060;
    }
    RMW8(OBJ->work_d[cpu.x], v, f_inc(v));
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_cmp(0x10);
    if (!flag_z()) {
        goto at_D144;
    }
    op_lda(RD8(OBJ->start_arg[cpu.x]));
    if (!flag_z()) {
        op_lda(RD8(OBJ->work_e[cpu.x]));
        if (flag_z()) {
            goto at_D141;
        }
        RMW8(OBJ->work_e[cpu.x], v, f_dec(v));
        RMW8(OBJ->work_e[cpu.x + 1], v, f_dec(v));
        op_lda(0xF8);
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        wr8((uint16_t)(COL(OBJ->vx_hi) - 1 + cpu.x), cpu.a);
        WR8(OBJ->vx_hi[cpu.x + 1], cpu.a);
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
        OP_MEM(f_inc, (uint16_t)(COL(OBJ->state) - 1 + cpu.x));
        op_lda(RD8(OBJ->state[cpu.x + 1]));
        op_cmp(0x02);
        if (!flag_c()) {
            OP_MEM(f_dec, (uint16_t)(COL(OBJ->work_e) - 1 + cpu.x));
            op_dex();
            jsr_push(0xD0F7);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_inx();
            jsr_push(0xD0FB);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_inx();
            jsr_push(0xD0FF);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_dex();
            goto at_D141;
        }
        jsr_push(0xD105);
        axis_move_exit_shim(ApplyVelocityX(cpu.x));
        jsr_pop();
    } else {
        op_ldy(rd8((uint16_t)(COL(OBJ->work_d) - 1 + cpu.x)));
        op_lda(RD8(ZP->field8f));
        op_and(0x04);
        if (!flag_z()) {
            op_ldy(0x02);
        }
        op_lda(RD8(OBJ->work_e[cpu.x]));
        op_cmp(rd8((uint16_t)(ShiftAwayFromPlayer101FLimits + cpu.y)));
        if (!flag_c()) {
            RMW8(OBJ->work_e[cpu.x], v, f_inc(v));
            RMW8(OBJ->work_e[cpu.x + 1], v, f_inc(v));
            RMW8(OBJ->work_e[cpu.x + 2], v, f_inc(v));
            op_lda(0x08);
            WR8(OBJ->vx_hi[cpu.x], cpu.a);
            WR8(OBJ->vx_hi[cpu.x + 1], cpu.a);
            WR8(OBJ->vx_hi[cpu.x + 2], cpu.a);
            RMW8(OBJ->state[cpu.x], v, f_inc(v));
            RMW8(OBJ->state[cpu.x + 1], v, f_inc(v));
            jsr_push(0xD137);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_inx();
            jsr_push(0xD13B);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_inx();
            jsr_push(0xD13F);
            axis_move_exit_shim(ApplyVelocityX(cpu.x));
            jsr_pop();
            op_dex();
            op_dex();
        }
    }
at_D141:
    WR8(OBJ->work_d[cpu.x], 0);
at_D144:
    ;
}

void abi_ShiftAwayFromPlayer101F(void)
{
    ShiftAwayFromPlayer101F();
}

/*
 * @routine 101F:1A8 BurstAfterHitsThenBecomeKind101F
 * @run 71:D1A8
 * WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_D $10. In state 1, on each damaging hit,
 * plays sound $10, jolts it by a random move and back, starts a debris burst (StartDebrisBurst, timer 1), sets its
 * invulnerability timer $18 and counts OBJ_WORK_D down; at zero draws tile script 0, puts $13 in
 * StageVramBuffer+98, records its event, plays sound $4E, starts kind $9E at its place in a free slot from $50,
 * sets OBJ_WORK_E $50 and steps the state on. In state 2 counts OBJ_WORK_E down and on each count of 16 plays sound
 * $4E and starts kind $9E at a random place up to $10 around it; when that count is 0 and a slot was found, becomes
 * the kind the table gives by zField92 (which steps on) in state 0, with an X speed of $0100, a Y speed of $FB00
 * and invulnerability timer $16 (Stage 0A's overlay).
 * HOW: LoadObjectRecord; a compare of OBJ_HIT_TAKEN, SoundCommand, NextRandom, ApplyVelocity, StartDebrisBurst,
 * negates, DrawTileScript, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace; 16-bit adds of random
 * offsets, a table read by zField92. A store of kind $93 just before the table read is overwritten.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
enum {
    BurstAfterHitsThenBecomeKind101FKinds = 0xD2B3,   /* the new kind for each zField92 0 to 7: $93, then $84 seven times */
};

void BurstAfterHitsThenBecomeKind101F(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD1B0);
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_lda(0x10);
        WR8(OBJ->work_d[cpu.x], cpu.a);
        return;
    }
    cpu.a = f_dec(cpu.a);
    if (!flag_z()) {
        goto at_D225;
    }
    op_lda(RD8(OBJ->hit_taken[cpu.x]));
    op_cmp(0x05);
    if (flag_c()) {
        op_lda(0x10);
        {
            uint8_t command;

            jsr_push(0xD1C5);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
            jsr_pop();
        }
        jsr_push(0xD1C8);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x1F);
        op_sec();
        op_sbc(0x10);
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        jsr_push(0xD1D3);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x1F);
        op_sec();
        op_sbc(0x10);
        WR8(OBJ->vy_hi[cpu.x], cpu.a);
        jsr_push(0xD1DE);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_lda(0x01);
        call_routine(0xD1E3, 0xA90B);
        op_cla();
        op_sec();
        op_sbc(RD8(OBJ->vx_hi[cpu.x]));
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        op_cla();
        op_sec();
        op_sbc(RD8(OBJ->vy_hi[cpu.x]));
        WR8(OBJ->vy_hi[cpu.x], cpu.a);
        jsr_push(0xD1F6);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_lda(0x18);
        WR8(OBJ->invuln_timer[cpu.x], cpu.a);
        RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
        if (flag_z()) {
            op_cly();
            op_cla();
            {
                uint8_t item;
                uint8_t group;

                jsr_push(0xD205);
                item = cpu.a;
                group = cpu.y;
                abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
                jsr_pop();
            }
            op_lda(0x13);
            WR8(STAGEVRAM->buffer[98], cpu.a);
            {
                uint8_t stored;
                uint8_t event;
                uint8_t byte;

                jsr_push(0xD20D);
                if (!RecordObjectEvent(cpu.x, &stored, &event, &byte)) {
                    cpu.a = 0;
                    abi_nz(0);
                } else {
                    record_event_exit_shim(event, stored, byte);
                }
                jsr_pop();
            }
            op_lda(0x4E);
            {
                uint8_t command;

                jsr_push(0xD212);
                command = cpu.a;
                sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                jsr_pop();
            }
            {
                uint8_t a;
                bool found;
                uint8_t found_slot;

                jsr_push(0xD215);
                found_slot = FindFreeSlotFrom50(&a, &found);
                find_slot_exit_shim(found_slot, a, found);
                jsr_pop();
            }
            if (flag_c()) {
                op_lda(0x9E);
                jsr_push(0xD21C);
                copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
                jsr_pop();
                op_lda(0x50);
                WR8(OBJ->work_e[cpu.x], cpu.a);
                RMW8(OBJ->state[cpu.x], v, f_inc(v));
            }
        }
    }
at_D224:
    return;
at_D225:
    RMW8(OBJ->work_e[cpu.x], v, f_dec(v));
    op_lda(RD8(OBJ->work_e[cpu.x]));
    op_and(0x0F);
    if (!flag_z()) {
        goto at_D224;
    }
    op_lda(0x4E);
    {
        uint8_t command;

        jsr_push(0xD234);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    {
        uint8_t a;
        bool found;
        uint8_t found_slot;

        jsr_push(0xD237);
        found_slot = FindFreeSlotFrom50(&a, &found);
        find_slot_exit_shim(found_slot, a, found);
        jsr_pop();
    }
    if (!flag_c()) {
        goto at_D224;
    }
    op_lda(0x9E);
    jsr_push(0xD23E);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
    WR8(ZP->temp01, 0);
    jsr_push(0xD243);
    random_exit_shim(NextRandom());
    jsr_pop();
    op_and(0x1F);
    op_sec();
    op_sbc(0x10);
    WR8(ZP->temp00, cpu.a);
    if (!flag_c()) {
        RMW8(ZP->temp01, v, f_dec(v));
    }
    op_lda(RD8(OBJ->x_lo[cpu.y]));
    op_clc();
    op_adc(RD8(ZP->temp00));
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    op_lda(RD8(OBJ->x_hi[cpu.y]));
    op_adc(RD8(ZP->temp01));
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    WR8(ZP->temp01, 0);
    jsr_push(0xD264);
    random_exit_shim(NextRandom());
    jsr_pop();
    op_and(0x1F);
    op_sec();
    op_sbc(0x10);
    WR8(ZP->temp00, cpu.a);
    if (!flag_c()) {
        RMW8(ZP->temp01, v, f_dec(v));
    }
    op_lda(RD8(OBJ->y_lo[cpu.y]));
    op_clc();
    op_adc(RD8(ZP->temp00));
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    op_lda(RD8(OBJ->y_hi[cpu.y]));
    op_adc(RD8(ZP->temp01));
    WR8(OBJ->y_hi[cpu.y], cpu.a);
    op_lda(RD8(OBJ->work_e[cpu.x]));
    if (!flag_z()) {
        goto at_D224;
    }
    op_lda(0x93);
    WR8(OBJ->kind[cpu.x], cpu.a);
    op_lda(RD8(ZP->field92));
    op_and(0x07);
    op_tay();
    op_lda(rd8((uint16_t)(BurstAfterHitsThenBecomeKind101FKinds + cpu.y)));
    WR8(OBJ->kind[cpu.x], cpu.a);
    RMW8(ZP->field92, v, f_inc(v));
    WR8(OBJ->state[cpu.x], 0);
    WR8(OBJ->vx_hi[cpu.x], 0);
    WR8(OBJ->vx_lo[cpu.x], 0);
    op_lda(0x01);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(0xFB);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    WR8(OBJ->vy_lo[cpu.x], 0);
    op_lda(0x16);
    WR8(OBJ->invuln_timer[cpu.x], cpu.a);
}

void abi_BurstAfterHitsThenBecomeKind101F(void)
{
    BurstAfterHitsThenBecomeKind101F();
}

/*
 * @routine 101F:2BB StartWithFrameFromArg101F
 * @run 71:D2BB
 * WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6; in any
 * other state does nothing (Stage 0A's overlay).
 * HOW: LoadObjectRecord and two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartWithFrameFromArg101F(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD2C3);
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

void abi_StartWithFrameFromArg101F(void)
{
    StartWithFrameFromArg101F(cpu.x);
}

/*
 * @routine 101F:649 TriggerWithHalfHeight4_101F
 * @run 71:D649
 * WHAT IT DOES: Runs StageTriggerObjectB, then sets the hit box's half height to 4 (Stage 0A's overlay).
 * HOW: A call and a store.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TriggerWithHalfHeight4_101F(void)
{
    call_routine(0xD64C, 0x8AFC);
    op_lda(0x04);
    WR8(OBJ->hitbox_half_h[cpu.x], cpu.a);
}

void abi_TriggerWithHalfHeight4_101F(void)
{
    TriggerWithHalfHeight4_101F();
}

/*
 * @routine 101F:73E CrossFromRandomSide101F
 * @run 71:D73E
 * WHAT IT DOES: In state 0 starts the object from its record with sprite flip $80, OBJ_WORK_D $10 to $13, a random
 * substate 0 to 3, a Y low byte of $99 to $D8, its facing from bit 0 of the substate, the X place and X speed that
 * facing gives and sprite set 6, then plays its frame list (StepListByWorkF1020). In state 1 plays the list and,
 * each time it ends with substate bit 1 set, counts OBJ_WORK_D down and at zero steps OBJ_WORK_F and the state on;
 * in state 2 plays the list and, when it ends, flips substate bit 0 (clearing the others) and its facing, clears
 * OBJ_WORK_F and steps the state back, else adds the X speed step that substate bit 0 gives. Unless it stepped the
 * state back, it then moves along X and with the scroll (MoveWithScrollY1020) (Stage 0A's overlay).
 * HOW: LoadObjectRecord, NextRandom three times, word reads by twice the facing or substate bit,
 * StepListByWorkF1020, TST, DEC and INC, a 16-bit add, ApplyVelocityX, a jump to MoveWithScrollY1020.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    CrossFromRandomSide101FSpeeds = 0xD7F3,   /* the X speed for facing 0 ($FF00) and 1 ($0100), a word each */
    CrossFromRandomSide101FPlaces = 0xD7F7,   /* the X place for facing 0 ($0110) and 1 (-$0010), a word each */
    CrossFromRandomSide101FSteps = 0xD7FB,   /* the X speed step for substate bit 0 clear ($0018) and set (-$0018), a word each */
};

void CrossFromRandomSide101F(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD746);
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_lda(0x80);
        WR8(OBJ->sprite_flip[cpu.x], cpu.a);
        jsr_push(0xD74E);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x03);
        op_clc();
        op_adc(0x10);
        WR8(OBJ->work_d[cpu.x], cpu.a);
        jsr_push(0xD759);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x03);
        WR8(OBJ->substate[cpu.x], cpu.a);
        jsr_push(0xD761);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x3F);
        op_sec();
        op_sbc(0x1F);
        op_clc();
        op_adc(0xB8);
        WR8(OBJ->y_lo[cpu.x], cpu.a);
        op_lda(RD8(OBJ->substate[cpu.x]));
        op_and(0x01);
        WR8(OBJ->facing_left[cpu.x], cpu.a);
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(rd8((uint16_t)(CrossFromRandomSide101FPlaces + cpu.y)));
        WR8(OBJ->x_lo[cpu.x], cpu.a);
        op_lda(rd8((uint16_t)(CrossFromRandomSide101FPlaces + 1 + cpu.y)));
        WR8(OBJ->x_hi[cpu.x], cpu.a);
        op_lda(rd8((uint16_t)(CrossFromRandomSide101FSpeeds + cpu.y)));
        WR8(OBJ->vx_lo[cpu.x], cpu.a);
        op_lda(rd8((uint16_t)(CrossFromRandomSide101FSpeeds + 1 + cpu.y)));
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
        op_lda(0x06);
        WR8(OBJ->sprite_set[cpu.x], cpu.a);
        run_routine(0xD8AA);
        return;
    }
    cpu.a = f_dec(cpu.a);
    if (flag_z()) {
        call_routine(0xD79C, 0xD8AA);
        if (flag_z()) {
            op_tst(0x02, RD8(OBJ->substate[cpu.x]));
            if (!flag_z()) {
                RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
                if (flag_z()) {
                    RMW8(OBJ->work_f[cpu.x], v, f_inc(v));
                    RMW8(OBJ->state[cpu.x], v, f_inc(v));
                }
            }
        }
        jsr_push(0xD7B2);
        axis_move_exit_shim(ApplyVelocityX(cpu.x));
        jsr_pop();
        run_routine(0xDA3E);
        return;
    }
    call_routine(0xD7B8, 0xD8AA);
    if (flag_z()) {
        op_lda(RD8(OBJ->substate[cpu.x]));
        op_eor(0x01);
        op_and(0x01);
        WR8(OBJ->substate[cpu.x], cpu.a);
        op_lda(RD8(OBJ->facing_left[cpu.x]));
        op_eor(0x01);
        WR8(OBJ->facing_left[cpu.x], cpu.a);
        WR8(OBJ->work_f[cpu.x], 0);
        RMW8(OBJ->state[cpu.x], v, f_dec(v));
        return;
    }
    op_lda(RD8(OBJ->substate[cpu.x]));
    op_and(0x01);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(RD8(OBJ->vx_lo[cpu.x]));
    op_clc();
    op_adc(rd8((uint16_t)(CrossFromRandomSide101FSteps + cpu.y)));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vx_hi[cpu.x]));
    op_adc(rd8((uint16_t)(CrossFromRandomSide101FSteps + 1 + cpu.y)));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    jsr_push(0xD7F0);
    axis_move_exit_shim(ApplyVelocityX(cpu.x));
    jsr_pop();
    run_routine(0xDA3E);
}

void abi_CrossFromRandomSide101F(void)
{
    CrossFromRandomSide101F();
}

/*
 * @routine 1020:063 StartAtOffsetByWorkG1020
 * @run 71:D863
 * WHAT IT DOES: Starts the object from its record (sprite flip $80 when OBJ_WORK_H bit 0 is clear) with, by the low
 * three bits of OBJ_WORK_G, its OBJ_WORK_F, an X offset added to its place and its OBJ_WORK_I-J from tables, a Y
 * low byte of $DC, then falls into StepListByWorkF1020; in any other state runs DriftUpWavingUntilTile1020 (Stage
 * 0A's overlay).
 * HOW: LoadObjectRecord, a store, three table reads by OBJ_WORK_G and twice it, a 16-bit add.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    StartAtOffsetByWorkG1020Lists = 0xD962,   /* OBJ_WORK_F for each OBJ_WORK_G 0 to 7: 2 or 3 */
    StartAtOffsetByWorkG1020Offsets = 0xD970,   /* the X offset for each OBJ_WORK_G 0 to 7, a word each: 0, -$10, 8, $10, 0, -$18, $10, -8 */
    StartAtOffsetByWorkG1020Steps = 0xD980,   /* OBJ_WORK_I then OBJ_WORK_J for each OBJ_WORK_G 0 to 7: the step of the angle OBJ_WORK_D-E, $0840, $F9C0, $0800 or $F8C0 */
};

void StartAtOffsetByWorkG1020(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        DriftUpWavingUntilTile1020();
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xD86B);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_and(0x01);
    if (flag_z()) {
        op_lda(0x80);
        WR8(OBJ->sprite_flip[slot], cpu.a);
    }
    op_lda(RD8(OBJ->work_g[slot]));
    op_and(0x07);
    op_tay();
    op_lda(rd8((uint16_t)(StartAtOffsetByWorkG1020Lists + cpu.y)));
    WR8(OBJ->work_f[slot], cpu.a);
    op_lda(0xDC);
    WR8(OBJ->y_lo[slot], cpu.a);
    op_tya();
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StartAtOffsetByWorkG1020Offsets + cpu.y)));
    op_clc();
    op_adc(RD8(OBJ->x_lo[slot]));
    WR8(OBJ->x_lo[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartAtOffsetByWorkG1020Offsets + 1 + cpu.y)));
    op_adc(RD8(OBJ->x_hi[slot]));
    WR8(OBJ->x_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartAtOffsetByWorkG1020Steps + cpu.y)));
    WR8(OBJ->work_i[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartAtOffsetByWorkG1020Steps + 1 + cpu.y)));
    WR8(OBJ->work_j[slot], cpu.a);
    /* falls into $D8AA */
    run_routine(0xD8AA);
}

void abi_StartAtOffsetByWorkG1020(void)
{
    StartAtOffsetByWorkG1020(cpu.x);
}

/*
 * @routine 1020:0BD DriftUpWavingUntilTile1020
 * @run 71:D8BD
 * WHAT IT DOES: With OBJ_WORK_H 0, clears the object when the terrain tile $10 below it is not 0 (TerrainTileRead
 * through StageVec8006_050D, Y high byte 0 only); with OBJ_WORK_H bit 0 set and its Y above $58, clears OBJ_WORK_H
 * and sets sprite flip $80. Clears it when its Y is negative or its X high byte is not 0 with the low byte $30 to
 * $CF. Else plays its frame list (StepListByWorkF1020), moves by an X speed of $FEC0 and with the scroll
 * (MoveWithScrollY1020), then by an X speed of $20 times the sine of OBJ_WORK_D and a Y speed of $FE40, and adds
 * OBJ_WORK_I-J to the angle OBJ_WORK_D-E (Stage 0A's overlay).
 * HOW: A tile read and AND #$FF, compares of the Y and X bytes, ClearObject, two calls, ApplyVelocityX,
 * ScaleBySine, ApplyVelocity, a 16-bit add.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void DriftUpWavingUntilTile1020(void)
{
    op_lda(RD8(OBJ->work_h[cpu.x]));
    if (flag_z()) {
        op_lda(RD8(OBJ->x_lo[cpu.x]));
        WR8(ZP->temp00, cpu.a);
        WR8(ZP->temp01, 0);
        op_lda(RD8(OBJ->y_lo[cpu.x]));
        op_clc();
        op_adc(0x10);
        WR8(ZP->temp02, cpu.a);
        op_cla();
        op_adc(RD8(OBJ->y_hi[cpu.x]));
        WR8(ZP->temp01, cpu.a);
        if (flag_z()) {
            call_routine(0xD8DC, 0x8006);
            op_and(0xFF);
            if (!flag_z()) {
                ClearObject(cpu.x);
                return;
            }
        }
    }
    op_lda(RD8(OBJ->work_h[cpu.x]));
    op_and(0x01);
    if (!flag_z()) {
        op_lda(RD8(OBJ->y_hi[cpu.x]));
        if (flag_z()) {
            op_lda(RD8(OBJ->y_lo[cpu.x]));
            op_cmp(0x58);
            if (!flag_c()) {
                WR8(OBJ->work_h[cpu.x], 0);
                op_lda(0x80);
                WR8(OBJ->sprite_flip[cpu.x], cpu.a);
            }
        }
    }
    op_lda(RD8(OBJ->y_hi[cpu.x]));
    if (!flag_n()) {
        op_lda(RD8(OBJ->x_hi[cpu.x]));
        if (flag_z()) {
            goto at_D916;
        }
        op_lda(RD8(OBJ->x_lo[cpu.x]));
        op_cmp(0xD0);
        if (flag_c()) {
            goto at_D916;
        }
        op_cmp(0x30);
        if (!flag_c()) {
            goto at_D916;
        }
    }
    ClearObject(cpu.x);
    return;
at_D916:
    call_routine(0xD919, 0xD8AA);
    op_lda(0xC0);
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(0xFE);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    jsr_push(0xD926);
    axis_move_exit_shim(ApplyVelocityX(cpu.x));
    jsr_pop();
    call_routine(0xD929, 0xDA3E);
    op_lda(0x20);
    WR8(ZP->temp00, cpu.a);
    op_lda(0x00);
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    jsr_push(0xD937);
    scale_exit_shim(ScaleBySine(cpu.a));
    jsr_pop();
    op_lda(RD8(ZP->product.hi));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(RD8(ZP->product.mid));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(0xFE);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(0x40);
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    jsr_push(0xD94E);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->work_e[cpu.x]));
    op_clc();
    op_adc(RD8(OBJ->work_i[cpu.x]));
    WR8(OBJ->work_e[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_adc(RD8(OBJ->work_j[cpu.x]));
    WR8(OBJ->work_d[cpu.x], cpu.a);
}

void abi_DriftUpWavingUntilTile1020(void)
{
    DriftUpWavingUntilTile1020();
}
