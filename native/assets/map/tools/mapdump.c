#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data/camera_tables.h"
#include "data/camera_data.h"
#include "data/system_lists_data.h"
#include "data/system_tables.h"
#include "data/object_tables.h"
#include "system/dev_stage.h"
#include "system/state.h"
#include "video/video.h"
static void tables(const char *dir) {
    char p[600];
    FILE *f;
    snprintf(p, sizeof p, "%s/tables.txt", dir);
    f = fopen(p, "w");
    for (unsigned r = 0; r < SYSTEM_LISTS_ROUTES; r++) {
        const SystemSections *s = &system_sections[r];
        fprintf(f, "ROUTE %u stage %02X sections %u lists %u vram %u entries %u\n", r, dev_stage_number(s->stage),
                s->count, s->list_count, s->vram_count, s->entry_count);
        for (unsigned i = 0; i < s->vram_count; i++) {
            const StageVramRunsRecord *v = &s->vram_runs[i];
            fprintf(f, " S %u present %d list %02X order %02X:", i, v->present,
                    i < s->count ? stage_section_list(s->stage, i) : 0,
                    i < s->count ? stage_section_order(s->stage, i) : 0);
            for (unsigned k = 0; v->present && k < v->count; k++)
                fprintf(f, " %u,%u,%u", v->stores[k].row, v->stores[k].column, v->stores[k].value);
            fprintf(f, "\n");
        }
        for (unsigned i = 0; i < s->entry_count; i++) {
            const StageEntryRecord *e = &s->entries[i];
            if (!e->present) {
                fprintf(f, " E %u none\n", i);
                continue;
            }
            fprintf(
                f,
                " E %u x %04X y %04X cam %02X blocks %02X xs %u-%u ys %u-%u start %02X,%02X raster %02X facing %02X\n",
                i, e->x, e->y, e->camera_mode, e->column_blocks, e->x_min_screen, e->x_max_screen, e->y_min_screen,
                e->y_max_screen, e->start_x, e->start_y, e->raster_effect, e->facing);
        }
    }
    fclose(f);
}
void dev_mapdump(const uint16_t *palette, const void *tiles, size_t tiles_size) {
    static unsigned pictures;
    static int at = -2;
    const char *dir = getenv("MAPDUMP");
    char p[600];
    FILE *f;
    if (!dir)
        return;
    if (at == -2)
        at = getenv("MAPDUMP_AT") ? atoi(getenv("MAPDUMP_AT")) : 300;
    if ((int)++pictures != at)
        return;
    if (getenv("MAPDUMP_TABLES"))
        tables(dir);
    snprintf(p, sizeof p, "%s/state.txt", dir);
    f = fopen(p, "w");
    fprintf(f, "stage %u\nsection %u\nentry %u\ncamx %u\ncamy %u\nmode %u\nraster %u\nsub %u\nyoff %d\nfade %u\n",
            dev_stage_number(g.stage), g.section_index, g.section_entry, scroll_level_x(0), scroll_level_y(0),
            g.camera_mode, g.raster_effect, g.game_sub_mode, (int)g.scroll_y_offset, g.fade_active);
    for (unsigned r = 0; r < 16; r++) {
        for (unsigned c = 0; c < 16; c++)
            fprintf(f, "%u ", g.screen_map[r][c]);
        fprintf(f, "\n");
    }
    fclose(f);
    snprintf(p, sizeof p, "%s/palette.bin", dir);
    f = fopen(p, "wb");
    fwrite(palette, 2, PALETTE_COLOURS, f);
    fclose(f);
    snprintf(p, sizeof p, "%s/tiles.bin", dir);
    f = fopen(p, "wb");
    fwrite(tiles, 1, tiles_size, f);
    fclose(f);
    snprintf(p, sizeof p, "%s/live.bin", dir);
    f = fopen(p, "wb");
    for (unsigned r = 0; r < 64; r++)
        for (unsigned c = 0; c < 64; c++) {
            npce_map_entry e = map_get(c, r);
            uint16_t w = (uint16_t)(e.tile | e.palette << 12);
            fwrite(&w, 2, 1, f);
        }
    fclose(f);
    { /* every block set of the stage, 32 by 32 cells each */
        const CameraStage *cs = NULL;
        for (unsigned i = 0; i < CAMERA_STAGES; i++)
            if ((dev_stage_number(camera_stages[i].stage) & 0xBF) == (dev_stage_number(g.stage) & 0xBF))
                cs = &camera_stages[i];
        snprintf(p, sizeof p, "%s/sets.bin", dir);
        f = fopen(p, "wb");
        for (unsigned s = 0; s < cs->block_set_count; s++) {
            CameraBlockSet b = cs->block_sets[s];
            uint16_t cell[32][32];
            for (unsigned k = 0; k < 64; k++) {
                unsigned bit = (b.bank_bits[k >> 3] >> (k & 7)) & 1;
                for (unsigned w = 0; w < 16; w++) {
                    npce_map_entry e = cs->banks[bit]->block[b.numbers[k]][w];
                    cell[(k >> 3) * 4 + w / 4][(k & 7) * 4 + w % 4] = (uint16_t)(e.tile | e.palette << 12);
                }
            }
            fwrite(cell, 2, 1024, f);
        }
        fclose(f);
    }
    snprintf(p, sizeof p, "%s/stream.txt", dir);
    f = fopen(p, "w");
    for (unsigned s = 0; s < stream_section_count(); s++) {
        StreamSection q = stream_section(s);
        for (unsigned i = 0; i < q.count; i++)
            fprintf(f, "%u %u %u %u %u %u %u %u %u\n", s, q.axis, q.records[i].position, q.records[i].across,
                    q.records[i].handler, q.records[i].kind, q.records[i].start_arg, q.records[i].number,
                    q.records[i].target);
    }
    fclose(f);
    exit(0);
}
