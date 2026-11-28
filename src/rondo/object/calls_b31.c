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
#include "calls_b22.h"
#include "calls_b23.h"
#include "calls_b31.h"

static void lda(uint8_t value) { cpu.a = value; abi_nz(value); }

static void cmp(uint8_t reg, uint8_t value)
{
    abi_flag(P_C, reg >= value);
    abi_nz((uint8_t)(reg - value));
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

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint16_t ret)
{
    lda(kind);
    jsr_push(ret);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
}

/* BNE after StepObjectFrames: true when the list ended. */
static bool list_ended(void)
{
    return (cpu.p & P_Z) != 0;
}
/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static bool find_from30(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom30(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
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

static void face_by_side(uint8_t slot, uint16_t column, uint16_t ret)
{
    jsr_push(ret);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8_IDX(column, slot, cpu.a);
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
static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;
    bool marked;

    jsr_push(ret);
    marked = RecordObjectEvent(slot, &stored, &event, &byte);
    abi_ended(l8_of_event(marked, stored, event, byte));
    jsr_pop();
}

/*
 * @routine 1020:190 StartSixDrifting1020
 * @run 71:D990
 * WHAT IT DOES: Starts eight kind $B1 pieces in the eight slots from this one, placed by a table and the scroll, then runs the first.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartSixDrifting1020(uint8_t slot)
{
    lda(RD8(OBJ->start_arg[slot]));
    WR8(ZP->temp00, cpu.a);
    ldy(0x0E);
    lda(cpu.x);
    add_a(0x07, false);
    cpu.x = cpu.a;
    abi_nz(cpu.x);
    do {
        jsr_push(0xD99F);
        ClearObject(cpu.x);
        jsr_pop();
        lda(0xB1);
        WR8(OBJ->kind[cpu.x], cpu.a);
        lda(0x80);
        WR8(OBJ->y_lo[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0xD9D2 + cpu.y)));
        WR8(OBJ->x_lo[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0xD9D3 + cpu.y)));
        WR8(OBJ->x_hi[cpu.x], cpu.a);
        lda(RD8(ZP->temp00));
        WR8(OBJ->start_arg[cpu.x], cpu.a);
        lda(rd8(ScrollXLo));
        lda((uint8_t)(cpu.a & 0x0F));
        lda((uint8_t)(cpu.a ^ 0xFF));
        lda((uint8_t)(cpu.a + 1));
        add_a(RD8(OBJ->x_lo[cpu.x]), false);
        WR8(OBJ->x_lo[cpu.x], cpu.a);
        cpu.x = (uint8_t)(cpu.x - 1);
        abi_nz(cpu.x);
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
    } while ((cpu.p & P_N) == 0);
    cpu.x = (uint8_t)(cpu.x + 1);
    abi_nz(cpu.x);
    DriftingBackground1020(cpu.x);
}

void abi_StartSixDrifting1020(void)
{
    StartSixDrifting1020(cpu.x);
}

/*
 * @routine 161C:55B SpitNumbered161C
 * @run 70:BD5B
 * WHAT IT DOES: While the list runs, every fourth count spits a numbered kind $49 object; at its end state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpitNumbered161C(uint8_t slot)
{
    step_list(slot, 0xBD9E, true, 0xBD66);
    if (list_ended()) {
        lda(0x20);
        WR8(OBJ->work_d[slot], cpu.a);
        lda(0x05);
        WR8(OBJ->state[slot], cpu.a);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xBD72)) {
        return;
    }
    sound(0x11, 0xBD79);
    start_at_place(0x49, 0xBD7E);
    lda(RD8(OBJ->work_i[slot]));
    lda((uint8_t)(cpu.a & 0x07));
    WR8(OBJ->work_d[cpu.y], cpu.a);
    INC8(OBJ->work_i[slot]);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->facing_left[cpu.y], cpu.a);
}

void abi_SpitNumbered161C(void)
{
    SpitNumbered161C(cpu.x);
}

/*
 * @routine 13FB:4D9 PaceTowardUnlessLeader13FB
 * @run 70:B4D9
 * WHAT IT DOES: Nearer than $60 (or at the far limit, turned round) walks; unless slot $11 is in state 3, after $40 counts state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PaceTowardUnlessLeader13FB(uint8_t slot)
{
    lda(0x01);
    WR8(OBJ->work_l[slot], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_j[slot], cpu.a);
    near_x(slot, 0xB4E7);
    cmp(cpu.a, 0xFF);
    if (cpu.a >= 0xFF) {
        lda(RD8(OBJ->work_j[slot]));
        lda((uint8_t)(cpu.a ^ 0x01));
        WR8(OBJ->work_j[slot], cpu.a);
        call_routine(0xB4FC, 0xB525);
    } else {
        cmp(cpu.a, 0x60);
        if (cpu.a < 0x60) {
            call_routine(0xB4FC, 0xB525);
        }
    }
    face_by_side(slot, COL(OBJ->facing_left), 0xB4FF);
    lda(RD8(OBJ->state[0x11]));
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        return;
    }
    lda(RD8(OBJ->work_g[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_g[slot]));
        return;
    }
    WR8(OBJ->work_l[slot], 0);
    lda(0x40);
    WR8(OBJ->work_g[slot], cpu.a);
    lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_PaceTowardUnlessLeader13FB(void)
{
    PaceTowardUnlessLeader13FB(cpu.x);
}

/*
 * @routine 101E:4F5 OrbitUntilLanding101E
 * @run 71:CCF5
 * WHAT IT DOES: Turns toward slot $10's angle and flies round it, probing for ground at the bottom (sound $19); until $10 stops, then two states back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitUntilLanding101E(uint8_t slot)
{
    call_routine(0xCCF8, 0xCC2B);
    lda(RD8(OBJ->work_e[slot]));
    lda((uint8_t)(cpu.a & 0xF8));
    cmp(cpu.a, RD8(OBJ->work_d[0x10]));
    if (cpu.a != RD8(OBJ->work_d[0x10])) {
        ldy(RD8(OBJ->facing_left[0x10]));
        lda(RD8(OBJ->work_e[slot]));
        add_a(rd8((uint16_t)(0xCD51 + cpu.y)), false);
        WR8(OBJ->work_e[slot], cpu.a);
    } else {
        lda(RD8(OBJ->work_d[slot]));
        cmp(cpu.a, 0x0E);
        if (cpu.a == 0x0E) {
            lda(RD8(OBJ->work_j[slot]));
            if (cpu.a == 0) {
                INC8(OBJ->work_j[slot]);
                lda(0x00);
                WR8(ZP->product.mid, cpu.a);
                lda(0x03);
                jsr_push(0xCD1A);
                probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
                jsr_pop();
                lda((uint8_t)(cpu.a & 0x03));
                if (cpu.a != 0) {
                    sound(0x19, 0xCD23);
                    call_routine(0xCD26, 0xCD53);
                }
            }
        }
    }
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->work_i[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    velocity_from_a(slot, 0xCD42);
    move(slot, 0xCD45);
    lda(RD8(OBJ->work_m[0x10]));
    if (cpu.a != 0) {
        return;
    }
    DEC8(OBJ->state[slot]);
    abi_nz(DEC8(OBJ->state[slot]));
}

void abi_OrbitUntilLanding101E(void)
{
    OrbitUntilLanding101E(cpu.x);
}

/*
 * @routine 117C:3EB StopOffscreenThenTurn117C
 * @run 70:BBEB
 * WHAT IT DOES: Stops (gone if far off screen), then after $20 counts faces the player and goes on; then $BC50.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopOffscreenThenTurn117C(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        restart_animation(slot);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        lda(0x20);
        WR8(OBJ->work_e[slot], cpu.a);
        INC8(OBJ->substate[slot]);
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
            ClearObject(slot);
            return;
        }
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0xC0);
        if (cpu.a >= 0xC0) {
            return;
        }
        ClearObject(slot);
        return;
    }
    step_list(slot, 0xBC47, true, 0xBC2C);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        face_by_side(slot, COL(OBJ->facing_left), 0xBC34);
        lda(0x40);
        WR8(OBJ->work_e[slot], cpu.a);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
    }
    run_routine(0xBC50);
}

void abi_StopOffscreenThenTurn117C(void)
{
    StopOffscreenThenTurn117C(cpu.x);
}

/*
 * @routine 0EC0:436 StepThenCarry0EC0
 * @run 71:DC36
 * WHAT IT DOES: Runs the platform's steps; unless OBJ_WORK_E counts, then carries the player (PlatformCarry0EC0).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StepThenCarry0EC0(uint8_t slot)
{
    call_routine(0xDC39, 0xDD30);
    lda(0xBC);
    call_routine(0xDC3E, 0xDC93);
    call_routine(0xDC41, 0xDCBF);
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_e[slot]));
        return;
    }
    PlatformCarry0EC0(slot);
}

void abi_StepThenCarry0EC0(void)
{
    StepThenCarry0EC0(cpu.x);
}

/*
 * @routine 10CD:358 OpenVerticalShaft10CD
 * @run 71:C358
 * WHAT IT DOES: Pushes the player up until the scroll reaches the top; then the level turns horizontal with its object stream at $B229.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OpenVerticalShaft10CD(uint8_t slot)
{
    lda(rd8(ScrollYLo));
    if (cpu.a != 0) {
        lda(0xFF);
        wr8(zPushYHi, cpu.a);
        lda(0x09);
        wr8(zPlayerPush, cpu.a);
        return;
    }
    wr8(ScrollYFrac, 0);
    lda(0x01);
    WR8(OBJ->work_e[0], cpu.a);
    lda(0x0C);
    wr8(CameraMode, cpu.a);
    lda(0x1C);
    wr8(zRasterEffect, cpu.a);
    lda(0x01);
    wr8(ScrollXMinHi, cpu.a);
    lda(0x06);
    wr8(ScrollXMaxHi, cpu.a);
    lda(0x00);
    wr8(LevelAxis, cpu.a);
    lda(0x29);
    wr8(LevelStreamLo, cpu.a);
    lda(0xB2);
    wr8(LevelStreamHi, cpu.a);
    RMW8(ZP->field8e, old, old | 0x10);
    sound(0xFE, 0xC397);
    record_event(slot, 0xC39A);
    ClearObject(slot);
}

void abi_OpenVerticalShaft10CD(void)
{
    OpenVerticalShaft10CD(cpu.x);
}
