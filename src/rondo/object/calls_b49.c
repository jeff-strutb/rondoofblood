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
#include "calls_b49.h"
#include "calls_lift_c.h"
#include "leaf_b3.h"
#include "calls_b45.h"
#include "calls_b48.h"
#include "leaf_b4.h"
#include "stage_enemies_l7.h"
#include "stage_flow_b.h"
#include "stage_map.h"
#include "common_objects.h"

void abi_AdpcmLoad(void);                                  /* resident routines on the registers */
void abi_StageSectionNext10BD(void);
void abi_StartStageListsR(void);

enum {
    HANGER_LIST = 0xC767, HANGER_KINDS = 0xC770, TILE_READ = 0x8006,
    DIVER_LIST = 0xCB20, DIVER_LIST_PLAIN = 0xCB29,
    DIVER_BOXES = 0xCB0A, DIVER_PACES = 0xCB32, DIVER_TURNS = 0xCB34, DIVER_HOPS = 0xCB36, DIVER_DIVES = 0xCB53,
    WALK_LIST = 0xD81A, GLYPH_VRAM_TABLE = 0xDB53, GET_FONT_ENTRY = 0xE060,
    ROUTE_STEPS = 0x843C,
    POINT_LIST = 0xB580, POINTS = 0xB58B
};

/* JSR to the tile read vector (zTemp00-03 the point; A the row's high byte and the add's flags): its answer.
 * *slot: X, which the read may change. */
static uint8_t tile_read_shim(uint8_t *slot, Sum row)
{
    cpu.x = *slot;
    cpu.a = row.value;
    abi_nz(row.value);
    abi_flag(P_C, row.carry);
    abi_flag(P_V, row.overflow);
    call_routine(0xC744, TILE_READ);
    *slot = cpu.x;
    return cpu.a;
}

/* JSR to the card's ex_getfnt (zBios registers set; A and Y 1, X the object). */
static void get_font_shim(uint8_t slot)
{
    cpu.a = 0x01;
    cpu.y = 0x01;
    cpu.x = slot;
    call_routine(0xDAE0, GET_FONT_ENTRY);
}

/* JSR SoundCommand's vector with X and Y as they are, its exit on the registers for what follows. */
static void sound_here_shim(uint8_t command, uint16_t ret)
{
    CommandCall call;

    cpu.a = command;
    abi_nz(command);
    jsr_push(ret);
    call = SoundCommand(command, cpu.x, cpu.y);
    sound_command_exit_shim(command, call);
    jsr_pop();
}

/* A for the next routine on the registers, N and Z from it. */
static void load_a_shim(uint8_t value)
{
    cpu.a = value;
    abi_nz(value);
}

/* The registers the route's x step leaves for the fade: A the place, Y the route's index, C and V from the add. */
static void route_regs_shim(Sum place, uint8_t index)
{
    cpu.y = index;
    cpu.a = place.value;
    abi_nz(place.value);
    abi_flag(P_C, place.carry);
    abi_flag(P_V, place.overflow);
}

/* JSR AdpcmLoad with A the sound: X and Y as it leaves them reach the sound command after. */
static void adpcm_load_shim(uint8_t sound)
{
    cpu.a = sound;
    abi_nz(sound);
    jsr_push(0x8574);
    abi_AdpcmLoad();
    jsr_pop();
}

/* JSR StartStageListsR: its registers reach the calls after. */
static void start_lists_shim(void)
{
    jsr_push(0x8586);
    abi_StartStageListsR();
    jsr_pop();
}

/* JSR StageSectionNext10BD: the A it leaves. */
static uint8_t section_next_shim(void)
{
    jsr_push(0x8541);
    abi_StageSectionNext10BD();
    jsr_pop();
    return cpu.a;
}

/* A word in OBJ_WORK_H-I (speed) up or down by $10. */
#define SPEED_STEP_HI(slot, op, carry_in)                                     \
    do {                                                                       \
        Sum low_, high_;                                                       \
        uint8_t value_;                                                        \
        value_ = RD8(OBJ->work_i[slot]);                                       \
        low_ = op(value_, 0x10, carry_in);                                     \
        WR8(OBJ->work_i[slot], low_.value);                                    \
        value_ = RD8(OBJ->work_h[slot]);                                       \
        high_ = op(value_, 0x00, low_.carry);                                  \
        WR8(OBJ->work_h[slot], high_.value);                                   \
    } while (0)

static void add_to_place(uint8_t slot, uint8_t from)
{
    uint8_t value;
    Sum low, high;

    value = RD8(OBJ->x_lo[from]);
    low = add_bytes(value, 0x00, false);
    WR8(OBJ->x_lo[slot], low.value);
    value = RD8(OBJ->x_hi[from]);
    high = add_bytes(value, 0x00, low.carry);
    WR8(OBJ->x_hi[slot], high.value);
    value = RD8(OBJ->y_lo[from]);
    low = add_bytes(value, 0x10, false);
    WR8(OBJ->y_lo[slot], low.value);
    value = RD8(OBJ->y_hi[from]);
    high = add_bytes(value, 0x00, low.carry);
    WR8(OBJ->y_hi[slot], high.value);
}

/*
 * @routine 0EBD:66D LoadHanger0EBD
 * @run 71:C66D
 * @stop C69F
 * WHAT IT DOES: Loads, plays its list and hangs under the previous slot.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadHanger0EBD(uint8_t slot)
{
    uint8_t state, value, y = 0;

    state = RD8(OBJ->state[slot]);
    if (state != 0) {
        HangerLater0EBD(slot, state);
        return;
    }
    load_record(slot, 0xC678);
    WR8(OBJ->hitbox_dy[slot], 0x14);
    WR8(OBJ->sprite_set[slot], 0x06);
    value = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(value | 0x01));
    (void)step_list(slot, HANGER_LIST, &y, 0xC695);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        WR8(OBJ->frame[slot], 0x15);
    }
    PlaceUnderPrevious0EBD(slot);                       /* it falls into it */
}

void abi_LoadHanger0EBD(void)
{
    LoadHanger0EBD(cpu.x);
}

/*
 * @routine 0EBD:69F PlaceUnderPrevious0EBD
 * @run 71:C69F
 * @stop C6C5
 * WHAT IT DOES: Placed 16 dots under the previous slot.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PlaceUnderPrevious0EBD(uint8_t slot)
{
    add_to_place(slot, (uint8_t)(slot - 1));
}

void abi_PlaceUnderPrevious0EBD(void)
{
    PlaceUnderPrevious0EBD(cpu.x);
}

/*
 * @routine 0EBD:6C5 HangerLater0EBD
 * @run 71:C6C5
 * @stop C714
 * WHAT IT DOES: While the previous slot holds an object hangs under it, shedding pieces when struck; else HangerFalls0EBD.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, A the state. Exit: no caller reads a register after it.
 */
void HangerLater0EBD(uint8_t slot, uint8_t state)
{
    uint8_t y = 0, to, kind;

    if (state != 1) {
        HangerFalls0EBD(slot);
        return;
    }
    if (RD8(OBJ->kind[(uint8_t)(slot - 1)]) == 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xC6D2);
    PlaceUnderPrevious0EBD(slot);
    jsr_pop();
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    (void)step_list(slot, HANGER_LIST, &y, 0xC6E3);
    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    WR8(OBJ->invuln_timer[slot], 0x10);
    if (!find_slot(FindFreeSlotFrom20, &to, 0xC6F4)) {
        return;
    }
    wr8(zHitSlot, to);
    kind = table_byte(HANGER_KINDS, random_byte(0xC6FB) >> 4);
    to = rd8(zHitSlot);
    start_at_place(kind, slot, to, 0xC708);
    jsr_push(0xC70A);
    LowerSlotInY20_0EBD(to);
    jsr_pop();
    if (!find_slot(FindFreeSlotFrom50, &to, 0xC70D)) {
        return;
    }
    start_at_place(0x9B, slot, to, 0xC714);
    LowerSlotInY20_0EBD(to);                            /* it falls into it */
}

void abi_HangerLater0EBD(void)
{
    HangerLater0EBD(cpu.x, cpu.a);
}

/*
 * @routine 0EBD:71E HangerFalls0EBD
 * @run 71:C71E
 * @stop C767
 * WHAT IT DOES: Falls to the floor under it; there leaves a kind $C7 in slot $48 and rests; off the screen it is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HangerFalls0EBD(uint8_t slot)
{
    uint8_t value, tile;
    Sum low, high;

    if (RD8(OBJ->y_hi[slot]) == 0x01) {
        ClearObject(slot);
        return;
    }
    value = RD8(OBJ->x_lo[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->x_hi[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->y_lo[slot]);
    low = add_bytes(value, 0x1C, false);
    WR8(ZP->temp02, low.value);
    value = RD8(OBJ->y_hi[slot]);
    high = add_bytes(value, 0x00, low.carry);
    WR8(ZP->temp03, high.value);
    tile = tile_read_shim(&slot, high);
    if ((tile & 0x01) == 0) {
        gravity(slot, 0xC74B);
        (void)ApplyVelocityY(slot);
        return;
    }
    value = RD8(OBJ->y_lo[slot]);
    low = sub_bytes(value, RD8(ZP->temp02), true);
    WR8(OBJ->y_lo[slot], low.value);
    if (RD8(OBJ->kind[0x48]) != 0) {
        return;
    }
    clear_slot(0x48, 0xC761);
    start_at_place(0xC7, slot, 0x48, 0xC766);
}

void abi_HangerFalls0EBD(void)
{
    HangerFalls0EBD(cpu.x);
}

/*
 * @routine 0EBE:226 PacingDiver0EBE
 * @run 71:CA26
 * @stop CB0A
 * WHAT IT DOES: Paces back and forth (hopping with argument 1); with argument 0 dives at a near player past the level's start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PacingDiver0EBE(uint8_t slot)
{
    FrameStep step;
    RandomResult random;
    uint8_t y = 0, index, value, facing;

    WR8(ZP->temp10, (uint8_t)DIVER_LIST);
    WR8(ZP->temp11, (uint8_t)(DIVER_LIST >> 8));
    if (RD8(OBJ->start_arg[slot]) == 0) {
        WR8(ZP->temp10, (uint8_t)DIVER_LIST_PLAIN);
        WR8(ZP->temp11, (uint8_t)(DIVER_LIST_PLAIN >> 8));
    }
    jsr_push(0xCA3E);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step == FRAME_CHANGED) {
        if (RD8(OBJ->start_arg[slot]) != 0) {
            value = table_byte(DIVER_HOPS, RD8(OBJ->work_h[slot]));
            WR8(OBJ->vy_hi[slot], value);
            move_y(slot, 0xCA51);
            INC8(OBJ->work_h[slot]);
        }
    } else if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->frame[slot], 0x41);
        facing = RD8(OBJ->facing_left[slot]);
        value = table_byte(DIVER_PACES, facing);
        WR8(OBJ->vx_hi[slot], value);
        move_x(slot, 0xCA69);
        if (RD8(OBJ->start_arg[slot]) != 0) {
            INC8(OBJ->work_g[slot]);
            if (RD8(OBJ->work_g[slot]) >= 0x05) {
                value = table_byte(DIVER_TURNS, facing);
                WR8(OBJ->vx_hi[slot], value);
                move_x(slot, 0xCA81);
                WR8(OBJ->y_lo[slot], 0x78);
                WR8(OBJ->work_g[slot], 0);
                WR8(OBJ->work_h[slot], 0);
                value = RD8(OBJ->facing_left[slot]);
                WR8(OBJ->facing_left[slot], (uint8_t)(value ^ 0x01));
            }
        }
    }
    index = (uint8_t)((uint8_t)(RD8(OBJ->frame[slot]) - 0x41) << 1);
    value = table_byte(DIVER_BOXES, index);
    WR8(OBJ->hitbox_dx[slot], value);
    value = table_byte(DIVER_BOXES + 1, index);
    WR8(OBJ->hitbox_dy[slot], value);
    WR8(OBJ->hitbox_half_w[slot], 0x04);
    WR8(OBJ->hitbox_half_h[slot], 0x0F);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        return;
    }
    {
        bool before;

        jsr_push(0xCABA);
        before = LevelXBefore150_0EBE(slot);
        jsr_pop();
        if (!before) {
            if (distance_x(slot, 0xCABF).distance >= 0x30) {
                return;
            }
            jsr_push(0xCAC6);
            random = NextRandom();
            jsr_pop();
            if (random.carry) {
                return;
            }
        }
    }
    index = (uint8_t)(RD8(OBJ->frame[slot]) - 0x41);
    value = table_byte(DIVER_DIVES, index);
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0x20);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xCAE2);
    }
    move(slot, 0xCAE5);
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    WR8(OBJ->hitbox_half_w[slot], 0x08);
    WR8(OBJ->hitbox_half_h[slot], 0x12);
    WR8(OBJ->frame[slot], 0x22);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    INC8(OBJ->substate[slot]);
}

void abi_PacingDiver0EBE(void)
{
    PacingDiver0EBE(cpu.x);
}

/*
 * @routine 0EBF:7BE AppearThenWalk0EBF
 * @run 71:D7BE
 * @stop D81A
 * WHAT IT DOES: Stands (cleared when far off screen), then walks until OBJ_WORK_E and turns to the player with the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y (it reaches the terrain probe). Exit: no caller reads a register after it.
 */
void AppearThenWalk0EBF(uint8_t slot, uint8_t y)
{
    SideResult side;
    uint8_t across;
    bool carry;

    if (RD8(OBJ->substate[slot]) == 0) {
        restart_animation(slot);
        WR8(OBJ->vx_hi[slot], 0);
        WR8(OBJ->vx_lo[slot], 0);
        WR8(OBJ->work_e[slot], 0x20);
        INC8(OBJ->substate[slot]);
        across = RD8(OBJ->x_hi[slot]);
        if (across == 0) {
            return;
        }
        if ((across & 0x80) == 0) {
            if (RD8(OBJ->x_lo[slot]) < 0x40) {
                return;
            }
        } else if (RD8(OBJ->x_lo[slot]) >= 0xC0) {
            return;
        }
        ClearObject(slot);
        return;
    }
    carry = step_list(slot, WALK_LIST, &y, 0xD7FF) == FRAME_CHANGED;
    if (DEC8(OBJ->work_e[slot]) == 0) {
        jsr_push(0xD807);
        side = SideOfPlayer(slot);
        jsr_pop();
        if (side.carry_set) {
            carry = side.carry;
        }
        WR8(OBJ->facing_left[slot], (uint8_t)(side.sides & 0x01));
        WR8(OBJ->work_e[slot], 0x40);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
    }
    StopAtWall0EC0(slot, y, carry);
}

void abi_AppearThenWalk0EBF(void)
{
    AppearThenWalk0EBF(cpu.x, cpu.y);
}

/*
 * @routine 0ECC:2C6 DrawGlyph0ECC
 * @run 74:DAC6
 * @stop DB53
 * WHAT IT DOES: Fetches the glyph whose code the pointer in zTemp00 holds from the system card and writes it to VRAM, thinned.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: X kept; no caller reads more.
 */
void DrawGlyph0ECC(uint8_t slot)
{
    uint8_t code, index, value, high;
    uint8_t i, k;
    bool carry;

    code = rd8(RD16_LH2(ZP->temp00, ZP->temp01));
    WR8(ZP->bios_a.hi, code);
    code = rd8((uint16_t)(RD16_LH2(ZP->temp00, ZP->temp01) + 1));
    WR8(ZP->bios_a.lo, code);
    WR8(ZP->bios_b.lo, 0x42);                           /* the font into StageMaskBuffer + 2 */
    WR8(ZP->bios_b.hi, 0x3B);
    WR8(ZP->bios_d.hi, 0x01);
    push8(slot);                                        /* PHX around the card call */
    get_font_shim(slot);
    slot = pull8();
    jsr_push(0xDAE4);
    SelectVramWriteAddress();
    jsr_pop();
    index = (uint8_t)(RD8(OBJ->work_d[slot]) << 1);
    value = table_byte(GLYPH_VRAM_TABLE, index);
    wr8(VDC_DATA_LO, value);
    value = table_byte(GLYPH_VRAM_TABLE + 1, index);
    wr8(VDC_DATA_HI, value);
    jsr_push(0xDAF8);
    SelectVramData();
    jsr_pop();
    wr8(StageMaskBuffer, 0);
    wr8(StageMaskBuffer + 1, 0);
    push8(slot);                                        /* PHX: X counts through the buffer */
    i = 0;
    do {
        for (k = 0; k < 3; k++) {
            carry = lsr_mem((uint16_t)(StageMaskBuffer + i));
            (void)ror_mem((uint16_t)(StageMaskBuffer + 1 + i), carry);
        }
        i = (uint8_t)(i + 2);
    } while (i != 0x20);
    i = 0;
    do {
        value = rd8((uint16_t)(StageMaskBuffer + 1 + i));
        wr8(VDC_DATA_LO, value);
        value = rd8((uint16_t)(StageMaskBuffer + i));
        wr8(VDC_DATA_HI, value);
        i = (uint8_t)(i + 2);
    } while (i != 0x20);
    st1(0x00);
    st2(0x00);
    i = (uint8_t)(i + 2);
    do {                                                /* the words once more, a dot to the right */
        high = rd8((uint16_t)(StageMaskBuffer - 0x22 + i));
        carry = (high & 0x01) != 0;
        push8((uint8_t)(high >> 1));
        value = rd8((uint16_t)(StageMaskBuffer - 0x21 + i));
        wr8(VDC_DATA_LO, (uint8_t)((value >> 1) | (carry ? 0x80 : 0)));
        wr8(VDC_DATA_HI, pull8());
        i = (uint8_t)(i + 2);
    } while (i != 0x40);
    do {
        st1(0x00);
        st2(0x00);
        i = (uint8_t)(i + 2);
    } while (i != 0x80);
    (void)pull8();
}

void abi_DrawGlyph0ECC(void)
{
    DrawGlyph0ECC(cpu.x);
}

/*
 * @routine 10BD:513 NextSectionByRoute10BD
 * @run 6B:8513
 * @stop 85DB
 * WHAT IT DOES: Moves to the next section or stage by the route in zField8C, with its sound or cry, and restarts the sub-mode.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing (X reaches the calls). Exit: no caller reads a register after it.
 */
void NextSectionByRoute10BD(void)
{
    uint8_t index, value, stage, section, mode;
    bool sound_5b = false;
    Sum place;

    index = (uint8_t)((uint8_t)(RD8(ZP->field8c) - 1) & 0x01);
    value = table_byte(ROUTE_STEPS, index);
    wr8(ScrollStepXHi, value);
    wr8(ScrollStepXLo, 0);
    value = RD8(OBJ->x_lo[0]);
    place = add_bytes(value, table_byte(ROUTE_STEPS + 2, index), false);
    WR8(OBJ->x_lo[0], place.value);
    route_regs_shim(place, index);
    jsr_push(0x852F);
    MapThenFadeB10BD();
    jsr_pop();
    call_routine(0x8532, 0x8A4F);
    if (rd8(ScrollXLo) != 0) {
        return;
    }
    if (RD8(ZP->field8c) < 0x07) {
        value = section_next_shim();
        WR8(ZP->field86, value);
    } else {
        INC8(ZP->field83);
        stage = RD8(ZP->stage);
        if (stage != 0x83 && stage != 0x89) {
            if (stage == 0x0C) {
                if (RD8(ZP->field92) != 0x04) {
                    adpcm_load_shim((uint8_t)(0x1C + rd8(zCharacter)));
                }
                sound_5b = true;
            } else if (stage == 0x8C) {
                sound_5b = true;
            } else if (stage != 0x8E) {
                RMW8(ZP->field8e, v, v | 0x10);
                sound_here_shim(0xFE, 0x8564);
            }
            if (sound_5b) {
                wr8(zFadeSound, 0x5B);
                sound_here_shim(0x5B, 0x857B);
            }
        }
    }
    RMW8(ZP->field8e, v, v | 0x02);
    if (RD8(ZP->field8c) < 0x07) {
        start_lists_shim();
    }
    call_routine(0x8589, 0x8882);                       /* ExpandStageVramRunsR */
    tai(KernelZeros, ScrollXFrac, 0x0030);
    tai(KernelZeros, ScrollColumnBlocks, 0x0088);
    value = RD8(ZP->field8e);
    push8(value);
    call_routine(0x859D, 0x8952);                       /* LoadStageEntryR */
    value = pull8();
    WR8(ZP->field8e, value);
    mode = RD8(ZP->raster_effect);
    if (mode == 0x0E || mode == 0x0F) {
        load_a_shim(mode);
        call_routine(0x85AD, 0x88FB);                   /* the section's scroll set-up */
    } else {
        mode = rd8(CameraMode);
        if (mode == 0x0D || mode == 0x11) {
            call_routine(0x85BD, 0x80B7);               /* MapOverlayBank7 */
            call_routine(0x85C0, 0xACDC);               /* the mapped overlay's set-up */
            call_routine(0x85C3, 0x8952);               /* LoadStageEntryR */
        }
    }
    RMW8(ZP->field8e, v, v & 0xFD);
    section = RD8(ZP->field8c);
    if (section >= 0x09 || section < 0x07) {
        call_routine(0x85D2, 0x8A5F);                   /* SetUpStageObjectsR */
    }
    WR8(ZP->field8c, 0);
    WR8(ZP->paused, 0);
    WR8(ZP->game_sub_mode, 0x01);
}

void abi_NextSectionByRoute10BD(void)
{
    NextSectionByRoute10BD();
}

/*
 * @routine 10CB:4B3 HomeOnPointSpawning10CB
 * @run 70:B4B3
 * @stop B580
 * WHAT IT DOES: Flies turning toward a point chosen at random now and then, spawning; a hit of 5 steps the state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HomeOnPointSpawning10CB(uint8_t slot)
{
    AngleExit aim;
    uint8_t y = 0, value, index, heading;

    (void)step_list(slot, POINT_LIST, &y, 0xB4BE);
    if (RD8(OBJ->hit_taken[slot]) >= 0x05) {
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    jsr_push(0xB4CF);
    (void)SpawnInFreeSlotEvery30(slot);
    jsr_pop();
    if (RD8(OBJ->work_k[slot]) == 0) {
        value = (uint8_t)((random_byte(0xB4D7) & 0x3F) + 0x30);
        WR8(OBJ->work_k[slot], value);
        value = (uint8_t)(random_byte(0xB4E2) & 0x07);
        WR8(OBJ->work_j[slot], value);
    }
    DEC8(OBJ->work_k[slot]);
    value = RD8(OBJ->work_i[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_h[slot]);
    WR8(ZP->temp01, value);
    velocity_from(RD8(OBJ->work_g[slot]), slot, 0xB4FA);
    move(slot, 0xB4FD);
    index = (uint8_t)(RD8(OBJ->work_j[slot]) << 2);
    value = table_byte(POINTS, index);
    WR8(ZP->temp08, value);
    value = table_byte(POINTS + 1, index);
    WR8(ZP->temp09, value);
    value = table_byte(POINTS + 2, index);
    WR8(ZP->temp0a, value);
    value = table_byte(POINTS + 3, index);
    WR8(ZP->temp0b, value);
    jsr_push(0xB51A);
    aim = AngleToPoint(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x04);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp01, value);
    heading = (uint8_t)(turn_toward(0xB528) & 0xFC);
    WR8(OBJ->work_g[slot], heading);
    value = RD8(ZP->temp02);
    if ((uint8_t)(heading - value + 0x04) < 0x08) {
        if (RD8(OBJ->work_h[slot]) >= 0x02 && RD8(OBJ->work_i[slot]) >= 0x40) {
            WR8(OBJ->work_h[slot], 0x02);
            WR8(OBJ->work_i[slot], 0x40);
            return;
        }
        SPEED_STEP_HI(slot, add_bytes, false);
        return;
    }
    if (RD8(OBJ->work_h[slot]) == 0 && RD8(OBJ->work_i[slot]) < 0xE0) {
        return;
    }
    SPEED_STEP_HI(slot, sub_bytes, true);
}

void abi_HomeOnPointSpawning10CB(void)
{
    HomeOnPointSpawning10CB(cpu.x);
}

/*
 * @routine 0EBC:7E5 ChainHop0EBC
 * @run 70:BFE5
 * @stop BFFF
 * WHAT IT DOES: State 2 hopping back to the left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ChainHop0EBC(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->vy_hi[slot], 0xFB);
    WR8(OBJ->vx_lo[slot], 0x80);
    WR8(OBJ->vx_hi[slot], 0xFF);
}

void abi_ChainHop0EBC(void)
{
    ChainHop0EBC(cpu.x);
}
