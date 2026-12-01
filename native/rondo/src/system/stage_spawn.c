/*
 * stage_spawn.c: the stage's starting objects (src/rondo/system/stage_setup.c SpawnStageObject, 024F:3B0): a row of the stage's
 * spawn tables names an object slot, which is emptied and given the row's frame, sprite set and position low bytes.
 * Written for the first stage's overlay (its tables at the addresses below, in its overlay).
 */
#include "system/stage.h"
#include "system/state.h"

#define SPAWN_SLOTS 0x93D0u             /* by spawn row of 8: the object slot to clear and fill */
#define SPAWN_FRAMES 0x93D8u            /* its frame */
#define SPAWN_KINDS 0x93E0u             /* its sprite set */
#define SPAWN_X_LO 0x93E8u              /* its X low */
#define SPAWN_Y_LO 0x93F0u              /* its Y low */
#define SPAWN_ROWS 8

/* wanted from the object core: @routine 0046:1E7 ClearObjectInY (the slot emptied). */
void object_clear(unsigned slot);

/*
 * @routine 024F:3B0 SpawnStageObject
 * WHAT IT DOES: Puts a new object in the slot a row of the stage's spawn tables names: the slot is emptied, then given the
 * row's frame, sprite set and X and Y low bytes.
 */
void object_spawn_stage_row(unsigned row)
{
    const uint8_t *slots = stage_at(SPAWN_SLOTS);
    const uint8_t *frames = stage_at(SPAWN_FRAMES);
    const uint8_t *kinds = stage_at(SPAWN_KINDS);
    const uint8_t *x_lo = stage_at(SPAWN_X_LO);
    const uint8_t *y_lo = stage_at(SPAWN_Y_LO);
    unsigned slot;

    if (!slots || row >= SPAWN_ROWS)
        return;
    slot = slots[row] % OBJECT_SLOTS;
    object_clear(slot);
    g.objects[slot].frame = frames[row];
    g.objects[slot].sprite_set = kinds[row];
    g.objects[slot].x_lo = x_lo[row];
    g.objects[slot].y_lo = y_lo[row];
}
