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
#include "calls_b39.h"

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
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    lda(number);
    cpu.x = at_slot;
    abi_nz(at_slot);
    jsr_push(ret);
    list_channel_exit_shim(StartListChannelKind2(cpu.a, cpu.x));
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
#include "ops6280.h"
#include "calls_b3.h"
#include "calls_b7.h"
#include "calls_b14.h"
#include "calls_b21.h"
#include "calls_b23.h"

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

/* A kind $9E piece for the entry Y of a count table matched, thrown with speed pair Y of `speeds`, with sound $18. */
static void throw_matched_(bool (*find)(uint16_t), uint16_t ret_find, uint16_t ret_start, uint16_t ret_sound,
                           uint16_t speeds, uint16_t ret_move)
{
    wr8(zRichterObject, cpu.x);
    wr8(zHitSlot, cpu.y);
    if (find(ret_find)) {
        start_at_place(0x9E, ret_start);
        sound(0x18, ret_sound);
        lda(rd8(zHitSlot));
        asl_();
        cpu.x = cpu.a;
        lda(rd8((uint16_t)(speeds + cpu.x)));
        WR8(OBJ->vx_hi[cpu.y], cpu.a);
        lda(rd8((uint16_t)(speeds + 1 + cpu.x)));
        WR8(OBJ->vy_hi[cpu.y], cpu.a);
        cpu.a = cpu.x;
        cpu.x = cpu.y;
        cpu.y = cpu.a;
        move(cpu.x, ret_move);
        cpu.a = cpu.x;
        cpu.x = cpu.y;
        cpu.y = cpu.a;
        cpu.x = rd8(zRichterObject);
        abi_nz(cpu.x);
    }
}

static bool find20_(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom20(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
}

/*
 * @routine 18DC:64B LoadSoundByArg18DC
 * @run 70:BE4B
 * @stop BE6C
 * WHAT IT DOES: Loads with sound $4B and a delay by argument, then HoldThenFlicker18DC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSoundByArg18DC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        HoldThenFlicker18DC(slot);
        return;
    }
    load_record(slot, 0xBE53);
    sound(0x4B, 0xBE58);
    put_(COL(OBJ->frame), slot, 0x41);
    put_(COL(OBJ->sprite_attr), slot, 0x10);
    ldy(RD8(OBJ->start_arg[slot]));
    from_(COL(OBJ->work_d), slot, 0xBE6C);
}

void abi_LoadSoundByArg18DC(void)
{
    LoadSoundByArg18DC(cpu.x);
}

/*
 * @routine 18DC:66E HoldThenFlicker18DC
 * @run 70:BE6E
 * @stop BE8B
 * WHAT IT DOES: Waits OBJ_WORK_D, then plays the list at $BE8B and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HoldThenFlicker18DC(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0);
    step_list(slot, 0xBE8B, true, 0xBE85);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
}

void abi_HoldThenFlicker18DC(void)
{
    HoldThenFlicker18DC(cpu.x);
}

/*
 * @routine 10CC:631 LoadAimByFacing10CC
 * @run 70:BE31
 * @stop BE55
 * WHAT IT DOES: Loads and takes a speed by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAimByFacing10CC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallWhenSlot16Ready10CC(slot);
        return;
    }
    load_record(slot, 0xBE39);
    put_(COL(OBJ->frame), slot, 0x01);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    tay_();
    from_(COL(OBJ->vx_lo), slot, 0xBE55);
    from_(COL(OBJ->vx_hi), slot, 0xBE56);
    put_(COL(OBJ->vy_hi), slot, 0xFA);
}

void abi_LoadAimByFacing10CC(void)
{
    LoadAimByFacing10CC(cpu.x);
}

/*
 * @routine 10CC:659 FallWhenSlot16Ready10CC
 * @run 70:BE59
 * @stop BE6C
 * WHAT IT DOES: Once slot $10's substate is 3 or more: frame $12, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallWhenSlot16Ready10CC(uint8_t slot)
{
    lda(RD8(OBJ->substate[0x10]));
    cmp(cpu.a, 0x03);
    if (cpu.a >= 0x03) {
        put_(COL(OBJ->frame), slot, 0x12);
        jsr_push(0xBE68);
        gravity_exit_shim(ApplyGravity(slot));
        jsr_pop();
        move(slot, 0xBE6B);
    }
}

void abi_FallWhenSlot16Ready10CC(void)
{
    FallWhenSlot16Ready10CC(cpu.x);
}

/*
 * @routine 161D:47B LoadBySlot161D
 * @run 71:C47B
 * @stop C4A0
 * WHAT IT DOES: Loads and takes a heading by slot and facing, then HomeUntilCount161D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadBySlot161D(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        HomeUntilCount161D(slot);
        return;
    }
    load_record(slot, 0xC483);
    y_from_arg_(0x12);
    tay_();
    lda(rd8((uint16_t)(0xC4A0 + cpu.y)));
    ldy(RD8(OBJ->facing_left[slot]));
    add_a(rd8((uint16_t)(0xC4A3 + cpu.y)), false);
    WR8(OBJ->work_d[slot], cpu.a);
    put_(COL(OBJ->work_e), slot, 0x02);
    put_(COL(OBJ->work_g), slot, 0xF0);
}

void abi_LoadBySlot161D(void)
{
    LoadBySlot161D(cpu.x);
}

/*
 * @routine 161D:4A5 HomeUntilCount161D
 * @run 71:C4A5
 * @stop C4FE
 * WHAT IT DOES: Flies on its heading, speeding up, turning to the player every other frame; becomes kind $9C after OBJ_WORK_G.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeUntilCount161D(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_g[slot]));
    if ((cpu.p & P_Z) != 0) {
        lda(0x9C);
        WR8(OBJ->kind[slot], cpu.a);
        WR8(OBJ->state[slot], 0);
        return;
    }
    step_list(slot, 0xC4FE, true, 0xC4B5);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xC4C5);
    move(slot, 0xC4C8);
    lda(RD8(OBJ->work_f[slot]));
    add_a(0x10, false);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        return;
    }
    angle_to_player_(slot, 0xC4E3);
    WR8(ZP->temp02, cpu.a);
    lda(0x01);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    turn_(0xC4F1);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_HomeUntilCount161D(void)
{
    HomeUntilCount161D(cpu.x);
}

/*
 * @routine 12DD:50B WalkThenCheckNear12DD
 * @run 71:C50B
 * @stop C534
 * WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkThenCheckNear12DD(uint8_t slot)
{
    sub_(WalkByStateList12DD, slot, 0xC50E);
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        jsr_push(0xC520);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        WR8(OBJ->facing_left[slot], cpu.a);
        near_x(slot, 0xC528);
        cmp(cpu.a, 0x70);
        if (cpu.a >= 0x70) {
            state_(slot, 0x02);
            return;
        }
    }
    RestThenState4_12DD(slot);
}

void abi_WalkThenCheckNear12DD(void)
{
    WalkThenCheckNear12DD(cpu.x);
}

/*
 * @routine 12DD:4F4 RestThenState4_12DD
 * @run 71:C4F4
 * @stop C50B
 * WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 112 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RestThenState4_12DD(uint8_t slot)
{
    lda(RD8(OBJ->work_f[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_f[slot]));
        return;
    }
    put_(COL(OBJ->work_f), slot, 0x70);
    state_(slot, 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestThenState4_12DD(void)
{
    RestThenState4_12DD(cpu.x);
}

/*
 * @routine 12DE:3A9 WalkThenCheckNear12DE
 * @run 71:CBA9
 * @stop CBD2
 * WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DE.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkThenCheckNear12DE(uint8_t slot)
{
    jsr_push(0xCBAC);
    WalkByTable12DE(slot, cpu.y);
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        jsr_push(0xCBBE);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        WR8(OBJ->facing_left[slot], cpu.a);
        near_x(slot, 0xCBC6);
        cmp(cpu.a, 0x70);
        if (cpu.a >= 0x70) {
            state_(slot, 0x02);
            return;
        }
    }
    RestThenState4_12DE(slot);
}

void abi_WalkThenCheckNear12DE(void)
{
    WalkThenCheckNear12DE(cpu.x);
}

/*
 * @routine 12DE:392 RestThenState4_12DE
 * @run 71:CB92
 * @stop CBA9
 * WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 160 and goes to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RestThenState4_12DE(uint8_t slot)
{
    lda(RD8(OBJ->work_f[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_f[slot]));
        return;
    }
    put_(COL(OBJ->work_f), slot, 0xA0);
    state_(slot, 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestThenState4_12DE(void)
{
    RestThenState4_12DE(cpu.x);
}

/*
 * @routine 09EC:27C LoadTwoSpeeds09EC
 * @run 70:BA7C
 * @stop BAB5
 * WHAT IT DOES: Loads, takes a first step by slot and then its speed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadTwoSpeeds09EC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListFallThenClear09EC(slot);
        return;
    }
    load_record(slot, 0xBA84);
    y_from_arg_(0x25);
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBAB5);
    from_(COL(OBJ->vy_hi), slot, 0xBAB6);
    move(slot, 0xBA99);
    lda(cpu.y);
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBAC6);
    from_(COL(OBJ->vx_lo), slot, 0xBAC5);
    from_(COL(OBJ->vy_hi), slot, 0xBAC8);
    from_(COL(OBJ->vy_lo), slot, 0xBAC7);
}

void abi_LoadTwoSpeeds09EC(void)
{
    LoadTwoSpeeds09EC(cpu.x);
}

/*
 * @routine 09EC:2E5 ListFallThenClear09EC
 * @run 70:BAE5
 * @stop BB0D
 * WHAT IT DOES: Plays the list at $BB0D, falls and is cleared below the screen.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFallThenClear09EC(uint8_t slot)
{
    step_list(slot, 0xBB0D, false, 0xBAF0);
    vy_add_(slot, 0x18);
    move(slot, 0xBB04);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        ClearObject(slot);
        return;
    }
}

void abi_ListFallThenClear09EC(void)
{
    ListFallThenClear09EC(cpu.x);
}

/*
 * @routine 161C:5F2 LoadHopScatter161C
 * @run 70:BDF2
 * @stop BE2C
 * WHAT IT DOES: Loads, steps up and out by facing, then a random X speed and a hop.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadHopScatter161C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListFallMove161C(slot);
        return;
    }
    load_record(slot, 0xBDFA);
    ldy(RD8(OBJ->facing_left[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xBE2C);
    put_(COL(OBJ->vy_hi), slot, 0xF0);
    move(slot, 0xBE0B);
    random_a(0xBE0E);
    lda((uint8_t)(cpu.a & 0x07));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBE2F);
    from_(COL(OBJ->vx_lo), slot, 0xBE2E);
    put_(COL(OBJ->vy_hi), slot, 0xFB);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xBE2B);
    }
}

void abi_LoadHopScatter161C(void)
{
    LoadHopScatter161C(cpu.x);
}

/*
 * @routine 161C:63E ListFallMove161C
 * @run 70:BE3E
 * @stop BE5D
 * WHAT IT DOES: Plays the list at $BE5D, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFallMove161C(uint8_t slot)
{
    step_list(slot, 0xBE5D, false, 0xBE49);
    vy_add_(slot, 0x1A);
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_ListFallMove161C(void)
{
    ListFallMove161C(cpu.x);
}

/*
 * @routine 0EBE:5A4 LoadLeapByDistance0EBE
 * @run 71:CDA4
 * @stop CDDF
 * WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadLeapByDistance0EBE(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListFall24_0EBE(slot);
        return;
    }
    load_record(slot, 0xCDAC);
    put_(COL(OBJ->vy_hi), slot, 0xF0);
    jsr_push(0xCDB4);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    near_x(slot, 0xCDB7);
    lsr_();
    lsr_();
    lsr_();
    lsr_();
    lsr_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xCDE0);
    from_(COL(OBJ->vx_lo), slot, 0xCDDF);
    put_(COL(OBJ->vy_hi), slot, 0xFC);
    put_(COL(OBJ->vy_lo), slot, 0x80);
    jsr_push(0xCDD7);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xCDDE);
    }
}

void abi_LoadLeapByDistance0EBE(void)
{
    LoadLeapByDistance0EBE(cpu.x);
}

/*
 * @routine 0EBE:5EF ListFall24_0EBE
 * @run 71:CDEF
 * @stop CE0E
 * WHAT IT DOES: Plays the list at $CBD1, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFall24_0EBE(uint8_t slot)
{
    step_list(slot, 0xCBD1, false, 0xCDFA);
    vy_add_(slot, 0x24);
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_ListFall24_0EBE(void)
{
    ListFall24_0EBE(cpu.x);
}

/*
 * @routine 161C:219 LoadLeapByDistance161C
 * @run 70:BA19
 * @stop BA54
 * WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadLeapByDistance161C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListFall24_161C(slot);
        return;
    }
    load_record(slot, 0xBA21);
    put_(COL(OBJ->vy_hi), slot, 0xF0);
    jsr_push(0xBA29);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    near_x(slot, 0xBA2C);
    lsr_();
    lsr_();
    lsr_();
    lsr_();
    lsr_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xBA55);
    from_(COL(OBJ->vx_lo), slot, 0xBA54);
    put_(COL(OBJ->vy_hi), slot, 0xFB);
    put_(COL(OBJ->vy_lo), slot, 0x80);
    jsr_push(0xBA4C);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xBA53);
    }
}

void abi_LoadLeapByDistance161C(void)
{
    LoadLeapByDistance161C(cpu.x);
}

/*
 * @routine 161C:264 ListFall24_161C
 * @run 70:BA64
 * @stop BA83
 * WHAT IT DOES: Plays the list at $B867, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFall24_161C(uint8_t slot)
{
    step_list(slot, 0xB867, false, 0xBA6F);
    vy_add_(slot, 0x24);
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_ListFall24_161C(void)
{
    ListFall24_161C(cpu.x);
}

/*
 * @routine 18DC:6A2 LoadAngleByArg18DC
 * @run 70:BEA2
 * @stop BED4
 * WHAT IT DOES: Loads, steps by facing and takes a heading by facing and argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAngleByArg18DC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListMoveChannel18DC(slot);
        return;
    }
    load_record(slot, 0xBEAA);
    ldy(RD8(OBJ->facing_left[slot]));
    from_(COL(OBJ->vx_hi), slot, 0xBED4);
    put_(COL(OBJ->vy_hi), slot, 0x04);
    move(slot, 0xBEBB);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x07);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    asl_();
    add_a(RD8(OBJ->start_arg[slot]), false);
    tay_();
    lda(rd8((uint16_t)(0xBED6 + cpu.y)));
    velocity_from_a(slot, 0xBED3);
}

void abi_LoadAngleByArg18DC(void)
{
    LoadAngleByArg18DC(cpu.x);
}

/*
 * @routine 18DC:6DE ListMoveChannel18DC
 * @run 70:BEDE
 * @stop BEFF
 * WHAT IT DOES: Plays the list at $BEFF, moves and starts list channel 5 by its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveChannel18DC(uint8_t slot)
{
    step_list(slot, 0xBEFF, true, 0xBEE9);
    move(slot, 0xBEEC);
    lda(RD8(OBJ->frame[slot]));
    add_a((uint8_t)~0x6B, true);
    lsr_();
    lsr_();
    add_a(0x88, false);
    push8(cpu.x);
    list_channel2(cpu.a, 0x05, 0xBEFD);
    pull_x();
}

void abi_ListMoveChannel18DC(void)
{
    ListMoveChannel18DC(cpu.x);
}

/*
 * @routine 12DE:6B6 LoadAimFromAbove12DE
 * @run 71:CEB6
 * @stop CEEA
 * WHAT IT DOES: Loads, steps by slot $10's facing and aims 20 above the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAimFromAbove12DE(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallThenBurst12DE(slot);
        return;
    }
    load_record(slot, 0xCEBE);
    ldy(RD8(OBJ->facing_left[0x10]));
    from_(COL(OBJ->vx_hi), slot, 0xCEEA);
    put_(COL(OBJ->vy_hi), slot, 0xE0);
    move(slot, 0xCECF);
    WR8(ZP->temp08, 0);
    WR8(ZP->temp09, 0);
    lda(0x14);
    WR8(ZP->temp0a, cpu.a);
    WR8(ZP->temp0b, 0);
    jsr_push(0xCEDC);
    angle_exit_shim(AngleToPlayerOffset(slot));
    jsr_pop();
    push8(cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(0x06);
    WR8(ZP->temp01, cpu.a);
    cpu.a = pull8();
    abi_nz(cpu.a);
    velocity_from_a(slot, 0xCEE9);
}

void abi_LoadAimFromAbove12DE(void)
{
    LoadAimFromAbove12DE(cpu.x);
}

/*
 * @routine 12DE:6EC FallThenBurst12DE
 * @run 71:CEEC
 * @stop CF0D
 * WHAT IT DOES: Plays the list at $CF0D and moves; from Y $C0 starts the eight and is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenBurst12DE(uint8_t slot)
{
    step_list(slot, 0xCF0D, true, 0xCEF7);
    move(slot, 0xCEFA);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0xC0);
    if (cpu.a < 0xC0) {
        return;
    }
    jsr_push(0xCF09);
    StartEightAtBE_12DE(slot, cpu.y);
    jsr_pop();
    jsr_push(0xCF0C);
    ClearObject(slot);
    jsr_pop();
}

void abi_FallThenBurst12DE(void)
{
    FallThenBurst12DE(cpu.x);
}

/*
 * @routine 18DC:794 LoadRandomUp18DC
 * @run 70:BF94
 * @stop BFD3
 * WHAT IT DOES: Loads, steps at random, then a random X speed by facing, falling fast.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadRandomUp18DC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        ListMoveSlowing18DC(slot);
        return;
    }
    load_record(slot, 0xBF9C);
    random_a(0xBF9F);
    lda((uint8_t)(cpu.a & 0x3F));
    add_a((uint8_t)~0x20, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    put_(COL(OBJ->vy_hi), slot, 0xE0);
    move(slot, 0xBFAF);
    lda(RD8(OBJ->facing_left[slot]));
    asl_();
    asl_();
    asl_();
    WR8(ZP->temp00, cpu.a);
    random_a(0xBFBA);
    lda((uint8_t)(cpu.a & 0x03));
    asl_();
    add_a(RD8(ZP->temp00), false);
    tay_();
    from_(COL(OBJ->vx_lo), slot, 0xBFD5);
    from_(COL(OBJ->vx_hi), slot, 0xBFD6);
    put_(COL(OBJ->vy_hi), slot, 0x0C);
}

void abi_LoadRandomUp18DC(void)
{
    LoadRandomUp18DC(cpu.x);
}

/*
 * @routine 18DC:7E5 ListMoveSlowing18DC
 * @run 70:BFE5
 * @stop C00A
 * WHAT IT DOES: Plays the list at $C00A and is cleared at its end; moves, losing 1 of the Y speed a frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveSlowing18DC(uint8_t slot)
{
    step_list(slot, 0xC00A, true, 0xBFF0);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    move(slot, 0xBFF8);
    lda(RD8(OBJ->vy_lo[slot]));
    add_a((uint8_t)~0x00, true);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a((uint8_t)~0x01, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
}

void abi_ListMoveSlowing18DC(void)
{
    ListMoveSlowing18DC(cpu.x);
}

/*
 * @routine 101B:208 LoadByArgSpeeds101B
 * @run 70:B208
 * @stop B249
 * WHAT IT DOES: Loads, frame and speed by argument, mirrored by facing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadByArgSpeeds101B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        BeatFallMove101B(slot);
        return;
    }
    load_record(slot, 0xB210);
    lda(RD8(OBJ->sprite_attr[slot]));
    lda((uint8_t)(cpu.a | 0x10));
    WR8(OBJ->sprite_attr[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    add_a(RD8(OBJ->work_e[slot]), false);
    WR8(OBJ->frame[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB24A);
    from_(COL(OBJ->vx_lo), slot, 0xB249);
    from_(COL(OBJ->vy_hi), slot, 0xB24C);
    from_(COL(OBJ->vy_lo), slot, 0xB24B);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        mirror_x_(slot, 0xB248);
    }
}

void abi_LoadByArgSpeeds101B(void)
{
    LoadByArgSpeeds101B(cpu.x);
}

/*
 * @routine 101B:269 BeatFallMove101B
 * @run 70:B269
 * @stop B281
 * WHAT IT DOES: Starts the beat's pieces, falls and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BeatFallMove101B(uint8_t slot)
{
    sub_(StartKind9BOnBeat101B, slot, 0xB26C);
    vy_add_(slot, 0x26);
    move(slot, 0xB280);
}

void abi_BeatFallMove101B(void)
{
    BeatFallMove101B(cpu.x);
}

/*
 * @routine 0EBF:3F1 AimAwayThenDelay0EBF
 * @run 71:D3F1
 * @stop D422
 * WHAT IT DOES: Takes a speed by the player's side and a random delay.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimAwayThenDelay0EBF(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        FlyUntilCount0EBF(slot);
        return;
    }
    jsr_push(0xD3F9);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xD422);
    from_(COL(OBJ->vx_lo), slot, 0xD423);
    random_a(0xD40C);
    lda((uint8_t)(cpu.a & 0x07));
    tay_();
    from_(COL(OBJ->work_d), slot, 0xD426);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    abi_nz(INC8(OBJ->work_e[slot]));
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_AimAwayThenDelay0EBF(void)
{
    AimAwayThenDelay0EBF(cpu.x);
}

/*
 * @routine 0EBF:42E FlyUntilCount0EBF
 * @run 71:D42E
 * @stop D444
 * WHAT IT DOES: Animates and moves along X until OBJ_WORK_D runs out, then state 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyUntilCount0EBF(uint8_t slot)
{
    ldy(0x02);
    cpu.x = slot;
    jsr_push(0xD433);
    abi_FaceAndAnimate0EBF();
    jsr_pop();
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) == 0) {
        axis_move_exit_shim(ApplyVelocityX(slot));
        return;
    }
    state_(slot, 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_FlyUntilCount0EBF(void)
{
    FlyUntilCount0EBF(cpu.x);
}

/*
 * @routine 117D:19C LaunchAtPlayerSide117D
 * @run 71:C19C
 * @stop C1CA
 * WHAT IT DOES: Leaps by the player's side, frame $38, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LaunchAtPlayerSide117D(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        LandThenState3_117D(slot);
        return;
    }
    jsr_push(0xC1A4);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xC1CB);
    from_(COL(OBJ->vx_lo), slot, 0xC1CA);
    put_(COL(OBJ->vy_hi), slot, 0xFD);
    put_(COL(OBJ->vy_lo), slot, 0x80);
    WR8(OBJ->vy_lo[slot], 0);
    put_(COL(OBJ->frame), slot, 0x38);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_LaunchAtPlayerSide117D(void)
{
    LaunchAtPlayerSide117D(cpu.x);
}

/*
 * @routine 117D:1CE LandThenState3_117D
 * @run 71:C1CE
 * @stop C1E4
 * WHAT IT DOES: On landing, state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenState3_117D(uint8_t slot)
{
    jsr_push(0xC1D1);
    LandOnRowThenDebris117C(slot, cpu.y);
    jsr_pop();
    lda(0x0C);
    jsr_push(0xC1D6);
    mover_exit_shim(StopOnLandingFrontColumn(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    state_(slot, 0x03);
}

void abi_LandThenState3_117D(void)
{
    LandThenState3_117D(cpu.x);
}

/*
 * @routine 161B:741 LoadRandomPiece161B
 * @run 70:B741
 * @stop B773
 * WHAT IT DOES: Loads a piece with its frame and a speed from the table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadRandomPiece161B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallUnlimitedThenClear161B(slot);
        return;
    }
    load_record(slot, 0xB749);
    random_a(0xB74C);
    lda((uint8_t)(cpu.a & 0x03));
    add_a(0x13, false);
    WR8(OBJ->frame[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB774);
    from_(COL(OBJ->vx_lo), slot, 0xB773);
    from_(COL(OBJ->vy_hi), slot, 0xB776);
    from_(COL(OBJ->vy_lo), slot, 0xB775);
}

void abi_LoadRandomPiece161B(void)
{
    LoadRandomPiece161B(cpu.x);
}

/*
 * @routine 161B:793 FallUnlimitedThenClear161B
 * @run 70:B793
 * @stop B7A3
 * WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallUnlimitedThenClear161B(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0 && (cpu.p & P_N) == 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xB7A0);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_FallUnlimitedThenClear161B(void)
{
    FallUnlimitedThenClear161B(cpu.x);
}

/*
 * @routine 12DB:0A4 LoadPieceByWork12DB
 * @run 70:B0A4
 * @stop B0D0
 * WHAT IT DOES: Loads a piece with its frame and a speed from the table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadPieceByWork12DB(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a != 0) {
        FallUnlimitedThenClear12DB(slot);
        return;
    }
    load_record(slot, 0xB0AC);
    put_(COL(OBJ->frame), slot, 0x17);
    lda(RD8(OBJ->work_d[slot]));
    asl_();
    asl_();
    tay_();
    from_(COL(OBJ->vx_hi), slot, 0xB0D1);
    from_(COL(OBJ->vx_lo), slot, 0xB0D0);
    from_(COL(OBJ->vy_hi), slot, 0xB0D3);
    from_(COL(OBJ->vy_lo), slot, 0xB0D2);
}

void abi_LoadPieceByWork12DB(void)
{
    LoadPieceByWork12DB(cpu.x);
}

/*
 * @routine 12DB:110 FallUnlimitedThenClear12DB
 * @run 70:B110
 * @stop B120
 * WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallUnlimitedThenClear12DB(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0 && (cpu.p & P_N) == 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xB11D);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_FallUnlimitedThenClear12DB(void)
{
    FallUnlimitedThenClear12DB(cpu.x);
}

/*
 * @routine 05CB:79B ThrowOnCounts05CB
 * @run 70:B79B
 * @stop B7D7
 * WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnCounts05CB(uint8_t slot)
{
    cpu.y = 0;
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x3F));
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xB7D7 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB7D7 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x08);
        if (cpu.y >= 0x08) {
            return;
        }
    }
    throw_matched_(find20_, 0xB7B3, 0xB7BA, 0xB7BF, 0xB7DF, 0xB7D3);
}

void abi_ThrowOnCounts05CB(void)
{
    ThrowOnCounts05CB(cpu.x);
}

/*
 * @routine 09EB:4AB ThrowOnCounts09EB
 * @run 70:B4AB
 * @stop B4E7
 * WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnCounts09EB(uint8_t slot)
{
    cpu.y = 0;
    lda(RD8(OBJ->work_g[slot]));
    lda((uint8_t)(cpu.a & 0x1F));
    for (;;) {
        cmp(cpu.a, rd8((uint16_t)(0xB4E7 + cpu.y)));
        if (cpu.a == rd8((uint16_t)(0xB4E7 + cpu.y))) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x08);
        if (cpu.y >= 0x08) {
            return;
        }
    }
    throw_matched_(find_from30, 0xB4C3, 0xB4CA, 0xB4CF, 0xB4EF, 0xB4E3);
}

void abi_ThrowOnCounts09EB(void)
{
    ThrowOnCounts09EB(cpu.x);
}
