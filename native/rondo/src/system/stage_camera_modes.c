/*
 * stage_camera_modes.c: the stage camera's modes beyond the three the player's camera files hold ($0D, $0F, $11: player/player_stage_camera.c)
 * (src/rondo/system/stage_camera.c, sector 0255, the table at $A0E6). Each section names a camera mode; a mode moves the layer entries' scroll
 * by their steps, draws the column or the row of blocks an entry has crossed, and keeps the parallax entries' steps at fractions of entry 0's.
 * The modes that run into one another do so by calls here, as the original ran into them.
 *
 * Y after an advance is the step's sign (its high byte's bit 7), which the column and row checks take as the index of the offset word
 * they draw by (the record's ColumnDue and RowDueAt, Y).
 */
#include <stdint.h>

#include "math/math.h"
#include "system/fault.h"
#include "system/layers.h"
#include "system/state.h"
#include "world/world.h"

#define COLUMN_BIT 0x20
#define PARALLAX_FIRST 1
#define PARALLAX_LAST 6
#define WIDE_X_PAST 0xF8                /* the scroll X from which the scroll Y of the hill modes changes */
#define WAVE_VALUE 0x0C00               /* the water wave's amplitude, and its offset and quarter turn */
#define WAVE_ADD 0x0C
#define WAVE_TURN 0xC0

void stage_camera_mode_other(unsigned mode);

static unsigned sign_of(int16_t step)
{
    return step < 0;
}

/* One byte of an entry's scroll Y set alone (the others stay, the fraction too). */
static void set_scroll_y_in_screen(unsigned entry, uint8_t low)
{
    g.scroll_y[entry] = scroll_with_px_in_screen(g.scroll_y[entry], low);
}

/* The screen byte of an entry's scroll Y pixel set alone (the in-screen byte and the fraction stay): the original's write of y_hi[entry]. */
static void set_scroll_y_screen(unsigned entry, uint8_t screen)
{
    g.scroll_y[entry] = scroll_with_screen(g.scroll_y[entry], screen);
}

/* The scroll Y pixel of an entry set whole (low byte and high byte), its fraction kept. */
static void set_scroll_y_px(unsigned entry, uint16_t pixel)
{
    g.scroll_y[entry] = scroll_with_px(g.scroll_y[entry], pixel);
}

/* @routine 0255:132 ScrollStepXHalf, 0255:131 ScrollStepXHalfOf0, 0255:12F ScrollStepXHalfOf0To1: entry `to`'s step along X half entry `from`'s, its sign kept.
   @routine 0515:12F HalveScrollStepFirstToSecond
   @routine 0515:132 HalveScrollStep
   @routine 07D5:131 HalveScrollStepFromFirst */
static void step_half(unsigned from, unsigned to)
{
    g.step_x[to] = (int16_t)(g.step_x[from] >> 1);
}

/* One parallax entry's step: entry `from`'s plus `add` (CameraParallaxSteps' adds). */
static void step_plus(unsigned from, unsigned to, uint8_t add)
{
    g.step_x[to] = (int16_t)(g.step_x[from] + add);
}

/* Entry `from`'s step less `less`, in entry `to` (CameraMode19's subtracts). */
static void step_less(unsigned from, unsigned to, uint8_t less)
{
    g.step_x[to] = (int16_t)(g.step_x[from] - less);
}

/* Entry `to`'s step the sum of entries a's and b's. */
static void step_sum(unsigned a, unsigned b, unsigned to)
{
    g.step_x[to] = (int16_t)(g.step_x[a] + g.step_x[b]);
}

/*
 * @routine 0255:6DA ScreenMapAtEntry
 * @routine 0515:6DA ScreenMapOfEntry
 * @routine 10C6:26A ScreenMapOfEntryB
 * WHAT IT DOES: Reads the level map's byte for the screen layer entry 0 has reached, and keeps it as the camera's screen byte.
 */
static void keep_screen_byte(void)
{
    g.camera_screen_byte = g.screen_map[g.y_hi_screen[0] & 0x0Fu][g.x_hi_screen[0] & 0x0Fu];
}

/*
 * @routine 0255:784 ColumnDueLeft
 * @routine 0255:797 ColumnDue
 * WHAT IT DOES: Draws the column an entry has crossed, if it has: with `index` 0 when one less than its scroll X and one less than its band's
 * have bit 5 different; else when its scroll X and its band's differ in bit 5.
 */
static void column_due(unsigned entry, unsigned index)
{
    if (index == 0) {
        unsigned band = scroll_px_in_screen(g.band_x[entry]) - 1u;      /* only bit 5 of each is compared, and bit 5 of v - 1 is the */
        unsigned wanted = scroll_px_in_screen(g.scroll_x[entry]) - 1u;  /* same whether the byte wraps at 0 or not */

        if ((wanted ^ band) & COLUMN_BIT)
            draw_block_column(entry, index);
    } else if ((scroll_px_in_screen(g.scroll_x[entry]) ^ scroll_px_in_screen(g.band_x[entry])) & COLUMN_BIT) {
        draw_block_column(entry, index);
    }
    columns_to_margins(entry);
}

/* Entry `entry` advanced along X, and the column it crossed drawn by the step's sign. */
static void advance_and_draw_column(unsigned entry)
{
    scroll_x_advance(entry);
    column_due(entry, sign_of(g.step_x[entry]));
}

/*
 * @routine 0255:6A4 CameraMode00
 * WHAT IT DOES: Camera mode 0: entry 0 moves along X by its step, the map byte of its screen is kept, and the column it crosses is drawn.
 */
static void camera_mode_00(void)
{
    scroll_x_advance(0);
    keep_screen_byte();
    column_due(0, sign_of(g.step_x[0]));
}

/*
 * @routine 0255:69E CameraMode00Set
 * WHAT IT DOES: Sets entry 0's column blocks and scroll Y, then camera mode 0.
 */
static void camera_mode_00_set(uint8_t blocks, uint8_t scroll_y)
{
    g.column_blocks[0] = blocks;
    set_scroll_y_in_screen(0, scroll_y);
    camera_mode_00();
}

/*
 * @routine 0255:685 CameraParallaxAdvance
 * WHAT IT DOES: Moves the parallax entries 1 to 6 along X by their steps.
 */
static void parallax_advance(void)
{
    for (unsigned entry = PARALLAX_FIRST; entry <= PARALLAX_LAST; entry++)
        scroll_x_advance(entry);
}

/*
 * @routine 0255:644 CameraParallaxSteps
 * WHAT IT DOES: Sets the parallax steps from entry 0's: entries 1, 2 and 3 each half the one before, entries 4, 5 and 6 entries 1, 2 and 3 plus $40,
 * $20 and $10; then moves them all.
 */
static void parallax_steps(void)
{
    step_half(0, 1);
    step_plus(1, 4, 0x40);
    step_half(1, 2);
    step_plus(2, 5, 0x20);
    step_half(2, 3);
    step_plus(3, 6, 0x10);
    parallax_advance();
}

/*
 * @routine 0255:636 CameraBandsY
 * WHAT IT DOES: Camera mode 0 run with entry 0's scroll Y set for it, then cleared, entry 0's column blocks 8, and the parallax steps.
 */
static void camera_bands_y(uint8_t scroll_y)
{
    set_scroll_y_in_screen(0, scroll_y);
    camera_mode_00();
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    parallax_steps();
}

/* @routine 0255:631 CameraBandsBlocks: entry 0's column blocks set, then CameraBandsY with scroll Y $60. */
static void camera_bands_blocks(uint8_t blocks)
{
    g.column_blocks[0] = blocks;
    camera_bands_y(0x60);
}

/*
 * @routine 0255:6AF CameraMode01
 * WHAT IT DOES: Camera modes 1 and $18: entry 0 moves along Y by its step, the map byte of its screen is kept, and the row it crosses is drawn.
 */
static void camera_mode_01(void)
{
    if (world_joined()) {               /* the camera goes along the world in a room no wider than the screen too */
        scroll_x_advance(0);
        column_due(0, sign_of(g.step_x[0]));
    }
    scroll_y_advance(0);
    keep_screen_byte();
    row_due(0, sign_of(g.step_y[0]));
}

/*
 * @routine 0255:6BA CameraMode02
 * WHAT IT DOES: Camera mode 2: entry 0 moves along X and along Y, the map byte of its screen is kept, and the column and then the row it
 * crosses are drawn, each by the sign of its step.
 */
static void camera_mode_02(void)
{
    scroll_x_advance(0);
    scroll_y_advance(0);
    keep_screen_byte();
    column_due(0, sign_of(g.step_x[0]));
    row_due(0, sign_of(g.step_y[0]));
}

/* @routine 0255:54A CameraMode00KeepY: camera mode 0 with entry 0's scroll Y and screen row kept as they were. */
static void camera_mode_00_keep_y(void)
{
    uint16_t pixel = scroll_px(g.scroll_y[0]);
    uint8_t screen = g.y_hi_screen[0];

    camera_mode_00();
    g.y_hi_screen[0] = screen;
    set_scroll_y_px(0, pixel);
}

/* @routine 0255:4D0 ScrollYAtTop: the scroll Y and its screen cleared, with the Y offset. */
static void scroll_y_at_top(void)
{
    set_scroll_y_px(0, 0);
    g.scroll_y_offset = 0;
    g.y_hi_screen[0] = 0;
}

/* The scroll Y and the Y offset both `value`, on the top screen (the tail of ScrollYSlideDown, ScrollYSlideBy84 and ScrollYSlideBy4). */
static void scroll_y_on_top_screen(uint8_t value)
{
    set_scroll_y_px(0, value);
    g.scroll_y_offset = value;
    g.y_hi_screen[0] = 0;
}

/* @routine 0255:4EE ScrollYAtBottom: the scroll Y $100 (screen row 1) with the Y offset cleared. */
static void scroll_y_at_bottom(void)
{
    set_scroll_y_px(0, 0x100);
    g.y_hi_screen[0] = 1;
    g.scroll_y_offset = 0;
}

/* @routine 0255:4DD ScrollYSlideDown: the scroll Y half of entry 0's scroll X past $F8. */
static void scroll_y_slide_down(uint8_t scroll_x)
{
    scroll_y_on_top_screen((uint8_t)((uint8_t)(scroll_x - WIDE_X_PAST) >> 1));
}

/* @routine 0255:4C9 ScrollYHeldByX: holds the scroll Y at the top until entry 0's scroll X passes $F8, past which it slides down. */
static void scroll_y_held_by_x(void)
{
    if (scroll_px_in_screen(g.scroll_x[0]) >= WIDE_X_PAST)
        scroll_y_slide_down(scroll_px_in_screen(g.scroll_x[0]));
    else
        scroll_y_at_top();
}

/* @routine 0255:4FD ScrollYSlideBy84: the scroll Y half of entry 0's scroll X plus $84, at the bottom past $F8. */
static void scroll_y_slide_by_84(void)
{
    if (scroll_px_in_screen(g.scroll_x[0]) >= WIDE_X_PAST)
        scroll_y_at_bottom();
    else
        scroll_y_on_top_screen((uint8_t)((scroll_px_in_screen(g.scroll_x[0]) >> 1) + 0x84));
}

/* @routine 0255:515 ScrollYSlideBy4: the scroll Y half of entry 0's scroll X plus 4, on the top screen. */
static void scroll_y_slide_by_4(void)
{
    scroll_y_on_top_screen((uint8_t)((scroll_px_in_screen(g.scroll_x[0]) >> 1) + 4));
}

/*
 * @routine 0255:492 CameraMode07
 * @routine 0255:529 CameraMode1A
 * WHAT IT DOES: Camera mode 7: camera mode 0 with the scroll Y kept, then the scroll Y by the screen entry 0 is on: below `first` at the top, `first`
 * held until past $F8, then plus 4, plus $84, the bottom, else the Y offset takes the scroll Y. Mode $1A is the same with the screens four
 * further along (`first` 7).
 */
static void camera_mode_hills(unsigned first)
{
    unsigned screen;

    camera_mode_00_keep_y();
    screen = g.x_hi_screen[0];
    if (screen < first)
        scroll_y_at_top();
    else if (screen == first)
        scroll_y_held_by_x();
    else if (screen == first + 1)
        scroll_y_slide_by_4();
    else if (screen == first + 2)
        scroll_y_slide_by_84();
    else if (screen == first + 3)
        scroll_y_at_bottom();
    else
        g.scroll_y_offset = scroll_px_in_screen(g.scroll_y[0]);
}

/* Entry 1 at half entry 0's scroll X: its screen the half of entry 0's, the bit shifted out going into the low byte's top (CameraMode03 and 06). */
static void entry_1_at_half_x(void)
{
    g.scroll_x[1] = scroll_with_px(g.scroll_x[1], (uint16_t)(scroll_px(g.scroll_x[0]) >> 1));
}

/* @routine 0255:3F6 CameraMode03: one block a column at scroll Y $C0; entry 3 half of 0 and entry 4 of 3, entry 2 their sum, entry 2 moved and drawn; entry 1 at half entry 0's scroll X, row $100, and the Y offset cleared. */
static void camera_mode_03(void)
{
    camera_mode_00_set(1, 0xC0);
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    step_half(0, 3);
    step_half(3, 4);
    step_sum(3, 4, 2);
    g.column_blocks[2] = 6;
    advance_and_draw_column(2);
    entry_1_at_half_x();
    set_scroll_y_px(1, 0x100);
    g.scroll_y_offset = 0;
}

/* @routine 0255:467 CameraMode04: camera modes 4 and 5: camera mode 0 at scroll Y 0, then the scroll Y from the level word and the Y offset cleared. */
static void camera_mode_04(void)
{
    set_scroll_y_px(0, 0);
    camera_mode_00();
    scroll_y_from_level_word();
    g.scroll_y_offset = 0;
}

/* @routine 0255:477 CameraMode06: band 1's scroll X from entry 1's, camera mode 0, then entry 1 at half entry 0's scroll X and the Y offset cleared. */
static void camera_mode_06(void)
{
    g.band_x[1] = scroll_with_px_in_screen(g.band_x[1], scroll_px_in_screen(g.scroll_x[1]));
    camera_mode_00();
    entry_1_at_half_x();
    g.scroll_y_offset = 0;
}

/* @routine 0255:566 CameraMode08: eight blocks a column at scroll Y 0; entry 1 at row $200 and half of entry 0's scroll X, its step the distance to there, moved and drawn. */
static void camera_mode_08(void)
{
    uint8_t half;

    camera_mode_00_set(8, 0);
    g.y_hi_screen[1] = 2;
    set_scroll_y_screen(1, 0);          /* y_hi[1] 0 */
    g.column_blocks[0] = 0x10;
    /* CameraMode08Moved: the step's high byte is entry 0's level X halved (its low byte) less entry 1's in-screen byte, as a byte; its low byte 0 */
    half = (uint8_t)(scroll_level_x(0) >> 1);
    g.step_x[1] = step_with_whole(0, (int8_t)(uint8_t)(half - scroll_px_in_screen(g.scroll_x[1])));
    g.column_blocks[1] = 4;
    advance_and_draw_column(1);
    g.scroll_y_offset = 0;
}

/* @routine 0255:5F0 CameraMode09: eight blocks a column at scroll Y 0; entry 2 a quarter of entry 0's speed, entries 1 and 2 at row $100 and moved, the scroll Y from the level word. */
static void camera_mode_09(void)
{
    camera_mode_00_set(8, 0);
    set_scroll_y_px(0, 0);              /* the original wrote entry 0's Y low byte 0, and (below its steps, which read no scroll Y) its high byte 0: the pixel is 0 */
    g.column_blocks[0] = 8;
    step_half(0, 1);
    step_half(1, 2);
    set_scroll_y_screen(1, 1);          /* y_hi[1] and y_hi[2] 1 */
    set_scroll_y_screen(2, 1);
    scroll_x_advance(1);
    scroll_x_advance(2);
    scroll_y_from_level_word();
    g.scroll_y_offset = 0;
}

/* @routine 0255:5C9 CameraMode0E: eight blocks a column at scroll Y 0; entry 1 at row $100, half entry 0's speed, moved and drawn. */
static void camera_mode_0e(void)
{
    camera_mode_00_set(8, 0);
    g.y_hi_screen[1] = 1;
    set_scroll_y_screen(1, 1);          /* y_hi[1] 1 */
    g.column_blocks[0] = 0x10;
    step_half(0, 1);
    g.column_blocks[1] = 5;
    advance_and_draw_column(1);
    g.scroll_y_offset = 0;
}

/* @routine 0255:394 CameraMode10: eight blocks a column at scroll Y 0; entry 1 half of 0, entries 4, 2, 5, 3 and 6 set, then the parallax entries moved. */
static void camera_mode_10(void)
{
    camera_mode_00_set(8, 0);
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    step_half(0, 1);
    /* CameraMode10: steps 4 to 6 have their fractions (step_x_lo) written, the whole parts kept */
    g.step_x[4] = step_with_fraction(g.step_x[4], 0x80);
    step_half(1, 2);
    g.step_x[5] = step_with_fraction(g.step_x[5], 0x40);
    step_half(2, 3);
    g.step_x[6] = step_with_fraction(g.step_x[6], 0x20);
    parallax_advance();
}

/* @routine 0255:2F5 CameraMode12: entries 3 and 4's steps from entries 0 and 6's, entry 4 with 6's added again, entry 6 stopped; entry 1 half of 0 and entries 5 and 2 halves again; camera mode 0 at its own rows, then entries 3, 1, 4 and 2 moved with their columns. */
static void camera_mode_12(void)
{
    int16_t sum = (int16_t)(g.step_x[0] + g.step_x[6]);

    g.step_x[3] = sum;
    g.step_x[4] = sum;
    step_sum(4, 6, 4);
    g.step_x[6] = 0;
    step_half(0, 1);
    set_scroll_y_px(1, 0x13F);
    step_half(1, 5);
    step_half(5, 2);
    step_sum(5, 2, 2);
    camera_mode_00_set(2, 0xC0);
    g.column_blocks[3] = 4;
    set_scroll_y_in_screen(3, 0x40);
    advance_and_draw_column(3);
    set_scroll_y_in_screen(3, 0x47);
    scroll_x_advance(1);
    scroll_x_advance(4);
    g.column_blocks[2] = 2;
    set_scroll_y_in_screen(0, 0);
    advance_and_draw_column(2);
}

/* @routine 0255:285 CameraMode13: the parallax steps of entries 3 to 5 halved from entry 0's, entries 2 and 1 the sums of their pairs, entry 1's plus $10; camera mode 0 with three blocks a column at scroll Y $A0, entry 2 moved and drawn, the scroll Y from the level word, and entry 1 moved. */
static void camera_mode_13(void)
{
    step_half(0, 3);
    step_half(3, 4);
    step_half(4, 5);
    step_sum(4, 5, 2);
    step_sum(3, 5, 1);
    step_plus(1, 1, 0x10);
    camera_mode_00_set(3, 0xA0);
    g.column_blocks[2] = 5;
    advance_and_draw_column(2);
    scroll_y_from_level_word();
    set_scroll_y_screen(0, 1);          /* y_hi[0] 1; the in-screen byte is the level word's, just set */
    set_scroll_y_in_screen(2, scroll_px_in_screen(g.scroll_y[0]));
    scroll_x_advance(1);
}

/* @routine 0255:26F CameraMode14: camera mode 0 with columns of eight blocks at scroll Y 0, entry 4's scroll Y high 1, then the parallax steps. */
static void camera_mode_14(void)
{
    camera_mode_00_set(8, 0);
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    set_scroll_y_screen(4, 1);          /* y_hi[4] 1 */
    parallax_steps();
}

/*
 * @routine 0255:23D CameraWaterWave
 * WHAT IT DOES: Moves the water line the game wants on a wave: $0C00 scaled by the sine of the wave phase plus $C0, its third byte plus $0C into the
 * word at the level's Y word (sign extended into its high byte), and the phase counted on.
 */
static void camera_water_wave(void)
{
    int8_t byte = step_whole(scale_by_sine((uint8_t)(g.camera_wave_phase + WAVE_TURN), WAVE_VALUE));

    /* CameraWaterWave: the byte plus $0C into the word's low byte, its sign extension plus the carry into the high byte: for every byte
       that is the 16-bit sum of the signed byte and $0C (a byte of 128 to 255 adds $FF and the carry of byte + $0C past 255 cancel to 0) */
    g.level_y_word = (uint16_t)(byte + WAVE_ADD);
    g.camera_wave_phase = (uint8_t)(g.camera_wave_phase + 1);
}

/* @routine 0255:224 CameraMode15: the water wave, camera mode 0 at scroll Y 0, the scroll Y from the level word, and entry 0's screen row rounded up to an even one. */
static void camera_mode_15(void)
{
    camera_water_wave();
    set_scroll_y_px(0, 0);
    camera_mode_00();
    scroll_y_from_level_word();
    g.y_hi_screen[0] = (uint8_t)((g.y_hi_screen[0] + 1) & 0xFE);
}

/* @routine 0255:210 CameraMode16: entry 2's screen from entry 0's, its low byte crept along every fourth wave count, then camera mode $15. */
static void camera_mode_16(void)
{
    g.scroll_x[2] = scroll_with_screen(g.scroll_x[2], (uint8_t)scroll_screen(g.scroll_x[0]));    /* x_hi[2] from entry 0's */
    if ((g.wave_counter & 0x03) == 0)       /* x_lo[2] is this entry's own state, kept from frame to frame, and counts on within 6 bits */
        g.scroll_x[2] = scroll_with_px_in_screen(g.scroll_x[2], (uint8_t)((scroll_px_in_screen(g.scroll_x[2]) + 1) & 0x3F));
    camera_mode_15();
}

/* @routine 0255:1FB CameraMode17: entry 0 moves along both axes with the column and the row it crosses drawn, and the Y offset takes its scroll Y. */
static void camera_mode_17(void)
{
    scroll_x_advance(0);
    column_due(0, sign_of(g.step_x[0]));
    scroll_y_advance(0);
    row_due(0, sign_of(g.step_y[0]));
    g.scroll_y_offset = scroll_px_in_screen(g.scroll_y[0]);
}

/* @routine 0255:167 CameraMode19: three blocks a column at scroll Y $40; entries 4, 5 and 6's X steps are entries 1, 2 and 3's less $40, $20 and $10; entries 1 and 2 moved with six blocks a column at their own scroll Y and their columns drawn; then entries 3 to 6 move. */
static void camera_mode_19(void)
{
    g.column_blocks[0] = 3;
    set_scroll_y_in_screen(0, 0x40);
    camera_mode_00();
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    step_half(0, 1);
    step_less(1, 4, 0x40);
    step_half(1, 2);
    step_less(2, 5, 0x20);
    step_half(2, 3);
    step_less(3, 6, 0x10);
    g.column_blocks[1] = 6;
    set_scroll_y_in_screen(1, 0xC0);
    advance_and_draw_column(1);
    set_scroll_y_in_screen(1, 0);
    g.column_blocks[2] = 6;
    set_scroll_y_in_screen(2, 0xA0);
    advance_and_draw_column(2);
    set_scroll_y_in_screen(2, 0);
    for (unsigned entry = 3; entry <= PARALLAX_LAST; entry++)
        scroll_x_advance(entry);
}

/* @routine 0255:145 CameraMode1B: camera mode 0 with columns of eight blocks at scroll Y 0; entry 1 at scroll Y $BF with an X step of -$40, moved. */
static void camera_mode_1b(void)
{
    camera_mode_00_set(8, 0);
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    set_scroll_y_in_screen(1, 0xBF);
    g.step_x[1] = -0x40;
    scroll_x_advance(1);
}

/* @routine 0255:44B CameraMode1C: camera mode 0 at scroll Y $100, the scroll Y from the level word when it is not zero, and the Y offset 1. */
static void camera_mode_1c(void)
{
    set_scroll_y_px(0, 0x100);
    camera_mode_00();
    if (g.level_y_word != 0)
        scroll_y_from_level_word();
    g.scroll_y_offset = 1;
}

/* @routine 0255:5A4 CameraMode1D: camera mode 0 with eight blocks a column at scroll Y 0, then entry 1 at half entry 0's scroll X, its screen one past the half. */
static void camera_mode_1d(void)
{
    g.column_blocks[0] = 8;
    set_scroll_y_in_screen(0, 0);
    camera_mode_00();
    set_scroll_y_in_screen(0, 0);
    g.column_blocks[0] = 8;
    /* CameraMode1D: x_hi[1] is ((entry 0's screen + 1) >> 1) + 1 and x_lo[1] its in-screen byte halved with the screen's low bit above
       it: the level X one screen on, halved, one screen more (16 bits, so the high byte wraps as the original's byte add does) */
    g.scroll_x[1] = scroll_with_px(g.scroll_x[1], (uint16_t)(((uint16_t)(scroll_level_x(0) + 0x100u) >> 1) + 0x100u));
}

/*
 * @routine 0255:0DB StageCameraModeDispatch (the modes of its table at $A0E6 that player/player_stage_camera.c does not hold)
 * @routine 0255:623 CameraMode0C
 * @routine 0255:62B CameraMode0B
 * @routine 0255:62F CameraMode0A
 * WHAT IT DOES: Runs the camera mode `mode` of the stage's overlay: 0 to $0C, $0E, $10, $12 to $17 and $19 to $1D ($18 is mode 1, 5 is mode 4,
 * $0A, $0B and $0C the bands modes).
 */
void stage_camera_mode_other(unsigned mode)
{
    switch (mode) {
    case 0x00: camera_mode_00(); break;
    case 0x01: case 0x18: camera_mode_01(); break;
    case 0x02: camera_mode_02(); break;
    case 0x03: camera_mode_03(); break;
    case 0x04: case 0x05: camera_mode_04(); break;
    case 0x06: camera_mode_06(); break;
    case 0x07: camera_mode_hills(3); break;
    case 0x08: camera_mode_08(); break;
    case 0x09: camera_mode_09(); break;
    case 0x0A: camera_bands_blocks(3); break;
    case 0x0B: camera_bands_blocks(4); break;
    case 0x0C: g.column_blocks[0] = 8; camera_bands_y(0); break;
    case 0x0E: camera_mode_0e(); break;
    case 0x10: camera_mode_10(); break;
    case 0x12: camera_mode_12(); break;
    case 0x13: camera_mode_13(); break;
    case 0x14: camera_mode_14(); break;
    case 0x15: camera_mode_15(); break;
    case 0x16: camera_mode_16(); break;
    case 0x17: camera_mode_17(); break;
    case 0x19: camera_mode_19(); break;
    case 0x1A: camera_mode_hills(7); break;
    case 0x1B: camera_mode_1b(); break;
    case 0x1C: camera_mode_1c(); break;
    case 0x1D: camera_mode_1d(); break;
    case 0x0D: case 0x0F: case 0x11:
        /* in the table ($A0E6: $3EB, $3C5, $38D) but held by player_stage_camera.c, which never passes them on */
        fault("stage_camera_mode_other", "camera mode of player_stage_camera.c", mode, 0x1E);
        break;
    default:
        /* StageCameraModeDispatch's table at $A0E6 has 30 words, modes 0 to $1D; the words after it ($B8AD, $8D3E) are code bytes, not a mode */
        fault("stage_camera_mode_other", "camera mode", mode, 0x1E);
        break;
    }
}
