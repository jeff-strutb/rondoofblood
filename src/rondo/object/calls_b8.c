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
#include "calls_b8.h"

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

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

static void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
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
static void stop_here(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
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

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

static AngleExit aim_at_player(uint8_t slot, uint16_t ret)
{
    AngleExit angle;

    jsr_push(ret);
    angle = AngleToPlayer(slot);
    jsr_pop();
    return angle;
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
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

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static bool find_free_30(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    return found;
}

static void resident_probe(uint8_t slot, uint8_t y, uint8_t height, uint16_t ret)
{
    WR8(ZP->product.mid, height);
    cpu.x = slot;
    cpu.y = y;
    cpu.a = height;
    abi_nz(height);
    call_routine(ret, 0xAB3A);
}

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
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

/*
 * @routine 161D:211 ListThenAim161D
 * @run 71:C211
 * WHAT IT DOES: Moves while the list at $C238 plays; then aims at the player at speed 4, OBJ_WORK_D 48, substate on (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenAim161D(uint8_t slot)
{
    AngleExit angle;
    uint8_t value;

    move_y(slot, 0xC214);
    if (step_list(slot, 0xC238, true, 0xC21F) != FRAME_LIST_ENDED) {
        return;
    }
    angle = aim_at_player(slot, 0xC224);
    push8(angle.a);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x04);
    value = pull8();
    velocity_from_angle(value, slot, 0xC22F);
    WR8(OBJ->work_d[slot], 0x30);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenAim161D(void)
{
    ListThenAim161D(cpu.x);
}

/*
 * @routine 18DB:2DE CountThenDrop26_18DB
 * @run 70:B2DE
 * WHAT IT DOES: Counts OBJ_WORK_E; then moves to a random X, starts a kind $26 object in slot $18, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenDrop26_18DB(uint8_t slot)
{
    RandomResult r;
    uint8_t index, place;

    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    r = random_(0xB2E6);
    index = (uint8_t)(r.value & 0x07);
    place = rd8((uint16_t)(0xB305 + index));
    WR8(OBJ->x_lo[slot], place);
    WR8(OBJ->y_lo[slot], 0x76);
    clear_slot(0x18, 0xB2F9);
    start_at_place(0x26, slot, 0x18, 0xB2FE);
    (void)INC8(OBJ->work_f[slot]);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CountThenDrop26_18DB(void)
{
    CountThenDrop26_18DB(cpu.x);
}

/*
 * @routine 072C:39F FallUntilScreen4_072C
 * @run 70:BB9F
 * WHAT IT DOES: Falls four screens, running $BBC7; then new counts and the substate on (secret stage 03's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallUntilScreen4_072C(uint8_t slot)
{
    WR8(OBJ->work_i[slot], 0x05);
    gravity(slot, 0xBBA7);
    move_y(slot, 0xBBAA);
    cpu.x = slot;
    call_routine(0xBBAD, 0xBBC7);                /* the resident spawn */
    if (RD8(OBJ->y_hi[slot]) != 0x04) {
        return;
    }
    WR8(OBJ->work_n[slot], 0x00);
    WR8(OBJ->work_i[slot], 0x06);
    WR8(OBJ->work_j[slot], 0x30);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallUntilScreen4_072C(void)
{
    FallUntilScreen4_072C(cpu.x);
}

/*
 * @routine 117C:5E1 ThrowThenLandRow117C
 * @run 70:BDE1
 * WHAT IT DOES: Throws the object up; then it falls, running $BBD8 on the $Dx row and $BBB1 after (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowThenLandRow117C(uint8_t slot)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->vy_hi[slot], 0xFC);
        WR8(OBJ->vy_lo[slot], 0x00);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == 0xD0) {
        cpu.x = slot;
        call_routine(0xBE00, 0xBBD8);            /* the resident landing by row */
    }
    jsr_push(0xBE03);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    move(slot, 0xBE06);
    cpu.x = slot;
    run_routine(0xBBB1);
}

void abi_ThrowThenLandRow117C(void)
{
    ThrowThenLandRow117C(cpu.x);
}

/*
 * @routine 117D:15A ListLandThen117D
 * @run 71:C15A
 * WHAT IT DOES: Plays the list at $C182 falling; on landing sound 2, OBJ_WORK_G 24, frame $3B, substate on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListLandThen117D(uint8_t slot, uint8_t y)
{
    Mover mover;

    step_list_y(slot, 0xC182, false, &y, 0xC165);
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xC168, 0xBBD8);                /* the resident landing by row */
    jsr_push(0xC16D);
    mover = StopOnLandingFrontColumn(0x0C, slot, cpu.y, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    sound(0x02, slot, mover.wall.column, 0xC174);
    WR8(OBJ->work_g[slot], 0x18);
    WR8(OBJ->frame[slot], 0x3B);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListLandThen117D(void)
{
    ListLandThen117D(cpu.x, cpu.y);
}

/*
 * @routine 117D:515 LoadFacingWithPrevious117D
 * @run 71:C515
 * WHAT IT DOES: Loads facing the player with a kind $33 object in the slot before; start argument 2 sets attribute $87 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFacingWithPrevious117D(uint8_t slot)
{
    uint8_t previous, side;

    load_record(slot, 0xC518);
    side = side_bit(slot, 0xC51B);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_d[slot], 0x40);
    previous = (uint8_t)(slot - 1);
    clear_slot(previous, 0xC52B);
    start_at_place(0x33, slot, previous, 0xC530);
    if (RD8(OBJ->start_arg[slot]) != 0x02) {
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0x87);
}

void abi_LoadFacingWithPrevious117D(void)
{
    LoadFacingWithPrevious117D(cpu.x);
}

/*
 * @routine 117F:416 ListDashThenState117F
 * @run 71:D416
 * WHAT IT DOES: Dashes left on the list's new frames until X under $C0 on the first screen; then the state on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListDashThenState117F(uint8_t slot)
{
    if (step_list(slot, 0xD479, true, 0xD421) != FRAME_CHANGED) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0xFB);
    move_x(slot, 0xD42B);
    if (RD8(OBJ->x_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->x_lo[slot]) >= 0xC0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListDashThenState117F(void)
{
    ListDashThenState117F(cpu.x);
}

/*
 * @routine 12DC:45C MoveBounceOffWall12DC
 * @run 70:BC5C
 * WHAT IT DOES: Moves along X; a wall met on the way it goes turns it back (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveBounceOffWall12DC(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    uint8_t index, hit;

    jsr_push(0xBC5F);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x04);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xBC68);
    (void)ProbeTerrain(0x02, slot, y, (cpu.p & P_C) != 0);
    jsr_pop();
    index = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    hit = rd8((uint16_t)(TileHit + index));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + index)));
    if ((hit & 0x02) == 0) {
        return;
    }
    jsr_push(0xBC81);
    (void)NegateVelocityX(slot);
    jsr_pop();
    (void)ApplyVelocityX(slot);
}

void abi_MoveBounceOffWall12DC(void)
{
    MoveBounceOffWall12DC(cpu.x, cpu.y);
}

/*
 * @routine 161C:437 ListByStateThenProbe161C
 * @run 70:BC37
 * WHAT IT DOES: The list for the state from 4; on new frames the X speed by OBJ_WORK_E and a probe (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByStateThenProbe161C(uint8_t slot)
{
    uint8_t y, index, speed;

    if (step_list_at(slot, (uint8_t)(RD8(OBJ->state[slot]) - 0x04), 0xBC61, &y, 0xBC4C) != FRAME_CHANGED) {
        return;
    }
    index = RD8(OBJ->work_e[slot]);
    speed = rd8((uint16_t)(0xBC5F + index));
    WR8(OBJ->vx_hi[slot], speed);
    resident_probe(slot, index, 0x0A, 0xBC5E);
}

void abi_ListByStateThenProbe161C(void)
{
    ListByStateThenProbe161C(cpu.x);
}

/*
 * @routine 10CC:273 SpawnEvery48_10CC
 * @run 70:BA73
 * WHAT IT DOES: Every 49th call, a kind $26 object in the first empty of slots $18 to $1A (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnEvery48_10CC(uint8_t slot)
{
    uint8_t to = 0x18;

    if (RD8(OBJ->work_m[slot]) != 0) {
        (void)DEC8(OBJ->work_m[slot]);
        return;
    }
    WR8(OBJ->work_m[slot], 0x30);
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x1B) {
            return;
        }
    }
    clear_slot(to, 0xBA91);
    start_at_place(0x26, slot, to, 0xBA96);
    WR8(OBJ->start_arg[to], 0x01);
}

void abi_SpawnEvery48_10CC(void)
{
    SpawnEvery48_10CC(cpu.x);
}

/*
 * @routine 117B:68D TurnAround117B
 * @run 70:B68D
 * WHAT IT DOES: Turns the object around with a delay by the player's distance, substate on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnAround117B(uint8_t slot, bool carry)
{
    Sum distance;
    uint8_t facing;

    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_k[slot], facing);
    jsr_push(0xB696);
    distance = PlayerDistanceSum(slot, carry);
    jsr_pop();
    WR8(OBJ->work_i[slot], (uint8_t)(distance.value & 0x0F));
    cpu.x = slot;
    call_routine(0xB69E, 0xB6B6);                /* the resident speed pick */
    jsr_push(0xB6A1);
    (void)NegateVelocityX(slot);
    jsr_pop();
    jsr_push(0xB6A4);
    (void)NegateVelocityY(slot);
    jsr_pop();
    cpu.x = slot;
    call_routine(0xB6A7, 0xB722);
    WR8(OBJ->work_d[slot], 0x0C);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_TurnAround117B(void)
{
    TurnAround117B(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 117E:4D9 ListKeepingPace117E
 * @run 71:CCD9
 * WHAT IT DOES: Plays the list at $CD02 with OBJ_PACE bits 0-1 set; then clears them, state 5 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListKeepingPace117E(uint8_t slot)
{
    uint8_t pace;

    pace = RD8(OBJ->pace[slot]);
    WR8(OBJ->pace[slot], (uint8_t)(pace | 0x03));
    if (step_list(slot, 0xCD02, false, 0xCCEC) != FRAME_LIST_ENDED) {
        return;
    }
    pace = RD8(OBJ->pace[slot]);
    WR8(OBJ->pace[slot], (uint8_t)(pace & 0xFC));
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x05);
}

void abi_ListKeepingPace117E(void)
{
    ListKeepingPace117E(cpu.x);
}

/*
 * @routine 12DC:7B6 ScriptsAtCounts12DC
 * @run 70:BFB6
 * WHAT IT DOES: While OBJ_WORK_L counts, scripts $8B-$8E at the table's counts; at zero 128 and substate on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScriptsAtCounts12DC(uint8_t slot)
{
    uint8_t index = 0;

    if (DEC8(OBJ->work_l[slot]) == 0) {
        WR8(OBJ->work_l[slot], 0x80);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    while (RD8(OBJ->work_l[slot]) != rd8((uint16_t)(0xBFDF + index))) {
        index++;
        if (index >= 0x04) {
            return;
        }
    }
    push8(slot);
    jsr_push(0xBFD4);
    (void)StartScriptSlotKind1((uint8_t)(index + 0x8B), 0x05);
    jsr_pop();
    (void)pull8();
}

void abi_ScriptsAtCounts12DC(void)
{
    ScriptsAtCounts12DC(cpu.x);
}

/*
 * @routine 18DB:3F9 ListWithChecksThenSpawn18DB
 * @run 70:B3F9
 * WHAT IT DOES: Plays the list at $B422, on new frames setting the hit box and starting; when it ends a kind $26 object, substate back (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListWithChecksThenSpawn18DB(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xB422, true, &y, 0xB404);

    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED) {
            return;
        }
        cpu.x = slot;
        cpu.y = y;
        call_routine(0xB40B, 0xB394);            /* the resident checks and spawn by step */
        call_routine(0xB40E, 0xB43D);
        return;
    }
    clear_slot(0x18, 0xB414);
    start_at_place(0x26, slot, 0x18, 0xB419);
    WR8(OBJ->start_arg[0x18], 0x01);
    (void)DEC8(OBJ->substate[slot]);
}

void abi_ListWithChecksThenSpawn18DB(void)
{
    ListWithChecksThenSpawn18DB(cpu.x, cpu.y);
}

/*
 * @routine 18DC:082 ListThenSpawn27_18DC
 * @run 70:B882
 * WHAT IT DOES: Plays the list at $B8AB; then a kind $27 object in slot $18 with the facing, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSpawn27_18DC(uint8_t slot)
{
    uint8_t facing;

    if (step_list(slot, 0xB8AB, true, 0xB88D) != FRAME_LIST_ENDED) {
        return;
    }
    clear_slot(0x18, 0xB894);
    start_at_place(0x27, slot, 0x18, 0xB899);
    WR8(OBJ->start_arg[0x18], 0x01);
    WR8(OBJ->work_j[slot], 0x01);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x18], facing);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenSpawn27_18DC(void)
{
    ListThenSpawn27_18DC(cpu.x);
}

/*
 * @routine 18DC:0B6 SpawnWhenSlot24Gone18DC
 * @run 70:B8B6
 * WHAT IT DOES: Once slot $18 is empty: sound $26, a kind $2C object in slot $20, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnWhenSlot24Gone18DC(uint8_t slot, uint8_t y)
{
    uint8_t value;

    if (RD8(OBJ->kind[0x18]) != 0) {
        return;
    }
    sound(0x26, slot, y, 0xB8C0);
    clear_slot(0x20, 0xB8C5);
    start_at_place(0x2C, slot, 0x20, 0xB8CA);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x20], value);
    value = RD8(OBJ->work_i[slot]);
    WR8(OBJ->start_arg[0x20], value);
    WR8(OBJ->work_e[slot], 0x38);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SpawnWhenSlot24Gone18DC(void)
{
    SpawnWhenSlot24Gone18DC(cpu.x, cpu.y);
}

/*
 * @routine 09EB:3F2 RunListThenState13_09EB
 * @run 70:B3F2
 * WHAT IT DOES: The routine at $AA35 and the list at $B41C; when it ends state $D, at least 3 frames not hit-tested (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunListThenState13_09EB(uint8_t slot)
{
    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x2C);
    cpu.x = slot;                               /* the resident contact test takes the registers */
    cpu.a = 0x2C;
    abi_nz(cpu.a);
    call_routine(0xB3FD, 0xAA35);
    if (step_list(slot, 0xB41C, false, 0xB408) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x0D);
    if (RD8(OBJ->invuln_timer[slot]) >= 0x03) {
        return;
    }
    WR8(OBJ->invuln_timer[slot], 0x03);
}

void abi_RunListThenState13_09EB(void)
{
    RunListThenState13_09EB(cpu.x);
}

/*
 * @routine 0E0B:5A8 ListShootAtFrame3B_0E0B
 * @run 70:B5A8
 * WHAT IT DOES: Plays the list at $B5D2; at frame $3B sound $CF and a kind $25 object; when it ends, substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListShootAtFrame3B_0E0B(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xB5D2, true, &y, 0xB5B3);

    if (step == FRAME_LIST_ENDED) {
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x3B) {
        return;
    }
    sound(0xCF, slot, y, 0xB5C3);
    clear_slot(0x50, 0xB5C8);
    start_at_place(0x25, slot, 0x50, 0xB5CD);
}

void abi_ListShootAtFrame3B_0E0B(void)
{
    ListShootAtFrame3B_0E0B(cpu.x, cpu.y);
}

/*
 * @routine 0E0B:661 DripAtFrame26_0E0B
 * @run 70:B661
 * WHAT IT DOES: At frame $26, every fourth count, a kind $28 object at the next of 16 X places (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripAtFrame26_0E0B(uint8_t slot)
{
    uint8_t to, index, place;

    if (RD8(OBJ->frame[slot]) != 0x26) {
        return;
    }
    if ((RD8(OBJ->work_f[slot]) & 0x03) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xB672)) {
        return;
    }
    start_at_place(0x28, slot, to, 0xB679);
    push8(slot);
    index = (uint8_t)(RD8(OBJ->work_j[slot]) & 0x0F);
    place = rd8((uint16_t)(0xB68B + index));
    WR8(OBJ->x_lo[to], place);
    slot = pull8();
    (void)INC8(OBJ->work_j[slot]);
}

void abi_DripAtFrame26_0E0B(void)
{
    DripAtFrame26_0E0B(cpu.x);
}

/*
 * @routine 0EBD:1AE ListThenWhenNear0EBD
 * @run 71:C1AE
 * WHAT IT DOES: Outside sub-mode 3: hit-tested, playing the list at $C223; within $70 dots the state on (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWhenNear0EBD(uint8_t slot)
{
    if (RD8(ZP->game_sub_mode) == 0x03) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->loop_flags[slot], 0);
    if (step_list(slot, 0xC223, true, 0xC1C8) != FRAME_LIST_ENDED) {
        return;
    }
    if (near_x(slot, 0xC1CD).distance >= 0x70) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->hitbox_on[slot], 0);
}

void abi_ListThenWhenNear0EBD(void)
{
    ListThenWhenNear0EBD(cpu.x);
}

/*
 * @routine 0EBE:04B RideSourceOrState5_0EBE
 * @run 71:C84B
 * WHAT IT DOES: Rides 20 dots below the slot the start argument names while it is kind $2C; else stops, state 5 (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RideSourceOrState5_0EBE(uint8_t slot)
{
    uint8_t source = RD8(OBJ->start_arg[slot]);

    if (source != 0) {
        if (RD8(OBJ->kind[source]) == 0x2C) {
            copy_back(source, slot, 0xC85A);
            WR8(OBJ->vy_hi[slot], 0x14);
            move_y(slot, 0xC862);
            return;
        }
    }
    stop_here(slot);
    WR8(OBJ->state[slot], 0x05);
}

void abi_RideSourceOrState5_0EBE(void)
{
    RideSourceOrState5_0EBE(cpu.x);
}

/*
 * @routine 13FB:678 ListThenHop13FB
 * @run 70:B678
 * WHAT IT DOES: Plays the list at $B6A2; then hops by facing, substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenHop13FB(uint8_t slot)
{
    uint8_t entry, speed;

    if (step_list(slot, 0xB6A2, true, 0xB683) != FRAME_LIST_ENDED) {
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = rd8((uint16_t)(0xB6A8 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xB6A7 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xFC);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenHop13FB(void)
{
    ListThenHop13FB(cpu.x);
}

/*
 * @routine 13FC:070 ProbeSpawnListWhenAlone13FC
 * @run 70:B870
 * WHAT IT DOES: Falls ($B6CC), spawns ($B493), plays the list at $B89A until slots $11 and $12 are empty (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ProbeSpawnListWhenAlone13FC(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xB873, 0xB6CC);                /* the resident fall and probe */
    call_routine(0xB876, 0xB493);                /* the resident spawn: C and the new slot in Y */
    if ((cpu.p & P_C) != 0) {
        WR8(OBJ->start_arg[cpu.y], 0x01);
    }
    (void)step_list(slot, 0xB89A, true, 0xB888);
    if ((uint8_t)(RD8(OBJ->kind[0x11]) | RD8(OBJ->kind[0x12])) != 0) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ProbeSpawnListWhenAlone13FC(void)
{
    ProbeSpawnListWhenAlone13FC(cpu.x);
}

/*
 * @routine 18DC:249 ListSoundThenSpawn30_18DC
 * @run 70:BA49
 * WHAT IT DOES: Plays the list at $BA73, sound $90 at step 2; when it ends a kind $30 object in slot $30, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSoundThenSpawn30_18DC(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xBA73, true, &y, 0xBA54);

    if (step == FRAME_LIST_ENDED) {
        clear_slot(0x30, 0xBA6A);
        start_at_place(0x30, slot, 0x30, 0xBA6F);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != 0x02) {
        return;
    }
    sound(0x90, slot, y, 0xBA64);
}

void abi_ListSoundThenSpawn30_18DC(void)
{
    ListSoundThenSpawn30_18DC(cpu.x, cpu.y);
}

/*
 * @routine 161E:5E5 LoadThenListClear161E
 * @run 71:CDE5
 * WHAT IT DOES: In state 0 loads rising; later moves playing the list at $CE0E and is cleared when it ends (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenListClear161E(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCDED);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x0D);
        (void)DEC8(OBJ->vy_hi[slot]);
        return;
    }
    move(slot, 0xCDFE);
    if (step_list(slot, 0xCE0E, true, 0xCE09) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_LoadThenListClear161E(void)
{
    LoadThenListClear161E(cpu.x);
}

/*
 * @routine 088B:665 MoveOrAimShot088B
 * @run 70:B665
 * WHAT IT DOES: Moving: moves; else loads, aims at the player at speed 6 with the frame of that angle, sound $2E (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveOrAimShot088B(uint8_t slot)
{
    AngleExit angle;
    uint8_t value;

    if (RD8(OBJ->state[slot]) != 0) {
        (void)ApplyVelocity(slot);
        return;
    }
    load_record(slot, 0xB670);
    angle = aim_at_player(slot, 0xB673);
    push8(angle.a);
    WR8(OBJ->frame[slot], (uint8_t)((angle.a >> 3) + 0x01));
    WR8(ZP->temp01, 0x06);
    WR8(ZP->temp00, 0x00);
    value = pull8();
    velocity_from_angle(value, slot, 0xB689);
    sound(0x2E, slot, angle.y, 0xB68E);
}

void abi_MoveOrAimShot088B(void)
{
    MoveOrAimShot088B(cpu.x);
}

/*
 * @routine 117E:221 LoadAndStart30_117E
 * @run 71:CA21
 * WHAT IT DOES: Loads with a kind $30 object in the next slot; a start argument takes the player's side and state 8 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndStart30_117E(uint8_t slot)
{
    SideResult side;
    uint8_t next;

    load_record(slot, 0xCA24);
    WR8(OBJ->work_e[slot], 0xB0);
    WR8(OBJ->work_f[slot], 0x40);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xCA34);
    start_at_place(0x30, slot, next, 0xCA39);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    jsr_push(0xCA41);
    side = SideOfPlayer(slot);
    jsr_pop();
    WR8(OBJ->work_i[slot], (uint8_t)(side.sides >> 1));
    WR8(OBJ->state[slot], 0x08);
}

void abi_LoadAndStart30_117E(void)
{
    LoadAndStart30_117E(cpu.x);
}
