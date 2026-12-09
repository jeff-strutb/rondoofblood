/*
 * dev_record.c: the lockstep record (dev_record.h). Not part of the game: off unless RONDO_DEV_RECORD is in the environment.
 * A record is "FRAM", the update's number (32 bits), 8 KB laid out as the original's work RAM $2000-$3FFF with the
 * objects' fields in their columns and the globals at their addresses (all else zero), the sprite list as the SAT's 256
 * words, video memory $5000-$5FFF (0x1000 words) and $7C00-$7FFF (0x400), then the count of sound calls and a kind and value for each.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu/menu.h"
#include "system/dev_record.h"
#include "system/dev_stage.h"
#include "system/mode.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define RAM_FIRST 0x2000u
#define RAM_BYTES 0x2000u
#define SAT_WORDS 256u
#define VRAM_SLICE_FIRST 0x5000u        /* the slice of video memory recorded: the stage tally's board */
#define VRAM_SLICE_WORDS 0x1000u
#define GAUGE_SLICE_FIRST 0x7C00u
#define GAUGE_SLICE_WORDS 0x0400u
#define EVENTS_MAX 255u
#define SPRITE_Y_BIAS 0x40              /* the SAT's places, as object_sprites.c takes them off */
#define SPRITE_X_BIAS 0x20

static FILE *file;
static int opened;
static uint8_t events[EVENTS_MAX][2];
static unsigned event_count;
static uint32_t updates;

static FILE *record(void)
{
    if (!opened) {
        const char *path = getenv("RONDO_DEV_RECORD");

        opened = 1;
        if (path)
            file = fopen(path, "wb");
    }
    return file;
}

void dev_record_event(uint8_t kind, uint8_t value)
{
    if (record() && event_count < EVENTS_MAX) {
        events[event_count][0] = kind;
        events[event_count][1] = value;
        event_count++;
    }
}

static void put(uint8_t *ram, unsigned address, uint8_t value)
{
    ram[address - RAM_FIRST] = value;
}

/* The slots the scripts placed a list-playing object in (dev_record_list_object). */
static struct {
    bool holds;
    uint8_t kind;
} list_note[OBJECT_SLOTS];

void dev_record_list_object(unsigned slot, bool holds, uint8_t kind)
{
    if (slot >= OBJECT_SLOTS) {
        fprintf(stderr, "rondo: dev_record_list_object: slot %u is not an object slot\n", slot);
        exit(1);
    }
    list_note[slot].holds = holds;
    list_note[slot].kind = kind;
}

static void column(uint8_t *ram, unsigned address, unsigned slot, uint8_t value)
{
    put(ram, address + slot, value);
}

/* The port holds some values as an entry number where the original held a byte offset into its table (the table pass: the readers take
   the entry, no caller scales it). This image is the original's memory, so these fields are written back as the original held them.
   Each is for exactly the kind that holds the value, in the stages whose handler for the kind stores it:
   - stage 2's kind $3F (the overlay of stage 2, not its secret route): the start argument is the entry (0, 1, 2) of its list table,
     tools/tablegen/gen_object.c writes it halved; the original's is the word's byte offset (0, 2, 4);
   - kind $17 (the tile piece, a piece in every stage: object/stage2_tile.c, tile_piece_debris.c, stage5_a_tile.c) and stage 2's kind
     $42 (stage2_c_pieces.c): own byte 1 is the piece's record number; the original's is the record's offset, the number times 16;
   - stage 5's kind $26 (stage5_views.h Stage5GroupMark): own byte 6 is the piece's pick, 0 or 3 (generator: tools/tablegen/gen_stage5.c
     shared_piece_pick); the original's is 0 or 6;
   - stage 7's kind $3C (stage7_column.c) and stage 8's kind $52 (stage8_pillar.c): own byte 6 is the throw's way / the breath's variant,
     0 or 3 (the entry its turned lists are on); the original's is 0 or 6 (the byte offset of the turned lists' words). */
/* The kind the stage's dispatch runs for the slot: the object's kind is held with bit 7 set for some objects (the stream's kind $3F is held
   as $BF), and the dispatch's table is indexed by the kind less one in seven bits (object/stage2.c dispatch), so $BF runs $3F's code. */
static unsigned dispatched_kind(const Object *o)
{
    return o->kind == 0 ? 0u : ((o->kind - 1u) & 0x7Fu) + 1u;
}

static uint8_t recorded_start_arg(const Object *o)
{
    if (dispatched_kind(o) == 0x3F && dev_stage_number(g.stage) == 2)
        return (uint8_t)(o->start_arg * 2u);
    return o->start_arg;
}

/* Byte k of the own columns of object slot 86 or 87 as the original held the HUD's state there (hud/hud_internal.h's old views: slot 86
   the shown score as a little-endian number in bytes 0 to 3, then the shown stock, the blend's switch and its step; slot 87 the
   sequence's count, the script shown, the flag, the stock timer and the score blend's switch), the other bytes 0. */
static uint8_t recorded_hud_own(unsigned slot, unsigned k)
{
    const HudState *h = &g.hud;

    if (slot == HUD_SLOT_SHOWN) {
        switch (k) {
        case 0: case 1: case 2: case 3: return (uint8_t)(h->shown_score >> (8u * k));
        case 4: return h->shown_stock;
        case 5: return h->blend_running ? 1u : 0u;
        case 6: return h->blend_step;
        default: return 0;
        }
    }
    switch (k) {
    case 0: return h->sequence_count;
    case 1: return h->script_shown;
    case 2: return h->sequence_flag ? 1u : 0u;
    case 3: return h->stock_timer;
    case 4: return h->score_blend_on ? 1u : 0u;
    default: return 0;
    }
}

static uint8_t recorded_own(const Object *o, unsigned k)
{
    unsigned slot = (unsigned)(o - g.objects);

    if (slot == HUD_SLOT_SHOWN || slot == HUD_SLOT_SEQUENCE)
        return recorded_hud_own(slot, k);
    unsigned stage = dev_stage_number(g.stage);
    unsigned kind = dispatched_kind(o);
    bool in_stage = g.game_mode >= MODE_STAGE_LOAD && g.game_mode <= MODE_GAME_OVER;

    if (!in_stage)
        return o->own.bytes[k];
    if (k == 1 && (kind == 0x17 || (kind == 0x42 && stage == 2)))
        return (uint8_t)(o->own.bytes[k] << 4);
    if (k == 6 && ((kind == 0x3C && stage == 7) || (kind == 0x52 && stage == 8) || (kind == 0x26 && stage == 5)))
        return (uint8_t)(o->own.bytes[k] * 2u);
    return o->own.bytes[k];
}

static void objects(uint8_t *ram)
{
    for (unsigned s = 0; s < OBJECT_SLOTS; s++) {
        const Object *o = &g.objects[s];

        column(ram, 0x2750, s, o->kind);
        column(ram, 0x27A8, s, o->state);
        column(ram, 0x2800, s, o->substate);
        column(ram, 0x2A10, s, o->sprite_set);
        column(ram, 0x2A68, s, o->frame);
        column(ram, 0x2AC0, s, o->facing_left);
        column(ram, 0x2B18, s, o->sprite_attr);
        column(ram, 0x2B70, s, (uint8_t)(o->x >> 16));
        column(ram, 0x2BC8, s, (uint8_t)(o->x >> 8));
        column(ram, 0x2C20, s, (uint8_t)o->x);
        column(ram, 0x2C78, s, (uint8_t)(o->y >> 16));
        column(ram, 0x2CD0, s, (uint8_t)(o->y >> 8));
        column(ram, 0x2D28, s, (uint8_t)o->y);
        column(ram, 0x2D80, s, (uint8_t)((uint16_t)o->vx >> 8));
        column(ram, 0x2DD8, s, (uint8_t)o->vx);
        column(ram, 0x2E30, s, (uint8_t)((uint16_t)o->vy >> 8));
        column(ram, 0x2E88, s, (uint8_t)o->vy);
        column(ram, 0x2EE0, s, o->animation);
        column(ram, 0x2F38, s, o->scroll_band);
        column(ram, 0x2F90, s, o->hurt_timer);
        column(ram, 0x2FE8, s, o->sprite_flip);
        column(ram, 0x3040, s, (uint8_t)(recorded_start_arg(o) | (list_note[s].holds && list_note[s].kind == o->kind ? 0x80u : 0u)));
        column(ram, 0x3098, s, o->event_id);
        column(ram, 0x30F0, s, o->loop_flags);
        column(ram, 0x3148, s, o->pace);
        column(ram, 0x31A0, s, o->hit_status);
        column(ram, 0x31F8, s, o->hit_reaction);
        column(ram, 0x3250, s, o->hitbox_on);
        column(ram, 0x32A8, s, o->health);
        column(ram, 0x3300, s, o->touch_value);
        column(ram, 0x3358, s, o->touch_hit);
        column(ram, 0x33B0, s, o->hit_taken);
        column(ram, 0x3408, s, o->anim_step);
        column(ram, 0x3460, s, o->anim_timer);
        for (unsigned k = 0; k < OBJECT_OWN_BYTES; k++)
            column(ram, 0x34B8 + 0x58 * k, s, recorded_own(o, k));   /* raw: a kind's native field may order its bytes otherwise */
        column(ram, 0x3930, s, o->hitbox_dx);
        column(ram, 0x3988, s, o->hitbox_half_w);
        column(ram, 0x39E0, s, o->hitbox_dy);
        column(ram, 0x3A38, s, o->hitbox_half_h);
        column(ram, 0x3A90, s, o->invuln_timer);
        column(ram, 0x3AE8, s, o->saved_attr);
    }
}

/* The original keeps the stage mask buffer and the menus' glyph buffer at the same place ($3B40..). The port keeps them apart, so
   the image takes the bytes of whichever the original has there: the glyph buffer of the menu writer that wrote last, while the
   game is in a menu, title, cutscene or ending mode; the stage mask buffer otherwise (every mask writer runs in the stage modes
   4 to 8, which also drop the note). Recorder only: no game logic reads the note. */
static DevRecordGlyph glyph_writer;

void dev_record_glyph_writer(DevRecordGlyph who)
{
    glyph_writer = who;
}

static void glyph_image(uint8_t *ram)
{
    const uint8_t *bytes;
    unsigned count;

    if (g.game_mode >= MODE_STAGE_LOAD && g.game_mode <= MODE_GAME_OVER)
        glyph_writer = DEV_GLYPH_NONE;
    switch (glyph_writer) {
    case DEV_GLYPH_TITLE: bytes = menu_title_glyph_buffer(&count); break;
    case DEV_GLYPH_FILE: bytes = menu_file_glyph_buffer(&count); break;
    case DEV_GLYPH_SCENE: bytes = menu_scene_glyph_buffer(&count); break;
    default: return;
    }
    for (unsigned i = 0; i < count && i < sizeof g.stage_mask_buffer; i++)
        put(ram, 0x3B40 + i, bytes[i]);
}

static void globals(uint8_t *ram)
{
    for (unsigned i = 0; i < 4; i++)
        put(ram, 0x2020 + i, (uint8_t)(g.random >> (8 * i)));    /* the RAM image keeps the four bytes, low first */
    put(ram, 0x2030, g.game_mode);
    put(ram, 0x2031, g.game_sub_mode);
    put(ram, 0x2032, g.frame_tick);
    put(ram, 0x2035, g.game_running);
    put(ram, 0x2093, g.item_in_hand);
    put(ram, 0x2094, (uint8_t)g.hearts);             /* the number; the comparison tool reads the original's BCD as a number */
    put(ram, 0x2098, g.player_health);
    put(ram, 0x20C0, g.pad_held);
    put(ram, 0x20C1, g.pad_pressed);
    put(ram, 0x2038, g.sub_step);
    put(ram, 0x2080, g.mode_step);
    put(ram, 0x208E, g.stage_flags);                 /* bit 2: the boss gauge runs (a boss's own state sets it as its fight begins) */
    for (unsigned i = 0; i < sizeof g.stage_mask_buffer; i++)
        put(ram, 0x3B40 + i, g.stage_mask_buffer[i]);
    glyph_image(ram);
    for (unsigned i = 0; i < SCROLL_ENTRIES; i++) {
        put(ram, 0x3E00 + i, (uint8_t)g.scroll_x[i]);
        put(ram, 0x3E08 + i, (uint8_t)(g.scroll_x[i] >> 8));
        put(ram, 0x3E10 + i, (uint8_t)(g.scroll_x[i] >> 16));
        put(ram, 0x3E18 + i, (uint8_t)g.scroll_y[i]);
        put(ram, 0x3E20 + i, (uint8_t)(g.scroll_y[i] >> 8));
        put(ram, 0x3E28 + i, (uint8_t)(g.scroll_y[i] >> 16));
        put(ram, 0x3E9E + i, (uint8_t)g.speed_x[i]);
    }
}

/* The list as the SAT's words: Y and X with the biases back on, the pattern (the cell doubled), the attribute (palette, in front,
   32 wide, mirrored across, the height's code, mirrored down). */
static void sat(uint16_t *words)
{
    const npce_sprite *list;
    unsigned count = sprite_list_read(&list);

    memset(words, 0, SAT_WORDS * sizeof words[0]);
    for (unsigned i = 0; i < count && i < SAT_WORDS / 4; i++) {
        const npce_sprite *sp = &list[i];
        unsigned height = sp->height == 64 ? 3u : sp->height == 32 ? 1u : 0u;

        words[4 * i] = (uint16_t)((sp->y + SPRITE_Y_BIAS) & 0x3FF);
        words[4 * i + 1] = (uint16_t)((sp->x + SPRITE_X_BIAS) & 0x3FF);
        words[4 * i + 2] = (uint16_t)(sp->cell << 1);
        words[4 * i + 3] = (uint16_t)(sp->palette | (sp->in_front ? 0x80u : 0u) | (sp->width == 32 ? 0x100u : 0u) |
                                      (sp->hflip ? 0x800u : 0u) | height << 12 | (sp->vflip ? 0x8000u : 0u));
    }
}

void dev_record_frame(void)
{
    static uint8_t ram[RAM_BYTES];
    static uint16_t words[SAT_WORDS];
    uint8_t count;

    if (!record())
        return;
    memset(ram, 0, sizeof ram);
    objects(ram);
    globals(ram);
    sat(words);
    count = (uint8_t)event_count;
    updates++;
    fwrite("FRAM", 1, 4, file);
    fwrite(&updates, 4, 1, file);
    fwrite(ram, 1, sizeof ram, file);
    fwrite(words, 2, SAT_WORDS, file);
    for (unsigned w = 0; w < VRAM_SLICE_WORDS; w++) {     /* video memory $5000-$5FFF, as the tiles hold it */
        uint16_t word = tile_word((VRAM_SLICE_FIRST + w) / 16u, (VRAM_SLICE_FIRST + w) % 16u);

        fwrite(&word, 2, 1, file);
    }
    for (unsigned w = 0; w < GAUGE_SLICE_WORDS; w++) {    /* and $7C00-$7FFF: the boss gauge and its flash */
        uint16_t word = tile_word((GAUGE_SLICE_FIRST + w) / 16u, (GAUGE_SLICE_FIRST + w) % 16u);

        fwrite(&word, 2, 1, file);
    }
    fwrite(&count, 1, 1, file);
    fwrite(events, 2, event_count, file);
    fflush(file);
    event_count = 0;
}
