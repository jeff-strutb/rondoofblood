/*
 * object_sprites.c: WriteObjectSprites and EmitObjectSprites (src/rondo/system/layer_draw.c). The record wrote the four
 * words of each sprite to the video controller's sprite table at word $1000 (set up there and copied by the controller's
 * DMA each blank); here each sprite is one entry of the sprite list (video.h), which is how the picture takes it.
 */
#include "system/scene.h"
#include "system/state.h"
#include "video/object_sprites.h"
#include "video/video.h"

#define OVERLAY_BANK 0x0A               /* the bank the frame's last call maps: the sprite code's bank, whose tables are read here */
#define WINDOW_BASE (32u * 1024u)       /* the address its tables' pointers are counted from */
#define MIRROR_TABLE 0x19Fu             /* the tables' places in that bank: mirrored X by width, least X by width, */
#define X_MIN_TABLE 0x1A1u              /* the sprite sets' frame tables, */
#define SET_TABLE 0x1A3u
#define ORDER_TABLE 0x1B5u              /* and the order lists by stage value */
#define OBJECTS_IN_LIST 0x58
#define SPRITE_ROOM 64                  /* 63 and the entry that finds the room gone: the table's 64 */
#define PART_BYTES 5
#define Y_BIAS 0x40
#define X_BIAS 0x20
#define Y_LIMIT 0x130                   /* a part shows with its Y word below this, counted from 0 */
#define X_LIMIT 0x120
#define SKIP_ALTERNATE_FRAMES 0x10      /* an object whose attribute has this bit shows on alternate frames */

static const uint8_t *overlay_at(unsigned offset)
{
    return data_bank(OVERLAY_BANK) + offset;
}

/* A pointer the tables hold (an address counted from the window's base) as a place in the bank, or NULL. */
static const uint8_t *pointed(const uint8_t *word)
{
    unsigned address = (unsigned)(word[0] | word[1] << 8);

    return address < WINDOW_BASE ? 0 : overlay_at(address - WINDOW_BASE);
}

/* One object's parts; true when the room for sprites ran out. */
static bool emit_object(unsigned object, int *room)
{
    const Object *o = &g.objects[object % OBJECT_SLOTS];
    unsigned ypos = (unsigned)((o->y_hi << 8 | o->y_lo) + Y_BIAS) & 0xFFFFu;
    unsigned xpos = (unsigned)((o->x_hi << 8 | o->x_lo) + X_BIAS) & 0xFFFFu;
    const uint8_t *frames = pointed(overlay_at(SET_TABLE + ((o->sprite_set << 1) & 0xFFu)));
    const uint8_t *part, *description;
    unsigned parts;

    if (!frames)
        return false;
    description = pointed(frames + 2u * o->frame);
    if (!description)
        return false;
    parts = description[0];
    for (part = description + 1; parts != 0; parts--, part += PART_BYTES) {
        unsigned flags = part[0], wide = flags & 1u;
        unsigned y = (unsigned)(ypos + (int8_t)part[1]) & 0xFFFFu;
        int xoff = o->facing_left ? (int8_t)(uint8_t)(overlay_at(MIRROR_TABLE)[wide] - part[2]) : (int8_t)part[2];
        unsigned x = (unsigned)(xpos + xoff) & 0xFFFFu;
        unsigned attribute, palette = o->sprite_attr & 0x0Fu;
        SpriteWords sprite;

        if (y >= Y_LIMIT)
            continue;
        if (x >= X_LIMIT || (x < 0x100 && x < overlay_at(X_MIN_TABLE)[wide] && (x >> 8) == 0))
            continue;
        if (o->facing_left)
            flags ^= 0x08u;
        if (o->sprite_attr & 0x80u)
            attribute = (part[4] & 0x80u) | palette;
        else if (o->sprite_attr & 0x40u)
            attribute = (part[4] + palette) & 0x8Fu;
        else
            attribute = part[4] & 0x8Fu;
        attribute = (attribute ^ (o->sprite_flip & 0x80u)) & 0xFFu;
        sprite.y = (uint16_t)y;
        sprite.x = (uint16_t)x;
        sprite.pattern = (uint16_t)(part[3] | ((part[4] & 0x70u) >> 4) << 8);
        sprite.attributes = (uint16_t)(attribute | flags << 8);
        satb_put(&sprite);
        if (--*room < 0)
            return true;
    }
    return false;
}

void object_sprites_write(void)
{
    const uint8_t *list = pointed(overlay_at(ORDER_TABLE + ((g.raster_stage << 1) & 0xFFu)));
    int room = SPRITE_ROOM - 1;

    satb_clear();
    if (!list)
        return;
    for (unsigned i = 0; i < OBJECTS_IN_LIST; i++) {
        unsigned object = list[i];
        const Object *o = &g.objects[object % OBJECT_SLOTS];
        bool shows = o->frame != 0;

        if (shows && (o->sprite_attr & SKIP_ALTERNATE_FRAMES))
            shows = ((object ^ g.frame_tick) & 1u) != 0;
        if (shows && emit_object(object, &room))
            return;
    }
}
