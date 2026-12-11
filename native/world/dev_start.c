/* dev_start.c: the development start, here also how a helper asks for a room (system/world.h) */
#include <stdio.h>
#include <stdlib.h>
#include "system/dev_stage.h"
#include "system/dev_start.h"
#include "system/stage.h"
#include "system/state.h"
#include "system/world.h"
static int read_number(const char *name, int fallback)
{
    const char *t = getenv(name);
    return t && *t ? (int)strtol(t, NULL, 0) : fallback;
}
bool dev_start_enabled(void) { return world_worker || read_number("RONDO_START_STAGE", -1) >= 0; }
void dev_start_apply(void)
{
    g.save_slot = (SaveSlotChoice){ false, 0 };
    g.character = !world_worker && read_number("RONDO_START_CHARACTER", 0) == 1;
    g.stage = dev_stage_from_number((unsigned)(world_worker ? world_job.stage : read_number("RONDO_START_STAGE", 0)) & 0xBFu);
    g.stage.restart = true;
    g.mode_events = 0;
}
bool dev_start_take(void)
{
    static bool taken;
    if (world_worker) { bool p = world_job.pending; world_job.pending = 0; return p; }
    if (taken || !dev_start_enabled()) return false;
    taken = true;
    return true;
}
void dev_start_section(void)
{
    static bool taken;
    if (world_worker) {
        if (world_job.pending_section) { g.section_index = (uint8_t)world_job.section; g.section_entry = (uint8_t)world_job.entry; }
        world_job.pending_section = 0;
        return;
    }
    if (taken || !dev_start_enabled()) return;
    taken = true;
    if (read_number("RONDO_START_SECTION", -1) < 0 || read_number("RONDO_START_ENTRY", -1) < 0) return;
    g.section_index = (uint8_t)read_number("RONDO_START_SECTION", 0);
    g.section_entry = (uint8_t)read_number("RONDO_START_ENTRY", 0);
}
void dev_start_random(void) {}
void dev_sub_step(uint32_t update) { (void)update; }
