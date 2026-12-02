/*
 * maria_tables.c: Maria's tables, read from her overlay by their places in it. This is the one file that knows where each
 * table lies (maria_tables.h).
 *
 * The overlay is scene 1's first read: eight sectors, 16 KB, run at $A000 to $DFFF. A table lies at the offset its run
 * address gives from $A000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/maria_tables.h"

enum { MARIA_SCENE = 1, OVERLAY_BYTES = 8 * 2048, BASE = 0xA000 };

static const uint16_t byte_at[MT_BYTE_TABLES + 1] = { 0 };

static const uint16_t word_at[1] = { 0 };

static uint8_t overlay[OVERLAY_BYTES];
static int loaded;

static void load(void)
{
    SceneStep steps[32];
    unsigned count, i;

    if (loaded)
        return;
    count = scene_steps(MARIA_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (scene_read(&steps[i], overlay, OVERLAY_BYTES) != OVERLAY_BYTES) {
            fprintf(stderr, "maria: Maria's overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        loaded = 1;
        return;
    }
    fprintf(stderr, "maria: Maria's overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

static uint8_t at(unsigned address)
{
    load();
    if (address < BASE || address - BASE >= OVERLAY_BYTES) {
        fprintf(stderr, "maria: a read outside Maria's overlay\n");
        exit(1);
    }
    return overlay[address - BASE];
}

uint8_t maria_table8(MariaTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t maria_table16(MariaTable table, unsigned index)
{
    unsigned address = word_at[table - MT_WORD_TABLES] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}

const uint8_t *maria_overlay_image(unsigned *base)
{
    load();
    *base = BASE;
    return overlay;
}
