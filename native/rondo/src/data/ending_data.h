/*
 * ending_data.h: the ending's overlay's tables as the game holds them: the schema of gen/ending_data.c, which
 * tools/tablegen/gen_ending.c writes from the disc. data/ending_tables.c reads them for the rest of the game (ending_tables.h
 * says what each is). An array's length is every index its reader can give, the reasons being in gen_ending.c.
 */
#ifndef RONDO_ENDING_DATA_H
#define RONDO_ENDING_DATA_H

#include <stdint.h>

#include "data/cutscene_tables.h"
#include "data/effect_lists.h"
#include "data/frame_list.h"
#include "data/vram_list.h"

#define ENDING_CREDIT_STATES 10         /* the credit object's states 0 to 9 */
#define ENDING_FALLING_PIECES 5         /* objects 0 to 4 */
#define ENDING_PIECE_FIRST 0x10         /* the scattered pieces are the objects $10 to $2E */
#define ENDING_PIECES 31
#define ENDING_FLY_ARGUMENTS 5          /* the start arguments the script gives a fly-off: 0 to 4 */
#define ENDING_EFFECT_LISTS 128         /* a list number below $80 */

typedef struct EndingData {
    const CutsceneStep *script;
    FrameList lists[128];               /* by the number's low seven bits; only the lists the ending plays */
    uint8_t credit_scroll_x[ENDING_CREDIT_STATES];
    uint8_t credit_scroll_y[ENDING_CREDIT_STATES];
    int16_t piece_speeds[ENDING_FALLING_PIECES];   /* 8.8 */
    uint8_t piece_attributes[2];
    uint8_t scatter_x[ENDING_PIECES];   /* by the piece's object number less $10 */
    uint8_t scatter_y[ENDING_PIECES];
    int16_t fly_speeds[2][ENDING_FLY_ARGUMENTS];        /* X speed, Y speed (8.8), by start argument */
    /* The palette effects' lists and the video-memory lists, by list number, only those the ending starts (NULL for the others). */
    const EffectPaletteList *effect_lists[ENDING_EFFECT_LISTS];     /* kind 1 */
    const EffectFadeList *fade_lists[ENDING_EFFECT_LISTS];          /* kind 2 */
    VramPieceList vram_lists[ENDING_EFFECT_LISTS];                  /* busy NULL for a list no channel runs */
} EndingData;

extern const EndingData ending_data;

#endif
