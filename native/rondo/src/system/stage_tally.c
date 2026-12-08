/*
 * stage_tally.c: the tally after the boss, sub-mode 6 of a long-build stage overlay (src/rondo/object/stage0c_objects_c.c
 * StageSubModeTally12CF and its steps, the shape of src/rondo/system/stage_c_census.c's 03CD bodies with the 12CF build's
 * places). Every long build (stages $0C and $10 and the secret routes) holds the same bytes from $933F. The board is 62 cells
 * (g.stage_mask_buffer): each a glyph number in its low six bits and a shade in its top two, revealed at random a shade at a
 * time; then the health and the hearts are counted into the score, digit cells redrawn as they fall.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/tally_tables.h"
#include "hud/hud.h"
#include "math/math.h"
#include "object/object.h"
#include "object/object_own.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/reset.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/picture_places.h"
#include "video/video.h"

#define STAGE_LAST STAGE_BOSS           /* zStage $10: its tally only waits and goes back to the title */
#define SOUND_START 0x5D
#define SOUND_START_LAST 0x5E
#define SOUND_COUNT 0x01
#define BOARD_SCRIPT 0x16
#define BOARD_PIECE_FIRST 5u            /* the stage's spawn rows the board shows: 5, 6 and 7 */
#define BOARD_PIECE_LAST 7u
#define HEALTH_FULL 0x5C
#define FULL_MARK_SLOT 0x53u            /* the full-health mark: slot $53's frame, $18 at full health */
#define FULL_MARK_FRAME 0x18
#define KEPT_SLOT 0x55u                 /* the hearts taken in, kept in slot $55's place 0 (BossGaugeEnding) */
#define EVENT_CLEAR 0x04                /* zModeEvents bit 2: ModeStage's clear with the score saved */
#define PAUSED_MENU 0x02
#define SHADE_STEP 0x40u
#define GLYPH_MASK 0x3Fu
#define DIGIT_CELLS 0x0Au               /* cells below this are the first ten columns' 16-word glyphs */
#define CELL_HEALTH_TENS 0x11u
#define CELL_HEALTH_UNITS 0x12u
#define CELL_HEARTS_TENS 0x21u
#define CELL_HEARTS_UNITS 0x22u
#define BLOCK_WORDS (BLOCK_TILES * 16u) /* ClearVramBlocks12CF: a block is 4 tiles, $40 words */
#define ROW_STEP_TILES 4u               /* the next row of a board's four rows: 4 tiles on ($40 words) */
#define GROUP_STEP_TILES 16u            /* the next group of four rows: 16 tiles on ($100 words) */
#define WAIT_REVEAL_END 0x40
#define WAIT_PAUSE 0x40
#define WAIT_COUNT_END 0xC0
#define WAIT_FULL_MARK 0x40
#define WAIT_PRESS_END 0x20
#define WAIT_STOCK_BONUS 0x80

/* Slot $55's place 0, where the board keeps the hearts it counts away (TallyBoard12CF stores, TallyEnd12CF gives them back). */
typedef OBJECT_OWN_VIEW {
    uint8_t hearts_kept;
} TallyKept;
OBJECT_OWN_FITS(TallyKept);

static uint8_t *cells(void)
{
    return g.stage_mask_buffer;
}

/* A cell's shade (its top two bits, 0 to 3) and the step of it up: the original adds $40 and a carry out of the byte (shade 3 + 1) ends it. */
static unsigned cell_shade(uint8_t value)
{
    return value / SHADE_STEP;
}

static bool cell_shade_up(uint8_t *value)
{
    if (cell_shade(*value) == 3u)
        return true;
    *value = (uint8_t)(*value + SHADE_STEP);
    return false;
}

/* @routine 12CF:5B5 TallyWait12CF: while the wait is not 0 it takes one off, and the step ends there for this frame. */
static bool tally_waits(void)
{
    PlayerOwn *p = player_own();

    if (p->tally_wait == 0)
        return false;
    p->tally_wait--;
    return true;
}

/* @routine 12CF:36F TallyNext12CF */
static void tally_next(void)
{
    g.mode_step++;
}

/* A pattern word of the store, and its write back (the words of a tile one after another, on into the next tiles). */
static uint16_t store_word(TileWord at)
{
    return tile_word(at.tile, at.word);
}

static void store_put(TileWord at, uint16_t word)
{
    tile_words_put(at.tile, at.word, &word, 1);
}

/* @routine 12CF:671 ClearVramBlocks12CF: `blocks` blocks of 4 tiles ($40 words) from tile `tile` cleared.
   @routine 12CF:698 SetVramWriteAddress12CF */
static void clear_blocks(unsigned tile, unsigned blocks)
{
    tile_words_fill(tile, 0, 0, blocks * BLOCK_WORDS);
}

/* @routine 152F:40A StageSplitTens152D: tens and units by subtracts of ten.
   @routine 12CF:684 SplitTens12CF */
static void split_tens(uint8_t value, uint8_t *tens, uint8_t *units)
{
    *tens = (uint8_t)(value / 10u);
    *units = (uint8_t)(value % 10u);
}

/* @routine 12CF:3DB TallyDigits12CF: the health and hearts as digit cells, each one more than the digit; a leading zero left out. */
static void tally_digits(void)
{
    uint8_t tens, units;
    uint8_t hearts = g.hearts;

    split_tens(g.player_health, &tens, &units);
    if (tens != 0)
        cells()[CELL_HEALTH_TENS] = (uint8_t)(tens + 1u);
    cells()[CELL_HEALTH_UNITS] = (uint8_t)(units + 1u);
    if ((uint8_t)(hearts / 10u + 1u) != 1u)            /* the digits are made where they are shown */
        cells()[CELL_HEARTS_TENS] = (uint8_t)(hearts / 10u + 1u);
    cells()[CELL_HEARTS_UNITS] = (uint8_t)(hearts % 10u + 1u);
}

/*
 * @routine 12CF:48E TallyCell12CF
 * WHAT IT DOES: Draws cell `index` ($0A up) with value `value`: eight words from rows of eight at word 8 of tile 0x500 (the shade
 * picks the tile, one on per shade), its glyph's eight bytes (the picture at $BF54) going into one byte of each word, the other kept as read.
 */
static void tally_cell(uint8_t index, uint8_t value)
{
    uint8_t cell = (uint8_t)(index - DIGIT_CELLS);
    /* the cell's place: its group of eight (cell / 8) a step of 4, its second four (cell / 4 odd) 32 more, the cell in the four added */
    unsigned place = (cell / 4u % 2u) * 32u + (cell / 8u) * 4u + cell % 4u;
    unsigned row = place / 2u;                                     /* two cells to a row of words: the place's parity picks the byte */
    TileWord at = { TALLY_CELL_TILE + cell_shade(value) + (row % 4u) * ROW_STEP_TILES + (row / 4u) * GROUP_STEP_TILES, TALLY_CELL_WORD };
    unsigned picture = (value - 1u) & GLYPH_MASK;                  /* the glyph of the picture at $BF54, eight bytes each */

    for (unsigned k = 0; k < 8; k++) {
        TileWord here = { at.tile, at.word + k };
        uint16_t word = store_word(here);
        uint8_t glyph = tally_cell_glyph_byte(picture, k);

        /* picture data packed for the engine: the two cells of a place pair each own one byte of the word (eight pattern bytes, high
           byte first for the even place), so the word is built from this cell's byte and the other cell's byte as it stands */
        if (place % 2u == 0)
            word = (uint16_t)((word & 0x00FFu) | glyph << 8);
        else
            word = (uint16_t)((word & 0xFF00u) | glyph);
        store_put(here, word);
    }
}

/* @routine 12CF:5FA TallyDigitCell12CF: cell `index` drawn at every shade from its value up, its value stepped until it carries. */
static void tally_digit_cell(uint8_t index)
{
    for (;;) {
        tally_cell(index, cells()[index]);
        if (cell_shade_up(&cells()[index]))
            return;
    }
}

/* @routine 12CF:5C0 TallyHealth12CF: the health's units cell, and its tens cell from 10 up (below, the tens' place cleared). */
static void tally_health(void)
{
    tally_digits();
    tally_digit_cell(CELL_HEALTH_UNITS);
    if (g.player_health >= 0x0A)
        tally_digit_cell(CELL_HEALTH_TENS);
    else
        clear_blocks(TALLY_HEALTH_TENS_TILE, 1);
}

/* @routine 12CF:5DD TallyHearts12CF: the hearts as the health, the tens from 10 up. */
static void tally_hearts(void)
{
    tally_digits();
    tally_digit_cell(CELL_HEARTS_UNITS);
    if (g.hearts >= 10)
        tally_digit_cell(CELL_HEARTS_TENS);
    else
        clear_blocks(TALLY_HEARTS_TENS_TILE, 1);
}

/* @routine 12CF:35E TallyStart12CF, 12CF:372 TallyStartStage10_12CF */
static void tally_start(void)
{
    if (tally_waits())
        return;
    sound_command_stop();
    if (stage_equal(g.stage, STAGE_LAST)) {
        sound_play(SOUND_START_LAST);
        tally_next();
        player_own()->tally_wait--;
        return;
    }
    sound_play(SOUND_START);
    tally_next();
}

/* @routine 12CF:38B TallyBoard12CF (with TallyDigits12CF run on into), 12CF:380 TallyResetStage10_12CF */
static WaitRun tally_board(void)
{
    static bool resetting;

    if (stage_equal(g.stage, STAGE_LAST)) {
        WaitRun run;

        if (!resetting) {
            if (tally_waits())
                return WAIT_DONE;
            g.mode_events |= EVENT_CLEAR;
            player_own()->tally_wait--;
            resetting = true;
        }
        run = game_reset();             /* the tail jump to ResetGameState */
        if (run == WAIT_ON)
            return run;
        resetting = false;
        return WAIT_DONE;
    }
    script_slot_start(0, 1, BOARD_SCRIPT);
    for (unsigned row = BOARD_PIECE_FIRST; row <= BOARD_PIECE_LAST; row++)
        object_spawn_stage_row(row);
    OBJECT_OWN(TallyKept, &g.objects[KEPT_SLOT])->hearts_kept = g.hearts;
    if (g.player_health == HEALTH_FULL)
        g.objects[FULL_MARK_SLOT].frame = FULL_MARK_FRAME;
    clear_blocks(TALLY_CLEAR_FIRST_TILE, TALLY_CLEAR_FIRST_BLOCKS);
    clear_blocks(TALLY_CLEAR_SECOND_TILE, TALLY_CLEAR_SECOND_BLOCKS);
    clear_blocks(TALLY_DIGIT_TILE, TALLY_CLEAR_DIGITS_BLOCKS);
    for (unsigned i = 0; i < TALLY_CELLS; i++)
        cells()[i] = tally_cell_start(i);
    tally_next();
    tally_digits();
    return WAIT_DONE;
}

/*
 * @routine 12CF:403 TallyReveal12CF
 * WHAT IT DOES: Once every cell is 0, a wait of $40 and the next step. Else a random cell not yet 0 goes up a shade ($40, 0 when it
 * carries) and is drawn: one of the first ten as its 16-word glyph (the picture at $C034) at the rows from tile 0x5D8, the others by
 * TallyCell12CF.
 */
static void tally_reveal(void)
{
    unsigned index;
    uint8_t old;

    for (index = TALLY_CELLS; index-- > 0;)
        if (cells()[index] != 0)
            break;
    if (index == (unsigned)-1) {
        player_own()->tally_wait = WAIT_REVEAL_END;
        tally_next();
        return;
    }
    for (;;) {
        index = next_random(&g.random) & GLYPH_MASK;
        if (index >= TALLY_CELLS)
            continue;
        if (cells()[index] != 0)
            break;
    }
    old = cells()[index];
    if (cell_shade_up(&cells()[index]))
        cells()[index] = 0;
    if (index >= DIGIT_CELLS) {
        tally_cell((uint8_t)index, old);
        return;
    }
    {
        TileWord at = { TALLY_DIGIT_TILE + cell_shade(old) + (index % 4u) * ROW_STEP_TILES + (index / 4u) * GROUP_STEP_TILES, 0 };
        unsigned picture = (old - 1u) & GLYPH_MASK;                /* the glyph of the picture at $C034, 32 bytes each */

        for (unsigned k = 0; k < 16; k++) {
            uint16_t word = tally_digit_glyph_word(picture, k);

            store_put((TileWord){ at.tile, at.word + k }, word);
        }
    }
}

/* @routine 12CF:513 TallyPause12CF */
static void tally_pause(void)
{
    if (tally_waits())
        return;
    player_own()->tally_wait = WAIT_PAUSE;
    tally_next();
}

/*
 * @routine 12CF:51E TallyCount12CF
 * WHAT IT DOES: A point a frame for the health, then (after the wait) $10 for each heart; a carry of the score gives a life, the
 * stock shown with it; the score's rows blended, sound 1 every fourth wave. At the end a wait of $C0 and the end, or with the
 * full-health mark a wait of $40 and the wait for a press.
 */
static void tally_count(void)
{
    uint8_t points;

    if (g.player_health != 0) {
        g.player_health--;
        tally_health();
        points = 1;
    } else {
        if (tally_waits())
            return;
        if (g.hearts == 0) {
            player_own()->tally_wait = WAIT_COUNT_END;
            g.mode_step += 2;
            if (g.objects[FULL_MARK_SLOT].frame != 0) {
                g.mode_step -= 2;
                player_own()->tally_wait = WAIT_FULL_MARK;
            }
            tally_next();
            return;
        }
        g.hearts--;                                         /* SED SBC #1: one less (it is not 0 here) */
        tally_hearts();
        points = 10;
    }
    if (score_add_points(points)) {
        give_extra_life();       /* @routine 12CF:597 StockUpWithSound12CF: the stock one up, held at 99, sound $52 (GiveExtraLife) */
        hud_shown_stock_set(g.stock);
    }
    score_blend();                      /* $91AC BlendStageScoreRowsLong */
    if ((g.wave_counter & 0x03u) == 0)
        sound_play(SOUND_COUNT);
}

/* @routine 12CF:573 TallyWaitPress12CF */
static WaitRun tally_wait_press(void)
{
    WaitRun run;

    if (tally_waits())
        return WAIT_DONE;
    g.paused |= PAUSED_MENU;
    run = stage_paused_step();
    if (run == WAIT_ON)
        return run;
    if ((g.paused & PAUSED_MENU) != 0)
        return WAIT_DONE;
    player_own()->tally_wait = WAIT_PRESS_END;
    tally_next();
    return WAIT_DONE;
}

/* @routine 12CF:587 TallyStockBonus12CF */
static void tally_stock_bonus(void)
{
    if (tally_waits())
        return;
    give_extra_life();       /* @routine 12CF:597 StockUpWithSound12CF: the stock one up, held at 99, sound $52 (GiveExtraLife) */
    stock_blend();
    player_own()->tally_wait = WAIT_STOCK_BONUS;
    tally_next();
}

/* @routine 12CF:5AA TallyEnd12CF: the hearts given back, and zModeDone one up (ModeStage takes the stage's end). */
static void tally_end(void)
{
    if (tally_waits())
        return;
    g.hearts = OBJECT_OWN(TallyKept, &g.objects[KEPT_SLOT])->hearts_kept;
    g.mode_done++;
}

/*
 * @routine 12CF:33F StageSubModeTally12CF
 * WHAT IT DOES: The tally's frame: the wave counter, the stage's frame (StepStageFrame), the scroll and the objects
 * (StepScrollAndRunObjects), then the step g.mode_step names: the start, the board, its reveal, a pause, the count, the wait for a
 * press, the stock bonus, the end.
 * WAITS: where the stage's frame, the objects, the game's reset or the pause screen wait; the frame goes on from that piece.
 */
WaitRun stage_sub_tally(void)
{
    static uint8_t at;
    WaitRun run;

    switch (at) {
    case 0:
        g.wave_counter++;
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        at = 1;
        /* fall through */
    case 1:
        run = stage_scroll_step();
        if (run == WAIT_ON)
            return run;
        at = 2;
        /* fall through */
    case 2:
        run = objects_run();
        if (run == WAIT_ON)
            return run;
        at = 3;
        /* fall through */
    case 3:
        break;
    default:
        fprintf(stderr, "rondo: stage_sub_tally: piece %u, there are 4\n", (unsigned)at);
        exit(1);
    }
    switch (g.mode_step) {
    case 0:
        tally_start();
        break;
    case 1:
        run = tally_board();
        if (run == WAIT_ON)
            return run;
        break;
    case 2:
        tally_reveal();
        break;
    case 3:
        tally_pause();
        break;
    case 4:
        tally_count();
        break;
    case 5:
        run = tally_wait_press();
        if (run == WAIT_ON)
            return run;
        break;
    case 6:
        tally_stock_bonus();
        break;
    case 7:
        tally_end();
        break;
    default:
        /* StageSubModeTally12CFSteps $934E (disc sector 1471 offset 0x34E, and the same in every long build): 8 words, then code (20B5 95A5) */
        fprintf(stderr, "rondo: stage_sub_tally: step %u, the table has 8 entries\n", (unsigned)g.mode_step);
        exit(1);
    }
    at = 0;
    return WAIT_DONE;
}
