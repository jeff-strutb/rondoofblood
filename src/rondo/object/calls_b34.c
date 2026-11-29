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
#include "calls_b17.h"
#include "calls_b34.h"
#include "calls_lift_c.h"
#include "calls_b.h"
#include "calls_b2.h"
#include "calls_b5.h"
#include "calls_b9.h"
#include "calls_b10.h"
#include "calls_b13.h"
#include "calls_b17.h"
#include "calls_b18.h"
#include "calls_b19.h"
#include "calls_b21.h"
#include "calls_b22.h"
#include "calls_b24.h"
#include "leaf_b3.h"
#include "leaf_b4.h"
#include "jump_tables_b.h"
#include "stage0b_objects_c.h"

enum {
    COUNT_NEAR = 0x50, RETREAT_NEAR = 0x60,
    PLATFORM_LINE = 0xBC, PLATFORM_STEP = 0xDC93,
    GUARD_NEAR = 0x64, GUARD_HEIGHT = 0x40,
    SPREAD_THEN = 0xCA89,
    CHASE_LIST = 0xCC4B, CHASE_NEAR = 0x30,
    LAUNCH_LIST = 0xC1EE, LAUNCH_STEPS = 0xC1F5, LAUNCH_SPEEDS = 0xC1F7,
    MARKER_SLOT = 0x13, MARKER_KIND = 0x42,
    SPIT_LIST = 0xB377, SPIT_SLOT = 0x18, SPIT_KIND = 0x26,
    BOSS_KIND = 0xBC, BOSS_LIST_FIRST = 0x86, BOSS_CHANNEL = 0x05,
    HIT_ALLOWED = 0xBFD2, HIT_STEP = 0xBFDA,
    HOP_ROW = 0xD0, HOP_THEN = 0xD78E,
    SPIT4_LIST = 0xBD3B, SPIT4_KIND = 0x27,
    WEAVE_LIST = 0xBB83, WEAVE_WAITS = 0xBB73, WEAVE_NEAR = 0x38, WEAVE_SOUND = 0xE3,
    SWOOP_WOUNDED = 0x28, SWOOP_SOUND = 0xE9, SWOOP_LIST = 0xB64F, ORB_KIND = 0x28,
    HEAD_LIST = 0xB70D, BIT_LIST = 0xB8BF, BIT_LEADER_KIND = 0x28,
    ARM_BOXES = 0xBF2F, ARM_FIRST_FRAME = 0xA6, ARM_FRAMES = 0x08,
    SKULL_RATES = 0xD203, SKULL_SOUND = 0x10, SKULL_GONE_KIND = 0x9B,
    LIFT_PUSHES = 0xD0EF, LIFT_LISTS = 0xD0F7, LIFT_HEIGHTS = 0xD17D, LIFT_WIDTH = 0x3B, LIFT_FAR_HALF = 0x28,
    WATER_LIST = 0xB31C, WATER_SURFACE = 0xA4, WATER_SWINGS = 0xB3B4, WATER_SOUND = 0xA3
};

/* The overlay's routine at $DC93: X the object, A the line. */
static void platform_step_shim(uint8_t slot)
{
    cpu.x = slot;
    cpu.a = PLATFORM_LINE;
    abi_nz(PLATFORM_LINE);
    call_routine(0xDDFB, PLATFORM_STEP);
}

/* PlatformCarry0EC0 (calls_b22.c reads the registers its contact test leaves): X the object. */
static void platform_carry_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xDE08);
    PlatformCarry0EC0(slot);
    jsr_pop();
}

/* The jump to the overlay's routine at $CA89, entered with A 0 and X the object. */
static void spread_then_shim(uint8_t slot)
{
    cpu.a = 0;
    abi_nz(0);
    cpu.x = slot;
    run_routine(SPREAD_THEN);
}

/* The jump through the boss's state table: X the object, and X as the code jumped to leaves it. */
static uint8_t boss_state_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xB2D6);
    abi_JumpByStateTable13FB366();
    jsr_pop();
    return cpu.x;
}

/* The overlay's routine at $BFDA, entered with the hit and the compare's flags: true when it answers C. */
static bool hit_step_shim(uint8_t slot, uint8_t hit, uint8_t state)
{
    cpu.x = slot;
    cpu.y = state;
    cpu.a = hit;
    abi_flag(P_C, hit >= 0x05);
    abi_nz((uint8_t)(hit - 0x05));
    call_routine(0xBFC1, HIT_STEP);
    return (cpu.p & P_C) != 0;
}

/* The debris (calls_b.c), which ends in a jump: Y as it leaves it. */
static uint8_t debris_shim(uint8_t slot, uint8_t y)
{
    jsr_push(0xD9D3);
    Sound23ThenDebris0EBF(slot, y);
    jsr_pop();
    return cpu.y;
}

/* The jump to the overlay's routine at $D78E, with the registers as the gravity and the move left them. */
static void hop_then_shim(uint8_t slot, uint8_t y, GravityResult gravity, AxisMove move)
{
    cpu.x = slot;
    cpu.y = y;
    gravity_exit_shim(gravity);
    axis_move_exit_shim(move);
    run_routine(HOP_THEN);
}

/* PHP: the flags of the add just made, as the processor would push them. */
static void push_flags_shim(Sum sum)
{
    abi_nz(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
    push8((uint8_t)((cpu.p | P_B) & (uint8_t)~P_T));
}

/* PLP: true when the pulled C is set. */
static bool pull_flags_shim(void)
{
    cpu.p = pull8();
    return (cpu.p & P_C) != 0;
}

static void copy_place(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

/* A table word at an index, low byte first. */
static void set_list(uint16_t table, uint8_t index)
{
    uint8_t value = table_byte(table, index);

    WR8(ZP->temp10, value);
    value = table_byte((uint16_t)(table + 1), index);
    WR8(ZP->temp11, value);
}

/*
 * @routine 101E:124 StalkNear101E
 * @run 71:C924
 * WHAT IT DOES: Walks (WalkByTable101E), then goes on as StalkNearOrbit101E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StalkNear101E(uint8_t slot)
{
    jsr_push(0xC927);
    WalkByTable101E(slot, 0);                                /* Y is only the step's index */
    jsr_pop();
    StalkNearOrbit101E(slot);
}

void abi_StalkNear101E(void)
{
    StalkNear101E(cpu.x);
}

/*
 * @routine 101E:127 StalkNearOrbit101E
 * @run 71:C927
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StalkNearOrbit101E(uint8_t slot)
{
    uint8_t facing;
    bool changed;

    jsr_push(0xC92A);
    SteerAndBob101E(slot);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_i[slot], facing);
    if ((RD8(OBJ->work_h[slot]) & 0x03) == 0) {
        facing = (uint8_t)(side_of_player(slot, 0xC93A) & 0x01);
        WR8(OBJ->facing_left[slot], facing);
    }
    jsr_push(0xC942);
    changed = CountToState4_101E(slot);
    jsr_pop();
    if (changed) {
        return;
    }
    if (distance_x(slot, 0xC947).distance >= COUNT_NEAR) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_StalkNearOrbit101E(void)
{
    StalkNearOrbit101E(cpu.x);
}

/*
 * @routine 101E:207 RetreatFar101E
 * @run 71:CA07
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $60 across: state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RetreatFar101E(uint8_t slot)
{
    uint8_t facing;
    bool changed;

    jsr_push(0xCA0A);
    WalkByTable101E(slot, 0);                                    /* Y is only the step's index */
    jsr_pop();
    jsr_push(0xCA0D);
    SteerAndBob101E(slot);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_i[slot], (uint8_t)(facing ^ 0x01));
    if ((RD8(OBJ->work_h[slot]) & 0x03) == 0) {
        facing = (uint8_t)(side_of_player(slot, 0xCA1F) & 0x01);
        WR8(OBJ->facing_left[slot], facing);
    }
    jsr_push(0xCA27);
    changed = CountToState4_101E(slot);
    jsr_pop();
    if (changed) {
        return;
    }
    if (distance_x(slot, 0xCA2C).distance < RETREAT_NEAR) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_RetreatFar101E(void)
{
    RetreatFar101E(cpu.x);
}

/*
 * @routine 12DC:413 StalkNear12DC
 * @run 70:BC13
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StalkNear12DC(uint8_t slot)
{
    uint8_t facing;
    bool changed, carry;

    jsr_push(0xBC16);
    WalkByTable12DC(slot, 0);                                    /* Y is only the step's index */
    jsr_pop();
    jsr_push(0xBC19);
    (void)SteerAndBob12DC(slot, &carry);                       /* its carry is not used here */
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_i[slot], facing);
    if ((RD8(OBJ->work_h[slot]) & 0x03) == 0) {
        facing = (uint8_t)(side_of_player(slot, 0xBC29) & 0x01);
        WR8(OBJ->facing_left[slot], facing);
    }
    jsr_push(0xBC31);
    changed = CountToState4_12DC(slot);
    jsr_pop();
    if (changed) {
        return;
    }
    if (distance_x(slot, 0xBC36).distance >= COUNT_NEAR) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_StalkNear12DC(void)
{
    StalkNear12DC(cpu.x);
}

/*
 * @routine 12DC:4F7 RetreatFar12DC
 * @run 70:BCF7
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $70 across: state 2; from its facing test on it is FaceIfThenAttack12DC's code.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RetreatFar12DC(uint8_t slot)
{
    uint8_t facing;
    bool carry;

    jsr_push(0xBCFA);
    WalkByTable12DC(slot, 0);                                /* Y is only the step's index */
    jsr_pop();
    jsr_push(0xBCFD);
    (void)SteerAndBob12DC(slot, &carry);                       /* its carry is not used here */
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_i[slot], (uint8_t)(facing ^ 0x01));
    FaceIfThenAttack12DC(slot, (RD8(OBJ->work_h[slot]) & 0x03) == 0);    /* falls into it */
}

void abi_RetreatFar12DC(void)
{
    RetreatFar12DC(cpu.x);
}

/*
 * @routine 0EC0:5F6 PlatformUnlessCaught0EC0
 * @run 71:DDF6
 * WHAT IT DOES: A platform (carrying unless OBJ_WORK_E counts); any column hit by Richter sends it to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PlatformUnlessCaught0EC0(uint8_t slot)
{
    uint8_t flags, hit;

    platform_step_shim(slot);
    if (RD8(OBJ->work_e[slot]) != 0) {
        DEC8(OBJ->work_e[slot]);
    } else {
        platform_carry_shim(slot);
    }
    flags = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(flags & 0xFE));
    hit = rd8(RichterColumnHit);
    hit = (uint8_t)(hit | rd8(RichterColumnHit + 1));
    hit = (uint8_t)(hit | rd8(RichterColumnHit + 2));
    if ((hit & 0x01) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x04);
}

void abi_PlatformUnlessCaught0EC0(void)
{
    PlatformUnlessCaught0EC0(cpu.x);
}

/*
 * @routine 117E:340 GuardThenRush117E
 * @run 71:CB40
 * WHAT IT DOES: Nearer than $64 state 5; walks; at a height difference of $40 state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void GuardThenRush117E(uint8_t slot)
{
    uint8_t facing, height;

    if (distance_x(slot, 0xCB43).distance < GUARD_NEAR) {
        WR8(OBJ->state[slot], 0x05);
    }
    jsr_push(0xCB51);
    ListByAThenCheck117E(slot, 0x01);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_h[slot], facing);
    jsr_push(0xCB5A);
    ChooseState117E(slot);
    jsr_pop();
    jsr_push(0xCB5D);
    height = DistanceYToPlayer(slot).distance;
    jsr_pop();
    if (height < GUARD_HEIGHT) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_GuardThenRush117E(void)
{
    GuardThenRush117E(cpu.x);
}

/*
 * @routine 161E:3A6 CountDownThenSpreadStates161E
 * @run 71:CBA6
 * WHAT IT DOES: Every eighth count runs $CA89; at the end sets the states of the four slots around.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CountDownThenSpreadStates161E(uint8_t slot)
{
    if ((DEC8(OBJ->work_e[slot]) & 0x80) == 0) {
        if ((RD8(OBJ->work_e[slot]) & 0x07) != 0) {
            return;
        }
        spread_then_shim(slot);
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    WR8_IDX((uint16_t)(COL(OBJ->state) - 2), slot, 0x03);
    WR8(OBJ->work_e[slot], 0);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) - 2), slot, 0);
    WR8_IDX((uint16_t)(COL(OBJ->state) - 1), slot, 0x04);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) - 1), slot, 0);
    WR8_IDX((uint16_t)(COL(OBJ->state) + 1), slot, 0x05);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) + 1), slot, 0x40);
}

void abi_CountDownThenSpreadStates161E(void)
{
    CountDownThenSpreadStates161E(cpu.x);
}

/*
 * @routine 0EBD:5E9 FlyThenDive0EBD
 * @run 71:C5E9
 * WHAT IT DOES: Flies until near (or, with a start argument, inside the right edge), then goes on with a timer.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlyThenDive0EBD(uint8_t slot)
{
    jsr_push(0xC5EC);
    ArcAndSpin0EBD(slot);
    jsr_pop();
    if (RD8(OBJ->start_arg[slot]) != 0) {
        if (RD8(OBJ->x_hi[slot]) != 0) {
            return;
        }
        if (RD8(OBJ->x_lo[slot]) >= 0xC8) {
            return;
        }
    } else if (distance_x(slot, 0xC602).distance >= 0x30) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0xE0);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    WR8(OBJ->work_d[slot], 0x80);
}

void abi_FlyThenDive0EBD(void)
{
    FlyThenDive0EBD(cpu.x);
}

/*
 * @routine 12DE:41A ChaseTillNear12DE
 * @run 71:CC1A
 * WHAT IT DOES: Walks toward the player until nearer than $30 or OBJ_WORK_G runs out; substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChaseTillNear12DE(uint8_t slot)
{
    uint8_t y = 0, facing;

    if (DEC8(OBJ->work_g[slot]) != 0) {
        if (step_list(slot, CHASE_LIST, &y, 0xCC2A) != FRAME_CHANGED) {
            return;
        }
        jsr_push(0xCC2F);
        MoveBounceByTable12DE(slot, y);
        jsr_pop();
        facing = (uint8_t)(side_of_player(slot, 0xCC32) & 0x01);
        WR8(OBJ->facing_left[slot], facing);
        WR8(OBJ->work_e[slot], facing);
        if (distance_x(slot, 0xCC3D).distance >= CHASE_NEAR) {
            return;
        }
    }
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_ChaseTillNear12DE(void)
{
    ChaseTillNear12DE(cpu.x);
}

/*
 * @routine 12DD:110 OrbitTurn12DD
 * @run 71:C110
 * WHAT IT DOES: Turns toward slot $10's angle and flies round; after OBJ_WORK_H counts the state goes back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitTurn12DD(uint8_t slot)
{
    uint8_t value;

    jsr_push(0xC113);
    FollowSlot16Piece12DD_14D(slot);
    jsr_pop();
    value = RD8(OBJ->work_d[0x10]);
    WR8(ZP->temp02, value);
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    value = (uint8_t)(turn_toward(0xC124) & 0xF8);
    WR8(OBJ->work_e[slot], value);
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_e[slot]), slot, 0xC136);
    move(slot, 0xC139);
    WR8(ZP->temp00, 0x0E);
    WR8(ZP->temp01, 0x02);
    jsr_push(0xC144);
    AddWhileNotAt12DD(slot);
    jsr_pop();
    if (DEC8(OBJ->work_h[slot]) != 0) {
        return;
    }
    DEC8(OBJ->state[slot]);
}

void abi_OrbitTurn12DD(void)
{
    OrbitTurn12DD(cpu.x);
}

/*
 * @routine 12DD:1B1 LaunchAtListEnd12DD
 * @run 71:C1B1
 * WHAT IT DOES: At the list's end steps out by the facing and flies, hit-tested.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LaunchAtListEnd12DD(uint8_t slot)
{
    uint8_t y = 0, facing, index, value;

    if (step_list(slot, LAUNCH_LIST, &y, 0xC1BC) != FRAME_LIST_ENDED) {
        return;
    }
    facing = RD8(OBJ->facing_left[slot]);
    value = table_byte(LAUNCH_STEPS, facing);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xF0);
    move(slot, 0xC1CF);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    value = table_byte(LAUNCH_SPEEDS + 1, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(LAUNCH_SPEEDS, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->frame[slot], 0x36);
    INC8(OBJ->state[slot]);
}

void abi_LaunchAtListEnd12DD(void)
{
    LaunchAtListEnd12DD(cpu.x);
}

/*
 * @routine 13FC:00E DropMarkerAtPlayer13FC
 * @run 70:B80E
 * WHAT IT DOES: Starts a kind $42 marker above slot 0 and holds still; substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DropMarkerAtPlayer13FC(uint8_t slot)
{
    uint8_t value;

    clear_slot(MARKER_SLOT, 0xB813);
    start_at_place(MARKER_KIND, slot, MARKER_SLOT, 0xB818);
    value = RD8(OBJ->x_hi[0]);
    WR8(OBJ->x_hi[MARKER_SLOT], value);
    value = RD8(OBJ->x_lo[0]);
    WR8(OBJ->x_lo[MARKER_SLOT], value);
    WR8(OBJ->y_hi[MARKER_SLOT], 0);
    WR8(OBJ->y_lo[MARKER_SLOT], 0x30);
    WR8(OBJ->start_arg[MARKER_SLOT], 0x01);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_DropMarkerAtPlayer13FC(void)
{
    DropMarkerAtPlayer13FC(cpu.x);
}

/*
 * @routine 18DB:34E ListSpitThenStart18DB
 * @run 70:B34E
 * WHAT IT DOES: Runs the list and its steps; at its end starts a kind $26 object in slot $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListSpitThenStart18DB(uint8_t slot)
{
    uint8_t y = 0;
    FrameStep step;

    step = step_list(slot, SPIT_LIST, &y, 0xB359);
    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED) {
            return;
        }
        jsr_push(0xB360);
        HitBoxByAnimationStep18DB(slot);                     /* keeps Y */
        jsr_pop();
        jsr_push(0xB363);
        SpitByStep18DB(slot, y);
        jsr_pop();
        return;
    }
    clear_slot(SPIT_SLOT, 0xB369);
    start_at_place(SPIT_KIND, slot, SPIT_SLOT, 0xB36E);
    WR8(OBJ->start_arg[SPIT_SLOT], 0x01);
    INC8(OBJ->substate[slot]);
}

void abi_ListSpitThenStart18DB(void)
{
    ListSpitThenStart18DB(cpu.x);
}

/*
 * @routine 13FB:2CA ChannelByFrameBoss13FB
 * @run 70:B2CA
 * WHAT IT DOES: Counts, runs its checks; while kind $BC and not held, starts the list channel for the frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChannelByFrameBoss13FB(uint8_t slot)
{
    uint8_t frame, list;

    INC8(OBJ->work_d[slot]);
    jsr_push(0xB2D0);
    HitToState5_13FB(slot);
    jsr_pop();
    jsr_push(0xB2D3);
    DecideWhenNearOrHit13FB(slot);
    jsr_pop();
    slot = boss_state_shim(slot);
    push8(slot);
    if (RD8(OBJ->kind[slot]) == BOSS_KIND) {
        if (RD8(OBJ->work_m[slot]) == 0) {
            frame = RD8(OBJ->frame[slot]);
            if (frame != 0) {
                list = (uint8_t)(frame - 0x01 + BOSS_LIST_FIRST);
                jsr_push(0xB2F3);
                (void)StartListChannelKind2(list, BOSS_CHANNEL);
                jsr_pop();
            }
        }
    }
    (void)pull8();                                           /* X, which nothing reads after */
}

void abi_ChannelByFrameBoss13FB(void)
{
    ChannelByFrameBoss13FB(cpu.x);
}

/*
 * @routine 161C:7A7 HitCheckByState161C
 * @run 70:BFA7
 * WHAT IT DOES: In the states a table allows, on screen: when $BFDA says so, state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HitCheckByState161C(uint8_t slot)
{
    uint8_t state, value;

    state = RD8(OBJ->state[slot]);
    if (table_byte(HIT_ALLOWED, state) == 0) {
        return;
    }
    value = RD8(OBJ->x_hi[slot]);
    value = (uint8_t)(value | RD8(OBJ->y_hi[slot]));
    if (value != 0) {
        return;
    }
    value = RD8(OBJ->hit_taken[slot]);                      /* compared with 5; both arms go on */
    if (!hit_step_shim(slot, value, state)) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitCheckByState161C(void)
{
    HitCheckByState161C(cpu.x);
}

/*
 * @routine 0EC0:1B4 HopFall0EC0
 * @run 71:D9B4
 * WHAT IT DOES: Hops, with debris on the row at Y $D0, and goes on to $D78E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void HopFall0EC0(uint8_t slot, uint8_t y)
{
    GravityResult gravity;
    AxisMove moved;

    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->vy_hi[slot], 0xFC);
        WR8(OBJ->vy_lo[slot], 0x00);
        INC8(OBJ->substate[slot]);
        return;
    }
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == HOP_ROW) {
        y = debris_shim(slot, y);
    }
    jsr_push(0xD9D6);
    gravity = ApplyGravityUnlimited(slot);
    jsr_pop();
    jsr_push(0xD9D9);
    moved = ApplyVelocity(slot);
    jsr_pop();
    hop_then_shim(slot, y, gravity, moved);
}

void abi_HopFall0EC0(void)
{
    HopFall0EC0(cpu.x, cpu.y);
}

/*
 * @routine 117C:513 ListSpitState4_117C
 * @run 70:BD13
 * WHAT IT DOES: At the list's end spits kind $27 and goes to state 4; then $BC50.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void ListSpitState4_117C(uint8_t slot, uint8_t y)
{
    uint8_t to, facing;
    FrameStep step;
    bool carry;

    step = step_list(slot, SPIT4_LIST, &y, 0xBD1E);
    carry = step == FRAME_CHANGED;
    if (step == FRAME_LIST_ENDED) {
        carry = find_slot(FindFreeSlotFrom30, &to, 0xBD23);
        y = to;
        if (carry) {
            start_at_place(SPIT4_KIND, slot, to, 0xBD2A);
            facing = RD8(OBJ->facing_left[slot]);
            WR8(OBJ->facing_left[to], facing);
        }
        WR8(OBJ->state[slot], 0x04);
        WR8(OBJ->substate[slot], 0);
    }
    ToState3WhenOffFloor117C(slot, y, carry);                /* a tail jump */
}

void abi_ListSpitState4_117C(void)
{
    ListSpitState4_117C(cpu.x, cpu.y);
}

/*
 * @routine 117C:2F6 WeaveThenDive117C
 * @run 70:BAF6
 * WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $E3) and goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WeaveThenDive117C(uint8_t slot)
{
    uint8_t y = 0, value, pick;

    (void)step_list(slot, WEAVE_LIST, &y, 0xBB01);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleBySine, RD8(OBJ->work_i[slot]), 0xBB0F);
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xBB1C);
    WR8(ZP->temp00, 0xA0);
    WR8(ZP->temp01, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_j[slot]), 0xBB2A);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    move_x(slot, 0xBB37);
    INC8(OBJ->work_i[slot]);
    INC8(OBJ->work_j[slot]);
    if (DEC8(OBJ->work_g[slot]) == 0) {
        return;
    }
    if (distance_x(slot, 0xBB45).distance < WEAVE_NEAR) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0xF6);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->work_h[slot], 0x40);
    pick = (uint8_t)(random_byte(0xBB5B) & 0x0E);
    value = table_byte(WEAVE_WAITS + 1, pick);
    WR8(OBJ->work_f[slot], value);
    value = table_byte(WEAVE_WAITS, pick);
    WR8(OBJ->work_g[slot], value);
    sound(WEAVE_SOUND, slot, pick, 0xBB6F);
    INC8(OBJ->state[slot]);
}

void abi_WeaveThenDive117C(void)
{
    WeaveThenDive117C(cpu.x);
}

/*
 * @routine 10CB:5CF SwoopOrbWhenWounded10CB
 * @run 70:B5CF
 * WHAT IT DOES: Swoops away from the player at a slowing speed, shedding kind $28; too wounded it stops hitting and the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void SwoopOrbWhenWounded10CB(uint8_t slot, uint8_t y)
{
    uint8_t to, value, unused = 0;
    Sum low, high;

    if (RD8(OBJ->substate[slot]) == 0) {
        if (RD8(OBJ->health[slot]) < SWOOP_WOUNDED) {
            WR8(OBJ->hitbox_on[slot], 0);
            INC8(OBJ->state[slot]);
            WR8(OBJ->substate[slot], 0);
            return;
        }
        sound(SWOOP_SOUND, slot, y, 0xB5E0);
        value = angle_to_player(slot, 0xB5E3);
        WR8(OBJ->work_g[slot], (uint8_t)(value + 0x80));
        WR8(OBJ->work_h[slot], 0x04);
        WR8(OBJ->work_i[slot], 0);
        restart_animation(slot);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (step_list(slot, SWOOP_LIST, &unused, 0xB606) == FRAME_LIST_ENDED) {
        DEC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0) {
        if (find_slot(FindFreeSlotFrom30, &to, 0xB612)) {
            start_at_place(ORB_KIND, slot, to, 0xB619);
        }
    }
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_h[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_g[slot]), slot, 0xB629);
    move(slot, 0xB62C);
    low = sub_bytes(RD8(OBJ->work_i[slot]), 0x10, true);
    WR8(OBJ->work_i[slot], low.value);
    high = sub_bytes(RD8(OBJ->work_h[slot]), 0x00, low.carry);
    WR8(OBJ->work_h[slot], high.value);
}

void abi_SwoopOrbWhenWounded10CB(void)
{
    SwoopOrbWhenWounded10CB(cpu.x, cpu.y);
}

/*
 * @routine 161B:68D HomingHead161B
 * @run 70:B68D
 * WHAT IT DOES: Homes on the player every other count, speeding to $A0; cleared off the top or bottom.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomingHead161B(uint8_t slot)
{
    uint8_t y = 0, high, value, angle;
    Sum low, sum;

    high = RD8(OBJ->y_hi[slot]);
    if (high != 0) {
        if ((high & 0x80) == 0) {
            if (RD8(OBJ->y_lo[slot]) >= 0x20) {
                ClearObject(slot);
                return;
            }
        } else if (RD8(OBJ->y_lo[slot]) < 0xE0) {
            ClearObject(slot);
            return;
        }
    }
    (void)step_list(slot, HEAD_LIST, &y, 0xB6B5);
    value = (uint8_t)(side_of_player(slot, 0xB6B8) & 0x01);
    WR8(OBJ->facing_left[slot], value);
    if ((RD8(OBJ->work_i[slot]) & 0x01) == 0) {
        angle = angle_to_player(slot, 0xB6C7);
        push8(angle);
        WR8(ZP->temp00, 0x01);
        value = RD8(OBJ->work_e[slot]);
        WR8(ZP->temp01, value);
        angle = pull8();
        WR8(ZP->temp02, angle);
        angle = turn_toward(0xB6D7);
        WR8(OBJ->work_e[slot], angle);
    }
    (void)RD8(OBJ->work_f[slot]);                            /* compared with 0: never below it */
    if (RD8(OBJ->work_g[slot]) < 0xA0) {
        low = add_bytes(RD8(OBJ->work_g[slot]), 0x02, false);
        WR8(OBJ->work_g[slot], low.value);
        sum = add_bytes(RD8(OBJ->work_f[slot]), 0x00, low.carry);
        WR8(OBJ->work_f[slot], sum.value);
    }
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, value);
    velocity_from(RD8(OBJ->work_e[slot]), slot, 0xB709);
    move(slot, 0xB70C);
}

void abi_HomingHead161B(void)
{
    HomingHead161B(cpu.x);
}

/*
 * @routine 12DC:03E HomingBit12DC
 * @run 70:B83E
 * WHAT IT DOES: A homing bit of slot $10's, turning while slow; becomes kind $9C when its owner is gone or in state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomingBit12DC(uint8_t slot)
{
    uint8_t y = 0, value, angle;
    bool alive;
    Sum low, high;

    INC8(OBJ->work_e[slot]);
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB849);
        angle = angle_to_player(slot, 0xB84C);
        WR8(OBJ->work_d[slot], angle);
        WR8(OBJ->work_f[slot], 0x04);
        return;
    }
    alive = RD8(OBJ->kind[0x10]) == BIT_LEADER_KIND;
    if (alive) {
        alive = RD8(OBJ->state[0x10]) != 0x04;
    }
    if (!alive) {
        WR8(OBJ->kind[slot], 0x9C);
        WR8(OBJ->state[slot], 0);
        return;
    }
    (void)step_list(slot, BIT_LIST, &y, 0xB877);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xB887);
    move(slot, 0xB88A);
    if (RD8(OBJ->work_f[slot]) < 0x02) {
        if (RD8(OBJ->work_g[slot]) < 0x80) {
            angle = angle_to_player(slot, 0xB89B);
            WR8(ZP->temp02, angle);
            WR8(ZP->temp00, 0x01);
            value = RD8(OBJ->work_d[slot]);
            WR8(ZP->temp01, value);
            angle = turn_toward(0xB8A9);
            WR8(OBJ->work_d[slot], angle);
            return;
        }
    }
    low = sub_bytes(RD8(OBJ->work_g[slot]), 0x20, true);
    WR8(OBJ->work_g[slot], low.value);
    high = sub_bytes(RD8(OBJ->work_f[slot]), 0x00, low.carry);
    WR8(OBJ->work_f[slot], high.value);
}

void abi_HomingBit12DC(void)
{
    HomingBit12DC(cpu.x);
}

/*
 * @routine 10CC:6AD ArmOfSlot10_10CC
 * @run 70:BEAD
 * WHAT IT DOES: An arm of slot $10: its place and facing, and the box and damage for its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ArmOfSlot10_10CC(uint8_t slot)
{
    uint8_t value, row, index;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBEB5);
        WR8(OBJ->hitbox_on[slot], 0x82);
        if (RD8(OBJ->start_arg[slot]) == 0) {
            return;
        }
        WR8(OBJ->hitbox_on[slot], 0x01);
        WR8(OBJ->work_c[slot], 0);
        WR8(OBJ->work_b[slot], 0);
        WR8(OBJ->hitbox_half_w[slot], 0x30);
        WR8(OBJ->hitbox_half_h[slot], 0x18);
        return;
    }
    copy_place(0x10, slot, 0xBEDA);
    value = RD8(OBJ->facing_left[0x10]);
    WR8(OBJ->facing_left[slot], value);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    row = (uint8_t)(RD8(OBJ->frame[0x10]) - ARM_FIRST_FRAME);
    if (row >= ARM_FRAMES) {
        WR8(OBJ->hitbox_dx[slot], 0);
        WR8(OBJ->hitbox_dy[slot], 0xCC);
        WR8(OBJ->hitbox_half_w[slot], 0x10);
        WR8(OBJ->hitbox_half_h[slot], 0x0A);
        return;
    }
    index = (uint8_t)(row << 2);
    value = table_byte(ARM_BOXES, index);
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte(ARM_BOXES + 1, index);
    WR8(OBJ->hitbox_dy[slot], value);
    value = table_byte(ARM_BOXES + 2, index);
    WR8(OBJ->hitbox_half_w[slot], value);
    value = table_byte(ARM_BOXES + 3, index);
    WR8(OBJ->hitbox_half_h[slot], value);
    WR8(OBJ->work_c[slot], 0x02);
    if (RD8(OBJ->frame[0x10]) != 0xA7) {
        return;
    }
    WR8(OBJ->work_c[slot], 0x03);
}

void abi_ArmOfSlot10_10CC(void)
{
    ArmOfSlot10_10CC(cpu.x);
}

/*
 * @routine 117F:180 OrbitingSkull117F
 * @run 71:D180
 * WHAT IT DOES: An orbiting piece at its leader's attribute, speeding up and weaving; goes (sound $10) after OBJ_WORK_N.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void OrbitingSkull117F(uint8_t slot)
{
    uint8_t leader, value, index;
    Sum low, high;

    leader = RD8(OBJ->work_l[slot]);
    value = RD8(OBJ->sprite_attr[leader]);
    WR8(OBJ->sprite_attr[slot], value);
    jsr_push(0xD18C);
    (void)OrbitPrevious117F(slot);
    jsr_pop();
    if (RD8(OBJ->work_n[slot]) != 0) {
        if (DEC8(OBJ->work_n[slot]) == 0) {
            sound(SKULL_SOUND, slot, 0, 0xD19B);             /* Y 0, as the velocity from the angle leaves it */
            WR8(OBJ->kind[slot], SKULL_GONE_KIND);
            WR8(OBJ->state[slot], 0);
            return;
        }
    }
    if (RD8(OBJ->work_j[slot]) < 0x06) {
        low = add_bytes(RD8(OBJ->work_k[slot]), 0x08, false);
        WR8(OBJ->work_k[slot], low.value);
        high = add_bytes(RD8(OBJ->work_j[slot]), 0x00, low.carry);
        WR8(OBJ->work_j[slot], high.value);
    }
    WR8(ZP->temp01, 0x04);
    WR8(ZP->temp00, 0x00);
    scale_by(ScaleByCosine, RD8(OBJ->work_g[slot]), 0xD1CA);
    value = RD8(OBJ->work_f[slot]);
    low = add_bytes(value, rd8(zProduct1), false);
    WR8(OBJ->work_f[slot], low.value);
    value = RD8(OBJ->work_e[slot]);
    high = add_bytes(value, rd8(zProduct2), low.carry);
    WR8(OBJ->work_e[slot], high.value);
    index = (uint8_t)((RD8(OBJ->work_i[slot]) & 0x03) << 1);
    value = RD8(OBJ->work_h[slot]);
    low = add_bytes(value, table_byte(SKULL_RATES, index), false);
    WR8(OBJ->work_h[slot], low.value);
    value = RD8(OBJ->work_g[slot]);
    high = add_bytes(value, table_byte(SKULL_RATES + 1, index), low.carry);
    WR8(OBJ->work_g[slot], high.value);
    if (!high.carry) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x40);
    WR8(OBJ->work_f[slot], 0);
    INC8(OBJ->work_i[slot]);
}

void abi_OrbitingSkull117F(void)
{
    OrbitingSkull117F(cpu.x);
}

/*
 * @routine 161F:06A ConveyorLift161F
 * @run 71:D06A
 * WHAT IT DOES: A moving walkway on a slope: carries the player along and down its height table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ConveyorLift161F(uint8_t slot)
{
    uint8_t distance, value, index, y, push;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xD072);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x0D);
        return;
    }
    if ((side_of_player(slot, 0xD080) & 0x02) != 0) {
        goto off;
    }
    distance = distance_x(slot, 0xD087).distance;
    if (distance >= LIFT_WIDTH) {
        goto off;
    }
    wr8(zBiosAl, distance);
    value = table_byte(LIFT_HEIGHTS, distance);
    WR8(ZP->temp09, value);
    WR8(ZP->temp08, 0x40);
    y = distance;
    if (!contact_shim(slot, &y, 0xD09A)) {
        goto off;
    }
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    if (rd8(zBiosAl) >= LIFT_FAR_HALF) {
        index = (uint8_t)(index + 4);
    }
    value = table_byte(LIFT_PUSHES, index);
    wr8(zPushXLo, value);
    value = table_byte(LIFT_PUSHES + 1, index);
    wr8(zPushXHi, value);
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push | 0x10));
    if (RD8(OBJ->work_e[slot]) != 0) {
        push = rd8(zPlayerPush);
        wr8(zPlayerPush, (uint8_t)(push | 0x20));
        value = RD8(OBJ->work_d[slot]);
        push = RD8(ZP->temp09);
        wr8(zPushYHi, (uint8_t)(value - push));
    }
    value = RD8(ZP->temp09);
    WR8(OBJ->work_d[slot], value);
    WR8(OBJ->work_e[slot], 0x01);
    goto list;
off:
    WR8(OBJ->work_e[slot], 0);
list:
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    set_list(LIFT_LISTS, index);
    y = index;
    (void)StepObjectFrames(slot, &y);                        /* a tail jump */
}

void abi_ConveyorLift161F(void)
{
    ConveyorLift161F(cpu.x);
}

/*
 * @routine 09EB:32B CircleOnWater09EB
 * @run 70:B32B
 * WHAT IT DOES: Sweeps across the water by one of four swings, splashing; at each swing's end sound $A3 and the next from the right.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void CircleOnWater09EB(uint8_t slot)
{
    uint8_t y = 0, push, index, value;
    Sum low, high;

    (void)step_list(slot, WATER_LIST, &y, 0xB336);
    WR8(OBJ->y_lo[slot], WATER_SURFACE);
    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x2C);
    (void)contact_shim(slot, &y, 0xB346);
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    jsr_push(0xB34F);
    (void)SpawnEveryFew09EB_3C4(slot, y);
    jsr_pop();
    index = (uint8_t)(RD8(OBJ->work_k[slot]) << 2);
    push8(index);
    value = table_byte(WATER_SWINGS, index);
    WR8(ZP->temp00, value);
    value = table_byte(WATER_SWINGS + 1, index);
    WR8(ZP->temp01, value);
    scale_by(ScaleByCosine, RD8(OBJ->work_i[slot]), 0xB366);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    move_x(slot, 0xB373);
    index = pull8();
    value = RD8(OBJ->work_j[slot]);
    low = add_bytes(value, table_byte(WATER_SWINGS + 2, index), false);
    WR8(OBJ->work_j[slot], low.value);
    value = RD8(OBJ->work_i[slot]);
    high = add_bytes(value, table_byte(WATER_SWINGS + 3, index), low.carry);
    WR8(OBJ->work_i[slot], high.value);
    push_flags_shim(high);
    jsr_push(0xB38B);
    SoundAtCount09EB(slot, index);
    jsr_pop();
    if (!pull_flags_shim()) {
        return;
    }
    WR8(OBJ->work_l[slot], 0x40);
    sound(WATER_SOUND, slot, index, 0xB398);
    WR8(OBJ->work_i[slot], 0);
    WR8(OBJ->work_j[slot], 0);
    WR8(OBJ->x_hi[slot], 0);
    low = sub_bytes(0xC0, rd8(ScrollXLo), true);
    WR8(OBJ->x_lo[slot], low.value);
    value = (uint8_t)((uint8_t)(RD8(OBJ->work_k[slot]) + 1) & 0x03);
    WR8(OBJ->work_k[slot], value);
}

void abi_CircleOnWater09EB(void)
{
    CircleOnWater09EB(cpu.x);
}
