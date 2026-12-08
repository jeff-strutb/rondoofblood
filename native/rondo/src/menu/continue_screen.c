/*
 * continue_screen.c: the continue screen (the record's menu/continue_screen.c, the program at the start of the sound bank).
 * The death mode calls it once a frame. By g.game_sub_mode it sets the screen up, spells the character's message in letters
 * that step or turn into place, fades the palette out, clears the stage's objects and runs the menu of g.continue_choice.
 * Richter's and Maria's first two steps differ; the rest are shared.
 *
 * The letters: each is 64 words of a pattern (continue_tables.h), written to video memory from word $6E00, $40 words a
 * letter, and shown by the sprite object of the same number (objects 0 to 7; the screen's own counters are object 0's).
 * Richter's letters step into place a word at a time in each of four quarters; Maria's turn into place: each frame a letter's
 * pattern is copied into g.stage_mask_buffer as two planes of eight 16-byte rows, stretched about its middle column by
 * the letter's step count, its 8 by 8 tiles transposed before and after, and written out.
 *
 * The object fields the screen keeps its counts in (LETTER_COUNT, SCREEN_FRAMES, FADE_COUNT and BLINK_STEP
 * below): a letter's state and its count; object 0's are the screen's timer in frames, and the fade's step count.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/continue_data.h"
#include "data/continue_tables.h"
#include "menu/continue_screen.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

enum {
    LAST_LETTER = 7,
    LETTER_FIRST_TILE = 0x6E0,          /* the letters' tiles: from tile $6E0, four a letter (CONTINUE_LETTER_WORDS words) */
    MESSAGE_WORDS = CONTINUE_LETTERS * CONTINUE_LETTER_WORDS,   /* the eight rows the set-up clears */
    LETTER_FIRST_FRAME = 0x0D,          /* a letter's object frame: this and its number */
    LETTER_SPRITE_SET = 5,
    LETTER_X = 0x48,                    /* Richter's letters all start here; Maria's are 16 apart from here */
    RICHTER_LETTER_Y = 0x59,
    MARIA_LETTER_Y = 0x68,
    MARIA_LETTER_SPACING_SHIFT = 4,
    MESSAGE_SCRIPT = 0x0D,
    MENU_SCRIPT = 0x0E,                 /* the menu's script; the choice is added to it */
    SCRIPT_KIND_PALETTE_LIST = 1,
    SCRIPT_KIND_BLINK = 4,
    CONTINUE_MUSIC = 0x61,
    MOVE_SOUND = 0x01,
    RICHTER_WAIT_FRAMES = 0xC0,         /* the screen's timer once the message is done: frames, then one round */
    MARIA_WAIT_FRAMES = 0x10,
    RICHTER_LAST_STEP = 0x10,           /* a letter writes until its count reaches this, and the last one counts on to */
    RICHTER_DONE = 0x11,
    RICHTER_STEP_PIXELS = 8,            /* a waiting letter moves right this many pixels a step */
    RICHTER_COLUMNS = 4,
    LETTER_STATE_DONE = 2,
    MARIA_DONE = 0x20,                  /* a letter has turned for this many steps */
    TURN_SHIFT = 3,                     /* the stretch is eight times the step count */

    /* the work buffer: eight rows of 16 bytes as two planes of tile bytes (the high bytes first) */
    PLANE_HIGH = 0x00,
    PLANE_LOW = 0x10,
    PLANE_ROW = 0x10,
    PLANE_COLUMNS = 16,
    PLANE_MIDDLE = 7,
    PLANE_ROWS = 8,
    PLANE_BYTES = 0x80,
    TILE_BYTES = 8,
    TILE_GROUP_BYTES = 0x20,
    TILE_GROUPS = 4,

    /* the fade */
    FADE_STEPS = 9,
    SCRIPT_KIND_KEEP = 6,               /* the palette effects that keep the 512 colours and put them back */
    SCRIPT_KIND_RESTORE = 7,
    FADE_RESTORE_SCRIPT = 0x20,
    FADE_WAIT = 4,                      /* frames between the steps */
    COLOURS = 512,
    PALETTE_SIZE = 16,
    KEPT_FIRST = 0x150,                 /* the sixteen colours (a sprite palette) the fade leaves as they are */
    COMPONENT_MASK = 7,

    /* the menu */
    CURSOR = 8,                         /* object 8 */
    CURSOR_FRAME = 4,
    CURSOR_SPRITE_SET = 3,
    CURSOR_X = 0x4F,
    MENU_LIST = 0x6C,                   /* list channel 0's list, kind 2 */
    CLEARED_FIRST = 0x54,               /* the objects after the enemies' slots the menu empties */
    THIRD_CHOICE_ROW = 21,              /* the map row (of the 64 wide map, from column 0) the third choice's line is in, blanked when there is none */
    THIRD_CHOICE_WORDS = 0x20,
    BLANK_TILE = 0x0110,
    BLINK_PERIOD_MASK = 3,
    PAD_CHOOSE = PAD_I | PAD_RUN,
    PAD_MOVES = PAD_UP | PAD_DOWN | PAD_SELECT
};

/* The objects' own state: a letter's count (steps it has written or turned, or, for Richter's, waits left); object 0's, the
   screen's: the fade's steps left, and its timer in frames and in rounds; the cursor's step in the blink. */
typedef OBJECT_OWN_VIEW {
    uint8_t letter_count;               /* the letters' objects (0 to 7) */
    uint8_t fade_count;                 /* object 0 only, once the message is done */
    uint8_t blink_step;                 /* the cursor's object only */
    uint16_t screen_frames;             /* the screen's timer in frames (the original's frame and round counters, columns 1 and 2) */
} ContinueObject;
OBJECT_OWN_FITS(ContinueObject);
#define LETTER_COUNT(o) (OBJECT_OWN(ContinueObject, o)->letter_count)
#define SCREEN_FRAMES(o) (OBJECT_OWN(ContinueObject, o)->screen_frames)
#define FADE_COUNT(o) (OBJECT_OWN(ContinueObject, o)->fade_count)
#define BLINK_STEP(o) (OBJECT_OWN(ContinueObject, o)->blink_step)

static Object *screen_object(void)
{
    return &g.objects[0];
}

/*
 * @routine 004D:11F LetterPlace
 * WHAT IT DOES: A letter's places: its tiles (tile $6E0 plus four a letter) and its pattern (CONTINUE_LETTER_WORDS words a
 * letter, continue_letter_pattern). The original also mapped the patterns' banks.
 */
static unsigned letter_tile(unsigned letter)
{
    return LETTER_FIRST_TILE + letter * CONTINUE_LETTER_WORDS / TILE_WORDS;
}

/*
 * @routine 004D:4DB SetVramAddressXY
 * @routine 004D:4C8 ClearVramRows
 * @routine 004D:026 ContinueBegin
 * WHAT IT DOES: The screen's first step for either character: its music, the stage value cleared and the letters' video memory
 * (eight rows of $40 words from tile $6E0) cleared.
 */
static void begin(void)
{
    sound_play(CONTINUE_MUSIC);
    g.raster_stage = 0;
    tile_words_fill(letter_tile(0), 0, 0, MESSAGE_WORDS);
}

/* The screen's timer: `frames` frames (the original counted the frames down through zero once for its one round, so a count of 0
   is 256 frames). */
static void set_screen_timer(uint8_t frames)
{
    SCREEN_FRAMES(screen_object()) = frames != 0 ? frames : 0x100;
}


/*
 * @routine 004D:0F2 WriteLetterColumn
 * WHAT IT DOES: Writes one word of a stepping letter: at the letter's first word plus the column less its step count, the word
 * of its pattern at that index.
 */
static void write_letter_word(unsigned letter, const uint16_t *pattern, unsigned column)
{
    int index = (int)column - (int)LETTER_COUNT(&g.objects[letter]);
    uint16_t word;

    /* The original takes (column - count) in a byte and doubles it into a byte offset in the pattern (WriteLetterColumn). A
       letter writes only while its count is under RICHTER_LAST_STEP ($10) and the columns are $0F, $1F, $2F and $3F, so the
       difference is $0F - $0F = 0 at the least and $3F - 0 at the most: always one of the pattern's CONTINUE_LETTER_WORDS. */
    if (index < 0 || index >= (int)CONTINUE_LETTER_WORDS)
        menu_stop("WriteLetterColumn", (unsigned)index, CONTINUE_LETTER_WORDS);
    word = pattern[index];
    tile_words_put(letter_tile(letter), index, &word, 1);
}

/*
 * @routine 004D:0A9 RichterLetterStep
 * WHAT IT DOES: One frame of one of Richter's letters. A letter not started waits out its step count, moving 8 pixels right a
 * step, and starts at zero; a started one, until 16 steps, writes four words of its pattern (columns $0F, $1F, $2F and $3F less
 * the steps), moves a pixel down and counts a step.
 */
static void richter_letter_step(unsigned letter)
{
    Object *o = &g.objects[letter];

    if (o->state == 0) {
        if (LETTER_COUNT(o) == 0) {
            o->state++;
            return;
        }
        object_add_px_x_in_screen(o, RICHTER_STEP_PIXELS);     /* ADC of x_lo */
        LETTER_COUNT(o)--;
        return;
    }
    if (LETTER_COUNT(o) >= RICHTER_LAST_STEP)
        return;
    {
        const uint16_t *pattern = continue_letter_pattern(false, letter);

        for (unsigned quarter = 1; quarter <= RICHTER_COLUMNS; quarter++)
            write_letter_word(letter, pattern, quarter * CONTINUE_LETTER_WORDS / RICHTER_COLUMNS - 1);
    }
    object_add_px_y_in_screen(o, 1);                    /* INC of y_lo */
    LETTER_COUNT(o)++;
}

/*
 * @routine 004D:03B ContinueStartRichter
 * WHAT IT DOES: Richter's set-up: begin, then his eight letters as objects (frame $0D up, sprite set 5, at X $48, Y $59), each
 * letter's step count twice its number, the message script started, the screen's timer set ($C0 frames, one round) and the next
 * sub-mode.
 */
static void start_richter(void)
{
    begin();
    for (int letter = LAST_LETTER; letter >= 0; letter--) {
        Object *o = &g.objects[letter];

        object_clear((unsigned)letter);
        LETTER_COUNT(o) = (uint8_t)(letter << 1);
        o->frame = (uint8_t)(letter + LETTER_FIRST_FRAME);
        o->sprite_set = LETTER_SPRITE_SET;
        object_set_px_x_in_screen(o, LETTER_X);
        object_set_px_y_in_screen(o, RICHTER_LETTER_Y);
    }
    script_slot_start(0, SCRIPT_KIND_PALETTE_LIST, MESSAGE_SCRIPT);
    set_screen_timer(RICHTER_WAIT_FRAMES);
    g.game_sub_mode++;
}

/* The screen's timer once the message is done: the frames counted down; when they run out, the next sub-mode. */
static void count_down(void)
{
    Object *screen = screen_object();

    if (--SCREEN_FRAMES(screen) != 0)
        return;
    g.mode_step = 0;
    g.game_sub_mode++;
}

/*
 * @routine 004D:074 ContinueWaitRichter
 * WHAT IT DOES: Richter's message, a frame: RUN once the last letter is done goes on at once; otherwise every letter steps, the
 * last one's count goes from $10 to $11 (done), and once it is done the screen's timer runs; its end goes on.
 */
static void wait_richter(void)
{
    Object *last = &g.objects[LAST_LETTER];

    if ((pad_pressed(0) & PAD_RUN) != 0 && LETTER_COUNT(last) == RICHTER_DONE) {
        g.mode_step = 0;
        g.game_sub_mode++;
        return;
    }
    for (int letter = LAST_LETTER; letter >= 0; letter--)
        richter_letter_step((unsigned)letter);
    if (LETTER_COUNT(last) == RICHTER_DONE)
        count_down();
    else if (LETTER_COUNT(last) == RICHTER_LAST_STEP)
        LETTER_COUNT(last)++;
}

/*
 * @routine 004D:14A ContinueStartMaria
 * WHAT IT DOES: Maria's set-up: begin, then her eight letters as objects (frame $0D up, sprite set 5, 16 pixels apart from X
 * $48, at Y $68), the message script started, the screen's timer set ($10 frames, one round), the first letter started and the
 * next sub-mode.
 */
static void start_maria(void)
{
    begin();
    for (int letter = LAST_LETTER; letter >= 0; letter--) {
        Object *o = &g.objects[letter];

        object_clear((unsigned)letter);
        o->frame = (uint8_t)(letter + LETTER_FIRST_FRAME);
        object_set_px_x_in_screen(o, (uint8_t)((letter << MARIA_LETTER_SPACING_SHIFT) + LETTER_X));
        o->sprite_set = LETTER_SPRITE_SET;
        object_set_px_y_in_screen(o, MARIA_LETTER_Y);
    }
    script_slot_start(0, SCRIPT_KIND_PALETTE_LIST, MESSAGE_SCRIPT);
    set_screen_timer(MARIA_WAIT_FRAMES);
    g.objects[0].state++;
    g.game_sub_mode++;
}

/* The plane's byte `index` of the work buffer. */
static uint8_t *plane(unsigned index)
{
    return &g.stage_mask_buffer[index];
}

/*
 * @routine 004D:323 StoreTileRows
 * @routine 004D:2EE TransposeTile
 * @routine 004D:309 TransposeTileMirrored
 * WHAT IT DOES: Transposes the 8 by 8 bit tile of the work buffer at `at`: row r's bit 7 - c goes to row c's bit r (straight), or
 * (mirrored) to row 7 - c's bit 7 - r. Each row is shifted out a bit at a time into the eight new rows (rolled left, or right
 * from the last row down), and the new rows are put back.
 */
static void transpose_tile(unsigned at, bool mirrored)
{
    uint8_t rows[TILE_BYTES] = { 0 };

    for (unsigned r = 0; r < TILE_BYTES; r++) {
        uint8_t row = *plane(at + r);

        for (unsigned i = 0; i < TILE_BYTES; i++) {
            unsigned bit = (row & 0x80) != 0;

            row = (uint8_t)(row << 1);
            if (!mirrored)
                rows[i] = (uint8_t)(rows[i] << 1 | bit);
            else
                rows[TILE_BYTES - 1 - i] = (uint8_t)(rows[TILE_BYTES - 1 - i] >> 1 | bit << 7);
        }
    }
    for (unsigned r = 0; r < TILE_BYTES; r++)
        *plane(at + r) = rows[r];
}

/*
 * @routine 004D:2E2 TransposeTileGroup
 * @routine 004D:2D8 TransposeLetterTiles
 * WHAT IT DOES: Transposes all sixteen tiles of the work buffer, four groups of four: in each the first and last straight, the
 * middle two mirrored.
 */
static void transpose_letter_tiles(void)
{
    for (unsigned group = 0; group < TILE_GROUPS; group++) {
        unsigned at = group * TILE_GROUP_BYTES;

        transpose_tile(at, false);
        transpose_tile(at + TILE_BYTES, true);
        transpose_tile(at + 2 * TILE_BYTES, true);
        transpose_tile(at + 3 * TILE_BYTES, false);
    }
}

/*
 * @routine 004D:2A4 ClearLetterPlaneByte
 * @routine 004D:2AD CopyLetterPlaneColumn
 * WHAT IT DOES: A column of the work buffer's eight 16-byte rows cleared, or copied to another column.
 */
static void clear_column(unsigned column)
{
    for (unsigned row = 0; row < PLANE_ROWS; row++)
        *plane(column + row * PLANE_ROW) = 0;
}

static void copy_column(unsigned from, unsigned to)
{
    for (unsigned row = 0; row < PLANE_ROWS; row++)
        *plane(to + row * PLANE_ROW) = *plane(from + row * PLANE_ROW);
}

/*
 * @routine 004D:260 StretchLetterPlanes
 * WHAT IT DOES: Stretches the letter in the work buffer out from its middle: for columns 7 down to 0, a running sum of the step
 * that carries copies the column to the next one out (and its mirror, 15 less each), and the columns left over at the middle are
 * cleared.
 */
static void stretch_letter_planes(uint8_t step)
{
    int to = PLANE_MIDDLE;

    for (int from = PLANE_MIDDLE; from >= 0; from--) {
        /* The original's running byte starts at the step and adds it once a column; the add carries when the sum passes a
           multiple of 256. After k adds the sum is (k + 1) * step, so the add of column number k carries when a multiple of
           256 lies between (k + 1) * step and (k + 2) * step. */
        unsigned before = (unsigned)(PLANE_MIDDLE - from + 1) * step;

        if ((before + step) / 0x100 > before / 0x100) {
            copy_column((unsigned)from, (unsigned)to);
            copy_column((unsigned)from ^ (PLANE_COLUMNS - 1), (unsigned)to ^ (PLANE_COLUMNS - 1));
            to--;
        }
    }
    for (int left = to; left >= 0; left--) {
        unsigned inner = (unsigned)to - (unsigned)left;

        clear_column((unsigned)left);
        clear_column(((unsigned)to ^ (PLANE_COLUMNS - 1)) + inner);
    }
}

/*
 * @routine 004D:2CA TurnLetterPlanes
 * WHAT IT DOES: Stretches the letter's tiles along the other axis: transposes them, stretches, transposes back.
 */
static void turn_letter_planes(uint8_t step)
{
    transpose_letter_tiles();
    stretch_letter_planes(step);
    transpose_letter_tiles();
}

/*
 * @routine 004D:208 MariaLetterReveal
 * WHAT IT DOES: One step of one of Maria's turning letters: its pattern copied into the work buffer's two planes (the words' low
 * bytes to the low rows, the high bytes to the high rows), its step counted, the planes stretched and turned by eight times the
 * count (not when that is a multiple of 256), and the planes written to its video memory.
 */
static void maria_letter_reveal(unsigned letter)
{
    Object *o = &g.objects[letter];
    const uint16_t *pattern = continue_letter_pattern(true, letter);
    uint16_t words[CONTINUE_LETTER_WORDS];
    unsigned at = 0;
    uint8_t amount;

    /* The pattern's words are picture data (tile rows): the work buffer holds them as the engine's two planes of bytes, so each
       word is split here and joined again below before it goes back to the engine (MariaLetterReveal does the same). */
    for (unsigned y = 0; y < PLANE_BYTES; y += 2) {
        *plane(PLANE_LOW + at) = (uint8_t)(pattern[y / 2] & 0xFFu);
        *plane(PLANE_HIGH + at) = (uint8_t)(pattern[y / 2] >> 8);
        at++;
        if (((y + 2) & (TILE_GROUP_BYTES - 1)) == 0)
            at += PLANE_ROW;
    }
    LETTER_COUNT(o)++;
    /* MariaLetterReveal: amount = life_timer << 3 as a byte, and the stretch is done when that byte is not 0. The count goes up
       to MARIA_DONE ($20) and $20 << 3 is $100, a byte 0: the last step skips the stretch. The byte wrap is the original's and
       is reached, so the test stays on the byte. */
    amount = (uint8_t)(LETTER_COUNT(o) << TURN_SHIFT);
    if (amount != 0) {
        stretch_letter_planes(amount);
        turn_letter_planes(amount);
    }
    at = 0;
    for (unsigned i = 0; i < CONTINUE_LETTER_WORDS; i++) {
        words[i] = (uint16_t)(*plane(PLANE_LOW + at) | *plane(PLANE_HIGH + at) << 8);
        at++;
        if ((at & (PLANE_COLUMNS - 1)) == 0)
            at += PLANE_ROW;
    }
    tile_words_put(letter_tile(letter), 0, words, CONTINUE_LETTER_WORDS);
}

/*
 * @routine 004D:1E0 MariaLetterStep
 * WHAT IT DOES: One frame of one of Maria's letters: a letter in state 1 turns a step (maria_letter_reveal of its pattern), and
 * at its 32nd step it is done (state 2) and the next letter starts (the next object's state counted up; the last letter's next
 * is object 8, the cursor's, which the menu's clearing empties).
 */
static void maria_letter_step(unsigned letter)
{
    Object *o = &g.objects[letter];

    if (o->state != 1)
        return;
    maria_letter_reveal(letter);
    if (LETTER_COUNT(o) != MARIA_DONE)
        return;
    o->state++;
    g.objects[letter + 1].state++;
}

/* A letter's pattern written whole, as the pattern holds it: the words, low byte first. */
static void write_whole_letter(unsigned letter)
{
    const uint16_t *pattern = continue_letter_pattern(true, letter);
    uint16_t words[CONTINUE_LETTER_WORDS];

    for (unsigned i = 0; i < CONTINUE_LETTER_WORDS; i++)
        words[i] = pattern[i];
    tile_words_put(letter_tile(letter), 0, words, CONTINUE_LETTER_WORDS);
}

/*
 * @routine 004D:187 ContinueWaitMaria
 * WHAT IT DOES: Maria's message, a frame. RUN: once the last letter is done goes on; before, writes every letter whole at once
 * and goes on. Otherwise, once the last letter is done the screen's timer runs; until then every letter steps.
 */
static void wait_maria(void)
{
    bool done = g.objects[LAST_LETTER].state == LETTER_STATE_DONE;

    if ((pad_pressed(0) & PAD_RUN) != 0) {
        if (!done)
            for (int letter = LAST_LETTER; letter >= 0; letter--)
                write_whole_letter((unsigned)letter);
        g.mode_step = 0;
        g.game_sub_mode++;
        return;
    }
    if (done) {
        count_down();
        return;
    }
    for (int letter = LAST_LETTER; letter >= 0; letter--)
        maria_letter_step((unsigned)letter);
}

/* A palette colour (blue in bits 0 to 2, red 3 to 5, green 6 to 8) with each of its three components one step lower, to zero. */
static uint16_t dimmed(uint16_t colour)
{
    unsigned blue = colour & COMPONENT_MASK;
    unsigned red = (colour >> 3) & COMPONENT_MASK;
    unsigned green = (colour >> 6) & COMPONENT_MASK;

    blue -= blue != 0;
    red -= red != 0;
    green -= green != 0;
    return (uint16_t)(blue | red << 3 | green << 6);
}

/*
 * @routine 004D:330 ContinueFade
 * WHAT IT DOES: Fades the screen out. Its first frame clears the list channels and the script slots; the frame after it keeps
 * the palette's colours; then every fourth frame, nine times, every colour but the sixteen from $150 loses one step of each
 * component and is shown from the next frame on; the ninth goes on to the next sub-mode.
 * HOW: as the record: the first frame starts script slot 0 as kind 6, which keeps the 512 colours (the palette effects' saved
 * copy); each step dims that copy (effect_saved_colours) and starts slot 0 as kind 7, which puts the copy back, from the next
 * frame, until the menu's script takes the slot.
 */
static void fade(void)
{
    Object *screen = screen_object();

    if (g.mode_step == 0) {
        list_channels_clear();                      /* the original clears $7F bytes from $3C80 (clear_by_tai of ContinueFade): the list channels' six columns of eight bytes are the first 48 of them */
        for (unsigned slot = 0; slot < SCRIPT_SLOTS; slot++)
            script_slot_clear((uint8_t)slot);
        script_slot_start(0, SCRIPT_KIND_KEEP, 0);
        FADE_COUNT(screen) = FADE_STEPS;
        SCREEN_FRAMES(screen) = 1;
        g.mode_step++;
        return;
    }
    if (--SCREEN_FRAMES(screen) != 0)
        return;
    {
        uint16_t *kept = effect_saved_colours();

        for (unsigned colour = 0; colour < COLOURS; colour++)
            if (colour < KEPT_FIRST || colour >= KEPT_FIRST + PALETTE_SIZE)
                kept[colour] = dimmed(kept[colour]);
    }
    script_slot_start(0, SCRIPT_KIND_RESTORE, FADE_RESTORE_SCRIPT);
    SCREEN_FRAMES(screen) = FADE_WAIT;
    if (--FADE_COUNT(screen) != 0)
        return;
    g.game_sub_mode++;
}

/* The cursor on the row of the choice. */
static void place_cursor(void)
{
    object_set_px_y_in_screen(&g.objects[CURSOR], continue_cursor_row(g.continue_choice));      /* WR8 of y_lo */
}

/*
 * @routine 004D:3D8 ContinueClear
 * WHAT IT DOES: Clears the stage away for the menu: the enemy slots, the stage's two bytes ($90 and $91), the raster effect, the
 * scroll, object 8 and objects $54 to $57; then the menu's list channel and its cursor (object 8: frame 4, sprite set 3, X $4F)
 * on the first choice. (The record's loop over objects 8 to $0F stops after object 8.)
 */
static void clear_for_menu(void)
{
    object_clear_enemies();
    g.extra_life_taken = 0;
    g.raster_effect = 0;
    g.scroll_x[0] = scroll_with_px(g.scroll_x[0], 0);
    g.scroll_y[0] = scroll_with_px(g.scroll_y[0], 0);
    object_clear(CURSOR);
    for (unsigned slot = CLEARED_FIRST; slot < OBJECT_END; slot++)
        object_clear(slot);
    g.game_sub_mode++;
    list_channel_start(0, LIST_KIND_ONCE, MENU_LIST);
    g.objects[CURSOR].frame = CURSOR_FRAME;
    g.objects[CURSOR].sprite_set = CURSOR_SPRITE_SET;
    object_set_px_x_in_screen(&g.objects[CURSOR], CURSOR_X);
    g.continue_choice = 0;
    place_cursor();
}

/* The menu has its third choice when the stage is not the first and the progress byte's bit 0 is set. */
static bool third_choice(void)
{
    return !stage_equal(g.stage, STAGE_FIRST) && (g.progress_character & 1) != 0;
}

/*
 * @routine 004D:41C ContinueShowMenu
 * WHAT IT DOES: Shows the menu: its script (which takes script slot 0 from the fade's showing of the palette) and, when there is
 * no third choice, the third choice's line blanked (video memory $0540, $20 words of tile $0110).
 */
static void show_menu(void)
{
    script_slot_start(0, SCRIPT_KIND_PALETTE_LIST, MENU_SCRIPT);
    if (!third_choice()) {
        map_fill(0, THIRD_CHOICE_ROW, map_entry(BLANK_TILE, 0), THIRD_CHOICE_WORDS);
    }
    g.game_sub_mode++;
}

/*
 * @routine 004D:4A0 ContinueCursorBlink
 * WHAT IT DOES: Every fourth frame, starts the cursor's next blink script (0 to 5 and back, ten steps) in script slot 0.
 */
static void cursor_blink(void)
{
    Object *cursor = &g.objects[CURSOR];

    if ((g.frame_tick & BLINK_PERIOD_MASK) != 0)
        return;
    script_slot_start(0, SCRIPT_KIND_BLINK, continue_blink_script(BLINK_STEP(cursor)));
    BLINK_STEP(cursor)++;
    if (BLINK_STEP(cursor) >= CONTINUE_BLINK_STEPS)
        BLINK_STEP(cursor) = 0;
}

/*
 * @routine 004D:43E ContinueMenu
 * WHAT IT DOES: The menu, a frame: the cursor blinks; I or RUN chooses (the character's voice, the music stopped, and g.mode_done
 * counted up for the death mode); UP, DOWN or SELECT moves the choice (through two choices, or three when there is a third),
 * restarts the menu's script for it, sounds the move and puts the cursor on its row.
 */
static void menu(void)
{
    uint8_t pressed = pad_pressed(0);
    uint8_t moves;

    cursor_blink();
    if ((pressed & PAD_CHOOSE) != 0) {
        sound_play(continue_voice(g.character));
        sound_command_stop();                    /* SoundCommand $FF (004D:48C), not SoundStopAll */
        g.mode_done++;
        return;
    }
    moves = pressed & PAD_MOVES;
    if (moves == 0)
        return;
    g.continue_choice = (uint8_t)continue_next_choice(third_choice(), g.continue_choice, (moves & PAD_UP) != 0);
    script_slot_start(0, SCRIPT_KIND_PALETTE_LIST, (uint8_t)(MENU_SCRIPT + g.continue_choice));
    sound_play(MOVE_SOUND);
    place_cursor();
}

/*
 * @routine 004D:017 ContinueFrameMaria
 * @routine 004D:000 ContinueFrame
 * WHAT IT DOES: The continue screen's frame, which the death mode calls: runs the step of g.game_sub_mode, Richter's or (when
 * g.character is not zero) Maria's: Richter's set-up and message, or Maria's; then the fade, the clearing, the menu's showing and
 * the menu, the same for both. The step tables are the program's (continue_step). No step waits.
 */
WaitRun continue_screen_frame(void)
{
    switch (continue_step(g.character != 0, g.game_sub_mode)) {
    case CONTINUE_STEP_START_RICHTER:
        start_richter();
        break;
    case CONTINUE_STEP_MESSAGE_RICHTER:
        wait_richter();
        break;
    case CONTINUE_STEP_START_MARIA:
        start_maria();
        break;
    case CONTINUE_STEP_MESSAGE_MARIA:
        wait_maria();
        break;
    case CONTINUE_STEP_FADE:
        fade();
        break;
    case CONTINUE_STEP_CLEAR:
        clear_for_menu();
        break;
    case CONTINUE_STEP_SHOW_MENU:
        show_menu();
        break;
    case CONTINUE_STEP_MENU:
        menu();
        break;
    case CONTINUE_STEP_NONE:
        /* Loud stop: the original indexes ContinueStepsRichter (004D:800B) and ContinueStepsMaria (004D:801A) by the doubled
           sub-mode. Disc words, sector $4D: Richter 803B 8074 8330 83D8 841C 843E, then 1A7C 4A80; Maria 814A 8187 8330 83D8 841C
           843E, then 61A9 1B20. Six entries each; the words past them are code bytes, not routine addresses. */
        menu_stop("ContinueFrame", g.game_sub_mode, CONTINUE_STEP_ENTRIES);
    }
    return WAIT_DONE;
}
