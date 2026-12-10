/*
 * dev_terrain.c: the recorded runs' terrain check (dev_terrain.h). Not part of the game.
 *
 * RONDO_TRACE_TERRAIN names the original's reads, uncompressed (gunzip of rondoplay's --terrain file): "RONDOTERRAIN1\n", then a
 * record of 11 bytes a read, little-endian: u32 logic frame, i16 x, i16 y (the point, screen-relative), u16 the word address of the
 * place of the 64 by 64 map ring it read, u8 the attribute. The records of a logic frame are in the order its logic made them.
 *
 * Each read the port makes in the run's logic frame N is matched with the first of the original's reads of frame N not yet matched
 * with the same point. A port read with no such read is counted (the logic read elsewhere: a difference the trace will show). A
 * matched read whose attribute differs is a WRAP when the original's ring place is the one the port's own cell has in the ring and
 * the original's attribute is the port's value at one of the cells 64 away (along X, Y or both) that share that ring place: the ring
 * held that cell, not the port's. A WRAP gives the original's attribute to the game (the test mode only) and is logged; any other
 * difference is logged as UNPROVEN and the port's attribute is kept. RONDO_TRACE_TERRAIN_LOG (default rondo.terrain.log) gets one
 * line a difference.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object/terrain_grid.h"
#include "system/dev_terrain.h"
#include "system/dev_trace.h"

#define MAGIC "RONDOTERRAIN1\n"
#define RECORD 11u
#define RING_CELLS 64
#define RING_PIXELS (RING_CELLS * 8)

typedef struct Read {
    uint32_t frame;
    int16_t x, y;
    uint16_t address;
    uint8_t attribute;
    uint8_t matched;
} Read;

static int state = -1;                  /* -1 not looked at, 0 off, 1 on */
static FILE *in, *log_file;
static Read *frame_reads;               /* the original's reads of the frame in hand */
static unsigned frame_count, frame_cap;
static uint32_t frame_now = UINT32_MAX;
static Read pending;                    /* the first read of the next frame, read ahead */
static int have_pending;
static unsigned long wraps, unproven, unmatched;

static int read_record(Read *r)
{
    uint8_t b[RECORD];

    if (fread(b, 1, RECORD, in) != RECORD)
        return 0;
    r->frame = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    r->x = (int16_t)(b[4] | b[5] << 8);
    r->y = (int16_t)(b[6] | b[7] << 8);
    r->address = (uint16_t)(b[8] | b[9] << 8);
    r->attribute = b[10];
    r->matched = 0;
    return 1;
}

static int enabled(void)
{
    if (state < 0) {
        const char *path = getenv("RONDO_TRACE_TERRAIN");
        const char *out = getenv("RONDO_TRACE_TERRAIN_LOG");
        char magic[sizeof MAGIC - 1];

        state = 0;
        if (!path || !*path)
            return 0;
        in = fopen(path, "rb");
        if (!in || fread(magic, 1, sizeof magic, in) != sizeof magic || memcmp(magic, MAGIC, sizeof magic) != 0) {
            fprintf(stderr, "rondo: terrain check: %s is not the original's terrain reads\n", path);
            exit(1);
        }
        log_file = fopen(out && *out ? out : "rondo.terrain.log", "w");
        if (!log_file) {
            fprintf(stderr, "rondo: terrain check: cannot write its log\n");
            exit(1);
        }
        have_pending = read_record(&pending);
        state = 1;
        fprintf(stderr, "rondo: terrain check: the original's reads from %s\n", path);
    }
    return state;
}

/* The original's reads of logic frame `frame` in hand (the frames run in order). */
static void load_frame(uint32_t frame)
{
    if (frame == frame_now)
        return;
    frame_now = frame;
    frame_count = 0;
    while (have_pending && pending.frame < frame)
        have_pending = read_record(&pending);
    while (have_pending && pending.frame == frame) {
        if (frame_count == frame_cap) {
            frame_cap = frame_cap ? frame_cap * 2 : 1024;
            frame_reads = realloc(frame_reads, frame_cap * sizeof *frame_reads);
        }
        frame_reads[frame_count++] = pending;
        have_pending = read_record(&pending);
    }
}

static unsigned ring_address(int wx, int wy)
{
    return (unsigned)((terrain_cell_of(wy) & (RING_CELLS - 1)) * RING_CELLS + (terrain_cell_of(wx) & (RING_CELLS - 1)));
}

uint8_t dev_terrain_read(uint16_t x, uint16_t y, int wx, int wy, uint8_t attribute)
{
    uint32_t frame;
    Read *r = NULL;

    if (!enabled() || !dev_trace_frame(&frame))
        return attribute;
    load_frame(frame);
    for (unsigned i = 0; i < frame_count; i++)
        if (!frame_reads[i].matched && frame_reads[i].x == (int16_t)x && frame_reads[i].y == (int16_t)y) {
            r = &frame_reads[i];
            break;
        }
    if (!r) {
        unmatched++;
        return attribute;
    }
    r->matched = 1;
    if (r->attribute == attribute)
        return attribute;
    if (r->address == ring_address(wx, wy)) {
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int ox = wx + dx * RING_PIXELS, oy = wy + dy * RING_PIXELS;

                if ((dx || dy) && terrain_value_at(ox, oy) == r->attribute) {
                    wraps++;
                    fprintf(log_file, "WRAP %u point %d,%d world %d,%d port %02X original %02X ring %04X: the cell at world %d,%d\n",
                            (unsigned)frame, (int16_t)x, (int16_t)y, wx, wy, attribute, r->attribute, r->address, ox, oy);
                    fflush(log_file);
                    return r->attribute;
                }
            }
    }
    unproven++;
    fprintf(log_file, "UNPROVEN %u point %d,%d world %d,%d port %02X original %02X ring %04X (the port's cell's place %04X)\n",
            (unsigned)frame, (int16_t)x, (int16_t)y, wx, wy, attribute, r->attribute, r->address, ring_address(wx, wy));
    fflush(log_file);
    return attribute;
}
