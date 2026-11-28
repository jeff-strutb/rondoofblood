/*
 * The hidden object that four overlays carry, in Stage 0A's, 0B's, 0C's and 0E's programs: it waits, hidden, for a
 * hit while the player does what its argument asks, then rises and becomes another kind. One body for the four copies,
 * told its run address. Nothing is known to reach any copy.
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
#include "stage_reveal_c.h"

/* TestRevealConditionAt: TestRevealCondition's body for every copy; at: that copy's run address. */
enum {
    REVEAL_TESTS = 0x12,     /* the test for each argument 0 to 4, a word each */
};

void TestRevealConditionAt(uint16_t at, uint8_t slot)
{
    op_lda(rd8((uint16_t)(COL(OBJ->start_arg) - 1 + slot)));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(at + REVEAL_TESTS + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_TESTS + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/* RunRevealObjectAt: RunRevealObject's body for every copy; at: that copy's run address. */
enum {
    REVEAL_STATES = 0x12,    /* the routine for each state 0 to 2, a word each */
};

void RunRevealObjectAt(uint16_t at, uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(at + REVEAL_STATES + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_STATES + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/* StartRevealObjectAt: StartRevealObject's body for every copy; at: that copy's run address. */
enum {
    REVEAL_RECORDS = 0x3D,   /* from this routine: eight bytes for each argument, from WaitRevealCondition on */
};

void StartRevealObjectAt(uint16_t at, uint8_t slot)
{
    uint8_t nz, last;
    bool carry;

    jsr_push((uint16_t)(at + 0x3));
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
    op_lda(0x05);
    WR8(OBJ->frame[slot], cpu.a);
    op_lda(rd8((uint16_t)(COL(OBJ->start_arg) - 1 + slot)));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + cpu.y)));
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + 1 + cpu.y)));
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + 2 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + 3 + cpu.y)));
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + 4 + cpu.y)));
    WR8(OBJ->work_e[slot], cpu.a);
    op_lda(rd8((uint16_t)(at + REVEAL_RECORDS + 5 + cpu.y)));
    WR8(OBJ->work_f[slot], cpu.a);
    jsr_push((uint16_t)(at + 0x36));
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

/* WaitRevealConditionAt: WaitRevealCondition's body for every copy; at: that copy's run address. */
enum {
    REVEAL_TEST = 0x3F,      /* from this routine: TestRevealCondition */
};

void WaitRevealConditionAt(uint16_t at, uint16_t bit_mask)
{
    WR8(OBJ->invuln_timer[cpu.x], 0);
    op_lda(RD8(OBJ->hit_taken[cpu.x]));
    if (!flag_z()) {
        op_cmp(0x05);
        if (!flag_c()) {
            jsr_push((uint16_t)(at + 0xF));
            TestRevealConditionAt((uint16_t)(at + REVEAL_TEST), cpu.x);
            jsr_pop();
            if (flag_c()) {
                op_ldy(rd8((uint16_t)(COL(OBJ->start_arg) - 1 + cpu.x)));
                call_routine((uint16_t)(at + 0x17), bit_mask);
                op_ora(RD8(ZP->field91));
                WR8(ZP->field91, cpu.a);
                op_txa();
                op_tay();
                op_dey();
                op_sxy();
                jsr_push((uint16_t)(at + 0x22));
                copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
                jsr_pop();
                op_sxy();
                op_lda(0xFF);
                WR8(OBJ->vy_hi[cpu.x], cpu.a);
                op_lda(0xA0);
                WR8(OBJ->vy_lo[cpu.x], cpu.a);
                op_lda(0x30);
                WR8(OBJ->work_d[cpu.x], cpu.a);
                op_lda(RD8(OBJ->work_f[cpu.x]));
                WR8(OBJ->frame[cpu.x], cpu.a);
                RMW8(OBJ->state[cpu.x], v, f_inc(v));
            }
        }
    }
    WR8(OBJ->hit_taken[cpu.x], 0);
}

/* RevealWhenPlayerState2At: RevealWhenPlayerState2's body for every copy; at: that copy's run address. */
void RevealWhenPlayerState2At(uint16_t at, uint8_t slot)
{
    (void)at;   /* nothing in it moves with its place */
    op_lda(RD8(OBJ->state[0]));
    op_cmp(0x02);
    if (!flag_z()) {
        WR8(OBJ->work_g[slot], 0);
        op_clc();
        return;
    }
    RMW8(OBJ->work_g[slot], v, f_inc(v));
    op_lda(RD8(OBJ->work_g[slot]));
    op_cmp(0x60);
    if (!flag_c()) {
        op_clc();
        return;
    }
    op_sec();
}

/* RevealWhenPlayerFrame47At: RevealWhenPlayerFrame47's body for every copy; at: that copy's run address. */
void RevealWhenPlayerFrame47At(uint16_t at, uint8_t slot)
{
    (void)at;   /* nothing in it moves with its place */
    op_lda(RD8(OBJ->frame[0]));
    op_cmp(0x47);
    if (!flag_z()) {
        WR8(OBJ->work_g[slot], 0);
        op_clc();
        return;
    }
    RMW8(OBJ->work_g[slot], v, f_inc(v));
    op_lda(RD8(OBJ->work_g[slot]));
    op_cmp(0x60);
    if (!flag_c()) {
        op_clc();
        return;
    }
    op_sec();
}

/* RevealWhenPlayerState0At: RevealWhenPlayerState0's body for every copy; at: that copy's run address. */
void RevealWhenPlayerState0At(uint16_t at, uint8_t slot)
{
    (void)at;   /* nothing in it moves with its place */
    op_lda(RD8(OBJ->state[0]));
    if (!flag_z()) {
        WR8(OBJ->work_g[slot], 0);
        op_clc();
        return;
    }
    RMW8(OBJ->work_g[slot], v, f_inc(v));
    op_lda(RD8(OBJ->work_g[slot]));
    op_cmp(0xC0);
    if (!flag_c()) {
        op_clc();
        return;
    }
    op_sec();
}

/* RiseThenBecomeKindAt: RiseThenBecomeKind's body for every copy; at: that copy's run address. */
enum {
    REVEAL_LIST = 0x25,      /* from this routine: the frame list for kind $88 */
};

void RiseThenBecomeKindAt(uint16_t at, uint8_t slot)
{
    jsr_push((uint16_t)(at + 0x3));
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    RMW8(OBJ->work_d[slot], v, f_dec(v));
    if (flag_z()) {
        op_lda(RD8(OBJ->work_e[slot]));
        WR8(OBJ->kind[slot], cpu.a);
        WR8(OBJ->state[slot], 0);
        return;
    }
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(0x88);
    if (flag_z()) {
        FrameStep step;
        uint8_t y;

        op_lda((uint8_t)((uint16_t)(at + REVEAL_LIST) >> 8));
        WR8(ZP->temp11, cpu.a);
        op_lda((uint8_t)(at + REVEAL_LIST));
        WR8(ZP->temp10, cpu.a);
        jsr_push((uint16_t)(at + 0x24));
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
}

/*
 * @routine 101A:6F0 RunRevealObject101A
 * @run 70:AEF0
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0A's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject101A(void)
{
    RunRevealObjectAt(0xAEF0, cpu.x);
}

void abi_RunRevealObject101A(void)
{
    RunRevealObject101A();
}

/*
 * @routine 101A:708 StartRevealObject101A
 * @run 70:AF08
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0A's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
 * the argument selects lie past it), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject101A(void)
{
    StartRevealObjectAt(0xAF08, cpu.x);
}

void abi_StartRevealObject101A(void)
{
    StartRevealObject101A();
}

/*
 * @routine 101A:745 WaitRevealCondition101A
 * @run 70:AF45
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 0A's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition101A(void)
{
    WaitRevealConditionAt(0xAF45, 0xA855);
}

void abi_WaitRevealCondition101A(void)
{
    WaitRevealCondition101A();
}

/*
 * @routine 101A:784 TestRevealCondition101A
 * @run 70:AF84
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0A's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition101A(void)
{
    TestRevealConditionAt(0xAF84, cpu.x);
}

void abi_TestRevealCondition101A(void)
{
    TestRevealCondition101A();
}

/*
 * @routine 101A:7A0 RevealWhenPlayerState2101A
 * @run 70:AFA0
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0A's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2101A(void)
{
    RevealWhenPlayerState2At(0xAFA0, cpu.x);
}

void abi_RevealWhenPlayerState2101A(void)
{
    RevealWhenPlayerState2101A();
}

/*
 * @routine 101A:7BA RevealWhenPlayerFrame47101A
 * @run 70:AFBA
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0A's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47101A(void)
{
    RevealWhenPlayerFrame47At(0xAFBA, cpu.x);
}

void abi_RevealWhenPlayerFrame47101A(void)
{
    RevealWhenPlayerFrame47101A();
}

/*
 * @routine 101A:7D2 RevealWhenPlayerState0101A
 * @run 70:AFD2
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0A's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0101A(void)
{
    RevealWhenPlayerState0At(0xAFD2, cpu.x);
}

void abi_RevealWhenPlayerState0101A(void)
{
    RevealWhenPlayerState0101A();
}

/*
 * @routine 101A:7E8 RiseThenBecomeKind101A
 * @run 70:AFE8
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0A's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind101A(void)
{
    RiseThenBecomeKindAt(0xAFE8, cpu.x);
}

void abi_RiseThenBecomeKind101A(void)
{
    RiseThenBecomeKind101A();
}

/*
 * @routine 117A:74C RunRevealObject117A
 * @run 70:AF4C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0B's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject117A(void)
{
    RunRevealObjectAt(0xAF4C, cpu.x);
}

void abi_RunRevealObject117A(void)
{
    RunRevealObject117A();
}

/*
 * @routine 117A:764 StartRevealObject117A
 * @run 70:AF64
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0B's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
 * the argument selects lie past it), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject117A(void)
{
    StartRevealObjectAt(0xAF64, cpu.x);
}

void abi_StartRevealObject117A(void)
{
    StartRevealObject117A();
}

/*
 * @routine 117A:7A1 WaitRevealCondition117A
 * @run 70:AFA1
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 0B's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition117A(void)
{
    WaitRevealConditionAt(0xAFA1, 0xA855);
}

void abi_WaitRevealCondition117A(void)
{
    WaitRevealCondition117A();
}

/*
 * @routine 117A:7E0 TestRevealCondition117A
 * @run 70:AFE0
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0B's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition117A(void)
{
    TestRevealConditionAt(0xAFE0, cpu.x);
}

void abi_TestRevealCondition117A(void)
{
    TestRevealCondition117A();
}

/*
 * @routine 117A:7FC RevealWhenPlayerState2117A
 * @run 70:AFFC
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0B's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2117A(void)
{
    RevealWhenPlayerState2At(0xAFFC, cpu.x);
}

void abi_RevealWhenPlayerState2117A(void)
{
    RevealWhenPlayerState2117A();
}

/*
 * @routine 117B:016 RevealWhenPlayerFrame47117A
 * @run 70:B016
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0B's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47117A(void)
{
    RevealWhenPlayerFrame47At(0xB016, cpu.x);
}

void abi_RevealWhenPlayerFrame47117A(void)
{
    RevealWhenPlayerFrame47117A();
}

/*
 * @routine 117B:02E RevealWhenPlayerState0117A
 * @run 70:B02E
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0B's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0117A(void)
{
    RevealWhenPlayerState0At(0xB02E, cpu.x);
}

void abi_RevealWhenPlayerState0117A(void)
{
    RevealWhenPlayerState0117A();
}

/*
 * @routine 117B:044 RiseThenBecomeKind117A
 * @run 70:B044
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0B's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind117A(void)
{
    RiseThenBecomeKindAt(0xB044, cpu.x);
}

void abi_RiseThenBecomeKind117A(void)
{
    RiseThenBecomeKind117A();
}

/*
 * @routine 12EA:533 RunRevealObject12EA
 * @run 74:AD33
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0C's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject12EA(void)
{
    RunRevealObjectAt(0xAD33, cpu.x);
}

void abi_RunRevealObject12EA(void)
{
    RunRevealObject12EA();
}

/*
 * @routine 12EA:54B StartRevealObject12EA
 * @run 74:AD4B
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0C's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
 * the argument selects lie past it), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject12EA(void)
{
    StartRevealObjectAt(0xAD4B, cpu.x);
}

void abi_StartRevealObject12EA(void)
{
    StartRevealObject12EA();
}

/*
 * @routine 12EA:588 WaitRevealCondition12EA
 * @run 74:AD88
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 0C's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition12EA(void)
{
    WaitRevealConditionAt(0xAD88, 0xA959);
}

void abi_WaitRevealCondition12EA(void)
{
    WaitRevealCondition12EA();
}

/*
 * @routine 12EA:5C7 TestRevealCondition12EA
 * @run 74:ADC7
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0C's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition12EA(void)
{
    TestRevealConditionAt(0xADC7, cpu.x);
}

void abi_TestRevealCondition12EA(void)
{
    TestRevealCondition12EA();
}

/*
 * @routine 12EA:5E3 RevealWhenPlayerState212EA
 * @run 74:ADE3
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0C's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState212EA(void)
{
    RevealWhenPlayerState2At(0xADE3, cpu.x);
}

void abi_RevealWhenPlayerState212EA(void)
{
    RevealWhenPlayerState212EA();
}

/*
 * @routine 12EA:5FD RevealWhenPlayerFrame4712EA
 * @run 74:ADFD
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0C's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame4712EA(void)
{
    RevealWhenPlayerFrame47At(0xADFD, cpu.x);
}

void abi_RevealWhenPlayerFrame4712EA(void)
{
    RevealWhenPlayerFrame4712EA();
}

/*
 * @routine 12EA:615 RevealWhenPlayerState012EA
 * @run 74:AE15
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0C's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState012EA(void)
{
    RevealWhenPlayerState0At(0xAE15, cpu.x);
}

void abi_RevealWhenPlayerState012EA(void)
{
    RevealWhenPlayerState012EA();
}

/*
 * @routine 12EA:62B RiseThenBecomeKind12EA
 * @run 74:AE2B
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0C's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind12EA(void)
{
    RiseThenBecomeKindAt(0xAE2B, cpu.x);
}

void abi_RiseThenBecomeKind12EA(void)
{
    RiseThenBecomeKind12EA();
}

/*
 * @routine 161A:77C RunRevealObject161A
 * @run 70:AF7C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject161A(void)
{
    RunRevealObjectAt(0xAF7C, cpu.x);
}

void abi_RunRevealObject161A(void)
{
    RunRevealObject161A();
}

/*
 * @routine 161A:794 StartRevealObject161A
 * @run 70:AF94
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0E's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
 * the argument selects lie past it), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject161A(void)
{
    StartRevealObjectAt(0xAF94, cpu.x);
}

void abi_StartRevealObject161A(void)
{
    StartRevealObject161A();
}

/*
 * @routine 161A:7D1 WaitRevealCondition161A
 * @run 70:AFD1
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 0E's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition161A(void)
{
    WaitRevealConditionAt(0xAFD1, 0xA855);
}

void abi_WaitRevealCondition161A(void)
{
    WaitRevealCondition161A();
}

/*
 * @routine 161B:010 TestRevealCondition161A
 * @run 70:B010
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition161A(void)
{
    TestRevealConditionAt(0xB010, cpu.x);
}

void abi_TestRevealCondition161A(void)
{
    TestRevealCondition161A();
}

/*
 * @routine 161B:02C RevealWhenPlayerState2161A
 * @run 70:B02C
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0E's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2161A(void)
{
    RevealWhenPlayerState2At(0xB02C, cpu.x);
}

void abi_RevealWhenPlayerState2161A(void)
{
    RevealWhenPlayerState2161A();
}

/*
 * @routine 161B:046 RevealWhenPlayerFrame47161A
 * @run 70:B046
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0E's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47161A(void)
{
    RevealWhenPlayerFrame47At(0xB046, cpu.x);
}

void abi_RevealWhenPlayerFrame47161A(void)
{
    RevealWhenPlayerFrame47161A();
}

/*
 * @routine 161B:05E RevealWhenPlayerState0161A
 * @run 70:B05E
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0E's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0161A(void)
{
    RevealWhenPlayerState0At(0xB05E, cpu.x);
}

void abi_RevealWhenPlayerState0161A(void)
{
    RevealWhenPlayerState0161A();
}

/*
 * @routine 161B:074 RiseThenBecomeKind161A
 * @run 70:B074
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0E's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind161A(void)
{
    RiseThenBecomeKindAt(0xB074, cpu.x);
}

void abi_RiseThenBecomeKind161A(void)
{
    RiseThenBecomeKind161A();
}
