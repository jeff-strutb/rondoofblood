/*
 * Maria standing (state 0, 01DD in bank $6D): the state's steps by OBJ_SUBSTATE (MariaStandSteps: still, attacking,
 * the item crash), the ground checks every grounded step makes first, and the ledge she takes hold of.
 *
 * The ground checks end the step themselves when one fires: they pull the step's return address off the stack
 * (PLA, PLA) and jump to the fall, the jump, the item crash or the attack, whose RTS then returns to the step's
 * caller. MariaGroundChecks says so (dropped), and the step ends with nothing more.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_STAND = 0, STATE_WALK = 1, STEP_ATTACK = 1, STEP_CROUCH_LOOK = 9, LOOK_TIMER = 0x20,
    ANIMATION_STAND_LOOK = 7, ANIMATION_WALK = 0, ATTACK_ANIMATION = 0x20, STAND_FRAME_START = 1,
    PAD_I = 0x01, PAD_UP = 0x10, PAD_RIGHT = 0x20, PAD_LEFT = 0x80, COLUMN_SOLID = 0x01,
    STAND_STILL_STEP = 0xA61C, STAND_ATTACK_STEP = 0xA4C4, STAND_CRASH_STEP = 0xA4E7,
    CLIMB_STEP = 2, CLIMB_PAST_EDGE = 8, CLIMB_LOW_BELOW = 0x0A, CLIMB_HIGH_BELOW = 0x1E, CLIMB_EDGE_BIT = 0x04,
    CLIMB_LOW_NEAR = 7, CLIMB_HIGH_EDGE_ADD = 7,
    STATE_CLIMB_LOW_EDGE = 5, STATE_CLIMB_LOW_OPEN = 6, STATE_CLIMB_HIGH_EDGE = 7, STATE_CLIMB_HIGH_OPEN = 8
};
#define MariaStandSteps_TBL MariaStandSteps

/*
 * What callers read: after her state frame nothing. MariaGroundChecks' callers need to know whether it dropped their
 * return (PLA PLA, then a tail JMP): it returns that; MariaClimbStart takes the column MariaLedgeCheck left in X.
 */

/* What MariaLedgeCheck leaves for its callers' BCC and for MariaClimbStart: C, and X the column. */
static LedgeFound ledge_of(MariaLedge ledge)
{
    return ledge_found(ledge);
}


/*
 * @routine 01DD:4C4 MariaStandAttackFrame
 * @run 6D:A4C4
 * WHAT IT DOES: Step 1 of standing, the attack: while her animation runs, as standing still (MariaStandFrame), and
 * with OBJ_WORK_A $20 (the attack's animation) still set that is all; when it has stopped, or OBJ_WORK_A has changed,
 * the columns under her, a landing with footing, and back to standing in state 0.
 * HOW: MariaAnimationRunning's Z; MariaStandFrame; OBJ_WORK_A compared with $20; MariaReadColumns, MariaHasNoFooting,
 * MariaLandOnFloor; the tail JMP to MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStandAttackFrame(void)
{
    AnimationStep running;
    FootingCheck footing;

    JSR_AT(0xA4C7, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        JSR_AT(0xA4CC, MariaStandFrame());
        if (RD8(OBJ->work_a[OBJECT_PLAYER]) == ATTACK_ANIMATION) {
            return;
        }
    }
    JSR_AT(0xA4D7, (void)MariaReadColumns());
    JSR_AT(0xA4DA, footing = MariaHasNoFooting());
    if (!footing.no_floor) {
        JSR_AT(0xA4DF, (void)MariaLandOnFloor());
    }
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_STAND) {
        return;
    }
    MariaStand();
}

void abi_MariaStandAttackFrame(void)
{
    MariaStandAttackFrame();
}


/*
 * @routine 01DD:5E2 MariaStateStand
 * @run 6D:A5E2
 * WHAT IT DOES: State 0: the step's handler, from MariaStandSteps (still, the attack, the item crash).
 * HOW: A BSR to MariaStepIndex, then the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateStand(void)
{
    uint8_t step, doubled, lo;
    uint16_t target;

    JSR_AT(0xA5E4, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaStandSteps, doubled);
    target = (uint16_t)(lo | (TBL8(MariaStandSteps, doubled + 1) << 8));
    switch (target) {
    case STAND_STILL_STEP:
        MariaStandFrame();
        break;
    case STAND_ATTACK_STEP:
        MariaStandAttackFrame();
        break;
    case STAND_CRASH_STEP:
        MariaCrashFrame();
        break;
    default:
        cpu.a = doubled;                                  /* its code, entered as the JMP leaves the processor */
        cpu.x = doubled;
        abi_nz(doubled);
        abi_flag(P_C, (step & 0x80) != 0);
        run_routine(target);
        break;
    }
}

void abi_MariaStateStand(void)
{
    MariaStateStand();
}

/* PLA PLA: her caller's return taken off the stack. */
static void drop_caller(void)
{
    (void)pull8();
    (void)pull8();
}


/*
 * @routine 01DD:5ED MariaGroundChecks
 * @run 6D:A5ED
 * WHAT IT DOES: The checks a step on the ground makes first: the columns under her; no footing, she falls; the jump
 * pressed, she jumps; a landing; then the item crash and the attack button. When one of them fires, the step ends
 * there: its return address is pulled and the fall, the jump, the item crash or the attack runs in its place.
 * HOW: MariaReadColumns, MariaHasNoFooting, MariaJumpPressed, MariaLandOnFloor, MariaTryItemCrash and MariaUseItem,
 * each carry set firing; PLA, PLA, then the JMP to MariaToFall, MariaJump, MariaCrashOnGround or MariaAttackFromUse.
 * WAITS: no.
 * Entry: nothing. Exit: true when it dropped its caller's return (PLA PLA) and went on to her fall, jump, crash or
 * item: the caller then ends at once. False: nothing its callers read (each makes its next call).
 */
bool MariaGroundChecks(void)
{
    FootingCheck footing;
    ItemCrash crash;
    TurnWindow use;
    bool jump;

    JSR_AT(0xA5F0, (void)MariaReadColumns());
    JSR_AT(0xA5F3, footing = MariaHasNoFooting());
    if (footing.no_floor) {
        drop_caller();
        MariaToFall();
        return true;
    }
    JSR_AT(0xA5F8, jump = MariaJumpPressed());
    if (jump) {
        drop_caller();
        MariaJump();
        return true;
    }
    JSR_AT(0xA5FD, (void)MariaLandOnFloor());
    JSR_AT(0xA600, crash = MariaTryItemCrash());
    if (crash.how == CRASH_STARTED) {
        drop_caller();
        MariaCrashOnGround();
        return true;
    }
    JSR_AT(0xA605, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        drop_caller();
        MariaAttackFromUse();
        return true;
    }
    return false;
}

void abi_MariaGroundChecks(void)
{
    (void)MariaGroundChecks();
}


/*
 * @routine 01DD:61C MariaStandFrame
 * @run 6D:A61C
 * WHAT IT DOES: Step 0 of standing (and of the standing attack, which calls it): the ground checks; a ledge, she takes
 * hold of it; MariaUpHeld, she crouches. In step 0: up pressed, she looks up (animation 7, its step 9, timer $20, one
 * tick); outside state 0, while PlayerStartPose is set, frame 1; else when her animation has stopped, with no push on
 * the floor and all three columns under her solid, the next idle animation (OBJ_WORK_A plus one), otherwise animation
 * 7. Then, right or left held, she faces that way and, unless button I is held, walks (state 1, animation 0).
 * HOW: MariaGroundChecks, MariaLedgeCheck and MariaClimbStart, MariaUpHeld and MariaCrouch; TST of zPadPressed and
 * zPadHeld; MariaSetAnimation, MariaAnimationTick, MariaAnimationRunning; the pad's forced presses off before facing.
 * The walk runs on into MariaSetAnimationZero.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaStandFrame(void)
{
    LedgeFound ledge;
    AnimationStep running;
    uint8_t value, held, facing;
    bool up, idle;

    jsr_push(0xA61F);
    if (MariaGroundChecks()) {
        return;                                           /* the checks took this routine's return */
    }
    jsr_pop();
    JSR_AT(0xA622, ledge = ledge_of(MariaLedgeCheck()));
    if (ledge.found) {
        MariaClimbStart(ledge.column);
        return;
    }
    JSR_AT(0xA62A, up = MariaUpHeld());
    if (up) {
        MariaCrouch();
        return;
    }
    if (RD8(OBJ->substate[OBJECT_PLAYER]) != STEP_ATTACK) {
        if (RD8(ZP->pad_pressed) & PAD_UP) {
            WR8(OBJ->work_a[OBJECT_PLAYER], ANIMATION_STAND_LOOK);
            JSR_AT(0xA643, (void)MariaSetAnimation(ANIMATION_STAND_LOOK));
            WR8(OBJ->scroll_band[OBJECT_PLAYER], STEP_CROUCH_LOOK);
            WR8(OBJ->hurt_timer[OBJECT_PLAYER], LOOK_TIMER);
            JSR_AT(0xA650, (void)MariaAnimationTick());
        } else {
            value = RD8(OBJ->state[OBJECT_PLAYER]);
            if (value != STATE_STAND) {
                value = RD8(PVARS2->start_pose);
            }
            if (value != 0) {
                WR8(OBJ->frame[OBJECT_PLAYER], STAND_FRAME_START);
            } else {
                JSR_AT(0xA666, running = MariaAnimationRunning());
                if (animation_z(running)) {
                    idle = false;
                    if ((RD8(ZP->player_push) & 0x01) == 0) {
                        value = RD8(PVARS->column_hit[0]);
                        value &= RD8(PVARS->column_hit[1]);
                        value &= RD8(PVARS->column_hit[2]);
                        idle = (value & COLUMN_SOLID) != 0;
                    }
                    if (idle) {
                        INC8(OBJ->work_a[OBJECT_PLAYER]);
                        value = RD8(OBJ->work_a[OBJECT_PLAYER]);
                        JSR_AT(0xA684, (void)MariaSetAnimation(value));
                    } else {
                        JSR_AT(0xA696, (void)MariaSetAnimation(ANIMATION_STAND_LOOK));
                    }
                }
            }
        }
    }
    facing = 0;
    held = RD8(ZP->pad_held);
    if (!(held & PAD_RIGHT)) {
        facing = 1;
        held = RD8(ZP->pad_held);
        if (!(held & PAD_LEFT)) {
            return;
        }
    }
    JSR_AT(0xA69B, MariaPadForcesOff());
    WR8(OBJ->facing_left[OBJECT_PLAYER], facing);
    if (RD8(ZP->pad_held) & PAD_I) {
        return;
    }
    WR8(OBJ->state[OBJECT_PLAYER], STATE_WALK);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    MariaSetAnimationZero();                              /* on into it */
}

void abi_MariaStandFrame(void)
{
    MariaStandFrame();
}


/*
 * @routine 01DD:746 MariaClimbStart
 * @run 6D:A746
 * WHAT IT DOES: Takes hold of the ledge MariaLedgeCheck found, to climb it: the low ledge (zTemp01 0) or the high one,
 * each in one of two holds by whether the point past the ledge's edge reads bit 2: states 5 and 6 low, 7 and 8 high.
 * PlayerClimbReach is how far she has to go across to the edge; on the high ledge she faces the way the reach points.
 * She stops, and the state's step is 2.
 * HOW: The column's offset (MariaColumnOffset) and 8 more past it, read $0A below her for the low ledge, $1E for the
 * high (MariaReadBelow); the reach from the offset less zTemp00 for the low, less the column's RichterColumnX for the
 * high. Animation 0 unless she was walking. The pad's forced presses go off first.
 * WAITS: no.
 * Entry: X the column (MariaLedgeCheck leaves it; MariaColumnOffset and RichterColumnX are read by it). Exit:
 * nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaClimbStart(uint8_t column)
{
    ColumnOffset offset;
    TileRead read;
    uint8_t value, base, state;
    bool past;
    Sum across, reach, row;

    JSR_AT(0xA749, MariaPadForcesOff());
    WR8(ZP->fieldc4, 0);
    WR8(PVARS->may_leave_top, 1);
    if (RD8(ZP->temp01) == 0) {
        value = RD8(ZP->temp00);
        push8(value);
        JSR_AT(0xA75A, offset = MariaColumnOffset(column));
        base = RD8(OBJ->x_lo[OBJECT_PLAYER]);
        across = add_bytes(add_bytes(offset.value, base, false).value, CLIMB_PAST_EDGE, false);
        WR8(ZP->temp00, across.value);
        base = RD8(OBJ->y_lo[OBJECT_PLAYER]);
        row = add_bytes(base, CLIMB_LOW_BELOW, false);
        /* The read may hand the tile to the stage's code, entered with X the column and Y the offset's index. */
        cpu.x = column;
        cpu.y = offset.index;
        JSR_AT(0xA76C, read = MariaReadBelow(row.value, row.carry));
        past = (tile_answer(read) & CLIMB_EDGE_BIT) != 0;
        value = pull8();
        WR8(ZP->temp00, value);
        JSR_AT(past ? 0xA776 : 0xA79E, offset = MariaColumnOffset(column));
        base = RD8(ZP->temp00);
        across = sub_bytes(offset.value, base, true);
        if (past) {
            reach = sub_bytes(across.value, CLIMB_PAST_EDGE, true);
            state = STATE_CLIMB_LOW_EDGE;
        } else {
            reach = add_bytes(add_bytes(across.value, CLIMB_LOW_NEAR, false).value, CLIMB_PAST_EDGE, false);
            state = STATE_CLIMB_LOW_OPEN;
        }
    } else {
        JSR_AT(0xA7AE, offset = MariaColumnOffset(column));
        base = RD8(OBJ->x_lo[OBJECT_PLAYER]);
        across = add_bytes(add_bytes(offset.value, base, false).value, CLIMB_PAST_EDGE, false);
        WR8(ZP->temp00, across.value);
        base = RD8(OBJ->y_lo[OBJECT_PLAYER]);
        row = add_bytes(base, CLIMB_HIGH_BELOW, false);
        cpu.x = column;
        cpu.y = offset.index;
        JSR_AT(0xA7C0, read = MariaReadBelow(row.value, row.carry));
        past = (tile_answer(read) & CLIMB_EDGE_BIT) != 0;
        JSR_AT(past ? 0xA7C7 : 0xA7E3, offset = MariaColumnOffset(column));
        base = RD8(PVARS->column_x[column]);
        across = sub_bytes(offset.value, base, true);
        if (past) {
            reach = add_bytes(across.value, CLIMB_HIGH_EDGE_ADD, false);
            state = STATE_CLIMB_HIGH_EDGE;
        } else {
            reach = across;
            state = STATE_CLIMB_HIGH_OPEN;
        }
        WR8(OBJ->facing_left[OBJECT_PLAYER], 0);
        if (reach.value & 0x80) {
            INC8(OBJ->facing_left[OBJECT_PLAYER]);
        }
    }
    WR8(PVARS->climb_reach, reach.value);
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_WALK) {
        JSR_AT(0xA78D, (void)MariaSetAnimation(ANIMATION_WALK));
    }
    WR8(OBJ->substate[OBJECT_PLAYER], CLIMB_STEP);
    WR8(OBJ->state[OBJECT_PLAYER], state);
    MariaStopMoving();
}

void abi_MariaClimbStart(void)
{
    MariaClimbStart(cpu.x);
}
