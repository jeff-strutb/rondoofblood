/*
 * compose.c: the picture put together in memory (compose.h).
 */
#include <string.h>

#include "video/compose.h"

#define BACKGROUND_SOLID 1u             /* the background's texel at the dot is not 0 */
#define SPRITE_TAKEN 2u                 /* a sprite of the list has the dot */
#define SPRITE_PALETTES 256u

static uint32_t picture[PICTURE_WIDTH_MAX * PICTURE_HEIGHT_MAX];
static uint8_t mark[PICTURE_WIDTH_MAX * PICTURE_HEIGHT_MAX];
static int width, height;

void compose_tile_unpack(const uint16_t words[TILE_WORDS], uint8_t texel[64])
{
    for (unsigned y = 0; y < 8u; y++) {
        unsigned low = words[y], high = words[8u + y];

        for (unsigned x = 0; x < 8u; x++) {
            unsigned bit = 7u - x;

            texel[y * 8u + x] = (uint8_t)(((low >> bit) & 1u) | ((low >> (8u + bit)) & 1u) << 1 | ((high >> bit) & 1u) << 2
                                          | ((high >> (8u + bit)) & 1u) << 3);
        }
    }
}

/* Three bits of a channel as the engine shows them: n * 255 / 7, to the nearest. */
static uint32_t level(unsigned n)
{
    return (n * 255u * 2u + 7u) / 14u;
}

uint32_t compose_colour(uint16_t grb9)
{
    return 0xFF000000u | level((grb9 >> 3) & 7u) << 16 | level((grb9 >> 6) & 7u) << 8 | level(grb9 & 7u);
}

void compose_begin(int w, int h, uint32_t colour)
{
    width = w < 1 ? 1 : w > PICTURE_WIDTH_MAX ? PICTURE_WIDTH_MAX : w;
    height = h < 1 ? 1 : h > PICTURE_HEIGHT_MAX ? PICTURE_HEIGHT_MAX : h;
    for (int i = 0; i < width * height; i++)
        picture[i] = colour;
    memset(mark, 0, (size_t)(width * height));
}

static int floor_div8(int v)
{
    return v >= 0 ? v / 8 : -((-v + 7) / 8);
}

static PictureBox clipped(PictureBox box)
{
    if (box.x0 < 0)
        box.x0 = 0;
    if (box.y0 < 0)
        box.y0 = 0;
    if (box.x1 > width)
        box.x1 = width;
    if (box.y1 > height)
        box.y1 = height;
    return box;
}

/* Whether a blend shows its dot at a place of the level. */
static bool blend_shows(const Blend *b, int x, int y)
{
    static const uint8_t dither[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

    if (b->edge && b->edge_count != 0) {
        int line = (y - b->edge_y) / b->edge_lines;

        line = y < b->edge_y || line < 0 ? 0 : line >= b->edge_count ? b->edge_count - 1 : line;
        if (x < b->edge[line])
            return false;
    }
    if (b->crest && b->crest_count != 0) {
        int column = (x - b->crest_x) / b->crest_dots;

        column = x < b->crest_x || column < 0 ? 0 : column >= b->crest_count ? b->crest_count - 1 : column;
        if (y < b->crest[column])
            return false;
    }
    if (b->fade_from != b->fade_to)
        return ((b->fade_down ? y : x) - b->fade_from) * 16 / (b->fade_to - b->fade_from) > dither[y & 3][x & 3];
    return true;
}

void compose_dots(PictureBox box, const uint16_t *dots, const uint32_t palette[PALETTE_COLOURS])
{
    PictureBox in = clipped(box);
    int across = box.x1 - box.x0;

    for (int y = in.y0; y < in.y1; y++)
        for (int x = in.x0; x < in.x1; x++) {
            uint16_t t = dots[(y - box.y0) * across + x - box.x0];

            if (t != 0) {
                picture[y * width + x] = palette[t % PALETTE_COLOURS];
                mark[y * width + x] = BACKGROUND_SOLID;
            }
        }
}

void compose_background(PictureBox box, const ComposeLine lines[PICTURE_HEIGHT_MAX], const void *map,
                        const ComposeTiles *tiles, const uint32_t palette[PALETTE_COLOURS], const Blend *blend, int level_x, int level_y)
{
    box = clipped(box);
    for (int y = box.y0; y < box.y1; y++) {
        uint32_t *out = picture + y * width;
        uint8_t *solid = mark + y * width;
        int map_y = lines[y].y, row = floor_div8(map_y), in_row = map_y - row * 8;
        int x = box.x0;

        while (x < box.x1) {
            int map_x = lines[y].x + x, column = floor_div8(map_x), in_column = map_x - column * 8;
            int end = x + 8 - in_column;

            if (end > box.x1)
                end = box.x1;
            if (!lines[y].shown) {
                for (; x < end; x++) {
                    out[x] = palette[0];
                    solid[x] = 0;
                }
                continue;
            }
            {
                npce_map_entry e = lines[y].entry(map, column, row);
                const uint8_t *texel = tiles->texel[e.tile % TILE_COUNT] + in_row * 8;
                const uint32_t *colours = palette + (e.palette & 15u) * 16u;

                if (e.tile == COMPOSE_NOTHING) {
                    x = end;
                    continue;
                }
                for (; x < end; x++, in_column++) {
                    uint8_t t = texel[in_column];

                    if (blend && ((t == 0 && !blend->backdrop) || !blend_shows(blend, level_x + x, level_y + y)))
                        continue;
                    out[x] = t != 0 ? colours[t] : palette[0];
                    solid[x] = t != 0 ? BACKGROUND_SOLID : 0;
                }
            }
        }
    }
}

/* The texel at a column and a row of a 16 by 16 cell: 64 words, 16 rows of each plane, the leftmost texel in bit 15. */
static unsigned cell_texel(const uint16_t (*words)[TILE_WORDS], unsigned cell, unsigned x, unsigned y)
{
    unsigned bit = 15u - x, first = (cell * CELL_TILES) % TILE_COUNT, value = 0;

    for (unsigned plane = 0; plane < 4u; plane++)
        value |= ((unsigned)(words[first + plane][y] >> bit) & 1u) << plane;
    return value;
}

void compose_sprite(const npce_sprite *s, int dx, int dy, const uint16_t (*words)[TILE_WORDS],
                    const uint32_t palette[PALETTE_COLOURS], const bool shown[PICTURE_HEIGHT_MAX], PictureBox within)
{
    const uint32_t *colours = palette + SPRITE_PALETTES + (s->palette & 15u) * 16u;
    int left = s->x + dx, top = s->y + dy;
    unsigned cells_across = s->width / 16u, cell = s->cell;

    if (left >= width || top >= height || left + s->width <= 0 || top + s->height <= 0)
        return;
    /* the bits of the pattern number that the console's sizes replace are ignored */
    if (cells_across == 2u)
        cell &= ~1u;
    if (s->height == 32u)
        cell &= ~2u;
    else if (s->height == 64u)
        cell &= ~6u;
    for (int y = 0; y < s->height; y++) {
        int at_y = top + y;
        unsigned from_y = (unsigned)(s->vflip ? s->height - 1 - y : y);

        if (at_y < 0 || at_y >= height || !shown[at_y])
            continue;
        for (int x = 0; x < s->width; x++) {
            int at_x = left + x;
            unsigned from_x = (unsigned)(s->hflip ? s->width - 1 - x : x), t;
            uint8_t *m;

            if (at_x < 0 || at_x >= width || at_x < within.x0 || at_x >= within.x1 || at_y < within.y0 || at_y >= within.y1)
                continue;
            m = &mark[at_y * width + at_x];
            if (*m & SPRITE_TAKEN)
                continue;
            t = cell_texel(words, cell + from_x / 16u + 2u * (from_y / 16u), from_x % 16u, from_y % 16u);
            if (t == 0)
                continue;
            if (s->in_front || !(*m & BACKGROUND_SOLID))
                picture[at_y * width + at_x] = colours[t];
            *m |= SPRITE_TAKEN;
        }
    }
}

const uint32_t *compose_picture(void)
{
    return picture;
}
