/* world.h: the castle shown live round the game, zoomed out (a proof of concept, not part of the game).
   The game itself runs as it always does. Helper processes run the same game's rooms, a screen of each, with the player
   left out; what their objects look like each frame comes back through shared memory and is drawn on the castle map. */
#ifndef WORLD_H
#define WORLD_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "npce/npce.h"

typedef struct WorldRoom { const char *name; uint8_t stage, section, entry, r0, c0, rows, cols; int w, h, x, y, before; } WorldRoom;
typedef struct WorldCell { uint8_t room, r, c; } WorldCell;      /* a screen of a room */
#include "system/world_rooms.h"

#define WORLD_BLOBS 64
#define WORLD_PIXELS 24576
typedef struct WorldBlob { int16_t x, y; uint16_t w, h; uint32_t at; } WorldBlob;
typedef struct WorldFrame { uint32_t count; WorldBlob blob[WORLD_BLOBS]; uint32_t px[WORLD_PIXELS]; } WorldFrame;
typedef struct WorldSlot { _Atomic uint32_t shown; uint32_t objects; uint32_t ready; WorldFrame frame[3]; } WorldSlot;
typedef struct WorldShared {
    _Atomic uint32_t run;               /* the helpers go on while this is set */
    _Atomic int32_t player_x, player_y; /* where Richter is on the map */
    _Atomic uint32_t follow, at;        /* a recording: the helpers keep to the game's count of updates */
    _Atomic uint32_t opened;            /* the helpers that have it open: then its file's name goes */
    _Atomic uint32_t tick[16];
    _Atomic uint32_t tick_us[16];
    WorldSlot slot[WORLD_CELLS];
} WorldShared;

/* the helper's side */
extern int world_worker;                /* not zero in a helper */
extern struct WorldJob { int stage, section, entry, x, y, w, h, pending, pending_section; } world_job;
void world_worker_update(void);
void world_stream_place(void);          /* object/stream.c */

/* the game's side */
void world_init(void);
bool world_update(const npce_input *in);       /* true: the game is held this update */
bool world_draw(void);                         /* true: the picture is the world's */

/* video/video.c */
#define WORLD_SIDE 64                   /* how far past each edge of its screen the game keeps its background and objects */
#define WORLD_WIDE (256 + 2 * WORLD_SIDE)
void world_soft_picture(uint32_t *out, unsigned rows_wanted, bool hud);     /* WORLD_WIDE wide, 0xFFRRGGBB */
unsigned world_brightness(void);
extern bool world_turn_left;
extern int world_turn_right;
extern int world_clip_top, world_clip_bottom;
void world_wide_clear(void);
void world_wide_put(unsigned object, const npce_sprite *s, int x);
void world_wide_show(void);
void world_places_write(FILE *f, unsigned update);
void world_parts_write(FILE *f, unsigned update, bool only_new);      /* a check */
unsigned world_soft_sprites(WorldFrame *f);    /* the sprite list as blobs, hidden where the background covers them */
unsigned world_rows(void);
void world_leftovers(bool keep);               /* the colours and tiles there now kept; or put where there are none now */
#endif
