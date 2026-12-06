/*
 * data.c: the loader. The resident kernel's bytes and the CD track list are read once from the package; the rest are
 * read from it when asked (the sounds and the scenes' sectors are large, and only one of each is wanted at a time).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "data/data_internal.h"
#include "system/dev_state.h"

/* The three blocks the original's boot read to run from $4000, packaged in order (assets.csv boot_resident_a, _b, _c;
   LoadBootBlocks, src/rondo/system/boot_program.c:237): 10, 12 and 8 sectors, one after the other on the disc. */
#define KERNEL_PARTS 3
#define KERNEL_BYTES ((10u + 12u + 8u) * 2048u)

static const char *const kernel_part[KERNEL_PARTS] = {
    "data/boot_resident_a.bin", "data/boot_resident_b.bin", "data/boot_resident_c.bin"
};
static const uint32_t kernel_part_bytes[KERNEL_PARTS] = { 10u * 2048u, 12u * 2048u, 8u * 2048u };

static uint8_t kernel[KERNEL_BYTES];
STATE_KEEP(kernel);

/* cdda/tracks.csv, parsed at load: entry,start_lba,end_lba,track,file,start_frame_in_file (blank fields: unused). */
static CdTrack cd_tracks[CD_TRACKS];
STATE_KEEP(cd_tracks);
static bool cd_track_used[CD_TRACKS];
STATE_KEEP(cd_track_used);

static void die(const char *what, const char *path)
{
    fprintf(stderr, "%s: %s: run tools/extract_assets.py on your disc and System Card again\n", path, what);
    exit(1);
}

uint32_t asset_load(const char *path, void *out, uint32_t max)
{
    npce_asset a = npce_asset_open(path);
    uint32_t got = 0, n;

    if (!a.id)
        return UINT32_MAX;
    while (got < max && (n = npce_asset_read(a, (uint8_t *)out + got, max - got)) != 0)
        got += n;
    npce_asset_close(a);
    return got;
}

bool asset_exists(const char *path)
{
    npce_asset a = npce_asset_open(path);

    if (!a.id)
        return false;
    npce_asset_close(a);
    return true;
}

uint8_t kernel8(uint32_t at)
{
    if (at < KERNEL_FIRST || at >= KERNEL_END) {
        fprintf(stderr, "data: a read outside the resident kernel's bytes\n");
        exit(1);
    }
    return kernel[at - KERNEL_FIRST];
}

uint16_t kernel16(uint32_t at)
{
    return (uint16_t)(kernel8(at) | kernel8(at + 1) << 8);
}

uint32_t kernel24(uint32_t at)
{
    return kernel8(at) | (uint32_t)kernel8(at + 1) << 8 | (uint32_t)kernel8(at + 2) << 16;
}

/* the field of a CSV row from `p` up to the next comma or the line's end; the number in it, or -1 when blank */
static long csv_number(const char **p)
{
    const char *s = *p;
    char *end;
    long v = -1;

    if (*s != ',' && *s != '\n' && *s != '\0')
        v = strtol(s, &end, 10), s = end;
    *p = (*s == ',') ? s + 1 : s;
    return v;
}

static void load_cd_tracks(void)
{
    static char text[4096];
    uint32_t n = asset_load("cdda/tracks.csv", text, sizeof text - 1);
    char *line;

    if (n == UINT32_MAX)
        die("is not in the package", "cdda/tracks.csv");
    text[n] = '\0';
    line = strchr(text, '\n');                   /* the header */
    line = line ? line + 1 : text + n;
    while (*line) {
        const char *p = line;
        long entry = csv_number(&p), start = csv_number(&p), end = csv_number(&p), track = csv_number(&p);
        const char *file = p;
        size_t len = strcspn(file, ",\n");
        long frame;

        p = file + len;
        if (*p == ',')
            p++;
        frame = csv_number(&p);
        if (entry >= 0 && entry < CD_TRACKS && start >= 0 && end >= start && track >= 0 && len > 0 && len < 16
            && frame >= 0) {
            CdTrack *t = &cd_tracks[entry];

            snprintf(t->asset, sizeof t->asset, "cdda/%.*s", (int)len, file);
            t->start_frame = (uint32_t)frame;
            t->frames = (uint32_t)(end - start);
            cd_track_used[entry] = true;
        }
        line += strcspn(line, "\n");
        if (*line)
            line++;
    }
}

void data_load(void)
{
    uint32_t at = 0;

    for (unsigned i = 0; i < KERNEL_PARTS; i++) {
        uint32_t n = asset_load(kernel_part[i], kernel + at, kernel_part_bytes[i]);

        if (n == UINT32_MAX)
            die("is not in the package", kernel_part[i]);
        if (n != kernel_part_bytes[i])
            die("is the wrong size", kernel_part[i]);
        at += n;
    }
    load_cd_tracks();
}

bool cd_track(unsigned entry, CdTrack *out)
{
    if (entry >= CD_TRACKS || !cd_track_used[entry])
        return false;
    *out = cd_tracks[entry];
    return true;
}
