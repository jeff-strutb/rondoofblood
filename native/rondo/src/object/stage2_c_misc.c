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
#include "object/stage2.h"
#include "object/stage2_c.h"

#define SPAWN_FIRST 0x30u               /* FindFreeSlotFrom30: slots $30 to $3F */
#define SPAWN_END 0x40u
#define SPAWNED_KIND 0xAF               /* what the emitter starts */

/* The emitter's and the sinker's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    uint8_t point;                      /* the emitter's point counter */
} Stage2Emitter;
OBJECT_OWN_FITS(Stage2Emitter);
#define TIMER(o) (OBJECT_OWN(Stage2Emitter, o)->timer)
#define POINT(o) (OBJECT_OWN(Stage2Emitter, o)->point)

/*
 * @routine 051E:009 FallAndClearBelow051B
 * WHAT IT DOES: Falls by $28 a frame and clears the object on Y screen 1.
 * WAITS: no.
 */
void stage2_fall_and_clear_below(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vy = (int16_t)(o->vy + 0x28);
    object_apply_velocity_y(slot);
    object_apply_velocity_x(slot);
    if (object_y_screen(o) == 0x01)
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
    object_set_px_x(spawned, (uint16_t)(stage2_spawn_place(index, 0) | stage2_spawn_place(index, 1) << 8));
    object_set_px_y(spawned, (uint16_t)(stage2_spawn_place(index, 2) | stage2_spawn_place(index, 3) << 8));
    /* the random 0 to 7 is added to the low bytes alone: no carry to the screens */
    object_set_x_low(spawned, (uint8_t)((next_random(g.random) & 0x07u) + object_x_low(spawned)));
    object_set_y_low(spawned, (uint8_t)((next_random(g.random) & 0x07u) + object_y_low(spawned)));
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

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        TIMER(o) = object_y_low(o);
        o->anim_step = (uint8_t)(next_random(g.random) & 0x0Fu);
    }
    /* $FE80 added to the fraction and low byte together; the carry does not reach the screen byte */
    o->y = (o->y & 0xFF0000u) | ((o->y + 0xFE80u) & 0xFFFFu);
    if (object_step_frames(slot, stage2_sink_list()) == FRAME_LIST_ENDED)
        object_set_y_low(o, TIMER(o));
}

/*
 * @routine 051F:454 WaitForPressThenAnimate
 * WHAT IT DOES: In state 0 loads the object's record and sets sprite set 6. Later, in substate 0, it waits until the player is at
 * Y low $AA and X low $CC to $D3 and the pad's new presses have bit 4; then it moves to the next substate, clears its
 * animation step and timer and takes the player's X low and Y low plus $D8 as its place. In another substate it sets the
 * player's PLAYER_PAD_FORCE_FRAMES to $C0 and PLAYER_PAD_FORCED to $10 and steps its animation list; sound $3B when a frame changes; when the list ends
 * it clears its substate and frame and the player's PLAYER_PAD_FORCE_FRAMES.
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
        if (object_y_low(player) != 0xAA || object_x_low(player) >= 0xD4 || object_x_low(player) < 0xCC || (g.pad_pressed & 0x10u) == 0)
            return;
        o->substate++;
        o->anim_step = 0;
        o->anim_timer = 0;
        object_set_x_low(o, object_x_low(player));      /* the low bytes alone, as they are the place's */
        object_set_y_low(o, (uint8_t)(object_y_low(player) + 0xD8u));
        return;
    }
    PLAYER_PAD_FORCE_FRAMES(player) = 0xC0;
    PLAYER_PAD_FORCED(player) = 0x10;
    step = object_step_frames(slot, stage2_wait_list());
    if (step == FRAME_LIST_ENDED) {
        o->substate = 0;
        o->frame = 0;
        PLAYER_PAD_FORCE_FRAMES(player) = 0;
        return;
    }
    if (step == FRAME_CHANGED)
        sound_play(0x3B);
}
