/*
 * object_sprites.c: WriteObjectSprites and EmitObjectSprites (src/rondo/system/layer_draw.c). The record wrote the four
 * words of each sprite to the video controller's sprite table (copied by the controller's DMA each blank); here each sprite
 * is one entry of the sprite list (video.h), built from the part's data with its position, size, cell, palette, flips and
 * priority as fields.
 */
#include <string.h>

#include "data/video_tables.h"
#include "object/object.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/object_sprites.h"
#include "video/video.h"
#include "video/view.h"
#include "world/world.h"

#define SPRITE_ROOM 64                  /* 63 and the entry that finds the room gone: the table's 64 */
#define Y_BIAS 0x40
#define X_BIAS 0x20
#define Y_LIMIT 0x130                   /* a part shows with its Y word below this, counted from 0 */
#define X_LIMIT 0x120
#define ROOM_LINES 224
#define JOIN_DOTS 128                   /* the longest way between two rooms (world/rooms.c) */
#define SKIP_ALTERNATE_FRAMES 0x10      /* an object whose attribute has this bit shows on alternate frames */

/* The object a draw-order entry names: the table's entries are slot numbers, so one past the slots is a fault (slot 0). */
static const Object *drawn_object(unsigned object)
{
    return &g.objects[fault_index("object_sprites_write", "draw order slot", object, OBJECT_SLOTS)];
}

/* One object's parts; true when the room for sprites ran out. */
static bool emit_object(unsigned object, int *room)
{
    const Object *o = drawn_object(object);
    unsigned ypos = (unsigned)(object_px_y(o) + Y_BIAS) & 0xFFFFu;
    unsigned xpos = (unsigned)(object_px_x(o) + X_BIAS) & 0xFFFFu;
    unsigned parts = sprite_frame_parts(o->sprite_set, o->frame);
    int margin = view_margin();

    for (unsigned index = 0; index < parts; index++) {
        SpritePart part = sprite_frame_part(o->sprite_set, o->frame, index);
        unsigned wide = part.wide;
        unsigned y = (unsigned)(ypos + part.y) & 0xFFFFu;
        int xoff = o->facing_left ? (int8_t)(uint8_t)(sprite_mirror_x(wide) - part.x) : part.x;
        unsigned x = (unsigned)(xpos + xoff) & 0xFFFFu;
        unsigned palette = o->sprite_attr & 0x0Fu;
        unsigned part_palette = part.palette;
        unsigned high_group = (unsigned)part.front << 3 | part.pattern_high;
        bool flip_x = part.flip_x, front;
        npce_sprite sprite;

        if (margin != 0) {              /* between two rooms the view is up to a room above or below the screen of the one he is in */
            int top = (int16_t)(uint16_t)y;

            if (top >= Y_LIMIT + ROOM_LINES || top < -ROOM_LINES)
                continue;
            y = (unsigned)top;
        } else if (y >= Y_LIMIT) {
            continue;
        }
        if (margin != 0) {              /* a wide picture shows a part with any of it inside the picture */
            int left = (int16_t)(uint16_t)(x - X_BIAS), out = margin;

            if (left >= VIEW_SCREEN_WIDTH + out || left + (wide ? 32 : 16) <= -out)
                continue;
            x = (unsigned)(left + X_BIAS);
        } else if (x >= X_LIMIT || (x < 0x100 && x < sprite_least_x(wide) && (x >> 8) == 0)) {
            continue;
        }
        if (o->facing_left)
            flip_x = !flip_x;
        /* The part's attribute byte (front in bit 7, the pattern's bits 8 to 10 in bits 4 to 6, the palette in bits 0 to 3) took the
           object's palette by an add when the object's attribute bit 6 was set: the palette's carry went up through those bits. */
        if (o->sprite_attr & 0x80u) {
            part_palette = palette;
        } else if (o->sprite_attr & 0x40u) {
            part_palette += palette;
            high_group += part_palette >> 4;
            part_palette &= 0x0Fu;
        }
        front = ((high_group >> 3) & 1u) != 0;
        if (o->sprite_flip & 0x80u)
            front = !front;
        memset(&sprite, 0, sizeof sprite);
        sprite.x = (int32_t)x - X_BIAS;         /* x as a signed place: one left of the picture wraps back below 0 */
        sprite.y = (int32_t)y - Y_BIAS;
        sprite.width = wide ? 32 : 16;
        sprite.height = (uint16_t)(part.height_code == 0 ? 16 : part.height_code == 1 ? 32 : 64);
        sprite.cell = part.cell;
        sprite.palette = (uint8_t)part_palette;
        sprite.in_front = front;
        sprite.hflip = flip_x;
        sprite.vflip = part.flip_y;
        sprite_put(sprite);
        if (--*room < 0)
            return true;
    }
    return false;
}

/* The table's last entry as the controller's table holds it: the record cleared what was left of the room only while the count
   of sprites left was not zero, so a frame that wrote exactly 63 left the 64th as an earlier frame wrote it. */
static npce_sprite last_entry;
STATE_KEEP(last_entry);
static bool last_entry_set;
STATE_KEEP(last_entry_set);

static void keep_last_entry(void)
{
    const npce_sprite *list;
    unsigned count = sprite_list_read(&list);

    if (count == SPRITE_ROOM) {
        last_entry = list[SPRITE_ROOM - 1];
        last_entry_set = true;
    }
}

void object_sprites_write(void)
{
    uint8_t list[SPRITE_ORDER_ENTRIES];
    int room = view_margin() != 0 ? SPRITE_LIST_WIDE - 1 : SPRITE_ROOM - 1;

    sprites_clear();
    if (!sprite_draw_order(g.raster_stage, list))
        return;
    for (unsigned i = 0; i < SPRITE_ORDER_ENTRIES; i++) {
        unsigned object = list[i];
        const Object *o = drawn_object(object);
        bool shows = o->frame != 0;

        if (shows && (o->sprite_attr & SKIP_ALTERNATE_FRAMES))
            shows = ((object ^ g.frame_tick) & 1u) != 0;
        /* the bands are the level's objects' alone: the player's things have other uses for the byte */
        sprites_put_where(object >= OBJECT_END_ENEMY ? STANDS_ON_SCREEN
                          : object >= OBJECT_FIRST_ENEMY && (o->scroll_band & OBJ_SCROLL_BAND_MASK) != 0 ? STANDS_FAR : STANDS_IN_ROOM);
        if (shows && emit_object(object, &room)) {
            keep_last_entry();          /* the room ran out: the 64th was written */
            return;
        }
    }
    if (view_margin() != 0)             /* the console's table and what it kept are the original picture's */
        return;
    if (room == 0) {                    /* 63 written, the count left zero: no clear, the 64th stands as it was */
        if (last_entry_set)
            sprite_put(last_entry);
    } else {
        last_entry_set = false;         /* the rest of the room, the 64th with it, cleared to zero words (shown nowhere) */
    }
}
