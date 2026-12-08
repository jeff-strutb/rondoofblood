/*
 * Routines of Stage 0C's overlays: the stage's frame and camera steps, the end-of-stage tally, object states, their jump tables and the pieces they fall or branch into.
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
#include "stage_map.h"
#include "stage_regs.h"
#include "stage_b_census.h"
#include "stage_c_census.h"
#include "calls_b3.h"
#include "calls_b10.h"
#include "calls_b15.h"
#include "calls_b21.h"
#include "calls_b23.h"
#include "calls_b38.h"
#include "calls_b39.h"
#include "calls_b41.h"
#include "stage0c_objects_c.h"

ColumnsEnd PlayerAndCameraFrame(void);   /* object/camera.c */
enum { PLAYER_PUSH_BYTES = 7 };   /* X as PlayerAndCameraFrame leaves it (camera.c) */

ColumnsEnd PlayerAndCameraFrame(void);   /* object/camera.c */

/* The frame's sub-step as this overlay builds it: StageSubStepPlay with its own hit tests. */
static const PlayStepBuild play_step_12cd = {
    0x80E8, 0x8178, 0x81A2, 0x8EEA, 0x80AB, 0x872C, 0x80BF, 0x80B1, 0x8A4F, 0x970A, 0x8B6D, 0x80A0, 0x822D
};

static StageRegs draw_piece_12cf(StageRegs r);
static StageRegs clear_words_12cf(StageRegs r);
static StageRegs write_address_12cf(StageRegs r);
static StageRegs set_addresses_12cf(StageRegs r);

/* Stage 0C's build of the tally screen (the shape is 03CD's). */
static const TallyBuild tally_12cf = {
    ADDR_OF(STAGEWORK->mask_buffer[0]), 0x9613, ADDR_OF8(OBJ->tally_wait[0]), ADDR_OF8(OBJ->work_d[0x55]),
    ADDR_OF8(OBJ->frame[0x53]), 0x93DB, 0x948E, 0x95FA, 0x5D, false,
    draw_piece_12cf, clear_words_12cf, write_address_12cf, set_addresses_12cf
};

/* The routine loaded at run, with the registers as r has them. */
static StageRegs resident_routine(StageRegs r, uint16_t run)
{
    stage_regs_load_shim(r);
    run_routine(run);
    return regs_entry_shim();
}

static StageRegs draw_piece_12cf(StageRegs r)
{
    return resident_routine(r, 0x96C2);
}

static StageRegs clear_words_12cf(StageRegs r)
{
    return ClearVramBlocks12CF(r);
}

static StageRegs write_address_12cf(StageRegs r)
{
    return SetVramWriteAddress12CF(r);
}

static StageRegs set_addresses_12cf(StageRegs r)
{
    return resident_routine(r, 0x968F);
}

/* The sound command, entered with X and Y as the registers hold them (it saves them), its exit left in them. */
static void sound_in_registers(uint8_t command, uint16_t ret)
{
    jsr_push(ret);
    sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
    jsr_pop();
}

/* ASL A, TAX, JMP (table,X): the step's routine, entered with A and X twice the step. */
static void jump_by_step(uint16_t table, uint8_t step)
{
    uint8_t twice = (uint8_t)(step << 1);
    uint8_t lo, hi;

    cpu.a = twice;
    cpu.x = twice;
    abi_nz(twice);
    abi_flag(P_C, (step & 0x80) != 0);
    lo = rd8((uint16_t)(table + twice));
    hi = rd8((uint16_t)(table + 1 + twice));
    run_routine((uint16_t)(lo | (hi << 8)));
}

/* SED, SEC, SBC #1, CLD, as the chip does it. */
static uint8_t decimal_less_one(uint8_t value)
{
    uint8_t low = (uint8_t)((value & 0x0F) - 1);
    uint8_t high = (uint8_t)((value >> 4) - ((low >> 4) & 1));
    uint8_t less = (uint8_t)((high << 4) | (low & 0x0F));

    if ((low & 0x10) != 0) {
        less = (uint8_t)(less - 0x06);
    }
    if ((high & 0x10) != 0) {
        less = (uint8_t)(less - 0x60);
    }
    abi_flag(P_C, (high & 0x10) == 0);
    return less;
}

/* The registers a tile routine is jumped to with: A the index plus one, Y, and C and V from the add. */
static void enter_tile_step(Sum sum, uint8_t y, uint16_t run)
{
    cpu.a = (uint8_t)(sum.value + 1);
    cpu.y = y;
    abi_nz(cpu.a);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
    run_routine(run);
}

static uint8_t side_of_player(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static void apply_velocity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static void restart_animation_of(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* The frame list at list, stepped; Y left as the step leaves it. */
static FrameStep step_list(uint8_t slot, uint16_t list, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    cpu.y = y;
    return step;
}

/* Walks by state, then faces the player and, with the player near, goes to state 3; else rests. */
static bool face_player_if_near(uint8_t slot, uint8_t near_under, uint16_t side_ret, uint16_t distance_ret)
{
    PlayerDistance d;

    WR8(OBJ->facing_left[slot], side_of_player(slot, side_ret));
    jsr_push(distance_ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d.distance < near_under;
}

/* One slot cleared and the kind started at the object's place in it, zTemp00 its start argument. */
static void start_numbered(uint8_t slot, uint8_t other, uint8_t kind, uint16_t clear_ret, uint16_t start_ret)
{
    jsr_push(clear_ret);
    ClearObjectInY(other);
    jsr_pop();
    jsr_push(start_ret);
    (void)StartObjectAtPlace(kind, slot, other);
    jsr_pop();
    WR8(OBJ->start_arg[other], RD8(ZP->temp00));
}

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

StageRegs StageSubStepPlay12CD(StageRegs r)
{
    return StageSubStepPlayAt(r, 0x81BA, &play_step_12cd);
}

void abi_StageSubStepPlay12CD(void)
{
    stage_regs_load_shim(StageSubStepPlay12CD(regs_entry_shim()));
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
    uint8_t direction, x, value;

    direction = (uint8_t)((uint8_t)(RD8(ZP->field8c) - 1) & 0x01);
    cpu.y = direction;
    WR8(SCROLLE->step_x_hi[0], rd8((uint16_t)(StageSectionHandover12CDScroll + direction)));
    WR8(SCROLLE->step_x_lo[0], 0);
    x = RD8(OBJ->x_lo[0]);
    WR8(OBJ->x_lo[0], (uint8_t)(x + rd8((uint16_t)(StageSectionHandover12CDPlayer + direction))));
    jsr_push(0x852F);
    StageCameraStep12CD();
    jsr_pop();
    call_routine(0x8532, 0x8A4F);
    if (RD8(SCROLL->x_lo[0]) != 0) {
        return;
    }
    value = RD8(ZP->field8c);
    if (value < 0x07) {
        cpu.a = value;
        call_routine(0x8541, 0x866A);                 /* the next section, in A */
        WR8(ZP->field86, cpu.a);
    } else {
        INC8(ZP->field83);
        value = RD8(ZP->stage);
        cpu.a = value;
        if (value == 0x0C || value == 0x8C) {
            bool load = false;

            if (value == 0x0C) {
                load = RD8(ZP->field92) != 0x04;
            }
            if (load) {
                AdpcmLoadRun run;
                uint8_t sound = (uint8_t)(0x1C + RD8(ZP->character));

                cpu.a = sound;
                jsr_push(0x8574);
                run = AdpcmLoad(sound);
                adpcm_load_exit_shim(&run);
                jsr_pop();
            }
            WR8(ZP->fade_sound, 0x5B);
            sound_in_registers(0x5B, 0x857B);
        } else if (value != 0x83 && value != 0x89 && value != 0x8E) {
            RMW8(ZP->field8e, flags, flags | 0x10);
            sound_in_registers(0xFE, 0x8564);
        }
    }
    RMW8(ZP->field8e, flags, flags | 0x02);
    value = RD8(ZP->field8c);
    cpu.a = value;
    if (value < 0x07) {
        call_routine(0x8586, 0x88B1);                 /* StartStageListsT */
    }
    call_routine(0x8589, 0x8882);                     /* ExpandStageVramRunsT */
    tai(KernelZeros, ADDR_OF(SCROLL->x_frac[0]), 0x0030);
    tai(KernelZeros, Scroll3E66, 0x0088);
    value = RD8(ZP->field8e);
    cpu.a = value;
    push8(value);
    call_routine(0x859D, 0x8952);
    cpu.a = pull8();
    WR8(ZP->field8e, cpu.a);
    value = RD8(ZP->raster_effect);
    cpu.a = value;
    if (value == 0x0E || value == 0x0F) {
        call_routine(0x85AD, 0x88FB);
    } else {
        value = RD8(SCROLLLIM->camera_mode);
        cpu.a = value;
        if (value == 0x0D || value == 0x11) {
            call_routine(0x85BD, 0x80B7);
            call_routine(0x85C0, 0xACD5);
            call_routine(0x85C3, 0x8952);
        }
    }
    RMW8(ZP->field8e, flags, flags & 0xFD);
    value = RD8(ZP->field8c);
    cpu.a = value;
    if (value >= 0x09 || value < 0x07) {
        call_routine(0x85D2, 0x8A5F);                 /* SetUpStageObjectsT */
    }
    WR8(ZP->field8c, 0);
    WR8(ZP->paused, 0);
    WR8(ZP->game_sub_mode, 0x01);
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
    INC8(ZP->wave_counter);
    call_routine(0x87A6, 0x8B6D);
    if (RD8(ZP->field80) != 0x03) {
        WR8(PVARS->time_slow_mode, 0x03);
        jsr_push(0x87B4);
        StageCameraStep12CD();
        jsr_pop();
        call_routine(0x87B7, 0x8A4F);
        call_routine(0x87BA, 0x970A);
        WR8(PVARS->time_slow_mode, 0);
    }
    call_routine(0x87C0, 0x80A0);
    jump_by_step(StageDeathByStep12CDSteps, RD8(ZP->field80));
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
    uint8_t ending, health, shown;

    ending = RD8(OBJ->work_d[0x55]);
    if (ending != 0) {
        cpu.a = ending;
        run_routine(0x8D25);                          /* BossGaugeFlash */
        return;
    }
    health = RD8(OBJ->health[0x10]);
    cpu.a = health;
    if ((health & 0x80) == 0) {
        shown = RD8(LEVEL->field2742);
        if (health == shown) {
            return;
        }
        if (health > shown) {
            INC8(LEVEL->field2742);
            call_routine(0x8CBC, 0x8CC4);             /* SetGaugeAddress */
            cpu.x = 0xF0;
            cpu.y = 0x00;
            call_routine(0x8CC3, 0x96B3);             /* OrVramDataLong */
            return;
        }
        call_routine(0x8C99, 0x8CC4);
        cpu.x = 0x0F;
        cpu.y = 0xFF;
        call_routine(0x8CA0, 0x96A4);                 /* AndVramDataLong */
        DEC8(LEVEL->field2742);
        return;
    }
    push8(health);                                    /* the same step with the health taken as 0 */
    WR8(OBJ->health[0x10], 0);
    jsr_push(0x8CAA);
    GaugeCheckAndStep12CE();
    jsr_pop();
    health = pull8();
    cpu.a = health;
    WR8(OBJ->health[0x10], health);
    cpu.y = RD8(LEVEL->field2742);
    if (cpu.y == 0) {
        WR8(OBJ->work_d[0x55], health);
    }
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

StageRegs BossFlashMaskCell12CE(StageRegs r)
{
    return BossFlashMaskCellAt(r, 0x8D64, 0x968F, 0x96A4, BossFlashMaskCell12CEMasks);
}

void abi_BossFlashMaskCell12CE(void)
{
    stage_regs_load_shim(BossFlashMaskCell12CE(regs_entry_shim()));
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
    INC8(ZP->wave_counter);
    call_routine(0x9344, 0x8B6D);
    call_routine(0x9347, 0x8A4F);
    jump_by_step(StageSubModeTally12CFSteps, RD8(ZP->field80));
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
    if (RD8(ZP->stage) == 0x10) {
        TallyStartStage10_12CF();
        return;
    }
    sound_in_registers(0xFF, 0x936A);                 /* the vector that stops the sounds */
    sound_in_registers(0x5D, 0x936F);
    TallyNext12CF();                                  /* falls into $936F */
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
    INC8(ZP->field80);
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
    sound_in_registers(0xFF, 0x9375);
    sound_in_registers(0x5E, 0x937A);
    INC8(ZP->field80);
    DEC8(OBJ->tally_wait[0]);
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
    RMW8(ZP->mode_events, flags, flags | 0x04);
    DEC8(OBJ->tally_wait[0]);
    ResetGameState(wait_regs_live_shim());            /* a tail jump */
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

StageRegs TallyBoard12CF(StageRegs r)
{
    if (RD8(ZP->stage) == 0x10) {
        stage_regs_load_shim(r);
        TallyResetStage10_12CF();
        return regs_entry_shim();
    }
    return TallyBoard3CDAt(r, 0x9391, &tally_12cf);   /* from the LDA #$16 on, 03CD's shape */
}

void abi_TallyBoard12CF(void)
{
    stage_regs_load_shim(TallyBoard12CF(regs_entry_shim()));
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
StageRegs TallyDigits12CF(StageRegs r)
{
    return TallyDigits3CDAt(r, 0x93DB, &tally_12cf);
}

void abi_TallyDigits12CF(void)
{
    stage_regs_load_shim(TallyDigits12CF(regs_entry_shim()));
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
StageRegs TallyReveal12CF(StageRegs r)
{
    return TallyReveal3CDAt(r, 0x9403, &tally_12cf);
}

void abi_TallyReveal12CF(void)
{
    stage_regs_load_shim(TallyReveal12CF(regs_entry_shim()));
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
StageRegs TallyCell12CF(StageRegs r)
{
    return TallyCell3CDAt(r, 0x948E, &tally_12cf);
}

void abi_TallyCell12CF(void)
{
    stage_regs_load_shim(TallyCell12CF(regs_entry_shim()));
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
StageRegs TallyPause12CF(StageRegs r)
{
    return TallyPause3CDAt(r, 0x9513, &tally_12cf);
}

void abi_TallyPause12CF(void)
{
    stage_regs_load_shim(TallyPause12CF(regs_entry_shim()));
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
    uint8_t value, points;

    if (RD8(ZP->player_health) != 0) {
        DEC8(ZP->player_health);
        jsr_push(0x9527);
        stage_regs_load_shim(TallyHealth12CF(regs_entry_shim()));
        jsr_pop();
        points = 0x01;
    } else {
        jsr_push(0x952E);
        if (TallyWait12CF()) {
            return;   /* it pulled this routine's return: its RTS went back to this routine's caller */
        }
        jsr_pop();
        value = RD8(ZP->field94);
        if (value == 0) {
            WR8(OBJ->tally_wait[0], 0xC0);
            INC8(ZP->field80);
            INC8(ZP->field80);
            if (RD8(OBJ->frame[0x53]) != 0) {
                DEC8(ZP->field80);
                DEC8(ZP->field80);
                WR8(OBJ->tally_wait[0], 0x40);
            }
            TallyNext12CF();
            return;
        }
        value = decimal_less_one(value);
        WR8(ZP->field94, value);
        cpu.a = value;
        jsr_push(0x953C);
        stage_regs_load_shim(TallyHearts12CF(regs_entry_shim()));
        jsr_pop();
        points = 0x10;
    }
    cpu.a = points;
    jsr_push(0x9541);
    score_exit_shim(AddScoreByte(points));
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        call_routine(0x9545, 0x9597);                 /* a stock up with its sound */
        WR8(OBJ->work_g[0x56], RD8(ZP->stock));
    }
    call_routine(0x954D, 0x91AC);
    if ((RD8(ZP->wave_counter) & 0x03) == 0) {
        sound_in_registers(0x01, 0x9558);
    }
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
    RMW8(ZP->paused, flags, flags | 0x02);
    call_routine(0x957B, 0x8EEA);                     /* StagePausedStep */
    if ((RD8(ZP->paused) & 0x02) != 0) {
        return;
    }
    WR8(OBJ->tally_wait[0], 0x20);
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
    call_routine(0x958F, 0x9151);                     /* BlendStockRows */
    WR8(OBJ->tally_wait[0], 0x80);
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
StageRegs TallyEnd12CF(StageRegs r)
{
    return TallyEnd3CDAt(r, 0x95AA, &tally_12cf);
}

void abi_TallyEnd12CF(void)
{
    stage_regs_load_shim(TallyEnd12CF(regs_entry_shim()));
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
    if (RD8(OBJ->tally_wait[0]) == 0) {
        return false;
    }
    DEC8(OBJ->tally_wait[0]);
    (void)pull8();   /* the caller's return address, low byte */
    (void)pull8();   /* and high byte: the RTS below goes back to the caller's caller */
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
StageRegs TallyHealth12CF(StageRegs r)
{
    return TallyHealth3CDAt(r, 0x95C0, &tally_12cf);
}

void abi_TallyHealth12CF(void)
{
    stage_regs_load_shim(TallyHealth12CF(regs_entry_shim()));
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
StageRegs TallyHearts12CF(StageRegs r)
{
    return TallyHearts3CDAt(r, 0x95DD, &tally_12cf);
}

void abi_TallyHearts12CF(void)
{
    stage_regs_load_shim(TallyHearts12CF(regs_entry_shim()));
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
StageRegs TallyDigitCell12CF(StageRegs r)
{
    return TallyDigitCell3CDAt(r, 0x95FA, &tally_12cf);
}

void abi_TallyDigitCell12CF(void)
{
    stage_regs_load_shim(TallyDigitCell12CF(regs_entry_shim()));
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
StageRegs ClearVramBlocks12CF(StageRegs r)
{
    WR8(ZP->temp00, r.a);
    jsr_push(0x9676);
    r = SetVramWriteAddress12CF(r);
    jsr_pop();
    do {
        r.x = 0x40;
        do {
            st1(0x00);
            st2(0x00);
            r.x--;
        } while (r.x != 0);
        r.nz = DEC8(ZP->temp00);
    } while (r.nz != 0);
    return r;
}

void abi_ClearVramBlocks12CF(void)
{
    stage_regs_load_shim(ClearVramBlocks12CF(regs_entry_shim()));
}

/*
 * @routine 12CF:684 SplitTens12CF
 * @run 6B:9684
 * WHAT IT DOES: Splits A into tens and units by repeated subtraction of 10 (Stage 0C's overlay).
 * HOW: CLX; INX and SBC #10 until the borrow; ADC #10 and DEX.
 * WAITS: no.
 * Entry: A as the caller set it; D as the caller left it. Exit: X the tens, A the units, C set.
 */
StageRegs SplitTens12CF(StageRegs r)
{
    return StageSplitTens152D(r);                     /* the same bytes: no operand of theirs moves */
}

void abi_SplitTens12CF(void)
{
    stage_regs_load_shim(SplitTens12CF(regs_entry_shim()));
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
StageRegs SetVramWriteAddress12CF(StageRegs r)
{
    jsr_push(0x969B);
    SelectVramWriteAddress();
    jsr_pop();
    WR8(VDC->data_lo, r.x);
    WR8(VDC->data_hi, r.y);
    SelectVramData();
    return regs_loaded(r, 0x02);                      /* A the VDC register SelectVramData leaves selected */
}

void abi_SetVramWriteAddress12CF(void)
{
    stage_regs_load_shim(SetVramWriteAddress12CF(regs_entry_shim()));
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
    uint8_t column;

    column = RD8(ZP->temp00);
    TileAddRow12D0((uint8_t)(rd8((uint16_t)(TileAddRowByColumnByte12D0Add + column)) + 1));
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
    uint8_t row, column;

    row = (uint8_t)(RD8(ZP->temp02) << 3);
    column = RD8(ZP->temp00);
    enter_tile_step(add_bytes(row, rd8((uint16_t)(TileIndexRowColumn12D0Add + column)), false), column, 0x9C39);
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
    TileAddRow12D0(RD8(ZP->temp00));                  /* falls into $9C28 */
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

void TileAddRow12D0(uint8_t column)
{
    uint8_t row;

    row = RD8(ZP->temp02);
    enter_tile_step(add_bytes(row, rd8((uint16_t)(TileAddRow12D0Add + column)), false), column, 0x9C3D);
}

void abi_TileAddRow12D0(void)
{
    TileAddRow12D0(cpu.y);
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

void StartSlot16KindByField92_12DA(uint8_t slot)
{
    uint8_t nth, sound, script, flags, y;

    if (RD8(ZP->field92) == 0x04) {
        WR8(OBJ->work_e[0], 0x80);
        WR8(OBJ->work_f[0], 0x10);
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    y = RD8(ZP->field92);
    sound = rd8((uint16_t)(StartSlot16KindByField92_12DAAdpcm + y));
    cpu.x = slot;
    cpu.y = y;
    if (sound != 0) {
        AdpcmLoadRun run;

        push8(slot);
        sound = (uint8_t)(sound + RD8(ZP->character));
        cpu.a = sound;
        jsr_push(0xAFFB);
        run = AdpcmLoad(sound);
        adpcm_load_exit_shim(&run);
        jsr_pop();
        slot = pull8();
        cpu.x = slot;
    }
    sound_in_registers(0x74, 0xB001);                 /* saves Y as the load left it */
    push8(slot);
    jsr_push(0xB009);
    (void)StartScriptSlotKind1(0x88, 0x05);
    jsr_pop();
    jsr_push(0xB00F);
    (void)StartSoleScriptSlot(0, 0x03);
    jsr_pop();
    nth = RD8(ZP->field92);
    script = rd8((uint16_t)(StartSlot16KindByField92_12DAScripts + nth));
    if (script != 0) {
        jsr_push(0xB01B);
        (void)StartScriptSlotKind1(script, 0x08);
        jsr_pop();
    }
    slot = pull8();
    flags = RD8(ZP->field8e);
    WR8(ZP->field8e, (uint8_t)(flags | 0x04));
    jsr_push(0xB027);
    ClearObjectInY(0x10);
    jsr_pop();
    push8(slot);
    nth = RD8(ZP->field92);
    script = rd8((uint16_t)(StartSlot16KindByField92_12DAKinds + nth));
    slot = pull8();
    jsr_push(0xB031);
    (void)StartObjectAtPlace(script, slot, 0x10);     /* the kind */
    jsr_pop();
    cpu.x = slot;
    if (RD8(ZP->field92) >= 0x04) {
        WR8(OBJ->state[slot], 0x05);
        return;
    }
    INC8(OBJ->state[slot]);
}

void abi_StartSlot16KindByField92_12DA(void)
{
    StartSlot16KindByField92_12DA(cpu.x);
}

/*
 * @routine 12DB:051 MarkSaveThenWaitSlot16_12DB
 * @run 70:B051
 * WHAT IT DOES: Sets bytes $2C to $33 of SaveBuffer to 1; once slot $10 holds no object (kind 0), sets OBJ_WORK_D
 * $50, moves zField92 on and the state on (Stage 0C's overlay).
 * HOW: A store loop over Y; a test of slot $10's OBJ_KIND; stores and INCs.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void MarkSaveThenWaitSlot16_12DB(uint8_t slot)
{
    uint8_t byte;

    for (byte = 0x2C; byte < 0x34; byte++) {
        wr8((uint16_t)(SaveBuffer + byte), 0x01);
    }
    if (RD8(OBJ->kind[0x10]) == 0) {
        WR8(OBJ->work_d[slot], 0x50);
        INC8(ZP->field92);
        INC8(OBJ->state[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StopAndClearRaster12DB(uint8_t slot)
{
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    WR8(OBJ->hitbox_on[slot], 0);
    restart_animation_of(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->work_e[slot], 0x40);
    INC8(OBJ->substate[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallBurstsThenKind2A12DB(uint8_t slot)
{
    uint8_t speed;
    Sum sum;

    cpu.x = slot;                                     /* the routines called read X */
    call_routine(0xB7AD, 0xB7DF);                     /* ThrowOnCounts12DB */
    if (DEC8(OBJ->work_e[slot]) == 0) {
        call_routine(0xB7B5, 0xB82E);                 /* StartKind2AIn32To43_12DC */
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    if ((RD8(OBJ->work_f[slot]) & 0x03) != 0) {
        return;
    }
    (void)step_list(slot, 0xB4A3, 0xB7CA);
    apply_velocity(slot, 0xB7CD);
    speed = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(speed, 0x18, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    speed = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(speed, 0, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
}

void abi_FallBurstsThenKind2A12DB(void)
{
    FallBurstsThenKind2A12DB(cpu.x);
}

/*
 * @routine 12DC:65F AimThenFallToState2_12DC
 * @run 70:BE5F
 * WHAT IT DOES: Runs AimTrailThenSteer12DC and falls (FallToFloorA4_12DC); on landing goes to state 2, substate 0
 * (Stage 0C's overlay).
 * HOW: The calls; the fall's carry; stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AimThenFallToState2_12DC(uint8_t slot)
{
    cpu.x = slot;                                     /* the routines called read X, and the fall Y and C */
    call_routine(0xBE62, 0xBE70);                     /* AimTrailThenSteer12DC */
    call_routine(0xBE65, 0xBBF4);                     /* FallToFloorA4_12DC: C on the floor */
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_AimThenFallToState2_12DC(void)
{
    AimThenFallToState2_12DC(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartAngleByFacingArg12DDSteps = 0xC2B6,   /* the X speed's high byte by facing: $E0, $20 */
    StartAngleByFacingArg12DDAngles = 0xC2B8,   /* the angle, four per facing, one per OBJ_START_ARG: $E0, $80, $20, 0, then $A0, 0, $60, 0 */
};

void StartAngleByFacingArg12DD(uint8_t slot)
{
    uint8_t facing, angle;

    INC8(OBJ->work_h[slot]);
    if (RD8(OBJ->state[slot]) != 0) {
        SlowHomeAndBob12DD(slot);
        return;
    }
    load_record(slot, 0xC28F);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(StartAngleByFacingArg12DDSteps + facing)));
    WR8(OBJ->vy_hi[slot], 0xF6);
    apply_velocity(slot, 0xC2A0);
    angle = (uint8_t)(RD8(OBJ->facing_left[slot]) << 2);
    angle = (uint8_t)(angle + RD8(OBJ->start_arg[slot]));
    WR8(OBJ->work_d[slot], rd8((uint16_t)(StartAngleByFacingArg12DDAngles + angle)));
    WR8(OBJ->work_e[slot], 0x03);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SlowHomeAndBob12DD(uint8_t slot)
{
    uint8_t value;
    AngleExit aim;
    TurnAngleResult turn;
    Sum sum;
    bool steer = true;

    (void)step_list(slot, 0xC351, 0xC2CB);
    WR8(ZP->temp00, RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_e[slot]));
    value = RD8(OBJ->work_d[slot]);
    jsr_push(0xC2DB);
    (void)SetVelocityFromAngle(value, slot);
    jsr_pop();
    apply_velocity(slot, 0xC2DE);
    if (RD8(OBJ->work_e[slot]) < 0x02 && RD8(OBJ->work_f[slot]) == 0) {
        WR8(OBJ->hitbox_on[slot], 0x02);
        steer = false;
    }
    if (steer) {
        value = RD8(OBJ->work_f[slot]);
        sum = sub_bytes(value, 0x20, true);
        WR8(OBJ->work_f[slot], sum.value);
        value = RD8(OBJ->work_e[slot]);
        sum = sub_bytes(value, 0, sum.carry);
        WR8(OBJ->work_e[slot], sum.value);
    }
    jsr_push(0xC305);
    aim = AngleToPlayer(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x01);
    WR8(ZP->temp01, RD8(OBJ->work_d[slot]));
    jsr_push(0xC313);
    turn = TurnAngleToward();
    jsr_pop();
    WR8(OBJ->work_d[slot], turn.equal ? turn.angle : turn.last.value);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    value = RD8(OBJ->work_g[slot]);
    jsr_push(0xC324);
    (void)ScaleByCosine(value);
    jsr_pop();
    WR8(OBJ->vy_hi[slot], RD8(ZP->product.hi));
    WR8(OBJ->vy_lo[slot], RD8(ZP->product.mid));
    jsr_push(0xC331);
    (void)ApplyVelocityY(slot);
    jsr_pop();
    WR8(OBJ->work_g[slot], (uint8_t)(RD8(OBJ->work_g[slot]) + 0x04));
    if (RD8(OBJ->kind[0x10]) == 0x2C && RD8(OBJ->state[0x10]) != 0x06) {
        return;
    }
    WR8(OBJ->kind[slot], 0x9C);
    WR8(OBJ->state[slot], 0);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkFaceNearToState3_12DD(uint8_t slot)
{
    cpu.x = slot;                                     /* the routines called read X */
    call_routine(0xC45D, 0xC482);                     /* WalkByStateList12DD */
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0 && face_player_if_near(slot, 0x60, 0xC46D, 0xC475)) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    RestThenState4_12DD(slot);
}

void abi_WalkFaceNearToState3_12DD(void)
{
    WalkFaceNearToState3_12DD(cpu.x);
}

/*
 * @routine 12DD:5CE AnimateToStep3Spawn12DD
 * @run 71:C5CE
 * WHAT IT DOES: Steps the frame list at $C5F4: when the frame changes to animation step 3 runs
 * StartThreeKind34_12DD; at the list's end clears zRasterEffect and zRasterArg and goes to state 2, substate 0
 * (Stage 0C's overlay).
 * HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; STZs and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AnimateToStep3Spawn12DD(uint8_t slot)
{
    FrameStep step = step_list(slot, 0xC5F4, 0xC5D9);

    if (step == FRAME_LIST_ENDED) {
        WR8(ZP->raster_effect, 0);
        WR8(ZP->raster_arg, 0);
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step == FRAME_CHANGED && RD8(OBJ->anim_step[slot]) == 0x03) {
        StartThreeKind34_12DD(slot);
    }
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartThreeKind34_12DD(uint8_t slot)
{
    uint8_t other;

    WR8(ZP->temp00, 0);
    for (other = 0x48; other < 0x4B; other++) {
        start_numbered(slot, other, 0x34, 0xC604, 0xC609);
        WR8(OBJ->work_d[other], RD8(OBJ->facing_left[slot]));
        INC8(ZP->temp00);
    }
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AnimateToStep4Spawn12DD(uint8_t slot)
{
    FrameStep step = step_list(slot, 0xC63E, 0xC627);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step == FRAME_CHANGED && RD8(OBJ->anim_step[slot]) == 0x04) {
        StartSixteenKind35_12DD(slot);
    }
}

void abi_AnimateToStep4Spawn12DD(void)
{
    AnimateToStep4Spawn12DD(cpu.x);
}

/*
 * @routine 12DD:64B StartSixteenKind35_12DD
 * @run 71:C64B
 * WHAT IT DOES: Starts kind $35 objects at this place in slots $20 to $2F, with OBJ_START_ARG 0 to $0F and
 * OBJ_WORK_I slot $10's facing (Stage 0C's overlay).
 * HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartSixteenKind35_12DD(uint8_t slot)
{
    uint8_t other;

    WR8(ZP->temp00, 0);
    for (other = 0x20; other < 0x30; other++) {
        start_numbered(slot, other, 0x35, 0xC652, 0xC657);
        WR8(OBJ->work_i[other], RD8(OBJ->facing_left[0x10]));
        INC8(ZP->temp00);
    }
}

void abi_StartSixteenKind35_12DD(void)
{
    StartSixteenKind35_12DD(cpu.x);
}

/*
 * @routine 12DE:313 WalkFaceNearToState3_12DE
 * @run 71:CB13
 * WHAT IT DOES: Walks (WalkByTable12DE) with OBJ_WORK_E its facing; when OBJ_WORK_D's low two bits are 0 faces the
 * player and goes to state 3 with the player less than $48 across; otherwise runs RestThenState4_12DE (Stage 0C's
 * overlay).
 * HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WalkFaceNearToState3_12DE(uint8_t slot)
{
    cpu.x = slot;                                     /* the routines called read X */
    call_routine(0xCB16, 0xCB3B);                     /* WalkByTable12DE */
    WR8(OBJ->work_e[slot], RD8(OBJ->facing_left[slot]));
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0 && face_player_if_near(slot, 0x48, 0xCB26, 0xCB2E)) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    RestThenState4_12DE(slot);
}

void abi_WalkFaceNearToState3_12DE(void)
{
    WalkFaceNearToState3_12DE(cpu.x);
}

/*
 * @routine 12DE:51A DripLevelYThenState3_12DE
 * @run 71:CD1A
 * WHAT IT DOES: Runs DripWhileEarly12DE and LevelYWordByWorkD12DE and steps the frame list at $CD3C; at its end
 * clears the word at $3EB8 (RasterWaterWanted, LevelYHi) and goes to state 3, substate 0 (Stage 0C's overlay).
 * HOW: The calls; StepObjectFrames' Z; STZs and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DripLevelYThenState3_12DE(uint8_t slot)
{
    cpu.x = slot;                                     /* the drip reads X */
    call_routine(0xCD1D, 0xCD69);                     /* DripWhileEarly12DE */
    jsr_push(0xCD20);
    LevelYWordByWorkD12DE(slot);
    jsr_pop();
    if (step_list(slot, 0xCD3C, 0xCD2B) == FRAME_LIST_ENDED) {
        WR8(LEVELW->y.hi, 0);
        WR8(LEVELW->y.lo, 0);
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_DripLevelYThenState3_12DE(void)
{
    DripLevelYThenState3_12DE(cpu.x);
}

/*
 * @routine 12DE:545 LevelYWordByWorkD12DE
 * @run 71:CD45
 * WHAT IT DOES: Sets the word at $3EB8 (RasterWaterWanted low, LevelYHi high; ScrollYFromLevelWord copies it to the
 * scroll) from a table by OBJ_WORK_D's low three bits (Stage 0C's overlay).
 * HOW: A doubled index into a word table; two stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more.
 */
enum {
    LevelYWordByWorkD12DEWords = 0xCD59,   /* the word for $3EB8 for each value of OBJ_WORK_D's low three bits: 5, 2, 6, 4, 4, 5, 4, 3 (high bytes 0) */
};

void LevelYWordByWorkD12DE(uint8_t slot)
{
    uint8_t entry;

    entry = (uint8_t)((RD8(OBJ->work_d[slot]) & 0x07) << 1);
    WR8(LEVELW->y.lo, rd8((uint16_t)(LevelYWordByWorkD12DEWords + entry)));
    WR8(LEVELW->y.hi, rd8((uint16_t)(LevelYWordByWorkD12DEWords + 1 + entry)));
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
 * Entry: X the object; Y as the caller left it (CountToSound12DF's sound saves it). Exit: X kept; no caller reads
 * more (it ends an object's handler).
 */
void RunTimerThenStep12DF(uint8_t slot, uint8_t y)
{
    uint8_t state, character, nz;
    bool carry;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);    /* a tail jump */
        return;
    }
    if (state != 1) {
        CountToSound12DF(slot, y);
        return;
    }
    INC8(OBJ->state[slot]);
    character = RD8(ZP->character);
    cpu.x = slot;
    if (character == 0) {
        cpu.a = character;
        run_routine(0xD03B);                          /* TimerFromA_C0 */
        return;
    }
    run_routine(0xD038);                              /* falls into RandomTimerC0 */
}

void abi_RunTimerThenStep12DF(void)
{
    RunTimerThenStep12DF(cpu.x, cpu.y);
}

/*
 * @routine 12DF:041 CountToSound12DF
 * @run 71:D041
 * WHAT IT DOES: Unless zField83 is set, counts OBJ_WORK_D down; at 0 starts script $89 in script slot 5, gives
 * sound command $4F and takes a new random timer. Then, every frame, starts on list channel 4 the list numbered by
 * bits 1 to 3 of ScrollXLo (vector $403C) (Stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1, SoundCommand, BSR to RandomTimerC0, then LSR and AND of ScrollXLo.
 * WAITS: no.
 * Entry: X the object; Y as the caller left it (the sound command saves it). Exit: X kept; no caller reads more (it
 * ends an object's handler).
 */
void CountToSound12DF(uint8_t slot, uint8_t y)
{
    uint8_t list;

    cpu.x = slot;
    cpu.y = y;
    if (RD8(ZP->field83) == 0 && DEC8(OBJ->work_d[slot]) == 0) {
        push8(slot);
        jsr_push(0xD052);
        script_slot_exit_shim(StartScriptSlotKind1(0x89, 0x05));     /* the Y it leaves goes on to the sound */
        jsr_pop();
        slot = pull8();
        cpu.x = slot;
        sound_in_registers(0x4F, 0xD058);
        call_routine(0xD05A, 0xD038);                 /* RandomTimerC0 */
    }
    list = (uint8_t)((RD8(SCROLL->x_lo[0]) >> 1) & 0x07);
    push8(slot);
    jsr_push(0xD066);
    (void)StartListChannelKind3(list, 0x04);
    jsr_pop();
    cpu.x = pull8();
}

void abi_CountToSound12DF(void)
{
    CountToSound12DF(cpu.x, cpu.y);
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
    if (RD8(SCROLLE->x_hi_screen[0]) == 0x01 && RD8(SCROLL->x_lo[0]) < 0xE0 && RD8(SCROLL->x_lo[0]) >= 0x48) {
        WR8(ZP->raster_effect, 0x1D);
        return;
    }
    WR8(ZP->raster_effect, 0x00);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartFrameByArgSet6_12DF(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD08F);
        WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
        WR8(OBJ->sprite_set[slot], 0x06);
    }
}

void abi_StartFrameByArgSet6_12DF(void)
{
    StartFrameByArgSet6_12DF(cpu.x);
}
