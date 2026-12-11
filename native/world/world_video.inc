#include "system/dev_stage.h"
#include <stdio.h>
/* ---- the picture worked out here, not by the engine, for the world view (system/world.h) ---- */
#include "system/world.h"
#include "object/object.h"
uint8_t world_sprite_slot[SPRITE_LIST_MAX], world_sprite_slot_shown[SPRITE_LIST_MAX];     /* the object each sprite is of */
/* every part of every object, those past the screen's edges too, for the picture's sides */
#define WIDE_MAX 256
static npce_sprite wide_list[WIDE_MAX], wide_shown[WIDE_MAX];
static unsigned wide_count, wide_shown_count;
static uint8_t wide_object[WIDE_MAX];
#include "system/world_horse.inc"
#include "system/dev_stage.h"
static struct { int x, y; unsigned palette; bool on; } horse, horse_shown;      /* the stage 1 horses' other half, when they are there */
int world_clip_top = -1000, world_clip_bottom = 1000;       /* a helper: its room's top and bottom, past which nothing shows */
void world_wide_clear(void) { wide_count = 0; horse.on = false; }
void world_wide_put(unsigned object, const npce_sprite *s, int x)
{
    if (object >= OBJECT_END_ENEMY || x < -128 || x >= 384 || wide_count == WIDE_MAX)
        return;
    if (g.objects[object].sprite_set == 6 && g.objects[object].frame == 19 && g.objects[object].kind == 0xA0 && dev_stage_number(g.stage) == 2) {
        horse.on = true;
        horse.x = (int16_t)object_px_x(&g.objects[object]) + HORSE_X;
        horse.y = (int16_t)object_px_y(&g.objects[object]) + HORSE_Y;
        horse.palette = s->palette;
    }
    wide_object[wide_count] = (uint8_t)object;
    wide_list[wide_count] = *s;
    wide_list[wide_count++].x = x;
}
void world_wide_show(void) { memcpy(wide_shown, wide_list, sizeof wide_shown); wide_shown_count = wide_count; horse_shown = horse; }
typedef struct WorldLine { int32_t x, y; uint32_t from; bool sprites, layer; } WorldLine;
unsigned world_plan(WorldLine *line, unsigned lines);
void world_plan_colours(unsigned y, uint16_t *colours);        /* raster.c */

static uint32_t world_rgb(uint16_t e)
{
    static const uint8_t c[8] = { 0, 36, 73, 109, 146, 182, 219, 255 };
    return 0xFF000000u | (uint32_t)c[(e >> 3) & 7] << 16 | (uint32_t)c[(e >> 6) & 7] << 8 | c[e & 7];
}
static unsigned world_tile_texel(unsigned tile, unsigned x, unsigned y)
{
    const uint16_t *w = tile_store[tile % TILE_COUNT].word;
    unsigned b = 7 - x;
    return (w[y] >> b & 1u) | (w[y] >> (8 + b) & 1u) << 1 | (w[8 + y] >> b & 1u) << 2 | (w[8 + y] >> (8 + b) & 1u) << 3;
}
static unsigned world_cell_texel(unsigned cell, unsigned x, unsigned y)
{
    unsigned v = 0, b = 15 - x;
    for (unsigned p = 0; p < 4; p++) {
        unsigned word = p * 16 + y;
        v |= (tile_store[(cell * CELL_TILES + word / TILE_WORDS) % TILE_COUNT].word[word % TILE_WORDS] >> b & 1u) << p;
    }
    return v;
}
static unsigned world_sprite_texel(const npce_sprite *s, unsigned x, unsigned y)
{
    unsigned cell = s->cell;
    if (s->hflip) x = s->width - 1u - x;
    if (s->vflip) y = s->height - 1u - y;
    if (s->width > 16) cell &= ~1u;
    if (s->height == 32) cell &= ~2u;
    if (s->height == 64) cell &= ~6u;
    return world_cell_texel(cell + x / 16 + 2 * (y / 16), x & 15, y & 15);
}
static unsigned world_layer_colour(int mx, int my)
{
    const MapSize *size = &map_sizes[map_shape];
    npce_map_entry e = *grid_cell(map_shape, (unsigned)(mx >> 3) % size->columns, (unsigned)(my >> 3) % size->rows);
    unsigned t = world_tile_texel(e.tile, (unsigned)mx & 7, (unsigned)my & 7);
    return t ? e.palette * 16u + t : 0;
}
unsigned world_rows(void) { return rows; }
/* a room that ends in the open: its scenery is turned round there and goes on. Left: before the level's first column; right: past the
   last of it, `world_turn_right` the camera's farthest place (each band has its own last column there) */
bool world_turn_left;
int world_turn_right;
static int world_turned(const WorldLine *l, unsigned y, int from, int camera)
{
    if (world_turn_left && from < 0)
        return -1 - from;
    if (world_turn_right && camera > 0 && (y < 8 || (y >= 48 && y < 128))) {
        int last = 256 + l->x * world_turn_right / camera;
        if (from >= last)
            return 2 * last - 1 - from;
    }
    return from;
}
void world_soft_picture(uint32_t *out, unsigned lines, bool hud)
{
    static WorldLine line[256];
    uint16_t colours[PALETTE_COLOURS];
    static uint16_t top[WORLD_WIDE];    /* the front sprite's colour on the line, its bit 15 in front of the layer */
    int camera = (int)(scroll_px(g.band_x[0]) & 0x3FF);
    memcpy(colours, palette, sizeof colours);
    line[0] = (WorldLine){ (int32_t)(scroll_px(g.band_x[0]) & 0x3FF), (int32_t)(scroll_px(g.band_y[0]) & 0x1FF), 0, sprites_shown, background_shown };
    world_plan(line, lines);
    for (unsigned y = 0; y < lines; y++) {
        int my = line[y].y + (int)(y - line[y].from) + (line[y].from ? 1 : 0);
        world_plan_colours(y, colours);
        memset(top, 0, sizeof top);
        for (unsigned k = 0; line[y].sprites && k < sprite_shown_count + wide_shown_count; k++) {
            bool sides = k >= sprite_shown_count;           /* the game's own list inside its screen, every part outside it */
            const npce_sprite *s = sides ? &wide_shown[k - sprite_shown_count] : &sprite_shown_list[k];
            int sy = (int)y - s->y;
            if (!sides && !hud && world_sprite_slot_shown[k] >= OBJECT_END_ENEMY)
                continue;
            if (sy < 0 || sy >= s->height || (sides && s->x >= 0 && s->x + s->width <= 256))
                continue;
            for (int sx = 0; sx < s->width; sx++) {
                int x = s->x + sx, at = x + WORLD_SIDE;
                if (at < 0 || at >= WORLD_WIDE || sides == (x >= 0 && x < 256) || top[at])
                    continue;
                {
                    unsigned t = world_sprite_texel(s, (unsigned)sx, (unsigned)sy);
                    if (t)
                        top[at] = (uint16_t)(256u + s->palette * 16u + t) | (s->in_front ? 0x8000u : 0);
                }
            }
        }
        if (horse_shown.on && line[y].sprites && (int)y >= horse_shown.y && (int)y < horse_shown.y + HORSE_H)
            for (int sx = 0; sx < HORSE_W; sx++) {
                int x = horse_shown.x + sx, at = x + WORLD_SIDE, c = horse_rows[(int)y - horse_shown.y][sx];
                if (c != '0' && at >= 0 && x < 0 && !top[at])
                    top[at] = (uint16_t)(0x8000u | (256u + horse_shown.palette * 16u + (unsigned)(c <= '9' ? c - '0' : c - 'a' + 10)));
            }
        for (int at = 0; at < WORLD_WIDE; at++) {
            int from = line[y].x + at - WORLD_SIDE;         
            unsigned b = line[y].layer ? world_layer_colour(world_turned(&line[y], y, from, camera) & 0x3FF, my) : 0, c = b;
            if (top[at] && (b == 0 || (top[at] & 0x8000u)))
                c = top[at] & 0x1FFu;
            out[y * WORLD_WIDE + (unsigned)at] = world_rgb(colours[c]);
        }
    }
}
/* a check: the objects' parts now, each object on its own, to a file: "OBJ slot kind set frame x y facing", then its parts and their colours */
void world_places_write(FILE *f, unsigned update)        /* a check: where each object is now */
{
    unsigned last = OBJECT_SLOTS;
    for (unsigned i = 0; i < wide_count; i++)
        if (wide_object[i] != last) {
            const Object *o = &g.objects[last = wide_object[i]];
            fprintf(f, "%u %u %u %u %u %u %d %d %d\n", update, dev_stage_number(g.stage), g.section_index, o->kind, o->sprite_set, o->frame, (int16_t)object_px_x(o), (int16_t)object_px_y(o), o->facing_left);
        }
}
void world_parts_write(FILE *f, unsigned update, bool only_new)
{
    static uint8_t seen[65536];         /* by stage, kind, set and frame */
    static bool fresh[OBJECT_SLOTS];
    bool any = false;
    if (only_new) {
        for (unsigned i = 0; i < OBJECT_SLOTS; i++) fresh[i] = false;
        for (unsigned i = 0; i < wide_count; i++) {
            const Object *o = &g.objects[wide_object[i]];
            int x = (int16_t)object_px_x(o);
            unsigned h = (dev_stage_number(g.stage) * 2654435761u ^ o->kind * 40503u ^ o->sprite_set * 7919u ^ o->frame * 263u) >> 3 & 65535;
            if (x > -40 && x < 296 && (seen[h] == 0 || fresh[wide_object[i]])) { seen[h] = 1; fresh[wide_object[i]] = any = true; }
        }
        if (!any)
            return;
    }
    fprintf(f, "UPDATE %u stage %u section %u scroll %u %u\nCOLOURS", update, dev_stage_number(g.stage), g.section_index, (unsigned)scroll_level_x(0), (unsigned)scroll_level_y(0));
    for (unsigned i = 256; i < 512; i++) fprintf(f, " %03x", palette[i]);
    fprintf(f, "\n");
    for (unsigned i = 0; i < wide_count; i++) {
        const npce_sprite *s = &wide_list[i];
        const Object *o = &g.objects[wide_object[i]];
        if (only_new && !fresh[wide_object[i]])
            continue;
        fprintf(f, "PART %u %u %u %u %d %d %d : %d %d %u %u %u %d ", wide_object[i], o->kind, o->sprite_set, o->frame, (int16_t)object_px_x(o), (int16_t)object_px_y(o), o->facing_left,
                s->x, s->y, s->width, s->height, s->palette, s->in_front);
        for (unsigned y = 0; y < s->height; y++) for (unsigned x = 0; x < s->width; x++) fputc("0123456789abcdef"[world_sprite_texel(s, x, y)], f);
        fputc('\n', f);
    }
}
/* how bright the game's picture is now, 0 to 256: it fades by its colours */
unsigned world_brightness(void)
{
    static unsigned most;
    unsigned now = 0;
    if (!background_shown)
        return 0;
    for (unsigned i = 0; i < 256; i++)
        now += (palette[i] & 7u) + (palette[i] >> 3 & 7u) + (palette[i] >> 6 & 7u);
    most -= most / 1024;
    if (now > most) most = now;
    return now * 256 / (most < 300 ? 300 : most);
}
unsigned world_soft_sprites(WorldFrame *f)
{
    unsigned used = 0, n = 0;
    int lx = (int)(scroll_px(g.scroll_x[0]) & 0x3FF), ly = (int)(scroll_px(g.scroll_y[0]) & 0x1FF);
    if (horse.on) {
        for (unsigned y = 0; y < HORSE_H; y++)
            for (unsigned x = 0; x < HORSE_W; x++) {
                int c = horse_rows[y][x];
                f->px[used + y * HORSE_W + x] = c == '0' ? 0 : world_rgb(palette[256u + horse.palette * 16u + (unsigned)(c <= '9' ? c - '0' : c - 'a' + 10)]);
            }
        f->blob[n++] = (WorldBlob){ (int16_t)horse.x, (int16_t)horse.y, HORSE_W, HORSE_H, used };
        used += HORSE_W * HORSE_H;
    }
    for (unsigned i = sprite_count; i-- > 0 && n < WORLD_BLOBS;) {          /* the last of the list is the farthest back */
        const npce_sprite *s = &sprite_list[i];
        unsigned size = (unsigned)s->width * s->height;
        bool any = false;
        if (used + size > WORLD_PIXELS)
            break;
        for (unsigned y = 0; y < s->height; y++)
            for (unsigned x = 0; x < s->width; x++) {
                unsigned t = world_sprite_texel(s, x, y);
                int px = s->x + (int)x, py = s->y + (int)y;
                uint32_t c = 0;
                if (t && py >= world_clip_top && py < world_clip_bottom && (s->in_front || px < 0 || px >= 256 || py < 0 || py >= 240 || !world_layer_colour(lx + px, ly + py))) {
                    c = world_rgb(palette[256u + s->palette * 16u + t]);
                    any = true;
                }
                f->px[used + y * s->width + x] = c;
            }
        if (!any)
            continue;
        f->blob[n++] = (WorldBlob){ (int16_t)s->x, (int16_t)s->y, s->width, s->height, used };
        used += size;
    }
    f->count = n;
    return n;
}
void world_leftovers(bool keep)
{
    static Tile tiles[TILE_COUNT];
    static uint16_t colours[PALETTE_COLOURS];
    static const Tile blank;
    if (keep) {
        memcpy(tiles, tile_store, sizeof tiles);
        memcpy(colours, palette, sizeof colours);
        return;
    }
    for (unsigned i = 0; i < TILE_COUNT; i++)
        if (memcmp(&tile_store[i], &blank, sizeof blank) == 0)
            tile_store[i] = tiles[i];
    for (unsigned i = 0; i < PALETTE_COLOURS; i += 16) {
        bool none = true;
        for (unsigned k = 1; k < 16; k++)
            none = none && palette[i + k] == 0;
        if (none)
            memcpy(&palette[i], &colours[i], 16 * sizeof colours[0]);
    }
}
