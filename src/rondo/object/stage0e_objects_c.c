/*
 * Routines of Stage 0E's overlays: object states, their jump tables and the pieces they fall or branch into, and the stage's scroll set-up.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_map.h"
#include "calls_b8.h"
#include "calls_b15.h"
#include "calls_b38.h"
#include "calls_b41.h"
#include "stage0a_objects_c.h"
#include "stage0e_objects_c.h"

static uint8_t side_of_player(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static uint8_t random_byte(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r.value;
}

static void apply_velocity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static void restart_animation_of(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* Points zTemp10-11 at the frame list and steps it; Y is left as the step leaves it. */
static FrameStep step_list(uint8_t slot, uint16_t list, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    cpu.y = y;
    return step;
}

static uint8_t distance_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d.distance;
}

static void set_velocity(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static void apply_velocity_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

static void negate_velocity_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

static bool find_slot(uint8_t *other, uint16_t ret)
{
    uint8_t a;
    bool found;

    jsr_push(ret);
    *other = FindFreeSlotFrom30(&a, &found);
    jsr_pop();
    return found;
}

static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

/* A word added to a pair of columns' bytes: the low byte first, the carry into the high byte. */
static void add_word(uint16_t low_column, uint16_t high_column, uint8_t slot, uint8_t low, uint8_t high)
{
    uint8_t byte;
    Sum sum;

    byte = RD8_IDX(low_column, slot);
    sum = add_bytes(byte, low, false);
    WR8_IDX(low_column, slot, sum.value);
    byte = RD8_IDX(high_column, slot);
    sum = add_bytes(byte, high, sum.carry);
    WR8_IDX(high_column, slot, sum.value);
}

/* A word taken from the speed word OBJ_WORK_G:H. */
static void slow_work_speed(uint8_t slot, uint8_t step)
{
    uint8_t byte;
    Sum sum;

    byte = RD8(OBJ->work_h[slot]);
    sum = sub_bytes(byte, step, true);
    WR8(OBJ->work_h[slot], sum.value);
    byte = RD8(OBJ->work_g[slot]);
    sum = sub_bytes(byte, 0, sum.carry);
    WR8(OBJ->work_g[slot], sum.value);
}

/* The velocity along the angle in OBJ_WORK_F at the speed in OBJ_WORK_G:H, and one move. */
static void fly_on_work_angle(uint8_t slot, uint16_t angle_ret, uint16_t move_ret)
{
    uint8_t angle;

    WR8(ZP->temp00, RD8(OBJ->work_h[slot]));
    WR8(ZP->temp01, RD8(OBJ->work_g[slot]));
    angle = RD8(OBJ->work_f[slot]);
    set_velocity(angle, slot, angle_ret);
    apply_velocity(slot, move_ret);
}

/*
 * Turns OBJ_WORK_F toward the point in zTemp08-0B by at most step (the angle kept a multiple of it by mask); true when
 * it is then within 4 of the angle wanted.
 */
static bool turn_to_point(uint8_t slot, uint8_t step, uint8_t mask, uint16_t angle_ret, uint16_t turn_ret)
{
    AngleExit aim;
    TurnAngleResult turn;
    uint8_t angle;

    jsr_push(angle_ret);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, step);
    WR8(ZP->temp01, RD8(OBJ->work_f[slot]));
    jsr_push(turn_ret);
    turn = TurnAngleToward();
    jsr_pop();
    angle = (uint8_t)((turn.equal ? turn.angle : turn.last.value) & mask);
    WR8(OBJ->work_f[slot], angle);
    return (uint8_t)(angle - RD8(ZP->temp02) + 0x04) < 0x08;
}

/* On course: the speed word OBJ_WORK_G:H goes up by step, held at the cap once at least that in both bytes. */
static void speed_up(uint8_t slot, uint8_t cap_high, uint8_t cap_low, uint8_t step)
{
    if (RD8(OBJ->work_g[slot]) >= cap_high && RD8(OBJ->work_h[slot]) >= cap_low) {
        WR8(OBJ->work_g[slot], cap_high);
        WR8(OBJ->work_h[slot], cap_low);
        return;
    }
    add_word(COL(OBJ->work_h), COL(OBJ->work_g), slot, step, 0);
}

/* The loaded stage's contact test at $AA35 for the object, the box size in zTemp08-09 already: C set on contact. */
static bool contact_with_player(uint8_t slot, uint16_t ret)
{
    cpu.x = slot;
    call_routine(ret, 0xAA35);
    return (cpu.p & P_C) != 0;
}

/* The player's side of the object, from bit 0 of SideOfPlayer's byte (LSR into C). */
static bool player_on_side(uint8_t slot, uint16_t ret)
{
    return side_of_player(slot, ret) != 0;
}

/* Negates OBJ_WORK_F when the player is on that side (CLA, SBC with the carry the LSR set). */
static void mirror_work_f(uint8_t slot, uint16_t ret)
{
    if (player_on_side(slot, ret)) {
        WR8(OBJ->work_f[slot], (uint8_t)(0 - RD8(OBJ->work_f[slot])));
    }
}

/* Y counts up from 0 as 5 is taken from value with borrow until it borrows; the first take has the carry given. */
static uint8_t fifths(uint8_t value, bool carry)
{
    uint8_t count = 0xFF;
    Sum sum = { 0 };

    do {
        count++;
        sum = sub_bytes(value, 0x05, carry);
        value = sum.value;
        carry = sum.carry;
    } while (carry);
    return count;
}

static void push_player_hold(void)
{
    uint8_t push;

    push = RD8(ZP->player_push);
    WR8(ZP->player_push, (uint8_t)(push & 0xF9));
    WR8(ZP->player_push_depth, 0);
}

/* The zero page byte at from added to one coordinate of an object, the carry into its high byte. */
static void add_zp_to_place(uint16_t low_column, uint16_t high_column, uint8_t slot, uint16_t from)
{
    uint8_t byte;
    Sum sum;

    byte = RD8_IDX(low_column, slot);
    sum = add_bytes(byte, rd8(from), false);
    WR8_IDX(low_column, slot, sum.value);
    byte = RD8_IDX(high_column, slot);
    sum = add_bytes(byte, 0, sum.carry);
    WR8_IDX(high_column, slot, sum.value);
}

/* A word added to one coordinate of an object; the immediate is the first operand, as the code loads it first. */
static void add_to_place(uint16_t low_column, uint16_t high_column, uint8_t slot, uint8_t low, uint8_t high)
{
    Sum sum;

    sum = add_bytes(low, RD8_IDX(low_column, slot), false);
    WR8_IDX(low_column, slot, sum.value);
    sum = add_bytes(high, RD8_IDX(high_column, slot), sum.carry);
    WR8_IDX(high_column, slot, sum.value);
}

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
 * Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
 */
enum {
    ResetScrollAndSetUpSection160EByEffect = 0x88CE,   /* 1 when the raster effect needs the second set-up, 0 not, for each zRasterEffect */
};

StageExit ResetScrollAndSetUpSection160E(void)
{
    return SetUpStageScrollTwiceAt(stage_regs_entry_shim(), ResetScrollAndSetUpSection160EByEffect, 0xA94C, 0xA9B1,
                                   LoadStageEntryU);
}

void abi_ResetScrollAndSetUpSection160E(void)
{
    stage_exit_shim(ResetScrollAndSetUpSection160E());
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    HeadForRandomPoint161BPoints = 0xB49E,   /* a point's X then Y, a word each, for each OBJ_WORK_I 0 to 7 */
};

void HeadForRandomPoint161B(uint8_t slot)
{
    uint8_t value, point;

    if (DEC8(OBJ->work_k[slot]) == 0) {
        value = random_byte(0xB3BF);
        WR8(OBJ->work_k[slot], (uint8_t)((value & 0x3F) + 0x60));
        WR8(OBJ->work_d[slot], 0x30);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x1F) == 0) {
        WR8(OBJ->facing_left[slot], side_of_player(slot, 0xB3DD));
    }
    (void)step_list(slot, 0xB52A, 0xB3ED);
    if (RD8(OBJ->work_j[slot]) == 0) {
        value = random_byte(0xB3F5);
        WR8(OBJ->work_j[slot], (uint8_t)((value & 0x3F) + 0x30));
        value = random_byte(0xB400);
        WR8(OBJ->work_i[slot], (uint8_t)(value & 0x07));
    }
    DEC8(OBJ->work_j[slot]);
    fly_on_work_angle(slot, 0xB418, 0xB41B);
    point = (uint8_t)(RD8(OBJ->work_i[slot]) << 2);
    WR8(ZP->temp08, rd8((uint16_t)(HeadForRandomPoint161BPoints + point)));
    WR8(ZP->temp09, rd8((uint16_t)(HeadForRandomPoint161BPoints + 1 + point)));
    WR8(ZP->temp0a, rd8((uint16_t)(HeadForRandomPoint161BPoints + 2 + point)));
    WR8(ZP->temp0b, rd8((uint16_t)(HeadForRandomPoint161BPoints + 3 + point)));
    if (turn_to_point(slot, 0x02, 0xFE, 0xB438, 0xB446)) {
        speed_up(slot, 0x01, 0xC0, 0x10);
        return;
    }
    if (RD8(OBJ->work_g[slot]) == 0 && RD8(OBJ->work_h[slot]) < 0x80) {
        return;
    }
    slow_work_speed(slot, 0x10);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void State6WhenBit7_161B(uint8_t slot)
{
    if ((RD8(OBJ->hit_status[slot]) & 0x80) != 0) {
        WR8(OBJ->state[slot], 0x06);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartWorkD50_161B(uint8_t slot)
{
    load_record(slot, 0xB7D6);
    WR8(OBJ->work_d[slot], 0x50);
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
 * Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
 * more (it ends an object's handler).
 */
void LandThenNextState161B(uint8_t slot, uint8_t column, bool carry)
{
    Mover mover;

    jsr_push(0xB7E7);
    mover = StopOnLanding(0x04, slot, column, carry);
    jsr_pop();
    if ((mover.hits & 0x01) != 0) {
        INC8(OBJ->state[slot]);
    }
}

void abi_LandThenNextState161B(void)
{
    LandThenNextState161B(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 161B:7ED DriftTowardUntilNear161B
 * @run 70:B7ED
 * WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E the side of the player, goes to state 3 once the
 * player is less than $4C away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriftTowardUntilNear161B(uint8_t slot)
{
    uint8_t distance;

    cpu.x = slot;                                     /* the animation reads X */
    call_routine(0xB7F0, 0xB807);                     /* AnimateThenDrift161C */
    WR8(OBJ->work_e[slot], side_of_player(slot, 0xB7F3));
    distance = distance_x(slot, 0xB7FB);
    if (distance < 0x4C) {
        WR8(OBJ->state[slot], 0x03);
    }
    CheckGroundAhead161C(slot, cpu.y, distance >= 0x4C);
}

void abi_DriftTowardUntilNear161B(void)
{
    DriftTowardUntilNear161B(cpu.x);
}

/*
 * @routine 161C:097 CheckGroundAhead161C
 * @run 70:B897
 * WHAT IT DOES: Probes the floor; unless all three columns have floor, or when a wall probe finds a wall, restarts
 * the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at zero restarts the animation in
 * state 4 (Stage 0E's overlay).
 * HOW: ProbeTerrain request 9, an AND of the three TileHit bytes, ProbeTerrain request $22, stores or DEC.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
 * more (it ends an object's handler).
 */
void CheckGroundAhead161C(uint8_t slot, uint8_t column, bool carry)
{
    uint8_t tile;
    bool blocked = true;

    WR8(ZP->product.mid, 0x04);
    cpu.y = column;
    abi_flag(P_C, carry);
    jsr_push(0xB8A0);
    probe_exit_shim(ProbeTerrain(0x09, slot, column, carry));    /* leaves the Y and C the second probe takes */
    jsr_pop();
    tile = RD8(LEVEL->tile_hit[0]);
    tile = (uint8_t)(tile & RD8(LEVEL->tile_hit[1]));
    tile = (uint8_t)(tile & RD8(LEVEL->tile_hit[2]));
    if ((tile & 0x01) != 0) {
        Probe wall;

        WR8(ZP->product.mid, 0x04);
        jsr_push(0xB8B6);
        wall = ProbeTerrain(0x22, slot, cpu.y, (cpu.p & P_C) != 0);
        jsr_pop();
        blocked = (wall.answer & 0x02) != 0;
    }
    if (blocked) {
        restart_animation_of(slot);
        WR8(OBJ->substate[slot], 0);
        WR8(OBJ->state[slot], 0x05);
        return;
    }
    if (DEC8(OBJ->work_d[slot]) == 0) {
        restart_animation_of(slot);
        WR8(OBJ->state[slot], 0x04);
    }
}

void abi_CheckGroundAhead161C(void)
{
    CheckGroundAhead161C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 161C:0DA DriftAwayUntilFar161C
 * @run 70:B8DA
 * WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E away from the player, goes to state 2 once the player
 * is $6C or more away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer flipped, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriftAwayUntilFar161C(uint8_t slot)
{
    uint8_t distance;

    cpu.x = slot;                                     /* the animation reads X */
    call_routine(0xB8DD, 0xB807);                     /* AnimateThenDrift161C */
    WR8(OBJ->work_e[slot], (uint8_t)(side_of_player(slot, 0xB8E0) ^ 0x01));
    distance = distance_x(slot, 0xB8EA);
    if (distance >= 0x6C) {
        WR8(OBJ->state[slot], 0x02);
    }
    CheckGroundAhead161C(slot, cpu.y, distance >= 0x6C);
}

void abi_DriftAwayUntilFar161C(void)
{
    DriftAwayUntilFar161C(cpu.x);
}

/*
 * @routine 161C:17D LandThenNextSubstate161C
 * @run 70:B97D
 * WHAT IT DOES: Falls and lands with probe height 4, stepping the substate on when it lands (Stage 0E's overlay).
 * HOW: StopOnLanding's carry, INC.
 * WAITS: no.
 * Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
 * more (it ends an object's handler).
 */
void LandThenNextSubstate161C(uint8_t slot, uint8_t column, bool carry)
{
    Mover mover;

    jsr_push(0xB982);
    mover = StopOnLanding(0x04, slot, column, carry);
    jsr_pop();
    if ((mover.hits & 0x01) != 0) {
        INC8(OBJ->substate[slot]);
    }
}

void abi_LandThenNextSubstate161C(void)
{
    LandThenNextSubstate161C(cpu.x, cpu.y, (cpu.p & P_C) != 0);
}

/*
 * @routine 161C:41A StepTowardUntilNear161C
 * @run 70:BC1A
 * WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E the same, goes to
 * state 5 once the player is less than $4C away, then counts down (CountDownToState6_161C) (Stage 0E's overlay).
 * HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepTowardUntilNear161C(uint8_t slot)
{
    uint8_t side;

    cpu.x = slot;                                     /* the list and probe read X */
    call_routine(0xBC1D, 0xBC37);                     /* ListByStateThenProbe161C */
    side = side_of_player(slot, 0xBC20);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_e[slot], side);
    if (distance_x(slot, 0xBC2B) < 0x4C) {
        WR8(OBJ->state[slot], 0x05);
    }
    CountDownToState6_161C(slot);
}

void abi_StepTowardUntilNear161C(void)
{
    StepTowardUntilNear161C(cpu.x);
}

/*
 * @routine 161C:47F CountDownToState6_161C
 * @run 70:BC7F
 * WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 goes to state 6, substate 0 (Stage 0E's overlay).
 * HOW: DEC or stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountDownToState6_161C(uint8_t slot)
{
    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    WR8(OBJ->state[slot], 0x06);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepAwayUntilFar161C(uint8_t slot)
{
    uint8_t side;

    cpu.x = slot;                                     /* the list and probe read X */
    call_routine(0xBC94, 0xBC37);                     /* ListByStateThenProbe161C */
    side = side_of_player(slot, 0xBC97);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_e[slot], (uint8_t)(side ^ 0x01));
    if (distance_x(slot, 0xBCA4) >= 0x6C) {
        WR8(OBJ->state[slot], 0x04);
    }
    CountDownToState6_161C(slot);
}

void abi_StepAwayUntilFar161C(void)
{
    StepAwayUntilFar161C(cpu.x);
}

/*
 * @routine 161C:4C8 AlternateSubstate1Or2_161C
 * @run 70:BCC8
 * WHAT IT DOES: Restarts the animation and goes to substate 1 or 2 by OBJ_WORK_G's bit 0, counting OBJ_WORK_G up
 * (Stage 0E's overlay).
 * HOW: Stores, an AND and INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AlternateSubstate1Or2_161C(uint8_t slot)
{
    restart_animation_of(slot);
    WR8(OBJ->substate[slot], (uint8_t)((RD8(OBJ->work_g[slot]) & 0x01) + 1));
    INC8(OBJ->work_g[slot]);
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
 * Entry: X the object. Exit: C set (true) with one found, its slot in OBJ_WORK_L; its caller (HitCheckByState161C)
 * reads C only.
 */
bool FindObjectNear161C(uint8_t slot)
{
    uint8_t other, high, offset, apart;

    for (other = 1; other < 0x10; other++) {
        if (RD8(OBJ->kind[other]) == 0) {
            continue;
        }
        high = RD8(OBJ->x_hi[other]);
        high = (uint8_t)(high | RD8(OBJ->y_hi[other]));
        if (high != 0) {
            continue;
        }
        WR8(ZP->temp00, RD8(OBJ->hitbox_dx[other]));
        if (RD8(OBJ->facing_left[other]) != 0) {
            offset = RD8(ZP->temp00);
            WR8(ZP->temp00, (uint8_t)((offset ^ 0xFF) + 1));
        }
        apart = RD8(OBJ->x_lo[other]);
        apart = (uint8_t)(apart + RD8(ZP->temp00));
        {
            uint8_t mine = RD8(OBJ->x_lo[slot]);

            apart = apart >= mine ? (uint8_t)(apart - mine) : (uint8_t)(((uint8_t)(apart - mine) ^ 0xFF) + 1);
        }
        if (apart >= 0x3C) {
            continue;
        }
        apart = RD8(OBJ->y_lo[other]);
        {
            uint8_t mine = RD8(OBJ->y_lo[slot]);

            apart = apart >= mine ? (uint8_t)(apart - mine) : (uint8_t)(((uint8_t)(apart - mine) ^ 0xFF) + 1);
        }
        if (apart >= 0x30) {
            continue;
        }
        WR8(OBJ->work_l[slot], other);
        return true;
    }
    return false;
}

void abi_FindObjectNear161C(void)
{
    abi_flag(P_C, FindObjectNear161C(cpu.x));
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WaitLevelWithPlayer161D(uint8_t slot)
{
    PlayerDistance d;

    WR8(OBJ->facing_left[slot], side_of_player(slot, 0xC08C));
    if (RD8(OBJ->substate[slot]) != 0) {
        StartKind4BAtListEnd161D(slot);
        return;
    }
    (void)step_list(slot, 0xC0B2, 0xC0A1);
    jsr_push(0xC0A4);
    d = DistanceYToPlayer(slot);
    jsr_pop();
    if (d.distance < 0x18) {
        restart_animation_of(slot);
        INC8(OBJ->substate[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartKind4BAtListEnd161D(uint8_t slot)
{
    if (step_list(slot, 0xC0DB, 0xC0C8) != FRAME_LIST_ENDED) {
        return;
    }
    jsr_push(0xC0CF);
    ClearObjectInY(0x12);
    jsr_pop();
    start_at_place(0x4B, slot, 0x12, 0xC0D4);
    INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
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
 * Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
void CountDownThenState3_161D(uint8_t slot, uint8_t y)
{
    if ((RD8(OBJ->work_e[slot]) & 0x07) == 0) {
        jsr_push(0xC0FC);
        (void)SoundIfOnFirstScreen(0x22, slot, y);
        jsr_pop();
    }
    if (DEC8(OBJ->work_k[slot]) != 0) {
        HeadForPointByArg161D(slot);
        return;
    }
    restart_animation_of(slot);
    WR8(OBJ->work_k[slot], 0xC0);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0x04);
}

void abi_CountDownThenState3_161D(void)
{
    CountDownThenState3_161D(cpu.x, cpu.y);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    HeadForPointByArg161DPoints = 0xC1C8,   /* the point's X then Y in the level, a word each, per OBJ_START_ARG */
};

void HeadForPointByArg161D(uint8_t slot)
{
    uint8_t point, value;

    WR8(OBJ->facing_left[slot], side_of_player(slot, 0xC11A));
    (void)step_list(slot, 0xC1D0, 0xC12A);
    fly_on_work_angle(slot, 0xC13A, 0xC13D);
    point = (uint8_t)(RD8(OBJ->start_arg[slot]) << 2);
    WR8(ZP->temp08, rd8((uint16_t)(HeadForPointByArg161DPoints + point)));
    WR8(ZP->temp09, rd8((uint16_t)(HeadForPointByArg161DPoints + 1 + point)));
    value = rd8((uint16_t)(HeadForPointByArg161DPoints + 2 + point));
    WR8(ZP->temp0a, (uint8_t)(value - RD8(SCROLL->y_lo[0])));
    value = rd8((uint16_t)(HeadForPointByArg161DPoints + 3 + point));
    WR8(ZP->temp0b, (uint8_t)(value - RD8(SCROLLE->y_hi_screen[0])));
    if (turn_to_point(slot, 0x04, 0xFC, 0xC162, 0xC170)) {
        speed_up(slot, 0x02, 0x40, 0x18);
        return;
    }
    if (RD8(OBJ->work_g[slot]) == 0 && RD8(OBJ->work_h[slot]) < 0xE0) {
        return;
    }
    slow_work_speed(slot, 0x10);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ClearHoldSetRise161D(uint8_t slot)
{
    WR8(OBJ->work_n[slot], 0);
    WR8(OBJ->work_k[slot], 0xC0);
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->vy_hi[slot], 0xFC);
    INC8(OBJ->substate[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void MoveWhileAbovePlayer161D(uint8_t slot)
{
    SideResult side;

    (void)step_list(slot, 0xC238, 0xC24E);
    jsr_push(0xC251);
    HoldPlayerOnLightHit161D(slot);
    jsr_pop();
    apply_velocity(slot, 0xC254);
    if (RD8(OBJ->work_n[slot]) != 0) {
        WR8(OBJ->work_d[slot], 0x30);
        WR8(OBJ->substate[slot], 0x05);
        return;
    }
    jsr_push(0xC267);
    side = SideOfPlayer(slot);
    jsr_pop();
    if ((side.sides & 0x02) != 0) {
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
    }
    restart_animation_of(slot);
    WR8(OBJ->work_d[slot], 0x18);
    INC8(OBJ->substate[slot]);
}

void abi_MoveWhileAbovePlayer161D(void)
{
    MoveWhileAbovePlayer161D(cpu.x);
}

/*
 * @routine 161D:292 HeadForPointThenState2_161D
 * @run 71:C292
 * WHAT IT DOES: Runs HeadForPointByArg161D and counts OBJ_WORK_D down; at zero goes to state 2, substate 0 (Stage
 * 0E's overlay).
 * HOW: A call, DEC, stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void HeadForPointThenState2_161D(uint8_t slot)
{
    jsr_push(0xC295);
    HeadForPointByArg161D(slot);
    jsr_pop();
    if (DEC8(OBJ->work_d[slot]) == 0) {
        WR8(OBJ->state[slot], 0x02);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    RiseFacingByArg161DFacings = 0xC308,   /* OBJ_FACING_LEFT for each OBJ_START_ARG */
};

void RiseFacingByArg161D(uint8_t slot)
{
    uint8_t arg;

    (void)step_list(slot, 0xC238, 0xC2E0);
    jsr_push(0xC2E3);
    HoldPlayerOnLightHit161D(slot);
    jsr_pop();
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->facing_left[slot], rd8((uint16_t)(RiseFacingByArg161DFacings + arg)));
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0x00);
    apply_velocity_y(slot, 0xC2F9);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        restart_animation_of(slot);
        INC8(OBJ->substate[slot]);
    }
}

void abi_RiseFacingByArg161D(void)
{
    RiseFacingByArg161D(cpu.x);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    LaunchPlayerAtStep3_161DSpeeds = 0xC362,   /* the player's X speed for each OBJ_START_ARG, a word each */
};

void LaunchPlayerAtStep3_161D(uint8_t slot)
{
    uint8_t entry;
    FrameStep step;

    if (RD8(OBJ->anim_step[slot]) < 0x03) {
        jsr_push(0xC314);
        HoldPlayerOnLightHit161D(slot);
        jsr_pop();
    }
    step = step_list(slot, 0xC351, 0xC31F);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->work_d[slot], 0x40);
        WR8(OBJ->substate[slot], 0x03);
        return;
    }
    if (step != FRAME_CHANGED || RD8(OBJ->anim_step[slot]) != 0x03) {
        return;
    }
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(OBJ->vx_lo[0], rd8((uint16_t)(LaunchPlayerAtStep3_161DSpeeds + entry)));
    WR8(OBJ->vx_hi[0], rd8((uint16_t)(LaunchPlayerAtStep3_161DSpeeds + 1 + entry)));
    WR8(OBJ->vy_hi[0], 0xF9);
    WR8(OBJ->vy_lo[0], 0x00);
}

void abi_LaunchPlayerAtStep3_161D(void)
{
    LaunchPlayerAtStep3_161D(cpu.x);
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
 * Entry: X the object. Exit: X kept; its callers read nothing more.
 */
enum {
    HoldPlayerOnLightHit161DTargets = 0xC59A,   /* added to the X offset for the test, per OBJ_START_ARG: the offset aimed at, negated */
    HoldPlayerOnLightHit161DSteps = 0xC5A2,   /* the step for an offset not yet there: -1 when above it, +1 when below */
};

void HoldPlayerOnLightHit161D(uint8_t slot)
{
    uint8_t value, arg, off, step;

    if (RD8(ZP->game_sub_mode) == 0x04) {
        return;
    }
    if (RD8(OBJ->work_n[slot]) == 0) {
        value = RD8(OBJ->hit_taken[slot]);
        if (value == 0 || value >= 0x05) {
            return;
        }
        value = RD8(OBJ->x_lo[0]);
        WR8(OBJ->work_o[slot], (uint8_t)(value - RD8(OBJ->x_lo[slot])));
        value = RD8(OBJ->y_lo[0]);
        WR8(OBJ->work_p[slot], (uint8_t)(value - RD8(OBJ->y_lo[slot])));
        WR8(OBJ->work_n[slot], 0x01);
        return;
    }
    jsr_push(0xC53A);
    (void)CopyObjectPlace(slot, 0);                   /* the player to the object's place, then moved off by the offset */
    jsr_pop();
    WR8(OBJ->vx_hi[0], RD8(OBJ->work_o[slot]));
    WR8(OBJ->vy_hi[0], RD8(OBJ->work_p[slot]));
    apply_velocity(0, 0xC54A);
    arg = RD8(OBJ->start_arg[slot]);
    value = RD8(OBJ->work_o[slot]);
    off = (uint8_t)(value + rd8((uint16_t)(HoldPlayerOnLightHit161DTargets + arg)));
    if (off != 0) {
        step = (uint8_t)(off >> 7);
        value = RD8(OBJ->work_o[slot]);
        WR8(OBJ->work_o[slot], (uint8_t)(value + rd8((uint16_t)(HoldPlayerOnLightHit161DSteps + step))));
    }
    off = (uint8_t)(RD8(OBJ->work_p[slot]) - 0x20);
    if (off != 0) {
        step = (uint8_t)(off >> 7);
        value = RD8(OBJ->work_p[slot]);
        WR8(OBJ->work_p[slot], (uint8_t)(value + rd8((uint16_t)(HoldPlayerOnLightHit161DSteps + step))));
    }
    WR8(OBJ->vx_hi[0], RD8(OBJ->vx_hi[22]));
    WR8(OBJ->vx_lo[0], RD8(OBJ->vx_lo[22]));
    WR8(OBJ->vy_hi[0], 0xFF);
    WR8(OBJ->vy_lo[0], 0);
    WR8(OBJ->work_e[0], 0x02);
    WR8(OBJ->work_f[0], 0);
}

void abi_HoldPlayerOnLightHit161D(void)
{
    HoldPlayerOnLightHit161D(cpu.x);
}

/*
 * @routine 161D:701 SubstateByCount161D
 * @run 71:C701
 * WHAT IT DOES: Restarts the animation and goes to the substate a table gives by OBJ_WORK_G's low three bits,
 * counting OBJ_WORK_G up (Stage 0E's overlay).
 * HOW: Stores, a table read, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SubstateByCount161DSubstates = 0xC717,   /* the substate for each count 0 to 7 */
};

void SubstateByCount161D(uint8_t slot)
{
    uint8_t count;

    restart_animation_of(slot);
    count = (uint8_t)(RD8(OBJ->work_g[slot]) & 0x07);
    WR8(OBJ->substate[slot], rd8((uint16_t)(SubstateByCount161DSubstates + count)));
    INC8(OBJ->work_g[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    SpeedByFacing161DSpeeds = 0xC7A2,   /* the X speed for facing right, then left, a word each */
};

void SpeedByFacing161D(uint8_t slot)
{
    uint8_t entry;

    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(SpeedByFacing161DSpeeds + entry)));
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(SpeedByFacing161DSpeeds + 1 + entry)));
    INC8(OBJ->substate[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    StartDelayedFallByArg161EWaits = 0xC943,   /* OBJ_WORK_D, the frames before the fall, for each OBJ_START_ARG */
};

void StartDelayedFallByArg161E(uint8_t slot)
{
    uint8_t arg;

    if (RD8(OBJ->state[slot]) != 0) {
        FallSpawningKind9B161E(slot);
        return;
    }
    load_record(slot, 0xC92D);
    WR8(OBJ->sprite_attr[slot], 0x10);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->work_d[slot], rd8((uint16_t)(StartDelayedFallByArg161EWaits + arg)));
    WR8(OBJ->frame[slot], (uint8_t)(arg + 0x74));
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    FallSpawningKind9B161EOffsets = 0xC9A0,   /* the new object's X then Y offset in pixels, a pair per OBJ_START_ARG */
};

void FallSpawningKind9B161E(uint8_t slot)
{
    uint8_t wave, other, entry, kept;

    if (RD8(OBJ->work_d[slot]) != 0) {
        DEC8(OBJ->work_d[slot]);
        return;
    }
    add_word(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x10, 0);
    apply_velocity_y(slot, 0xC966);
    wave = (uint8_t)(RD8(ZP->wave_counter) & 0x07);
    if (wave != RD8(OBJ->start_arg[slot])) {
        return;
    }
    if (!find_slot(&other, 0xC972)) {
        return;
    }
    start_at_place(0x9B, slot, other, 0xC979);
    WR8(OBJ->facing_left[other], RD8(OBJ->facing_left[slot]));
    push8(slot);
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    WR8(OBJ->vx_hi[other], rd8((uint16_t)(FallSpawningKind9B161EOffsets + entry)));
    WR8(OBJ->vy_hi[other], rd8((uint16_t)(FallSpawningKind9B161EOffsets + 1 + entry)));
    if (RD8(OBJ->facing_left[other]) != 0) {
        negate_velocity_x(other, 0xC99A);
    }
    apply_velocity(other, 0xC99D);
    kept = pull8();
    cpu.x = kept;
}

void abi_FallSpawningKind9B161E(void)
{
    FallSpawningKind9B161E(cpu.x);
}

/*
 * @routine 161E:277 CountDownSpawning161E
 * @run 71:CA77
 * WHAT IT DOES: Counts OBJ_WORK_E down; past 0 runs Frame5NextState161E; at $20 and every eighth count below it
 * runs into StartKindA2AtCountHeight161E (Stage 0E's overlay).
 * HOW: DEC, compares with $FF and $21, an AND of the low three bits.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountDownSpawning161E(uint8_t slot)
{
    uint8_t count;

    DEC8(OBJ->work_e[slot]);
    count = RD8(OBJ->work_e[slot]);
    if (count == 0xFF) {
        Frame5NextState161E(slot);
        return;
    }
    if (count >= 0x21 || (count & 0x07) != 0) {
        return;
    }
    StartKindA2AtCountHeight161E(slot);               /* falls into it */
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    CountDownSpawning161EHeights = 0xCBD4,   /* Y by the count over 8 */
};

void StartKindA2AtCountHeight161E(uint8_t slot)
{
    uint8_t other, height, kept;

    if (!find_slot(&other, 0xCA8C)) {
        return;
    }
    start_at_place(0xA2, slot, other, 0xCA93);
    height = (uint8_t)(RD8(OBJ->work_e[slot]) >> 3);
    push8(slot);
    WR8(OBJ->y_lo[other], rd8((uint16_t)(CountDownSpawning161EHeights + height)));
    kept = pull8();
    cpu.x = kept;
}

void abi_StartKindA2AtCountHeight161E(void)
{
    StartKindA2AtCountHeight161E(cpu.x);
}

/*
 * @routine 161E:2A3 Frame5NextState161E
 * @run 71:CAA3
 * WHAT IT DOES: Sets frame 5, steps the state on and clears OBJ_WORK_E (Stage 0E's overlay).
 * HOW: Stores and INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void Frame5NextState161E(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x05);
    INC8(OBJ->state[slot]);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SinkSpawningKindA2_161E(uint8_t slot)
{
    uint8_t other, value;

    if (RD8(OBJ->work_e[slot]) == 0) {
        cpu.x = slot;                                 /* the fill reads X */
        call_routine(0xCAB7, 0xCD3C);                 /* FillFourColumns161E */
    }
    add_word(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x02, 0);
    apply_velocity_y(slot, 0xCACA);
    INC8(OBJ->work_e[slot]);
    if ((RD8(OBJ->work_e[slot]) & 0x3F) == 0) {
        INC8(OBJ->frame[slot]);
        if (RD8(OBJ->frame[slot]) == 0x08) {
            DEC8(OBJ->frame[slot]);
        }
    }
    WR8(ZP->temp08, 0x19);
    WR8(ZP->temp09, 0x36);
    (void)contact_with_player(slot, 0xCAEC);
    if ((RD8(OBJ->work_e[slot]) & 0x07) == 0 && find_slot(&other, 0xCAF6)) {
        start_at_place(0xA2, slot, other, 0xCAFD);
        value = random_byte(0xCB00);
        WR8(ZP->temp00, (uint8_t)((value & 0x0F) + 0x08));
        value = random_byte(0xCB0A);
        WR8(ZP->temp01, (uint8_t)((value & 0x0F) + 0x18));
        add_zp_to_place(COL(OBJ->x_lo), COL(OBJ->x_hi), other, ADDR_OF8(ZP->temp00));
        add_zp_to_place(COL(OBJ->y_lo), COL(OBJ->y_hi), other, ADDR_OF8(ZP->temp01));
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        ClearObject(slot);                            /* a tail jump */
    }
}

void abi_SinkSpawningKindA2_161E(void)
{
    SinkSpawningKindA2_161E(cpu.x);
}

/*
 * @routine 161E:38C WaitPlayerNearThenCount161E
 * @run 71:CB8C
 * WHAT IT DOES: Runs DrawColumnWhenReady161E; with OBJ_WORK_D 2 and the player less than $24 away along X, sets
 * OBJ_WORK_E $21 and steps the state on (Stage 0E's overlay).
 * HOW: A call, compares, DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WaitPlayerNearThenCount161E(uint8_t slot)
{
    cpu.x = slot;                                     /* the draw reads X */
    call_routine(0xCB8F, 0xCD5A);                     /* DrawColumnWhenReady161E */
    if (RD8(OBJ->work_d[slot]) != 0x02) {
        return;
    }
    if (distance_x(slot, 0xCB99) < 0x24) {
        WR8(OBJ->work_e[slot], 0x21);
        INC8(OBJ->state[slot]);
    }
}

void abi_WaitPlayerNearThenCount161E(void)
{
    WaitPlayerNearThenCount161E(cpu.x);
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
 * Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
void SinkAsSlopedBlock161E(uint8_t slot, uint8_t y)
{
    uint8_t list, frame, value, distance, byte;

    if (RD8(OBJ->work_h[slot]) == 0) {
        if (RD8(OBJ->work_e[slot]) == 0) {
            WR8(OBJ->y_lo[slot], 0x9A);
            DEC8(OBJ->x_lo[slot]);
            WR8(OBJ->frame[slot], 0x09);
            push8(slot);
            list = (uint8_t)(((RD8(OBJ->start_arg[slot]) >> 2) & 0x03) + 0x85);
            jsr_push(0xCC0F);
            (void)StartListChannelKind2(list, 0x01);
            jsr_pop();
            slot = pull8();
            cpu.x = slot;
            sound(0x86, slot, y, 0xCC15);
            if ((RD8(OBJ->work_g[slot]) & 0x80) != 0) {
                for (byte = 0x6B; byte <= 0x6E; byte++) {
                    wr8((uint16_t)(SaveBuffer + byte), 0);
                }
            }
        }
        if (RD8(OBJ->work_e[slot]) == 0x01) {
            INC8(OBJ->work_h[slot]);
        }
    }
    INC8(OBJ->work_e[slot]);
    add_word(COL(OBJ->vy_lo), COL(OBJ->vy_hi), slot, 0x02, 0);
    apply_velocity_y(slot, 0xCC46);
    if ((RD8(OBJ->work_e[slot]) & 0x3F) == 0) {
        INC8(OBJ->frame[slot]);
        frame = RD8(OBJ->frame[slot]);
        if (frame == 0x0A) {
            WR8(OBJ->y_lo[slot], (uint8_t)(RD8(OBJ->y_lo[slot]) + 0x04));
        } else if (frame == 0x0B) {
            WR8(OBJ->y_lo[slot], (uint8_t)(RD8(OBJ->y_lo[slot]) + 0x18));
        }
    }
    frame = RD8(OBJ->frame[slot]);
    if (frame > 0x0B) {
        ClearObject(slot);                            /* a tail jump */
        return;
    }
    if (frame == 0x0B) {
        WR8(OBJ->hitbox_dx[slot], 0x07);
        WR8(OBJ->work_f[slot], distance_x(slot, 0xCC8D));
        if (player_on_side(slot, 0xCC93)) {
            WR8(OBJ->work_f[slot], (uint8_t)(0 - RD8(OBJ->work_f[slot])));
        } else {
            value = RD8(OBJ->work_f[slot]);
            if (value >= 0x16) {
                WR8(OBJ->work_f[slot], (uint8_t)(0x2C - RD8(OBJ->work_f[slot])));
            }
            if (RD8(OBJ->work_f[slot]) >= 0x08) {
                WR8(OBJ->work_f[slot], 0x08);
            }
        }
        WR8(ZP->temp09, (uint8_t)(RD8(OBJ->work_f[slot]) + 0x3D));
        WR8(ZP->temp08, 0x36);
    } else if (RD8(OBJ->frame[slot]) == 0x0A) {
        Sum sum;

        WR8(OBJ->hitbox_dx[slot], 0x07);
        distance = distance_x(slot, 0xCCD1);
        if (distance >= 0x20) {
            distance = 0x20;
        }
        WR8(OBJ->work_f[slot], distance);
        mirror_work_f(slot, 0xCCDD);
        sum = add_bytes(RD8(OBJ->work_f[slot]), 0x3D, false);
        value = fifths((uint8_t)(sum.value << 1), (sum.value & 0x80) != 0);
        WR8(ZP->temp09, (uint8_t)(value + 0x0E));
        WR8(ZP->temp08, 0x36);
    } else {
        Sum sum;

        WR8(OBJ->hitbox_dx[slot], 0x04);
        WR8(OBJ->work_f[slot], distance_x(slot, 0xCD09));
        mirror_work_f(slot, 0xCD0F);
        sum = add_bytes(RD8(OBJ->work_f[slot]), 0x3C, false);
        value = fifths(sum.value, sum.carry);
        WR8(ZP->temp09, (uint8_t)(value + 0x1B));
        WR8(ZP->temp08, 0x38);
    }
    (void)contact_with_player(slot, 0xCD33);
    push_player_hold();
}

void abi_SinkAsSlopedBlock161E(void)
{
    SinkAsSlopedBlock161E(cpu.x, cpu.y);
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
 * Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
 * object's handler).
 */
enum {
    HitCountdownThenTileRows161EAddresses = 0xD02C,   /* the VRAM address for each OBJ_WORK_D 0 to 6, a word each */
};

void HitCountdownThenTileRows161E(uint8_t slot, uint8_t y)
{
    uint8_t state, other, entry, nz;
    bool carry;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);    /* a tail jump */
        return;
    }
    if (state == 1) {
        if (RD8(OBJ->hit_taken[slot]) != 0x05) {
            return;
        }
        WR8(OBJ->invuln_timer[slot], 0x10);
        DEC8(OBJ->frame[slot]);
        entry = RD8(OBJ->frame[slot]);
        if (entry == 0x31) {
            sound(0x85, slot, y, 0xCFC7);
            INC8(OBJ->state[slot]);
            return;
        }
        if (entry < 0x31) {
            WR8(OBJ->frame[slot], 0x36);
        }
        return;
    }
    if (state == 2) {
        cpu.x = slot;                                 /* the list step reads X */
        call_routine(0xCFD1, 0xD03A);                 /* StepList161F_03A: C when the frame changed */
        if ((cpu.p & P_C) == 0) {
            return;
        }
        if (RD8(OBJ->work_d[slot]) != 0x07) {
            jsr_push(0xCFDD);
            SelectVramWriteAddress();
            jsr_pop();
            entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 1);
            WR8(VDC->data_lo, rd8((uint16_t)(HitCountdownThenTileRows161EAddresses + entry)));
            WR8(VDC->data_hi, rd8((uint16_t)(HitCountdownThenTileRows161EAddresses + 1 + entry)));
            jsr_push(0xCFF1);
            SelectVramData();
            jsr_pop();
            st1(0x11);
            st2(0x01);
            st1(0x11);
            st2(0x01);
            INC8(OBJ->work_d[slot]);
            return;
        }
        if (find_slot(&other, 0xD000)) {
            start_at_place(0xC0, slot, other, 0xD007);
            WR8(OBJ->sprite_set[other], 0x06);
            WR8(OBJ->frame[other], 0x36);
            WR8(OBJ->frame[slot], 0);
        }
        INC8(OBJ->state[slot]);
    } else {
        if (RD8(OBJ->y_hi[slot]) != 0xFF) {
            return;
        }
        if ((RD8(OBJ->y_lo[slot]) & 0x80) == 0) {
            return;
        }
    }
    jsr_push(0xD02B);
    (void)DrawTileScript(0x0F, 0);
    jsr_pop();
}

void abi_HitCountdownThenTileRows161E(void)
{
    HitCountdownThenTileRows161E(cpu.x, cpu.y);
}

/*
 * @routine 161F:292 StartOnly161F
 * @run 71:D292
 * WHAT IT DOES: In state 0 starts the object; in any other state does nothing (Stage 0E's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartOnly161F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD29A);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CopySlotsFlipped161F(uint8_t slot)
{
    uint8_t screen, to, from;
    bool copied;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD2A3);
        WR8(OBJ->frame[slot], 0);
        WR8(OBJ->anim_timer[slot], 0x09);
        return;
    }
    screen = RD8(SCROLLE->x_hi_screen[0]);
    if (screen == 0x04 || screen == 0x00) {
        ClearSlotsToEnd161F(slot);
        return;
    }
    jsr_push(0xD2BA);
    copied = ScrollInWindow161F();
    jsr_pop();
    if (copied) {
        AnimateCopyOfPlayer161F(slot);
        return;
    }
    push8(slot);                                      /* pulled by RestoreXReturn161F */
    to = (uint8_t)(slot + 1);
    from = 0;
    for (;;) {
        jsr_push(0xD2C5);
        copied = CopySlotSpriteFlipped161F(to, from);
        jsr_pop();
        if (copied) {
            to++;
            if (to == 0x4F) {
                RestoreXReturn161F();
                return;
            }
        }
        from++;
        if (from == 0x10) {
            BlankFramesToEnd161F(to);
            return;
        }
    }
}

void abi_CopySlotsFlipped161F(void)
{
    CopySlotsFlipped161F(cpu.x);
}

/*
 * @routine 161F:2D3 RestoreXReturn161F
 * @run 71:D2D3
 * WHAT IT DOES: Takes X back from the stack and returns: the end of CopySlotsFlipped161F's loops (Stage 0E's
 * overlay).
 * HOW: PLX and RTS.
 * WAITS: no.
 * Entry: the object's slot on the stack. Exit: X that slot.
 */
void RestoreXReturn161F(void)
{
    cpu.x = pull8();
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ClearSlotsToEnd161F(uint8_t slot)
{
    uint8_t other = slot;

    do {
        jsr_push(0xD2DA);
        ClearObjectInY(other);
        jsr_pop();
        other++;
    } while (other != 0x4F);
}

void abi_ClearSlotsToEnd161F(void)
{
    ClearSlotsToEnd161F(cpu.x);
}

/*
 * @routine 161F:2E0 BlankFramesToEnd161F
 * @run 71:D2E0
 * WHAT IT DOES: Sets frame 0 in slot X and every slot after it to $4E, then takes X back (RestoreXReturn161F)
 * (Stage 0E's overlay).
 * HOW: A loop of stores.
 * WAITS: no.
 * Entry: X the first slot to blank; the object's slot on the stack. Exit: X the object (pulled).
 */
void BlankFramesToEnd161F(uint8_t from)
{
    do {
        WR8(OBJ->frame[from], 0);
        from++;
    } while (from != 0x4F);
    RestoreXReturn161F();
}

void abi_BlankFramesToEnd161F(void)
{
    BlankFramesToEnd161F(cpu.x);
}

/*
 * @routine 161F:2EA ScrollInWindow161F
 * @run 71:D2EA
 * WHAT IT DOES: Says whether the scroll is on screen 1 with ScrollXLo from $A8 to $E7 (Stage 0E's overlay).
 * HOW: Compares of ScrollXHiScreen and ScrollXLo.
 * WAITS: no.
 * Entry: none. Exit: C set (true) with the scroll in the window; its caller reads C only.
 */
bool ScrollInWindow161F(void)
{
    uint8_t x;

    if (RD8(SCROLLE->x_hi_screen[0]) != 0x01) {
        return false;
    }
    x = RD8(SCROLL->x_lo[0]);
    return x >= 0xA8 && x < 0xE8;
}

void abi_ScrollInWindow161F(void)
{
    abi_flag(P_C, ScrollInWindow161F());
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    AnimateCopyOfPlayer161FSteps = 0xD33E,   /* pairs per step: frames to hold, then the slot's frame (1 to 6); a hold of 0 restarts */
};

void AnimateCopyOfPlayer161F(uint8_t slot)
{
    uint8_t entry, hold, next;

    entry = (uint8_t)(RD8(OBJ->anim_step[slot]) << 1);
    WR8(OBJ->frame[slot + 1], rd8((uint16_t)(AnimateCopyOfPlayer161FSteps + 1 + entry)));
    WR8(OBJ->sprite_set[slot + 1], 0x08);
    if (DEC8(OBJ->anim_timer[slot]) == 0) {
        INC8(OBJ->anim_step[slot]);
        entry = (uint8_t)(RD8(OBJ->anim_step[slot]) << 1);
        hold = rd8((uint16_t)(AnimateCopyOfPlayer161FSteps + entry));
        WR8(OBJ->anim_timer[slot], hold);
        if (hold == 0) {
            WR8(OBJ->anim_timer[slot], 0x09);
            WR8(OBJ->anim_step[slot], 0);
        }
    }
    push8(slot);                                      /* pulled by RestoreXReturn161F */
    next = (uint8_t)(slot + 1);
    jsr_push(0xD333);
    (void)CopyPlaceFlipped161F(next, 0);
    jsr_pop();
    RMW8(OBJ->facing_left[next], facing, facing ^ 0x01);
    BlankFramesToEnd161F((uint8_t)(next + 1));
}

void abi_AnimateCopyOfPlayer161F(void)
{
    AnimateCopyOfPlayer161F(cpu.x);
}

/*
 * @routine 161F:34B CopySlotSpriteFlipped161F
 * @run 71:D34B
 * WHAT IT DOES: When IsCopiedSlot161F passes slot Y, takes slot X's hit box off and copies slot Y's frame and, with
 * a frame, its sprite set, then runs into CopyPlaceFlipped161F; otherwise blanks slot X (BlankFrameClearCarry161F)
 * (Stage 0E's overlay).
 * HOW: A call, stores.
 * WAITS: no.
 * Entry: X the slot to copy to, Y the slot copied. Exit: C set (true) when it was copied and flipped; X and Y kept.
 */
bool CopySlotSpriteFlipped161F(uint8_t to, uint8_t from)
{
    uint8_t frame;
    bool copied;

    jsr_push(0xD34E);
    copied = IsCopiedSlot161F(from);
    jsr_pop();
    if (!copied) {
        return BlankFrameClearCarry161F(to);
    }
    WR8(OBJ->hitbox_on[to], 0);
    frame = RD8(OBJ->frame[from]);
    WR8(OBJ->frame[to], frame);
    if (frame == 0) {
        return BlankFrameClearCarry161F(to);
    }
    WR8(OBJ->sprite_set[to], RD8(OBJ->sprite_set[from]));
    return CopyPlaceFlipped161F(to, from);            /* falls into it */
}

void abi_CopySlotSpriteFlipped161F(void)
{
    abi_flag(P_C, CopySlotSpriteFlipped161F(cpu.x, cpu.y));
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
 * Entry: X the slot to place, Y the slot copied. Exit: C set (true) when it was placed on the first screen; X and Y
 * kept.
 */
bool CopyPlaceFlipped161F(uint8_t to, uint8_t from)
{
    uint8_t high;

    WR8(OBJ->y_lo[to], RD8(OBJ->y_lo[from]));
    high = RD8(OBJ->y_hi[from]);
    WR8(OBJ->y_hi[to], high);
    if (high != 0 || RD8(OBJ->y_lo[to]) < 0x50) {
        return BlankFrameClearCarry161F(to);
    }
    WR8(OBJ->x_lo[to], RD8(OBJ->x_lo[from]));
    high = RD8(OBJ->x_hi[from]);
    WR8(OBJ->x_hi[to], high);
    if (high != 0) {
        return BlankFrameClearCarry161F(to);
    }
    WR8(OBJ->sprite_attr[to], (uint8_t)(RD8(OBJ->sprite_attr[from]) | 0x10));
    WR8(OBJ->sprite_flip[to], 0x80);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[from]));
    add_to_place(COL(OBJ->x_lo), COL(OBJ->x_hi), to, 0x08, 0x00);
    add_to_place(COL(OBJ->y_lo), COL(OBJ->y_hi), to, 0xFC, 0xFF);
    return true;
}

void abi_CopyPlaceFlipped161F(void)
{
    abi_flag(P_C, CopyPlaceFlipped161F(cpu.x, cpu.y));
}

/*
 * @routine 161F:3BB BlankFrameClearCarry161F
 * @run 71:D3BB
 * WHAT IT DOES: Sets frame 0 and returns C clear (Stage 0E's overlay).
 * HOW: A store and CLC.
 * WAITS: no.
 * Entry: X the slot. Exit: C clear (false); X and Y kept.
 */
bool BlankFrameClearCarry161F(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0);
    return false;
}

void abi_BlankFrameClearCarry161F(void)
{
    abi_flag(P_C, BlankFrameClearCarry161F(cpu.x));
}

/*
 * @routine 161F:3C0 IsCopiedSlot161F
 * @run 71:D3C0
 * WHAT IT DOES: Says whether slot Y is copied: the player's slot 0, kinds 1 and 7, and with zCharacter not 0 kinds
 * $0C and $12 (Stage 0E's overlay).
 * HOW: Compares of OBJ_KIND.
 * WAITS: no.
 * Entry: Y the slot. Exit: A 1 (true, Z clear) when it is one to copy, else 0 (Z set); its caller reads Z.
 */
bool IsCopiedSlot161F(uint8_t other)
{
    uint8_t kind;

    if (other == 0) {
        return true;
    }
    kind = RD8(OBJ->kind[other]);
    if (kind == 0x01 || kind == 0x07) {
        return true;
    }
    if (RD8(ZP->character) == 0) {
        return false;
    }
    kind = RD8(OBJ->kind[other]);
    return kind == 0x0C || kind == 0x12;
}

void abi_IsCopiedSlot161F(void)
{
    bool copied = IsCopiedSlot161F(cpu.y);

    cpu.a = copied ? 1 : 0;
    abi_nz(cpu.a);
}

/*
 * @routine 161F:403 Frame39_161F
 * @run 71:D403
 * WHAT IT DOES: Sets frame $39 (Stage 0E's overlay).
 * HOW: A store.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void Frame39_161F(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x39);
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SwingAngleBySine161F(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    WR8(ZP->temp01, 0x1E);
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_p[slot]);
    sum = add_bytes(value, 0x00, false);
    WR8(OBJ->work_p[slot], sum.value);
    value = RD8(OBJ->work_e[slot]);
    sum = add_bytes(value, 0x01, sum.carry);
    WR8(OBJ->work_e[slot], sum.value);
    jsr_push(0xD4B4);
    (void)ScaleBySine(sum.value);
    jsr_pop();
    WR8(ZP->temp01, 0x0F);
    WR8(ZP->temp00, 0);
    value = (uint8_t)(RD8(ZP->product.mid) >> 7);     /* ASL: the carry into the add */
    value = (uint8_t)(RD8(ZP->product.hi) + 0x40 + value);
    WR8(OBJ->work_k[slot], value);
    jsr_push(0xD4C7);
    (void)SetVelocityFromAngle(value, slot);
    jsr_pop();
    FrameByAngle161F(slot);                           /* falls into it */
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FrameByAngle161F(uint8_t slot)
{
    uint8_t angle;

    angle = (uint8_t)(RD8(OBJ->work_k[slot]) + 0xE4);
    WR8(OBJ->frame[slot], (uint8_t)((angle >> 3) + 0x3A));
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
enum {
    FollowChainLink161FHeights = 0xD5B0,   /* the height added for each pixel of X distance past 6, 0 to $F */
};

void FollowChainLink161F(uint8_t slot)
{
    uint8_t from, byte, reach;
    Sum sum;

    if (RD8(OBJ->work_d[slot]) == 0) {
        SwingAngleBySine161F(slot);
        return;
    }
    WR8(OBJ->work_h[slot], RD8(OBJ->x_lo[slot]));
    WR8(OBJ->work_g[slot], RD8(OBJ->x_frac[slot]));
    from = RD8(OBJ->work_f[slot]);
    WR8(OBJ->vx_lo[slot], RD8(OBJ->vx_lo[from]));
    WR8(OBJ->vx_hi[slot], RD8(OBJ->vx_hi[from]));
    WR8(OBJ->vy_lo[slot], RD8(OBJ->vy_lo[from]));
    WR8(OBJ->vy_hi[slot], RD8(OBJ->vy_hi[from]));
    WR8(OBJ->work_k[slot], RD8(OBJ->work_k[from]));
    /* the speed and angle kept last time are taken, and this time's are kept for the next link: through the stack */
    push8(RD8(OBJ->work_l[slot]));
    push8(RD8(OBJ->work_m[slot]));
    push8(RD8(OBJ->work_n[slot]));
    push8(RD8(OBJ->work_o[slot]));
    push8(RD8(OBJ->work_i[slot]));
    WR8(OBJ->work_l[slot], RD8(OBJ->vx_lo[slot]));
    WR8(OBJ->work_m[slot], RD8(OBJ->vx_hi[slot]));
    WR8(OBJ->work_n[slot], RD8(OBJ->vy_lo[slot]));
    WR8(OBJ->work_o[slot], RD8(OBJ->vy_hi[slot]));
    WR8(OBJ->work_i[slot], RD8(OBJ->work_k[slot]));
    byte = pull8();
    WR8(OBJ->work_k[slot], byte);
    byte = pull8();
    WR8(OBJ->vy_hi[slot], byte);
    byte = pull8();
    WR8(OBJ->vy_lo[slot], byte);
    byte = pull8();
    WR8(OBJ->vx_hi[slot], byte);
    byte = pull8();
    WR8(OBJ->vx_lo[slot], byte);
    from = RD8(OBJ->work_f[slot]);
    jsr_push(0xD558);
    (void)CopyObjectPlace(from, slot);
    jsr_pop();
    apply_velocity(slot, 0xD55C);
    byte = RD8(OBJ->work_d[slot]);
    if (byte > 0x02) {
        return;
    }
    if (byte != 0x02) {
        FrameByAngle161F(slot);
        return;
    }
    byte = RD8(OBJ->x_frac[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_g[slot]), true);
    WR8(OBJ->vx_lo[slot], sum.value);
    byte = RD8(OBJ->x_lo[slot]);
    sum = sub_bytes(byte, RD8(OBJ->work_h[slot]), sum.carry);
    WR8(OBJ->vx_hi[slot], sum.value);
    reach = distance_x(slot, 0xD57E);
    reach = reach < 0x06 ? 0 : (uint8_t)(reach - 0x06);
    if (reach >= 0x10) {
        reach = 0x0F;
    }
    WR8(ZP->temp09, (uint8_t)(rd8((uint16_t)(FollowChainLink161FHeights + reach)) + 0x16));
    WR8(ZP->temp08, 0x17);
    if (!contact_with_player(slot, 0xD59C)) {
        return;
    }
    RMW8(ZP->player_push, push, push | 0x11);
    WR8(ZP->push_x.hi, RD8(OBJ->vx_hi[slot]));
    WR8(ZP->push_x.lo, RD8(OBJ->vx_lo[slot]));
}

void abi_FollowChainLink161F(void)
{
    FollowChainLink161F(cpu.x);
}

/*
 * @routine 161F:650 SetField8CFromArg161F
 * @run 71:D650
 * WHAT IT DOES: Unless zField8C is negative: steps the state on with OBJ_WORK_D 4, with ProgressCharacter's bit 3
 * set makes OBJ_START_ARG's top four bits $C, and sets zField8C to OBJ_START_ARG plus 1 (Stage 0E's overlay).
 * HOW: A sign test, INC, stores, an AND and ORA, INC.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SetField8CFromArg161F(uint8_t slot)
{
    uint8_t arg;

    if ((RD8(ZP->field8c) & 0x80) != 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0x04);
    if ((rd8((uint16_t)(ProgressCharacter)) & 0x08) != 0) {
        arg = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->start_arg[slot], (uint8_t)((arg & 0x0F) | 0xC0));
    }
    WR8(ZP->field8c, (uint8_t)(RD8(OBJ->start_arg[slot]) + 1));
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
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartFrameByArg161F(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD6BC);
        WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
        WR8(OBJ->sprite_set[slot], 0x06);
    }
}

void abi_StartFrameByArg161F(void)
{
    StartFrameByArg161F(cpu.x);
}
