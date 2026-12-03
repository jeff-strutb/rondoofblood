/*
 * tally_tables.c: the tally's tables (tally_tables.h), read from the loaded banks where the original's code read them.
 */
#include "data/data.h"
#include "data/data_internal.h"
#include "data/tally_tables.h"

#define STAGE_OVERLAY_BANK 3u           /* the stage overlay's relative bank, mapped at $8000 */
#define OVERLAY_FIRST 0x8000u
#define TALLY_CELL_SOURCE 0x9613u       /* the board's cells as they start: TallyBoard12CF's copy loop reads $9613,X */
#define STAGE_BANK_FIRST 0x10u          /* MapStageBanks: relative banks $10 and $11 at MPR5 and MPR6 */
#define PICTURE_FIRST 0xA000u
#define PICTURE_END 0xE000u
#define BANK_SIZE 0x2000u

bool tally_present(void)
{
    return stage_overlay_long();
}

uint8_t tally_cell_start(unsigned cell)
{
    return loaded_bank(STAGE_OVERLAY_BANK)[(TALLY_CELL_SOURCE - OVERLAY_FIRST + cell % TALLY_CELLS) % BANK_SIZE];
}

uint8_t tally_picture_byte(uint16_t address)
{
    unsigned place;

    if (address < PICTURE_FIRST || address >= PICTURE_END)
        return 0;
    place = address - PICTURE_FIRST;
    return loaded_bank((uint8_t)(STAGE_BANK_FIRST + place / BANK_SIZE))[place % BANK_SIZE];
}
