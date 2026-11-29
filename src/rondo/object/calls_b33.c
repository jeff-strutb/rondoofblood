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
#include "calls_b33.h"
#include "calls_lift_c.h"

enum {
    BRAKE_STEPS = 0xBE61, BRAKE_THEN = 0xBD30,
    SPEW_STEPS = 0xAE96, SPEW_KIND = 0x9A, SETTLE_KIND = 0x88, SETTLE_X = 0x020C, SETTLE_Y = 0xA8,
    SHIELD_BOXES = 0xCE70, SHIELD_SOUND = 0x12, SHIELD_FRAMES = 0x2D, LEADER_KIND = 0x2F,
    DOOR_LIST_SLOT = 0x06, DOOR_FADE = 0x0C,
    CONVEYOR_REACHES = 0xCF6B, CONVEYOR_PUSHES = 0xCF6D, CONVEYOR_HEIGHT = 0x1E
};

void abi_ProbeTileSideBit1(void);                          /* object/enemies_l8_st25_more.c */

/* ProbeTileSideBit1 (its typed result is private to enemies_l8_st25_more.c): true at a tile with bit 1. *slot: X,
 * which the tile read may change. */
static bool side_bit1_shim(uint8_t *slot)
{
    cpu.x = *slot;
    jsr_push(0xBE2D);
    abi_ProbeTileSideBit1();
    jsr_pop();
    *slot = cpu.x;
    return (cpu.p & P_C) != 0;
}

/* The jump to the overlay's routine at $BD30, entered with A 2 and X the object. */
static void brake_then_shim(uint8_t slot)
{
    cpu.a = 0x02;
    cpu.x = slot;
    run_routine(BRAKE_THEN);
}

/* The side the player is on, doubled from 2: the direction of the push. */
static void note_push_side(uint8_t slot, uint16_t ret)
{
    uint8_t side = (uint8_t)((uint8_t)((side_of_player(slot, ret) & 0x01) + 1) << 1);

    WR8(OBJ->work_d[slot], side);
}

/*
 * @routine 0F6C:622 BrakeSlide0F6C
 * @run 70:BE22
 * WHAT IT DOES: Slides, braking by the facing's step until it would turn back (or the list ends, or an edge): then hit-tested and $BD30.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BrakeSlide0F6C(uint8_t slot)
{
    uint8_t index, value, speed;
    L8NumberStep list;
    Sum low, high;

    move_x(slot, 0xBE25);
    jsr_push(0xBE28);
    list = StepListByNumberTableC585(slot, 0);                 /* Y is not read */
    jsr_pop();
    if (list.step != FRAME_LIST_ENDED && !side_bit1_shim(&slot)) {
        speed = RD8(OBJ->vx_hi[slot]);
        WR8(ZP->temp00, speed);
        index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        value = table_byte(BRAKE_STEPS, index);
        low = add_bytes(value, RD8(OBJ->vx_lo[slot]), false);
        WR8(OBJ->vx_lo[slot], low.value);
        value = table_byte(BRAKE_STEPS + 1, index);
        high = add_bytes(value, RD8(OBJ->vx_hi[slot]), low.carry);
        WR8(OBJ->vx_hi[slot], high.value);
        if (((high.value ^ RD8(ZP->temp00)) & 0x80) == 0) {
            return;
        }
    }
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0x02);
    brake_then_shim(slot);
}

void abi_BrakeSlide0F6C(void)
{
    BrakeSlide0F6C(cpu.x);
}

/*
 * @routine 13FA:636 SpewAndSettle13FA
 * @run 70:AE36
 * WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpewAndSettle13FA(uint8_t slot)
{
    uint8_t index, value, bit;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAE3E);
        return;
    }
    for (;;) {
        index = (uint8_t)((RD8(OBJ->work_d[slot]) & 0x07) << 1);
        value = table_byte(SPEW_STEPS, index);
        WR8(OBJ->vx_hi[slot], value);
        value = table_byte(SPEW_STEPS + 1, index);
        WR8(OBJ->vy_hi[slot], value);
        move(slot, 0xAE55);
        INC8(OBJ->work_d[slot]);
        if (!find_slot(FindFreeSlotFrom30, &bit, 0xAE5B)) {
            break;
        }
        start_at_place(SPEW_KIND, slot, bit, 0xAE62);
        WR8(OBJ->work_d[bit], 0x01);
        value = (uint8_t)(random_byte(0xAE6A) & 0x07);
        WR8(OBJ->work_e[bit], value);
    }
    WR8(OBJ->kind[slot], SETTLE_KIND);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    low = sub_bytes((uint8_t)SETTLE_X, rd8(ScrollXLo), true);
    WR8(OBJ->x_lo[slot], low.value);
    high = sub_bytes((uint8_t)(SETTLE_X >> 8), rd8(ScrollXHiScreen), low.carry);
    WR8(OBJ->x_hi[slot], high.value);
    WR8(OBJ->y_lo[slot], SETTLE_Y);
}

void abi_SpewAndSettle13FA(void)
{
    SpewAndSettle13FA(cpu.x);
}

/*
 * @routine 117E:60E ShieldPartByLeader117E
 * @run 71:CE0E
 * WHAT IT DOES: Rides the kind $2F object before it with the box for its frame (sound $12 when hit); gone without it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void ShieldPartByLeader117E(uint8_t slot, uint8_t y)
{
    uint8_t leader, frame, index, value;
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);          /* a tail jump */
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) >= 0x02) {
        sound(SHIELD_SOUND, slot, y, 0xCE22);
        WR8(OBJ->invuln_timer[slot], 0x05);
    }
    leader = (uint8_t)(slot - 1);
    jsr_push(0xCE2D);
    (void)CopyObjectPlaceBack(leader, slot);
    jsr_pop();
    frame = (uint8_t)(RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot) - 0x01);
    if (frame >= SHIELD_FRAMES) {
        WR8(OBJ->hitbox_half_w[slot], 0);
        WR8(OBJ->hitbox_half_h[slot], 0);
        return;
    }
    index = (uint8_t)(frame << 2);
    value = table_byte(SHIELD_BOXES, index);
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte(SHIELD_BOXES + 1, index);
    WR8(OBJ->hitbox_dy[slot], value);
    value = table_byte(SHIELD_BOXES + 2, index);
    WR8(OBJ->hitbox_half_w[slot], value);
    value = table_byte(SHIELD_BOXES + 3, index);
    WR8(OBJ->hitbox_half_h[slot], value);
    value = RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot);
    WR8(OBJ->facing_left[slot], value);
    value = RD8_IDX((uint16_t)(COL(OBJ->hitbox_on) - 1), slot);
    WR8(OBJ->hitbox_on[slot], value);
    if (RD8_IDX((uint16_t)(COL(OBJ->kind) - 1), slot) == LEADER_KIND) {
        return;
    }
    ClearObject(slot);
}

void abi_ShieldPartByLeader117E(void)
{
    ShieldPartByLeader117E(cpu.x, cpu.y);
}

/*
 * @routine 0EBB:098 DoorWithSecret0EBB
 * @run 70:B098
 * WHAT IT DOES: A route door (on zField82 3 first needing the kind 7 catch); the argument's high digit picks a list channel, else arguments 2-5 fade the music.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DoorWithSecret0EBB(uint8_t slot)
{
    uint8_t value, arg, ready, list;

    if (rd8(zField82) == 0x03 && RD8(OBJ->work_f[slot]) == 0) {
        if (RD8(OBJ->kind[5]) != 0x07) {
            return;
        }
        wr8(PlayerKind7Caught, 0x01);
        INC8(OBJ->work_f[slot]);
        return;
    }
    value = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    ready = rd8(PlayerDoorReady);
    if ((value & ready) == 0) {
        return;
    }
    value = RD8(OBJ->hit_taken[slot]);
    if (value == 0 || value >= 0x03) {
        return;
    }
    value = (uint8_t)((RD8(OBJ->start_arg[slot]) & 0x0F) + 1);
    wr8(zField8C, value);
    wr8(zSubStep, 0x03);
    INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0x40);
    arg = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0xF0);
    if (arg != 0) {
        if (arg == 0xF0) {
            return;
        }
        list = (uint8_t)((arg >> 4) | 0x80);
        push8(slot);
        jsr_push(0xB0F1);
        (void)StartListChannelKind2(list, DOOR_LIST_SLOT);
        jsr_pop();
        (void)pull8();                                       /* X, which nothing reads after */
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    if (arg < 0x02 || arg >= 0x06) {
        return;
    }
    (void)vec_cd_fade(DOOR_FADE);                            /* a tail jump */
}

void abi_DoorWithSecret0EBB(void)
{
    DoorWithSecret0EBB(cpu.x);
}

/*
 * @routine 161E:700 ConveyorByCharacter161E
 * @run 71:CF00
 * WHAT IT DOES: At the player's height (exactly $1E) pushes them along, by direction, within a reach that depends on the character.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ConveyorByCharacter161E(uint8_t slot)
{
    uint8_t arg, side, y, distance, value, reach;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCF08);
        goto reset;
    }
    jsr_push(0xCF0F);
    distance = DistanceYToPlayer(slot).distance;
    jsr_pop();
    if (distance != CONVEYOR_HEIGHT) {
        goto reset;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        note_push_side(slot, 0xCF1B);
    }
    arg = RD8(OBJ->start_arg[slot]);
    wr8(zBiosAl, arg);
    side = side_of_player(slot, 0xCF2A);
    push8(side);
    if ((side & 0x01) == 0) {
        value = rd8(zBiosAl);
        wr8(zBiosAl, (uint8_t)(value >> 1));
    }
    y = (uint8_t)(rd8(zBiosAl) & 0x01);
    side = pull8();
    if ((side & 0x01) == 0) {
        y = (uint8_t)(y + 2);
    }
    distance = distance_x(slot, 0xCF3E).distance;
    distance = (uint8_t)(distance + rd8(zCharacter));
    distance = (uint8_t)(distance + rd8(zCharacter));
    reach = table_byte(CONVEYOR_REACHES, y);
    if (distance == reach) {
        note_push_side(slot, 0xCF62);
    } else if (distance > reach) {
        goto reset;
    }
    y = RD8(OBJ->work_d[slot]);
    value = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(value | 0x10));
    value = table_byte(CONVEYOR_PUSHES, y);
    wr8(zPushXLo, value);
    value = table_byte(CONVEYOR_PUSHES + 1, y);
    wr8(zPushXHi, value);
    return;
reset:
    WR8(OBJ->work_d[slot], 0);
}

void abi_ConveyorByCharacter161E(void)
{
    ConveyorByCharacter161E(cpu.x);
}
