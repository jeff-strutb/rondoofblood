/*
 * stage5_spark.c: the spark zStage 5's dying pale enemy (kind $2E) sends off (the record's stage05_objects_a.c, piece A of the
 * stage; its other routines are not converted here).
 */
#include <stdint.h>

#include "data/stage5_more_tables.h"
#include "object/object.h"
#include "object/stage5_c.h"

enum {
    SPARK_KIND = 0x9C,
    SPARK_SOUND = 0x18,
    SHOT_FIRST = 0x30,                  /* FindFreeSlotFrom30: slots $30 to $3F */
    SHOT_END = 0x40
};

/*
 * @routine 093E:643 SparkOfRow093E
 * WHAT IT DOES: Starts a spark (kind $9C) at the object in a free slot from $30 to $3F, with sound $18 and the X speed of the
 * row, and moves it once; no free slot does nothing.
 * WAITS: no.
 */
void stage5_spark_of_row(unsigned slot, unsigned row)
{
    int found = object_find_free(SHOT_FIRST, SHOT_END);

    if (found < 0)
        return;
    object_start_at_place(SPARK_KIND, slot, (unsigned)found);
    object_sound_if_on_first_screen(SPARK_SOUND, (unsigned)found);
    g.objects[found].vx_hi = stage5_more_spark_speed(row);
    object_apply_velocity((unsigned)found);
}
