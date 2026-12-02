/*
 * hud_tables.c: the stage's HUD tables, read from the banks the stage's scenes loaded (hud_tables.h).
 *
 * The overlay's tables are at the addresses the original's code read them at, in its overlay window (the bank the
 * stage's code was loaded into); the tile-value rows lie in the stage's second bank, which MapStageBanks mapped at its
 * window while the blends ran (src/rondo/system/stage_setup.c).
 */
#include "data/hud_tables.h"

#define FRAME_TABLE 0x8C19u             /* the frame the stage's frame object shows, by zField93 */
#define WAVE_SCRIPT_TABLE 0x8C3Bu       /* StageScriptByWave: eight script numbers */
#define TILE_STEP_ADDRESSES 0x8E96u     /* StageTileVramAddress: a word for each pair of steps */
#define SEQUENCE_FIRST_SCRIPTS 0x8F64u  /* StepStageSequence: a byte each by half the count */
#define SEQUENCE_SECOND_SCRIPTS 0x8F71u
#define SEQUENCE_FRAMES 0x8F7Eu
#define SEQUENCE_LISTS 0x8F8Bu

#define BOSS_FLASH_CELL_TABLE 0x8D0Du   /* BossFlashAddresses: a word each */
#define BOSS_FLASH_MASK_TABLE 0x8D1Du   /* BossFlashMasks: by the flash's step */

#define WALK_SCROLL_STEPS 0x843Cu       /* WalkScrollStepByRoute */
#define WALK_PLAYER_STEPS 0x843Eu       /* WalkPlayerStepByRoute */
#define WALK_STOP_X 0x8440u             /* WalkStopXByRoute */

#define START_FRAMES 0x8456u            /* the player's frame at a start, by character */
#define SECTION_ORDER 0x9B90u           /* the section record by the step through the stage */

#define STAGE_SECOND_WINDOW 0xC000u     /* where it was mapped */
#define TILE_ROWS 0xC534u               /* StageTileRows: rows of five bytes in that bank */
#define STEP_PAIR_MASK 0xFEu            /* the step's address is by the step rounded down to even */

#define OVERLAY_WINDOW 0x8000u          /* where the stage's overlay was mapped, and how much of it the tables lie in */
#define BANK_WINDOW_BYTES (8u * 1024u)

static const uint8_t *overlay;          /* the stage's overlay bytes from its window's first address */
static const uint8_t *second_bank;      /* the stage's second bank */

void hud_tables_bind(const uint8_t *overlay_window, const uint8_t *second_stage_bank)
{
    overlay = overlay_window;
    second_bank = second_stage_bank;
}

static uint8_t overlay_byte(uint16_t address)
{
    return overlay && address >= OVERLAY_WINDOW && address - OVERLAY_WINDOW < BANK_WINDOW_BYTES
               ? overlay[address - OVERLAY_WINDOW] : 0;
}

uint8_t hud_wave_script(unsigned x)
{
    return overlay_byte((uint16_t)(WAVE_SCRIPT_TABLE + x));
}

uint8_t hud_frame_for_state(uint8_t state)
{
    return overlay_byte((uint16_t)(FRAME_TABLE + state));
}

uint8_t hud_sequence_first_script(unsigned step)
{
    return overlay_byte((uint16_t)(SEQUENCE_FIRST_SCRIPTS + step));
}

uint8_t hud_sequence_second_script(unsigned step)
{
    return overlay_byte((uint16_t)(SEQUENCE_SECOND_SCRIPTS + step));
}

uint8_t hud_sequence_frame(unsigned step)
{
    return overlay_byte((uint16_t)(SEQUENCE_FRAMES + step));
}

uint8_t hud_sequence_list(unsigned step)
{
    return overlay_byte((uint16_t)(SEQUENCE_LISTS + step));
}

uint16_t hud_tile_step_address(unsigned step)
{
    unsigned at = TILE_STEP_ADDRESSES + (step & STEP_PAIR_MASK);

    return (uint16_t)(overlay_byte((uint16_t)at) | overlay_byte((uint16_t)(at + 1)) << 8);
}

uint8_t hud_tile_row_value(unsigned row, unsigned entry)
{
    unsigned at = TILE_ROWS - STAGE_SECOND_WINDOW + row * TILE_ROW_ENTRIES + entry;

    return second_bank && at < BANK_WINDOW_BYTES ? second_bank[at] : 0;
}

uint16_t hud_boss_flash_cell(unsigned index)
{
    unsigned at = BOSS_FLASH_CELL_TABLE + 2 * index;

    return (uint16_t)(overlay_byte((uint16_t)at) | overlay_byte((uint16_t)(at + 1)) << 8);
}

uint8_t hud_boss_flash_mask(unsigned step)
{
    return overlay_byte((uint16_t)(BOSS_FLASH_MASK_TABLE + (step & 7)));
}

uint8_t hud_walk_scroll_step(unsigned route)
{
    return overlay_byte((uint16_t)(WALK_SCROLL_STEPS + route));
}

uint8_t hud_walk_player_step(unsigned route)
{
    return overlay_byte((uint16_t)(WALK_PLAYER_STEPS + route));
}

uint8_t hud_walk_stop_x(unsigned index)
{
    return overlay_byte((uint16_t)(WALK_STOP_X + index));
}

uint8_t hud_start_frame(unsigned character)
{
    return overlay_byte((uint16_t)(START_FRAMES + (character & 1)));
}

uint8_t hud_section_order(unsigned step)
{
    return overlay_byte((uint16_t)(SECTION_ORDER + step));
}
