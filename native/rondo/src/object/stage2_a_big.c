/*
 * stage2_a_big.c: stage 2's kind $4E, the big walker (the record's 051C:59E and the routines its twelve states name, in
 * stage02_objects_b.c and stage02_objects_c.c): it walks to the player and back off, attacks by what the player does, and when
 * it is hit bursts into two pieces (kind $4F).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage2_a_tables.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_a.h"
#include "object/stage2_b.h"
#include "system/pad.h"
#include "system/progress.h"

#define HEIGHT_PROBE 4u
#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define STATE_BURST 0x0Bu               /* the state a hit sends it to */
#define PLAYER_STATE_SLIDING 0x03u      /* the player's state it watches for */

/* Kind $4E's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t clock;                      /* frames it has run, counted up (wraps) */
    uint8_t piece_place;                /* the place in the tables of the move it is making: its speed's row, even, by the player's side */
    uint8_t charge_count;               /* frames to wait out before it moves again */
} BigOne;
OBJECT_OWN_FITS(BigOne);
#define BIG_CLOCK(o) (OBJECT_OWN(BigOne, o)->clock)
#define PIECE_PLACE(o) (OBJECT_OWN(BigOne, o)->piece_place)
#define CHARGE_COUNT(o) (OBJECT_OWN(BigOne, o)->charge_count)

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 051D:171 SetHitBoxByFrameTable051B
 * WHAT IT DOES: The hit box and the record's first two bytes (touch_hit and touch_value) from the tables, by the row the frame less $29 names.
 * WAITS: no.
 */
static void set_hitbox_by_frame_table(Object *o)
{
    Stage2ABox box = stage2_a_box_by_frame(o->frame);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->touch_hit = box.touch_hit;
    o->touch_value = box.touch_value;
}

/*
 * @routine 051D:200 StepListByNumber051B
 * WHAT IT DOES: Steps the list a table names for the number (twice the list's place in it), then sets the hit box by the frame.
 * WAITS: no.
 */
static FrameStep step_list_by_number(unsigned slot, unsigned number)
{
    FrameStep step = object_play_list(slot, stage2_a_number_list(number));

    set_hitbox_by_frame_table(&g.objects[slot]);
    return step;
}

/*
 * @routine 051D:0A3 SpeedByPlayerSide051B
 * WHAT IT DOES: Faces the player and takes the X speed the table holds for the facing and PIECE_PLACE.
 * WAITS: no.
 */
static void speed_by_player_side(unsigned slot, Object *o)
{
    unsigned side = object_left_of_player(slot);

    o->facing_left = (uint8_t)side;
    o->vx = stage2_a_player_side_speed(side ^ PIECE_PLACE(o));
}

/* The states a move starts: the piece place, the speed by the player's side, the state, and its animation from the start. */
static void start_state(unsigned slot, Object *o, uint8_t place, uint8_t state)
{
    PIECE_PLACE(o) = place;
    speed_by_player_side(slot, o);
    o->state = state;
    o->substate = 0;
    reset_animation(o);
}

/* @routine 051D:15C StartState2_051B: the walking state. */
static void start_state_2(unsigned slot, Object *o)
{
    start_state(slot, o, 0, 2);
}

/* @routine 051C:738 StartState8_051B: piece place 6, state 8. */
static void start_state_8(unsigned slot, Object *o)
{
    start_state(slot, o, 6, 8);
}

/* @routine 051C:765 StartState7_051B: piece place 4, state 7 rising at -4. */
static void start_state_7(unsigned slot, Object *o)
{
    PIECE_PLACE(o) = 4;
    speed_by_player_side(slot, o);
    o->state = 7;
    object_set_vy_whole(o, -4);     /* the Y speed's fraction stays: live (gravity has been adding to it) */
    o->substate = 0;
    reset_animation(o);
}

/* @routine 051C:792 StartState6_051B: piece place 2, state 6 rising at -6. */
static void start_state_6(unsigned slot, Object *o)
{
    PIECE_PLACE(o) = 2;
    speed_by_player_side(slot, o);
    o->state = 6;
    object_set_vy_whole(o, -6);     /* the Y speed's fraction stays: live (gravity has been adding to it) */
    o->substate = 0;
    reset_animation(o);
}

/*
 * @routine 051D:08D PlayerHeadingToObject051B
 * WHAT IT DOES: Not moving (its X speed zero): false. Else true, and `differs` is bit 0 of the sign of its X speed
 * against the object's facing.
 * WAITS: no.
 */
static bool player_heading(const Object *o, unsigned *differs)
{
    const Object *player = &g.objects[0];

    if (player->vx == 0) {
        *differs = 0;
        return false;
    }
    *differs = (unsigned)(((player->vx < 0 ? 1u : 0u) ^ o->facing_left) & 0x01u);
    return true;
}

/*
 * @routine 051C:6E8 SlowByFacing051B
 * WHAT IT DOES: Takes the value for the facing in a table of two bytes from the X speed.
 * WAITS: no.
 */
static void slow_by_facing(Object *o)
{
    o->vx = (int16_t)((uint16_t)o->vx - (uint16_t)stage2_a_slow_step(o->facing_left));
}

/*
 * @routine 051D:01E ChooseAttackByPlayer051B
 * WHAT IT DOES: Within $28 goes to state 3 standing. Under state 3 with the player facing the other way, to state 9 (piece place 8).
 * Otherwise, while the player moves away, it stops, counts $40, takes frame $32 and goes to state 5.
 * WAITS: no.
 */
static void choose_attack_by_player(unsigned slot, Object *o)
{
    unsigned differs;

    if (object_distance_x(slot).distance < 0x28) {
        PIECE_PLACE(o) = 0;
        o->vx = 0;
        o->state = 3;
        o->substate = 0;
        reset_animation(o);
        return;
    }
    if (o->state < 3 && (g.objects[0].facing_left ^ o->facing_left) != 0) {
        start_state(slot, o, 8, 9);
        return;
    }
    if (!player_heading(o, &differs) || differs != 0)
        return;
    PIECE_PLACE(o) = 0;
    o->vx = 0;
    CHARGE_COUNT(o) = 0x40;
    o->frame = 0x32;
    set_hitbox_by_frame_table(o);
    o->state = 5;
    reset_animation(o);
}

/*
 * @routine 051D:012 MoveLandThenLookOrJump051B
 * WHAT IT DOES: Moves and lands; off the ground goes to state 7, else looks at the player.
 * WAITS: no.
 */
static void move_land_then_look_or_jump(unsigned slot, Object *o)
{
    if (object_move_and_land(slot, HEIGHT_PROBE) & PROBE_FLOOR)
        choose_attack_by_player(slot, o);
    else
        start_state_7(slot, o);
}

/*
 * @routine 051C:7CA BySubstate051BBFCA
 * @routine 051C:7E2 List0TwiceThenTurn051B
 * @routine 051C:7FE List2ThenTurnBack051B
 * WHAT IT DOES: State 2 (walking): substates 0 and 1 step list 0, substate 2 list 2. While the step holds it looks at the player;
 * on a changed frame it moves and lands; when the list ends the first time (substate 0) it goes on to substate 1, the second time
 * counts the piece place up and takes the speed anew; list 2's end goes back to substate 0 with the piece place 0.
 * WAITS: no.
 */
static void state_2(unsigned slot, Object *o)
{
    FrameStep step;

    if (o->substate < 2) {
        step = step_list_by_number(slot, 0x00);
        if (step == FRAME_HELD) {
            choose_attack_by_player(slot, o);
            return;
        }
        if (step == FRAME_LIST_ENDED) {
            o->substate++;
            if (o->substate == 2) {
                PIECE_PLACE(o)++;
                speed_by_player_side(slot, o);
            }
        }
        move_land_then_look_or_jump(slot, o);
    } else if (o->substate == 2) {
        step = step_list_by_number(slot, 0x02);
        if (step == FRAME_HELD) {
            choose_attack_by_player(slot, o);
            return;
        }
        if (step == FRAME_LIST_ENDED) {
            o->substate = 0;
            PIECE_PLACE(o) = 0;
            speed_by_player_side(slot, o);
        }
        move_land_then_look_or_jump(slot, o);
    }
}

/*
 * @routine 051C:781 WaitWhileCharged051B
 * @routine 051C:7AE ReloadWaitThenNext051B
 * @routine 051C:7B7 CountThenState2_051B
 * WHAT IT DOES: Substate 0: while the player moves toward it, counts CHARGE_COUNT out and backs off at zero; otherwise reloads the count
 * ($50) and goes on. Substate 1 counts down and goes to state 2.
 * WAITS: no.
 */
static void wait_while_charged(unsigned slot, Object *o)
{
    unsigned differs;

    if (o->substate != 0) {
        if (--CHARGE_COUNT(o) == 0)
            start_state_2(slot, o);
        return;
    }
    if (!player_heading(o, &differs) || differs != 0) {
        CHARGE_COUNT(o) = 0x50;
        o->substate++;
        return;
    }
    if (--CHARGE_COUNT(o) != 0)
        return;
    start_state_6(slot, o);
}

/*
 * @routine 051C:74F DecideByDistance051B
 * WHAT IT DOES: State 5: within $40 backs off (state 6). Further, unless slot 3 holds a kind under $58 away (then waits), the pad's
 * down bit clear goes to state 8, set to state 7.
 * WAITS: no.
 */
static void decide_by_distance(unsigned slot, Object *o)
{
    unsigned distance = object_distance_x(slot).distance;

    if (distance < 0x40) {
        start_state_6(slot, o);
        return;
    }
    if (g.objects[3].kind == 0 || distance >= 0x58) {
        wait_while_charged(slot, o);
        return;
    }
    if ((pad_held(0) & PAD_DOWN) == 0)
        start_state_8(slot, o);
    else
        start_state_7(slot, o);
}

/* @routine 051C:71D NextSubstateOnLanding051B: stops on landing; landed, the next substate with the animation from its start. */
static void next_substate_on_landing(unsigned slot, Object *o)
{
    if ((object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR) == 0)
        return;
    o->substate++;
    reset_animation(o);
}

/* @routine 051C:72E List0EThenState2_051B: steps list $0E and goes to state 2 when it ends. */
static void list_0e_then_state_2(unsigned slot, Object *o)
{
    if (step_list_by_number(slot, 0x0E) == FRAME_LIST_ENDED)
        start_state_2(slot, o);
}

/* @routine 051C:707 List10ThenLand051B, 051C:713 List0AThenLand051B: substate 0 steps its list and lands; substate 1 steps list $0E. */
static void list_then_land(unsigned slot, Object *o, unsigned number)
{
    if (o->substate != 0) {
        list_0e_then_state_2(slot, o);
        return;
    }
    step_list_by_number(slot, number);
    next_substate_on_landing(slot, o);
}

/* @routine 051C:6D5 LandSlowList8_051B: moves and lands, slows, steps list 8 and goes to state 2 when it ends. */
static void land_slow_list_8(unsigned slot, Object *o)
{
    object_move_and_land(slot, HEIGHT_PROBE);
    slow_by_facing(o);
    if (step_list_by_number(slot, 0x08) == FRAME_LIST_ENDED)
        start_state_2(slot, o);
}

/*
 * @routine 051C:66B FaceOffThePlayer051B
 * WHAT IT DOES: Facing as the player faces, backs off (state 6). Else substate 0 steps list $12 and, within $40, goes to substate 1;
 * substate 1 slows, and unless the player slides while it faces the other way (it turns, state $0A) steps list 4 until it ends
 * (state 2). Moves and lands while the list runs.
 * WAITS: no.
 */
static void face_off(unsigned slot, Object *o)
{
    if ((g.objects[0].facing_left ^ o->facing_left) == 0) {
        start_state_6(slot, o);
        return;
    }
    if (o->substate == 0) {
        step_list_by_number(slot, 0x12);
        if (object_distance_x(slot).distance < 0x40) {
            reset_animation(o);
            o->substate++;
        }
    } else {
        slow_by_facing(o);
        if (object_left_of_player(slot) != o->facing_left && g.objects[0].state == PLAYER_STATE_SLIDING) {
            PIECE_PLACE(o) = 0x0B;
            speed_by_player_side(slot, o);
            o->state = 0x0A;
            o->facing_left ^= 0x01;
            o->substate = 0;
            reset_animation(o);
            return;
        }
        if (step_list_by_number(slot, 0x04) == FRAME_LIST_ENDED) {
            start_state_2(slot, o);
            return;
        }
    }
    object_move_and_land(slot, HEIGHT_PROBE);
}

/* @routine 051C:658 SlowAndLandWhileList14_051B: slows, steps list $14 until it ends (state 2), else moves and lands. */
static void slow_and_land_list_14(unsigned slot, Object *o)
{
    slow_by_facing(o);
    if (step_list_by_number(slot, 0x14) == FRAME_LIST_ENDED) {
        start_state_2(slot, o);
        return;
    }
    object_move_and_land(slot, HEIGHT_PROBE);
}

/*
 * @routine 051C:5E5 BurstIntoTwoPieces051B
 * WHAT IT DOES: Starts two kind $4F objects in free slots from $30 with this one's facing and each piece's argument, count and
 * speeds from a table, then clears this one.
 * WAITS: no.
 */
static void burst_into_two_pieces(unsigned slot, Object *o)
{
    for (unsigned piece = 0; piece < 2; piece++) {
        int to = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Stage2ABurst burst = stage2_a_burst(piece);
        Object *p;

        if (to < 0)
            break;
        object_start_at_place(0x4F, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        p->start_arg = burst.start_arg;
        RUBBLE_COUNT(p) = burst.count;
        p->vx = burst.vx;
        p->vy = burst.vy;
    }
    object_clear(slot);
}

/*
 * @routine 051D:0D5 BySubstate051BC0D5
 * @routine 051D:0ED BreakAndLeapWhenCameraReaches051B
 * @routine 051D:150 ListCStateTwoOnLanding051B
 * WHAT IT DOES: State 4 (a piece of the scene): substate 0 draws the tile script bits 4 to 6 of the start argument name; substate 1,
 * once the camera has brought it to the column in the argument's low digit, draws the next script, clears the next slot, starts
 * four pieces, records its event, plays sound $81 and leaps by the player's side ($FC00 up); substate 2 steps list $0C and, landed,
 * goes to state 2. The substate is 0 when the state is entered, rises by one in cases 0 and 1 and is left in case 2 by the state change.
 * WAITS: no.
 */
static void state_4(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0:
        draw_tile_script(o, (uint8_t)((o->start_arg & 0x70u) >> 4), 0);
        o->substate++;
        break;
    case 1:
        if (object_px_x(o) >= 0x100 || (uint8_t)(object_px_x_in_screen(o) >> 4) >= (uint8_t)(o->start_arg & 0x0Fu))
            break;
        draw_tile_script(o, (uint8_t)(((o->start_arg & 0x70u) >> 4) + 1u), 0);
        object_clear(slot + 1u);
        stage2_start_four_pieces(slot);
        record_object_event(slot);
        sound_play(0x81);
        o->hitbox_on = 0x02;
        o->loop_flags |= 0x40;
        o->vx = stage2_a_leap_speed(object_left_of_player(slot));
        object_set_vy_whole(o, -4);     /* the Y speed's fraction stays: live (gravity has been adding to it) */
        o->substate++;
        break;
    case 2:
        step_list_by_number(slot, 0x0C);
        if (object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR)
            start_state_2(slot, o);
        break;
    default:
        fprintf(stderr, "rondo: state_4 (kind $4E): sub-state %u is outside 0 to 2\n", (unsigned)(o->substate));
        exit(1);
    }
}

/*
 * @routine 051C:59E CountHitThenByState051BBD9E
 * @routine 051C:5CE State11WhenHit051BBDCE
 * @routine 051C:636 LoadThenByStartArgSign051B
 * @routine 051C:7BF List6ThenState2_051B
 * WHAT IT DOES: Counts BIG_CLOCK up, sends a hit object (under state $0B) to state $0B, and runs the handler of its state: 0 loads the
 * record (a negative start argument makes it a piece of the scene: no hit box, state 4), 2 walks, 3 stands, 4 the scene, 5
 * decides, 6 and 7 jump, 8 lands slowing, 9 faces off, 10 slows and lands, 11 bursts. The table's entry 1 is not an address (word $0000
 * in the overlay at $BDB6): a state 1 would be a kind $4E without bit 7 in its start argument, and the stream's (argument $CC) have it.
 * WAITS: no.
 */
void stage2_kind_4e(unsigned slot)
{
    Object *o = &g.objects[slot];

    BIG_CLOCK(o)++;
    if (o->state < STATE_BURST && (o->hit_status & 0x80) != 0) {
        o->state = STATE_BURST;
        o->substate = 0;
    }
    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->substate = 1;
        if (o->start_arg & 0x80) {
            o->hitbox_on = 0;
            o->loop_flags &= 0xBF;
            o->state = 4;
            o->substate = 0;
        }
        break;
    case 2: state_2(slot, o); break;
    case 3:
        if (step_list_by_number(slot, 0x06) == FRAME_LIST_ENDED)
            start_state_2(slot, o);
        break;
    case 4: state_4(slot, o); break;
    case 5: decide_by_distance(slot, o); break;
    case 6: list_then_land(slot, o, 0x0A); break;
    case 7: list_then_land(slot, o, 0x10); break;
    case 8: land_slow_list_8(slot, o); break;
    case 9: face_off(slot, o); break;
    case 10: slow_and_land_list_14(slot, o); break;
    case 11: burst_into_two_pieces(slot, o); break;
    default:
        fprintf(stderr, "rondo: stage2_kind_4e: state %u is outside 0, 2 to 11 (state 1 is table entry $0000)\n", (unsigned)(o->state));
        exit(1);
    }
}
