/*
 * dev_log.c: the run's own log, a development aid (dev_log.h). What the game prints goes to
 * ~/Library/Logs/Rondo/rondo-<date>-<time>.log, unbuffered, and each update adds a line when the game mode or sub-mode changes
 * or the pad has a new press, numbered by the update. A watchdog thread looks every half second: when no update has finished
 * for two seconds it writes the last state it saw and has the system's `sample` tool write the stopped program's stacks to
 * <log>.sample, once each time the updates stop.
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "system/dev_log.h"
#include "system/state.h"

#define WATCH_STEP_US 500000u           /* the watchdog looks twice a second */
#define STALL_LOOKS 4u                  /* two seconds without an update is a stop */

static char log_path[1200];
static atomic_uint_fast32_t updates;    /* updates finished */
static atomic_uint_fast32_t last_mode;      /* the game mode of the last update */
static atomic_uint_fast32_t last_sub_mode;  /* its sub-mode */
static atomic_uint_fast32_t last_logic_at;  /* its logic place */
static atomic_uint_fast32_t last_wait_left; /* and the wait left */

static void *watchdog(void *unused)
{
    uint_fast32_t seen = 0;
    unsigned still = 0;
    bool reported = false;

    (void)unused;
    for (;;) {
        uint_fast32_t now = atomic_load(&updates);

        usleep(WATCH_STEP_US);
        if (now != seen || now == 0) {
            seen = now;
            still = 0;
            if (reported) {
                fprintf(stderr, "rondo: updates resumed at update %lu\n", (unsigned long)now);
                reported = false;
            }
            continue;
        }
        if (++still < STALL_LOOKS || reported)
            continue;
        reported = true;
        {
            char command[1400];

            fprintf(stderr, "rondo: STOPPED: no update has finished for 2 s; last update %lu: mode %02X sub-mode %02X, logic at %u, "
                    "wait left %u\n", (unsigned long)now, (unsigned)atomic_load(&last_mode), (unsigned)atomic_load(&last_sub_mode),
                    (unsigned)atomic_load(&last_logic_at), (unsigned)atomic_load(&last_wait_left));
            snprintf(command, sizeof command, "/usr/bin/sample %d 2 -file '%s.sample' >/dev/null 2>&1", (int)getpid(), log_path);
            if (system(command) == 0)
                fprintf(stderr, "rondo: the stopped program's stacks are in %s.sample\n", log_path);
            else
                fprintf(stderr, "rondo: sample of the stopped program failed\n");
        }
    }
    return NULL;
}

void dev_log_open(void)
{
    const char *home = getenv("HOME");
    char dir[1024], stamp[32];
    time_t now = time(NULL);
    struct tm local;
    pthread_t thread;

    if (home == NULL)
        return;
    snprintf(dir, sizeof dir, "%s/Library/Logs/Rondo", home);
    mkdir(dir, 0755);
    localtime_r(&now, &local);
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
    snprintf(log_path, sizeof log_path, "%s/rondo-%s.log", dir, stamp);
    if (getenv("RONDO_LOG_FILE") && *getenv("RONDO_LOG_FILE"))   /* a development aid: a run's log at a place of its own */
        snprintf(log_path, sizeof log_path, "%s", getenv("RONDO_LOG_FILE"));
    if (freopen(log_path, "w", stderr) == NULL)
        return;
    setvbuf(stderr, NULL, _IONBF, 0);
    dup2(fileno(stderr), fileno(stdout));
    setvbuf(stdout, NULL, _IONBF, 0);
    fprintf(stderr, "rondo: run started %s (built %s %s)\n", stamp, __DATE__, __TIME__);
    if (pthread_create(&thread, NULL, watchdog, NULL) == 0)
        pthread_detach(thread);
}

void dev_log_frame(unsigned logic_at, unsigned wait_left)
{
    static uint8_t mode = 0xFF, sub_mode = 0xFF;
    uint_fast32_t n = atomic_fetch_add(&updates, 1) + 1;

    if (g.game_mode != mode || g.game_sub_mode != sub_mode) {
        fprintf(stderr, "rondo: update %lu: mode %02X sub-mode %02X\n", (unsigned long)n, g.game_mode, g.game_sub_mode);
        mode = g.game_mode;
        sub_mode = g.game_sub_mode;
    }
    if (g.pad_pressed != 0)
        fprintf(stderr, "rondo: update %lu: pad press %02X (held %02X), mode %02X sub-mode %02X, logic at %u, wait left %u\n",
                (unsigned long)n, g.pad_pressed, g.pad_held, g.game_mode, g.game_sub_mode, logic_at, wait_left);
    atomic_store(&last_mode, g.game_mode);
    atomic_store(&last_sub_mode, g.game_sub_mode);
    atomic_store(&last_logic_at, logic_at);
    atomic_store(&last_wait_left, wait_left);
}
