/*
 * player_camera_move.c: the player's moves on the screen and under the scroll, along both axes.
 *
 * He is on the screen at 8.8 (the screen position and a fraction; for Y with a screen above, Y's high byte). Past the middle,
 * $80, his speed moves the scroll instead, until the level's end (or its start) stops the scroll. The original wrote the two
 * axes twice in the same shape; here an Axis holds what differs. A scroll position is the scroll's low byte and its fraction
 * (16 bits) on a screen number (its high byte).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/player_camera_tables.h"
#include "player/player_camera_internal.h"

/* One axis of the camera: the player's place and speed, the scroll's, the step the frame gives the scroll, and its limits. */
typedef struct Axis {
    uint8_t *pos_lo;                /* the player's place on the screen */
    uint8_t *pos_frac;
    uint16_t speed;                 /* his speed, 8.8 */
    uint8_t *scroll_frac;           /* the scroll's position in the level */
    uint8_t *scroll_lo;
    const uint8_t *screen;          /* and the screen it is on */
    uint8_t *step_lo;               /* what the frame moves the scroll by */
    uint8_t *step_hi;
    uint8_t min_screen;             /* the screen the scroll starts on */
    uint8_t max_screen;             /* the limit it stops at: a screen and a low byte */
    uint8_t max_lo;
    bool back_adds_step;            /* going back, the player's remainder is the step itself (Y) and not the overshoot (X) */
} Axis;

static uint16_t word(uint8_t high, uint8_t low)
{
    return (uint16_t)(high << 8 | low);
}

static Axis axis_x(void)
{
    Object *o = richter();
    Axis a = {
        &o->x_lo, &o->x_frac, word(o->vx_hi, o->vx_lo),
        &g.scroll_x_frac[0], &g.scroll_x_lo[0], &g.x_hi_screen[0], &g.step_x_lo[0], &g.step_x_hi[0],
        g.scroll_x_min_hi, (uint8_t)(g.scroll_x_max >> 8), (uint8_t)g.scroll_x_max, false
    };

    return a;
}

static Axis axis_y(void)
{
    Object *o = richter();
    Axis a = {
        &o->y_lo, &o->y_frac, word(o->vy_hi, o->vy_lo),
        &g.scroll_y_frac[0], &g.scroll_y_lo[0], &g.y_hi_screen[0], &g.step_y_lo[0], &g.step_y_hi[0],
        g.scroll_y_min_hi, (uint8_t)(g.scroll_y_max >> 8), (uint8_t)g.scroll_y_max, true
    };

    return a;
}

static void set_step(const Axis *a, uint16_t step)
{
    *a->step_lo = (uint8_t)step;
    *a->step_hi = (uint8_t)(step >> 8);
}

static uint16_t place(const Axis *a)
{
    return word(*a->pos_lo, *a->pos_frac);
}

static void set_place(const Axis *a, uint16_t value)
{
    *a->pos_frac = (uint8_t)value;
    *a->pos_lo = (uint8_t)(value >> 8);
}

static uint16_t scroll_place(const Axis *a)
{
    return word(*a->scroll_lo, *a->scroll_frac);
}

/* Whether a scroll position (screen, low byte) has reached the limit. */
static bool scroll_reaches_limit(const Axis *a, uint8_t screen, uint8_t low)
{
    if (screen != a->max_screen)
        return screen > a->max_screen;
    return low >= a->max_lo;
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
    bool past = *a->pos_lo >= SCREEN_MIDDLE;
    uint16_t step;
    uint32_t sum;
    uint8_t screen;

    if ((next >> 8) < SCREEN_MIDDLE) {
        set_place(a, next);
        return MOVED_PLAYER;
    }
    if (*a->screen == a->max_screen && *a->scroll_lo == a->max_lo) {
        set_place(a, next);
        return MOVED_PLAYER;
    }
    step = past ? a->speed : (uint16_t)(next - (SCREEN_MIDDLE << 8));
    sum = (uint32_t)scroll_place(a) + step;
    screen = (uint8_t)(*a->screen + (sum >> 16));
    if (!scroll_reaches_limit(a, screen, (uint8_t)(sum >> 8))) {
        if (!past) {
            *a->pos_lo = SCREEN_MIDDLE;
            *a->pos_frac = 0;
        }
        set_step(a, step);
        return MOVED_SCROLL;
    }
    step = (uint16_t)(word(a->max_lo, 0) - scroll_place(a));
    set_step(a, step);
    set_place(a, (uint16_t)(next - step));
    return MOVED_BOTH;
}

/* The scroll takes the step: at the middle he is put there and the step is what lies past it; else the step is his speed. */
static void scroll_takes_back(const Axis *a, bool at_middle, uint16_t amount)
{
    if (at_middle) {
        *a->pos_lo = SCREEN_MIDDLE;
        *a->pos_frac = 0;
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
    uint16_t amount = (uint16_t)(next - (SCREEN_MIDDLE << 8));
    bool past = *a->pos_lo >= SCREEN_MIDDLE;
    uint16_t at;
    uint32_t sum;
    uint16_t step;

    if ((next >> 8) >= SCREEN_MIDDLE) {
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
    sum = (uint32_t)at + (past ? amount : a->speed);
    if (sum >> 16) {                            /* still on its first screen: the step is taken whole */
        scroll_takes_back(a, past, amount);
        return MOVED_SCROLL;
    }
    step = (uint16_t)(0u - at);
    set_step(a, step);
    set_place(a, (uint16_t)(place(a) + (a->back_adds_step ? step : (uint16_t)sum)));
    return MOVED_BOTH;
}

/* ---- the player's own stops ---- */

/*
 * @routine 0047:598 StopPlayerX, 01B9:4C6 RichterStopX (the same routine)
 * WHAT IT DOES: Stops the player moving along X.
 * WAITS: no.
 */
void player_stop_x(void)
{
    Object *o = richter();

    o->vx_lo = 0;
    o->vx_hi = 0;
}

/*
 * @routine 0048:0AF PlayerAtRightEdge
 * WHAT IT DOES: Stops the player at the right edge of the screen: position $F0, fraction zero.
 * WAITS: no.
 */
void player_at_right_edge(void)
{
    Object *o = richter();

    o->x_lo = PLAYER_MAX_X;
    o->x_frac = 0;
}

/*
 * @routine 0048:206 PlayerAtLeftEdge
 * @routine 0048:23C PlayerStopAtRightEdge (a second entry that writes the same as PlayerAtRightEdge; nothing reaches it)
 * @routine 0048:245 PlayerStopAtLeftEdge (the same as PlayerAtLeftEdge; nothing reaches it)
 * WHAT IT DOES: Stops the player at the left edge of the screen: position $10, fraction zero.
 * WAITS: no.
 */
void player_at_left_edge(void)
{
    Object *o = richter();

    o->x_lo = PLAYER_MIN_X;
    o->x_frac = 0;
}

/*
 * @routine 0048:35B PlayerAtTop
 * WHAT IT DOES: Puts the player at the top of the map.
 * WAITS: no.
 */
static void player_at_top(void)
{
    Object *o = richter();

    o->y_frac = 0;
    o->y_lo = 0;
    o->y_hi = 0;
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

    return (uint16_t)(word(o->vx_hi, o->vx_lo) + word(o->x_lo, o->x_frac));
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
        if (!(o->vy_hi & 0x80))
            player_stop_x();
        return true;
    }
    moved = (uint8_t)(o->x_lo - wall.depth);
    if (moved < PLAYER_MIN_X) {
        player_at_left_edge();
        return true;
    }
    kept = o->x_lo;
    o->x_lo = moved;
    o->x_frac = 0;
    player_stop_x();
    g.player_push = 0;
    if (wall_stops_him(1))
        o->x_lo = kept;                         /* there is a wall there too: he stays where he was */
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
        if (!(o->vy_hi & 0x80))
            player_stop_x();
        return true;
    }
    moved = (uint8_t)(wall_left_push(wall.depth) + o->x_lo);
    if (moved >= PLAYER_MAX_X) {
        player_at_right_edge();
        return true;
    }
    kept = o->x_lo;
    o->x_lo = moved;
    o->x_frac = 0;
    player_stop_x();
    g.player_push = 0;
    if (wall_stops_him(0))
        o->x_lo = kept;
    return true;
}

/* ---- moves along X ---- */

/*
 * @routine 0048:017 MovePlayerRight
 * WHAT IT DOES: Moves the player right, or the scroll under him. Before the middle, or with the scroll at the level's end,
 * the player moves; past the middle the scroll moves by what is left and he stays at the middle. At the level's end the
 * scroll takes only what reaches the limit and he the rest. He stops at the right edge.
 * WAITS: no.
 */
void player_move_right(void)
{
    Axis a = axis_x();
    uint16_t next = player_next_x();

    set_step(&a, 0);
    if ((next >> 8) >= PLAYER_MAX_X) {
        player_at_right_edge();
        return;
    }
    move_forward(&a, next);
}

/*
 * @routine 0048:15A MovePlayerLeft
 * WHAT IT DOES: Moves the player left, or the scroll under him, as MovePlayerRight does to the right, and stops him at the
 * left edge of the screen. (Unlike moving right, it leaves the scroll's step as it was: the frame cleared it already.)
 * WAITS: no.
 */
void player_move_left(void)
{
    Axis a = axis_x();
    uint16_t next = player_next_x();

    if ((next >> 8) <= PLAYER_MIN_X) {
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

    if (o->vx_hi | o->vx_lo)
        return (o->vx_hi & 0x80) ? X_LEFT : X_RIGHT;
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
    Object *o = richter();
    uint16_t next;
    uint8_t x;

    if (way == X_NOWHERE)
        return;
    if (way == X_LEFT ? player_wall_left() : player_wall_right())
        return;
    next = player_next_x();
    o->x_frac = (uint8_t)next;
    o->x_lo = x = (uint8_t)(next >> 8);
    if (x >= PLAYER_MAX_X)
        player_at_right_edge();
    else if (x < PLAYER_MIN_X)
        player_at_left_edge();
}

/* ---- moves along Y ---- */

/*
 * @routine 0047:5B3 MovePlayerY
 * WHAT IT DOES: Moves the player by his Y speed (a 16.8 add with the speed's sign in the high byte), and stops him at the top
 * of the map unless the section lets him leave it.
 * WAITS: no.
 */
static void player_move_y(void)
{
    Object *o = richter();
    uint32_t sum = (uint32_t)o->vy_lo + o->y_frac;
    uint8_t sign = (o->vy_hi & 0x80) ? 0xFF : 0x00;

    o->y_frac = (uint8_t)sum;
    sum = (uint32_t)o->vy_hi + o->y_lo + (sum >> 8);
    o->y_lo = (uint8_t)sum;
    o->y_hi = (uint8_t)(sign + o->y_hi + (sum >> 8));
    if ((o->y_hi & 0x80) && g.may_leave_top == 0)
        player_at_top();
}

/*
 * @routine 0047:5F4 MovePlayerYIfMoving
 * @routine 0048:239 MovePlayerYIfMovingGoTo (one jump to it; nothing reaches it)
 * WHAT IT DOES: Moves the player along Y if he has a Y speed, and when that speed is downward asks the terrain about the
 * floor.
 * WAITS: no.
 */
void player_move_y_if_moving(void)
{
    Object *o = richter();

    if ((o->vy_hi | o->vy_lo) == 0)
        return;
    player_move_y();
    if (o->vy_hi & 0x80)
        return;
    camera_floor();
}

/*
 * @routine 0048:298 MovePlayerDown
 * WHAT IT DOES: Moves the player down, or the scroll under him, as MovePlayerRight does to the right. His position is 16.8
 * (the screen above it in y_hi): a move that stays on the screen takes the screen too; one the scroll shares leaves it.
 * WAITS: no.
 */
void player_move_down(void)
{
    Object *o = richter();
    Axis a = axis_y();
    uint32_t sum = (uint32_t)a.speed + place(&a);
    uint8_t screen = (uint8_t)(o->y_hi + (sum >> 16));

    set_step(&a, 0);
    if (move_forward(&a, (uint16_t)sum) == MOVED_PLAYER)
        o->y_hi = screen;
}

/*
 * @routine 0048:370 MovePlayerUp
 * WHAT IT DOES: Moves the player up, or the scroll under him, as MovePlayerLeft does to the left, and puts him at the top
 * of the map if the move would pass it (the position goes below zero or its high byte is zero). Going back to the scroll's
 * start, the player takes the step itself where moving left he takes the overshoot (as the record has it).
 * WAITS: no.
 */
void player_move_up(void)
{
    Axis a = axis_y();
    uint32_t sum = (uint32_t)a.speed + place(&a);

    if ((sum >> 16) == 0 || ((sum >> 8) & 0xFF) == 0) {
        player_at_top();
        return;
    }
    move_backward(&a, (uint16_t)sum);
}
