/*
 * player_object_tables.c: the tables of Richter's objects (player_object_tables.h), over the tables as the game holds them
 * (player_object_data.h, written by tools/tablegen/gen_player_object.c from the player overlay). This file knows no address and
 * no place on the disc: it reads each table as the type it holds, and an index past the array's end (an index the game cannot give; see
 * player_object_data.h) ends the run.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_object_data.h"
#include "data/player_object_tables.h"

static void outside(const char *name, unsigned index, unsigned count)
{
    fprintf(stderr, "rondo: the table %s of Richter's objects has %u elements, none at %u (tools/tablegen/gen_player_object.c says which the game gives)\n",
            name, count, index);
    exit(1);
}

static unsigned in_table(const char *name, unsigned index, unsigned count)
{
    if (index >= count)
        outside(name, index, count);
    return index;
}

#define ELEMENTS(field) (unsigned)(sizeof player_object_data.field / sizeof player_object_data.field[0])
#define AT(field, index) player_object_data.field[in_table(#field, index, ELEMENTS(field))]

/* One reader per table: the element `index`, in the table's own type. */
#define TABLE(type, name, field) type name(unsigned index) { return AT(field, index); }
TABLE(uint8_t, player_object_companion_state_place, companion_place_by_state)
TABLE(uint8_t, player_object_kind3_edge_screen, kind3_edge_screens)
TABLE(uint8_t, player_object_kind3_animation, kind3_animations)
TABLE(int8_t, player_object_kind3_top_speed, kind3_top_speeds)
TABLE(uint8_t, player_object_kind7_frame, kind7_frames)
TABLE(int8_t, player_object_kind11_wobble, kind11_wobble)
TABLE(uint8_t, player_object_kind11_wobble_step, kind11_wobble_steps)
TABLE(uint8_t, player_object_kind11_angle, kind11_angles)
TABLE(uint8_t, player_object_kind6_angle, kind6_angles)
TABLE(uint8_t, player_object_kind8_delay, kind8_delays)
TABLE(uint8_t, player_object_kind15_frame, kind15_frames)
TABLE(uint8_t, player_object_kind17_attribute, kind17_attributes)
TABLE(uint8_t, player_object_kind18_sound, kind18_sounds)
TABLE(uint8_t, player_object_kind20_angle, kind20_angles)
TABLE(int16_t, player_object_kind3_ease, kind3_eases)
TABLE(int16_t, player_object_kind5_speed_y, kind5_speeds_y)
TABLE(int16_t, player_object_bounce_speed_x, bounce_speeds_x)
TABLE(int16_t, player_object_kind4_wall_reach, kind4_wall_reach)
TABLE(int16_t, player_object_kind12_across, kind12_across)
TABLE(int16_t, player_object_kind12_drop, kind12_drops)
TABLE(int16_t, player_object_kind13_reach_a, kind13_reach_a)
TABLE(int16_t, player_object_kind13_reach_b, kind13_reach_b)
TABLE(int16_t, player_object_kind19_pull, kind19_pulls)

PlayerCompanionPlace player_object_companion_place(unsigned pair)
{
    return AT(companion_places, pair);
}

/* the original read the pair of timers at (slot less 4) << 1 in a byte: the pair's number is in seven bits */
PlayerKind6Timers player_object_kind6_timers(unsigned slot_less_4)
{
    return player_object_data.kind6_timers[slot_less_4 & (PLAYER_KIND6_TIMERS - 1u)];
}

PlayerAnimList player_object_animation_list(unsigned animation)
{
    PlayerAnimList list = animation < PLAYER_OBJECT_ANIMATIONS ? player_object_data.animations[animation] : (PlayerAnimList){ 0, 0 };

    if (!list.steps) {
        fprintf(stderr, "rondo: Richter's objects have no animation %u (tools/tablegen/gen_player_object.c names those they start)\n",
                animation);
        exit(1);
    }
    return list;
}

Kind13List player_object_kind13_list(unsigned index)
{
    Kind13List list = index < PLAYER_KIND13_LISTS ? player_object_data.kind13_lists[index] : (Kind13List){ 0, 0 };

    if (!list.pieces) {
        fprintf(stderr, "rondo: kind $0D has no piece list %u (tools/tablegen/gen_player_object.c names the frames it shows)\n", index);
        exit(1);
    }
    return list;
}

int16_t player_object_kind3_deflect_speed(unsigned facing) { return AT(kind3_deflect_speeds, facing); }
uint16_t player_object_kind6_place_x(unsigned index) { return AT(kind6_places_x, index & (PLAYER_KIND6_PLACES - 1u)); }
uint16_t player_object_kind6_place_y(unsigned index) { return AT(kind6_places_y, index & (PLAYER_KIND6_PLACES - 1u)); }
uint16_t player_object_kind14_drop_y(unsigned place) { return AT(kind14_drops_y, place); }
uint16_t player_object_kind14_drop_x(unsigned place) { return AT(kind14_drops_x, place); }
