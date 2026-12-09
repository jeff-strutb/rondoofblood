/*
 * stage_flash.c: the four step routines of a stage's screen-flash object (src/rondo/object/player_states.c, 0720:567 to 0720:5D6): a short
 * animation from two tables of the overlay that ends with sound $71. Each is one state's step of the flash object in slot `slot`;
 * its kind's code (n-object's dispatch) calls the one its state table names.
 */
#include "audio/audio.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"

#define FLASH_CHANNEL 5
#define FLASH_LIST_KIND LIST_KIND_ONCE
#define FLASH_STEPS 4
#define FLASH_SOUND 0x71
#define FLASH_FRAME_TIME 4

#include "system/stage_flash_own.h"   /* its own state's view: StageFlash */

#define FLASH_TIMER(o) (OBJECT_OWN(StageFlash, o)->timer)
#define FLASH_LIST_COUNTER(o) (OBJECT_OWN(StageFlash, o)->list_counter)

/* A slot past OBJECT_SLOTS (88) is a fault, and the flash routine does nothing: the original's columns have no such slot. */

/* The kind's bit 0 (start_arg) picks the tables' entry. */

/* Reloads the timer, takes the frame (the table's first frame plus the list counter) and starts the frame's list on the flash's channel. */
static void flash_restart(Object *o)
{
    unsigned kind = o->start_arg & 1u;
    uint8_t frame;

    FLASH_TIMER(o) = FLASH_FRAME_TIME;
    frame = (uint8_t)(stage_flash_first_frame(kind) + FLASH_LIST_COUNTER(o));
    o->frame = frame;
    list_channel_start(FLASH_CHANNEL, FLASH_LIST_KIND, (uint8_t)(frame + stage_flash_list_base(kind)));
}

/*
 * @routine 0720:567 WaitForField85Two
 * WHAT IT DOES: Moves the object on to its next state when g.exit_step is 2.
 */
void flash_wait_field85_two(unsigned slot)
{
    if (g.exit_step == 2) {
        if (slot >= OBJECT_SLOTS) {
            fault("flash_wait_field85_two", "object slot", slot, OBJECT_SLOTS);
            return;
        }
        g.objects[slot].state++;
    }
}

/*
 * @routine 0720:571 StepFlashTimer
 * WHAT IT DOES: Counts the flash's frame timer down; at zero steps its list counter, and at four ends the flash (next state, bit 7 of
 * g.exit_route, sound $71); before that it starts the next list.
 */
void flash_step_timer(unsigned slot)
{
    Object *o;

    if (slot >= OBJECT_SLOTS) {
        fault("flash_step_timer", "object slot", slot, OBJECT_SLOTS);
        return;
    }
    o = &g.objects[slot];
    if (--FLASH_TIMER(o) != 0)
        return;
    FLASH_LIST_COUNTER(o)++;
    if (FLASH_LIST_COUNTER(o) != FLASH_STEPS) {
        flash_restart(o);
        return;
    }
    o->state++;
    exit_route_arrive(&g.exit_route);       /* the arrived flag: set when the flash is over */
    sound_play(FLASH_SOUND);
}

/*
 * @routine 0720:5AF NextStateByKindBits
 * WHAT IT DOES: While bit 7 of g.exit_route is clear, takes the object to the next state, sets its frame timer to 4, and takes it one
 * state further when the low nibble of its kind is 2 to 5, 10 or 11.
 */
void flash_next_state_by_kind_bits(unsigned slot)
{
    Object *o;
    unsigned low;

    if (slot >= OBJECT_SLOTS) {
        fault("flash_next_state_by_kind_bits", "object slot", slot, OBJECT_SLOTS);
        return;
    }
    o = &g.objects[slot];
    if (exit_route_arrived_test(g.exit_route))
        return;
    o->state++;
    FLASH_TIMER(o) = FLASH_FRAME_TIME;
    low = o->start_arg & 0x0Fu;
    if (low < 2)
        return;
    if (low < 6 || low == 0x0A || low == 0x0B)
        o->state++;
}

/*
 * @routine 0720:5D6 StepFlashTimerDown
 * WHAT IT DOES: The flash's other step: counts its frame timer down; at zero counts the list counter down; below zero the flash ends
 * (next state, sound $71), else the next list starts.
 */
void flash_step_timer_down(unsigned slot)
{
    Object *o;

    if (slot >= OBJECT_SLOTS) {
        fault("flash_step_timer_down", "object slot", slot, OBJECT_SLOTS);
        return;
    }
    o = &g.objects[slot];
    if (--FLASH_TIMER(o) != 0)
        return;
    FLASH_LIST_COUNTER(o)--;
    if (FLASH_LIST_COUNTER(o) >= 0) {
        flash_restart(o);
        return;
    }
    o->state++;
    sound_play(FLASH_SOUND);
}
