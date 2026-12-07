/*
 * stage_spawn.c: the stage's starting objects (src/rondo/system/stage_setup.c SpawnStageObject, 024F:3B0): a row of the stage's
 * spawn tables names an object slot, which is emptied and given the row's frame, sprite set and position low bytes (the tables are
 * read by data/system_tables.h).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/system_tables.h"
#include "object/object.h"
#include "system/stage.h"
#include "system/state.h"

/*
 * @routine 024F:3B0 SpawnStageObject
 * @routine 05BF:6C2 SpawnStageObjectLong
 * WHAT IT DOES: Puts a new object in the slot a row of the stage's spawn tables names: the slot is emptied, then given the row's
 * frame, sprite set and X and Y low bytes. It sets no kind.
 */
void object_spawn_stage_row(unsigned row)
{
    uint8_t slot, frame, sprite_set, x_in_screen, y_in_screen;
    unsigned s;
    if (!stage_spawn_row_values(row, &slot, &frame, &sprite_set, &x_in_screen, &y_in_screen))
        return;
    s = slot;
    if (s >= OBJECT_SLOTS) {           /* the table's slot is a byte; the object columns have OBJECT_SLOTS (88) slots */
        fprintf(stderr, "rondo: object_spawn_stage_row: row %u names slot %u, past the %u slots\n", row, s, (unsigned)OBJECT_SLOTS);
        exit(1);
    }
    object_clear(s);       /* @routine 0046:1E7 ClearObjectInY: the slot emptied */
    g.objects[s].frame = frame;
    g.objects[s].sprite_set = sprite_set;
    g.objects[s].x = (uint32_t)x_in_screen << 8;          /* the slot was emptied: the screen byte and the fraction are 0 */
    g.objects[s].y = (uint32_t)y_in_screen << 8;
}
