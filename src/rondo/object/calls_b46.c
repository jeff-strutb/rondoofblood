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
#include "calls_b46.h"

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

#include "ops6280.h"
#include "leaf_b.h"
#include "leaf_b3.h"
#include "leaf_b4.h"
#include "calls_b6.h"
#include "calls_b9.h"
#include "calls_b14.h"
#include "calls_b35.h"
#include "calls_b37.h"
#include "common_objects.h"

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

static void asl_(void)
{
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
}

static void tay_(void)
{
    cpu.y = cpu.a;
}

static void state_(uint8_t slot, uint8_t state)
{
    put_(COL(OBJ->state), slot, state);
}

static void stop_here_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static void BellEndTest0EBB_(void);
static void ListThen16_0EBC_(uint8_t slot, uint16_t ret);
static void ChainGo0EBC_(uint8_t slot);
static void ChainHop0EBC_(uint8_t slot);

/* RMB of a zero page bit: the byte and-ed with `keep`, no flags. */
static void RMW8_zp_(uint16_t at, uint8_t keep)
{
    uint8_t v = rd8(at);

    wr8(at, (uint8_t)(v & keep));
}

/* SMB4 of zPlayerPush, no flags. */
static void smb4_player_push_(void)
{
    uint8_t v = rd8(zPlayerPush);

    wr8(zPlayerPush, (uint8_t)(v | 0x10));
}

/* DebrisBelow0EBB from its read of the Y low on. */
static void debris_tail0EBB_(uint8_t slot)
{
    lda(RD8(OBJ->y_lo[slot]));
    push8(cpu.a);
    add_a(0x08, false);
    WR8(OBJ->y_lo[slot], cpu.a);
    sound(0x23, 0xB4A4);
    cpu.a = 0;
    call_routine(0xB4A8, 0xA90B);
    lda(pull8());
    WR8(OBJ->y_lo[slot], cpu.a);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->work_k[slot], 0);
}

static void abi_ClearObjectHere_(void)
{
    ClearObject(cpu.x);
}

static void void_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void tst_(uint8_t slot, uint8_t mask, uint16_t column)
{
    op_tst(mask, RD8_IDX(column, slot));
}

static void rol_column_(uint8_t slot, uint16_t column)
{
    abi_flag(P_C, rol_mem((uint16_t)(column + slot), (cpu.p & P_C) != 0));
}

static void move_y_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
}

/* The two rider routines' shared start: Y added to a screen word in zPushYLo:zPushYHi, and its negation off screen. */
static void zero_pushes_(void)
{
    wr8(zPushXLo, 0);
    wr8(zPushXHi, 0);
    wr8(zPushYLo, 0);
    wr8(zPushYHi, 0);
}

/* BellEndAfter0EBB from its scroll test on. */
static void BellEndTest0EBB_(void)
{
    lda(rd8(ScrollXLo));
    cmp(cpu.a, 0x10);
    if (cpu.a < 0x10) {
        lda(rd8(zGameSubMode));
        cmp(cpu.a, 0x04);
        if (cpu.a != 0x04) {
            lda(RD8(OBJ->y_lo[0]));
            lda((uint8_t)(cpu.a - 1));
            if (cpu.a != 0) {
                lda(RD8(OBJ->y_hi[0]));
                if (cpu.a == 0) {
                    abi_flag(P_C, false);
                    return;
                }
            }
        }
        abi_flag(P_C, true);
        return;
    }
    abi_flag(P_C, false);
}

/* The list at $C14B and OBJ_WORK_N 16 (the end of StartChainAfter0EBC). */
static void ListThen16_0EBC_(uint8_t slot, uint16_t ret)
{
    step_list(slot, 0xC14B, true, ret);
    lda(0x10);
    WR8(OBJ->work_n[slot], cpu.a);
}

/* State 3 to the left (the end of ChainWait0EBC). */
static void ChainGo0EBC_(uint8_t slot)
{
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    lda(0x80);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0x00);
    WR8(OBJ->vx_hi[slot], cpu.a);
    stop_here_(slot);
}

/* State 2 hopping left (the end of ChainEnd0EBC). */
static void ChainHop0EBC_(uint8_t slot)
{
    lda(0x02);
    WR8(OBJ->state[slot], cpu.a);
    lda(0x80);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0xFB);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(0x80);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0xFF);
    WR8(OBJ->vx_hi[slot], cpu.a);
}

/*
 * @routine 0EBB:783 AboveAll0EBB
 * @run 70:B783
 * @stop B788
 * WHAT IT DOES: zTemp11 $FF.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void AboveAll0EBB(void)
{
    lda(0xFF);
    WR8(ZP->temp11, cpu.a);
}

void abi_AboveAll0EBB(void)
{
    AboveAll0EBB();
}

/*
 * @routine 0EBC:011 HalveAbove0EBB
 * @run 70:B811
 * @stop B824
 * WHAT IT DOES: zTemp11 $FF; unless the step after entry Y is 4, halves the word with a 1 above.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void HalveAbove0EBB(void)
{
    lda(0xFF);
    WR8(ZP->temp11, cpu.a);
    cpu.y = (uint8_t)(cpu.y + 1);
    cpu.y = (uint8_t)(cpu.y + 1);
    abi_nz(cpu.y);
    lda(rd8((uint16_t)(0xB61C + cpu.y)));
    cmp(cpu.a, 0x04);
    if (cpu.a == 0x04) {
        return;
    }
    abi_flag(P_C, ror_mem(ADDR_OF8(ZP->temp11), true));
    abi_flag(P_C, ror_mem(ADDR_OF8(ZP->temp10), (cpu.p & P_C) != 0));
}

void abi_HalveAbove0EBB(void)
{
    HalveAbove0EBB();
}

/*
 * @routine 0EBB:788 PlankHeight0EBB
 * @run 70:B788
 * @stop B811
 * WHAT IT DOES: The height in zTemp10-zTemp11 of the bell rope under A's place, by slot $11's plank and the level's path.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void PlankHeight0EBB(void)
{
    WR8(ZP->temp10, cpu.a);
    ldy(0x11);
    abi_flag(P_C, false);
    add_a(rd8(ScrollXLo), (cpu.p & P_C) != 0);
    WR8(ZP->temp00, cpu.a);
    lda(0xFF);
    add_a(rd8(ScrollXHiScreen), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->x_lo[cpu.y]));
    add_a((uint8_t)~0x70, true);
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[cpu.y]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp09, cpu.a);
    lda(RD8(ZP->temp00));
    add_a(RD8(ZP->temp08), false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(ZP->temp01));
    add_a(RD8(ZP->temp09), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(rd8(ScrollXHiScreen));
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        lda(rd8(ScrollXLo));
        cmp(cpu.a, 0x80);
        if (cpu.a < 0x80) {
            AboveAll0EBB();
            return;
        }
    }
    lda(RD8(OBJ->work_i[cpu.y]));
    lda((uint8_t)(cpu.a - 1));
    asl_();
    tay_();
    lda(RD8(ZP->temp01));
    cmp(cpu.a, rd8((uint16_t)(0xB6D0 + cpu.y)));
    if ((cpu.p & P_C) != 0) {
        if ((cpu.p & P_Z) == 0) {
            HalveAbove0EBB();
            return;
        }
        lda(RD8(ZP->temp00));
        cmp(cpu.a, rd8((uint16_t)(0xB6CF + cpu.y)));
        if ((cpu.p & P_C) != 0) {
            HalveAbove0EBB();
            return;
        }
    }
    lda(rd8((uint16_t)(0xB6CF + cpu.y)));
    add_a((uint8_t)~RD8(ZP->temp00), true);
    WR8(ZP->temp02, cpu.a);
    lda(rd8((uint16_t)(0xB6D0 + cpu.y)));
    add_a((uint8_t)~RD8(ZP->temp01), (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
    abi_flag(P_C, LSR8(ZP->temp03));
    abi_flag(P_C, ror_mem(ADDR_OF8(ZP->temp02), (cpu.p & P_C) != 0));
    void_(HalveAbove0EBB, 0xB7EE);
    lda(rd8((uint16_t)(0xB61C + cpu.y)));
    cmp(cpu.a, 0x04);
    if (cpu.a != 0x04) {
        lda(RD8(ZP->temp10));
        add_a((uint8_t)~RD8(ZP->temp02), true);
        WR8(ZP->temp10, cpu.a);
        lda(RD8(ZP->temp11));
        add_a((uint8_t)~RD8(ZP->temp03), (cpu.p & P_C) != 0);
        WR8(ZP->temp11, cpu.a);
        return;
    }
    lda(RD8(ZP->temp10));
    add_a(RD8(ZP->temp02), false);
    WR8(ZP->temp10, cpu.a);
    lda(RD8(ZP->temp11));
    add_a(RD8(ZP->temp03), (cpu.p & P_C) != 0);
    WR8(ZP->temp11, cpu.a);
}

void abi_PlankHeight0EBB(void)
{
    PlankHeight0EBB();
}

/*
 * @routine 0EBB:56A BellEndBelow0EBB
 * @run 70:B56A
 * @stop B574
 * WHAT IT DOES: Carry set where the bell may end, unless it or the object two slots before is busy.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BellEndBelow0EBB(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    lda((uint8_t)(cpu.a | rd8((uint16_t)(0x27FE + cpu.x))));
    if (cpu.a != 0) {
        abi_flag(P_C, false);
        return;
    }
    BellEndTest0EBB_();
}

void abi_BellEndBelow0EBB(void)
{
    BellEndBelow0EBB(cpu.x);
}

/*
 * @routine 0EBB:574 BellEndAfter0EBB
 * @run 70:B574
 * @stop B598
 * WHAT IT DOES: Carry set when the screen is at the bell's end (scroll under $10, in sub-mode 4 or the player at Y 1), unless it or the object two after is busy.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BellEndAfter0EBB(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->substate[(uint8_t)(slot + 2)])));
    if (cpu.a != 0) {
        abi_flag(P_C, false);
        return;
    }
    BellEndTest0EBB_();
}

void abi_BellEndAfter0EBB(void)
{
    BellEndAfter0EBB(cpu.x);
}

/*
 * @routine 0EBB:4B9 CarryPlayerY0EBB
 * @run 70:B4B9
 * @stop B4D3
 * WHAT IT DOES: While bit 0 of OBJ_WORK_D, moves the player down with the object.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CarryPlayerY0EBB(uint8_t slot)
{
    tst_(slot, 0x01, COL(OBJ->work_d));
    if ((cpu.p & P_Z) != 0) {
        return;
    }
    lda(RD8(OBJ->vy_lo[slot]));
    add_a(RD8(OBJ->y_frac[0]), false);
    WR8(OBJ->y_frac[0], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a(RD8(OBJ->y_lo[0]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_lo[0], cpu.a);
}

void abi_CarryPlayerY0EBB(void)
{
    CarryPlayerY0EBB(cpu.x);
}

/*
 * @routine 0EBB:4D3 BounceUp0EBB
 * @run 70:B4D3
 * @stop B4E3
 * WHAT IT DOES: Substate 1 with Y speed -3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BounceUp0EBB(uint8_t slot)
{
    put_(COL(OBJ->substate), slot, 0x01);
    put_(COL(OBJ->vy_lo), slot, 0x00);
    put_(COL(OBJ->vy_hi), slot, 0xFD);
}

void abi_BounceUp0EBB(void)
{
    BounceUp0EBB(cpu.x);
}

/*
 * @routine 0EBB:4E3 UnpushThenMoveX0EBB
 * @run 70:B4E3
 * @stop B4EE
 * WHAT IT DOES: Clears the player's pushes and moves along X.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void UnpushThenMoveX0EBB(uint8_t slot)
{
    zero_pushes_();
    axis_move_exit_shim(ApplyVelocityX(slot));
}

void abi_UnpushThenMoveX0EBB(void)
{
    UnpushThenMoveX0EBB(cpu.x);
}

/*
 * @routine 0EBB:4EE StopPush0EBB
 * @run 70:B4EE
 * @stop B4FB
 * WHAT IT DOES: Stops the object and the push; bit 4 of zPlayerPush off.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopPush0EBB(uint8_t slot)
{
    RMW8_zp_(zPlayerPush, 0xEF);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    wr8(zPushXLo, 0);
    wr8(zPushXHi, 0);
}

void abi_StopPush0EBB(void)
{
    StopPush0EBB(cpu.x);
}

/*
 * @routine 0EBB:4FB RollTowardEnd0EBB
 * @run 70:B4FB
 * @stop B533
 * WHAT IT DOES: Rolls on with the player's push; stops at the end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RollTowardEnd0EBB(uint8_t slot)
{
    lda(rd8(ScrollXHiScreen));
    cmp(cpu.a, rd8(ScrollXMaxHi));
    if ((cpu.p & P_Z) != 0) {
        StopPush0EBB(slot);
        return;
    }
    put_(COL(OBJ->vx_lo), slot, 0x00);
    put_(COL(OBJ->vx_hi), slot, 0x04);
    sub_(BellEndAfter0EBB, slot, 0xB510);
    if ((cpu.p & P_C) != 0) {
        UnpushThenMoveX0EBB(slot);
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    cmp(cpu.a, 0x70);
    if (cpu.a >= 0x70) {
        PushBackAtEnd0EBB(slot);
        return;
    }
    put_(COL(OBJ->vx_lo), slot, 0xE0);
    put_(COL(OBJ->vx_hi), slot, 0x00);
    lda(RD8(OBJ->vx_lo[0]));
    lda((uint8_t)(cpu.a | RD8(OBJ->vx_hi[0])));
    if (cpu.a != 0) {
        run_routine(0xB995);
        return;
    }
    smb4_player_push_();
    jsr_push(0xB533);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    PushBySpeed0EBB(slot);
}

void abi_RollTowardEnd0EBB(void)
{
    RollTowardEnd0EBB(cpu.x);
}

/*
 * @routine 0EBB:540 PushBackAtEnd0EBB
 * @run 70:B540
 * @stop B56A
 * WHAT IT DOES: Pushes with the object's speed but never past the level's end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PushBackAtEnd0EBB(uint8_t slot)
{
    RMW8_zp_(zPlayerPush, 0xEF);
    sub_(PushBySpeed0EBB, slot, 0xB544);
    lda(rd8(zPushXLo));
    add_a(rd8(ScrollXFrac), false);
    WR8(ZP->temp00, cpu.a);
    lda(rd8(zPushXHi));
    add_a(rd8(ScrollXLo), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    cpu.a = 0;
    add_a(rd8(ScrollXHiScreen), (cpu.p & P_C) != 0);
    cmp(cpu.a, rd8(ScrollXMaxHi));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    cpu.a = 0;
    add_a((uint8_t)~rd8(ScrollXFrac), true);
    wr8(zPushXLo, cpu.a);
    cpu.a = 0;
    add_a((uint8_t)~rd8(ScrollXLo), (cpu.p & P_C) != 0);
    wr8(zPushXHi, cpu.a);
}

void abi_PushBackAtEnd0EBB(void)
{
    PushBackAtEnd0EBB(cpu.x);
}

/*
 * @routine 0EBB:598 SlopeStep0EBB
 * @run 70:B598
 * @stop B5C0
 * WHAT IT DOES: Moves the object down the plank's slope with no push.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SlopeStep0EBB(uint8_t slot)
{
    lda(RD8(OBJ->work_i[slot]));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB61B + cpu.y)));
    add_a(RD8(OBJ->y_frac[slot]), false);
    WR8(OBJ->y_frac[slot], cpu.a);
    lda(rd8((uint16_t)(0xB61C + cpu.y)));
    add_a(RD8(OBJ->y_lo[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_lo[slot], cpu.a);
    cpu.a = 0;
    add_a(RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_hi[slot], cpu.a);
    zero_pushes_();
}

void abi_SlopeStep0EBB(void)
{
    SlopeStep0EBB(cpu.x);
}

/*
 * @routine 0EBB:5C0 FollowSlope0EBB
 * @run 70:B5C0
 * @stop B61B
 * WHAT IT DOES: Pushes the screen down the plank's slope, never past its end; at the last plank the object falls.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlope0EBB(uint8_t slot)
{
    op_tst(0x04, rd8(zPlayerPush));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(rd8(ScrollYHiScreen));
    cmp(cpu.a, rd8(ScrollYMaxHi));
    if ((cpu.p & P_Z) == 0) {
        lda(RD8(OBJ->work_i[slot]));
        cmp(cpu.a, 0x13);
        if (cpu.a != 0x13) {
            sub_(BellEndAfter0EBB, slot, 0xB5D7);
            if ((cpu.p & P_C) != 0) {
                SlopeStep0EBB(slot);
                return;
            }
            lda(RD8(OBJ->work_i[slot]));
            asl_();
            tay_();
            lda(rd8((uint16_t)(0xB61B + cpu.y)));
            wr8(zPushYLo, cpu.a);
            lda(rd8((uint16_t)(0xB61C + cpu.y)));
            wr8(zPushYHi, cpu.a);
            lda(rd8(zPushYLo));
            add_a(rd8(ScrollYFrac), false);
            WR8(ZP->temp00, cpu.a);
            lda(rd8(zPushYHi));
            add_a(rd8(ScrollYLo), (cpu.p & P_C) != 0);
            WR8(ZP->temp01, cpu.a);
            cpu.a = 0;
            add_a(rd8(ScrollYHiScreen), (cpu.p & P_C) != 0);
            cmp(cpu.a, rd8(ScrollYMaxHi));
            if ((cpu.p & P_Z) == 0) {
                return;
            }
            cpu.a = 0;
            add_a((uint8_t)~rd8(ScrollYFrac), true);
            wr8(zPushYLo, cpu.a);
            cpu.a = 0;
            add_a((uint8_t)~rd8(ScrollYLo), (cpu.p & P_C) != 0);
            wr8(zPushYHi, cpu.a);
            return;
        }
    }
    put_(COL(OBJ->vy_lo), slot, 0x80);
    put_(COL(OBJ->vy_hi), slot, 0x03);
    axis_move_exit_shim(ApplyVelocityY(slot));
}

void abi_FollowSlope0EBB(void)
{
    FollowSlope0EBB(cpu.x);
}

/*
 * @routine 0EBB:643 NextPlankOnScreen0EBB
 * @run 70:B643
 * @stop B68F
 * WHAT IT DOES: Steps to the next plank by the object's level place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextPlankOnScreen0EBB(uint8_t slot)
{
    lda(RD8(OBJ->work_i[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0x70);
        if (cpu.a >= 0x70) {
            abi_nz(INC8(OBJ->work_i[slot]));
        }
        return;
    }
    lda(RD8(OBJ->work_i[slot]));
    cmp(cpu.a, 0x13);
    if (cpu.a == 0x13) {
        return;
    }
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        cpu.x = slot;
        jsr_push(0xB662);
        abi_SpawnScattered0EBB();
        jsr_pop();
    }
    sub_(PathSetUp0EBB, slot, 0xB665);
    lda(RD8(OBJ->x_lo[slot]));
    add_a((uint8_t)~0x70, true);
    abi_flag(P_C, false);
    add_a(rd8(ScrollXLo), (cpu.p & P_C) != 0);
    WR8(ZP->temp00, cpu.a);
    lda(rd8(ScrollXHiScreen));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_i[slot]));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB6D0 + cpu.y)));
    cmp(cpu.a, RD8(ZP->temp01));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(RD8(ZP->temp00));
    cmp(cpu.a, rd8((uint16_t)(0xB6CF + cpu.y)));
    if ((cpu.p & P_C) != 0) {
        abi_nz(INC8(OBJ->work_i[slot]));
    }
}

void abi_NextPlankOnScreen0EBB(void)
{
    NextPlankOnScreen0EBB(cpu.x);
}

/*
 * @routine 0EBB:68F NextPlankByScroll0EBB
 * @run 70:B68F
 * @stop B6CF
 * WHAT IT DOES: Steps to the next plank as the scroll passes the path's places.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextPlankByScroll0EBB(uint8_t slot)
{
    sub_(BellEndAfter0EBB, slot, 0xB692);
    if ((cpu.p & P_C) != 0) {
        NextPlankOnScreen0EBB(slot);
        return;
    }
    lda(RD8(OBJ->work_i[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0x70);
        if (cpu.a >= 0x70) {
            abi_nz(INC8(OBJ->work_i[slot]));
        }
        return;
    }
    lda(RD8(OBJ->work_i[slot]));
    cmp(cpu.a, 0x13);
    if (cpu.a == 0x13) {
        return;
    }
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        cpu.x = slot;
        jsr_push(0xB6B3);
        abi_SpawnScattered0EBB();
        jsr_pop();
    }
    sub_(PathSetUp0EBB, slot, 0xB6B6);
    lda(RD8(OBJ->work_i[slot]));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB6D0 + cpu.y)));
    cmp(cpu.a, rd8(ScrollXHiScreen));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(rd8(ScrollXLo));
    cmp(cpu.a, rd8((uint16_t)(0xB6CF + cpu.y)));
    if ((cpu.p & P_C) != 0) {
        abi_nz(INC8(OBJ->work_i[slot]));
    }
}

void abi_NextPlankByScroll0EBB(void)
{
    NextPlankByScroll0EBB(cpu.x);
}

/*
 * @routine 0EBB:6F7 PathSetUp0EBB
 * @run 70:B6F7
 * @stop B728
 * WHAT IT DOES: At screen 13 loops the path back to screen 3, twice; after that sets $3DBD-$3DBE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PathSetUp0EBB(uint8_t slot)
{
    lda(RD8(OBJ->work_j[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a >= 0x02) {
        lda(0x23);
        wr8(0x3DBD, cpu.a);
        lda(0x24);
        wr8(0x3DBE, cpu.a);
        return;
    }
    lda(rd8(ScrollXHiScreen));
    cmp(cpu.a, 0x0D);
    if (cpu.a != 0x0D) {
        return;
    }
    lda(0x03);
    wr8(ScrollXHiScreen, cpu.a);
    lda(0x03);
    wr8(ScrollYHiScreen, cpu.a);
    lda(0x9E);
    wr8(LevelStreamLo, cpu.a);
    lda(0xBB);
    wr8(LevelStreamHi, cpu.a);
    abi_nz(INC8(OBJ->work_j[slot]));
}

void abi_PathSetUp0EBB(void)
{
    PathSetUp0EBB(cpu.x);
}

/*
 * @routine 0EBB:172 StruckDoor0EBB
 * @run 70:B172
 * @stop B19D
 * WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, sub-step 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StruckDoor0EBB(uint8_t slot)
{
    lda(rd8(StageDoorHeld));
    lda((uint8_t)(cpu.a ^ 0x01));
    lda((uint8_t)(cpu.a & rd8(PlayerDoorReady)));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    if (cpu.a == 0) {
        return;
    }
    cmp(cpu.a, 0x03);
    if (cpu.a >= 0x03) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0x0F));
    lda((uint8_t)(cpu.a + 1));
    WR8(ZP->field8c, cpu.a);
    lda(0x03);
    WR8(ZP->sub_step, cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
    WR8(OBJ->work_e[slot], 0);
    put_(COL(OBJ->work_d), slot, 0x04);
}

void abi_StruckDoor0EBB(void)
{
    StruckDoor0EBB(cpu.x);
}

/*
 * @routine 0EBB:1C6 RouteAfterDoor0EBB
 * @run 70:B1C6
 * @stop B1EA
 * WHAT IT DOES: Once the route is not set: counts, and for a character with bit 2 of ProgressCharacter takes the other route.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RouteAfterDoor0EBB(uint8_t slot)
{
    lda(RD8(ZP->field8c));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    abi_nz(INC8(OBJ->state[slot]));
    put_(COL(OBJ->work_d), slot, 0x04);
    lda(rd8(ProgressCharacter));
    lda((uint8_t)(cpu.a & 0x04));
    if (cpu.a != 0) {
        lda(RD8(OBJ->start_arg[slot]));
        lda((uint8_t)(cpu.a & 0x0F));
        lda((uint8_t)(cpu.a | 0xA0));
        WR8(OBJ->start_arg[slot], cpu.a);
    }
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a + 1));
    WR8(ZP->field8c, cpu.a);
}

void abi_RouteAfterDoor0EBB(void)
{
    RouteAfterDoor0EBB(cpu.x);
}

/*
 * @routine 0EBB:3A2 LoadWithStage4Setup0EBB
 * @run 70:B3A2
 * @stop B3CD
 * WHAT IT DOES: Runs $9277 as in stage 4's number, loads; without bit 1 of $D5 cleared, else drops with the player facing by bit 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithStage4Setup0EBB(uint8_t slot)
{
    push8(cpu.x);
    lda(RD8(ZP->field82));
    push8(cpu.a);
    lda(0x04);
    WR8(ZP->field82, cpu.a);
    call_routine(0xB3AD, 0x9277);
    cpu.a = pull8();
    abi_nz(cpu.a);
    WR8(ZP->field82, cpu.a);
    pull_x();
    load_record(slot, 0xB3B4);
    lda(rd8(zRaftRider));
    lda((uint8_t)(cpu.a & 0x02));
    if (cpu.a == 0) {
        ClearObject(slot);
        return;
    }
    lda(rd8(zRaftRider));
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[0], cpu.a);
    lda(0x03);
    WR8(OBJ->vy_hi[slot], cpu.a);
    WR8(OBJ->vy_hi[0], cpu.a);
}

void abi_LoadWithStage4Setup0EBB(void)
{
    LoadWithStage4Setup0EBB(cpu.x);
}

/*
 * @routine 0EBB:3FC RunBell0EBB
 * @run 70:B3FC
 * @stop B42C
 * WHAT IT DOES: While on screen: barrels, the rope list, the push, the ride, the roll, the planks and the slope.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunBell0EBB(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        lda(RD8(OBJ->y_lo[slot]));
        cmp(cpu.a, 0x40);
        if (cpu.a >= 0x40) {
            return;
        }
    }
    sub_(ThrowBarrels0EBC, slot, 0xB40B);
    step_list(slot, 0xB42C, true, 0xB416);
    jsr_push(0xB419);
    push_hit_exit_shim(PushOnWhenHit0EBC(slot));
    jsr_pop();
    rol_column_(slot, COL(OBJ->work_d));
    sub_(RideBell0EBB, slot, 0xB41F);
    sub_(LoopFlagBit00EBC_18C, slot, 0xB422);
    sub_(RollTowardEnd0EBB, slot, 0xB425);
    sub_(NextPlankByScroll0EBB, slot, 0xB428);
    sub_(FollowSlope0EBB, slot, 0xB42B);
}

void abi_RunBell0EBB(void)
{
    RunBell0EBB(cpu.x);
}

/*
 * @routine 0EBB:433 RideBell0EBB
 * @run 70:B433
 * @stop B490
 * WHAT IT DOES: On the planks: nudges or bounces; falling, lands with debris on the rope's height.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RideBell0EBB(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        lda(rd8(ScrollYHiScreen));
        cmp(cpu.a, rd8(ScrollYMaxHi));
        if ((cpu.p & P_Z) != 0) {
            return;
        }
        lda(RD8(OBJ->work_i[slot]));
        cmp(cpu.a, 0x13);
        if (cpu.a == 0x13) {
            return;
        }
        lda(RD8(OBJ->work_k[slot]));
        if (cpu.a != 0) {
            BounceUp0EBB(slot);
            return;
        }
        sub_(NudgeByWave0EBC, slot, 0xB452);
        return;
    }
    put_(COL(OBJ->frame), slot, 0x04);
    move_y_(slot, 0xB45B);
    jsr_push(0xB45E);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) == 0) {
        lda(0x9A);
        WR8(ZP->temp00, cpu.a);
        lda(RD8(OBJ->x_lo[slot]));
        add_a((uint8_t)~0x70, true);
        WR8(ZP->temp01, cpu.a);
        lda(RD8(OBJ->x_hi[slot]));
        add_a((uint8_t)~0x00, true);
        WR8(ZP->temp02, cpu.a);
        abi_flag(P_C, LSR8(ZP->temp02));
        abi_flag(P_C, ror_mem(ADDR_OF8(ZP->temp01), (cpu.p & P_C) != 0));
        abi_flag(P_C, false);
        add_a(RD8(ZP->temp00), (cpu.p & P_C) != 0);
        WR8(ZP->temp01, cpu.a);
        cpu.a = 0;
        add_a(RD8(ZP->temp02), (cpu.p & P_C) != 0);
        if (cpu.a != 0) {
            DebrisBelow0EBB(slot, cpu.y);
            return;
        }
        lda(RD8(OBJ->y_lo[slot]));
        cmp(cpu.a, RD8(ZP->temp01));
        if ((cpu.p & P_C) != 0) {
            DebrisBelow0EBB(slot, cpu.y);
            return;
        }
    }
    sub_(CarryPlayerY0EBB, slot, 0xB48F);
}

void abi_RideBell0EBB(void)
{
    RideBell0EBB(cpu.x);
}

/*
 * @routine 0EBC:12C NudgeByWave0EBC
 * @run 70:B92C
 * @stop B94F
 * WHAT IT DOES: Every eighth frame bobs by the next of sixteen steps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NudgeByWave0EBC(uint8_t slot)
{
    op_tst(0x07, RD8(ZP->wave_counter));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x0F));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xB94F + cpu.y)));
    abi_flag(P_C, false);
    add_a(RD8(OBJ->y_lo[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(rd8((uint16_t)(0xB950 + cpu.y)));
    add_a(RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_hi[slot], cpu.a);
    abi_nz(INC8(OBJ->work_h[slot]));
}

void abi_NudgeByWave0EBC(void)
{
    NudgeByWave0EBC(cpu.x);
}

/*
 * @routine 0EBC:691 PlaceByOffsets0EBC
 * @run 70:BE91
 * @stop BEB7
 * WHAT IT DOES: The place from its anchor (OBJ_WORK_D-G) and offsets (OBJ_WORK_I-J, L-M).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlaceByOffsets0EBC(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    add_a(RD8(OBJ->work_i[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(RD8(OBJ->work_j[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_hi[slot], cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    add_a(RD8(OBJ->work_l[slot]), false);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    add_a(RD8(OBJ->work_m[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[slot], cpu.a);
}

void abi_PlaceByOffsets0EBC(void)
{
    PlaceByOffsets0EBC(cpu.x);
}

/*
 * @routine 0EBC:3BB StartBellAbove0EBC
 * @run 70:BBBB
 * @stop BBE2
 * WHAT IT DOES: Starts left of the screen with a kind $35 in slot $14, then HangByRope0EBC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartBellAbove0EBC(uint8_t slot)
{
    load_record(slot, 0xBBBE);
    put_(COL(OBJ->sprite_set), slot, 0x06);
    step_list(slot, 0xB42C, true, 0xBBCE);
    put_(COL(OBJ->x_hi), slot, 0xFF);
    put_(COL(OBJ->x_lo), slot, 0xF0);
    ldy(0x14);
    clear_slot_in_y(0xBBDD);
    start_at_place(0x35, 0xBBE2);
    HangByRope0EBC(slot);
}

void abi_StartBellAbove0EBC(void)
{
    StartBellAbove0EBC(cpu.x);
}

/*
 * @routine 0EBC:3E2 HangByRope0EBC
 * @run 70:BBE2
 * @stop BC41
 * WHAT IT DOES: Placed OBJ_WORK_D from slot $11 at the rope's height; short of the end it drops.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HangByRope0EBC(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    void_(PlankHeight0EBB, 0xBBE8);
    ldy(0x11);
    sub_(BellEndBelow0EBB, slot, 0xBBED);
    if ((cpu.p & P_C) == 0) {
        lda(RD8(OBJ->x_hi[slot]));
        if (cpu.a == 0) {
            lda(RD8(OBJ->x_lo[slot]));
            cmp(cpu.a, 0x68);
            if (cpu.a >= 0x68) {
                    put_(COL(OBJ->vy_hi), slot, 0x04);
                axis_move_exit_shim(ApplyVelocityY(slot));
                return;
            }
        }
        lda(RD8(ZP->temp10));
        add_a(0x9A, false);
        WR8(OBJ->y_lo[slot], cpu.a);
        lda(RD8(ZP->temp11));
        add_a(RD8(OBJ->y_hi[cpu.y]), (cpu.p & P_C) != 0);
        WR8(OBJ->y_hi[slot], cpu.a);
    } else {
        lda(RD8(ZP->temp10));
        add_a(RD8(OBJ->y_lo[cpu.y]), false);
        WR8(OBJ->y_lo[slot], cpu.a);
        lda(RD8(ZP->temp11));
        add_a(RD8(OBJ->y_hi[cpu.y]), (cpu.p & P_C) != 0);
        WR8(OBJ->y_hi[slot], cpu.a);
    }
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->work_d[slot]));
    if ((cpu.p & P_N) != 0) {
        abi_nz(DEC8(ZP->temp00));
    }
    abi_flag(P_C, false);
    add_a(RD8(OBJ->x_lo[cpu.y]), (cpu.p & P_C) != 0);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(RD8(ZP->temp00));
    add_a(RD8(OBJ->x_hi[cpu.y]), (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[slot], cpu.a);
}

void abi_HangByRope0EBC(void)
{
    HangByRope0EBC(cpu.x);
}

/*
 * @routine 0EBC:441 BellRiseTo0EBC
 * @run 70:BC41
 * @stop BC6D
 * WHAT IT DOES: Moves OBJ_WORK_D to $C0 a dot every other frame, then the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BellRiseTo0EBC(uint8_t slot)
{
    step_list(slot, 0xB42C, true, 0xBC4C);
    sub_(HangByRope0EBC, slot, 0xBC4E);
    sub_(DropOrNudge0EBC, slot, 0xBC51);
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        cpu.x = slot;
        jsr_push(0xBC59);
        abi_SpawnScattered0EBB();
        jsr_pop();
    }
    lda(RD8(OBJ->work_d[slot]));
    cmp(cpu.a, 0xC0);
    if (cpu.a != 0xC0) {
        op_tst(0x01, RD8(ZP->wave_counter));
        if ((cpu.p & P_Z) == 0) {
            return;
        }
        abi_nz(INC8(OBJ->work_d[slot]));
    }
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_BellRiseTo0EBC(void)
{
    BellRiseTo0EBC(cpu.x);
}

/*
 * @routine 0EBC:46D SwingingBell0EBC
 * @run 70:BC6D
 * @stop BCD1
 * WHAT IT DOES: Swings as a platform, carrying the player, until slot $11 reaches the last plank.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingingBell0EBC(uint8_t slot)
{
    step_list(slot, 0xB42C, true, 0xBC78);
    sub_(HangByRope0EBC, slot, 0xBC7B);
    sub_(DropOrNudge0EBC, slot, 0xBC7E);
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        cpu.x = slot;
        jsr_push(0xBC86);
        abi_SpawnScattered0EBB();
        jsr_pop();
    }
    jsr_push(0xBC89);
    push_hit_exit_shim(PushOffWhenHit0EBC(slot));
    jsr_pop();
    rol_column_(slot, COL(OBJ->work_o));
    ldy(0x11);
    lda(RD8(OBJ->work_i[cpu.y]));
    cmp(cpu.a, 0x13);
    if (cpu.a == 0x13) {
        abi_nz(INC8(OBJ->state[slot]));
        return;
    }
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x0C);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    jsr_push(0xBCA3);
    scale_exit_shim(ScaleBySine(cpu.a));
    jsr_pop();
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(rd8(zProduct2));
    add_a(0xC0, false);
    WR8(OBJ->work_d[slot], cpu.a);
    tst_(slot, 0x01, COL(OBJ->work_o));
    if ((cpu.p & P_Z) == 0) {
        lda(RD8(OBJ->work_d[slot]));
        add_a((uint8_t)~RD8(ZP->temp00), true);
        abi_flag(P_C, false);
        add_a(RD8(OBJ->x_lo[0]), (cpu.p & P_C) != 0);
        WR8(OBJ->x_lo[0], cpu.a);
    }
    lda(RD8(OBJ->work_e[slot]));
    add_a(0x02, false);
    WR8(OBJ->work_e[slot], cpu.a);
}

void abi_SwingingBell0EBC(void)
{
    SwingingBell0EBC(cpu.x);
}

/*
 * @routine 0EBC:4D1 DropOrNudge0EBC
 * @run 70:BCD1
 * @stop BD41
 * WHAT IT DOES: Nudged, or on the planks bounced up and falling back onto its place (on to $B495).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DropOrNudge0EBC(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->work_k[slot]));
        if (cpu.a != 0) {
            WR8(OBJ->work_l[slot], 0);
            WR8(OBJ->work_m[slot], 0);
            WR8(OBJ->work_n[slot], 0);
            BounceUp0EBB(slot);
            return;
        }
        NudgeByWave0EBC(slot);
        return;
    }
    put_(COL(OBJ->frame), slot, 0x04);
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) != 0) {
        abi_nz(DEC8(ZP->temp00));
    }
    lda(RD8(OBJ->work_l[slot]));
    abi_flag(P_C, false);
    add_a(RD8(OBJ->vy_lo[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->work_l[slot], cpu.a);
    lda(RD8(OBJ->work_m[slot]));
    add_a(RD8(OBJ->vy_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->work_m[slot], cpu.a);
    lda(RD8(OBJ->work_n[slot]));
    add_a(RD8(ZP->temp00), (cpu.p & P_C) != 0);
    WR8(OBJ->work_n[slot], cpu.a);
    lda(RD8(OBJ->work_l[slot]));
    abi_flag(P_C, false);
    add_a(RD8(OBJ->y_frac[slot]), (cpu.p & P_C) != 0);
    abi_flag(P_C, false);
    add_a(RD8(OBJ->y_frac[slot]), (cpu.p & P_C) != 0);
    lda(RD8(OBJ->work_m[slot]));
    add_a(RD8(OBJ->y_lo[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(RD8(OBJ->work_n[slot]));
    add_a(RD8(OBJ->y_hi[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->y_hi[slot], cpu.a);
    jsr_push(0xBD27);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    lda(RD8(OBJ->work_m[slot]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    debris_tail0EBB_(slot);
}

void abi_DropOrNudge0EBC(void)
{
    DropOrNudge0EBC(cpu.x);
}

/*
 * @routine 0EBC:541 BellDownTo0EBC
 * @run 70:BD41
 * @stop BD8A
 * WHAT IT DOES: Moves OBJ_WORK_D up to $FC by 4, carrying the player along.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BellDownTo0EBC(uint8_t slot)
{
    step_list(slot, 0xB42C, true, 0xBD4C);
    sub_(HangByRope0EBC, slot, 0xBD4F);
    sub_(NudgeByWave0EBC, slot, 0xBD52);
    cpu.x = slot;
    jsr_push(0xBD55);
    abi_SpawnScattered0EBB();
    jsr_pop();
    jsr_push(0xBD58);
    push_hit_exit_shim(PushOffWhenHit0EBC(slot));
    jsr_pop();
    rol_column_(slot, COL(OBJ->work_o));
    lda(RD8(OBJ->work_d[slot]));
    cmp(cpu.a, 0xFC);
    if (cpu.a >= 0xFC) {
        return;
    }
    abi_nz(INC8(OBJ->work_d[slot]));
    abi_nz(INC8(OBJ->work_d[slot]));
    abi_nz(INC8(OBJ->work_d[slot]));
    abi_nz(INC8(OBJ->work_d[slot]));
    lda(RD8(OBJ->work_d[slot]));
    tst_(slot, 0x01, COL(OBJ->work_o));
    if ((cpu.p & P_Z) != 0) {
        return;
    }
    abi_nz(INC8(OBJ->x_lo[0]));
    abi_nz(INC8(OBJ->x_lo[0]));
    abi_nz(INC8(OBJ->x_lo[0]));
    abi_nz(INC8(OBJ->x_lo[0]));
    abi_nz(INC8(OBJ->y_lo[0]));
    abi_nz(INC8(OBJ->y_lo[0]));
}

void abi_BellDownTo0EBC(void)
{
    BellDownTo0EBC(cpu.x);
}

/*
 * @routine 0EBC:06D RideRaft0EBC
 * @run 70:B86D
 * @stop B8BE
 * WHAT IT DOES: A platform drifting right that carries the player; notes in $D5 whether he rides.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RideRaft0EBC(uint8_t slot)
{
    sub_(CountWord_FG_0EBC, slot, 0xB870);
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB878);
        put_(COL(OBJ->vx_lo), slot, 0x00);
        put_(COL(OBJ->vx_hi), slot, 0x01);
        return;
    }
    jsr_push(0xB886);
    push_hit_exit_shim(PushOnWhenHit0EBC(slot));
    jsr_pop();
    rol_column_(slot, COL(OBJ->work_d));
    lda(RD8(ZP->sub_step));
    cmp(cpu.a, 0x02);
    if (cpu.a == 0x02) {
        lda(RD8(OBJ->facing_left[0]));
        lda((uint8_t)(cpu.a & 0x01));
        lda((uint8_t)(cpu.a | rd8(zRaftRider)));
        wr8(zRaftRider, cpu.a);
        tst_(slot, 0x01, COL(OBJ->work_d));
        if ((cpu.p & P_Z) == 0) {
            lda(0x02);
            lda((uint8_t)(cpu.a | rd8(zRaftRider)));
            wr8(zRaftRider, cpu.a);
        }
    }
    sub_(NudgeByWave0EBC, slot, 0xB8A7);
    sub_(LoopFlagBit00EBC_18C, slot, 0xB8AA);
    sub_(CallWhenLowAndDue0EBC, slot, 0xB8AC);
    move_y_(slot, 0xB8AF);
    sub_(CarryPlayerY0EBB, slot, 0xB8B2);
    tst_(slot, 0x01, COL(OBJ->work_d));
    if ((cpu.p & P_Z) == 0) {
        run_routine(0xB96F);
        return;
    }
    axis_move_exit_shim(ApplyVelocityX(slot));
}

void abi_RideRaft0EBC(void)
{
    RideRaft0EBC(cpu.x);
}

/*
 * @routine 0EBC:19A SwingRaft0EBC
 * @run 70:B99A
 * @stop BA01
 * WHAT IT DOES: A swinging platform that bobs and dips when first stepped on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingRaft0EBC(uint8_t slot)
{
    sub_(CountWord_FG_0EBC, slot, 0xB99D);
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB9A5);
        put_(COL(OBJ->frame), slot, 0x18);
        lda(0x02);
        lda((uint8_t)(cpu.a | RD8(OBJ->loop_flags[slot])));
        WR8(OBJ->loop_flags[slot], cpu.a);
        lda(rd8(ScrollXLo));
        abi_flag(P_C, false);
        add_a(RD8(OBJ->x_lo[slot]), (cpu.p & P_C) != 0);
        WR8(OBJ->work_n[slot], cpu.a);
        lda(rd8(ScrollXHiScreen));
        add_a(RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
        WR8(OBJ->work_m[slot], cpu.a);
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a != 0) {
            put_(COL(OBJ->work_k), slot, 0x80);
            WR8(OBJ->work_l[slot], 0);
        }
        return;
    }
    jsr_push(0xB9D6);
    push_hit_exit_shim(PushOnWhenHit0EBC(slot));
    jsr_pop();
    rol_column_(slot, COL(OBJ->work_d));
    sub_(SwingingPlatform0EBC, slot, 0xB9DC);
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    cmp(cpu.a, 0x01);
    if (cpu.a == 0x01) {
        lda(RD8(OBJ->work_e[slot]));
        if ((cpu.p & P_N) == 0) {
            put_(COL(OBJ->work_e), slot, 0x80);
        }
    }
    sub_(BobByTable0EBC, slot, 0xB9F2);
    sub_(LoopFlagBit00EBC_18C, slot, 0xB9F5);
    tst_(slot, 0x01, COL(OBJ->work_d));
    if ((cpu.p & P_Z) == 0) {
        run_routine(0xB96F);
        return;
    }
    axis_move_exit_shim(ApplyVelocityX(slot));
}

void abi_SwingRaft0EBC(void)
{
    SwingRaft0EBC(cpu.x);
}

/*
 * @routine 0EBC:64F StartChainAfter0EBC
 * @run 70:BE4F
 * @stop BE73
 * WHAT IT DOES: Loads, makes the next slot a kind $36, takes its anchor and starts.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartChainAfter0EBC(uint8_t slot)
{
    load_record(slot, 0xBE52);
    cpu.x = (uint8_t)(cpu.x + 1);
    abi_nz(cpu.x);
    void_(abi_ClearObjectHere_, 0xBE56);
    lda(0x36);
    WR8(OBJ->kind[cpu.x], cpu.a);
    cpu.x = (uint8_t)(cpu.x - 1);
    abi_nz(cpu.x);
    jsr_push(0xBE5F);
    leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(slot));
    jsr_pop();
    sub_(PlaceByOffsets0EBC, slot, 0xBE62);
    ListThen16_0EBC_(slot, 0xBE6D);
}

void abi_StartChainAfter0EBC(void)
{
    StartChainAfter0EBC(cpu.x);
}

/*
 * @routine 0EBC:6F6 ChainWait0EBC
 * @run 70:BEF6
 * @stop BF2E
 * WHAT IT DOES: Once on screen counts OBJ_WORK_N down, then sets off in state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChainWait0EBC(uint8_t slot)
{
    jsr_push(0xBEF9);
    leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(slot));
    jsr_pop();
    sub_(PlaceByOffsets0EBC, slot, 0xBEFC);
    step_list(slot, 0xC14B, true, 0xBF07);
    lda(RD8(OBJ->x_hi[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    cmp(cpu.a, 0x20);
    if (cpu.a < 0x20) {
        return;
    }
    abi_nz(DEC8(OBJ->work_n[slot]));
    if ((cpu.p & P_Z) != 0) {
        ChainGo0EBC_(slot);
    }
}

void abi_ChainWait0EBC(void)
{
    ChainWait0EBC(cpu.x);
}

/*
 * @routine 0EBC:72E ChainFall0EBC
 * @run 70:BF2E
 * @stop BF87
 * WHAT IT DOES: Falls on its offsets; back at its anchor goes to state 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChainFall0EBC(uint8_t slot)
{
    jsr_push(0xBF31);
    leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(slot));
    jsr_pop();
    put_(COL(OBJ->frame), slot, 0x0F);
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) != 0) {
        abi_nz(DEC8(ZP->temp00));
    }
    lda(RD8(OBJ->vy_lo[slot]));
    add_a(RD8(OBJ->work_h[slot]), false);
    WR8(OBJ->work_h[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a(RD8(OBJ->work_i[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(ZP->temp00));
    add_a(RD8(OBJ->work_j[slot]), (cpu.p & P_C) != 0);
    WR8(OBJ->work_j[slot], cpu.a);
    jsr_push(0xBF5D);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) == 0) {
        lda(RD8(OBJ->work_i[slot]));
        if ((cpu.p & P_N) == 0) {
            WR8(OBJ->work_h[slot], 0);
            WR8(OBJ->work_i[slot], 0);
            WR8(OBJ->work_j[slot], 0);
            sub_(PlaceByOffsets0EBC, slot, 0xBF79);
                put_(COL(OBJ->state), slot, 0x01);
            stop_here_(slot);
            ListThen16_0EBC_(slot, 0xBE6D);
            return;
        }
    }
    jsr_push(0xBF6A);
    sum_x_velocity_exit_shim(SumXVelocity0EBC(slot));
    jsr_pop();
    PlaceByOffsets0EBC(slot);
}

void abi_ChainFall0EBC(void)
{
    ChainFall0EBC(cpu.x);
}

/*
 * @routine 0EBC:787 ChainSwing0EBC
 * @run 70:BF87
 * @stop BFC6
 * WHAT IT DOES: Swings along its X speed until an end (or hops when button 2 is pressed); then state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChainSwing0EBC(uint8_t slot)
{
    lda(rd8(zPadPressed));
    lda((uint8_t)(cpu.a & 0x02));
    if (cpu.a != 0) {
        ChainHop0EBC_(slot);
        return;
    }
    lda(RD8(OBJ->work_l[slot]));
    cmp(cpu.a, 0x18);
    if (cpu.a != 0x18) {
        random_a(0xBF9A);
        lda((uint8_t)(cpu.a & 0x01));
        if (cpu.a == 0) {
            lda(RD8(OBJ->work_l[slot]));
            cmp(cpu.a, 0xFE);
        }
        if (cpu.a != 0xFE) {
            jsr_push(0xBFA8);
            sum_x_velocity_exit_shim(SumXVelocity0EBC(slot));
            jsr_pop();
            jsr_push(0xBFAB);
            leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(slot));
            jsr_pop();
            sub_(PlaceByOffsets0EBC, slot, 0xBFAE);
            step_list(slot, 0xC16A, true, 0xBFB9);
            return;
        }
    }
    stop_here_(slot);
    state_(slot, 0x04);
}

void abi_ChainSwing0EBC(void)
{
    ChainSwing0EBC(cpu.x);
}

/*
 * @routine 0EBC:7C6 ChainEnd0EBC
 * @run 70:BFC6
 * @stop BFFF
 * WHAT IT DOES: At the list's end sets off again or hops by the offset's side.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChainEnd0EBC(uint8_t slot)
{
    jsr_push(0xBFC9);
    leaf_b3_carry_exit_shim(NotePlaceAbovePrevious0EBC(slot));
    jsr_pop();
    sub_(PlaceByOffsets0EBC, slot, 0xBFCC);
    step_list(slot, 0xC150, true, 0xBFD7);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(RD8(OBJ->work_l[slot]));
    if ((cpu.p & P_N) != 0) {
        ChainGo0EBC_(slot);
        return;
    }
    ChainHop0EBC_(slot);
}

void abi_ChainEnd0EBC(void)
{
    ChainEnd0EBC(cpu.x);
}
