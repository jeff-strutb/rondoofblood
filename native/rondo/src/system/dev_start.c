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
