/*
 * glyph_objects.c: the glyph objects of the title (scene object kind 1): an object that writes a string of glyphs into
 * video memory a glyph a step, laid over what is there, and then glides. They were an object of the file menu's
 * overlay that the title reuses. Its states, by the object's state: 0 blank the block of tiles, 1 draw the next glyph,
 * 2 glide up, 3 wait and start the glide down, 4 glide down and clear.
 *
 * A glyph is the card's 12-dot font (npce_font): 12 rows of two bytes, placed in a buffer of 16 rows with two blank
 * rows above and below, merged over the tiles with an OR (the low bytes of the words, then the high bytes), shifted
 * right a dot at a time for every odd glyph. The object keeps in its fields: start_arg which block of tiles, GLYPH_STRING
 * which string, GLYPH_WAIT the frames to wait before the glide, GLYPH_COUNT the glyph count and then the glide's step count.
 */
#include <stdint.h>

#include "data/menu_tables.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "npce/font.h"
#include "system/channels.h"
#include "system/dev_record.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/video.h"

enum {
    BLOCK_WORDS = 1024,                 /* the words a glyph object blanks */
    BUFFER_BYTES = 32,                  /* 16 rows of two bytes */
    FONT_ROWS_AT = 4,                   /* the glyph's first row in the buffer: two blank rows above it */
    FONT_BYTES = 24,                    /* 12 rows of two bytes */
    FONT_DOTS = 12,
    GLIDE_STEPS = 0x10,
    OBJECT_FIRST_TITLE = 0x2E,          /* the first of the title's two objects; it starts the glide's scripts */
    SCRIPT_SLOT_GLIDE = 7,
    HALF_COLUMN = 0x10,                 /* the second pass's offset, in words */
    NO_HALF = 0
};

static uint8_t buffer[BUFFER_BYTES];    /* the glyph buffer: the rows of the glyph being drawn */
STATE_KEEP(buffer);

const uint8_t *menu_title_glyph_buffer(unsigned *bytes)
{
    *bytes = BUFFER_BYTES;
    return buffer;
}

/*
 * @routine 00DD:01C ClearVramBlock
 * WHAT IT DOES: Blanks 1024 words at the place the object's start argument names, and moves the
 * object on to its next state.
 * WAITS: no.
 */
static void clear_vram_block(Object *o)
{
    TileWord place = menu_glyph_place(o->start_arg);

    tile_words_fill(place.tile, place.word, 0, BLOCK_WORDS);
    o->state++;
}

/*
 * @routine 00DD:17B ShiftGlyphBufferRight
 * WHAT IT DOES: Shifts the glyph buffer's twelve rows right by one dot (each row's two bytes are one word), to move
 * the glyph a dot along.
 * WAITS: no.
 */
static void shift_buffer_right(void)
{
    unsigned row;

    for (row = 0; row < FONT_DOTS; row++) {
        unsigned at = FONT_ROWS_AT + 2 * row;
        /* the font's picture bytes (a row is two bytes, the engine's glyph layout), joined to shift the row a dot */
        unsigned word = (unsigned)buffer[at] << 8 | buffer[at + 1];

        word >>= 1;
        buffer[at] = (uint8_t)(word >> 8);
        buffer[at + 1] = (uint8_t)word;
    }
}

/*
 * @routine 00DD:1A3 SetGlyphVramPlace
 * WHAT IT DOES: The tile word a glyph's tile is drawn at: the object's block of tiles, four tiles (one 64 word cell) on for each
 * glyph number, plus the column offset and the half-column offset as words.
 * HOW: The original added the block's low byte and the column offset with the carry dropped (reference SetGlyphVramPlace, the first
 * ADC after CLC). The low bytes of the five blocks' words (menu_data glyph_places: tiles 320, 1116, 1216, 1180, 1792, 16 words each) are
 * $00, $C0, $00, $C0, $00 and the column offset is 0 or 1 (glyph_pass_by_step), so no sum passes $FF and the dropped carry is never
 * lost: the place is the plain sum.
 * WAITS: no.
 */
static TileWord glyph_place(const Object *o, unsigned glyph, unsigned column, unsigned half)
{
    TileWord base = menu_glyph_place(o->start_arg);
    TileWord place = { base.tile + glyph * CELL_TILES, base.word + column + half };

    return place;
}

/* The sixteen words from the tile word `at` with `low` ORed into the low bytes and `high` into the high bytes, from the buffer's
   bytes at `low_at` and `high_at` (counting by twos). */
static void or_words(TileWord at, int low_at, int high_at)
{
    unsigned i;

    for (i = 0; i < TILE_WORDS; i++) {
        uint16_t word = tile_word(at.tile, at.word + i);

        if (low_at >= 0)
            word |= buffer[low_at + 2 * i];
        if (high_at >= 0)
            word |= (uint16_t)(buffer[high_at + 2 * i] << 8);
        tile_words_put(at.tile, at.word + i, &word, 1);
    }
}

/*
 * @routine 00DD:104 OverlayGlyphRows
 * @routine 00DD:0FA OverlayGlyphPass
 * @routine 00DD:133 OrBufferIntoVramLow
 * WHAT IT DOES: Draws a glyph into the tiles of an object's row by overlaying it on what is there: two
 * places one glyph number apart are set, the first has the glyph buffer's even bytes ORed into its low bytes, the
 * second its odd bytes into its high bytes. A pass does it with the column offset 0, then shifts the buffer right a
 * dot and does it again with the offset 1 and the half-column set.
 * WAITS: no.
 */
static void overlay_rows(const Object *o, unsigned column, unsigned half)
{
    unsigned glyph = menu_glyph_number(OBJECT_OWN(const SceneObjectOwn, o)->glyph_count);

    or_words(glyph_place(o, glyph, column, half), 0, -1);
    or_words(glyph_place(o, glyph + 1, column, half), -1, 1);
}

/*
 * @routine 00DD:156 OverlayGlyphRowsBoth
 * @routine 00DD:14C OverlayGlyphPassBoth
 * WHAT IT DOES: The same pass with both bytes of each word overlaid from one place: the low bytes from the buffer's
 * odd bytes and the high bytes from its even ones.
 * WAITS: no.
 */
static void overlay_rows_both(const Object *o, unsigned column, unsigned half)
{
    unsigned glyph = menu_glyph_number(OBJECT_OWN(const SceneObjectOwn, o)->glyph_count);

    or_words(glyph_place(o, glyph, column, half), 1, 0);
}

/*
 * @routine 00DD:0DC GlyphPassByStep
 * WHAT IT DOES: Chooses how the object's glyph is drawn this step: the glyph count's low two bits pick the pass that
 * overlays two places (counts 0 and 3) or the one that overlays both bytes of one place (counts 1 and 2).
 * WAITS: no.
 */
static void glyph_pass_by_step(const Object *o)
{
    unsigned step = OBJECT_OWN(const SceneObjectOwn, o)->glyph_count & 3;
    void (*rows)(const Object *, unsigned, unsigned) = (step == 1 || step == 2) ? overlay_rows_both : overlay_rows;

    rows(o, 0, NO_HALF);
    shift_buffer_right();
    rows(o, 1, HALF_COLUMN);
}

/*
 * @routine 00DD:049 GlyphRevealNext
 * WHAT IT DOES: Draws the next glyph of the object's string over what is in video memory. After the last one it
 * places the object, gives it its gliding frame and sprite set, starts the glide's count at 16 and goes on a state;
 * the first title object also starts script slot 7 as kind 3 with script 1.
 * WAITS: no.
 */
static void glyph_reveal_next(unsigned object)
{
    Object *o = &g.objects[object];
    const MenuGlyphString *string = menu_glyph_string(GLYPH_STRING(o));
    uint16_t code = string->codes[GLYPH_COUNT(o)];
    uint8_t glyph[32];
    unsigned i;

    dev_record_glyph_writer(DEV_GLYPH_TITLE);
    /* A code the font does not hold leaves the buffer as the last glyph left it, as the card's font call did. */
    if (npce_font_glyph(menu_font(FONT_DOTS), code, glyph))
        for (i = 0; i < FONT_BYTES; i++)
            buffer[FONT_ROWS_AT + i] = glyph[i];
    for (i = 0; i < FONT_ROWS_AT; i++) {
        buffer[i] = 0;
        buffer[FONT_ROWS_AT + FONT_BYTES + i] = 0;
    }
    if (GLYPH_COUNT(o) & 1)
        for (i = 0; i < 4; i++)
            shift_buffer_right();
    glyph_pass_by_step(o);
    GLYPH_COUNT(o)++;
    if (GLYPH_COUNT(o) < string->count)
        return;
    object_set_px_x_in_screen(o, string->x);   /* the original writes only X's low byte (GlyphRevealNext: WR8 OBJ->x_lo) */
    o->frame = menu_glyph_frame(o->start_arg);
    o->sprite_set = menu_glyph_sprite_set(o->start_arg);
    GLYPH_COUNT(o) = GLIDE_STEPS;
    /* All 25 waits of the scripts (gen/menu_data.c title operands) have a nonzero low byte; a zero one is not modelled (see wait_then_start_glide). */
    if ((uint8_t)GLYPH_WAIT(o) == 0)
        fault("WaitThenStartGlide", "wait with a low byte of 0", GLYPH_WAIT(o), 0);
    if (object == OBJECT_FIRST_TITLE)
        script_slot_start(SCRIPT_SLOT_GLIDE, 3, 1);
    o->state++;
}

/*
 * @routine 00DD:1E3 GlideObjectUp
 * WHAT IT DOES: One frame of a short slide: on every other frame the object moves up one dot, the step count counts
 * down, and at zero the object goes on to its next state.
 * WAITS: no.
 */
static void glide_up(Object *o)
{
    if (!(GLYPH_COUNT(o) & 1))
        object_add_px_y_in_screen(o, -1);       /* DEC of OBJ->y_lo: the byte wraps alone */
    if (--GLYPH_COUNT(o) == 0)
        o->state++;
}

/*
 * @routine 00DD:1F5 WaitThenStartGlide
 * WHAT IT DOES: Waits out the object's two-byte count (GLYPH_WAIT), then, for the first title object, starts
 * script slot 7 as kind 2 with script 6; sets the glide's step count to 16 and goes on a state. The glide up goes on to it
 * (glide_up: state 2 to 3).
 * WAITS: no.
 */
static void wait_then_start_glide(unsigned object)
{
    Object *o = &g.objects[object];

    /* The original counted a low byte down and, each time it reached 0, a high byte, and left when the high byte went negative
       (reference WaitThenStartGlide). For a nonzero low byte L and high byte H that is L + 256 * H frames, which is this 16-bit
       count's decrement to 0. For a low byte of 0 the original's first decrement wraps to $FF without a borrow from the high
       byte (256 * (H + 1) frames), which the 16-bit count does not do: such a wait is a fault in glyph_reveal_next, and runs as
       the 16-bit count. */
    if (--GLYPH_WAIT(o) != 0)
        return;
    if (object == OBJECT_FIRST_TITLE)
        script_slot_start(SCRIPT_SLOT_GLIDE, 2, 6);
    GLYPH_COUNT(o) = GLIDE_STEPS;
    o->state++;
}

/*
 * @routine 00DD:215 GlideObjectDown
 * WHAT IT DOES: One frame of a short slide down: on every other frame the object moves down one dot, the step count
 * counts down, and at zero the object is cleared away.
 * WAITS: no.
 */
static void glide_down(unsigned object)
{
    Object *o = &g.objects[object];

    if (!(GLYPH_COUNT(o) & 1))
        object_add_px_y_in_screen(o, 1);        /* INC of OBJ->y_lo: the byte wraps alone */
    if (--GLYPH_COUNT(o) == 0)
        object_clear(object);
}

/*
 * @routine 00DD:000 GlyphObjectByState
 * WHAT IT DOES: Goes to the handler of the object's state (scene object kind 1).
 * WAITS: no.
 */
void glyph_object_step(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        clear_vram_block(o);
        break;
    case 1:
        glyph_reveal_next(object);
        break;
    case 2:
        glide_up(o);
        break;
    case 3:
        wait_then_start_glide(object);
        break;
    case 4:
        glide_down(object);
        break;
    default:
        /* The state table at 00DD:A012: 5 words (0xA01C 0xA049 0xA1E3 0xA1F5 0xA215), then 0x40BD 0x0A30, the code of the first handler */
        fault("GlyphObjectByState", "state", o->state, 5);
        break;
    }
}
