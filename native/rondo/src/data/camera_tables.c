/*
 * camera_tables.c: where each stage's camera overlay keeps its tables (camera_tables.h). The only file that knows the places.
 */
#include <string.h>

#include "data/camera_tables.h"

#define BANK_BASE 0xA000u
#define BANK_BYTES 0x2000u
#define FIRST_OFFSET_TABLE 0xA780u              /* the first stage's places, which the others keep or move */
#define FIRST_EFFECT_BLOCKS 0xA994u
#define FIRST_BITMAPS 0xAAACu
#define FIRST_NUMBERS 0xA9ECu
#define SELECT_CODE 0x080Fu                     /* SelectBlockTables, from the overlay's start, in the copy that is not moved */
#define IMM_BITMAPS_LOW 14u                     /* its ADC immediates: bitmaps low and high, numbers low and high */
#define IMM_BITMAPS_HIGH 20u
#define IMM_NUMBERS_LOW 36u
#define IMM_NUMBERS_HIGH 42u

static const uint8_t offset_signature[] = { 0x40, 0xC0, 0x01, 0xFF };                       /* the offsets' first four bytes */
static const uint8_t effect_signature[] = { 0x60, 0x00, 0x00, 0x04, 0x00, 0x06, 0x08, 0x0A }; /* the effect blocks' first eight */

/* Where `signature` first lies in the bank, as an address; 0 when it does not. */
static unsigned find(const uint8_t *bank, const uint8_t *signature, unsigned length)
{
    for (unsigned i = 0; i + length <= BANK_BYTES; i++)
        if (memcmp(bank + i, signature, length) == 0)
            return BANK_BASE + i;
    return 0;
}

CameraTables camera_tables_find(const uint8_t *bank)
{
    CameraTables t = { FIRST_OFFSET_TABLE, FIRST_EFFECT_BLOCKS, FIRST_BITMAPS, FIRST_NUMBERS };
    unsigned offsets = find(bank, offset_signature, sizeof offset_signature);
    unsigned effects = find(bank, effect_signature, sizeof effect_signature);
    unsigned code;

    if (offsets == 0 || effects == 0)
        return t;
    t.offset_table = (uint16_t)offsets;
    t.effect_blocks = (uint16_t)effects;
    code = SELECT_CODE + (offsets - FIRST_OFFSET_TABLE);
    if (code + IMM_NUMBERS_HIGH >= BANK_BYTES)
        return t;
    t.bitmaps = (uint16_t)(bank[code + IMM_BITMAPS_LOW] | bank[code + IMM_BITMAPS_HIGH] << 8);
    t.numbers = (uint16_t)(bank[code + IMM_NUMBERS_LOW] | bank[code + IMM_NUMBERS_HIGH] << 8);
    return t;
}
