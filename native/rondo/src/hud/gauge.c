/*
 * gauge.c: the boss gauge and its flash (the record's object/stage_gauge.c and stage_boss_flash.c).
 *
 * The gauge is a value (g.field_2742) drawn as a bar of map words: each point is one cell, found from the value, with
 * bits set in its word while it counts and cleared when it goes. The value steps one a frame towards a target (the
 * health of object 16), and the object in slot 85 (the gauge's) walks left. When the boss is done (its life timer,
 * slot 85's work_d, is not zero) the gauge flashes instead: four cells' words masked with random bits each frame while
 * the object falls, until it is off the screen.
 */
#include "audio/audio.h"
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "math/math.h"
#include "system/state.h"
#include "video/video.h"

#define GAUGE_OBJECT 85
#define TARGET_OBJECT 16
#define ROW 2                           /* the stage object row the gauge's object is spawned from */
#define BAR_FULL 0x5E                   /* a cell counts down from here by the value */
#define SECOND_HALF_FROM 0x3F           /* values from here lie in the bar's second half */
#define SECOND_HALF_WORDS 0xC0
#define BAR_FIRST_WORD 0x7D40u          /* the first cell's word */
#define BAR_ROW_WORDS 0x80u             /* the words from one row of cells to the next */
#define BIT_UP 0x00F0u                  /* the bits a point sets in its word, and the mask that clears them */
#define MASK_DOWN 0xFF0Fu
#define OBJECT_X_STOP 0xD8              /* the gauge's object stops walking left here */
#define FLAG_GAUGE 0x04                 /* g.stage_flags_8e: the gauge runs */
#define FLASH_CELLS_PER_FRAME 4
#define FLASH_WORDS 0x40                /* the words of a cell the flash masks */
#define FLASH_FALL 0x0C                 /* added to the object's fall each frame */

/*
 * @routine 024E:4C4 SetGaugeAddressB
 * @routine 05BE:4C4 SetGaugeAddress
 * WHAT IT DOES: The map word of the gauge's cell for its value; none (0) when the value is zero.
 * HOW: $5E less the value is the cell number; its low nibble is the word along and its high nibble the row of $80
 * words, from $7D40, and the second half of the bar is $C0 words on.
 */
static uint16_t gauge_word(void)
{
    uint8_t value = g.field_2742;
    uint8_t cell = (uint8_t)(BAR_FULL - value);
    uint16_t word;

    if (value == 0)
        return 0;
    word = (uint16_t)(BAR_FIRST_WORD + (cell >> 4) * BAR_ROW_WORDS + (cell & 0x0F));
    if (value >= SECOND_HALF_FROM)
        word = (uint16_t)(word + SECOND_HALF_WORDS);
    return word;
}

/* The gauge's cell for its value: its bits set (ORed) or cleared (ANDed). */
static void gauge_cell(uint16_t set_bits, uint16_t keep_mask)
{
    uint16_t at = gauge_word();
    uint16_t word;

    if (at == 0)
        return;
    word = (uint16_t)((vram_read(at) | set_bits) & keep_mask);
    vram_write(at, &word, 1);
}

/*
 * @routine 024E:4B7 GaugeStepUpB
 * @routine 05BE:4B7 GaugeStepUp
 * WHAT IT DOES: Grows the gauge one: its value up by one, its cell found, and its bits set.
 */
static void gauge_step_up(void)
{
    g.field_2742++;
    gauge_cell(BIT_UP, 0xFFFF);
}

/*
 * @routine 024E:48B GaugeStepB
 * @routine 05BE:48B GaugeStep
 * WHAT IT DOES: Moves the gauge one step towards its target (object 16's health): up when the target is above the value,
 * down when below, nothing when equal. A negative target is held aside while the timer check runs, and put back; if the
 * value is then zero it becomes the object's life timer (untraced in the record).
 */
static void gauge_timer_check(void);

static void gauge_step(void)
{
    uint8_t target = g.objects[TARGET_OBJECT].health;

    if (target & 0x80) {
        g.objects[TARGET_OBJECT].health = 0;
        gauge_timer_check();
        g.objects[TARGET_OBJECT].health = target;
        if (g.field_2742 == 0)
            g.objects[GAUGE_OBJECT].work_d = target;
        return;
    }
    if (target == g.field_2742)
        return;
    if (target > g.field_2742) {
        gauge_step_up();
        return;
    }
    gauge_cell(0, MASK_DOWN);
    g.field_2742--;
}

/*
 * @routine 024E:564 BossFlashMaskCell
 * WHAT IT DOES: Masks one cell of the map, $40 words, with random bits and a pattern by the flash's step: each word is
 * ANDed with a byte made of the next random number, two of the generator's bytes and the pattern, in both its halves.
 */
static void boss_flash_mask_cell(uint16_t cell)
{
    unsigned step = g.objects[GAUGE_OBJECT].work_f & 7;

    for (unsigned i = 0; i < FLASH_WORDS; i++) {
        uint8_t random = next_random(g.random);
        uint8_t mask = (uint8_t)(random | g.random[2] | g.random[1] | hud_boss_flash_mask(step));
        uint16_t word = (uint16_t)(vram_read((uint16_t)(cell + i)) & (mask | mask << 8));

        vram_write((uint16_t)(cell + i), &word, 1);
    }
}

/*
 * @routine 024E:525 BossGaugeFlash
 * WHAT IT DOES: A frame of the boss gauge's flash: masks four cells, counts the flash's step, makes the object in slot 85
 * fall faster and move, and at the bottom hides it and clears bit 2 of g.stage_flags_8e.
 * HOW: The cells are the table's, from the wave counter's bit 0 on, two at a time below 8.
 */
static void boss_gauge_flash(void)
{
    Object *gauge = &g.objects[GAUGE_OBJECT];
    unsigned sum;

    for (unsigned cell = g.wave_counter & 1; cell < 2 * FLASH_CELLS_PER_FRAME; cell += 2)
        boss_flash_mask_cell(hud_boss_flash_cell(cell));
    gauge->work_f++;
    sum = gauge->vy_lo + FLASH_FALL;
    gauge->vy_lo = (uint8_t)sum;
    if (sum > 0xFF)
        gauge->vy_hi++;
    object_apply_velocity(GAUGE_OBJECT);
    if (gauge->y_hi == 0)
        return;
    gauge->frame = 0;
    g.stage_flags_8e &= (uint8_t)~FLAG_GAUGE;
}

/*
 * @routine 024E:483 GaugeTimerCheckB
 * WHAT IT DOES: While the gauge object's life timer (slot 85's work_d) is zero, the gauge steps; else the flash.
 */
static void gauge_timer_check(void)
{
    if (g.objects[GAUGE_OBJECT].work_d == 0)
        gauge_step();
    else
        boss_gauge_flash();
}

/*
 * @routine 024E:46C RunStageGaugeB
 * @routine 05BE:46C RunStageGauge
 * WHAT IT DOES: The gauge object's frame when it has none: row 2 spawned and the gauge's value cleared, until the object
 * has a frame. (The original spun here until the spawn set it; a spawn that does not is tried again next frame.)
 */
static void gauge_object_spawn(void)
{
    object_spawn_stage_row(ROW);
    g.field_2742 = 0;
}

/*
 * @routine 024E:474 RunStageGaugeFromFrameB
 * @routine 05BE:474 RunStageGaugeFromFrame
 * WHAT IT DOES: The gauge's frame where the stage tick enters it: without the object's frame, it is spawned; else its X
 * one down unless it is $D8, and the timer check: while its life timer is zero the gauge steps, else the flash.
 */
WaitRun stage_gauge_frame(void)
{
    Object *gauge = &g.objects[GAUGE_OBJECT];

    hud_bind();
    if (gauge->frame == 0) {
        gauge_object_spawn();
        if (gauge->frame == 0)
            return WAIT_DONE;
    }
    if (gauge->x_lo != OBJECT_X_STOP)
        gauge->x_lo--;
    gauge_timer_check();
    return WAIT_DONE;
}
