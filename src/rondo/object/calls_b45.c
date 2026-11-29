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
#include "calls_b45.h"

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

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    lda(number);
    cpu.x = at_slot;
    abi_nz(at_slot);
    jsr_push(ret);
    script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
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

/* LDA, ASL, TAY: a word index from an object column. */
static void word_index(uint8_t value)
{
    abi_flag(P_C, (value & 0x80) != 0);
    lda((uint8_t)(value << 1));
    cpu.y = cpu.a;
}

#include "ops6280.h"
#include "calls_b37.h"
#include "calls_b43.h"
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

/* Byte `at` + Y of a table to a column. */
static void from_(uint16_t column, uint8_t slot, uint16_t at)
{
    lda(rd8((uint16_t)(at + cpu.y)));
    WR8_IDX(column, slot, cpu.a);
}

static void asl_(void)
{
    abi_flag(P_C, (cpu.a & 0x80) != 0);
    lda((uint8_t)(cpu.a << 1));
}

static void lsr_(void)
{
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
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

/* The state's handler from the word table at `table`, through zTemp00-zTemp01. */
static void run_by_a_(uint16_t table)
{
    word_index(cpu.a);
    lda(rd8((uint16_t)(table + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(table + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

static void probe_(uint8_t slot, uint8_t height, uint8_t request, uint16_t ret)
{
    lda(height);
    WR8(ZP->product.mid, cpu.a);
    lda(request);
    jsr_push(ret);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
}

/* INC and DEC of a byte of the overlay. */
static uint8_t INC8_AT(uint16_t at)
{
    uint8_t v = (uint8_t)(rd8(at) + 1);

    wr8(at, v);
    return v;
}

static uint8_t DEC8_AT(uint16_t at)
{
    uint8_t v = (uint8_t)(rd8(at) - 1);

    wr8(at, v);
    return v;
}

void abi_ScreenTileAddress0ECB(void);
void abi_ColumnStep0ECB(void);
void abi_ColumnStepB0ECB(void);
void abi_ColumnUp0ECB(void);
void abi_ColumnDown0ECB(void);
void abi_ColumnDownB0ECB(void);
void abi_ColumnUpB0ECB(void);
void abi_ColumnPoint0ECB(void);
void abi_ColumnPointB0ECB(void);

static void zero_speeds_(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

/* A twin of the two column drivers: from the object's place across the player's, bumps of the counters at `table`. */
static void ripple_(uint8_t slot, uint16_t table, uint8_t half, uint8_t width, uint8_t columns)
{
    lda(rd8(0x3BC3));
    lda((uint8_t)(cpu.a | rd8(0x3BC4)));
    lda((uint8_t)(cpu.a | rd8(0x3BC5)));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->y_lo[0]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    lda(RD8(OBJ->y_hi[0]));
    lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[slot])));
    lda((uint8_t)(cpu.a | RD8(OBJ->x_hi[slot])));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->x_lo[0]));
    add_a((uint8_t)~RD8(OBJ->x_lo[slot]), true);
    add_a(half, false);
    cmp(cpu.a, width);
    if (cpu.a >= width) {
        return;
    }
    lsr_();
    lsr_();
    lsr_();
    cpu.x = cpu.a;
    abi_nz(cpu.x);
    abi_nz(INC8_AT((uint16_t)(table + cpu.x)));
    abi_nz(INC8(OBJ->y_lo[0]));
    abi_nz(INC8(OBJ->y_lo[0]));
    cpu.x = (uint8_t)(cpu.x - 1);
    abi_nz(cpu.x);
    if ((cpu.p & P_N) == 0) {
        abi_nz(INC8_AT((uint16_t)(table + cpu.x)));
    }
    cpu.x = (uint8_t)(cpu.x + 1);
    cpu.x = (uint8_t)(cpu.x + 1);
    cmp(cpu.x, columns);
    if (cpu.x >= columns) {
        return;
    }
    abi_nz(INC8_AT((uint16_t)(table + cpu.x)));
    cpu.x = (uint8_t)(cpu.x + 1);
    cmp(cpu.x, columns);
    if (cpu.x >= columns) {
        return;
    }
    abi_nz(INC8_AT((uint16_t)(table + cpu.x)));
}

/* The point of column X from the object in zRichterObject by four byte tables, into zTemp00-03. */
static void column_point_(uint16_t x_lo, uint16_t x_hi, uint16_t y_lo, uint16_t y_hi)
{
    ldy(rd8(zRichterObject));
    lda(RD8(OBJ->x_lo[cpu.y]));
    add_a(rd8((uint16_t)(x_lo + cpu.x)), false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[cpu.y]));
    add_a(rd8((uint16_t)(x_hi + cpu.x)), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->y_lo[cpu.y]));
    add_a(rd8((uint16_t)(y_lo + cpu.x)), false);
    WR8(ZP->temp02, cpu.a);
    lda(RD8(OBJ->y_hi[cpu.y]));
    add_a(rd8((uint16_t)(y_hi + cpu.x)), (cpu.p & P_C) != 0);
    WR8(ZP->temp03, cpu.a);
}

/* One column's cell: its point, the tile address there, and on to the routine at $D595 with the word in zTemp00. */
static void draw_column_(void (*point)(void), uint16_t ret, uint16_t words)
{
    jsr_push(ret);
    point();
    jsr_pop();
    jsr_push((uint16_t)(ret + 3));
    abi_ScreenTileAddress0ECB();
    jsr_pop();
    lda(cpu.x);
    asl_();
    tay_();
    lda(rd8((uint16_t)(words + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(words + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(0xD595);
}

/* A column's counter pair: draws raised while its bumps last, then lowered after 8 counts. */
static void column_step_(uint16_t bumps, uint16_t raised, uint16_t timer, void (*up)(void), uint16_t up_ret,
                         void (*down)(void), uint16_t down_ret)
{
    lda(rd8((uint16_t)(raised + cpu.x)));
    if (cpu.a == 0) {
        lda(rd8((uint16_t)(bumps + cpu.x)));
        if (cpu.a == 0) {
            return;
        }
        jsr_push(up_ret);
        up();
        jsr_pop();
        lda(0x08);
        wr8((uint16_t)(timer + cpu.x), cpu.a);
        abi_nz(INC8_AT((uint16_t)(raised + cpu.x)));
        return;
    }
    lda(rd8((uint16_t)(bumps + cpu.x)));
    if (cpu.a != 0) {
        return;
    }
    abi_nz(DEC8_AT((uint16_t)(timer + cpu.x)));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    jsr_push(down_ret);
    down();
    jsr_pop();
    wr8((uint16_t)(raised + cpu.x), 0);
}

static void columns_(void (*step)(void), uint16_t ret, uint16_t bumps, uint8_t count)
{
    cpu.x = 0;
    abi_nz(0);
    do {
        jsr_push(ret);
        step();
        jsr_pop();
        wr8((uint16_t)(bumps + cpu.x), 0);
        cpu.x = (uint8_t)(cpu.x + 1);
        cmp(cpu.x, count);
    } while (cpu.x != count);
}

/* A fresh random delay of at least 192 counts. */
static void random_delay13FD_(uint8_t slot)
{
    jsr_push(0xC46D);
    random_exit_shim(NextRandom());
    jsr_pop();
    lda((uint8_t)(cpu.a | 0xC0));
    WR8(OBJ->work_d[slot], cpu.a);
}

/* A tail JMP to LoadObjectRecord's vector. */
static void load_record_tail_(uint8_t slot)
{
    uint8_t nz, last;
    bool carry;

    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
}

/*
 * @routine 0ECB:400 OnToD409_0ECB
 * @run 74:D400
 * @stop D403
 * WHAT IT DOES: A jump on to the code at $D409.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void OnToD409_0ECB(void)
{
    run_routine(0xD409);
}

void abi_OnToD409_0ECB(void)
{
    OnToD409_0ECB();
}

/*
 * @routine 0ECB:406 OnToD987_0ECB
 * @run 74:D406
 * @stop D409
 * WHAT IT DOES: A jump on to the code at $D987.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void OnToD987_0ECB(void)
{
    run_routine(0xD987);
}

void abi_OnToD987_0ECB(void)
{
    OnToD987_0ECB();
}

/*
 * @routine 0ECB:429 RippleUnderPlayer0ECB
 * @run 74:D429
 * @stop D477
 * WHAT IT DOES: The player standing on the 23 columns bumps the counters of those under it and sinks 2 dots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RippleUnderPlayer0ECB(uint8_t slot)
{
    ripple_(slot, 0xD8F7, 0x58, 0xB8, 0x17);
}

void abi_RippleUnderPlayer0ECB(void)
{
    RippleUnderPlayer0ECB(cpu.x);
}

/*
 * @routine 0ECB:6DA RippleUnderPlayerB0ECB
 * @run 74:D6DA
 * @stop D728
 * WHAT IT DOES: The player standing on the 20 columns bumps the counters of those under it and sinks 2 dots.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RippleUnderPlayerB0ECB(uint8_t slot)
{
    ripple_(slot, 0xD93F, 0x4C, 0x98, 0x14);
}

void abi_RippleUnderPlayerB0ECB(void)
{
    RippleUnderPlayerB0ECB(cpu.x);
}

/*
 * @routine 0ECB:477 StepColumns0ECB
 * @run 74:D477
 * @stop D484
 * WHAT IT DOES: ColumnStep0ECB for each of the 23 columns, clearing its bumps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void StepColumns0ECB(void)
{
    columns_(abi_ColumnStep0ECB, 0xD47B, 0xD8F7, 0x17);
}

void abi_StepColumns0ECB(void)
{
    StepColumns0ECB();
}

/*
 * @routine 0ECB:728 StepColumnsB0ECB
 * @run 74:D728
 * @stop D735
 * WHAT IT DOES: ColumnStepB0ECB for each of the 20 columns, clearing its bumps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void StepColumnsB0ECB(void)
{
    columns_(abi_ColumnStepB0ECB, 0xD72C, 0xD93F, 0x14);
}

void abi_StepColumnsB0ECB(void)
{
    StepColumnsB0ECB();
}

/*
 * @routine 0ECB:484 ColumnStep0ECB
 * @run 74:D484
 * @stop D4AB
 * WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnStep0ECB(void)
{
    column_step_(0xD8F7, 0xD90F, 0xD927, abi_ColumnUp0ECB, 0xD491, abi_ColumnDown0ECB, 0xD4A7);
}

void abi_ColumnStep0ECB(void)
{
    ColumnStep0ECB();
}

/*
 * @routine 0ECB:735 ColumnStepB0ECB
 * @run 74:D735
 * @stop D75C
 * WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnStepB0ECB(void)
{
    column_step_(0xD93F, 0xD957, 0xD96F, abi_ColumnUpB0ECB, 0xD742, abi_ColumnDownB0ECB, 0xD758);
}

void abi_ColumnStepB0ECB(void)
{
    ColumnStepB0ECB();
}

/*
 * @routine 0ECB:4C1 ColumnUp0ECB
 * @run 74:D4C1
 * @stop D4D7
 * WHAT IT DOES: Column X's cell with the word of the table at $D5F6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnUp0ECB(void)
{
    draw_column_(abi_ColumnPoint0ECB, 0xD4C4, 0xD5F6);
}

void abi_ColumnUp0ECB(void)
{
    ColumnUp0ECB();
}

/*
 * @routine 0ECB:4AB ColumnDown0ECB
 * @run 74:D4AB
 * @stop D4C1
 * WHAT IT DOES: Column X's cell with the word of the table at $D5C8.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnDown0ECB(void)
{
    draw_column_(abi_ColumnPoint0ECB, 0xD4AE, 0xD5C8);
}

void abi_ColumnDown0ECB(void)
{
    ColumnDown0ECB();
}

/*
 * @routine 0ECB:772 ColumnUpB0ECB
 * @run 74:D772
 * @stop D788
 * WHAT IT DOES: Column X's cell with the word of the table at $D825.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnUpB0ECB(void)
{
    draw_column_(abi_ColumnPointB0ECB, 0xD775, 0xD825);
}

void abi_ColumnUpB0ECB(void)
{
    ColumnUpB0ECB();
}

/*
 * @routine 0ECB:75C ColumnDownB0ECB
 * @run 74:D75C
 * @stop D772
 * WHAT IT DOES: Column X's cell with the word of the table at $D7FD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnDownB0ECB(void)
{
    draw_column_(abi_ColumnPointB0ECB, 0xD75F, 0xD7FD);
}

void abi_ColumnDownB0ECB(void)
{
    ColumnDownB0ECB();
}

/*
 * @routine 0ECB:4D7 ColumnPoint0ECB
 * @run 74:D4D7
 * @stop D4FC
 * WHAT IT DOES: Column X's screen point from the object's place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnPoint0ECB(void)
{
    column_point_(0xD4FC, 0xD513, 0xD52A, 0xD541);
}

void abi_ColumnPoint0ECB(void)
{
    ColumnPoint0ECB();
}

/*
 * @routine 0ECB:788 ColumnPointB0ECB
 * @run 74:D788
 * @stop D7AD
 * WHAT IT DOES: Column X's screen point from the object's place.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ColumnPointB0ECB(void)
{
    column_point_(0xD7AD, 0xD7C1, 0xD7D5, 0xD7E9);
}

void abi_ColumnPointB0ECB(void)
{
    ColumnPointB0ECB();
}

/*
 * @routine 0EC0:023 StopAtWall0EC0
 * @run 71:D823
 * @stop D842
 * WHAT IT DOES: Without a floor ahead stops in state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StopAtWall0EC0(uint8_t slot)
{
    probe_(slot, 0x0A, 0x2B, 0xD82C);
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        return;
    }
    zero_speeds_(slot);
    state_(slot, 0x03);
}

void abi_StopAtWall0EC0(void)
{
    StopAtWall0EC0(cpu.x);
}

/*
 * @routine 0EC0:042 WalkUntilCount0EC0
 * @run 71:D842
 * @stop D869
 * WHAT IT DOES: Walks while the list plays; after OBJ_WORK_E, ChooseAfterWalk0EC0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkUntilCount0EC0(uint8_t slot)
{
    step_list(slot, 0xD81A, true, 0xD84D);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        ChooseAfterWalk0EC0(slot);
        return;
    }
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xD86A);
    from_(COL(OBJ->vx_lo), slot, 0xD869);
    jsr_push(0xD866);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    StopAtWall0EC0(slot);
}

void abi_WalkUntilCount0EC0(void)
{
    WalkUntilCount0EC0(cpu.x);
}

/*
 * @routine 0EC0:06D ChooseAfterWalk0EC0
 * @run 71:D86D
 * @stop D8C0
 * WHAT IT DOES: Faces the player and by chance goes to state 6, state 4 or leaps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChooseAfterWalk0EC0(uint8_t slot)
{
    jsr_push(0xD870);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8(OBJ->facing_left[slot], cpu.a);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    random_a(0xD87E);
    lsr_();
    lsr_();
    lsr_();
    lsr_();
    tay_();
    lda(rd8((uint16_t)(0xD8D2 + cpu.y)));
    if (cpu.a == 0) {
        state_(slot, 0x06);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        state_(slot, 0x04);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    put_(COL(OBJ->vy_hi), slot, 0xFE);
    put_(COL(OBJ->vy_lo), slot, 0x00);
    put_(COL(OBJ->hitbox_half_w), slot, 0x16);
    put_(COL(OBJ->hitbox_half_h), slot, 0x08);
    put_(COL(OBJ->frame), slot, 0x61);
    WR8(OBJ->work_k[slot], 0);
    state_(slot, 0x07);
    WR8(OBJ->substate[slot], 0);
    SpeedByFacing0EC0(slot);
}

void abi_ChooseAfterWalk0EC0(void)
{
    ChooseAfterWalk0EC0(cpu.x);
}

/*
 * @routine 0EC0:0C0 SpeedByFacing0EC0
 * @run 71:D8C0
 * @stop D8D2
 * WHAT IT DOES: Takes the X speed by the facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpeedByFacing0EC0(uint8_t slot)
{
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xD8E3);
    from_(COL(OBJ->vx_lo), slot, 0xD8E2);
}

void abi_SpeedByFacing0EC0(void)
{
    SpeedByFacing0EC0(cpu.x);
}

/*
 * @routine 0EC0:0E6 ListSpawnThenState4_0EC0
 * @run 71:D8E6
 * @stop D90E
 * WHAT IT DOES: Plays the list at $D90E; at its end starts a kind $41 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpawnThenState4_0EC0(uint8_t slot)
{
    step_list(slot, 0xD90E, true, 0xD8F1);
    if ((cpu.p & P_Z) != 0) {
        if (find_from30(0xD8F6)) {
            start_at_place(0x41, 0xD8FD);
            lda(RD8(OBJ->facing_left[slot]));
            WR8(OBJ->facing_left[cpu.y], cpu.a);
        }
        state_(slot, 0x04);
        WR8(OBJ->substate[slot], 0);
    }
    StopAtWall0EC0(slot);
}

void abi_ListSpawnThenState4_0EC0(void)
{
    ListSpawnThenState4_0EC0(cpu.x);
}

/*
 * @routine 0EC0:11B BounceThenSlide0EC0
 * @run 71:D91B
 * @stop D94A
 * WHAT IT DOES: Bounces twice on landing, then SlideToStop0EC0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BounceThenSlide0EC0(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        SlideToStop0EC0(slot);
        return;
    }
    lda(0x0C);
    jsr_push(0xD925);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    sub_(SpeedByFacing0EC0, slot, 0xD92A);
    lda(RD8(OBJ->work_k[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a >= 0x02) {
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    lda(RD8(OBJ->work_k[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xD94B);
    from_(COL(OBJ->vy_lo), slot, 0xD94A);
    abi_nz(INC8(OBJ->work_k[slot]));
}

void abi_BounceThenSlide0EC0(void)
{
    BounceThenSlide0EC0(cpu.x);
}

/*
 * @routine 0EC0:14E SlideToStop0EC0
 * @run 71:D94E
 * @stop D9B0
 * WHAT IT DOES: Slows by the facing; stops in state 3 at a wall, at 0 speed or off a ledge.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SlideToStop0EC0(uint8_t slot)
{
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    lda(RD8(OBJ->vx_lo[slot]));
    add_a(rd8((uint16_t)(0xD9B0 + cpu.y)), false);
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(RD8(OBJ->vx_hi[slot]));
    add_a(rd8((uint16_t)(0xD9B1 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda((uint8_t)(cpu.a | RD8(OBJ->vx_lo[slot])));
    if (cpu.a != 0) {
        lda(0x0C);
        jsr_push(0xD970);
        mover_exit_shim(MoveAndLand(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x02);
        jsr_pop();
        if ((cpu.p & P_C) == 0) {
            lda((uint8_t)(cpu.a & 0x01));
            if (cpu.a != 0) {
                return;
            }
            zero_speeds_(slot);
            state_(slot, 0x03);
            WR8(OBJ->substate[slot], 0);
            return;
        }
    }
    stop_here_(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    put_(COL(OBJ->vy_hi), slot, 0xFD);
    WR8(OBJ->vy_lo[slot], 0);
    put_(COL(OBJ->hitbox_half_w), slot, 0x0C);
    put_(COL(OBJ->hitbox_half_h), slot, 0x10);
    state_(slot, 0x03);
}

void abi_SlideToStop0EC0(void)
{
    SlideToStop0EC0(cpu.x);
}

/*
 * @routine 0F6B:6D4 SevenFromFrame2_0F6B
 * @run 70:B6D4
 * @stop B70A
 * WHAT IT DOES: After 128 counts at frame 2: sound $19 and seven kind $B1 pieces in slots $11-$17.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SevenFromFrame2_0F6B(uint8_t slot)
{
    jsr_push(0xB6D7);
    cpu.y = ListThenScatter0F6B(slot);
    jsr_pop();
    abi_nz(INC8(OBJ->work_e[slot]));
    lda(RD8(OBJ->work_e[slot]));
    if ((cpu.p & P_N) == 0) {
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a != 0x02) {
        return;
    }
    sound(0x19, 0xB6EB);
    WR8(ZP->temp00, 0);
    ldy(0x11);
    do {
        clear_slot_in_y(0xB6F2);
        start_at_place(0xB1, 0xB6F7);
        lda(RD8(ZP->temp00));
        WR8(OBJ->start_arg[cpu.y], cpu.a);
        abi_nz(INC8(ZP->temp00));
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x18);
    } while (cpu.y != 0x18);
    WR8(OBJ->frame[slot], 0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_SevenFromFrame2_0F6B(void)
{
    SevenFromFrame2_0F6B(cpu.x);
}

/*
 * @routine 10CC:29C SideOfLevelEnds10CC
 * @run 70:BA9C
 * @stop BAF9
 * WHAT IT DOES: OBJ_WORK_O the half and OBJ_WORK_N how near the object is to the level ends at screens 4 and 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SideOfLevelEnds10CC(uint8_t slot)
{
    lda(RD8(OBJ->x_lo[slot]));
    add_a(rd8(ScrollXLo), false);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->x_hi[slot]));
    add_a(rd8(ScrollXHiScreen), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    cmp(cpu.a, 0x05);
    if (cpu.a >= 0x05) {
        goto past;
    }
    cmp(cpu.a, 0x04);
    if (cpu.a < 0x04) {
        goto before;
    }
    lda(RD8(ZP->temp00));
    if ((cpu.p & P_N) != 0) {
        goto high_half;
    }
    WR8(OBJ->work_o[slot], 0);
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0x20);
    if (cpu.a >= 0x20) {
        goto none;
    }
    goto one;
before:
    WR8(OBJ->work_o[slot], 0);
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0xE0);
    if (cpu.a < 0xE0) {
        goto two;
    }
    goto one;
high_half:
    put_(COL(OBJ->work_o), slot, 0x01);
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0xE0);
    if (cpu.a < 0xE0) {
        goto none;
    }
    goto one;
past:
    put_(COL(OBJ->work_o), slot, 0x01);
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0x20);
    if (cpu.a >= 0x20) {
        goto two;
    }
    goto one;
none:
    WR8(OBJ->work_n[slot], 0);
    return;
one:
    put_(COL(OBJ->work_n), slot, 0x01);
    return;
two:
    put_(COL(OBJ->work_n), slot, 0x02);
}

void abi_SideOfLevelEnds10CC(void)
{
    SideOfLevelEnds10CC(cpu.x);
}

/*
 * @routine 10CC:35F TurnHop10CC
 * @run 70:BB5F
 * @stop BB87
 * WHAT IT DOES: Halves OBJ_WORK_F and hops by the facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnHop10CC(uint8_t slot)
{
    abi_flag(P_C, LSR8(OBJ->work_f[slot]));
    stop_here_(slot);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vx_lo), slot, 0xBB87);
    from_(COL(OBJ->vx_hi), slot, 0xBB88);
    put_(COL(OBJ->vy_hi), slot, 0xFE);
    put_(COL(OBJ->vy_lo), slot, 0x40);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_TurnHop10CC(void)
{
    TurnHop10CC(cpu.x);
}

/*
 * @routine 10CC:38F LandUnlessPast10CC
 * @run 70:BB8F
 * @stop BBBD
 * WHAT IT DOES: Past the level's end substate 4; else lands playing its list, then substate 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandUnlessPast10CC(uint8_t slot)
{
    sub_(SideOfLevelEnds10CC, slot, 0xBB92);
    lda(RD8(OBJ->work_n[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a == 0x02) {
        put_(COL(OBJ->substate), slot, 0x04);
        return;
    }
    step_list(slot, 0xBBBD, true, 0xBBAA);
    lda(0x04);
    jsr_push(0xBBAF);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    stop_here_(slot);
    put_(COL(OBJ->substate), slot, 0x01);
}

void abi_LandUnlessPast10CC(void)
{
    LandUnlessPast10CC(cpu.x);
}

/*
 * @routine 13ED:0CB ResetKernelWords13ED
 * @run 6B:80CB
 * @stop 80E8
 * WHAT IT DOES: With $35 set: clears the random words and counters and sets $7E-$7F to $C64B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void ResetKernelWords13ED(void)
{
    lda(rd8(zGameRunning));
    if (cpu.a == 0) {
        return;
    }
    wr8(zRandom0, 0);
    wr8(zRandom1, 0);
    wr8(zRandom2, 0);
    wr8(zRandom3, 0);
    wr8(zWaveCounter, 0);
    wr8(zFrameTick, 0);
    wr8(zDemoPadLast, 0);
    wr8(zDemoPadFrames, 0);
    lda(0x4B);
    wr8(zScriptPtr, cpu.a);
    lda(0xC6);
    wr8(zScriptPtrHi, cpu.a);
}

void abi_ResetKernelWords13ED(void)
{
    ResetKernelWords13ED();
}

/*
 * @routine 13FB:3DA LimitThenSink13FB
 * @run 70:B3DA
 * @stop B3FF
 * WHAT IT DOES: Holds the scroll limit; after OBJ_WORK_E sets raster effect $0B and sinks.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LimitThenSink13FB(uint8_t slot)
{
    lda(0x03);
    wr8(ScrollXMaxHi, cpu.a);
    lda(0x80);
    wr8(ScrollXMaxHi + 1, cpu.a);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        lda(0x0B);
        WR8(ZP->raster_effect, cpu.a);
        lda(0xBF);
        WR8(ZP->raster_arg, cpu.a);
        put_(COL(OBJ->vy_hi), slot, 0x01);
        put_(COL(OBJ->vy_lo), slot, 0x00);
        abi_nz(INC8(OBJ->substate[slot]));
    }
}

void abi_LimitThenSink13FB(void)
{
    LimitThenSink13FB(cpu.x);
}

/*
 * @routine 13FB:57D BySubstate13FB
 * @run 70:B57D
 * @stop B592
 * WHAT IT DOES: The substate's handler.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BySubstate13FB(uint8_t slot)
{
    WR8(OBJ->work_l[slot], 0);
    lda(RD8(OBJ->substate[slot]));
    run_by_a_(0xB592);
}

void abi_BySubstate13FB(void)
{
    BySubstate13FB(cpu.x);
}

/*
 * @routine 13FC:793 HideThenWait13FC
 * @run 70:BF93
 * @stop BFA5
 * WHAT IT DOES: Hit box off, OBJ_WORK_I 192, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HideThenWait13FC(uint8_t slot)
{
    WR8(OBJ->hitbox_on[slot], 0);
    stop_here_(slot);
    put_(COL(OBJ->work_i), slot, 0xC0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_HideThenWait13FC(void)
{
    HideThenWait13FC(cpu.x);
}

/*
 * @routine 13FD:458 TimedCry13FD
 * @run 71:C458
 * @stop C49A
 * WHAT IT DOES: Once loaded takes a random delay; as it runs out a script and sound $4F; every frame a list on channel 4 by the scroll.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TimedCry13FD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        abi_nz(INC8(OBJ->state[slot]));
        lda(rd8(zCharacter));
        if (cpu.a != 0) {
            jsr_push(0xC46D);
            random_exit_shim(NextRandom());
            jsr_pop();
        }
        lda((uint8_t)(cpu.a | 0xC0));
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    lda(RD8(ZP->field83));
    if (cpu.a == 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        if ((cpu.p & P_Z) != 0) {
            push8(cpu.x);
            script_at(0x89, 0x05, 0xC484);
            pull_x();
            sound(0x4F, 0xC48A);
            jsr_push(0xC48C);
            random_delay13FD_(slot);
            jsr_pop();
        }
    }
    lda(rd8(ScrollXLo));
    lsr_();
    lda((uint8_t)(cpu.a & 0x07));
    push8(cpu.x);
    cpu.x = 0x04;
    abi_nz(cpu.x);
    jsr_push(0xC498);
    list_channel_exit_shim(StartListChannelKind3(cpu.a, cpu.x));
    jsr_pop();
    pull_x();
}

void abi_TimedCry13FD(void)
{
    TimedCry13FD(cpu.x);
}

/*
 * @routine 16CB:7A3 ThenLaunch16CB
 * @run 70:B7A3
 * @stop B7C3
 * WHAT IT DOES: Runs $B82E; after OBJ_WORK_D launches and steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThenLaunch16CB(uint8_t slot)
{
    call_routine(0xB7A6, 0xB82E);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    put_(COL(OBJ->vx_hi), slot, 0x02);
    put_(COL(OBJ->vx_lo), slot, 0x00);
    put_(COL(OBJ->vy_hi), slot, 0xFD);
    put_(COL(OBJ->vy_lo), slot, 0xC0);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_ThenLaunch16CB(void)
{
    ThenLaunch16CB(cpu.x);
}

/*
 * @routine 18DB:3E8 RestartWithSlot18Step7_18DB
 * @run 70:B3E8
 * @stop B3F9
 * WHAT IT DOES: At step 7 of slot $18's list restarts.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RestartWithSlot18Step7_18DB(uint8_t slot)
{
    lda(RD8(OBJ->anim_step[0x18]));
    if (cpu.a == 0) {
        return;
    }
    cmp(cpu.a, 0x07);
    if (cpu.a != 0x07) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestartWithSlot18Step7_18DB(void)
{
    RestartWithSlot18Step7_18DB(cpu.x);
}

/*
 * @routine 18DC:0DF CountRoundsThenState6_18DC
 * @run 70:B8DF
 * @stop B900
 * WHAT IT DOES: Three rounds of substate 2, then state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountRoundsThenState6_18DC(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    abi_nz(INC8(OBJ->work_i[slot]));
    lda(RD8(OBJ->work_i[slot]));
    cmp(cpu.a, 0x03);
    if (cpu.a < 0x03) {
        put_(COL(OBJ->substate), slot, 0x02);
        return;
    }
    WR8(OBJ->work_j[slot], 0);
    state_(slot, 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountRoundsThenState6_18DC(void)
{
    CountRoundsThenState6_18DC(cpu.x);
}

/*
 * @routine 18DC:190 CountThenState6_18DC
 * @run 70:B990
 * @stop B9A1
 * WHAT IT DOES: After OBJ_WORK_E state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenState6_18DC(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->work_j[slot], 0);
    state_(slot, 0x06);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountThenState6_18DC(void)
{
    CountThenState6_18DC(cpu.x);
}

/*
 * @routine 18DC:20B CountThenHold18DC
 * @run 70:BA0B
 * @stop BA1C
 * WHAT IT DOES: After OBJ_WORK_E: no frame, 32 counts, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenHold18DC(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0);
    put_(COL(OBJ->work_e), slot, 0x20);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_CountThenHold18DC(void)
{
    CountThenHold18DC(cpu.x);
}
