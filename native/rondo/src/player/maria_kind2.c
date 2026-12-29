/*
 * maria_kind2.c: Maria's object of kind 2, one that walks the terrain. It starts where she is, walks the way it faces reading the
 * terrain under and ahead of it (states 1 and 6; state 2 after a landing), turns or leaps at a wall (states 3 and 4 in the air),
 * lands, climbs a step (state 5), and is emptied when it leaves the middle of a later screen or falls past the bottom.
 *
 * States: 0 start, 1 walk, 2 walk after a landing, 3 and 4 in the air, 5 on the step, 6 walk. A state's routine runs its object
 * for the frame and may change the state.
 */
#include <stddef.h>

#include "data/maria_kind_tables.h"
#include "player/maria_internal.h"
#include "player/maria_kinds.h"
#include "player/player_internal.h"
#include "system/fault.h"
#include "video/view.h"

/* Maria's object columns by the use kind 2 makes of them. */
#define WALL_TURNS(o) (MARIA_OBJECT_OWN(o)->wall_turns)        /* the turns it has left at walls */

enum {
    HALF_H = 5, HALF_W = 0x0C, FALL = 0x24, HIT_KIND_GIVEN = 0x0C, TURNS = 3, START_FRAME = 0x0B, TURN_FRAME = 0x0C,
    STATE_START = 0, STATE_WALKING = 1, STATE_LANDED = 2, STATE_LEAP = 3, STATE_TURNED = 4, STATE_STEP = 5, STATE_FALL_WALK = 6,
    ABOVE_FIRST = -0x100,                       /* the reference's Y speed high byte $FF: a speed from -$100 to -1 */
    KIND2_STATES = 7,                              /* MariaKind2States ($C951): seven words */
    ROWS = 8,                                   /* how far below its feet it reads the ground */
    TILE_STEP_UP = 0x08, TILE_STEP = 0x10, TILE_MARKED = 0x20, TILE_RAISED = 0x80,
    EDGE_RIGHT = 0xF0, EDGE_LEFT = 0x10,        /* X low bounds of the middle of a later screen */
    CAMERA_SPECIAL = 0x17, SPECIAL_X = 0x58, LEVEL_FIRST_SCREEN_END = 0x100, LEVEL_LAST_FIRST = 0xE00, LEVEL_LAST_END = 0xF00,
    START_ACROSS = 2, START_DOWN = -2,
    SPEED_X_WALK = 1, SPEED_X_TURN = 2, SPEED_X_LEAP = 0x0A, SPEED_X_STEP = 6, SPEED_X_DROP = 7,
    SPEED_Y_FALL = 0, SPEED_Y_LEAP = 3, SPEED_Y_TURN = 3, SPEED_Y_DROP = 3, SPEED_Y_RAISED = 0x0E,
    ANIMATION_WALK = 0, ANIMATION_AIR = 4, ANIMATION_DROP = 5, ANIMATION_STEP = 0x0A,
    STEP_DOWN = 6, STEP_DROP = -6,
    SPECIAL_SPEED_FAST = 0x480, SPECIAL_SPEED_SLOW = 0x80
};

/* True on a screen past the first with its X low from $10 to $EF: the test states 2 and 5 empty the object by. */
static bool in_middle_of_later_screen(const Object *o)
{
    if (view_margin() != 0)
        return view_past_x(object_px_x_signed(o), EDGE_LEFT);
    return object_px_x(o) >= 0x100 && object_px_x_in_screen(o) < EDGE_RIGHT && object_px_x_in_screen(o) >= EDGE_LEFT;
}

/*
 * @routine 01E2:210 MariaKind2Turn
 * WHAT IT DOES: Turns kind 2 from a wall or a hit: state 3 while it has turns left in its count, else state 4; Y speed entry 3,
 * X speed entry 2 the way it faces, frame $0C.
 * WAITS: no.
 */
static void kind2_turn(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->state = WALL_TURNS(o) == 0 ? STATE_TURNED : STATE_LEAP;
    maria_set_velocity_y_from_table(slot, SPEED_Y_TURN);
    maria_set_velocity_x_from_table(slot, SPEED_X_TURN);
    maria_object_facing_velocity(slot);
    o->frame = TURN_FRAME;
}

/*
 * @routine 01E2:2D8 MariaKind2Leap
 * WHAT IT DOES: Kind 2 leaps: Y speed entry 3, X speed entry $0A the way it faces; animation 4 unless it is in state 6 already;
 * state 6.
 * WAITS: no.
 */
static void kind2_leap(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_set_velocity_y_from_table(slot, SPEED_Y_LEAP);
    maria_set_velocity_x_from_table(slot, SPEED_X_LEAP);
    maria_object_facing_velocity(slot);
    if (o->state != STATE_FALL_WALK)
        maria_object_start_animation(slot, ANIMATION_AIR);
    o->state = STATE_FALL_WALK;
}

/*
 * @routine 01E2:2F7 MariaKind2Drop
 * WHAT IT DOES: Kind 2 drops: Y speed entry 3, animation 5, state 1.
 * WAITS: no.
 */
static void kind2_drop(unsigned slot)
{
    maria_set_velocity_y_from_table(slot, SPEED_Y_DROP);
    maria_object_start_animation(slot, ANIMATION_DROP);
    g.objects[slot].state = STATE_WALKING;
}

/*
 * @routine 01E2:24E MariaKind2Land
 * WHAT IT DOES: Lands kind 2 on the ground 8 rows below it: its Y up by how far into the tile the probe found the point, no Y
 * speed or fraction, animation 4, state 2.
 * WAITS: no.
 */
static void kind2_land(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t depth;

    (void)maria_object_probe_below_any(slot, ROWS, &depth);
    object_add_px_y_in_screen(o, -(int)depth);
    maria_object_stop_y(slot);
    maria_whole_pixel_y(o);
    maria_object_start_animation(slot, ANIMATION_AIR);
    o->state = STATE_LANDED;
}

/*
 * @routine 01E2:362 MariaKind2Step
 * WHAT IT DOES: Kind 2 climbs a step: its Y up by `depth` (how far into the tile the probe found the point) and down 6, no Y
 * speed, X speed entry 6 the way it faces, state 5, animation $0A.
 * WAITS: no.
 */
static void kind2_step(unsigned slot, uint8_t depth)
{
    Object *o = &g.objects[slot];

    object_add_px_y_in_screen(o, -(int)depth);
    object_add_px_y_in_screen(o, (int)STEP_DOWN);
    maria_object_stop_y(slot);
    maria_set_velocity_x_from_table(slot, SPEED_X_STEP);
    maria_object_facing_velocity(slot);
    o->state = STATE_STEP;
    maria_object_set_animation(slot, ANIMATION_STEP);
}

/*
 * @routine 01E2:22D MariaKind2Edge
 * WHAT IT DOES: Kind 2 with nothing ahead of it: only while its Y speed's high byte is $FF (rising), a mark of bit 5 under it,
 * 8 rows below or at its feet, leaps it.
 * WAITS: no.
 */
static void kind2_edge(unsigned slot)
{
    /* the reference (maria_objects_kind2.c:251) tests the Y speed's high byte against $FF: a speed from -$100 to -1 */
    if (g.objects[slot].vy < ABOVE_FIRST || g.objects[slot].vy >= 0)
        return;
    if (maria_object_probe_below_any(slot, ROWS, NULL) & TILE_MARKED) {
        kind2_leap(slot);
        return;
    }
    if (maria_object_probe_below_any(slot, 0, NULL) & TILE_MARKED)
        kind2_leap(slot);
}

/*
 * @routine 01E2:3DF MariaKind2Special
 * WHAT IT DOES: Kind 2 in camera mode $17: on screen 0 nothing; on any other its Y speed is $0080 and it moves against the
 * scroll; on the last screen ($0E) from X $58 on, Y speed $0480 and nothing more.
 * WAITS: no.
 */
static void kind2_special(unsigned slot)
{
    Object *o = &g.objects[slot];

    uint16_t level = scroll_level_x(0);

    if (level < LEVEL_FIRST_SCREEN_END)
        return;
    if (level >= LEVEL_LAST_FIRST && level < LEVEL_LAST_END && object_px_x_in_screen(o) >= SPECIAL_X) {
        o->vy = SPECIAL_SPEED_FAST;
        return;
    }
    o->vy = SPECIAL_SPEED_SLOW;
    maria_object_against_scroll(slot);
}

/*
 * @routine 01E2:15F MariaKind2Start
 * WHAT IT DOES: State 0 of kind 2: from her (facing and flip), 2 across and 2 up from her, a hitbox 12 wide and 5 high, live; X
 * speed entry 1 the way it faces; a fall of $0024 a frame, a count of $0C, three turns; animation 0 (which moves it to state 1);
 * frame $0B.
 * WAITS: no.
 */
static void kind2_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_from_player(slot);
    maria_object_at_player(slot, START_ACROSS, START_DOWN);
    o->hitbox_half_h = HALF_H;
    o->hitbox_half_w = HALF_W;
    o->hitbox_on = 1;
    maria_set_velocity_x_from_table(slot, SPEED_X_WALK);
    maria_object_facing_velocity(slot);
    object_set_fall_pull(o, FALL);
    HIT_KIND(o) = HIT_KIND_GIVEN;
    WALL_TURNS(o) = TURNS;
    maria_object_start_animation(slot, ANIMATION_WALK);
    o->frame = START_FRAME;
}

/*
 * @routine 01E2:1A4 MariaKind2Walk
 * WHAT IT DOES: States 1 and 6 of kind 2, walking: hit, it turns; it moves and falls, animates while it has an animation; below
 * the screen it is emptied. On the way down, a mark of bit 5 under it leaps it and solid ground lands it; then a bit-5 mark at its
 * feet leaps it, bit 3 a step ahead climbs it; with nothing of bit 1 ahead it goes to the edge check; else a wall: its turns
 * counted down, a turn (state 3) while some are left, else state 4.
 * WAITS: no.
 */
static void kind2_walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t answer, depth;

    if (maria_object_hit_by_checked(slot)) {
        kind2_turn(slot);
        return;
    }
    maria_object_move(slot);
    maria_object_fall_capped(slot);
    if (o->animation != 0)
        maria_object_animation_tick(slot);
    if (maria_y_below_screen(o)) {
        object_clear(slot);
        return;
    }
    if (!maria_y_above_screen(o) && o->vy >= 0) {
        answer = maria_object_probe_below_any(slot, ROWS, NULL);
        if (answer != 0) {
            if (answer & TILE_MARKED) {
                kind2_leap(slot);
                return;
            }
            if (maria_object_probe_below(slot, 0) == 0) {
                kind2_land(slot);
                return;
            }
        }
    }
    if (maria_object_probe_below_any(slot, 0, NULL) & TILE_MARKED) {
        kind2_leap(slot);
        return;
    }
    answer = maria_object_probe_at(slot, 0, ROWS, &depth);
    if (answer & TILE_STEP_UP) {
        kind2_step(slot, depth);
        return;
    }
    if (maria_object_probe_at_bit1(slot, maria_kind2_wall_ahead(o->facing_left), 0) == 0) {
        kind2_edge(slot);
        return;
    }
    /* A wall ahead: one turn the fewer (maria_objects_kind2.c:194, DEC8 of the byte); kind2_turn takes state 3 while turns are
       left in the count, else state 4. The count wraps from 0 to $FF in the original and a walking object with 0 left reaches it
       (state 4 leaps to state 6, which walks): $FF is not 0, so it also takes state 3, as the reference's turn does. */
    WALL_TURNS(o)--;
    kind2_turn(slot);
}

/*
 * @routine 01E2:284 MariaKind2Walk2
 * WHAT IT DOES: Kind 2 walking in state 2: hit, it turns; it animates and moves; 8 rows below it, bit 7 of the answer lifts it by
 * how far into the tile the point lies. Otherwise with nothing solid ahead and below, or something of bit 1 ahead, it drops;
 * under bit 4 straight below, Y speed entry $0E.
 * WAITS: no.
 */
static void kind2_walk2(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t answer, depth;

    if (maria_object_hit_by_checked(slot)) {
        kind2_turn(slot);
        return;
    }
    maria_object_animation_tick(slot);
    maria_object_move(slot);
    answer = maria_object_probe_at(slot, 0, ROWS, &depth);          /* the record's MariaObjectProbe with (0, 8) */
    if (answer & TILE_RAISED) {
        object_add_px_y_in_screen(o, -(int)depth);
        return;
    }
    if (maria_object_probe_at_solid(slot, maria_kind2_floor_ahead(o->facing_left), ROWS) == 0) {
        kind2_drop(slot);
        return;
    }
    if (maria_object_probe_at_bit1(slot, maria_kind2_drop_ahead(o->facing_left), 2) != 0) {
        kind2_drop(slot);
        return;
    }
    if (maria_object_probe_at_solid(slot, 0, ROWS) & TILE_STEP)
        maria_set_velocity_y_from_table(slot, SPEED_Y_RAISED);
}

/*
 * @routine 01E2:26F MariaKind2State2
 * @routine 01E2:281 MariaKind2Clear
 * WHAT IT DOES: State 2 of kind 2: on a screen past the first with its X from $10 to $EF there, it is emptied; else it walks on
 * (kind2_walk2).
 * WAITS: no.
 */
static void kind2_state2(unsigned slot)
{
    if (in_middle_of_later_screen(&g.objects[slot])) {
        object_clear(slot);                     /* the record's MariaKind2Clear (01E2:281), a tail jump to ClearObject */
        return;
    }
    kind2_walk2(slot);
}

/*
 * @routine 01E2:307 MariaKind2Air
 * WHAT IT DOES: States 3 and 4 of kind 2, in the air: it moves and falls; below the screen it is emptied. In state 3 on the way
 * down, a bit-5 mark under it leaps it and solid ground lands it (then it walks in state 2, live); with nothing below, bit 3 at its
 * feet climbs it; otherwise the edge check.
 * WAITS: no.
 */
static void kind2_air(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t answer, depth;

    maria_object_move(slot);
    maria_object_fall_capped(slot);
    if (maria_y_below_screen(o)) {
        object_clear(slot);
        return;
    }
    if (maria_y_above_screen(o) || o->state == STATE_TURNED || o->vy < 0) {
        kind2_edge(slot);
        return;
    }
    answer = maria_object_probe_below_any(slot, ROWS, NULL);
    if (answer == 0) {
        answer = maria_object_probe_at(slot, 0, ROWS, &depth);
        if (answer & TILE_STEP_UP)
            kind2_step(slot, depth);
        else
            kind2_edge(slot);
        return;
    }
    if (answer & TILE_MARKED) {
        kind2_leap(slot);
        return;
    }
    if (maria_object_probe_below(slot, 0) != 0) {
        kind2_edge(slot);
        return;
    }
    kind2_land(slot);
    maria_set_velocity_x_from_table(slot, SPEED_X_WALK);
    maria_object_facing_velocity(slot);
    o->state = STATE_LANDED;
    o->hitbox_on = 1;
}

/*
 * @routine 01E2:389 MariaKind2State5
 * WHAT IT DOES: State 5 of kind 2, on the step: on a screen past the first with its X from $10 to $EF it is emptied; hit, it
 * turns; it animates; in camera mode $17 its speed follows the scroll (kind2_special); it moves; with something of bit 1 ahead it
 * goes up 6 rows and drops on with X speed entry 7 and Y speed entry 0.
 * WAITS: no.
 */
static void kind2_state5(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (in_middle_of_later_screen(o)) {
        object_clear(slot);
        return;
    }
    if (maria_object_hit_by_checked(slot)) {
        kind2_turn(slot);
        return;
    }
    maria_object_animation_tick(slot);
    if (g.camera_mode == CAMERA_SPECIAL)
        kind2_special(slot);
    maria_object_move(slot);
    if (maria_object_probe_at_bit1(slot, maria_kind2_step_ahead(o->facing_left), 2) == 0)
        return;
    object_add_px_y_in_screen(o, STEP_DROP);
    kind2_drop(slot);
    maria_set_velocity_x_from_table(slot, SPEED_X_DROP);
    maria_object_facing_velocity(slot);
    maria_set_velocity_y_from_table(slot, SPEED_Y_FALL);
}

/*
 * @routine 01E2:14B MariaKind2
 * WHAT IT DOES: The handler of kind 2: its state's routine (start, walk, the edge of the screen, in the air twice, the step,
 * walk again).
 * WAITS: no.
 */
void maria_kind2(unsigned slot)
{
    switch (g.objects[slot].state) {
    case STATE_START:
        kind2_start(slot);
        break;
    case STATE_WALKING:
    case STATE_FALL_WALK:
        kind2_walk(slot);
        break;
    case STATE_LANDED:
        kind2_state2(slot);
        break;
    case STATE_LEAP:
    case STATE_TURNED:
        kind2_air(slot);
        break;
    case STATE_STEP:
        kind2_state5(slot);
        break;
    default:
        /* MariaKind2States ($C951) has seven words (C95F C9A4 CA6F CB07 CB07 CB89 C9A4); the two after it are $D9A6 $8720 */
        fault("maria_kind2", "state", g.objects[slot].state, KIND2_STATES);
        break;
    }
}
