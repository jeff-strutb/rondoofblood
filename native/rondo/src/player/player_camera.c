/*
 * player_camera.c: one frame of the player's movement and the camera modes of the kernel (the section's camera mode picks
 * how the player and the scroll move together; the moves themselves are in player_camera_move.c).
 *
 * Richter's state routines only set his speed (and the pad); the move is made here. Which mode a section has is its camera
 * mode (g.camera_mode, a number), which the kernel's table maps to one of four ways of moving: follow (the usual: stage 1's
 * mode $0F), vertical, left wall and carried. The stage overlay's own camera modes, which move the layers by the step this
 * leaves, are in player_stage_camera.c.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/player_camera_tables.h"
#include "player/player_camera_internal.h"

enum {
    LEVEL_END_FROM_X = 0xC0,            /* in the last stretch of the screen at the level's end: $C0 up to $EB */
    LEVEL_END_TO_X = 0xEC,
    LEVEL_END_FORCED_FRAMES = 0xFF,     /* the frames the forced pad that walks him on lasts; it holds right */
    LEVEL_END_FORCED_PAD = PAD_RIGHT_BIT
};

static uint16_t word(uint8_t high, uint8_t low)
{
    return (uint16_t)(high << 8 | low);
}

/* Both steps of the entry 0 scroll, cleared. */
static void clear_steps(void)
{
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    g.step_y_lo[0] = 0;
    g.step_y_hi[0] = 0;
}

/*
 * @routine 0047:6C5 CameraModeCarried
 * WHAT IT DOES: The camera mode where the scroll follows what carries the player, not the player: moves the player on the
 * screen, and takes the push as the scroll's step unless the push along X was already added to his speed.
 * WAITS: no.
 */
static void camera_mode_carried(void)
{
    clear_steps();
    player_move_y_if_moving();
    player_x_on_screen();
    if (!(g.player_push & PUSH_ADDS_X)) {
        g.step_x_lo[0] = (uint8_t)g.push_x;
        g.step_x_hi[0] = (uint8_t)(g.push_x >> 8);
        g.step_y_lo[0] = (uint8_t)g.push_y;
        g.step_y_hi[0] = (uint8_t)(g.push_y >> 8);
    }
}

/*
 * @routine 0047:701 CheckPlayerAtLevelEnd
 * WHAT IT DOES: When the scroll is at the level's end screen and the player has walked into the last stretch of it, $C0 to
 * $EB, forces his pad to the right for $FF frames (the walk on to the level's end).
 * WAITS: no.
 */
static void check_player_at_level_end(void)
{
    Object *o = richter();

    if (g.x_hi_screen[0] != (uint8_t)(g.scroll_x_max >> 8))
        return;
    if (o->x_lo < LEVEL_END_FROM_X || o->x_lo >= LEVEL_END_TO_X)
        return;
    PAD_FORCE_FRAMES(o) = LEVEL_END_FORCED_FRAMES;
    PAD_FORCED(o) = LEVEL_END_FORCED_PAD;
}

/*
 * @routine 0047:722 CameraModeLeftWall
 * WHAT IT DOES: The camera mode for a section the scroll does not leave to the left: right as in CameraModeFollow, left
 * moves the player on the screen alone (never the scroll). A wall to the left pushes him right by a table on how deep it
 * went, and not past the right edge. In the air he only stops, when not rising.
 * WAITS: no.
 * Reachable in stage 1: no (the table gives this mode to camera mode 4 only).
 */
static void camera_mode_left_wall(void)
{
    Object *o = richter();
    XWay way;
    PlayerWallProbe wall;
    uint16_t next;
    uint8_t pushed;

    check_player_at_level_end();
    player_move_y_if_moving();
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    way = player_x_way();
    if (way == X_NOWHERE)
        return;
    if (way == X_RIGHT) {
        player_move_right_or_wall();
        return;
    }
    wall = camera_wall(1);
    if (!wall.wall) {
        next = player_next_x();
        if ((next >> 8) <= PLAYER_MIN_X) {
            player_at_left_edge();
        } else {
            o->x_frac = (uint8_t)next;
            o->x_lo = (uint8_t)(next >> 8);
        }
        return;
    }
    if (o->state == STATE_AIR) {
        if (!(o->vy_hi & 0x80))
            player_stop_x();
        return;
    }
    pushed = (uint8_t)(wall_left_push(wall.depth) + o->x_lo);
    if (pushed >= PLAYER_MAX_X) {
        player_at_right_edge();
        return;
    }
    o->x_lo = pushed;
    o->x_frac = 0;
    player_stop_x();
}

/*
 * @routine 0047:78E CameraModeFollow
 * WHAT IT DOES: The usual camera mode: moves the player down or up, then left or right with the scroll following (the
 * scroll takes his speed once he is past the middle of the screen). Which way is by the speed's sign, or at no speed by
 * the push.
 * WAITS: no.
 * Reachable in stage 1: yes (camera mode $0F).
 */
static void camera_mode_follow(void)
{
    XWay way;

    player_move_y_if_moving();
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    way = player_x_way();
    if (way == X_LEFT)
        player_move_left_or_wall();
    else if (way == X_RIGHT)
        player_move_right_or_wall();
}

/*
 * @routine 0048:20F CameraModeVertical
 * WHAT IT DOES: The camera mode for a section that scrolls up and down: the player moves on the screen along X, and the
 * scroll follows him along Y. Going down it asks the terrain about the floor before and after moving; a floor already under
 * him means no move.
 * WAITS: no.
 * Reachable in stage 1: no (camera modes 1 and $18).
 */
static void camera_mode_vertical(void)
{
    Object *o = richter();

    player_x_on_screen();
    g.step_y_lo[0] = 0;
    g.step_y_hi[0] = 0;
    if ((o->vy_hi | o->vy_lo) == 0)
        g.scroll_y_frac[0] = 0;
    if (o->vy_hi & 0x80) {
        player_move_up();
        return;
    }
    if (camera_floor())
        return;
    player_move_down();
    g.player_push = 0;
    camera_floor();
}

/*
 * @routine 0047:681 CameraModeDispatch
 * WHAT IT DOES: Runs the section's camera mode: the kernel's table of 30 words by camera mode names which of the four
 * handlers it is.
 * WAITS: no.
 */
static void camera_mode_run(void)
{
    switch (camera_mode_kind(g.camera_mode)) {
    case CAMERA_KIND_FOLLOW:
        camera_mode_follow();
        break;
    case CAMERA_KIND_VERTICAL:
        camera_mode_vertical();
        break;
    case CAMERA_KIND_LEFT_WALL:
        camera_mode_left_wall();
        break;
    case CAMERA_KIND_CARRIED:
        camera_mode_carried();
        break;
    case CAMERA_KIND_UNKNOWN:
        break;
    }
}

/* The sum of a speed and a push, 8.8 words. */
static void add_push(uint8_t *lo, uint8_t *hi, uint16_t push)
{
    uint16_t sum = (uint16_t)(word(*hi, *lo) + push);

    *lo = (uint8_t)sum;
    *hi = (uint8_t)(sum >> 8);
}

/*
 * @routine 0047:608 PlayerAndCameraFrame
 * @routine 0043:0D8 VecPlayerAndCameraFrame (one jump to it)
 * WHAT IT DOES: One frame of the player's movement and the camera. Adds what is pushing the player (a moving platform,
 * say) to his speed for the frame, runs the section's camera mode, puts the speed back, reads his columns where he now is
 * and clears the push.
 * Bit 4 of the push adds its X to his X speed, bit 5 its Y to his Y speed and takes his Y fraction (and the scroll's) from
 * the object g.anchor_object. Bit 3 does neither mode nor speed: the scroll's Y step is the push's Y high byte, and he moves
 * up the screen by it.
 * WAITS: no.
 */
WaitRun player_camera_frame(void)
{
    Object *o = richter();
    uint8_t vx_lo = o->vx_lo, vx_hi = o->vx_hi, vy_lo = o->vy_lo, vy_hi = o->vy_hi;

    if (g.player_push & PUSH_ADDS_X)
        add_push(&o->vx_lo, &o->vx_hi, g.push_x);
    if (g.player_push & PUSH_ADDS_Y) {
        add_push(&o->vy_lo, &o->vy_hi, g.push_y);
        o->y_frac = g.objects[g.anchor_object].y_frac;
        g.scroll_y_frac[0] = o->y_frac;
    }
    if (g.player_push & PUSH_LIFTS_SCROLL) {
        uint8_t lift = (uint8_t)(g.push_y >> 8);

        g.step_y_lo[0] = 0;
        g.step_y_hi[0] = lift;
        o->y_lo = (uint8_t)(o->y_lo - lift);
    } else {
        camera_mode_run();
    }
    o->vx_lo = vx_lo;
    o->vx_hi = vx_hi;
    o->vy_lo = vy_lo;
    o->vy_hi = vy_hi;
    camera_read_columns();
    g.player_push = 0;
    g.player_field_ca = 0;
    g.player_push_depth = 0;
    g.push_x = 0;
    g.push_y = 0;
    return WAIT_DONE;
}
