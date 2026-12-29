/*
 * maria_kind23.c: Maria's objects of kinds 17, 23 and 24. Kind 17 rides with her at her frames $50 to $52 and, at $52, makes
 * kind 23 of slots 6 to 14; kind 23 flies out by its slot's speeds, is held, then thrown; kind 24 flies out by its slot's speeds
 * and animates until its animation ends.
 */
#include "data/maria_kind_tables.h"
#include "player/maria_internal.h"
#include "player/maria_kinds.h"
#include "player/player_internal.h"
#include "video/view.h"

/* Maria's object columns by the use these kinds make of them. */
#define SPAWNED(o) (MARIA_OBJECT_OWN(o)->spawned)      /* kind 17: false until it has made kind 23 */
#define ANIMATION_TIMER(o) ((o)->hurt_timer)    /* the animation's timer (the record's OBJ_HURT_TIMER) */

enum {
    SPRITE_SET_PLAYER_OBJECTS = 1,
    /* kind 17 */
    K17_FRAME_AT = 0x50, K17_HOLD = 0x51, K17_SPAWN_AT = 0x52,      /* her frames it follows */
    K17_FRAME = 0x2D, K17_SPAWN_FRAME = 0x30,
    K17_ACROSS = 9, K17_DOWN = -17,             /* its place from hers at her frame $50 */
    K17_HELD_ACROSS = 7, K17_HELD_DOWN = -23,   /* at $51 and $52 */
    K23_KIND = 0x17, K23_FIRST = 6, K23_PIECES = 9,
    /* kind 23 */
    K23_FALL_PULL = 6, K23_LAST_PIECE = 8, K23_LAST_ATTRIBUTE = 0x85, K23_HELD_FRAME = 0x52,
    K23_SPEED_X_THROWN = 0, K23_SPEED_Y_THROWN = 0x10, K23_THROWN_FALL = -0x10,
    EDGE_LEFT = 0x10, EDGE_RIGHT = 0xF0,
    /* kind 24 */
    K24_FIRST = 0x0B, K24_ACROSS = -4, K24_DOWN = 0x17, K24_FALL_PULL = 0x22, K24_ANIMATION = 0x14
};

/*
 * @routine 01E4:3DD MariaKind17
 * WHAT IT DOES: The handler of kind 17. State 0: emptied when she is hit; at her frame $50 its next state, sprite set 1, frame
 * $2D, her flip and facing, her place plus (9, -17). After: at her frame $50 the same place; at $51 her place plus (7, -23); at
 * $52 the first time slots 6 to 14 become kind $17 at its place (its X low and Y low), then frame $30 and that place; at any
 * other frame it is emptied.
 * WAITS: no.
 * The record's order of the two calls differs by frame (at $50 the flip and facing first, then the place; at $51 and $52 the place
 * first): kept, as the place's offset turns with the facing the flip call sets.
 */
void maria_kind17(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *her = maria_kind_player();
    unsigned piece;

    if (o->state == 0) {
        if (her->state == MARIA_STATE_HURT) {
            object_clear(slot);
            return;
        }
        if (her->frame != K17_FRAME_AT)
            return;
        maria_object_next_state(slot);
        o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
        o->frame = K17_FRAME;
        maria_object_from_player(slot);
        maria_object_at_player(slot, K17_ACROSS, K17_DOWN);
        return;
    }
    if (her->frame == K17_FRAME_AT) {
        maria_object_from_player(slot);
        maria_object_at_player(slot, K17_ACROSS, K17_DOWN);
        return;
    }
    if (her->frame == K17_HOLD) {
        maria_object_at_player(slot, K17_HELD_ACROSS, K17_HELD_DOWN);
        maria_object_from_player(slot);
        return;
    }
    if (her->frame != K17_SPAWN_AT) {
        object_clear(slot);
        return;
    }
    if (!SPAWNED(o)) {
        /* Only the kind and the low bytes of the place are written, as the original does: crash_start empties slot 5 only, so a slot may
           still hold one of her items in flight, whose screen number and fraction stay (run-time state, kept by the named operations). */
        for (piece = K23_FIRST; piece < K23_FIRST + K23_PIECES; piece++) {
            g.objects[piece].kind = K23_KIND;
            object_set_px_y_in_screen(&g.objects[piece], object_px_y_in_screen(o));
            object_set_px_x_in_screen(&g.objects[piece], object_px_x_in_screen(o));
        }
        SPAWNED(o) = true;
    }
    o->frame = K17_SPAWN_FRAME;
    maria_object_at_player(slot, K17_HELD_ACROSS, K17_HELD_DOWN);
    maria_object_from_player(slot);
}

/*
 * @routine 01E4:464 MariaKind23
 * WHAT IT DOES: The handler of kind 23. State 0: her flip and facing, a fall of $0006 a frame, its speeds by slot (the four
 * tables by slot less 6), slot 14 with sprite attribute $85, then its hitbox as item 6's pieces have it. State 1: its animation,
 * move and fall; once her frame is not $52, no Y speed, X speed entry 0 and Y entry $10 the way it faces, a fall of $FFF0, and its
 * next state. Later: the same flight, and emptied once on a screen past the first with its X between $10 and $F0.
 * WAITS: no.
 * The record's header says "past $52" for her frame; its code tests only for $52 (held), so any other frame throws it.
 */
void maria_kind23(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned piece;

    switch (o->state) {
    case 0:
        maria_object_from_player(slot);
        piece = slot - K23_FIRST;
        object_set_fall_pull(o, K23_FALL_PULL);
        o->vy = maria_kind23_speed_y(piece);
        o->vx = maria_kind23_speed_x(piece);
        if (piece == K23_LAST_PIECE)
            o->sprite_attr = K23_LAST_ATTRIBUTE;
        maria_item6_piece_hitbox(slot);
        return;
    case 1:
        maria_object_animation_tick(slot);
        maria_object_move(slot);
        maria_object_fall_capped(slot);
        if (maria_kind_player()->frame == K23_HELD_FRAME)
            return;
        maria_object_stop_y(slot);
        maria_set_velocity_x_from_table(slot, K23_SPEED_X_THROWN);
        maria_object_facing_velocity(slot);
        maria_set_velocity_y_from_table(slot, K23_SPEED_Y_THROWN);
        object_set_fall_pull(o, K23_THROWN_FALL);
        maria_object_next_state(slot);
        return;
    default:
        /* the reference (maria_objects_kind23.c:128,143) is a chain of two compares, state 0 and state 1: every other state runs
           this flight */
        break;
    }
    maria_object_animation_tick(slot);
    maria_object_move(slot);
    maria_object_fall_capped(slot);
    /* maria_objects_kind23.c:162-164: X high not 0 and X low from $10 to $EF; the whole X is $100 or more exactly when X high is not 0 */
    if (view_margin() != 0 ? view_past_x(object_px_x_signed(o), EDGE_LEFT) : (object_px_x(o) >= 0x100 && object_px_x_in_screen(o) >= EDGE_LEFT && object_px_x_in_screen(o) < EDGE_RIGHT))
        object_clear(slot);
}

/*
 * @routine 01E4:513 MariaKind24
 * WHAT IT DOES: The handler of kind 24. State 0: her flip and facing, her place plus (-4, 23), its speeds by slot (four bytes of
 * the table by slot less 11: X then Y) turned the way it faces, a fall of $0022 a frame, animation $14 (which moves it to state
 * 1), and its animation's timer lengthened by its slot less 11. After: it falls and moves, and is emptied when its animation has
 * ended.
 * WAITS: no.
 */
void maria_kind24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        maria_object_fall_capped(slot);
        maria_object_move(slot);
        if (maria_object_animation_running(slot))
            object_clear(slot);
        return;
    }
    maria_object_from_player(slot);
    maria_object_at_player(slot, K24_ACROSS, K24_DOWN);
    o->vx = maria_kind24_speed_x(slot - K24_FIRST);
    o->vy = maria_kind24_speed_y(slot - K24_FIRST);
    maria_object_facing_velocity(slot);
    object_set_fall_pull(o, K24_FALL_PULL);
    maria_object_start_animation(slot, K24_ANIMATION);
    ANIMATION_TIMER(o) = (uint8_t)(ANIMATION_TIMER(o) + (slot - K24_FIRST));
}
