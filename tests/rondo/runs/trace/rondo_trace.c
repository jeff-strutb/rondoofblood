/*
 * rondo_trace.c: reads the recorded runs' inputs and writes traces (rondo_trace.h). Plain C99, no other library, so any
 * port's build can take it as it is.
 */
#include "rondo_trace.h"

#include <stdlib.h>
#include <string.h>

static int read_u32(FILE *f, uint32_t *v)
{
    uint8_t b[4];

    if (fread(b, 1, 4, f) != 4)
        return -1;
    *v = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    return 0;
}

int rondo_input_load(const char *path, RondoInput *in)
{
    static const char magic[] = "RONDOINPUT1\n";
    char head[sizeof magic - 1];
    FILE *f = fopen(path, "rb");
    uint32_t i;

    memset(in, 0, sizeof *in);
    if (!f)
        return -1;
    if (fread(head, 1, sizeof head, f) != sizeof head || memcmp(head, magic, sizeof head) || read_u32(f, &in->backup_len))
        goto bad;
    in->backup = malloc(in->backup_len ? in->backup_len : 1);
    if (!in->backup || fread(in->backup, 1, in->backup_len, f) != in->backup_len || read_u32(f, &in->frames))
        goto bad;
    in->pads = malloc((size_t)(in->frames ? in->frames : 1) * sizeof *in->pads);
    if (!in->pads)
        goto bad;
    for (i = 0; i < in->frames; i++) {
        uint8_t b[2];

        if (fread(b, 1, 2, f) != 2)
            goto bad;
        in->pads[i] = (uint16_t)(b[0] | b[1] << 8);
    }
    fclose(f);
    return 0;
bad:
    fclose(f);
    rondo_input_free(in);
    return -1;
}

uint16_t rondo_input_pad(const RondoInput *in, uint32_t n)
{
    return n < in->frames ? in->pads[n] : 0;
}

void rondo_input_free(RondoInput *in)
{
    free(in->backup);
    free(in->pads);
    memset(in, 0, sizeof *in);
}

int rondo_trace_open(RondoTrace *t, const char *path)
{
    static const char *const names[RT_COUNT] = RT_NAME_LIST;
    unsigned i;

    t->f = fopen(path, "wb");
    if (!t->f)
        return -1;
    fputs("RONDOTRACE1\n", t->f);
    for (i = 0; i < RT_COUNT; i++) {
        if (i)
            fputc(',', t->f);
        fputs(names[i], t->f);
    }
    fputc('\n', t->f);
    return 0;
}

void rondo_trace_frame(RondoTrace *t, uint32_t n, uint16_t pad, const uint16_t values[RT_COUNT])
{
    uint8_t rec[6 + 2 * RT_COUNT];
    unsigned i;

    rec[0] = (uint8_t)n;
    rec[1] = (uint8_t)(n >> 8);
    rec[2] = (uint8_t)(n >> 16);
    rec[3] = (uint8_t)(n >> 24);
    rec[4] = (uint8_t)pad;
    rec[5] = (uint8_t)(pad >> 8);
    for (i = 0; i < RT_COUNT; i++) {
        rec[6 + 2 * i] = (uint8_t)values[i];
        rec[7 + 2 * i] = (uint8_t)(values[i] >> 8);
    }
    fwrite(rec, 1, sizeof rec, t->f);
}

void rondo_trace_close(RondoTrace *t)
{
    if (t->f)
        fclose(t->f);
    t->f = NULL;
}
