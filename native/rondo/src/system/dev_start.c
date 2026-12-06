/*
 * dev_start.c: the development start (dev_start.h). Not part of the game: off unless RONDO_START_STAGE is in the environment.
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/dev_start.h"
#include "system/stage.h"
#include "system/state.h"

#define NO_SAVE_SLOT 0x80               /* g.save_slot: negative, no slot (the menu's leave step does not write the backup) */

static int read_number(const char *name, int fallback)
{
    const char *text = getenv(name);
    char *end;
    long value;

    if (!text || !*text)
        return fallback;
    value = strtol(text, &end, 0);
    return *end == 0 ? (int)value : fallback;
}

bool dev_start_enabled(void)
{
    static int enabled = -1;

    if (enabled < 0)
        enabled = read_number("RONDO_START_STAGE", -1) >= 0;
    return enabled != 0;
}

void dev_start_apply(void)
{
    int stage = read_number("RONDO_START_STAGE", 0);
    int character = read_number("RONDO_START_CHARACTER", 0);

    g.save_slot = NO_SAVE_SLOT;
    g.character = (uint8_t)(character == 1 ? 1 : 0);
    g.stage = (uint8_t)(STAGE_RESTART_BIT | (stage & 0xBF));
    g.mode_events = 0;
}

bool dev_start_take(void)
{
    static bool taken;

    if (taken || !dev_start_enabled())
        return false;
    taken = true;
    return true;
}

void dev_start_section(void)
{
    static bool taken;
    int section, entry;

    if (taken || !dev_start_enabled())
        return;
    taken = true;
    section = read_number("RONDO_START_SECTION", -1);
    entry = read_number("RONDO_START_ENTRY", -1);
    if (section < 0 || entry < 0 || (section == 0 && entry == 0))
        return;
    g.section_index = (uint8_t)section;
    g.section_entry = (uint8_t)entry;
    fprintf(stderr, "rondo: development start at section %d, entry %02X\n", section, g.section_entry);
}

/* RONDO_START_RANDOM="R0,R1,R2,R3,TICK": the random bytes and the frame tick the original held as its first frame in the stage
   mode began (its stage start clears neither while the game is not running), given to the port as its first frame in that mode
   begins, before the frame's step, so a lockstep run's objects take the same random numbers from their set-up on. */
void dev_start_random(void)
{
    static bool taken;
    const char *text = getenv("RONDO_START_RANDOM");
    unsigned v[5];

    if (taken || !dev_start_enabled() || !text)
        return;
    taken = true;
    if (sscanf(text, "%u,%u,%u,%u,%u", &v[0], &v[1], &v[2], &v[3], &v[4]) != 5)
        return;
    g.random = (uint8_t)v[0] | (uint32_t)(uint8_t)v[1] << 8 | (uint32_t)(uint8_t)v[2] << 16 | (uint32_t)(uint8_t)v[3] << 24;
    g.frame_tick = (uint8_t)v[4];
    fprintf(stderr, "rondo: development start's random bytes %u %u %u %u, frame tick %u\n", v[0], v[1], v[2], v[3], v[4]);
}

/* RONDO_DEV_SUB_STEP="UPDATE,STEP": the sub-mode's step g.sub_step set to STEP as update UPDATE begins, the request a stage's objects
   make (the orb asks for 6, the tally); for a lockstep run that asks both games for the same step at the same frame. */
void dev_sub_step(uint32_t update)
{
    static int read;
    static unsigned at, step;
    const char *text;

    if (!read) {
        read = 1;
        text = getenv("RONDO_DEV_SUB_STEP");
        if (!text || sscanf(text, "%u,%u", &at, &step) != 2)
            at = 0;
    }
    if (at != 0 && update == at) {
        g.sub_step = (uint8_t)step;
        fprintf(stderr, "rondo: development sub-step %u at update %u\n", step, at);
    }
}
