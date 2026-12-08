/*
 * stage5_a.c: zStage 5's pictures, walls, columns, stones, banner, backdrop, platform and exit (the record's stage05_objects_a.c,
 * runs A8BC to B546, SparkOfRow093E of 093E, and the small kinds of enemies_stage05_temp.c that lie with them): kinds $20, $21, $22,
 * $24, $29, $31, $32, $33, $34, $35, $37, $3A, $40, $42, $43, $44 and $47. The tile piece, kind $17, is in stage5_a_tile.c.
 *
 * The kinds' own bytes: those of kinds $29, $34 and $35 are named in object/stage5_views.h, the others below.
 */
#include <string.h>

#include "audio/audio.h"
#include "data/menu_tables.h"
#include "data/stage5_a_tables.h"
#include "object/banner.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage5.h"
#include "object/stage5_a.h"
#include "object/stage5_b1.h"
#include "object/stage5_c.h"
#include "object/stage5_views.h"
#include "object/stage5_level.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/tile_script.h"
#include "video/picture_places.h"
#include "video/video.h"
#include "object/stage5_stop.h"

/* Kind $3A, the breakable wall; kind $32, the one that carries a child: one count each. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the wall: frames it waits broken before it falls; the carrier: frames it falls before it clears */
} Stage5Waiter;
OBJECT_OWN_FITS(Stage5Waiter);
#define WALL_WAIT(o) (OBJECT_OWN(Stage5Waiter, o)->wait)
#define CARRIER_WAIT(o) (OBJECT_OWN(Stage5Waiter, o)->wait)
/* Kind $22, the crumbling column. */
typedef OBJECT_OWN_VIEW {
    uint8_t pieces;                     /* pieces it has left */
    uint8_t wait;                       /* frames to its next crumble */
} CrumblingColumn;
OBJECT_OWN_FITS(CrumblingColumn);
#define COLUMN_PIECES(o) (OBJECT_OWN(CrumblingColumn, o)->pieces)
#define COLUMN_WAIT(o) (OBJECT_OWN(CrumblingColumn, o)->wait)
/* Kind $33, the banner. */
typedef OBJECT_OWN_VIEW {
    uint8_t glyphs;                     /* glyphs written (the glyph's place, and the glyph of its text it writes next) */
    uint8_t text;                       /* its text's number (stage5_banner_text) */
    uint8_t end_wait;                   /* frames it waits after its last glyph */
} Banner;
OBJECT_OWN_FITS(Banner);
#define BANNER_GLYPHS(o) (OBJECT_OWN(Banner, o)->glyphs)
#define BANNER_TEXT(o) (OBJECT_OWN(Banner, o)->text)
#define BANNER_END_WAIT(o) (OBJECT_OWN(Banner, o)->end_wait)
/* Kind $40, the platform on water. */
typedef OBJECT_OWN_VIEW {
    uint8_t stood_on;                   /* 1 while the player has been on it */
} WaterPlatform;
OBJECT_OWN_FITS(WaterPlatform);
#define PLATFORM_STOOD_ON(o) (OBJECT_OWN(WaterPlatform, o)->stood_on)

#define WAVE_HALF_PIXEL 0x0080u           /* half a pixel in the 8.8 scroll */
#define WAVE_PIXEL 0x0100u                /* a pixel in the 8.8 scroll */
#define WAVE_PHASE_OFFSET 8u
#define WAVE_PHASES 32u                   /* the wave's phase is five bits */
#define LEVEL_SEVENTH_SCREEN 0x0700u      /* the level position where the screen byte is 7 */
#define LEVEL_HALF_SCREEN 0x80u           /* the pixel within a screen whose bit 7 is set: $80 and over */
#define SPRITE_SET_PICTURES 0x06u
#define SCRIPT_KIND_ONE 1u
#define SCRIPT_VANISH 0x88u
#define SCRIPT_BANNER 0x86u
#define SCRIPT_SLOT_BANNER 5u
#define LIST_CHANNEL_WAVE 5u
#define LIST_KIND_THREE LIST_KIND_COPIES
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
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
#define SCRIPT_WALL_WHOLE 0x0Fu
#define SCRIPT_WALL_BROKEN 0x16u
#define SCRIPT_COLUMN_WHOLE 0x04u
#define BANNER_FIRST_TILE 0x0C0u        /* the banner's glyph cells, sixteen of them (the glyph places run from tile $C4): cleared from this tile */
#define BANNER_WORDS 0x400u
#define STONES_DROPPED 6u               /* five and the count's zero */
#define CARRIED_LIFT_VY (-0x1A00)       /* the Y speed that lifts the carried child */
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
    uint16_t x;

    stage5_kind_20(slot);
    o->sprite_attr = 0x87;
    o->loop_flags |= 0x02;
    x = object_px_x(o);
    if (x < 0x180 || x >= 0x200)        /* the pixel $0180 to $01FF: high byte 1 with the low byte from $80 */
        return;
    object_set_px_x(o, (uint16_t)(x - 0x200));      /* the high byte becomes $FF */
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
    uint16_t level_x;
    uint16_t x;
    int8_t speed;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    o->frame = 2;
    level_x = level_x_of(o);
    /* ShowOnScreenAndWrapX (enemies_stage05_temp.c:931-934): the screen byte of the sum is 7 or more AND bit 7 of its low byte is set.
       Not `level_x >= 0x0780`: the low byte is tested on every page ($0810 fails, $0780 passes). */
    if (level_x >= LEVEL_SEVENTH_SCREEN && level_in_screen(level_x) >= LEVEL_HALF_SCREEN)
        o->frame = 0;
    speed = g.speed_x[0];
    if (speed == 0)
        return;
    x = object_px_x(o);
    if (speed >= 0) {
        if (x < 0xFF00 || (uint8_t)x >= 0xE0)       /* high byte $FF with the low byte under $E0 */
            return;
        object_set_px_x(o, (uint16_t)(0x0100u | (uint8_t)(x + 0x80u)));     /* the low byte wraps alone, the high byte is 1 */
        return;
    }
    if (x < 0x100 || x >= 0x200 || (uint8_t)x < 0x20)       /* high byte 1 with the low byte from $20 */
        return;
    object_set_px_x(o, (uint16_t)(0xFF00u | (uint8_t)(x + 0x80u)));         /* the low byte wraps alone, the high byte is $FF */
}

/*
 * @routine 093D:7A0 StartThenBlinkAndExpire
 * WHAT IT DOES: The first time (state 0) starts the object from its record and sets its life to $10. After that it counts its life down,
 * removing the object at zero; otherwise it shows frame 0, or its frame as the frame on every fourth count.
 * WAITS: no.
 */
void stage5_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        SLASH_SHOT_LIFE(o) = 0x10;
        return;
    }
    if (--SLASH_SHOT_LIFE(o) == 0) {
        object_clear(slot);
        return;
    }
    o->frame = 0;
    if ((SLASH_SHOT_LIFE(o) & 0x03u) == 0)
        o->frame = SLASH_SHOT_FRAME(o);
}

/*
 * @routine 093D:76B StartWithFrameAndFace, 093D:78C CountdownThenFallOrBecomeType9B
 * WHAT IT DOES: The first time (state 0) starts the object from its record, gives it a frame from a table by its frame pick, and turns its
 * X speed round when the player is on its left. Later it counts its life down; at zero it becomes a kind $9B in state 0, else gravity
 * pulls it down and it moves.
 * WAITS: no.
 */
void stage5_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (--BURST_PIECE_LIFE(o) == 0) {
            o->kind = 0x9B;
            o->state = 0;
            return;
        }
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->frame = stage5_face_frame(BURST_PIECE_FACE(o));
    if (object_left_of_player(slot) != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 093C:5C4 StartThenAnimateAndExpire
 * WHAT IT DOES: The first time (state 0) starts the object from its record, sets its sprite set to its pick plus 3 and its life to
 * $28. After that it animates along the list its pick names and counts its life down; at zero the object removes itself, otherwise it
 * goes on as FollowParentYAndLeave.
 * WAITS: no.
 */
void stage5_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = (uint8_t)(EXPIRE_PICK(o) + 3u);
        EXPIRE_WAIT(o) = 0x28;
        return;
    }
    (void)object_play_list(slot, stage5_expire_list(EXPIRE_PICK(o)));
    if (--EXPIRE_WAIT(o) == 0) {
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
    g.exit_route = exit_route_arrived_with(o->start_arg);
    g.sub_step = 0x03;
}

void stage5_kind_24(unsigned slot)
{
    stage5_exit_when_door_hit(slot);
}

/* @routine 093A:6D8 DrawWallScript093A, 093A:6D6 DrawWallWhole093A: the tile script `base` plus start_arg. */
static void draw_wall_script(const Object *o, uint8_t base)
{
    draw_tile_script(o, (uint8_t)(base + o->start_arg), 0);
}

/*
 * @routine 093B:1E4 FallStone093A
 * WHAT IT DOES: Checks the player (box $0C by $1D), falls a little faster, and is cleared past the first screen.
 * WAITS: no.
 */
static void fall_stone(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, 0x0C, 0x1D);
    o->vy = (int16_t)(o->vy + 0x14);
    object_apply_velocity(slot);
    if (object_px_y(o) >= PAGE)
        object_clear(slot);
}

/*
 * @routine 093A:6E0 BreakableWallBroken093A
 * WHAT IT DOES: State 1: a hit of 1 or 2 shows the broken frame and waits $20. State 2 counts and draws script $16 plus the argument.
 * Later states fall.
 * The original first read the picture's tile at the wall's place and, when it was $4D (the background's tile, which the broken
 * script also draws), drew the whole wall again and went no further that frame. That read says "the wall's draw is not showing":
 * in the original the camera's ring paints the base tile over cells an object has drawn (the left frontier at 64 pixels before
 * the screen sweeps the object's own cells while it lives, down to 129 pixels before the screen), and the object repairs it. Here the
 * stage's cells keep what the object drew (state 0 drew it whole and nothing in the stage draws over those cells while the object
 * is in state 1), so the wall always shows and the read is not made. What the original shows a player is the same: the wall whole
 * wherever it is on the screen; only the frame of a repair (the cells are at least 64 pixels off the screen) loses a hit.
 * WAITS: no.
 */
static void wall_broken(unsigned slot, uint8_t state)
{
    Object *o = &g.objects[slot];

    if (state == 1) {
        if (o->hit_taken == 0 || o->hit_taken >= 0x03)
            return;
        o->frame = stage5_wall_broken_frame(o->start_arg);
        WALL_WAIT(o) = 0x20;
        o->state++;
        return;
    }
    if (state == 2) {
        if (--WALL_WAIT(o) != 0)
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
    COLUMN_PIECES(o) = 0x04;
    draw_tile_script(o, (uint8_t)(SCRIPT_COLUMN_WHOLE + o->start_arg), 0);
}

/*
 * @routine 093B:119 CrumbleColumnByTile093A
 * WHAT IT DOES: State 1: below X $E0 goes on with a wait of $10. (The original first read the picture's tile at the column's place and, when
 * it was $15 or more (the stump the background shows), drew the column whole again; as the wall's (wall_broken), that read says the object's
 * draw is not showing, which only the camera's ring paint over its cells causes, and here the cells keep the draw.) State 2
 * crumbles one piece per wait with sound $91, then drops six kind $37 stones and records the event. State 3 draws the stump and
 * clears itself.
 * WAITS: no.
 */
static void crumble_column(unsigned slot, uint8_t state)
{
    Object *o = &g.objects[slot];

    if (state == 1) {
        if (object_px_x(o) >= PAGE || object_px_x_in_screen(o) >= 0xE0)
            return;
        o->state++;
        COLUMN_WAIT(o) = 0x10;
        return;
    }
    if (state != 2) {
        draw_tile_script(o, o->start_arg, 0);
        object_clear(slot);
        return;
    }
    if (--COLUMN_WAIT(o) != 0)
        return;
    COLUMN_PIECES(o)--;
    if (COLUMN_PIECES(o) != 0)
        draw_tile_script(o, (uint8_t)(COLUMN_PIECES(o) + o->start_arg), 0);
    sound_play(SOUND_COLUMN);
    if (COLUMN_PIECES(o) != 0) {
        COLUMN_WAIT(o) = 0x10;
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

    if (o->state != 0) {
        fall_stone(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = SPRITE_SET_PICTURES;
    stone = o->start_arg;
    o->frame = (uint8_t)(stone + 0x14u);
    object_set_px_x(o, (uint16_t)(object_px_x(o) + stage5_stone_x_offset(stone)));      /* its offset on, and a screen back */
    object_set_px_y(o, (uint16_t)(object_px_y(o) + stage5_stone_y_offset(stone)));
    o->vy = stage5_stone_speed(stone);      /* the stream emptied the slot and the record writes no speed: the speed's whole part was 0 */
}

/*
 * @routine 093B:24C CopyWaveColumns093A
 * WHAT IT DOES: Copies twelve eight-word runs between places: from the places of the list for the phase's low bits, to the
 * table of destinations turned by the phase's high bits.
 * WAITS: no.
 */
static void copy_wave_columns(uint8_t phase)
{
    uint8_t turn = (uint8_t)(phase >> 3);

    for (uint8_t index = 0; index < WAVE_RUNS; index++) {
        uint16_t words[WAVE_WORDS];
        TileWord from = stage5_wave_source(phase, index);
        TileWord to;
        uint8_t run = (uint8_t)((uint8_t)((index + turn) & 0x03u) | (index & 0xFCu));

        to = stage5_wave_destination((uint8_t)(run << 1));
        for (unsigned i = 0; i < WAVE_WORDS; i++)
            words[i] = tile_word(from.tile, from.word + i);
        tile_words_put(to.tile, to.word, words, WAVE_WORDS);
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
    uint16_t wave_x;
    uint8_t phase;

    if (o->state == 0) {
        if (o->start_arg == 0)
            list_channel_start(LIST_CHANNEL_WAVE, LIST_KIND_THREE, 0x00);
        (void)object_load_record(slot);
    }
    wave_x = (uint16_t)((uint16_t)g.scroll_x[1] - (uint16_t)g.step_x[1]);   /* the scroll's pixel low byte and fraction less the 8.8 step */
    /* WavingBackdrop093A (stage05_objects_a.c:673-681): the pixel byte, plus 1 when the fraction byte's bit 7 is set (the ASL's carry), plus 8, in
       five bits: the pixel rounded to the nearest (the fraction's half added) and 8 on, modulo 32 (the byte wrap before the mask changes nothing) */
    phase = (uint8_t)((((uint16_t)(wave_x + WAVE_HALF_PIXEL)) / WAVE_PIXEL + WAVE_PHASE_OFFSET) % WAVE_PHASES);
    copy_wave_columns(phase);
}

/*
 * @routine 093B:001 ClearBannerArea093A
 * WHAT IT DOES: Clears $400 words of tiles from tile $0C0: the sixteen cells the banner's glyphs are written to.
 * WAITS: no.
 */
static uint8_t banner_live;

unsigned banner_alive(void)
{
    return banner_live;
}

void banner_end(void)
{
    banner_live = 0;
}

void banner_clear_area(void)
{
    banner_live = 1;
    tile_words_fill(BANNER_FIRST_TILE, 0, 0, BANNER_WORDS);     /* the patterns the banner's sprites show */
    /* The same $0C00..$0FFF words are rows 48 to 63 of the map, which the stage's camera draws whole columns of (reference
       object/stage05_objects_a.c:340-356, stage_loose_t_c.c:491-505 write them as VRAM words; vram_update.c:14 reads them as map): cleared
       here too, in the picture. The stage's terrain does not hold these rows: the original read them only as leftovers (a terrain read above
       the screen's top wraps into them). */
    map_fill(0, LOW_ROWS_FIRST_ROW, map_entry(0, 0), BANNER_WORDS);
}

/*
 * @routine 093B:022 WriteBannerGlyph093A
 * WHAT IT DOES: Takes the font's glyph for the Shift-JIS pair `code` the text is at, shifts its lines three pixels, and writes it at
 * the video place for the glyphs written so far, its shadow plane half a line on.
 * WAITS: no.
 */
void banner_write_glyph(uint16_t code, TileWord place)
{
    uint8_t *buffer = g.stage_mask_buffer;
    uint8_t glyph[GLYPH_CANVAS];
    uint16_t words[GLYPH_WORDS];
    unsigned n = 0;

    if (npce_font_glyph(menu_font(FONT_DOTS), code, glyph))
        memcpy(buffer + 2, glyph, GLYPH_CANVAS);
    buffer[0] = 0;
    buffer[1] = 0;
    for (unsigned i = 0; i != 0x20; i += 2) {                   /* each line shifted right three dots */
        unsigned pair = (unsigned)(buffer[i] << 8 | buffer[i + 1]) >> 3;           /* a picture line packed from its two bytes */

        buffer[i] = (uint8_t)(pair >> 8);
        buffer[i + 1] = (uint8_t)pair;
    }
    for (unsigned i = 0; i != 0x20; i += 2)
        words[n++] = (uint16_t)(buffer[i] << 8 | buffer[i + 1]);   /* a picture line packed from its two bytes */
    words[n++] = 0;
    for (unsigned i = 0x22; i != 0x40; i += 2) {                /* the lines again, half a line on: the buffer from its start */
        uint16_t line = (uint16_t)(buffer[i - 0x22] << 8 | buffer[i - 0x21]);       /* a picture line packed from its two bytes */

        words[n++] = (uint16_t)(line >> 1);
    }
    while (n < GLYPH_WORDS)
        words[n++] = 0;
    tile_words_put(place.tile, place.word, words, GLYPH_WORDS);
    /* and the same words as the map entries of rows 48 to 63 (see banner_clear_area); the glyph places lie inside $0C00..$0FFF */
    {
        unsigned first = (place.tile - LOW_ROWS_FIRST_TILE) * TILE_WORDS + place.word;
        MapPlace at = { first % LOW_ROWS_COLUMNS, LOW_ROWS_FIRST_ROW + first / LOW_ROWS_COLUMNS };

        for (unsigned i = 0; i < GLYPH_WORDS; i++) {
            npce_map_entry entry = map_entry_from_word(words[i]);

            /* The original's map holds the picture's words as they are, and its controller draws a map entry whose tile number is $800 or
               more as a blank tile: the tile cache of the numbers it has no video memory for is never written (reference: the measured
               core, hw_video/huc6270/vdc.cpp FixTileCache, VRAM writes past VRAM_Size dropped at 1191-1194). The engine has no such tile, so
               that cell is the blank tile by name. */
            map_put(at.column, at.row, entry.tile < TILE_COUNT ? entry : map_entry(PIXEL_BLANK_TILE, entry.palette));
            at = map_place_after(at, 1);
        }
    }
}

/*
 * @routine 093A:745 BannerSpelledOut093A
 * WHAT IT DOES: State 0 loads the record, starts script $86 in slot 5, clears the banner's video area and takes the text's number by
 * argument. State 1 writes one character every eighth frame until the text's zero, sounding $3B except for Shift-JIS $8140. Then
 * counts $40 and clears itself.
 * WAITS: no.
 */
void stage5_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        script_slot_start(SCRIPT_SLOT_BANNER, SCRIPT_KIND_ONE, SCRIPT_BANNER);
        banner_clear_area();
        /* only the pixels' low bytes are set: the screens and fractions are the lift platform's place it was started at (live) */
        object_set_px_x_in_screen(o, BANNER_X);
        object_set_px_y_in_screen(o, BANNER_Y);
        BANNER_TEXT(o) = stage5_banner_text((uint8_t)(o->start_arg << 1));
        return;
    }
    if (o->state == 1) {
        uint16_t code;

        if ((g.wave_counter & 0x07u) != 0)
            return;
        if (!stage5_text_code(BANNER_TEXT(o), BANNER_GLYPHS(o), &code)) {      /* the glyph written next is the text's glyph of that number */
            BANNER_END_WAIT(o) = 0x40;
            o->state++;
            return;
        }
        if (code != 0x8140)
            sound_play(SOUND_GLYPH);
        banner_write_glyph(code, stage5_glyph_place((uint8_t)(BANNER_GLYPHS(o) << 1)));
        BANNER_GLYPHS(o)++;
        return;
    }
    if (--BANNER_END_WAIT(o) == 0) {
        banner_end();
        object_clear(slot);
    }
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
    if (object_px_y(c) >= PAGE) {
        object_clear(child);
        return;
    }
    c->vy = CARRIED_LIFT_VY;       /* while the child is in states 0 to 2 nothing writes its Y speed but this: the fraction is 0 */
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
    g.objects[found].vy = (int16_t)0xFB00;      /* find_free emptied the slot: the fraction is 0 */
    g.objects[found].invuln_timer = 0x16;
    (void)record_object_event(slot);
    sound_play(SOUND_THROWN);
    CARRIER_WAIT(o) = 0x40;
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
    g.objects[found].vx = stage5_spark_speed(row);       /* find_free emptied the slot: the fraction is 0 */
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
    if (--CARRIER_WAIT(o) == 0) {
        object_clear(slot);
        return;
    }
    for (uint8_t row = 0; row < 0x08; row++)
        if (CARRIER_WAIT(o) == stage5_carry_time(row)) {
            stage5_spark_of_row(slot, row);
            return;
        }
}

/*
 * @routine 093B:3D7 ByState093AB3D7
 * WHAT IT DOES: Goes to the state's handler: 0 loads the record (the table names LoadObjectRecord, $40D2), 1 throws when struck, 2 falls
 * carrying and bursts (the table at $B3E9 has three).
 * WAITS: no.
 */
void stage5_kind_32(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;      /* the state table's first word is $40D2, LoadObjectRecord (093B:3E9 on the disc) */
    case 1: throw_when_struck(slot); break;
    case 2: fall_carrying_then_burst(slot); break;
    default:
        stage5_stop("stage5_kind_32 (093B:3D7)", "state", (unsigned)(g.objects[slot].state), 3u);
        break;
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
        return;
    }
    stage5_float_to_line(PLATFORM_LINE, slot);
    if (!object_contact_with_player(slot, 0x18, 0x1D)) {
        PLATFORM_STOOD_ON(o) = 0;
        return;
    }
    if (PLATFORM_STOOD_ON(o) == 0 && object_px_y_in_screen(o) == PLATFORM_LINE)
        o->vy = 0x01C0;
    PLATFORM_STOOD_ON(o) = 0x01;
}
