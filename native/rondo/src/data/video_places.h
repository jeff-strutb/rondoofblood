/*
 * video_places.h: places in the background map and in the pattern store, as the game's tables name them (decoded at build time
 * from the video memory addresses the original's data held; data/video_tables.h, data/vram_list.h).
 */
#ifndef RONDO_VIDEO_PLACES_H
#define RONDO_VIDEO_PLACES_H

typedef struct MapPlace {               /* an entry of the background map */
    unsigned column, row;
} MapPlace;

typedef struct TileWord {               /* a word of a tile of the pattern store (`word` may pass 15, on into the next tiles) */
    unsigned tile, word;
} TileWord;

#endif
