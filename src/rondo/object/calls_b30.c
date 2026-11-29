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
#include "calls_b22.h"
#include "calls_b30.h"
#include "calls_lift_c.h"
#include "calls_b8.h"
#include "calls_b13.h"
#include "calls_b22.h"
#include "calls_b23.h"
#include "leaf_b4.h"

enum {
    BUBBLE_LISTS = 0xC11D,
    SWALLOW_LIST = 0xC695, SWALLOW_STEP = 0x13, SWALLOW_FIRST = 0x10, SWALLOW_END = 0x19, SWALLOW_KIND = 0xBE,
    ARM_SOUND = 0x46, PACE_LIST = 0xBA6A,
    SINK_LIST = 0xB695, SINK_FLOOR = 0x78,
    BELL_SOUND = 0x3A, BELL_FALL_SOUND = 0xCC, BELL_LOAD_KIND = 0xA1,
    ARENA_RASTER = 0x0B
};

/* FallToLineInA0EBA (calls_b13.c, still on the registers): X the object, A the line. */
static void fall_to_line_shim(uint8_t slot, uint8_t line)
{
    cpu.x = slot;
    cpu.a = line;
    jsr_push(0xAF7B);
    abi_FallToLineInA0EBA();
    jsr_pop();
}

/* SlideWithCosine10CC (calls_b23.c, still on the registers): X the object. */
static void slide_shim(uint8_t slot)
{
    cpu.x = slot;
    jsr_push(0xBA69);
    abi_SlideWithCosine10CC();
    jsr_pop();
}

/* OpenArena0E0B (calls_b22.c, still on the registers): X the object, A the raster effect, Y as the caller holds it. */
static void open_arena_shim(uint8_t slot, uint8_t raster, uint8_t y)
{
    cpu.x = slot;
    cpu.a = raster;
    cpu.y = y;
    abi_OpenArena0E0B();
}

/*
 * @routine 18DD:0D1 BubbleAtRandom18DD
 * @run 71:C0D1
 * WHAT IT DOES: A bubble at a random spot with one of four lists, gone when it ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BubbleAtRandom18DD(uint8_t slot)
{
    uint8_t value, other, index, y;
    FrameStep step;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC0D9);
        WR8(OBJ->sprite_set[slot], 0x06);
        value = (uint8_t)(random_byte(0xC0E1) & 0x03);
        WR8(OBJ->start_arg[slot], value);
        WR8(OBJ->x_hi[slot], 0);
        WR8(OBJ->y_hi[slot], 0);
        WR8(OBJ->y_lo[slot], 0x78);
        value = (uint8_t)(random_byte(0xC0F4) & 0x1F);
        WR8(ZP->temp00, value);
        value = random_byte(0xC0FB);
        other = RD8(ZP->temp00);
        WR8(OBJ->x_lo[slot], (uint8_t)(value - other + 0x10));
        return;
    }
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    value = table_byte(BUBBLE_LISTS, index);
    WR8(ZP->temp10, value);
    value = table_byte(BUBBLE_LISTS + 1, index);
    WR8(ZP->temp11, value);
    y = index;
    jsr_push(0xC117);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_BubbleAtRandom18DD(void)
{
    BubbleAtRandom18DD(cpu.x);
}

/*
 * @routine 0EBA:75C WeightPlatform0EBA
 * @run 70:AF5C
 * WHAT IT DOES: Falls to the line its argument gives; stepped on there, dips.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void WeightPlatform0EBA(uint8_t slot)
{
    uint8_t value, line, y = 0;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAF64);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x06);
        value = RD8(OBJ->y_lo[slot]);
        WR8(OBJ->work_e[slot], value);
        return;
    }
    fall_to_line_shim(slot, RD8(OBJ->start_arg[slot]));
    WR8(ZP->temp08, 0x18);
    WR8(ZP->temp09, 0x1D);
    if (!contact_shim(slot, &y, 0xAF86)) {                   /* the contact test reads no Y */
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        value = RD8(OBJ->y_lo[slot]);
        line = RD8(OBJ->start_arg[slot]);
        if (value == line) {
            WR8(OBJ->vy_hi[slot], 0x01);
            WR8(OBJ->vy_lo[slot], 0xC0);
        }
    }
    WR8(OBJ->work_d[slot], 0x01);
}

void abi_WeightPlatform0EBA(void)
{
    WeightPlatform0EBA(cpu.x);
}

/*
 * @routine 18DB:648 SinkThenTurn18DB
 * @run 70:B648
 * WHAT IT DOES: Sinks to Y $78 while its list runs; then allows the player to be, faces the player and goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SinkThenTurn18DB(uint8_t slot)
{
    uint8_t y = 0, allowed, facing;
    Sum low, high;

    if (step_list(slot, SINK_LIST, &y, 0xB653) == FRAME_LIST_ENDED) {
        allowed = RD8(ZP->field8e);
        WR8(ZP->field8e, (uint8_t)(allowed | 0x04));
        facing = (uint8_t)(side_of_player(slot, 0xB684) & 0x01);
        WR8(OBJ->facing_left[slot], facing);
        WR8(OBJ->work_e[slot], 0x20);
        INC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    move_y(slot, 0xB658);
    low = add_bytes(RD8(OBJ->vy_lo[slot]), 0x0C, false);
    WR8(OBJ->vy_lo[slot], low.value);
    high = add_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < SINK_FLOOR) {
        return;
    }
    WR8(OBJ->y_lo[slot], SINK_FLOOR);
}

void abi_SinkThenTurn18DB(void)
{
    SinkThenTurn18DB(cpu.x);
}

/*
 * @routine 101D:647 HoldAndSwallow101D
 * @run 71:C647
 * WHAT IT DOES: Holds the player hidden at its place; at step 19 starts nine kind $BE objects and drops the player below.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void HoldAndSwallow101D(uint8_t slot)
{
    uint8_t y = 0, part;
    FrameStep step;

    if (RD8(OBJ->substate[slot]) != 0) {
        return;
    }
    WR8(OBJ->frame[0], 0);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_e[0], 0x03);
    WR8(OBJ->work_f[0], 0);
    jsr_push(0xC661);
    (void)CopyObjectPlace(slot, 0);
    jsr_pop();
    step = step_list(slot, SWALLOW_LIST, &y, 0xC66C);
    if (step == FRAME_LIST_ENDED) {
        INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->anim_step[slot]) != SWALLOW_STEP) {
        return;
    }
    for (part = SWALLOW_FIRST; part < SWALLOW_END; part++) {
        clear_slot(part, 0xC67C);
        start_at_place(SWALLOW_KIND, slot, part, 0xC681);
    }
    WR8(OBJ->y_hi[0], 0x01);
    WR8(OBJ->y_lo[0], 0x80);
}

void abi_HoldAndSwallow101D(void)
{
    HoldAndSwallow101D(cpu.x);
}

/*
 * @routine 10CC:21C ArmedPace10CC
 * @run 70:BA1C
 * WHAT IT DOES: Paces toward the player, readying an attack when it can (sound $46) or every $60 counts.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void ArmedPace10CC(uint8_t slot, uint8_t y)
{
    uint8_t facing;
    bool hit;

    if (RD8(OBJ->work_f[slot]) == 0) {
        WR8(OBJ->work_f[slot], 0x60);
        WR8(OBJ->substate[slot], 0x08);
        return;
    }
    DEC8(OBJ->work_f[slot]);
    jsr_push(0xBA32);
    hit = Slot18HitIs6Or9_10CC();
    jsr_pop();
    if (hit) {
        sound(ARM_SOUND, slot, y, 0xBA39);
        restart_animation(slot);
        WR8(OBJ->substate[slot], 0x07);
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) >= 0x05) {
        INC8(OBJ->substate[slot]);
        return;
    }
    jsr_push(0xBA53);
    SpawnEvery48_10CC(slot);
    jsr_pop();
    facing = (uint8_t)(side_of_player(slot, 0xBA56) & 0x01);
    WR8(OBJ->facing_left[slot], facing);
    (void)step_list(slot, PACE_LIST, &y, 0xBA66);
    slide_shim(slot);
}

void abi_ArmedPace10CC(void)
{
    ArmedPace10CC(cpu.x, cpu.y);
}

/*
 * @routine 0EBB:014 BellStruck0EBB
 * @run 70:B014
 * WHAT IT DOES: A bell: a hard hit rings it (sound $3A) and records it; $C0 counts on, the state counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void BellStruck0EBB(uint8_t slot, uint8_t y)
{
    uint8_t state, other, stored, event, byte;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xB01C);
        WR8(OBJ->vy_lo[slot], 0x20);
        return;
    }
    if (state == 1) {
        if (RD8(OBJ->hit_taken[slot]) < 0x05) {
            return;
        }
        sound(BELL_SOUND, slot, y, 0xB031);
        jsr_push(0xB034);
        (void)RecordObjectEvent(slot, &stored, &event, &byte);
        jsr_pop();
        WR8(OBJ->work_d[slot], 0xC0);
        other = RD8(OBJ->start_arg[slot]);
        if (RD8(OBJ->kind[other]) == BELL_LOAD_KIND) {
            if (RD8(OBJ->state[other]) >= 0x02) {
                wr8((uint16_t)(StageVramBuffer + 2), 0x14);
                sound(BELL_FALL_SOUND, slot, other, 0xB054);
            }
        }
        INC8(OBJ->state[slot]);
        return;
    }
    if (state != 2) {
        return;
    }
    if (DEC8(OBJ->work_d[slot]) == 0) {
        INC8(OBJ->state[slot]);
        return;
    }
    (void)ApplyVelocityY(slot);                              /* a tail jump */
}

void abi_BellStruck0EBB(void)
{
    BellStruck0EBB(cpu.x, cpu.y);
}

/*
 * @routine 0E0B:11E OpenArenaWithRaster0E0B
 * @run 70:B11E
 * WHAT IT DOES: OpenArena0E0B with raster effect $0B in A: the entry two bytes before it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void OpenArenaWithRaster0E0B(uint8_t slot, uint8_t y)
{
    open_arena_shim(slot, ARENA_RASTER, y);                  /* falls into it */
}

void abi_OpenArenaWithRaster0E0B(void)
{
    OpenArenaWithRaster0E0B(cpu.x, cpu.y);
}
