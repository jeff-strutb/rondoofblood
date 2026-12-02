/*
 * stage2_c_misc.c: the rest of stage 2's slice C: the routines of the overlay's sectors 051E to 0520 that the record files
 * under other names (enemies_l6_stage04.c, enemies_l6_misc.c, stage02_objects_d.c): the piece that falls and clears
 * (FallAndClearBelow), the bubble emitter's timer and points (RandomTimer10, SpawnPointFromTables), the sinking object
 * (kind $2D) and the object that waits for a press (kind $3C).
 */
#include "audio/audio.h"
#include "data/stage2_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2_c.h"

#define SPAWN_FIRST 0x30u               /* FindFreeSlotFrom30: slots $30 to $3F */
#define SPAWN_END 0x40u
#define SPAWNED_KIND 0xAF               /* what the emitter starts */
#define PLAYER_SLOT 0u

#define TIMER(o) ((o)->work_d)          /* the emitter's and sinker's own byte (the record's f34b8) */
#define POINT(o) ((o)->work_e)          /* the emitter's point counter */

/*
 * @routine 051E:009 FallAndClearBelow051B
 * WHAT IT DOES: Falls by $28 a frame and clears the object on Y screen 1.
 * WAITS: no.
 */
void stage2_fall_and_clear_below(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned sum = o->vy_lo + 0x28u;

    o->vy_lo = (uint8_t)sum;
    o->vy_hi = (uint8_t)(o->vy_hi + (sum > 0xFFu));
    object_apply_velocity_y(slot);
    object_apply_velocity_x(slot);
    if (o->y_hi == 0x01)
        object_clear(slot);
}

/*
 * @routine 051E:109 RandomTimer10
 * WHAT IT DOES: Sets the object's timer to a random number from 0 to 15 plus 16.
 * WAITS: no.
 */
void stage2_random_timer10(unsigned slot)
{
    TIMER(&g.objects[slot]) = (uint8_t)((next_random(g.random) & 0x0Fu) + 0x10u);
}

/*
 * @routine 051E:115 SpawnPointFromTables
 * WHAT IT DOES: Counts the timer down; at zero it gives itself a new timer, finds a free slot from $30 and there starts a kind
 * $AF object with this object's start argument, placed from the stage's points by that argument and the low three bits of
 * the point counter (four bytes a point: X low, X high, Y low, Y high; the X and Y low plus a random 0 to 7), and the
 * counter's low two bits; then counts the point counter up.
 * WAITS: no.
 */
void stage2_spawn_point_from_tables(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *spawned;
    int found;
    uint8_t index;

    if (--TIMER(o) != 0)
        return;
    stage2_random_timer10(slot);
    found = object_find_free(SPAWN_FIRST, SPAWN_END);
    if (found < 0)
        return;
    spawned = &g.objects[found];
    spawned->kind = SPAWNED_KIND;
    spawned->start_arg = o->start_arg;
    index = (uint8_t)(((POINT(o) & 0x07u) << 2) + stage2_spawn_row(o->start_arg));
    spawned->x_lo = stage2_spawn_place(index, 0);
    spawned->x_hi = stage2_spawn_place(index, 1);
    spawned->y_lo = stage2_spawn_place(index, 2);
    spawned->y_hi = stage2_spawn_place(index, 3);
    spawned->x_lo = (uint8_t)((next_random(g.random) & 0x07u) + spawned->x_lo);
    spawned->y_lo = (uint8_t)((next_random(g.random) & 0x07u) + spawned->y_lo);
    POINT(spawned) = (uint8_t)(POINT(o) & 0x03u);
    POINT(o)++;
}

/*
 * @routine 051E:090 LoadThenSinkAlongList
 * WHAT IT DOES: In state 0 loads the object's record, sets its sprite flip to $80, keeps its Y low in its timer and gives its
 * animation step a random $00 to $0F. Each frame it adds $FE80 to its Y position (fraction and low byte) and steps its
 * animation list; when the list ends it puts its Y low back from the timer.
 * WAITS: no.
 */
void stage2_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned sum;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        TIMER(o) = o->y_lo;
        o->anim_step = (uint8_t)(next_random(g.random) & 0x0Fu);
    }
    sum = o->y_frac + 0x80u;
    o->y_frac = (uint8_t)sum;
    o->y_lo = (uint8_t)(o->y_lo + 0xFEu + (sum > 0xFFu));
    if (object_step_frames(slot, stage2_sink_list()) == FRAME_LIST_ENDED)
        o->y_lo = TIMER(o);
}

/*
 * @routine 051F:454 WaitForPressThenAnimate
 * WHAT IT DOES: In state 0 loads the object's record and sets sprite set 6. Later, in substate 0, it waits until the player is at
 * Y low $AA and X low $CC to $D3 and the pad's new presses have bit 4; then it moves to the next substate, clears its
 * animation step and timer and takes the player's X low and Y low plus $D8 as its place. In another substate it sets the
 * player's work_e to $C0 and work_f to $10 and steps its animation list; sound $3B when a frame changes; when the list ends
 * it clears its substate and frame and the player's work_e.
 * WAITS: no.
 */
void stage2_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];
    FrameStep step;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
        return;
    }
    if (o->substate == 0) {
        if (player->y_lo != 0xAA || player->x_lo >= 0xD4 || player->x_lo < 0xCC || (g.pad_pressed & 0x10u) == 0)
            return;
        o->substate++;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->x_lo = player->x_lo;
        o->y_lo = (uint8_t)(player->y_lo + 0xD8u);
        return;
    }
    player->work_e = 0xC0;
    player->work_f = 0x10;
    step = object_step_frames(slot, stage2_wait_list());
    if (step == FRAME_LIST_ENDED) {
        o->substate = 0;
        o->frame = 0;
        player->work_e = 0;
        return;
    }
    if (step == FRAME_CHANGED)
        sound_play(0x3B);
}
