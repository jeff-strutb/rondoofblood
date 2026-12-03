/*
 * stage_tally.c: the tally after the boss, sub-mode 6 of a long-build stage overlay (src/rondo/object/stage0c_objects_c.c
 * StageSubModeTally12CF and its steps, the shape of src/rondo/system/stage_c_census.c's 03CD bodies with the 12CF build's
 * places). Every long build (stages $0C and $10 and the secret routes) holds the same bytes from $933F. The board is 62 cells
 * (g.stage_mask_buffer): each a glyph number in its low six bits and a shade in its top two, revealed at random a shade at a
 * time; then the health and the hearts are counted into the score, digit cells redrawn as they fall.
 */
#include <stdbool.h>
#include <stdint.h>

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
#include "video/video.h"

#define STAGE_LAST 0x10u                /* zStage $10: its tally only waits and goes back to the title */
#define SOUND_START 0x5D
#define SOUND_START_LAST 0x5E
#define SOUND_STOCK_UP 0x52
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
#define BLOCK_WORDS 0x40u               /* ClearVramBlocks12CF: a block is $40 words */
#define DIGIT_ROWS 0x5D80u              /* the first ten columns' glyphs: rows from video memory $5D80 */
#define DIGIT_PICTURE 0xC034u           /* their glyphs, 32 bytes each: 16 high bytes, then 16 low bytes */
#define CELL_ROWS 0x5008u               /* the other cells: rows of eight words from $5008 */
#define CELL_PICTURE 0xBF54u            /* their glyphs, 8 bytes each */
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

/* A video memory word, and its write back (the controller's read and write addresses, words one after another). */
static uint16_t vram_word(uint16_t address)
{
    return tile_word(address / 16u, address % 16u);
}

static void vram_put(uint16_t address, uint16_t word)
{
    tile_words_put(address / 16u, address % 16u, &word, 1);
}

/* @routine 12CF:671 ClearVramBlocks12CF: `blocks` blocks of $40 words of video memory from `address` cleared. */
static void clear_blocks(uint16_t address, unsigned blocks)
{
    tile_words_fill(address / 16u, address % 16u, 0, blocks * BLOCK_WORDS);
}

/* @routine 152F:40A StageSplitTens152D: tens and units by subtracts of ten. */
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
    if ((uint8_t)((hearts >> 4) + 1u) != 1u)
        cells()[CELL_HEARTS_TENS] = (uint8_t)((hearts >> 4) + 1u);
    cells()[CELL_HEARTS_UNITS] = (uint8_t)((hearts & 0x0Fu) + 1u);
}

/*
 * @routine 12CF:48E TallyCell12CF
 * WHAT IT DOES: Draws cell `index` ($0A up) with value `value`: eight words from rows of eight at $5008 (the shade picks a row of
 * $10 words), its glyph's eight bytes (the picture at $BF54) going into one byte of each word, the other kept as read.
 */
static void tally_cell(uint8_t index, uint8_t value)
{
    uint8_t cell = (uint8_t)(index - DIGIT_CELLS);
    uint8_t place = (uint8_t)(((cell >> 1) & 0x1Cu) | ((cell & 0x04u) ? 0x20u : 0u) | (cell & 0x03u));
    uint8_t row = (uint8_t)(place >> 1);
    uint16_t address = (uint16_t)(CELL_ROWS + ((value >> 2) & 0x30u) + ((row & 0x03u) << 6) + ((unsigned)(row >> 2) << 8));
    uint16_t picture = (uint16_t)(CELL_PICTURE + (((value - 1u) & GLYPH_MASK) << 3));

    for (unsigned k = 0; k < 8; k++) {
        uint16_t word = vram_word((uint16_t)(address + k));
        uint8_t glyph = tally_picture_byte((uint16_t)(picture + k));

        if ((place & 0x01u) == 0)
            word = (uint16_t)((word & 0x00FFu) | glyph << 8);
        else
            word = (uint16_t)((word & 0xFF00u) | glyph);
        vram_put((uint16_t)(address + k), word);
    }
}

/* @routine 12CF:5FA TallyDigitCell12CF: cell `index` drawn at every shade from its value up, its value stepped until it carries. */
static void tally_digit_cell(uint8_t index)
{
    for (;;) {
        unsigned next;

        tally_cell(index, cells()[index]);
        next = cells()[index] + SHADE_STEP;
        if (next > 0xFFu)
            return;
        cells()[index] = (uint8_t)next;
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
        clear_blocks(0x5440u, 1);
}

/* @routine 12CF:5DD TallyHearts12CF: the hearts as the health, the tens from $10 up (BCD). */
static void tally_hearts(void)
{
    tally_digits();
    tally_digit_cell(CELL_HEARTS_UNITS);
    if (g.hearts >= 0x10)
        tally_digit_cell(CELL_HEARTS_TENS);
    else
        clear_blocks(0x5540u, 1);
}

/* @routine 12CF:597: a life (SED, the stock one up in BCD, $99 at its top) and sound $52. */
static void stock_up_with_sound(void)
{
    uint8_t stock = g.stock;

    if (stock >= 0x99)
        stock = 0x99;
    else if ((stock & 0x0Fu) == 0x09)
        stock = (uint8_t)((stock & 0xF0u) + 0x10u);
    else
        stock = (uint8_t)(stock + 1u);
    g.stock = stock;
    sound_play(SOUND_STOCK_UP);
}

/* @routine 12CF:35E TallyStart12CF, 12CF:372 TallyStartStage10_12CF */
static void tally_start(void)
{
    if (tally_waits())
        return;
    sound_command_stop();
    if (g.stage == STAGE_LAST) {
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

    if (g.stage == STAGE_LAST) {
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
    clear_blocks(0x5000u, 0x0E);
    clear_blocks(0x5400u, 0x0C);
    clear_blocks(0x5D80u, 0x0A);
    for (unsigned i = 0; i < TALLY_CELLS; i++)
        cells()[i] = tally_cell_start(i);
    tally_next();
    tally_digits();
    return WAIT_DONE;
}

/*
 * @routine 12CF:403 TallyReveal12CF
 * WHAT IT DOES: Once every cell is 0, a wait of $40 and the next step. Else a random cell not yet 0 goes up a shade ($40, 0 when it
 * carries) and is drawn: one of the first ten as its 16-word glyph (the picture at $C034) at the rows from $5D80, the others by
 * TallyCell12CF.
 */
static void tally_reveal(void)
{
    unsigned index;
    uint8_t old;
    unsigned sum;

    for (index = TALLY_CELLS; index-- > 0;)
        if (cells()[index] != 0)
            break;
    if (index == (unsigned)-1) {
        player_own()->tally_wait = WAIT_REVEAL_END;
        tally_next();
        return;
    }
    for (;;) {
        index = next_random(g.random) & GLYPH_MASK;
        if (index >= TALLY_CELLS)
            continue;
        if (cells()[index] != 0)
            break;
    }
    old = cells()[index];
    sum = old + SHADE_STEP;
    cells()[index] = sum > 0xFFu ? 0 : (uint8_t)sum;
    if (index >= DIGIT_CELLS) {
        tally_cell((uint8_t)index, old);
        return;
    }
    {
        uint16_t address = (uint16_t)(DIGIT_ROWS + ((old >> 2) & 0x30u) + ((index & 0x03u) << 6) + ((unsigned)(index >> 2) << 8));
        uint16_t picture = (uint16_t)(DIGIT_PICTURE + (((old - 1u) & GLYPH_MASK) << 5));

        for (unsigned k = 0; k < 16; k++) {
            uint16_t word = (uint16_t)(tally_picture_byte((uint16_t)(picture + 0x10u + k))
                                       | tally_picture_byte((uint16_t)(picture + k)) << 8);

            vram_put((uint16_t)(address + k), word);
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
        points = 0x01;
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
        g.hearts = (uint8_t)((g.hearts & 0x0Fu) != 0 ? g.hearts - 1u : g.hearts - 0x07u);   /* SED SBC #1: BCD one less */
        tally_hearts();
        points = 0x10;
    }
    if (score_add_byte(points)) {
        stock_up_with_sound();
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
    stock_up_with_sound();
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
    default:
        break;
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
        break;
    }
    at = 0;
    return WAIT_DONE;
}
