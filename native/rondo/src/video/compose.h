/*
 * compose.h: a picture put together in the game's own memory, for a picture the console's one map, 32 palettes and 64 sprites
 * cannot hold: the wide view of a joined stage (world/), where several rooms of the original, each with its own tiles, colours and
 * bands, are in sight at once. Each room draws its part with these: the background into a box of the picture, line by line from the
 * line's own scroll, then the sprites over all of it, by the console's rule (the first sprite of the list with a texel at a dot has the
 * dot; a sprite behind the background shows only where the background's texel is 0).
 */
#ifndef RONDO_COMPOSE_H
#define RONDO_COMPOSE_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"
#include "video/video.h"
#include "video/view.h"

#define PICTURE_WIDTH_MAX (VIEW_SCREEN_WIDTH + 2 * VIEW_MARGIN_MAX)
#define PICTURE_HEIGHT_MAX 240

/* One line of a background: the texel at the picture's column 0 and this line, told in what `entry` reads. */
typedef struct ComposeLine {
    int x, y;
    ComposeEntry entry;
    bool shown;                         /* false: the line is all backdrop */
} ComposeLine;

/* A room's tiles as the picture reads them: a texel a byte, unpacked from the store's words when they change. */
typedef struct ComposeTiles {
    uint8_t texel[TILE_COUNT][64];
} ComposeTiles;

/* A tile's 16 planar words unpacked. */
void compose_tile_unpack(const uint16_t words[TILE_WORDS], uint8_t texel[64]);
/* A nine-bit colour as the engine shows it, 0xAARRGGBB. */
uint32_t compose_colour(uint16_t grb9);

/* The picture begun: its size, all of it `colour`, no background and no sprite at any dot. */
void compose_begin(int width, int height, uint32_t colour);
/* An entry that is nowhere: where a blend has no piece. */
#define COMPOSE_NOTHING 0xFFFFu
/* The background of one room in `box`: lines[y] for each line y of the picture in the box. `blend`: how it is laid over what is there, with
   the level's dot at the picture's first; NULL: over all of the box. */
void compose_background(PictureBox box, const ComposeLine lines[PICTURE_HEIGHT_MAX], const void *map,
                        const ComposeTiles *tiles, const uint32_t palette[PALETTE_COLOURS], const Blend *blend, int level_x, int level_y);
/* Dots over the picture: `dots` the box's, row by row, each an entry of the palette; 0 leaves what is there. */
void compose_dots(PictureBox box, const uint16_t *dots, const uint32_t palette[PALETTE_COLOURS]);
/* A sprite with the room's words and colours; lines[y] false: no sprite of the room shows at line y; and only what of it is inside `within`. */
void compose_sprite(const npce_sprite *sprite, int dx, int dy, const uint16_t (*words)[TILE_WORDS],
                    const uint32_t palette[PALETTE_COLOURS], const bool shown[PICTURE_HEIGHT_MAX], PictureBox within);
/* The picture as it stands: width * height colours, 0xAARRGGBB, rows top first. */
const uint32_t *compose_picture(void);

#endif
