/*
 * chain_tables.c: the chain's tables (chain_tables.h), at the addresses each overlay's copy of its code read them at, in the objects'
 * overlay.
 */
#include "data/chain_tables.h"
#include "data/data_internal.h"

typedef struct ChainPlaces {
    uint16_t sway_rows;                 /* four bytes a row: the phase step, then the scale, low bytes first */
    uint16_t waits;
    uint16_t steps;                     /* sixteen state indexes */
    uint16_t states;
    uint16_t speed_targets;             /* the target's high byte, two bytes apart */
    uint16_t speed_steps;               /* a word each, low byte first */
    uint16_t trail_places;
    uint16_t turn_frames;
    uint16_t turn_targets;
    uint16_t launches;                  /* four bytes a link: X speed, then Y speed, low bytes first */
    uint16_t flicker_frames;
    uint16_t piece_counts;
    uint16_t shot_list;
    uint16_t firing_list;
} ChainPlaces;

static const ChainPlaces places[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0BF9] = { 0xC6BCu, 0xC72Au, 0xC72Eu, 0xC73Eu, 0xC7CFu, 0xC7D4u, 0xC9A9u, 0xC9F3u, 0xCA20u, 0xCAA9u, 0xCB11u,
                              0xC961u, 0xCBBCu, 0xCBC3u },
    [OVERLAY_SECTOR_0D59] = { 0xB468u, 0xB4D6u, 0xB4DAu, 0xB4EAu, 0xB57Bu, 0xB580u, 0xB75Eu, 0xB7A8u, 0xB7D5u, 0xB85Eu, 0xB8C6u,
                              0xB70Du, 0xB987u, 0xB98Eu },
};

const uint8_t *chain_shot_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].shot_list);
}

const uint8_t *chain_firing_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].firing_list);
}

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

ChainSwayRow chain_sway_row(ObjectOverlay overlay, unsigned row)
{
    const uint8_t *r = overlay_bytes(places[overlay].sway_rows) + (uint8_t)(row << 2);
    ChainSwayRow sway = { word_of(r), word_of(r + 2) };

    return sway;
}

uint8_t chain_wait(ObjectOverlay overlay, unsigned pick)
{
    return overlay_bytes(places[overlay].waits)[pick & 3u];
}

uint8_t chain_next_state(ObjectOverlay overlay, unsigned step)
{
    return overlay_bytes(places[overlay].states)[overlay_bytes(places[overlay].steps)[step & 0x0Fu]];
}

uint8_t chain_speed_target(ObjectOverlay overlay, unsigned ease)
{
    return overlay_bytes(places[overlay].speed_targets)[(uint8_t)(ease << 1)];
}

uint16_t chain_speed_step(ObjectOverlay overlay, unsigned ease)
{
    return word_of(overlay_bytes(places[overlay].speed_steps) + (uint8_t)(ease << 1));
}

uint8_t chain_link_trail_place(ObjectOverlay overlay, unsigned link)
{
    return overlay_bytes(places[overlay].trail_places)[link & 0xFFu];
}

uint8_t chain_link_turn_frames(ObjectOverlay overlay, unsigned link)
{
    return overlay_bytes(places[overlay].turn_frames)[link & 0xFFu];
}

uint8_t chain_link_turn_target(ObjectOverlay overlay, unsigned link)
{
    return overlay_bytes(places[overlay].turn_targets)[link & 0xFFu];
}

ChainLaunch chain_link_launch(ObjectOverlay overlay, unsigned link)
{
    const uint8_t *r = overlay_bytes(places[overlay].launches) + (uint8_t)(link << 2);
    ChainLaunch launch = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return launch;
}

uint8_t chain_link_flicker_frame(ObjectOverlay overlay, unsigned bit)
{
    return overlay_bytes(places[overlay].flicker_frames)[bit & 1u];
}

uint8_t chain_piece_count(ObjectOverlay overlay, unsigned index)
{
    return overlay_bytes(places[overlay].piece_counts)[index % CHAIN_PIECE_COUNTS];
}
