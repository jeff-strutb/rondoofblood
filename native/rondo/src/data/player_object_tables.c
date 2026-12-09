/*
 * player_object_tables.c: the tables of Richter's objects (player_object_tables.h), over the tables as the game holds them
 * (player_object_data.h, written by tools/tablegen/gen_player_object.c from the player overlay). This file knows no address and
 * no place on the disc: it reads each table as the type it holds, and an index past the array's end (an index the game cannot give; see
 * player_object_data.h) is a fault (system/fault.h), named by the table, and the reader reads the table's first element.
 */
#include "data/player_object_data.h"
#include "data/player_object_tables.h"
#include "system/fault.h"

#define ELEMENTS(field) (unsigned)(sizeof player_object_data.field / sizeof player_object_data.field[0])
#define AT(field, index) player_object_data.field[fault_index(#field, "index", index, ELEMENTS(field))]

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

PlayerKind6Timers player_object_kind6_timers(unsigned slot_less_4)
{
    return AT(kind6_timers, slot_less_4);
}

PlayerAnimList player_object_animation_list(unsigned animation)
{
    for (unsigned i = 0; i < player_object_data.animation_count; i++)
        if (player_object_data.animations[i].number == animation)
            return player_object_data.animations[i].list;
    fault("player_object_animation_list", "animation", animation, player_object_data.animation_count);
    return player_object_data.animations[0].list;
}

Kind13List player_object_kind13_list(unsigned index)
{
    Kind13List list = AT(kind13_lists, index);

    if (!list.pieces) {
        fault("player_object_kind13_list", "piece list", index, ELEMENTS(kind13_lists));
        list = player_object_data.kind13_lists[0];
    }
    return list;
}

int16_t player_object_kind3_deflect_speed(unsigned facing) { return AT(kind3_deflect_speeds, facing); }
uint16_t player_object_kind6_place_x(unsigned index) { return AT(kind6_places_x, index); }
uint16_t player_object_kind6_place_y(unsigned index) { return AT(kind6_places_y, index); }
uint16_t player_object_kind14_drop_y(unsigned place) { return AT(kind14_drops_y, place); }
uint16_t player_object_kind14_drop_x(unsigned place) { return AT(kind14_drops_x, place); }
