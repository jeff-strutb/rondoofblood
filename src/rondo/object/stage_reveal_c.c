/*
 * The hidden object that many of the stages' programs carry: it waits, hidden, for a hit while the player does what
 * its argument asks, then rises and becomes another kind. One body for all the copies, told its run address; one copy
 * places the previous slot another way. Nothing is known to reach any copy.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "stage_reveal_c.h"

enum {
    REVEAL_TABLE = 0x12,        /* from RunRevealObject and from TestRevealCondition: its jump table, a word each */
    REVEAL_RECORDS = 0x3D,      /* from StartRevealObject: eight bytes for each argument, from WaitRevealCondition on */
    REVEAL_TEST = 0x3F,         /* from WaitRevealCondition: TestRevealCondition */
    REVEAL_TEST_BACK = 0x3D,    /* the same in the copy that uses CopyObjectPlaceBack */
    REVEAL_LIST = 0x25,         /* from RiseThenBecomeKind: the frame list for kind $88 */
    REVEAL_FRAME = 0x05,        /* the frame while hidden */
    PLAYER = 0,                 /* the player's slot */
    HITS_THAT_REVEAL = 0x05,    /* OBJ_HIT_TAKEN 1 to 4 reveals */
    PLAYER_STATE_TESTED = 0x02, PLAYER_FRAME_TESTED = 0x47,
    HELD_CALLS = 0x60, HELD_CALLS_STATE_0 = 0xC0,
    RISE_VY = 0xFFA0, RISE_FRAMES = 0x30,
    KIND_ANIMATED = 0x88
};

/* The start argument of the slot before this one: the byte one under this slot's in the column, as the code indexes it. */
static uint8_t previous_start_arg(uint8_t slot)
{
    return RD8_IDX(COL(OBJ->start_arg) - 1, slot);
}

/* The jump through zTemp00-01 by entry index of the word table at table (ASL, TAY, two loads and stores). The routine
   there is entered with X the object, Y the doubled index, A the entry's high byte with N and Z from it, and C the
   index's bit 7. */
static void jump_by_table(uint16_t table, uint8_t index, uint8_t slot)
{
    uint8_t offset = (uint8_t)(index << 1);
    uint8_t high;

    WR8(ZP->temp00, rd8((uint16_t)(table + offset)));
    high = rd8((uint16_t)(table + 1 + offset));
    WR8(ZP->temp01, high);
    cpu.x = slot;
    cpu.y = offset;
    cpu.a = high;
    abi_nz(high);
    abi_flag(P_C, (index & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/*
 * TestRevealCondition's body for every copy; at: that copy's run address. The test is jumped to and returns to this
 * routine's caller with its answer in C.
 */
bool TestRevealConditionAt(uint16_t at, uint8_t slot)
{
    jump_by_table((uint16_t)(at + REVEAL_TABLE), previous_start_arg(slot), slot);
    return (cpu.p & P_C) != 0;
}

/* RunRevealObject's body for every copy; at: that copy's run address. */
void RunRevealObjectAt(uint16_t at, uint8_t slot)
{
    jump_by_table((uint16_t)(at + REVEAL_TABLE), RD8(OBJ->state[slot]), slot);
}

/* StartRevealObject's body for every copy; at: that copy's run address. */
void StartRevealObjectAt(uint16_t at, uint8_t slot)
{
    uint16_t records = (uint16_t)(at + REVEAL_RECORDS);
    uint8_t record, nz;
    bool carry;

    jsr_push((uint16_t)(at + 0x3));
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
    WR8(OBJ->frame[slot], REVEAL_FRAME);
    record = (uint8_t)(previous_start_arg(slot) << 3);
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(records + record)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(records + 1 + record)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(records + 2 + record)));
    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(records + 3 + record)));
    WR8(OBJ->work_e[slot], rd8((uint16_t)(records + 4 + record)));
    WR8(OBJ->work_f[slot], rd8((uint16_t)(records + 5 + record)));
    jsr_push((uint16_t)(at + 0x36));
    (void)ApplyVelocity(slot);
    jsr_pop();
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

/* The test of WaitRevealCondition: a hit of 1 to 4 taken, and the copy's TestRevealCondition at test_at says so. */
static bool hit_and_condition(uint16_t at, uint16_t test_at, uint8_t slot)
{
    uint8_t hit;
    bool held;

    WR8(OBJ->invuln_timer[slot], 0);
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= HITS_THAT_REVEAL) {
        return false;
    }
    jsr_push((uint16_t)(at + 0xF));
    held = TestRevealConditionAt(test_at, slot);
    jsr_pop();
    return held;
}

/* Sets in zField91 the bit numbered by the previous slot's start argument. */
static void mark_revealed(uint16_t at, uint16_t bit_mask, uint8_t slot)
{
    uint8_t arg, bit;

    arg = previous_start_arg(slot);
    cpu.y = arg;
    call_routine((uint16_t)(at + 0x17), bit_mask);   /* the loaded program's BitMaskFromIndex, the mask in A */
    bit = (uint8_t)(cpu.a | RD8(ZP->field91));
    WR8(ZP->field91, bit);
}

/* Starts the rise and counts the state on. */
static void start_rising(uint8_t slot)
{
    WR8(OBJ->vy_hi[slot], (uint8_t)(RISE_VY >> 8));
    WR8(OBJ->vy_lo[slot], (uint8_t)RISE_VY);
    WR8(OBJ->work_d[slot], RISE_FRAMES);
    WR8(OBJ->frame[slot], RD8(OBJ->work_f[slot]));
    INC8(OBJ->state[slot]);
}

/* WaitRevealCondition's body for every copy but one; at: that copy's run address. */
void WaitRevealConditionAt(uint16_t at, uint16_t bit_mask, uint8_t slot)
{
    if (hit_and_condition(at, (uint16_t)(at + REVEAL_TEST), slot)) {
        mark_revealed(at, bit_mask, slot);
        jsr_push((uint16_t)(at + 0x22));
        (void)CopyObjectPlace((uint8_t)(slot - 1), slot);
        jsr_pop();
        start_rising(slot);
    }
    WR8(OBJ->hit_taken[slot], 0);
}

/* WaitRevealCondition in the copy that takes the previous slot's place with CopyObjectPlaceBack. */
void WaitRevealConditionBackAt(uint16_t at, uint16_t bit_mask, uint8_t slot)
{
    if (hit_and_condition(at, (uint16_t)(at + REVEAL_TEST_BACK), slot)) {
        mark_revealed(at, bit_mask, slot);
        jsr_push((uint16_t)(at + 0x21));
        (void)CopyObjectPlaceBack((uint8_t)(slot - 1), slot);
        jsr_pop();
        start_rising(slot);
    }
    WR8(OBJ->hit_taken[slot], 0);
}

/* Counts a call in OBJ_WORK_G; true once it has counted needed of them. */
static bool held_for(uint8_t slot, uint8_t needed)
{
    INC8(OBJ->work_g[slot]);
    return RD8(OBJ->work_g[slot]) >= needed;
}

/* RevealWhenPlayerState2, the same in every copy. */
bool RevealWhenPlayerState2At(uint8_t slot)
{
    if (RD8(OBJ->state[PLAYER]) != PLAYER_STATE_TESTED) {
        WR8(OBJ->work_g[slot], 0);
        return false;
    }
    return held_for(slot, HELD_CALLS);
}

/* RevealWhenPlayerFrame47, the same in every copy. */
bool RevealWhenPlayerFrame47At(uint8_t slot)
{
    if (RD8(OBJ->frame[PLAYER]) != PLAYER_FRAME_TESTED) {
        WR8(OBJ->work_g[slot], 0);
        return false;
    }
    return held_for(slot, HELD_CALLS);
}

/* RevealWhenPlayerState0, the same in every copy. */
bool RevealWhenPlayerState0At(uint8_t slot)
{
    if (RD8(OBJ->state[PLAYER]) != 0) {
        WR8(OBJ->work_g[slot], 0);
        return false;
    }
    return held_for(slot, HELD_CALLS_STATE_0);
}

/* RiseThenBecomeKind's body for every copy; at: that copy's run address. */
void RiseThenBecomeKindAt(uint16_t at, uint8_t slot)
{
    uint16_t list = (uint16_t)(at + REVEAL_LIST);
    uint8_t y = 0;

    jsr_push((uint16_t)(at + 0x3));
    (void)ApplyVelocityY(slot);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) == 0) {
        WR8(OBJ->kind[slot], RD8(OBJ->work_e[slot]));
        WR8(OBJ->state[slot], 0);
        return;
    }
    if (RD8(OBJ->work_e[slot]) == KIND_ANIMATED) {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
        jsr_push((uint16_t)(at + 0x24));
        (void)StepObjectFrames(slot, &y);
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
void RunRevealObject101A(uint8_t slot)
{
    RunRevealObjectAt(0xAEF0, slot);
}

void abi_RunRevealObject101A(void)
{
    RunRevealObject101A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject101A(uint8_t slot)
{
    StartRevealObjectAt(0xAF08, slot);
}

void abi_StartRevealObject101A(void)
{
    StartRevealObject101A(cpu.x);
}

/*
 * @routine 101A:745 WaitRevealCondition101A
 * @run 70:AF45
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 0A's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition101A(uint8_t slot)
{
    WaitRevealConditionAt(0xAF45, 0xA855, slot);
}

void abi_WaitRevealCondition101A(void)
{
    WaitRevealCondition101A(cpu.x);
}

/*
 * @routine 101A:784 TestRevealCondition101A
 * @run 70:AF84
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0A's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition101A(uint8_t slot)
{
    return TestRevealConditionAt(0xAF84, slot);
}

void abi_TestRevealCondition101A(void)
{
    abi_flag(P_C, TestRevealCondition101A(cpu.x));
}

/*
 * @routine 101A:7A0 RevealWhenPlayerState2101A
 * @run 70:AFA0
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0A's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2101A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2101A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2101A(cpu.x));
}

/*
 * @routine 101A:7BA RevealWhenPlayerFrame47101A
 * @run 70:AFBA
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0A's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47101A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47101A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47101A(cpu.x));
}

/*
 * @routine 101A:7D2 RevealWhenPlayerState0101A
 * @run 70:AFD2
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0A's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0101A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0101A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0101A(cpu.x));
}

/*
 * @routine 101A:7E8 RiseThenBecomeKind101A
 * @run 70:AFE8
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0A's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind101A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAFE8, slot);
}

void abi_RiseThenBecomeKind101A(void)
{
    RiseThenBecomeKind101A(cpu.x);
}

/*
 * @routine 117A:74C RunRevealObject117A
 * @run 70:AF4C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0B's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject117A(uint8_t slot)
{
    RunRevealObjectAt(0xAF4C, slot);
}

void abi_RunRevealObject117A(void)
{
    RunRevealObject117A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject117A(uint8_t slot)
{
    StartRevealObjectAt(0xAF64, slot);
}

void abi_StartRevealObject117A(void)
{
    StartRevealObject117A(cpu.x);
}

/*
 * @routine 117A:7A1 WaitRevealCondition117A
 * @run 70:AFA1
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 0B's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition117A(uint8_t slot)
{
    WaitRevealConditionAt(0xAFA1, 0xA855, slot);
}

void abi_WaitRevealCondition117A(void)
{
    WaitRevealCondition117A(cpu.x);
}

/*
 * @routine 117A:7E0 TestRevealCondition117A
 * @run 70:AFE0
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0B's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition117A(uint8_t slot)
{
    return TestRevealConditionAt(0xAFE0, slot);
}

void abi_TestRevealCondition117A(void)
{
    abi_flag(P_C, TestRevealCondition117A(cpu.x));
}

/*
 * @routine 117A:7FC RevealWhenPlayerState2117A
 * @run 70:AFFC
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0B's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2117A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2117A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2117A(cpu.x));
}

/*
 * @routine 117B:016 RevealWhenPlayerFrame47117A
 * @run 70:B016
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0B's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47117A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47117A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47117A(cpu.x));
}

/*
 * @routine 117B:02E RevealWhenPlayerState0117A
 * @run 70:B02E
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0B's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0117A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0117A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0117A(cpu.x));
}

/*
 * @routine 117B:044 RiseThenBecomeKind117A
 * @run 70:B044
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0B's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind117A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB044, slot);
}

void abi_RiseThenBecomeKind117A(void)
{
    RiseThenBecomeKind117A(cpu.x);
}

/*
 * @routine 12EA:533 RunRevealObject12EA
 * @run 74:AD33
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0C's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject12EA(uint8_t slot)
{
    RunRevealObjectAt(0xAD33, slot);
}

void abi_RunRevealObject12EA(void)
{
    RunRevealObject12EA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject12EA(uint8_t slot)
{
    StartRevealObjectAt(0xAD4B, slot);
}

void abi_StartRevealObject12EA(void)
{
    StartRevealObject12EA(cpu.x);
}

/*
 * @routine 12EA:588 WaitRevealCondition12EA
 * @run 74:AD88
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 0C's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition12EA(uint8_t slot)
{
    WaitRevealConditionAt(0xAD88, 0xA959, slot);
}

void abi_WaitRevealCondition12EA(void)
{
    WaitRevealCondition12EA(cpu.x);
}

/*
 * @routine 12EA:5C7 TestRevealCondition12EA
 * @run 74:ADC7
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0C's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition12EA(uint8_t slot)
{
    return TestRevealConditionAt(0xADC7, slot);
}

void abi_TestRevealCondition12EA(void)
{
    abi_flag(P_C, TestRevealCondition12EA(cpu.x));
}

/*
 * @routine 12EA:5E3 RevealWhenPlayerState212EA
 * @run 74:ADE3
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0C's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState212EA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState212EA(void)
{
    abi_flag(P_C, RevealWhenPlayerState212EA(cpu.x));
}

/*
 * @routine 12EA:5FD RevealWhenPlayerFrame4712EA
 * @run 74:ADFD
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0C's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame4712EA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame4712EA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame4712EA(cpu.x));
}

/*
 * @routine 12EA:615 RevealWhenPlayerState012EA
 * @run 74:AE15
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0C's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState012EA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState012EA(void)
{
    abi_flag(P_C, RevealWhenPlayerState012EA(cpu.x));
}

/*
 * @routine 12EA:62B RiseThenBecomeKind12EA
 * @run 74:AE2B
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0C's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind12EA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE2B, slot);
}

void abi_RiseThenBecomeKind12EA(void)
{
    RiseThenBecomeKind12EA(cpu.x);
}

/*
 * @routine 161A:77C RunRevealObject161A
 * @run 70:AF7C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject161A(uint8_t slot)
{
    RunRevealObjectAt(0xAF7C, slot);
}

void abi_RunRevealObject161A(void)
{
    RunRevealObject161A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject161A(uint8_t slot)
{
    StartRevealObjectAt(0xAF94, slot);
}

void abi_StartRevealObject161A(void)
{
    StartRevealObject161A(cpu.x);
}

/*
 * @routine 161A:7D1 WaitRevealCondition161A
 * @run 70:AFD1
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 0E's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition161A(uint8_t slot)
{
    WaitRevealConditionAt(0xAFD1, 0xA855, slot);
}

void abi_WaitRevealCondition161A(void)
{
    WaitRevealCondition161A(cpu.x);
}

/*
 * @routine 161B:010 TestRevealCondition161A
 * @run 70:B010
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition161A(uint8_t slot)
{
    return TestRevealConditionAt(0xB010, slot);
}

void abi_TestRevealCondition161A(void)
{
    abi_flag(P_C, TestRevealCondition161A(cpu.x));
}

/*
 * @routine 161B:02C RevealWhenPlayerState2161A
 * @run 70:B02C
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0E's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2161A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2161A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2161A(cpu.x));
}

/*
 * @routine 161B:046 RevealWhenPlayerFrame47161A
 * @run 70:B046
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 0E's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47161A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47161A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47161A(cpu.x));
}

/*
 * @routine 161B:05E RevealWhenPlayerState0161A
 * @run 70:B05E
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 0E's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0161A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0161A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0161A(cpu.x));
}

/*
 * @routine 161B:074 RiseThenBecomeKind161A
 * @run 70:B074
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0E's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind161A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB074, slot);
}

void abi_RiseThenBecomeKind161A(void)
{
    RiseThenBecomeKind161A(cpu.x);
}

/*
 * @routine 025A:56C RunRevealObject025A
 * @run 70:AD6C
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 00's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject025A(uint8_t slot)
{
    RunRevealObjectAt(0xAD6C, slot);
}

void abi_RunRevealObject025A(void)
{
    RunRevealObject025A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject025A(uint8_t slot)
{
    StartRevealObjectAt(0xAD84, slot);
}

void abi_StartRevealObject025A(void)
{
    StartRevealObject025A(cpu.x);
}

/*
 * @routine 025A:5C9 WaitRevealCondition025A
 * @run 70:ADC9
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 00's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition025A(uint8_t slot)
{
    WaitRevealConditionAt(0xADC9, 0xA855, slot);
}

void abi_WaitRevealCondition025A(void)
{
    WaitRevealCondition025A(cpu.x);
}

/*
 * @routine 025A:608 TestRevealCondition025A
 * @run 70:AE08
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 00's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition025A(uint8_t slot)
{
    return TestRevealConditionAt(0xAE08, slot);
}

void abi_TestRevealCondition025A(void)
{
    abi_flag(P_C, TestRevealCondition025A(cpu.x));
}

/*
 * @routine 025A:624 RevealWhenPlayerState2025A
 * @run 70:AE24
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 00's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2025A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2025A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2025A(cpu.x));
}

/*
 * @routine 025A:63E RevealWhenPlayerFrame47025A
 * @run 70:AE3E
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 00's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47025A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47025A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47025A(cpu.x));
}

/*
 * @routine 025A:656 RevealWhenPlayerState0025A
 * @run 70:AE56
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 00's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0025A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0025A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0025A(cpu.x));
}

/*
 * @routine 025A:66C RiseThenBecomeKind025A
 * @run 70:AE6C
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 00's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind025A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE6C, slot);
}

void abi_RiseThenBecomeKind025A(void)
{
    RiseThenBecomeKind025A(cpu.x);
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
void RunRevealObject032A(uint8_t slot)
{
    RunRevealObjectAt(0xAE3E, slot);
}

void abi_RunRevealObject032A(void)
{
    RunRevealObject032A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject032A(uint8_t slot)
{
    StartRevealObjectAt(0xAE56, slot);
}

void abi_StartRevealObject032A(void)
{
    StartRevealObject032A(cpu.x);
}

/*
 * @routine 032A:693 WaitRevealCondition032A
 * @run 74:AE93
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition032A(uint8_t slot)
{
    WaitRevealConditionAt(0xAE93, 0xA959, slot);
}

void abi_WaitRevealCondition032A(void)
{
    WaitRevealCondition032A(cpu.x);
}

/*
 * @routine 032A:6D2 TestRevealCondition032A
 * @run 74:AED2
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition032A(uint8_t slot)
{
    return TestRevealConditionAt(0xAED2, slot);
}

void abi_TestRevealCondition032A(void)
{
    abi_flag(P_C, TestRevealCondition032A(cpu.x));
}

/*
 * @routine 032A:6EE RevealWhenPlayerState2032A
 * @run 74:AEEE
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2032A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2032A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2032A(cpu.x));
}

/*
 * @routine 032A:708 RevealWhenPlayerFrame47032A
 * @run 74:AF08
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47032A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47032A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47032A(cpu.x));
}

/*
 * @routine 032A:720 RevealWhenPlayerState0032A
 * @run 74:AF20
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0032A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0032A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0032A(cpu.x));
}

/*
 * @routine 032A:736 RiseThenBecomeKind032A
 * @run 74:AF36
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind032A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAF36, slot);
}

void abi_RiseThenBecomeKind032A(void)
{
    RiseThenBecomeKind032A(cpu.x);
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
void RunRevealObject044A(uint8_t slot)
{
    RunRevealObjectAt(0xAE72, slot);
}

void abi_RunRevealObject044A(void)
{
    RunRevealObject044A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject044A(uint8_t slot)
{
    StartRevealObjectAt(0xAE8A, slot);
}

void abi_StartRevealObject044A(void)
{
    StartRevealObject044A(cpu.x);
}

/*
 * @routine 044A:6C7 WaitRevealCondition044A
 * @run 74:AEC7
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition044A(uint8_t slot)
{
    WaitRevealConditionAt(0xAEC7, 0xA959, slot);
}

void abi_WaitRevealCondition044A(void)
{
    WaitRevealCondition044A(cpu.x);
}

/*
 * @routine 044A:706 TestRevealCondition044A
 * @run 74:AF06
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition044A(uint8_t slot)
{
    return TestRevealConditionAt(0xAF06, slot);
}

void abi_TestRevealCondition044A(void)
{
    abi_flag(P_C, TestRevealCondition044A(cpu.x));
}

/*
 * @routine 044A:722 RevealWhenPlayerState2044A
 * @run 74:AF22
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2044A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2044A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2044A(cpu.x));
}

/*
 * @routine 044A:73C RevealWhenPlayerFrame47044A
 * @run 74:AF3C
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47044A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47044A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47044A(cpu.x));
}

/*
 * @routine 044A:754 RevealWhenPlayerState0044A
 * @run 74:AF54
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0044A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0044A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0044A(cpu.x));
}

/*
 * @routine 044A:76A RiseThenBecomeKind044A
 * @run 74:AF6A
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind044A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAF6A, slot);
}

void abi_RiseThenBecomeKind044A(void)
{
    RiseThenBecomeKind044A(cpu.x);
}

/*
 * @routine 051A:69F RunRevealObject051A
 * @run 70:AE9F
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject051A(uint8_t slot)
{
    RunRevealObjectAt(0xAE9F, slot);
}

void abi_RunRevealObject051A(void)
{
    RunRevealObject051A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject051A(uint8_t slot)
{
    StartRevealObjectAt(0xAEB7, slot);
}

void abi_StartRevealObject051A(void)
{
    StartRevealObject051A(cpu.x);
}

/*
 * @routine 051A:6F4 WaitRevealCondition051A
 * @run 70:AEF4
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 02's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition051A(uint8_t slot)
{
    WaitRevealConditionAt(0xAEF4, 0xA855, slot);
}

void abi_WaitRevealCondition051A(void)
{
    WaitRevealCondition051A(cpu.x);
}

/*
 * @routine 051A:733 TestRevealCondition051A
 * @run 70:AF33
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition051A(uint8_t slot)
{
    return TestRevealConditionAt(0xAF33, slot);
}

void abi_TestRevealCondition051A(void)
{
    abi_flag(P_C, TestRevealCondition051A(cpu.x));
}

/*
 * @routine 051A:74F RevealWhenPlayerState2051A
 * @run 70:AF4F
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 02's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2051A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2051A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2051A(cpu.x));
}

/*
 * @routine 051A:769 RevealWhenPlayerFrame47051A
 * @run 70:AF69
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 02's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47051A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47051A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47051A(cpu.x));
}

/*
 * @routine 051A:781 RevealWhenPlayerState0051A
 * @run 70:AF81
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 02's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0051A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0051A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0051A(cpu.x));
}

/*
 * @routine 051A:797 RiseThenBecomeKind051A
 * @run 70:AF97
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 02's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind051A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAF97, slot);
}

void abi_RiseThenBecomeKind051A(void)
{
    RiseThenBecomeKind051A(cpu.x);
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
void RunRevealObject05CA(uint8_t slot)
{
    RunRevealObjectAt(0xAD3A, slot);
}

void abi_RunRevealObject05CA(void)
{
    RunRevealObject05CA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject05CA(uint8_t slot)
{
    StartRevealObjectAt(0xAD52, slot);
}

void abi_StartRevealObject05CA(void)
{
    StartRevealObject05CA(cpu.x);
}

/*
 * @routine 05CA:58F WaitRevealCondition05CA
 * @run 70:AD8F
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 02's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition05CA(uint8_t slot)
{
    WaitRevealConditionAt(0xAD8F, 0xA855, slot);
}

void abi_WaitRevealCondition05CA(void)
{
    WaitRevealCondition05CA(cpu.x);
}

/*
 * @routine 05CA:5CE TestRevealCondition05CA
 * @run 70:ADCE
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 02's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition05CA(uint8_t slot)
{
    return TestRevealConditionAt(0xADCE, slot);
}

void abi_TestRevealCondition05CA(void)
{
    abi_flag(P_C, TestRevealCondition05CA(cpu.x));
}

/*
 * @routine 05CA:5EA RevealWhenPlayerState205CA
 * @run 70:ADEA
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 02's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState205CA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState205CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState205CA(cpu.x));
}

/*
 * @routine 05CA:604 RevealWhenPlayerFrame4705CA
 * @run 70:AE04
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 02's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame4705CA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame4705CA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame4705CA(cpu.x));
}

/*
 * @routine 05CA:61C RevealWhenPlayerState005CA
 * @run 70:AE1C
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 02's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState005CA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState005CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState005CA(cpu.x));
}

/*
 * @routine 05CA:632 RiseThenBecomeKind05CA
 * @run 70:AE32
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 02's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind05CA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE32, slot);
}

void abi_RiseThenBecomeKind05CA(void)
{
    RiseThenBecomeKind05CA(cpu.x);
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
void RunRevealObject072A(uint8_t slot)
{
    RunRevealObjectAt(0xAD6E, slot);
}

void abi_RunRevealObject072A(void)
{
    RunRevealObject072A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject072A(uint8_t slot)
{
    StartRevealObjectAt(0xAD86, slot);
}

void abi_StartRevealObject072A(void)
{
    StartRevealObject072A(cpu.x);
}

/*
 * @routine 072A:5C3 WaitRevealCondition072A
 * @run 70:ADC3
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 03's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition072A(uint8_t slot)
{
    WaitRevealConditionAt(0xADC3, 0xA855, slot);
}

void abi_WaitRevealCondition072A(void)
{
    WaitRevealCondition072A(cpu.x);
}

/*
 * @routine 072A:602 TestRevealCondition072A
 * @run 70:AE02
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 03's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition072A(uint8_t slot)
{
    return TestRevealConditionAt(0xAE02, slot);
}

void abi_TestRevealCondition072A(void)
{
    abi_flag(P_C, TestRevealCondition072A(cpu.x));
}

/*
 * @routine 072A:61E RevealWhenPlayerState2072A
 * @run 70:AE1E
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 03's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2072A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2072A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2072A(cpu.x));
}

/*
 * @routine 072A:638 RevealWhenPlayerFrame47072A
 * @run 70:AE38
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 03's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47072A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47072A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47072A(cpu.x));
}

/*
 * @routine 072A:650 RevealWhenPlayerState0072A
 * @run 70:AE50
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 03's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0072A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0072A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0072A(cpu.x));
}

/*
 * @routine 072A:666 RiseThenBecomeKind072A
 * @run 70:AE66
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 03's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind072A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE66, slot);
}

void abi_RiseThenBecomeKind072A(void)
{
    RiseThenBecomeKind072A(cpu.x);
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
void RunRevealObject088C(uint8_t slot)
{
    RunRevealObjectAt(0xBEA5, slot);
}

void abi_RunRevealObject088C(void)
{
    RunRevealObject088C(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject088C(uint8_t slot)
{
    StartRevealObjectAt(0xBEBD, slot);
}

void abi_StartRevealObject088C(void)
{
    StartRevealObject088C(cpu.x);
}

/*
 * @routine 088C:6FA WaitRevealCondition088C
 * @run 70:BEFA
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 04's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition088C(uint8_t slot)
{
    WaitRevealConditionAt(0xBEFA, 0xA855, slot);
}

void abi_WaitRevealCondition088C(void)
{
    WaitRevealCondition088C(cpu.x);
}

/*
 * @routine 088C:739 TestRevealCondition088C
 * @run 70:BF39
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 04's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition088C(uint8_t slot)
{
    return TestRevealConditionAt(0xBF39, slot);
}

void abi_TestRevealCondition088C(void)
{
    abi_flag(P_C, TestRevealCondition088C(cpu.x));
}

/*
 * @routine 088C:755 RevealWhenPlayerState2088C
 * @run 70:BF55
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 04's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2088C(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2088C(void)
{
    abi_flag(P_C, RevealWhenPlayerState2088C(cpu.x));
}

/*
 * @routine 088C:76F RevealWhenPlayerFrame47088C
 * @run 70:BF6F
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 04's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47088C(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47088C(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47088C(cpu.x));
}

/*
 * @routine 088C:787 RevealWhenPlayerState0088C
 * @run 70:BF87
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 04's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0088C(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0088C(void)
{
    abi_flag(P_C, RevealWhenPlayerState0088C(cpu.x));
}

/*
 * @routine 088C:79D RiseThenBecomeKind088C
 * @run 70:BF9D
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 04's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind088C(uint8_t slot)
{
    RiseThenBecomeKindAt(0xBF9D, slot);
}

void abi_RiseThenBecomeKind088C(void)
{
    RiseThenBecomeKind088C(cpu.x);
}

/*
 * @routine 0BFA:710 RunRevealObject0BFA
 * @run 70:AF10
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject0BFA(uint8_t slot)
{
    RunRevealObjectAt(0xAF10, slot);
}

void abi_RunRevealObject0BFA(void)
{
    RunRevealObject0BFA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject0BFA(uint8_t slot)
{
    StartRevealObjectAt(0xAF28, slot);
}

void abi_StartRevealObject0BFA(void)
{
    StartRevealObject0BFA(cpu.x);
}

/*
 * @routine 0BFA:765 WaitRevealCondition0BFA
 * @run 70:AF65
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 07's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition0BFA(uint8_t slot)
{
    WaitRevealConditionAt(0xAF65, 0xA855, slot);
}

void abi_WaitRevealCondition0BFA(void)
{
    WaitRevealCondition0BFA(cpu.x);
}

/*
 * @routine 0BFA:7A4 TestRevealCondition0BFA
 * @run 70:AFA4
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition0BFA(uint8_t slot)
{
    return TestRevealConditionAt(0xAFA4, slot);
}

void abi_TestRevealCondition0BFA(void)
{
    abi_flag(P_C, TestRevealCondition0BFA(cpu.x));
}

/*
 * @routine 0BFA:7C0 RevealWhenPlayerState20BFA
 * @run 70:AFC0
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 07's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState20BFA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState20BFA(void)
{
    abi_flag(P_C, RevealWhenPlayerState20BFA(cpu.x));
}

/*
 * @routine 0BFA:7DA RevealWhenPlayerFrame470BFA
 * @run 70:AFDA
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 07's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame470BFA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame470BFA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame470BFA(cpu.x));
}

/*
 * @routine 0BFA:7F2 RevealWhenPlayerState00BFA
 * @run 70:AFF2
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 07's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2. Its
 * last SEC and RTS are ReturnCarrySet0BFB, which it runs into.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState00BFA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState00BFA(void)
{
    abi_flag(P_C, RevealWhenPlayerState00BFA(cpu.x));
}

/*
 * @routine 0BFB:008 RiseThenBecomeKind0BFA
 * @run 70:B008
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 07's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind0BFA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB008, slot);
}

void abi_RiseThenBecomeKind0BFA(void)
{
    RiseThenBecomeKind0BFA(cpu.x);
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
void RunRevealObject0CAA(uint8_t slot)
{
    RunRevealObjectAt(0xAD76, slot);
}

void abi_RunRevealObject0CAA(void)
{
    RunRevealObject0CAA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject0CAA(uint8_t slot)
{
    StartRevealObjectAt(0xAD8E, slot);
}

void abi_StartRevealObject0CAA(void)
{
    StartRevealObject0CAA(cpu.x);
}

/*
 * @routine 0CAA:5CB WaitRevealCondition0CAA
 * @run 70:ADCB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 07's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition0CAA(uint8_t slot)
{
    WaitRevealConditionAt(0xADCB, 0xA855, slot);
}

void abi_WaitRevealCondition0CAA(void)
{
    WaitRevealCondition0CAA(cpu.x);
}

/*
 * @routine 0CAA:60A TestRevealCondition0CAA
 * @run 70:AE0A
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 07's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition0CAA(uint8_t slot)
{
    return TestRevealConditionAt(0xAE0A, slot);
}

void abi_TestRevealCondition0CAA(void)
{
    abi_flag(P_C, TestRevealCondition0CAA(cpu.x));
}

/*
 * @routine 0CAA:626 RevealWhenPlayerState20CAA
 * @run 70:AE26
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 07's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState20CAA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState20CAA(void)
{
    abi_flag(P_C, RevealWhenPlayerState20CAA(cpu.x));
}

/*
 * @routine 0CAA:640 RevealWhenPlayerFrame470CAA
 * @run 70:AE40
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 07's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame470CAA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame470CAA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame470CAA(cpu.x));
}

/*
 * @routine 0CAA:658 RevealWhenPlayerState00CAA
 * @run 70:AE58
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 07's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState00CAA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState00CAA(void)
{
    abi_flag(P_C, RevealWhenPlayerState00CAA(cpu.x));
}

/*
 * @routine 0CAA:66E RiseThenBecomeKind0CAA
 * @run 70:AE6E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 07's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind0CAA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE6E, slot);
}

void abi_RiseThenBecomeKind0CAA(void)
{
    RiseThenBecomeKind0CAA(cpu.x);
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
void RunRevealObject0F6A(uint8_t slot)
{
    RunRevealObjectAt(0xAC96, slot);
}

void abi_RunRevealObject0F6A(void)
{
    RunRevealObject0F6A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject0F6A(uint8_t slot)
{
    StartRevealObjectAt(0xACAE, slot);
}

void abi_StartRevealObject0F6A(void)
{
    StartRevealObject0F6A(cpu.x);
}

/*
 * @routine 0F6A:4EB WaitRevealCondition0F6A
 * @run 70:ACEB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 09's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition0F6A(uint8_t slot)
{
    WaitRevealConditionAt(0xACEB, 0xA855, slot);
}

void abi_WaitRevealCondition0F6A(void)
{
    WaitRevealCondition0F6A(cpu.x);
}

/*
 * @routine 0F6A:52A TestRevealCondition0F6A
 * @run 70:AD2A
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 09's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition0F6A(uint8_t slot)
{
    return TestRevealConditionAt(0xAD2A, slot);
}

void abi_TestRevealCondition0F6A(void)
{
    abi_flag(P_C, TestRevealCondition0F6A(cpu.x));
}

/*
 * @routine 0F6A:546 RevealWhenPlayerState20F6A
 * @run 70:AD46
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 09's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState20F6A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState20F6A(void)
{
    abi_flag(P_C, RevealWhenPlayerState20F6A(cpu.x));
}

/*
 * @routine 0F6A:560 RevealWhenPlayerFrame470F6A
 * @run 70:AD60
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 09's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame470F6A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame470F6A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame470F6A(cpu.x));
}

/*
 * @routine 0F6A:578 RevealWhenPlayerState00F6A
 * @run 70:AD78
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 09's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState00F6A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState00F6A(void)
{
    abi_flag(P_C, RevealWhenPlayerState00F6A(cpu.x));
}

/*
 * @routine 0F6A:58E RiseThenBecomeKind0F6A
 * @run 70:AD8E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 09's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind0F6A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAD8E, slot);
}

void abi_RiseThenBecomeKind0F6A(void)
{
    RiseThenBecomeKind0F6A(cpu.x);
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
void RunRevealObject10CA(uint8_t slot)
{
    RunRevealObjectAt(0xADCD, slot);
}

void abi_RunRevealObject10CA(void)
{
    RunRevealObject10CA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject10CA(uint8_t slot)
{
    StartRevealObjectAt(0xADE5, slot);
}

void abi_StartRevealObject10CA(void)
{
    StartRevealObject10CA(cpu.x);
}

/*
 * @routine 10CA:622 WaitRevealCondition10CA
 * @run 70:AE22
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 0A's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition10CA(uint8_t slot)
{
    WaitRevealConditionAt(0xAE22, 0xA855, slot);
}

void abi_WaitRevealCondition10CA(void)
{
    WaitRevealCondition10CA(cpu.x);
}

/*
 * @routine 10CA:661 TestRevealCondition10CA
 * @run 70:AE61
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 0A's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition10CA(uint8_t slot)
{
    return TestRevealConditionAt(0xAE61, slot);
}

void abi_TestRevealCondition10CA(void)
{
    abi_flag(P_C, TestRevealCondition10CA(cpu.x));
}

/*
 * @routine 10CA:67D RevealWhenPlayerState210CA
 * @run 70:AE7D
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0A's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState210CA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState210CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState210CA(cpu.x));
}

/*
 * @routine 10CA:697 RevealWhenPlayerFrame4710CA
 * @run 70:AE97
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 0A's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame4710CA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame4710CA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame4710CA(cpu.x));
}

/*
 * @routine 10CA:6AF RevealWhenPlayerState010CA
 * @run 70:AEAF
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0A's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState010CA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState010CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState010CA(cpu.x));
}

/*
 * @routine 10CA:6C5 RiseThenBecomeKind10CA
 * @run 70:AEC5
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0A's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind10CA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAEC5, slot);
}

void abi_RiseThenBecomeKind10CA(void)
{
    RiseThenBecomeKind10CA(cpu.x);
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
void RunRevealObject123B(uint8_t slot)
{
    RunRevealObjectAt(0xB070, slot);
}

void abi_RunRevealObject123B(void)
{
    RunRevealObject123B(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject123B(uint8_t slot)
{
    StartRevealObjectAt(0xB088, slot);
}

void abi_StartRevealObject123B(void)
{
    StartRevealObject123B(cpu.x);
}

/*
 * @routine 123B:0C5 WaitRevealCondition123B
 * @run 74:B0C5
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition123B(uint8_t slot)
{
    WaitRevealConditionAt(0xB0C5, 0xA959, slot);
}

void abi_WaitRevealCondition123B(void)
{
    WaitRevealCondition123B(cpu.x);
}

/*
 * @routine 123B:104 TestRevealCondition123B
 * @run 74:B104
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition123B(uint8_t slot)
{
    return TestRevealConditionAt(0xB104, slot);
}

void abi_TestRevealCondition123B(void)
{
    abi_flag(P_C, TestRevealCondition123B(cpu.x));
}

/*
 * @routine 123B:120 RevealWhenPlayerState2123B
 * @run 74:B120
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2123B(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2123B(void)
{
    abi_flag(P_C, RevealWhenPlayerState2123B(cpu.x));
}

/*
 * @routine 123B:13A RevealWhenPlayerFrame47123B
 * @run 74:B13A
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47123B(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47123B(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47123B(cpu.x));
}

/*
 * @routine 123B:152 RevealWhenPlayerState0123B
 * @run 74:B152
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0123B(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0123B(void)
{
    abi_flag(P_C, RevealWhenPlayerState0123B(cpu.x));
}

/*
 * @routine 123B:168 RiseThenBecomeKind123B
 * @run 74:B168
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind123B(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB168, slot);
}

void abi_RiseThenBecomeKind123B(void)
{
    RiseThenBecomeKind123B(cpu.x);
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
void RunRevealObject143A(uint8_t slot)
{
    RunRevealObjectAt(0xAD63, slot);
}

void abi_RunRevealObject143A(void)
{
    RunRevealObject143A(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject143A(uint8_t slot)
{
    StartRevealObjectAt(0xAD7B, slot);
}

void abi_StartRevealObject143A(void)
{
    StartRevealObject143A(cpu.x);
}

/*
 * @routine 143A:5B8 WaitRevealCondition143A
 * @run 74:ADB8
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition143A(uint8_t slot)
{
    WaitRevealConditionAt(0xADB8, 0xA959, slot);
}

void abi_WaitRevealCondition143A(void)
{
    WaitRevealCondition143A(cpu.x);
}

/*
 * @routine 143A:5F7 TestRevealCondition143A
 * @run 74:ADF7
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition143A(uint8_t slot)
{
    return TestRevealConditionAt(0xADF7, slot);
}

void abi_TestRevealCondition143A(void)
{
    abi_flag(P_C, TestRevealCondition143A(cpu.x));
}

/*
 * @routine 143A:613 RevealWhenPlayerState2143A
 * @run 74:AE13
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState2143A(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState2143A(void)
{
    abi_flag(P_C, RevealWhenPlayerState2143A(cpu.x));
}

/*
 * @routine 143A:62D RevealWhenPlayerFrame47143A
 * @run 74:AE2D
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame47143A(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame47143A(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame47143A(cpu.x));
}

/*
 * @routine 143A:645 RevealWhenPlayerState0143A
 * @run 74:AE45
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState0143A(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState0143A(void)
{
    abi_flag(P_C, RevealWhenPlayerState0143A(cpu.x));
}

/*
 * @routine 143A:65B RiseThenBecomeKind143A
 * @run 74:AE5B
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind143A(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE5B, slot);
}

void abi_RiseThenBecomeKind143A(void)
{
    RiseThenBecomeKind143A(cpu.x);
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
void RunRevealObject16CA(uint8_t slot)
{
    RunRevealObjectAt(0xAD56, slot);
}

void abi_RunRevealObject16CA(void)
{
    RunRevealObject16CA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject16CA(uint8_t slot)
{
    StartRevealObjectAt(0xAD6E, slot);
}

void abi_StartRevealObject16CA(void)
{
    StartRevealObject16CA(cpu.x);
}

/*
 * @routine 16CA:5AB WaitRevealCondition16CA
 * @run 70:ADAB
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Secret stage 0E's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition16CA(uint8_t slot)
{
    WaitRevealConditionAt(0xADAB, 0xA855, slot);
}

void abi_WaitRevealCondition16CA(void)
{
    WaitRevealCondition16CA(cpu.x);
}

/*
 * @routine 16CA:5EA TestRevealCondition16CA
 * @run 70:ADEA
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Secret stage 0E's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition16CA(uint8_t slot)
{
    return TestRevealConditionAt(0xADEA, slot);
}

void abi_TestRevealCondition16CA(void)
{
    abi_flag(P_C, TestRevealCondition16CA(cpu.x));
}

/*
 * @routine 16CA:606 RevealWhenPlayerState216CA
 * @run 70:AE06
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0E's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState216CA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState216CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState216CA(cpu.x));
}

/*
 * @routine 16CA:620 RevealWhenPlayerFrame4716CA
 * @run 70:AE20
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Secret stage 0E's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame4716CA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame4716CA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame4716CA(cpu.x));
}

/*
 * @routine 16CA:638 RevealWhenPlayerState016CA
 * @run 70:AE38
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Secret stage 0E's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState016CA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState016CA(void)
{
    abi_flag(P_C, RevealWhenPlayerState016CA(cpu.x));
}

/*
 * @routine 16CA:64E RiseThenBecomeKind16CA
 * @run 70:AE4E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0E's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind16CA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE4E, slot);
}

void abi_RiseThenBecomeKind16CA(void)
{
    RiseThenBecomeKind16CA(cpu.x);
}

/*
 * @routine 18DA:55E RunRevealObject18DA
 * @run 70:AD5E
 * WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 10's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
 */
void RunRevealObject18DA(uint8_t slot)
{
    RunRevealObjectAt(0xAD5E, slot);
}

void abi_RunRevealObject18DA(void)
{
    RunRevealObject18DA(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject18DA(uint8_t slot)
{
    StartRevealObjectAt(0xAD76, slot);
}

void abi_StartRevealObject18DA(void)
{
    StartRevealObject18DA(cpu.x);
}

/*
 * @routine 18DA:5B3 WaitRevealCondition18DA
 * @run 70:ADB3
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (Stage 10's overlay.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition18DA(uint8_t slot)
{
    WaitRevealConditionAt(0xADB3, 0xA855, slot);
}

void abi_WaitRevealCondition18DA(void)
{
    WaitRevealCondition18DA(cpu.x);
}

/*
 * @routine 18DA:5F2 TestRevealCondition18DA
 * @run 70:ADF2
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (Stage 10's overlay.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition18DA(uint8_t slot)
{
    return TestRevealConditionAt(0xADF2, slot);
}

void abi_TestRevealCondition18DA(void)
{
    abi_flag(P_C, TestRevealCondition18DA(cpu.x));
}

/*
 * @routine 18DA:60E RevealWhenPlayerState218DA
 * @run 70:AE0E
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 10's overlay.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState218DA(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState218DA(void)
{
    abi_flag(P_C, RevealWhenPlayerState218DA(cpu.x));
}

/*
 * @routine 18DA:628 RevealWhenPlayerFrame4718DA
 * @run 70:AE28
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (Stage 10's overlay.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame4718DA(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame4718DA(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame4718DA(cpu.x));
}

/*
 * @routine 18DA:640 RevealWhenPlayerState018DA
 * @run 70:AE40
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (Stage 10's overlay.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState018DA(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState018DA(void)
{
    abi_flag(P_C, RevealWhenPlayerState018DA(cpu.x));
}

/*
 * @routine 18DA:656 RiseThenBecomeKind18DA
 * @run 70:AE56
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 10's overlay.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind18DA(uint8_t slot)
{
    RiseThenBecomeKindAt(0xAE56, slot);
}

void abi_RiseThenBecomeKind18DA(void)
{
    RiseThenBecomeKind18DA(cpu.x);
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
void RunRevealObject1A3B(uint8_t slot)
{
    RunRevealObjectAt(0xB758, slot);
}

void abi_RunRevealObject1A3B(void)
{
    RunRevealObject1A3B(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject1A3B(uint8_t slot)
{
    StartRevealObjectAt(0xB770, slot);
}

void abi_StartRevealObject1A3B(void)
{
    StartRevealObject1A3B(cpu.x);
}

/*
 * @routine 1A3B:7AD WaitRevealCondition1A3B
 * @run 74:B7AD
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place (CopyObjectPlaceBack), starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on.
 * The hit is cleared every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlaceBack.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition1A3B(uint8_t slot)
{
    WaitRevealConditionBackAt(0xB7AD, 0xA959, slot);
}

void abi_WaitRevealCondition1A3B(void)
{
    WaitRevealCondition1A3B(cpu.x);
}

/*
 * @routine 1A3B:7EA TestRevealCondition1A3B
 * @run 74:B7EA
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition1A3B(uint8_t slot)
{
    return TestRevealConditionAt(0xB7EA, slot);
}

void abi_TestRevealCondition1A3B(void)
{
    abi_flag(P_C, TestRevealCondition1A3B(cpu.x));
}

/*
 * @routine 1A3C:006 RevealWhenPlayerState21A3B
 * @run 74:B806
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState21A3B(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState21A3B(void)
{
    abi_flag(P_C, RevealWhenPlayerState21A3B(cpu.x));
}

/*
 * @routine 1A3C:020 RevealWhenPlayerFrame471A3B
 * @run 74:B820
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame471A3B(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame471A3B(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame471A3B(cpu.x));
}

/*
 * @routine 1A3C:038 RevealWhenPlayerState01A3B
 * @run 74:B838
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState01A3B(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState01A3B(void)
{
    abi_flag(P_C, RevealWhenPlayerState01A3B(cpu.x));
}

/*
 * @routine 1A3C:04E RiseThenBecomeKind1A3B
 * @run 74:B84E
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind1A3B(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB84E, slot);
}

void abi_RiseThenBecomeKind1A3B(void)
{
    RiseThenBecomeKind1A3B(cpu.x);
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
void RunRevealObject1CFB(uint8_t slot)
{
    RunRevealObjectAt(0xB028, slot);
}

void abi_RunRevealObject1CFB(void)
{
    RunRevealObject1CFB(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void StartRevealObject1CFB(uint8_t slot)
{
    StartRevealObjectAt(0xB040, slot);
}

void abi_StartRevealObject1CFB(void)
{
    StartRevealObject1CFB(cpu.x);
}

/*
 * @routine 1CFB:07D WaitRevealCondition1CFB
 * @run 74:B07D
 * WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
 * sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
 * place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
 * every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void WaitRevealCondition1CFB(uint8_t slot)
{
    WaitRevealConditionAt(0xB07D, 0xA959, slot);
}

void abi_WaitRevealCondition1CFB(void)
{
    WaitRevealCondition1CFB(cpu.x);
}

/*
 * @routine 1CFB:0BC TestRevealCondition1CFB
 * @run 74:B0BC
 * WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
 * once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
 */
bool TestRevealCondition1CFB(uint8_t slot)
{
    return TestRevealConditionAt(0xB0BC, slot);
}

void abi_TestRevealCondition1CFB(void)
{
    abi_flag(P_C, TestRevealCondition1CFB(cpu.x));
}

/*
 * @routine 1CFB:0D8 RevealWhenPlayerState21CFB
 * @run 74:B0D8
 * WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState21CFB(uint8_t slot)
{
    return RevealWhenPlayerState2At(slot);
}

void abi_RevealWhenPlayerState21CFB(void)
{
    abi_flag(P_C, RevealWhenPlayerState21CFB(cpu.x));
}

/*
 * @routine 1CFB:0F2 RevealWhenPlayerFrame471CFB
 * @run 74:B0F2
 * WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
 * frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerFrame471CFB(uint8_t slot)
{
    return RevealWhenPlayerFrame47At(slot);
}

void abi_RevealWhenPlayerFrame471CFB(void)
{
    abi_flag(P_C, RevealWhenPlayerFrame471CFB(cpu.x));
}

/*
 * @routine 1CFB:10A RevealWhenPlayerState01CFB
 * @run 74:B10A
 * WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
 * state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
 * HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
 * WAITS: no.
 * Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
 * C only. Nothing is known to reach it.
 */
bool RevealWhenPlayerState01CFB(uint8_t slot)
{
    return RevealWhenPlayerState0At(slot);
}

void abi_RevealWhenPlayerState01CFB(void)
{
    abi_flag(P_C, RevealWhenPlayerState01CFB(cpu.x));
}

/*
 * @routine 1CFB:120 RiseThenBecomeKind1CFB
 * @run 74:B120
 * WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
 * state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
 * its bank is that of the loaded copy at 12EA.)
 * HOW: ApplyVelocityY, DEC, StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
 */
void RiseThenBecomeKind1CFB(uint8_t slot)
{
    RiseThenBecomeKindAt(0xB120, slot);
}

void abi_RiseThenBecomeKind1CFB(void)
{
    RiseThenBecomeKind1CFB(cpu.x);
}
