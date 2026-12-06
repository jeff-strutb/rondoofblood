/*
 * secret_pickup_tables.c: the secret stages' pickup's numbers by overlay (secret_pickup_tables.h), read from each overlay's code on
 * the disc: the start (SubStepPickupStart05CA6D3 and its copies), the rounds, the spawn, the rest, the piece (FlungObject05CB and its
 * copies), and the addresses their frame lists, the piece's speeds and the pattern table lie at.
 */
#include "data/data_internal.h"
#include "data/secret_pickup_tables.h"

typedef struct PickupPlaces {
    bool present;
    SecretPickup numbers;
    uint16_t wait_list, fall_list, patterns;
    uint16_t piece_speeds, piece_list;  /* four X speeds then four Y speeds, a word each; the list it flies with */
} PickupPlaces;

#define PIECE_Y_SPEEDS 8u               /* the Y speeds lie this far after the X speeds */

static const PickupPlaces places[OBJECT_OVERLAYS] = {
    /*                         set place                     x       y     list  start      first             second      raster piece sound kind  far       wait    fall    patterns  speeds  fly */
    [OVERLAY_SECTOR_05C9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, false }, 0xAF2C, 0xAFDB, 0xAC2C, 0xB0A9, 0xB0D8 },
    [OVERLAY_SECTOR_0729] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, true  }, 0xAF5C, 0xB00B, 0xAC34, 0xB0E1, 0xB110 },
    [OVERLAY_SECTOR_0889] = { true, { 7, PICKUP_PLACE_FIXED,       0x0080, 0x30, 0x84, 0x83, 5, 0x84, 5, 0x4C, 0x8A, 5, false, 0x2E, 0x58, 0x2D, false }, 0xC068, 0xC117, 0xBD4C, 0xC1E7, 0xC216 },
    [OVERLAY_SECTOR_09E9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, true,  0x32, 0x0D, 0x31, false }, 0xBDAD, 0xBE60, 0xC140, 0xBF2E, 0xBF5D },
    [OVERLAY_SECTOR_0B49] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x82, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x22, 0x0D, 0x21, false }, 0xB1B7, 0xB266, 0xAB45, 0xB334, 0xB363 },
    [OVERLAY_SECTOR_0CA9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x2F, 0x0D, 0x2E, false }, 0xAF78, 0xB027, 0xAB57, 0xB0F5, 0xB124 },
    [OVERLAY_SECTOR_0E09] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x22, 0x0D, 0x21, false }, 0xAD3C, 0xADEB, 0xAB8E, 0xAEB9, 0xAEE8 },
    [OVERLAY_SECTOR_0F69] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, false }, 0xAE68, 0xAF17, 0xC68A, 0xAFE5, 0xB014 },
    [OVERLAY_SECTOR_10C9] = { true, { 0, PICKUP_PLACE_LEVEL,       0x0470, 0x28, 0x81, 0xA0, 8, 0xA1, 8, 0x01, 0xA7, 5, false, 0x2A, 0x0D, 0x29, false }, 0xAFC4, 0xB073, 0xAB04, 0xB141, 0xB170 },
    [OVERLAY_SECTOR_13F9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x85, 0x91, 5, 0x92, 5, 0x02, 0x98, 5, true,  0x44, 0x0E, 0x43, false }, 0xAF82, 0xB035, 0xC605, 0xB103, 0xB132 },
    [OVERLAY_SECTOR_16C9] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x18, 0x81, 0x87, 5, 0x88, 5, 0x01, 0x8E, 5, false, 0x2A, 0x0D, 0x29, false }, 0xAF94, 0xB043, 0xAAC7, 0xB111, 0xB140 },
    /* stage 16's main route carries the secret routes' pickup (kinds $30 and $31): AF04 to B147 and B09A, checked operand by operand */
    [OVERLAY_SECTOR_18D9] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x18, 0x90, 0x89, 8, 0x8A, 8, 0x01, 0x90, 5, false, 0x31, 0x0D, 0x30, false }, 0xAF9C, 0xB04B, 0xAA8F, 0xB119, 0xB148 },
};

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

const SecretPickup *secret_pickup_of(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS || !places[overlay].present)
        return NULL;
    return &places[overlay].numbers;
}

const uint8_t *secret_pickup_wait_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].wait_list);
}

const uint8_t *secret_pickup_fall_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].fall_list);
}

const uint8_t *secret_piece_fly_list(ObjectOverlay overlay)
{
    return overlay_bytes(places[overlay].piece_list);
}

int16_t secret_piece_vx(ObjectOverlay overlay, unsigned pick)
{
    return (int16_t)word_of(overlay_bytes((uint16_t)(places[overlay].piece_speeds + 2u * (pick & 3u))));
}

int16_t secret_piece_vy(ObjectOverlay overlay, unsigned pick)
{
    return (int16_t)word_of(overlay_bytes((uint16_t)(places[overlay].piece_speeds + PIECE_Y_SPEEDS + 2u * (pick & 3u))));
}

/* @routine 05CA:41B ErodePattern05CA41B (the table of eight addresses), 05CA:43C ErodeVramWords05CA43C (the low byte stepped)
   @routine 072A:423 ErodePattern072A423
   @routine 072A:444 ErodeVramWords072A444
   @routine 072C:520 ErodePattern072C520
   @routine 088C:53B ErodePattern088C53B
   @routine 088C:55C ErodeVramWords088C55C
   @routine 09ED:12F ErodePattern09ED12F
   @routine 09ED:150 ErodeVramWords09ED150
   @routine 0B4A:334 ErodePattern0B4A334
   @routine 0B4A:355 ErodeVramWords0B4A355
   @routine 0CAA:346 ErodePattern0CAA346
   @routine 0CAA:367 ErodeVramWords0CAA367
   @routine 0E0A:37D ErodePattern0E0A37D
   @routine 0E0A:39E ErodeVramWords0E0A39E
   @routine 0F6D:679 ErodePattern0F6D679
   @routine 0F6D:69A ErodeVramWords0F6D69A
   @routine 10CA:2F3 ErodePattern10CA2F3
   @routine 10CA:314 ErodeVramWords10CA314
   @routine 13FD:5F4 ErodePattern13FD5F4
   @routine 13FD:615 ErodeVramWords13FD615
   @routine 16CA:2B6 ErodePattern16CA2B6
   @routine 16CA:2D7 ErodeVramWords16CA2D7
   @routine 18DA:27E ErodePattern18DA27E
   @routine 18DA:29F ErodeVramWords18DA29F */
TileWord secret_pickup_pattern_word(ObjectOverlay overlay, unsigned pattern, unsigned word)
{
    const uint8_t *entry = overlay_bytes((uint16_t)(places[overlay].patterns + 2u * (pattern & 7u)));
    uint8_t low = (uint8_t)(entry[0] + word);

    return tile_word_of((unsigned)(entry[1] << 8 | low));
}
