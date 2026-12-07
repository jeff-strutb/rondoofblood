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

/* The emitter's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    uint8_t point;                      /* the emitter's point counter */
} Stage2Emitter;
OBJECT_OWN_FITS(Stage2Emitter);
#define TIMER(o) (OBJECT_OWN(Stage2Emitter, o)->timer)
#define POINT(o) (OBJECT_OWN(Stage2Emitter, o)->point)

/* The sinking object's (kind $2D) own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t rest_row;                   /* the row within its screen it starts at and returns to when its list ends */
} Stage2Sinker;
OBJECT_OWN_FITS(Stage2Sinker);
#define REST_ROW(o) (OBJECT_OWN(Stage2Sinker, o)->rest_row)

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
    TIMER(&g.objects[slot]) = (uint8_t)((next_random(&g.random) & 0x0Fu) + 0x10u);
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
    Stage2Point point;

    if (--TIMER(o) != 0)
        return;
    stage2_random_timer10(slot);
    found = object_find_free(SPAWN_FIRST, SPAWN_END);
    if (found < 0)
        return;
    spawned = &g.objects[found];
    spawned->kind = SPAWNED_KIND;
    spawned->start_arg = o->start_arg;
    point = stage2_spawn_point((POINT(o) & 0x07u) + stage2_spawn_row(o->start_arg));
    /* The point's whole pixels, then the random 0 to 7 added to each within its screen (no carry to the screens: the sum wraps in the
       screen). The slot was emptied by object_find_free, so nothing of the old place is kept but the fraction, 0. The X's random is
       taken first, as it was. */
    object_set_px_x(spawned, point.x);
    object_add_px_x_in_screen(spawned, (int)(next_random(&g.random) & 0x07u));
    object_set_px_y(spawned, point.y);
    object_add_px_y_in_screen(spawned, (int)(next_random(&g.random) & 0x07u));
    POINT(spawned) = (uint8_t)(POINT(o) & 0x03u);
    POINT(o)++;
}

/*
 * @routine 051E:090 LoadThenSinkAlongList
 * WHAT IT DOES: In state 0 loads the object's record, sets its sprite flip to $80, keeps its Y low in its timer and gives its
 * animation step a random $00 to $0F. Each frame it adds $FE80 to its Y position (fraction and low byte) and steps its
 * animation list; when the list ends it puts its Y low back from the row it kept.
 * WAITS: no.
 */
void stage2_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t rise;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        REST_ROW(o) = object_px_y_in_screen(o);
        o->anim_step = (uint8_t)(next_random(&g.random) & 0x0Fu);
    }
    /* 1.5 pixels up (the original added $FE80 to the Y low byte and fraction alone): within the screen, so an object near the screen's
       top wraps to its bottom as the original's did, the borrow from the screen taken back */
    rise = o->y - 0x0180u;
    if ((rise >> 16) != (o->y >> 16))
        rise += 0x010000u;
    o->y = rise & OBJ_POS_MASK;
    if (object_play_list(slot, stage2_sink_list()) == FRAME_LIST_ENDED)
        object_set_px_y_in_screen(o, REST_ROW(o));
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
        if (object_px_y_in_screen(player) != 0xAA || object_px_x_in_screen(player) >= 0xD4 || object_px_x_in_screen(player) < 0xCC || (g.pad_pressed & 0x10u) == 0)
            return;
        o->substate++;
        o->anim_step = 0;
        o->anim_timer = 0;
        object_set_px_x_in_screen(o, object_px_x_in_screen(player));      /* the low bytes alone, as they are the place's */
        /* the player's row is $AA here (the test above), so $28 above it, $82, within the screen */
        object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(player) - 0x28u));
        return;
    }
    PLAYER_PAD_FORCE_FRAMES(player) = 0xC0;
    PLAYER_PAD_FORCED(player) = 0x10;
    step = object_play_list(slot, stage2_wait_list());
    if (step == FRAME_LIST_ENDED) {
        o->substate = 0;
        o->frame = 0;
        PLAYER_PAD_FORCE_FRAMES(player) = 0;
        return;
    }
    if (step == FRAME_CHANGED)
        sound_play(0x3B);
}
