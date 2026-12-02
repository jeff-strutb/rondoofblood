/*
 * stage5_a.c: zStage 5's pictures, walls, columns, stones, banner, backdrop, platform and exit (the record's stage05_objects_a.c,
 * runs A8BC to B546, SparkOfRow093E of 093E, and the small kinds of enemies_stage05_temp.c that lie with them): kinds $20, $21, $22,
 * $24, $29, $31, $32, $33, $34, $35, $37, $3A, $40, $42, $43, $44 and $47. The tile piece, kind $17, is in stage5_a_tile.c.
 *
 * The kinds' own bytes: work_d a count (the record's piece_next), work_e a wait or a text's low address (piece_place), work_f a text's
 * high address (swoop_speed_lo), work_g a wait (swoop_speed_hi).
 */
#include <string.h>

#include "audio/audio.h"
#include "data/menu_tables.h"
#include "data/stage5_a_tables.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage5.h"
#include "object/stage5_a.h"
#include "object/stage5_b1.h"
#include "object/stage5_c.h"
#include "system/channels.h"
#include "system/tile_script.h"
#include "video/video.h"

#define NEXT(o) ((o)->work_d)
#define PLACE(o) ((o)->work_e)
#define TEXT_HIGH(o) ((o)->work_f)
#define WAIT(o) ((o)->work_g)

#define SPRITE_SET_PICTURES 0x06u
#define SCRIPT_KIND_ONE 1u
#define SCRIPT_VANISH 0x88u
#define SCRIPT_BANNER 0x86u
#define SCRIPT_SLOT_BANNER 5u
#define LIST_CHANNEL_WAVE 5u
#define LIST_KIND_THREE 3u
#define FREE_FIRST 0x30u                /* FindFreeSlotFrom30: slots $30 to $3F */
#define FREE_END 0x40u
#define KIND_STONE 0x37u
#define KIND_SPARK 0x9Cu
#define KIND_SHARD 0x8Bu
#define KIND_CHILD 0x2Eu
#define KIND_BREAKABLE_BECOMES_UNUSED 0u
#define SOUND_COLUMN 0x91u
#define SOUND_SPARK 0x18u
#define SOUND_GLYPH 0x3Bu
#define SOUND_THROWN 0x91u
#define TILE_WALL_WHOLE 0x4Du           /* the tile that says the wall is still whole */
#define SCRIPT_WALL_WHOLE 0x0Fu
#define SCRIPT_WALL_BROKEN 0x16u
#define SCRIPT_COLUMN_WHOLE 0x04u
#define WALL_TILE_PLACE 0x0331u         /* the VRAM word the wall looks at, plus its argument doubled */
#define COLUMN_STANDS_TILE 0x15u
#define STONES_DROPPED 6u               /* five and the count's zero */
#define CARRIED_LIFT 0xE6u              /* the Y speed high that lifts the carried child: -$1A00 */
#define PLATFORM_LINE 0xA0u
#define BANNER_X 0xD0u
#define BANNER_Y 0x16u
#define WAVE_RUNS 12u
#define WAVE_WORDS 8u
#define GLYPH_WORDS 64u
#define GLYPH_CANVAS 32u
#define FONT_DOTS 12                    /* the font's size the card was asked for (the banner's size byte 1) */


/*
 * @routine 093A:689 PictureByArgument093A
 * WHAT IT DOES: State 0 loads the record with the frame start_arg, sprite set 6.
 * WAITS: no.
 */
void stage5_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = SPRITE_SET_PICTURES;
}

/*
 * @routine 093B:0F6 StartWithFrame1A
 * WHAT IT DOES: The first time the object runs (state 0), starts it from its record and gives it frame $1A; later states leave it
 * alone.
 * WAITS: no.
 */
void stage5_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = 0x1A;
}

/*
 * @routine 093A:69D StartScriptAndVanish093A
 * WHAT IT DOES: Starts script $88 in the slot start_arg names, records the event and clears the object.
 * WAITS: no.
 */
void stage5_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    script_slot_start(o->start_arg, SCRIPT_KIND_ONE, SCRIPT_VANISH);
    (void)record_object_event(slot);
    object_clear(slot);
}

/*
 * @routine 093A:6B1 ContactPicture093A
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $25; then checks the player against a box $14 by $40.
 * WAITS: no.
 */
void stage5_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_PICTURES;
        o->frame = 0x25;
    }
    (void)object_contact_with_player(slot, 0x14, 0x40);
}

/*
 * @routine 093B:525 LoomingPicture093A
 * WHAT IT DOES: Is PictureByArgument093A, drawn with attribute $87 and loop flag bit 1; at X $01xx past $17F wraps to the left.
 * WAITS: no.
 */
void stage5_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage5_kind_20(slot);
    o->sprite_attr = 0x87;
    o->loop_flags |= 0x02;
    if (o->x_hi != 0x01)
        return;
    if ((o->x_lo & 0x80u) == 0)
        return;
    o->x_hi = 0xFF;
}

/*
 * @routine 093B:4C3 ShowOnScreenAndWrapX
 * WHAT IT DOES: The first time the object runs (state 0) starts it from its record. After that it sets frame 2, hides it (frame 0)
 * when its screen X is past the first seven screens, and, while the scroll moves, wraps the object's X by $80 across the page
 * boundary at either end of the level (X high $FF with low under $E0 to high 1, or high 1 with low from $20 up to high $FF), by the
 * scroll's direction.
 * WAITS: no.
 */
void stage5_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned low;
    unsigned screen;
    uint8_t speed;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    o->frame = 2;
    low = (unsigned)o->x_lo + g.scroll_x_lo[0];
    screen = (unsigned)o->x_hi + g.x_hi_screen[0] + (low > 0xFFu ? 1u : 0u);
    if ((uint8_t)screen >= 7 && ((uint8_t)low & 0x80u) != 0)
        o->frame = 0;
    speed = g.speed_x[0];
    if (speed == 0)
        return;
    if ((speed & 0x80u) == 0) {
        if (o->x_hi != 0xFF || o->x_lo >= 0xE0)
            return;
        o->x_lo = (uint8_t)(o->x_lo + 0x80u);
        o->x_hi = 1;
        return;
    }
    if (o->x_hi != 1 || o->x_lo < 0x20)
        return;
    o->x_lo = (uint8_t)(o->x_lo + 0x80u);
    o->x_hi = 0xFF;
}

/*
 * @routine 093D:7A0 StartThenBlinkAndExpire
 * WHAT IT DOES: The first time (state 0) starts the object from its record and sets work_e to $10. After that it counts work_e down,
 * removing the object at zero; otherwise it shows frame 0, or its work_d as the frame on every fourth count.
 * WAITS: no.
 */
void stage5_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        PLACE(o) = 0x10;
        return;
    }
    if (--PLACE(o) == 0) {
        object_clear(slot);
        return;
    }
    o->frame = 0;
    if ((PLACE(o) & 0x03u) == 0)
        o->frame = NEXT(o);
}

/*
 * @routine 093D:76B StartWithFrameAndFace, 093D:78C CountdownThenFallOrBecomeType9B
 * WHAT IT DOES: The first time (state 0) starts the object from its record, gives it a frame from a table by its work_d, and turns its
 * X speed round when the player is on its left. Later it counts work_e down; at zero it becomes a kind $9B in state 0, else gravity
 * pulls it down and it moves.
 * WAITS: no.
 */
void stage5_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (--PLACE(o) == 0) {
            o->kind = 0x9B;
            o->state = 0;
            return;
        }
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->frame = stage5_face_frame(NEXT(o));
    if ((object_side_of_player(slot) & 0x01u) != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 093C:5C4 StartThenAnimateAndExpire
 * WHAT IT DOES: The first time (state 0) starts the object from its record, sets its sprite set to its work_d plus 3 and work_e to
 * $28. After that it animates along the list its work_d picks and counts work_e down; at zero the object removes itself, otherwise it
 * goes on as FollowParentYAndLeave.
 * WAITS: no.
 */
void stage5_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = (uint8_t)(NEXT(o) + 3u);
        PLACE(o) = 0x28;
        return;
    }
    (void)object_step_frames(slot, stage5_expire_list((uint8_t)(NEXT(o) << 1)));
    if (--PLACE(o) == 0) {
        object_clear(slot);
        return;
    }
    stage5_follow_parent_y_and_leave(slot);
}

/*
 * @routine 093B:0CF ExitWhenDoorHit093A
 * WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit of 1 or 2 sets the stage's field $8C to $80 plus
 * start_arg and sub-step 3.
 * WAITS: no.
 */
void stage5_exit_when_door_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03)
        return;
    g.stage_field_8c = (uint8_t)(0x80u | o->start_arg);
    g.sub_step = 0x03;
}

void stage5_kind_24(unsigned slot)
{
    stage5_exit_when_door_hit(slot);
}

/* @routine 093A:6D8 DrawWallScript093A, 093A:6D6 DrawWallWhole093A: the tile script `base` plus start_arg. */
static void draw_wall_script(const Object *o, uint8_t base)
{
    draw_tile_script((uint8_t)(base + o->start_arg), 0);
}

/*
 * @routine 093B:1E4 FallStone093A
 * WHAT IT DOES: Checks the player (box $0C by $1D), falls a little faster, and is cleared past the first screen.
 * WAITS: no.
 */
static void fall_stone(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t speed;

    (void)object_contact_with_player(slot, 0x0C, 0x1D);
    speed = o->vy_lo;
    o->vy_lo = (uint8_t)(speed + 0x14u);
    if (speed >= 0xEC)
        o->vy_hi++;
    object_apply_velocity(slot);
    if (o->y_hi != 0)
        object_clear(slot);
}

/*
 * @routine 093A:6E0 BreakableWallBroken093A
 * WHAT IT DOES: State 1: while the tiles beneath are not the wall's, redraws it; a hit of 1 or 2 shows the broken frame and waits $20.
 * State 2 counts and draws script $16 plus the argument. Later states fall.
 * WAITS: no.
 */
static void wall_broken(unsigned slot, uint8_t state)
{
    Object *o = &g.objects[slot];

    if (state == 1) {
        uint16_t place = (uint16_t)(WALL_TILE_PLACE + (o->start_arg << 1));

        for (unsigned i = 0; i < 2; i++)
            if ((uint8_t)vram_read((uint16_t)(place + i)) == TILE_WALL_WHOLE) {
                draw_wall_script(o, SCRIPT_WALL_WHOLE);
                return;
            }
        if (o->hit_taken == 0 || o->hit_taken >= 0x03)
            return;
        o->frame = stage5_wall_broken_frame(o->start_arg);
        NEXT(o) = 0x20;
        o->state++;
        return;
    }
    if (state == 2) {
        if (--NEXT(o) != 0)
            return;
        draw_wall_script(o, SCRIPT_WALL_BROKEN);
        o->state++;
    }
    fall_stone(slot);
}

/*
 * @routine 093A:6CE BreakableWall093A
 * WHAT IT DOES: State 0 loads the record and draws it whole; later states are BreakableWallBroken093A's.
 * WAITS: no.
 */
void stage5_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        wall_broken(slot, o->state);
        return;
    }
    (void)object_load_record(slot);
    draw_wall_script(o, SCRIPT_WALL_WHOLE);
}

/* @routine 093B:10C DrawColumnWhole093A: four pieces left: draws tile script 4 plus start_arg. */
static void draw_column_whole(Object *o)
{
    NEXT(o) = 0x04;
    draw_tile_script((uint8_t)(SCRIPT_COLUMN_WHOLE + o->start_arg), 0);
}

/*
 * @routine 093B:119 CrumbleColumnByTile093A
 * WHAT IT DOES: State 1: redraws it whole while the tile beneath is $15 or more; below X $E0 goes on with a wait of $10. State 2
 * crumbles one piece per wait with sound $91, then drops six kind $37 stones and records the event. State 3 draws the stump and
 * clears itself.
 * WAITS: no.
 */
static void crumble_column(unsigned slot, uint8_t state)
{
    Object *o = &g.objects[slot];

    if (state == 1) {
        uint8_t row = (uint8_t)((o->start_arg >> 1) & 0x06u);

        if ((uint8_t)vram_read(stage5_column_place(row)) >= COLUMN_STANDS_TILE) {
            draw_column_whole(o);
            return;
        }
        if (o->x_hi != 0 || o->x_lo >= 0xE0)
            return;
        o->state++;
        PLACE(o) = 0x10;
        return;
    }
    if (state != 2) {
        draw_tile_script(o->start_arg, 0);
        object_clear(slot);
        return;
    }
    if (--PLACE(o) != 0)
        return;
    NEXT(o)--;
    if (NEXT(o) != 0)
        draw_tile_script((uint8_t)(NEXT(o) + o->start_arg), 0);
    sound_play(SOUND_COLUMN);
    if (NEXT(o) != 0) {
        PLACE(o) = 0x10;
        return;
    }
    for (unsigned stone = STONES_DROPPED; stone-- > 0;) {
        int found = object_find_free(FREE_FIRST, FREE_END);

        if (found < 0)
            break;
        object_start_at_place(KIND_STONE, slot, (unsigned)found);
        g.objects[found].start_arg = (uint8_t)stone;
    }
    o->state++;
    (void)record_object_event(slot);
}

/*
 * @routine 093B:104 CrumblingColumn093A
 * WHAT IT DOES: State 0 loads the record and draws it whole; later states are CrumbleColumnByTile093A's.
 * WAITS: no.
 */
void stage5_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        crumble_column(slot, o->state);
        return;
    }
    (void)object_load_record(slot);
    draw_column_whole(o);
}

/*
 * @routine 093B:1A5 FallingStone093A
 * WHAT IT DOES: State 0 loads the record as sprite set 6, its frame and place offsets and Y speed by argument; later falls.
 * WAITS: no.
 */
void stage5_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t stone;
    unsigned sum;

    if (o->state != 0) {
        fall_stone(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = SPRITE_SET_PICTURES;
    stone = o->start_arg;
    o->frame = (uint8_t)(stone + 0x14u);
    sum = (unsigned)stage5_stone_x_offset(stone) + o->x_lo;
    o->x_lo = (uint8_t)sum;
    o->x_hi = (uint8_t)(0xFFu + o->x_hi + (sum > 0xFFu ? 1u : 0u));
    sum = (unsigned)stage5_stone_y_offset(stone) + o->y_lo;
    o->y_lo = (uint8_t)sum;
    if (sum > 0xFFu)
        o->y_hi++;
    o->vy_lo = stage5_stone_speed(stone);
}

/*
 * @routine 093B:24C CopyWaveColumns093A
 * WHAT IT DOES: Copies twelve eight-word runs between video addresses: from the addresses of the list for the phase's low bits, to the
 * table of destinations turned by the phase's high bits.
 * WAITS: no.
 */
static void copy_wave_columns(uint8_t phase)
{
    uint8_t turn = (uint8_t)(phase >> 3);

    for (uint8_t index = 0; index < WAVE_RUNS; index++) {
        uint16_t words[WAVE_WORDS];
        uint16_t from = stage5_wave_source(phase, index);
        uint8_t run = (uint8_t)((uint8_t)((index + turn) & 0x03u) | (index & 0xFCu));

        for (unsigned i = 0; i < WAVE_WORDS; i++)
            words[i] = vram_read((uint16_t)(from + i));
        vram_write(stage5_wave_destination((uint8_t)(run << 1)), words, WAVE_WORDS);
    }
}

/*
 * @routine 093B:21A WavingBackdrop093A
 * WHAT IT DOES: State 0 with argument 0 starts list channel 5 as kind 3 with list 0; loads the record. Then draws the wave of rows by
 * the second plane's scroll.
 * WAITS: no.
 */
void stage5_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t low, borrow;
    uint8_t high, phase;

    if (o->state == 0) {
        if (o->start_arg == 0)
            list_channel_start(LIST_CHANNEL_WAVE, LIST_KIND_THREE, 0x00);
        (void)object_load_record(slot);
    }
    low = (uint8_t)(g.scroll_x_frac[1] - g.step_x_lo[1]);
    borrow = g.scroll_x_frac[1] < g.step_x_lo[1];
    high = (uint8_t)(g.scroll_x_lo[1] - g.step_x_hi[1] - borrow);
    phase = (uint8_t)((high + 0x08u + (low >> 7)) & 0x1Fu);
    copy_wave_columns(phase);
}

/*
 * @routine 093B:001 ClearBannerArea093A
 * WHAT IT DOES: Clears $400 video words from $0C00.
 * WAITS: no.
 */
static void clear_banner_area(void)
{
    vram_fill(0x0C00, 0, 0x400);
}

/*
 * @routine 093B:022 WriteBannerGlyph093A
 * WHAT IT DOES: Takes the font's glyph for the Shift-JIS pair at the text's address, shifts its lines three pixels, and writes it at
 * the video place for work_d, its shadow plane half a line on.
 * WAITS: no.
 */
static void write_banner_glyph(const Object *o, uint16_t text)
{
    uint8_t *buffer = g.stage_mask_buffer;
    uint8_t glyph[GLYPH_CANVAS];
    uint16_t words[GLYPH_WORDS];
    unsigned n = 0;
    uint16_t code = (uint16_t)(stage5_text_byte(text) << 8 | stage5_text_byte((uint16_t)(text + 1u)));

    if (npce_font_glyph(menu_font(FONT_DOTS), code, glyph))
        memcpy(buffer + 2, glyph, GLYPH_CANVAS);
    buffer[0] = 0;
    buffer[1] = 0;
    for (unsigned i = 0; i != 0x20; i += 2) {                   /* each line shifted right three dots */
        unsigned pair = (unsigned)(buffer[i] << 8 | buffer[i + 1]) >> 3;

        buffer[i] = (uint8_t)(pair >> 8);
        buffer[i + 1] = (uint8_t)pair;
    }
    for (unsigned i = 0; i != 0x20; i += 2)
        words[n++] = (uint16_t)(buffer[i] << 8 | buffer[i + 1]);
    words[n++] = 0;
    for (unsigned i = 0x22; i != 0x40; i += 2) {                /* the lines again, half a line on: the buffer from its start */
        uint8_t hi = buffer[i - 0x22], lo = buffer[i - 0x21];

        words[n++] = (uint16_t)((hi >> 1) << 8 | (uint8_t)((lo >> 1) | ((hi & 0x01u) << 7)));
    }
    while (n < GLYPH_WORDS)
        words[n++] = 0;
    vram_write(stage5_glyph_place((uint8_t)(NEXT(o) << 1)), words, GLYPH_WORDS);
}

/*
 * @routine 093A:745 BannerSpelledOut093A
 * WHAT IT DOES: State 0 loads the record, starts script $86 in slot 5, clears the banner's video area and takes the text's address by
 * argument. State 1 writes one character every eighth frame until the text's zero, sounding $3B except for Shift-JIS $8140. Then
 * counts $40 and clears itself.
 * WAITS: no.
 */
void stage5_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        uint16_t text;

        (void)object_load_record(slot);
        script_slot_start(SCRIPT_SLOT_BANNER, SCRIPT_KIND_ONE, SCRIPT_BANNER);
        clear_banner_area();
        o->x_lo = BANNER_X;
        o->y_lo = BANNER_Y;
        text = stage5_banner_text((uint8_t)(o->start_arg << 1));
        PLACE(o) = (uint8_t)text;
        TEXT_HIGH(o) = (uint8_t)(text >> 8);
        return;
    }
    if (o->state == 1) {
        uint16_t text = (uint16_t)(TEXT_HIGH(o) << 8 | PLACE(o));
        uint8_t first;

        if ((g.wave_counter & 0x07u) != 0)
            return;
        first = stage5_text_byte(text);
        if (first == 0) {
            WAIT(o) = 0x40;
            o->state++;
            return;
        }
        if (first != 0x81 || stage5_text_byte((uint16_t)(text + 1u)) != 0x40)
            sound_play(SOUND_GLYPH);
        write_banner_glyph(o, text);
        NEXT(o)++;
        text = (uint16_t)(text + 2u);
        PLACE(o) = (uint8_t)text;
        TEXT_HIGH(o) = (uint8_t)(text >> 8);
        return;
    }
    if (--WAIT(o) == 0)
        object_clear(slot);
}

/*
 * @routine 093B:423 CarryChild093A
 * WHAT IT DOES: While the object start_arg (without bit 7) names is kind $2E under state 3: places it here, clears it off the first
 * screen, else lifts it at -$1A00.
 * WAITS: no.
 */
static void carry_child(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned child = o->start_arg & 0x7Fu;
    Object *c = &g.objects[child];

    if (c->kind != KIND_CHILD || c->state >= 0x03)
        return;
    object_copy_place(slot, child);
    if (c->y_hi != 0) {
        object_clear(child);
        return;
    }
    c->vy_hi = CARRIED_LIFT;
    object_apply_velocity_y(child);
}

/*
 * @routine 093B:3EF ThrowWhenStruck093A
 * WHAT IT DOES: Holds the object it carries; five hits throw a kind $8B object, record the event, sound $91 and wait $40.
 * WAITS: no.
 */
static void throw_when_struck(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    carry_child(slot);
    if ((o->start_arg & 0x80u) != 0 || o->hit_taken < 0x05)
        return;
    found = object_find_free(FREE_FIRST, FREE_END);
    if (found < 0)
        return;
    object_start_at_place(KIND_SHARD, slot, (unsigned)found);
    g.objects[found].vy_hi = 0xFB;
    g.objects[found].invuln_timer = 0x16;
    (void)record_object_event(slot);
    sound_play(SOUND_THROWN);
    NEXT(o) = 0x40;
    o->state++;
}

/*
 * @routine 093E:643 SparkOfRow093E
 * WHAT IT DOES: Starts a kind $9C spark in a free slot with sound $18 and the row's X speed, and moves it.
 * WAITS: no.
 */
void stage5_spark_of_row(unsigned slot, unsigned row)
{
    int found = object_find_free(FREE_FIRST, FREE_END);

    if (found < 0)
        return;
    object_start_at_place(KIND_SPARK, slot, (unsigned)found);
    sound_play(SOUND_SPARK);
    g.objects[found].vx_hi = stage5_spark_speed((uint8_t)(row << 1));
    object_apply_velocity((unsigned)found);
}

/*
 * @routine 093B:44D FallCarryingThenBurst093A
 * WHAT IT DOES: Holds the child, falls, and counts out; at eight counts on the way sparks.
 * WAITS: no.
 */
static void fall_carrying_then_burst(unsigned slot)
{
    Object *o = &g.objects[slot];

    carry_child(slot);
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (--NEXT(o) == 0) {
        object_clear(slot);
        return;
    }
    for (uint8_t row = 0; row < 0x08; row++)
        if (NEXT(o) == stage5_carry_time(row)) {
            stage5_spark_of_row(slot, row);
            return;
        }
}

/*
 * @routine 093B:3D7 ByState093AB3D7
 * WHAT IT DOES: Goes to the state's handler: 0 nothing, 1 throws when struck, 2 falls carrying and bursts (the table has three).
 * WAITS: no.
 */
void stage5_kind_32(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 1: throw_when_struck(slot); break;
    case 2: fall_carrying_then_burst(slot); break;
    default: break;
    }
}

/*
 * @routine 093B:478 PlatformOnWater093A
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $1B and keeps its Y. Then floats toward Y $A0 with the player's weight
 * (box $18 by $1D), dipping once as they step on.
 * WAITS: no.
 */
void stage5_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_PICTURES;
        o->frame = 0x1B;
        PLACE(o) = o->y_lo;
        return;
    }
    stage5_float_to_line(PLATFORM_LINE, slot);
    if (!object_contact_with_player(slot, 0x18, 0x1D)) {
        NEXT(o) = 0;
        return;
    }
    if (NEXT(o) == 0 && o->y_lo == PLATFORM_LINE) {
        o->vy_hi = 0x01;
        o->vy_lo = 0xC0;
    }
    NEXT(o) = 0x01;
}
