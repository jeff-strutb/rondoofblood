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
#include <stdio.h>
#include <stdlib.h>

#include "data/player_camera_tables.h"
#include "player/player_camera_internal.h"

enum {
    LEVEL_END_FROM_X = 0xC0,            /* in the last stretch of the screen at the level's end: $C0 up to $EB */
    LEVEL_END_TO_X = 0xEC,
    LEVEL_END_FORCED_FRAMES = 0xFF,     /* the frames the forced pad that walks him on lasts; it holds right */
    LEVEL_END_FORCED_PAD = PAD_RIGHT_BIT
};

/* Sets the low 16 bits of an object's X, which are his pixel's low byte and the fraction: the place within his screen, whole,
   with the screen number (the byte above them) kept. */
static void set_place_in_screen(Object *o, uint16_t place)
{
    o->x = (o->x & ~0xFFFFu) | place;
}

/* Sets the fraction (the low byte) of a 16.8 position and keeps the rest. */
static void set_fraction(uint32_t *position, uint8_t fraction)
{
    *position = (*position & ~0xFFu) | fraction;
}

/* Both steps of the entry 0 scroll, cleared. */
static void clear_steps(void)
{
    g.step_x[0] = 0;
    g.step_y[0] = 0;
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
        g.step_x[0] = g.push_x;
        g.step_y[0] = g.push_y;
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

    /* The reference (object/camera.c CheckPlayerAtLevelEnd) compares the scroll's screen byte with the limit's high byte, and his X
       pixel byte (OBJ_X_LO) with the range: two separate tests of parts, kept as it has them (the scroll's screen byte and the
       limit are src/system/state.h's). */
    if (g.x_hi_screen[0] != scroll_limit_screen(g.scroll_x_max))
        return;
    if (object_px_x_in_screen(o) < LEVEL_END_FROM_X || object_px_x_in_screen(o) >= LEVEL_END_TO_X)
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
    g.step_x[0] = 0;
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
        if (next < (PLAYER_MIN_X + 1) * 0x100) {      /* the place's pixel byte is at or under the left edge */
            player_at_left_edge();
        } else {
            set_place_in_screen(o, next);       /* the low byte and the fraction; the screen byte stays */
        }
        return;
    }
    if (o->state == STATE_AIR) {
        if (o->vy >= 0)
            player_stop_x();
        return;
    }
    /* The push and his pixel byte are added in a byte, as the reference does (object/camera.c CameraModeLeftWall: `(uint8_t)(push +
       position) >= PLAYER_MAX_X`, then OBJ_X_LO = the sum): a sum past 255 wraps to a small value and passes the test, as there. */
    pushed = (uint8_t)(wall_left_push(wall.depth) + object_px_x_in_screen(o));
    if (pushed >= PLAYER_MAX_X) {
        player_at_right_edge();
        return;
    }
    set_place_in_screen(o, (uint16_t)(pushed << 8));      /* the place on the screen, whole: the pixel and no fraction; the screen number stays */
    player_stop_x();
}

/*
 * @routine 0047:78E CameraModeFollow
 * WHAT IT DOES: The usual camera mode: moves the player down or up, then left or right with the scroll following (the
 * scroll takes his speed once he is past the middle of the screen). Which way is by the speed's sign, or at no speed by
 * the push.
 * WAITS: no.
 */
static void camera_mode_follow(void)
{
    XWay way;

    player_move_y_if_moving();
    g.step_x[0] = 0;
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
 */
static void camera_mode_vertical(void)
{
    Object *o = richter();

    player_x_on_screen();
    g.step_y[0] = 0;
    if (o->vy == 0)
        g.scroll_y[0] &= ~0xFFu;                      /* the scroll cut to its whole pixel: the fraction cleared */
    if (o->vy < 0) {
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
        /* CameraModeHandlers (the disc, sector $47 offset $689, object/camera.c CameraModeDispatch) has 30 words, 678E 6A0F 678E 678E
           6722 ... 66C5 6A0F ... 678E (modes 0 to 29, each one of the four handlers); the two after them are 7E9C and 9C3E, which
           are not handlers, so a mode of 30 or more (its bit 7 falls off, as the original doubled the mode in a byte) has none. */
        fprintf(stderr, "camera_mode_run: camera mode %u, the table has 30 modes (0 to 29)\n", (unsigned)(g.camera_mode & 0x7Fu));
        exit(1);
    }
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
    int16_t vx = o->vx, vy = o->vy;

    if (g.player_push & PUSH_ADDS_X)
        o->vx = (int16_t)(o->vx + g.push_x);
    if (g.player_push & PUSH_ADDS_Y) {
        o->vy = (int16_t)(o->vy + g.push_y);
        if (g.anchor_object >= OBJECT_END) {
            fprintf(stderr, "player_camera_frame: anchor object %u, the objects are 0 to %u\n", (unsigned)g.anchor_object, OBJECT_END - 1u);
            exit(1);
        }
        /* The anchor's Y fraction, taken by him and by the scroll (the reference: OBJ_Y_FRAC + anchor into OBJ_Y_FRAC and ScrollYFrac). */
        set_fraction(&o->y, (uint8_t)g.objects[g.anchor_object].y);
        set_fraction(&g.scroll_y[0], (uint8_t)o->y);
    }
    if (g.player_push & PUSH_LIFTS_SCROLL) {
        int16_t push = g.push_y;
        int8_t lift = step_whole(push);         /* the push's whole pixels, signed */

        g.step_y[0] = step_with_fraction(push, 0);  /* the scroll's Y step is those whole pixels (the low byte 0) */
        object_add_px_y_in_screen(o, -(int)lift);
    } else {
        camera_mode_run();
    }
    o->vx = vx;
    o->vy = vy;
    camera_read_columns();
    g.player_push = 0;
    g.push_floor_depth = 0;
    g.player_push_depth = 0;
    g.push_x = 0;
    g.push_y = 0;
    return WAIT_DONE;
}
