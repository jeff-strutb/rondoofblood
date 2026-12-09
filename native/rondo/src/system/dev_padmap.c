/*
 * dev_padmap.c: the lockstep pad, a development aid (dev_padmap.h).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "system/dev_padmap.h"
#include "system/state.h"

/*
 * The lockstep pad (a development aid, off unless RONDO_DEV_PADMAP=FILE): the first pad as the original's logic read it, by the
 * state the logic began from: lines "RANDOM TICK PAD" (hex), the 32-bit random state and frame tick, then the pad. A frame whose
 * state is not in the file reads the engine's input as usual. tools/rondo/lockstep writes the file from the original's record.
 */
#define PADMAP_SLOTS 65536u

typedef struct { uint32_t key; uint8_t tick, pad, used; } PadMapEntry;

static PadMapEntry *padmap;

static unsigned padmap_slot(uint32_t key, uint8_t tick) { return (unsigned)((key * 2654435761u) ^ tick) & (PADMAP_SLOTS - 1u); }

static void padmap_load(void)
{
    static int loaded;
    const char *path = getenv("RONDO_DEV_PADMAP");
    FILE *f;
    unsigned key, tick, pad;

    if (loaded)
        return;
    loaded = 1;
    if (!path || !(f = fopen(path, "r")))
        return;
    padmap = calloc(PADMAP_SLOTS, sizeof *padmap);
    while (padmap && fscanf(f, "%x %x %x", &key, &tick, &pad) == 3) {
        unsigned i = padmap_slot(key, (uint8_t)tick);

        while (padmap[i].used && !(padmap[i].key == key && padmap[i].tick == tick))
            i = (i + 1u) & (PADMAP_SLOTS - 1u);
        padmap[i] = (PadMapEntry){ key, (uint8_t)tick, (uint8_t)pad, 1 };
    }
    fclose(f);
}

bool dev_padmap_find(uint8_t *pad)
{
    uint32_t key;
    unsigned i;

    padmap_load();
    if (!padmap)
        return false;
    key = g.random;
    for (i = padmap_slot(key, g.frame_tick); padmap[i].used; i = (i + 1u) & (PADMAP_SLOTS - 1u))
        if (padmap[i].key == key && padmap[i].tick == g.frame_tick) {
            *pad = padmap[i].pad;
            return true;
        }
    return false;
}
