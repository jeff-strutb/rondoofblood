/*
 * data.c: the loader. The CD track list is read once from the package; the sounds are read from it when asked.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "data/data_internal.h"
#include "system/dev_state.h"
#include "system/fault.h"

/* cdda/tracks.csv, parsed at load: entry,start_lba,end_lba,track,file,start_frame_in_file (blank fields: unused). */
static CdTrack cd_tracks[CD_TRACKS];
STATE_KEEP(cd_tracks);
static bool cd_track_used[CD_TRACKS];
STATE_KEEP(cd_track_used);

/* Missing or damaged package data: the run ends (system/fault.h fault_fatal). */
static _Noreturn void die(const char *what, const char *path)
{
    char message[256];

    snprintf(message, sizeof message, "%s: run tools/extract_assets.py on your disc and System Card again", what);
    fault_fatal(path, message);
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
    load_cd_tracks();
}

bool cd_track(unsigned entry, CdTrack *out)
{
    if (entry >= CD_TRACKS || !cd_track_used[entry])
        return false;
    *out = cd_tracks[entry];
    return true;
}
