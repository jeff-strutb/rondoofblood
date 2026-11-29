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
#include "calls_b35.h"
#include "calls_lift_c.h"
#include "calls_b4.h"
#include "calls_b6.h"
#include "calls_b14.h"
#include "hit_checks_b.h"
#include "leaf_b4.h"
#include "stage_enemies_l7.h"
#include "common_objects.h"

enum {
    ORB_SOUND = 0x2B, ORB_LAND_SOUND = 0x54, ORB_STEP = 0x06, ORB_FLOOR = 0x90,
    SWING_AMPLITUDES = 0xBAB6, SWING_RATES = 0xBABA,
    BARREL_SLOT = 0x13, BARREL_TOP = 0x1F, BARREL_SECOND_SLOT = 0x39, BARREL_KIND = 0x2F, BARREL_ROLL_KIND = 0xAA,
    POUNCE_LOW = 0xB5D0, POUNCE_CHECK = 0xB725,
    FISH_LISTS = 0xBA08, FISH_KIND = 0x2E, FISH_HIGH_FRAME = 0x5E, FISH_HEIGHT = 0x04,
    SHIELD_OFFSETS = 0xD010, SHIELD_FIRST_FRAME = 0x74,
    RING_SHOW = 0xD403, RING_KIND = 0xAA, RING_PIECES = 0x0B,
    HOP_SPEEDS = 0xB6F6, HOP_LIST = 0xB7CE, HOP_FALL_LIST = 0xB7D5, HOP_FLOOR = 0x78,
    BIRD_LIST = 0xCA52
};

/* The jump to the code before PounceChoice101B: A the pad shifted, X the object, Y slot 3's kind. */
static void pounce_low_shim(uint8_t slot, uint8_t pad, uint8_t kind)
{
    cpu.x = slot;
    cpu.y = kind;
    cpu.a = (uint8_t)(pad << 1);
    abi_flag(P_C, (pad & 0x80) != 0);
    abi_nz(cpu.a);
    run_routine(POUNCE_LOW);
}

/* The overlay's check at $B725: true when it answers C and Z. */
static bool pounce_check_shim(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xB621, POUNCE_CHECK);
    return (cpu.p & P_C) != 0 && (cpu.p & P_Z) != 0;
}

/* RestartIntoStateTwo101B (calls_b14.c) takes X from the registers. */
static void restart_two_shim(uint8_t slot)
{
    cpu.x = slot;
    RestartIntoStateTwo101B(slot);                           /* a tail jump */
}

/* hit_checks_b.c, still on the registers: X the object. */
static void hop_checks_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xB738);
    abi_SpawnAtRandom18DB();
    jsr_pop();
    cpu.x = slot;
    jsr_push(0xB73B);
    abi_HealthByFirstHit18DB();
    jsr_pop();
}

/* The carry the gravity leaves, which the landing test takes in. */
static bool gravity_carry_shim(GravityResult gravity)
{
    gravity_exit_shim(gravity);
    return (cpu.p & P_C) != 0;
}

/* The ring's other path: the code before StartRingByArg161F, with A the 2 compared. */
static void ring_show_shim(uint8_t slot)
{
    cpu.x = slot;
    cpu.a = 0x02;
    abi_flag(P_C, true);
    abi_nz(0);
    run_routine(RING_SHOW);
}

static void bounce_x(uint8_t slot)
{
    (void)NegateVelocityX(slot);                             /* a tail jump */
}

/* A barrel in slot to, if it is empty. */
static void throw_into_empty_slot(uint8_t slot, uint8_t to)
{
    if (RD8(OBJ->kind[to]) != 0) {
        return;
    }
    clear_slot(to, 0xBB7C);
    start_at_place(BARREL_KIND, slot, to, 0xBB81);
}

/* The platform stops: its X speed takes it back to where it started. */
static void swing_back(uint8_t slot)
{
    uint8_t value, other;
    Sum low, high;

    value = rd8(ScrollXLo);
    low = add_bytes(value, RD8(OBJ->x_lo[slot]), false);
    other = RD8(OBJ->work_n[slot]);
    low = sub_bytes(low.value, other, true);
    WR8(ZP->temp00, low.value);
    value = rd8(ScrollXHiScreen);
    high = add_bytes(value, RD8(OBJ->x_hi[slot]), low.carry);
    other = RD8(OBJ->work_m[slot]);
    high = sub_bytes(high.value, other, high.carry);
    WR8(ZP->temp01, high.value);
    value = RD8(ZP->temp00);
    WR8(OBJ->vx_hi[slot], (uint8_t)((value ^ 0xFF) + 1));
    WR8(OBJ->vx_lo[slot], 0);
}

/*
 * @routine 101B:5E7 PounceChoice101B
 * @run 70:B5E7
 * WHAT IT DOES: Nearer than $40, or after waiting, jumps (state 6); with slot 3 in use and the player at a pad, a bigger jump (state 7).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PounceChoice101B(uint8_t slot)
{
    uint8_t distance, kind, pad;

    distance = distance_x(slot, 0xB5EA).distance;
    if (distance < 0x40) {
        goto low;
    }
    kind = RD8(OBJ->kind[3]);
    if (kind != 0) {
        if (distance < 0x58) {
            pad = rd8(BiosPadState);
            if ((pad & 0x40) == 0) {
                pounce_low_shim(slot, pad, kind);
                return;
            }
            WR8(OBJ->work_e[slot], 0x04);
            jsr_push(0xB605);
            SpeedByPlayerSide101B(slot);
            jsr_pop();
            WR8(OBJ->state[slot], 0x07);
            WR8(OBJ->vy_hi[slot], 0xFC);
            WR8(OBJ->substate[slot], 0);
            restart_animation(slot);
            return;
        }
    }
    if (RD8(OBJ->substate[slot]) != 0) {
        if (DEC8(OBJ->work_f[slot]) == 0) {
            restart_two_shim(slot);
        }
        return;
    }
    if (!pounce_check_shim(slot)) {
        WR8(OBJ->work_f[slot], 0x50);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (DEC8(OBJ->work_f[slot]) != 0) {
        return;
    }
low:
    WR8(OBJ->work_e[slot], 0x02);
    jsr_push(0xB632);
    SpeedByPlayerSide101B(slot);
    jsr_pop();
    WR8(OBJ->state[slot], 0x06);
    WR8(OBJ->vy_hi[slot], 0xFA);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_PounceChoice101B(void)
{
    PounceChoice101B(cpu.x);
}

/* BB74: a kind $2F object into slot Y when it is empty; the routine also calls it with Y $39. */
/*
 * @routine 0EBC:30A ThrowBarrels0EBC
 * @run 70:BB0A
 * WHAT IT DOES: On screens 1-3 one kind $2F in slot $13; from 5, a kind $AA when slots $13-$1F are empty.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y. Exit: Y the last slot looked at, else kept (it reaches a debris sound).
 */
uint8_t ThrowBarrels0EBC(uint8_t slot, uint8_t y)
{
    uint8_t value, to;

    if ((RD8(OBJ->x_lo[slot]) & 0x80) != 0) {
        return y;
    }
    if (RD8(OBJ->x_hi[slot]) != 0) {
        return y;
    }
    value = RD8(OBJ->work_i[slot]);
    if (value == 0x13 || value == 0x12) {
        return y;
    }
    if (rd8(ScrollXHiScreen) < 0x05) {
        value = rd8(ScrollXHiScreen);
        if (value == 0 || value == 0x04) {
            return y;
        }
        throw_into_empty_slot(slot, BARREL_SLOT);            /* falls into it */
        return BARREL_SLOT;
    }
    if (RD8(OBJ->work_j[slot]) >= 0x02) {
        if (rd8(ScrollXHiScreen) == 0x0C) {
            jsr_push(0xBB39);
            throw_into_empty_slot(slot, BARREL_SECOND_SLOT);
            jsr_pop();
            WR8(OBJ->start_arg[BARREL_SECOND_SLOT], 0x01);
            y = BARREL_SECOND_SLOT;
        }
    }
    if (RD8(OBJ->work_i[slot]) >= 0x11) {
        return y;
    }
    for (to = BARREL_TOP;; to--) {
        if (RD8(OBJ->kind[to]) != 0) {
            return to;
        }
        if (to == BARREL_SLOT) {
            break;
        }
    }
    if (RD8(OBJ->work_l[slot]) != 0) {
        DEC8(OBJ->work_l[slot]);
    }
    clear_slot(to, 0xBB5E);
    start_at_place(BARREL_ROLL_KIND, slot, to, 0xBB63);
    WR8(OBJ->work_d[to], 0x80);
    return to;
}

void abi_ThrowBarrels0EBC(void)
{
    cpu.y = ThrowBarrels0EBC(cpu.x, cpu.y);
}

/*
 * @routine 101C:17E LeapingFish101C
 * @run 70:B97E
 * WHAT IT DOES: Leaps (flickering) until it lands, then lies spitting kind $2E every eighth count.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LeapingFish101C(uint8_t slot)
{
    uint8_t state, value, to, index, y;
    FrameStep step;
    GravityResult gravity;
    Mover mover;
    bool carry;
    Sum sum;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xB986);
        if ((side_of_player(slot, 0xB989) & 0x01) != 0) {
            negate_x(slot, 0xB990);
        }
        return;
    }
    if (state != 1) {
        if (DEC8(OBJ->work_d[slot]) == 0) {
            ClearObject(slot);
            return;
        }
        if ((RD8(OBJ->work_d[slot]) & 0x07) != 0) {
            return;
        }
        if (!find_slot(FindFreeSlotFrom30, &to, 0xB9FA)) {
            return;
        }
        start_at_place(FISH_KIND, slot, to, 0xBA01);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        return;
    }
    if (DEC8(OBJ->work_d[slot]) == 0) {
        WR8(OBJ->kind[slot], 0x9B);
        WR8(OBJ->state[slot], 0);
        return;
    }
    if ((RD8(OBJ->work_d[slot]) & 0x01) == 0) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = table_byte(FISH_LISTS, index);
    WR8(ZP->temp10, value);
    value = table_byte(FISH_LISTS + 1, index);
    WR8(ZP->temp11, value);
    y = index;
    jsr_push(0xB9C5);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step == FRAME_LIST_ENDED) {
        ClearObject(slot);
        return;
    }
    if (RD8(OBJ->frame[slot]) >= FISH_HIGH_FRAME) {
        WR8(OBJ->vy_hi[slot], 0xFF);
        WR8(OBJ->vy_lo[slot], 0);
        (void)ApplyVelocityY(slot);                          /* a tail jump */
        return;
    }
    jsr_push(0xB9D1);
    gravity = ApplyGravityUnlimited(slot);
    jsr_pop();
    carry = gravity_carry_shim(gravity);
    jsr_push(0xB9D6);
    mover = StopOnLanding(FISH_HEIGHT, slot, y, carry);
    mover_exit_shim(mover, 0x01);
    jsr_pop();
    if ((mover.hits & 0x01) == 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    WR8(OBJ->sprite_attr[slot], 0x10);
    sum = add_bytes(0x10, RD8(OBJ->y_lo[slot]), false);
    WR8(OBJ->y_lo[slot], sum.value);
}

void abi_LeapingFish101C(void)
{
    LeapingFish101C(cpu.x);
}

/*
 * @routine 12DE:783 ShieldOnSlot10_12DE
 * @run 71:CF83
 * WHAT IT DOES: A shield on slot $10: struck lightly it carries the player to its edge and bounces them.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShieldOnSlot10_12DE(uint8_t slot)
{
    uint8_t value, index, hit;
    bool shown;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCF8B);
        value = RD8(OBJ->hitbox_on[slot]);
        WR8(OBJ->hitbox_on[slot], (uint8_t)(value | 0x80));
        return;
    }
    if (rd8(zGameSubMode) == 0x04) {
        goto off;
    }
    jsr_push(0xCF9F);
    (void)CopyObjectPlaceBack(0x10, slot);
    jsr_pop();
    jsr_push(0xCFA2);
    shown = Slot16FrameIn74To76_12DF();
    jsr_pop();
    if (!shown) {
        goto off;
    }
    value = RD8(OBJ->facing_left[0x10]);
    WR8(OBJ->facing_left[slot], value);
    WR8(OBJ->hitbox_on[slot], 0x82);
    index = (uint8_t)((uint8_t)(RD8(OBJ->frame[0x10]) - SHIELD_FIRST_FRAME) << 1);
    value = table_byte(SHIELD_OFFSETS, index);
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte(SHIELD_OFFSETS + 1, index);
    WR8(OBJ->hitbox_dy[slot], value);
    if (RD8(OBJ->work_d[slot]) == 0) {
        hit = RD8(OBJ->hit_taken[slot]);
        if (hit != 0 && hit < 0x05) {
            WR8(OBJ->work_d[slot], 0x01);
        }
        return;
    }
    value = RD8(OBJ->hitbox_dx[slot]);
    WR8(OBJ->vx_hi[slot], value);
    value = RD8(OBJ->hitbox_dy[slot]);
    WR8(OBJ->vy_hi[slot], value);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xCFF2);
    }
    move(slot, 0xCFF5);
    jsr_push(0xCFFA);
    (void)CopyObjectPlace(slot, 0);
    jsr_pop();
    jsr_push(0xCFFF);
    (void)CopyObjectPlaceBack(0x10, slot);
    jsr_pop();
    WR8(OBJ->vy_hi[0], 0xFE);
    WR8(OBJ->vy_lo[0], 0);
    WR8(OBJ->work_e[0], 0x02);
    WR8(OBJ->work_f[0], 0);
    return;
off:
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_d[slot], 0);
}

void abi_ShieldOnSlot10_12DE(void)
{
    ShieldOnSlot10_12DE(cpu.x);
}

/*
 * @routine 161F:409 StartRingByArg161F
 * @run 71:D409
 * WHAT IT DOES: Loads a ring of twelve kind $AA segments (starting its partner on the other side), unless it is one of them.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void StartRingByArg161F(uint8_t slot)
{
    uint8_t wait, other, value, to;

    load_record(slot, 0xD40C);
    wait = RD8(OBJ->work_d[slot]);
    if (wait == 0x02) {
        ring_show_shim(slot);
        return;
    }
    if (wait == 0x03) {
        return;
    }
    WR8(OBJ->frame[slot], 0x3A);
    WR8(OBJ->work_o[slot], 0x0B);
    WR8(OBJ->work_m[slot], 0xF5);
    if (RD8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x40);
    other = RD8(OBJ->start_arg[slot]);
    if (RD8(OBJ->kind[other]) == RING_KIND) {
        value = RD8(OBJ->work_e[other]);
        WR8(OBJ->work_e[slot], (uint8_t)(value ^ 0x80));
    } else {
        to = slot == 0x18 ? 0x24 : 0x18;
        clear_slot(to, 0xD44F);
        start_at_place(RING_KIND, slot, to, 0xD454);
        WR8(OBJ->start_arg[to], slot);
        if (slot == 0x18) {
            value = RD8(OBJ->x_hi[to]);
            WR8(OBJ->x_hi[to], (uint8_t)(value + 1));
        } else {
            value = RD8(OBJ->x_hi[to]);
            WR8(OBJ->x_hi[to], (uint8_t)(value - 1));
        }
    }
    WR8(ZP->temp00, RING_PIECES);
    to = (uint8_t)(slot + 1);
    do {
        clear_slot(to, 0xD476);
        start_at_place(RING_KIND, slot, to, 0xD47B);
        WR8(OBJ->work_d[to], 0x01);
        WR8(OBJ->work_i[to], 0x5C);
        WR8(OBJ->work_f[to], (uint8_t)(to - 1));
        to++;
    } while (DEC8(ZP->temp00) != 0);
    WR8_IDX((uint16_t)(COL(OBJ->work_d) - 2), to, 0x03);
    WR8_IDX((uint16_t)(COL(OBJ->work_d) - 1), to, 0x02);
}

void abi_StartRingByArg161F(void)
{
    StartRingByArg161F(cpu.x);
}

/*
 * @routine 088B:2E1 BouncingOrb088B
 * @run 70:B2E1
 * WHAT IT DOES: Bounces about the screen for OBJ_WORK_G counts, then (sound $54) stops and goes to state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void BouncingOrb088B(uint8_t slot, uint8_t y)
{
    uint8_t value, place;

    if (RD8(OBJ->substate[slot]) == 0) {
        sound(ORB_SOUND, slot, y, 0xB2EB);
        jsr_push(0xB2EE);
        SetWorkDOfSlots18To21_088B();
        jsr_pop();
        jsr_push(0xB2F1);
        (void)SpeedFromRandomRow(slot);
        jsr_pop();
        value = (uint8_t)((random_byte(0xB2F4) & 0x7F) + 0x40);
        WR8(OBJ->work_g[slot], value);
        restart_animation(slot);
        INC8(OBJ->substate[slot]);
        return;
    }
    jsr_push(0xB30B);
    (void)StepListByIndex088A(slot, ORB_STEP);
    jsr_pop();
    if ((RD8(OBJ->work_j[slot]) & 0x01) == 0 && RD8(OBJ->y_hi[slot]) == 0 && RD8(OBJ->y_lo[slot]) < ORB_FLOOR) {
        if (RD8(OBJ->work_g[slot]) == 0) {
            jsr_push(0xB326);
            (void)SetTimersOf12To15();
            jsr_pop();
            sound(ORB_LAND_SOUND, slot, 0x16, 0xB32B);        /* Y $16, the slot after the last timer set */
            WR8(OBJ->vx_hi[slot], 0);
            WR8(OBJ->vx_lo[slot], 0);
            WR8(OBJ->vy_hi[slot], 0);
            WR8(OBJ->vy_lo[slot], 0);
            WR8(OBJ->state[slot], 0x02);
            return;
        }
        DEC8(OBJ->work_g[slot]);
    }
    move(slot, 0xB343);
    place = RD8(OBJ->x_lo[slot]);
    if (place < 0x10) {
        WR8(OBJ->x_lo[slot], 0x10);
        bounce_x(slot);
        return;
    }
    if (place >= 0xF0) {
        WR8(OBJ->x_lo[slot], 0xEF);
        bounce_x(slot);
        return;
    }
    place = RD8(OBJ->y_lo[slot]);
    if (place < 0x10) {
        WR8(OBJ->y_lo[slot], 0x10);
        (void)NegateVelocityY(slot);                         /* a tail jump */
        return;
    }
    if (place < 0xC0) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xBE);
    (void)NegateVelocityY(slot);                             /* a tail jump */
}

void abi_BouncingOrb088B(void)
{
    BouncingOrb088B(cpu.x, cpu.y);
}

/*
 * @routine 18DB:735 HopThenFall18DB
 * @run 70:B735
 * WHAT IT DOES: Faces and hops at the end of its list, falling to Y $78; at the next list's end goes back a state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HopThenFall18DB(uint8_t slot)
{
    uint8_t y = 0, value, index;
    Sum low, high;

    hop_checks_shim(slot);
    if (RD8(OBJ->substate[slot]) == 0) {
        value = (uint8_t)(side_of_player(slot, 0xB743) & 0x01);
        WR8(OBJ->facing_left[slot], value);
        if (step_list(slot, HOP_LIST, &y, 0xB753) != FRAME_LIST_ENDED) {
            return;
        }
        index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
        value = table_byte(HOP_SPEEDS, index);
        WR8(OBJ->vx_lo[slot], value);
        value = table_byte(HOP_SPEEDS + 1, index);
        WR8(OBJ->vx_hi[slot], value);
        WR8(OBJ->vy_hi[slot], 0xFB);
        WR8(OBJ->vy_lo[slot], 0x00);
        INC8(OBJ->substate[slot]);
        return;
    }
    if (step_list(slot, HOP_FALL_LIST, &y, 0xB77F) == FRAME_LIST_ENDED) {
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        restart_animation(slot);
        WR8(OBJ->work_e[slot], 0x18);
        DEC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    jsr_push(0xB784);
    SpawnInRow64_18DB(slot);
    jsr_pop();
    low = add_bytes(RD8(OBJ->vy_lo[slot]), 0x1D, false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
    move(slot, 0xB798);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < HOP_FLOOR) {
        return;
    }
    WR8(OBJ->y_lo[slot], HOP_FLOOR);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_HopThenFall18DB(void)
{
    HopThenFall18DB(cpu.x);
}

/*
 * @routine 161E:1AD SwoopingBird161E
 * @run 71:C9AD
 * WHAT IT DOES: Flies in from the side nearer slot 0, bobbing by a cosine, showing the next frame pair while rising.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SwoopingBird161E(uint8_t slot)
{
    uint8_t y = 0, value;
    FrameStep step;
    Sum low, high;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC9B5);
        low = add_bytes(RD8(OBJ->y_lo[0]), 0x0C, false);
        WR8(OBJ->y_lo[slot], low.value);
        high = add_bytes(RD8(OBJ->y_hi[0]), 0x00, low.carry);
        WR8(OBJ->y_hi[slot], high.value);
        if ((RD8(OBJ->x_lo[0]) & 0x80) != 0) {
            WR8(OBJ->facing_left[slot], 0x01);
            WR8(OBJ->x_hi[slot], 0xFF);
            WR8(OBJ->x_lo[slot], 0xF0);
            WR8(OBJ->vx_hi[slot], 0x01);
            WR8(OBJ->vx_lo[slot], 0x20);
        } else {
            WR8(OBJ->x_hi[slot], 0x01);
            WR8(OBJ->x_lo[slot], 0x10);
            WR8(OBJ->vx_hi[slot], 0xFE);
            WR8(OBJ->vx_lo[slot], 0xE0);
        }
        jsr_push(0xC9FD);
        (void)PlayerDistanceSum(slot, high.carry);           /* the answer is not used */
        jsr_pop();
        return;
    }
    step = step_list_high_first(slot, BIRD_LIST, &y, 0xCA0D);
    if (step == FRAME_CHANGED) {
        if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
            value = RD8(OBJ->frame[slot]);
            WR8(OBJ->frame[slot], (uint8_t)(value + 0x02));
        }
    }
    move_x(slot, 0xCA20);
    WR8(ZP->temp00, 0x40);
    WR8(ZP->temp01, 0x02);
    scale_by(ScaleByCosine, RD8(OBJ->work_d[slot]), 0xCA2E);
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xCA3B);
    (void)RD8(OBJ->work_f[slot]);                            /* read into an index nothing uses */
    low = add_bytes(RD8(OBJ->work_e[slot]), 0x80, false);
    WR8(OBJ->work_e[slot], low.value);
    high = add_bytes(RD8(OBJ->work_d[slot]), 0x02, low.carry);
    WR8(OBJ->work_d[slot], high.value);
}

void abi_SwoopingBird161E(void)
{
    SwoopingBird161E(cpu.x);
}

/*
 * @routine 0EBC:201 SwingingPlatform0EBC
 * @run 70:BA01
 * WHAT IT DOES: Swings at a cosine speed about its anchor (OBJ_WORK_M-N), snapping back to it at each end of the swing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SwingingPlatform0EBC(uint8_t slot)
{
    uint8_t index, value, before;
    Sum low, high;

    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = table_byte(SWING_AMPLITUDES, index);
    WR8(ZP->temp00, value);
    value = table_byte(SWING_AMPLITUDES + 1, index);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_k[slot]);
    push8(index);
    scale_by(ScaleByCosine, value, 0xBA17);
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    index = pull8();
    if (RD8(OBJ->start_arg[slot]) == 0) {
        value = RD8(OBJ->work_l[slot]);
        low = add_bytes(value, table_byte(SWING_RATES, index), false);
        WR8(OBJ->work_l[slot], low.value);
        value = RD8(OBJ->work_k[slot]);
        high = add_bytes(value, table_byte(SWING_RATES + 1, index), low.carry);
        WR8(OBJ->work_k[slot], high.value);
        if (!high.carry) {
            return;
        }
        WR8(OBJ->work_l[slot], 0);
        WR8(OBJ->work_k[slot], 0);
        WR8(OBJ->x_frac[slot], 0);
        swing_back(slot);
        return;
    }
    before = RD8(OBJ->work_k[slot]);
    WR8(ZP->temp00, before);
    value = RD8(OBJ->work_l[slot]);
    low = add_bytes(value, table_byte(SWING_RATES, index), false);
    WR8(OBJ->work_l[slot], low.value);
    value = RD8(OBJ->work_k[slot]);
    high = add_bytes(value, table_byte(SWING_RATES + 1, index), low.carry);
    WR8(OBJ->work_k[slot], high.value);
    if ((high.value & 0x80) == 0) {
        return;
    }
    if ((RD8(ZP->temp00) & 0x80) != 0) {
        return;
    }
    WR8(OBJ->work_k[slot], 0x80);
    WR8(OBJ->work_l[slot], 0);
    WR8(OBJ->x_frac[slot], 0);
    swing_back(slot);
}

void abi_SwingingPlatform0EBC(void)
{
    SwingingPlatform0EBC(cpu.x);
}
