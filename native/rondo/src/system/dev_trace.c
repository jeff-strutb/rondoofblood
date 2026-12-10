/*
 * dev_trace.c: the recorded runs' test mode (dev_trace.h). Not part of the game: off unless RONDO_TRACE_INPUT is in the environment.
 * The values are the trace's fields (tests/rondo/runs/fields.csv) as the original holds them: the port's whole numbers written back
 * as the original's bytes (BCD where it kept BCD, the 16.8 places as their screen and pixel bytes, the stage as its one byte).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "rondo_trace.h"
#include "system/dev_keyframe.h"
#include "system/dev_trace.h"
#include "system/state.h"

#define PLAYER_SLOT 0u
#define FLUSH_EVERY 60u                 /* a running trace can be compared while the run goes on */
#define REPORT_EVERY 3600u
#define FAST_BUDGET_NS 12000000u        /* RONDO_TRACE_FAST: the game's updates in one engine update of 16.7 ms, the rest left to draw */

static int enabled = -1;
static RondoInput input;
static RondoTrace trace;
static uint32_t frame;                  /* the logic frame in progress, or the next to begin */
static uint32_t end_frame;              /* RONDO_TRACE_END: the logic frame the trace stops before (0: the input's end) */
static bool start_pending;              /* RONDO_TRACE_START: the keyframe is yet to be applied */
static bool tracing;
static npce_input fed;
static uint8_t save_bytes[256];         /* the run's save file (dev_trace_save_read) */
static int save_len = -1;               /* its length; -1: none written yet */
static FILE *engine_input;              /* RONDO_TRACE_ENGINE_INPUT: the pads fed, by update, as the engine's --input reads them */
static long engine_buttons = -1;        /* the buttons of its last line */

bool dev_trace_enabled(void)
{
    if (enabled < 0) {
        const char *path = getenv("RONDO_TRACE_INPUT");
        const char *out = getenv("RONDO_TRACE_OUT");

        enabled = 0;
        if (!path || !*path)
            return false;
        if (rondo_input_load(path, &input) != 0) {
            fprintf(stderr, "rondo: trace: %s is not a run's input\n", path);
            exit(1);
        }
        if (input.backup_len != 0)
            fprintf(stderr, "rondo: trace: the input's %u bytes of backup memory are not loaded: the run starts with no saves\n",
                    (unsigned)input.backup_len);
        if (!out || !*out)
            out = "rondo.trace";
        if (rondo_trace_open(&trace, out) != 0) {
            fprintf(stderr, "rondo: trace: cannot write %s\n", out);
            exit(1);
        }
        fprintf(stderr, "rondo: trace: %u logic frames from %s, into %s\n", (unsigned)input.frames, path, out);
        {
            const char *engine = getenv("RONDO_TRACE_ENGINE_INPUT");

            if (engine && *engine && !(engine_input = fopen(engine, "w"))) {
                fprintf(stderr, "rondo: trace: cannot write %s\n", engine);
                exit(1);
            }
        }
        {
            const char *start = getenv("RONDO_TRACE_START"), *end = getenv("RONDO_TRACE_END");

            if (start && *start) {      /* from a keyframe (dev_keyframe.h): the trace's frames are the run's, from there */
                frame = (uint32_t)strtoul(start, NULL, 10);
                start_pending = true;
            }
            if (end && *end)
                end_frame = (uint32_t)strtoul(end, NULL, 10);
        }
        enabled = 1;
        tracing = true;
    }
    return enabled == 1;
}

/* The pad's bits (rondo_trace.h) as the controller buttons system/pad.c reads. */
static uint16_t buttons_of(uint16_t pad)
{
    uint16_t b = 0;

    if (pad & RONDO_PAD_I) b |= NPCE_CTL_EAST;
    if (pad & RONDO_PAD_II) b |= NPCE_CTL_SOUTH;
    if (pad & RONDO_PAD_SELECT) b |= NPCE_CTL_BACK;
    if (pad & RONDO_PAD_RUN) b |= NPCE_CTL_MENU;
    if (pad & RONDO_PAD_UP) b |= NPCE_CTL_UP;
    if (pad & RONDO_PAD_RIGHT) b |= NPCE_CTL_RIGHT;
    if (pad & RONDO_PAD_DOWN) b |= NPCE_CTL_DOWN;
    if (pad & RONDO_PAD_LEFT) b |= NPCE_CTL_LEFT;
    return b;
}

int dev_trace_save_read(void *data, uint32_t size)
{
    int n = save_len < 0 ? -1 : (save_len < (int)size ? save_len : (int)size);

    if (n > 0)
        memcpy(data, save_bytes, (size_t)n);
    return n;
}

int dev_trace_save_write(const void *data, uint32_t size)
{
    if (size > sizeof save_bytes) {
        fprintf(stderr, "rondo: trace: a save of %u bytes, past the run's %u\n", (unsigned)size, (unsigned)sizeof save_bytes);
        exit(1);
    }
    memcpy(save_bytes, data, size);
    save_len = (int)size;
    return 0;
}

const npce_input *dev_trace_input(const npce_input *engine)
{
    if (!dev_trace_enabled())
        return engine;
    if (start_pending) {                /* before the first frame's pad is read: the game as the keyframe has it */
        start_pending = false;
        dev_keyframe_apply(frame);
    }
    memset(&fed, 0, sizeof fed);
    fed.controller[0].on = 1;
    fed.controller[0].buttons = buttons_of(rondo_input_pad(&input, frame));
    if (engine_input && fed.controller[0].buttons != engine_buttons) {
        engine_buttons = fed.controller[0].buttons;
        fprintf(engine_input, "%llu controller=0,%X\n", (unsigned long long)npce_updates(), (unsigned)engine_buttons);
    }
    return &fed;
}

bool dev_trace_frame(uint32_t *out)
{
    if (!tracing)
        return false;
    *out = frame;
    return true;
}

void dev_trace_logic_begins(void)
{
    if (tracing && (rondo_input_pad(&input, frame) & RONDO_NO_DAMAGE))
        g.objects[PLAYER_SLOT].hit_taken = 0;
}

/* A number 0 to 99 as one packed decimal byte. */
static uint8_t bcd_byte(unsigned n)
{
    return (uint8_t)((n / 10u % 10u) << 4 | n % 10u);
}

/* The stage as the original's byte: its number (twice the level, plus 1 for the second route), bit 7 the secret, bit 6 a restart. */
static uint16_t stage_byte(StageId s)
{
    return (uint16_t)((s.level * 2u + (s.route_second ? 1u : 0u)) | (s.secret ? 0x80u : 0u) | (s.restart ? 0x40u : 0u));
}

/* A 16.8 place as the original's screen and pixel bytes. */
static uint16_t place(uint32_t p)
{
    return (uint16_t)(p >> 8);
}

static void values_of(uint16_t v[RT_COUNT])
{
    memset(v, 0, RT_COUNT * sizeof v[0]);
    v[RT_GAME_MODE] = g.game_mode;
    v[RT_SUB_STEP] = g.sub_step;
    v[RT_STAGE] = stage_byte(g.stage);
    v[RT_STAGE_REQUESTED] = stage_byte(g.stage_requested);
    v[RT_CHARACTER] = g.character;
    v[RT_FRAME_TICK] = g.frame_tick;
    for (unsigned i = 0; i < 4; i++)
        v[RT_RANDOM + i] = (uint8_t)(g.random >> (8u * i));
    for (unsigned i = 0; i < 3; i++)
        v[RT_SCORE + i] = bcd_byte(g.score / (i == 0 ? 1u : i == 1 ? 100u : 10000u) % 100u);
    v[RT_PLAYER_HEALTH] = g.player_health;
    v[RT_HEARTS] = bcd_byte(g.hearts);
    v[RT_STOCK] = bcd_byte(g.stock);
    v[RT_CONTINUES] = bcd_byte(g.continues % 100u);
    v[RT_CONTINUES + 1] = bcd_byte(g.continues / 100u);
    v[RT_CAMERA_MODE] = g.camera_mode;
    v[RT_SCROLL_X] = place(g.scroll_x[0]);
    v[RT_SCROLL_Y] = place(g.scroll_y[0]);
    v[RT_PLAYER_DYING] = g.dying;
    v[RT_PLAYER_INVINCIBLE] = g.invincible_timer;
    v[RT_PLAYER_ATTACK] = g.attack_kind;
    v[RT_BOSS_BAR] = g.hit_store_gate;
    /* RT_SOUND_COMMAND: the driver's channels are the audio thread's (audio/driver.c), not the game's at a frame's end: 0, and a
       departure (tests/rondo/runs/departures/native.csv) */
    for (unsigned s = 0; s < OBJECT_SLOTS; s++) {
        const Object *o = &g.objects[s];

        v[RT_OBJ_KIND + s] = o->kind;
        v[RT_OBJ_STATE + s] = o->state;
        v[RT_OBJ_SUBSTATE + s] = o->substate;
        v[RT_OBJ_X + s] = place(o->x);
        v[RT_OBJ_Y + s] = place(o->y);
        v[RT_OBJ_VX + s] = (uint16_t)o->vx;
        v[RT_OBJ_VY + s] = (uint16_t)o->vy;
        v[RT_OBJ_FACING_LEFT + s] = o->facing_left;
        v[RT_OBJ_FRAME + s] = o->frame;
        v[RT_OBJ_HEALTH + s] = o->health;
        v[RT_OBJ_HIT_STATUS + s] = o->hit_status;
    }
}

void dev_trace_logic_ends(void)
{
    static uint16_t values[RT_COUNT];

    if (!tracing)
        return;
    values_of(values);
    rondo_trace_frame(&trace, frame, rondo_input_pad(&input, frame), values);   /* the no-damage bit kept, as the original's trace has it */
    frame++;
    if (frame % FLUSH_EVERY == 0)
        fflush(trace.f);
    if (frame % REPORT_EVERY == 0)
        fprintf(stderr, "rondo: trace: logic frame %u of %u\n", (unsigned)frame, (unsigned)input.frames);
    if (frame >= input.frames || (end_frame != 0 && frame >= end_frame)) {
        rondo_trace_close(&trace);
        tracing = false;
        fprintf(stderr, "rondo: trace: the run's %u logic frames are traced\n", (unsigned)frame);
        if (engine_input) {
            fprintf(engine_input, "# the run's updates: %llu\n", (unsigned long long)npce_updates() + 1u);
            fclose(engine_input);
            engine_input = NULL;
        }
        npce_quit();
    }
}

static uint64_t now_ns(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static int fast = -1;                   /* RONDO_TRACE_FAST: 0 off, 1 as fast as it runs, else the game's updates in each of the engine's */
static uint64_t fast_from;
static int fast_done;

bool dev_trace_fast_start(void)
{
    if (fast < 0) {
        const char *v = getenv("RONDO_TRACE_FAST");
        long times = v ? strtol(v, NULL, 10) : 0;

        fast = !v || !dev_trace_enabled() ? 0 : times > 1 ? (int)times : times == 1 ? 0 : 1;
    }
    if (!fast || !tracing)
        return false;
    fast_from = now_ns();
    fast_done = 1;
    return true;
}

bool dev_trace_fast_more(void)
{
    if (!tracing)
        return false;
    if (fast > 1)
        return fast_done++ < fast;
    return now_ns() - fast_from < FAST_BUDGET_NS;
}
