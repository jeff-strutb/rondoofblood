/*
 * npce_shim.c: the three asset calls native/rondo/src/data/ makes of the engine, answered from the disc's own bytes, so
 * that data_load() runs in the harness without an engine, a package or the extractor.
 *
 * The native game reads its assets as the extractor packaged them (native/rondo/tools/assets.csv). The only ones the
 * harness's units need are the resident kernel's three blocks (boot_resident_a, _b, _c: 10, 12 and 8 sectors from
 * track 02's sectors 43, 4D and 59: INVENTORY.md 1.1, record 0) and an empty CD track table (cdda/tracks.csv with its
 * header only: no unit plays a track). Every other name is "not found" (id 0), as in a package that lacks it, so a unit
 * that needs more fails loudly in data_load rather than reading something invented.
 */
#include <stdio.h>
#include <string.h>

#include "npce/npce.h"

#define SECTOR_BYTES 2048u
#define SLOTS 8

typedef struct Slot {
    int used;
    uint32_t first_sector, bytes, at;
    const char *text;                           /* a name served from memory */
} Slot;

static Slot slot[SLOTS + 1];
static FILE *disc;
static const char *dir = "build/rondo/disc";

static const struct { const char *name; uint32_t sector, count; } blocks[] = {
    { "data/boot_resident_a.bin", 0x43, 10 },
    { "data/boot_resident_b.bin", 0x4D, 12 },
    { "data/boot_resident_c.bin", 0x59, 8 },
};

static const char tracks_text[] = "entry,start_lba,end_lba,track,file,start_frame_in_file\n";

void npce_shim_disc(const char *disc_dir)
{
    dir = disc_dir;
}

npce_asset npce_asset_open(const char *path)
{
    npce_asset none = { 0 };

    for (unsigned id = 1; id <= SLOTS; id++) {
        Slot *s = &slot[id];

        if (s->used)
            continue;
        if (strcmp(path, "cdda/tracks.csv") == 0) {
            s->text = tracks_text;
            s->bytes = (uint32_t)(sizeof tracks_text - 1);
        } else {
            unsigned b;

            for (b = 0; b < sizeof blocks / sizeof blocks[0]; b++)
                if (strcmp(path, blocks[b].name) == 0)
                    break;
            if (b == sizeof blocks / sizeof blocks[0])
                return none;
            s->text = NULL;
            s->first_sector = blocks[b].sector;
            s->bytes = blocks[b].count * SECTOR_BYTES;
        }
        s->used = 1;
        s->at = 0;
        return (npce_asset){ id };
    }
    return none;
}

uint32_t npce_asset_read(npce_asset a, void *data, uint32_t size)
{
    Slot *s;
    uint32_t n;

    if (a.id == 0 || a.id > SLOTS || !slot[a.id].used)
        return 0;
    s = &slot[a.id];
    n = s->bytes - s->at < size ? s->bytes - s->at : size;
    if (n == 0)
        return 0;
    if (s->text) {
        memcpy(data, s->text + s->at, n);
    } else {
        if (!disc) {
            char path[512];

            snprintf(path, sizeof path, "%s/track02.bin", dir);
            disc = fopen(path, "rb");
            if (!disc)
                return 0;
        }
        if (fseek(disc, (long)s->first_sector * (long)SECTOR_BYTES + (long)s->at, SEEK_SET) != 0)
            return 0;
        n = (uint32_t)fread(data, 1, n, disc);
    }
    s->at += n;
    return n;
}

void npce_asset_close(npce_asset a)
{
    if (a.id != 0 && a.id <= SLOTS)
        slot[a.id].used = 0;
}
