/*
 * gauge.c: the boss gauge and its flash (the record's object/stage_gauge.c and stage_boss_flash.c).
 *
 * The gauge is a value (g.boss_gauge_shown) drawn as a bar of tile words: each point is one cell, found from the value, with
 * bits set in its word while it counts and cleared when it goes. The value steps one a frame towards a target (the
 * health of object 16), and the object in slot 85 (the gauge's) walks left. When the boss is done (its life timer in
 * the gauge object is not zero) the gauge flashes instead: four cells' words masked with random bits each frame while
 * the object falls, until it is off the screen.
 */
#include "audio/audio.h"
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "math/math.h"
#include "object/object.h"
#include "system/state.h"
#include "video/video.h"

#define GAUGE_OBJECT 85
/* The gauge object's own state: the boss's life timer (not zero once the boss is done), and the flash's step. */
typedef OBJECT_OWN_VIEW {
    uint8_t life_timer;
    uint8_t unused;
    uint8_t flash_step;
} GaugeOwn;
OBJECT_OWN_FITS(GaugeOwn);
#define GAUGE_LIFE_TIMER(o) (OBJECT_OWN(GaugeOwn, o)->life_timer)
#define FLASH_STEP(o) (OBJECT_OWN(GaugeOwn, o)->flash_step)
#define TARGET_OBJECT 16
#define ROW 2                           /* the stage object row the gauge's object is spawned from */
#define BAR_FULL 0x5E                   /* a cell counts down from here by the value */
#define SECOND_HALF_FROM 0x3F           /* values from here lie in the bar's second half */
#define SECOND_HALF_WORDS 0x01C0u       /* the second half's cells lie this many words on (LDA #$C0, STA $08, INC $09: $01C0) */
#define BAR_FIRST_WORD 0x7D40u          /* the first cell's video memory word */
#define BAR_ROW_WORDS 0x0080u           /* the words from one row of cells to the next (the cell's high nibble, three shifts) */
#define TILE_WORDS 16u
#define BIT_UP 0x00F0u                  /* the bits a point sets in its word, and the mask that clears them */
#define MASK_DOWN 0xFF0Fu
#define OBJECT_X_STOP 0xD8              /* the gauge's object stops walking left here */
#define FLAG_GAUGE 0x04                 /* g.stage_flags: the gauge runs */
#define FLASH_CELLS_PER_FRAME 4
#define FLASH_WORDS 0x40                /* the words of a cell the flash masks */
#define FLASH_FALL 0x0C                 /* added to the object's fall each frame */

/*
 * @routine 024E:4C4 SetGaugeAddressB
 * @routine 05BE:4C4 SetGaugeAddress
 * WHAT IT DOES: The tile word of the gauge's cell for its value; false when the value is zero.
 * HOW: $5E less the value is the cell number; its low nibble is the word along and its high nibble the row ($80 words), from
 * video memory word $7D40; the second half of the bar (values from $3F) is $01C0 words on.
 */
static bool gauge_word(TileWord *at)
{
    uint8_t value = g.boss_gauge_shown;
    uint8_t cell = (uint8_t)(BAR_FULL - value);
    unsigned address;

    if (value == 0)
        return false;
    address = BAR_FIRST_WORD + (cell & 0x0Fu) + (unsigned)(cell >> 4) * BAR_ROW_WORDS;
    if (value >= SECOND_HALF_FROM)
        address += SECOND_HALF_WORDS;
    at->tile = address / TILE_WORDS;
    at->word = address % TILE_WORDS;
    return true;
}

/* The gauge's cell for its value: its bits set (ORed) or cleared (ANDed). */
static void gauge_cell(uint16_t set_bits, uint16_t keep_mask)
{
    TileWord at;
    uint16_t word;

    if (!gauge_word(&at))
        return;
    word = (uint16_t)((tile_word(at.tile, at.word) | set_bits) & keep_mask);
    tile_words_put(at.tile, at.word, &word, 1);
}

/*
 * @routine 024E:4B7 GaugeStepUpB
 * @routine 05BE:4B7 GaugeStepUp
 * WHAT IT DOES: Grows the gauge one: its value up by one, its cell found, and its bits set.
 */
static void gauge_step_up(void)
{
    g.boss_gauge_shown++;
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
        if (g.boss_gauge_shown == 0)
            GAUGE_LIFE_TIMER(&g.objects[GAUGE_OBJECT]) = target;
        return;
    }
    if (target == g.boss_gauge_shown)
        return;
    if (target > g.boss_gauge_shown) {
        gauge_step_up();
        return;
    }
    gauge_cell(0, MASK_DOWN);
    g.boss_gauge_shown--;
}

/*
 * @routine 024E:564 BossFlashMaskCell
 * @routine 12CE:564 BossFlashMaskCell12CE
 * WHAT IT DOES: Masks one cell, $40 words, with random bits and a pattern by the flash's step: each word is
 * ANDed with a byte made of the next random number, two of the generator's bytes and the pattern, in both its halves.
 */
static void boss_flash_mask_cell(TileWord cell)
{
    unsigned step = FLASH_STEP(&g.objects[GAUGE_OBJECT]) & 7;

    for (unsigned i = 0; i < FLASH_WORDS; i++) {
        uint8_t random = next_random(&g.random);
        uint8_t mask = (uint8_t)(random | (uint8_t)(g.random >> 16) | (uint8_t)(g.random >> 8) | hud_boss_flash_mask(step));
        uint16_t word = (uint16_t)(tile_word(cell.tile, cell.word + i) & (mask | mask << 8));

        tile_words_put(cell.tile, cell.word + i, &word, 1);
    }
}

/*
 * @routine 024E:525 BossGaugeFlash
 * WHAT IT DOES: A frame of the boss gauge's flash: masks four cells, counts the flash's step, makes the object in slot 85
 * fall faster and move, and at the bottom hides it and clears bit 2 of g.stage_flags.
 * HOW: The cells are the table's, from the wave counter's bit 0 on, two at a time below 8.
 */
static void boss_gauge_flash(void)
{
    Object *gauge = &g.objects[GAUGE_OBJECT];

    for (unsigned cell = g.wave_counter & 1; cell < 2 * FLASH_CELLS_PER_FRAME; cell += 2)
        boss_flash_mask_cell(hud_boss_flash_cell(cell));
    FLASH_STEP(gauge)++;
    gauge->vy = (int16_t)((uint16_t)gauge->vy + FLASH_FALL);
    object_apply_velocity(GAUGE_OBJECT);
    if (object_y_screen(gauge) == 0)
        return;
    gauge->frame = 0;
    g.stage_flags &= (uint8_t)~FLAG_GAUGE;
}

/*
 * @routine 024E:483 GaugeTimerCheckB
 * @routine 12CE:483 GaugeCheckAndStep12CE
 * WHAT IT DOES: While the gauge object's life timer is zero, the gauge steps; else the flash.
 */
static void gauge_timer_check(void)
{
    if (GAUGE_LIFE_TIMER(&g.objects[GAUGE_OBJECT]) == 0)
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
    g.boss_gauge_shown = 0;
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

    if (gauge->frame == 0) {
        gauge_object_spawn();
        if (gauge->frame == 0)
            return WAIT_DONE;
    }
    /* slot $55 is filled only by spawn rows 2 (the gauge) and 4 (an anchor), both emptying it: its X screen and fraction are 0,
       its X speed 0, and nothing else writes its X; the X is a pixel of 0 to $FF, one down with the original's wrap */
    if (object_px_x(gauge) != OBJECT_X_STOP)
        gauge->x = (uint32_t)(uint8_t)(object_px_x(gauge) - 1u) << 8;
    gauge_timer_check();
    return WAIT_DONE;
}
