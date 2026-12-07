/*
 * player_death.c: Richter's death, as his objects play it: his own object leaps and falls, and when its animation ends
 * slots 1 to 15 become the fifteen pieces of him that fly apart, one after another; a row of points of the stage's picture is
 * cleared as they go.
 *
 * Slot 0's state is 0 while he leaps and falls (state 1 once the pieces are out); DEATH_COUNT counts the death's steps and
 * DEATH_PROGRESS is the progress the stage's rows keep. Each piece has states 0 (waits its turn, then flies up from him), 1 (flies
 * until its animation ends), 2 (falls) and 3 (the last piece ends it).
 */
#include <stdio.h>
#include <stdlib.h>

#include "player/player_objects_internal.h"
#include "video/picture_places.h"

static const TileWord death_points_first = { DEATH_POINT_FIRST_TILE, 0 };   /* the first row's first point */
static const TileWord death_points_end = { DEATH_POINT_END_TILE, 0 };       /* the end's row */

/* His own state while he dies (PlayerOwn): */
#define DEATH_COUNT(o) (OBJECT_OWN(PlayerOwn, o)->death_count)          /* the death's steps */
#define DEATH_PROGRESS(o) (OBJECT_OWN(PlayerOwn, o)->death_progress)    /* the progress the stage's rows keep */

enum {
    PIECE_KIND = 1,                     /* what slots 1 to 15 hold in his death */
    PIECE_TIMER_STEP = 2,               /* a piece's timer is the slot times 4 (shifted up two places) */
    DEATH_X_MIN = 0x10, DEATH_X_MAX = 0xF0,
    DEATH_STEPS = 0x60,                 /* DEATH_COUNT when the pieces come out */
    DEATH_ROWS_BEGIN = 0x41,            /* DEATH_COUNT counts down to this before the first row of points */
    DEATH_POINTS = 6,                   /* points in a row */
    DEATH_END_STEPS = 0x40,             /* DEATH_COUNT when the last piece starts the end's row */
    PIECE_LAST = 0x0F,
    PIECE_ANIMATION = 0x14,
    DEATH_FRAME_TICK_EVEN = 0x01
};

/*
 * @routine 01BD:11C RichterDeathPointStep
 * WHAT IT DOES: Gives the stage overlay's clearing of its bit rows (its vector at $8009) the point at `place`, then moves the
 * point 4 tiles on. Here for `count` points in a row, each given the same `progress`: what the stage leaves of it after the last
 * point is the progress to keep (the original reloads it from DEATH_PROGRESS for every point, and keeps the last's).
 * WAITS: no.
 */
uint8_t player_death_points(TileWord place, unsigned count, uint8_t progress)
{
    uint8_t kept = progress;

    while (count-- != 0) {
        kept = stage_clear_bit_rows_at(place, progress);
        place.tile += DEATH_POINT_GAP_TILES;
    }
    return kept;
}

/*
 * @routine 01BD:100 RichterDeathPointRow
 * WHAT IT DOES: Gives the stage a row of `count` points from `place` on, with DEATH_PROGRESS as the progress (what the stage leaves is
 * DEATH_PROGRESS after); DEATH_COUNT counts down, and at 0 his frame and kind go.
 * WAITS: no.
 */
static void death_point_row(TileWord place, unsigned count)
{
    Object *him = richter();

    DEATH_PROGRESS(him) = player_death_points(place, count, DEATH_PROGRESS(him));
    if (--DEATH_COUNT(him) != 0)
        return;
    him->frame = 0;
    him->kind = 0;
}

/*
 * @routine 01BD:090 RichterDeathFrame
 * WHAT IT DOES: His own object in his death (state 0 on the floor, then state 1): moved with the scroll, held between $10 and
 * $F0 across, falling; when his animation ends, slots 1 to 15 become pieces (kind 1, a timer of four times the slot), the death's
 * row of points starts ($60 steps, DEATH_PROGRESS 0), the death's sound, state 1. In state 1, moved and falling on even frames; the row
 * of points from $6080 once DEATH_COUNT is down to $40.
 * WAITS: no.
 */
static void death_frame(void)
{
    Object *him = richter();
    unsigned piece;

    if (him->kind == 0)
        return;
    if (him->state != 0) {
        if ((g.frame_tick & DEATH_FRAME_TICK_EVEN) == 0) {
            player_object_scroll_and_move(PLAYER_SLOT);
            player_object_fall(PLAYER_SLOT, 6);
        }
        if (DEATH_COUNT(him) >= DEATH_ROWS_BEGIN) {
            DEATH_COUNT(him)--;
            return;
        }
        death_point_row(death_points_first, DEATH_POINTS);
        return;
    }
    player_object_scroll_and_move(PLAYER_SLOT);
    if (object_px_x_in_screen(him) < DEATH_X_MIN)
        object_set_px_x_in_screen(him, DEATH_X_MIN);   /* his screen number and fraction are live: kept */
    else if (object_px_x_in_screen(him) >= DEATH_X_MAX)
        object_set_px_x_in_screen(him, DEATH_X_MAX);
    player_object_fall(PLAYER_SLOT, 6);
    if (!player_animation_ended_after_tick())
        return;
    for (piece = FIRST_OWN_SLOT; piece != END_OWN_SLOT; piece++) {
        g.objects[piece].kind = PIECE_KIND;
        g.objects[piece].anim_timer = (uint8_t)(piece << PIECE_TIMER_STEP);
    }
    DEATH_COUNT(him) = DEATH_STEPS;
    DEATH_PROGRESS(him) = 0;
    player_death_sound();
    him->state++;
}

/*
 * @routine 01BD:145 RichterDeathPieceStart
 * WHAT IT DOES: A death piece's state 0: when its timer runs out, put at him by the slot's offsets, flung up and across by the
 * slot's speeds, marked, animation $14.
 * WAITS: no.
 */
static void piece_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--o->anim_timer != 0)
        return;
    player_object_at_player(slot, player_death_piece_x_offset(slot), player_death_piece_y_offset(slot));
    o->vy = player_death_piece_y_speed(slot);                   /* flung up: a negative speed, the whole value */
    player_object_set_vx(slot, player_death_piece_x_speed(slot));
    player_object_mark_on(slot);
    player_object_start_animation(slot, PIECE_ANIMATION);
}

/*
 * @routine 01BD:17C RichterDeathPieceMove
 * WHAT IT DOES: A death piece moves with the scroll and falls slowly.
 * WAITS: no.
 */
static void piece_move(unsigned slot)
{
    player_object_scroll_and_move(slot);
    player_object_fall(slot, 3);
}

/*
 * @routine 01BD:187 RichterDeathPieceFly
 * WHAT IT DOES: A death piece's state 1: moves until its animation ends, then the next state.
 * WAITS: no.
 */
static void piece_fly(unsigned slot)
{
    piece_move(slot);
    if (!player_object_animation_wait(slot))
        return;
    player_object_next_state(slot);
}

/*
 * @routine 01BD:190 RichterDeathPieceFall
 * WHAT IT DOES: A death piece's state 2: moves; the last piece (slot $0F), once DEATH_COUNT is 0, starts the end's row ($40
 * steps, DEATH_PROGRESS 0) and goes on.
 * WAITS: no.
 */
static void piece_fall(unsigned slot)
{
    Object *him = richter();

    piece_move(slot);
    if (slot != PIECE_LAST || DEATH_COUNT(him) != 0)
        return;
    DEATH_COUNT(him) = DEATH_END_STEPS;
    DEATH_PROGRESS(him) = 0;
    player_object_next_state(slot);
}

/*
 * @routine 01BD:1A5 RichterDeathPieceEnd
 * WHAT IT DOES: A death piece's state 3: moves; the last piece gives the end's row of six points from $6C00, and when DEATH_COUNT
 * runs out clears slots 1 to 15 and sets death_done to 1.
 * WAITS: no.
 */
static void piece_end(unsigned slot)
{
    unsigned other;

    piece_move(slot);
    if (slot != PIECE_LAST)
        return;
    death_point_row(death_points_end, DEATH_POINTS);
    if (DEATH_COUNT(richter()) != 0)
        return;
    for (other = FIRST_OWN_SLOT; other != END_OWN_SLOT; other++)
        object_clear(other);
    g.death_done = 1;
}

/*
 * @routine 01BD:12D RichterDeathPieceFrame
 * WHAT IT DOES: One of the death's pieces, slots 1 to 15: its state's handler, if the slot holds an object.
 * WAITS: no.
 */
static void piece_frame(unsigned slot)
{
    if (g.objects[slot].kind == 0)
        return;
    switch (g.objects[slot].state) {
    case 0: piece_start(slot); break;
    case 1: piece_fly(slot); break;
    case 2: piece_fall(slot); break;
    case 3: piece_end(slot); break;
    default:
        /* RichterDeathPieceStates (the disc, sector $1BD offset $13D, richter_objects.c RichterDeathPieceFrame) has four words, C145
           C187 C190 C1A5 (states 0 to 3); the two after them are D9A6 and 60DE, not handlers. */
        fprintf(stderr, "piece_frame: slot %u state %u, the table has 4 states (0 to 3)\n", slot, (unsigned)g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BD:076 RichterDeathObjects
 * WHAT IT DOES: The frame of his death's objects: his own object, the scroll's steps stopped, then each of slots 1 to 15 as a
 * piece.
 * WAITS: no (the original always ended its frame; the stage's flow calls this as a plain void).
 */
void player_death_objects(void)
{
    unsigned slot;

    death_frame();
    g.step_x[0] = 0;
    g.step_y[0] = 0;
    for (slot = FIRST_OWN_SLOT; slot != END_OWN_SLOT; slot++)
        piece_frame(slot);
}
