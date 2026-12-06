/*
 * camera_tables.c: where each stage's camera overlay keeps its tables (camera_tables.h). The only file that knows the places.
 */
#include <stdbool.h>
#include <string.h>

#include "data/camera_tables.h"
#include "data/data_internal.h"
#include "data/video_tables.h"
#include "system/dev_state.h"

#define CAMERA_BANK 7                           /* the camera overlay's bank above the RAM base, run at $A000 */
#define BANK_BASE 0xA000u
#define CAMERA_BYTES 0x2000u
#define BLOCK_BANK 0x0B                         /* the first of the two banks of block graphics, above the RAM base */
#define BLOCK_BYTES 32u                         /* a block's 16 words */
#define BITMAP_BYTES 8u
#define NUMBER_BYTES 64u
#define FIRST_OFFSET_TABLE 0xA780u              /* the first stage's places, which the others keep or move */
#define FIRST_EFFECT_BLOCKS 0xA994u
#define FIRST_BITMAPS 0xAAACu
#define FIRST_NUMBERS 0xA9ECu
#define SELECT_CODE 0x080Fu                     /* SelectBlockTables, from the overlay's start, in the copy that is not moved */
#define IMM_BITMAPS_LOW 14u                     /* its ADC immediates: bitmaps low and high, numbers low and high */
#define IMM_BITMAPS_HIGH 20u
#define IMM_NUMBERS_LOW 36u
#define IMM_NUMBERS_HIGH 42u

typedef struct CameraTables {
    uint16_t offset_table;              /* the scroll plus an offset: low bytes of two words, then their high bytes ($A780 in the first stage's) */
    uint16_t effect_blocks;             /* the second set-up's column blocks by raster effect ($A994) */
    uint16_t bitmaps;                   /* a screen map byte picks 8 bytes here: the bank bit of each of its 64 blocks (SelectBlockTables) */
    uint16_t numbers;                   /* and 64 bytes here: its block numbers */
} CameraTables;

static const uint8_t offset_signature[] = { 0x40, 0xC0, 0x01, 0xFF };                       /* the offsets' first four bytes */
static const uint8_t effect_signature[] = { 0x60, 0x00, 0x00, 0x04, 0x00, 0x06, 0x08, 0x0A }; /* the effect blocks' first eight */

/* Where `signature` first lies in the bank, as an address; 0 when it does not. */
static unsigned find(const uint8_t *bank, const uint8_t *signature, unsigned length)
{
    for (unsigned i = 0; i + length <= CAMERA_BYTES; i++)
        if (memcmp(bank + i, signature, length) == 0)
            return BANK_BASE + i;
    return 0;
}

static CameraTables tables;
STATE_KEEP(tables);
static bool tables_found;
STATE_KEEP(tables_found);

void camera_tables_select(void)
{
    const uint8_t *bank = loaded_bank(CAMERA_BANK);
    CameraTables t = { FIRST_OFFSET_TABLE, FIRST_EFFECT_BLOCKS, FIRST_BITMAPS, FIRST_NUMBERS };
    unsigned offsets = find(bank, offset_signature, sizeof offset_signature);
    unsigned effects = find(bank, effect_signature, sizeof effect_signature);
    unsigned code;

    tables_found = true;
    tables = t;
    if (offsets == 0 || effects == 0)
        return;
    t.offset_table = (uint16_t)offsets;
    t.effect_blocks = (uint16_t)effects;
    code = SELECT_CODE + (offsets - FIRST_OFFSET_TABLE);
    if (code + IMM_NUMBERS_HIGH < CAMERA_BYTES) {
        t.bitmaps = (uint16_t)(bank[code + IMM_BITMAPS_LOW] | bank[code + IMM_BITMAPS_HIGH] << 8);
        t.numbers = (uint16_t)(bank[code + IMM_NUMBERS_LOW] | bank[code + IMM_NUMBERS_HIGH] << 8);
    }
    tables = t;
}

static const CameraTables *cam(void)
{
    if (!tables_found)
        camera_tables_select();
    return &tables;
}

/* A place in the camera overlay's bank by the address the original's code read it at (the next banks follow, as the window's did). */
static const uint8_t *camera_at(unsigned address)
{
    return loaded_bank(CAMERA_BANK) + (address - BANK_BASE);
}

CameraOffset camera_scroll_offset(unsigned index)
{
    const uint8_t *offset = camera_at(cam()->offset_table);
    CameraOffset o = { offset[index], offset[2 + index] };

    return o;
}

uint8_t camera_effect_blocks(unsigned effect)
{
    return camera_at(cam()->effect_blocks)[effect];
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
 * WHAT IT DOES: The block tables of a map, read from the loaded camera overlay (each copy of the routine differs only in its
 * tables' addresses).
 */
CameraBlockSet camera_block_set(uint8_t map)
{
    const uint8_t *bits = camera_at((cam()->bitmaps + 8u * map) & 0xFFFFu);
    const uint8_t *numbers = camera_at((cam()->numbers + 64u * map) & 0xFFFFu);
    CameraBlockSet set;

    memcpy(set.bank_bits, bits, BITMAP_BYTES);
    memcpy(set.numbers, numbers, NUMBER_BYTES);
    return set;
}

void camera_block_entries(uint8_t block, unsigned bit, npce_map_entry entries[CAMERA_BLOCK_WORDS])
{
    const uint8_t *source = loaded_bank((uint8_t)(BLOCK_BANK + bit)) + block * BLOCK_BYTES;

    for (unsigned i = 0; i < CAMERA_BLOCK_WORDS; i++)
        entries[i] = map_entry_from_word((uint16_t)(source[i * 2u] | source[i * 2u + 1u] << 8));
}
