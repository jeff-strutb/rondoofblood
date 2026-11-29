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
#include "calls_b15.h"

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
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

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
    jsr_pop();
}

/* BNE after StepObjectFrames: true when the list ended. */
static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static PlayerDistance near_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d;
}

static void step_list_y(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    (void)StepObjectFrames(slot, y);
    jsr_pop();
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

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static void resident_call(uint8_t slot, uint8_t y, uint16_t ret, uint16_t run)
{
    cpu.x = slot;
    cpu.y = y;
    call_routine(ret, run);
}

static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
    jsr_pop();
}

static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;

    jsr_push(ret);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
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

/*
 * @routine 0EBE:371 AnimateThenDrift0EBE
 * @run 71:CB71
 * WHAT IT DOES: Faces the player and animates; with carry set from that, moves across at the speed OBJ_WORK_E picks.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: Y OBJ_WORK_E when it moved, else as the animation left it.
 */
uint8_t AnimateThenDrift0EBE(uint8_t slot)
{
    uint8_t index, speed;

    resident_call(slot, 0, 0xCB75, 0xCB86);             /* face and animate: C a new frame */
    if ((cpu.p & P_C) == 0) {
        return cpu.y;
    }
    index = RD8(OBJ->work_e[slot]);
    speed = rd8((uint16_t)(0xCB84 + index));
    WR8(OBJ->vx_hi[slot], speed);
    move_x(slot, 0xCB83);
    return index;
}

void abi_AnimateThenDrift0EBE(void)
{
    cpu.y = AnimateThenDrift0EBE(cpu.x);
}

/*
 * @routine 161C:007 AnimateThenDrift161C
 * @run 70:B807
 * WHAT IT DOES: Faces the player and animates; with carry set from that, moves across at the speed OBJ_WORK_E picks.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenDrift161C(uint8_t slot)
{
    uint8_t index, speed;

    resident_call(slot, 0, 0xB80B, 0xB81C);             /* face and animate: C a new frame */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    index = RD8(OBJ->work_e[slot]);
    speed = rd8((uint16_t)(0xB81A + index));
    WR8(OBJ->vx_hi[slot], speed);
    move_x(slot, 0xB819);
}

void abi_AnimateThenDrift161C(void)
{
    AnimateThenDrift161C(cpu.x);
}

/*
 * @routine 0EBE:4F2 AnimateThenStateThree0EBE
 * @run 71:CCF2
 * WHAT IT DOES: Runs the second frame list; at its end state 3 from the start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenStateThree0EBE(uint8_t slot)
{
    resident_call(slot, 0x06, 0xCCF7, 0xCB86);          /* face and animate: Z the list's end */
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
}

void abi_AnimateThenStateThree0EBE(void)
{
    AnimateThenStateThree0EBE(cpu.x);
}

/*
 * @routine 161C:188 AnimateThenStateThree161C
 * @run 70:B988
 * WHAT IT DOES: Runs the second frame list; at its end state 3 from the start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenStateThree161C(uint8_t slot)
{
    resident_call(slot, 0x06, 0xB98D, 0xB81C);          /* face and animate: Z the list's end */
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
}

void abi_AnimateThenStateThree161C(void)
{
    AnimateThenStateThree161C(cpu.x);
}

/*
 * @routine 0EBD:268 CountThenRecordClear0EBD
 * @run 71:C268
 * WHAT IT DOES: Runs $B22B; when OBJ_WORK_D runs out, records the event and clears.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenRecordClear0EBD(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xC26B, 0xB22B);
    if (RD8(OBJ->work_d[slot]) == 0) {
        return;
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    record_event(slot, 0xC278);
    ClearObject(slot);
}

void abi_CountThenRecordClear0EBD(void)
{
    CountThenRecordClear0EBD(cpu.x);
}

/*
 * @routine 10CD:439 AnimateByWorkF10CD
 * @run 71:C439
 * WHAT IT DOES: Runs the frame list OBJ_WORK_F picks, in sprite set 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateByWorkF10CD(uint8_t slot)
{
    uint8_t y;

    (void)step_list_at(slot, RD8(OBJ->work_f[slot]), 0xC4C1, &y, 0xC44B);
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_AnimateByWorkF10CD(void)
{
    AnimateByWorkF10CD(cpu.x);
}

/*
 * @routine 101D:4B0 ListThenHittable101D
 * @run 71:C4B0
 * WHAT IT DOES: Runs the list at $C4C9; at its end the object is hit-tested and the state counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenHittable101D(uint8_t slot)
{
    if (step_list(slot, 0xC4C9, true, 0xC4BB) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenHittable101D(void)
{
    ListThenHittable101D(cpu.x);
}

/*
 * @routine 12DE:15A DriftThenPickBySide12DE
 * @run 71:C95A
 * WHAT IT DOES: Moves across for OBJ_WORK_E counts, then picks OBJ_WORK_H by the player's side and the state counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DriftThenPickBySide12DE(uint8_t slot)
{
    SideResult side;
    uint8_t value;

    move_x(slot, 0xC95D);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    jsr_push(0xC965);
    side = SideOfPlayer(slot);
    jsr_pop();
    value = rd8((uint16_t)(0xC8F0 + ((side.sides >> 1) & 0x01)));
    WR8(OBJ->work_h[slot], value);
    (void)INC8(OBJ->state[slot]);
}

void abi_DriftThenPickBySide12DE(void)
{
    DriftThenPickBySide12DE(cpu.x);
}

/*
 * @routine 101C:5DF FollowSlotZeroFor101C
 * @run 70:BDDF
 * WHAT IT DOES: Stays by slot 0 for OBJ_WORK_D counts; cleared then, or in game sub-mode 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlotZeroFor101C(uint8_t slot)
{
    if (rd8(zGameSubMode) == 0x04) {
        ClearObject(slot);
        return;
    }
    copy_back(0x00, slot, 0xBDED);
    move(slot, 0xBDF0);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_FollowSlotZeroFor101C(void)
{
    FollowSlotZeroFor101C(cpu.x);
}

/*
 * @routine 117B:330 PointCallThenCount117B
 * @run 70:B330
 * WHAT IT DOES: Calls $AA35 with the point $1C,$1A, takes bits 1-2 off the player's push, and after OBJ_WORK_D counts the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PointCallThenCount117B(uint8_t slot)
{
    uint8_t push;

    WR8(ZP->temp08, 0x1C);
    WR8(ZP->temp09, 0x1A);
    cpu.x = slot;                               /* the resident contact test takes the registers */
    cpu.a = 0x1A;
    abi_nz(cpu.a);
    call_routine(0xB33B, 0xAA35);
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_PointCallThenCount117B(void)
{
    PointCallThenCount117B(cpu.x);
}

/*
 * @routine 13FB:6AB ListCallThenSubstate13FB
 * @run 70:B6AB
 * WHAT IT DOES: Runs the list at $B6C5 and $B6CC; carry from it counts the substate on with the animation from the start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListCallThenSubstate13FB(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xB6C5, true, &y, 0xB6B6);
    resident_call(slot, y, 0xB6B9, 0xB6CC);      /* the fall and probe: C landed */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListCallThenSubstate13FB(void)
{
    ListCallThenSubstate13FB(cpu.x, cpu.y);
}

/*
 * @routine 088A:703 FrameLandCall088A
 * @run 70:AF03
 * WHAT IT DOES: Frame $0A; on landing runs $B784, counts the state on and runs $AF1E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FrameLandCall088A(uint8_t slot, uint8_t y)
{
    Mover mover;

    WR8(OBJ->frame[slot], 0x0A);
    WR8(OBJ->work_f[slot], 0x10);
    jsr_push(0xAF12);
    mover = StopOnLanding(0x04, slot, y, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    resident_call(slot, mover.wall.column, 0xAF17, 0xB784);
    (void)INC8(OBJ->state[slot]);
    cpu.x = slot;
    call_routine(0xAF1D, 0xAF1E);
}

void abi_FrameLandCall088A(void)
{
    FrameLandCall088A(cpu.x, cpu.y);
}

/*
 * @routine 117F:43E TurnToAttack117F
 * @run 71:D43E
 * WHAT IT DOES: Looks ahead (in OBJ_WORK_F the way to go); with carry clear and the player nearer than $50 across, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnToAttack117F(uint8_t slot)
{
    uint8_t facing;

    cpu.x = slot;
    call_routine(0xD441, 0xD459);                /* the resident walk */
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_f[slot], facing);
    cpu.x = slot;
    call_routine(0xD44A, 0xD486);                /* the resident count: C done */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    if (near_x(slot, 0xD44F).distance >= 0x50) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_TurnToAttack117F(void)
{
    TurnToAttack117F(cpu.x);
}

/*
 * @routine 161D:654 TurnToAttack161D
 * @run 71:C654
 * WHAT IT DOES: Looks ahead (in OBJ_WORK_E the way to go); with carry clear and the player nearer than $4C across, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnToAttack161D(uint8_t slot)
{
    uint8_t facing;

    cpu.x = slot;
    call_routine(0xC657, 0xC66F);                /* the resident walk */
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_e[slot], facing);
    cpu.x = slot;
    call_routine(0xC660, 0xC6A6);                /* the resident count: C done */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    if (near_x(slot, 0xC665).distance >= 0x4C) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_TurnToAttack161D(void)
{
    TurnToAttack161D(cpu.x);
}

/*
 * @routine 117F:49F TurnToBackOff117F
 * @run 71:D49F
 * WHAT IT DOES: Looks ahead (in OBJ_WORK_F the way to go); with carry clear and the player at least $78 across, state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnToBackOff117F(uint8_t slot)
{
    uint8_t facing;

    cpu.x = slot;
    call_routine(0xD4A2, 0xD459);                /* the resident walk */
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_f[slot], (uint8_t)(facing ^ 0x01));
    cpu.x = slot;
    call_routine(0xD4AD, 0xD486);                /* the resident count: C done */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    if (near_x(slot, 0xD4B2).distance < 0x78) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_TurnToBackOff117F(void)
{
    TurnToBackOff117F(cpu.x);
}

/*
 * @routine 161D:6CA TurnToBackOff161D
 * @run 71:C6CA
 * WHAT IT DOES: Looks ahead (in OBJ_WORK_E the way to go); with carry clear and the player at least $74 across, state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnToBackOff161D(uint8_t slot)
{
    uint8_t facing;

    cpu.x = slot;
    call_routine(0xC6CD, 0xC66F);                /* the resident walk */
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)(facing ^ 0x01));
    cpu.x = slot;
    call_routine(0xC6D8, 0xC6A6);                /* the resident count: C done */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    if (near_x(slot, 0xC6DD).distance < 0x74) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_TurnToBackOff161D(void)
{
    TurnToBackOff161D(cpu.x);
}

/*
 * @routine 101F:14A KeepArgsThenClear101F
 * @run 71:D14A
 * WHAT IT DOES: Fills 64 bytes at $7E00 with the start argument (a non-zero one also flips slot 0), records the event and clears.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void KeepArgsThenClear101F(uint8_t slot)
{
    uint8_t index = 0, arg;

    if (RD8(OBJ->start_arg[slot]) != 0) {
        WR8(OBJ->sprite_flip[0], 0xC0);
    }
    arg = RD8(OBJ->start_arg[slot]);
    do {
        wr8((uint16_t)(0x7E00 + index), arg);
        index++;
    } while (index != 0x40);
    record_event(slot, 0xD163);
    ClearObject(slot);
}

void abi_KeepArgsThenClear101F(void)
{
    KeepArgsThenClear101F(cpu.x);
}

/*
 * @routine 101F:652 ChannelScriptThenClear101F
 * @run 71:D652
 * WHAT IT DOES: Once zField92 is set, or in game sub-mode 0: list channel $88, script $82, and the object goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChannelScriptThenClear101F(uint8_t slot)
{
    if (rd8(zField92) == 0) {
        if (rd8(zGameSubMode) != 0) {
            return;
        }
    }
    push8(slot);
    list_channel2(0x88, 0x06, 0xD663);
    script_at(0x82, 0x05, 0xD66A);
    (void)pull8();
    ClearObject(slot);
}

void abi_ChannelScriptThenClear101F(void)
{
    ChannelScriptThenClear101F(cpu.x);
}

/*
 * @routine 10CB:304 ListThenSound46_10CB
 * @run 70:B304
 * WHAT IT DOES: Runs $B383 and the list at $B320; at its end sound $46, OBJ_WORK_F cleared, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSound46_10CB(uint8_t slot, uint8_t y)
{
    resident_call(slot, y, 0xB307, 0xB383);      /* the script by frame */
    y = cpu.y;
    if (step_list_both(slot, 0xB320, true, &y, 0xB312) != FRAME_LIST_ENDED) {
        return;
    }
    sound(0x46, slot, y, 0xB319);
    WR8(OBJ->work_f[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenSound46_10CB(void)
{
    ListThenSound46_10CB(cpu.x, cpu.y);
}

/*
 * @routine 088B:791 TurnOrClearSlots12to15_088B
 * @run 70:B791
 * WHAT IT DOES: Of slots $12-$15, those with OBJ_WORK_D 2 become kind $9C, the rest are cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void TurnOrClearSlots12to15_088B(uint8_t slot)
{
    uint8_t object = 0x12;

    push8(slot);
    do {
        if (RD8(OBJ->work_d[object]) == 0x02) {
            WR8(OBJ->kind[object], 0x9C);
            WR8(OBJ->state[object], 0);
        } else {
            jsr_push(0xB7A8);
            ClearObject(object);
            jsr_pop();
        }
        object++;
    } while (object < 0x16);
    cpu.x = pull8();                            /* the object back in X for the caller */
    abi_nz(cpu.x);
}

void abi_TurnOrClearSlots12to15_088B(void)
{
    TurnOrClearSlots12to15_088B(cpu.x);
}

/*
 * @routine 0EBF:444 WaitFrameListThenState0EBF
 * @run 71:D444
 * WHAT IT DOES: Animates for $1C counts, then state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitFrameListThenState0EBF(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->work_d[slot], 0x1C);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    resident_call(slot, 0x02, 0xD457, 0xD19C);   /* face and animate */
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_WaitFrameListThenState0EBF(void)
{
    WaitFrameListThenState0EBF(cpu.x);
}

/*
 * @routine 0EBD:547 ListThenResetOther0EBD
 * @run 71:C547
 * WHAT IT DOES: At the end of the list at $C566 clears the start argument of the slot in OBJ_WORK_F; OBJ_WORK_G $80, state 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenResetOther0EBD(uint8_t slot)
{
    uint8_t other;

    if (step_list(slot, 0xC566, true, 0xC552) != FRAME_LIST_ENDED) {
        return;
    }
    other = RD8(OBJ->work_f[slot]);
    WR8(OBJ->start_arg[other], 0x00);
    WR8(OBJ->work_g[slot], 0x80);
    WR8(OBJ->state[slot], 0x01);
}

void abi_ListThenResetOther0EBD(void)
{
    ListThenResetOther0EBD(cpu.x);
}

/*
 * @routine 12DC:3F4 FallToFloorA4_12DC
 * @run 70:BBF4
 * WHAT IT DOES: Falls with gravity; at Y $A4 it stops there, carry set.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool FallToFloorA4_12DC(uint8_t slot, uint8_t *y, bool carry)
{
    WR8(ZP->product.mid, 0x04);
    jsr_push(0xBBFD);
    *y = ProbeTerrain(0x22, slot, *y, carry).column;
    jsr_pop();
    move(slot, 0xBC00);
    gravity(slot, 0xBC03);
    if (RD8(OBJ->y_lo[slot]) < 0xA4) {
        return false;
    }
    WR8(OBJ->y_lo[slot], 0xA4);
    return true;
}

void abi_FallToFloorA4_12DC(void)
{
    uint8_t y = cpu.y;
    bool landed = FallToFloorA4_12DC(cpu.x, &y, (cpu.p & P_C) != 0);

    cpu.y = y;                                  /* the probed column, which a caller's sound command keeps */
    abi_flag(P_C, landed);                      /* its callers branch on C */
}

/*
 * @routine 12DE:2F4 FallToFloor93_12DE
 * @run 71:CAF4
 * WHAT IT DOES: Falls with gravity; at Y $93 it stops there, carry set.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool FallToFloor93_12DE(uint8_t slot, uint8_t *y, bool carry)
{
    WR8(ZP->product.mid, 0x0A);
    jsr_push(0xCAFD);
    *y = ProbeTerrain(0x22, slot, *y, carry).column;
    jsr_pop();
    move(slot, 0xCB00);
    gravity(slot, 0xCB03);
    if (RD8(OBJ->y_lo[slot]) < 0x93) {
        return false;
    }
    WR8(OBJ->y_lo[slot], 0x93);
    return true;
}

void abi_FallToFloor93_12DE(void)
{
    uint8_t y = cpu.y;
    bool landed = FallToFloor93_12DE(cpu.x, &y, (cpu.p & P_C) != 0);

    cpu.y = y;                                  /* the probed column, which a caller's sound command keeps */
    abi_flag(P_C, landed);                      /* its callers branch on C */
}

/*
 * @routine 0E0B:795 StartFifteenKind2B_0E0B
 * @run 70:B795
 * WHAT IT DOES: Starts numbered kind $2B objects facing the same way in slots $20-$2E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartFifteenKind2B_0E0B(uint8_t slot)
{
    uint8_t object = 0x20, value;

    WR8(ZP->temp00, 0);
    do {
        clear_slot(object, 0xB79C);
        start_at_place(0x2B, slot, object, 0xB7A1);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[object], value);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[object], value);
        (void)INC8(ZP->temp00);
        object++;
    } while (object < 0x2F);
}

void abi_StartFifteenKind2B_0E0B(void)
{
    StartFifteenKind2B_0E0B(cpu.x);
}

/*
 * @routine 12DD:037 StateWhileOwner12DD
 * @run 71:C037
 * WHAT IT DOES: While slot $10 holds kind $2C the state's handler runs; else the object goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StateWhileOwner12DD(uint8_t slot)
{
    JumpTableLayout layout = { 0xC053 };
    Jump jump;

    if (RD8(OBJ->kind[0x10]) != 0x2C) {
        ClearObject(slot);
        return;
    }
    cpu.x = slot;                               /* the jump table's target takes the registers */
    jump = JumpByStateTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_StateWhileOwner12DD(void)
{
    StateWhileOwner12DD(cpu.x);
}

/*
 * @routine 16CC:23C StateWhileOwner16CC
 * @run 70:BA3C
 * WHAT IT DOES: While slot $16 holds kind $23 the state's handler runs; else the object goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StateWhileOwner16CC(uint8_t slot)
{
    JumpTableLayout layout = { 0xBA58 };
    Jump jump;

    if (RD8(OBJ->kind[0x16]) != 0x23) {
        ClearObject(slot);
        return;
    }
    cpu.x = slot;                               /* the jump table's target takes the registers */
    jump = JumpByStateTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_StateWhileOwner16CC(void)
{
    StateWhileOwner16CC(cpu.x);
}

/*
 * @routine 16CB:14B CountHitsThenState16CB
 * @run 70:B14B
 * WHAT IT DOES: Counts OBJ_WORK_J, runs $B175, $B195 and $B1F4, then the state's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountHitsThenState16CB(uint8_t slot)
{
    JumpTableLayout layout = { 0xB169 };
    Jump jump;

    (void)INC8(OBJ->work_j[slot]);
    cpu.x = slot;
    call_routine(0xB151, 0xB175);                /* the resident checks */
    call_routine(0xB154, 0xB195);
    call_routine(0xB157, 0xB1F4);
    jump = JumpByStateTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_CountHitsThenState16CB(void)
{
    CountHitsThenState16CB(cpu.x);
}

/*
 * @routine 0E0B:6CD KeepLastPointLandSubstate0E0B
 * @run 70:B6CD
 * WHAT IT DOES: Sets PlayerKeepsLastPoint, stops on landing, then the substate's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void KeepLastPointLandSubstate0E0B(uint8_t slot, uint8_t y)
{
    JumpTableLayout layout = { 0xB6E9 };
    Jump jump;

    wr8(PlayerKeepsLastPoint, 0x01);
    jsr_push(0xB6D7);
    cpu.x = slot;
    mover_exit_shim(StopOnLanding(0x04, slot, y, false), 0x01);    /* its registers go on to the target */
    jsr_pop();
    jump = JumpByPhaseTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_KeepLastPointLandSubstate0E0B(void)
{
    KeepLastPointLandSubstate0E0B(cpu.x, cpu.y);
}
