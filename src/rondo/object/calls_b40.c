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
#include "calls_b40.h"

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

#include "ops6280.h"
#include "leaf_b2.h"
#include "leaf_b3.h"
#include "calls_b2.h"
#include "calls_b9.h"
#include "calls_b12.h"
#include "calls_b26.h"
#include "calls_b38.h"
#include "calls_b39.h"
#include "stage_enemies_l7.h"

/* PickWaterLevel on the registers (object/enemies_stage09_temp.c). */
void abi_PickWaterLevel(void);

/* A routine of the same overlay called by the JSR whose return address is ret - 1. */
static void sub_(void (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    to(slot);
    jsr_pop();
}

/* A call of a callee through its register wrapper. */
static void call_abi_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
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

static void tay_(void)
{
    cpu.y = cpu.a;
}

/* A step of the Y speed: 8.8 `add` to it. */
static void vy_add_(uint8_t slot, uint8_t add)
{
    lda(RD8(OBJ->vy_lo[slot]));
    add_a(add, false);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
}

static void state_(uint8_t slot, uint8_t state)
{
    put_(COL(OBJ->state), slot, state);
}

static void mirror_x_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    negate_exit_shim(NegateVelocityX(slot));
    jsr_pop();
}

static void angle_to_player_(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(AngleToPlayer(slot));
    jsr_pop();
}

static void turn_(uint16_t ret)
{
    TurnAngleResult turned;

    jsr_push(ret);
    turned = TurnAngleToward();
    turn_angle_exit_shim(turned);
    jsr_pop();
}

static void y_from_arg_(uint8_t base)
{
    cpu.a = cpu.x;
    add_a((uint8_t)~base, true);
}

static void sxy_(void)
{
    uint8_t t = cpu.x;

    cpu.x = cpu.y;
    cpu.y = t;
}

/* JSR to a vector for an angle: what it leaves on the registers. */
static void angle_(AngleExit (*to)(uint8_t), uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    angle_exit_shim(to(slot));
    jsr_pop();
}

static void stop_here_(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* The speed pair of `speeds` entry zHitSlot (as read) thrown to the piece in Y, moved once. */
static void throw_pair_(uint16_t speeds, uint16_t ret_move)
{
    lda(rd8(zHitSlot));
    asl_();
    cpu.x = cpu.a;
    lda(rd8((uint16_t)(speeds + cpu.x)));
    WR8(OBJ->vx_hi[cpu.y], cpu.a);
    lda(rd8((uint16_t)(speeds + 1 + cpu.x)));
    WR8(OBJ->vy_hi[cpu.y], cpu.a);
    sxy_();
    move(cpu.x, ret_move);
    sxy_();
}

/* A 8.8 step `d` (signed by the carry chain) of the word in OBJ_WORK_E:OBJ_WORK_F. */
static void word_add_(uint8_t slot, uint8_t lo, uint8_t hi, bool carry)
{
    lda(RD8(OBJ->work_f[slot]));
    add_a(lo, carry);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(hi, (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
}

/*
 * @routine 16CC:4F5 LoadByArgTables16CC
 * @run 70:BCF5
 * @stop BD2A
 * WHAT IT DOES: Loads, frame and speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadByArgTables16CC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        SpawnFallThenWait16CC(slot);
        return;
    }
    load_record(slot, 0xBCFD);
    put_(COL(OBJ->sprite_attr), slot, 0x10);
    ldy(RD8(OBJ->start_arg[slot]));
    from_(COL(OBJ->frame), slot, 0xBD2A);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_lo), slot, 0xBD30);
    from_(COL(OBJ->vx_hi), slot, 0xBD31);
    from_(COL(OBJ->vy_lo), slot, 0xBD32);
    from_(COL(OBJ->vy_hi), slot, 0xBD33);
}

void abi_LoadByArgTables16CC(void)
{
    LoadByArgTables16CC(cpu.x);
}

/*
 * @routine 16CC:548 SpawnFallThenWait16CC
 * @run 70:BD48
 * @stop BD83
 * WHAT IT DOES: With A the state: 1 falls to Y $BC spawning, then waits 64 spawning and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnFallThenWait16CC(uint8_t slot)
{
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        cpu.x = slot;
        call_abi_(abi_SpawnAtRandom16CC, 0xBD4E);
        vy_add_(slot, 0x18);
        move(slot, 0xBD62);
        lda(RD8(OBJ->y_lo[slot]));
        cmp(cpu.a, 0xBC);
        if (cpu.a >= 0xBC) {
            put_(COL(OBJ->y_lo), slot, 0xBC);
            put_(COL(OBJ->work_d), slot, 0x40);
            abi_nz(INC8(OBJ->state[slot]));
        }
        return;
    }
    cpu.x = slot;
    call_abi_(abi_SpawnAtRandom16CC, 0xBD7A);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
    }
}

void abi_SpawnFallThenWait16CC(void)
{
    SpawnFallThenWait16CC(cpu.x);
}

/*
 * @routine 10CD:23E LoadArcBySlot10CD
 * @run 71:C23E
 * @stop C275
 * WHAT IT DOES: Loads a first step and heading by slot; speed 3.0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadArcBySlot10CD(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        HomeArc10CD(slot);
        return;
    }
    load_record(slot, 0xC246);
    y_from_arg_(0x13);
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xC275);
    from_(COL(OBJ->vy_hi), slot, 0xC276);
    from_(COL(OBJ->work_d), slot, 0xC277);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xC267);
    }
    move(slot, 0xC26A);
    put_(COL(OBJ->work_e), slot, 0x03);
    put_(COL(OBJ->work_f), slot, 0x00);
}

void abi_LoadArcBySlot10CD(void)
{
    LoadArcBySlot10CD(cpu.x);
}

/*
 * @routine 10CD:28D HomeArc10CD
 * @run 71:C28D
 * @stop C314
 * WHAT IT DOES: Flies on its heading turning to the player, speeding up to 3.75 while on target, else slowing to 0.5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeArc10CD(uint8_t slot)
{
    step_list(slot, 0xC314, true, 0xC298);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC2A8);
    move(slot, 0xC2AB);
    angle_to_player_(slot, 0xC2AE);
    WR8(ZP->temp02, cpu.a);
    lda(0x04);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC2BC);
    lda((uint8_t)(cpu.a & 0xFC));
    WR8(OBJ->work_d[slot], cpu.a);
    add_a((uint8_t)~RD8(ZP->temp02), true);
    add_a(0x08, false);
    cmp(cpu.a, 0x10);
    if (cpu.a < 0x10) {
        lda(RD8(OBJ->work_e[slot]));
        cmp(cpu.a, 0x03);
        if (cpu.a >= 0x03) {
            lda(RD8(OBJ->work_f[slot]));
            cmp(cpu.a, 0xC0);
            if (cpu.a >= 0xC0) {
                put_(COL(OBJ->work_e), slot, 0x03);
                put_(COL(OBJ->work_f), slot, 0xC0);
                return;
            }
        }
        word_add_(slot, 0x10, 0x00, false);
        return;
    }
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->work_f[slot]));
        cmp(cpu.a, 0x50);
        if (cpu.a < 0x50) {
            return;
        }
    }
    word_add_(slot, (uint8_t)~0x10, (uint8_t)~0x00, true);
}

void abi_HomeArc10CD(void)
{
    HomeArc10CD(cpu.x);
}

/*
 * @routine 117D:097 WalkByList117D
 * @run 71:C097
 * @stop C0CF
 * WHAT IT DOES: Plays the list at $C0D1; on its steps walks by OBJ_WORK_E and probes ahead; at its end state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkByList117D(uint8_t slot)
{
    bool carry;

    WR8(OBJ->work_i[slot], 0);
    step_list(slot, 0xC0D1, false, 0xC0A5);
    if ((cpu.p & P_Z) != 0) {
        put_(COL(OBJ->work_i), slot, 0x01);
        state_(slot, 0x03);
        return;
    }
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x2D);
    if (cpu.a == 0x2D) {
        sound(0x46, 0xC0B5);
    }
    ldy(RD8(OBJ->work_e[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xC0CF);
    jsr_push(0xC0C1);
    carry = ProbeHeight12Tail117C(slot);
    jsr_pop();
    if (!carry) {
        return;
    }
    DropOnFrame117D(slot);
}

void abi_WalkByList117D(void)
{
    WalkByList117D(cpu.x);
}

/*
 * @routine 117D:0E4 DropOnFrame117D
 * @run 71:C0E4
 * @stop C102
 * WHAT IT DOES: From frame $2D starts a kind $2E piece with the facing and frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DropOnFrame117D(uint8_t slot)
{
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x2D);
    if (cpu.a < 0x2D) {
        return;
    }
    if (!find_from30(0xC0EE)) {
        return;
    }
    start_at_place(0x2E, 0xC0F5);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->facing_left[cpu.y], cpu.a);
    lda(RD8(OBJ->frame[slot]));
    WR8(OBJ->work_d[cpu.y], cpu.a);
}

void abi_DropOnFrame117D(void)
{
    DropOnFrame117D(cpu.x);
}

/*
 * @routine 0E0C:381 LoadRandomFall0E0C
 * @run 70:BB81
 * @stop BBC0
 * WHAT IT DOES: Loads above the screen with a random X speed, frame and box.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadRandomFall0E0C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallUntilFloor0E0C(slot);
        return;
    }
    load_record(slot, 0xBB89);
    WR8(OBJ->x_hi[slot], 0);
    put_(COL(OBJ->y_hi), slot, 0xFF);
    put_(COL(OBJ->y_lo), slot, 0xF0);
    random_a(0xBB99);
    lda((uint8_t)(cpu.a & 0x0F));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBBC9);
    from_(COL(OBJ->vx_lo), slot, 0xBBC8);
    random_a(0xBBAC);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->frame), slot, 0xBBC0);
    from_(COL(OBJ->hitbox_half_w), slot, 0xBBC1);
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
}

void abi_LoadRandomFall0E0C(void)
{
    LoadRandomFall0E0C(cpu.x);
}

/*
 * @routine 0E0C:3E8 FallUntilFloor0E0C
 * @run 70:BBE8
 * @stop BC12
 * WHAT IT DOES: Falls; on the floor becomes kind $9B.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallUntilFloor0E0C(uint8_t slot)
{
    vy_add_(slot, 0x20);
    move(slot, 0xBBFC);
    lda(0x06);
    WR8(ZP->product.mid, cpu.a);
    lda(0x09);
    jsr_push(0xBC05);
    probe_exit_shim(ProbeTerrain(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        return;
    }
    put_(COL(OBJ->kind), slot, 0x9B);
    WR8(OBJ->state[slot], 0);
}

void abi_FallUntilFloor0E0C(void)
{
    FallUntilFloor0E0C(cpu.x);
}

/*
 * @routine 161C:66E LoadShard161C
 * @run 70:BE6E
 * @stop BEB0
 * WHAT IT DOES: Loads a shard with its frame and speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadShard161C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallShedding161C(slot);
        return;
    }
    load_record(slot, 0xBE76);
    put_(COL(OBJ->sprite_set), slot, 0x08);
    put_(COL(OBJ->sprite_attr), slot, 0x10);
    lda(RD8(OBJ->start_arg[slot]));
    add_a(0x28, false);
    WR8(OBJ->frame[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBEB1);
    from_(COL(OBJ->vx_lo), slot, 0xBEB0);
    from_(COL(OBJ->vy_hi), slot, 0xBEB3);
    from_(COL(OBJ->vy_lo), slot, 0xBEB2);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xBEAF);
    }
}

void abi_LoadShard161C(void)
{
    LoadShard161C(cpu.x);
}

/*
 * @routine 161C:6D4 FallShedding161C
 * @run 70:BED4
 * @stop BF20
 * WHAT IT DOES: Falls; at random sheds a kind $9B piece with a speed by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallShedding161C(uint8_t slot)
{
    vy_add_(slot, 0x20);
    move(slot, 0xBEE8);
    random_a(0xBEEB);
    lda((uint8_t)(cpu.a & 0x07));
    if (cpu.a != 0) {
        return;
    }
    if (!find_from30(0xBEF2)) {
        return;
    }
    start_at_place(0x9B, 0xBEF9);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->facing_left[cpu.y], cpu.a);
    push8(cpu.x);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    cpu.x = cpu.a;
    lda(rd8((uint16_t)(0xBF20 + cpu.x)));
    WR8(OBJ->vx_hi[cpu.y], cpu.a);
    lda(rd8((uint16_t)(0xBF21 + cpu.x)));
    WR8(OBJ->vy_hi[cpu.y], cpu.a);
    sxy_();
    lda(RD8(OBJ->facing_left[cpu.x]));
    if (cpu.a != 0) {
        mirror_x_(cpu.x, 0xBF1A);
    }
    move(cpu.x, 0xBF1D);
    sxy_();
    pull_x();
}

void abi_FallShedding161C(void)
{
    FallShedding161C(cpu.x);
}

/*
 * @routine 117B:0D2 LoadCarrier117B
 * @run 70:B0D2
 * @stop B112
 * WHAT IT DOES: Rises to the line; once loaded keeps its level place and range by argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadCarrier117B(uint8_t slot)
{
    sub_(RiseToLine117B, slot, 0xB0D5);
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        RunCarrier117B(slot);
        return;
    }
    load_record(slot, 0xB0DD);
    put_(COL(OBJ->vx_hi), slot, 0xFF);
    put_(COL(OBJ->vx_lo), slot, 0x60);
    lda(RD8(OBJ->x_lo[slot]));
    add_a(rd8(ScrollXLo), false);
    WR8(OBJ->work_k[slot], cpu.a);
    lda(RD8(OBJ->x_hi[slot]));
    add_a(rd8(ScrollXHi), (cpu.p & P_C) != 0);
    WR8(OBJ->work_j[slot], cpu.a);
    lda(RD8(OBJ->y_lo[slot]));
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->work_h), slot, 0xB112);
    from_(COL(OBJ->work_g), slot, 0xB113);
}

void abi_LoadCarrier117B(void)
{
    LoadCarrier117B(cpu.x);
}

/*
 * @routine 117B:132 RunCarrier117B
 * @run 70:B132
 * @stop B14A
 * WHAT IT DOES: The carrier's frame, with a second step when far off screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunCarrier117B(uint8_t slot)
{
    sub_(PlaceAtLevelWhenCount117B, slot, 0xB135);
    jsr_push(0xB138);
    CarrierPlatform117B(slot, cpu.y);
    jsr_pop();
    sub_(SpeedXTowardTarget117B, slot, 0xB13B);
    sub_(PaceBackAndForth117B, slot, 0xB13E);
    jsr_push(0xB141);
    leaf_b3_carry_exit_shim(FarOffScreenX117B(slot));
    jsr_pop();
    if ((cpu.p & P_C) != 0) {
        sub_(SpeedXTowardTarget117B, slot, 0xB146);
        sub_(PaceBackAndForth117B, slot, 0xB149);
    }
}

void abi_RunCarrier117B(void)
{
    RunCarrier117B(cpu.x);
}

/*
 * @routine 117D:742 ThrowAndRise117D
 * @run 71:C742
 * @stop C782
 * WHAT IT DOES: Throws on its counts and hops higher step by step on frame $5C; cleared after OBJ_WORK_D frames.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowAndRise117D(uint8_t slot)
{
    step_list(slot, 0xC790, false, 0xC74D);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xC758);
    throw_exit_shim(ThrowOnCounts117D(slot));
    jsr_pop();
    lda(0x06);
    jsr_push(0xC75D);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x5C);
    if (cpu.a != 0x5C) {
        return;
    }
    lda(RD8(OBJ->work_h[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xC783);
    from_(COL(OBJ->vy_lo), slot, 0xC782);
    lda(RD8(OBJ->work_h[slot]));
    cmp(cpu.a, 0x06);
    if (cpu.a != 0x06) {
        abi_nz(INC8(OBJ->work_h[slot]));
    }
}

void abi_ThrowAndRise117D(void)
{
    ThrowAndRise117D(cpu.x);
}

/*
 * @routine 09EB:465 RideWaterThrowing09EB
 * @run 70:B465
 * @stop B4AB
 * WHAT IT DOES: Rides the water, pushing no more, throwing and spawning; below the screen starts kind $31 in slot $11 and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RideWaterThrowing09EB(uint8_t slot)
{
    put_(COL(OBJ->sprite_attr), slot, 0x8D);
    step_list(slot, 0xB31C, true, 0xB475);
    lda(0x20);
    WR8(ZP->temp08, cpu.a);
    lda(0x2C);
    WR8(ZP->temp09, cpu.a);
    call_routine(0xB480, 0xAA35);
    lda(rd8(zPlayerPush));
    lda((uint8_t)(cpu.a & 0xF9));
    wr8(zPlayerPush, cpu.a);
    jsr_push(0xB489);
    abi_PickWaterLevel();
    jsr_pop();
    jsr_push(0xB48C);
    throw_exit_shim(ThrowOnCounts09EB(slot));
    jsr_pop();
    cpu.x = slot;
    call_abi_(abi_SpawnEveryFew09EB_3C4, 0xB48F);
    jsr_push(0xB492);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a == 0) {
        return;
    }
    ldy(0x11);
    clear_slot_in_y(0xB49C);
    start_at_place(0x31, 0xB4A1);
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
    jsr_push(0xB4AA);
    ClearObject(slot);
    jsr_pop();
}

void abi_RideWaterThrowing09EB(void)
{
    RideWaterThrowing09EB(cpu.x);
}

/*
 * @routine 0CAC:19C AimUpUntilTop0CAC
 * @run 70:B99C
 * @stop B9DF
 * WHAT IT DOES: Flies up above the player; at the top stops with sound $BE and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimUpUntilTop0CAC(uint8_t slot)
{
    lda(RD8(OBJ->x_hi[0]));
    WR8(ZP->temp09, cpu.a);
    lda(RD8(OBJ->x_lo[0]));
    WR8(ZP->temp08, cpu.a);
    WR8(ZP->temp0b, 0);
    lda(0x20);
    WR8(ZP->temp0a, cpu.a);
    angle_(AngleToPoint, slot, 0xB9AF);
    push8(cpu.a);
    WR8(ZP->temp00, 0);
    lda(0x03);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB9BA);
    move(slot, 0xB9BD);
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x28);
    if (cpu.a >= 0x28) {
        return;
    }
    sound(0xBE, 0xB9C9);
    stop_here_(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimUpUntilTop0CAC(void)
{
    AimUpUntilTop0CAC(cpu.x);
}

/*
 * @routine 12DB:39F LoadSplash12DB
 * @run 70:B39F
 * @stop B3ED
 * WHAT IT DOES: Loads, scatters a random first step, then takes random speeds.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSplash12DB(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListSink12DB(slot);
        return;
    }
    load_record(slot, 0xB3A7);
    random_a(0xB3AA);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x18, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    random_a(0xB3B5);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x20, true);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xB3C0);
    random_a(0xB3C3);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB3EE);
    from_(COL(OBJ->vx_lo), slot, 0xB3ED);
    random_a(0xB3D6);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xB3F6);
    from_(COL(OBJ->vy_lo), slot, 0xB3F5);
    stop_here_(slot);
}

void abi_LoadSplash12DB(void)
{
    LoadSplash12DB(cpu.x);
}

/*
 * @routine 12DB:3FD ListSink12DB
 * @run 70:B3FD
 * @stop B411
 * WHAT IT DOES: Plays the list at $B411 moving along Y; cleared at its end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSink12DB(uint8_t slot)
{
    step_list(slot, 0xB411, true, 0xB408);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xB410);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
}

void abi_ListSink12DB(void)
{
    ListSink12DB(cpu.x);
}

/*
 * @routine 12DB:5F4 RiseThenAim12DB
 * @run 70:B5F4
 * @stop B643
 * WHAT IT DOES: Rises speeding up; at the top aims at point (slot 0's X, 120) and substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseThenAim12DB(uint8_t slot)
{
    step_list(slot, 0xB682, true, 0xB5FF);
    move(slot, 0xB602);
    lda(RD8(OBJ->vy_lo[slot]));
    add_a((uint8_t)~0x18, true);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->y_lo[slot]));
        cmp(cpu.a, 0x30);
        if (cpu.a >= 0x30) {
            return;
        }
    }
    lda(RD8(OBJ->x_lo[0]));
    WR8(ZP->temp08, cpu.a);
    lda(RD8(OBJ->x_hi[0]));
    WR8(ZP->temp09, cpu.a);
    lda(0x78);
    WR8(ZP->temp0a, cpu.a);
    WR8(ZP->temp0b, 0);
    angle_(AngleToPoint, slot, 0xB632);
    push8(cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x03);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xB63F);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_RiseThenAim12DB(void)
{
    RiseThenAim12DB(cpu.x);
}

/*
 * @routine 101F:6AD SpillThenEnd101F
 * @run 71:D6AD
 * @stop D6F7
 * WHAT IT DOES: Spills kind $9B pieces until OBJ_WORK_D runs out; then a script, the event recorded, the doors released.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpillThenEnd101F(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        op_tst(0x07, RD8(ZP->wave_counter));
        if ((cpu.p & P_Z) != 0) {
            sound(0x15, 0xD6BC);
        }
        if (!find_from30(0xD6BF)) {
            return;
        }
        start_at_place(0x9B, 0xD6C6);
        random_a(0xD6C9);
        lda((uint8_t)(cpu.a & 0x3F));
        add_a((uint8_t)~0x20, true);
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        random_a(0xD6D4);
        lda((uint8_t)(cpu.a & 0x0F));
        add_a(0xE8, false);
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        sxy_();
        jsr_push(0xD6E0);
        axis_move_exit_shim(ApplyVelocityY(cpu.x));
        jsr_pop();
        jsr_push(0xD6E3);
        axis_move_exit_shim(ApplyVelocityX(cpu.x));
        jsr_pop();
        sxy_();
        return;
    }
    push8(cpu.x);
    script_at(0x81, 0x05, 0xD6ED);
    pull_x();
    record_event(slot, 0xD6F1);
    wr8(StageDoorHeld, 0);
    ClearObject(slot);
}

void abi_SpillThenEnd101F(void)
{
    SpillThenEnd101F(cpu.x);
}

/*
 * @routine 12DB:33C ThrowWhileCounting12DB
 * @run 70:B33C
 * @stop B387
 * WHAT IT DOES: Throws kind $9E pieces on its counts; at the end draws tile script 7 and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowWhileCounting12DB(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        TileRun run;

        lda(0x07);
        cpu.y = 0;
        jsr_push(0xB347);
        run = DrawTileScript(0x07, 0);
        abi_ended(ended_of_tile_run(run, 0x07));
        jsr_pop();
        jsr_push(0xB34A);
        ClearObject(slot);
        jsr_pop();
        return;
    }
    cpu.y = 0;
    for (;;) {
        lda(RD8(OBJ->work_e[slot]));
        lda((uint8_t)(cpu.a & 0x3F));
        cmp(cpu.a, rd8((uint16_t)(0xB387 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB387 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x08);
        if (cpu.y >= 0x08) {
            return;
        }
    }
    wr8(zRichterObject, cpu.x);
    wr8(zHitSlot, cpu.y);
    if (find_from30(0xB363)) {
        start_at_place(0x9E, 0xB36A);
        sound(0x15, 0xB36F);
        throw_pair_(0xB38F, 0xB383);
        cpu.x = rd8(zRichterObject);
        abi_nz(cpu.x);
    }
}

void abi_ThrowWhileCounting12DB(void)
{
    ThrowWhileCounting12DB(cpu.x);
}

/*
 * @routine 101D:18F HomeForAWhile101D
 * @run 71:C18F
 * @stop C203
 * WHAT IT DOES: Heads for a point beside the player, speeding up, for 96 frames, then the state back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeForAWhile101D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        angle_to_player_(slot, 0xC197);
        WR8(OBJ->work_d[slot], cpu.a);
        put_(COL(OBJ->work_e), slot, 0x01);
        WR8(OBJ->work_f[slot], 0);
        put_(COL(OBJ->work_j), slot, 0x60);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC1BB);
    move(slot, 0xC1BE);
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    lda(rd8((uint16_t)(0xC203 + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    lda(rd8((uint16_t)(0xC204 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    lda(0x10);
    WR8(ZP->temp0a, cpu.a);
    WR8(ZP->temp0b, 0);
    angle_(AngleToPlayerOffset, slot, 0xC1D8);
    WR8(ZP->temp02, cpu.a);
    lda(0x01);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC1E6);
    WR8(OBJ->work_d[slot], cpu.a);
    word_add_(slot, 0x06, 0x00, false);
    abi_nz(DEC8(OBJ->work_j[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    abi_nz(DEC8(OBJ->state[slot]));
}

void abi_HomeForAWhile101D(void)
{
    HomeForAWhile101D(cpu.x);
}

/*
 * @routine 101D:207 FallShedByArg101D
 * @run 71:C207
 * @stop C285
 * WHAT IT DOES: Falls (or rises with OBJ_WORK_N) shedding pieces by argument; off screen it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallShedByArg101D(uint8_t slot)
{
    lda(RD8(OBJ->sprite_attr[slot]));
    lda((uint8_t)(cpu.a | 0x10));
    WR8(OBJ->sprite_attr[slot], cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a == 0) {
            lda(0x06);
            wr8(ScrollXMaxHi, cpu.a);
        }
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->work_n[slot]));
    if (cpu.a != 0) {
        lda(RD8(OBJ->vy_lo[slot]));
        add_a((uint8_t)~0x20, true);
        WR8(OBJ->vy_lo[slot], cpu.a);
        lda(RD8(OBJ->vy_hi[slot]));
        add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->vy_hi[slot], cpu.a);
        jsr_push(0xC284);
        axis_move_exit_shim(ApplyVelocityY(slot));
        jsr_pop();
        return;
    }
    vy_add_(slot, 0x20);
    jsr_push(0xC23A);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    lda(RD8(ZP->wave_counter));
    lda((uint8_t)(cpu.a & 0x03));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    cmp(cpu.a, RD8(ZP->temp00));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    if (!find_from30(0xC24C)) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        start_at_place(0x9B, 0xC258);
    } else {
        start_at_place(0x9C, 0xC25F);
    }
    random_a(0xC262);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x08, true);
    WR8(OBJ->vx_hi[cpu.y], cpu.a);
    sxy_();
    jsr_push(0xC26E);
    axis_move_exit_shim(ApplyVelocityX(cpu.x));
    jsr_pop();
    sxy_();
}

void abi_FallShedByArg101D(void)
{
    FallShedByArg101D(cpu.x);
}

/*
 * @routine 13FC:14D LoadScatter13FC
 * @run 70:B94D
 * @stop B99E
 * WHAT IT DOES: Loads and scatters at random, stepping from slot $10 first with an argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadScatter13FC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListMoveY13FC(slot);
        return;
    }
    load_record(slot, 0xB955);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        ldy(RD8(OBJ->facing_left[0x10]));
        from_(COL(OBJ->vx_hi), slot, 0xB99E);
        put_(COL(OBJ->vy_hi), slot, 0x20);
        move(slot, 0xB96B);
    }
    random_a(0xB96E);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x10, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    random_a(0xB979);
    lda((uint8_t)(cpu.a & 0x0F));
    add_a((uint8_t)~0x20, true);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xB984);
    random_a(0xB987);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xB9A1);
    from_(COL(OBJ->vy_lo), slot, 0xB9A0);
    stop_here_(slot);
}

void abi_LoadScatter13FC(void)
{
    LoadScatter13FC(cpu.x);
}

/*
 * @routine 13FC:1A8 ListMoveY13FC
 * @run 70:B9A8
 * @stop B9BB
 * WHAT IT DOES: Plays the list at $B9BB moving along Y; cleared at its end.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveY13FC(uint8_t slot)
{
    step_list(slot, 0xB9BB, true, 0xB9B3);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    axis_move_exit_shim(ApplyVelocityY(slot));
}

void abi_ListMoveY13FC(void)
{
    ListMoveY13FC(cpu.x);
}

/*
 * @routine 18DC:486 LoadWaver18DC
 * @run 70:BC86
 * @stop BCDA
 * WHAT IT DOES: Loads, steps by facing and takes a heading by slot, facing and how near the player stands.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWaver18DC(uint8_t slot)
{
    abi_nz(INC8(OBJ->work_e[slot]));
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        Waver18DC(slot);
        return;
    }
    load_record(slot, 0xBC91);
    put_(COL(OBJ->work_f), slot, 0x02);
    put_(COL(OBJ->work_g), slot, 0x40);
    ldy(RD8(OBJ->facing_left[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xBCDA);
    put_(COL(OBJ->vy_hi), slot, 0x20);
    move(slot, 0xBCAC);
    cpu.a = cpu.x;
    add_a((uint8_t)~0x30, true);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    asl_();
    add_a(RD8(ZP->temp00), false);
    WR8(ZP->temp00, cpu.a);
    near_x(slot, 0xBCBF);
    cmp(cpu.a, 0x30);
    if (cpu.a < 0x30) {
        lda(RD8(OBJ->y_lo[0]));
        cmp(cpu.a, 0xAA);
        if (cpu.a == 0xAA) {
            lda(RD8(ZP->temp00));
            add_a(0x08, false);
            WR8(ZP->temp00, cpu.a);
        }
    }
    ldy(RD8(ZP->temp00));
    from_(COL(OBJ->work_d), slot, 0xBCDC);
}

void abi_LoadWaver18DC(void)
{
    LoadWaver18DC(cpu.x);
}

/*
 * @routine 18DC:4EE Waver18DC
 * @run 70:BCEE
 * @stop BD3C
 * WHAT IT DOES: Flies on its heading speeding up, turning every eighth frame to a heading by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void Waver18DC(uint8_t slot)
{
    step_list(slot, 0xBD3C, true, 0xBCF9);
    lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xBD09);
    move(slot, 0xBD0C);
    lda(RD8(OBJ->work_g[slot]));
    add_a(0x08, false);
    WR8(OBJ->work_g[slot], cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    lda((uint8_t)(cpu.a & 0x07));
    if (cpu.a != 0) {
        return;
    }
    ldy(RD8(OBJ->facing_left[slot]));
    lda(rd8((uint16_t)(0xBCEC + cpu.y)));
    WR8(ZP->temp02, cpu.a);
    lda(0x01);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xBD38);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_Waver18DC(void)
{
    Waver18DC(cpu.x);
}

/*
 * @routine 117F:0CF HomeBobbing117F
 * @run 71:D0CF
 * @stop D128
 * WHAT IT DOES: Heads for the point 32 above the player with a speed that swells and falls.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeBobbing117F(uint8_t slot)
{
    step_list(slot, 0xD128, true, 0xD0DA);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    lda(0xE0);
    WR8(ZP->temp0a, cpu.a);
    lda(0xFF);
    WR8(ZP->temp0b, cpu.a);
    angle_(AngleToPlayerOffset, slot, 0xD0E9);
    WR8(ZP->temp02, cpu.a);
    lda(0x01);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xD0F7);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    jsr_push(0xD108);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(RD8(OBJ->work_h[slot]));
    add_a(0x02, false);
    WR8(OBJ->work_h[slot], cpu.a);
    lda(rd8(zProduct1));
    add_a(0x40, false);
    WR8(ZP->temp00, cpu.a);
    lda(rd8(zProduct2));
    add_a(0x01, (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xD124);
    move(slot, 0xD127);
}

void abi_HomeBobbing117F(void)
{
    HomeBobbing117F(cpu.x);
}

/*
 * @routine 12DD:20F ScatterFromSlot16_12DD
 * @run 71:C20F
 * @stop C255
 * WHAT IT DOES: Placed ahead of slot $10; once loaded takes a random heading and speed by its facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterFromSlot16_12DD(uint8_t slot)
{
    ldy(0x10);
    jsr_push(0xC214);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    ldy(RD8(OBJ->facing_left[0x10]));
    from_(COL(OBJ->vx_hi), slot, 0xC255);
    put_(COL(OBJ->vy_hi), slot, 0xE8);
    move(slot, 0xC225);
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        SlowingFlight12DD(slot);
        return;
    }
    load_record(slot, 0xC22D);
    ldy(RD8(OBJ->facing_left[0x10]));
    random_a(0xC233);
    lda((uint8_t)(cpu.a & 0x7F));
    add_a(rd8((uint16_t)(0xC257 + cpu.y)), false);
    WR8(OBJ->work_d[slot], cpu.a);
    random_a(0xC23F);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a(0x08, false);
    WR8(OBJ->work_e[slot], cpu.a);
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC251);
    move(slot, 0xC254);
}

void abi_ScatterFromSlot16_12DD(void)
{
    ScatterFromSlot16_12DD(cpu.x);
}

/*
 * @routine 12DD:259 SlowingFlight12DD
 * @run 71:C259
 * @stop C27D
 * WHAT IT DOES: Flies on its heading slower each frame; cleared at 0.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SlowingFlight12DD(uint8_t slot)
{
    step_list(slot, 0xC27D, true, 0xC264);
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC271);
    move(slot, 0xC274);
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
    }
}

void abi_SlowingFlight12DD(void)
{
    SlowingFlight12DD(cpu.x);
}

/*
 * @routine 088D:18D ScatterFromWork088D
 * @run 71:C18D
 * @stop C1E7
 * WHAT IT DOES: Takes the place of the object in OBJ_WORK_D, steps at random, then random speeds; state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterFromWork088D(uint8_t slot)
{
    ldy(RD8(OBJ->work_d[slot]));
    sxy_();
    jsr_push(0xC194);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    sxy_();
    random_a(0xC198);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x10, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    random_a(0xC1A3);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x18, true);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xC1AE);
    random_a(0xC1B1);
    lda((uint8_t)(cpu.a & 0x03));
    lda((uint8_t)(cpu.a + 1));
    WR8(OBJ->work_e[slot], cpu.a);
    random_a(0xC1BA);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xC1E8);
    from_(COL(OBJ->vx_lo), slot, 0xC1E7);
    random_a(0xC1CD);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    tay_();
    from_(COL(OBJ->vy_hi), slot, 0xC1F0);
    from_(COL(OBJ->vy_lo), slot, 0xC1EF);
    stop_here_(slot);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_ScatterFromWork088D(void)
{
    ScatterFromWork088D(cpu.x);
}
