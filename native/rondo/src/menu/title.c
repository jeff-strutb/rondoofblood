/*
 * title.c: the title's sub-modes (the overlay of sectors $C1 to $C5, the title and its opening). One frame of the
 * title runs the sub-mode g.game_sub_mode names: the screen set up, a scroll in, blinks, a raster wipe, the logo's
 * palette fades and cycles, and scripts. Run skips the title once it has been seen and the save file read.
 *
 * The original's palette routines read the colour encoder back; here the palette is the video state's own copy
 * (video/video.h), read and written by colour number. Colours are the console's nine-bit words.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/state.h"
#include "system/wait.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/save.h"
#include "video/video.h"

enum {
    TITLE_LAYER = 1,                    /* the layer the title scrolls */
    PALETTE_SIZE = 16,
    TILE_HIGH = 0x31,                   /* the attribute of the cycling tiles' map entries: palette 3, tile $1xx */
    TILE_FIRST = 0x96,
    TITLE_TILE_COLUMN = 96,             /* the two rows of the cycling tiles in the title's 128 by 32 map: entries $60 and $E0 */
    TITLE_TILE_ROW_A = 0,
    TITLE_TILE_ROW_B = 1,
    BLINK_COUNT = 3,
    BLINK_PALETTE = 3,                  /* palette 3 from colour 2 */
    BLINK_FROM = 2,
    WIPE_STEP = 2,
    WIPE_END = 0xE0,
    WIPE_LINES = 0x100,                 /* the wipe's line is a byte: the wipe ends when the line reaches this */
    LOGO_WAITS = 10,
    LOGO_SOUND = 0x55,
    CYCLE_ADD = 0x49,
    CYCLE_END = 7,
    COLOUR_VALUES = 0x200,              /* a colour is nine bits */
    END_WAIT = 0x20,
    SCROLL_IN_STEP = 8,
    TITLE_MAP_COLUMNS = 128,            /* the map's size the title sets (ex_scrsiz 3) */
    TITLE_MAP_ROWS = 32,
    TITLE_RASTER_LINE = 0x10
};

/* The four waits of the original, named by what the title keeps in each. */
#define WAIT_LOGO g.wait_timer[0]       /* zWaitTimer: palette 1's rotations left */
#define WAIT_BLINK g.wait_timer[1]      /* zWaitTimer2: the blinks left; palette 2's rotations in the logo */
#define WAIT_FADE g.wait_timer[2]       /* zWaitTimer3: palette 0's rotations left */
#define WAIT_HOLD g.wait_timer[3]       /* zWaitTimer4: the frames a hold or a pause has left; the cycle's count */

/*
 * @routine 00C1:189 TitlePaletteRotate
 * WHAT IT DOES: Rotates part of a 16-colour palette by one: from the colour given to the last, each takes the next
 * one's place and the colour given goes to the end.
 * WAITS: no.
 */
static void title_palette_rotate(unsigned palette, unsigned from)
{
    uint16_t colours[PALETTE_SIZE];
    uint16_t first;
    unsigned at;

    palette_read(palette * PALETTE_SIZE, PALETTE_SIZE, colours);
    first = colours[from];
    for (at = from; at + 1 < PALETTE_SIZE; at++)
        colours[at] = colours[at + 1];
    colours[PALETTE_SIZE - 1] = first;
    palette_write(palette * PALETTE_SIZE, PALETTE_SIZE, colours);
}

/*
 * @routine 00C1:1CA TitleTileRows
 * @routine 00C1:1EE TitleTileWrite
 * WHAT IT DOES: Writes the title's two rows of cycling tiles: tile $96 on by the frame count's bits 1 and 2, two
 * tiles at map entry $0060 and the next two at $00E0, each with the attribute $31.
 * WAITS: no.
 */
static void title_tile_rows(void)
{
    uint16_t tile = (uint16_t)(((g.frame_tick << 1) & 0x0C) + TILE_FIRST);
    npce_map_entry row_a[2], row_b[2];

    row_a[0] = map_entry_of(TILE_HIGH, (uint8_t)tile);
    row_a[1] = map_entry_of(TILE_HIGH, (uint8_t)(tile + 1));
    row_b[0] = map_entry_of(TILE_HIGH, (uint8_t)(tile + 2));
    row_b[1] = map_entry_of(TILE_HIGH, (uint8_t)(tile + 3));
    map_put_row(TITLE_TILE_COLUMN, TITLE_TILE_ROW_A, row_a, 2);
    map_put_row(TITLE_TILE_COLUMN, TITLE_TILE_ROW_B, row_b, 2);
}

/*
 * @routine 00C1:048 TitleSetUp
 * WHAT IT DOES: The title's first sub-mode: the music stopped, the save file read (g.title_save_read is set when it
 * read without trouble), the screen's size set, the title's first list and script started, the raster effect on at
 * line $10, layer 1 scrolled to its place, and on to the next sub-mode.
 * WAITS: no.
 */
static void title_set_up(void)
{
    sound_stop_all();
    if (save_read())
        g.title_save_read = 1;
    map_size_set(TITLE_MAP_COLUMNS, TITLE_MAP_ROWS);
    list_channel_start(0, LIST_KIND_ONCE, 0);
    script_slot_start(0, 1, 0);
    g.raster_effect = 1;
    g.scroll_x[TITLE_LAYER] = scroll_with_px(g.scroll_x[TITLE_LAYER], 0x0300);      /* low byte 0, high byte 3: one whole pixel */
    g.raster_arg = TITLE_RASTER_LINE;
    g.scroll_y[TITLE_LAYER] = scroll_with_px(g.scroll_y[TITLE_LAYER], 0);
    g.game_sub_mode++;
}

/*
 * @routine 00C1:182 TitleWait
 * WHAT IT DOES: Waits out the hold count, a frame at a time, then goes on to the next sub-mode.
 * WAITS: no.
 */
static void title_wait(void)
{
    if (--WAIT_HOLD == 0)
        g.game_sub_mode++;
}

/*
 * @routine 00C1:17A TitleEnd
 * WHAT IT DOES: The title's end: marks it seen, so that Run skips it next time, and finishes the mode.
 * WAITS: no.
 */
static void title_end(void)
{
    g.title_seen = 1;
    g.mode_done++;
}

/*
 * @routine 00C1:170 TitleLastScript
 * WHAT IT DOES: Starts script 0 on script slot 0 as kind 2, with a hold of $20 frames, and goes on.
 * WAITS: no.
 */
static void title_last_script(void)
{
    WAIT_HOLD = END_WAIT;
    g.game_sub_mode++;
    script_slot_start(0, 2, 0);
}

/*
 * @routine 00C1:084 TitleScrollIn
 * WHAT IT DOES: Scrolls the title in from the right, 8 dots a frame, with the cycling tiles; at the end, three
 * blinks are to come.
 * WAITS: no.
 */
static void title_scroll_in(void)
{
    title_tile_rows();
    /* The reference (rondoofblood menu/title.c TitleScrollIn, 00C1:084) writes the scroll's high byte 2 and takes 8 off the low byte
       each frame, ending when the low byte is 0. The pixel starts at $0300 (title_set_up), so the first frame's high byte 2 and
       low byte $F8 is $02F8, the pixel less 8, and so on to $0200, where the low byte is 0: taking 8 off the whole pixel gives the same
       values and the same end. */
    g.scroll_x[TITLE_LAYER] = scroll_with_px(g.scroll_x[TITLE_LAYER], (uint16_t)(scroll_px(g.scroll_x[TITLE_LAYER]) - SCROLL_IN_STEP));
    if (scroll_px(g.scroll_x[TITLE_LAYER]) == 0x0200) {
        WAIT_BLINK = BLINK_COUNT;
        g.game_sub_mode++;
    }
}

/*
 * @routine 00C1:09E TitleBlink
 * WHAT IT DOES: Every fourth frame, rotates palette 3 from colour 2, counting the blinks down to the next sub-mode.
 * WAITS: no.
 */
static void title_blink(void)
{
    if ((g.frame_tick & 0x03) != 0)
        return;
    title_palette_rotate(BLINK_PALETTE, BLINK_FROM);
    if (--WAIT_BLINK == 0)
        g.game_sub_mode++;
}

/*
 * @routine 00C1:0AF TitleWipe
 * WHAT IT DOES: Moves the raster wipe's line down by 2 a frame; from line $E0 on the effect is off, and when the line
 * wraps to 0 it waits a frame and goes on to the next sub-mode.
 * WAITS: no.
 */
static void title_wipe(void)
{
    unsigned line = (unsigned)g.raster_arg + WIPE_STEP;

    /* The original's line is a byte and its sum reaching exactly 256 (a sum of 0 in the byte, TitleWipe's `sum == 0`) ends the wipe;
       a line starting odd never reaches it and runs on from 1 as the byte does. */
    g.raster_arg = (uint8_t)(line % WIPE_LINES);
    if (line == WIPE_LINES) {
        WAIT_HOLD = 1;
        g.game_sub_mode++;
        return;
    }
    if (g.raster_arg >= WIPE_END)
        g.raster_effect = 0;
}

/*
 * @routine 00C1:0C6 TitleLogoStart
 * WHAT IT DOES: Starts the logo: three counts of 10, script 1 on script slot 0, and the music $55.
 * WAITS: no.
 */
static void title_logo_start(void)
{
    WAIT_LOGO = LOGO_WAITS;
    WAIT_BLINK = LOGO_WAITS;
    WAIT_FADE = LOGO_WAITS;
    script_slot_start(0, 1, 1);
    sound_play(LOGO_SOUND);
    g.game_sub_mode++;
}

/*
 * @routine 00C1:0DB TitleLogoFade
 * WHAT IT DOES: The logo's palettes. While its first count lasts palette 1 rotates from colour 6; while the second
 * count is not negative palette 2 rotates from colour 6 and a hold of three frames is set; after a hold, script 2 on
 * script slot 0; then every other frame palette 0 rotates from colour 5, until the third count goes negative, when
 * it waits a frame and goes on.
 * WAITS: no.
 */
static void title_logo_fade(void)
{
    if (WAIT_LOGO != 0) {
        WAIT_LOGO--;
        title_palette_rotate(1, 6);
    }
    if (WAIT_BLINK >= 0) {
        title_palette_rotate(2, 6);
        WAIT_BLINK--;
        WAIT_HOLD = 3;
        return;
    }
    if (WAIT_HOLD != 0) {
        if (--WAIT_HOLD == 0)
            script_slot_start(0, 1, 2);
        return;
    }
    if (WAIT_FADE < 0) {
        WAIT_HOLD = 1;
        g.game_sub_mode++;
        return;
    }
    if (g.frame_tick & 0x01)
        return;
    WAIT_FADE--;
    title_palette_rotate(0, 5);
}

/*
 * @routine 00C1:111 TitleCycle
 * WHAT IT DOES: Every fourth frame, moves colour 0 of palettes 0, 1 and 2 on together by $49, until the low three
 * bits of the colour's low byte are all set; then the hold is set to $FF and the next sub-mode begins.
 * WAITS: no.
 */
static void title_cycle(void)
{
    uint16_t colour, moved;
    unsigned palette;

    WAIT_HOLD++;
    if ((WAIT_HOLD & 0x03) != 0)
        return;
    palette_read(0, 1, &colour);
    /* the colour is one nine-bit value: the original adds $49 to its low byte and the carry to its high byte, whose bit 0 is the
       ninth bit, which is the nine-bit sum */
    moved = (uint16_t)((colour + CYCLE_ADD) % COLOUR_VALUES);
    for (palette = 0; palette < 3; palette++)
        palette_write(palette * PALETTE_SIZE, 1, &moved);
    if ((moved & 0x07) == CYCLE_END) {
        WAIT_HOLD = 0xFF;
        g.game_sub_mode++;
    }
}

/*
 * @routine 00C1:000 TitleEntry
 * @routine 00C1:00F TitleStep
 * WHAT IT DOES: One frame of the title: the sub-mode's step, by g.game_sub_mode (set-up, scroll in, blinks, the
 * wipe, a wait, the logo, its fades, a wait, its cycles, a wait, the last script, a wait and the end). Past the
 * first sub-mode, once the save file has been read and the title has been seen before, RUN skips the title: the
 * mode's done count goes down and nothing else runs.
 * WAITS: no.
 */
WaitRun title_frame(void)
{
    static void (*const steps[])(void) = {
        title_set_up, title_scroll_in, title_blink, title_wipe, title_wait, title_logo_start, title_logo_fade,
        title_wait, title_cycle, title_wait, title_last_script, title_wait, title_end
    };

    if (g.game_sub_mode != 0 && g.title_save_read != 0 && g.title_seen != 0 && (pad_pressed(0) & PAD_RUN) != 0) {
        g.mode_done--;
        return WAIT_DONE;
    }
    /* the original's table (00C1:802E) holds 13 words, sub-modes 0 to 12; the two words after it (0x1E20, 0x2040) are the bytes of
       the next code */
    if (g.game_sub_mode >= sizeof steps / sizeof steps[0])
        menu_stop("title_frame", g.game_sub_mode, sizeof steps / sizeof steps[0]);
    steps[g.game_sub_mode]();
    return WAIT_DONE;
}
