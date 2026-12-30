/*
 * dev_start.c: the development start (dev_start.h). Not part of the game: off unless RONDO_START_STAGE is in the environment.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "system/dev_stage.h"
#include "system/dev_start.h"
#include "object/object.h"
#include "system/layers.h"
#include "system/mode.h"
#include "system/stage.h"
#include "system/state.h"
#include "world/world.h"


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

    g.save_slot = (SaveSlotChoice){ false, 0 };      /* no slot (the menu's leave step does not write the backup) */
    g.character = (uint8_t)(character == 1 ? 1 : 0);
    g.stage = dev_stage_from_number((unsigned)stage & 0xBFu);      /* the environment gives the original's number */
    g.stage.restart = true;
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

/* RONDO_START_RANDOM="RANDOM,TICK": the 32-bit random state and the frame tick the original held as its first frame in the stage
   mode began (its stage start clears neither while the game is not running), given to the port as its first frame in that mode
   begins, before the frame's step, so a lockstep run's objects take the same random numbers from their set-up on. */
void dev_start_random(void)
{
    static bool taken;
    const char *text = getenv("RONDO_START_RANDOM");
    long random;
    unsigned tick;

    if (taken || !dev_start_enabled() || !text)
        return;
    taken = true;
    if (sscanf(text, "%li,%u", &random, &tick) != 2)
        return;
    g.random = (uint32_t)random;
    g.frame_tick = (uint8_t)tick;
    fprintf(stderr, "rondo: development start's random state %08X, frame tick %u\n", (unsigned)g.random, tick);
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

bool dev_original_rooms(void)
{
    return getenv("RONDO_DEV_ORIGINAL") != NULL;
}

bool dev_original_colours(void)
{
    return getenv("RONDO_DEV_COLOURS") != NULL;
}

static uint32_t walked;                 /* the update dev_walk saw last */

bool dev_camera_put(int *x, int *y)
{
    unsigned at = 0;

    return getenv("RONDO_DEV_CAMERA") && sscanf(getenv("RONDO_DEV_CAMERA"), "%u,%d,%d", &at, x, y) == 3 && at == walked;
}

#define DEV_BEAT_UPDATES 30u
#define DEV_FULL_HEALTH 0x5C            /* below the full gauge: he is healed by it, never set above what a start gives */

void dev_walk(uint32_t update)
{
    const Object *o = the_player();

    walked = update;
    if (getenv("RONDO_DEV_SAFE") && g.game_mode == MODE_STAGE && g.game_sub_mode == 1 && g.player_health != 0)
        g.player_health = DEV_FULL_HEALTH;
    if (getenv("RONDO_DEV_SAFE") && g.game_mode == MODE_STAGE && g.game_sub_mode == 1)
        the_player()->anim_timer = 2;                    /* the frames after a hit in which nothing hits him */
    for (const char *put = getenv("RONDO_DEV_PUT"); put != NULL; put = strchr(put, ' ') ? strchr(put, ' ') + 1 : NULL) {
        unsigned at = 0;
        int x = 0, y = 0;

        if (sscanf(put, "%u,%d,%d", &at, &x, &y) == 3 && at == update) {
            object_set_px_x(the_player(), (uint16_t)x);
            object_set_px_y(the_player(), (uint16_t)y);
        }
    }
    if (getenv("RONDO_DEV_BEAT") && update - (uint32_t)strtoul(getenv("RONDO_DEV_BEAT"), NULL, 10) < DEV_BEAT_UPDATES)
        for (unsigned i = OBJECT_FIRST_ENEMY; i < OBJECT_FIRST_ENEMY + 0x10u; i++)
            if (g.objects[i].kind != 0) {
                g.objects[i].health = 0;
                g.objects[i].hit_taken = 5;     /* the least that harms */
            }
    if (getenv("RONDO_DEV_BROKEN") && g.game_mode == MODE_STAGE && g.game_sub_mode == 5)
        g.pieces_broken = (uint8_t)strtoul(getenv("RONDO_DEV_BROKEN"), NULL, 16);
    if (getenv("RONDO_DEV_OBJECTS") && update == strtoul(getenv("RONDO_DEV_OBJECTS"), NULL, 10))
        for (unsigned i = 0; i < OBJECT_SLOTS; i++)
            if (g.objects[i].kind != 0)
                fprintf(stderr, "object %02X kind %02X arg %02X state %u place %d,%d frame %02X hit %02X box %u\n", i, g.objects[i].kind,
                        g.objects[i].start_arg, g.objects[i].state, (int16_t)object_px_x(&g.objects[i]), (int16_t)object_px_y(&g.objects[i]),
                        (unsigned)g.objects[i].frame, g.objects[i].hit_taken, g.objects[i].hitbox_on);
    if (getenv("RONDO_DEV_WHERE"))
        fprintf(stderr, "where %u mode %u/%u section %u entry %u camera %d,%d player %d,%d state %u health %u stage %u%u\n", update, g.game_mode, g.game_sub_mode,
                g.section_index, g.section_entry, (int)scroll_level_x(0), (int)scroll_level_y(0), (int16_t)object_px_x(o),
                (int16_t)object_px_y(o), o->state, g.player_health, g.stage.level, g.stage.secret);
}

bool dev_cast_wanted(void)
{
    return getenv("RONDO_DEV_CAST") != NULL;
}

void dev_cast(unsigned room, int x, int y)
{
    for (unsigned i = OBJECT_FIRST_ENEMY; i < OBJECT_SLOTS; i++) {
        const Object *o = &g.objects[i];

        if (o->kind != 0)
            fprintf(stderr, "cast %u room %u slot %02X kind %02X event %02X state %u/%u at %d,%d screen %d,%d frame %02X met %u box %u health %u in %u\n", walked,
                    room, i, o->kind, o->event_id, o->state, o->substate, x + (int16_t)object_px_x(o), y + (int16_t)object_px_y(o),
                    (int16_t)object_px_x(o), (int16_t)object_px_y(o), (unsigned)o->frame, o->met, o->hitbox_on, o->health,
                    world_ground(scroll_level_x(0) + (int16_t)object_px_x(o), scroll_level_y(0) + (int16_t)object_px_y(o)));
    }
}
