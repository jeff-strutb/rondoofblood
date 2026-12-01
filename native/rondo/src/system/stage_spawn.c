/*
 * stage_spawn.c: the stage's starting objects (src/rondo/system/stage_setup.c SpawnStageObject, 024F:3B0): a row of the stage's
 * spawn tables names an object slot, which is emptied and given the row's frame, sprite set and position low bytes (the tables are
 * read by data/system_tables.h).
 */
#include "data/system_tables.h"
#include "system/stage.h"
#include "system/state.h"

/* wanted from the object core: @routine 0046:1E7 ClearObjectInY (the slot emptied). */
void object_clear(unsigned slot);

/*
 * @routine 024F:3B0 SpawnStageObject
 * WHAT IT DOES: Puts a new object in the slot a row of the stage's spawn tables names: the slot is emptied, then given the row's
 * frame, sprite set and X and Y low bytes. It sets no kind.
 */
void object_spawn_stage_row(unsigned row)
{
    uint8_t slot, frame, sprite_set, x_lo, y_lo;
    unsigned s;

    const uint8_t *overlay = stage_at(32u * 1024u);

    if (!overlay || !stage_spawn_row_values(overlay, row, &slot, &frame, &sprite_set, &x_lo, &y_lo))
        return;
    s = slot % OBJECT_SLOTS;
    object_clear(s);
    g.objects[s].frame = frame;
    g.objects[s].sprite_set = sprite_set;
    g.objects[s].x_lo = x_lo;
    g.objects[s].y_lo = y_lo;
}
