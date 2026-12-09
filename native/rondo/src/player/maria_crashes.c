/*
 * maria_crashes.c: the objects of Maria's item crashes that this file owns. Her crash puts the crash's object in slot 5 with the
 * kind her table gives the item; this file has two of them.
 *
 * Crash kind 0's object (kind 13) rises from her at her crash's frame $52 with raster stage 2 (the stage it found is kept), meets
 * her, hovers, rains pieces (kind 21) into slots 6 to 14 for a while, and leaves upward, putting the raster stage back. Crash
 * kind 1's object (kind 14) enters from the side, comes to her, crosses the screen twice and goes.
 *
 * g.crash_meeting is the meeting of the crash and its object: the object sets it to 1 when it reaches her; her crash phase sets
 * it to 2; at 2 the object goes on.
 *
 * Each kind's handler runs the routine its state names (the states are numbered 0 up; a state past the table's last is a fault and
 * runs nothing: the original would have jumped through the bytes after the table).
 */
#include "audio/audio.h"
#include "data/maria_d4_tables.h"
#include "object/object.h"
#include "player/maria_d4.h"
#include "player/maria_internal.h"
#include "system/fault.h"

/* Maria is object 0. */
#define MARIA (&g.objects[0])

/* Object columns by their use on these objects. */
#define PIECE_NEXT(o) (MARIA_OBJECT_OWN(o)->piece_next)    /* crash kind 0: its next piece's slot less 6, 0 to 8 */
#define PIECE_PLACE(o) (MARIA_OBJECT_OWN(o)->piece_place)  /* crash kind 0: its next piece's place in the places table, 0 to 15 */

enum {
    CRASH0_STATES = 5, CRASH1_STATES = 5,   /* the words of MariaCrash0States ($D3D9) and MariaCrash1States ($D279) */
    CRASH_FRAME_HELD = 0x52,                /* her frame at which her crash's objects start */
    MET = 1, RELEASED = 2,                  /* g.crash_meeting: the object has met her / her crash lets it go on */

    /* kind 13, crash kind 0's object */
    K13_SCRIPT = 3, K13_RASTER_STAGE = 2, K13_HALF = 0x20, K13_DY = 0x0C, K13_HIT_KIND = 0x0D, K13_SPRITE_SET = 1,
    K13_FRAME = 0x23, K13_RISE_SPEED = 8, K13_NEAR = 8, K13_NEAR_SPAN = 0x10, K13_LOW_Y = 0xC0, K13_HOVER_FRAME = 0x22,
    K13_HOVER_SPEED = 9, K13_HOVER_TIME = 0x20, K13_RAIN_TIME = 0x80, K13_RAIN_SOUND = 0x34, K13_SCRIPT_EVERY = 0x1F,
    K13_LEAVE_SPEED = 0x0A,

    /* kind 21, the pieces */
    PIECE_FIRST_SLOT = 6, KIND_PIECE = 0x15, PIECE_SPRITE_SET = 1, PIECE_FRAME = 0x31, PIECE_SPEED_X = 4, PIECE_SPEED_Y = 0x0B,
    PIECE_HIT_KIND = 0x0B, PIECE_PLACES = 0x0F, PIECE_SLOTS = 9,
    P21_HALF_H = 0x60, P21_HALF_W = 0x70, P21_DY = 0x0C,

    /* kind 14, crash kind 1's object */
    NEAR = 0x10, NEAR_SPAN = 0x20,
    K14_HALF_H = 0x20, K14_HALF_W = 0x10, K14_HIT_KIND = 0x0D, K14_SPRITE_SET = 1, K14_FRAME = 0x25, K14_SPEED_X = 8,
    K14_MIRROR = 0x68, K14_SCRIPT = 0
};

/* Her hit, or her Y from $100 to $1FF (the reference's Y high byte 1, below the screen): the tests the starts and the comings clear by. */
static bool maria_gone(void)
{
    return MARIA->state == MARIA_STATE_HURT || maria_y_below_screen(MARIA);
}

/* ---- kind 13, crash kind 0's object ---- */

/*
 * @routine 01E3:3E6 MariaCrash0Start
 * @routine 01E3:3E3 MariaCrash0Clear
 * WHAT IT DOES: State 0 of crash kind 0's object: when she is hit or below the screen it is cleared (MariaCrash0Clear is that
 * clear alone); it waits for her crash's frame $52, then starts script 3 in script slot 3, keeps the raster stage and sets
 * stage 2, takes a hitbox $40 square at $20 across and $0C down, live, hit kind $0D, her facing and flip and her X low byte
 * (its Y it keeps), sprite set 1, frame $23, Y speed entry 8, and its next state.
 * WAITS: no.
 */
static void crash0_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (maria_gone()) {
        object_clear(slot);
        return;
    }
    if (MARIA->frame != CRASH_FRAME_HELD)
        return;
    maria_start_script_slot3(K13_SCRIPT);
    g.kept_raster_stage = g.raster_stage;
    g.raster_stage = K13_RASTER_STAGE;
    o->hitbox_half_h = K13_HALF;
    o->hitbox_half_w = K13_HALF;
    o->hitbox_dx = K13_HALF;
    o->hitbox_dy = K13_DY;
    o->hitbox_on = 1;
    HIT_KIND(o) = K13_HIT_KIND;
    maria_object_from_player(slot);
    /* the reference (maria_objects_crash0.c:136-137) writes the slot's X low byte alone */
    object_set_px_x_in_screen(o, object_px_x_in_screen(MARIA));
    o->sprite_set = K13_SPRITE_SET;
    o->frame = K13_FRAME;
    maria_set_velocity_y_from_table(slot, K13_RISE_SPEED);
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:442 MariaCrash0Rise
 * WHAT IT DOES: State 1 of crash kind 0's object: it moves (no scroll). Released at the meeting (g.crash_meeting 2) it hovers:
 * frame $22, the meeting cleared, Y speed entry 9, $20 frames, its next state. Within 8 rows of her on the first screen it
 * marks the meeting. When she is hit or below the screen, or it is not near her, it is cleared once it is high on the screen
 * below (Y high byte 1 and Y low byte under $C0).
 * WAITS: no.
 */
static void crash0_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    if (!maria_gone()) {
        if (g.crash_meeting == RELEASED) {
            o->frame = K13_HOVER_FRAME;
            g.crash_meeting = 0;
            maria_set_velocity_y_from_table(slot, K13_HOVER_SPEED);
            o->anim_timer = K13_HOVER_TIME;
            maria_object_next_state(slot);
            return;
        }
        if (object_px_y(o) < 0x100 && (uint8_t)(object_px_y_in_screen(o) - object_px_y_in_screen(MARIA) + K13_NEAR) < K13_NEAR_SPAN) {
            g.crash_meeting = MET;
            return;
        }
    }
    /* Y high byte 1 and Y low byte under $C0 (maria_objects_crash0.c:186): Y from $100 to $1BF */
    if (object_px_y(o) >= 0x100 && object_px_y(o) < 0x100 + K13_LOW_Y)
        object_clear(slot);
}

/*
 * @routine 01E3:498 MariaCrash0Hover
 * WHAT IT DOES: State 2 of crash kind 0's object: it moves (no scroll), held at the top of the map; when its timer runs out it
 * stops, sets $80 frames of rain, sounds $34 and goes to its next state.
 * WAITS: no.
 */
static void crash0_hover(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    if (maria_y_above_screen(o))
        object_set_px_y(o, 0);
    if (--o->anim_timer != 0)
        return;
    maria_object_stop(slot);
    o->anim_timer = K13_RAIN_TIME;
    sound_play(K13_RAIN_SOUND);
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:501 MariaCrash0Drop
 * WHAT IT DOES: On even frames (g.wave_counter), drops a piece of kind 21 into the next of slots 6 to 14 (the object's piece
 * counter) if that slot is empty: at the place its place counter picks in the places table (Y, and X plus the frame count's
 * low three bits, the sum kept to a byte), sprite set 1, frame $31, X speed entry 4 the way the piece faces, Y speed entry
 * $0B, hit kind $0B. The place counter then steps on through sixteen, the piece counter through nine.
 * WAITS: no.
 */
static void crash0_drop(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *piece;
    unsigned piece_slot, place;
    MariaCrash0PiecePlace at;

    if ((g.wave_counter & 1) != 0)
        return;
    piece_slot = (unsigned)(uint8_t)(PIECE_NEXT(o) + PIECE_FIRST_SLOT);
    piece = &g.objects[piece_slot];
    if (piece->kind != 0)
        return;
    piece->kind = KIND_PIECE;
    place = PIECE_PLACE(o);
    at = maria_crash0_piece_place(place);
    object_set_px_y(piece, at.y);
    /* The X low byte takes the frame count's low three bits with no carry into the high byte, as the record does. Every X in the table
       has a low byte of $E0 or less ($20 $A0 $60 $20 $20 $40 $E0 $40 $00 $90 $C0 $30 $D0 $60 $10 $80), so adding up to 7 never
       carries: it is the whole add. */
    object_set_px_x(piece, (uint16_t)(at.x + (g.wave_counter & 7)));
    piece->sprite_set = PIECE_SPRITE_SET;
    piece->frame = PIECE_FRAME;
    maria_set_velocity_x_from_table(piece_slot, PIECE_SPEED_X);
    maria_object_facing_velocity(piece_slot);   /* the piece's facing is that of a cleared slot: right */
    maria_set_velocity_y_from_table(piece_slot, PIECE_SPEED_Y);
    HIT_KIND(piece) = PIECE_HIT_KIND;
    PIECE_PLACE(o) = (uint8_t)((PIECE_PLACE(o) + 1) & PIECE_PLACES);
    PIECE_NEXT(o)++;
    if (PIECE_NEXT(o) >= PIECE_SLOTS)
        PIECE_NEXT(o) = 0;
}

/*
 * @routine 01E3:4C0 MariaCrash0Rain
 * WHAT IT DOES: State 3 of crash kind 0's object: it moves (no scroll). When the rain's timer runs out it rises (Y speed entry
 * $0A), marks the meeting again, shows frame $23 and goes to its next state. Otherwise, every $20 frames (the timer's low five
 * bits all set) script 3 starts again, and a piece may drop.
 * WAITS: no.
 */
static void crash0_rain(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    if (--o->anim_timer == 0) {
        maria_set_velocity_y_from_table(slot, K13_LEAVE_SPEED);
        g.crash_meeting = MET;
        o->frame = K13_FRAME;
        maria_object_next_state(slot);
        return;
    }
    if ((o->anim_timer & K13_SCRIPT_EVERY) == K13_SCRIPT_EVERY)
        maria_start_script_slot3(K13_SCRIPT);
    crash0_drop(slot);
}

/*
 * @routine 01E3:4EC MariaCrash0Leave
 * WHAT IT DOES: State 4 of crash kind 0's object: it moves (against the scroll); above the top of the map it puts the raster
 * stage back and is cleared.
 * WAITS: no.
 */
static void crash0_leave(unsigned slot)
{
    maria_object_move(slot);
    if (!maria_y_above_screen(&g.objects[slot]))
        return;
    g.raster_stage = g.kept_raster_stage;
    object_clear(slot);
}

/*
 * @routine 01E3:3D3 MariaCrash0Object
 * WHAT IT DOES: The handler of kind 13, crash kind 0's object: runs its state's routine (start, rise, hover, rain, leave).
 * WAITS: no.
 */
void maria_crash0_object(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: crash0_start(slot); break;
    case 1: crash0_rise(slot); break;
    case 2: crash0_hover(slot); break;
    case 3: crash0_rain(slot); break;
    case 4: crash0_leave(slot); break;
    default:
        /* MariaCrash0States ($D3D9) has five words (D3E6 D442 D498 D4C0 D4EC); the two after it are $544C $A640, not code */
        fault("maria_crash0_object", "state", g.objects[slot].state, CRASH0_STATES);
        break;
    }
}

/*
 * @routine 01E3:5C0 MariaCrash0Piece
 * WHAT IT DOES: The handler of kind 21, a piece crash kind 0's object drops: a hitbox $C0 by $E0 (half sizes $60 and $70) at
 * $70 across and $0C down, its frame by the frame count and its slot's low bit (the four frames of the table); it moves
 * (against the scroll); below the screen it is cleared; its hitbox is live one frame in eight.
 * WAITS: no.
 */
void maria_crash0_piece(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->hitbox_half_h = P21_HALF_H;
    o->hitbox_half_w = P21_HALF_W;
    o->hitbox_dx = P21_HALF_W;
    o->hitbox_dy = P21_DY;
    o->frame = maria_crash0_piece_frame(((slot & 1) ^ g.wave_counter) & 3);
    maria_object_move(slot);
    if (maria_y_below_screen(o)) {
        object_clear(slot);
        return;
    }
    o->hitbox_on = (g.wave_counter & 7) == 0;
}

/* ---- kind 14, crash kind 1's object ---- */

/* On the first screen within $10 across of her: the meeting the coming and the going set g.crash_meeting for. */
static bool near_maria(const Object *o)
{
    if (object_px_x(o) >= 0x100)
        return false;
    return (uint8_t)(object_px_x_in_screen(o) - object_px_x_in_screen(MARIA) + NEAR) < NEAR_SPAN;
}

/*
 * @routine 01E3:2DA MariaCrash1Enter
 * WHAT IT DOES: Crash kind 1's object enters from the side it faces away from: its X at that edge (the sides table, by facing:
 * $FFE0 for a right-facing object, $0120 for a left-facing one), its next state, X speed entry 8 the way it faces, and its
 * sound by the way it moves ($39 right, $38 left).
 * WAITS: no.
 */
static void crash1_enter(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t side = maria_crash1_side(o->facing_left);

    object_set_px_x(o, side);
    maria_object_next_state(slot);
    maria_set_velocity_x_from_table(slot, K14_SPEED_X);
    maria_object_facing_velocity(slot);
    sound_play(maria_crash1_sound(o->vx < 0 ? 1 : 0));    /* the way it moves: its X speed's sign (maria_objects_crash.c:176-177) */
}

/*
 * @routine 01E3:286 MariaCrash1Start
 * @routine 01E3:283 MariaCrash1Clear
 * @routine 01E3:304 MariaCrash1Wait
 * WHAT IT DOES: State 0 of crash kind 1's object: when she is hit or below the screen it is cleared (MariaCrash1Clear is that
 * clear alone); it waits for her crash's frame $52 (MariaCrash1Wait is that wait: nothing more this frame), then starts
 * script 0 in script slot 3, takes a hitbox $20 by $10 high and wide (half sizes), live, hit kind $0D, her facing and flip, her Y
 * low byte as its own, sprite set 1, frame $25, and enters from the side.
 * WAITS: no.
 */
static void crash1_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (maria_gone()) {
        object_clear(slot);
        return;
    }
    if (MARIA->frame != CRASH_FRAME_HELD)
        return;
    maria_start_script_slot3(K14_SCRIPT);
    o->hitbox_half_h = K14_HALF_H;
    o->hitbox_half_w = K14_HALF_W;
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->hitbox_on = 1;
    HIT_KIND(o) = K14_HIT_KIND;
    maria_object_from_player(slot);
    /* the reference (maria_objects_crash.c:138-139) writes the slot's Y low byte alone; it also copies her Y and X low bytes into two
       columns nothing reads (work_d, work_e), which are not kept here */
    object_set_px_y_in_screen(o, object_px_y_in_screen(MARIA));
    o->sprite_set = K14_SPRITE_SET;
    o->frame = K14_FRAME;
    crash1_enter(slot);
}

/*
 * @routine 01E3:3C4 MariaCrash1Leave
 * WHAT IT DOES: Clears crash kind 1's object once it is far off the screen.
 * WAITS: no.
 */
static void crash1_leave(unsigned slot)
{
    if (maria_object_far_off_screen(slot))
        object_clear(slot);
}

/*
 * @routine 01E3:307 MariaCrash1Come
 * WHAT IT DOES: State 1 of crash kind 1's object: it moves toward her. Unless she is hit or below the screen: released at the
 * meeting (g.crash_meeting 2) it goes on (frame $24, the meeting cleared, its next state); within $10 across of her on the
 * first screen it marks the meeting. Otherwise it is cleared once far off the screen.
 * WAITS: no.
 */
static void crash1_come(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move(slot);
    if (!maria_gone()) {
        if (g.crash_meeting == RELEASED) {
            maria_object_frame24_next(slot);
            return;
        }
        if (near_maria(o)) {
            g.crash_meeting = MET;
            return;
        }
    }
    crash1_leave(slot);
}

/*
 * @routine 01E3:367 MariaCrash1Cross
 * WHAT IT DOES: States 2 and 3 of crash kind 1's object: its frame follows her frame; it moves; once far off the screen it turns:
 * its Y mirrored about $68, its facing the other way, and it enters again.
 * WAITS: no.
 */
static void crash1_cross(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_frame_by_player_frame(slot);
    maria_object_move(slot);
    if (!maria_object_far_off_screen(slot))
        return;
    /* maria_objects_crash.c:267-268: Y low becomes K14_MIRROR - low + K14_MIRROR in a byte, Y high as it was */
    object_set_px_y_in_screen(o, (uint8_t)(2 * K14_MIRROR - object_px_y_in_screen(o)));
    o->facing_left = (uint8_t)(o->facing_left ^ 1);
    crash1_enter(slot);
}

/*
 * @routine 01E3:39A MariaCrash1Go
 * WHAT IT DOES: State 4 of crash kind 1's object: it moves with frame $25. Until the meeting is marked (g.crash_meeting not
 * 0 ends this) its frame follows her frame and, within $10 across of her on the first screen, it marks the meeting and shows
 * frame $25 again. Otherwise it is cleared once far off the screen.
 * WAITS: no.
 */
static void crash1_go(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move(slot);
    maria_object_frame25(slot);
    if (g.crash_meeting != 0) {
        crash1_leave(slot);
        return;
    }
    maria_object_frame_by_player_frame(slot);
    if (!near_maria(o)) {
        crash1_leave(slot);
        return;
    }
    g.crash_meeting = MET;
    maria_object_frame25(slot);
}

/*
 * @routine 01E3:273 MariaCrash1Object
 * WHAT IT DOES: The handler of kind 14, crash kind 1's object: runs its state's routine (start, come to her, cross twice, go).
 * WAITS: no.
 */
void maria_crash1_object(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: crash1_start(slot); break;
    case 1: crash1_come(slot); break;
    case 2:
    case 3: crash1_cross(slot); break;
    case 4: crash1_go(slot); break;
    default:
        /* MariaCrash1States ($D279) has five words (D286 D307 D367 D367 D39A); the two after it are $544C $A640, not code */
        fault("maria_crash1_object", "state", g.objects[slot].state, CRASH1_STATES);
        break;
    }
}
