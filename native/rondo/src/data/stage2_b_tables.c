/*
 * stage2_b_tables.c: stage 2's object overlay tables for slice B's kinds (src/rondo/object/stage02_objects_d.c). Each table's place
 * is the address the original's code reads it at, in the stage overlay's address space (data/object_tables.h).
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage2_b_tables.h"

#define RUBBLE_LISTS 0xC38Cu            /* FallingRubble: list addresses by start argument */
#define PUFF_LIST 0xC3F4u               /* RisingPuff */
#define PICTURE_LISTS 0xC4A1u           /* StepListByStartArg: list addresses */
#define FLICKER_SCRIPTS 0xC4B6u         /* FlickerColoursThenDrawWater: sixteen script numbers */
#define DOOR_SCRIPTS 0x9C1Au            /* StartScriptWhenOtherAdvances: a script per stage part and character (the stage overlay's) */
#define WATER_BANK 0x14u                /* the water's tiles, counted from the first RAM bank, which the original mapped at $8000 */
#define RAFT_LIST 0xC64Bu               /* RaftOnWater */
#define RAFT_BOB 0xC7E6u                /* SinkAndThrowOnTouch: Y by bob step */

static const uint8_t *list_at_word(uint16_t table, unsigned offset)
{
    const uint8_t *at = overlay_bytes((uint16_t)(table + offset));

    return overlay_bytes((uint16_t)(at[0] | at[1] << 8));
}

const uint8_t *rubble_list(uint8_t start_arg)
{
    return list_at_word(RUBBLE_LISTS, (uint8_t)(start_arg << 1));
}

const uint8_t *puff_list(void)
{
    return overlay_bytes(PUFF_LIST);
}

const uint8_t *picture_list(uint8_t start_arg)
{
    return list_at_word(PICTURE_LISTS, start_arg);
}

uint8_t flicker_script(unsigned row)
{
    return overlay_bytes(FLICKER_SCRIPTS)[row & 0x0Fu];
}

uint8_t door_script(uint8_t row)
{
    return stage_overlay_byte((uint16_t)(DOOR_SCRIPTS + row));
}

#define WATER_WAVE_PAGE 0x80u           /* the water's tile rows lie from $8000 of their bank, a page to a wave place */
#define WATER_MERGE_PAGE 0x90u          /* and the merged ones from $9000 */

static const uint8_t *water_tiles(uint16_t address)
{
    return object_bank_window(WATER_BANK) + (address & 0x1FFFu);
}

const uint8_t *water_wave_row(uint8_t wave, unsigned row)
{
    return water_tiles((uint16_t)((WATER_WAVE_PAGE + wave) << 8 | (uint8_t)((row & 0x07u) << 5)));
}

const uint8_t *water_merge_row(uint8_t wave)
{
    return water_tiles((uint16_t)(WATER_MERGE_PAGE << 8 | (uint8_t)((wave & 0x03u) << 5)));
}

const uint8_t *raft_list(void)
{
    return overlay_bytes(RAFT_LIST);
}

uint8_t raft_bob_y(uint8_t step)
{
    return overlay_bytes(RAFT_BOB)[step];
}
