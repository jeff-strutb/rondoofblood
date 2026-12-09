/*
 * camera_tables.c: the readers of the stage's camera tables (camera_tables.h), over the tables as the game holds them
 * (camera_data.h, written by tools/tablegen for each stage the game runs). They are those of the stage the game holds: g.stage's
 * index and secret bit, as StageLoad takes them.
 */
#include <string.h>

#include "data/camera_data.h"
#include "data/camera_tables.h"
#include "data/video_tables.h"
#include "system/stage.h"
#include "system/fault.h"
#include "system/state.h"

#define OFFSETS 2u                      /* the scroll offset words */

static const CameraStage *camera(void)
{
    for (unsigned i = 0; i < CAMERA_STAGES; i++)
        if (stage_same_route(camera_stages[i].stage, g.stage))
            return &camera_stages[i];
    fault("camera", "level", g.stage.level, CAMERA_STAGES);
    return &camera_stages[0];
}

uint16_t camera_scroll_offset(unsigned index)
{
    index = fault_index("camera_scroll_offset", "scroll offset", index, OFFSETS);
    return camera()->offsets[index];
}

uint8_t camera_effect_blocks(unsigned effect)
{
    effect = fault_index("camera_effect_blocks", "effect", effect, CAMERA_EFFECTS);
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

    map = (uint8_t)fault_index("camera_block_set", "block set", map, c->block_set_count);
    return c->block_sets[map];
}

void camera_block_entries(uint8_t block, unsigned bit, npce_map_entry entries[CAMERA_BLOCK_WORDS])
{
    const CameraStage *c = camera();

    bit = fault_index("camera_block_entries", "block graphics bank", bit, CAMERA_BANKS);
    memcpy(entries, c->banks[bit]->block[block], CAMERA_BLOCK_WORDS * sizeof entries[0]);
}
