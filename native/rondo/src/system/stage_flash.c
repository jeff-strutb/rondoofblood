/*
 * stage_flash.c: the four step routines of a stage's screen-flash object (src/rondo/object/player_states.c, 0720:567 to 0720:5D6): a short
 * animation from two tables of the overlay that ends with sound $71. Each is one state's step of the flash object in slot `slot`;
 * its kind's code (n-object's dispatch) calls the one its state table names.
 */
#include "audio/audio.h"
#include "data/system_tables.h"
#include "system/channels.h"
#include "system/stage.h"
#include "system/state.h"

#define FLASH_CHANNEL 5
#define FLASH_LIST_KIND 2
#define FLASH_STEPS 4
#define FLASH_SOUND 0x71
#define FLASH_FRAME_TIME 4
#define OVERLAY_FIRST (32u * 1024u)
#define ROUTE_LOCK 0x80                 /* g.stage_field_8c bit 7: set when the flash is over */

/* The timer is the object's work_d, the list counter its work_e, and the kind's bit 0 (start_arg) picks the tables' entry. */

/* Reloads the timer, takes the frame (the table's first frame plus the list counter) and starts the frame's list on the flash's channel. */
static void flash_restart(Object *o)
{
    const uint8_t *overlay = stage_at(OVERLAY_FIRST);
    unsigned kind = o->start_arg & 1u;
    uint8_t frame;

    o->work_d = FLASH_FRAME_TIME;
    if (!overlay)
        return;
    frame = (uint8_t)(stage_flash_byte(overlay, FLASH_FRAMES, kind) + o->work_e);
    o->frame = frame;
    list_channel_start(FLASH_CHANNEL, FLASH_LIST_KIND, (uint8_t)(frame + stage_flash_byte(overlay, FLASH_LISTS, kind)));
}

/*
 * @routine 0720:567 WaitForField85Two
 * WHAT IT DOES: Moves the object on to its next state when g.stage_field_85 is 2.
 */
void flash_wait_field85_two(unsigned slot)
{
    if (g.stage_field_85 == 2)
        g.objects[slot % OBJECT_SLOTS].state++;
}

/*
 * @routine 0720:571 StepFlashTimer
 * WHAT IT DOES: Counts the flash's frame timer down; at zero steps its list counter, and at four ends the flash (next state, bit 7 of
 * g.stage_field_8c, sound $71); before that it starts the next list.
 */
void flash_step_timer(unsigned slot)
{
    Object *o = &g.objects[slot % OBJECT_SLOTS];

    if (--o->work_d != 0)
        return;
    o->work_e++;
    if (o->work_e != FLASH_STEPS) {
        flash_restart(o);
        return;
    }
    o->state++;
    g.stage_field_8c |= ROUTE_LOCK;
    sound_play(FLASH_SOUND);
}

/*
 * @routine 0720:5AF NextStateByKindBits
 * WHAT IT DOES: While bit 7 of g.stage_field_8c is clear, takes the object to the next state, sets its frame timer to 4, and takes it one
 * state further when the low nibble of its kind is 2 to 5, 10 or 11.
 */
void flash_next_state_by_kind_bits(unsigned slot)
{
    Object *o = &g.objects[slot % OBJECT_SLOTS];
    unsigned low;

    if (g.stage_field_8c & ROUTE_LOCK)
        return;
    o->state++;
    o->work_d = FLASH_FRAME_TIME;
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
    Object *o = &g.objects[slot % OBJECT_SLOTS];

    if (--o->work_d != 0)
        return;
    o->work_e--;
    if ((o->work_e & 0x80u) == 0) {
        flash_restart(o);
        return;
    }
    o->state++;
    sound_play(FLASH_SOUND);
}
