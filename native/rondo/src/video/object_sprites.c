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
#include "system/state.h"
#include "video/object_sprites.h"
#include "video/video.h"

#define SPRITE_ROOM 64                  /* 63 and the entry that finds the room gone: the table's 64 */
#define Y_BIAS 0x40
#define X_BIAS 0x20
#define Y_LIMIT 0x130                   /* a part shows with its Y word below this, counted from 0 */
#define X_LIMIT 0x120
#define SKIP_ALTERNATE_FRAMES 0x10      /* an object whose attribute has this bit shows on alternate frames */
#define PART_WIDE 0x01u                 /* a part's flags: 32 pixels wide */
#define PART_FLIP_X 0x08u               /* mirrored across */
#define PART_HEIGHT_SHIFT 4             /* its height: 0 16 pixels, 1 32, 2 and 3 64 */
#define PART_HEIGHT_MASK 0x03u
#define PART_FLIP_Y 0x80u               /* mirrored down */
#define ATTRIBUTE_FRONT 0x80u           /* a part's attribute: in front of the layer */
#define ATTRIBUTE_PALETTE 0x0Fu
#define ATTRIBUTE_CELL_SHIFT 4          /* the part's attribute holds bits 8 to 10 of its pattern number in bits 4 to 6 */
#define ATTRIBUTE_CELL_MASK 0x70u
#define PATTERN_CELL_MASK 0x1FFu        /* the pattern counts 32-word halves of a cell: its bit 0 is not part of the cell */

/* One object's parts; true when the room for sprites ran out. */
static bool emit_object(unsigned object, int *room)
{
    const Object *o = &g.objects[object % OBJECT_SLOTS];
    unsigned ypos = (unsigned)(object_px_y(o) + Y_BIAS) & 0xFFFFu;
    unsigned xpos = (unsigned)(object_px_x(o) + X_BIAS) & 0xFFFFu;
    unsigned parts = sprite_frame_parts(o->sprite_set, o->frame);

    for (unsigned index = 0; index < parts; index++) {
        SpritePart part = sprite_frame_part(o->sprite_set, o->frame, index);
        unsigned flags = part.flags, wide = flags & 1u;
        unsigned y = (unsigned)(ypos + (int8_t)part.y) & 0xFFFFu;
        int xoff = o->facing_left ? (int8_t)(uint8_t)(sprite_mirror_x(wide) - part.x) : (int8_t)part.x;
        unsigned x = (unsigned)(xpos + xoff) & 0xFFFFu;
        unsigned attribute, palette = o->sprite_attr & 0x0Fu;
        npce_sprite sprite;
        unsigned height_code, pattern;

        if (y >= Y_LIMIT)
            continue;
        if (x >= X_LIMIT || (x < 0x100 && x < sprite_least_x(wide) && (x >> 8) == 0))
            continue;
        if (o->facing_left)
            flags ^= 0x08u;
        if (o->sprite_attr & 0x80u)
            attribute = (part.attribute & 0x80u) | palette;
        else if (o->sprite_attr & 0x40u)
            attribute = (part.attribute + palette) & 0x8Fu;
        else
            attribute = part.attribute & 0x8Fu;
        attribute = (attribute ^ (o->sprite_flip & 0x80u)) & 0xFFu;
        pattern = part.pattern | ((part.attribute & ATTRIBUTE_CELL_MASK) >> ATTRIBUTE_CELL_SHIFT) << 8;
        height_code = (flags >> PART_HEIGHT_SHIFT) & PART_HEIGHT_MASK;
        memset(&sprite, 0, sizeof sprite);
        sprite.x = (int32_t)x - X_BIAS;
        sprite.y = (int32_t)y - Y_BIAS;
        sprite.width = (flags & PART_WIDE) ? 32 : 16;
        sprite.height = (uint16_t)(height_code == 0 ? 16 : height_code == 1 ? 32 : 64);
        sprite.cell = (uint16_t)((pattern >> 1) & PATTERN_CELL_MASK);
        sprite.palette = (uint8_t)(attribute & ATTRIBUTE_PALETTE);
        sprite.in_front = (attribute & ATTRIBUTE_FRONT) != 0;
        sprite.hflip = (flags & PART_FLIP_X) != 0;
        sprite.vflip = (flags & PART_FLIP_Y) != 0;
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
    int room = SPRITE_ROOM - 1;

    sprites_clear();
    if (!sprite_draw_order(g.raster_stage, list))
        return;
    for (unsigned i = 0; i < SPRITE_ORDER_ENTRIES; i++) {
        unsigned object = list[i];
        const Object *o = &g.objects[object % OBJECT_SLOTS];
        bool shows = o->frame != 0;

        if (shows && (o->sprite_attr & SKIP_ALTERNATE_FRAMES))
            shows = ((object ^ g.frame_tick) & 1u) != 0;
        if (shows && emit_object(object, &room)) {
            keep_last_entry();          /* the room ran out: the 64th was written */
            return;
        }
    }
    if (room == 0) {                    /* 63 written, the count left zero: no clear, the 64th stands as it was */
        if (last_entry_set)
            sprite_put(last_entry);
    } else {
        last_entry_set = false;         /* the rest of the room, the 64th with it, cleared to zero words (shown nowhere) */
    }
}
