/*
 * player_camera_move.c: the player's moves on the screen and under the scroll, along both axes.
 *
 * He is on the screen at 8.8 (the screen position and a fraction; for Y with a screen above, Y's high byte). Past the middle,
 * $80, his speed moves the scroll instead, until the level's end (or its start) stops the scroll. The original wrote the two
 * axes twice in the same shape; here an Axis holds what differs. A scroll position is the scroll's low byte and its fraction
 * (the low 16 bits of the scroll's 16.8 position) on a screen number (x_hi_screen).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/player_camera_tables.h"
#include "player/player_camera_internal.h"
#include "world/world.h"

/* One axis of the camera: the player's place and speed, the scroll's, the step the frame gives the scroll, and its limits. */
typedef struct Axis {
    uint32_t *pos;                  /* the player's place: its low 16 bits are the place on the screen (low byte and fraction) */
    int16_t speed;                  /* his speed, 8.8 */
    uint32_t *scroll;               /* the scroll's position in the level: its low 16 bits (low byte and fraction) */
    const uint8_t *screen;          /* and the screen it is on */
    uint16_t (*level)(unsigned entry);   /* the scroll's pixel in the level (screen and low byte), of an entry: scroll_level_x / _y */
    int16_t *step;                  /* what the frame moves the scroll by, 8.8 */
    uint8_t min_screen;             /* the screen the scroll starts on */
    uint16_t max;                   /* the limit it stops at: the scroll's pixel (screen and low byte) */
    bool back_adds_step;            /* going back, the player's remainder is the step itself (Y) and not the overshoot (X) */
} Axis;

static Axis axis_x(void)
{
    Object *o = richter();
    Axis a = {
        &o->x, o->vx,
        &g.scroll_x[0], &g.x_hi_screen[0], scroll_level_x, &g.step_x[0],
        g.scroll_x_min_screen, g.scroll_x_max, false
    };

    return a;
}

static Axis axis_y(void)
{
    Object *o = richter();
    Axis a = {
        &o->y, o->vy,
        &g.scroll_y[0], &g.y_hi_screen[0], scroll_level_y, &g.step_y[0],
        g.scroll_y_min_screen, g.scroll_y_max, true
    };

    return a;
}

static void set_step(const Axis *a, int16_t step)
{
    *a->step = step;
}

/* Puts his X at the pixel `low` on the screen with no fraction: the place on the screen (its low 16 bits) written whole, the screen number
   above it as it is. */
static void set_screen_place(Object *o, uint8_t low)
{
    o->x = (o->x & ~0xFFFFu) | (uint32_t)low << 8;
}

/* The player's place on the screen: his pixel's low byte and the fraction (the low 16 bits of his position). */
static uint16_t place(const Axis *a)
{
    return (uint16_t)*a->pos;
}

/* Sets the place on the screen: the screen byte of the position stays. */
static void set_place(const Axis *a, uint16_t value)
{
    *a->pos = (*a->pos & ~0xFFFFu) | value;
}

static uint16_t scroll_place(const Axis *a)
{
    return (uint16_t)*a->scroll;
}

/* The scroll's whole position in the level, 16.8: its screen number and pixel (a->level) and its fraction. The screen number is a
   value of its own in src/system/state.h (x_hi_screen, y_hi_screen). */
static uint32_t scroll_position(const Axis *a)
{
    return (uint32_t)a->level(0) * 0x100u + scroll_fraction(*a->scroll);   /* the level pixel in whole pixels, the fraction added */
}

/* Whether a scroll pixel (screen and low byte as one 16-bit value) has reached the limit. The same as the original's test of the
   screen first (past the limit's screen: reached; below it: not) and then of the low byte (from the limit's on). */
static bool scroll_reaches_limit(const Axis *a, uint16_t pixel)
{
    return pixel >= a->max;
}

/* Which of the three moves was made: the player, the scroll, or both (the scroll to its limit and the player the rest). */
typedef enum Moved { MOVED_PLAYER, MOVED_SCROLL, MOVED_BOTH } Moved;

/*
 * Forward along an axis (right, down) to `next`, where his speed would put him. Before the middle, or with the scroll
 * exactly at its limit, he moves. Past it the scroll takes his speed (or only what lies beyond the middle, when he
 * crosses it this frame, and he is put at the middle); if that would carry the scroll to its limit, the scroll takes just
 * what reaches the limit and he the rest.
 */
static Moved move_forward(const Axis *a, uint16_t next)
{
    bool past = place(a) >= SCREEN_MIDDLE * 0x100;
    int16_t step;
    uint32_t sum;
    uint16_t pixel;

    if (next < SCREEN_MIDDLE * 0x100) {
        set_place(a, next);
        return MOVED_PLAYER;
    }
    if (a->level(0) == a->max) {                /* the scroll is at the limit */
        set_place(a, next);
        return MOVED_PLAYER;
    }
    step = past ? a->speed : (int16_t)(next - (SCREEN_MIDDLE << 8));       /* not past: next is at the middle or beyond, so this is 0 to $7FFF */
    sum = scroll_position(a) + (uint16_t)step;  /* the step added to the scroll's 16.8 position, the carry going into its screen */
    pixel = (uint16_t)(sum >> 8);               /* the scroll's new pixel, screen and low byte (wrapping in 16 bits as the original's screen byte did) */
    if (!scroll_reaches_limit(a, pixel)) {
        if (!past)
            set_place(a, SCREEN_MIDDLE << 8);
        set_step(a, step);
        return MOVED_SCROLL;
    }
    step = (int16_t)(uint16_t)(((uint32_t)a->max << 8) - scroll_position(a));   /* the limit (no fraction) less the scroll, as 16 bits */
    set_step(a, step);
    set_place(a, (uint16_t)(next - step));
    return MOVED_BOTH;
}

/* ---- the camera in a joined map (world/world.h) ----
   The same two moves by the camera's place told from the level's start, before which it may stand, and by limits that are not there where
   the way on is open. Within a room, whose limits are the original's, they give what the original's give, to the fraction. */
typedef struct Joined {
    int32_t at, min, max;               /* the camera's place and its limits, in 256ths of a dot */
} Joined;

static bool joined(Joined *j)
{
    int min, max;

    if (!world_camera_limits(&min, &max))
        return false;
    j->at = (int32_t)world_level_x(scroll_level_x(0)) * 0x100 + scroll_fraction(g.scroll_x[0]);
    j->min = min * 0x100;
    j->max = max * 0x100;
    return true;
}

static void joined_forward(const Axis *a, const Joined *j, uint16_t next)
{
    bool past = place(a) >= SCREEN_MIDDLE * 0x100;
    int16_t step = past ? a->speed : (int16_t)(next - (SCREEN_MIDDLE << 8));

    if (next < SCREEN_MIDDLE * 0x100 || j->at >= j->max) {
        set_place(a, next);
        return;
    }
    if (j->at + step < j->max) {
        if (!past)
            set_place(a, SCREEN_MIDDLE << 8);
    } else {
        step = (int16_t)(j->max - j->at);
        set_place(a, (uint16_t)(next - step));
    }
    set_step(a, step);
}

static void joined_back(const Axis *a, const Joined *j, uint16_t next)
{
    bool past = place(a) >= SCREEN_MIDDLE * 0x100;
    int32_t left = j->at - j->min;
    int16_t step = past ? (int16_t)(next - (SCREEN_MIDDLE << 8)) : a->speed;

    if (next >= SCREEN_MIDDLE * 0x100 || left <= 0) {
        set_place(a, next);
        return;
    }
    if (left + step >= 0) {
        if (past)
            set_place(a, SCREEN_MIDDLE << 8);
    } else {                            /* he moves by the overshoot, as the original has it going left */
        set_place(a, (uint16_t)(place(a) + left + step));
        step = (int16_t)-left;
    }
    set_step(a, step);
}

/* The scroll takes the step: at the middle he is put there and the step is what lies past it; else the step is his speed. */
static void scroll_takes_back(const Axis *a, bool at_middle, int16_t amount)
{
    if (at_middle) {
        set_place(a, SCREEN_MIDDLE << 8);
        set_step(a, amount);
    } else {
        set_step(a, a->speed);
    }
}

/*
 * Back along an axis (left, up) to `next`. Past the middle he moves. Else the scroll follows him back: when it is not on
 * its first screen, by his speed (or, if he crosses the middle this frame, by what lies past it, and he is put there); on
 * its first screen not at all while it is at its start, and otherwise as before unless the step would go below the start,
 * where the scroll takes only what returns it to the start and he moves by the rest.
 */
static Moved move_backward(const Axis *a, uint16_t next)
{
    int16_t amount = (int16_t)(next - (SCREEN_MIDDLE << 8));     /* next is before the middle (tested below), so this is -$8000 to -1 */
    bool past = place(a) >= SCREEN_MIDDLE * 0x100;
    uint16_t at;
    uint32_t sum;
    int16_t step;

    if (next >= SCREEN_MIDDLE * 0x100) {
        set_place(a, next);
        return MOVED_PLAYER;
    }
    if (*a->screen != a->min_screen) {
        scroll_takes_back(a, past, amount);
        return MOVED_SCROLL;
    }
    at = scroll_place(a);
    if (at == 0) {
        set_place(a, next);
        return MOVED_PLAYER;
    }
    sum = (uint32_t)at + (uint16_t)(past ? amount : a->speed);
    /* The carry out of the 16-bit add of the scroll's place and the amount or speed (the reference, object/camera.c scroll_back: `carried`,
       tested as `0xFF + screen + carried == lowest`). With a speed of 0 there is no carry, and no whole-value test of the sum gives the
       same on every input, so the carry is read as the original has it. */
    if (sum >> 16) {                            /* still on its first screen: the step is taken whole */
        scroll_takes_back(a, past, amount);
        return MOVED_SCROLL;
    }
    step = (int16_t)(uint16_t)(0u - at);
    set_step(a, step);
    /* Going back to the start the player takes the step on Y and the overshoot (the sum) on X: the reference's two copies differ so
       (back_add_lo / back_add_hi of its Axis). */
    set_place(a, (uint16_t)(place(a) + (a->back_adds_step ? step : (uint16_t)sum)));
    return MOVED_BOTH;
}

/* ---- the player's own stops ---- */

/*
 * @routine 0047:598 StopPlayerX
 * @routine 01B9:4C6 RichterStopX
 * WHAT IT DOES: Stops the player moving along X. The two routines have the same body (each zeroes the X speed's two bytes), so one
 * function stands for both.
 * WAITS: no.
 */
void player_stop_x(void)
{
    Object *o = richter();

    o->vx = 0;
}

/*
 * @routine 0048:0AF PlayerAtRightEdge
 * WHAT IT DOES: Stops the player at the right edge of the screen: position $F0, fraction zero.
 * WAITS: no.
 */
void player_at_right_edge(void)
{
    Object *o = richter();

    set_screen_place(o, PLAYER_MAX_X);
}

/*
 * @routine 0048:206 PlayerAtLeftEdge
 * @routine 0048:23C PlayerStopAtRightEdge (the reference's second copy of the right edge's write: no reference routine calls it, its PlayerXOnScreen calls PlayerAtRightEdge)
 * @routine 0048:245 PlayerStopAtLeftEdge (the same for the left edge: the same write as PlayerAtLeftEdge, no reference caller)
 * WHAT IT DOES: Stops the player at the left edge of the screen: position $10, fraction zero.
 * WAITS: no.
 */
void player_at_left_edge(void)
{
    Object *o = richter();

    set_screen_place(o, PLAYER_MIN_X);
}

/*
 * @routine 0048:35B PlayerAtTop
 * WHAT IT DOES: Puts the player at the top of the map.
 * WAITS: no.
 */
static void player_at_top(void)
{
    richter()->y = 0;
}

/*
 * @routine 0047:6EF PlayerNextX
 * WHAT IT DOES: Works out where the player's speed would put him along X (the screen position and its fraction), without
 * moving him.
 * WAITS: no.
 */
uint16_t player_next_x(void)
{
    Object *o = richter();

    return (uint16_t)(o->vx + (uint16_t)o->x);          /* the signed speed added to the place, wrapping in 16 bits as the original's add did */
}

/* ---- walls ---- */

/* The terrain's second question about a wall on `side`: a wall, or the section barring him from leaving the top (the original
   answered "not zero" in both). */
static bool wall_stops_him(uint8_t side)
{
    PlayerWallProbe probe = camera_wall(side);

    return probe.wall || probe.barred;
}

/*
 * @routine 0047:7BB PlayerWallRight
 * WHAT IT DOES: Asks the terrain about a wall to the right, and pushes the player back out of one: left by how deep it
 * went, but not into another wall on the left, and not past the left edge. In the air (state 3) he only stops, when he is
 * not rising. True when there is a wall (he does not move this frame).
 * WAITS: no.
 */
bool player_wall_right(void)
{
    Object *o = richter();
    PlayerWallProbe wall = camera_wall(0);
    uint8_t moved, kept;

    if (!wall.wall)
        return false;
    if (o->state == STATE_AIR) {
        if (o->vy >= 0)
            player_stop_x();
        return true;
    }
    /* His pixel byte less the depth, in a byte: the reference's wall push (object/camera.c:1194-1220, shared by PlayerWallRight and
       PlayerWallLeft) does `OBJ_X_LO - depth` and tests the byte, so a position under the depth wraps to a large byte there too. */
    moved = (uint8_t)(object_px_x_in_screen(o) - wall.depth);
    if (moved < PLAYER_MIN_X) {
        player_at_left_edge();
        return true;
    }
    kept = object_px_x_in_screen(o);
    set_screen_place(o, moved);
    player_stop_x();
    g.player_push = 0;
    if (wall_stops_him(1))
        set_screen_place(o, kept);                         /* there is a wall there too: he stays where he was (the fraction was cleared above) */
    return true;
}

/*
 * @routine 0048:0F5 PlayerWallLeft
 * WHAT IT DOES: Asks the terrain about a wall to the left, and pushes the player back out of one: right by a table on how
 * deep it went, but not into another wall on the right, and not past the right edge. In the air he only stops, when he is
 * not rising. True when there is a wall.
 * WAITS: no.
 */
bool player_wall_left(void)
{
    Object *o = richter();
    PlayerWallProbe wall = camera_wall(1);
    uint8_t moved, kept;

    if (!wall.wall)
        return false;
    if (o->state == STATE_AIR) {
        if (o->vy >= 0)
            player_stop_x();
        return true;
    }
    /* The push and his pixel byte added in a byte, as in the reference's wall push (object/camera.c:1194-1220). */
    moved = (uint8_t)(wall_left_push(wall.depth) + object_px_x_in_screen(o));
    if (moved >= PLAYER_MAX_X) {
        player_at_right_edge();
        return true;
    }
    kept = object_px_x_in_screen(o);
    set_screen_place(o, moved);
    player_stop_x();
    g.player_push = 0;
    if (wall_stops_him(0))
        set_screen_place(o, kept);                         /* (the fraction was cleared above) */
    return true;
}

/* ---- moves along X ---- */

/*
 * @routine 0048:017 MovePlayerRight
 * @routine 0048:00C PlayerXFromNext
 * @routine 0048:0B8 NextPastMiddle
 * @routine 0048:0C9 PlayerXPastMiddle
 * @routine 0048:0DC NextPastMiddleAmount
 * @routine 0048:0EA CompareScrollWithRightLimit
 * WHAT IT DOES: Moves the player right, or the scroll under him. Before the middle, or with the scroll at the level's end,
 * the player moves; past the middle the scroll moves by what is left and he stays at the middle. At the level's end the
 * scroll takes only what reaches the limit and he the rest. He stops at the right edge.
 * WAITS: no.
 */
void player_move_right(void)
{
    Axis a = axis_x();
    uint16_t next = player_next_x();

    Joined j;

    set_step(&a, 0);
    if (joined(&j) && (next < PLAYER_MAX_X * 0x100 || j.at < j.max)) {
        joined_forward(&a, &j, next);
        return;
    }
    if (next >= PLAYER_MAX_X * 0x100) {
        player_at_right_edge();
        return;
    }
    move_forward(&a, next);
}

/*
 * @routine 0048:15A MovePlayerLeft
 * @routine 0048:14F PlayerXFromNextAlt
 * WHAT IT DOES: Moves the player left, or the scroll under him, as MovePlayerRight does to the right, and stops him at the
 * left edge of the screen. (Unlike moving right, it leaves the scroll's step as it was: the frame cleared it already.)
 * WAITS: no.
 */
void player_move_left(void)
{
    Axis a = axis_x();
    uint16_t next = player_next_x();

    Joined j;

    if (joined(&j) && (next >= (PLAYER_MIN_X + 1) * 0x100 || j.at > j.min)) {
        joined_back(&a, &j, next);
        return;
    }
    if (next < (PLAYER_MIN_X + 1) * 0x100) {            /* the place's pixel byte is at or under the left edge */
        player_at_left_edge();
        return;
    }
    move_backward(&a, next);
}

/*
 * @routine 0048:003 MovePlayerRightOrWall
 * WHAT IT DOES: Moves the player right, unless there is a wall.
 * WAITS: no.
 */
void player_move_right_or_wall(void)
{
    if (!player_wall_right())
        player_move_right();
}

/*
 * @routine 0048:146 MovePlayerLeftOrWall
 * WHAT IT DOES: Moves the player left, unless there is a wall.
 * WAITS: no.
 */
void player_move_left_or_wall(void)
{
    if (!player_wall_left())
        player_move_left();
}

/*
 * Which way his speed, or at no speed what pushes him, asks him to go along X (the choice CameraModeFollow, LeftWall and
 * PlayerXOnScreen each made in the same way).
 */
XWay player_x_way(void)
{
    Object *o = richter();

    if (o->vx != 0)
        return o->vx < 0 ? X_LEFT : X_RIGHT;
    if (g.player_push & PUSH_LEFT)
        return X_LEFT;
    if (g.player_push & PUSH_RIGHT)
        return X_RIGHT;
    return X_NOWHERE;
}

/*
 * @routine 0048:249 PlayerXOnScreen
 * WHAT IT DOES: Moves the player along X by his speed, on the screen alone, unless there is a wall, and keeps him between
 * $10 and $EF.
 * WAITS: no.
 */
void player_x_on_screen(void)
{
    XWay way = player_x_way();
    Axis a = axis_x();
    Joined j;
    uint16_t next;

    if (way == X_NOWHERE)
        return;
    if (way == X_LEFT ? player_wall_left() : player_wall_right())
        return;
    if (joined(&j) && (j.min != j.max || j.at != j.min)) {      /* a room no wider than the screen, with a way out of it open */
        if (way == X_LEFT)
            player_move_left();
        else
            player_move_right();
        return;
    }
    next = player_next_x();
    set_place(&a, next);                /* the low byte and the fraction; the screen byte stays */
    if (next >= PLAYER_MAX_X * 0x100)
        player_at_right_edge();
    else if (next < PLAYER_MIN_X * 0x100)
        player_at_left_edge();
}

/* ---- moves along Y ---- */

/*
 * @routine 0047:5B3 MovePlayerY
 * WHAT IT DOES: Moves the player by his Y speed (a 16.8 add of the sign extended speed), and stops him at the top of the map
 * unless the section lets him leave it.
 * WAITS: no.
 */
static void player_move_y(void)
{
    Object *o = richter();

    object_apply_velocity_y(PLAYER_SLOT);
    if (object_above_screen(o) && g.may_leave_top == 0 && !world_goes_on_above())       /* his whole pixel Y is negative: the screens above the map */
        player_at_top();
}

/*
 * @routine 0047:5F4 MovePlayerYIfMoving
 * @routine 0048:239 MovePlayerYIfMovingGoTo (one jump to it; the reference says nothing in the kernel reaches it)
 * WHAT IT DOES: Moves the player along Y if he has a Y speed, and when that speed is downward asks the terrain about the
 * floor.
 * WAITS: no.
 */
void player_move_y_if_moving(void)
{
    Object *o = richter();

    if (o->vy == 0)
        return;
    player_move_y();
    if (o->vy < 0)
        return;
    camera_floor();
}

/*
 * @routine 0048:298 MovePlayerDown
 * @routine 0048:288 PlayerYFromNextWord
 * @routine 0048:33D PlayerYPastMiddle
 * @routine 0048:350 CompareScrollWithBottomLimit
 * WHAT IT DOES: Moves the player down, or the scroll under him, as MovePlayerRight does to the right. His position is 16.8
 * (the screen above it in the position's high byte): a move that stays on the screen takes the screen too; one the scroll shares leaves it.
 * WAITS: no.
 */
void player_move_down(void)
{
    Object *o = richter();
    Axis a = axis_y();
    uint32_t sum = (uint32_t)(uint16_t)a.speed + place(&a);
    uint32_t moved = (o->y + (uint16_t)a.speed) & OBJ_POS_MASK;       /* his 16.8 Y moved by the speed: the carry goes into the screen, which wraps in its byte */

    set_step(&a, 0);
    if (move_forward(&a, (uint16_t)sum) == MOVED_PLAYER)
        o->y = moved;
}

/*
 * @routine 0048:370 MovePlayerUp
 * @routine 0048:365 PlayerYFromNext
 * WHAT IT DOES: Moves the player up, or the scroll under him, as MovePlayerLeft does to the left, and puts him at the top
 * of the map if the move would pass it (the position goes below zero or its high byte is zero). Going back to the scroll's
 * start, the player takes the step itself where moving left he takes the overshoot (as the record has it).
 * WAITS: no.
 */
void player_move_up(void)
{
    Axis a = axis_y();
    uint32_t sum = (uint32_t)(uint16_t)a.speed + place(&a);

    /* The reference (object/camera.c MovePlayerUp): at the top when the sum's high byte is 0 or the add did not carry; no whole-value
       test of the position gives the same on every speed (a speed of 0 does not carry), so the two parts are read as it does. */
    if ((sum >> 16) == 0 || ((sum >> 8) & 0xFF) == 0) {
        player_at_top();
        return;
    }
    move_backward(&a, (uint16_t)sum);
}
