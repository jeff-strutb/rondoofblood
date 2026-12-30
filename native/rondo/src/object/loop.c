/*
 * loop.c: the loop that runs every object once a frame (src/rondo/object/object_loop.c). The record holds seventeen copies
 * of it, one in each stage overlay, with the same bytes; they are this one function, given the overlay's tables and the
 * overlay's dispatch by kind (INVENTORY.md section 3, merges.csv).
 */

#include "data/object_data.h"
#include "data/object_tables.h"
#include "object/object.h"
#include "object/residents.h"
#include "object/stage10_g4.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/progress.h"
#include "video/view.h"
#include "world/place.h"

#define PACE_RUNS_WHEN_HURT 0x04u       /* pace bit 2: the object runs on the frames its hurt timer counts down */
#define FLAG_STAYS_PUT 0x01u            /* loop_flags bit 0: no scroll */
#define FLAG_NOT_CLEARED_FAR_OFF 0x02u  /* bit 1 */
#define FLAG_HELD_OUTSIDE_WINDOW 0x04u  /* bit 2 */
#define SLOW_NONE 0u
#define SLOW_WAVE 3u                    /* the time-slowing mode that runs the objects on every fourth frame */

/* One axis of the scroll: the object's 16.8 position takes off the scroll speed's sign-extended pixels; the fraction stays and the
   pixel wraps in its 16 bits. */
static void scroll_axis(uint32_t *position, int8_t speed)
{
    int16_t step = speed;                       /* sign-extended */

    *position = (*position - (uint32_t)((int32_t)step * 256)) & OBJ_POS_MASK;
}

/* The far-off-screen test of one axis: the pixel is outside the first 256 and its low byte is on the far side of the half. */
/* Along a level in a picture that may be wider: as far past where objects come in as the original's 128 dots are past its 64. */
static bool past_side(const Object *o)
{
    int x = object_px_x_signed(o);

    return x < -(view_reach() + VIEW_REACH) || x >= VIEW_SCREEN_WIDTH + view_reach() + VIEW_REACH;
}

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
    int x = object_px_x_signed(o);

    return x >= -view_reach() && x < VIEW_SCREEN_WIDTH + view_reach();
}

/* Whether the player's time-slowing mode skips this object on this frame (the skip tables are the overlay's). */
static bool slowed_this_frame(const Object *o, ObjectTablesStage stage)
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
    return loop_slow_skip(stage, mode == 2 ? 2 : 1, index) != 0;
}

/*
 * @routine 0259:000 RunObjects
 * @routine 07D9:000 RunObjects07D9
 * @routine 0889:000 RunObjects0889
 * @routine 0A99:000 RunObjects0A99
 * @routine 0B49:000 RunObjects0B49
 * @routine 0CA9:000 RunObjects0CA9
 * @routine 0D59:000 RunObjects0D59
 * @routine 0E09:000 RunObjects0E09
 * @routine 0EB9:000 RunObjects0EB9
 * @routine 0F69:000 RunObjects0F69
 * @routine 1019:000 RunObjects1019
 * @routine 10C9:000 RunObjects10C9
 * @routine 1179:000 RunObjects1179
 * @routine 12D9:000 RunObjects12D9
 * @routine 13F9:000 RunObjects13F9
 * @routine 1619:000 RunObjects1619
 * @routine 16C9:000 RunObjects16C9
 * @routine 18D9:000 RunObjects18D9
 * WHAT IT DOES: Runs every object slot from $10 to $57 once. For each slot with a kind and a state: unless its flags bit 0
 * says it stays put, it moves by the scroll speeds (the entry its scroll band picks); an object whose flags bit 1 is clear
 * and which is far off the first screen is cleared; the hit handler runs (ObjectHit); an object whose flags bit 2 is set
 * is held while it is outside the window; one with a hurt timer counts it down; the player's time-slowing mode may skip the
 * object on some frames by the overlay's skip table; the rest dispatch by kind (the overlay's dispatch). A slot with no
 * state dispatches at once. At the end, every fourth wave tick it starts the next script of the overlay's cue table.
 * WAITS: no.
 */
/* The place the loop's turn goes back to this frame, set by the chain bridge's rule (objects_run_again_from); -1 none. */
static int run_again_from = -1;
static int running_kind = -1;           /* not the game's state: set only while a slot's turn runs */

int objects_running_kind(void)
{
    return running_kind;
}

void objects_run_again_from(unsigned first)
{
    run_again_from = (int)first;
}

void objects_run_with(const ObjectStage *stage)
{
    int outer_kind = running_kind;

    run_again_from = -1;
    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END; slot++) {
        Object *o = &g.objects[slot];
        bool stays;

        if (o->kind == 0)
            continue;
        if (o->state != 0) {
            /* the bands that are set are 0 to 7: the stream records' flags (gen/object_*_data.c) hold 0 to 7 with bit 7, and every
               store to scroll_band in src/ writes a constant of 0 to 7 (bit 7 kept) or keeps the stream's bits */
            uint8_t band = o->scroll_band & OBJ_SCROLL_BAND_MASK;

            band = (uint8_t)fault_index("objects_run_with", "scroll band", band, SCROLL_ENTRIES);

            if ((o->loop_flags & FLAG_STAYS_PUT) == 0) {
                scroll_axis(&o->x, g.speed_x[band]);
                scroll_axis(&o->y, g.speed_y[band]);
            }
            stays = resident_stays(o, stage->tables);
            if ((o->loop_flags & FLAG_NOT_CLEARED_FAR_OFF) == 0
                && ((!stays && (view_reach() == VIEW_REACH ? past_edge(o->x) : past_side(o))) || past_edge(o->y))) {
                if (stays)
                    (void)record_object_event(slot);    /* it fell out of the level: it does not stand at its place again */
                object_clear(slot);
                continue;
            }
            object_hit(slot, stage->tables);
            if (stays && resident_rests(o))
                continue;
            if ((o->loop_flags & FLAG_HELD_OUTSIDE_WINDOW) != 0 && !in_hold_window(o))
                continue;
            if (o->hurt_timer != 0) {
                o->hurt_timer--;
                if ((o->pace & PACE_RUNS_WHEN_HURT) == 0)
                    continue;
            }
            if (slowed_this_frame(o, stage->tables))
                continue;
        }
        running_kind = o->kind;
        stage->dispatch(slot);
        running_kind = -1;
        if (run_again_from >= 0) {
            slot = (unsigned)run_again_from - 1u;     /* the loop goes on with that place next */
            run_again_from = -1;
        }
    }
    running_kind = outer_kind;
    if ((g.wave_counter & 0x03) == 0) {
        script_slot_start(0, 4, loop_cue_script(stage->tables, g.object_cue_index));
        g.object_cue_index++;
        if (g.object_cue_index >= OBJECT_CUES)
            g.object_cue_index = 0;
    }
}

static const ObjectStage *current_stage;
STATE_KEEP_POINTER(current_stage);

void objects_stage_set(const ObjectStage *stage)
{
    if (stage)
        object_tables_select(stage->tables);
    current_stage = stage;
}

/* @routine 0259:000 RunObjects: one frame of the objects of the stage chosen by objects_stage_set. */
WaitRun objects_run(void)
{
    if (current_stage)
        objects_run_with(current_stage);
    return WAIT_DONE;
}

/* The stages that have objects, by their key: exactly the stages the stage tables give scenes (gen/disc_data.c stages: scene 0 marks one
   that is no stage), the first stage's secret version alike. */
static const struct {
    StageId stage;
    const ObjectStage *objects;
    void (*prepare)(void);
} stage_objects[] = {
    { STAGE_ID_INIT(0, false, false, false), &stage1_objects, 0 },
    { STAGE_ID_INIT(0, false, true, false), &stage1_objects, 0 },
    { STAGE_ID_INIT(1, false, false, false), &stage2_objects, 0 },
    { STAGE_ID_INIT(2, false, false, false), &stage4_objects, 0 },
    { STAGE_ID_INIT(2, true, false, false), &stage5_objects, 0 },
    { STAGE_ID_INIT(3, false, false, false), &stage6_objects, 0 },
    { STAGE_ID_INIT(3, true, false, false), &stage7_objects, 0 },
    { STAGE_ID_INIT(4, false, false, false), &stage8_objects, 0 },
    { STAGE_ID_INIT(4, true, false, false), &stage9_objects, 0 },
    { STAGE_ID_INIT(5, false, false, false), &stage10_objects, stage10_trail_clear },
    { STAGE_ID_INIT(5, true, false, false), &stage11_objects, 0 },
    { STAGE_ID_INIT(6, false, false, false), &stage12_objects, 0 },
    { STAGE_ID_INIT(7, false, false, false), &stage14_objects, 0 },
    { STAGE_ID_INIT(8, false, false, false), &stage16_objects, 0 },
    { STAGE_ID_INIT(1, false, true, false), &stage2s_objects, 0 },
    { STAGE_ID_INIT(1, true, true, false), &stage3s_objects, 0 },
    { STAGE_ID_INIT(2, false, true, false), &stage4s_objects, 0 },
    { STAGE_ID_INIT(2, true, true, false), &stage5s_objects, 0 },
    { STAGE_ID_INIT(3, false, true, false), &stage6s_objects, 0 },
    { STAGE_ID_INIT(3, true, true, false), &stage7s_objects, 0 },
    { STAGE_ID_INIT(4, false, true, false), &stage8s_objects, 0 },
    { STAGE_ID_INIT(4, true, true, false), &stage9s_objects, 0 },
    { STAGE_ID_INIT(5, false, true, false), &stage10s_objects, 0 },
    { STAGE_ID_INIT(6, false, true, false), &stage12s_objects, 0 },
    { STAGE_ID_INIT(7, false, true, false), &stage14s_objects, 0 },
};

/* The stage's objects, chosen when its scenes are loaded (the stage start calls this once). */
void objects_stage_bind(StageId stage)
{
    for (unsigned i = 0; i < sizeof stage_objects / sizeof stage_objects[0]; i++) {
        if (stage_same_route(stage_objects[i].stage, stage)) {
            if (stage_objects[i].prepare)
                stage_objects[i].prepare();
            objects_stage_set(stage_objects[i].objects);
            return;
        }
    }
    /* a stage with no objects: the first record's */
    fault("objects_stage_bind", "level with no objects", (unsigned)stage.level, (unsigned)(sizeof stage_objects / sizeof stage_objects[0]));
    if (stage_objects[0].prepare)
        stage_objects[0].prepare();
    objects_stage_set(stage_objects[0].objects);
}

/* What of this is a room's own (world/place.h). */
void loop_place_parts(void)
{
    place_part(&current_stage, sizeof current_stage);
}
