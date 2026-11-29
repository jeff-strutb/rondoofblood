/*
 * Stage 05's objects, runs C8EB-D082.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage05_objects_a.h"
#include "stage05_objects_c.h"
#include "calls_b.h"

enum {
    StepThenNext093EList = 0xC92A,              /* a frame list */
    ChooseByDistance093ERows = 0xC967,          /* sixteen rows */
    ChooseByDistance093EStates = 0xC977,        /* states by row */
    PickWaitThenMove093EWaits = 0xC994,         /* four waits */
    StepWaiting093EList = 0xC9CE,               /* a frame list */
    CountToTurn093ECounts = 0xC9D5,             /* four counts */
    AimNearPlayer093EOffsets = 0xCA09,          /* angle offsets */
    AimNearPlayer093EWaits = 0xCA11,            /* waits */
    CurveSlowing093EList = 0xCA53,              /* a frame list */
    DriftToPlayer093ESpeeds = 0xCAA7,           /* speed words by side */
    DriftUntilWait093EList = 0xCA53,            /* a frame list */
    DriftByHeight093ESpeeds = 0xCAA7,           /* speed words by side */
    BySubstate093ECADFHandlers = 0xCAF1,        /* a handler per substate */
    DashByFacing093ESpeeds = 0xCB51,            /* VX words by facing */
    DashThenAim093EList = 0xCB8C,               /* a frame list */
    FlyThenState4_093EList = 0xCBC7,            /* a frame list */
    AimBesidePlayer093EOffsets = 0xCC02,        /* X offset words by facing */
    FlyAtPoint093EList = 0xCC3D,                /* a frame list */
    ThrowAtFrame6C_093EList = 0xCC7A,           /* a frame list */
    AimAtPoint50_093EXs = 0xCCBD,               /* X by facing */
    FlyUntilEdge093EList = 0xCCE4,              /* a frame list */
    SpitAtFrame6C_093EList = 0xCD25,            /* a frame list */
    BySubstate093ECD6BHandlers = 0xCD7D,        /* a handler per substate */
    LungeFromHolder093EOffsets = 0xCDD5,        /* two angle offsets */
    LungeAway093EList = 0xCDF3,                 /* a frame list */
    DieWithSparks093ETimes = 0xCE68,            /* eight counts */
    FlameBurst093EList = 0xCED6,                /* a frame list */
    FlameBurst093EBoxes = 0xCF81,               /* four bytes by frame */
    LaunchFlame093ESpeeds = 0xCF1D,             /* VX high by facing */
    LaunchFlame093EAngles = 0xCF1F,             /* base angle by facing */
    LaunchFlame093ESpread = 0xCF21,             /* angle by number */
    FlyFlame093EList = 0xCF41,                  /* a frame list */
    ByState093ECFABHandlers = 0xCFBD,           /* a handler per state */
    FacePlayerInSomeStates093EFaced = 0xCFDA,   /* whether each state faces the player */
    SetHitBoxByFrame093FBoxes = 0xD605,         /* four bytes by frame from 1 */
    DriveBodyBelow093FSpeeds = 0xD56F,          /* VX high and VY high by frame from 1 */
};

/* JSR to a routine of this file or a typed callee. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

static PlayerDistance distance_y(uint8_t slot, uint16_t ret)
{
    PlayerDistance distance;

    CALL(ret, distance = DistanceYToPlayer(slot));
    return distance;
}

/*
 * @routine 093E:0EB LoadPaleEnemy093E
 * @run 71:C8EB
 * WHAT IT DOES: Loads the record with attribute $8D.
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoadPaleEnemy093E(uint8_t slot)
{
    load_record(slot, 0xC8EE);
    WR8(OBJ->sprite_attr[slot], 0x8D);
}

void abi_LoadPaleEnemy093E(void)
{
    LoadPaleEnemy093E(cpu.x);
}

/*
 * @routine 093E:0F4 WakeWhenNear093E
 * @run 71:C8F4
 * WHAT IT DOES: Argument 0: within $74 of the player, drops the attribute, sets loop flags $60 and a hit box, and goes on.
 * HOW: DistanceXToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WakeWhenNear093E(uint8_t slot)
{
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    if (distance_x(slot, 0xC8FC).distance >= 0x74) {
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x60));
    WR8(OBJ->hitbox_on[slot], 0x02);
    INC8(OBJ->state[slot]);
}

void abi_WakeWhenNear093E(void)
{
    WakeWhenNear093E(cpu.x);
}

/*
 * @routine 093E:114 StepThenNext093E
 * @run 71:C914
 * WHAT IT DOES: Steps the list at $C92A; at its end keeps $20 in OBJ_WORK_J and goes on.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StepThenNext093E(uint8_t slot)
{
    uint8_t y = 0;

    if (step_list_high_first(slot, StepThenNext093EList, &y, 0xC91F) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_j[slot], 0x20);
    INC8(OBJ->state[slot]);
}

void abi_StepThenNext093E(void)
{
    StepThenNext093E(cpu.x);
}

/*
 * @routine 093E:139 ChooseByDistance093E
 * @run 71:C939
 * WHAT IT DOES: Restarts the animation and substate. Far from the player, state 6; near, a random state from two tables.
 * HOW: DistanceXToPlayer, DistanceYToPlayer, NextRandom.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChooseByDistance093E(uint8_t slot)
{
    uint8_t pick, row;

    restart_animation(slot);
    WR8(OBJ->substate[slot], 0);
    if (distance_x(slot, 0xC945).distance >= 0x60 || distance_y(slot, 0xC94C).distance >= 0x60) {
        WR8(OBJ->state[slot], 0x06);
        return;
    }
    pick = (uint8_t)(random_byte(0xC959) & 0x0F);
    row = rd8((uint16_t)(ChooseByDistance093ERows + pick));
    WR8(OBJ->state[slot], rd8((uint16_t)(ChooseByDistance093EStates + row)));
}

void abi_ChooseByDistance093E(void)
{
    ChooseByDistance093E(cpu.x);
}

/*
 * @routine 093E:179 PickWaitThenMove093E
 * @run 71:C979
 * @stop C994
 * WHAT IT DOES: Substate 0 takes a random wait and restarts the animation; substate 1 moves ($C998).
 * HOW: NextRandom and a table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PickWaitThenMove093E(uint8_t slot)
{
    uint8_t pick;

    if (RD8(OBJ->substate[slot]) != 0) {
        StepWaiting093E(slot);
        return;
    }
    pick = (uint8_t)(random_byte(0xC981) & 0x03);
    WR8(OBJ->work_k[slot], rd8((uint16_t)(PickWaitThenMove093EWaits + pick)));
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_PickWaitThenMove093E(void)
{
    PickWaitThenMove093E(cpu.x);
}

/*
 * @routine 093E:198 StepWaiting093E
 * @run 71:C998
 * WHAT IT DOES: Steps the list at $C9CE, then counts ($C9A3).
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
 * CountToTurn093E.
 */
void StepWaiting093E(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, StepWaiting093EList, &y, 0xC9A3);
    CountToTurn093E(slot);
}

void abi_StepWaiting093E(void)
{
    StepWaiting093E(cpu.x);
}

/*
 * @routine 093E:1A3 CountToTurn093E
 * @run 71:C9A3
 * WHAT IT DOES: Counts OBJ_WORK_K to state 3, else OBJ_WORK_J to state 7 with a new random count.
 * HOW: Two countdowns.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountToTurn093E(uint8_t slot)
{
    uint8_t pick;

    if (DEC8(OBJ->work_k[slot]) == 0) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if (DEC8(OBJ->work_j[slot]) != 0) {
        return;
    }
    pick = (uint8_t)(random_byte(0xC9B6) & 0x03);
    WR8(OBJ->work_j[slot], rd8((uint16_t)(CountToTurn093ECounts + pick)));
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x07);
    WR8(OBJ->substate[slot], 0);
}

void abi_CountToTurn093E(void)
{
    CountToTurn093E(cpu.x);
}

/*
 * @routine 093E:1D9 AimNearPlayer093E
 * @run 71:C9D9
 * @stop CA09
 * WHAT IT DOES: Substate 0 takes the angle to the player plus the row's offset, a wait, a turn of $0200 and counts the row on; substate 1 curves ($CA19).
 * HOW: AngleToPlayer and tables.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AimNearPlayer093E(uint8_t slot)
{
    uint8_t row, angle;

    if (RD8(OBJ->substate[slot]) != 0) {
        CurveSlowing093E(slot);
        return;
    }
    WR8(OBJ->piece_place[slot], angle_to_player(slot, 0xC9E1));
    row = (uint8_t)(RD8(OBJ->fall_lo[slot]) & 0x07);
    angle = RD8(OBJ->piece_place[slot]);
    WR8(OBJ->piece_place[slot], (uint8_t)(angle + rd8((uint16_t)(AimNearPlayer093EOffsets + row))));
    WR8(OBJ->work_k[slot], rd8((uint16_t)(AimNearPlayer093EWaits + row)));
    WR8(OBJ->swoop_speed_lo[slot], 0x02);
    WR8(OBJ->swoop_speed_hi[slot], 0);
    INC8(OBJ->fall_lo[slot]);
    INC8(OBJ->substate[slot]);
}

void abi_AimNearPlayer093E(void)
{
    AimNearPlayer093E(cpu.x);
}

/*
 * @routine 093E:219 CurveSlowing093E
 * @run 71:CA19
 * WHAT IT DOES: Steps the list at $CA53 and moves at the angle, slowing the speed by 8; then counts ($C9A3).
 * HOW: SetVelocityFromAngle with the speed word.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
 * CountToTurn093E.
 */
void CurveSlowing093E(uint8_t slot)
{
    uint8_t y = 0, low, high;

    (void)step_list_high_first(slot, CurveSlowing093EList, &y, 0xCA24);
    WR8(ZP->temp00, RD8(OBJ->swoop_speed_hi[slot]));
    WR8(ZP->temp01, RD8(OBJ->swoop_speed_lo[slot]));
    velocity_from(RD8(OBJ->piece_place[slot]), slot, 0xCA34);
    move(slot, 0xCA37);
    high = RD8(OBJ->swoop_speed_lo[slot]);
    if ((high | RD8(OBJ->swoop_speed_hi[slot])) != 0) {
        low = RD8(OBJ->swoop_speed_hi[slot]);
        WR8(OBJ->swoop_speed_hi[slot], (uint8_t)(low - 0x08));
        high = RD8(OBJ->swoop_speed_lo[slot]);
        WR8(OBJ->swoop_speed_lo[slot], (uint8_t)(high - (low < 0x08)));
    }
    CountToTurn093E(slot);
}

void abi_CurveSlowing093E(void)
{
    CurveSlowing093E(cpu.x);
}

/*
 * @routine 093E:25A DriftToPlayer093E
 * @run 71:CA5A
 * @stop CAA7
 * WHAT IT DOES: Substate 0 stops, then drifts toward the player on each axis $60 or more away, with a wait of $20; substate 1 moves ($CAAB).
 * HOW: Speed tables by side.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriftToPlayer093E(uint8_t slot)
{
    uint8_t row;

    if (RD8(OBJ->substate[slot]) != 0) {
        DriftUntilWait093E(slot);
        return;
    }
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    if (distance_x(slot, 0xCA6E).distance >= 0x60) {
        row = (uint8_t)((side_of_player(slot, 0xCA75) & 0x01) << 1);
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DriftToPlayer093ESpeeds + 1 + row)));
        WR8(OBJ->vx_lo[slot], rd8((uint16_t)(DriftToPlayer093ESpeeds + row)));
    }
    if (distance_y(slot, 0xCA88).distance >= 0x60) {
        row = (uint8_t)(side_of_player(slot, 0xCA8F) & 0x02);
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(DriftToPlayer093ESpeeds + 1 + row)));
        WR8(OBJ->vy_lo[slot], rd8((uint16_t)(DriftToPlayer093ESpeeds + row)));
    }
    WR8(OBJ->work_k[slot], 0x20);
    INC8(OBJ->substate[slot]);
}

void abi_DriftToPlayer093E(void)
{
    DriftToPlayer093E(cpu.x);
}

/*
 * @routine 093E:2AB DriftUntilWait093E
 * @run 71:CAAB
 * WHAT IT DOES: Steps the list at $CA53 and moves; the wait over, state 3.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriftUntilWait093E(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, DriftUntilWait093EList, &y, 0xCAB6);
    move(slot, 0xCAB9);
    if (DEC8(OBJ->work_k[slot]) == 0) {
        WR8(OBJ->state[slot], 0x03);
    }
}

void abi_DriftUntilWait093E(void)
{
    DriftUntilWait093E(cpu.x);
}

/*
 * @routine 093E:2C4 DriftByHeight093E
 * @run 71:CAC4
 * WHAT IT DOES: Takes the Y speed for being above or below the player, a wait of $20 and the next substate.
 * HOW: SideOfPlayer bit 1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriftByHeight093E(uint8_t slot)
{
    uint8_t row = (uint8_t)(side_of_player(slot, 0xCAC7) & 0x02);

    WR8(OBJ->vy_hi[slot], rd8((uint16_t)(DriftByHeight093ESpeeds + 1 + row)));
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(DriftByHeight093ESpeeds + row)));
    WR8(OBJ->work_k[slot], 0x20);
    INC8(OBJ->substate[slot]);
}

void abi_DriftByHeight093E(void)
{
    DriftByHeight093E(cpu.x);
}

/*
 * @routine 093E:2DF BySubstate093ECADF
 * @run 71:CADF
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $CAF1.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093ECADF(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093ECADFHandlers);
}

void abi_BySubstate093ECADF(void)
{
    BySubstate093ECADF(cpu.x);
}

/*
 * @routine 093E:305 ChooseAttack093E
 * @run 71:CB05
 * WHAT IT DOES: One time in four substate 7; else level with the player substate 1, below it substate 4.
 * HOW: NextRandom, DistanceYToPlayer, SideOfPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ChooseAttack093E(uint8_t slot)
{
    if ((random_byte(0xCB08) & 0x03) == 0) {
        WR8(OBJ->substate[slot], 0x07);
        return;
    }
    if (distance_y(slot, 0xCB15).distance < 0x18) {
        WR8(OBJ->substate[slot], 0x01);
        return;
    }
    if ((side_of_player(slot, 0xCB22) & 0x02) == 0) {
        WR8(OBJ->substate[slot], 0x07);
        return;
    }
    WR8(OBJ->substate[slot], 0x04);
}

void abi_ChooseAttack093E(void)
{
    ChooseAttack093E(cpu.x);
}

/*
 * @routine 093E:33C DashByFacing093E
 * @run 71:CB3C
 * WHAT IT DOES: The X speed for the facing and the next substate.
 * HOW: A table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DashByFacing093E(uint8_t slot)
{
    uint8_t row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);

    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(DashByFacing093ESpeeds + 1 + row)));
    WR8(OBJ->vx_lo[slot], rd8((uint16_t)(DashByFacing093ESpeeds + row)));
    INC8(OBJ->substate[slot]);
}

void abi_DashByFacing093E(void)
{
    DashByFacing093E(cpu.x);
}

/*
 * @routine 093E:355 DashThenAim093E
 * @run 71:CB55
 * WHAT IT DOES: Moves while the list at $CB8C steps; at its end aims at the player at speed $0300, faces them and goes on with a wait of $38.
 * HOW: AngleToPlayer and SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DashThenAim093E(uint8_t slot)
{
    uint8_t y = 0, angle;

    move_x(slot, 0xCB58);
    if (step_list_high_first(slot, DashThenAim093EList, &y, 0xCB63) != FRAME_LIST_ENDED) {
        return;
    }
    push8(angle_to_player(slot, 0xCB68));
    WR8(ZP->temp01, 0x03);
    WR8(ZP->temp00, 0x00);
    angle = pull8();
    velocity_from(angle, slot, 0xCB75);
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xCB78) & 0x01));
    restart_animation(slot);
    WR8(OBJ->work_k[slot], 0x38);
    INC8(OBJ->substate[slot]);
}

void abi_DashThenAim093E(void)
{
    DashThenAim093E(cpu.x);
}

/*
 * @routine 093E:3A5 FlyThenState4_093E
 * @run 71:CBA5
 * WHAT IT DOES: Steps the list at $CBC7 and moves; the wait over, state 4.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyThenState4_093E(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, FlyThenState4_093EList, &y, 0xCBB0);
    move(slot, 0xCBB3);
    if (DEC8(OBJ->work_k[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_FlyThenState4_093E(void)
{
    FlyThenState4_093E(cpu.x);
}

/*
 * @routine 093E:3D6 AimBesidePlayer093E
 * @run 71:CBD6
 * WHAT IT DOES: Aims at a point beside the player at speed $0140, with a wait of $30.
 * HOW: AngleToPlayerOffset.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AimBesidePlayer093E(uint8_t slot)
{
    uint8_t row, angle;
    AngleExit aim;

    row = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    WR8(ZP->temp08, rd8((uint16_t)(AimBesidePlayer093EOffsets + row)));
    WR8(ZP->temp09, rd8((uint16_t)(AimBesidePlayer093EOffsets + 1 + row)));
    WR8(ZP->temp0a, 0);
    WR8(ZP->temp0b, 0);
    CALL(0xCBEC, aim = AngleToPlayerOffset(slot));
    push8(aim.a);
    WR8(ZP->temp01, 0x01);
    WR8(ZP->temp00, 0x40);
    angle = pull8();
    velocity_from(angle, slot, 0xCBF9);
    WR8(OBJ->work_k[slot], 0x30);
    INC8(OBJ->substate[slot]);
}

void abi_AimBesidePlayer093E(void)
{
    AimBesidePlayer093E(cpu.x);
}

/*
 * @routine 093E:406 FlyAtPoint093E
 * @run 71:CC06
 * @stop CC3B
 * WHAT IT DOES: Steps the list at $CC3D, moving and facing the player. The wait over, state 3 ($CC6B); below the player at $20-$2F down, next substate.
 * HOW: DistanceYToPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyAtPoint093E(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, FlyAtPoint093EList, &y, 0xCC11);
    move(slot, 0xCC14);
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xCC17) & 0x01));
    if (DEC8(OBJ->work_k[slot]) == 0) {
        RestartState3_093E(slot);
        return;
    }
    if ((side_of_player(slot, 0xCC24) & 0x02) == 0) {
        return;
    }
    if ((distance_y(slot, 0xCC2B).distance & 0xF0) != 0x20) {
        return;
    }
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_FlyAtPoint093E(void)
{
    FlyAtPoint093E(cpu.x);
}

/*
 * @routine 093E:444 ThrowAtFrame6C_093E
 * @run 71:CC44
 * WHAT IT DOES: Steps the list at $CC7A; at its end, or with no free slot, state 3 ($CC6B). At frame $6C starts a kind $2F object.
 * HOW: FindFreeSlotFrom50.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void ThrowAtFrame6C_093E(uint8_t slot)
{
    uint8_t y = 0, to;
    FrameStep step;

    step = step_list_high_first(slot, ThrowAtFrame6C_093EList, &y, 0xCC4F);
    if (step == FRAME_LIST_ENDED) {
        RestartState3_093E(slot);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x6C) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom50, &to, 0xCC5D)) {
        RestartState3_093E(slot);
        return;
    }
    start_at_place(0x2F, slot, to, 0xCC64);
    WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
}

void abi_ThrowAtFrame6C_093E(void)
{
    ThrowAtFrame6C_093E(cpu.x);
}

/*
 * @routine 093E:46B RestartState3_093E
 * @run 71:CC6B
 * WHAT IT DOES: State 3 from its start.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void RestartState3_093E(uint8_t slot)
{
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_RestartState3_093E(void)
{
    RestartState3_093E(cpu.x);
}

/*
 * @routine 093E:499 AimAtPoint50_093E
 * @run 71:CC99
 * WHAT IT DOES: Aims at the point the facing picks (Y $50) at speed $0140 and goes on.
 * HOW: AngleToPoint.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void AimAtPoint50_093E(uint8_t slot)
{
    uint8_t facing, angle;
    AngleExit aim;

    facing = RD8(OBJ->facing_left[slot]);
    WR8(ZP->temp08, rd8((uint16_t)(AimAtPoint50_093EXs + facing)));
    WR8(ZP->temp09, 0);
    WR8(ZP->temp0a, 0x50);
    WR8(ZP->temp0b, 0);
    CALL(0xCCAC, aim = AngleToPoint(slot));
    push8(aim.a);
    WR8(ZP->temp01, 0x01);
    WR8(ZP->temp00, 0x40);
    angle = pull8();
    velocity_from(angle, slot, 0xCCB9);
    INC8(OBJ->substate[slot]);
}

void abi_AimAtPoint50_093E(void)
{
    AimAtPoint50_093E(cpu.x);
}

/*
 * @routine 093E:4BF FlyUntilEdge093E
 * @run 71:CCBF
 * WHAT IT DOES: Moves and steps the list at $CCE4; at its end or within $10 of a screen side, next substate.
 * HOW: Compares of X low.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyUntilEdge093E(uint8_t slot)
{
    uint8_t y = 0, place;

    move(slot, 0xCCC2);
    if (step_list(slot, FlyUntilEdge093EList, &y, 0xCCCD) != FRAME_LIST_ENDED) {
        place = RD8(OBJ->x_lo[slot]);
        if (place < 0xF0 && place >= 0x10) {
            return;
        }
    }
    restart_animation(slot);
    INC8(OBJ->substate[slot]);
}

void abi_FlyUntilEdge093E(void)
{
    FlyUntilEdge093E(cpu.x);
}

/*
 * @routine 093E:4FD SpitAtFrame6C_093E
 * @run 71:CCFD
 * WHAT IT DOES: Steps the list at $CD25; at frame $6C starts the six flames ($CD44), at its end state 3.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void SpitAtFrame6C_093E(uint8_t slot)
{
    uint8_t y = 0;
    FrameStep step;

    step = step_list_high_first(slot, SpitAtFrame6C_093EList, &y, 0xCD08);
    if (step == FRAME_LIST_ENDED) {
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x6C) {
        return;
    }
    StartSevenFlames093E(slot);
}

void abi_SpitAtFrame6C_093E(void)
{
    SpitAtFrame6C_093E(cpu.x);
}

/*
 * @routine 093E:544 StartSevenFlames093E
 * @run 71:CD44
 * WHAT IT DOES: Sound $25 and up to seven kind $36 flames in free slots, facing this way and numbered.
 * HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void StartSevenFlames093E(uint8_t slot)
{
    uint8_t to;

    sound(0x25, slot, 0, 0xCD49);
    WR8(ZP->temp00, 0x07);
    WR8(ZP->temp01, 0);
    do {
        if (!find_slot(FindFreeSlotFrom30, &to, 0xCD52)) {
            return;
        }
        start_at_place(0x36, slot, to, 0xCD59);
        WR8(OBJ->facing_left[to], RD8(OBJ->facing_left[slot]));
        WR8(OBJ->piece_next[to], RD8(ZP->temp01));
        INC8(ZP->temp01);
    } while (DEC8(ZP->temp00) != 0);
}

void abi_StartSevenFlames093E(void)
{
    StartSevenFlames093E(cpu.x);
}

/*
 * @routine 093E:56B BySubstate093ECD6B
 * @run 71:CD6B
 * WHAT IT DOES: Goes to the substate's handler.
 * HOW: A table of handlers at $CD7D.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void BySubstate093ECD6B(uint8_t slot)
{
    cpu.x = slot;                                         /* the substate's handler takes the object in X */
    jump_by_substate(slot, BySubstate093ECD6BHandlers);
}

void abi_BySubstate093ECD6B(void)
{
    BySubstate093ECD6B(cpu.x);
}

/*
 * @routine 093E:583 LungeFromHolder093E
 * @run 71:CD83
 * WHAT IT DOES: Aims from the holder's hit box (OBJ_WORK_L) at speed $0400, a random half-angle off, with a wait of $14.
 * HOW: AngleToPoint and SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LungeFromHolder093E(uint8_t slot)
{
    uint8_t holder, offset, place, pick, angle;
    AngleExit aim;

    holder = RD8(OBJ->work_l[slot]);
    WR8(ZP->temp00, RD8(OBJ->hitbox_dx[holder]));
    if (RD8(OBJ->facing_left[holder]) != 0) {
        offset = RD8(ZP->temp00);
        WR8(ZP->temp00, (uint8_t)((offset ^ 0xFF) + 1));
    }
    place = RD8(OBJ->x_lo[holder]);
    offset = RD8(ZP->temp00);
    WR8(ZP->temp08, (uint8_t)(place + offset));
    WR8(ZP->temp09, (uint8_t)(RD8(OBJ->x_hi[holder]) + (place + offset > 0xFF)));
    WR8(ZP->temp0b, RD8(OBJ->y_hi[holder]));
    WR8(ZP->temp0a, RD8(OBJ->y_lo[holder]));
    CALL(0xCDB3, aim = AngleToPoint(slot));
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp01, 0x04);
    WR8(ZP->temp00, 0x00);
    pick = (uint8_t)(random_byte(0xCDC0) & 0x01);
    angle = RD8(ZP->temp02);
    angle = (uint8_t)(angle + rd8((uint16_t)(LungeFromHolder093EOffsets + pick)));
    velocity_from(angle, slot, 0xCDCC);
    WR8(OBJ->work_k[slot], 0x14);
    INC8(OBJ->substate[slot]);
}

void abi_LungeFromHolder093E(void)
{
    LungeFromHolder093E(cpu.x);
}

/*
 * @routine 093E:5D7 LungeAway093E
 * @run 71:CDD7
 * WHAT IT DOES: Steps the list at $CDF3 and moves; the wait over, reloads $14 and goes on.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LungeAway093E(uint8_t slot)
{
    uint8_t y = 0;

    (void)step_list_high_first(slot, LungeAway093EList, &y, 0xCDE2);
    move(slot, 0xCDE5);
    if (DEC8(OBJ->work_k[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_k[slot], 0x14);
    INC8(OBJ->substate[slot]);
}

void abi_LungeAway093E(void)
{
    LungeAway093E(cpu.x);
}

/*
 * @routine 093E:602 CountThenState3_093E
 * @run 71:CE02
 * WHAT IT DOES: The wait over, state 3 from its start.
 * HOW: A countdown.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void CountThenState3_093E(uint8_t slot)
{
    if (DEC8(OBJ->work_k[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
}

void abi_CountThenState3_093E(void)
{
    CountThenState3_093E(cpu.x);
}

/*
 * @routine 093E:613 DieWithSparks093E
 * @run 71:CE13
 * WHAT IT DOES: Substate 0: frame $43 and a count of $40. Then falls, cleared at the count's end, sparking at eight counts.
 * HOW: SparkOfRow093E.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count it goes on to
 * SparkOfRow093E with the row.
 */
void DieWithSparks093E(uint8_t slot)
{
    uint8_t row, count;

    if (RD8(OBJ->substate[slot]) == 0) {
        WR8(OBJ->frame[slot], 0x43);
        WR8(OBJ->rain_count[slot], 0x40);
        INC8(OBJ->substate[slot]);
        return;
    }
    (void)gravity_unlimited(slot, 0xCE29);
    move_y(slot, 0xCE2C);
    if (DEC8(OBJ->rain_count[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    for (row = 0; row < 0x08; row++) {
        count = RD8(OBJ->rain_count[slot]);
        if (count == rd8((uint16_t)(DieWithSparks093ETimes + row))) {
            SparkOfRow093E(slot, row);
            return;
        }
    }
}

void abi_DieWithSparks093E(void)
{
    DieWithSparks093E(cpu.x);
}

/*
 * @routine 093E:690 FlameBurst093E
 * @run 71:CE90
 * WHAT IT DOES: State 0 loads it with sound $26; later steps the list at $CED6 and takes the hit box the frame names, cleared at the end.
 * HOW: A box table by frame from $70.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void FlameBurst093E(uint8_t slot)
{
    uint8_t y = 0, index, row;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCE98);
        sound(0x26, slot, 0, 0xCE9D);
        return;
    }
    if (step_list(slot, FlameBurst093EList, &y, 0xCEA9) == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    index = (uint8_t)(RD8(OBJ->frame[slot]) - 0x70);
    if (index >= 0x05) {
        index = 0x05;
    }
    row = (uint8_t)(index << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(FlameBurst093EBoxes + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(FlameBurst093EBoxes + 1 + row)));
    WR8(OBJ->hitbox_half_w[slot], rd8((uint16_t)(FlameBurst093EBoxes + 2 + row)));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(FlameBurst093EBoxes + 3 + row)));
}

void abi_FlameBurst093E(void)
{
    FlameBurst093E(cpu.x);
}

/*
 * @routine 093E:6ED LaunchFlame093E
 * @run 71:CEED
 * @stop CF1D
 * WHAT IT DOES: State 0: loads it, steps once at -$18 upward with the facing's X, then takes an angle from the facing and its number at $0140; later flies ($CF28).
 * HOW: SetVelocityFromAngle.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LaunchFlame093E(uint8_t slot)
{
    uint8_t facing, number, angle;

    if (RD8(OBJ->state[slot]) != 0) {
        FlyFlame093E(slot);
        return;
    }
    load_record(slot, 0xCEF5);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->vx_hi[slot], rd8((uint16_t)(LaunchFlame093ESpeeds + facing)));
    WR8(OBJ->vy_hi[slot], 0xE8);
    move(slot, 0xCF06);
    angle = rd8((uint16_t)(LaunchFlame093EAngles + facing));
    number = RD8(OBJ->piece_next[slot]);
    angle = (uint8_t)(angle + rd8((uint16_t)(LaunchFlame093ESpread + number)));
    push8(angle);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x01);
    angle = pull8();
    (void)SetVelocityFromAngle(angle, slot);
}

void abi_LaunchFlame093E(void)
{
    LaunchFlame093E(cpu.x);
}

/*
 * @routine 093E:728 FlyFlame093E
 * @run 71:CF28
 * WHAT IT DOES: Steps the list at $CF41; on the first screen moves, else cleared.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FlyFlame093E(uint8_t slot)
{
    uint8_t y = 0, place;

    (void)step_list(slot, FlyFlame093EList, &y, 0xCF33);
    place = RD8(OBJ->x_hi[slot]);
    if ((place | RD8(OBJ->y_hi[slot])) != 0) {
        ClearObject(slot);
        return;
    }
    (void)ApplyVelocity(slot);
}

void abi_FlyFlame093E(void)
{
    FlyFlame093E(cpu.x);
}

/*
 * @routine 093E:799 HeadChecksThenBody093E
 * @run 71:CF99
 * WHAT IT DOES: Counts, faces the player in some states, checks for a hit, sets the hit box, goes to the state's handler and drives the body ($D032).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
 * DriveBodyBelow093F.
 */
void HeadChecksThenBody093E(uint8_t slot)
{
    INC8(OBJ->rain_count[slot]);
    CALL(0xCF9F, FacePlayerInSomeStates093E(slot));
    CALL(0xCFA2, State5WhenHit093E(slot));
    CALL(0xCFA5, SetHitBoxByFrame093F(slot));
    CALL(0xCFA8, ByState093ECFAB(slot));
    DriveBodyBelow093F(slot);
}

void abi_HeadChecksThenBody093E(void)
{
    HeadChecksThenBody093E(cpu.x);
}

/*
 * @routine 093E:7AB ByState093ECFAB
 * @run 71:CFAB
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $CFBD.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them; HeadChecksThenBody093E reads only X after it.
 */
void ByState093ECFAB(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState093ECFABHandlers);
}

void abi_ByState093ECFAB(void)
{
    ByState093ECFAB(cpu.x);
}

/*
 * @routine 093E:7C9 FacePlayerInSomeStates093E
 * @run 71:CFC9
 * WHAT IT DOES: Faces the player in the states the table at $CFDA marks.
 * HOW: SideOfPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
 */
void FacePlayerInSomeStates093E(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (rd8((uint16_t)(FacePlayerInSomeStates093EFaced + state)) == 0) {
        return;
    }
    WR8(OBJ->facing_left[slot], (uint8_t)(side_of_player(slot, 0xCFD4) & 0x01));
}

void abi_FacePlayerInSomeStates093E(void)
{
    FacePlayerInSomeStates093E(cpu.x);
}

/*
 * @routine 093E:7EA State5WhenHit093E
 * @run 71:CFEA
 * WHAT IT DOES: Under state 5, a hit goes to state 5 from its start.
 * HOW: Two tests.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
 */
void State5WhenHit093E(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) >= 0x05) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x05);
    WR8(OBJ->substate[slot], 0);
}

void abi_State5WhenHit093E(void)
{
    State5WhenHit093E(cpu.x);
}

/*
 * @routine 093F:007 SetHitBoxByFrame093F
 * @run 71:D007
 * WHAT IT DOES: The hit box the frame names (up to $23), its half width widened by 8.
 * HOW: A four-byte table.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; HeadChecksThenBody093E reads no register after it.
 */
void SetHitBoxByFrame093F(uint8_t slot)
{
    uint8_t index, row;

    index = (uint8_t)(RD8(OBJ->frame[slot]) - 0x01);
    if (index >= 0x22) {
        index = 0x22;
    }
    row = (uint8_t)(index << 2);
    WR8(OBJ->hitbox_dx[slot], rd8((uint16_t)(SetHitBoxByFrame093FBoxes + row)));
    WR8(OBJ->hitbox_dy[slot], rd8((uint16_t)(SetHitBoxByFrame093FBoxes + 1 + row)));
    WR8(OBJ->hitbox_half_w[slot], (uint8_t)(rd8((uint16_t)(SetHitBoxByFrame093FBoxes + 2 + row)) + 0x08));
    WR8(OBJ->hitbox_half_h[slot], rd8((uint16_t)(SetHitBoxByFrame093FBoxes + 3 + row)));
}

void abi_SetHitBoxByFrame093F(void)
{
    SetHitBoxByFrame093F(cpu.x);
}

/*
 * @routine 093F:032 DriveBodyBelow093F
 * @run 71:D032
 * WHAT IT DOES: With health under $17, once: puts the slot below in its next state and clears its pace bits. Else the slot below takes this place, facing and attribute, thrown at the frame's speed turned by facing, and moves one step.
 * HOW: CopyObjectPlace and ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DriveBodyBelow093F(uint8_t slot)
{
    uint8_t below, row;

    if (RD8(OBJ->work_j[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->health[slot]) < 0x17) {
        INC8(OBJ->state[slot - 1]);                       /* OBJ_STATE-1,X */
        INC8(OBJ->work_j[slot]);
        WR8(OBJ->pace[slot], (uint8_t)(RD8(OBJ->pace[slot]) & 0xFC));
        return;
    }
    below = (uint8_t)(slot - 1);
    CALL(0xD053, (void)CopyObjectPlace(slot, below));
    WR8(OBJ->facing_left[below], RD8(OBJ->facing_left[slot]));
    WR8(OBJ->sprite_attr[below], RD8(OBJ->sprite_attr[slot]));
    push8(slot);
    row = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x01) << 1);
    WR8(OBJ->vx_hi[below], rd8((uint16_t)(DriveBodyBelow093FSpeeds + row)));
    WR8(OBJ->vy_hi[below], rd8((uint16_t)(DriveBodyBelow093FSpeeds + 1 + row)));
    slot = pull8();
    if (RD8(OBJ->facing_left[below]) != 0) {
        negate_x(below, 0xD07E);
    }
    move(below, 0xD081);
}

void abi_DriveBodyBelow093F(void)
{
    DriveBodyBelow093F(cpu.x);
}
