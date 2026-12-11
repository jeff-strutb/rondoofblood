/* world.c: the castle round the game (system/world.h): zooming out, and the picture of it. */
#include <fcntl.h>
#include <math.h>
#include <spawn.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "object/object.h"
#include "system/dev_stage.h"
#include "system/mode.h"
#include "system/state.h"
#include "system/world.h"
#include "video/video.h"

extern char **environ;
#define LEVELS 7
#define HELPERS 8
#define PAR (8.0 / 7.0)                 /* a pixel's width over its height, as the engine shows the game's */
#define ZOOM_SECONDS 0.7
#define MAX_WIDE 2600
#define STEPS 3                         /* the zoom's steps past the game's own view */

static WorldShared *shared;
static char shared_path[1200];
static pid_t helpers[HELPERS];
static const uint8_t *level[LEVELS];
static int level_w[LEVELS], level_h[LEVELS];
static npce_image image;
static int image_w, image_h;
static npce_draw_list list;
static uint32_t *window_px, *scene, *live;
static size_t scene_cap;

static int target;                      /* the zoom step asked for: 0 the game's own view */
static double from_s, from_x, from_y, to_s, to_x, to_y, cur_s, cur_x, cur_y, began;
static bool moving, playing;            /* playing: the game goes on while zoomed out */
static double pan_x, pan_y;
static bool here;                       /* the game's picture has a place on the map */
static int here_x, here_y;
static int here_x0, here_x1;            /* the room's own ends, from the picture's left edge */
static double s_game;                   /* a map pixel's height in window pixels at the game's own view */
static int win_w = 1280, win_h = 720;
static double speed_ms[3];
static int shot_n;                      /* filming: pictures drawn so far */
/* filming, RONDO_WORLD_RANGES="a-b,c-d": 1 when picture n is wanted, 2 when one is wanted within `soon`, 0 not, -1 all are behind */
static int in_range(int n, int soon)
{
    static const char *list_; static int asked; int state = -1, a, b;
    if (!asked) { asked = 1; list_ = getenv("RONDO_WORLD_RANGES"); }
    if (!list_) return 1;
    for (const char *p = list_; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL)
        if (sscanf(p, "%d-%d", &a, &b) == 2) {
            if (n >= a && n <= b) return 1;
            if (n < a && n + soon >= a) state = 2;
            else if (n < a && state < 0) state = 0;
        }
    return state;
}

static bool recording(void) { static int r = -1; if (r < 0) r = getenv("RONDO_WORLD_SHOTS") != NULL; return r; }
static double clock_s(void) { return recording() ? (double)npce_updates() / 60 : npce_seconds(); }
static const char *folder(void) { const char *e = getenv("RONDO_WORLD"); return e ? e : WORLD_FOLDER; }

/* the picture's top left on the map: the room that holds the camera's screen */
static bool find_here(void)
{
    unsigned stage = dev_stage_number(g.stage) & 0xBF;
    int x = scroll_level_x(0), y = scroll_level_y(0), best = -1;
    int ahead_x = (int)scroll_px(g.scroll_x[0]) - (int)scroll_px(g.band_x[0]), ahead_y = (int)scroll_px(g.scroll_y[0]) - (int)scroll_px(g.band_y[0]);
    if (g.game_mode != MODE_STAGE)
        return false;
    if (abs(ahead_x) <= 32) x -= ahead_x;       /* the camera as the picture shows it: the logic has moved it on since */
    if (abs(ahead_y) <= 32) y -= ahead_y;
    for (int pass = 0; pass < 2 && best < 0; pass++)
        for (int i = 0; i < (int)WORLD_ROOMS; i++) {
            const WorldRoom *r = &world_rooms[i];
            int rx = x - r->c0 * 256, ry = y - r->r0 * 256;
            if (r->stage != stage || r->section != g.section_index)
                continue;
            if (pass == 0 ? (rx >= 0 && rx < r->cols * 256 && ry >= 0 && ry < r->rows * 256)
                          : (rx > -256 && rx < r->cols * 256 + 256 && ry > -256 && ry < r->rows * 256 + 256)) { best = i; break; }
        }
    if (best < 0)
        return false;
    here_x = world_rooms[best].x + x - world_rooms[best].c0 * 256;
    here_y = world_rooms[best].y + y - world_rooms[best].r0 * 256;
    here_x0 = world_rooms[best].c0 * 256 - x;
    here_x1 = here_x0 + world_rooms[best].w;
    {
        const char *n = world_rooms[best].name;     /* the rooms that end in the open: their own scenery goes on past the end */
        bool road = strcmp(n, "00") == 0, gate = strcmp(n, "82") == 0;
        world_turn_left = gate || strcmp(n, "02a") == 0 || strcmp(n, "04a") == 0;
        world_turn_right = gate ? world_rooms[best].w - 256 : 0;
        if (road || world_turn_left) here_x0 = -WORLD_SIDE;
        if (road || gate) here_x1 = 256 + WORLD_SIDE;
    }
    return true;
}

void world_init(void)
{
    char path[1200], part[32];
    int fd;
    for (int k = 0, w = WORLD_W, h = WORLD_H_; k < LEVELS; k++, w /= 2, h /= 2) {
        snprintf(path, sizeof path, "%s/map/level%d.rgb", folder(), k);
        fd = open(path, O_RDONLY);
        if (fd < 0) { fprintf(stderr, "world: no %s: the zoom is off\n", path); return; }
        level[k] = mmap(NULL, (size_t)w * h * 3, PROT_READ, MAP_PRIVATE, fd, 0);
        close(fd);
        if (level[k] == MAP_FAILED) { level[0] = NULL; return; }
        level_w[k] = w;
        level_h[k] = h;
    }
    snprintf(path, sizeof path, "%s/shared.%d", folder(), (int)getpid());
    fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd < 0 || ftruncate(fd, sizeof *shared) != 0)
        return;
    shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (shared == MAP_FAILED) { shared = NULL; return; }
    atomic_store(&shared->follow, recording() && !getenv("RONDO_WORLD_FREE"));
    atomic_store(&shared->run, 1);
    setenv("WORLD_SHARED", path, 1);
    for (int i = 0; i < HELPERS; i++) {
        char exe[1200], res[1200], saves[1200];
        char *argv[] = { exe, "--headless", NULL };
        snprintf(exe, sizeof exe, "%s/helper/rondo.app/Contents/MacOS/rondo", folder());
        snprintf(res, sizeof res, "%s/helper/rondo.app/Contents/Resources", folder());
        snprintf(saves, sizeof saves, "%s/save-helper", folder());
        snprintf(part, sizeof part, "%d/%d", i, HELPERS);
        setenv("WORLD_PART", part, 1);
        setenv("PORT_RESDIR", res, 1);
        setenv("PORT_SAVEDIR", saves, 1);
        if (posix_spawn(&helpers[i], exe, NULL, NULL, argv, environ) != 0)
            fprintf(stderr, "world: helper %d does not start (%s)\n", i, exe);
        unsetenv("PORT_RESDIR");
        unsetenv("PORT_SAVEDIR");
    }
    unsetenv("WORLD_PART");
    snprintf(shared_path, sizeof shared_path, "%s", path);
    list = npce_draw_list_create();
    live = malloc(WORLD_WIDE * 256 * 4);
}

/* ---- the zoom ---- */

static void window_size(void)
{
    npce_display d = npce_display_info();
    double aspect = 256.0 * PAR / world_rows();
    if (d.width > 0 && d.height > 0) { win_w = d.width; win_h = d.height; }
    { static const char *size; static int asked; if (!asked) { asked = 1; size = getenv("RONDO_WORLD_SIZE"); } if (size) sscanf(size, "%dx%d", &win_w, &win_h); }   /* filming: the picture's size */
    while (win_w > MAX_WIDE) { win_w /= 2; win_h /= 2; }
    s_game = (double)win_w / win_h > aspect ? (double)win_h / world_rows() : win_w / aspect / world_rows();
}
/* the widest view: the castle from top to bottom, the window always full */
static double widest(void) { double a = win_w / (PAR * WORLD_W), b = (double)win_h / WORLD_H_; return a > b ? a : b; }
static double scale_of(int step)
{
    switch (step) {
    case 0: return s_game;
    case 1: return s_game * 0.36;
    case 2: return s_game * 0.11;
    default: return widest();
    }
}
static double kept(double c, double half, double lo, double hi) { return hi - lo <= 2 * half ? (lo + hi) / 2 : c < lo + half ? lo + half : c > hi - half ? hi - half : c; }
static void aim(int step, double s)
{
    double hx = win_w / (2 * s * PAR), hy = win_h / (2 * s);
    to_s = s;
    to_x = here_x + 128 + pan_x;
    to_y = here_y + world_rows() / 2.0 + pan_y;
    if (step != 0) {
        to_x = kept(to_x, hx, WORLD_X0, WORLD_X0 + WORLD_W);
        to_y = kept(to_y, hy, WORLD_Y0, WORLD_Y0 + WORLD_H_);
    }
}
static void go(int step)
{
    window_size();
    if (cur_s == 0 || (target == 0 && !moving)) {
        cur_s = s_game;
        cur_x = here_x + 128;
        cur_y = here_y + world_rows() / 2.0;
    }
    target = step;
    pan_x = pan_y = 0;
    from_s = cur_s; from_x = cur_x; from_y = cur_y;
    aim(step, scale_of(step));
    began = clock_s();
    moving = true;
}

static void move(void)
{
    double t, e, k;
    if (target != 0 || moving)
        here = find_here() || here;
    if (!moving) {
        if (target) {
            aim(target, to_s);
            cur_s += (to_s - cur_s) * 0.25; cur_x += (to_x - cur_x) * 0.25; cur_y += (to_y - cur_y) * 0.25;
        }
        return;
    }
    aim(target, to_s);
    t = (clock_s() - began) / ZOOM_SECONDS;
    if (t >= 1) { moving = false; t = 1; }
    e = t * t * (3 - 2 * t);
    cur_s = exp(log(from_s) + (log(to_s) - log(from_s)) * e);
    k = fabs(1 / to_s - 1 / from_s) < 1e-9 ? e : (1 / cur_s - 1 / from_s) / (1 / to_s - 1 / from_s);
    cur_x = from_x + (to_x - from_x) * k;
    cur_y = from_y + (to_y - from_y) * k;
}

bool world_update(const npce_input *in)
{
    static uint16_t was;
    uint16_t b = in->controller[0].on ? in->controller[0].buttons : 0, hit = b & (uint16_t)~was;
    static int script = -1, script_at;
    static const char *auto_keys;
    bool next = NPCE_KEY_PRESSED(in, 0x09) || (hit & (NPCE_CTL_RS | NPCE_CTL_RT | NPCE_CTL_NORTH));
    bool back = NPCE_KEY_PRESSED(in, 0x1B) || (hit & (NPCE_CTL_LT | NPCE_CTL_EAST));
    was = b;
    if (!shared)
        return false;
    if (shared_path[0] && atomic_load(&shared->opened) == HELPERS) { unlink(shared_path); shared_path[0] = 0; }
    if (script < 0) { auto_keys = getenv("RONDO_WORLD_AUTO"); script = auto_keys != NULL; }     /* "UPDATE,UPDATE,...": zoom presses, for checks */
    if (script) {
        script_at++;
        if (recording() && !getenv("RONDO_WORLD_FREE")) {
            atomic_store(&shared->at, (uint32_t)script_at);
            for (int i = 0; i < HELPERS; i++)
                for (int w = 0; atomic_load(&shared->tick[i]) < (uint32_t)script_at && w < 4000; w++) usleep(500);
        }
        if (script_at == atoi(auto_keys))
            for (int i = 0; i < (int)WORLD_CELLS; i++)
                for (int w = 0; !shared->slot[i].ready && w < 200; w++) usleep(20000);
        if (recording() && getenv("RONDO_WORLD_FREE") && getenv("RONDO_WORLD_RANGES")) {       /* in step with the game only while it is filmed */
            static uint32_t at; int state = in_range(shot_n, 3);
            if (state > 0) {
                if (!atomic_load(&shared->follow)) {
                    for (int i = 0; i < HELPERS; i++) { uint32_t k; for (int w = 0; atomic_load(&shared->tick[i]) < 60 && w < 4000; w++) usleep(20000); k = atomic_load(&shared->tick[i]); if (k > at) at = k; }
                    at += 2; atomic_store(&shared->at, at); atomic_store(&shared->follow, 1);
                } else atomic_store(&shared->at, ++at);
                for (int i = 0; i < HELPERS; i++)
                    for (int w = 0; atomic_load(&shared->tick[i]) < at && w < 40000; w++) usleep(100);
            } else atomic_store(&shared->follow, 0);
            if (state < 0) { atomic_store(&shared->run, 0); exit(0); }
        }
        for (const char *p = auto_keys; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL)
            if (atoi(p) == script_at) next = true;
    }
    if (find_here()) {
        here = true;
        atomic_store(&shared->player_x, here_x + (int16_t)object_px_x(&g.objects[0]));
        atomic_store(&shared->player_y, here_y + (int16_t)object_px_y(&g.objects[0]));
    } else if (target == 0) {
        here = false;
    }
    if (next && (here || target))
        go(target == STEPS ? 0 : target + 1);
    else if (back && target)
        go(0);
    if (target) {
        double far = 14 / cur_s;                         /* panning: the same speed on the screen at any zoom */
        double px = in->controller[0].on ? in->controller[0].rx + in->controller[0].lx : 0, py = in->controller[0].on ? in->controller[0].ry + in->controller[0].ly : 0;
        if (fabs(px) < 0.2) px = 0;
        if (fabs(py) < 0.2) py = 0;
        if (NPCE_KEY_PRESSED(in, 0x50))                  /* P: the game goes on while it is seen from afar */
            playing = !playing;
        if (!playing) {
            px += (NPCE_KEY_HELD(in, 0x27) || (b & NPCE_CTL_RIGHT)) - (NPCE_KEY_HELD(in, 0x25) || (b & NPCE_CTL_LEFT));
            py += (NPCE_KEY_HELD(in, 0x28) || (b & NPCE_CTL_DOWN)) - (NPCE_KEY_HELD(in, 0x26) || (b & NPCE_CTL_UP));
        }
        if (in->pointer.wheel_y != 0) {
            to_s *= exp(in->pointer.wheel_y * 0.08);
            if (to_s < widest()) to_s = widest();
            if (to_s > s_game) to_s = s_game;
        }
        if ((px != 0 || py != 0) && !moving) {
            pan_x = to_x + px * far / PAR - here_x - 128;
            pan_y = to_y + py * far - here_y - world_rows() / 2.0;
        }
        return !playing;
    }
    playing = false;
    return moving;
}

/* ---- the picture ---- */

static int sx0, sy0, sw, sh, sl;        /* the scene: its place and size in pixels of level sl */

static void copy_row(void *unused, uint32_t y)
{
    int my = sy0 + (int)y;
    uint32_t *to = scene + (size_t)y * sw;
    (void)unused;
    for (int x = 0; x < sw; x++)
        to[x] = 0xFF000000u;
    if (my < 0 || my >= level_h[sl])
        return;
    for (int x = sx0 < 0 ? -sx0 : 0; x < sw && sx0 + x < level_w[sl]; x++) {
        const uint8_t *p = level[sl] + ((size_t)my * level_w[sl] + sx0 + x) * 3;
        to[x] = 0xFF000000u | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
    }
}

/* a w by h picture at map place (x, y) onto the scene, averaged down to its level */
static void put(const uint32_t *px, int stride, int w, int h, int x, int y)
{
    int n = 1 << sl, x0 = x - WORLD_X0, y0 = y - WORLD_Y0;
    int cx0 = (x0 >> sl) - sx0, cx1 = ((x0 + w - 1) >> sl) - sx0, cy0 = (y0 >> sl) - sy0, cy1 = ((y0 + h - 1) >> sl) - sy0;
    if (cx1 < 0 || cy1 < 0 || cx0 >= sw || cy0 >= sh)
        return;
    for (int cy = cy0 < 0 ? 0 : cy0; cy <= cy1 && cy < sh; cy++)
        for (int cx = cx0 < 0 ? 0 : cx0; cx <= cx1 && cx < sw; cx++) {
            int bx = ((cx + sx0) << sl) - x0, by = ((cy + sy0) << sl) - y0;
            uint32_t r = 0, gr = 0, b = 0, a = 0, full = (uint32_t)(n * n), *to = &scene[(size_t)cy * sw + cx], o = *to;
            for (int j = by < 0 ? 0 : by; j < by + n && j < h; j++)
                for (int i = bx < 0 ? 0 : bx; i < bx + n && i < w; i++) {
                    uint32_t c = px[j * stride + i];
                    if (c) { a++; r += c >> 16 & 255; gr += c >> 8 & 255; b += c & 255; }
                }
            if (!a)
                continue;
            r = (r + (o >> 16 & 255) * (full - a)) / full;
            gr = (gr + (o >> 8 & 255) * (full - a)) / full;
            b = (b + (o & 255) * (full - a)) / full;
            *to = 0xFF000000u | r << 16 | gr << 8 | b;
        }
}

/* the game's own picture past its screen's edges, columns x0 to x1 from its left edge, over the map as strongly as `much` (256: all) */
static void side(int x0, int x1, unsigned much)
{
    int left = here_x - WORLD_X0 - sx0, top = here_y - WORLD_Y0 - sy0;
    if (sl != 0 || much == 0)
        return;
    x0 = x0 < -WORLD_SIDE ? -WORLD_SIDE : x0;
    x1 = x1 > 256 + WORLD_SIDE ? 256 + WORLD_SIDE : x1;
    for (int y = 0; y < (int)world_rows(); y++)
        for (int x = x0; x < x1; x++)
            if (left + x >= 0 && left + x < sw && top + y >= 0 && top + y < sh) {
                uint32_t c = live[y * WORLD_WIDE + WORLD_SIDE + x], *to = &scene[(size_t)(top + y) * sw + left + x], o = *to;
                *to = 0xFF000000u | (((c & 0xFF00FFu) * much + (o & 0xFF00FFu) * (256 - much)) >> 8 & 0xFF00FFu) | (((c & 0xFF00u) * much + (o & 0xFF00u) * (256 - much)) >> 8 & 0xFF00u);
            }
}

static double smp_x, smp_y, stp_x, stp_y;
static void sample_row(void *unused, uint32_t y)
{
    double v = smp_y + (y + 0.5) * stp_y - 0.5;
    int iy = (int)floor(v), y1;
    uint32_t fy = (uint32_t)((v - iy) * 256), *to = window_px + (size_t)y * win_w;
    (void)unused;
    if (stp_y < 1) { double q = ((v - iy) - 0.5) / stp_y + 0.5; fy = (uint32_t)(q < 0 ? 0 : q > 1 ? 256 : q * 256); }   /* sharp when larger than life */
    y1 = iy + 1;
    iy = iy < 0 ? 0 : iy >= sh ? sh - 1 : iy;
    y1 = y1 < 0 ? 0 : y1 >= sh ? sh - 1 : y1;
    for (int x = 0; x < win_w; x++) {
        double u = smp_x + (x + 0.5) * stp_x - 0.5;
        int ix = (int)floor(u), x1;
        uint32_t fx, c[4], rb, ag;
        double q = u - ix;
        if (stp_x < 1) q = (q - 0.5) / stp_x + 0.5;
        fx = (uint32_t)(q < 0 ? 0 : q > 1 ? 256 : q * 256);
        x1 = ix + 1;
        ix = ix < 0 ? 0 : ix >= sw ? sw - 1 : ix;
        x1 = x1 < 0 ? 0 : x1 >= sw ? sw - 1 : x1;
        c[0] = scene[(size_t)iy * sw + ix]; c[1] = scene[(size_t)iy * sw + x1];
        c[2] = scene[(size_t)y1 * sw + ix]; c[3] = scene[(size_t)y1 * sw + x1];
#define MIX(p, q, f, m, s) (((((p) >> (s)) & (m)) * (256 - (f)) + (((q) >> (s)) & (m)) * (f)) >> 8 & (m))
        {
            uint32_t t_rb = MIX(c[0], c[1], fx, 0xFF00FFu, 0), b_rb = MIX(c[2], c[3], fx, 0xFF00FFu, 0);
            uint32_t t_g = MIX(c[0], c[1], fx, 0xFFu, 8), b_g = MIX(c[2], c[3], fx, 0xFFu, 8);
            rb = MIX(t_rb, b_rb, fy, 0xFF00FFu, 0);
            ag = MIX(t_g, b_g, fy, 0xFFu, 0);
        }
        to[x] = 0xFF000000u | rb | ag << 8;
    }
}

static void mark(double x0, double y0, double x1, double y1, uint32_t colour, int thick)      /* a frame in window pixels */
{
    int a = (int)x0, b = (int)y0, c = (int)x1, d = (int)y1;
    for (int y = b - thick; y < d + thick; y++)
        for (int x = a - thick; x < c + thick; x++)
            if (x >= 0 && y >= 0 && x < win_w && y < win_h && (x < a || x >= c || y < b || y >= d))
                window_px[(size_t)y * win_w + x] = colour;
}

bool world_draw(void)
{
    npce_screen screen;
    npce_layer layer;
    double left, top, t0 = npce_seconds(), t1, t2;
    unsigned rows = world_rows();
    {
        static const char *soft; static int asked, n;       /* a check: this file's own drawing of the game's picture, beside the engine's */
        if (!asked) { asked = 1; soft = getenv("RONDO_WORLD_SOFT"); }
        if (soft && live) {
            char path[1200]; FILE *f;
            world_soft_picture(live, rows, true);
            snprintf(path, sizeof path, "%s/%06d.raw", soft, n++);
            if ((f = fopen(path, "wb"))) { for (unsigned y = 0; y < rows; y++) fwrite(live + y * WORLD_WIDE + WORLD_SIDE, 4, 256, f); fclose(f); }
            return false;
        }
    }
    {
        static int places_n; static const char *parts; static int asked, n, every = 1; static FILE *f;
        if (!asked) { asked = 1; parts = getenv("RONDO_WORLD_PARTS"); if (parts) f = fopen(parts, "w"); if (getenv("RONDO_WORLD_PARTS_EVERY")) every = atoi(getenv("RONDO_WORLD_PARTS_EVERY")); }
        { static FILE *p; static int tried; if (!tried) { tried = 1; if (getenv("RONDO_WORLD_PLACES")) p = fopen(getenv("RONDO_WORLD_PLACES"), "w"); } if (p && find_here()) world_places_write(p, (unsigned)++places_n); }
        if (f && n++ % every == 0) { world_parts_write(f, (unsigned)n - 1, getenv("RONDO_WORLD_PARTS_NEW") != NULL); fflush(f); }
    }
    if (!shared)
        return false;
    if (target == 0 && !moving && !find_here())
        return false;                                   /* no place on the map: a menu, a scene */
    window_size();
    move();
    if (target == 0 && !moving) { here = find_here(); cur_s = s_game; cur_x = here_x + 128; cur_y = here_y + rows / 2.0; }
    {
        static const char *look; static int asked;
        if (!asked) { asked = 1; look = getenv("RONDO_WORLD_LOOK"); }
        if (look && sscanf(look, "%lf,%lf,%lf", &cur_x, &cur_y, &cur_s) == 3) moving = false;
    }
    {                                                   /* filming: "update scale x y how-far": the view's centre, from the player's screen to x, y */
        static FILE *f; static int asked; static double at = -1, v[4]; double now = shot_n;
        if (!asked) { asked = 1; if (getenv("RONDO_WORLD_CAMERA")) f = fopen(getenv("RONDO_WORLD_CAMERA"), "r"); }
        while (f && at < now && fscanf(f, "%lf %lf %lf %lf %lf", &at, &v[0], &v[1], &v[2], &v[3]) == 5) { }
        if (f && at >= 0 && v[0] > 0) {
            double x = here_x + 128, y = here_y + rows / 2.0;
            cur_s = v[0] * s_game; cur_x = x + (v[1] - x) * v[3]; cur_y = y + (v[2] - y) * v[3];
            if (cur_s < widest()) cur_s = widest();
            cur_x = kept(cur_x, win_w / (2 * cur_s * PAR), WORLD_X0, WORLD_X0 + WORLD_W); cur_y = kept(cur_y, win_h / (2 * cur_s), WORLD_Y0, WORLD_Y0 + WORLD_H_);
        }
    }
    sl = 0;
    while (sl < LEVELS - 1 && cur_s * (1 << sl) < 0.6)
        sl++;
    left = cur_x - WORLD_X0 - win_w / (2 * cur_s * PAR);
    top = cur_y - WORLD_Y0 - win_h / (2 * cur_s);
    sx0 = (int)floor(left / (1 << sl)) - 2;
    sy0 = (int)floor(top / (1 << sl)) - 2;
    sw = (int)(win_w / (cur_s * PAR * (1 << sl))) + 6;
    sh = (int)(win_h / (cur_s * (1 << sl))) + 6;
    if ((size_t)sw * sh > scene_cap) { scene_cap = (size_t)sw * sh * 3 / 2; free(scene); scene = malloc(scene_cap * 4); }
    npce_jobs(copy_row, NULL, (uint32_t)sh);
    t1 = npce_seconds();
    for (int i = 0; i < (int)WORLD_CELLS; i++) {
        const WorldRoom *r = &world_rooms[world_cells[i].room];
        int x = r->x + world_cells[i].c * 256, y = r->y + world_cells[i].r * 256;
        int wx = ((x - WORLD_X0) >> sl) - sx0, wy = ((y - WORLD_Y0) >> sl) - sy0;
        const WorldFrame *f;
        if (!shared->slot[i].ready || wx + (384 >> sl) < 0 || wx - (128 >> sl) > sw || wy + (384 >> sl) < 0 || wy - (128 >> sl) > sh)
            continue;
        f = &shared->slot[i].frame[atomic_load(&shared->slot[i].shown) % 3];
        for (uint32_t k = 0; k < f->count && k < WORLD_BLOBS; k++)
            put(&f->px[f->blob[k].at], f->blob[k].w, f->blob[k].w, f->blob[k].h, x + f->blob[k].x, y + f->blob[k].y);
    }
    if (getenv("RONDO_WORLD_FIT")) {               /* a check: is the live picture where the map has the same room */
        static int n;
        if (here && ++n == 5) {
            long best = -1; int bx = 0, by = 0, same = 0;
            world_soft_picture(live, rows, false);
            for (int dy = -24; dy <= 24; dy++)
                for (int dx = -24; dx <= 24; dx++) {
                    long d = 0;
                    for (int y = 40; y < 216; y += 3)
                        for (int x = 8; x < 248; x += 3) {
                            int mx = here_x + dx + x - WORLD_X0, my = here_y + dy + y - WORLD_Y0;
                            const uint8_t *p = mx < 0 || my < 0 || mx >= level_w[0] || my >= level_h[0] ? NULL : level[0] + ((size_t)my * level_w[0] + mx) * 3;
                            uint32_t c = live[y * WORLD_WIDE + WORLD_SIDE + x];
                            d += !p || abs(p[0] - (int)(c >> 16 & 255)) + abs(p[1] - (int)(c >> 8 & 255)) + abs(p[2] - (int)(c & 255)) > 12;
                        }
                    if (dx == 0 && dy == 0) same = (int)d;
                    if (best < 0 || d < best) { best = d; bx = dx; by = dy; }
                }
            fprintf(stderr, "fit: stage %02X section %u entry %u: %d%% the same in place; best %d%% at %d,%d\n", dev_stage_number(g.stage), g.section_index, g.section_entry,
                    100 - same * 100 / (59 * 80), 100 - (int)best * 100 / (59 * 80), bx, by);
        }
    }
    if (here) {
        double near = cur_s >= s_game ? 1 : cur_s <= s_game * 0.75 ? 0 : (cur_s / s_game - 0.75) * 4;
        unsigned bright = world_brightness(), dim = 256 - (unsigned)((256 - (bright > 256 ? 256 : bright)) * near);
        if (dim < 256)                              /* what is round the game's picture fades as it does */
            for (size_t i = 0; i < (size_t)sw * sh; i++)
                scene[i] = 0xFF000000u | (((scene[i] & 0xFF00FFu) * dim) >> 8 & 0xFF00FFu) | (((scene[i] & 0xFF00u) * dim) >> 8 & 0xFF00u);
        world_soft_picture(live, rows, target == 0 && !moving);
        side(here_x0, 0, (unsigned)(near * 256));
        side(256, here_x1, (unsigned)(near * 256));
        put(live + WORLD_SIDE, WORLD_WIDE, 256, (int)rows, here_x, here_y);
    }
    if (!window_px || image_w != win_w || image_h != win_h) {
        free(window_px);
        window_px = malloc((size_t)win_w * win_h * 4);
        image = npce_image_create((uint32_t)win_w, (uint32_t)win_h, NPCE_IMAGE_RGBA);
        image_w = win_w;
        image_h = win_h;
    }
    smp_x = left / (1 << sl) - sx0; smp_y = top / (1 << sl) - sy0;
    stp_x = 1 / (cur_s * PAR * (1 << sl)); stp_y = 1 / (cur_s * (1 << sl));
    t2 = npce_seconds();
    npce_jobs(sample_row, NULL, (uint32_t)win_h);
    if (here && cur_s < s_game * 0.5) {
        double x = (here_x - WORLD_X0 - left) * cur_s * PAR, y = (here_y - WORLD_Y0 - top) * cur_s, w = 256 * cur_s * PAR, h = rows * cur_s;
        double grow = cur_s < s_game * 0.06 ? 4 + 3 * sin(clock_s() * 5) : 0;
        int thick = win_w > 1700 ? 4 : 2;
        mark(x - grow, y - grow, x + w + grow, y + h + grow, 0xFFFFD45Au, thick);
    }
    npce_image_write(image, window_px);
    {
        static const char *dir; static int asked, n, every = 10;
        if (!asked) { asked = 1; if (getenv("RONDO_WORLD_EVERY")) every = atoi(getenv("RONDO_WORLD_EVERY")); dir = getenv("RONDO_WORLD_SHOTS"); }
        if (dir && getenv("RONDO_WORLD_SHOTS_AT")) {             /* only the pictures named: "N,N,..." in order */
            static const char *at; if (!at) at = getenv("RONDO_WORLD_SHOTS_AT");
            every = *at && atoi(at) == n ? 1 : 1 << 30;
            if (every == 1) { at = strchr(at, ','); at = at ? at + 1 : ""; } else n += n == 0;
        }
        shot_n = n + 1;
        if (dir && n++ % every == 0 && in_range(n - 1, 0) == 1) {
            char path[1200]; FILE *f;
            snprintf(path, sizeof path, "%s/%05d.ppm", dir, n - 1);
            if ((f = fopen(path, "wb"))) {
                fprintf(f, "P6\n%d %d\n255\n", win_w, win_h);
                {
                    uint8_t *c = malloc((size_t)win_w * win_h * 3);
                    for (int i = 0; i < win_w * win_h; i++) { c[i * 3] = (uint8_t)(window_px[i] >> 16); c[i * 3 + 1] = (uint8_t)(window_px[i] >> 8); c[i * 3 + 2] = (uint8_t)window_px[i]; }
                    fwrite(c, 3, (size_t)win_w * win_h, f); free(c);
                }
                fclose(f);
            }
        }
    }
    speed_ms[0] = (t1 - t0) * 1000; speed_ms[1] = (t2 - t1) * 1000; speed_ms[2] = (npce_seconds() - t2) * 1000;
    if (getenv("RONDO_WORLD_TIMES")) {
        static int n;
        if (n++ % 30 == 0) {
            fprintf(stderr, "world: step %d scale %.3f level %d scene %dx%d window %dx%d: map %.1f objects %.1f window %.1f ms; helpers", target, cur_s, sl, sw, sh,
                    win_w, win_h, speed_ms[0], speed_ms[1], speed_ms[2]);
            for (int i = 0; i < HELPERS; i++) fprintf(stderr, " %u:%uus", atomic_load(&shared->tick[i]), atomic_load(&shared->tick_us[i]));
            fprintf(stderr, "\n");
        }
    }
    memset(&screen, 0, sizeof screen);
    screen.width = win_w;
    screen.height = win_h;
    screen.aspect = NPCE_ASPECT_FILL;
    npce_screen_set(&screen);
    npce_draw_list_clear(list, (uint32_t)win_w, (uint32_t)win_h);
    npce_draw_samples(list, 1);
    npce_draw_image(list, image, &(npce_rect){ 0, 0, (float)win_w, (float)win_h }, NULL);
    memset(&layer, 0, sizeof layer);
    layer.enabled = 1;
    layer.draw_list = list;
    npce_layer_set(0, &layer);
    return true;
}
