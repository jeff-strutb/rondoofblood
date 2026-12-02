/*
 * stage_ending.c: the stage's ending effect (src/rondo/object/stage_ending.c StepStageEnding, 024E:7C4, and the mask routines of
 * system/stage_vram_mask.c, stage_mask.c): two objects (84 and 85, set up by the second spawn pair) step along tables of speeds and
 * times, and a fade of random columns is drawn into video memory. Run each frame by the stage's frame.
 */
#include <string.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "math/math.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

/* wanted from the object core: @routine 0045:5F6 ApplyVelocityY, 0045:61B ApplyVelocityX. */
void object_apply_velocity_x(unsigned slot);
void object_apply_velocity_y(unsigned slot);

#define OBJECT_X 84
#define OBJECT_Y 85
#define LAST_STEP 6
#define STEPS_DONE 7
#define STAGE_NO_TRACK_A 0x0C           /* the stages whose mode keeps its own track: 0, $0C and $10 */
#define STAGE_NO_TRACK_B 0x10
#define FLAG_DONE 0x01
#define BLEND_KEEP 0x1F
#define FADE_ROWS 0x10
#define FADE_ROW_BYTES 4
#define MASK_CELLS 128
#define MASK_STEPS 8
#define OVERLAY_FIRST (32u * 1024u)
#define VRAM_MASK 0x7FFFu

/*
 * @routine 024F:113 MaskStageRowCopy
 * @routine 024F:12E MaskStageRow
 * WHAT IT DOES: Masks one row of the mask buffer: each of the row's eight cells (the table's offsets from the row's base `x`) takes the
 * cell `from` bytes after it (0 masks it in place), ANDed with `mask`.
 */
static void mask_row(const uint8_t *overlay, unsigned x, unsigned from, uint8_t mask)
{
    for (int step = MASK_STEPS - 1; step >= 0; step--) {
        unsigned cell = (stage_mask_offset(overlay, (unsigned)step) + x) & 0xFFu;
        unsigned source = cell + from;

        g.stage_mask_buffer[cell % MASK_CELLS] = (uint8_t)((source < MASK_CELLS ? g.stage_mask_buffer[source] : 0) & mask);
    }
}

/*
 * @routine 024F:0B1 MaskVramRowsRandom
 * WHAT IT DOES: Fades part of a video memory region out in a random pattern: reads 64 words from `address` into the mask buffer
 * (low byte of word i at cell $7F less 2i, high byte below it), masks `rows` rows of it with the random bytes (all of it cleared when
 * `rows` is $10 or more), and writes the words back.
 * HOW: Rows but the last are masked from the cells two on with a mask made of random byte 2 and its high bit set; the last pass
 * masks in place with random byte 2 ORed with random byte 3.
 */
static void mask_vram_rows(const uint8_t *overlay, uint16_t address, unsigned rows)
{
    uint16_t words[MASK_CELLS / 2];

    for (unsigned i = 0; i < MASK_CELLS / 2; i++) {
        uint16_t word = vram_read((uint16_t)((address + i) & VRAM_MASK));

        g.stage_mask_buffer[MASK_CELLS - 1 - 2 * i] = (uint8_t)word;
        g.stage_mask_buffer[MASK_CELLS - 2 - 2 * i] = (uint8_t)(word >> 8);
    }
    if (rows >= FADE_ROWS) {
        memset(g.stage_mask_buffer, 0, sizeof g.stage_mask_buffer);
    } else {
        unsigned x = 0;

        for (unsigned y = rows - 1; y != 0; y--, x += 2) {
            uint8_t random = g.random[2];

            mask_row(overlay, x, 2, (uint8_t)(((random >> 1) | 0x80) | g.random[2]));
        }
        x = 0;
        for (unsigned y = rows; y != 0; y--, x += 2)
            mask_row(overlay, x, 0, (uint8_t)(g.random[2] | g.random[3]));
    }
    for (unsigned i = 0; i < MASK_CELLS / 2; i++)
        words[i] = (uint16_t)(g.stage_mask_buffer[MASK_CELLS - 1 - 2 * i] | g.stage_mask_buffer[MASK_CELLS - 2 - 2 * i] << 8);
    vram_write(address & VRAM_MASK, words, MASK_CELLS / 2);
}

/*
 * @routine 024E:866 StepStageEndingFade
 * WHAT IT DOES: The ending's fade: masks columns of video memory rows with random bytes, from the row of the fade table the pick names,
 * the address moving on a column each.
 * HOW: The pick folded into a row of four bytes of the table (address, columns, step); the random bytes stepped and the mask routine
 * run per column.
 */
static void ending_fade(const uint8_t *overlay, uint8_t pick)
{
    unsigned a = pick;
    unsigned row, columns, step, rows;
    uint16_t address;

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
    row = ((a & 0xFFu) >> 2) & 0x0Cu;
    address = (uint16_t)(stage_ending_byte(overlay, ENDING_FADE, row) | stage_ending_byte(overlay, ENDING_FADE, row + 1) << 8);
    columns = stage_ending_byte(overlay, ENDING_FADE, row + 2);
    step = stage_ending_byte(overlay, ENDING_FADE, row + 3);
    do {
        (void)next_random(g.random);
        mask_vram_rows(overlay, address, rows);
        address = (uint16_t)(address + step);
        columns = (columns - 1u) & 0xFFu;
    } while (columns != 0);
}

/* An object's velocity on one axis from the table's speed `y`: the speed halved, its odd bit the fraction's half. */
static void set_speed(uint8_t *high, uint8_t *low, uint8_t speed)
{
    *high = (uint8_t)(speed >> 1);
    *low = (uint8_t)((speed & 1u) ? 0x80 : 0);
}

/*
 * @routine 024E:7C4 StepStageEnding
 * WHAT IT DOES: One step of a stage's ending: starts the CD track again on the first step unless the stage's mode is one of three, drops
 * two objects along tables of speeds and times (a step each when their timers run out; the last step of the first sets the done flag
 * in g.stage_flags_8e), and on the sixth step of the second draws a fade of random columns.
 * HOW: Two timers count down in slots 84 and 85's work_e; the tables give each step's speed and timer; the fade is the mask routine
 * run with the table row the picked step names.
 */
WaitRun stage_ending_step(void)
{
    const uint8_t *overlay = stage_at(OVERLAY_FIRST);
    Object *x = &g.objects[OBJECT_X];
    Object *y = &g.objects[OBJECT_Y];

    if (!overlay)
        return WAIT_DONE;
    if (x->work_g == 0) {
        if (g.stage != 0 && g.stage != STAGE_NO_TRACK_A && g.stage != STAGE_NO_TRACK_B)
            music_track_again();
        x->work_g++;
    }
    if (--y->work_e == 0) {
        y->work_d++;
        if (y->work_d == STEPS_DONE) {
            y->frame = 0;
            g.stage_flags_8e |= FLAG_DONE;
            return WAIT_DONE;
        }
        set_speed(&y->vy_hi, &y->vy_lo, stage_ending_byte(overlay, ENDING_SPEEDS, y->work_d));
        y->work_e = stage_ending_byte(overlay, ENDING_TIMERS, y->work_d);
    }
    if (y->work_d == LAST_STEP) {
        if (y->work_e == BLEND_KEEP)
            x->frame = 0;
        x->work_f = y->work_e;
    }
    object_apply_velocity_y(OBJECT_Y);
    if (--x->work_e == 0) {
        x->work_d++;
        set_speed(&x->vx_hi, &x->vx_lo, stage_ending_byte(overlay, ENDING_SPEEDS, x->work_d));
        x->work_e = stage_ending_byte(overlay, ENDING_TIMERS, x->work_d);
    }
    object_apply_velocity_x(OBJECT_X);
    if (x->work_d == LAST_STEP)
        ending_fade(overlay, x->work_f);
    return WAIT_DONE;
}
