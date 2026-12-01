/*
 * data_test.c: runs data/'s readers and math/'s routines on the packaged assets outside the engine and prints what they
 * give, for data_check.py to hold against the disc. The engine's asset calls are stood in for by stdio (test only).
 * Test only; not part of the game's build (it is under tools/, outside src/).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "math/math.h"

#define OPEN_MAX 16
static FILE *open_files[OPEN_MAX];

npce_asset npce_asset_open(const char *path)
{
    npce_asset a = {0};
    const char *dir = getenv("DATA_TEST_DIR");
    char full[4096];
    FILE *f;

    snprintf(full, sizeof full, "%s/%s", dir ? dir : ".", path);
    f = fopen(full, "rb");
    if (!f)
        return a;
    for (uint32_t i = 1; i < OPEN_MAX; i++) {
        if (!open_files[i]) {
            open_files[i] = f;
            a.id = i;
            return a;
        }
    }
    fclose(f);
    return a;
}

uint32_t npce_asset_read(npce_asset a, void *data, uint32_t size)
{
    return a.id && a.id < OPEN_MAX && open_files[a.id] ? (uint32_t)fread(data, 1, size, open_files[a.id]) : 0;
}

void npce_asset_close(npce_asset a)
{
    if (a.id && a.id < OPEN_MAX && open_files[a.id]) {
        fclose(open_files[a.id]);
        open_files[a.id] = NULL;
    }
}

/* the standard CRC-32 (zlib's), so data_check.py can hold it against zlib.crc32 of the disc's bytes */
static uint32_t crc32_of(const uint8_t *p, uint32_t n)
{
    static uint32_t table[256];
    uint32_t c = 0xFFFFFFFFu;

    if (!table[1]) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;

            for (int k = 0; k < 8; k++)
                v = (v & 1) ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            table[i] = v;
        }
    }
    for (uint32_t i = 0; i < n; i++)
        c = table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void mix(uint32_t *s, uint32_t v)
{
    *s = *s * 31u + v;
}

static void print_stages(void)
{
    for (unsigned secret = 0; secret < 2; secret++) {
        unsigned n = secret ? SECRET_STAGES : STAGES;

        for (unsigned i = 0; i < n; i++)
            printf("stage %u %u %u %u %u\n", secret, i, stage_scene_base(i, secret), stage_adpcm_base(i, secret),
                   stage_cd_track(i, secret));
    }
}

static void print_scenes(void)
{
    static SceneStep steps[300];
    static uint8_t buffer[256 * 2048];

    for (unsigned scene = 0; scene < SCENES; scene++) {
        unsigned n = scene_steps(scene, steps, 300);
        uint32_t sum = 0;

        printf("scene %u %u", scene, n);
        for (unsigned i = 0; i < n && i < 300; i++) {
            SceneStep *s = &steps[i];

            if (s->kind == SCENE_STEP_READ) {
                uint32_t got = scene_read(s, buffer, sizeof buffer);

                printf(" R:%u:%u:%s:%u:%08X", s->destination, s->sectors, s->asset, got, crc32_of(buffer, got));
            } else {
                printf(" K%d", (int)s->kind);
            }
        }
        (void)sum;
        printf("\n");
    }
}

static void print_adpcm(void)
{
    uint8_t *buffer = malloc(65536u * 2048u);

    if (!buffer)
        exit(1);
    for (unsigned i = 0; i < ADPCM_SOUNDS; i++) {
        unsigned sectors = adpcm_sound_sectors(i);
        uint32_t got = sectors ? adpcm_sound_read(i, buffer, 65536u * 2048u) : 0;

        printf("adpcm %u %u %u %08X\n", i, sectors, got, crc32_of(buffer, got));
    }
    for (unsigned i = 0; i < ADPCM_STREAMS; i++) {
        unsigned sectors = adpcm_stream_sectors(i);
        uint32_t got = sectors ? adpcm_stream_read(i, buffer, 65536u * 2048u) : 0;

        printf("stream %u %u %u %08X\n", i, sectors, got, crc32_of(buffer, got));
    }
    {
        uint32_t got = adpcm_fixed_read(buffer, 65536u * 2048u);

        printf("fixed %u %08X\n", got, crc32_of(buffer, got));
    }
    free(buffer);
}

static void print_tables(void)
{
    printf("cd");
    for (unsigned i = 0; i < CD_TRACKS; i++) {
        CdTrack t;

        if (cd_track(i, &t))
            printf(" %u:%s:%u:%u", i, t.asset, t.start_frame, t.frames);
        else
            printf(" %u:-", i);
    }
    printf("\nsave");
    for (unsigned i = 0; i < 3; i++)
        printf(" %u", save_slot_offset(i));
    printf("\nsine");
    for (unsigned i = 0; i < 128; i++)
        printf(" %u", sine_word(i));
    printf("\natan");
    for (unsigned i = 0; i < 256; i++)
        printf(" %u", arctangent_nibbles((uint8_t)i));
    printf("\n");
}

static void print_math(void)
{
    static const uint16_t values[] = { 0, 1, 0x55, 0xFF, 0x100, 0x1234, 0x7FFF, 0x8001, 0xFFFF };
    static const int16_t deltas[] = { -32768, -1000, -256, -255, -17, -16, -1, 0, 1, 16, 17, 255, 256, 1000, 32767 };
    static const uint8_t steps[] = { 1, 3, 0x10, 0x80 };
    static const uint8_t seeds[3][4] = { { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF }, { 1, 2, 3, 4 } };
    uint32_t s;

    s = 0;
    for (unsigned v = 0; v < sizeof values / sizeof values[0]; v++)
        for (unsigned w = 0; w < 0x600; w += 7)
            mix(&s, multiply_by_sine_word(values[v], (uint16_t)w));
    printf("mul %08X\n", s);
    s = 0;
    for (unsigned a = 0; a < 256; a++)
        for (unsigned v = 0; v < sizeof values / sizeof values[0]; v++) {
            mix(&s, scale_by_sine((uint8_t)a, values[v]));
            mix(&s, scale_by_cosine((uint8_t)a, values[v]));
        }
    printf("scale %08X\n", s);
    s = 0;
    for (unsigned a = 0; a < 256; a++)
        for (unsigned v = 0; v < sizeof values / sizeof values[0]; v++) {
            AngleVelocity vel = velocity_from_angle((uint8_t)a, values[v]);

            mix(&s, vel.x);
            mix(&s, vel.y);
        }
    printf("velocity %08X\n", s);
    s = 0;
    for (unsigned x = 0; x < sizeof values / sizeof values[0]; x++)
        for (unsigned y = 0; y < sizeof values / sizeof values[0]; y++)
            mix(&s, angle_of_first_quadrant(values[x], values[y]));
    for (unsigned x = 0; x < 300; x++)
        for (unsigned y = 0; y < 300; y++)
            mix(&s, angle_of_first_quadrant((uint16_t)x, (uint16_t)y));
    printf("quadrant %08X\n", s);
    s = 0;
    for (unsigned x = 0; x < sizeof deltas / sizeof deltas[0]; x++)
        for (unsigned y = 0; y < sizeof deltas / sizeof deltas[0]; y++) {
            mix(&s, angle_from_delta(deltas[x], deltas[y]));
            mix(&s, angle_between((uint16_t)deltas[x], (uint16_t)deltas[y], (uint16_t)deltas[y], (uint16_t)deltas[x]));
            mix(&s, angle_between_offset(1, 2, (uint16_t)deltas[x], (uint16_t)deltas[y], 0x30, 0xFFD0));
        }
    printf("delta %08X\n", s);
    s = 0;
    for (unsigned now = 0; now < 256; now++)
        for (unsigned target = 0; target < 256; target++)
            for (unsigned k = 0; k < sizeof steps; k++)
                mix(&s, turn_angle_toward((uint8_t)now, (uint8_t)target, steps[k]));
    printf("turn %08X\n", s);
    s = 0;
    for (unsigned k = 0; k < 3; k++) {
        uint8_t state[4];

        memcpy(state, seeds[k], 4);
        for (unsigned i = 0; i < 400; i++)
            mix(&s, next_random(state));
        for (unsigned i = 0; i < 4; i++)
            mix(&s, state[i]);
    }
    printf("random %08X\n", s);
}

int main(void)
{
    data_load();
    print_stages();
    print_scenes();
    print_adpcm();
    print_tables();
    print_math();
    return 0;
}
