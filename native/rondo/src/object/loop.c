/*
 * loop.c: the loop that runs every object once a frame (src/rondo/object/object_loop.c). The record holds seventeen copies
 * of it, one in each stage overlay, with the same bytes; they are this one function, given the overlay's tables and the
 * overlay's dispatch by kind (INVENTORY.md section 3, merges.csv).
 */
#include <stdio.h>

#include "data/object_tables.h"
#include "object/object.h"
#include "object/stage10_g4.h"
#include "system/channels.h"
#include "system/dev_state.h"

#define PACE_RUNS_WHEN_HURT 0x04u       /* pace bit 2: the object runs on the frames its hurt timer counts down */
#define FLAG_STAYS_PUT 0x01u            /* loop_flags bit 0: no scroll */
#define FLAG_NOT_CLEARED_FAR_OFF 0x02u  /* bit 1 */
#define FLAG_HELD_OUTSIDE_WINDOW 0x04u  /* bit 2 */
#define CUE_COUNT 10u                   /* the cue table's scripts */
#define SLOW_NONE 0u
#define SLOW_WAVE 3u                    /* the time-slowing mode that runs the objects on every fourth frame */

/* One axis of the scroll: the object's 16-bit pixel takes off the scroll speed's sign-extended word; the fraction stays. */
static void scroll_axis(uint32_t *position, uint8_t speed)
{
    int16_t step = (int8_t)speed;               /* sign-extended */
    uint16_t pixel = (uint16_t)((uint16_t)(*position >> 8) - step);

    *position = (uint32_t)pixel * 256u + *position % 256u;      /* the pixel replaced, the fraction kept */
}

/* The far-off-screen test of one axis: the pixel is outside the first 256 and its low byte is on the far side of the half. */
static bool past_edge(uint32_t position)
{
    uint8_t high = (uint8_t)(position >> 16), low = (uint8_t)(position >> 8);

    if (high == 0)
        return false;
    return (high & 0x80) ? low < 0x80 : low >= 0x80;
}

/* An object with loop_flags bit 2 runs only on the first screen or just before or beyond it: pixel X under $140 (the first
   screen, or $100 to $13F), or from $FFC0 (the 64 before it). */
static bool in_hold_window(const Object *o)
{
    uint16_t x = object_px_x(o);

    return x < 0x140 || x >= 0xFFC0;
}

/* Whether the player's time-slowing mode skips this object on this frame (the skip tables are the overlay's). */
static bool slowed_this_frame(const Object *o, ObjectOverlay overlay)
{
    unsigned mode = g.time_slow_mode;
    uint8_t row, index;

    if (mode == SLOW_NONE)
        return false;
    if (mode == SLOW_WAVE)
        return (g.wave_counter & 0x03) != 0;
    row = (uint8_t)(o->pace & (mode == 2 ? 0x60 : 0x18));
    if (mode == 2)
        row >>= 2;
    index = (uint8_t)((g.wave_counter & 0x07) + row);
    return loop_slow_skip(overlay, mode == 2 ? 2 : 1, index) != 0;
}

/*
 * @routine 0259:000 RunObjects
 * @routine 07D9:000 RunObjects07D9
 * @routine 0889:000 RunObjects0889
 * (and the copies at 0A99, 0B49, 0CA9, 0D59, 0E09, 0EB9, 0F69, 1019, 10C9, 1179, 12D9, 13F9, 1619, 16C9 and 18D9)
 * WHAT IT DOES: Runs every object slot from $10 to $57 once. For each slot with a kind and a state: unless its flags bit 0
 * says it stays put, it moves by the scroll speeds (the entry its scroll band picks); an object whose flags bit 1 is clear
 * and which is far off the first screen is cleared; the hit handler runs (ObjectHit); an object whose flags bit 2 is set
 * is held while it is outside the window; one with a hurt timer counts it down; the player's time-slowing mode may skip the
 * object on some frames by the overlay's skip table; the rest dispatch by kind (the overlay's dispatch). A slot with no
 * state dispatches at once. At the end, every fourth wave tick it starts the next script of the overlay's cue table.
 * WAITS: no.
 */
void objects_run_with(const ObjectStage *stage)
{
    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END; slot++) {
        Object *o = &g.objects[slot];

        if (o->kind == 0)
            continue;
        if (o->state != 0) {
            /* the speed tables are eight entries; a band past them would read the next table in the original (not verified that any is set) */
            uint8_t band = o->scroll_band & OBJ_SCROLL_BAND_MASK;

            if ((o->loop_flags & FLAG_STAYS_PUT) == 0) {
                scroll_axis(&o->x, g.speed_x[band % SCROLL_ENTRIES]);
                scroll_axis(&o->y, g.speed_y[band % SCROLL_ENTRIES]);
            }
            if ((o->loop_flags & FLAG_NOT_CLEARED_FAR_OFF) == 0
                && (past_edge(o->x) || past_edge(o->y))) {
                object_clear(slot);
                continue;
            }
            object_hit(slot, stage->overlay);
            if ((o->loop_flags & FLAG_HELD_OUTSIDE_WINDOW) != 0 && !in_hold_window(o))
                continue;
            if (o->hurt_timer != 0) {
                o->hurt_timer--;
                if ((o->pace & PACE_RUNS_WHEN_HURT) == 0)
                    continue;
            }
            if (slowed_this_frame(o, stage->overlay))
                continue;
        }
        stage->dispatch(slot);
    }
    if ((g.wave_counter & 0x03) == 0) {
        script_slot_start(0, 4, loop_cue_script(stage->overlay, g.object_cue_index));
        g.object_cue_index++;
        if (g.object_cue_index >= CUE_COUNT)
            g.object_cue_index = 0;
    }
}

static const ObjectStage *current_stage;
STATE_KEEP_POINTER(current_stage);

void objects_stage_set(const ObjectStage *stage)
{
    if (stage)
        object_tables_overlay(stage->overlay);
    current_stage = stage;
}

/* @routine 0259:000 RunObjects: one frame of the objects of the stage chosen by objects_stage_set. */
WaitRun objects_run(void)
{
    if (current_stage)
        objects_run_with(current_stage);
    return WAIT_DONE;
}

/*
 * The stage's objects, chosen when its scenes are loaded (the stage start calls this once): stage 1 (index 0, not secret) has
 * its overlay converted; the secret routes of zStages 2 to 10, 12 and 14 each have their own overlay; other stages have none yet, and say so once.
 */
void objects_stage_bind(unsigned stage, bool secret)
{
    if (stage == 0) {                   /* both routes of stage 0 load the same scenes (16 and 18): the overlay at sector 0259 */
        objects_stage_set(&stage1_objects);
        return;
    }
    if (stage == 6 && !secret) {
        objects_stage_set(&stage6_objects);
        return;
    }
    if (stage == 7 && !secret) {
        objects_stage_set(&stage7_objects);
        return;
    }
    if (stage == 8 && !secret) {
        objects_stage_set(&stage8_objects);
        return;
    }
    if (stage == 9 && !secret) {
        objects_stage_set(&stage9_objects);
        return;
    }
    if (stage == 10 && !secret) {
        stage10_trail_clear();
        objects_stage_set(&stage10_objects);
        return;
    }
    if (stage == 11 && !secret) {
        objects_stage_set(&stage11_objects);
        return;
    }
    if (stage == 12 && !secret) {
        objects_stage_set(&stage12_objects);
        return;
    }
    if (stage == 14 && !secret) {
        objects_stage_set(&stage14_objects);
        return;
    }
    if (stage == 16 && !secret) {
        objects_stage_set(&stage16_objects);
        return;
    }
    if (stage == 4 && !secret) {
        objects_stage_set(&stage4_objects);
        return;
    }
    if (stage == 5 && !secret) {
        objects_stage_set(&stage5_objects);
        return;
    }
    if (stage == 2 && !secret) {
        objects_stage_set(&stage2_objects);
        return;
    }
    if (secret) {
        static const struct { unsigned stage; const ObjectStage *objects; } secrets[] = {
            { 2, &stage2s_objects },
            { 3, &stage3s_objects },
            { 4, &stage4s_objects },
            { 5, &stage5s_objects },
            { 6, &stage6s_objects },
            { 7, &stage7s_objects },
            { 8, &stage8s_objects },
            { 9, &stage9s_objects },
            { 10, &stage10s_objects },
            { 12, &stage12s_objects },
            { 14, &stage14s_objects },
        };

        for (unsigned i = 0; i < sizeof secrets / sizeof secrets[0]; i++) {
            if (secrets[i].stage == stage) {
                objects_stage_set(secrets[i].objects);
                return;
            }
        }
    }
    objects_stage_set(0);
    fprintf(stderr, "rondo: the objects of stage %u%s are not converted yet\n", stage, secret ? " (secret)" : "");
}
