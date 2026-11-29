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
#include "calls_b32.h"
#include "calls_lift_c.h"

enum {
    LIFT_SOUND = 0xC8,
    RIDER_ARG = 0x04, RIDER_LIT_LEFT = 0x70, RIDER_LIT_RIGHT = 0x90,
    SHARD_RISES = 0xC513, SHARD_DRIFTS = 0xC51B, SHARD_REST_KIND = 0x83,
    DRIP_FIRST = 0x1C, DRIP_END = 0x20, DRIP_KIND = 0x32,
    FLY_SPEEDS = 0xBD7C,
    PIECE_DRIFTS = 0xB0E1, PIECE_RISES = 0xB0E9,
    SPEW_STEPS = 0xAECE, SPEW_KIND = 0x9A, SETTLE_KIND = 0x88, SETTLE_X = 0x020C, SETTLE_Y = 0xA8,
    BELL_STEP = 0xB22B
};

/* A table word, high byte first. */
#define PUT_WORD_HL(low_column, high_column, table, index)                           \
    do {                                                                             \
        WR8(high_column, table_byte((uint16_t)((table) + 1), (index)));              \
        WR8(low_column, table_byte((table), (index)));                               \
    } while (0)
/* A table word, low byte first. */
#define PUT_WORD_LH(low_column, high_column, table, index)                           \
    do {                                                                             \
        WR8(low_column, table_byte((table), (index)));                               \
        WR8(high_column, table_byte((uint16_t)((table) + 1), (index)));              \
    } while (0)

/* The overlay's routine at $B22B: X the object. */
static void bell_step_shim(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xBDAC, BELL_STEP);
}

static uint8_t random_wait(uint16_t ret)
{
    return (uint8_t)((random_byte(ret) & 0x3F) + 0x40);
}

/*
 * @routine 0EBB:1EB LiftWhenRoute0EBB
 * @run 70:B1EB
 * WHAT IT DOES: Waits for the route to be set, then (sound $C8) sinks $20 counts and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void LiftWhenRoute0EBB(uint8_t slot, uint8_t y)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (state == 0) {
        load_record(slot, 0xB1F3);
        wr8((uint16_t)(StageVramBuffer + 2), 0x14);
        WR8(OBJ->work_d[slot], 0x20);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x05);
        WR8(OBJ->sprite_attr[slot], 0x88);
        return;
    }
    if (state == 1) {
        if (rd8(zField8C) == 0) {
            return;
        }
        sound(LIFT_SOUND, slot, y, 0xB219);
        INC8(OBJ->state[slot]);
        return;
    }
    INC8(OBJ->y_lo[slot]);
    INC8(OBJ->y_lo[slot]);
    if ((DEC8(OBJ->work_d[slot]) & 0x80) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_LiftWhenRoute0EBB(void)
{
    LiftWhenRoute0EBB(cpu.x, cpu.y);
}

/*
 * @routine 088C:3FB RiderOfSlot0_088C
 * @run 70:BBFB
 * WHAT IT DOES: Frame by the start argument; for 4 it rides slot 0, lit near the middle, until struck or the screen ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RiderOfSlot0_088C(uint8_t slot)
{
    uint8_t value, place;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBC03);
        value = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->frame[slot], value);
    }
    if (RD8(OBJ->start_arg[slot]) == RIDER_ARG) {
        if (rd8(HitAttackFlags) == 1) {
            ClearObject(slot);
            return;
        }
        value = RD8(OBJ->y_lo[0]);
        WR8(OBJ->y_lo[slot], value);
        place = RD8(OBJ->x_lo[0]);
        WR8(OBJ->x_lo[slot], place);
        if (place < RIDER_LIT_RIGHT && place >= RIDER_LIT_LEFT) {
            WR8(OBJ->frame[slot], 0x04);
        } else {
            WR8(OBJ->frame[slot], 0);
        }
    }
    if (rd8(zField83) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_RiderOfSlot0_088C(void)
{
    RiderOfSlot0_088C(cpu.x);
}

/*
 * @routine 0F6D:4B6 ShardUpThenRest0F6D
 * @run 71:C4B6
 * WHAT IT DOES: A shard thrown up at one of four speeds; falling fast, becomes kind $83.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShardUpThenRest0F6D(uint8_t slot)
{
    uint8_t index, speed;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC4BE);
        WR8(OBJ->vy_hi[slot], 0xF0);
        move_y(slot, 0xC4C6);
        index = (uint8_t)((random_byte(0xC4C9) & 0x03) << 1);
        PUT_WORD_LH(OBJ->vy_lo[slot], OBJ->vy_hi[slot], SHARD_RISES, index);
        PUT_WORD_LH(OBJ->vx_lo[slot], OBJ->vx_hi[slot], SHARD_DRIFTS, index);
        WR8(OBJ->frame[slot], 0x04);
        return;
    }
    move_x(slot, 0xC4EE);
    move_y(slot, 0xC4F1);
    gravity(slot, 0xC4F4);
    speed = RD8(OBJ->vy_hi[slot]);
    if ((speed & 0x80) != 0 || speed == 0) {
        return;
    }
    WR8(OBJ->kind[slot], SHARD_REST_KIND);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_ShardUpThenRest0F6D(void)
{
    ShardUpThenRest0F6D(cpu.x);
}

/*
 * @routine 161B:5A7 DripSpawner161B
 * @run 70:B5A7
 * WHAT IT DOES: On screen, drips kind $32 objects into slots $1C-$1F at random intervals.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DripSpawner161B(uint8_t slot)
{
    uint8_t value, drip;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB5AF);
        WR8(OBJ->work_e[slot], random_wait(0xB5B2));
        return;
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    value = RD8(OBJ->work_d[slot]);
    value = (uint8_t)(value | RD8(OBJ->work_e[slot]));
    if (value != 0) {
        low = sub_bytes(RD8(OBJ->work_e[slot]), 0x01, true);
        WR8(OBJ->work_e[slot], low.value);
        high = sub_bytes(RD8(OBJ->work_d[slot]), 0x00, low.carry);
        WR8(OBJ->work_d[slot], high.value);
        return;
    }
    drip = DRIP_FIRST;
    while (RD8(OBJ->kind[drip]) != 0) {
        drip++;
        if (drip >= DRIP_END) {
            WR8(OBJ->work_e[slot], random_wait(0xB5E9));
            return;
        }
    }
    start_at_place(DRIP_KIND, slot, drip, 0xB5F7);
    WR8(OBJ->work_e[slot], (uint8_t)(random_byte(0xB5FA) & 0x3F));
    WR8(OBJ->work_d[slot], 0x01);
}

void abi_DripSpawner161B(void)
{
    DripSpawner161B(cpu.x);
}

/*
 * @routine 101C:580 FlyUntilHit101C
 * @run 70:BD80
 * WHAT IT DOES: Flies; hit by the player, speeds off by the offset from slot 0 (state on) or, struck, falls back (state 3).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FlyUntilHit101C(uint8_t slot)
{
    uint8_t index, value, other, attr;

    move_x(slot, 0xBD83);
    if ((RD8(OBJ->hit_status[slot]) & 0x80) != 0) {
        index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        PUT_WORD_HL(OBJ->vx_lo[slot], OBJ->vx_hi[slot], FLY_SPEEDS, index);
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        attr = RD8(OBJ->sprite_attr[slot]);
        WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | 0x10));
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) == 0) {
        return;
    }
    value = RD8(OBJ->x_lo[slot]);
    other = RD8(OBJ->x_lo[0]);
    WR8(OBJ->vx_hi[slot], (uint8_t)(value - other));
    value = RD8(OBJ->y_lo[slot]);
    other = RD8(OBJ->y_lo[0]);
    WR8(OBJ->vy_hi[slot], (uint8_t)(value - other));
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_d[slot], 0x20);
    attr = RD8(OBJ->sprite_attr[slot]);
    WR8(OBJ->sprite_attr[slot], (uint8_t)(attr | 0x10));
    INC8(OBJ->state[slot]);
}

void abi_FlyUntilHit101C(void)
{
    FlyUntilHit101C(cpu.x);
}

/*
 * @routine 072B:081 ThrownPiece072B
 * @run 70:B081
 * WHAT IT DOES: Placed at the slot OBJ_WORK_D names, thrown at random, then given a random course.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ThrownPiece072B(uint8_t slot)
{
    uint8_t from, index, value, flags;

    from = RD8(OBJ->work_d[slot]);
    jsr_push(0xB087);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
    value = (uint8_t)((random_byte(0xB08A) & 0x1F) - 0x10);
    WR8(OBJ->vx_hi[slot], value);
    value = (uint8_t)((random_byte(0xB095) & 0x1F) - 0x18);
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xB0A0);
    value = (uint8_t)((random_byte(0xB0A3) & 0x03) + 1);
    WR8(OBJ->work_e[slot], value);
    index = (uint8_t)((random_byte(0xB0AC) & 0x03) << 1);
    PUT_WORD_HL(OBJ->vx_lo[slot], OBJ->vx_hi[slot], PIECE_DRIFTS, index);
    index = (uint8_t)((random_byte(0xB0BF) & 0x03) << 1);
    PUT_WORD_HL(OBJ->vy_lo[slot], OBJ->vy_hi[slot], PIECE_RISES, index);
    restart_animation(slot);
    flags = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(flags | 0x02));
    INC8(OBJ->state[slot]);
}

void abi_ThrownPiece072B(void)
{
    ThrownPiece072B(cpu.x);
}

/*
 * @routine 12DA:66E SpewAndSettle12DA
 * @run 70:AE6E
 * WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpewAndSettle12DA(uint8_t slot)
{
    uint8_t index, value, bit;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAE76);
        return;
    }
    for (;;) {
        index = (uint8_t)((RD8(OBJ->work_d[slot]) & 0x07) << 1);
        value = table_byte(SPEW_STEPS, index);
        WR8(OBJ->vx_hi[slot], value);
        value = table_byte(SPEW_STEPS + 1, index);
        WR8(OBJ->vy_hi[slot], value);
        move(slot, 0xAE8D);
        INC8(OBJ->work_d[slot]);
        if (!find_slot(FindFreeSlotFrom30, &bit, 0xAE93)) {
            break;
        }
        start_at_place(SPEW_KIND, slot, bit, 0xAE9A);
        WR8(OBJ->work_d[bit], 0x01);
        value = (uint8_t)(random_byte(0xAEA2) & 0x07);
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

void abi_SpewAndSettle12DA(void)
{
    SpewAndSettle12DA(cpu.x);
}

/*
 * @routine 0EBC:5A9 NoteBellPositions0EBC
 * @run 70:BDA9
 * WHAT IT DOES: Notes (OBJ_WORK_K of slots $11 and $13) when it passes under the places they stand for.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void NoteBellPositions0EBC(uint8_t slot)
{
    uint8_t value, other;

    bell_step_shim(slot);
    if (rd8(zGameSubMode) == 0x04) {
        return;
    }
    if (RD8(OBJ->y_lo[0]) == 1) {
        return;
    }
    if (RD8(OBJ->y_hi[0]) != 0) {
        return;
    }
    if (RD8(OBJ->work_k[0x11]) == 0) {
        value = RD8(OBJ->x_hi[slot]);
        value = (uint8_t)(value | RD8(OBJ->y_hi[slot]));
        if (value == 0) {
            value = RD8(OBJ->x_lo[slot]);
            if (value >= 0x68 && value < 0x70) {
                INC8(OBJ->work_k[0x11]);
            }
        }
    }
    (void)RD8(OBJ->kind[0x13]);                     /* read and not used */
    if (RD8(OBJ->work_k[0x13]) != 0) {
        return;
    }
    value = RD8(OBJ->x_hi[slot]);
    value = (uint8_t)(value | RD8(OBJ->y_hi[slot]));
    if (value != 0) {
        return;
    }
    if (RD8(OBJ->x_hi[0x13]) != 0) {
        return;
    }
    value = RD8(OBJ->x_lo[slot]);
    other = RD8(OBJ->x_lo[0x13]);
    if ((uint8_t)(value - other + 0x08) >= 0x10) {
        return;
    }
    INC8(OBJ->work_k[0x13]);
}

void abi_NoteBellPositions0EBC(void)
{
    NoteBellPositions0EBC(cpu.x);
}
