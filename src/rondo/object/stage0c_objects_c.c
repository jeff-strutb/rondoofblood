/*
 * Routines of Stage 0C's overlays: the stage's frame and camera steps, the end-of-stage tally, object states, their jump tables and the pieces they fall or branch into.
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
#include "stage0c_objects_c.h"

ColumnsEnd PlayerAndCameraFrame(void);   /* object/camera.c */
enum { PLAYER_PUSH_BYTES = 7 };   /* X as PlayerAndCameraFrame leaves it (camera.c) */

/*
 * @routine 12CD:00C StageVec800C_12CD
 * @run 6B:800C
 * WHAT IT DOES: Goes to ProbeBoxes12D0.
 * HOW: JMP.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StageVec800C_12CD(void)
{
    run_routine(0x98BD);
}

void abi_StageVec800C_12CD(void)
{
    StageVec800C_12CD();
}

/*
 * @routine 12CD:00F StageVec800F_12CD
 * @run 6B:800F
 * WHAT IT DOES: Goes to ProbeBoxesFlagged12D0.
 * HOW: JMP.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StageVec800F_12CD(void)
{
    run_routine(0x991D);
}

void abi_StageVec800F_12CD(void)
{
    StageVec800F_12CD();
}

/*
 * @routine 12CD:0BF StageCameraStep12CD
 * @run 6B:80BF
 * WHAT IT DOES: The camera's frame with the overlay's bank 7 mapped, as StageCameraStep (Stage 0C's overlay).
 * HOW: MapOverlayBank7, then the tail JMP to CameraStep12D5.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StageCameraStep12CD(void)
{
    call_routine(0x80C2, 0x80B7);
    run_routine(0xA416);
}

void abi_StageCameraStep12CD(void)
{
    StageCameraStep12CD();
}

/*
 * @routine 12CD:0C5 StageScrollSpeedsOff12CD
 * @run 6B:80C5
 * WHAT IT DOES: Stops the layers' scroll: maps the overlay's bank 7 and runs its ClearScrollSpeedsC, as
 * StageScrollSpeedsOff (Stage 0C's overlay).
 * HOW: MapOverlayBank7, then the tail JMP to ClearScrollSpeedsC.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StageScrollSpeedsOff12CD(void)
{
    call_routine(0x80C8, 0x80B7);
    run_routine(0xA3F0);
}

void abi_StageScrollSpeedsOff12CD(void)
{
    StageScrollSpeedsOff12CD();
}

/*
 * @routine 12CD:1BA StageSubStepPlay12CD
 * @run 6B:81BA
 * WHAT IT DOES: The stage's play sub-step, one frame, as StageSubStepPlay: the demo's pad, the fade's countdown and
 * the pause (paused, StagePausedStep instead); the wave counter, the player's slow timer (script 9 in slot 7 at its
 * end, the scroll steps cleared and the player run on even counts only while it runs), the player's frame and,
 * unless a sub-step is asked for, the player and camera, StageCameraStep12CD and the player's objects (or the walk
 * to the middle while zField8E's bit 7 is set), the scroll and objects, the hit tests, the stage's frame and the
 * player's move; last the handler for zSubStep (cleared) from a table (Stage 0C's overlay).
 * HOW: JSRs in turn; BBR0 of zPaused; the slow timer's 16-bit count down; TST #1 of its low byte; zSubStep doubled
 * indexes a word table jumped through.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StageSubStepPlay12CDSteps = 0x822D,   /* the handler for each zSubStep, a word each: $823B, $823C, $823D, $8260, $82A2, $82AD, $82BA */
};

void StageSubStepPlay12CD(void)
{
    call_routine(0x81BD, 0x80E8);
    call_routine(0x81C0, 0x8178);
    call_routine(0x81C3, 0x81A2);
    if (!((RD8(ZP->paused) & 0x01) == 0)) {
        run_routine(0x8EEA);
        return;
    }
    RMW8(ZP->wave_counter, v, f_inc(v));
    op_lda(RD8(PVARS->slow_timer_lo));
    op_ora(RD8(PVARS->slow_timer_hi));
    if (!flag_z()) {
        RMW8(PVARS->slow_timer_lo, v, f_dec(v));
        if (flag_z()) {
            RMW8(PVARS->slow_timer_hi, v, f_dec(v));
            if (flag_z()) {
                op_lda(0x09);
                op_ldx(0x07);
                jsr_push(0x81E4);
                script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
                jsr_pop();
            }
        }
        WR8(SCROLLE->step_x_hi[0x00], 0);
        WR8(SCROLLE->step_x_lo[0x00], 0);
        WR8(SCROLLE->step_y_hi[0x00], 0);
        WR8(SCROLLE->step_y_lo[0x00], 0);
        op_tst(0x01, RD8(PVARS->slow_timer_lo));
        if (!flag_z()) {
            goto at_8200;
        }
    }
    call_routine(0x81F9, 0x80AB);
    op_lda(RD8(ZP->sub_step));
    if (!flag_z()) {
        goto at_8224;
    }
    jsr_push(0x8200);
    columns_exit_shim(PlayerAndCameraFrame());
    cpu.x = PLAYER_PUSH_BYTES;
    abi_nz(0);
    abi_flag(P_C, true);
    jsr_pop();
at_8200:
    op_lda(RD8(ZP->field8e));
    if (flag_n()) {
        call_routine(0x8207, 0x872C);
    } else {
        jsr_push(0x820C);
        StageCameraStep12CD();
        jsr_pop();
        op_tst(0x01, RD8(PVARS->slow_timer_lo));
        if (flag_z()) {
            call_routine(0x8215, 0x80B1);
        }
    }
    call_routine(0x8218, 0x8A4F);
    call_routine(0x821B, 0x970A);
    call_routine(0x821E, 0x8B6D);
    call_routine(0x8221, 0x80A0);
    call_routine(0x8224, 0xA027);
at_8224:
    op_lda(RD8(ZP->sub_step));
    WR8(ZP->sub_step, 0);
    cpu.a = f_asl(cpu.a);
    op_tax();
    run_routine(op_jmp_ptr((uint16_t)(StageSubStepPlay12CDSteps + cpu.x)));
}

void abi_StageSubStepPlay12CD(void)
{
    StageSubStepPlay12CD();
}

/*
 * @routine 12CD:513 StageSectionHandover12CD
 * @run 6B:8513
 * WHAT IT DOES: The stage's fifth sub-step: scrolls on, moving the player with the camera, until ScrollXLo reaches
 * 0; then moves to the next section, plays its music change, reloads the scroll tables, loads the section's entry
 * and starts the next sub-step's run (Stage 0C's overlay).
 * HOW: Table reads by zField8C, TAI fills from KernelZeros and calls of the overlay's set-up.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StageSectionHandover12CDScroll = 0x843C,   /* the scroll speed high byte for each of the two directions */
    StageSectionHandover12CDPlayer = 0x843E,   /* what the player's X gains each frame, by direction */
};

void StageSectionHandover12CD(void)
{
    op_lda(RD8(ZP->field8c));
    cpu.a = f_dec(cpu.a);
    op_and(0x01);
    op_tay();
    op_lda(rd8((uint16_t)(StageSectionHandover12CDScroll + cpu.y)));
    WR8(SCROLLE->step_x_hi[0x00], cpu.a);
    WR8(SCROLLE->step_x_lo[0x00], 0);
    op_lda(RD8(OBJ->x_lo[0x00]));
    op_clc();
    op_adc(rd8((uint16_t)(StageSectionHandover12CDPlayer + cpu.y)));
    WR8(OBJ->x_lo[0x00], cpu.a);
    jsr_push(0x852F);
    StageCameraStep12CD();
    jsr_pop();
    call_routine(0x8532, 0x8A4F);
    op_lda(RD8(SCROLL->x_lo[0x00]));
    if (!flag_z()) {
        return;
    }
    op_lda(RD8(ZP->field8c));
    op_cmp(0x07);
    if (!flag_c()) {
        call_routine(0x8541, 0x866A);
        WR8(ZP->field86, cpu.a);
    } else {
        RMW8(ZP->field83, v, f_inc(v));
        op_lda(RD8(ZP->stage));
        op_cmp(0x83);
        if (!flag_z()) {
            op_cmp(0x89);
            if (!flag_z()) {
                op_cmp(0x0C);
                if (!flag_z()) {
                    op_cmp(0x8C);
                    if (flag_z()) {
                        goto at_8574;
                    }
                    op_cmp(0x8E);
                    if (flag_z()) {
                        goto at_857B;
                    }
                    RMW8(ZP->field8e, v, v | 0x10);
                    op_lda(0xFE);
                    {
                        uint8_t command;

                        jsr_push(0x8564);
                        command = cpu.a;
                        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                        jsr_pop();
                    }
                    goto at_857B;
                }
                op_lda(RD8(ZP->field92));
                op_cmp(0x04);
                if (!flag_z()) {
                    op_lda(0x1C);
                    op_clc();
                    op_adc(RD8(ZP->character));
                    {
                        AdpcmLoadRun run;

                        jsr_push(0x8574);
                        run = AdpcmLoad(cpu.a);
                        adpcm_load_exit_shim(&run);
                        jsr_pop();
                    }
                }
at_8574:
                op_lda(0x5B);
                WR8(ZP->fade_sound, cpu.a);
                {
                    uint8_t command;

                    jsr_push(0x857B);
                    command = cpu.a;
                    sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                    jsr_pop();
                }
            }
        }
    }
at_857B:
    RMW8(ZP->field8e, v, v | 0x02);
    op_lda(RD8(ZP->field8c));
    op_cmp(0x07);
    if (!flag_c()) {
        call_routine(0x8586, 0x88B1);
    }
    call_routine(0x8589, 0x8882);
    op_tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0x00]), 0x0030);
    op_tai(KernelZeros, Scroll3E66, 0x0088);
    op_lda(RD8(ZP->field8e));
    op_pha();
    call_routine(0x859D, 0x8952);
    op_pla();
    WR8(ZP->field8e, cpu.a);
    op_lda(RD8(ZP->raster_effect));
    op_cmp(0x0E);
    if (!flag_z()) {
        op_cmp(0x0F);
        if (!flag_z()) {
            goto at_85AF;
        }
    }
    call_routine(0x85AD, 0x88FB);
    goto at_85C3;
at_85AF:
    op_lda(RD8(SCROLLLIM->camera_mode));
    op_cmp(0x0D);
    if (!flag_z()) {
        op_cmp(0x11);
        if (!flag_z()) {
            goto at_85C3;
        }
    }
    call_routine(0x85BD, 0x80B7);
    call_routine(0x85C0, 0xACD5);
    call_routine(0x85C3, 0x8952);
at_85C3:
    RMW8(ZP->field8e, v, v & 0xFD);
    op_lda(RD8(ZP->field8c));
    op_cmp(0x09);
    if (!flag_c()) {
        op_cmp(0x07);
        if (flag_c()) {
            goto at_85D2;
        }
    }
    call_routine(0x85D2, 0x8A5F);
at_85D2:
    WR8(ZP->field8c, 0);
    WR8(ZP->paused, 0);
    op_lda(0x01);
    WR8(ZP->game_sub_mode, cpu.a);
}

void abi_StageSectionHandover12CD(void)
{
    StageSectionHandover12CD();
}

/*
 * @routine 12CD:7A1 StageDeathByStep12CD
 * @run 6B:87A1
 * WHAT IT DOES: A frame of the sub-mode whose step is zField80, as StageDeathByStep: but for step 3 the camera and
 * objects run with TimeSlowMode 3 and their hit tests, then TimeSlowMode 0; then the step's handler from a table
 * (Stage 0C's overlay).
 * HOW: INC zWaveCounter, StepStageFrameLong; a compare with 3; StageCameraStep12CD, StepScrollAndRunObjects,
 * HitTestAllObjectsLong; MapOverlayBanks5And6; zField80 doubled indexes a word table jumped through.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StageDeathByStep12CDSteps = 0x87C7,   /* the handler for each zField80, a word each: $87D5, $87DE, $87F3, $8823, $882B, $8802, $8819 */
};

void StageDeathByStep12CD(void)
{
    RMW8(ZP->wave_counter, v, f_inc(v));
    call_routine(0x87A6, 0x8B6D);
    op_lda(RD8(ZP->field80));
    op_cmp(0x03);
    if (!flag_z()) {
        op_lda(0x03);
        WR8(PVARS->time_slow_mode, cpu.a);
        jsr_push(0x87B4);
        StageCameraStep12CD();
        jsr_pop();
        call_routine(0x87B7, 0x8A4F);
        call_routine(0x87BA, 0x970A);
        WR8(PVARS->time_slow_mode, 0);
    }
    call_routine(0x87C0, 0x80A0);
    op_lda(RD8(ZP->field80));
    cpu.a = f_asl(cpu.a);
    op_tax();
    run_routine(op_jmp_ptr((uint16_t)(StageDeathByStep12CDSteps + cpu.x)));
}

void abi_StageDeathByStep12CD(void)
{
    StageDeathByStep12CD();
}

/*
 * @routine 12CE:483 GaugeCheckAndStep12CE
 * @run 6B:8C83
 * @stop 8CC4
 * WHAT IT DOES: With BossGaugeEnding (slot 85's OBJ_WORK_D) not 0 goes to BossGaugeFlash; else moves the boss gauge
 * one step toward slot $10's health: down (cell masked, BossGaugeShown one less) or up (BossGaugeShown one more,
 * cell ORed in). A negative health is held at 0 for one step of itself and put back; once the gauge shows 0, that
 * negative value goes into BossGaugeEnding (Stage 0C's overlay).
 * HOW: LDA and a jump; compare with BossGaugeShown; SetGaugeAddress with AndVramDataLong ($0F, $FF) or
 * OrVramDataLong ($F0, 0); PHA, STZ, a BSR to itself, PLA.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void GaugeCheckAndStep12CE(void)
{
    op_lda(RD8(OBJ->work_d[0x55]));
    if (!flag_z()) {
        run_routine(0x8D25);
        return;
    }
    op_lda(RD8(OBJ->health[0x10]));
    if (!flag_n()) {
        op_cmp(RD8(LEVEL->field2742));
        if (flag_z()) {
            goto at_8CC3;
        }
        if (flag_c()) {
            goto at_8CB7;
        }
        call_routine(0x8C99, 0x8CC4);
        op_ldx(0x0F);
        op_ldy(0xFF);
        call_routine(0x8CA0, 0x96A4);
        RMW8(LEVEL->field2742, v, f_dec(v));
        return;
    }
    op_pha();
    WR8(OBJ->health[0x10], 0);
    jsr_push(0x8CAA);
    GaugeCheckAndStep12CE();
    jsr_pop();
    op_pla();
    WR8(OBJ->health[0x10], cpu.a);
    op_ldy(RD8(LEVEL->field2742));
    if (!flag_z()) {
        goto at_8CC3;
    }
    WR8(OBJ->work_d[0x55], cpu.a);
    return;
at_8CB7:
    RMW8(LEVEL->field2742, v, f_inc(v));
    call_routine(0x8CBC, 0x8CC4);
    op_ldx(0xF0);
    op_ldy(0x00);
    call_routine(0x8CC3, 0x96B3);
at_8CC3:
    ;
}

void abi_GaugeCheckAndStep12CE(void)
{
    GaugeCheckAndStep12CE();
}

/*
 * @routine 12CE:564 BossFlashMaskCell12CE
 * @run 6B:8D64
 * WHAT IT DOES: Masks one cell of VRAM, $40 words, with random bits and a pattern picked by the flash's step, as
 * BossFlashMaskCell (Stage 0C's overlay).
 * HOW: SetVramAddressesLong from X and Y; for each word NextRandom ORed with zRandom2, zRandom1 and the pattern by
 * BossFlashStep's low three bits is both masks of AndVramDataLong, X kept on the stack.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    BossFlashMaskCell12CEMasks = 0x8D1D,   /* the mask pattern for each value of BossFlashStep's low three bits */
};

void BossFlashMaskCell12CE(void)
{
    call_routine(0x8D67, 0x968F);
    op_ldx(0x40);
    do {
        op_lda(RD8(OBJ->work_f[0x55]));
        op_and(0x07);
        op_tay();
        jsr_push(0x8D72);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_ora(RD8(ZP->random2));
        op_ora(RD8(ZP->random1));
        op_ora(rd8((uint16_t)(BossFlashMaskCell12CEMasks + cpu.y)));
        op_phx();
        op_tax();
        op_tay();
        call_routine(0x8D7F, 0x96A4);
        op_plx();
        op_dex();
    } while (!flag_z());
}

void abi_BossFlashMaskCell12CE(void)
{
    BossFlashMaskCell12CE();
}

/*
 * @routine 12CF:33F StageSubModeTally12CF
 * @run 6B:933F
 * WHAT IT DOES: The tally's frame: the wave counter, the stage's frame, the scroll and objects, then the tally's
 * step zField80 names from a table of eight: TallyStart12CF, TallyBoard12CF, TallyReveal12CF, TallyPause12CF,
 * TallyCount12CF, TallyWaitPress12CF, TallyStockBonus12CF, TallyEnd12CF (Stage 0C's overlay).
 * HOW: INC zWaveCounter; StepStageFrameLong, StepScrollAndRunObjects; zField80 doubled indexes a word table jumped
 * through.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StageSubModeTally12CFSteps = 0x934E,   /* the tally step for each zField80, a word each: $935E, $938B, $9403, $9513, $951E, $9573, $9587, $95AA */
};

void StageSubModeTally12CF(void)
{
    RMW8(ZP->wave_counter, v, f_inc(v));
    call_routine(0x9344, 0x8B6D);
    call_routine(0x9347, 0x8A4F);
    op_lda(RD8(ZP->field80));
    cpu.a = f_asl(cpu.a);
    op_tax();
    run_routine(op_jmp_ptr((uint16_t)(StageSubModeTally12CFSteps + cpu.x)));
}

void abi_StageSubModeTally12CF(void)
{
    StageSubModeTally12CF();
}

/*
 * @routine 12CF:35E TallyStart12CF
 * @run 6B:935E
 * WHAT IT DOES: The tally's first step: after TallyWait12CF, with zStage $10 goes to TallyStartStage10_12CF; else
 * stops the sound, plays sound $5D and runs on into TallyNext12CF (Stage 0C's overlay).
 * HOW: TallyWait12CF; a compare of zStage; StopSound and SoundCommand; the fall into TallyNext12CF.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: as TallyWait12CF when it ends the step; else as
 * TallyNext12CF.
 */
void TallyStart12CF(void)
{
    jsr_push(0x9361);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    op_lda(RD8(ZP->stage));
    op_cmp(0x10);
    if (flag_z()) {
        TallyStartStage10_12CF();
        return;
    }
    {
        uint8_t command;

        jsr_push(0x936A);
        cpu.a = 0xFF;
        abi_nz(0xFF);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    op_lda(0x5D);
    {
        uint8_t command;

        jsr_push(0x936F);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    /* falls into $936F */
    TallyNext12CF();
}

void abi_TallyStart12CF(void)
{
    TallyStart12CF();
}

/*
 * @routine 12CF:36F TallyNext12CF
 * @run 6B:936F
 * WHAT IT DOES: Moves the tally on to its next step (Stage 0C's overlay).
 * HOW: INC zField80.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyNext12CF(void)
{
    RMW8(ZP->field80, v, f_inc(v));
}

void abi_TallyNext12CF(void)
{
    TallyNext12CF();
}

/*
 * @routine 12CF:372 TallyStartStage10_12CF
 * @run 6B:9372
 * WHAT IT DOES: TallyStart12CF's path for zStage $10: stops the sound, plays sound $5E, moves the tally on a step
 * and takes one off slot 0's OBJ_WORK_E, so the next wait runs from $FF (Stage 0C's overlay).
 * HOW: StopSound, SoundCommand, INC zField80, DEC OBJ_WORK_E.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its
 * last instruction or call left them.
 */
void TallyStartStage10_12CF(void)
{
    {
        uint8_t command;

        jsr_push(0x9375);
        cpu.a = 0xFF;
        abi_nz(0xFF);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    op_lda(0x5E);
    {
        uint8_t command;

        jsr_push(0x937A);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    RMW8(ZP->field80, v, f_inc(v));
    RMW8(OBJ->work_e[0x00], v, f_dec(v));
}

void abi_TallyStartStage10_12CF(void)
{
    TallyStartStage10_12CF();
}

/*
 * @routine 12CF:380 TallyResetStage10_12CF
 * @run 6B:9380
 * WHAT IT DOES: TallyBoard12CF's path for zStage $10: after TallyWait12CF sets bit 2 of zModeEvents (ModeStage's
 * request for the stage's clear with the score saved), takes one off slot 0's OBJ_WORK_E and goes to ResetGameState
 * (Stage 0C's overlay).
 * HOW: TallyWait12CF; SMB2; DEC; the tail JMP to VecResetGameState.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as ResetGameState.
 */
void TallyResetStage10_12CF(void)
{
    jsr_push(0x9383);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    RMW8(ZP->mode_events, v, v | 0x04);
    RMW8(OBJ->work_e[0x00], v, f_dec(v));
    ResetGameState(wait_regs_live_shim());
    reset_game_state_exit_shim();
}

void abi_TallyResetStage10_12CF(void)
{
    TallyResetStage10_12CF();
}

/*
 * @routine 12CF:38B TallyBoard12CF
 * @run 6B:938B
 * WHAT IT DOES: The tally's board: with zStage $10 goes to TallyResetStage10_12CF; else script $16 in slot 0, the
 * stage's spawn rows 5 to 7, the hearts kept in BossGaugeEnding, the full-health mark at $2ABB set to $18 when
 * zPlayerHealth is $5C, three blocks of VRAM words cleared (ClearVramBlocks12CF: $0E at $5000, $0C at $5400, $0A at
 * $5D80), the board's 62 cells copied into StageMaskBuffer; TallyNext12CF, then runs on into TallyDigits12CF (Stage
 * 0C's overlay).
 * HOW: StartScriptSlot0Kind1; SpawnStageObjectLong for X 5, 6, 7; stores; ClearVramBlocks12CF three times; a copy
 * loop of $3E bytes; TallyNext12CF; the fall into TallyDigits12CF.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    TallyBoard12CFCells = 0x9613,   /* the board's 62 cells as they start: a glyph number in the low six bits (0 an empty cell), the shade bits 0 */
};

void TallyBoard12CF(void)
{
    op_lda(RD8(ZP->stage));
    op_cmp(0x10);
    if (flag_z()) {
        TallyResetStage10_12CF();
        return;
    }
    op_lda(0x16);
    jsr_push(0x9396);
    script_slot_exit_shim(StartScriptSlot0Kind1(cpu.a));
    cpu.x = 0;
    jsr_pop();
    op_ldx(0x05);
    call_routine(0x939B, 0x96C2);
    op_inx();
    call_routine(0x939F, 0x96C2);
    op_inx();
    call_routine(0x93A3, 0x96C2);
    op_lda(RD8(ZP->field94));
    WR8(OBJ->work_d[0x55], cpu.a);
    op_lda(RD8(ZP->player_health));
    op_cmp(0x5C);
    if (flag_z()) {
        op_lda(0x18);
        WR8(OBJ->frame[0x53], cpu.a);
    }
    op_clx();
    op_ldy(0x50);
    op_lda(0x0E);
    jsr_push(0x93BB);
    ClearVramBlocks12CF();
    jsr_pop();
    op_clx();
    op_ldy(0x54);
    op_lda(0x0C);
    jsr_push(0x93C3);
    ClearVramBlocks12CF();
    jsr_pop();
    op_ldx(0x80);
    op_ldy(0x5D);
    op_lda(0x0A);
    jsr_push(0x93CC);
    ClearVramBlocks12CF();
    jsr_pop();
    op_clx();
    do {
        op_lda(rd8((uint16_t)(TallyBoard12CFCells + cpu.x)));
        WR8(STAGEWORK->mask_buffer[cpu.x], cpu.a);
        op_inx();
        op_cpx(0x3E);
    } while (!flag_z());
    jsr_push(0x93DB);
    TallyNext12CF();
    jsr_pop();
    /* falls into $93DB */
    TallyDigits12CF();
}

void abi_TallyBoard12CF(void)
{
    TallyBoard12CF();
}

/*
 * @routine 12CF:3DB TallyDigits12CF
 * @run 6B:93DB
 * WHAT IT DOES: Puts the health and hearts on the board as digits: zPlayerHealth's tens and units (SplitTens12CF)
 * in StageMaskBuffer cells $11 and $12, zField94's two BCD digits in cells $21 and $22, each one more than the
 * digit; a leading zero is left out (Stage 0C's overlay).
 * HOW: SplitTens12CF; INX/INC and compares with 1; shifts and a mask of zField94; stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyDigits12CF(void)
{
    op_lda(RD8(ZP->player_health));
    jsr_push(0x93E0);
    SplitTens12CF();
    jsr_pop();
    op_inx();
    op_cpx(0x01);
    if (!flag_z()) {
        WR8(STAGEWORK->mask_buffer[17], cpu.x);
    }
    cpu.a = f_inc(cpu.a);
    WR8(STAGEWORK->mask_buffer[18], cpu.a);
    op_lda(RD8(ZP->field94));
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_inc(cpu.a);
    op_cmp(0x01);
    if (!flag_z()) {
        WR8(STAGEWORK->mask_buffer[33], cpu.a);
    }
    op_lda(RD8(ZP->field94));
    op_and(0x0F);
    cpu.a = f_inc(cpu.a);
    WR8(STAGEWORK->mask_buffer[34], cpu.a);
}

void abi_TallyDigits12CF(void)
{
    TallyDigits12CF();
}

/*
 * @routine 12CF:403 TallyReveal12CF
 * @run 6B:9403
 * WHAT IT DOES: The board's reveal, under the stage's banks: once all 62 cells of StageMaskBuffer are 0, slot 0's
 * OBJ_WORK_E $40 and TallyNext12CF. Else a random cell not yet 0 is stepped a shade ($40, cleared when it carries)
 * and drawn: cells 0 to 9 as a 16-word glyph from the picture at $C034 at the VRAM rows from $5D80
 * (SetVramWriteAddress12CF), the others by TallyCell12CF (Stage 0C's overlay).
 * HOW: MapStageBanksLong; a loop down X; NextRandom masked to $3F until it gives a live cell below $3E; shifts into
 * zTemp08-09, the glyph's address in zTemp10-11; a loop of 16 words with SXY to VDC_DATA.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void TallyReveal12CF(void)
{
    call_routine(0x9406, 0x965B);
    op_ldx(0x3D);
    do {
        op_lda(RD8(STAGEWORK->mask_buffer[cpu.x]));
        if (!flag_z()) {
            goto at_9418;
        }
        op_dex();
    } while (!flag_n());
    op_lda(0x40);
    WR8(OBJ->work_e[0x00], cpu.a);
    TallyNext12CF();
    return;
at_9418:
    jsr_push(0x941B);
    random_exit_shim(NextRandom());
    jsr_pop();
    op_and(0x3F);
    op_cmp(0x3E);
    if (flag_c()) {
        goto at_9418;
    }
    op_tax();
    op_lda(RD8(STAGEWORK->mask_buffer[cpu.x]));
    if (flag_z()) {
        goto at_9418;
    }
    WR8(ZP->temp00, cpu.a);
    op_adc(0x40);
    WR8(STAGEWORK->mask_buffer[cpu.x], cpu.a);
    if (flag_c()) {
        WR8(STAGEWORK->mask_buffer[cpu.x], 0);
    }
    op_txa();
    op_and(0x3F);
    op_cmp(0x0A);
    if (flag_c()) {
        TallyCell12CF();
        return;
    }
    WR8(ZP->temp08, 0);
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    WR8(ZP->temp09, cpu.a);
    op_lda(RD8(ZP->temp00));
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_and(0x30);
    op_clc();
    op_adc(0x80);
    op_clc();
    op_adc(RD8(ZP->temp08));
    op_tax();
    op_lda(0x5D);
    op_adc(RD8(ZP->temp09));
    op_tay();
    op_lda(RD8(ZP->temp00));
    cpu.a = f_dec(cpu.a);
    op_and(0x3F);
    WR8(ZP->temp08, 0);
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    WR8(ZP->temp09, cpu.a);
    op_lda(0x34);
    op_clc();
    op_adc(RD8(ZP->temp08));
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC0);
    op_adc(RD8(ZP->temp09));
    WR8(ZP->temp11, cpu.a);
    jsr_push(0x9478);
    SetVramWriteAddress12CF();
    jsr_pop();
    op_cly();
    op_ldx(0x10);
    do {
        op_sxy();
        op_lda(RD8_PTR_Y(ZP->temp10, cpu.y));
        WR8(VDC->data_lo, cpu.a);
        op_sxy();
        op_lda(RD8_PTR_Y(ZP->temp10, cpu.y));
        WR8(VDC->data_hi, cpu.a);
        op_iny();
        op_inx();
        op_cpy(0x10);
    } while (!flag_z());
}

void abi_TallyReveal12CF(void)
{
    TallyReveal12CF();
}

/*
 * @routine 12CF:48E TallyCell12CF
 * @run 6B:948E
 * WHAT IT DOES: Draws one board cell from index $0A up: the cell's place gives the VRAM word (rows of eight from
 * $5008) and which of its bytes the cell fills; eight bytes of its glyph from the picture at $BF54 go into that
 * byte, the other byte written back as read (Stage 0C's overlay).
 * HOW: A subtract of $0A and shifts into zTemp01-02 and zTemp08-09, the glyph's address in zTemp10-11;
 * SetVramAddressesLong; BBS0 of zTemp01 picks the byte; a loop of eight reads and writes of VDC_DATA.
 * WAITS: no.
 * Entry: A as the caller set it; D as the caller left it. Exit: Y 8, Z and C set; A the last byte read or written;
 * X the VRAM address's low byte; zTemp01-02 and zTemp08-11 changed.
 */
void TallyCell12CF(void)
{
    op_sec();
    op_sbc(0x0A);
    op_tax();
    WR8(ZP->temp01, cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_and(0x1C);
    if (!((RD8(ZP->temp01) & 0x04) == 0)) {
        op_ora(0x20);
    }
    WR8(ZP->temp02, cpu.a);
    op_lda(RD8(ZP->temp01));
    op_and(0x03);
    op_ora(RD8(ZP->temp02));
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp08, 0);
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_lsr(v));
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    cpu.a = f_lsr(cpu.a);
    RMW8(ZP->temp08, v, f_ror(v));
    WR8(ZP->temp09, cpu.a);
    op_lda(RD8(ZP->temp00));
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_and(0x30);
    op_clc();
    op_adc(0x08);
    op_clc();
    op_adc(RD8(ZP->temp08));
    op_tax();
    op_lda(0x50);
    op_adc(RD8(ZP->temp09));
    op_tay();
    op_lda(RD8(ZP->temp00));
    cpu.a = f_dec(cpu.a);
    op_and(0x3F);
    WR8(ZP->temp09, 0);
    cpu.a = f_asl(cpu.a);
    RMW8(ZP->temp09, v, f_rol(v));
    cpu.a = f_asl(cpu.a);
    RMW8(ZP->temp09, v, f_rol(v));
    cpu.a = f_asl(cpu.a);
    RMW8(ZP->temp09, v, f_rol(v));
    WR8(ZP->temp08, cpu.a);
    op_lda(0x54);
    op_clc();
    op_adc(RD8(ZP->temp08));
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBF);
    op_adc(RD8(ZP->temp09));
    WR8(ZP->temp11, cpu.a);
    call_routine(0x94E7, 0x968F);
    op_cly();
    if (!((RD8(ZP->temp01) & 0x01) != 0)) {
        do {
            op_lda(RD8(VDC->data_lo));
            WR8(VDC->data_lo, cpu.a);
            op_lda(RD8(VDC->data_hi));
            op_lda(RD8_PTR_Y(ZP->temp10, cpu.y));
            WR8(VDC->data_hi, cpu.a);
            op_iny();
            op_cpy(0x08);
        } while (!flag_z());
        return;
    }
    do {
        op_lda(RD8(VDC->data_lo));
        op_lda(RD8_PTR_Y(ZP->temp10, cpu.y));
        WR8(VDC->data_lo, cpu.a);
        op_lda(RD8(VDC->data_hi));
        WR8(VDC->data_hi, cpu.a);
        op_iny();
        op_cpy(0x08);
    } while (!flag_z());
}

void abi_TallyCell12CF(void)
{
    TallyCell12CF();
}

/*
 * @routine 12CF:513 TallyPause12CF
 * @run 6B:9513
 * WHAT IT DOES: A pause of the tally: after TallyWait12CF, slot 0's OBJ_WORK_E $40 and TallyNext12CF (Stage 0C's
 * overlay).
 * HOW: TallyWait12CF; a store; the tail JMP to TallyNext12CF.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as TallyNext12CF, A $40.
 */
void TallyPause12CF(void)
{
    jsr_push(0x9516);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    op_lda(0x40);
    WR8(OBJ->work_e[0x00], cpu.a);
    TallyNext12CF();
}

void abi_TallyPause12CF(void)
{
    TallyPause12CF();
}

/*
 * @routine 12CF:51E TallyCount12CF
 * @run 6B:951E
 * WHAT IT DOES: The tally's count: while there is health, zPlayerHealth one less, redrawn (TallyHealth12CF), 1
 * point; then, after TallyWait12CF, while there are hearts zField94 one less in BCD, redrawn (TallyHearts12CF), $10
 * points. A carry from the score gives a life (StockUpWithSound12CF) and puts zStock in StageShownStock; the
 * score's rows are blended and sound 1 plays when zWaveCounter's low two bits are 0. With both at 0 the wait is $C0
 * and the tally goes on to TallyEnd12CF, or, with the full-health mark at $2ABB set, the wait is $40 and it goes on
 * to TallyWaitPress12CF (Stage 0C's overlay).
 * HOW: DEC zPlayerHealth or SED/SBC/CLD; AddScoreByte's carry; StockUpWithSound12CF by BSR;
 * BlendStageScoreRowsLong; SoundCommand; two INCs of zField80 (two DECs back with the mark) and TallyNext12CF.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void TallyCount12CF(void)
{
    op_lda(RD8(ZP->player_health));
    if (!flag_z()) {
        RMW8(ZP->player_health, v, f_dec(v));
        jsr_push(0x9527);
        TallyHealth12CF();
        jsr_pop();
        op_lda(0x01);
    } else {
        jsr_push(0x952E);
        if (TallyWait12CF()) {
            return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
        }
        jsr_pop();
        op_lda(RD8(ZP->field94));
        if (flag_z()) {
            goto at_9559;
        }
        op_sed();
        op_sec();
        op_sbc(0x01);
        WR8(ZP->field94, cpu.a);
        op_cld();
        jsr_push(0x953C);
        TallyHearts12CF();
        jsr_pop();
        op_lda(0x10);
    }
    jsr_push(0x9541);
    score_exit_shim(AddScoreByte(cpu.a));
    jsr_pop();
    if (flag_c()) {
        call_routine(0x9545, 0x9597);
        op_lda(RD8(ZP->stock));
        WR8(OBJ->work_g[0x56], cpu.a);
    }
    call_routine(0x954D, 0x91AC);
    op_lda(RD8(ZP->wave_counter));
    op_and(0x03);
    if (flag_z()) {
        op_lda(0x01);
        {
            uint8_t command;

            jsr_push(0x9558);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
            jsr_pop();
        }
    }
    return;
at_9559:
    op_lda(0xC0);
    WR8(OBJ->work_e[0x00], cpu.a);
    RMW8(ZP->field80, v, f_inc(v));
    RMW8(ZP->field80, v, f_inc(v));
    op_lda(RD8(OBJ->frame[0x53]));
    if (!flag_z()) {
        RMW8(ZP->field80, v, f_dec(v));
        RMW8(ZP->field80, v, f_dec(v));
        op_lda(0x40);
        WR8(OBJ->work_e[0x00], cpu.a);
    }
    TallyNext12CF();
}

void abi_TallyCount12CF(void)
{
    TallyCount12CF();
}

/*
 * @routine 12CF:573 TallyWaitPress12CF
 * @run 6B:9573
 * WHAT IT DOES: After TallyWait12CF sets bit 1 of zPaused and runs StagePausedStep; once that bit is clear, slot
 * 0's OBJ_WORK_E $20 and TallyNext12CF (Stage 0C's overlay).
 * HOW: TallyWait12CF; SMB1; StagePausedStep; BBR1 of zPaused; a store and the tail JMP to TallyNext12CF.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyWaitPress12CF(void)
{
    jsr_push(0x9576);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    RMW8(ZP->paused, v, v | 0x02);
    call_routine(0x957B, 0x8EEA);
    if (!((RD8(ZP->paused) & 0x02) == 0)) {
        return;
    }
    op_lda(0x20);
    WR8(OBJ->work_e[0x00], cpu.a);
    TallyNext12CF();
}

void abi_TallyWaitPress12CF(void)
{
    TallyWaitPress12CF();
}

/*
 * @routine 12CF:587 TallyStockBonus12CF
 * @run 6B:9587
 * WHAT IT DOES: The stock bonus: after TallyWait12CF, a life (StockUpWithSound12CF), the stock redrawn
 * (BlendStockRows), slot 0's OBJ_WORK_E $80 and TallyNext12CF (Stage 0C's overlay).
 * HOW: TallyWait12CF; StockUpWithSound12CF by BSR; BlendStockRows; a store; the tail JMP to TallyNext12CF.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyStockBonus12CF(void)
{
    jsr_push(0x958A);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    call_routine(0x958C, 0x9597);
    call_routine(0x958F, 0x9151);
    op_lda(0x80);
    WR8(OBJ->work_e[0x00], cpu.a);
    TallyNext12CF();
}

void abi_TallyStockBonus12CF(void)
{
    TallyStockBonus12CF();
}

/*
 * @routine 12CF:5AA TallyEnd12CF
 * @run 6B:95AA
 * WHAT IT DOES: The tally's end: after TallyWait12CF, zField94 back from the hearts TallyBoard12CF kept in
 * BossGaugeEnding, and zModeDone one up (Stage 0C's overlay).
 * HOW: TallyWait12CF; a copy; INC zModeDone.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else A the hearts, N and Z from
 * zModeDone's increment.
 */
void TallyEnd12CF(void)
{
    jsr_push(0x95AD);
    if (TallyWait12CF()) {
        return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
    }
    jsr_pop();
    op_lda(RD8(OBJ->work_d[0x55]));
    WR8(ZP->field94, cpu.a);
    RMW8(ZP->mode_done, v, f_inc(v));
}

void abi_TallyEnd12CF(void)
{
    TallyEnd12CF();
}

/*
 * @routine 12CF:5B5 TallyWait12CF
 * @run 6B:95B5
 * WHAT IT DOES: The tally steps' wait: while slot 0's OBJ_WORK_E is not 0 it takes one off and pulls its caller's
 * return address, so the caller's step ends there for this frame (Stage 0C's overlay).
 * HOW: LDA and BEQ of OBJ_WORK_E; DEC and two PLAs before the RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: true when it pulled its caller's return address. A and the flags as the
 * pulls left them; X and Y kept.
 */
bool TallyWait12CF(void)
{
    op_lda(RD8(OBJ->work_e[0x00]));
    if (flag_z()) {
        return false;
    }
    RMW8(OBJ->work_e[0x00], v, f_dec(v));
    op_pla();   /* the caller's return address, low byte */
    op_pla();   /* and high byte: the RTS below goes back to the caller's caller */
    return true;
}

void abi_TallyWait12CF(void)
{
    (void)TallyWait12CF();
}

/*
 * @routine 12CF:5C0 TallyHealth12CF
 * @run 6B:95C0
 * WHAT IT DOES: Redraws the board's health: the stage's banks mapped, the digits put in (TallyDigits12CF), the
 * units' cell $12 drawn (TallyDigitCell12CF); from 10 up the tens' cell $11 too, below 10 one block of VRAM words
 * at $5440 cleared (ClearVramBlocks12CF) (Stage 0C's overlay).
 * HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
 * a jump to ClearVramBlocks12CF.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyHealth12CF(void)
{
    call_routine(0x95C3, 0x965B);
    jsr_push(0x95C6);
    TallyDigits12CF();
    jsr_pop();
    op_ldx(0x12);
    jsr_push(0x95CA);
    TallyDigitCell12CF();
    jsr_pop();
    op_lda(RD8(ZP->player_health));
    op_cmp(0x0A);
    if (flag_c()) {
        op_ldx(0x11);
        TallyDigitCell12CF();
        return;
    }
    op_ldx(0x40);
    op_ldy(0x54);
    op_lda(0x01);
    ClearVramBlocks12CF();
}

void abi_TallyHealth12CF(void)
{
    TallyHealth12CF();
}

/*
 * @routine 12CF:5DD TallyHearts12CF
 * @run 6B:95DD
 * WHAT IT DOES: Redraws the board's hearts as TallyHealth12CF does the health: the units' cell $22, and from $10 up
 * (BCD) the tens' cell $21, below it one block of VRAM words at $5540 cleared (Stage 0C's overlay).
 * HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
 * a jump to ClearVramBlocks12CF.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TallyHearts12CF(void)
{
    call_routine(0x95E0, 0x965B);
    jsr_push(0x95E3);
    TallyDigits12CF();
    jsr_pop();
    op_ldx(0x22);
    jsr_push(0x95E7);
    TallyDigitCell12CF();
    jsr_pop();
    op_lda(RD8(ZP->field94));
    op_cmp(0x10);
    if (flag_c()) {
        op_ldx(0x21);
        TallyDigitCell12CF();
        return;
    }
    op_ldx(0x40);
    op_ldy(0x55);
    op_lda(0x01);
    ClearVramBlocks12CF();
}

void abi_TallyHearts12CF(void)
{
    TallyHearts12CF();
}

/*
 * @routine 12CF:5FA TallyDigitCell12CF
 * @run 6B:95FA
 * WHAT IT DOES: Draws board cell X at every shade from its value up: TallyCell12CF for the cell, then the cell
 * stepped by $40 until it carries (Stage 0C's overlay).
 * HOW: X kept on the stack across TallyCell12CF; an add of $40; a loop.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A the cell plus $40, C set, N and Z from it; X the
 * cell; Y 8.
 */
void TallyDigitCell12CF(void)
{
at_95FA:
    op_phx();
    op_lda(RD8(STAGEWORK->mask_buffer[cpu.x]));
    WR8(ZP->temp00, cpu.a);
    op_txa();
    jsr_push(0x9604);
    TallyCell12CF();
    jsr_pop();
    op_plx();
    op_lda(RD8(STAGEWORK->mask_buffer[cpu.x]));
    op_clc();
    op_adc(0x40);
    if (!flag_c()) {
        WR8(STAGEWORK->mask_buffer[cpu.x], cpu.a);
        goto at_95FA;
    }
}

void abi_TallyDigitCell12CF(void)
{
    TallyDigitCell12CF();
}

/*
 * @routine 12CF:671 ClearVramBlocks12CF
 * @run 6B:9671
 * WHAT IT DOES: Clears A blocks of $40 VRAM words from the address X (low) and Y (high) (Stage 0C's overlay).
 * HOW: The count in zTemp00; SetVramWriteAddress12CF; ST1 and ST2 of 0 in a loop of $40, the count down.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void ClearVramBlocks12CF(void)
{
    WR8(ZP->temp00, cpu.a);
    jsr_push(0x9676);
    SetVramWriteAddress12CF();
    jsr_pop();
    do {
        op_ldx(0x40);
        do {
            op_st1(0x00);
            op_st2(0x00);
            op_dex();
        } while (!flag_z());
        RMW8(ZP->temp00, v, f_dec(v));
    } while (!flag_z());
}

void abi_ClearVramBlocks12CF(void)
{
    ClearVramBlocks12CF();
}

/*
 * @routine 12CF:684 SplitTens12CF
 * @run 6B:9684
 * WHAT IT DOES: Splits A into tens and units by repeated subtraction of 10 (Stage 0C's overlay).
 * HOW: CLX; INX and SBC #10 until the borrow; ADC #10 and DEX.
 * WAITS: no.
 * Entry: A as the caller set it; D as the caller left it. Exit: X the tens, A the units, C set.
 */
void SplitTens12CF(void)
{
    op_clx();
    do {
        op_inx();
        op_sec();
        op_sbc(0x0A);
    } while (flag_c());
    op_adc(0x0A);
    op_dex();
}

void abi_SplitTens12CF(void)
{
    SplitTens12CF();
}

/*
 * @routine 12CF:698 SetVramWriteAddress12CF
 * @run 6B:9698
 * WHAT IT DOES: Sets the VDC's write address to X (low) and Y (high) and selects the data register, for
 * TallyReveal12CF and ClearVramBlocks12CF (Stage 0C's overlay).
 * HOW: SelectVramWriteAddress, X and Y to VDC_DATA, the tail JMP to SelectVramData.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void SetVramWriteAddress12CF(void)
{
    jsr_push(0x969B);
    SelectVramWriteAddress();
    cpu.a = STAGE_C_VDC_MAWR;
    jsr_pop();
    WR8(VDC->data_lo, cpu.x);
    WR8(VDC->data_hi, cpu.y);
    SelectVramData();
    cpu.a = STAGE_C_VDC_VRAM;
    abi_nz(STAGE_C_VDC_VRAM);
}

void abi_SetVramWriteAddress12CF(void)
{
    SetVramWriteAddress12CF();
}

/*
 * @routine 12D0:40F TileAddRowByColumnByte12D0
 * @run 6B:9C0F
 * WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column's table byte plus 1; goes on to add zTemp02
 * by it.
 * HOW: LDA, INC, TAY and a branch into TileAddRow12D0.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    TileAddRowByColumnByte12D0Add = 0x9C7A,   /* a byte for each column zTemp00 */
};

void TileAddRowByColumnByte12D0(void)
{
    op_ldy(RD8(ZP->temp00));
    op_lda(rd8((uint16_t)(TileAddRowByColumnByte12D0Add + cpu.y)));
    cpu.a = f_inc(cpu.a);
    op_tay();
    TileAddRow12D0();
}

void abi_TileAddRowByColumnByte12D0(void)
{
    TileAddRowByColumnByte12D0();
}

/*
 * @routine 12D0:418 TileIndexRowColumn12D0
 * @run 6B:9C18
 * WHAT IT DOES: A tile handler of Stage 0C's overlay: eight times zTemp02 plus the column's table byte plus 1 is
 * the index into TileRowFromIndex12D0's rows.
 * HOW: Shifts, an add, INC and a branch.
 * WAITS: no.
 * Entry: D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    TileIndexRowColumn12D0Add = 0x9C7A,   /* a byte for each column zTemp00 */
};

void TileIndexRowColumn12D0(void)
{
    op_lda(RD8(ZP->temp02));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_ldy(RD8(ZP->temp00));
    op_clc();
    op_adc(rd8((uint16_t)(TileIndexRowColumn12D0Add + cpu.y)));
    cpu.a = f_inc(cpu.a);
    run_routine(0x9C39);
}

void abi_TileIndexRowColumn12D0(void)
{
    TileIndexRowColumn12D0();
}

/*
 * @routine 12D0:426 TileAddRowAtColumn12D0
 * @run 6B:9C26
 * WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column zTemp00, then runs into TileAddRow12D0.
 * HOW: LDY.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void TileAddRowAtColumn12D0(void)
{
    op_ldy(RD8(ZP->temp00));
    /* falls into $9C28 */
    TileAddRow12D0();
}

void abi_TileAddRowAtColumn12D0(void)
{
    TileAddRowAtColumn12D0();
}

/*
 * @routine 12D0:428 TileAddRow12D0
 * @run 6B:9C28
 * WHAT IT DOES: zTemp02 plus the table byte at Y plus 1, stored by TileRowStore12D0 (Stage 0C's overlay).
 * HOW: LDA, an add, INC and a branch.
 * WAITS: no.
 * Entry: Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    TileAddRow12D0Add = 0x9C7A,   /* a byte for each column zTemp00 */
};

void TileAddRow12D0(void)
{
    op_lda(RD8(ZP->temp02));
    op_clc();
    op_adc(rd8((uint16_t)(TileAddRow12D0Add + cpu.y)));
    cpu.a = f_inc(cpu.a);
    run_routine(0x9C3D);
}

void abi_TileAddRow12D0(void)
{
    TileAddRow12D0();
}

/*
 * @routine 12DA:7D8 StartSlot16KindByField92_12DA
 * @run 70:AFD8
 * WHAT IT DOES: With zField92 4 sets slot 0's OBJ_WORK_E $80 and OBJ_WORK_F $10. Counts OBJ_WORK_D down; at zero
 * loads the ADPCM a table gives by zField92 (plus zCharacter; none for 0), plays sound $74, starts script $88 in
 * slot 5, script 0 as the sole slot 3, and the script a table gives in slot 8; sets zField8E's bit 2; clears slot
 * $10 and starts there, at this place, the kind a table gives by zField92; then state 5 with zField92 4 or more,
 * else the state on (Stage 0C's overlay).
 * HOW: DEC; table reads by zField92; AdpcmLoad, SoundCommand, StartScriptSlotKind1, StartSoleScriptSlot; an ORA;
 * ClearObjectInY and StartObjectAtPlace with Y $10.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StartSlot16KindByField92_12DAAdpcm = 0xB041,   /* for each zField92, the number zCharacter is added to for the ADPCM load ($1E, 0, $20, 0, 0, 0), 0 none */
    StartSlot16KindByField92_12DAKinds = 0xB047,   /* the kind started in slot $10 for each zField92 ($28, $2C, $31, $37, $BC) */
    StartSlot16KindByField92_12DAScripts = 0xB04C,   /* the script started in slot 8 for each zField92 ($A0 to $A3, $A1), 0 none */
};

void StartSlot16KindByField92_12DA(void)
{
    op_lda(RD8(ZP->field92));
    op_cmp(0x04);
    if (flag_z()) {
        op_lda(0x80);
        WR8(OBJ->work_e[0x00], cpu.a);
        op_lda(0x10);
        WR8(OBJ->work_f[0x00], cpu.a);
    }
    RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
    if (flag_z()) {
        op_ldy(RD8(ZP->field92));
        op_lda(rd8((uint16_t)(StartSlot16KindByField92_12DAAdpcm + cpu.y)));
        if (!flag_z()) {
            op_phx();
            op_clc();
            op_adc(RD8(ZP->character));
            {
                AdpcmLoadRun run;

                jsr_push(0xAFFB);
                run = AdpcmLoad(cpu.a);
                adpcm_load_exit_shim(&run);
                jsr_pop();
            }
            op_plx();
        }
        op_lda(0x74);
        {
            uint8_t command;

            jsr_push(0xB001);
            command = cpu.a;
            sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
            jsr_pop();
        }
        op_phx();
        op_lda(0x88);
        op_ldx(0x05);
        jsr_push(0xB009);
        script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
        jsr_pop();
        op_cla();
        op_ldx(0x03);
        jsr_push(0xB00F);
        sole_slot_exit_shim(StartSoleScriptSlot(cpu.a, cpu.x));
        jsr_pop();
        op_ldy(RD8(ZP->field92));
        op_lda(rd8((uint16_t)(StartSlot16KindByField92_12DAScripts + cpu.y)));
        if (!flag_z()) {
            op_ldx(0x08);
            jsr_push(0xB01B);
            script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
            jsr_pop();
        }
        op_plx();
        op_lda(RD8(ZP->field8e));
        op_ora(0x04);
        WR8(ZP->field8e, cpu.a);
        op_ldy(0x10);
        jsr_push(0xB027);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_phx();
        op_ldx(RD8(ZP->field92));
        op_lda(rd8((uint16_t)(StartSlot16KindByField92_12DAKinds + cpu.x)));
        op_plx();
        jsr_push(0xB031);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        op_lda(RD8(ZP->field92));
        op_cmp(0x04);
        if (flag_c()) {
            op_lda(0x05);
            WR8(OBJ->state[cpu.x], cpu.a);
            return;
        }
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
    }
}

void abi_StartSlot16KindByField92_12DA(void)
{
    StartSlot16KindByField92_12DA();
}

/*
 * @routine 12DB:051 MarkSaveThenWaitSlot16_12DB
 * @run 70:B051
 * WHAT IT DOES: Sets bytes $2C to $33 of SaveBuffer to 1; once slot $10 holds no object (kind 0), sets OBJ_WORK_D
 * $50, moves zField92 on and the state on (Stage 0C's overlay).
 * HOW: A store loop over Y; a test of slot $10's OBJ_KIND; stores and INCs.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void MarkSaveThenWaitSlot16_12DB(uint8_t slot)
{
    op_ldy(0x2C);
    op_lda(0x01);
    do {
        wr8((uint16_t)(SaveBuffer + cpu.y), cpu.a);
        op_iny();
        op_cpy(0x34);
    } while (!flag_c());
    op_lda(RD8(OBJ->kind[0x10]));
    if (flag_z()) {
        op_lda(0x50);
        WR8(OBJ->work_d[slot], cpu.a);
        RMW8(ZP->field92, v, f_inc(v));
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_MarkSaveThenWaitSlot16_12DB(void)
{
    MarkSaveThenWaitSlot16_12DB(cpu.x);
}

/*
 * @routine 12DB:788 StopAndClearRaster12DB
 * @run 70:B788
 * WHAT IT DOES: Clears zRasterEffect and zRasterArg, the object's hit box, animation and speeds, sets OBJ_WORK_E
 * $40 and steps the substate on (Stage 0C's overlay).
 * HOW: STZs, a store and an INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StopAndClearRaster12DB(uint8_t slot)
{
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    op_lda(0x40);
    WR8(OBJ->work_e[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_StopAndClearRaster12DB(void)
{
    StopAndClearRaster12DB(cpu.x);
}

/*
 * @routine 12DB:7AA FallBurstsThenKind2A12DB
 * @run 70:B7AA
 * WHAT IT DOES: Runs ThrowOnCounts12DB and counts OBJ_WORK_E down; at zero starts the kind $2A objects
 * (StartKind2AIn32To43_12DC) and clears itself. Else, when OBJ_WORK_F's low two bits are 0, steps the frame list at
 * $B4A3, moves, and adds $18 to its Y speed (Stage 0C's overlay).
 * HOW: ThrowOnCounts12DB; DEC; StartKind2AIn32To43_12DC and the tail JMP to ClearObject; StepObjectFrames,
 * ApplyVelocity and a 16-bit add.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void FallBurstsThenKind2A12DB(void)
{
    call_routine(0xB7AD, 0xB7DF);
    RMW8(OBJ->work_e[cpu.x], v, f_dec(v));
    if (flag_z()) {
        call_routine(0xB7B5, 0xB82E);
        ClearObject(cpu.x);
        return;
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_and(0x03);
    if (flag_z()) {
        op_lda(0xA3);
        WR8(ZP->temp10, cpu.a);
        op_lda(0xB4);
        WR8(ZP->temp11, cpu.a);
        {
            uint8_t y;
            FrameStep step;

            jsr_push(0xB7CA);
            y = cpu.y;
            step = StepObjectFrames(cpu.x, &y);
            step_frames_exit_shim(step, y);
            jsr_pop();
        }
        jsr_push(0xB7CD);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_lda(RD8(OBJ->vy_lo[cpu.x]));
        op_clc();
        op_adc(0x18);
        WR8(OBJ->vy_lo[cpu.x], cpu.a);
        op_lda(RD8(OBJ->vy_hi[cpu.x]));
        op_adc(0x00);
        WR8(OBJ->vy_hi[cpu.x], cpu.a);
    }
}

void abi_FallBurstsThenKind2A12DB(void)
{
    FallBurstsThenKind2A12DB();
}

/*
 * @routine 12DC:65F AimThenFallToState2_12DC
 * @run 70:BE5F
 * WHAT IT DOES: Runs AimTrailThenSteer12DC and falls (FallToFloorA4_12DC); on landing goes to state 2, substate 0
 * (Stage 0C's overlay).
 * HOW: The calls; the fall's carry; stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void AimThenFallToState2_12DC(void)
{
    call_routine(0xBE62, 0xBE70);
    call_routine(0xBE65, 0xBBF4);
    if (flag_c()) {
        op_lda(0x02);
        WR8(OBJ->state[cpu.x], cpu.a);
        WR8(OBJ->substate[cpu.x], 0);
    }
}

void abi_AimThenFallToState2_12DC(void)
{
    AimThenFallToState2_12DC();
}

/*
 * @routine 12DD:284 StartAngleByFacingArg12DD
 * @run 71:C284
 * @stop C2B6
 * WHAT IT DOES: Counts OBJ_WORK_H up. In state 0 starts the object, moves it once by an X step by facing and Y step
 * $F6, and sets OBJ_WORK_D from a table by facing and OBJ_START_ARG and OBJ_WORK_E 3; in later states runs
 * SlowHomeAndBob12DD (Stage 0C's overlay).
 * HOW: INC; LoadObjectRecord; table reads by OBJ_FACING_LEFT and by four times it plus OBJ_START_ARG;
 * ApplyVelocity.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    StartAngleByFacingArg12DDSteps = 0xC2B6,   /* the X speed's high byte by facing: $E0, $20 */
    StartAngleByFacingArg12DDAngles = 0xC2B8,   /* the angle, four per facing, one per OBJ_START_ARG: $E0, $80, $20, 0, then $A0, 0, $60, 0 */
};

void StartAngleByFacingArg12DD(uint8_t slot)
{
    RMW8(OBJ->work_h[slot], v, f_inc(v));
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        SlowHomeAndBob12DD(slot);
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xC28F);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_ldy(RD8(OBJ->facing_left[slot]));
    op_lda(rd8((uint16_t)(StartAngleByFacingArg12DDSteps + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(0xF6);
    WR8(OBJ->vy_hi[slot], cpu.a);
    jsr_push(0xC2A0);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->facing_left[slot]));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_clc();
    op_adc(RD8(OBJ->start_arg[slot]));
    op_tay();
    op_lda(rd8((uint16_t)(StartAngleByFacingArg12DDAngles + cpu.y)));
    WR8(OBJ->work_d[slot], cpu.a);
    op_lda(0x03);
    WR8(OBJ->work_e[slot], cpu.a);
}

void abi_StartAngleByFacingArg12DD(void)
{
    StartAngleByFacingArg12DD(cpu.x);
}

/*
 * @routine 12DD:2C0 SlowHomeAndBob12DD
 * @run 71:C2C0
 * WHAT IT DOES: Steps the frame list at $C351 and moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, slowing by $20
 * a frame down to $0100, where it sets hit box 2; turns the angle toward the player by 1, moves along Y by $0100
 * scaled by the cosine of OBJ_WORK_G and adds 4 to it; unless slot $10 is kind $2C in a state other than 6, becomes
 * kind $9C in state 0 (Stage 0C's overlay).
 * HOW: StepObjectFrames, SetVelocityFromAngle, ApplyVelocity; a 16-bit subtract; AngleToPlayer, TurnAngleToward;
 * ScaleByCosine's product at $14-$15 as the Y speed, ApplyVelocityY; compares of slot $10's kind and state.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void SlowHomeAndBob12DD(uint8_t slot)
{
    op_lda(0x51);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC3);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC2CB);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    jsr_push(0xC2DB);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xC2DE);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(0x02);
    if (!flag_c()) {
        op_lda(RD8(OBJ->work_f[slot]));
        if (flag_z()) {
            op_lda(0x02);
            WR8(OBJ->hitbox_on[slot], cpu.a);
            goto at_C302;
        }
    }
    op_lda(RD8(OBJ->work_f[slot]));
    op_sec();
    op_sbc(0x20);
    WR8(OBJ->work_f[slot], cpu.a);
    op_lda(RD8(OBJ->work_e[slot]));
    op_sbc(0x00);
    WR8(OBJ->work_e[slot], cpu.a);
at_C302:
    jsr_push(0xC305);
    angle_exit_shim(AngleToPlayer(slot));
    jsr_pop();
    WR8(ZP->temp02, cpu.a);
    op_lda(0x01);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xC313);
    turn_angle_exit_shim(TurnAngleToward());
    jsr_pop();
    WR8(OBJ->work_d[slot], cpu.a);
    op_lda(0x00);
    WR8(ZP->temp00, cpu.a);
    op_lda(0x01);
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    jsr_push(0xC324);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    op_lda(RD8(ZP->product.hi));
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(RD8(ZP->product.mid));
    WR8(OBJ->vy_lo[slot], cpu.a);
    jsr_push(0xC331);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_g[slot]));
    op_clc();
    op_adc(0x04);
    WR8(OBJ->work_g[slot], cpu.a);
    op_lda(RD8(OBJ->kind[0x10]));
    op_cmp(0x2C);
    if (flag_z()) {
        op_lda(RD8(OBJ->state[0x10]));
        op_cmp(0x06);
        if (!flag_z()) {
            goto at_C350;
        }
    }
    op_lda(0x9C);
    WR8(OBJ->kind[slot], cpu.a);
    WR8(OBJ->state[slot], 0);
at_C350:
    ;
}

void abi_SlowHomeAndBob12DD(void)
{
    SlowHomeAndBob12DD(cpu.x);
}

/*
 * @routine 12DD:45A WalkFaceNearToState3_12DD
 * @run 71:C45A
 * WHAT IT DOES: Walks by the state's list (WalkByStateList12DD) with OBJ_WORK_E its facing; when OBJ_WORK_D's low
 * two bits are 0 faces the player and goes to state 3 with the player less than $60 across; otherwise runs
 * RestThenState4_12DD (Stage 0C's overlay).
 * HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkFaceNearToState3_12DD(void)
{
    call_routine(0xC45D, 0xC482);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    WR8(OBJ->work_e[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_and(0x03);
    if (flag_z()) {
        jsr_push(0xC46D);
        side_of_player_exit_shim(SideOfPlayer(cpu.x));
        jsr_pop();
        op_and(0x01);
        WR8(OBJ->facing_left[cpu.x], cpu.a);
        jsr_push(0xC475);
        distance_exit_shim(DistanceXToPlayer(cpu.x));
        jsr_pop();
        op_cmp(0x60);
        if (!flag_c()) {
            goto at_C47C;
        }
    }
    run_routine(0xC4F4);
    return;
at_C47C:
    op_lda(0x03);
    WR8(OBJ->state[cpu.x], cpu.a);
}

void abi_WalkFaceNearToState3_12DD(void)
{
    WalkFaceNearToState3_12DD();
}

/*
 * @routine 12DD:5CE AnimateToStep3Spawn12DD
 * @run 71:C5CE
 * WHAT IT DOES: Steps the frame list at $C5F4: when the frame changes to animation step 3 runs
 * StartThreeKind34_12DD; at the list's end clears zRasterEffect and zRasterArg and goes to state 2, substate 0
 * (Stage 0C's overlay).
 * HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; STZs and stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void AnimateToStep3Spawn12DD(uint8_t slot)
{
    op_lda(0xF4);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC5);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC5D9);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (!flag_z()) {
        if (!flag_c()) {
            goto at_C5F3;
        }
        op_lda(RD8(OBJ->anim_step[slot]));
        op_cmp(0x03);
        if (!flag_z()) {
            goto at_C5F3;
        }
        StartThreeKind34_12DD(slot);
        return;
    }
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    op_lda(0x02);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
at_C5F3:
    ;
}

void abi_AnimateToStep3Spawn12DD(void)
{
    AnimateToStep3Spawn12DD(cpu.x);
}

/*
 * @routine 12DD:5FD StartThreeKind34_12DD
 * @run 71:C5FD
 * WHAT IT DOES: Starts kind $34 objects at this place in slots $48 to $4A, with OBJ_START_ARG 0 to 2 and OBJ_WORK_D
 * this object's facing (Stage 0C's overlay).
 * HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartThreeKind34_12DD(uint8_t slot)
{
    op_ldy(0x48);
    WR8(ZP->temp00, 0);
    do {
        jsr_push(0xC604);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x34);
        jsr_push(0xC609);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, slot, cpu.y));
        jsr_pop();
        op_lda(RD8(ZP->temp00));
        WR8(OBJ->start_arg[cpu.y], cpu.a);
        op_lda(RD8(OBJ->facing_left[slot]));
        WR8(OBJ->work_d[cpu.y], cpu.a);
        RMW8(ZP->temp00, v, f_inc(v));
        op_iny();
        op_cpy(0x4B);
    } while (!flag_c());
}

void abi_StartThreeKind34_12DD(void)
{
    StartThreeKind34_12DD(cpu.x);
}

/*
 * @routine 12DD:61C AnimateToStep4Spawn12DD
 * @run 71:C61C
 * WHAT IT DOES: Steps the frame list at $C63E: when the frame changes to animation step 4 runs
 * StartSixteenKind35_12DD; at the list's end goes to state 2, substate 0 (Stage 0C's overlay).
 * HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void AnimateToStep4Spawn12DD(void)
{
    op_lda(0x3E);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC6);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC627);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (!flag_z()) {
        if (!flag_c()) {
            goto at_C63D;
        }
        op_lda(RD8(OBJ->anim_step[cpu.x]));
        op_cmp(0x04);
        if (!flag_z()) {
            goto at_C63D;
        }
        StartSixteenKind35_12DD();
        return;
    }
    op_lda(0x02);
    WR8(OBJ->state[cpu.x], cpu.a);
    WR8(OBJ->substate[cpu.x], 0);
at_C63D:
    ;
}

void abi_AnimateToStep4Spawn12DD(void)
{
    AnimateToStep4Spawn12DD();
}

/*
 * @routine 12DD:64B StartSixteenKind35_12DD
 * @run 71:C64B
 * WHAT IT DOES: Starts kind $35 objects at this place in slots $20 to $2F, with OBJ_START_ARG 0 to $0F and
 * OBJ_WORK_I slot $10's facing (Stage 0C's overlay).
 * HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartSixteenKind35_12DD(void)
{
    op_ldy(0x20);
    WR8(ZP->temp00, 0);
    do {
        jsr_push(0xC652);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x35);
        jsr_push(0xC657);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        op_lda(RD8(ZP->temp00));
        WR8(OBJ->start_arg[cpu.y], cpu.a);
        op_lda(RD8(OBJ->facing_left[0x10]));
        WR8(OBJ->work_i[cpu.y], cpu.a);
        RMW8(ZP->temp00, v, f_inc(v));
        op_iny();
        op_cpy(0x30);
    } while (!flag_c());
}

void abi_StartSixteenKind35_12DD(void)
{
    StartSixteenKind35_12DD();
}

/*
 * @routine 12DE:313 WalkFaceNearToState3_12DE
 * @run 71:CB13
 * WHAT IT DOES: Walks (WalkByTable12DE) with OBJ_WORK_E its facing; when OBJ_WORK_D's low two bits are 0 faces the
 * player and goes to state 3 with the player less than $48 across; otherwise runs RestThenState4_12DE (Stage 0C's
 * overlay).
 * HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WalkFaceNearToState3_12DE(void)
{
    call_routine(0xCB16, 0xCB3B);
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    WR8(OBJ->work_e[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_and(0x03);
    if (flag_z()) {
        jsr_push(0xCB26);
        side_of_player_exit_shim(SideOfPlayer(cpu.x));
        jsr_pop();
        op_and(0x01);
        WR8(OBJ->facing_left[cpu.x], cpu.a);
        jsr_push(0xCB2E);
        distance_exit_shim(DistanceXToPlayer(cpu.x));
        jsr_pop();
        op_cmp(0x48);
        if (!flag_c()) {
            goto at_CB35;
        }
    }
    run_routine(0xCB92);
    return;
at_CB35:
    op_lda(0x03);
    WR8(OBJ->state[cpu.x], cpu.a);
}

void abi_WalkFaceNearToState3_12DE(void)
{
    WalkFaceNearToState3_12DE();
}

/*
 * @routine 12DE:51A DripLevelYThenState3_12DE
 * @run 71:CD1A
 * WHAT IT DOES: Runs DripWhileEarly12DE and LevelYWordByWorkD12DE and steps the frame list at $CD3C; at its end
 * clears the word at $3EB8 (RasterWaterWanted, LevelYHi) and goes to state 3, substate 0 (Stage 0C's overlay).
 * HOW: The calls; StepObjectFrames' Z; STZs and stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void DripLevelYThenState3_12DE(void)
{
    call_routine(0xCD1D, 0xCD69);
    jsr_push(0xCD20);
    LevelYWordByWorkD12DE(cpu.x);
    jsr_pop();
    op_lda(0x3C);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xCD);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xCD2B);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        WR8(LEVELW->y.hi, 0);
        WR8(LEVELW->y.lo, 0);
        op_lda(0x03);
        WR8(OBJ->state[cpu.x], cpu.a);
        WR8(OBJ->substate[cpu.x], 0);
    }
}

void abi_DripLevelYThenState3_12DE(void)
{
    DripLevelYThenState3_12DE();
}

/*
 * @routine 12DE:545 LevelYWordByWorkD12DE
 * @run 71:CD45
 * WHAT IT DOES: Sets the word at $3EB8 (RasterWaterWanted low, LevelYHi high; ScrollYFromLevelWord copies it to the
 * scroll) from a table by OBJ_WORK_D's low three bits (Stage 0C's overlay).
 * HOW: A doubled index into a word table; two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    LevelYWordByWorkD12DEWords = 0xCD59,   /* the word for $3EB8 for each value of OBJ_WORK_D's low three bits: 5, 2, 6, 4, 4, 5, 4, 3 (high bytes 0) */
};

void LevelYWordByWorkD12DE(uint8_t slot)
{
    op_lda(RD8(OBJ->work_d[slot]));
    op_and(0x07);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(LevelYWordByWorkD12DEWords + cpu.y)));
    WR8(LEVELW->y.lo, cpu.a);
    op_lda(rd8((uint16_t)(LevelYWordByWorkD12DEWords + 1 + cpu.y)));
    WR8(LEVELW->y.hi, cpu.a);
}

void abi_LevelYWordByWorkD12DE(void)
{
    LevelYWordByWorkD12DE(cpu.x);
}

/*
 * @routine 12DF:026 RunTimerThenStep12DF
 * @run 71:D026
 * WHAT IT DOES: In state 0 loads the object's record; in state 1 counts the state on and sets OBJ_WORK_D to a
 * random timer (RandomTimerC0), or to $C0 when zCharacter is 0; in later states runs CountToSound12DF (Stage 0C's
 * overlay).
 * HOW: A test of OBJ_STATE and DEC A.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void RunTimerThenStep12DF(uint8_t slot)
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
    cpu.a = f_dec(cpu.a);
    if (!flag_z()) {
        CountToSound12DF();
        return;
    }
    RMW8(OBJ->state[slot], v, f_inc(v));
    op_lda(RD8(ZP->character));
    if (flag_z()) {
        run_routine(0xD03B);
        return;
    }
    /* falls into $D038 */
    run_routine(0xD038);
}

void abi_RunTimerThenStep12DF(void)
{
    RunTimerThenStep12DF(cpu.x);
}

/*
 * @routine 12DF:041 CountToSound12DF
 * @run 71:D041
 * WHAT IT DOES: Unless zField83 is set, counts OBJ_WORK_D down; at 0 starts script $89 in script slot 5, gives
 * sound command $4F and takes a new random timer. Then, every frame, starts on list channel 4 the list numbered by
 * bits 1 to 3 of ScrollXLo (vector $403C) (Stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1, SoundCommand, BSR to RandomTimerC0, then LSR and AND of ScrollXLo.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void CountToSound12DF(void)
{
    op_lda(RD8(ZP->field83));
    if (flag_z()) {
        RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
        if (flag_z()) {
            op_phx();
            op_ldx(0x05);
            op_lda(0x89);
            jsr_push(0xD052);
            script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
            jsr_pop();
            op_plx();
            op_lda(0x4F);
            {
                uint8_t command;

                jsr_push(0xD058);
                command = cpu.a;
                sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                jsr_pop();
            }
            call_routine(0xD05A, 0xD038);
        }
    }
    op_lda(RD8(SCROLL->x_lo[0x00]));
    cpu.a = f_lsr(cpu.a);
    op_and(0x07);
    op_phx();
    op_ldx(0x04);
    jsr_push(0xD066);
    list_channel_exit_shim(StartListChannelKind3(cpu.a, cpu.x));
    jsr_pop();
    op_plx();
}

void abi_CountToSound12DF(void)
{
    CountToSound12DF();
}

/*
 * @routine 12DF:068 SetRasterByScroll12DF
 * @run 71:D068
 * WHAT IT DOES: zRasterEffect takes $1D while ScrollXHiScreen is 1 and ScrollXLo is $48 to $DF, otherwise 0 (Stage
 * 0C's overlay).
 * HOW: Compares and a store.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void SetRasterByScroll12DF(void)
{
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    op_cmp(0x01);
    if (flag_z()) {
        op_lda(RD8(SCROLL->x_lo[0x00]));
        op_cmp(0xE0);
        if (!flag_c()) {
            op_lda(RD8(SCROLL->x_lo[0x00]));
            op_cmp(0x48);
            if (flag_c()) {
                op_lda(0x1D);
                WR8(ZP->raster_effect, cpu.a);
                return;
            }
        }
    }
    op_lda(0x00);
    WR8(ZP->raster_effect, cpu.a);
}

void abi_SetRasterByScroll12DF(void)
{
    SetRasterByScroll12DF();
}

/*
 * @routine 12DF:087 StartFrameByArgSet6_12DF
 * @run 71:D087
 * WHAT IT DOES: In state 0 starts the object with OBJ_START_ARG as its frame and sprite set 6 (Stage 0C's overlay).
 * HOW: LoadObjectRecord and two stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartFrameByArgSet6_12DF(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD08F);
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

void abi_StartFrameByArgSet6_12DF(void)
{
    StartFrameByArgSet6_12DF(cpu.x);
}
