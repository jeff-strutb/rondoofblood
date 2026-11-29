/*
 * Maria's death (bank $6E, run from her overlay's vectors at $A00C and $A00F): the leap the death starts with, and
 * the frame of her death: knocked up and falling to a floor, the fall's end, then the stage's point steps
 * (MariaStagePointFrame, maria_objects_probe.c) until zField89 says it is over.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_DEATH_LEAP = 3, LEAP_TIMER = 6, LEAP_VY_LO = 0xC0, LEAP_VY_HI = 0xFC, ANIMATION_DEATH_LEAP = 0x1E,
    ANIMATION_DEATH_DOWN = 0x25, SCRIPT_DEATH_LEAP = 0x0B, SCRIPT_HELD = 1, SCRIPT_DEATH_FALL = 8,
    SCRIPT_DEATH_DOWN = 2, DEATH_GRAVITY = 0x20, FALL_SPEED_TOP = 7, DEATH_OFF_MAP = 1, TILE_BIT3 = 0x08,
    DISSOLVE_CLOCK = 0x40
};

/*
 * What callers read: nothing after the vectors (every caller writes A, X, Y and the flags first), and MariaDeathObjects
 * reads nothing MariaDeathFrame leaves (PlayerAndCameraFrame loads A first).
 */


/*
 * @routine 01DD:00C MariaVecDeathLeap
 * @run 6D:A00C
 * WHAT IT DOES: Her overlay's vector to MariaDeathLeap.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaDeathLeap.
 */
void MariaVecDeathLeap(void)
{
    MariaDeathLeap();
}

void abi_MariaVecDeathLeap(void)
{
    MariaVecDeathLeap();
}


/*
 * @routine 01DD:015 MariaVecClearObjectsBut
 * @run 6D:A015
 * WHAT IT DOES: Her overlay's vector to MariaClearObjectsBut.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaClearObjectsBut.
 */
void MariaVecClearObjectsBut(void)
{
    MariaClearObjectsBut();
}

void abi_MariaVecClearObjectsBut(void)
{
    MariaVecClearObjectsBut();
    cpu.x = 0x10;                                    /* MariaClearObjectsBut leaves X $10 */
}


/*
 * @routine 01E1:3A9 MariaDeathFrame
 * @run 6E:C3A9
 * WHAT IT DOES: A frame of her death. Step 0: the leap's timer, and at its end script 8 unless held; her animation and
 * the knock's speed; falling, a floor her column stands on lifts her onto it, stops her, animation $25, step 1, and
 * unless held script 2; else a bit-3 tile under column 0 starts the burst; gravity $0020 held at $07xx; off the bottom
 * of the map (Y high 1), it is over (zField89 1). Step 1: the columns, the floor, a landing, and when her animation
 * has stopped, the dissolve set up (OBJ_DISSOLVE_PHASE_K 0, OBJ_DISSOLVE_CLOCK_J $40) and step 2. Later steps,
 * MariaStagePointFrame.
 * HOW: OBJ_SUBSTATE; DEC of OBJ_ANIM_TIMER, TST of PlayerHeld, MariaStartHitScript; MariaAnimationTick, MariaKnockSpeedX;
 * MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, MariaLiftByColumn, MariaStopMoving, MariaSetAnimation;
 * MariaBit3Burst; the 16-bit add; MariaLandOnFloor, MariaAnimationRunning; the JMP to MariaStagePointFrame and a branch
 * into its end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaDeathFrame(void)
{
    FloorResult floor;
    ColumnRead solid;
    AnimationStep running;
    Cpu after;
    uint8_t step, value;
    Sum lo;

    step = RD8(OBJ->substate[OBJECT_PLAYER]);
    if (step != 0) {
        if ((uint8_t)(step - 1) != 0) {
            MariaStagePointFrame();
            return;
        }
        JSR_AT(0xC42B, (void)MariaReadColumns());
        JSR_AT(0xC42E, (void)MariaFloorCheck());
        JSR_AT(0xC431, (void)MariaLandOnFloor());
        JSR_AT(0xC434, running = MariaAnimationRunning());
        if (!animation_z(running)) {
            return;
        }
        WR8(OBJ->work_k[OBJECT_PLAYER], 0);
        WR8(OBJ->work_j[OBJECT_PLAYER], DISSOLVE_CLOCK);
        INC8(OBJ->substate[OBJECT_PLAYER]);
        return;
    }
    if (RD8(OBJ->anim_timer[OBJECT_PLAYER]) != 0 && DEC8(OBJ->anim_timer[OBJECT_PLAYER]) == 0
        && RD8(PVARS->held) == 0) {
        JSR_AT(0xC3C9, MariaStartHitScript(SCRIPT_DEATH_FALL));
    }
    JSR_AT(0xC3CC, (void)MariaAnimationTick());
    JSR_AT(0xC3CF, MariaKnockSpeedX());
    if (!(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)) {
        JSR_AT(0xC3D7, (void)MariaReadColumns());
        JSR_AT(0xC3DA, floor = MariaFloorCheck());
        if (floor.how != FLOOR_NONE) {
            JSR_AT(0xC3DF, solid = MariaSolidUnderColumn(floor.column));
            SHIM_EXIT(after, column_read_exit_shim(solid));
            if (after.p & P_Z) {
                JSR_AT(0xC3E4, (void)MariaLiftByColumn(floor.column));
                JSR_AT(0xC3E7, MariaStopMoving());
                JSR_AT(0xC3EC, (void)MariaSetAnimation(ANIMATION_DEATH_DOWN));
                INC8(OBJ->substate[OBJECT_PLAYER]);
                if (RD8(PVARS->held) != 0) {
                    return;
                }
                MariaStartHitScript(SCRIPT_DEATH_DOWN);
                return;
            }
        }
        if (RD8(PVARS->column_hit[0]) & TILE_BIT3) {
            JSR_AT(0xC404, MariaBit3Burst());
        }
    }
    value = RD8(OBJ->vy_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, DEATH_GRAVITY, false);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    value = add_bytes(value, 0, lo.carry).value;
    WR8(OBJ->vy_hi[OBJECT_PLAYER], value);
    if (!(value & 0x80) && value >= FALL_SPEED_TOP) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    }
    if (RD8(OBJ->y_hi[OBJECT_PLAYER]) != DEATH_OFF_MAP) {
        return;
    }
    WR8(ZP->field89, 1);                                  /* the BRA into MariaStagePointFrame's end: LDA #1, STA */
}

void abi_MariaDeathFrame(void)
{
    MariaDeathFrame();
}


/*
 * @routine 01E1:484 MariaDeathLeap
 * @run 6E:C484
 * WHAT IT DOES: The leap her death starts with: the side she is knocked to, lifted three rows, Y speed $FCC0,
 * animation $1E (plus OBJ_KNOCK_FORWARD), the death's sound, state 3 step 0, timer 6, script $0B, and held, script 1.
 * HOW: MariaHurtSide, MariaLiftThree, MariaSetAnimation, MariaDeathSound, MariaStartHitScript; the tail JMP to it when
 * held.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaDeathLeap(void)
{
    uint8_t animation;

    JSR_AT(0xC487, MariaHurtSide());
    JSR_AT(0xC48A, MariaLiftThree());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], LEAP_VY_LO);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], LEAP_VY_HI);
    animation = (uint8_t)(ANIMATION_DEATH_LEAP + RD8(OBJ->knock_forward[OBJECT_PLAYER]));
    JSR_AT(0xC49D, (void)MariaSetAnimation(animation));
    JSR_AT(0xC4A0, MariaDeathSound());
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_DEATH_LEAP);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], LEAP_TIMER);
    JSR_AT(0xC4B2, MariaStartHitScript(SCRIPT_DEATH_LEAP));
    if (RD8(PVARS->held) != 0) {
        MariaStartHitScript(SCRIPT_HELD);
    }
}

void abi_MariaDeathLeap(void)
{
    MariaDeathLeap();
}
