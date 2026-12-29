/*
 * place.c: the rooms' own state, kept and brought back (place.h).
 */
#include <stdint.h>
#include <string.h>

#include "object/object.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/glow.h"
#include "world/place.h"

#define PLACE_BYTES (768u * 1024u)      /* what one room keeps: its tiles, map, terrain and objects; checked as it is kept */

static uint8_t kept[PLACE_COUNT][PLACE_BYTES];
static uint8_t *at;                     /* where the next thing is kept, in the room whose list is being gone through */
static size_t left;
static bool keeping;

static unsigned place_now;

bool place_being_kept(unsigned *place)
{
    *place = place_now;
    return keeping;
}

const uint8_t *place_next(void)
{
    return at;
}

void place_part(void *thing, size_t bytes)
{
    if (bytes > left) {                 /* a fault: the room has more than its space, and the thing is not kept */
        fault("place_part", "room bytes", (unsigned)bytes, (unsigned)left);
        return;
    }
    if (keeping)
        memcpy(at, thing, bytes);
    else
        memcpy(thing, at, bytes);
    at += bytes;
    left -= bytes;
}

/* The list channels and script slots of the player and the status bar: his pose's art, his item's and his colours (player/player_state.c,
   player_items.c), the status bar's (hud/). They go with him from room to room, and what the channels write is his in every room. */
bool place_channel_of_player(unsigned channel)
{
    return channel == 2 || channel == 6 || channel == 7;
}

bool place_script_of_player(unsigned slot)
{
    return slot == 1 || slot == 2 || slot == 7 || slot == 11;
}

#define PART(field) place_part(&g.field, sizeof g.field)

void state_place_parts(void)
{
    /* which room, and how it is played */
    PART(stage);
    PART(section_index);
    PART(section_entry);
    /* the picture's effect */
    PART(raster_effect);
    PART(raster_arg);
    PART(raster_stage);
    PART(raster_effect_now);
    PART(raster_line);
    PART(raster_step);
    /* the scroll and the camera */
    PART(scroll_x);
    PART(scroll_y);
    PART(band_x);
    PART(band_y);
    PART(column_blocks);
    PART(step_y);
    PART(step_x);
    PART(y_hi_screen);
    PART(x_hi_screen);
    PART(speed_x);
    PART(speed_y);
    PART(camera_screen_byte);
    PART(camera_mode);
    PART(level_y_word);
    PART(scroll_y_offset);
    PART(water_line);
    PART(camera_wave_phase);
    PART(scroll_x_min_screen);
    PART(scroll_x_max);
    PART(scroll_y_min_screen);
    PART(scroll_y_max);
    PART(band_y_frac_step);
    /* the level, its stream and its marks */
    PART(level_stream);
    PART(level_axis);
    PART(stream_step);
    PART(object_cue_index);
    PART(level_full_walk);
    PART(screen_map);
    PART(boss_gauge_shown);
    PART(stage_door_held);
    PART(stage_hit_report);
    PART(stage_mask_buffer);
    /* its objects, scripts and lists: the slots below the first enemy's and the status bar's are the player's */
    place_part(object_first_enemy(), (OBJECT_END_ENEMY - OBJECT_FIRST_ENEMY) * sizeof(Object));
    for (unsigned i = 0; i < SCRIPT_SLOTS; i++)
        if (!place_script_of_player(i))
            PART(script_slots[i]);
    for (unsigned i = 0; i < LIST_CHANNELS; i++)
        if (!place_channel_of_player(i))
            PART(list_channels[i]);
}

/* Goes through every module's list. */
static void all_parts(unsigned place, bool keep)
{
    place = fault_index("all_parts", "place", place, PLACE_COUNT);
    at = kept[place];
    place_now = place;
    left = PLACE_BYTES;
    keeping = keep;
    state_place_parts();
    video_place_parts();
    raster_place_parts();
    glow_place_parts();
    layers_place_parts();
    terrain_place_parts();
    stream_place_parts();
    loop_place_parts();
    channels_place_parts();
    effects_place_parts();
    tile_script_place_parts();
    scene_place_parts();
    sprite_tables_place_parts();
    object_tables_place_parts();
    stage_load_place_parts();
    system_lists_place_parts();
}

void place_keep(unsigned place)
{
    all_parts(place, true);
}

void place_bring(unsigned place)
{
    all_parts(place, false);
}
