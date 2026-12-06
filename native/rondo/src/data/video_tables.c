/*
 * video_tables.c: the screen timing tables of the resident kernel. VceControlTable, VdcHsrTable and VdcHdrTable are the
 * original's names (config/rondo/symbols.csv); a table's place is written here and nowhere else.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data_internal.h"
#include "data/video_tables.h"
#include "data/sprite_data.h"
#include "data/video_data.h"
#include "system/dev_state.h"

#define MAP_PLACE_ROWS 64u              /* the map's rows in every screen (64 x 64, 32 x 64 or 128 x 64 entries) */



/*
 * @routine 0043:31C WriteScreenTiming
 * WHAT IT DOES: The screen's set-up for a mode: the display width and borders and the encoder's dot clock.
 */
ScreenSetup screen_setup(unsigned mode)
{
    if (mode >= SCREEN_MODES) {
        fprintf(stderr, "rondo: screen mode %u is not one of the timing tables' %u\n", mode, SCREEN_MODES);
        exit(1);
    }
    return video_data.screens[mode];
}

/* ---- places in video memory ---- */
#define MAP_WORDS 0x1000u               /* in a VRAM list or copy list, a word address below this is a map entry, from here up a tile word */
#define MAP_WORD_TILE_MASK 0x0FFFu
#define MAP_WORD_PALETTE_SHIFT 12

MapPlace map_place_of(unsigned entry, unsigned columns)
{
    MapPlace p = { entry % columns, entry / columns };

    if (p.row >= MAP_PLACE_ROWS) {              /* past the map's 64 rows: a VRAM address of patterns, never a map entry (said, never silent) */
        static unsigned said;

        if (said++ < 32)
            fprintf(stderr, "rondo: VRAM address %04X taken as a map place is past the map (row %u): a pattern address read as a map entry\n",
                    entry, p.row);
    }

    return p;
}

TileWord tile_word_of(unsigned address)
{
    TileWord t = { address / 16u, address % 16u };

    return t;
}

npce_map_entry map_entry_from_word(uint16_t word)
{
    npce_map_entry e;

    e.tile = (uint16_t)(word & MAP_WORD_TILE_MASK);
    e.palette = (uint8_t)(word >> MAP_WORD_PALETTE_SHIFT);
    return e;
}

uint16_t map_entry_word(npce_map_entry entry)
{
    return (uint16_t)((entry.tile & MAP_WORD_TILE_MASK) | (unsigned)entry.palette << MAP_WORD_PALETTE_SHIFT);
}

static const RasterSteps *raster_steps(RasterStepTable table, unsigned step)
{
    static const RasterSteps *const by_table[] = {
        [RASTER_STEPS_6] = &video_data.effect6,
        [RASTER_STEPS_7] = &video_data.effect7,
        [RASTER_STEPS_8] = &video_data.effect8,
        [RASTER_STEPS_12] = &video_data.effect12,
        [RASTER_STEPS_13] = &video_data.effect13,
        [RASTER_STEPS_16] = &video_data.effect16,
        [RASTER_STEPS_17] = &video_data.effect17,
        [RASTER_STEPS_30] = &video_data.effect30,
    };
    const RasterSteps *t;

    if ((unsigned)table >= sizeof by_table / sizeof by_table[0]) {
        fprintf(stderr, "rondo: raster table %u is not a table\n", (unsigned)table);
        exit(1);
    }
    t = by_table[table];
    if (step < 1u || step > t->steps) {
        fprintf(stderr, "rondo: raster table %u read at step %u, outside its steps 1 to %u\n", (unsigned)table, step, t->steps);
        exit(1);
    }
    return t;
}

uint8_t raster_step_band(RasterStepTable table, unsigned step)
{
    return raster_steps(table, step)->bands[step];
}

uint8_t raster_step_line(RasterStepTable table, unsigned step)
{
    return raster_steps(table, step)->lines[step];
}

uint8_t raster_step_y_add(RasterStepTable table, unsigned step)
{
    const RasterSteps *t = raster_steps(table, step);

    if (!t->y_adds) {
        fprintf(stderr, "rondo: raster table %u has word Y adds, read as bytes\n", (unsigned)table);
        exit(1);
    }
    return t->y_adds[step];
}

uint16_t raster_step_y_add_word(RasterStepTable table, unsigned step)
{
    const RasterSteps *t = raster_steps(table, step);

    if (!t->y_add_words) {
        fprintf(stderr, "rondo: raster table %u has byte Y adds, read as words\n", (unsigned)table);
        exit(1);
    }
    return t->y_add_words[step];
}

uint8_t raster_flicker_mask(unsigned bit)
{
    return video_data.flicker_masks[bit & 1u];
}

uint16_t raster_water_wave(unsigned word)
{
    return video_data.water_wave[word % RASTER_WAVE_WORDS];
}

uint16_t raster_deep_wave(unsigned word)
{
    return video_data.deep_wave[word % RASTER_WAVE_WORDS];
}

/* ---- the object sprites' tables ----
   Decoded at build time for each scene that reads them, by the context it is read in (data/sprite_data.h, tools/tablegen
   gen_sprites.c). The game uses those of the last such scene loaded, for the character it was loaded for. */

static uint8_t sprite_scene;            /* the last scene loaded that reads the tables */
STATE_KEEP(sprite_scene);
static uint8_t sprite_character;
STATE_KEEP(sprite_character);
static uint8_t sprite_loaded;           /* 1 once such a scene has been loaded */
STATE_KEEP(sprite_loaded);

void sprite_tables_scene_loaded(uint8_t scene, unsigned character)
{
    if (character > 1u) {
        fprintf(stderr, "rondo: scene %u loaded for character %u, which is not a character\n", scene, character);
        exit(1);
    }
    if (scene < SPRITE_SCENES && sprite_tables_by_scene[scene][0]) {
        sprite_scene = scene;
        sprite_character = (uint8_t)character;
        sprite_loaded = 1;
    }
}

static const SpriteTables *sprite_tables(void)
{
    if (!sprite_loaded) {
        fprintf(stderr, "rondo: the sprite tables are read before any scene that holds them was loaded\n");
        exit(1);
    }
    return sprite_tables_by_scene[sprite_scene][sprite_character];
}

/* The frame `frame` of set `set` (the set at twice it, in a byte); NULL where the set has no frame table. Stops on an entry the
   scene's load did not write. */
static const SpriteFrame *sprite_frame(uint8_t set, uint8_t frame)
{
    const SpriteTables *t = sprite_tables();
    unsigned s = set & (SPRITE_SETS - 1u);
    const SpriteFrame *f;

    if (!t->set_known[s]) {
        fprintf(stderr, "rondo: sprite set %u is read after scene %u, which did not write its pointer\n", s, sprite_scene);
        exit(1);
    }
    if (!t->sets[s])
        return NULL;
    f = &t->sets[s][frame];
    if (!f->known) {
        fprintf(stderr, "rondo: frame %u of sprite set %u is read after scene %u, which did not write it\n", frame, s, sprite_scene);
        exit(1);
    }
    return f;
}

unsigned sprite_frame_parts(uint8_t set, uint8_t frame)
{
    const SpriteFrame *f = sprite_frame(set, frame);

    return f ? f->count : 0;
}

SpritePart sprite_frame_part(uint8_t set, uint8_t frame, unsigned index)
{
    const SpriteFrame *f = sprite_frame(set, frame);

    if (!f || index >= f->count) {
        fprintf(stderr, "rondo: part %u of frame %u of sprite set %u is past its parts\n", index, frame, set);
        exit(1);
    }
    return f->parts[index];
}

uint8_t sprite_mirror_x(unsigned wide)
{
    if (wide > 1u) {
        fprintf(stderr, "rondo: sprite width %u is not narrow or wide\n", wide);
        exit(1);
    }
    return sprite_tables()->mirror_x[wide];
}

uint8_t sprite_least_x(unsigned wide)
{
    if (wide > 1u) {
        fprintf(stderr, "rondo: sprite width %u is not narrow or wide\n", wide);
        exit(1);
    }
    return sprite_tables()->least_x[wide];
}

bool sprite_draw_order(uint8_t value, uint8_t order[SPRITE_ORDER_ENTRIES])
{
    const SpriteOrder *o = &sprite_tables()->orders[value & (SPRITE_ORDERS - 1u)];

    if (!o->known) {
        fprintf(stderr, "rondo: draw order %u is read after scene %u, which did not write it\n", value & (SPRITE_ORDERS - 1u),
                sprite_scene);
        exit(1);
    }
    if (!o->order)
        return false;
    memcpy(order, o->order, SPRITE_ORDER_ENTRIES);
    return true;
}
