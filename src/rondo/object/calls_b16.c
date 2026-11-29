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
#include "calls_b16.h"

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

static FrameStep step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = 0;                              /* StepObjectFrames only returns through it */
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    return step;
}

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
    jsr_pop();
}

static void load_record_tail_(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    (void)LoadObjectRecord(slot, &nz, &carry);
}

static FrameStep step_list_at(uint8_t slot, uint8_t index, uint16_t table, uint8_t *exit_y, uint16_t ret)
{
    uint8_t byte;
    FrameStep step;

    index = (uint8_t)(index << 1);
    byte = rd8((uint16_t)(table + index));
    WR8(ZP->temp10, byte);
    byte = rd8((uint16_t)(table + 1 + index));
    WR8(ZP->temp11, byte);
    *exit_y = index;
    jsr_push(ret);
    step = StepObjectFrames(slot, exit_y);
    jsr_pop();
    return step;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
    jsr_pop();
}

static FrameStep step_list_both(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static PlayerDistance near_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d;
}

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

static void resident(uint8_t slot, uint16_t ret, uint16_t run)
{
    cpu.x = slot;
    call_routine(ret, run);
}

static void resident_a(uint8_t slot, uint8_t a, uint16_t ret, uint16_t run)
{
    cpu.a = a;
    abi_nz(a);
    resident(slot, ret, run);
}

static void resident_y(uint8_t slot, uint8_t y, uint16_t ret, uint16_t run)
{
    cpu.y = y;
    resident(slot, ret, run);
}

/*
 * @routine 0E0B:781 CountThenStartRow0E0B
 * @run 70:B781
 * WHAT IT DOES: When OBJ_WORK_D runs out: runs $B795, frame 0, a new count of $40, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenStartRow0E0B(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    resident(slot, 0xB789, 0xB795);
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->work_d[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CountThenStartRow0E0B(void)
{
    CountThenStartRow0E0B(cpu.x);
}

/*
 * @routine 12DE:2DF LandThenHittable12DE
 * @run 71:CADF
 * WHAT IT DOES: Every fourth count of OBJ_WORK_D runs $CAF4; carry from it makes the object hittable, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenHittable12DE(uint8_t slot)
{
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    resident(slot, 0xCAE9, 0xCAF4);              /* the fall to the floor: C landed */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
}

void abi_LandThenHittable12DE(void)
{
    LandThenHittable12DE(cpu.x);
}

/*
 * @routine 12DC:3DC LandThenHittable12DC
 * @run 70:BBDC
 * WHAT IT DOES: Runs $BCA8; every fourth count of OBJ_WORK_H runs $BBF4, and carry from it makes the object hittable.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenHittable12DC(uint8_t slot)
{
    resident(slot, 0xBBDF, 0xBCA8);              /* the wave */
    if ((RD8(OBJ->work_h[slot]) & 0x03) != 0) {
        return;
    }
    resident(slot, 0xBBE9, 0xBBF4);              /* the fall to the floor: C landed */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
}

void abi_LandThenHittable12DC(void)
{
    LandThenHittable12DC(cpu.x);
}

/*
 * @routine 0EC0:41D PointCallThenCount0EC0
 * @run 71:DC1D
 * WHAT IT DOES: Calls $AA35 with the point $30,$16 and $DC93 with A $BC; after OBJ_WORK_E counts the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PointCallThenCount0EC0(uint8_t slot)
{
    WR8(ZP->temp08, 0x30);
    WR8(ZP->temp09, 0x16);
    resident_a(slot, 0x16, 0xDC28, 0xAA35);      /* the contact test */
    resident_a(slot, 0xBC, 0xDC2D, 0xDC93);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_PointCallThenCount0EC0(void)
{
    PointCallThenCount0EC0(cpu.x);
}

/*
 * @routine 12DC:790 FallListThenWait12DC
 * @run 70:BF90
 * WHAT IT DOES: Runs $BBF4 and the list at $BFA9; at its end a wait of $40, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallListThenWait12DC(uint8_t slot)
{
    resident(slot, 0xBF93, 0xBBF4);
    if (step_list(slot, 0xBFA9, true, 0xBF9E) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_l[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallListThenWait12DC(void)
{
    FallListThenWait12DC(cpu.x);
}

/*
 * @routine 12DE:600 FallListThenWait12DE
 * @run 71:CE00
 * WHAT IT DOES: Runs $CAF4 and the list at $CE19; at its end a wait of $80, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallListThenWait12DE(uint8_t slot)
{
    resident(slot, 0xCE03, 0xCAF4);
    if (step_list(slot, 0xCE19, true, 0xCE0E) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_g[slot], 0x80);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallListThenWait12DE(void)
{
    FallListThenWait12DE(cpu.x);
}

/*
 * @routine 117E:25C PatrolList0_117E
 * @run 71:CA5C
 * WHAT IT DOES: Runs $CA7C with A 0 and $CAEF facing as OBJ_WORK_H says; every $B0 counts that way turns round.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PatrolList0_117E(uint8_t slot)
{
    uint8_t value;

    resident_a(slot, 0x00, 0xCA60, 0xCA7C);        /* the list and check by A */
    resident(slot, 0xCA63, 0xCAEF);
    value = RD8(OBJ->work_h[slot]);
    WR8(OBJ->facing_left[slot], value);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0xB0);
    value = RD8(OBJ->work_h[slot]);
    WR8(OBJ->work_h[slot], (uint8_t)(value ^ 0x01));
}

void abi_PatrolList0_117E(void)
{
    PatrolList0_117E(cpu.x);
}

/*
 * @routine 117E:31F PatrolList3_117E
 * @run 71:CB1F
 * WHAT IT DOES: Runs $CA7C with A 3 and $CAEF facing as OBJ_WORK_H says; every $B0 counts that way turns round.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PatrolList3_117E(uint8_t slot)
{
    uint8_t value;

    resident_a(slot, 0x03, 0xCB24, 0xCA7C);        /* the list and check by A */
    resident(slot, 0xCB27, 0xCAEF);
    value = RD8(OBJ->work_h[slot]);
    WR8(OBJ->facing_left[slot], value);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0xB0);
    value = RD8(OBJ->work_h[slot]);
    WR8(OBJ->work_h[slot], (uint8_t)(value ^ 0x01));
}

void abi_PatrolList3_117E(void)
{
    PatrolList3_117E(cpu.x);
}

/*
 * @routine 117E:425 TurnToAttack117E
 * @run 71:CC25
 * WHAT IT DOES: Runs $CA7C with A 2, keeps the facing in OBJ_WORK_H, runs $CC46; with the player at least $48 across, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnToAttack117E(uint8_t slot)
{
    uint8_t facing;

    resident_a(slot, 0x02, 0xCC2A, 0xCA7C);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_h[slot], facing);
    resident(slot, 0xCC33, 0xCC46);
    if (near_x(slot, 0xCC36).distance < 0x48) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_TurnToAttack117E(void)
{
    TurnToAttack117E(cpu.x);
}

/*
 * @routine 18DB:296 FaceThenSubstate18DB
 * @run 70:B296
 * WHAT IT DOES: Faces the player and runs $B2C4; unless that sets carry, the substate's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceThenSubstate18DB(uint8_t slot)
{
    JumpTableLayout layout = { 0xB2B6 };
    Jump jump;
    uint8_t side;

    side = side_bit(slot, 0xB299);
    WR8(OBJ->facing_left[slot], side);
    resident(slot, 0xB2A1, 0xB2C4);              /* C: stop here */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    cpu.x = slot;
    jump = JumpByPhaseTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_FaceThenSubstate18DB(void)
{
    FaceThenSubstate18DB(cpu.x);
}

/*
 * @routine 0EBC:61F FallWithoutPrevious0EBC
 * @run 70:BE1F
 * WHAT IT DOES: With the previous slot empty falls at 4; else runs $BDFF and the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallWithoutPrevious0EBC(uint8_t slot)
{
    JumpTableLayout layout = { 0xBE41 };
    Jump jump;

    if (RD8_IDX((uint16_t)(COL(OBJ->kind) - 1), slot) == 0) {
        WR8(OBJ->vy_hi[slot], 0x04);
        (void)ApplyVelocityY(slot);
        return;
    }
    resident(slot, 0xBE2F, 0xBDFF);
    cpu.x = slot;
    jump = JumpByStateTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_FallWithoutPrevious0EBC(void)
{
    FallWithoutPrevious0EBC(cpu.x);
}

/*
 * @routine 101C:3DA ListSpawnTwice101C
 * @run 70:BBDA
 * WHAT IT DOES: Runs the list at $BBFC; on each new frame calls $BC4D twice, with 3,1 and with $18,0 in zTemp00-01.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpawnTwice101C(uint8_t slot, uint8_t y)
{
    if (step_list_both(slot, 0xBBFC, true, &y, 0xBBE5) != FRAME_CHANGED) {
        return;
    }
    WR8(ZP->temp00, 0x03);
    WR8(ZP->temp01, 0x01);
    resident_y(slot, y, 0xBBF2, 0xBC4D);         /* the spawn at a step: it leaves its Y */
    WR8(ZP->temp00, 0x18);
    WR8(ZP->temp01, 0);
    resident(slot, 0xBBFB, 0xBC4D);
}

void abi_ListSpawnTwice101C(void)
{
    ListSpawnTwice101C(cpu.x, cpu.y);
}

/*
 * @routine 101D:7DA LeadTrail101D
 * @run 71:C7DA
 * WHAT IT DOES: Counts OBJ_WORK_H, runs three of the overlay's steps, moves the $80-byte trail at $C7FC along one and puts OBJ_WORK_E plus OBJ_WORK_D at its head.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeadTrail101D(uint8_t slot)
{
    uint8_t index = 0x7F, value;

    (void)INC8(OBJ->work_h[slot]);
    resident(slot, 0xC7E0, 0xC87C);
    resident(slot, 0xC7E3, 0xC887);
    resident(slot, 0xC7E6, 0xC894);
    do {
        value = rd8((uint16_t)(0xC7FB + index));
        wr8((uint16_t)(0xC7FC + index), value);
        index--;
    } while (index != 0);
    value = RD8(OBJ->work_e[slot]);
    value = (uint8_t)(value + RD8(OBJ->work_d[slot]));
    wr8(0xC7FC, value);
}

void abi_LeadTrail101D(void)
{
    LeadTrail101D(cpu.x);
}

/*
 * @routine 12DC:21F LeadTrail12DC
 * @run 70:BA1F
 * WHAT IT DOES: Counts OBJ_WORK_H, runs three of the overlay's steps, moves the $F0-byte trail at $BA41 along one and puts OBJ_WORK_E plus OBJ_WORK_D at its head.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeadTrail12DC(uint8_t slot)
{
    uint8_t index = 0xEF, value;

    (void)INC8(OBJ->work_h[slot]);
    resident(slot, 0xBA25, 0xBB31);
    resident(slot, 0xBA28, 0xBB5C);
    resident(slot, 0xBA2B, 0xBB88);
    do {
        value = rd8((uint16_t)(0xBA40 + index));
        wr8((uint16_t)(0xBA41 + index), value);
        index--;
    } while (index != 0);
    value = RD8(OBJ->work_e[slot]);
    value = (uint8_t)(value + RD8(OBJ->work_d[slot]));
    wr8(0xBA41, value);
}

void abi_LeadTrail12DC(void)
{
    LeadTrail12DC(cpu.x);
}

/*
 * @routine 18DB:153 ChannelByFrame18DB
 * @run 70:B153
 * WHAT IT DOES: Counts OBJ_WORK_D, runs $B183 and $B1AE; while OBJ_WORK_J is 0, a frame from $52 on starts its list channel in slot 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChannelByFrame18DB(uint8_t slot)
{
    uint8_t frame, command;

    (void)INC8(OBJ->work_d[slot]);
    resident(slot, 0xB159, 0xB183);
    resident(slot, 0xB15C, 0xB1AE);
    if (RD8(OBJ->work_j[slot]) != 0) {
        return;
    }
    frame = RD8(OBJ->frame[slot]);
    if (frame < 0x52) {
        return;
    }
    command = rd8((uint16_t)(0xB175 + (uint8_t)(frame - 0x52)));
    push8(slot);
    list_channel2(command, 0x04, 0xB173);
    (void)pull8();
}

void abi_ChannelByFrame18DB(void)
{
    ChannelByFrame18DB(cpu.x);
}

/*
 * @routine 088A:6DF FallOrRun088A
 * @run 70:AEDF
 * WHAT IT DOES: Frame $0A; first falls until it is on the first screen (Y high byte 0), then runs $AF03 each time.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallOrRun088A(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x0A);
    if (RD8(OBJ->substate[slot]) == 0) {
        gravity(slot, 0xAEEC);
        move(slot, 0xAEEF);
        if (RD8(OBJ->y_hi[slot]) == 0) {
            (void)INC8(OBJ->substate[slot]);
        }
        return;
    }
    resident(slot, 0xAEFB, 0xAF03);
    (void)RD8(OBJ->state[slot]);                 /* compared with 1; either way it returns */
}

void abi_FallOrRun088A(void)
{
    FallOrRun088A(cpu.x);
}

/*
 * @routine 0F6C:770 FaceHopStateTen0F6C
 * @run 70:BF70
 * WHAT IT DOES: Faces the player, starts a hop, runs $BF97, OBJ_WORK_D $0E, runs $C35F and goes to state 10.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceHopStateTen0F6C(uint8_t slot)
{
    uint8_t side;

    side = side_bit(slot, 0xBF73);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0xFD);
    resident(slot, 0xBF88, 0xBF97);              /* the speed by distance */
    WR8(OBJ->work_d[slot], 0x0E);
    resident(slot, 0xBF90, 0xC35F);              /* the list restart */
    WR8(OBJ->state[slot], 0x0A);
}

void abi_FaceHopStateTen0F6C(void)
{
    FaceHopStateTen0F6C(cpu.x);
}

/*
 * @routine 101E:3E5 OrbitByTrail101E
 * @run 71:CBE5
 * WHAT IT DOES: Runs $CC2B, then out at the angle the trail holds at this piece's lag; slot $10's OBJ_WORK_M counts the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitByTrail101E(uint8_t slot)
{
    uint8_t index, value;

    resident(slot, 0xCBE8, 0xCC2B);              /* follow the previous piece */
    index = RD8(OBJ->work_d[slot]);
    index = rd8((uint16_t)(0xCC1B + index));
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    value = rd8((uint16_t)(0xC7FC + index));
    WR8(OBJ->work_e[slot], value);
    velocity_from_angle(value, slot, 0xCBFF);
    move(slot, 0xCC02);
    if (RD8(OBJ->work_m[0x10]) == 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_OrbitByTrail101E(void)
{
    OrbitByTrail101E(cpu.x);
}

/*
 * @routine 0EBF:234 TurnBackAtRandom0EBF
 * @run 71:D234
 * WHAT IT DOES: Keeps the facing, picks OBJ_WORK_I from the distance to the player, runs $D25D, turns the velocity back, runs $D2C9; substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnBackAtRandom0EBF(uint8_t slot, bool carry)
{
    Sum distance;
    uint8_t facing;

    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_k[slot], facing);
    jsr_push(0xD23D);
    distance = PlayerDistanceSum(slot, carry);
    jsr_pop();
    WR8(OBJ->work_i[slot], (uint8_t)(distance.value & 0x0F));
    resident(slot, 0xD245, 0xD25D);              /* the speed row */
    jsr_push(0xD248);
    (void)NegateVelocityX(slot);
    jsr_pop();
    jsr_push(0xD24B);
    (void)NegateVelocityY(slot);
    jsr_pop();
    resident(slot, 0xD24E, 0xD2C9);
    WR8(OBJ->work_d[slot], 0x0C);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_TurnBackAtRandom0EBF(void)
{
    TurnBackAtRandom0EBF(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 0EBF:2DE RunThenNewCourse0EBF
 * @run 71:D2DE
 * WHAT IT DOES: Animates and moves for OBJ_WORK_D counts; then sound $C7, $D25D, a new count of $18-$97 in OBJ_WORK_J, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunThenNewCourse0EBF(uint8_t slot)
{
    RandomResult r;

    resident_y(slot, 0x04, 0xD2E3, 0xD19C);      /* face and animate: it leaves the Y the sound keeps */
    move(slot, 0xD2E6);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    sound(0xC7, slot, cpu.y, 0xD2F0);
    resident(slot, 0xD2F3, 0xD25D);
    r = random_(0xD2F6);
    WR8(OBJ->work_j[slot], (uint8_t)((r.value & 0x7F) + 0x18));
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_RunThenNewCourse0EBF(void)
{
    RunThenNewCourse0EBF(cpu.x);
}

/*
 * @routine 0EBD:27C DoorRouteByHit0EBD
 * @run 71:C27C
 * WHAT IT DOES: A flagged door: while it is not held and the player is ready, a weak hit takes the route in the start argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DoorRouteByHit0EBD(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    value = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((uint8_t)(value & rd8(PlayerDoorReady)) == 0) {
        return;
    }
    value = RD8(OBJ->hit_taken[slot]);
    if (value == 0) {
        return;
    }
    if (value >= 0x03) {
        return;
    }
    WR8(ZP->field8c, (uint8_t)(0x80 | RD8(OBJ->start_arg[slot])));
    WR8(ZP->field82, 0x02);
    WR8(ZP->sub_step, 0x03);
}

void abi_DoorRouteByHit0EBD(void)
{
    DoorRouteByHit0EBD(cpu.x);
}

/*
 * @routine 088A:610 StateSixteenWhenHit088A
 * @run 70:AE10
 * WHAT IT DOES: Hit outside states 16 and 18: sound $54, runs $B791, stops and goes to state 16.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StateSixteenWhenHit088A(uint8_t slot, uint8_t y)
{
    uint8_t state;

    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    state = RD8(OBJ->state[slot]);
    if (state == 0x10 || state == 0x12) {
        return;
    }
    sound(0x54, slot, y, 0xAE27);
    resident(slot, 0xAE2A, 0xB791);              /* turns or clears slots $12-$15 */
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->state[slot], 0x10);
    WR8(OBJ->substate[slot], 0);
}

void abi_StateSixteenWhenHit088A(void)
{
    StateSixteenWhenHit088A(cpu.x, cpu.y);
}

/*
 * @routine 0EBE:4B6 AnimateThenLeapAcross0EBE
 * @run 71:CCB6
 * WHAT IT DOES: At the end of the list leaps toward the farther half of the screen, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenLeapAcross0EBE(uint8_t slot)
{
    uint8_t index, speed;

    resident_y(slot, 0x04, 0xCCBB, 0xCB86);          /* face and animate: Z the list's end */
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    index = (uint8_t)((RD8(OBJ->x_lo[slot]) >> 7) ^ 0x01);   /* two ROLs and AND #1: bit 7 */
    wr8(zHitSlot, index);
    index = rd8(zHitSlot);
    speed = rd8((uint16_t)(0xCCE5 + index));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_AnimateThenLeapAcross0EBE(void)
{
    AnimateThenLeapAcross0EBE(cpu.x);
}

/*
 * @routine 161C:14C AnimateThenLeapAcross161C
 * @run 70:B94C
 * WHAT IT DOES: At the end of the list leaps toward the farther half of the screen, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenLeapAcross161C(uint8_t slot)
{
    uint8_t index, speed;

    resident_y(slot, 0x04, 0xB951, 0xB81C);          /* face and animate: Z the list's end */
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    index = (uint8_t)((RD8(OBJ->x_lo[slot]) >> 7) ^ 0x01);   /* two ROLs and AND #1: bit 7 */
    wr8(zHitSlot, index);
    index = rd8(zHitSlot);
    speed = rd8((uint16_t)(0xB97B + index));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_AnimateThenLeapAcross161C(void)
{
    AnimateThenLeapAcross161C(cpu.x);
}

/*
 * @routine 101D:480 CloseDoorOnScreen7_101D
 * @run 71:C480
 * WHAT IT DOES: On screen 7: holds the scroll there, starts the list channels and script $8A, holds the door, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CloseDoorOnScreen7_101D(uint8_t slot)
{
    if (rd8(ScrollXHiScreen) != 0x07) {
        return;
    }
    wr8(ScrollXMinHi, 0x07);
    push8(slot);
    list_channel2(0x86, 0x05, 0xC494);
    if (rd8(zCharacter) != 0) {
        list_channel2(0x87, 0x04, 0xC49F);
    }
    script_at(0x8A, 0x05, 0xC4A6);
    wr8(StageDoorHeld, 0x01);
    (void)pull8();
    (void)INC8(OBJ->substate[slot]);
}

void abi_CloseDoorOnScreen7_101D(void)
{
    CloseDoorOnScreen7_101D(cpu.x);
}

/*
 * @routine 117B:300 TouchThenTurn117B
 * @run 70:B300
 * WHAT IT DOES: Calls $AA35 with the point $1C,$1A, taking the push off again; on contact with slot 0 rising or falling, faces the player and goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TouchThenTurn117B(uint8_t slot)
{
    uint8_t push, side;

    WR8(OBJ->sprite_attr[slot], 0x83);
    WR8(ZP->temp08, 0x1C);
    WR8(ZP->temp09, 0x1A);
    resident_a(slot, 0x1A, 0xB310, 0xAA35);      /* the contact test: C touched */
    push8((uint8_t)((cpu.p | P_B) & (uint8_t)~P_T));   /* PHP and PLP keep its flags over the AND */
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    cpu.p = pull8();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    if (RD8(OBJ->vy_hi[0]) == 0) {
        return;
    }
    side = side_bit(slot, 0xB322);
    WR8(OBJ->work_e[slot], side);
    WR8(OBJ->work_d[slot], 0x05);
    (void)INC8(OBJ->state[slot]);
}

void abi_TouchThenTurn117B(void)
{
    TouchThenTurn117B(cpu.x);
}

/*
 * @routine 12DE:078 AnimateByWorkDThenState12DE
 * @run 71:C878
 * WHAT IT DOES: Runs the frame list bits 4-6 of OBJ_WORK_D halved pick, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateByWorkDThenState12DE(uint8_t slot)
{
    JumpTableLayout layout = { 0xC8A3 };
    Jump jump;
    FrameStep step;
    uint8_t y;

    step = step_list_at(slot, (uint8_t)((RD8(OBJ->work_d[slot]) & 0x70) >> 5), 0xC9B9, &y, 0xC891);
    cpu.x = slot;
    step_frames_exit_shim(step, y);              /* the jump table's target takes the registers */
    jump = JumpByStateTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_AnimateByWorkDThenState12DE(void)
{
    AnimateByWorkDThenState12DE(cpu.x);
}
