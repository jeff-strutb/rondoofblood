/*
 * camera_tables.c: the readers of the stage's camera tables (camera_tables.h), over the tables as the game holds them
 * (camera_data.h, written by tools/tablegen for each stage the game runs). They are those of the stage the game holds: g.stage's
 * index and secret bit, as StageLoad takes them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/camera_data.h"
#include "data/camera_tables.h"
#include "data/video_tables.h"
#include "system/stage.h"
#include "system/state.h"

#define OFFSETS 2u                      /* the scroll offset words */

static const CameraStage *camera(void)
{
    unsigned stage = g.stage & STAGE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;

    for (unsigned i = 0; i < CAMERA_STAGES; i++)
        if (camera_stages[i].stage == stage && camera_stages[i].secret == secret)
            return &camera_stages[i];
    fprintf(stderr, "rondo: the camera has no tables for stage %u%s\n", stage, secret ? " (secret)" : "");
    exit(1);
}

uint16_t camera_scroll_offset(unsigned index)
{
    if (index >= OFFSETS) {
        fprintf(stderr, "rondo: the camera has no scroll offset %u\n", index);
        exit(1);
    }
    return camera()->offsets[index];
}

uint8_t camera_effect_blocks(unsigned effect)
{
    if (effect >= CAMERA_EFFECTS) {
        fprintf(stderr, "rondo: the camera has no effect blocks for effect %u\n", effect);
        exit(1);
    }
    return camera()->effect_blocks[effect];
}

/*
 * @routine 0256:00F SelectBlockTablesA
 * @routine 0516:00F SelectBlockTablesB
 * @routine 05C6:00F SelectBlockTablesC
 * @routine 0726:00F SelectBlockTablesD
 * @routine 07D6:00F SelectBlockTablesE
 * @routine 0936:00F SelectBlockTablesF
 * @routine 0A96:00F SelectBlockTablesG
 * @routine 0BF6:00F SelectBlockTablesH
 * @routine 0D56:00F SelectBlockTablesI
 * @routine 0EB6:00F SelectBlockTablesJ
 * @routine 1016:00F SelectBlockTablesK
 * @routine 10C6:39F SelectBlockTablesL
 * @routine 1176:00F SelectBlockTablesM
 * @routine 12D6:398 SelectBlockTablesN
 * @routine 1616:00F SelectBlockTablesO
 * @routine 18D6:00F SelectBlockTablesP
 * WHAT IT DOES: The block tables of a map: the stage's (each copy of the routine differs only in its tables' places).
 */
CameraBlockSet camera_block_set(uint8_t map)
{
    const CameraStage *c = camera();

    if (map >= c->block_set_count) {
        fprintf(stderr, "rondo: the camera's block set %u of the stage is past its %u\n", map, c->block_set_count);
        exit(1);
    }
    return c->block_sets[map];
}

void camera_block_entries(uint8_t block, unsigned bit, npce_map_entry entries[CAMERA_BLOCK_WORDS])
{
    const CameraStage *c = camera();

    if (bit >= CAMERA_BANKS) {
        fprintf(stderr, "rondo: the camera has no block graphics bank %u\n", bit);
        exit(1);
    }
    memcpy(entries, c->banks[bit]->block[block], CAMERA_BLOCK_WORDS * sizeof entries[0]);
}
