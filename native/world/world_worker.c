/* world_worker.c: a helper process of the world view: its share of the castle's screens, each the game's own state, stepped in
   turn 60 times a second (system/world.h). */
#include <fcntl.h>
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include "audio/audio.h"
#include "math/math.h"
#include "object/object.h"
#include "system/dev_state.h"
#include "system/frame.h"
#include "system/mode.h"
#include "system/start.h"
#include "system/stage.h"
#include "system/state.h"
#include "system/world.h"
#include "video/object_sprites.h"
#include "video/video.h"

int world_worker;
struct WorldJob world_job;
WaitRun stage_channels_frame(void);
WaitRun stage_effects_frame(void);

#define BACK_AFTER 240                  /* updates an object's place stays empty before it comes back */
#define SLOTS (OBJECT_END_ENEMY - OBJECT_FIRST_ENEMY)
typedef struct Place { const WorldRoom *room; const WorldCell *cell; int index, x, y; bool ok; uint8_t *state; Object first[SLOTS]; uint16_t gone[SLOTS]; } Place;

static const StateEntry *entries;
static size_t entry_count, state_bytes;
static uint8_t *fresh;
static Place *places;
static int place_count, worker_number, frames_run;
static WorldShared *shared;
static uint64_t opened_at;

static void state_out(uint8_t *to) { for (size_t i = 0; i < entry_count; i++) if (entries[i].kind != STATE_PLACE) { memcpy(to, entries[i].at.data, entries[i].bytes); to += entries[i].bytes; } }
static void state_in(const uint8_t *from) { for (size_t i = 0; i < entry_count; i++) if (entries[i].kind != STATE_PLACE) { memcpy(entries[i].at.data, from, entries[i].bytes); from += entries[i].bytes; } }
static uint64_t now_ns(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

/* Richter's stand-in: never drawn, never hit; it stands where the real one is from here, at the screen's edge if he is farther */
static void stand_in(const Place *p)
{
    int x = atomic_load(&shared->player_x) - p->x, y = atomic_load(&shared->player_y) - p->y;
    for (unsigned s = 1; s < OBJECT_FIRST_ENEMY; s++)
        g.objects[s] = (Object){ 0 };
    g.objects[0].hitbox_on = 0;
    g.objects[0].frame = 0;
    g.objects[0].vx = 0;
    g.objects[0].vy = 0;
    object_set_px_x(&g.objects[0], (uint16_t)(x < 12 ? 12 : x > 244 ? 244 : x));
    object_set_px_y(&g.objects[0], (uint16_t)(y < 48 ? 48 : y > 176 ? 176 : y));
    g.player_health = 80;
    g.dying = 0;
    g.invincible_timer = 0xFF;
    g.sub_step = 0;
    g.paused = 0;
    g.game_sub_mode = 1;
    g.slow_timer = 0;
    g.time_slow_mode = 0;
    memset(g.speed_x, 0, sizeof g.speed_x);
    memset(g.speed_y, 0, sizeof g.speed_y);
    memset(g.step_x, 0, sizeof g.step_x);
    memset(g.step_y, 0, sizeof g.step_y);
}

static void step(Place *p)
{
    stand_in(p);
    g.frame_count++;
    (void)stage_effects_frame();
    (void)stage_channels_frame();
    (void)next_random(&g.random);
    g.frame_tick++;
    g.wave_counter++;
    (void)objects_run();
    stand_in(p);
    (void)objects_hit_tests();
    stand_in(p);
    for (unsigned s = OBJECT_END_ENEMY; s < OBJECT_SLOTS; s++)
        g.objects[s].frame = 0;                     /* the score line's own objects */
    for (unsigned s = 0; s < SLOTS; s++)
        if (p->first[s].kind != 0) {
            if (g.objects[OBJECT_FIRST_ENEMY + s].kind != 0)
                p->gone[s] = 0;
            else if (++p->gone[s] >= BACK_AFTER) {
                g.objects[OBJECT_FIRST_ENEMY + s] = p->first[s];
                p->gone[s] = 0;
            }
        }
    object_sprites_write();
}

static void show(Place *p)
{
    static FILE *f; static int asked;
    if (!asked) { const char *e = getenv("RONDO_WORLD_PARTS_HELP"); asked = 1; if (e) { char path[1200]; snprintf(path, sizeof path, "%s.%d", e, worker_number); f = fopen(path, "w"); } }
    if (f) world_parts_write(f, (unsigned)p->index, true);
    WorldSlot *s = &shared->slot[p->index];
    uint32_t next = (atomic_load(&s->shown) + 1) % 3;
    world_clip_top = p->cell->r == 0 ? 0 : -1000;
    world_clip_bottom = p->cell->r == p->room->rows - 1 ? p->room->h - p->cell->r * 256 : 1000;
    world_soft_sprites(&s->frame[next]);
    atomic_store(&s->shown, next);
}

/* room `r` started with the camera on its screen (row, column) */
static bool enter(const WorldRoom *r, int row, int column)
{
    npce_input none = { 0 };
    int n;
    state_in(fresh);
    world_job = (struct WorldJob){ r->stage, r->section, r->entry, (r->c0 + column) * 256, (r->r0 + row) * 256, r->w, r->h, 1, 1 };
    for (n = 0; n < 600 && !(g.game_mode == MODE_STAGE && g.game_sub_mode != 0); n++)
        frame_update(&none);
    return n < 600;
}

static void start(Place *p)
{
    int n;
    static int left_by = -1;
    if (p->room->before >= 0 && left_by != p->room->before) {
        const WorldRoom *r = &world_rooms[p->room->before];
        left_by = p->room->before;
        (void)enter(r, 0, 0);
        for (int i = 0; i < 40; i++) {
            stand_in(p);
            (void)stage_effects_frame();
            (void)stage_channels_frame();
        }
        world_leftovers(true);
    }
    if (!enter(p->room, p->cell->r, p->cell->c)) {
        fprintf(stderr, "world: %s (%d,%d) does not start\n", p->room->name, p->cell->r, p->cell->c);
        return;
    }
    object_clear_enemies();
    stand_in(p);
    world_stream_place();
    if (p->room->before >= 0)
        world_leftovers(false);
    n = 0;
    for (unsigned s = 0; s < SLOTS; s++) {
        p->first[s] = g.objects[OBJECT_FIRST_ENEMY + s];
        n += p->first[s].kind != 0;
    }
    g.display_delay = 0;
    for (int i = 0; i < 40; i++)
        step(p);
    if (!p->state && !(p->state = malloc(state_bytes)))
        exit(70);
    state_out(p->state);
    p->ok = true;
    shared->slot[p->index].objects = (uint32_t)n;
    show(p);
    shared->slot[p->index].ready = 1;
}

static void open_up(void)
{
    const char *name = getenv("WORLD_SHARED"), *part = getenv("WORLD_PART");
    int fd = name ? open(name, O_RDWR) : -1, of = 1;
    unsigned long bytes = 0;
    if (fd < 0 || !part || sscanf(part, "%d/%d", &worker_number, &of) != 2)
        exit(2);
    shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED)
        exit(3);
    atomic_fetch_add(&shared->opened, 1);
    entries = (const StateEntry *)getsectiondata(&_mh_execute_header, "__DATA", "rondo_state", &bytes);
    entry_count = bytes / sizeof *entries;
    for (size_t i = 0; i < entry_count; i++)
        if (entries[i].kind != STATE_PLACE)
            state_bytes += entries[i].bytes;
    fresh = malloc(state_bytes);
    places = calloc(WORLD_CELLS, sizeof *places);
    for (int i = worker_number; i < (int)WORLD_CELLS; i += of) {
        Place *p = &places[place_count++];
        p->cell = &world_cells[i];
        p->room = &world_rooms[p->cell->room];
        p->index = i;
        p->x = p->room->x + p->cell->c * 256;
        p->y = p->room->y + p->cell->r * 256;
    }
    state_out(fresh);
    opened_at = now_ns();
    if (worker_number == 0)
        fprintf(stderr, "world: %zu bytes of state a screen, %d screens a helper\n", state_bytes, place_count);
}

void world_worker_update(void)
{
    static uint64_t next;
    static int started;
    uint64_t t;
    if (!shared)
        open_up();
    if (getppid() == 1 || !atomic_load(&shared->run))
        exit(0);
    if (started < place_count) {
        start(&places[started++]);
        return;
    }
    if (started++ == place_count)
        fprintf(stderr, "world: helper %d ready after %.1f s\n", worker_number, (double)(now_ns() - opened_at) / 1e9);
    t = now_ns();
    if (atomic_load(&shared->follow)) {
        if (frames_run == 0 || (uint32_t)frames_run >= atomic_load(&shared->at)) { if (atomic_load(&shared->at) == 0) { usleep(2000); return; } if ((uint32_t)frames_run >= atomic_load(&shared->at)) { usleep(1000); return; } }
        next = t;
    } else if (next > t)
        usleep((useconds_t)((next - t) / 1000));
    else if (next + 100000000u < t)
        next = t;
    next += 1000000000u / 60;
    t = now_ns();
    for (int i = 0; i < place_count; i++) {
        Place *p = &places[i];
        if (!p->ok)
            continue;
        state_in(p->state);
        step(p);
        state_out(p->state);
        show(p);
    }
    frames_run++;
    atomic_store(&shared->tick_us[worker_number], (uint32_t)((now_ns() - t) / 1000));
    atomic_fetch_add(&shared->tick[worker_number], 1);
}
