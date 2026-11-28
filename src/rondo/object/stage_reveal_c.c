/*
 * The hidden object that many of the stages' programs carry: it waits, hidden, for a hit while the player does what
 * its argument asks, then rises and becomes another kind. One body for all the copies, told its run address; one copy
 * places the previous slot another way. Nothing is known to reach any copy.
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

/* WaitRevealConditionBackAt: WaitRevealCondition in the copy that places the previous slot with CopyObjectPlaceBack. */
enum {
    REVEAL_TEST_BACK = 0x3D,      /* from this routine: TestRevealCondition */
};

void WaitRevealConditionBackAt(uint16_t at, uint16_t bit_mask)
{
    WR8(OBJ->invuln_timer[cpu.x], 0);
    op_lda(RD8(OBJ->hit_taken[cpu.x]));
    if (!flag_z()) {
        op_cmp(0x05);
        if (!flag_c()) {
            jsr_push((uint16_t)(at + 0xF));
            TestRevealConditionAt((uint16_t)(at + REVEAL_TEST_BACK), cpu.x);
            jsr_pop();
            if (flag_c()) {
                op_ldy(rd8((uint16_t)(COL(OBJ->start_arg) - 1 + cpu.x)));
                call_routine((uint16_t)(at + 0x17), bit_mask);
                op_ora(RD8(ZP->field91));
                WR8(ZP->field91, cpu.a);
                op_txa();
                op_tay();
                op_dey();
                jsr_push((uint16_t)(at + 0x21));
                copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, cpu.x));
                jsr_pop();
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
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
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
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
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
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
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
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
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

/*
 * @routine 025A:56C RunRevealObject025A
 * @run 70:AD6C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 00's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject025A(void)
{
    RunRevealObjectAt(0xAD6C, cpu.x);
}

void abi_RunRevealObject025A(void)
{
    RunRevealObject025A();
}

/*
 * @routine 025A:584 StartRevealObject025A
 * @run 70:AD84
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 00's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject025A(void)
{
    StartRevealObjectAt(0xAD84, cpu.x);
}

void abi_StartRevealObject025A(void)
{
    StartRevealObject025A();
}

/*
 * @routine 025A:5C9 WaitRevealCondition025A
 * @run 70:ADC9
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 00's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition025A(void)
{
    WaitRevealConditionAt(0xADC9, 0xA855);
}

void abi_WaitRevealCondition025A(void)
{
    WaitRevealCondition025A();
}

/*
 * @routine 025A:608 TestRevealCondition025A
 * @run 70:AE08
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 00's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition025A(void)
{
    TestRevealConditionAt(0xAE08, cpu.x);
}

void abi_TestRevealCondition025A(void)
{
    TestRevealCondition025A();
}

/*
 * @routine 025A:624 RevealWhenPlayerState2025A
 * @run 70:AE24
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 00's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2025A(void)
{
    RevealWhenPlayerState2At(0xAE24, cpu.x);
}

void abi_RevealWhenPlayerState2025A(void)
{
    RevealWhenPlayerState2025A();
}

/*
 * @routine 025A:63E RevealWhenPlayerFrame47025A
 * @run 70:AE3E
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 00's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47025A(void)
{
    RevealWhenPlayerFrame47At(0xAE3E, cpu.x);
}

void abi_RevealWhenPlayerFrame47025A(void)
{
    RevealWhenPlayerFrame47025A();
}

/*
 * @routine 025A:656 RevealWhenPlayerState0025A
 * @run 70:AE56
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 00's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0025A(void)
{
    RevealWhenPlayerState0At(0xAE56, cpu.x);
}

void abi_RevealWhenPlayerState0025A(void)
{
    RevealWhenPlayerState0025A();
}

/*
 * @routine 025A:66C RiseThenBecomeKind025A
 * @run 70:AE6C
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 00's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind025A(void)
{
    RiseThenBecomeKindAt(0xAE6C, cpu.x);
}

void abi_RiseThenBecomeKind025A(void)
{
    RiseThenBecomeKind025A();
}

/*
 * @routine 032A:63E RunRevealObject032A
 * @run 74:AE3E
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject032A(void)
{
    RunRevealObjectAt(0xAE3E, cpu.x);
}

void abi_RunRevealObject032A(void)
{
    RunRevealObject032A();
}

/*
 * @routine 032A:656 StartRevealObject032A
 * @run 74:AE56
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject032A(void)
{
    StartRevealObjectAt(0xAE56, cpu.x);
}

void abi_StartRevealObject032A(void)
{
    StartRevealObject032A();
}

/*
 * @routine 032A:693 WaitRevealCondition032A
 * @run 74:AE93
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition032A(void)
{
    WaitRevealConditionAt(0xAE93, 0xA959);
}

void abi_WaitRevealCondition032A(void)
{
    WaitRevealCondition032A();
}

/*
 * @routine 032A:6D2 TestRevealCondition032A
 * @run 74:AED2
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition032A(void)
{
    TestRevealConditionAt(0xAED2, cpu.x);
}

void abi_TestRevealCondition032A(void)
{
    TestRevealCondition032A();
}

/*
 * @routine 032A:6EE RevealWhenPlayerState2032A
 * @run 74:AEEE
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2032A(void)
{
    RevealWhenPlayerState2At(0xAEEE, cpu.x);
}

void abi_RevealWhenPlayerState2032A(void)
{
    RevealWhenPlayerState2032A();
}

/*
 * @routine 032A:708 RevealWhenPlayerFrame47032A
 * @run 74:AF08
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47032A(void)
{
    RevealWhenPlayerFrame47At(0xAF08, cpu.x);
}

void abi_RevealWhenPlayerFrame47032A(void)
{
    RevealWhenPlayerFrame47032A();
}

/*
 * @routine 032A:720 RevealWhenPlayerState0032A
 * @run 74:AF20
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0032A(void)
{
    RevealWhenPlayerState0At(0xAF20, cpu.x);
}

void abi_RevealWhenPlayerState0032A(void)
{
    RevealWhenPlayerState0032A();
}

/*
 * @routine 032A:736 RiseThenBecomeKind032A
 * @run 74:AF36
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind032A(void)
{
    RiseThenBecomeKindAt(0xAF36, cpu.x);
}

void abi_RiseThenBecomeKind032A(void)
{
    RiseThenBecomeKind032A();
}

/*
 * @routine 044A:672 RunRevealObject044A
 * @run 74:AE72
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject044A(void)
{
    RunRevealObjectAt(0xAE72, cpu.x);
}

void abi_RunRevealObject044A(void)
{
    RunRevealObject044A();
}

/*
 * @routine 044A:68A StartRevealObject044A
 * @run 74:AE8A
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject044A(void)
{
    StartRevealObjectAt(0xAE8A, cpu.x);
}

void abi_StartRevealObject044A(void)
{
    StartRevealObject044A();
}

/*
 * @routine 044A:6C7 WaitRevealCondition044A
 * @run 74:AEC7
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition044A(void)
{
    WaitRevealConditionAt(0xAEC7, 0xA959);
}

void abi_WaitRevealCondition044A(void)
{
    WaitRevealCondition044A();
}

/*
 * @routine 044A:706 TestRevealCondition044A
 * @run 74:AF06
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition044A(void)
{
    TestRevealConditionAt(0xAF06, cpu.x);
}

void abi_TestRevealCondition044A(void)
{
    TestRevealCondition044A();
}

/*
 * @routine 044A:722 RevealWhenPlayerState2044A
 * @run 74:AF22
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2044A(void)
{
    RevealWhenPlayerState2At(0xAF22, cpu.x);
}

void abi_RevealWhenPlayerState2044A(void)
{
    RevealWhenPlayerState2044A();
}

/*
 * @routine 044A:73C RevealWhenPlayerFrame47044A
 * @run 74:AF3C
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47044A(void)
{
    RevealWhenPlayerFrame47At(0xAF3C, cpu.x);
}

void abi_RevealWhenPlayerFrame47044A(void)
{
    RevealWhenPlayerFrame47044A();
}

/*
 * @routine 044A:754 RevealWhenPlayerState0044A
 * @run 74:AF54
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0044A(void)
{
    RevealWhenPlayerState0At(0xAF54, cpu.x);
}

void abi_RevealWhenPlayerState0044A(void)
{
    RevealWhenPlayerState0044A();
}

/*
 * @routine 044A:76A RiseThenBecomeKind044A
 * @run 74:AF6A
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind044A(void)
{
    RiseThenBecomeKindAt(0xAF6A, cpu.x);
}

void abi_RiseThenBecomeKind044A(void)
{
    RiseThenBecomeKind044A();
}

/*
 * @routine 051A:69F RunRevealObject051A
 * @run 70:AE9F
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject051A(void)
{
    RunRevealObjectAt(0xAE9F, cpu.x);
}

void abi_RunRevealObject051A(void)
{
    RunRevealObject051A();
}

/*
 * @routine 051A:6B7 StartRevealObject051A
 * @run 70:AEB7
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 02's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject051A(void)
{
    StartRevealObjectAt(0xAEB7, cpu.x);
}

void abi_StartRevealObject051A(void)
{
    StartRevealObject051A();
}

/*
 * @routine 051A:6F4 WaitRevealCondition051A
 * @run 70:AEF4
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 02's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition051A(void)
{
    WaitRevealConditionAt(0xAEF4, 0xA855);
}

void abi_WaitRevealCondition051A(void)
{
    WaitRevealCondition051A();
}

/*
 * @routine 051A:733 TestRevealCondition051A
 * @run 70:AF33
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition051A(void)
{
    TestRevealConditionAt(0xAF33, cpu.x);
}

void abi_TestRevealCondition051A(void)
{
    TestRevealCondition051A();
}

/*
 * @routine 051A:74F RevealWhenPlayerState2051A
 * @run 70:AF4F
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 02's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2051A(void)
{
    RevealWhenPlayerState2At(0xAF4F, cpu.x);
}

void abi_RevealWhenPlayerState2051A(void)
{
    RevealWhenPlayerState2051A();
}

/*
 * @routine 051A:769 RevealWhenPlayerFrame47051A
 * @run 70:AF69
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 02's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47051A(void)
{
    RevealWhenPlayerFrame47At(0xAF69, cpu.x);
}

void abi_RevealWhenPlayerFrame47051A(void)
{
    RevealWhenPlayerFrame47051A();
}

/*
 * @routine 051A:781 RevealWhenPlayerState0051A
 * @run 70:AF81
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 02's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0051A(void)
{
    RevealWhenPlayerState0At(0xAF81, cpu.x);
}

void abi_RevealWhenPlayerState0051A(void)
{
    RevealWhenPlayerState0051A();
}

/*
 * @routine 051A:797 RiseThenBecomeKind051A
 * @run 70:AF97
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 02's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind051A(void)
{
    RiseThenBecomeKindAt(0xAF97, cpu.x);
}

void abi_RiseThenBecomeKind051A(void)
{
    RiseThenBecomeKind051A();
}

/*
 * @routine 05CA:53A RunRevealObject05CA
 * @run 70:AD3A
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 02's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject05CA(void)
{
    RunRevealObjectAt(0xAD3A, cpu.x);
}

void abi_RunRevealObject05CA(void)
{
    RunRevealObject05CA();
}

/*
 * @routine 05CA:552 StartRevealObject05CA
 * @run 70:AD52
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 02's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject05CA(void)
{
    StartRevealObjectAt(0xAD52, cpu.x);
}

void abi_StartRevealObject05CA(void)
{
    StartRevealObject05CA();
}

/*
 * @routine 05CA:58F WaitRevealCondition05CA
 * @run 70:AD8F
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 02's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition05CA(void)
{
    WaitRevealConditionAt(0xAD8F, 0xA855);
}

void abi_WaitRevealCondition05CA(void)
{
    WaitRevealCondition05CA();
}

/*
 * @routine 05CA:5CE TestRevealCondition05CA
 * @run 70:ADCE
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition05CA(void)
{
    TestRevealConditionAt(0xADCE, cpu.x);
}

void abi_TestRevealCondition05CA(void)
{
    TestRevealCondition05CA();
}

/*
 * @routine 05CA:5EA RevealWhenPlayerState205CA
 * @run 70:ADEA
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 02's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState205CA(void)
{
    RevealWhenPlayerState2At(0xADEA, cpu.x);
}

void abi_RevealWhenPlayerState205CA(void)
{
    RevealWhenPlayerState205CA();
}

/*
 * @routine 05CA:604 RevealWhenPlayerFrame4705CA
 * @run 70:AE04
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 02's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame4705CA(void)
{
    RevealWhenPlayerFrame47At(0xAE04, cpu.x);
}

void abi_RevealWhenPlayerFrame4705CA(void)
{
    RevealWhenPlayerFrame4705CA();
}

/*
 * @routine 05CA:61C RevealWhenPlayerState005CA
 * @run 70:AE1C
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 02's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState005CA(void)
{
    RevealWhenPlayerState0At(0xAE1C, cpu.x);
}

void abi_RevealWhenPlayerState005CA(void)
{
    RevealWhenPlayerState005CA();
}

/*
 * @routine 05CA:632 RiseThenBecomeKind05CA
 * @run 70:AE32
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 02's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind05CA(void)
{
    RiseThenBecomeKindAt(0xAE32, cpu.x);
}

void abi_RiseThenBecomeKind05CA(void)
{
    RiseThenBecomeKind05CA();
}

/*
 * @routine 072A:56E RunRevealObject072A
 * @run 70:AD6E
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 03's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject072A(void)
{
    RunRevealObjectAt(0xAD6E, cpu.x);
}

void abi_RunRevealObject072A(void)
{
    RunRevealObject072A();
}

/*
 * @routine 072A:586 StartRevealObject072A
 * @run 70:AD86
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 03's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject072A(void)
{
    StartRevealObjectAt(0xAD86, cpu.x);
}

void abi_StartRevealObject072A(void)
{
    StartRevealObject072A();
}

/*
 * @routine 072A:5C3 WaitRevealCondition072A
 * @run 70:ADC3
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 03's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition072A(void)
{
    WaitRevealConditionAt(0xADC3, 0xA855);
}

void abi_WaitRevealCondition072A(void)
{
    WaitRevealCondition072A();
}

/*
 * @routine 072A:602 TestRevealCondition072A
 * @run 70:AE02
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 03's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition072A(void)
{
    TestRevealConditionAt(0xAE02, cpu.x);
}

void abi_TestRevealCondition072A(void)
{
    TestRevealCondition072A();
}

/*
 * @routine 072A:61E RevealWhenPlayerState2072A
 * @run 70:AE1E
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 03's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2072A(void)
{
    RevealWhenPlayerState2At(0xAE1E, cpu.x);
}

void abi_RevealWhenPlayerState2072A(void)
{
    RevealWhenPlayerState2072A();
}

/*
 * @routine 072A:638 RevealWhenPlayerFrame47072A
 * @run 70:AE38
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 03's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47072A(void)
{
    RevealWhenPlayerFrame47At(0xAE38, cpu.x);
}

void abi_RevealWhenPlayerFrame47072A(void)
{
    RevealWhenPlayerFrame47072A();
}

/*
 * @routine 072A:650 RevealWhenPlayerState0072A
 * @run 70:AE50
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 03's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0072A(void)
{
    RevealWhenPlayerState0At(0xAE50, cpu.x);
}

void abi_RevealWhenPlayerState0072A(void)
{
    RevealWhenPlayerState0072A();
}

/*
 * @routine 072A:666 RiseThenBecomeKind072A
 * @run 70:AE66
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 03's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind072A(void)
{
    RiseThenBecomeKindAt(0xAE66, cpu.x);
}

void abi_RiseThenBecomeKind072A(void)
{
    RiseThenBecomeKind072A();
}

/*
 * @routine 088C:6A5 RunRevealObject088C
 * @run 70:BEA5
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 04's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject088C(void)
{
    RunRevealObjectAt(0xBEA5, cpu.x);
}

void abi_RunRevealObject088C(void)
{
    RunRevealObject088C();
}

/*
 * @routine 088C:6BD StartRevealObject088C
 * @run 70:BEBD
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 04's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject088C(void)
{
    StartRevealObjectAt(0xBEBD, cpu.x);
}

void abi_StartRevealObject088C(void)
{
    StartRevealObject088C();
}

/*
 * @routine 088C:6FA WaitRevealCondition088C
 * @run 70:BEFA
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 04's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition088C(void)
{
    WaitRevealConditionAt(0xBEFA, 0xA855);
}

void abi_WaitRevealCondition088C(void)
{
    WaitRevealCondition088C();
}

/*
 * @routine 088C:739 TestRevealCondition088C
 * @run 70:BF39
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 04's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition088C(void)
{
    TestRevealConditionAt(0xBF39, cpu.x);
}

void abi_TestRevealCondition088C(void)
{
    TestRevealCondition088C();
}

/*
 * @routine 088C:755 RevealWhenPlayerState2088C
 * @run 70:BF55
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 04's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2088C(void)
{
    RevealWhenPlayerState2At(0xBF55, cpu.x);
}

void abi_RevealWhenPlayerState2088C(void)
{
    RevealWhenPlayerState2088C();
}

/*
 * @routine 088C:76F RevealWhenPlayerFrame47088C
 * @run 70:BF6F
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 04's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47088C(void)
{
    RevealWhenPlayerFrame47At(0xBF6F, cpu.x);
}

void abi_RevealWhenPlayerFrame47088C(void)
{
    RevealWhenPlayerFrame47088C();
}

/*
 * @routine 088C:787 RevealWhenPlayerState0088C
 * @run 70:BF87
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 04's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0088C(void)
{
    RevealWhenPlayerState0At(0xBF87, cpu.x);
}

void abi_RevealWhenPlayerState0088C(void)
{
    RevealWhenPlayerState0088C();
}

/*
 * @routine 088C:79D RiseThenBecomeKind088C
 * @run 70:BF9D
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 04's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind088C(void)
{
    RiseThenBecomeKindAt(0xBF9D, cpu.x);
}

void abi_RiseThenBecomeKind088C(void)
{
    RiseThenBecomeKind088C();
}

/*
 * @routine 0BFA:710 RunRevealObject0BFA
 * @run 70:AF10
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject0BFA(void)
{
    RunRevealObjectAt(0xAF10, cpu.x);
}

void abi_RunRevealObject0BFA(void)
{
    RunRevealObject0BFA();
}

/*
 * @routine 0BFA:728 StartRevealObject0BFA
 * @run 70:AF28
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 07's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject0BFA(void)
{
    StartRevealObjectAt(0xAF28, cpu.x);
}

void abi_StartRevealObject0BFA(void)
{
    StartRevealObject0BFA();
}

/*
 * @routine 0BFA:765 WaitRevealCondition0BFA
 * @run 70:AF65
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 07's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition0BFA(void)
{
    WaitRevealConditionAt(0xAF65, 0xA855);
}

void abi_WaitRevealCondition0BFA(void)
{
    WaitRevealCondition0BFA();
}

/*
 * @routine 0BFA:7A4 TestRevealCondition0BFA
 * @run 70:AFA4
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition0BFA(void)
{
    TestRevealConditionAt(0xAFA4, cpu.x);
}

void abi_TestRevealCondition0BFA(void)
{
    TestRevealCondition0BFA();
}

/*
 * @routine 0BFA:7C0 RevealWhenPlayerState20BFA
 * @run 70:AFC0
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 07's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState20BFA(void)
{
    RevealWhenPlayerState2At(0xAFC0, cpu.x);
}

void abi_RevealWhenPlayerState20BFA(void)
{
    RevealWhenPlayerState20BFA();
}

/*
 * @routine 0BFA:7DA RevealWhenPlayerFrame470BFA
 * @run 70:AFDA
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 07's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame470BFA(void)
{
    RevealWhenPlayerFrame47At(0xAFDA, cpu.x);
}

void abi_RevealWhenPlayerFrame470BFA(void)
{
    RevealWhenPlayerFrame470BFA();
}

/*
 * @routine 0BFA:7F2 RevealWhenPlayerState00BFA
 * @run 70:AFF2
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 07's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2. Its
 * last SEC and RTS are ReturnCarrySet0BFB, which it runs into.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState00BFA(void)
{
    RevealWhenPlayerState0At(0xAFF2, cpu.x);
}

void abi_RevealWhenPlayerState00BFA(void)
{
    RevealWhenPlayerState00BFA();
}

/*
 * @routine 0BFB:008 RiseThenBecomeKind0BFA
 * @run 70:B008
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 07's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind0BFA(void)
{
    RiseThenBecomeKindAt(0xB008, cpu.x);
}

void abi_RiseThenBecomeKind0BFA(void)
{
    RiseThenBecomeKind0BFA();
}

/*
 * @routine 0CAA:576 RunRevealObject0CAA
 * @run 70:AD76
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 07's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject0CAA(void)
{
    RunRevealObjectAt(0xAD76, cpu.x);
}

void abi_RunRevealObject0CAA(void)
{
    RunRevealObject0CAA();
}

/*
 * @routine 0CAA:58E StartRevealObject0CAA
 * @run 70:AD8E
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 07's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject0CAA(void)
{
    StartRevealObjectAt(0xAD8E, cpu.x);
}

void abi_StartRevealObject0CAA(void)
{
    StartRevealObject0CAA();
}

/*
 * @routine 0CAA:5CB WaitRevealCondition0CAA
 * @run 70:ADCB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 07's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition0CAA(void)
{
    WaitRevealConditionAt(0xADCB, 0xA855);
}

void abi_WaitRevealCondition0CAA(void)
{
    WaitRevealCondition0CAA();
}

/*
 * @routine 0CAA:60A TestRevealCondition0CAA
 * @run 70:AE0A
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition0CAA(void)
{
    TestRevealConditionAt(0xAE0A, cpu.x);
}

void abi_TestRevealCondition0CAA(void)
{
    TestRevealCondition0CAA();
}

/*
 * @routine 0CAA:626 RevealWhenPlayerState20CAA
 * @run 70:AE26
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 07's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState20CAA(void)
{
    RevealWhenPlayerState2At(0xAE26, cpu.x);
}

void abi_RevealWhenPlayerState20CAA(void)
{
    RevealWhenPlayerState20CAA();
}

/*
 * @routine 0CAA:640 RevealWhenPlayerFrame470CAA
 * @run 70:AE40
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 07's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame470CAA(void)
{
    RevealWhenPlayerFrame47At(0xAE40, cpu.x);
}

void abi_RevealWhenPlayerFrame470CAA(void)
{
    RevealWhenPlayerFrame470CAA();
}

/*
 * @routine 0CAA:658 RevealWhenPlayerState00CAA
 * @run 70:AE58
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 07's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState00CAA(void)
{
    RevealWhenPlayerState0At(0xAE58, cpu.x);
}

void abi_RevealWhenPlayerState00CAA(void)
{
    RevealWhenPlayerState00CAA();
}

/*
 * @routine 0CAA:66E RiseThenBecomeKind0CAA
 * @run 70:AE6E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 07's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind0CAA(void)
{
    RiseThenBecomeKindAt(0xAE6E, cpu.x);
}

void abi_RiseThenBecomeKind0CAA(void)
{
    RiseThenBecomeKind0CAA();
}

/*
 * @routine 0F6A:496 RunRevealObject0F6A
 * @run 70:AC96
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 09's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject0F6A(void)
{
    RunRevealObjectAt(0xAC96, cpu.x);
}

void abi_RunRevealObject0F6A(void)
{
    RunRevealObject0F6A();
}

/*
 * @routine 0F6A:4AE StartRevealObject0F6A
 * @run 70:ACAE
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 09's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject0F6A(void)
{
    StartRevealObjectAt(0xACAE, cpu.x);
}

void abi_StartRevealObject0F6A(void)
{
    StartRevealObject0F6A();
}

/*
 * @routine 0F6A:4EB WaitRevealCondition0F6A
 * @run 70:ACEB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 09's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition0F6A(void)
{
    WaitRevealConditionAt(0xACEB, 0xA855);
}

void abi_WaitRevealCondition0F6A(void)
{
    WaitRevealCondition0F6A();
}

/*
 * @routine 0F6A:52A TestRevealCondition0F6A
 * @run 70:AD2A
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 09's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition0F6A(void)
{
    TestRevealConditionAt(0xAD2A, cpu.x);
}

void abi_TestRevealCondition0F6A(void)
{
    TestRevealCondition0F6A();
}

/*
 * @routine 0F6A:546 RevealWhenPlayerState20F6A
 * @run 70:AD46
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 09's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState20F6A(void)
{
    RevealWhenPlayerState2At(0xAD46, cpu.x);
}

void abi_RevealWhenPlayerState20F6A(void)
{
    RevealWhenPlayerState20F6A();
}

/*
 * @routine 0F6A:560 RevealWhenPlayerFrame470F6A
 * @run 70:AD60
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 09's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame470F6A(void)
{
    RevealWhenPlayerFrame47At(0xAD60, cpu.x);
}

void abi_RevealWhenPlayerFrame470F6A(void)
{
    RevealWhenPlayerFrame470F6A();
}

/*
 * @routine 0F6A:578 RevealWhenPlayerState00F6A
 * @run 70:AD78
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 09's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState00F6A(void)
{
    RevealWhenPlayerState0At(0xAD78, cpu.x);
}

void abi_RevealWhenPlayerState00F6A(void)
{
    RevealWhenPlayerState00F6A();
}

/*
 * @routine 0F6A:58E RiseThenBecomeKind0F6A
 * @run 70:AD8E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 09's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind0F6A(void)
{
    RiseThenBecomeKindAt(0xAD8E, cpu.x);
}

void abi_RiseThenBecomeKind0F6A(void)
{
    RiseThenBecomeKind0F6A();
}

/*
 * @routine 10CA:5CD RunRevealObject10CA
 * @run 70:ADCD
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0A's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject10CA(void)
{
    RunRevealObjectAt(0xADCD, cpu.x);
}

void abi_RunRevealObject10CA(void)
{
    RunRevealObject10CA();
}

/*
 * @routine 10CA:5E5 StartRevealObject10CA
 * @run 70:ADE5
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0A's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject10CA(void)
{
    StartRevealObjectAt(0xADE5, cpu.x);
}

void abi_StartRevealObject10CA(void)
{
    StartRevealObject10CA();
}

/*
 * @routine 10CA:622 WaitRevealCondition10CA
 * @run 70:AE22
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 0A's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition10CA(void)
{
    WaitRevealConditionAt(0xAE22, 0xA855);
}

void abi_WaitRevealCondition10CA(void)
{
    WaitRevealCondition10CA();
}

/*
 * @routine 10CA:661 TestRevealCondition10CA
 * @run 70:AE61
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 0A's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition10CA(void)
{
    TestRevealConditionAt(0xAE61, cpu.x);
}

void abi_TestRevealCondition10CA(void)
{
    TestRevealCondition10CA();
}

/*
 * @routine 10CA:67D RevealWhenPlayerState210CA
 * @run 70:AE7D
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0A's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState210CA(void)
{
    RevealWhenPlayerState2At(0xAE7D, cpu.x);
}

void abi_RevealWhenPlayerState210CA(void)
{
    RevealWhenPlayerState210CA();
}

/*
 * @routine 10CA:697 RevealWhenPlayerFrame4710CA
 * @run 70:AE97
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 0A's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame4710CA(void)
{
    RevealWhenPlayerFrame47At(0xAE97, cpu.x);
}

void abi_RevealWhenPlayerFrame4710CA(void)
{
    RevealWhenPlayerFrame4710CA();
}

/*
 * @routine 10CA:6AF RevealWhenPlayerState010CA
 * @run 70:AEAF
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0A's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState010CA(void)
{
    RevealWhenPlayerState0At(0xAEAF, cpu.x);
}

void abi_RevealWhenPlayerState010CA(void)
{
    RevealWhenPlayerState010CA();
}

/*
 * @routine 10CA:6C5 RiseThenBecomeKind10CA
 * @run 70:AEC5
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0A's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind10CA(void)
{
    RiseThenBecomeKindAt(0xAEC5, cpu.x);
}

void abi_RiseThenBecomeKind10CA(void)
{
    RiseThenBecomeKind10CA();
}

/*
 * @routine 123B:070 RunRevealObject123B
 * @run 74:B070
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject123B(void)
{
    RunRevealObjectAt(0xB070, cpu.x);
}

void abi_RunRevealObject123B(void)
{
    RunRevealObject123B();
}

/*
 * @routine 123B:088 StartRevealObject123B
 * @run 74:B088
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject123B(void)
{
    StartRevealObjectAt(0xB088, cpu.x);
}

void abi_StartRevealObject123B(void)
{
    StartRevealObject123B();
}

/*
 * @routine 123B:0C5 WaitRevealCondition123B
 * @run 74:B0C5
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition123B(void)
{
    WaitRevealConditionAt(0xB0C5, 0xA959);
}

void abi_WaitRevealCondition123B(void)
{
    WaitRevealCondition123B();
}

/*
 * @routine 123B:104 TestRevealCondition123B
 * @run 74:B104
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition123B(void)
{
    TestRevealConditionAt(0xB104, cpu.x);
}

void abi_TestRevealCondition123B(void)
{
    TestRevealCondition123B();
}

/*
 * @routine 123B:120 RevealWhenPlayerState2123B
 * @run 74:B120
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2123B(void)
{
    RevealWhenPlayerState2At(0xB120, cpu.x);
}

void abi_RevealWhenPlayerState2123B(void)
{
    RevealWhenPlayerState2123B();
}

/*
 * @routine 123B:13A RevealWhenPlayerFrame47123B
 * @run 74:B13A
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47123B(void)
{
    RevealWhenPlayerFrame47At(0xB13A, cpu.x);
}

void abi_RevealWhenPlayerFrame47123B(void)
{
    RevealWhenPlayerFrame47123B();
}

/*
 * @routine 123B:152 RevealWhenPlayerState0123B
 * @run 74:B152
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0123B(void)
{
    RevealWhenPlayerState0At(0xB152, cpu.x);
}

void abi_RevealWhenPlayerState0123B(void)
{
    RevealWhenPlayerState0123B();
}

/*
 * @routine 123B:168 RiseThenBecomeKind123B
 * @run 74:B168
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind123B(void)
{
    RiseThenBecomeKindAt(0xB168, cpu.x);
}

void abi_RiseThenBecomeKind123B(void)
{
    RiseThenBecomeKind123B();
}

/*
 * @routine 143A:563 RunRevealObject143A
 * @run 74:AD63
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject143A(void)
{
    RunRevealObjectAt(0xAD63, cpu.x);
}

void abi_RunRevealObject143A(void)
{
    RunRevealObject143A();
}

/*
 * @routine 143A:57B StartRevealObject143A
 * @run 74:AD7B
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject143A(void)
{
    StartRevealObjectAt(0xAD7B, cpu.x);
}

void abi_StartRevealObject143A(void)
{
    StartRevealObject143A();
}

/*
 * @routine 143A:5B8 WaitRevealCondition143A
 * @run 74:ADB8
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition143A(void)
{
    WaitRevealConditionAt(0xADB8, 0xA959);
}

void abi_WaitRevealCondition143A(void)
{
    WaitRevealCondition143A();
}

/*
 * @routine 143A:5F7 TestRevealCondition143A
 * @run 74:ADF7
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition143A(void)
{
    TestRevealConditionAt(0xADF7, cpu.x);
}

void abi_TestRevealCondition143A(void)
{
    TestRevealCondition143A();
}

/*
 * @routine 143A:613 RevealWhenPlayerState2143A
 * @run 74:AE13
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState2143A(void)
{
    RevealWhenPlayerState2At(0xAE13, cpu.x);
}

void abi_RevealWhenPlayerState2143A(void)
{
    RevealWhenPlayerState2143A();
}

/*
 * @routine 143A:62D RevealWhenPlayerFrame47143A
 * @run 74:AE2D
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame47143A(void)
{
    RevealWhenPlayerFrame47At(0xAE2D, cpu.x);
}

void abi_RevealWhenPlayerFrame47143A(void)
{
    RevealWhenPlayerFrame47143A();
}

/*
 * @routine 143A:645 RevealWhenPlayerState0143A
 * @run 74:AE45
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState0143A(void)
{
    RevealWhenPlayerState0At(0xAE45, cpu.x);
}

void abi_RevealWhenPlayerState0143A(void)
{
    RevealWhenPlayerState0143A();
}

/*
 * @routine 143A:65B RiseThenBecomeKind143A
 * @run 74:AE5B
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind143A(void)
{
    RiseThenBecomeKindAt(0xAE5B, cpu.x);
}

void abi_RiseThenBecomeKind143A(void)
{
    RiseThenBecomeKind143A();
}

/*
 * @routine 16CA:556 RunRevealObject16CA
 * @run 70:AD56
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0E's
 * overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject16CA(void)
{
    RunRevealObjectAt(0xAD56, cpu.x);
}

void abi_RunRevealObject16CA(void)
{
    RunRevealObject16CA();
}

/*
 * @routine 16CA:56E StartRevealObject16CA
 * @run 70:AD6E
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0E's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject16CA(void)
{
    StartRevealObjectAt(0xAD6E, cpu.x);
}

void abi_StartRevealObject16CA(void)
{
    StartRevealObject16CA();
}

/*
 * @routine 16CA:5AB WaitRevealCondition16CA
 * @run 70:ADAB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Secret stage 0E's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition16CA(void)
{
    WaitRevealConditionAt(0xADAB, 0xA855);
}

void abi_WaitRevealCondition16CA(void)
{
    WaitRevealCondition16CA();
}

/*
 * @routine 16CA:5EA TestRevealCondition16CA
 * @run 70:ADEA
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition16CA(void)
{
    TestRevealConditionAt(0xADEA, cpu.x);
}

void abi_TestRevealCondition16CA(void)
{
    TestRevealCondition16CA();
}

/*
 * @routine 16CA:606 RevealWhenPlayerState216CA
 * @run 70:AE06
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0E's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState216CA(void)
{
    RevealWhenPlayerState2At(0xAE06, cpu.x);
}

void abi_RevealWhenPlayerState216CA(void)
{
    RevealWhenPlayerState216CA();
}

/*
 * @routine 16CA:620 RevealWhenPlayerFrame4716CA
 * @run 70:AE20
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 0E's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame4716CA(void)
{
    RevealWhenPlayerFrame47At(0xAE20, cpu.x);
}

void abi_RevealWhenPlayerFrame4716CA(void)
{
    RevealWhenPlayerFrame4716CA();
}

/*
 * @routine 16CA:638 RevealWhenPlayerState016CA
 * @run 70:AE38
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0E's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState016CA(void)
{
    RevealWhenPlayerState0At(0xAE38, cpu.x);
}

void abi_RevealWhenPlayerState016CA(void)
{
    RevealWhenPlayerState016CA();
}

/*
 * @routine 16CA:64E RiseThenBecomeKind16CA
 * @run 70:AE4E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0E's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind16CA(void)
{
    RiseThenBecomeKindAt(0xAE4E, cpu.x);
}

void abi_RiseThenBecomeKind16CA(void)
{
    RiseThenBecomeKind16CA();
}

/*
 * @routine 18DA:55E RunRevealObject18DA
 * @run 70:AD5E
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 10's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject18DA(void)
{
    RunRevealObjectAt(0xAD5E, cpu.x);
}

void abi_RunRevealObject18DA(void)
{
    RunRevealObject18DA();
}

/*
 * @routine 18DA:576 StartRevealObject18DA
 * @run 70:AD76
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 10's overlay.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject18DA(void)
{
    StartRevealObjectAt(0xAD76, cpu.x);
}

void abi_StartRevealObject18DA(void)
{
    StartRevealObject18DA();
}

/*
 * @routine 18DA:5B3 WaitRevealCondition18DA
 * @run 70:ADB3
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (Stage 10's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition18DA(void)
{
    WaitRevealConditionAt(0xADB3, 0xA855);
}

void abi_WaitRevealCondition18DA(void)
{
    WaitRevealCondition18DA();
}

/*
 * @routine 18DA:5F2 TestRevealCondition18DA
 * @run 70:ADF2
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 10's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition18DA(void)
{
    TestRevealConditionAt(0xADF2, cpu.x);
}

void abi_TestRevealCondition18DA(void)
{
    TestRevealCondition18DA();
}

/*
 * @routine 18DA:60E RevealWhenPlayerState218DA
 * @run 70:AE0E
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 10's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState218DA(void)
{
    RevealWhenPlayerState2At(0xAE0E, cpu.x);
}

void abi_RevealWhenPlayerState218DA(void)
{
    RevealWhenPlayerState218DA();
}

/*
 * @routine 18DA:628 RevealWhenPlayerFrame4718DA
 * @run 70:AE28
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 10's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame4718DA(void)
{
    RevealWhenPlayerFrame47At(0xAE28, cpu.x);
}

void abi_RevealWhenPlayerFrame4718DA(void)
{
    RevealWhenPlayerFrame4718DA();
}

/*
 * @routine 18DA:640 RevealWhenPlayerState018DA
 * @run 70:AE40
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 10's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState018DA(void)
{
    RevealWhenPlayerState0At(0xAE40, cpu.x);
}

void abi_RevealWhenPlayerState018DA(void)
{
    RevealWhenPlayerState018DA();
}

/*
 * @routine 18DA:656 RiseThenBecomeKind18DA
 * @run 70:AE56
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 10's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind18DA(void)
{
    RiseThenBecomeKindAt(0xAE56, cpu.x);
}

void abi_RiseThenBecomeKind18DA(void)
{
    RiseThenBecomeKind18DA();
}

/*
 * @routine 1A3B:758 RunRevealObject1A3B
 * @run 74:B758
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject1A3B(void)
{
    RunRevealObjectAt(0xB758, cpu.x);
}

void abi_RunRevealObject1A3B(void)
{
    RunRevealObject1A3B();
}

/*
 * @routine 1A3B:770 StartRevealObject1A3B
 * @run 74:B770
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject1A3B(void)
{
    StartRevealObjectAt(0xB770, cpu.x);
}

void abi_StartRevealObject1A3B(void)
{
    StartRevealObject1A3B();
}

/*
 * @routine 1A3B:7AD WaitRevealCondition1A3B
 * @run 74:B7AD
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place
 * (CopyObjectPlaceBack), starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The
 * hit is cleared every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlaceBack.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition1A3B(void)
{
    WaitRevealConditionBackAt(0xB7AD, 0xA959);
}

void abi_WaitRevealCondition1A3B(void)
{
    WaitRevealCondition1A3B();
}

/*
 * @routine 1A3B:7EA TestRevealCondition1A3B
 * @run 74:B7EA
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition1A3B(void)
{
    TestRevealConditionAt(0xB7EA, cpu.x);
}

void abi_TestRevealCondition1A3B(void)
{
    TestRevealCondition1A3B();
}

/*
 * @routine 1A3C:006 RevealWhenPlayerState21A3B
 * @run 74:B806
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState21A3B(void)
{
    RevealWhenPlayerState2At(0xB806, cpu.x);
}

void abi_RevealWhenPlayerState21A3B(void)
{
    RevealWhenPlayerState21A3B();
}

/*
 * @routine 1A3C:020 RevealWhenPlayerFrame471A3B
 * @run 74:B820
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame471A3B(void)
{
    RevealWhenPlayerFrame47At(0xB820, cpu.x);
}

void abi_RevealWhenPlayerFrame471A3B(void)
{
    RevealWhenPlayerFrame471A3B();
}

/*
 * @routine 1A3C:038 RevealWhenPlayerState01A3B
 * @run 74:B838
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState01A3B(void)
{
    RevealWhenPlayerState0At(0xB838, cpu.x);
}

void abi_RevealWhenPlayerState01A3B(void)
{
    RevealWhenPlayerState01A3B();
}

/*
 * @routine 1A3C:04E RiseThenBecomeKind1A3B
 * @run 74:B84E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind1A3B(void)
{
    RiseThenBecomeKindAt(0xB84E, cpu.x);
}

void abi_RiseThenBecomeKind1A3B(void)
{
    RiseThenBecomeKind1A3B();
}

/*
 * @routine 1CFB:028 RunRevealObject1CFB
 * @run 74:B028
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject1CFB(void)
{
    RunRevealObjectAt(0xB028, cpu.x);
}

void abi_RunRevealObject1CFB(void)
{
    RunRevealObject1CFB();
}

/*
 * @routine 1CFB:040 StartRevealObject1CFB
 * @run 74:B040
 * WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
 * slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
 * what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
 * bank is that of the loaded copy at 12EA.)
 * HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
 * the argument selects lie further on), ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
 * reach it.
 */
void StartRevealObject1CFB(void)
{
    StartRevealObjectAt(0xB040, cpu.x);
}

void abi_StartRevealObject1CFB(void)
{
    StartRevealObject1CFB();
}

/*
 * @routine 1CFB:07D WaitRevealCondition1CFB
 * @run 74:B07D
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
 * starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
 * frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
 * reach it.
 */
void WaitRevealCondition1CFB(void)
{
    WaitRevealConditionAt(0xB07D, 0xA959);
}

void abi_WaitRevealCondition1CFB(void)
{
    WaitRevealCondition1CFB();
}

/*
 * @routine 1CFB:0BC TestRevealCondition1CFB
 * @run 74:B0BC
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
 */
void TestRevealCondition1CFB(void)
{
    TestRevealConditionAt(0xB0BC, cpu.x);
}

void abi_TestRevealCondition1CFB(void)
{
    TestRevealCondition1CFB();
}

/*
 * @routine 1CFB:0D8 RevealWhenPlayerState21CFB
 * @run 74:B0D8
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState21CFB(void)
{
    RevealWhenPlayerState2At(0xB0D8, cpu.x);
}

void abi_RevealWhenPlayerState21CFB(void)
{
    RevealWhenPlayerState21CFB();
}

/*
 * @routine 1CFB:0F2 RevealWhenPlayerFrame471CFB
 * @run 74:B0F2
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerFrame471CFB(void)
{
    RevealWhenPlayerFrame47At(0xB0F2, cpu.x);
}

void abi_RevealWhenPlayerFrame471CFB(void)
{
    RevealWhenPlayerFrame471CFB();
}

/*
 * @routine 1CFB:10A RevealWhenPlayerState01CFB
 * @run 74:B10A
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
 */
void RevealWhenPlayerState01CFB(void)
{
    RevealWhenPlayerState0At(0xB10A, cpu.x);
}

void abi_RevealWhenPlayerState01CFB(void)
{
    RevealWhenPlayerState01CFB();
}

/*
 * @routine 1CFB:120 RiseThenBecomeKind1CFB
 * @run 74:B120
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
 * to reach it.
 */
void RiseThenBecomeKind1CFB(void)
{
    RiseThenBecomeKindAt(0xB120, cpu.x);
}

void abi_RiseThenBecomeKind1CFB(void)
{
    RiseThenBecomeKind1CFB();
}
