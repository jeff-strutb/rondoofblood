/*
 * smoke.c: columns of smoke (smoke.h). Each is a mass of round billows that rise together, swell as they go and bend over with the wind.
 * They are drawn as the original draws its clouds: flat tones with a hard edge, a checkered line between two of them, and the light from
 * the fires below on their undersides.
 */
#include <stdbool.h>
#include <string.h>

#include "system/state.h"
#include "world/smoke.h"

#define COLUMNS_EACH 3
#define STEP 9                          /* from one height of billows to the next, in dots */
#define BELOW 4                         /* so many of them are still under the picture */
#define STEPS (SMOKE_HEIGHT / STEP + 2 * BELOW)
#define ABREAST 3                       /* billows at each height */
#define RISE_FRAMES 5                   /* the near one is a dot higher in so many frames */
#define HAZE 56                         /* it comes up out of the haze over so much height */
#define CLEAR 72                        /* so far from the street it is whole; up to it the street's own sky is clear */

/* The town's background palette 8: black, and its darkest reds. */
enum { TONE_FOLD = 0x81, TONE_BODY = 0x87, TONE_LIT = 0x8C };

typedef struct Column {
    int16_t foot_x;                     /* where it comes up into the picture */
    int16_t half;                       /* half as wide as it is there */
    int16_t spreads;                    /* by a dot in so much height, to each side */
    int16_t bends;                      /* the more, the straighter it stands in the wind */
    uint16_t slower;
    int16_t base;                       /* the line of the picture its foot stands on */
    bool near;                          /* near enough for its folds and its lit side to be seen */
} Column;

/* From the far one to the near one. */
static const Column left_columns[COLUMNS_EACH] = {
    { 6, 4, 22, 760, 3, SMOKE_HEIGHT, false }, { 104, 5, 20, 900, 2, SMOKE_HEIGHT, false }, { 52, 13, 8, 640, 1, SMOKE_HEIGHT, true },
};
static const Column right_columns[COLUMNS_EACH] = {
    { 34, 4, 20, 900, 3, SMOKE_HEIGHT, false }, { 176, 6, 18, 760, 2, SMOKE_HEIGHT, false }, { 92, 13, 8, 640, 1, SMOKE_HEIGHT, true },
};

static unsigned clock_now(void)
{
    static unsigned clock;
    static uint8_t seen;
    uint8_t since = (uint8_t)(g.wave_counter - seen);

    clock += since < 16 ? since : 1u;   /* it was not looked at for a while: it goes on from where it was */
    seen = (uint8_t)g.wave_counter;
    return clock;
}

static unsigned scatter(unsigned n)
{
    n = (n ^ (n >> 7)) * 0x9E3779B1u;
    n = (n ^ (n >> 15)) * 0x85EBCA77u;
    return n ^ (n >> 13);
}

/* The order the dots of a four by four block fill in, as a tone thins out. */
static int thin_order(int x, int y)
{
    static const uint8_t order[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

    return order[y & 3][x & 3];
}

typedef struct Billow {
    int x, y, radius;
    unsigned looks;                     /* what chance gave it */
} Billow;

static Billow billow_of(const Column *c, unsigned seed, unsigned risen, int step, int beside)
{
    unsigned r = scatter(seed + (risen / STEP + STEPS - (unsigned)step) * ABREAST + (unsigned)beside);
    int height = (step - BELOW) * STEP + (int)(risen % STEP) + (int)((r >> 5) % STEP);
    int half = c->half + (height > 0 ? height / c->spreads : 0);
    int up = height > 0 ? height : 0;

    return (Billow){ c->foot_x + up * up / c->bends + (beside - 1) * half * 2 / 3 + (int)(r % (unsigned)(half + 1)) - half / 2,
                     c->base - height, half * 5 / 8 + (int)((r >> 9) % (unsigned)(half / 3 + 2)) + 1, r >> 14 };
}

/* What is drawn on, and how much of the smoke is there at each of its dots: 16 all of it, 0 none. */
typedef struct Canvas {
    uint16_t *dots;
    int width, height;
    int (*whole)(int x, int height);    /* `height` over the canvas's last line */
    bool dusk;                          /* with the dusk over the field behind it */
} Canvas;

static void billow(const Canvas *c, Billow b, bool shaded)
{
    for (int y = b.y - b.radius; y <= b.y + b.radius; y++) {
        if (y < 0 || y >= c->height)
            continue;
        for (int x = b.x - b.radius; x <= b.x + b.radius; x++) {
            int dx = x - b.x, dy = y - b.y;
            bool checker = ((x + y) & 1) != 0;
            int light = (dy * 3 - dx * 2) * 16 / (b.radius * 4);

            if (x < 0 || x >= c->width || dx * dx + dy * dy > b.radius * b.radius + b.radius / 2)
                continue;
            if (thin_order(x, y) >= c->whole(x, c->height - y))
                continue;
            if (!shaded)
                c->dots[y * c->width + x] = TONE_BODY;
            else if (light > 11 || (light > 8 && checker))
                c->dots[y * c->width + x] = b.looks % 3u != 0 ? TONE_LIT : TONE_BODY;
            else if (light < -11 || (light < -7 && checker))
                c->dots[y * c->width + x] = TONE_FOLD;
            else
                c->dots[y * c->width + x] = TONE_BODY;
        }
    }
}

static void column(const Canvas *canvas, const Column *c, unsigned seed, unsigned risen)
{
    for (int pass = 0; pass < (c->near ? 2 : 1); pass++)
        for (int step = STEPS - 1; step >= 0; step--)       /* the higher ones first: a billow lies over those it pushes up */
            for (int beside = 0; beside < ABREAST; beside++) {
                Billow b = billow_of(c, seed, risen, step, beside);

                if (pass == 0) {
                    billow(canvas, b, false);
                } else if ((b.looks >> 4) % 5u < 2u) {      /* few of them stand out of the mass */
                    b.radius = b.radius * 3 / 4;
                    billow(canvas, b, true);
                }
            }
}

static int least(int a, int b)
{
    return a < b ? a : b;
}

static int whole_from(int off, int height)
{
    return least(height * 16 / HAZE, off * 16 / CLEAR);
}

static int whole_left(int x, int height)
{
    return whole_from(SMOKE_WIDTH - x, height);
}

static int whole_right(int x, int height)
{
    return whole_from(x, height);
}

/* Over the field the town's red goes over into the top of the field's own darker sky, which begins a tile's row over this picture's end. It ends
   behind the smoke that stands between the two. */
#define DUSK 80                         /* so high it reaches */
#define DUSK_WHOLE 9                    /* of 16: at its foot the two reds and their mixture are the field's */
#define DUSK_FOOT 8                     /* over the last line: the field's first line */
#define DUSK_ENDS (SMOKE_WIDTH - 28)

static void dusk(const Canvas *c)
{
    for (int height = DUSK_FOOT + 1; height <= DUSK; height++)
        for (int x = 0, y = c->height - height; x < DUSK_ENDS; x++) {
            int there = least((DUSK - height) * DUSK_WHOLE / DUSK + 1, (DUSK_ENDS - x) / 3);

            if (thin_order(x, y) < there)
                c->dots[y * c->width + x] = TONE_BODY;
        }
}

/* A picture of smoke as it stands now, drawn again when it has risen by a dot. */
static const uint16_t *smoke_of(const Canvas *c, const Column *columns, unsigned count, unsigned seed, unsigned *drawn)
{
    unsigned risen = clock_now() / RISE_FRAMES + 1u;

    if (*drawn != risen) {
        *drawn = risen;
        memset(c->dots, 0, (size_t)(c->width * c->height) * sizeof *c->dots);
        if (c->dusk)
            dusk(c);
        for (unsigned i = 0; i < count; i++)
            column(c, &columns[i], seed + i * 977u, risen / columns[i].slower);
    }
    return c->dots;
}

const uint16_t *smoke_left(void)
{
    static uint16_t dots[SMOKE_WIDTH * SMOKE_HEIGHT];
    static const Canvas canvas = { dots, SMOKE_WIDTH, SMOKE_HEIGHT, whole_left, true };
    static unsigned drawn;

    return smoke_of(&canvas, left_columns, COLUMNS_EACH, 11, &drawn);
}

const uint16_t *smoke_right(void)
{
    static uint16_t dots[SMOKE_WIDTH * SMOKE_HEIGHT];
    static const Canvas canvas = { dots, SMOKE_WIDTH, SMOKE_HEIGHT, whole_right, false };
    static unsigned drawn;

    return smoke_of(&canvas, right_columns, COLUMNS_EACH, 7001, &drawn);
}

/* ---- between the field and the town ---- */

#define JOIN_THINS 72                   /* over the canvas's last line: from here on the smoke is lost in the sky */
#define JOIN_GONE 160
#define ROOFS 320                       /* the line of the town's level that the roofs after it begin at: under the flames' last one */
#define ROOF_EDGE 8                     /* their own edge is so high over it */
#define SMOKE_FOOT 313                  /* and the one under the smoke's */

const int16_t house_crest[HOUSE_CREST_COUNT] = {
    284, 282, 278, 274, 274, 276, 272, 274, 276, 274, 278, 282, 280, 284, 288, 292,
    290, 294, 300, 298, 302, 306, 304, 308, 312, 314, 312, 316, 320, 320, 320, 320,
};

/* The first line of the wall at a dot of the canvas; past its broken end what is left of it, for the smoke does not come up beside it. */
static int wall_top(int x)
{
    int column = (x - JOIN_WIDTH - HOUSE_CREST_X) / HOUSE_CREST_DOTS;

    return house_crest[x < JOIN_WIDTH + HOUSE_CREST_X ? 0 : least(column, HOUSE_CREST_COUNT - 1)];
}

/* It stands nearly upright and hardly spreads: its billows are its outline on both sides, clear of the canvas's. */
static const Column join_columns[] = { { 52, 13, 44, 6000, 1, JOIN_SMOKE_HEIGHT, true } };

/* How high the flames hide its foot, for each two dots: tongues, not a line. */
static const uint8_t flames_hide[] = { 4, 7, 11, 14, 12, 8, 6, 9, 13, 16, 12, 9, 7, 10, 14, 10 };

static int whole_join(int x, int height)
{
    if (SMOKE_FOOT - height > wall_top(x) - (int)flames_hide[x / 2 % (int)sizeof flames_hide])
        return 0;
    return height > JOIN_THINS ? (JOIN_GONE - height) * 16 / (JOIN_GONE - JOIN_THINS) : 16;
}

const uint16_t *join_smoke(void)
{
    static uint16_t dots[JOIN_WIDTH * JOIN_SMOKE_HEIGHT];
    static const Canvas canvas = { dots, JOIN_WIDTH, JOIN_SMOKE_HEIGHT, whole_join, false };
    static unsigned drawn;

    return smoke_of(&canvas, join_columns, 1, 4211, &drawn);
}

/* The town's fire in its own colours, which flow through the palette by themselves: red on the outside, orange within. */
enum { FLAME_INNER = 0xF2, FLAME_OUTER = 0xF4 };
#define LICK_FRAMES 5                   /* a tongue stands so long before it leaps to another height */

#define ROOTS 4                         /* so far down over the wall's broken edge they reach at the most */

/* A tongue of flame: where it stands, how high it may leap, how wide its foot is. */
static const struct {
    uint8_t x, high, half;
} tongues[] = {
    { 35, 10, 3 }, { 39, 18, 4 }, { 44, 27, 5 }, { 49, 17, 4 }, { 54, 28, 5 }, { 59, 14, 4 }, { 64, 25, 5 }, { 69, 13, 4 }, { 74, 21, 5 },
    { 79, 12, 4 }, { 84, 18, 5 }, { 89, 9, 4 }, { 93, 6, 3 },
};

static int ground_under(int x)
{
    int ground = ROOFS - wall_top(x);

    return ground < ROOF_EDGE ? ROOF_EDGE : ground;
}

/* How far they lick down over the wall's edge: it is not the same anywhere, and nothing where the whole roofs begin. */
static int roots_at(int x)
{
    int left = (JOIN_WIDTH - 8 - x) / 3, bite = (int)(scatter((unsigned)x / 3u) % (ROOTS + 1u));

    return left <= 0 ? 0 : least(left, bite);
}

const uint16_t *join_flames(void)
{
    static uint16_t dots[JOIN_WIDTH * JOIN_FLAMES_HEIGHT];
    static unsigned drawn;
    unsigned now = clock_now() / LICK_FRAMES + 1u;

    if (drawn == now)
        return dots;
    drawn = now;
    memset(dots, 0, sizeof dots);
    for (unsigned i = 0; i < sizeof tongues / sizeof tongues[0]; i++) {
        unsigned r = scatter(i * 131u + now), slow = scatter(i * 57u + now / 3u);
        int high = tongues[i].high * (int)(10u + slow % 5u + r % 3u) / 16, bend = (int)(slow >> 8) % 5 - 1;
        int ground = ground_under(tongues[i].x);

        for (int line = ground > ROOTS ? ground - ROOTS : 0; line < ground + high && line < JOIN_FLAMES_HEIGHT; line++) {
            int up = line > ground ? line - ground : 0;
            int half = tongues[i].half * (high - up) * (high + up / 2) / (high * high);
            int middle = tongues[i].x + bend * up * up / (high * high + 1) + (((up + (int)now) / 3) & 1);

            for (int x = middle - half; x <= middle + half; x++) {
                bool inner = up < high * 5 / 8 && x > middle - half && x < middle + half;
                uint16_t *dot = &dots[(JOIN_FLAMES_HEIGHT - 1 - line) * JOIN_WIDTH + x];

                if (x < 0 || x >= JOIN_WIDTH || line < ground_under(x) - roots_at(x))
                    continue;
                if (inner)
                    *dot = (uint16_t)(FLAME_INNER + (((unsigned)x + (unsigned)up / 2u) & 1u));
                else if (*dot == 0)
                    *dot = (uint16_t)(FLAME_OUTER + ((unsigned)(x + up) / 2u) % 3u);
            }
        }
        if (r % 7u == 0 && ground + high + 6 < JOIN_FLAMES_HEIGHT && tongues[i].x + bend < JOIN_WIDTH)      /* a spark flies off it */
            dots[(JOIN_FLAMES_HEIGHT - 6 - ground - high) * JOIN_WIDTH + tongues[i].x + bend] = FLAME_INNER;
    }
    return dots;
}
