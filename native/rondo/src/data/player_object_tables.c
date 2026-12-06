/*
 * player_object_tables.c: the tables of Richter's objects (player_object_tables.h), over the tables as the game holds them
 * (player_object_data.h, written by tools/tablegen/gen_player_object.c from the player overlay). This file knows no address and
 * no place on the disc: it maps each table to its array, and an index past the array's end (an index the game cannot give; see
 * player_object_data.h) ends the run.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_object_data.h"
#include "data/player_object_tables.h"

typedef struct Bytes {
    const char *name;
    const uint8_t *at;
    unsigned count;
} Bytes;

typedef struct Words {
    const char *name;
    const uint16_t *at;
    unsigned count;
} Words;

#define BYTES(field) { #field, player_object_data.field, (unsigned)(sizeof player_object_data.field / sizeof player_object_data.field[0]) }
#define WORDS(field) BYTES(field)

static const Bytes byte_tables[POT_BYTE_TABLES] = {
    [POT_COMPANION_PLACES] = BYTES(companion_places),
    [POT_COMPANION_PLACE_BY_STATE] = BYTES(companion_place_by_state),
    [POT_KIND3_EDGE_SCREENS] = BYTES(kind3_edge_screens),
    [POT_KIND3_ANIMATIONS] = BYTES(kind3_animations),
    [POT_KIND3_TOP_SPEEDS] = BYTES(kind3_top_speeds),
    [POT_KIND6_TIMERS] = BYTES(kind6_timers),
    [POT_KIND7_FRAMES] = BYTES(kind7_frames),
    [POT_KIND11_WOBBLE] = BYTES(kind11_wobble),
    [POT_KIND11_WOBBLE_STEPS] = BYTES(kind11_wobble_steps),
    [POT_KIND11_ANGLES] = BYTES(kind11_angles),
    [POT_KIND6_ANGLES] = BYTES(kind6_angles),
    [POT_KIND8_DELAYS] = BYTES(kind8_delays),
    [POT_KIND15_FRAMES] = BYTES(kind15_frames),
    [POT_KIND17_ATTRIBUTES] = BYTES(kind17_attributes),
    [POT_KIND18_SOUNDS] = BYTES(kind18_sounds),
    [POT_KIND20_ANGLES] = BYTES(kind20_angles)
};

static const Words word_tables[POT_WORD_TABLES - POT_KIND3_EASES] = {
    [POT_KIND3_EASES - POT_KIND3_EASES] = WORDS(kind3_eases),
    [POT_KIND5_SPEEDS_Y - POT_KIND3_EASES] = WORDS(kind5_speeds_y),
    [POT_BOUNCE_SPEEDS_X - POT_KIND3_EASES] = WORDS(bounce_speeds_x),
    [POT_KIND4_WALL_REACH - POT_KIND3_EASES] = WORDS(kind4_wall_reach),
    [POT_KIND12_ACROSS - POT_KIND3_EASES] = WORDS(kind12_across),
    [POT_KIND12_DROPS - POT_KIND3_EASES] = WORDS(kind12_drops),
    [POT_KIND13_REACH_A - POT_KIND3_EASES] = WORDS(kind13_reach_a),
    [POT_KIND13_REACH_B - POT_KIND3_EASES] = WORDS(kind13_reach_b),
    [POT_KIND19_PULLS - POT_KIND3_EASES] = WORDS(kind19_pulls)
};

static void outside(const char *name, unsigned index, unsigned count)
{
    fprintf(stderr, "rondo: the table %s of Richter's objects has %u elements, none at %u (tools/tablegen/gen_player_object.c says which the game gives)\n",
            name, count, index);
    exit(1);
}

uint8_t player_object_table8(PlayerObjectTable table, unsigned index)
{
    const Bytes *t = &byte_tables[table];

    if (index >= t->count)
        outside(t->name, index, t->count);
    return t->at[index];
}

uint16_t player_object_table16(PlayerObjectTable table, unsigned index)
{
    const Words *t = &word_tables[table - POT_KIND3_EASES];

    if (index >= t->count)
        outside(t->name, index, t->count);
    return t->at[index];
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

static unsigned in_table(const char *name, unsigned index, unsigned count)
{
    if (index >= count)
        outside(name, index, count);
    return index;
}

#define ELEMENTS(field) (unsigned)(sizeof player_object_data.field / sizeof player_object_data.field[0])
#define AT(field, index) player_object_data.field[in_table(#field, index, ELEMENTS(field))]

int16_t player_object_kind3_deflect_speed(unsigned facing) { return AT(kind3_deflect_speeds, facing); }
uint16_t player_object_kind6_place_x(unsigned index) { return AT(kind6_places_x, index & (PLAYER_KIND6_PLACES - 1u)); }
uint16_t player_object_kind6_place_y(unsigned index) { return AT(kind6_places_y, index & (PLAYER_KIND6_PLACES - 1u)); }
uint16_t player_object_kind14_drop_y(unsigned place) { return AT(kind14_drops_y, place); }
uint16_t player_object_kind14_drop_x(unsigned place) { return AT(kind14_drops_x, place); }
