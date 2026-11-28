/*
 * Routines of Stage 0E's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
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
#include "stage0e_objects_c.h"

/*
 * @routine 160E:0FB ResetScrollAndSetUpSection160E
 * @run 6B:88FB
 * WHAT IT DOES: Keeps ScrollXHiScreen and ScrollXLo in zBiosAl-Ah, clears the scroll bytes from ScrollXFrac and the
 * column blocks and the player's sprite flip, loads the section's entry (LoadStageEntryU, zField8E kept), maps
 * overlay bank 7 and runs StageSetUpScroll; when the table says the raster effect needs it, clears again, loads the
 * entry again and runs StageSetUpScrollByEffect; then clears once more and runs into LoadStageEntryU (Stage 0E's
 * overlay).
 * HOW: TAI fills from KernelZeros ($30 and $88 bytes), PHA/PLA of zField8E around the loads, a table read by
 * zRasterEffect.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    ResetScrollAndSetUpSection160EByEffect = 0x88CE,   /* 1 when the raster effect needs the second set-up, 0 not, for each zRasterEffect */
};

void ResetScrollAndSetUpSection160E(void)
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
    op_lda(rd8((uint16_t)(ResetScrollAndSetUpSection160EByEffect + cpu.y)));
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

void abi_ResetScrollAndSetUpSection160E(void)
{
    ResetScrollAndSetUpSection160E();
}

/*
 * @routine 161B:3B7 HeadForRandomPoint161B
 * @run 70:B3B7
 * WHAT IT DOES: Counts OBJ_WORK_K down; at zero reloads it with $60 to $9F at random, sets OBJ_WORK_D $30 and steps
 * the state on (substate 0). Otherwise animates, every 32 counts of OBJ_WORK_E turns by its side of the player,
 * every $30 to $6F frames picks one of eight points at random (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed
 * OBJ_WORK_G-H, turns that angle two steps toward the point, and speeds up by $10/256 to $1C0 while within 4 of the
 * point's angle, else slows by $10/256 to $80 (Stage 0E's overlay).
 * HOW: DEC and NextRandom; StepObjectFrames with the list at $B52A, SideOfPlayer, SetVelocityFromAngle and
 * ApplyVelocity, a four-byte table read by OBJ_WORK_I, AngleToPoint, TurnAngleToward (even angles), 16-bit adds and
 * subtracts.
 * WAITS: no.
 * Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
enum {
    HeadForRandomPoint161BPoints = 0xB49E,   /* a point's X then Y, a word each, for each OBJ_WORK_I 0 to 7 */
};

void HeadForRandomPoint161B(uint8_t slot)
{
    RMW8(OBJ->work_k[slot], v, f_dec(v));
    if (flag_z()) {
        jsr_push(0xB3BF);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x3F);
        op_clc();
        op_adc(0x60);
        WR8(OBJ->work_k[slot], cpu.a);
        op_lda(0x30);
        WR8(OBJ->work_d[slot], cpu.a);
        RMW8(OBJ->state[slot], v, f_inc(v));
        WR8(OBJ->substate[slot], 0);
        return;
    }
    op_lda(RD8(OBJ->work_e[slot]));
    op_and(0x1F);
    if (flag_z()) {
        jsr_push(0xB3DD);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        op_and(0x01);
        WR8(OBJ->facing_left[slot], cpu.a);
    }
    op_lda(0x2A);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xB5);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xB3ED);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_j[slot]));
    if (flag_z()) {
        jsr_push(0xB3F5);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x3F);
        op_clc();
        op_adc(0x30);
        WR8(OBJ->work_j[slot], cpu.a);
        jsr_push(0xB400);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x07);
        WR8(OBJ->work_i[slot], cpu.a);
    }
    RMW8(OBJ->work_j[slot], v, f_dec(v));
    op_lda(RD8(OBJ->work_h[slot]));
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xB418);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xB41B);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_i[slot]));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(HeadForRandomPoint161BPoints + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    op_lda(rd8((uint16_t)(HeadForRandomPoint161BPoints + 1 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    op_lda(rd8((uint16_t)(HeadForRandomPoint161BPoints + 2 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    op_lda(rd8((uint16_t)(HeadForRandomPoint161BPoints + 3 + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    jsr_push(0xB438);
    angle_exit_shim(AngleToPoint(slot));
    jsr_pop();
    WR8(ZP->temp02, cpu.a);
    op_lda(0x02);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xB446);
    turn_angle_exit_shim(TurnAngleToward());
    jsr_pop();
    op_and(0xFE);
    WR8(OBJ->work_f[slot], cpu.a);
    op_sec();
    op_sbc(RD8(ZP->temp02));
    op_clc();
    op_adc(0x04);
    op_cmp(0x08);
    if (flag_c()) {
        goto at_B480;
    }
    op_lda(RD8(OBJ->work_g[slot]));
    op_cmp(0x01);
    if (flag_c()) {
        op_lda(RD8(OBJ->work_h[slot]));
        op_cmp(0xC0);
        if (flag_c()) {
            op_lda(0x01);
            WR8(OBJ->work_g[slot], cpu.a);
            op_lda(0xC0);
            WR8(OBJ->work_h[slot], cpu.a);
            return;
        }
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_clc();
    op_adc(0x10);
    WR8(OBJ->work_h[slot], cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    op_adc(0x00);
    WR8(OBJ->work_g[slot], cpu.a);
at_B47F:
    return;
at_B480:
    op_lda(RD8(OBJ->work_g[slot]));
    if (flag_z()) {
        op_lda(RD8(OBJ->work_h[slot]));
        op_cmp(0x80);
        if (!flag_c()) {
            goto at_B47F;
        }
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_sec();
    op_sbc(0x10);
    WR8(OBJ->work_h[slot], cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    op_sbc(0x00);
    WR8(OBJ->work_g[slot], cpu.a);
}

void abi_HeadForRandomPoint161B(void)
{
    HeadForRandomPoint161B(cpu.x);
}

/*
 * @routine 161B:7C6 State6WhenBit7_161B
 * @run 70:B7C6
 * WHAT IT DOES: With bit 7 of the object's hit flags set, goes to state 6 (Stage 0E's overlay).
 * HOW: LDA, AND, STA.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void State6WhenBit7_161B(uint8_t slot)
{
    op_lda(RD8(OBJ->hit_status[slot]));
    op_and(0x80);
    if (!flag_z()) {
        op_lda(0x06);
        WR8(OBJ->state[slot], cpu.a);
    }
}

void abi_State6WhenBit7_161B(void)
{
    State6WhenBit7_161B(cpu.x);
}

/*
 * @routine 161B:7D3 StartWorkD50_161B
 * @run 70:B7D3
 * WHAT IT DOES: Starts the object with OBJ_WORK_D $50 and OBJ_WORK_E and OBJ_WORK_F 0 (Stage 0E's overlay).
 * HOW: LoadObjectRecord and stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartWorkD50_161B(uint8_t slot)
{
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xB7D6);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0x50);
    WR8(OBJ->work_d[slot], cpu.a);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_f[slot], 0);
}

void abi_StartWorkD50_161B(void)
{
    StartWorkD50_161B(cpu.x);
}

/*
 * @routine 161B:7E2 LandThenNextState161B
 * @run 70:B7E2
 * WHAT IT DOES: Falls and lands with probe height 4, stepping the state on when it lands (Stage 0E's overlay).
 * HOW: StopOnLanding's carry, INC.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void LandThenNextState161B(uint8_t slot)
{
    op_lda(0x04);
    jsr_push(0xB7E7);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_FLOOR);
    jsr_pop();
    if (flag_c()) {
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_LandThenNextState161B(void)
{
    LandThenNextState161B(cpu.x);
}

/*
 * @routine 161B:7ED DriftTowardUntilNear161B
 * @run 70:B7ED
 * WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E the side of the player, goes to state 3 once the
 * player is less than $4C away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void DriftTowardUntilNear161B(void)
{
    call_routine(0xB7F0, 0xB807);
    jsr_push(0xB7F3);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xB7FB);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x4C);
    if (!flag_c()) {
        op_lda(0x03);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    CheckGroundAhead161C(cpu.x);
}

void abi_DriftTowardUntilNear161B(void)
{
    DriftTowardUntilNear161B();
}

/*
 * @routine 161C:097 CheckGroundAhead161C
 * @run 70:B897
 * WHAT IT DOES: Probes the floor; unless all three columns have floor, or when a wall probe finds a wall, restarts
 * the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at zero restarts the animation in
 * state 4 (Stage 0E's overlay).
 * HOW: ProbeTerrain request 9, an AND of the three TileHit bytes, ProbeTerrain request $22, stores or DEC.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void CheckGroundAhead161C(uint8_t slot)
{
    op_lda(0x04);
    WR8(ZP->product.mid, cpu.a);
    op_lda(0x09);
    jsr_push(0xB8A0);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
    op_lda(RD8(LEVEL->tile_hit[0]));
    op_and(RD8(LEVEL->tile_hit[1]));
    op_and(RD8(LEVEL->tile_hit[2]));
    op_and(0x01);
    if (!flag_z()) {
        op_lda(0x04);
        WR8(ZP->product.mid, cpu.a);
        op_lda(0x22);
        jsr_push(0xB8B6);
        probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
        jsr_pop();
        op_and(0x02);
        if (flag_z()) {
            goto at_B8C9;
        }
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    WR8(OBJ->substate[slot], 0);
    op_lda(0x05);
    WR8(OBJ->state[slot], cpu.a);
    return;
at_B8C9:
    RMW8(OBJ->work_d[slot], v, f_dec(v));
    if (flag_z()) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        op_lda(0x04);
        WR8(OBJ->state[slot], cpu.a);
    }
}

void abi_CheckGroundAhead161C(void)
{
    CheckGroundAhead161C(cpu.x);
}

/*
 * @routine 161C:0DA DriftAwayUntilFar161C
 * @run 70:B8DA
 * WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E away from the player, goes to state 2 once the player
 * is $6C or more away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer flipped, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void DriftAwayUntilFar161C(void)
{
    call_routine(0xB8DD, 0xB807);
    jsr_push(0xB8E0);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x01);
    op_eor(0x01);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xB8EA);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x6C);
    if (flag_c()) {
        op_lda(0x02);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    CheckGroundAhead161C(cpu.x);
}

void abi_DriftAwayUntilFar161C(void)
{
    DriftAwayUntilFar161C();
}

/*
 * @routine 161C:17D LandThenNextSubstate161C
 * @run 70:B97D
 * WHAT IT DOES: Falls and lands with probe height 4, stepping the substate on when it lands (Stage 0E's overlay).
 * HOW: StopOnLanding's carry, INC.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
void LandThenNextSubstate161C(uint8_t slot)
{
    op_lda(0x04);
    jsr_push(0xB982);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), STAGE_C_PROBE_FLOOR);
    jsr_pop();
    if (flag_c()) {
        RMW8(OBJ->substate[slot], v, f_inc(v));
    }
}

void abi_LandThenNextSubstate161C(void)
{
    LandThenNextSubstate161C(cpu.x);
}

/*
 * @routine 161C:41A StepTowardUntilNear161C
 * @run 70:BC1A
 * WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E the same, goes to
 * state 5 once the player is less than $4C away, then counts down (CountDownToState6_161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void StepTowardUntilNear161C(void)
{
    call_routine(0xBC1D, 0xBC37);
    jsr_push(0xBC20);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[cpu.x], cpu.a);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xBC2B);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x4C);
    if (!flag_c()) {
        op_lda(0x05);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    CountDownToState6_161C(cpu.x);
}

void abi_StepTowardUntilNear161C(void)
{
    StepTowardUntilNear161C();
}

/*
 * @routine 161C:47F CountDownToState6_161C
 * @run 70:BC7F
 * WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 goes to state 6, substate 0 (Stage 0E's overlay).
 * HOW: DEC or stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountDownToState6_161C(uint8_t slot)
{
    op_lda(RD8(OBJ->work_d[slot]));
    if (!flag_z()) {
        RMW8(OBJ->work_d[slot], v, f_dec(v));
        return;
    }
    op_lda(0x06);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountDownToState6_161C(void)
{
    CountDownToState6_161C(cpu.x);
}

/*
 * @routine 161C:491 StepAwayUntilFar161C
 * @run 70:BC91
 * WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E away from the
 * player, goes to state 4 once the player is $6C or more away, then counts down (CountDownToState6_161C) (Stage
 * 0E's overlay).
 * HOW: A call, SideOfPlayer and its flip, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void StepAwayUntilFar161C(void)
{
    call_routine(0xBC94, 0xBC37);
    jsr_push(0xBC97);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[cpu.x], cpu.a);
    op_eor(0x01);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    jsr_push(0xBCA4);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x6C);
    if (flag_c()) {
        op_lda(0x04);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
    CountDownToState6_161C(cpu.x);
}

void abi_StepAwayUntilFar161C(void)
{
    StepAwayUntilFar161C();
}

/*
 * @routine 161C:4C8 AlternateSubstate1Or2_161C
 * @run 70:BCC8
 * WHAT IT DOES: Restarts the animation and goes to substate 1 or 2 by OBJ_WORK_G's bit 0, counting OBJ_WORK_G up
 * (Stage 0E's overlay).
 * HOW: Stores, an AND and INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void AlternateSubstate1Or2_161C(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(RD8(OBJ->work_g[slot]));
    op_and(0x01);
    cpu.a = f_inc(cpu.a);
    WR8(OBJ->substate[slot], cpu.a);
    RMW8(OBJ->work_g[slot], v, f_inc(v));
}

void abi_AlternateSubstate1Or2_161C(void)
{
    AlternateSubstate1Or2_161C(cpu.x);
}

/*
 * @routine 161C:7DA FindObjectNear161C
 * @run 70:BFDA
 * WHAT IT DOES: Looks through slots 1 to $F for an object on the first screen whose hit box point (its X plus
 * OBJ_HITBOX_DX turned by its facing) is less than $3C across and $30 up or down from this object; the first found
 * goes in OBJ_WORK_L (Stage 0E's overlay).
 * HOW: A loop over Y with absolute differences of the low bytes.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: C set and OBJ_WORK_L the slot when one is found, C clear (Y
 * $10) when none.
 */
void FindObjectNear161C(uint8_t slot)
{
    op_ldy(0x01);
    do {
        op_lda(RD8(OBJ->kind[cpu.y]));
        if (!flag_z()) {
            op_lda(RD8(OBJ->x_hi[cpu.y]));
            op_ora(RD8(OBJ->y_hi[cpu.y]));
            if (flag_z()) {
                op_lda(RD8(OBJ->hitbox_dx[cpu.y]));
                WR8(ZP->temp00, cpu.a);
                op_lda(RD8(OBJ->facing_left[cpu.y]));
                if (!flag_z()) {
                    op_lda(RD8(ZP->temp00));
                    op_eor(0xFF);
                    cpu.a = f_inc(cpu.a);
                    WR8(ZP->temp00, cpu.a);
                }
                op_lda(RD8(OBJ->x_lo[cpu.y]));
                op_clc();
                op_adc(RD8(ZP->temp00));
                op_sec();
                op_sbc(RD8(OBJ->x_lo[slot]));
                if (!flag_c()) {
                    op_eor(0xFF);
                    cpu.a = f_inc(cpu.a);
                }
                op_cmp(0x3C);
                if (!flag_c()) {
                    op_lda(RD8(OBJ->y_lo[cpu.y]));
                    op_sec();
                    op_sbc(RD8(OBJ->y_lo[slot]));
                    if (!flag_c()) {
                        op_eor(0xFF);
                        cpu.a = f_inc(cpu.a);
                    }
                    op_cmp(0x30);
                    if (!flag_c()) {
                        op_tya();
                        WR8(OBJ->work_l[slot], cpu.a);
                        op_sec();
                        return;
                    }
                }
            }
        }
        op_iny();
        op_cpy(0x10);
    } while (!flag_c());
    op_clc();
}

void abi_FindObjectNear161C(void)
{
    FindObjectNear161C(cpu.x);
}

/*
 * @routine 161D:089 WaitLevelWithPlayer161D
 * @run 71:C089
 * @stop C0B2
 * WHAT IT DOES: Turns by its side of the player; in substate 0 animates, and once the player is less than $18 away
 * along Y restarts the animation and steps the substate on; in any other substate runs StartKind4BAtListEnd161D
 * (Stage 0E's overlay).
 * HOW: SideOfPlayer, StepObjectFrames with the list at $C0B2, DistanceYToPlayer and a compare.
 * WAITS: no.
 * Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void WaitLevelWithPlayer161D(uint8_t slot)
{
    jsr_push(0xC08C);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
    op_lda(RD8(OBJ->substate[slot]));
    if (!flag_z()) {
        StartKind4BAtListEnd161D(slot);
        return;
    }
    op_lda(0xB2);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC0);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC0A1);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    jsr_push(0xC0A4);
    distance_exit_shim(DistanceYToPlayer(slot));
    jsr_pop();
    op_cmp(0x18);
    if (!flag_c()) {
        WR8(OBJ->anim_step[slot], 0);
        WR8(OBJ->anim_timer[slot], 0);
        RMW8(OBJ->substate[slot], v, f_inc(v));
    }
}

void abi_WaitLevelWithPlayer161D(void)
{
    WaitLevelWithPlayer161D(cpu.x);
}

/*
 * @routine 161D:0BD StartKind4BAtListEnd161D
 * @run 71:C0BD
 * WHAT IT DOES: Animates; when the list ends, starts an object of kind $4B at its place in slot $12 and steps the
 * state on, substate 0 (Stage 0E's overlay).
 * HOW: StepObjectFrames with the list at $C0DB, ClearObjectInY and StartObjectAtPlace, stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartKind4BAtListEnd161D(uint8_t slot)
{
    op_lda(0xDB);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC0);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC0C8);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (flag_z()) {
        op_ldy(0x12);
        jsr_push(0xC0CF);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x4B);
        jsr_push(0xC0D4);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, slot, cpu.y));
        jsr_pop();
        RMW8(OBJ->state[slot], v, f_inc(v));
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_StartKind4BAtListEnd161D(void)
{
    StartKind4BAtListEnd161D(cpu.x);
}

/*
 * @routine 161D:0F0 CountDownThenState3_161D
 * @run 71:C0F0
 * WHAT IT DOES: Every eighth count of OBJ_WORK_E plays sound $22 when on the first screen; counts OBJ_WORK_K down,
 * at zero restarts the animation with OBJ_WORK_K $C0 in state 3, substate 4, else runs HeadForPointByArg161D (Stage
 * 0E's overlay).
 * HOW: An AND, SoundIfOnFirstScreen, DEC, stores or the branch.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void CountDownThenState3_161D(uint8_t slot)
{
    op_lda(RD8(OBJ->work_e[slot]));
    op_and(0x07);
    if (flag_z()) {
        op_lda(0x22);
        jsr_push(0xC0FC);
        sound_if_on_first_screen_exit_shim(SoundIfOnFirstScreen(cpu.a, slot, cpu.y));
        jsr_pop();
    }
    RMW8(OBJ->work_k[slot], v, f_dec(v));
    if (!flag_z()) {
        HeadForPointByArg161D(slot);
        return;
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(0xC0);
    WR8(OBJ->work_k[slot], cpu.a);
    op_lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    op_lda(0x04);
    WR8(OBJ->substate[slot], cpu.a);
}

void abi_CountDownThenState3_161D(void)
{
    CountDownThenState3_161D(cpu.x);
}

/*
 * @routine 161D:117 HeadForPointByArg161D
 * @run 71:C117
 * WHAT IT DOES: Turns by its side of the player and animates, moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H,
 * turns that angle four steps toward a point OBJ_START_ARG picks (a level place less the scroll's Y), and speeds up
 * by $18/256 to $240 while within 4 of the point's angle, else slows by $10/256 to $E0 (Stage 0E's overlay).
 * HOW: SideOfPlayer, StepObjectFrames with the list at $C1D0, SetVelocityFromAngle and ApplyVelocity, a four-byte
 * table read less ScrollYLo and ScrollYHiScreen, AngleToPoint, TurnAngleToward (multiples of 4), 16-bit adds and
 * subtracts.
 * WAITS: no.
 * Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
enum {
    HeadForPointByArg161DPoints = 0xC1C8,   /* the point's X then Y in the level, a word each, per OBJ_START_ARG */
};

void HeadForPointByArg161D(uint8_t slot)
{
    jsr_push(0xC11A);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
    op_lda(0xD0);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC1);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC12A);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_h[slot]));
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xC13A);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xC13D);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->start_arg[slot]));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(HeadForPointByArg161DPoints + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    op_lda(rd8((uint16_t)(HeadForPointByArg161DPoints + 1 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    op_lda(rd8((uint16_t)(HeadForPointByArg161DPoints + 2 + cpu.y)));
    op_sec();
    op_sbc(RD8(SCROLL->y_lo[0x00]));
    WR8(ZP->temp0a, cpu.a);
    op_lda(rd8((uint16_t)(HeadForPointByArg161DPoints + 3 + cpu.y)));
    op_sec();
    op_sbc(RD8(SCROLLE->y_hi_screen[0x00]));
    WR8(ZP->temp0b, cpu.a);
    jsr_push(0xC162);
    angle_exit_shim(AngleToPoint(slot));
    jsr_pop();
    WR8(ZP->temp02, cpu.a);
    op_lda(0x04);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xC170);
    turn_angle_exit_shim(TurnAngleToward());
    jsr_pop();
    op_and(0xFC);
    WR8(OBJ->work_f[slot], cpu.a);
    op_sec();
    op_sbc(RD8(ZP->temp02));
    op_clc();
    op_adc(0x04);
    op_cmp(0x08);
    if (flag_c()) {
        goto at_C1AA;
    }
    op_lda(RD8(OBJ->work_g[slot]));
    op_cmp(0x02);
    if (flag_c()) {
        op_lda(RD8(OBJ->work_h[slot]));
        op_cmp(0x40);
        if (flag_c()) {
            op_lda(0x02);
            WR8(OBJ->work_g[slot], cpu.a);
            op_lda(0x40);
            WR8(OBJ->work_h[slot], cpu.a);
            return;
        }
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_clc();
    op_adc(0x18);
    WR8(OBJ->work_h[slot], cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    op_adc(0x00);
    WR8(OBJ->work_g[slot], cpu.a);
at_C1A9:
    return;
at_C1AA:
    op_lda(RD8(OBJ->work_g[slot]));
    if (flag_z()) {
        op_lda(RD8(OBJ->work_h[slot]));
        op_cmp(0xE0);
        if (!flag_c()) {
            goto at_C1A9;
        }
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_sec();
    op_sbc(0x10);
    WR8(OBJ->work_h[slot], cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    op_sbc(0x00);
    WR8(OBJ->work_g[slot], cpu.a);
}

void abi_HeadForPointByArg161D(void)
{
    HeadForPointByArg161D(cpu.x);
}

/*
 * @routine 161D:1FB ClearHoldSetRise161D
 * @run 71:C1FB
 * WHAT IT DOES: Clears OBJ_WORK_N (the hold of HoldPlayerOnLightHit161D), sets OBJ_WORK_K $C0 and Y speed $FC00 and
 * steps the substate on (Stage 0E's overlay).
 * HOW: Stores and INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ClearHoldSetRise161D(uint8_t slot)
{
    WR8(OBJ->work_n[slot], 0);
    op_lda(0xC0);
    WR8(OBJ->work_k[slot], cpu.a);
    op_lda(0x00);
    WR8(OBJ->vy_lo[slot], cpu.a);
    op_lda(0xFC);
    WR8(OBJ->vy_hi[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_ClearHoldSetRise161D(void)
{
    ClearHoldSetRise161D(cpu.x);
}

/*
 * @routine 161D:243 MoveWhileAbovePlayer161D
 * @run 71:C243
 * WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D and moves; once it holds the player sets OBJ_WORK_D $30 and
 * substate 5; otherwise, when it is not above the player or OBJ_WORK_D counts down to zero, restarts the animation
 * with OBJ_WORK_D $18 and steps the substate on (Stage 0E's overlay).
 * HOW: StepObjectFrames with the list at $C238, a call, ApplyVelocity, a test of OBJ_WORK_N, SideOfPlayer's bit 1,
 * DEC.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void MoveWhileAbovePlayer161D(void)
{
    op_lda(0x38);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC2);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC24E);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    jsr_push(0xC251);
    HoldPlayerOnLightHit161D();
    jsr_pop();
    jsr_push(0xC254);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->work_n[cpu.x]));
    if (!flag_z()) {
        op_lda(0x30);
        WR8(OBJ->work_d[cpu.x], cpu.a);
        op_lda(0x05);
        WR8(OBJ->substate[cpu.x], cpu.a);
        return;
    }
    jsr_push(0xC267);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    op_and(0x02);
    if (!flag_z()) {
        RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
        if (!flag_z()) {
            goto at_C27E;
        }
    }
    WR8(OBJ->anim_step[cpu.x], 0);
    WR8(OBJ->anim_timer[cpu.x], 0);
    op_lda(0x18);
    WR8(OBJ->work_d[cpu.x], cpu.a);
    RMW8(OBJ->substate[cpu.x], v, f_inc(v));
at_C27E:
    ;
}

void abi_MoveWhileAbovePlayer161D(void)
{
    MoveWhileAbovePlayer161D();
}

/*
 * @routine 161D:292 HeadForPointThenState2_161D
 * @run 71:C292
 * WHAT IT DOES: Runs HeadForPointByArg161D and counts OBJ_WORK_D down; at zero goes to state 2, substate 0 (Stage
 * 0E's overlay).
 * HOW: A call, DEC, stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void HeadForPointThenState2_161D(uint8_t slot)
{
    jsr_push(0xC295);
    HeadForPointByArg161D(slot);
    jsr_pop();
    RMW8(OBJ->work_d[slot], v, f_dec(v));
    if (flag_z()) {
        op_lda(0x02);
        WR8(OBJ->state[slot], cpu.a);
        WR8(OBJ->substate[slot], 0);
    }
}

void abi_HeadForPointThenState2_161D(void)
{
    HeadForPointThenState2_161D(cpu.x);
}

/*
 * @routine 161D:2D5 RiseFacingByArg161D
 * @run 71:C2D5
 * WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D, faces as OBJ_START_ARG picks and moves up a pixel; counts
 * OBJ_WORK_D down and at zero restarts the animation and steps the substate on (Stage 0E's overlay).
 * HOW: StepObjectFrames with the list at $C238, a call, a table read, ApplyVelocityY with speed $FF00, DEC.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    RiseFacingByArg161DFacings = 0xC308,   /* OBJ_FACING_LEFT for each OBJ_START_ARG */
};

void RiseFacingByArg161D(void)
{
    op_lda(0x38);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC2);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC2E0);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    jsr_push(0xC2E3);
    HoldPlayerOnLightHit161D();
    jsr_pop();
    op_ldy(RD8(OBJ->start_arg[cpu.x]));
    op_lda(rd8((uint16_t)(RiseFacingByArg161DFacings + cpu.y)));
    WR8(OBJ->facing_left[cpu.x], cpu.a);
    op_lda(0xFF);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(0x00);
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    jsr_push(0xC2F9);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
    if (flag_z()) {
        WR8(OBJ->anim_step[cpu.x], 0);
        WR8(OBJ->anim_timer[cpu.x], 0);
        RMW8(OBJ->substate[cpu.x], v, f_inc(v));
    }
}

void abi_RiseFacingByArg161D(void)
{
    RiseFacingByArg161D();
}

/*
 * @routine 161D:30A LaunchPlayerAtStep3_161D
 * @run 71:C30A
 * WHAT IT DOES: Before animation step 3 runs HoldPlayerOnLightHit161D; animates, and when the list moves to step 3
 * gives the player an X speed OBJ_START_ARG picks and Y speed $F900; when the list ends sets OBJ_WORK_D $40 and
 * substate 3 (Stage 0E's overlay).
 * HOW: A compare of OBJ_ANIM_STEP, StepObjectFrames with the list at $C351 and its flags, stores into slot 0's
 * speed.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    LaunchPlayerAtStep3_161DSpeeds = 0xC362,   /* the player's X speed for each OBJ_START_ARG, a word each */
};

void LaunchPlayerAtStep3_161D(void)
{
    op_lda(RD8(OBJ->anim_step[cpu.x]));
    op_cmp(0x03);
    if (!flag_c()) {
        jsr_push(0xC314);
        HoldPlayerOnLightHit161D();
        jsr_pop();
    }
    op_lda(0x51);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xC3);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC31F);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (!flag_z()) {
        if (!flag_c()) {
            goto at_C350;
        }
        op_lda(RD8(OBJ->anim_step[cpu.x]));
        op_cmp(0x03);
        if (!flag_z()) {
            goto at_C350;
        }
        op_lda(RD8(OBJ->start_arg[cpu.x]));
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(rd8((uint16_t)(LaunchPlayerAtStep3_161DSpeeds + cpu.y)));
        WR8(OBJ->vx_lo[0x00], cpu.a);
        op_lda(rd8((uint16_t)(LaunchPlayerAtStep3_161DSpeeds + 1 + cpu.y)));
        WR8(OBJ->vx_hi[0x00], cpu.a);
        op_lda(0xF9);
        WR8(OBJ->vy_hi[0x00], cpu.a);
        op_lda(0x00);
        WR8(OBJ->vy_lo[0x00], cpu.a);
        return;
    }
    op_lda(0x40);
    WR8(OBJ->work_d[cpu.x], cpu.a);
    op_lda(0x03);
    WR8(OBJ->substate[cpu.x], cpu.a);
at_C350:
    ;
}

void abi_LaunchPlayerAtStep3_161D(void)
{
    LaunchPlayerAtStep3_161D();
}

/*
 * @routine 161D:507 HoldPlayerOnLightHit161D
 * @run 71:C507
 * WHAT IT DOES: Outside sub-mode 4: with OBJ_WORK_N clear, a hit of 1 to 4 taken this frame stores the player's X
 * and Y offsets from the object in OBJ_WORK_O-P and sets OBJ_WORK_N; with OBJ_WORK_N set, puts the player at the
 * object's place moved by those offsets, steps the X offset a pixel toward the value OBJ_START_ARG picks and the Y
 * offset toward $20, gives the player slot $16's X speed and Y speed $FF00, and forces its pad to 0 for 2 frames
 * (Stage 0E's overlay).
 * HOW: Low-byte subtracts from slot 0; CopyObjectPlace into slot 0, the offsets as its speed high bytes and
 * ApplyVelocity, steps of +1 or -1 by sign, stores into slot 0's OBJ_WORK_E (OBJ_PAD_FORCE_FRAMES) and OBJ_WORK_F
 * (OBJ_PAD_FORCED).
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    HoldPlayerOnLightHit161DTargets = 0xC59A,   /* added to the X offset for the test, per OBJ_START_ARG: the offset aimed at, negated */
    HoldPlayerOnLightHit161DSteps = 0xC5A2,   /* the step for an offset not yet there: -1 when above it, +1 when below */
};

void HoldPlayerOnLightHit161D(void)
{
    op_lda(RD8(ZP->game_sub_mode));
    op_cmp(0x04);
    if (!flag_z()) {
        op_lda(RD8(OBJ->work_n[cpu.x]));
        if (!flag_z()) {
            goto at_C535;
        }
        op_lda(RD8(OBJ->hit_taken[cpu.x]));
        if (!flag_z()) {
            op_cmp(0x05);
            if (!flag_c()) {
                op_lda(RD8(OBJ->x_lo[0x00]));
                op_sec();
                op_sbc(RD8(OBJ->x_lo[cpu.x]));
                WR8(OBJ->work_o[cpu.x], cpu.a);
                op_lda(RD8(OBJ->y_lo[0x00]));
                op_sec();
                op_sbc(RD8(OBJ->y_lo[cpu.x]));
                WR8(OBJ->work_p[cpu.x], cpu.a);
                op_lda(0x01);
                WR8(OBJ->work_n[cpu.x], cpu.a);
            }
        }
    }
    return;
at_C535:
    op_ldy(0x00);
    jsr_push(0xC53A);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    op_lda(RD8(OBJ->work_o[cpu.x]));
    WR8(OBJ->vx_hi[0x00], cpu.a);
    op_lda(RD8(OBJ->work_p[cpu.x]));
    WR8(OBJ->vy_hi[0x00], cpu.a);
    op_sxy();
    jsr_push(0xC54A);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_sxy();
    op_ldy(RD8(OBJ->start_arg[cpu.x]));
    op_lda(RD8(OBJ->work_o[cpu.x]));
    op_clc();
    op_adc(rd8((uint16_t)(HoldPlayerOnLightHit161DTargets + cpu.y)));
    if (!flag_z()) {
        cpu.a = f_rol(cpu.a);
        cpu.a = f_rol(cpu.a);
        op_and(0x01);
        op_tay();
        op_lda(RD8(OBJ->work_o[cpu.x]));
        op_clc();
        op_adc(rd8((uint16_t)(HoldPlayerOnLightHit161DSteps + cpu.y)));
        WR8(OBJ->work_o[cpu.x], cpu.a);
    }
    op_lda(RD8(OBJ->work_p[cpu.x]));
    op_sec();
    op_sbc(0x20);
    if (!flag_z()) {
        cpu.a = f_rol(cpu.a);
        cpu.a = f_rol(cpu.a);
        op_and(0x01);
        op_tay();
        op_lda(RD8(OBJ->work_p[cpu.x]));
        op_clc();
        op_adc(rd8((uint16_t)(HoldPlayerOnLightHit161DSteps + cpu.y)));
        WR8(OBJ->work_p[cpu.x], cpu.a);
    }
    op_lda(RD8(OBJ->vx_hi[0x16]));
    WR8(OBJ->vx_hi[0x00], cpu.a);
    op_lda(RD8(OBJ->vx_lo[0x16]));
    WR8(OBJ->vx_lo[0x00], cpu.a);
    op_lda(0xFF);
    WR8(OBJ->vy_hi[0x00], cpu.a);
    WR8(OBJ->vy_lo[0x00], 0);
    op_lda(0x02);
    WR8(OBJ->work_e[0x00], cpu.a);
    WR8(OBJ->work_f[0x00], 0);
}

void abi_HoldPlayerOnLightHit161D(void)
{
    HoldPlayerOnLightHit161D();
}

/*
 * @routine 161D:701 SubstateByCount161D
 * @run 71:C701
 * WHAT IT DOES: Restarts the animation and goes to the substate a table gives by OBJ_WORK_G's low three bits,
 * counting OBJ_WORK_G up (Stage 0E's overlay).
 * HOW: Stores, a table read, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    SubstateByCount161DSubstates = 0xC717,   /* the substate for each count 0 to 7 */
};

void SubstateByCount161D(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(RD8(OBJ->work_g[slot]));
    op_and(0x07);
    op_tay();
    op_lda(rd8((uint16_t)(SubstateByCount161DSubstates + cpu.y)));
    WR8(OBJ->substate[slot], cpu.a);
    RMW8(OBJ->work_g[slot], v, f_inc(v));
}

void abi_SubstateByCount161D(void)
{
    SubstateByCount161D(cpu.x);
}

/*
 * @routine 161D:78D SpeedByFacing161D
 * @run 71:C78D
 * WHAT IT DOES: Sets the X speed by the facing and steps the substate on (Stage 0E's overlay).
 * HOW: A word table read by OBJ_FACING_LEFT, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    SpeedByFacing161DSpeeds = 0xC7A2,   /* the X speed for facing right, then left, a word each */
};

void SpeedByFacing161D(uint8_t slot)
{
    op_lda(RD8(OBJ->facing_left[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(SpeedByFacing161DSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(rd8((uint16_t)(SpeedByFacing161DSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_SpeedByFacing161D(void)
{
    SpeedByFacing161D(cpu.x);
}

/*
 * @routine 161E:125 StartDelayedFallByArg161E
 * @run 71:C925
 * @stop C943
 * WHAT IT DOES: In state 0 starts the object with attribute $10, frame $74 plus OBJ_START_ARG and a wait in
 * OBJ_WORK_D by OBJ_START_ARG; in any other state runs FallSpawningKind9B161E (Stage 0E's overlay).
 * HOW: LoadObjectRecord, a table read, an add.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    StartDelayedFallByArg161EWaits = 0xC943,   /* OBJ_WORK_D, the frames before the fall, for each OBJ_START_ARG */
};

void StartDelayedFallByArg161E(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        FallSpawningKind9B161E();
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xC92D);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    op_ldy(RD8(OBJ->start_arg[slot]));
    op_lda(rd8((uint16_t)(StartDelayedFallByArg161EWaits + cpu.y)));
    WR8(OBJ->work_d[slot], cpu.a);
    op_tya();
    op_clc();
    op_adc(0x74);
    WR8(OBJ->frame[slot], cpu.a);
}

void abi_StartDelayedFallByArg161E(void)
{
    StartDelayedFallByArg161E(cpu.x);
}

/*
 * @routine 161E:149 FallSpawningKind9B161E
 * @run 71:C949
 * WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 adds $10/256 to the Y speed and moves down by it, and when
 * zWaveCounter's low three bits equal OBJ_START_ARG starts an object of kind $9B at its place in a free slot from
 * $30, with its facing, moved once by a pixel offset OBJ_START_ARG picks, turned by the facing (Stage 0E's
 * overlay).
 * HOW: DEC, a 16-bit add, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace, two table reads into the new
 * object's speed high bytes, SXY around NegateVelocityX and ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
enum {
    FallSpawningKind9B161EOffsets = 0xC9A0,   /* the new object's X then Y offset in pixels, a pair per OBJ_START_ARG */
};

void FallSpawningKind9B161E(void)
{
    op_lda(RD8(OBJ->work_d[cpu.x]));
    if (!flag_z()) {
        RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
        return;
    }
    op_lda(RD8(OBJ->vy_lo[cpu.x]));
    op_clc();
    op_adc(0x10);
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_hi[cpu.x]));
    op_adc(0x00);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xC966);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    op_lda(RD8(ZP->wave_counter));
    op_and(0x07);
    op_cmp(RD8(OBJ->start_arg[cpu.x]));
    if (flag_z()) {
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xC972);
            found_slot = FindFreeSlotFrom30(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0x9B);
            jsr_push(0xC979);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
            jsr_pop();
            op_lda(RD8(OBJ->facing_left[cpu.x]));
            WR8(OBJ->facing_left[cpu.y], cpu.a);
            op_phx();
            op_lda(RD8(OBJ->start_arg[cpu.x]));
            cpu.a = f_asl(cpu.a);
            op_tax();
            op_lda(rd8((uint16_t)(FallSpawningKind9B161EOffsets + cpu.x)));
            WR8(OBJ->vx_hi[cpu.y], cpu.a);
            op_lda(rd8((uint16_t)(FallSpawningKind9B161EOffsets + 1 + cpu.x)));
            WR8(OBJ->vy_hi[cpu.y], cpu.a);
            op_sxy();
            op_lda(RD8(OBJ->facing_left[cpu.x]));
            if (!flag_z()) {
                jsr_push(0xC99A);
                negate_exit_shim(NegateVelocityX(cpu.x));
                jsr_pop();
            }
            jsr_push(0xC99D);
            axis_move_exit_shim(ApplyVelocity(cpu.x));
            jsr_pop();
            op_sxy();
            op_plx();
        }
    }
}

void abi_FallSpawningKind9B161E(void)
{
    FallSpawningKind9B161E();
}

/*
 * @routine 161E:277 CountDownSpawning161E
 * @run 71:CA77
 * WHAT IT DOES: Counts OBJ_WORK_E down; past 0 runs Frame5NextState161E; at $20 and every eighth count below it
 * runs into StartKindA2AtCountHeight161E (Stage 0E's overlay).
 * HOW: DEC, compares with $FF and $21, an AND of the low three bits.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountDownSpawning161E(uint8_t slot)
{
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(0xFF);
    if (flag_z()) {
        Frame5NextState161E(slot);
        return;
    }
    op_cmp(0x21);
    if (flag_c()) {
        /* branches to the RTS at $CAAE */
        return;
    }
    op_and(0x07);
    if (!flag_z()) {
        /* branches to the RTS at $CAAE */
        return;
    }
    /* falls into $CA89 */
    StartKindA2AtCountHeight161E();
}

void abi_CountDownSpawning161E(void)
{
    CountDownSpawning161E(cpu.x);
}

/*
 * @routine 161E:289 StartKindA2AtCountHeight161E
 * @run 71:CA89
 * WHAT IT DOES: Starts an object of kind $A2 at its place in a free slot from $30, its Y low byte from a table by
 * OBJ_WORK_E over 8; the piece CountDownSpawning161E runs into and CountDownThenSpreadStates161E jumps to (Stage
 * 0E's overlay).
 * HOW: FindFreeSlotFrom30, StartObjectAtPlace, a table read by OBJ_WORK_E shifted right three times.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    CountDownSpawning161EHeights = 0xCBD4,   /* Y by the count over 8 */
};

void StartKindA2AtCountHeight161E(void)
{
    {
        uint8_t a;
        bool found;
        uint8_t found_slot;

        jsr_push(0xCA8C);
        found_slot = FindFreeSlotFrom30(&a, &found);
        find_slot_exit_shim(found_slot, a, found);
        jsr_pop();
    }
    if (!flag_c()) {
        /* branches to the RTS at $CAAE */
        return;
    }
    op_lda(0xA2);
    jsr_push(0xCA93);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
    op_lda(RD8(OBJ->work_e[cpu.x]));
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_phx();
    op_tax();
    op_lda(rd8((uint16_t)(CountDownSpawning161EHeights + cpu.x)));
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    op_plx();
}

void abi_StartKindA2AtCountHeight161E(void)
{
    StartKindA2AtCountHeight161E();
}

/*
 * @routine 161E:2A3 Frame5NextState161E
 * @run 71:CAA3
 * WHAT IT DOES: Sets frame 5, steps the state on and clears OBJ_WORK_E (Stage 0E's overlay).
 * HOW: Stores and INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void Frame5NextState161E(uint8_t slot)
{
    op_lda(0x05);
    WR8(OBJ->frame[slot], cpu.a);
    RMW8(OBJ->state[slot], v, f_inc(v));
    WR8(OBJ->work_e[slot], 0);
}

void abi_Frame5NextState161E(void)
{
    Frame5NextState161E(cpu.x);
}

/*
 * @routine 161E:2AF SinkSpawningKindA2_161E
 * @run 71:CAAF
 * WHAT IT DOES: With OBJ_WORK_E 0 fills its tile block (FillFourColumns161E); adds 2/256 to the Y speed and moves
 * down, counts OBJ_WORK_E up and every 64 counts steps the frame on to at most 7; is a block $19 wide and $36 high
 * the player can stand on; every eighth count starts an object of kind $A2 in a free slot from $30 at its place
 * plus 8 to $17 across and $18 to $27 down at random; is cleared once its Y high byte is not 0 (Stage 0E's
 * overlay).
 * HOW: A call, a 16-bit add, ApplyVelocityY, INC, ContactWithPlayer, FindFreeSlotFrom30, StartObjectAtPlace,
 * NextRandom twice and 16-bit adds to the new object's place.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
void SinkSpawningKindA2_161E(void)
{
    op_lda(RD8(OBJ->work_e[cpu.x]));
    if (flag_z()) {
        call_routine(0xCAB7, 0xCD3C);
    }
    op_lda(0x02);
    op_clc();
    op_adc(RD8(OBJ->vy_lo[cpu.x]));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_cla();
    op_adc(RD8(OBJ->vy_hi[cpu.x]));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xCACA);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    RMW8(OBJ->work_e[cpu.x], v, f_inc(v));
    op_lda(RD8(OBJ->work_e[cpu.x]));
    op_and(0x3F);
    if (flag_z()) {
        RMW8(OBJ->frame[cpu.x], v, f_inc(v));
        op_lda(RD8(OBJ->frame[cpu.x]));
        op_cmp(0x08);
        if (flag_z()) {
            RMW8(OBJ->frame[cpu.x], v, f_dec(v));
        }
    }
    op_lda(0x19);
    WR8(ZP->temp08, cpu.a);
    op_lda(0x36);
    WR8(ZP->temp09, cpu.a);
    call_routine(0xCAEC, 0xAA35);
    op_lda(RD8(OBJ->work_e[cpu.x]));
    op_and(0x07);
    if (flag_z()) {
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xCAF6);
            found_slot = FindFreeSlotFrom30(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0xA2);
            jsr_push(0xCAFD);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
            jsr_pop();
            jsr_push(0xCB00);
            random_exit_shim(NextRandom());
            jsr_pop();
            op_and(0x0F);
            op_clc();
            op_adc(0x08);
            WR8(ZP->temp00, cpu.a);
            jsr_push(0xCB0A);
            random_exit_shim(NextRandom());
            jsr_pop();
            op_and(0x0F);
            op_clc();
            op_adc(0x18);
            WR8(ZP->temp01, cpu.a);
            op_lda(RD8(OBJ->x_lo[cpu.y]));
            op_clc();
            op_adc(RD8(ZP->temp00));
            WR8(OBJ->x_lo[cpu.y], cpu.a);
            op_lda(RD8(OBJ->x_hi[cpu.y]));
            op_adc(0x00);
            WR8(OBJ->x_hi[cpu.y], cpu.a);
            op_lda(RD8(OBJ->y_lo[cpu.y]));
            op_clc();
            op_adc(RD8(ZP->temp01));
            WR8(OBJ->y_lo[cpu.y], cpu.a);
            op_lda(RD8(OBJ->y_hi[cpu.y]));
            op_adc(0x00);
            WR8(OBJ->y_hi[cpu.y], cpu.a);
        }
    }
    op_lda(RD8(OBJ->y_hi[cpu.x]));
    if (flag_z()) {
        /* branches to the RTS at $CB8B */
        return;
    }
    ClearObject(cpu.x);
}

void abi_SinkSpawningKindA2_161E(void)
{
    SinkSpawningKindA2_161E();
}

/*
 * @routine 161E:38C WaitPlayerNearThenCount161E
 * @run 71:CB8C
 * WHAT IT DOES: Runs DrawColumnWhenReady161E; with OBJ_WORK_D 2 and the player less than $24 away along X, sets
 * OBJ_WORK_E $21 and steps the state on (Stage 0E's overlay).
 * HOW: A call, compares, DistanceXToPlayer.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void WaitPlayerNearThenCount161E(void)
{
    call_routine(0xCB8F, 0xCD5A);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_cmp(0x02);
    if (!flag_z()) {
        /* branches to the RTS at $CB8B */
        return;
    }
    jsr_push(0xCB99);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x24);
    if (flag_c()) {
        /* branches to the RTS at $CB8B */
        return;
    }
    op_lda(0x21);
    WR8(OBJ->work_e[cpu.x], cpu.a);
    RMW8(OBJ->state[cpu.x], v, f_inc(v));
}

void abi_WaitPlayerNearThenCount161E(void)
{
    WaitPlayerNearThenCount161E();
}

/*
 * @routine 161E:3E8 SinkAsSlopedBlock161E
 * @run 71:CBE8
 * WHAT IT DOES: On its first frame sets Y low $9A, moves left a pixel, sets frame 9, starts list channel 1 as kind
 * 2 with list $85 plus bits 2 and 3 of OBJ_START_ARG and sends sound command $86, and with OBJ_WORK_G negative
 * clears SaveBuffer+$6B to +$6E (bytes of the backup file in RAM with no names of their own). Then each frame adds
 * 2/256 to its Y speed and moves down, steps the frame on every 64 counts of OBJ_WORK_E (moving down 4 at frame $0A
 * and $18 at $0B, cleared past $0B), and is a block the player can stand on whose height follows the player's X
 * distance by a slope set by the frame, with no wall push (Stage 0E's overlay).
 * HOW: Stores, StartListChannelKind2, SoundCommand, a 16-bit add, ApplyVelocityY, INC; per frame OBJ_HITBOX_DX 7 or
 * 4, DistanceXToPlayer signed by SideOfPlayer, clamps or a division by 5 by subtract loop, ContactWithPlayer,
 * zPlayerPush bits 1 and 2 cleared and zPlayerPushDepth 0.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
void SinkAsSlopedBlock161E(void)
{
    op_lda(RD8(OBJ->work_h[cpu.x]));
    if (flag_z()) {
        op_lda(RD8(OBJ->work_e[cpu.x]));
        if (flag_z()) {
            op_lda(0x9A);
            WR8(OBJ->y_lo[cpu.x], cpu.a);
            RMW8(OBJ->x_lo[cpu.x], v, f_dec(v));
            op_lda(0x09);
            WR8(OBJ->frame[cpu.x], cpu.a);
            op_phx();
            op_lda(RD8(OBJ->start_arg[cpu.x]));
            cpu.a = f_lsr(cpu.a);
            cpu.a = f_lsr(cpu.a);
            op_and(0x03);
            op_clc();
            op_adc(0x85);
            op_ldx(0x01);
            jsr_push(0xCC0F);
            list_channel_exit_shim(StartListChannelKind2(cpu.a, cpu.x));
            jsr_pop();
            op_plx();
            op_lda(0x86);
            {
                uint8_t command;

                jsr_push(0xCC15);
                command = cpu.a;
                sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                jsr_pop();
            }
            op_lda(RD8(OBJ->work_g[cpu.x]));
            if (flag_n()) {
                wr8((uint16_t)(SaveBuffer + 0x6B), 0);
                wr8((uint16_t)(SaveBuffer + 0x6C), 0);
                wr8((uint16_t)(SaveBuffer + 0x6D), 0);
                wr8((uint16_t)(SaveBuffer + 0x6E), 0);
            }
        }
        op_lda(RD8(OBJ->work_e[cpu.x]));
        op_cmp(0x01);
        if (flag_z()) {
            RMW8(OBJ->work_h[cpu.x], v, f_inc(v));
        }
    }
    RMW8(OBJ->work_e[cpu.x], v, f_inc(v));
    op_lda(0x02);
    op_clc();
    op_adc(RD8(OBJ->vy_lo[cpu.x]));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_cla();
    op_adc(RD8(OBJ->vy_hi[cpu.x]));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xCC46);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->work_e[cpu.x]));
    op_and(0x3F);
    if (flag_z()) {
        RMW8(OBJ->frame[cpu.x], v, f_inc(v));
        op_lda(RD8(OBJ->frame[cpu.x]));
        op_cmp(0x0A);
        if (!flag_z()) {
            op_cmp(0x0B);
            if (!flag_z()) {
                goto at_CC6F;
            }
            op_lda(RD8(OBJ->y_lo[cpu.x]));
            op_clc();
            op_adc(0x18);
            WR8(OBJ->y_lo[cpu.x], cpu.a);
        } else {
            op_lda(RD8(OBJ->y_lo[cpu.x]));
            op_clc();
            op_adc(0x04);
            WR8(OBJ->y_lo[cpu.x], cpu.a);
        }
    }
at_CC6F:
    op_lda(RD8(OBJ->frame[cpu.x]));
    op_cmp(0x0B);
    if (!flag_z()) {
        if (!flag_c()) {
            op_lda(RD8(OBJ->frame[cpu.x]));
            op_cmp(0x0A);
            if (flag_z()) {
                goto at_CCC9;
            }
            goto at_CD01;
        }
        ClearObject(cpu.x);
        return;
    }
    op_lda(0x07);
    WR8(OBJ->hitbox_dx[cpu.x], cpu.a);
    jsr_push(0xCC8D);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    WR8(OBJ->work_f[cpu.x], cpu.a);
    jsr_push(0xCC93);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    cpu.a = f_lsr(cpu.a);
    if (flag_c()) {
        op_cla();
        op_sbc(RD8(OBJ->work_f[cpu.x]));
        WR8(OBJ->work_f[cpu.x], cpu.a);
    } else {
        op_lda(RD8(OBJ->work_f[cpu.x]));
        op_cmp(0x16);
        if (flag_c()) {
            op_lda(0x2C);
            op_sec();
            op_sbc(RD8(OBJ->work_f[cpu.x]));
            WR8(OBJ->work_f[cpu.x], cpu.a);
        }
        op_lda(RD8(OBJ->work_f[cpu.x]));
        op_cmp(0x08);
        if (flag_c()) {
            op_lda(0x08);
            WR8(OBJ->work_f[cpu.x], cpu.a);
        }
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_clc();
    op_adc(0x3D);
    WR8(ZP->temp09, cpu.a);
    op_lda(0x36);
    WR8(ZP->temp08, cpu.a);
    goto at_CD30;
at_CCC9:
    op_lda(0x07);
    WR8(OBJ->hitbox_dx[cpu.x], cpu.a);
    jsr_push(0xCCD1);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_cmp(0x20);
    if (flag_c()) {
        op_lda(0x20);
    }
    WR8(OBJ->work_f[cpu.x], cpu.a);
    jsr_push(0xCCDD);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    cpu.a = f_lsr(cpu.a);
    if (flag_c()) {
        op_cla();
        op_sbc(RD8(OBJ->work_f[cpu.x]));
        WR8(OBJ->work_f[cpu.x], cpu.a);
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_clc();
    op_adc(0x3D);
    cpu.a = f_asl(cpu.a);
    op_ldy(0xFF);
    do {
        op_iny();
        op_sbc(0x05);
    } while (flag_c());
    op_tya();
    op_clc();
    op_adc(0x0E);
    WR8(ZP->temp09, cpu.a);
    op_lda(0x36);
    WR8(ZP->temp08, cpu.a);
    goto at_CD30;
at_CD01:
    op_lda(0x04);
    WR8(OBJ->hitbox_dx[cpu.x], cpu.a);
    jsr_push(0xCD09);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    WR8(OBJ->work_f[cpu.x], cpu.a);
    jsr_push(0xCD0F);
    side_of_player_exit_shim(SideOfPlayer(cpu.x));
    jsr_pop();
    cpu.a = f_lsr(cpu.a);
    if (flag_c()) {
        op_cla();
        op_sbc(RD8(OBJ->work_f[cpu.x]));
        WR8(OBJ->work_f[cpu.x], cpu.a);
    }
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_clc();
    op_adc(0x3C);
    op_ldy(0xFF);
    do {
        op_iny();
        op_sbc(0x05);
    } while (flag_c());
    op_tya();
    op_clc();
    op_adc(0x1B);
    WR8(ZP->temp09, cpu.a);
    op_lda(0x38);
    WR8(ZP->temp08, cpu.a);
at_CD30:
    call_routine(0xCD33, 0xAA35);
    op_lda(RD8(ZP->player_push));
    op_and(0xF9);
    WR8(ZP->player_push, cpu.a);
    WR8(ZP->player_push_depth, 0);
}

void abi_SinkAsSlopedBlock161E(void)
{
    SinkAsSlopedBlock161E();
}

/*
 * @routine 161E:799 HitCountdownThenTileRows161E
 * @run 71:CF99
 * WHAT IT DOES: In state 0 starts the object. In state 1, on a hit of exactly 5 sets the invulnerability timer $10
 * and steps the frame down (to $36 when under $31); at $31 sends sound command $85 and steps the state on. In state
 * 2 plays StepList161F_03A and on each new frame writes two VRAM words $0111 at the address OBJ_WORK_D picks,
 * counting it up; at OBJ_WORK_D 7 starts an object of kind $C0 (sprite set 6, frame $36) at its place in a free
 * slot from $30, sets its own frame 0, steps the state on and draws tile script 0, item $0F. In later states draws
 * that tile script while its Y is from $FF80 to $FFFF (Stage 0E's overlay).
 * HOW: DEC of the state for the branches; a compare of OBJ_HIT_TAKEN, DEC of the frame, SoundCommand; the list's
 * carry, SelectVramWriteAddress, a word table read, SelectVramData, ST1/ST2; FindFreeSlotFrom30,
 * StartObjectAtPlace; DrawTileScript.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    HitCountdownThenTileRows161EAddresses = 0xD02C,   /* the VRAM address for each OBJ_WORK_D 0 to 6, a word each */
};

void HitCountdownThenTileRows161E(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
        }
        return;
    }
    cpu.a = f_dec(cpu.a);
    if (!flag_z()) {
        goto at_CFCB;
    }
    op_lda(RD8(OBJ->hit_taken[cpu.x]));
    op_cmp(0x05);
    if (flag_z()) {
        op_lda(0x10);
        WR8(OBJ->invuln_timer[cpu.x], cpu.a);
        RMW8(OBJ->frame[cpu.x], v, f_dec(v));
        op_lda(RD8(OBJ->frame[cpu.x]));
        op_cmp(0x31);
        if (flag_z()) {
            goto at_CFC2;
        }
        if (!flag_c()) {
            op_lda(0x36);
            WR8(OBJ->frame[cpu.x], cpu.a);
        }
    }
at_CFC1:
    return;
at_CFC2:
    op_lda(0x85);
    {
        uint8_t command;

        jsr_push(0xCFC7);
        command = cpu.a;
        sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
        jsr_pop();
    }
    RMW8(OBJ->state[cpu.x], v, f_inc(v));
    return;
at_CFCB:
    cpu.a = f_dec(cpu.a);
    if (flag_z()) {
        call_routine(0xCFD1, 0xD03A);
        if (!flag_c()) {
            goto at_CFC1;
        }
        op_lda(RD8(OBJ->work_d[cpu.x]));
        op_cmp(0x07);
        if (!flag_z()) {
            jsr_push(0xCFDD);
            SelectVramWriteAddress();
            cpu.a = STAGE_C_VDC_MAWR;
            jsr_pop();
            op_lda(RD8(OBJ->work_d[cpu.x]));
            cpu.a = f_asl(cpu.a);
            op_tay();
            op_lda(rd8((uint16_t)(HitCountdownThenTileRows161EAddresses + cpu.y)));
            WR8(VDC->data_lo, cpu.a);
            op_lda(rd8((uint16_t)(HitCountdownThenTileRows161EAddresses + 1 + cpu.y)));
            WR8(VDC->data_hi, cpu.a);
            jsr_push(0xCFF1);
            SelectVramData();
            cpu.a = STAGE_C_VDC_VRAM;
            abi_nz(STAGE_C_VDC_VRAM);
            jsr_pop();
            op_st1(0x11);
            op_st2(0x01);
            op_st1(0x11);
            op_st2(0x01);
            RMW8(OBJ->work_d[cpu.x], v, f_inc(v));
            return;
        }
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xD000);
            found_slot = FindFreeSlotFrom30(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0xC0);
            jsr_push(0xD007);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
            jsr_pop();
            op_lda(0x06);
            WR8(OBJ->sprite_set[cpu.y], cpu.a);
            op_lda(0x36);
            WR8(OBJ->frame[cpu.y], cpu.a);
            WR8(OBJ->frame[cpu.x], 0);
        }
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
    } else {
        op_lda(RD8(OBJ->y_hi[cpu.x]));
        op_cmp(0xFF);
        if (!flag_z()) {
            goto at_CFC1;
        }
        op_lda(RD8(OBJ->y_lo[cpu.x]));
        if (!flag_n()) {
            goto at_CFC1;
        }
    }
    op_lda(0x0F);
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        jsr_push(0xD02B);
        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
        jsr_pop();
    }
}

void abi_HitCountdownThenTileRows161E(void)
{
    HitCountdownThenTileRows161E();
}

/*
 * @routine 161F:292 StartOnly161F
 * @run 71:D292
 * WHAT IT DOES: In state 0 starts the object; in any other state does nothing (Stage 0E's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartOnly161F(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD29A);
            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
    }
}

void abi_StartOnly161F(void)
{
    StartOnly161F(cpu.x);
}

/*
 * @routine 161F:29B CopySlotsFlipped161F
 * @run 71:D29B
 * WHAT IT DOES: In state 0 starts the object with frame 0 and animation timer 9. Otherwise: with the scroll on
 * screen 0 or 4 clears itself and every slot after it to $4E (ClearSlotsToEnd161F); with the scroll in the window
 * of ScrollInWindow161F runs AnimateCopyOfPlayer161F; else fills the slots after it, to $4E, with flipped copies of
 * the objects in slots 0 to $F that IsCopiedSlot161F passes (CopySlotSpriteFlipped161F), the rest blanked
 * (BlankFramesToEnd161F) (Stage 0E's overlay).
 * HOW: LoadObjectRecord and stores, or compares of ScrollXHiScreen, a call's carry, a loop of X over the slots
 * after it and Y over 0 to $F, X kept on the stack.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CopySlotsFlipped161F(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD2A3);
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        WR8(OBJ->frame[cpu.x], 0);
        op_lda(0x09);
        WR8(OBJ->anim_timer[cpu.x], cpu.a);
        return;
    }
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    op_cmp(0x04);
    if (flag_z()) {
        ClearSlotsToEnd161F();
        return;
    }
    op_cmp(0x00);
    if (flag_z()) {
        ClearSlotsToEnd161F();
        return;
    }
    jsr_push(0xD2BA);
    ScrollInWindow161F();
    jsr_pop();
    if (flag_c()) {
        AnimateCopyOfPlayer161F();
        return;
    }
    op_phx();
    op_inx();
    op_cly();
at_D2C2:
    jsr_push(0xD2C5);
    CopySlotSpriteFlipped161F();
    jsr_pop();
    if (flag_c()) {
        op_inx();
        op_cpx(0x4F);
        if (flag_z()) {
            RestoreXReturn161F();
            return;
        }
    }
    op_iny();
    op_cpy(0x10);
    if (flag_z()) {
        BlankFramesToEnd161F();
        return;
    }
    goto at_D2C2;
}

void abi_CopySlotsFlipped161F(void)
{
    CopySlotsFlipped161F();
}

/*
 * @routine 161F:2D3 RestoreXReturn161F
 * @run 71:D2D3
 * WHAT IT DOES: Takes X back from the stack and returns: the end of CopySlotsFlipped161F's loops (Stage 0E's
 * overlay).
 * HOW: PLX and RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void RestoreXReturn161F(void)
{
    op_plx();
}

void abi_RestoreXReturn161F(void)
{
    RestoreXReturn161F();
}

/*
 * @routine 161F:2D5 ClearSlotsToEnd161F
 * @run 71:D2D5
 * WHAT IT DOES: Clears the object in X and every slot after it to $4E (Stage 0E's overlay).
 * HOW: A loop of ClearObjectInY.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ClearSlotsToEnd161F(void)
{
    op_txa();
    op_tay();
    do {
        jsr_push(0xD2DA);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_iny();
        op_cpy(0x4F);
    } while (!flag_z());
}

void abi_ClearSlotsToEnd161F(void)
{
    ClearSlotsToEnd161F();
}

/*
 * @routine 161F:2E0 BlankFramesToEnd161F
 * @run 71:D2E0
 * WHAT IT DOES: Sets frame 0 in slot X and every slot after it to $4E, then takes X back (RestoreXReturn161F)
 * (Stage 0E's overlay).
 * HOW: A loop of stores.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void BlankFramesToEnd161F(void)
{
at_D2E0:
    WR8(OBJ->frame[cpu.x], 0);
    op_inx();
    op_cpx(0x4F);
    if (flag_z()) {
        RestoreXReturn161F();
        return;
    }
    goto at_D2E0;
}

void abi_BlankFramesToEnd161F(void)
{
    BlankFramesToEnd161F();
}

/*
 * @routine 161F:2EA ScrollInWindow161F
 * @run 71:D2EA
 * WHAT IT DOES: Says whether the scroll is on screen 1 with ScrollXLo from $A8 to $E7 (Stage 0E's overlay).
 * HOW: Compares of ScrollXHiScreen and ScrollXLo.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: C set when it is, C clear when not.
 */
void ScrollInWindow161F(void)
{
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    op_cmp(0x01);
    if (flag_z()) {
        op_lda(RD8(SCROLL->x_lo[0x00]));
        op_cmp(0xA8);
        if (flag_c()) {
            op_cmp(0xE8);
            if (!flag_c()) {
                op_sec();
                return;
            }
        }
    }
    op_clc();
}

void abi_ScrollInWindow161F(void)
{
    ScrollInWindow161F();
}

/*
 * @routine 161F:300 AnimateCopyOfPlayer161F
 * @run 71:D300
 * WHAT IT DOES: Gives the slot after the object a frame by its animation step and sprite set 8, steps the animation
 * by the table's holds (back to step 0 and hold 9 at a hold of 0), copies the player's place to that slot flipped
 * (CopyPlaceFlipped161F) and turns it the other way, then blanks the slots after it (BlankFramesToEnd161F) (Stage
 * 0E's overlay).
 * HOW: Table reads by twice OBJ_ANIM_STEP, DEC of OBJ_ANIM_TIMER, a call with Y 0, an EOR of the facing.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    AnimateCopyOfPlayer161FSteps = 0xD33E,   /* pairs per step: frames to hold, then the slot's frame (1 to 6); a hold of 0 restarts */
};

void AnimateCopyOfPlayer161F(void)
{
    op_lda(RD8(OBJ->anim_step[cpu.x]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(AnimateCopyOfPlayer161FSteps + 1 + cpu.y)));
    WR8(OBJ->frame[cpu.x + 1], cpu.a);
    op_lda(0x08);
    WR8(OBJ->sprite_set[cpu.x + 1], cpu.a);
    RMW8(OBJ->anim_timer[cpu.x], v, f_dec(v));
    if (flag_z()) {
        RMW8(OBJ->anim_step[cpu.x], v, f_inc(v));
        op_lda(RD8(OBJ->anim_step[cpu.x]));
        cpu.a = f_asl(cpu.a);
        op_tay();
        op_lda(rd8((uint16_t)(AnimateCopyOfPlayer161FSteps + cpu.y)));
        WR8(OBJ->anim_timer[cpu.x], cpu.a);
        if (flag_z()) {
            op_lda(0x09);
            WR8(OBJ->anim_timer[cpu.x], cpu.a);
            WR8(OBJ->anim_step[cpu.x], 0);
        }
    }
    op_phx();
    op_inx();
    op_cly();
    jsr_push(0xD333);
    CopyPlaceFlipped161F(cpu.x);
    jsr_pop();
    op_lda(RD8(OBJ->facing_left[cpu.x]));
    op_eor(0x01);
    WR8(OBJ->facing_left[cpu.x], cpu.a);
    op_inx();
    BlankFramesToEnd161F();
}

void abi_AnimateCopyOfPlayer161F(void)
{
    AnimateCopyOfPlayer161F();
}

/*
 * @routine 161F:34B CopySlotSpriteFlipped161F
 * @run 71:D34B
 * WHAT IT DOES: When IsCopiedSlot161F passes slot Y, takes slot X's hit box off and copies slot Y's frame and, with
 * a frame, its sprite set, then runs into CopyPlaceFlipped161F; otherwise blanks slot X (BlankFrameClearCarry161F)
 * (Stage 0E's overlay).
 * HOW: A call, stores.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: C set when the copy is on screen, else C clear with
 * slot X's frame 0.
 */
void CopySlotSpriteFlipped161F(void)
{
    jsr_push(0xD34E);
    IsCopiedSlot161F();
    jsr_pop();
    if (flag_z()) {
        BlankFrameClearCarry161F(cpu.x);
        return;
    }
    WR8(OBJ->hitbox_on[cpu.x], 0);
    op_lda(RD8(OBJ->frame[cpu.y]));
    WR8(OBJ->frame[cpu.x], cpu.a);
    if (flag_z()) {
        BlankFrameClearCarry161F(cpu.x);
        return;
    }
    op_lda(RD8(OBJ->sprite_set[cpu.y]));
    WR8(OBJ->sprite_set[cpu.x], cpu.a);
    /* falls into $D361 */
    CopyPlaceFlipped161F(cpu.x);
}

void abi_CopySlotSpriteFlipped161F(void)
{
    CopySlotSpriteFlipped161F();
}

/*
 * @routine 161F:361 CopyPlaceFlipped161F
 * @run 71:D361
 * WHAT IT DOES: Copies slot Y's Y place to slot X; with it on the first screen from $50 down, copies the X place
 * too and, with that on the first screen, gives slot X slot Y's attribute ORed with $10, sprite flip $80 and slot
 * Y's facing, and moves it 8 right and 4 up; otherwise blanks slot X (BlankFrameClearCarry161F) (Stage 0E's
 * overlay).
 * HOW: Copies, compares, 16-bit adds.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it; D as the caller left it. Exit: C set when placed, else C clear with
 * slot X's frame 0.
 */
void CopyPlaceFlipped161F(uint8_t slot)
{
    op_lda(RD8(OBJ->y_lo[cpu.y]));
    WR8(OBJ->y_lo[slot], cpu.a);
    op_lda(RD8(OBJ->y_hi[cpu.y]));
    WR8(OBJ->y_hi[slot], cpu.a);
    if (!flag_z()) {
        BlankFrameClearCarry161F(slot);
        return;
    }
    op_lda(RD8(OBJ->y_lo[slot]));
    op_cmp(0x50);
    if (!flag_c()) {
        BlankFrameClearCarry161F(slot);
        return;
    }
    op_lda(RD8(OBJ->x_lo[cpu.y]));
    WR8(OBJ->x_lo[slot], cpu.a);
    op_lda(RD8(OBJ->x_hi[cpu.y]));
    WR8(OBJ->x_hi[slot], cpu.a);
    if (!flag_z()) {
        BlankFrameClearCarry161F(slot);
        return;
    }
    op_lda(RD8(OBJ->sprite_attr[cpu.y]));
    op_ora(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    op_lda(0x80);
    WR8(OBJ->sprite_flip[slot], cpu.a);
    op_lda(RD8(OBJ->facing_left[cpu.y]));
    WR8(OBJ->facing_left[slot], cpu.a);
    op_lda(0x08);
    op_clc();
    op_adc(RD8(OBJ->x_lo[slot]));
    WR8(OBJ->x_lo[slot], cpu.a);
    op_lda(0x00);
    op_adc(RD8(OBJ->x_hi[slot]));
    WR8(OBJ->x_hi[slot], cpu.a);
    op_lda(0xFC);
    op_clc();
    op_adc(RD8(OBJ->y_lo[slot]));
    WR8(OBJ->y_lo[slot], cpu.a);
    op_lda(0xFF);
    op_adc(RD8(OBJ->y_hi[slot]));
    WR8(OBJ->y_hi[slot], cpu.a);
    op_sec();
}

void abi_CopyPlaceFlipped161F(void)
{
    CopyPlaceFlipped161F(cpu.x);
}

/*
 * @routine 161F:3BB BlankFrameClearCarry161F
 * @run 71:D3BB
 * WHAT IT DOES: Sets frame 0 and returns C clear (Stage 0E's overlay).
 * HOW: A store and CLC.
 * WAITS: no.
 * Entry: X the object. Exit: C clear.
 */
void BlankFrameClearCarry161F(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0);
    op_clc();
}

void abi_BlankFrameClearCarry161F(void)
{
    BlankFrameClearCarry161F(cpu.x);
}

/*
 * @routine 161F:3C0 IsCopiedSlot161F
 * @run 71:D3C0
 * WHAT IT DOES: Says whether slot Y is copied: the player's slot 0, kinds 1 and 7, and with zCharacter not 0 kinds
 * $0C and $12 (Stage 0E's overlay).
 * HOW: Compares of OBJ_KIND.
 * WAITS: no.
 * Entry: Y as the caller set it. Exit: A 1 (Z clear) when copied, A 0 (Z set) when not.
 */
void IsCopiedSlot161F(void)
{
    op_tya();
    if (!flag_z()) {
        op_lda(RD8(OBJ->kind[cpu.y]));
        op_cmp(0x01);
        if (!flag_z()) {
            op_cmp(0x07);
            if (!flag_z()) {
                op_lda(RD8(ZP->character));
                if (!flag_z()) {
                    op_lda(RD8(OBJ->kind[cpu.y]));
                    op_cmp(0x0C);
                    if (flag_z()) {
                        goto at_D3E0;
                    }
                    op_cmp(0x12);
                    if (flag_z()) {
                        goto at_D3E0;
                    }
                }
                op_lda(0x00);
                return;
            }
        }
    }
at_D3E0:
    op_lda(0x01);
}

void abi_IsCopiedSlot161F(void)
{
    IsCopiedSlot161F();
}

/*
 * @routine 161F:403 Frame39_161F
 * @run 71:D403
 * WHAT IT DOES: Sets frame $39 (Stage 0E's overlay).
 * HOW: A store.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void Frame39_161F(uint8_t slot)
{
    op_lda(0x39);
    WR8(OBJ->frame[slot], cpu.a);
}

void abi_Frame39_161F(void)
{
    Frame39_161F(cpu.x);
}

/*
 * @routine 161F:49A SwingAngleBySine161F
 * @run 71:D49A
 * WHAT IT DOES: Counts OBJ_WORK_E up and sets the angle OBJ_WORK_K to $40 plus $1E times the sine of it (rounded),
 * points the speed $0F00 along that angle and runs into FrameByAngle161F (Stage 0E's overlay).
 * HOW: An add, ScaleBySine, bit 7 of the product's middle byte as the rounding carry, SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void SwingAngleBySine161F(uint8_t slot)
{
    op_lda(0x1E);
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp00, 0);
    op_lda(RD8(OBJ->work_p[slot]));
    op_clc();
    op_adc(0x00);
    WR8(OBJ->work_p[slot], cpu.a);
    op_lda(0x01);
    op_adc(RD8(OBJ->work_e[slot]));
    WR8(OBJ->work_e[slot], cpu.a);
    jsr_push(0xD4B4);
    scale_exit_shim(ScaleBySine(cpu.a));
    jsr_pop();
    op_lda(0x0F);
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp00, 0);
    op_lda(RD8(ZP->product.mid));
    cpu.a = f_asl(cpu.a);
    op_lda(RD8(ZP->product.hi));
    op_adc(0x40);
    WR8(OBJ->work_k[slot], cpu.a);
    jsr_push(0xD4C7);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    /* falls into $D4C7 */
    FrameByAngle161F(slot);
}

void abi_SwingAngleBySine161F(void)
{
    SwingAngleBySine161F(cpu.x);
}

/*
 * @routine 161F:4C7 FrameByAngle161F
 * @run 71:D4C7
 * WHAT IT DOES: Sets the frame to $3A plus (OBJ_WORK_K less $1C) over 8 (Stage 0E's overlay).
 * HOW: An add, three LSR, an add.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void FrameByAngle161F(uint8_t slot)
{
    op_lda(RD8(OBJ->work_k[slot]));
    op_clc();
    op_adc(0xE4);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    cpu.a = f_lsr(cpu.a);
    op_clc();
    op_adc(0x3A);
    WR8(OBJ->frame[slot], cpu.a);
}

void abi_FrameByAngle161F(void)
{
    FrameByAngle161F(cpu.x);
}

/*
 * @routine 161F:4D7 FollowChainLink161F
 * @run 71:D4D7
 * WHAT IT DOES: With OBJ_WORK_D 0 runs SwingAngleBySine161F. Otherwise takes the speed and OBJ_WORK_K that slot
 * OBJ_WORK_F had a frame before (kept in OBJ_WORK_L-O and OBJ_WORK_I), puts itself at that slot's place and moves
 * by that speed; with OBJ_WORK_D 1 sets its frame by the angle (FrameByAngle161F); with 2 takes its X move as its X
 * speed and is a block $17 wide the player can stand on, its height $16 plus a table by the X distance, pushing the
 * player along X by that move; with 3 or more does nothing more (Stage 0E's overlay).
 * HOW: Copies and a swap through the stack, CopyObjectPlace and SXY, ApplyVelocity; 16-bit subtract of the saved X,
 * DistanceXToPlayer less 6 clamped to 0 to $F, ContactWithPlayer's carry, zPlayerPush bits 0 and 4, zPushXLo-Hi.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    FollowChainLink161FHeights = 0xD5B0,   /* the height added for each pixel of X distance past 6, 0 to $F */
};

void FollowChainLink161F(void)
{
    op_lda(RD8(OBJ->work_d[cpu.x]));
    if (flag_z()) {
        SwingAngleBySine161F(cpu.x);
        return;
    }
    op_lda(RD8(OBJ->x_lo[cpu.x]));
    WR8(OBJ->work_h[cpu.x], cpu.a);
    op_lda(RD8(OBJ->x_frac[cpu.x]));
    WR8(OBJ->work_g[cpu.x], cpu.a);
    op_ldy(RD8(OBJ->work_f[cpu.x]));
    op_lda(RD8(OBJ->vx_lo[cpu.y]));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vx_hi[cpu.y]));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_lo[cpu.y]));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_hi[cpu.y]));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_k[cpu.y]));
    WR8(OBJ->work_k[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_l[cpu.x]));
    op_pha();
    op_lda(RD8(OBJ->work_m[cpu.x]));
    op_pha();
    op_lda(RD8(OBJ->work_n[cpu.x]));
    op_pha();
    op_lda(RD8(OBJ->work_o[cpu.x]));
    op_pha();
    op_lda(RD8(OBJ->work_i[cpu.x]));
    op_pha();
    op_lda(RD8(OBJ->vx_lo[cpu.x]));
    WR8(OBJ->work_l[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vx_hi[cpu.x]));
    WR8(OBJ->work_m[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_lo[cpu.x]));
    WR8(OBJ->work_n[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_hi[cpu.x]));
    WR8(OBJ->work_o[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_k[cpu.x]));
    WR8(OBJ->work_i[cpu.x], cpu.a);
    op_pla();
    WR8(OBJ->work_k[cpu.x], cpu.a);
    op_pla();
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_pla();
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_pla();
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_pla();
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_txa();
    op_tay();
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_tax();
    jsr_push(0xD558);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    op_sxy();
    jsr_push(0xD55C);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_cmp(0x02);
    if (!flag_z()) {
        if (flag_c()) {
            goto at_D5AF;
        }
        FrameByAngle161F(cpu.x);
        return;
    }
    op_lda(RD8(OBJ->x_frac[cpu.x]));
    op_sec();
    op_sbc(RD8(OBJ->work_g[cpu.x]));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->x_lo[cpu.x]));
    op_sbc(RD8(OBJ->work_h[cpu.x]));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    jsr_push(0xD57E);
    distance_exit_shim(DistanceXToPlayer(cpu.x));
    jsr_pop();
    op_sec();
    op_sbc(0x06);
    if (flag_c()) {
        op_cmp(0x10);
        if (!flag_c()) {
            goto at_D58C;
        }
        op_lda(0x0F);
    } else {
        op_cla();
    }
at_D58C:
    op_tay();
    op_lda(rd8((uint16_t)(FollowChainLink161FHeights + cpu.y)));
    op_clc();
    op_adc(0x16);
    WR8(ZP->temp09, cpu.a);
    op_lda(0x17);
    WR8(ZP->temp08, cpu.a);
    call_routine(0xD59C, 0xAA35);
    if (flag_c()) {
        op_lda(RD8(ZP->player_push));
        op_ora(0x11);
        WR8(ZP->player_push, cpu.a);
        op_lda(RD8(OBJ->vx_hi[cpu.x]));
        WR8(ZP->push_x.hi, cpu.a);
        op_lda(RD8(OBJ->vx_lo[cpu.x]));
        WR8(ZP->push_x.lo, cpu.a);
        return;
    }
at_D5AF:
    ;
}

void abi_FollowChainLink161F(void)
{
    FollowChainLink161F();
}

/*
 * @routine 161F:650 SetField8CFromArg161F
 * @run 71:D650
 * WHAT IT DOES: Unless zField8C is negative: steps the state on with OBJ_WORK_D 4, with ProgressCharacter's bit 3
 * set makes OBJ_START_ARG's top four bits $C, and sets zField8C to OBJ_START_ARG plus 1 (Stage 0E's overlay).
 * HOW: A sign test, INC, stores, an AND and ORA, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void SetField8CFromArg161F(uint8_t slot)
{
    op_lda(RD8(ZP->field8c));
    if (!flag_n()) {
        RMW8(OBJ->state[slot], v, f_inc(v));
        op_lda(0x04);
        WR8(OBJ->work_d[slot], cpu.a);
        op_lda(rd8((uint16_t)(ProgressCharacter)));
        op_and(0x08);
        if (!flag_z()) {
            op_lda(RD8(OBJ->start_arg[slot]));
            op_and(0x0F);
            op_ora(0xC0);
            WR8(OBJ->start_arg[slot], cpu.a);
        }
        op_lda(RD8(OBJ->start_arg[slot]));
        cpu.a = f_inc(cpu.a);
        WR8(ZP->field8c, cpu.a);
    }
}

void abi_SetField8CFromArg161F(void)
{
    SetField8CFromArg161F(cpu.x);
}

/*
 * @routine 161F:6B4 StartFrameByArg161F
 * @run 71:D6B4
 * WHAT IT DOES: In state 0 starts the object with frame OBJ_START_ARG and sprite set 6; in any other state does
 * nothing (Stage 0E's overlay).
 * HOW: LoadObjectRecord and stores.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartFrameByArg161F(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD6BC);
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

void abi_StartFrameByArg161F(void)
{
    StartFrameByArg161F(cpu.x);
}
