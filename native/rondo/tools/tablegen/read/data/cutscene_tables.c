/*
 * cutscene_tables.c: the cutscene overlays' tables, read from each overlay's bytes by their places in it
 * (cutscene_tables.h). This is the one file that knows where each lies.
 *
 * A scene's overlay is its first read (twelve sectors, of which the first four hold the code and the tables); a table
 * lies at the offset its run address gives from $8000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/cutscene_tables.h"
#include "data/data.h"
#include "data/scene_after_tables.h"
#include "system/dev_state.h"

enum {
    OVERLAY_BYTES = 12 * 2048,
    BASE = 0x8000,
    SCENES_KEPT = 8,
    NONE = 0,
    DRIFTERS_5C = 0x8284            /* scene $5C's five objects that drift left (their slots, a byte each) */
};

/* Where one overlay's tables lie, in its run addresses. */
typedef struct Layout {
    uint8_t scene;
    uint8_t load_scene;                 /* the scene whose read holds the overlay: the second of the pair */
    uint8_t read;                       /* which of that scene's reads */
    uint16_t offset;                    /* where in the read the overlay's first byte is */
    uint16_t lengths;                   /* the commands' lengths: $8030 plus the overlay's shift */
    uint16_t script;                    /* the script (NONE: the table of scripts by character is at `scripts`) */
    uint16_t scripts;                   /* a word for each character: the script's address */
    uint16_t lists;                     /* the frame lists: a word each */
    uint16_t speeds[4];                 /* a slide's X low, X high, Y low and Y high speeds, by start argument */
} Layout;

static const Layout LAYOUTS[] = {
    { CUTSCENE_5C, 0x5D, 0, 0, 0x8030, 0x838D, NONE, 0x82FC, { 0x82D9, 0x82DE, 0x82E3, 0x82E8 } },
    { CUTSCENE_0C, 0x0D, 0, 0, 0x8046, NONE, 0x8031, 0x82F8, { 0x82D5, 0x82DA, 0x82DF, 0x82E4 } },
    { CUTSCENE_0A, 0x0B, 0, 0, 0x8042, NONE, 0x802D, 0x840F, { 0x83EC, 0x83F1, 0x83F6, 0x83FB } },
    { CUTSCENE_0E, 0x0F, 0, 0, 0x8042, NONE, 0x802D, 0x845D, { 0x843A, 0x843F, 0x8444, 0x8449 } },
    { CUTSCENE_02, 0x03, 0, 0, 0x8038, 0x8383, NONE, 0x8347, { 0x8324, 0x8329, 0x832E, 0x8333 } }
};

static struct {
    uint8_t scene;
    uint8_t bytes[OVERLAY_BYTES];
} kept[SCENES_KEPT];
STATE_KEEP(kept);
static unsigned kept_count;
STATE_KEEP(kept_count);

static const Layout *layout_of(unsigned scene)
{
    for (unsigned i = 0; i < sizeof LAYOUTS / sizeof LAYOUTS[0]; i++)
        if (LAYOUTS[i].scene == scene)
            return &LAYOUTS[i];
    fprintf(stderr, "cutscene: scene %02X has no overlay tables here\n", scene);
    exit(1);
}

/* The overlay's bytes, read at the first use: the read of the pair's second scene that holds it, from its offset. */
static const uint8_t *overlay_of(unsigned scene)
{
    const Layout *l = layout_of(scene);
    SceneStep steps[32];
    unsigned count, reads = 0;

    for (unsigned i = 0; i < kept_count; i++)
        if (kept[i].scene == scene)
            return kept[i].bytes + l->offset;
    if (kept_count == SCENES_KEPT) {
        fprintf(stderr, "cutscene: too many overlays\n");
        exit(1);
    }
    count = scene_steps(l->load_scene, steps, sizeof steps / sizeof steps[0]);
    for (unsigned i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (reads++ != l->read)
            continue;
        if (scene_read(&steps[i], kept[kept_count].bytes, OVERLAY_BYTES) == 0)
            break;
        kept[kept_count].scene = (uint8_t)scene;
        return kept[kept_count++].bytes + l->offset;
    }
    fprintf(stderr, "cutscene: the overlay of scene %02X is not in the assets: run tools/extract_assets.py again\n", scene);
    exit(1);
}

static uint8_t byte_at(unsigned scene, unsigned address)
{
    return overlay_of(scene)[address - BASE];
}

static unsigned word_at(unsigned scene, unsigned address)
{
    return byte_at(scene, address) | byte_at(scene, address + 1) << 8;
}

unsigned cutscene_command_length(unsigned scene, unsigned command)
{
    if (scene == AFTER_58 || scene == AFTER_5A)
        return scene_after_command_length(scene, command);
    return byte_at(scene, layout_of(scene)->lengths + command);
}

const uint8_t *cutscene_script(unsigned scene, unsigned index)
{
    const Layout *l = layout_of(scene);
    unsigned address = l->script != NONE ? l->script : word_at(scene, l->scripts + 2 * index);

    return overlay_of(scene) + (address - BASE);
}

const uint8_t *cutscene_frame_list(unsigned scene, unsigned list)
{
    const Layout *l = layout_of(scene);

    return overlay_of(scene) + (word_at(scene, l->lists + (uint8_t)(list << 1)) - BASE);
}

uint8_t cutscene_slide_speed(unsigned scene, unsigned part, unsigned argument)
{
    return byte_at(scene, layout_of(scene)->speeds[part & 3] + argument);
}

uint8_t cutscene_5c_drifter(unsigned index)
{
    return byte_at(CUTSCENE_5C, DRIFTERS_5C + index);
}
