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
#include "calls_b48.h"
#include "calls_lift_c.h"
#include "calls_b9.h"
#include "calls_b14.h"
#include "calls_b16.h"
#include "calls_b37.h"
#include "calls_b38.h"
#include "calls_b43.h"
#include "calls_b47.h"
#include "common_objects.h"

void abi_StreamScrollStep(void);                           /* system/vectors.c */
void abi_StreamFullWalk(void);
void abi_ClearEnemySlots(void);

enum {
    LEAP_DRAG = 0xC222,
    MASK_COLUMN = 0xC2E4,
    STAGE_BANK_PAIR = 0xAD57, STAGE_ENTRY = 0xA000, LEVEL_STREAMS = 0x9F7E,
    MAP_BANK7 = 0x80B7, FADE_TAIL_B = 0xA41D, FADE_TAIL = 0xA3F7,
    BESIDE_LIST = 0xBE1C, BESIDE_SIDES = 0xBE18,
    SCATTER_FIRST = 0xBC05, FLIGHT_BEYOND = 0xBC07, LIST_18DC = 0xBD6B, LIST_BEYOND = 0xBD76,
    SHADES = 0x3F90, SHADE_LAST = 0x1B, SHADE_MIDDLE = 0x0E
};

/* The stage's bank pair at first + zRamBaseBank mapped at $A000 and $C000 (CLC, ADC, TAM, INC, TAM): A and the
 * add's flags go on to what follows. */
static void map_pair_shim(uint8_t first)
{
    Sum bank = add_bytes(first, RD8(ZP->ram_base_bank), false);

    tam(0x20, bank.value);
    cpu.a = (uint8_t)(bank.value + 1);
    abi_nz(cpu.a);
    abi_flag(P_C, bank.carry);
    abi_flag(P_V, bank.overflow);
    tam(0x40, cpu.a);
}

/* The index registers as LoadLevelStream13EE leaves them for StreamFullWalk. */
static void stream_walk_shim(uint8_t y, bool flags_cleared)
{
    cpu.y = y;
    if (flags_cleared) {
        cpu.x = 0xFF;
    }
    jsr_push(0x8AA1);
    abi_StreamFullWalk();
    jsr_pop();
}

/* A JMP on with A and X. */
static void on_with_shim(uint8_t a, uint8_t slot, uint16_t target)
{
    cpu.x = slot;
    cpu.a = a;
    abi_nz(a);
    run_routine(target);
}

/* JSR DeathPointStep0F6D (RichterDeathPointStep's copy): one column, X counted down: false at 0. */
static bool mask_column_shim(uint8_t *count)
{
    cpu.x = *count;
    call_routine(0xC2C8, MASK_COLUMN);
    *count = cpu.x;
    return cpu.x != 0;
}

static uint8_t number_list(uint8_t slot, FrameStep *step, uint16_t ret)
{
    L8NumberStep list;

    jsr_push(ret);
    list = StepListByNumberTableC585(slot, 0);          /* the entry Y is not read */
    jsr_pop();
    if (step != 0) {
        *step = list.step;
    }
    return list.y;
}

static uint8_t restart_number_list(uint8_t slot, uint16_t ret)
{
    L8NumberStep list;

    jsr_push(ret);
    list = ClearAnimationThenStepListC585(slot, 0);
    jsr_pop();
    return list.y;
}

/* The probe beside the feet, and at a wall the X speed stopped. */
static void stop_at_side(uint8_t *slot, uint8_t *y, uint16_t ret)
{
    bool wall;

    jsr_push(ret);
    wall = StepSideOffsetProbe0F6D(slot, y);
    jsr_pop();
    if (wall) {
        WR8(OBJ->vx_lo[*slot], 0);
        WR8(OBJ->vx_hi[*slot], 0);
    }
}

static bool fall_and_land(uint8_t slot, uint8_t y, uint16_t ret)
{
    bool landed;

    jsr_push(ret);
    landed = MoveFallLand0F6D(slot, y);
    jsr_pop();
    return landed;
}

/* LeapFromPlayer0F6D's start (also ShedAndBurst0F6D's): faces the player, list 5, a leap by the facing. */
static void leap_in(uint8_t slot)
{
    uint8_t side;

    WR8(OBJ->sprite_attr[slot], 0x10);
    side = (uint8_t)(side_of_player(slot, 0xC171) & 0x01);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_d[slot], 0x05);
    (void)restart_number_list(slot, 0xC17E);
    WR8(OBJ->vy_lo[slot], 0xC0);
    WR8(OBJ->vy_hi[slot], 0xFD);
    WR8(OBJ->vx_lo[slot], 0x40);
    WR8(OBJ->vx_hi[slot], 0x01);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xC19A);
    }
    INC8(OBJ->substate[slot]);
}

/* A shade byte's step: its distance from the nearer end of the 28 (halved for the fading way), plus 1, plus the
 * frame's bit when the halving or the subtraction left C set. Into zTemp00. */
static void shade_amount(uint8_t slot, uint8_t index, bool halve)
{
    uint8_t amount, bit;
    bool carry;
    Sum sum;

    amount = index;
    carry = index >= SHADE_MIDDLE;
    if (carry) {
        WR8(ZP->temp00, index);
        amount = (uint8_t)(SHADE_LAST - RD8(ZP->temp00));
        carry = index <= SHADE_LAST;
    }
    if (halve) {
        carry = (amount & 0x01) != 0;
        amount >>= 1;
    }
    WR8(ZP->temp00, (uint8_t)(amount + 1));
    if (carry) {
        bit = RD8(OBJ->work_d[slot]);
        sum = add_bytes(bit, RD8(ZP->temp00), false);
        WR8(ZP->temp00, sum.value);
    }
}

/*
 * @routine 0F6D:164 LeapFromPlayer0F6D
 * @run 71:C164
 * @stop C222
 * WHAT IT DOES: Leaps from the player, lands, then slides to a stop and hops.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LeapFromPlayer0F6D(uint8_t slot)
{
    FrameStep step;
    uint8_t substate, index, speed, y;
    Sum low, high;

    substate = RD8(OBJ->substate[slot]);
    if (substate == 0) {
        leap_in(slot);
        return;
    }
    if (substate == 1) {
        y = number_list(slot, 0, 0xC1A4);
        stop_at_side(&slot, &y, 0xC1A7);
        if (!fall_and_land(slot, y, 0xC1B2)) {
            return;
        }
        WR8(OBJ->work_d[slot], 0x06);
        (void)restart_number_list(slot, 0xC1BC);
        WR8(OBJ->vx_lo[slot], 0x40);
        WR8(OBJ->vx_hi[slot], 0x01);
        if (RD8(OBJ->facing_left[slot]) != 0) {
            negate_x(slot, 0xC1CE);
        }
        INC8(OBJ->substate[slot]);
        return;
    }
    y = number_list(slot, &step, 0xC1D5);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->sprite_attr[slot], 0);
        WR8(OBJ->invuln_timer[slot], 0x60);
        FaceHopStateTen0F6C(slot);
        return;
    }
    move_x(slot, 0xC1DA);
    stop_at_side(&slot, &y, 0xC1DD);
    speed = RD8(OBJ->vx_lo[slot]);
    speed |= RD8(OBJ->vx_hi[slot]);
    if (speed == 0) {
        return;
    }
    speed = RD8(OBJ->vx_hi[slot]);
    WR8(ZP->temp00, speed);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = table_byte(LEAP_DRAG, index);
    low = add_bytes(speed, RD8(OBJ->vx_lo[slot]), false);
    WR8(OBJ->vx_lo[slot], low.value);
    speed = table_byte(LEAP_DRAG + 1, index);
    high = add_bytes(speed, RD8(OBJ->vx_hi[slot]), low.carry);
    WR8(OBJ->vx_hi[slot], high.value);
    if (((high.value ^ RD8(ZP->temp00)) & 0x80) != 0) {
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
    }
}

void abi_LeapFromPlayer0F6D(void)
{
    LeapFromPlayer0F6D(cpu.x);
}

/*
 * @routine 0F6D:226 ShedAndBurst0F6D
 * @run 71:C226
 * @stop C2E4
 * WHAT IT DOES: Leaps, sheds pieces while its list plays, then dissolves into a kind $22 in slot $16.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShedAndBurst0F6D(uint8_t slot)
{
    FrameStep step;
    uint8_t substate, y, to, value, count;

    substate = RD8(OBJ->substate[slot]);
    if (substate == 0) {
        leap_in(slot);                                  /* JMP LeapFromPlayer0F6D+5 */
        return;
    }
    if (substate == 1) {
        y = number_list(slot, 0, 0xC234);
        stop_at_side(&slot, &y, 0xC237);
        if (!fall_and_land(slot, y, 0xC242)) {
            return;
        }
        WR8(OBJ->work_d[slot], 0x07);
        y = restart_number_list(slot, 0xC24C);
        INC8(OBJ->substate[slot]);
        sound(0xD5, slot, y, 0xC254);
        return;
    }
    if (substate == 2) {
        (void)number_list(slot, &step, 0xC25B);
        if (step == FRAME_LIST_ENDED) {
            WR8(OBJ->work_p[0x50], 0);
            WR8(OBJ->work_o[0x50], 0x40);
            INC8(OBJ->substate[slot]);
            return;
        }
        if ((RD8(ZP->wave_counter) & 0x03) != 0) {
            return;
        }
        if (!find_slot(FindFreeSlotFrom20, &to, 0xC265)) {
            return;
        }
        start_at_place(0x9B, slot, to, 0xC26C);
        value = (uint8_t)((random_byte(0xC270) & 0x0F) - 0x07);    /* SXY: X the piece until the end */
        WR8(OBJ->vx_hi[to], value);
        move_x(to, 0xC27B);
        value = (uint8_t)(random_byte(0xC27E) & 0x0F);
        WR8(OBJ->vy_hi[to], value);
        move_y(to, 0xC286);
        if (!find_slot(FindFreeSlotFrom30, &to, 0xC28A)) {
            return;
        }
        start_at_place(0xAF, slot, to, 0xC291);
        return;
    }
    if (RD8(OBJ->work_o[0x50]) >= 0x10 && (RD8(ZP->wave_counter) & 0x0F) == 0) {
        if (find_slot(FindFreeSlotFrom20, &to, 0xC2AE)) {
            start_at_place(0xAF, slot, to, 0xC2B5);
        }
    }
    push8(slot);                                        /* PHX: X counts the columns */
    WR8(ZP->temp09, 0x3C);
    WR8(ZP->temp08, 0x00);
    count = 0x03;
    do {
        value = RD8(OBJ->work_p[0x50]);
        WR8(ZP->temp0f, value);
    } while (mask_column_shim(&count));
    value = RD8(ZP->temp0f);
    WR8(OBJ->work_p[0x50], value);
    if (DEC8(OBJ->work_o[0x50]) == 0) {
        slot = pull8();
        clear_slot(0x16, 0xC2DA);
        start_at_place(0x22, slot, 0x16, 0xC2DF);
        ClearObject(slot);
        cpu.x = slot;                                   /* the PLX: its callers go on with X the object */
        return;
    }
    cpu.x = pull8();                                    /* PLX */
}

void abi_ShedAndBurst0F6D(void)
{
    ShedAndBurst0F6D(cpu.x);
}

/*
 * @routine 10BD:0BF MapThenFadeB10BD
 * @run 6B:80BF
 * @stop 80C5
 * WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A41D.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: the fade tail's.
 */
void MapThenFadeB10BD(void)
{
    call_routine(0x80C2, MAP_BANK7);                      /* MapOverlayBank7 */
    run_routine(FADE_TAIL_B);
}

void abi_MapThenFadeB10BD(void)
{
    MapThenFadeB10BD();
}

/*
 * @routine 10BD:0C5 MapThenFade10BD
 * @run 6B:80C5
 * @stop 80CB
 * WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A3F7.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: the fade tail's.
 */
void MapThenFade10BD(void)
{
    call_routine(0x80C8, MAP_BANK7);                      /* MapOverlayBank7 */
    run_routine(FADE_TAIL);
}

void abi_MapThenFade10BD(void)
{
    MapThenFade10BD();
}

/*
 * @routine 13EE:236 ScrollStepInBanks13EE
 * @run 6B:8A36
 * @stop 8A4F
 * WHAT IT DOES: Maps bank 8's pair then the stage's own and steps the object stream.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: StreamScrollStep's.
 */
void ScrollStepInBanks13EE(void)
{
    map_pair_shim(0x08);
    map_pair_shim(rd8(STAGE_BANK_PAIR));
    jsr_push(0x8A4E);
    abi_StreamScrollStep();
    jsr_pop();
}

void abi_ScrollStepInBanks13EE(void)
{
    ScrollStepInBanks13EE();
}

/*
 * @routine 13EE:24F StepThenBank8_13EE
 * @run 6B:8A4F
 * @stop 8A5F
 * WHAT IT DOES: Steps the stream, maps bank 8's pair and goes to $A000.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: the stage entry's.
 */
void StepThenBank8_13EE(void)
{
    jsr_push(0x8A52);
    ScrollStepInBanks13EE();
    jsr_pop();
    map_pair_shim(0x08);
    run_routine(STAGE_ENTRY);
}

void abi_StepThenBank8_13EE(void)
{
    StepThenBank8_13EE();
}

/*
 * @routine 13EE:25F LoadLevelStream13EE
 * @run 6B:8A5F
 * @stop 8AA4
 * WHAT IT DOES: Clears the enemies, takes the level's stream by zField83 (clearing the events if asked), walks it and steps.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: the stage entry's.
 */
void LoadLevelStream13EE(void)
{
    uint8_t index, value, flag, i;
    bool clear;

    jsr_push(0x8A62);
    abi_ClearEnemySlots();
    jsr_pop();
    call_routine(0x8A65, MAP_BANK7);                      /* MapOverlayBank7 */
    index = (uint8_t)(RD8(ZP->field83) << 2);
    value = table_byte(LEVEL_STREAMS, index);
    wr8(LevelStreamLo, value);
    value = table_byte(LEVEL_STREAMS + 1, index);
    wr8(LevelStreamHi, value);
    value = table_byte(LEVEL_STREAMS + 2, index);
    wr8(LevelAxis, value);
    flag = table_byte(LEVEL_STREAMS + 3, index);
    clear = flag != 0;
    if (clear) {
        i = 0x1F;
        do {
            wr8((uint16_t)(EventFlags + i), 0);
            i--;
        } while ((i & 0x80) == 0);
    }
    map_pair_shim(0x08);
    map_pair_shim(rd8(STAGE_BANK_PAIR));
    stream_walk_shim(index, clear);
    StepThenBank8_13EE();                               /* a tail jump */
}

void abi_LoadLevelStream13EE(void)
{
    LoadLevelStream13EE();
}

/*
 * @routine 13FC:586 HomeBesidePlayer13FC
 * @run 70:BD86
 * @stop BE18
 * WHAT IT DOES: Flies toward a point beside the player as its list plays; after OBJ_WORK_I rounds goes to state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches a sound). Exit: no caller reads a register after it.
 */
void HomeBesidePlayer13FC(uint8_t slot, uint8_t y)
{
    FrameStep step;
    AngleExit aim;
    uint8_t value, index, heading;
    Sum low, high;

    step = step_list(slot, BESIDE_LIST, &y, 0xBD91);
    if (step == FRAME_LIST_ENDED && DEC8(OBJ->work_i[slot]) == 0) {
        WR8(ZP->raster_effect, 0);
        WR8(ZP->raster_arg, 0);
        WR8(OBJ->hitbox_on[slot], 0);
        restart_animation(slot);
        WR8(OBJ->state[slot], 0x02);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (RD8(OBJ->frame[slot]) == 0x43) {
        sound(0x49, slot, y, 0xBDBA);
    }
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_d[slot]), slot, 0xBDCA);
    move(slot, 0xBDCD);
    wr8(WorkByteA, 0x03);
    wr8(WorkByteB, 0x0C);
    wr8(StreamStepLo, 0x0E);
    index = (uint8_t)((RD8(OBJ->work_k[slot]) >> 7) << 1);      /* by the side kept in bit 7 */
    value = RD8(OBJ->x_lo[0]);
    low = add_bytes(value, table_byte(BESIDE_SIDES, index), false);
    WR8(ZP->temp08, low.value);
    value = RD8(OBJ->x_hi[0]);
    high = add_bytes(value, table_byte(BESIDE_SIDES + 1, index), low.carry);
    WR8(ZP->temp09, high.value);
    WR8(ZP->temp0a, 0x48);
    WR8(ZP->temp0b, 0x00);
    jsr_push(0xBE01);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    heading = (uint8_t)(turn_toward(0xBE0F) & 0xF8);
    WR8(OBJ->work_d[slot], heading);
    jsr_push(0xBE17);
    home_tail(heading, slot);                           /* JSR HomeAroundSlot16_13FC+$51 */
    jsr_pop();
}

void abi_HomeBesidePlayer13FC(void)
{
    HomeBesidePlayer13FC(cpu.x, cpu.y);
}

/*
 * @routine 18DC:3C2 LoadScatterByArg18DC
 * @run 70:BBC2
 * @stop BC05
 * WHAT IT DOES: Loads, steps by facing, then moves once at random, more for a non-zero argument.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadScatterByArg18DC(uint8_t slot)
{
    uint8_t state, value;

    state = RD8(OBJ->state[slot]);
    if (state != 0) {
        on_with_shim(state, slot, FLIGHT_BEYOND);
        return;
    }
    load_record(slot, 0xBBCA);
    value = table_byte(SCATTER_FIRST, RD8(OBJ->facing_left[slot]));
    WR8(OBJ->vx_hi[slot], value);
    move_x(slot, 0xBBD6);
    value = (uint8_t)((random_byte(0xBBD9) & 0x0F) - 0x08);
    WR8(OBJ->vx_hi[slot], value);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        value = (uint8_t)((random_byte(0xBBE9) & 0x3F) - 0x20);
    } else {
        value = (uint8_t)((random_byte(0xBBF6) & 0x1F) - 0x10);
    }
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xBC01);
    WR8(OBJ->vx_hi[slot], 0);
}

void abi_LoadScatterByArg18DC(void)
{
    LoadScatterByArg18DC(cpu.x);
}

/*
 * @routine 18DC:54D LoadThenList18DC_54D
 * @run 70:BD4D
 * @stop BD6B
 * WHAT IT DOES: Once loaded with argument 0 plays the list at $BD6B and is cleared; else on to $BD76.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadThenList18DC_54D(uint8_t slot)
{
    uint8_t argument, nz, y = 0;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);      /* a tail jump */
        return;
    }
    argument = RD8(OBJ->start_arg[slot]);
    if (argument != 0) {
        on_with_shim(argument, slot, LIST_BEYOND);
        return;
    }
    if (step_list(slot, LIST_18DC, &y, 0xBD65) == FRAME_LIST_ENDED) {
        ClearObject(slot);
    }
}

void abi_LoadThenList18DC_54D(void)
{
    LoadThenList18DC_54D(cpu.x);
}

/*
 * @routine 18DD:1EA ShadeToGauge18DD
 * @run 71:C1EA
 * @stop C260
 * WHAT IT DOES: Moves the 28 marked bytes at $3F90 down, or up while the boss's health is under the gauge, more toward the middle.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ShadeToGauge18DD(uint8_t slot)
{
    uint8_t health, shown, index, value;
    bool rising = false;
    Sum sum;

    value = (uint8_t)(RD8(ZP->wave_counter) & 0x01);
    WR8(OBJ->work_d[slot], value);
    health = RD8(OBJ->health[0x10]);
    if ((health & 0x80) == 0) {
        shown = rd8(BossGaugeShown);
        rising = health < shown;
    }
    index = SHADE_LAST;
    do {
        if ((rd8((uint16_t)(SHADES + index)) & 0x80) != 0) {
            shade_amount(slot, index, !rising);
            value = rd8((uint16_t)(SHADES + index));
            if (rising) {
                sum = add_bytes(value, RD8(ZP->temp00), false);
            } else {
                sum = sub_bytes(value, RD8(ZP->temp00), true);
            }
            wr8((uint16_t)(SHADES + index), (uint8_t)((sum.value & 0x7F) | 0x80));
        }
        index--;
    } while ((index & 0x80) == 0);
}

void abi_ShadeToGauge18DD(void)
{
    ShadeToGauge18DD(cpu.x);
}
