/*
 * lob_tables.c: the lob's and the faller's tables (lob_tables.h), at the addresses each overlay's copy of their code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/lob_tables.h"

typedef struct LobPlaces {
    uint16_t speeds;                    /* a word each, low byte first */
    uint16_t list;
    uint16_t fall_lists;                /* a list's address each, low byte first */
} LobPlaces;

static const LobPlaces places[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_07D9] = { 0xBA21u, 0xB848u, 0xBA89u },
    [OVERLAY_SECTOR_0BF9] = { 0xBEF0u, 0xBCFFu, 0xBF58u },
    [OVERLAY_SECTOR_0D59] = { 0xCBEDu, 0xC9EFu, 0xCC55u },
};

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

int16_t lob_speed(ObjectOverlay overlay, unsigned distance_step)
{
    return (int16_t)word_of(overlay_bytes(places[overlay].speeds) + (uint8_t)(distance_step << 1));
}

const uint8_t *lob_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].list);
}

const uint8_t *lob_fall_list(ObjectOverlay overlay, unsigned pick)
{
    return overlay_bytes(word_of(overlay_bytes(places[overlay].fall_lists) + (uint8_t)(pick << 1)));
}
