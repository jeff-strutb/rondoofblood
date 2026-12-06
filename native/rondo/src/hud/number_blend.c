/*
 * number_blend.c: the numbers on the stage's screen, a row of tiles at a time (the record's stage_tile_rows.c,
 * stage_blend_steps.c, stage_blend_long.c and stock_display.c's BlendStockRows).
 *
 * A digit is a row of five values, one for each of its five pixel rows (hud_tables.h). They go into the pattern words of
 * the HUD's sprite cells, five words from the VRAM address the stage's tile step names: step 0 and 1 the stock, 2 to 6
 * the score, 8 to 10 the hearts. An even step packs each value into a word's bits 2 to 9; an odd one into the top six
 * bits of its words and the low two of the next step's (the original wrote the words through the video controller's
 * data port, byte by byte, reading each word and writing it back; here each is read and written whole).
 * While the score changes its blend slides the old digit's row into the new one's: each frame the window of the five
 * values moves one further along the old row then the new.
 */
#include <stdbool.h>

#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "video/video.h"

#define BLEND_NONE 5                    /* the step at which the blend has finished: the new row alone */
#define BLEND_STEPS 6                   /* the score blend ends after this many steps */
#define NIBBLE 0x0F
#define SUB_MODE_STOCK 1                /* the sub-mode in which a changed stock asks for a pause */
#define SUB_MODE_TALLY 6
#define STOCK_PAUSE_FRAMES 0xC0
#define STOCK_STEP 0                    /* the tile steps of the stock (a pair), the score added (3 and 5) */
#define SCORE_ADD_LOW_STEP 3
#define SCORE_ADD_HIGH_STEP 5
#define SCORE_LOW_STEP 1                /* the score's three bytes' blends begin at these steps */
#define SCORE_MID_STEP 3
#define SCORE_HIGH_STEP 5
#define OTHER_ROW 5                     /* the second row the original gave a blend that needs none */

/* Which of the five entries of a blend's rows tile entry `y` takes: while a blend runs and is not at its end, the window
   of the old row followed by the new, moved BLEND_STEP along; else the new row's. */
static uint8_t row_entry(unsigned y, unsigned row_a, unsigned row_b)
{
    unsigned step = BLEND_STEP;

    if (step != BLEND_NONE && BLEND_RUNNING != 0) {
        unsigned k = step + y;

        return k < TILE_ROW_ENTRIES ? hud_tile_row_value(row_b, k) : hud_tile_row_value(row_a, k - TILE_ROW_ENTRIES);
    }
    return hud_tile_row_value(row_a, y);
}

/* One kind of write of a tile value into a map word (the three ways the original packed it): kind 1 into the word's
   bits 2 to 9 (the low byte's high six bits over its low nibble, the high byte's low two), kind 2 into the high byte's
   high six bits, kind 3 into the low byte's low two. */
static uint16_t pack_value(uint16_t word, uint8_t value, int kind)
{
    uint8_t low = (uint8_t)word;
    uint8_t high = (uint8_t)(word >> 8);

    if (kind == 1) {
        low = (uint8_t)((low & 0x0F) | (uint8_t)(value << 2));
        high = (uint8_t)((high & 0xFC) | (value >> 6));
    } else if (kind == 2) {
        high = (uint8_t)((high & 0x0F) | (uint8_t)(value << 2));
    } else {
        low = (uint8_t)((low & 0xFC) | (value >> 6));
    }
    return (uint16_t)(low | high << 8);
}

/* The five values of the step's row packed into the five pattern words from the step's word, one word each (SetVramAddresses
   points the read and the write address at the same word, and each entry's read and write moves both on by one). */
static void write_entries(TileWord from, int kind, unsigned row_a, unsigned row_b)
{
    for (unsigned y = 0; y < TILE_ROW_ENTRIES; y++) {
        unsigned word_at = from.word + y;
        uint16_t word = pack_value(tile_word(from.tile, word_at), row_entry(y, row_a, row_b), kind);

        tile_words_put(from.tile, word_at, &word, 1);
    }
}

/*
 * @routine 024E:584 BlendStageTileRows
 * @routine 024E:687 SetStageTileVramAddress
 * @routine 05BE:687 SetStageTileVramAddressLong
 * WHAT IT DOES: Writes five tile values into the map words of one tile step of the stage, taken from one row of the
 * stage's tile rows, or, while a blend runs, from that row and a second one, BLEND_STEP entries along.
 * HOW: An even step packs each value into the words' middle bits (kind 1); an odd one writes the first of its two
 * words (kind 2) and then the next step's (kind 3). The place of each is the stage's table by the step rounded down
 * to even; the places follow one another a word at a time.
 */
void tile_rows_blend(unsigned step, unsigned row_a, unsigned row_b)
{
    if ((step & 1) == 0) {
        write_entries(hud_tile_step_word(step), 1, row_a, row_b);
        return;
    }
    write_entries(hud_tile_step_word(step), 2, row_a, row_b);
    write_entries(hud_tile_step_word(step + 1), 3, row_a, row_b);
}

/*
 * @routine 024F:266 BlendStageRowPair
 * WHAT IT DOES: Blends the two rows a byte names: its low nibble's row at the step, its high nibble's at the step
 * after (the second row of the first is `row_b`, of the second 5: only a blend that slides uses one).
 */
static void row_pair_blend(unsigned step, uint8_t value, unsigned row_b)
{
    tile_rows_blend(step, value & NIBBLE, row_b);
    tile_rows_blend(step + 1, value >> 4, OTHER_ROW);
}

/*
 * @routine 024F:236 BlendStageRowChanges
 * WHAT IT DOES: Blends the rows a byte changed: of the two bytes, for each nibble that differs, the new nibble's row
 * is blended in over the old at the step (low nibble) or the step after (high nibble).
 */
static void row_changes_blend(unsigned step, uint8_t new_byte, uint8_t old_byte)
{
    unsigned low_new = new_byte & NIBBLE;
    unsigned low_old = old_byte & NIBBLE;
    unsigned high_new = new_byte >> 4;
    unsigned high_old = old_byte >> 4;

    if (low_new != low_old)
        tile_rows_blend(step, low_new, low_old);
    if (high_new != high_old)
        tile_rows_blend(step + 1, high_new, high_old);
}

/*
 * @routine 024F:19F ClearStageStateBytes
 * WHAT IT DOES: Zeroes four of the stage's state bytes, the ones a stage restart or its opening sequence starts the
 * score's blend from: the score shown and the blend's step.
 */
void stage_score_state_clear(void)
{
    SHOWN_SCORE = 0;
    BLEND_STEP = 0;
}

/*
 * @routine 024F:151 BlendStageStockRows
 * @routine 05BF:151 BlendStockRows
 * WHAT IT DOES: Blends the stock number into the stage: with the score blend off, its rows from step 0 (the stock as
 * the byte); with it on, marks the shown stock as done when the game is at sub-mode 1 and the stock changed, by asking
 * for the pause bit and the frames in STOCK_TIMER.
 * HOW: The two copies the record holds (the overlay groups') are this one function. The stage's banks the original
 * mapped around it are not a thing here.
 */
void stock_blend(void)
{
    if (SCORE_BLEND_ON == 0) {
        BLEND_RUNNING = 0;
        SHOWN_STOCK = g.stock;
        row_pair_blend(STOCK_STEP, decimal_pair(g.stock, 0), OTHER_ROW);
        return;
    }
    if (SHOWN_STOCK != g.stock && g.game_sub_mode == SUB_MODE_STOCK) {
        g.paused |= PAUSED_SEQUENCE;
        STOCK_TIMER = STOCK_PAUSE_FRAMES;
    }
}

/*
 * @routine 024F:181 BlendStageScoreAddRows
 * @routine 05BF:181 BlendStageRowsOfPlayer
 * WHAT IT DOES: Blends the two bytes of the score being added into the stage (steps 3 and 5), when the score blend is
 * off.
 */
void score_add_blend(void)
{
    if (SCORE_BLEND_ON != 0)
        return;
    BLEND_RUNNING = 0;
    row_pair_blend(SCORE_ADD_LOW_STEP, decimal_pair(g.score_add, 0), OTHER_ROW);       /* the digits are made where they are shown */
    row_pair_blend(SCORE_ADD_HIGH_STEP, decimal_pair(g.score_add, 1), OTHER_ROW);
}

/*
 * @routine 024F:1AC BlendStageScoreRows
 * @routine 05BF:1AC BlendStageScoreRowsLong
 * WHAT IT DOES: Steps the score blend: with one running, blends the three score bytes' rows against the ones shown
 * until six steps are made, when the shown bytes become the score's. Starts the step counter at 5 when the game is at
 * sub-mode 6 or paused with bit 1; when the shown bytes already equal the score, nothing blends.
 * HOW: With the step counter at 0 the shown bytes are compared with the score first: if the low or the middle byte
 * differs the blend goes on at once; if only the high one does, the counter is stepped once more and the score kept.
 * Each of the score's bytes then blends from its shown byte (BlendStageRowChanges at steps 1, 3 and 5).
 */
void score_blend(void)
{
    if (SCORE_BLEND_ON == 0)
        return;
    BLEND_RUNNING = SCORE_BLEND_ON;
    if (BLEND_STEP == 0) {
        bool low_or_mid_differs;

        if (g.game_sub_mode == SUB_MODE_TALLY || (g.paused & PAUSED_SEQUENCE) != 0)
            BLEND_STEP = BLEND_NONE;
        /* the low and middle pairs of digits are the number below 10000 */
        low_or_mid_differs = SHOWN_SCORE % 10000u != g.score % 10000u;
        if (!low_or_mid_differs) {
            if (SHOWN_SCORE == g.score)
                return;
            BLEND_STEP++;
            SCORE_COPY = g.score;
        }
    }
    row_changes_blend(SCORE_LOW_STEP, decimal_pair(g.score, 0), decimal_pair(SHOWN_SCORE, 0));
    row_changes_blend(SCORE_MID_STEP, decimal_pair(g.score, 1), decimal_pair(SHOWN_SCORE, 1));
    row_changes_blend(SCORE_HIGH_STEP, decimal_pair(g.score, 2), decimal_pair(SHOWN_SCORE, 2));
    if (++BLEND_STEP == BLEND_STEPS) {
        BLEND_STEP = 0;
        SHOWN_SCORE = g.score;
    }
}

void hud_shown_stock_set(uint8_t stock)
{
    SHOWN_STOCK = stock;
}
