/*
 * secret_pickup_tables.c: the secret stages' pickup's numbers by overlay (secret_pickup_tables.h): the start (SubStepPickupStart05CA6D3
 * and its copies), the rounds, the spawn, the rest and the piece (FlungObject05CB and its copies), read from each overlay's code on
 * the disc and written here; and its frame lists, the piece's speeds and the pattern table, over the tables as the game holds them
 * (secret_pickup_data.h, written by tools/tablegen).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/secret_pickup_data.h"
#include "data/secret_pickup_tables.h"

typedef struct PickupPlaces {
    bool present;
    SecretPickup numbers;
} PickupPlaces;

static const PickupPlaces places[OBJECT_OVERLAYS] = {
    /*                         set place                     x       y     list  start      first             second      raster piece sound kind  far */
    [OVERLAY_SECTOR_05C9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, false } },
    [OVERLAY_SECTOR_0729] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, true  } },
    [OVERLAY_SECTOR_0889] = { true, { 7, PICKUP_PLACE_FIXED,       0x0080, 0x30, 0x84, 0x83, 5, 0x84, 5, 0x4C, 0x8A, 5, false, 0x2E, 0x58, 0x2D, false } },
    [OVERLAY_SECTOR_09E9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, true,  0x32, 0x0D, 0x31, false } },
    [OVERLAY_SECTOR_0B49] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x82, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x22, 0x0D, 0x21, false } },
    [OVERLAY_SECTOR_0CA9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x0080, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x2F, 0x0D, 0x2E, false } },
    [OVERLAY_SECTOR_0E09] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x22, 0x0D, 0x21, false } },
    [OVERLAY_SECTOR_0F69] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x81, 0x82, 5, 0x83, 5, 0x01, 0x89, 5, false, 0x23, 0x0D, 0x22, false } },
    [OVERLAY_SECTOR_10C9] = { true, { 0, PICKUP_PLACE_LEVEL,       0x0470, 0x28, 0x81, 0xA0, 8, 0xA1, 8, 0x01, 0xA7, 5, false, 0x2A, 0x0D, 0x29, false } },
    [OVERLAY_SECTOR_13F9] = { true, { 0, PICKUP_PLACE_LESS_SCROLL, 0x00C0, 0x30, 0x85, 0x91, 5, 0x92, 5, 0x02, 0x98, 5, true,  0x44, 0x0E, 0x43, false } },
    [OVERLAY_SECTOR_16C9] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x18, 0x81, 0x87, 5, 0x88, 5, 0x01, 0x8E, 5, false, 0x2A, 0x0D, 0x29, false } },
    /* stage 16's main route carries the secret routes' pickup (kinds $30 and $31) */
    [OVERLAY_SECTOR_18D9] = { true, { 0, PICKUP_PLACE_FIXED,       0x0080, 0x18, 0x90, 0x89, 8, 0x8A, 8, 0x01, 0x90, 5, false, 0x31, 0x0D, 0x30, false } },
};

const SecretPickup *secret_pickup_of(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS || !places[overlay].present)
        return NULL;
    return &places[overlay].numbers;
}

static const SecretPickupTables *tables(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS || !secret_pickup_tables[overlay]) {
        fprintf(stderr, "rondo: overlay %u has no secret pickup tables\n", (unsigned)overlay);
        exit(1);
    }
    return secret_pickup_tables[overlay];
}

FrameList secret_pickup_wait_list(ObjectOverlay overlay)
{
    return tables(overlay)->wait_list;
}

FrameList secret_pickup_fall_list(ObjectOverlay overlay)
{
    return tables(overlay)->fall_list;
}

FrameList secret_piece_fly_list(ObjectOverlay overlay)
{
    return tables(overlay)->fly_list;
}

/* Four speeds a word each, at twice the pick, which is two bits. */
int16_t secret_piece_vx(ObjectOverlay overlay, unsigned pick)
{
    return tables(overlay)->piece_vx[pick & 3u];
}

int16_t secret_piece_vy(ObjectOverlay overlay, unsigned pick)
{
    return tables(overlay)->piece_vy[pick & 3u];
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
    if (word >= SECRET_PICKUP_PATTERN_WORDS) {
        fprintf(stderr, "rondo: the pickup's pattern has no word %u\n", word);
        exit(1);
    }
    return tables(overlay)->pattern_words[pattern & 7u][word];
}
