/*
 * stage_ending.c: the stage's ending effect (src/rondo/object/stage_ending.c StepStageEnding, 024E:7C4, and the mask routines of
 * system/stage_vram_mask.c, stage_mask.c): two objects (84 and 85, set up by the second spawn pair) step along tables of speeds and
 * times, and their sprite cells' patterns are faded out with random masks. Run each frame by the stage's frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "math/math.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define OBJECT_X 84
#define OBJECT_Y 85
/* The two objects' own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t step;                       /* the step in the tables of speeds and timers */
    uint8_t timer;                      /* frames left of the step */
    uint8_t blend;                      /* the fade's blend value, taken from the other object's timer */
    uint8_t started;                    /* the first step has run (the track started again) */
} StageEndingOwn;
OBJECT_OWN_FITS(StageEndingOwn);
#define ENDING_STARTED(o) (OBJECT_OWN(StageEndingOwn, o)->started)
#define ENDING_STEP(o) (OBJECT_OWN(StageEndingOwn, o)->step)
#define ENDING_TIMER(o) (OBJECT_OWN(StageEndingOwn, o)->timer)
#define ENDING_BLEND(o) (OBJECT_OWN(StageEndingOwn, o)->blend)
#define LAST_STEP 6
#define STEPS_DONE 7
#define STAGE_NO_TRACK_A STAGE_KEEPS_MUSIC      /* the stages whose mode keeps its own track: 0, $0C and $10 */
#define STAGE_NO_TRACK_B STAGE_BOSS
#define FLAG_DONE 0x01
#define BLEND_KEEP 0x1F
#define FADE_ROWS 0x10
#define FADE_ROW_BYTES 4
#define MASK_CELLS 128
#define MASK_STEPS 8

/*
 * @routine 024F:113 MaskStageRowCopy
 * @routine 024F:12E MaskStageRow
 * WHAT IT DOES: Masks one row of the mask buffer: each of the row's eight cells (the table's offsets from the row's base `x`) takes the
 * cell `from` bytes after it (0 masks it in place), ANDed with `mask`.
 */
static void mask_row(unsigned x, unsigned from, uint8_t mask)
{
    for (int step = MASK_STEPS - 1; step >= 0; step--) {
        unsigned cell = stage_mask_offset((unsigned)step) + x;
        unsigned source = cell + from;

        /* The table's offsets are 0 to $61 (gen/system_data.c mask_offsets), x is at most 2 * 14 (rows is at most 15 here), from at most 2:
           cell is at most $7D and source at most $7F, inside the 128 cells; one outside stops the run */
        if (source >= MASK_CELLS) {
            fprintf(stderr, "rondo: mask_row: cell %u (from %u) is past the %u cells\n", cell, source, (unsigned)MASK_CELLS);
            exit(1);
        }
        g.stage_mask_buffer[cell] = (uint8_t)(g.stage_mask_buffer[source] & mask);
    }
}

/*
 * @routine 024F:0B1 MaskVramRowsRandom
 * @routine 12CF:0B1 MaskVramRowsRandomLong
 * WHAT IT DOES: Fades a sprite cell's pattern out in a random pattern: reads the 64 pattern words from word `at` into the mask buffer
 * (low byte of word i at cell $7F less 2i, high byte below it), masks `rows` rows of it with the random bytes (all of it cleared when
 * `rows` is $10 or more), and writes the words back.
 * HOW: Rows but the last are masked from the cells two on with a mask made of random byte 2 and its high bit set; the last pass
 * masks in place with random byte 2 ORed with random byte 3.
 */
static void mask_vram_rows(TileWord at, unsigned rows)
{
    uint16_t words[MASK_CELLS / 2];

    for (unsigned i = 0; i < MASK_CELLS / 2; i++) {
        uint16_t word = tile_word(at.tile, at.word + i);

        g.stage_mask_buffer[MASK_CELLS - 1 - 2 * i] = (uint8_t)word;
        g.stage_mask_buffer[MASK_CELLS - 2 - 2 * i] = (uint8_t)(word >> 8);
    }
    if (rows >= FADE_ROWS) {
        memset(g.stage_mask_buffer, 0, sizeof g.stage_mask_buffer);
    } else {
        unsigned x = 0;

        for (unsigned y = rows - 1; y != 0; y--, x += 2) {
            uint8_t random = (uint8_t)(g.random >> 16);

            mask_row(x, 2, (uint8_t)(((random >> 1) | 0x80) | (uint8_t)(g.random >> 16)));
        }
        x = 0;
        for (unsigned y = rows; y != 0; y--, x += 2)
            mask_row(x, 0, (uint8_t)((uint8_t)(g.random >> 16) | (uint8_t)(g.random >> 24)));
    }
    for (unsigned i = 0; i < MASK_CELLS / 2; i++)       /* picture data: the pattern words of the sprite cell rebuilt for the engine from its bytes */
        words[i] = (uint16_t)(g.stage_mask_buffer[MASK_CELLS - 1 - 2 * i] | g.stage_mask_buffer[MASK_CELLS - 2 - 2 * i] << 8);
    tile_words_put(at.tile, at.word, words, MASK_CELLS / 2);
}

/*
 * @routine 024E:866 StepStageEndingFade
 * @routine 0A8F:066 MaskVramRowsByLevel0A8F (stage 7's copy, entered by BRA from $9048)
 * WHAT IT DOES: The ending's fade: masks sprite cells' patterns with random bytes, from the row of the fade table the pick names, the
 * VRAM address moving on by the row's step (a cell, $40 words, or two) each.
 * HOW: The pick folded into a row of four bytes of the table (address, columns, step); the random bytes stepped and the mask routine
 * run per column.
 */
static void ending_fade(uint8_t pick)
{
    unsigned a = pick;
    unsigned row, columns, step, rows;
    StageEndingFade fade;
    TileWord at;

    if (a >= 0x20) {
        bool odd;

        a &= BLEND_KEEP;
        odd = (a & 1u) != 0;
        a >>= 1;
        if (odd)
            a += 0x10;
        a += 0x20;
    }
    rows = FADE_ROWS - (a & 0x0Fu);
    row = (a >> 4) & 0x03u;             /* the row's number (the original's offset, four bytes a row): a is at most $3F here (a pick below $20, or at most $0F + $10 + $20): no byte wraps */
    fade = stage_ending_fade(row);
    at = fade.at;
    columns = fade.columns;
    step = fade.step;
    do {
        (void)next_random(&g.random);
        mask_vram_rows(at, rows);
        at.word += step;
        columns = (columns - 1u) & 0xFFu;
    } while (columns != 0);
}

/* An object's velocity on one axis (8.8) from the table's speed: the speed halved, its odd bit the fraction's half. */
static int16_t speed_word(uint8_t speed)
{
    return (int16_t)((unsigned)speed << 7);
}

/*
 * @routine 024E:7C4 StepStageEnding
 * @routine 0A8F:002 StepSlots54And55ThenMask0A8F (the middle of stage 7's copy, from $9002)
 * WHAT IT DOES: One step of a stage's ending: starts the CD track again on the first step unless the stage's mode is one of three, drops
 * two objects along tables of speeds and times (a step each when their timers run out; the last step of the first sets the done flag
 * in g.stage_flags), and on the sixth step of the second draws a fade of random columns.
 * HOW: Two timers count down in slots 84 and 85's step timers; the tables give each step's speed and timer; the fade is the mask routine
 * run with the table row the picked step names.
 */
WaitRun stage_ending_step(void)
{
    Object *x = &g.objects[OBJECT_X];
    Object *y = &g.objects[OBJECT_Y];

    if (ENDING_STARTED(x) == 0) {
        if (!stage_equal(g.stage, STAGE_FIRST) && !stage_equal(g.stage, STAGE_NO_TRACK_A) && !stage_equal(g.stage, STAGE_NO_TRACK_B))
            music_track_again();
        ENDING_STARTED(x)++;
    }
    if (--ENDING_TIMER(y) == 0) {
        ENDING_STEP(y)++;
        if (ENDING_STEP(y) == STEPS_DONE) {
            y->frame = 0;
            g.stage_flags |= FLAG_DONE;
            return WAIT_DONE;
        }
        y->vy = speed_word(stage_ending_speed(ENDING_STEP(y)));
        ENDING_TIMER(y) = stage_ending_timer(ENDING_STEP(y));
    }
    if (ENDING_STEP(y) == LAST_STEP) {
        if (ENDING_TIMER(y) == BLEND_KEEP)
            x->frame = 0;
        ENDING_BLEND(x) = ENDING_TIMER(y);
    }
    object_apply_velocity_y(OBJECT_Y);
    if (--ENDING_TIMER(x) == 0) {
        ENDING_STEP(x)++;
        x->vx = speed_word(stage_ending_speed(ENDING_STEP(x)));
        ENDING_TIMER(x) = stage_ending_timer(ENDING_STEP(x));
    }
    object_apply_velocity_x(OBJECT_X);
    if (ENDING_STEP(x) == LAST_STEP)
        ending_fade(ENDING_BLEND(x));
    return WAIT_DONE;
}
