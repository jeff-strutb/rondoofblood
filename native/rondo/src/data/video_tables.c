/*
 * video_tables.c: the screen timing tables of the resident kernel. VceControlTable, VdcHsrTable and VdcHdrTable are the
 * original's names (config/rondo/symbols.csv); a table's place is written here and nowhere else.
 */
#include <string.h>

#include "data/data_internal.h"
#include "data/video_tables.h"
#include "data/sprite_data.h"
#include "data/video_data.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "world/place.h"




/*
 * @routine 0043:31C WriteScreenTiming
 * WHAT IT DOES: The screen's set-up for a mode: the display width and borders and the encoder's dot clock.
 */
ScreenSetup screen_setup(unsigned mode)
{
    mode = fault_index("screen_setup", "screen mode", mode, SCREEN_MODES);
    return video_data.screens[mode];
}

/* ---- map entries ---- */
#define MAP_WORD_TILE_MASK 0x0FFFu
#define MAP_WORD_PALETTE_SHIFT 12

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

/* A raster effect's table read at its steps 1 to its last; a step outside them is a fault, and the first step. */
#define RASTER_STEP_ACCESSOR(n) \
    RasterStep raster_step_effect##n(unsigned step) \
    { \
        return video_data.effect##n[fault_index("raster_step_effect" #n, "step less 1", step - 1u, \
                                                sizeof video_data.effect##n / sizeof video_data.effect##n[0])]; \
    }

RASTER_STEP_ACCESSOR(6)
RASTER_STEP_ACCESSOR(7)
RASTER_STEP_ACCESSOR(8)
RASTER_STEP_ACCESSOR(12)
RASTER_STEP_ACCESSOR(13)
RASTER_STEP_ACCESSOR(16)
RASTER_STEP_ACCESSOR(17)
RASTER_STEP_ACCESSOR(30)

uint8_t raster_flicker_mask(unsigned bit)
{
    return video_data.flicker_masks[data_index(bit, 2u, __func__)];
}

uint16_t raster_water_wave(unsigned word)
{
    return video_data.water_wave[data_index(word, RASTER_WAVE_WORDS, __func__)];
}

uint16_t raster_deep_wave(unsigned word)
{
    return video_data.deep_wave[data_index(word, RASTER_WAVE_WORDS, __func__)];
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
    character = fault_index("sprite_tables_scene_loaded", "character", character, 2u);
    if (scene < SPRITE_SCENES && sprite_tables_by_scene[scene][0]) {
        sprite_scene = scene;
        sprite_character = (uint8_t)character;
        sprite_loaded = 1;
    }
}

static const SpriteTables *sprite_tables(void)
{
    if (!sprite_loaded) {               /* read before any scene that holds them was loaded: the first scene's that does */
        fault("sprite_tables", "tables loaded", sprite_loaded, 1u);
        for (unsigned scene = 0; scene < SPRITE_SCENES; scene++)
            if (sprite_tables_by_scene[scene][0])
                return sprite_tables_by_scene[scene][0];
    }
    return sprite_tables_by_scene[sprite_scene][sprite_character];
}

/* The frame `frame` of set `set` (the set at twice it, in a byte); NULL where the set has no frame table. An entry the scene's load
   did not write is a fault, and NULL (no frame). */
static const SpriteFrame *sprite_frame(uint8_t set, uint8_t frame)
{
    const SpriteTables *t = sprite_tables();
    unsigned s = set & (SPRITE_SETS - 1u);
    const SpriteFrame *f;

    if (!t->set_known[s]) {
        fault("sprite_frame", "sprite set the scene did not write", s, SPRITE_SETS);
        return NULL;
    }
    if (!t->sets[s])
        return NULL;
    f = &t->sets[s][frame];
    if (!f->known) {
        fault("sprite_frame", "frame the scene did not write", frame, 0x100u);
        return NULL;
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
        SpritePart none = { 0 };

        fault("sprite_frame_part", "part", index, f ? f->count : 0u);
        return f && f->count != 0 ? f->parts[0] : none;
    }
    return f->parts[index];
}

uint8_t sprite_mirror_x(unsigned wide)
{
    wide = fault_index("sprite_mirror_x", "width", wide, 2u);
    return sprite_tables()->mirror_x[wide];
}

uint8_t sprite_least_x(unsigned wide)
{
    wide = fault_index("sprite_least_x", "width", wide, 2u);
    return sprite_tables()->least_x[wide];
}

/* The original masks here: system/layer_draw.c:334 (the stage value is doubled in a byte, so its bit 7 falls off). */
bool sprite_draw_order(uint8_t value, uint8_t order[SPRITE_ORDER_ENTRIES])
{
    const SpriteOrder *o = &sprite_tables()->orders[value & (SPRITE_ORDERS - 1u)];

    if (!o->known) {                    /* an order the scene did not write: none */
        fault("sprite_draw_order", "draw order the scene did not write", value & (SPRITE_ORDERS - 1u), SPRITE_ORDERS);
        return false;
    }
    if (!o->order)
        return false;
    memcpy(order, o->order, SPRITE_ORDER_ENTRIES);
    return true;
}

/* What of this is a room's own (world/place.h). */
void sprite_tables_place_parts(void)
{
    place_part(&sprite_scene, sizeof sprite_scene);
    place_part(&sprite_character, sizeof sprite_character);
    place_part(&sprite_loaded, sizeof sprite_loaded);
}
