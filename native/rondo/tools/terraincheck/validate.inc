/* validate.inc: the expectation against real window dumps of the original (dumps/NAME.tcd, made by make_dumps.py from paltrace runs of the
   original game; the format is described there). Included by terraincheck.c after compare_route; uses its loader, builders and flags.

   For each dump, the loader is run for the dump's stage, the expected data built, and:
     1. the loader's banks against the dump's: every byte the builders read (the stage and camera overlays' tables, the block graphics) must
        equal the original's byte at the dump;
     2. the attribute buffer: the builder's buffer of the section's record (the record named by the section byte, as ExpandStageLists
        indexes its table by zField82) against the original's 768 bytes at $7D00;
     3. the map words: every ring cell the screen shows (the cells that intersect the 256 x 224 window at the scroll the dump holds) against
        the expected word of the world cell the ring place holds (the cell of that ring place inside the window);
     4. the terrain values of those cells: the value the expectation gives against the value the original's own tile lookup (TerrainTileRead
        over the dump's ring word and the dump's attribute buffer) gives. */

#include <dirent.h>

typedef struct Dump {
    char name[64];
    unsigned number, section, entry, frames, bxr, byr;
    bool secret;
    uint8_t screens[256];               /* the screen map $3D00-$3DFF as the original holds it */
    uint8_t ram[256], mpr[8], low[128];     /* work RAM $3E00-$3EFF, the MPR values, work RAM $2080-$20FF */
    uint8_t ring[8192];
    uint8_t attr[768];
    uint8_t banks[4][8192];             /* physical $6B, $6F, $73, $74 */
} Dump;

static int dump_name_cmp(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static bool dump_read(const char *path, const char *name, Dump *d)
{
    uint8_t head[20];
    FILE *f = fopen(path, "rb");
    bool ok;

    if (!f)
        return false;
    ok = fread(head, 1, 20, f) == 20 && memcmp(head, "TCD1", 4) == 0;
    if (ok) {
        snprintf(d->name, sizeof d->name, "%s", name);
        d->secret = (head[4] & 0x80u) != 0;
        d->number = head[4] & 0x7Fu;
        d->section = head[5];
        d->entry = head[6];
        d->frames = (unsigned)(head[8] | head[9] << 8 | head[10] << 16 | (unsigned)head[11] << 24);
        d->bxr = (unsigned)(head[12] | head[13] << 8 | head[14] << 16 | (unsigned)head[15] << 24);
        d->byr = (unsigned)(head[16] | head[17] << 8 | head[18] << 16 | (unsigned)head[19] << 24);
        ok = fread(d->ram, 1, sizeof d->ram, f) == sizeof d->ram && fread(d->mpr, 1, 8, f) == 8 && fread(d->low, 1, 128, f) == 128 && fread(d->screens, 1, 256, f) == 256 && fread(d->ring, 1, sizeof d->ring, f) == sizeof d->ring &&
             fread(d->attr, 1, sizeof d->attr, f) == sizeof d->attr;
        for (unsigned i = 0; ok && i < 4; i++)
            ok = fread(d->banks[i], 1, BANK_BYTES, f) == BANK_BYTES;
    }
    fclose(f);
    return ok;
}

/* the original's TerrainTileRead over the dump: the attribute buffer's page for the tile's bits 8-10, none when its bit 7 is set */
static unsigned dump_value(const Dump *d, unsigned tile)
{
    unsigned page = d->attr[(tile >> 8) & 7u];

    if (page & 0x80u)
        return 0;
    if (page * 256u + (tile & 0xFFu) >= sizeof d->attr)
        return 0x100u;                  /* a page past the buffer: the original reads other memory (flagged, never equal) */
    return d->attr[page * 256u + (tile & 0xFFu)];
}

/* The map word the camera puts in the ring for world cell (cx, cy) of a screen whose map byte is m (the same reads as layout_cells) */
static unsigned cell_word(const RouteTables *t, unsigned m, unsigned cx, unsigned cy, unsigned *flags)
{
    unsigned bi = ((cy >> 2) & 7u) * 8u + ((cx >> 2) & 7u), number, byte, bit, source, off;

    number = read_cpu((t->numbers + 64u * m + bi) & 0xFFFFu, flags);
    byte = read_cpu((t->bitmaps + 8u * m + (bi >> 3)) & 0xFFFFu, flags);
    bit = (byte >> (bi & 7u)) & 1u;
    source = BANK_BLOCKS + bit;
    off = number * 32u + ((cy & 3u) * 4u + (cx & 3u)) * 2u;
    if (!written[source][off] || !written[source][off + 1u])
        *flags |= F_UNWRITTEN;
    return bank[source][off] | bank[source][off + 1u] << 8;
}


/* ---- the cells written by other code than the camera: the tile scripts of the port that write them ---- */

typedef struct ScriptWrite {
    unsigned column, row, tile, word;   /* the ring place; the tile low byte; the word as the script's own palette and page make it */
    unsigned kind;
    bool word_known;                    /* the script set its palette and page before this write */
} ScriptWrite;

/* The writes of one script, as the port's run_script (src/system/tile_script.c) makes them: the ring places, the tile words, the kinds. */
static unsigned script_writes(const TileScript *sc, ScriptWrite *out, unsigned max)
{
    unsigned n = 0, column = sc->start.column, row = sc->start.row, line_column = column, line_row = row;
    unsigned palette = 0, page = 0;
    bool pal_set = false, page_set = false;

    for (const TileOp *op = sc->ops;; op++) {
        unsigned count = 0, tile0 = op->value;

        switch ((TileOpKind)op->kind) {
        case TILE_OP_END:
            return n;
        case TILE_OP_SET_ADDRESS:
            column = line_column = op->place.column;
            row = line_row = op->place.row;
            continue;
        case TILE_OP_NEXT_LINE:
            line_row++;
            column = line_column;
            row = line_row;
            continue;
        case TILE_OP_ATTRIBUTE_LOW:
            page = op->value & 0x0Fu;
            page_set = true;
            continue;
        case TILE_OP_PALETTE:
            palette = op->value & 0x0Fu;
            pal_set = true;
            continue;
        case TILE_OP_LITERAL:
            count = 1;
            break;
        default:
            count = op->count;
            break;
        }
        for (unsigned i = 0; i < count && n < max; i++) {
            unsigned tile = tile0;

            switch ((TileOpKind)op->kind) {
            case TILE_OP_ASCENDING: tile = (tile0 + i) & 0xFFu; break;
            case TILE_OP_ALTERNATE_UP: tile = (tile0 + (i & 1u)) & 0xFFu; break;
            case TILE_OP_ALTERNATE_DOWN: tile = (tile0 - (i & 1u)) & 0xFFu; break;
            case TILE_OP_TILES: tile = op->tiles[i]; break;
            default: break;
            }
            out[n].column = column;
            out[n].row = row;
            out[n].tile = tile;
            out[n].kind = op->kinds[op->kind == TILE_OP_LITERAL ? 0 : i];
            if (op->kind == TILE_OP_LITERAL) {
                out[n].word = (unsigned)op->high << 8 | op->value;
                out[n].tile = op->value;
                out[n].word_known = true;
            } else {
                out[n].word = palette << 12 | page << 8 | tile;
                out[n].word_known = pal_set && page_set;
            }
            n++;
            column++;
            if (column >= 64u) {
                column = 0;
                row++;
            }
        }
    }
}

/* The cells the camera did not write (oc_*: world cell and the word the original's ring holds): the items of the route's tile scripts that write
   all of them with those tiles, and for each the port's terrain at the cells, its writer's place taken as the middle of the cells. */
static void script_group_check(const Dump *d, unsigned sec, const unsigned *oc_x, const unsigned *oc_y, const unsigned *oc_w, unsigned oc_n)
{
    const TileScriptRoute *route = NULL;
    static ScriptWrite w[4096];
    unsigned min_x = ~0u, max_x = 0, min_y = ~0u, max_y = 0, candidates = 0;

    for (unsigned i = 0; i < TILE_SCRIPT_ROUTES; i++)
        if (tile_script_routes[i].stage.level == d->number / 2u && tile_script_routes[i].stage.route_second == (d->number % 2u != 0) && tile_script_routes[i].stage.secret == d->secret)
            route = &tile_script_routes[i];
    for (unsigned i = 0; i < oc_n; i++) {
        if (oc_x[i] < min_x) min_x = oc_x[i];
        if (oc_x[i] > max_x) max_x = oc_x[i];
        if (oc_y[i] < min_y) min_y = oc_y[i];
        if (oc_y[i] > max_y) max_y = oc_y[i];
    }
    printf("  %s: %u cells written by other code (columns %u-%u, rows %u-%u): ", d->name, oc_n, min_x, max_x, min_y, max_y);
    if (!route || route->count == 0) {
        printf("the port has no tile scripts for the route\n");
        return;
    }
    printf("items of the port's tile scripts that write every one of them with the same tiles:");
    for (unsigned item = 0; item < route->count; item++) {
        unsigned n = script_writes(&route->scripts[item], w, 4096), covered = 0, equal_terrain = 0;
        bool word_ok = true;

        for (unsigned c = 0; c < oc_n; c++) {
            bool hit = false;

            for (unsigned k = 0; k < n && !hit; k++)
                if (w[k].column == (oc_x[c] & 63u) && w[k].row == (oc_y[c] & 63u) && w[k].tile == (oc_w[c] & 0xFFu)) {
                    hit = true;
                    if (w[k].word_known && (w[k].word & 0xFFFFu) != (oc_w[c] & 0xFFFFu))
                        word_ok = false;
                }
            covered += hit;
        }
        if (covered != oc_n || !word_ok)
            continue;
        candidates++;
        g.stage = STAGE_ID(d->number / 2u, d->number % 2u != 0, d->secret, false);
        terrain_layout_load(sec);
        terrain_record_load(sec);
        terrain_anchor_world((int)((min_x + max_x) / 2u * 8u), (int)((min_y + max_y) / 2u * 8u));
        for (unsigned k = 0; k < n; k++)
            terrain_cell((MapPlace){ w[k].column, w[k].row }, (uint8_t)w[k].kind);
        terrain_anchor_clear();
        for (unsigned c = 0; c < oc_n; c++)
            equal_terrain += terrain_value_at((int)(oc_x[c] * 8u), (int)(oc_y[c] * 8u)) == dump_value(d, oc_w[c] & 0x7FFu);
        printf(" item %u (%u of %u cells' terrain equal)", item, equal_terrain, oc_n);
    }
    if (candidates == 0) {
        /* no single item: a greedy cover by items whose writes agree with the original's tiles at every cell of the group they write */
        bool covered_cell[2048] = { false };
        unsigned chosen[64], chosen_n = 0, left = oc_n;

        printf(" none;");
        while (left > 0 && chosen_n < 64) {
            unsigned best = ~0u, best_new = 0;

            for (unsigned item = 0; item < route->count; item++) {
                unsigned n = script_writes(&route->scripts[item], w, 4096), fresh = 0;
                bool agree = true;

                for (unsigned c = 0; c < oc_n; c++)
                    for (unsigned k = 0; k < n; k++)
                        if (w[k].column == (oc_x[c] & 63u) && w[k].row == (oc_y[c] & 63u)) {
                            if (w[k].tile != (oc_w[c] & 0xFFu) || (w[k].word_known && (w[k].word & 0xFFFFu) != (oc_w[c] & 0xFFFFu)))
                                agree = false;
                            else if (!covered_cell[c])
                                fresh++;
                        }
                if (agree && fresh > best_new) {
                    best_new = fresh;
                    best = item;
                }
            }
            if (best == ~0u)
                break;
            {
                unsigned n = script_writes(&route->scripts[best], w, 4096);

                for (unsigned c = 0; c < oc_n; c++)
                    for (unsigned k = 0; k < n; k++)
                        if (w[k].column == (oc_x[c] & 63u) && w[k].row == (oc_y[c] & 63u) && !covered_cell[c]) {
                            covered_cell[c] = true;
                            left--;
                        }
            }
            chosen[chosen_n++] = best;
        }
        printf(" greedy cover by %u items (", chosen_n);
        for (unsigned i = 0; i < chosen_n; i++)
            printf("%s%u", i ? " " : "", chosen[i]);
        printf("), %u cells left uncovered", left);
        if (left == 0) {
            unsigned equal_terrain = 0;

            g.stage = STAGE_ID(d->number / 2u, d->number % 2u != 0, d->secret, false);
            terrain_layout_load(sec);
            terrain_record_load(sec);
            terrain_anchor_world((int)((min_x + max_x) / 2u * 8u), (int)((min_y + max_y) / 2u * 8u));
            for (unsigned i = 0; i < chosen_n; i++) {
                unsigned n = script_writes(&route->scripts[chosen[i]], w, 4096);

                for (unsigned k = 0; k < n; k++)
                    terrain_cell((MapPlace){ w[k].column, w[k].row }, (uint8_t)w[k].kind);
            }
            terrain_anchor_clear();
            for (unsigned c = 0; c < oc_n; c++)
                equal_terrain += terrain_value_at((int)(oc_x[c] * 8u), (int)(oc_y[c] * 8u)) == dump_value(d, oc_w[c] & 0x7FFu);
            printf("; the port's terrain equals the original's lookup at %u of %u cells", equal_terrain, oc_n);
        }
    }
    printf("\n");
}

static int validate_dump(const Dump *d, unsigned long *cells, unsigned long *equal, unsigned long *bytes, unsigned long *bytes_equal, unsigned long *attr_bytes,
                         unsigned long *attr_equal, unsigned long *terr, unsigned long *terr_equal, unsigned long *clear_cells, unsigned long *older_cells, unsigned long *other_cells_written, unsigned long *attr_other)
{
    static Expected e;
    static const unsigned banks[4] = { BANK_STAGE, BANK_CAMERA, BANK_BLOCKS, BANK_BLOCKS + 1u };
    int bad = 0;
    unsigned x_px, y_px, sec = d->low[2], shown_unequal = 0;      /* the section the original is in: its byte $2082 (what ExpandStageLists and ExpandStageVramRuns index by) */
    const Layout *l;
    const Record *r;

    stage_load(d->number, d->secret, 0, 0x00, false);
    memset(used, 0, sizeof used);
    expected_build(&e, d->number, d->secret);
    if (sec >= e.layouts || !e.layout_ok[sec] || sec >= e.records || !e.record_ok[sec]) {
        printf("  %s: stage %02X%s has no layout or record %u that parses\n", d->name, d->number, d->secret ? " secret" : "", sec);
        expected_free(&e);
        return 1;
    }
    l = &e.layout[sec];
    r = &e.record[sec];

    /* 1. the banks' bytes the builders read */
    for (unsigned b = 0; b < 4; b++) {
        unsigned diff = 0, first = 0;

        for (unsigned i = 0; i < BANK_BYTES; i++)
            if (used[banks[b]][i]) {
                (*bytes)++;
                if (bank[banks[b]][i] == d->banks[b][i]) {
                    (*bytes_equal)++;
                } else {
                    if (diff == 0)
                        first = i;
                    diff++;
                }
            }
        if (diff) {
            printf("  %s: UNEQUAL bank bytes: physical bank $%02X, %u bytes the expectation reads differ from the original's, the first at offset $%04X (loader $%02X, original $%02X)\n",
                   d->name, 0x68u + banks[b], diff, first, bank[banks[b]][first], d->banks[b][first]);
            bad = 1;
        }
    }

    /* 2. the attribute buffer */
    {
        unsigned diff = 0, first = 0;

        for (unsigned i = 0; i < sizeof d->attr; i++) {
            (*attr_bytes)++;
            if (r->buffer[i] == d->attr[i]) {
                (*attr_equal)++;
            } else {
                if (diff == 0)
                    first = i;
                diff++;
            }
        }
        if (diff) {
            unsigned best = 0xFFFFu, best_diff = 0xFFFFu;

            for (unsigned k = 0; k < e.records; k++) {
                unsigned n = 0;

                if (!e.record_ok[k])
                    continue;
                for (unsigned i = 0; i < sizeof d->attr; i++)
                    n += e.record[k].buffer[i] != d->attr[i];
                if (n < best_diff) {
                    best_diff = n;
                    best = k;
                }
            }
            printf("  %s: the attribute buffer at $7D00 differs from record %u of the stage lists in %u of %zu bytes, the first at $%04X (record $%02X, original $%02X); the nearest record is %u (%u bytes differ): not determined by the record, set by code\n",
                   d->name, sec, diff, sizeof d->attr, 0x7D00u + first, r->buffer[first], d->attr[first], best, best_diff);
            if (verbose || getenv("TC_ATTR"))
                for (unsigned i = 0; i < sizeof d->attr; i++)
                    if (r->buffer[i] != d->attr[i])
                        printf("    %s: attribute byte $%04X (page %u, tile $%03X): record %u $%02X, original $%02X\n", d->name, 0x7D00u + i, i >> 8, (i & 0xFFu) | ((i >> 8) << 8), sec, r->buffer[i], d->attr[i]);
            *attr_other += diff;
        }
    }

    /* 3 and 4. the window's cells */
    /* the level position: the screen high bytes ScrollXHiScreen $3E96 and ScrollYHiScreen $3E8E (reference ram.h: "scroll high of the level
       position") over the scroll's low bytes $3E08 and $3E20; the VDC's scroll is that position modulo the ring (512 pixels) */
    x_px = d->ram[0x96] << 8 | d->ram[0x08];
    y_px = d->ram[0x8E] << 8 | d->ram[0x20];
    if ((x_px & 511u) != d->bxr || (y_px & 511u) != d->byr) {
        printf("  %s: the level position in work RAM ($%04X, $%04X) does not name the VDC's scroll ($%03X, $%03X): the window is not known\n", d->name, x_px, y_px, d->bxr, d->byr);
        expected_free(&e);
        return 1;
    }
    {
        unsigned differ[3] = { 0, 0, 0 }, other_terrain = 0;
        unsigned same_cells = 0, same_equal = 0, other_cells = 0, other_camera = 0, screens_same = 0, screens_other = 0;
        bool seen[256] = { false };
        unsigned oc_x[2048], oc_y[2048], oc_w[2048], oc_n = 0;

        for (unsigned cy = y_px / 8u; cy <= (y_px + 223u) / 8u; cy++)
            for (unsigned cx = x_px / 8u; cx <= (x_px + 255u) / 8u; cx++) {
                unsigned ring, f, want, tile, screen, flags = 0;

                if (cx >= WORLD || cy >= WORLD)
                    continue;           /* beyond the world (the scroll's end): nothing to draw */
                screen = (cy >> 5) * 16u + (cx >> 5);
                ring = d->ring[(cy & 63u) * 128u + (cx & 63u) * 2u] | d->ring[(cy & 63u) * 128u + (cx & 63u) * 2u + 1u] << 8;
                f = l->flag[cy * WORLD + cx];
                want = l->word[cy * WORLD + cx];
                tile = want & 0x7FFu;
                if ((f & ~F_STALE) != 0 || (r->value_flag[tile] & ~F_STALE) != 0) {
                    printf("  %s: column %u row %u: the expectation is not determined (flags %u)\n", d->name, cx, cy, f | r->value_flag[tile]);
                    bad = 1;
                    continue;
                }
                if (!seen[screen]) {
                    seen[screen] = true;
                    if (d->screens[screen] == l->map[screen]) {
                        screens_same++;
                    } else {
                        screens_other++;
                        printf("  %s: the screen map at world screen (column %u, row %u) holds $%02X in the original, the stage's list gives $%02X (not determined by the list: set by code)\n",
                               d->name, screen & 15u, screen >> 4, d->screens[screen], l->map[screen]);
                    }
                }
                if (d->screens[screen] == l->map[screen]) {
                    same_cells++;
                    (*cells)++;
                    if (ring == want) {
                        same_equal++;
                        (*equal)++;
                        (*terr)++;
                        if (dump_value(d, ring & 0x7FFu) == r->value[tile])
                            (*terr_equal)++;
                        else if (verbose || shown_unequal++ < 12)
                            printf("  %s: terrain value differs (attribute buffer differs from the record): column %u row %u: expected $%02X, the original's lookup gives $%02X\n", d->name, cx, cy,
                                   r->value[tile], dump_value(d, ring & 0x7FFu));
                    } else {
                        /* not the expected word: say what the ring place holds instead. The clear value $0110 is a place the camera has not
                           drawn (or drew blank); the word the expectation gives for another world cell of the same ring place is a place the
                           camera has not yet redrawn (the ring holds the cell 64 columns or rows away); anything else was written by other
                           code than the camera's block draw. */
                        const char *why = "written by other code than the camera's block draw";
                        unsigned kind = 2;

                        if (ring == 0x0110u) {
                            why = "the ring's clear value (not drawn, or drawn blank)";
                            kind = 0;
                        } else {
                            for (unsigned j = 0; j < 8u && kind == 2; j++)
                                for (unsigned m = 0; m < 8u && kind == 2; m++) {
                                    unsigned ox = (cx & 63u) + 64u * j, oy = (cy & 63u) + 64u * m;

                                    if ((ox != cx || oy != cy) && l->word[oy * WORLD + ox] == ring && (l->flag[oy * WORLD + ox] & ~F_STALE) == 0) {
                                        why = "an older cell of the same ring place (not yet redrawn)";
                                        kind = 1;
                                    }
                                }
                        }
                        differ[kind]++;
                        if (kind == 2) {
                            if (oc_n < 2048) {
                                oc_x[oc_n] = cx;
                                oc_y[oc_n] = cy;
                                oc_w[oc_n++] = ring;
                            }
                            (*other_cells_written)++;
                            if (dump_value(d, ring & 0x7FFu) != r->value[tile])
                                other_terrain++;
                            if (verbose || shown_unequal++ < 4)
                                printf("  %s: ring cell differs: column %u row %u: expected $%04X, original $%04X (%s)\n", d->name, cx, cy, want, ring, why);
                        } else if (verbose) {
                            printf("  %s: ring cell differs: column %u row %u: expected $%04X, original $%04X (%s)\n", d->name, cx, cy, want, ring, why);
                        }
                    }
                } else {
                    other_cells++;      /* a screen the run time changed: the camera's block of the changed map byte is the check */
                    if (cell_word(&e.t, d->screens[screen], cx, cy, &flags) == ring && flags == 0)
                        other_camera++;
                }
            }
        printf("  %-24s window: %u screens as the list gives them, %u changed by code; cells in the first %u, ring equal to expected %u, differing %u (clear value %u, older cell of the ring place %u, other code %u, of those the terrain value differs %u); cells in the changed screens %u, equal to the camera's block of the changed byte %u\n",
               d->name, screens_same, screens_other, same_cells, same_equal, same_cells - same_equal, differ[0], differ[1], differ[2], other_terrain, other_cells, other_camera);
        if (oc_n > 0 && oc_n < 200)
            script_group_check(d, sec, oc_x, oc_y, oc_w, oc_n);
        *clear_cells += differ[0];
        *older_cells += differ[1];
        if (other_camera != other_cells)
            bad = 1;
    }
    /* the attribute buffer the original holds, against the port's terrain after the rewriter the port has for that stage's change: every cell of the
       section's layout whose tile the original's lookup (dump_value) values differently from the port (terrain_value_at) */
    if (memcmp(r->buffer, d->attr, sizeof d->attr) != 0) {
        unsigned long cells_checked = 0, cells_unequal = 0, tiles_listed = 0;
        bool seen_tile[0x800] = { false };
        uint8_t values[240];
        unsigned first_x = 0, first_y = 0;

        g.stage = STAGE_ID(d->number / 2u, d->number % 2u != 0, d->secret, false);
        terrain_layout_load(sec);
        terrain_record_load(sec);
        if (d->number == 0x0B) {
            memcpy(values, d->attr + 0x10, sizeof values);
            terrain_rewrite(TERRAIN_REWRITE_STAGE11_COPY, values, sizeof values);
        }
        if (d->number == 0x07 && !d->secret) {
            uint8_t nine[9];

            nine[0] = d->attr[0x4C];                    /* slot 0: the gate's wall byte, as the original holds it */
            memcpy(nine + 1, d->attr + 0x170, 8);       /* slots 1-8: $7E70-$7E77, the tiles $270-$277 (kind $48's bytes) */
            terrain_rewrite(TERRAIN_REWRITE_STAGE7, nine, sizeof nine);
        }
        for (unsigned y = 0; y < WORLD; y++)
            for (unsigned x = 0; x < WORLD; x++) {
                unsigned tile = l->word[y * WORLD + x] & 0x7FFu;

                if ((l->flag[y * WORLD + x] & ~F_STALE) != 0)
                    continue;
                cells_checked++;
                if (terrain_value_at((int)(x * 8u), (int)(y * 8u)) != dump_value(d, tile)) {
                    if (cells_unequal++ == 0) {
                        first_x = x;
                        first_y = y;
                    }
                    if (!seen_tile[tile]) {
                        seen_tile[tile] = true;
                        tiles_listed++;
                    }
                }
            }
        printf("  %s: the buffer the original holds, against the port's terrain%s: %lu cells of the layout checked, %lu differ (%lu distinct tiles", d->name,
               d->number == 0x0B ? " after the stage 0B copy (kind $39) rewriter with the original's own bytes"
               : (d->number == 0x07 && !d->secret) ? " after the stage 7 rewriter (gate byte, kind $48's eight bytes) with the original's own bytes" : " with no rewriter", cells_checked, cells_unequal, tiles_listed);
        if (cells_unequal)
            printf(", the first at column %u row %u", first_x, first_y);
        printf(")\n");
        if (cells_unequal && verbose)
            for (unsigned t = 0; t < 0x800; t++)
                if (seen_tile[t])
                    printf("    tile $%03X: original %u, port differs\n", t, dump_value(d, t));
    }
    if (watch_name && strcmp(watch_name, d->name) == 0) {
        const TerrainRoute *pt = port_terrain(d->number, d->secret);

        g.stage = STAGE_ID(d->number / 2u, d->number % 2u != 0, d->secret, false);
        terrain_layout_load(sec);
        terrain_record_load(sec);
        printf("  %s: cells columns %u..%u rows %u..%u (ring word of the original; terrain by the original's lookup over its attribute buffer; expected word; expected terrain; the port's terrain)\n",
               d->name, watch_box[0], watch_box[1], watch_box[2], watch_box[3]);
        for (unsigned cy = watch_box[2]; cy <= watch_box[3]; cy++) {
            printf("    row %3u:", cy);
            for (unsigned cx = watch_box[0]; cx <= watch_box[1]; cx++) {
                unsigned ring = d->ring[(cy & 63u) * 128u + (cx & 63u) * 2u] | d->ring[(cy & 63u) * 128u + (cx & 63u) * 2u + 1u] << 8;

                printf(" %04X/%02X|%04X/%02X|%02X", ring, dump_value(d, ring & 0x7FFu), l->word[cy * WORLD + cx], r->value[l->word[cy * WORLD + cx] & 0x7FFu],
                       terrain_value_at((int)(cx * 8u), (int)(cy * 8u)));
            }
            printf("\n");
        }
        (void)pt;
    }
    expected_free(&e);
    return bad;
}

static int validate_all(const char *dir)
{
    static Dump d;
    char *names[256];
    unsigned count = 0;
    unsigned long cells = 0, equal = 0, bytes = 0, bytes_equal = 0, attr_bytes = 0, attr_equal = 0, terr = 0, terr_equal = 0, clear_total = 0, older_total = 0, other_total = 0, attr_other_total = 0;
    int bad = 0;
    DIR *dp = opendir(dir);
    struct dirent *de;

    printf("\nvalidation against the original's real window dumps in %s:\n", dir);
    if (!dp) {
        printf("  cannot open the dumps folder\n");
        return 1;
    }
    while ((de = readdir(dp)) != NULL) {
        size_t n = strlen(de->d_name);

        if (n > 4 && strcmp(de->d_name + n - 4, ".tcd") == 0 && count < 256) {
            names[count] = strdup(de->d_name);
            count++;
        }
    }
    closedir(dp);
    qsort(names, count, sizeof names[0], dump_name_cmp);
    if (count == 0) {
        printf("  no dumps\n");
        return 1;
    }
    for (unsigned i = 0; i < count; i++) {
        char path[1024];
        unsigned long c0 = cells, e0 = equal, t0 = terr, t1 = terr_equal;
        int b;

        snprintf(path, sizeof path, "%s/%s", dir, names[i]);
        if (!dump_read(path, names[i], &d)) {
            printf("  %s: not a readable dump\n", names[i]);
            bad = 1;
            continue;
        }
        b = validate_dump(&d, &cells, &equal, &bytes, &bytes_equal, &attr_bytes, &attr_equal, &terr, &terr_equal, &clear_total, &older_total, &other_total, &attr_other_total);
        printf("  %-24s stage %02X%s section %u (poked %u) entry %02X scroll ($%03X,$%03X): ring cells %lu, equal %lu; terrain values %lu, equal %lu%s\n", names[i], d.number,
               d.secret ? " secret" : "", d.low[2], d.section, d.low[3], (d.ram[0x96] << 8 | d.ram[0x08]), (d.ram[0x8E] << 8 | d.ram[0x20]), cells - c0, equal - e0,
               terr - t0, terr_equal - t1, b ? "  ** DIFFERENCES **" : "");
        if (b)
            bad = 1;
        free(names[i]);
    }
    printf("VALIDATION TOTAL: %u dumps; ring cells %lu checked, %lu equal; terrain values %lu checked, %lu equal; attribute buffer bytes %lu checked, %lu equal; bank bytes read by the expectation %lu, equal %lu\n"
           "  window cells where the ring does not hold the expected word: %lu hold the ring's clear value (not drawn), %lu hold an older cell of the ring place (not yet redrawn), %lu were written by other code than the camera's block draw; %lu attribute buffer bytes differ from the section's record\n",
           count, cells, equal, terr, terr_equal, attr_bytes, attr_equal, bytes, bytes_equal, clear_total, older_total, other_total, attr_other_total);
    return bad;
}
