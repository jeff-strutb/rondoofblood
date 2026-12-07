/*
 * stage_flash.c: the four step routines of a stage's screen-flash object (src/rondo/object/player_states.c, 0720:567 to 0720:5D6): a short
 * animation from two tables of the overlay that ends with sound $71. Each is one state's step of the flash object in slot `slot`;
 * its kind's code (n-object's dispatch) calls the one its state table names.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/stage.h"
#include "system/state.h"

#define FLASH_CHANNEL 5
#define FLASH_LIST_KIND LIST_KIND_ONCE
#define FLASH_STEPS 4
#define FLASH_SOUND 0x71
#define FLASH_FRAME_TIME 4
#define ROUTE_LOCK 0x80                 /* g.exit_route bit 7: set when the flash is over */

/* The flash object's own state: its frame timer and its list counter. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    int8_t list_counter;                /* 0 to 4 counting up, 3 down to -1 counting down (a negative one ends the flash) */
} StageFlash;
OBJECT_OWN_FITS(StageFlash);
#define FLASH_TIMER(o) (OBJECT_OWN(StageFlash, o)->timer)
#define FLASH_LIST_COUNTER(o) (OBJECT_OWN(StageFlash, o)->list_counter)

/* The flash object of a slot. A slot past OBJECT_SLOTS (88) stops the run: the original's columns have no such slot. */
static Object *flash_object(const char *routine, unsigned slot)
{
    if (slot >= OBJECT_SLOTS) {
        fprintf(stderr, "rondo: %s: object slot %u is past the %u slots\n", routine, slot, (unsigned)OBJECT_SLOTS);
        exit(1);
    }
    return &g.objects[slot];
}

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
    if (g.exit_step == 2)
        flash_object("flash_wait_field85_two", slot)->state++;
}

/*
 * @routine 0720:571 StepFlashTimer
 * WHAT IT DOES: Counts the flash's frame timer down; at zero steps its list counter, and at four ends the flash (next state, bit 7 of
 * g.exit_route, sound $71); before that it starts the next list.
 */
void flash_step_timer(unsigned slot)
{
    Object *o = flash_object("flash_step_timer", slot);

    if (--FLASH_TIMER(o) != 0)
        return;
    FLASH_LIST_COUNTER(o)++;
    if (FLASH_LIST_COUNTER(o) != FLASH_STEPS) {
        flash_restart(o);
        return;
    }
    o->state++;
    g.exit_route |= ROUTE_LOCK;
    sound_play(FLASH_SOUND);
}

/*
 * @routine 0720:5AF NextStateByKindBits
 * WHAT IT DOES: While bit 7 of g.exit_route is clear, takes the object to the next state, sets its frame timer to 4, and takes it one
 * state further when the low nibble of its kind is 2 to 5, 10 or 11.
 */
void flash_next_state_by_kind_bits(unsigned slot)
{
    Object *o = flash_object("flash_next_state_by_kind_bits", slot);
    unsigned low;

    if (g.exit_route & ROUTE_LOCK)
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
    Object *o = flash_object("flash_step_timer_down", slot);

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
