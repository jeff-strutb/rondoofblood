/*
 * glow.c: the firelight of a joined map (glow.h).
 */
#include <stdbool.h>
#include <string.h>

#include "system/dev_start.h"
#include "system/dev_state.h"
#include "system/state.h"
#include "video/compose.h"
#include "video/glow.h"
#include "world/place.h"
#include "world/world.h"

#define GLOW_COLOURS 256                /* the background's: nothing of the sprites' is a fire's */
#define SWELL_FRAMES 256                /* the sky once brighter and darker: g.wave_counter's round, so that every room's is the same sky */

typedef struct Glow {
    uint8_t kind;                       /* GlowKind; GLOW_NONE: shown as it is */
    uint8_t at, frames;                 /* how far a flowing colour is on its way */
    uint16_t colour;                    /* what the palette holds: another there was written by something else, and shows as it is */
    uint32_t from;
} Glow;

static Glow glow[GLOW_COLOURS];
STATE_KEEP(glow);

/* The first stage's town: the lists that write whole skies and streets of fire. Its small fires and torches are as they were. */
static const struct {
    uint8_t list, kind, slower;
} town_lists[] = {
    { 0x87, GLOW_SKY, 1 },              /* the sky over the upper street */
    { 0x88, GLOW_FLOWS, 1 },            /* the houses burning behind the street */
    { 0x8A, GLOW_FLOWS, 3 },            /* the sky behind them: two palettes, by turns over four times a second */
};

static int town_list(StageId stage, uint8_t list)
{
    if (!world_joined() || dev_original_colours() || !stage_equal(stage, (StageId)STAGE_ID_INIT(1, false, false, false)))
        return -1;
    for (unsigned i = 0; i < sizeof town_lists / sizeof town_lists[0]; i++)
        if (town_lists[i].list == list)
            return (int)i;
    return -1;
}

GlowKind glow_of_list(StageId stage, uint8_t list)
{
    int i = town_list(stage, list);

    return i < 0 ? GLOW_NONE : (GlowKind)town_lists[i].kind;
}

unsigned glow_hold(StageId stage, uint8_t list, unsigned hold)
{
    int i = town_list(stage, list);

    return i < 0 ? hold : (hold + 1u) * town_lists[i].slower - 1u;
}

/* Between two shown colours, `at` of `of` of the way. */
static uint32_t between(uint32_t a, uint32_t b, int at, int of)
{
    uint32_t mixed = 0xFF000000u;

    for (unsigned shift = 0; shift < 24; shift += 8) {
        int from = (int)(a >> shift & 0xFFu), to = (int)(b >> shift & 0xFFu);

        mixed |= (uint32_t)(from + (to - from) * at / of) << shift;
    }
    return mixed;
}

/* The colour most of them are. */
static uint16_t commonest(const uint16_t *colours, unsigned count)
{
    unsigned best = 0;
    uint16_t found = 0;

    for (unsigned i = 0; i < count; i++) {
        unsigned same = 0;

        for (unsigned k = 0; k < count; k++)
            same += colours[k] == colours[i];
        if (same > best) {
            best = same;
            found = colours[i];
        }
    }
    return found;
}

void glow_written(GlowKind kind, unsigned first, unsigned count, const uint16_t *colours, unsigned frames)
{
    uint16_t sky = kind == GLOW_SKY ? commonest(colours, count) : 0;

    for (unsigned i = 0; i < count && first + i < GLOW_COLOURS; i++) {
        Glow *c = &glow[first + i];

        if (kind == GLOW_NONE) {
            c->kind = GLOW_NONE;
        } else if (kind == GLOW_SKY) {
            c->kind = colours[i] == sky ? GLOW_SKY : GLOW_NONE;         /* a spark, or the sky */
        } else {
            uint32_t shown = c->kind == GLOW_FLOWS ? glow_colour(first + i, c->colour) : compose_colour(colours[i]);

            *c = (Glow){ .kind = GLOW_FLOWS, .frames = (uint8_t)(frames < 1 ? 1 : frames), .from = shown };
        }
        c->colour = colours[i];
    }
}

void glow_frame(void)
{
    for (unsigned i = 0; i < GLOW_COLOURS; i++)
        if (glow[i].kind == GLOW_FLOWS && glow[i].at < glow[i].frames)
            glow[i].at++;
}

/* From 0 to 256 and back in a round of the wave counter, slowest at both ends. */
static int swell(void)
{
    int t = g.wave_counter % SWELL_FRAMES;

    t = 2 * (t < SWELL_FRAMES / 2 ? t : SWELL_FRAMES - t);
    return (3 * t * t - 2 * t * t / 256 * t) / 256;
}

uint32_t glow_colour(unsigned index, uint16_t colour)
{
    static const uint16_t sky_dark = 2u << 3, sky_bright = 3u << 3;     /* the two reds the original's sky goes between */
    const Glow *c = &glow[index % GLOW_COLOURS];

    if (index >= GLOW_COLOURS || c->kind == GLOW_NONE || c->colour != colour)
        return compose_colour(colour);
    if (c->kind == GLOW_SKY)
        return between(compose_colour(sky_dark), compose_colour(sky_bright), swell(), 256);
    return between(c->from, compose_colour(colour), c->at, c->frames);
}

void glow_place_parts(void)
{
    place_part(&glow, sizeof glow);
}
