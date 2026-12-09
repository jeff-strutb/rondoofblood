/*
 * scene_after_text.c: the text object of the cutscene overlays after a stage (kind 1 of scenes $58 and $59, scenes $5A and
 * $5B): the staff text the spawn cycles start. It writes a line into the pattern store a glyph a frame, as the 16 by 16 glyphs of
 * the card's font (npce_font) or as the overlay's own patterns, then shows it as a sprite that rises. Its states, by the
 * object's state: 0 blank the line's place and take the line, 1 write the next glyph, 2 show the sprite when its wait has run
 * out, 3 rise, 4 clear.
 *
 * The object keeps in its fields: start_arg which place of the patterns (and which sprite frame), TEXT_LINE which line, TEXT_GLYPH
 * the glyph written, TEXT_WAIT the wait.
 */
#include <stdint.h>
#include <string.h>

#include "data/menu_tables.h"
#include "data/scene_after_tables.h"
#include "menu/menu.h"
#include "menu/scene_after.h"
#include "npce/font.h"
#include "object/object.h"
#include "system/dev_record.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/video.h"

enum {
    PLACE_WORDS = 0x400,                /* the words a line's place is blanked over */
    FONT_DOTS = 16,                     /* the font's 16-dot size */
    GLYPH_BYTES = 32,                   /* 16 rows of two bytes */
    LOWER_BYTES = 30,                   /* the lower quarters are a row short */
    LOWER_PLANE = 0x10,                 /* the second plane lies 16 words on */
    NEXT_ROW = 1,
    PATTERN_WORDS = AFTER_PATTERN_BYTES / 2,
    SPACE_CODE = 0x20,                  /* a pattern line's code that draws nothing */
    BLANK_CODE = 0xE0,                  /* a font code's high byte for the blank glyph */
    RISE_SPEED = -0x60,                 /* up three eighths of a dot a frame: the original's bytes $FF and $A0 */
    WRITE_WAIT = 0x12,
    STATE_START = 0,
    STATE_WRITE = 1,
    STATE_SHOW = 2,
    STATE_RISE = 3,
    STATE_END = 4,
    TEXT_STATES = 5                     /* the disc's table of the five steps' addresses, after the routine's first $12 bytes */
};

static uint8_t buffer[GLYPH_BYTES];     /* the glyph buffer the glyph being drawn is in  */
STATE_KEEP(buffer);

const uint8_t *menu_scene_glyph_buffer(unsigned *bytes)
{
    *bytes = sizeof buffer;
    return buffer;
}

/*
 * @routine 267C:180 Scene58TextGlyphVramAddress
 * @routine 2704:092 Scene5ATextGlyphVramAddress
 * WHAT IT DOES: The tile word of the glyph's place: the line place's tile word (by the object's start argument), four tiles on
 * (one 64 word column) for each glyph of the line written, plus `row` words (zBiosAl) and `plane` words (zTemp08).
 * HOW: The sum of the place and the offsets.
 */
static TileWord glyph_place(unsigned scene, const Object *o, unsigned row, unsigned plane)
{
    TileWord base = scene_after_text_place(scene, o->start_arg);
    TileWord place = { base.tile + OBJECT_OWN(const AfterObject, o)->text_glyph * CELL_TILES, base.word + row + plane };

    return place;
}

/*
 * (the part of Scene58TextDrawGlyph and Scene5ATextDrawGlyph that does each of their four ORs of rows into the patterns)
 * WHAT IT DOES: ORs `bytes` of the glyph buffer, a row of two bytes (the first the left eight dots) to a word, into the
 * words from the tile word `at`.
 */
static void or_rows(TileWord at, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; i += 2) {
        unsigned word = at.word + i / 2;
        uint16_t value = (uint16_t)(tile_word(at.tile, word) | buffer[i] << 8 | buffer[i + 1]);

        tile_words_put(at.tile, word, &value, 1);
    }
}

/*
 * @routine 267C:170 Scene58TextShiftGlyph
 * @routine 2704:082 Scene5ATextShiftGlyph
 * WHAT IT DOES: Shifts the glyph buffer right by one bit, a row (a word) at a time.
 */
static void shift_glyph(void)
{
    for (unsigned i = 0; i < GLYPH_BYTES; i += 2) {
        unsigned word = (unsigned)buffer[i] << 8 | buffer[i + 1];

        word >>= 1;
        buffer[i] = (uint8_t)(word >> 8);
        buffer[i + 1] = (uint8_t)word;
    }
}

/*
 * @routine 267C:0E6 Scene58TextDrawGlyph
 * @routine 2703:7F8 Scene5ATextDrawGlyph
 * WHAT IT DOES: Draws the 16 by 16 glyph in the buffer into the sprite pattern at the glyph's place: its rows ORed into the
 * first plane, and again a row lower into the second plane (a row short); then the glyph shifted a bit to the right and ORed
 * into the second plane twice, level and a row lower.
 */
static void draw_glyph(unsigned scene, const Object *o)
{
    or_rows(glyph_place(scene, o, 0, 0), GLYPH_BYTES);
    or_rows(glyph_place(scene, o, NEXT_ROW, LOWER_PLANE), LOWER_BYTES);
    shift_glyph();
    or_rows(glyph_place(scene, o, 0, LOWER_PLANE), GLYPH_BYTES);
    or_rows(glyph_place(scene, o, NEXT_ROW, LOWER_PLANE), LOWER_BYTES);
}

/*
 * @routine 267C:0A4 Scene58TextLineDone
 * @routine 2703:7B6 Scene5ATextLineDone
 * WHAT IT DOES: At the end of a line: the line's first byte becomes the object's X low, its Y high and glyph count are
 * cleared, and the state goes on.
 */
static void line_done(Object *o, const AfterTextLine *line)
{
    object_set_px_x_in_screen(o, line->x);      /* the original stores X's low byte alone */
    object_set_y_screen(o, 0);                          /* and 0 in Y's high byte */
    TEXT_GLYPH(o) = 0;
    o->state++;
}

/*
 * @routine 267B:7C7 Scene58TextStart
 * @routine 2703:6D9 Scene5ATextStart
 * WHAT IT DOES: State 0: blanks the line's place ($400 words), gives the object a rising speed, takes the
 * line TEXT_LINE names (its attribute from the line's second byte), sets a wait of $12 and goes on a state.
 */
static void text_start(unsigned scene, Object *o)
{
    const AfterTextLine *line = scene_after_text_line(scene, TEXT_LINE(o));
    TileWord place = scene_after_text_place(scene, o->start_arg);

    tile_words_fill(place.tile, place.word, 0, PLACE_WORDS);
    o->vy = RISE_SPEED;
    o->sprite_attr = line->attribute;
    TEXT_WAIT(o) = WRITE_WAIT;
    o->state++;
}

/*
 * @routine 267C:01D Scene58TextPatterns
 * @routine 2703:72F Scene5ATextPatterns
 * @routine 267C:019 Scene58TextSkipSpace
 * @routine 2703:72B Scene5ATextSkipSpace
 * WHAT IT DOES: One glyph of a line drawn from the overlay's patterns: a code $20 is passed (the glyph count goes on); any
 * other code's pattern (64 words) is copied to the glyph's place. When the next code has bit 7 set the line is done.
 */
static void write_patterns(unsigned scene, Object *o, const AfterTextLine *line)
{
    unsigned code;
    const AfterPattern *pattern;
    TileWord place;

    if (TEXT_GLYPH(o) >= line->count) {       /* a fault: the line is done */
        fault("TextPatterns", "glyph", TEXT_GLYPH(o), line->count);
        line_done(o, line);
        return;
    }
    code = line->patterns[TEXT_GLYPH(o)];
    if (code == SPACE_CODE) {
        TEXT_GLYPH(o)++;
        return;
    }
    pattern = scene_after_text_pattern(code);
    if (pattern != 0) {
        place = glyph_place(scene, o, 0, 0);
        tile_words_put(place.tile, place.word, pattern->words, PATTERN_WORDS);
    }
    TEXT_GLYPH(o)++;
    /* the line ends where the original found the next code with bit 7 set: the generated line holds the codes before it */
    if (TEXT_GLYPH(o) == line->count)
        line_done(o, line);
}

/*
 * @routine 267C:059 Scene58TextWrite
 * @routine 2703:76B Scene5ATextWrite
 * @routine 267C:0B7 Scene58TextBlankGlyph
 * @routine 2703:7C9 Scene5ATextBlankGlyph
 * @routine 267C:094 Scene58TextNextGlyph
 * @routine 2703:7A6 Scene5ATextNextGlyph
 * WHAT IT DOES: State 1: counts the wait down and takes the line again. A line the attribute marks is drawn from patterns.
 * Otherwise the next code of the line (two bytes, the high byte first) is looked up in the card's 16-dot font into the glyph
 * buffer (a code the font does not hold leaves the buffer as the last glyph left it; a high byte $E0 is the blank glyph) and
 * drawn, and the line is done when the next code's high byte is 0.
 */
static void text_write(unsigned scene, Object *o)
{
    const AfterTextLine *line = scene_after_text_line(scene, TEXT_LINE(o));
    unsigned code;

    TEXT_WAIT(o)--;
    if (line->patterns != 0) {                          /* a line the attribute's bit 7 marks: the generator gives only those their patterns */
        write_patterns(scene, o, line);
        return;
    }
    if (TEXT_GLYPH(o) >= line->count) {       /* a fault: the line is done */
        fault("TextWrite", "glyph", TEXT_GLYPH(o), line->count);
        line_done(o, line);
        return;
    }
    code = line->glyphs[TEXT_GLYPH(o)];
    dev_record_glyph_writer(DEV_GLYPH_SCENE);
    if ((code >> 8) == BLANK_CODE) {
        memcpy(buffer, scene_after_blank_glyph(scene), GLYPH_BYTES);
    } else {
        uint8_t glyph[GLYPH_BYTES];

        if (npce_font_glyph(menu_font(FONT_DOTS), (uint16_t)code, glyph))
            memcpy(buffer, glyph, GLYPH_BYTES);
    }
    draw_glyph(scene, o);
    TEXT_GLYPH(o)++;
    /* the line ends where the original found the next code's high byte 0: the generated line holds the codes before it */
    if (TEXT_GLYPH(o) == line->count)
        line_done(o, line);
}

/*
 * @routine 267C:1C7 Scene58TextShow
 * @routine 2704:0D9 Scene5ATextShow
 * WHAT IT DOES: State 2: counts the wait down; at zero the object takes the sprite frame and sprite set its start argument
 * names, and the state goes on.
 */
static void text_show(unsigned scene, Object *o)
{
    if (--TEXT_WAIT(o) != 0)
        return;
    o->frame = scene_after_text_frame(scene, o->start_arg);
    o->sprite_set = scene_after_text_sprite_set(scene, o->start_arg);
    o->state++;
}

/*
 * @routine 267B:7AB Scene58TextObject
 * @routine 2703:6BD Scene5ATextObject
 * @routine 267C:0B6 Scene58TextReturn
 * @routine 2703:7C8 Scene5ATextReturn
 * @routine 267C:1C3 Scene58TextRise
 * @routine 2704:0D5 Scene5ATextRise
 * @routine 267C:1DF Scene58TextEnd
 * @routine 2704:0F1 Scene5ATextEnd
 * WHAT IT DOES: Kind 1: runs the step of the object's state: 0 start, 1 write, 2 show, 3 rise (moves by its Y speed, and
 * stays in the state until the cycle that started it empties the slot), 4 clear. The disc's table of steps has five words; a
 * state past them would run the bytes after it, so it stops.
 */
void after_text_object(unsigned scene, unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case STATE_START:
        text_start(scene, o);
        break;
    case STATE_WRITE:
        text_write(scene, o);
        break;
    case STATE_SHOW:
        text_show(scene, o);
        break;
    case STATE_RISE:
        object_apply_velocity_y(object);
        break;
    case STATE_END:
        object_clear(object);
        break;
    default:
        fault("SceneTextObject", "state", o->state, TEXT_STATES);
        break;
    }
}
