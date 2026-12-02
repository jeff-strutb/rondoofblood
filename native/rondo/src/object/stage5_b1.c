/*
 * stage5_b1.c: zStage 5's kinds $26, $28 and $2A (the record's stage05_objects_b.c, the routines of sector 093C, runs B82F to
 * BFC0): $26 (the object with a mark and a probe, and its states), $28 (a state table followed by the parent's Y) and $2A (the
 * counting object that bursts into six pieces when hit, and its states). What their states and substates call, and the
 * routines of the same sector that other files of the stage own, are declared in stage5_b1.h under "wanted".
 *
 * The kinds' own bytes: work_d the piece's wait or the count it carries, work_e its pick, work_f the parent's slot, work_h the
 * kind $2A's frame count (the record's fall_lo), work_i the count or pick, work_j the thrown piece's side, work_k the facing kept.
 */
#include "audio/audio.h"
#include "data/stage5_b1_tables.h"
#include "object/object.h"
#include "object/stage5_b1.h"

#define MARK_WIDTH 0x14u                /* the contact box kind $26 tests the player against, as ContactWithPlayer takes it */
#define MARK_HEIGHT 0x20u
#define PROBE_HEIGHT 4u                 /* the height of the probe below kind $26 */
#define PROBE_REQUEST_FLOOR_LIFT (PROBE_FLOOR | PROBE_FLOOR_PUSH)
#define SLOT_FIRST_FREE 0x30u           /* the free slots the pieces are started in: $30 to $3F */
#define SLOT_END_FREE 0x40u
#define PIECE_KIND 0x2Bu                /* what a burst starts */
#define SOUND_BURST 0x93u
#define STATE_BURST 6u                  /* the state kind $2A goes to when hit */
#define HEIGHT_DOWN_SHIFT 4u            /* start_arg sixteenths down */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* @routine 093D:016 HalveVelocity093D (B2's): both speeds halved, their signs kept; here for SpringAway093C alone. */
static void halve_velocity(Object *o)
{
    unsigned carry = (o->vx_hi & 0x01u) ? 0x80u : 0u;

    o->vx_hi = (uint8_t)((o->vx_hi >> 1) | (o->vx_hi & 0x80u));
    o->vx_lo = (uint8_t)((o->vx_lo >> 1) | carry);
    carry = (o->vy_hi & 0x01u) ? 0x80u : 0u;
    o->vy_hi = (uint8_t)((o->vy_hi >> 1) | (o->vy_hi & 0x80u));
    o->vy_lo = (uint8_t)((o->vy_lo >> 1) | carry);
}

/* ---- kind $26 ---- */

/*
 * @routine 093C:0B2 ProbeFromBelow093C
 * WHAT IT DOES: Past state 0 and on the first screen: moves the object down start_arg sixteenths, falls it a frame and asks the
 * floor there, and stops its fall on ground; then puts it back.
 * WAITS: no.
 */
static void probe_from_below(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t down;
    uint16_t place;

    if (o->state == 0 || o->y_hi != 0)
        return;
    down = (uint8_t)(o->start_arg << HEIGHT_DOWN_SHIFT);
    place = (uint16_t)(o->y_hi << 8 | o->y_lo);
    place = (uint16_t)(place + down);
    o->y_hi = (uint8_t)(place >> 8);
    o->y_lo = (uint8_t)place;
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (object_probe_terrain(PROBE_REQUEST_FLOOR_LIFT, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR) {
        o->vy_hi = 0;
        o->vy_lo = 0;
    }
    place = (uint16_t)(o->y_hi << 8 | o->y_lo);
    place = (uint16_t)(place - down);
    o->y_hi = (uint8_t)(place >> 8);
    o->y_lo = (uint8_t)place;
}

/*
 * @routine 093C:385 State1ByWorkJ093C
 * WHAT IT DOES: State 1 with frame 1, or frame 4 when work_j is not 0.
 * WAITS: no.
 */
static void state_1_by_work_j(Object *o)
{
    o->state = 0x01;
    o->frame = 0x01;
    if (o->work_j != 0)
        o->frame = 0x04;
}

/*
 * @routine 093C:2F3 TossObjectByCount093C
 * WHAT IT DOES: In a free slot from $30 starts the kind the table gives for work_i (none free: state 1 by work_j), carrying the
 * count, the facing and its own slot, and thrown left at -8 or, with work_j, at -18 facing the other way; goes to the next
 * substate.
 * WAITS: no.
 */
static void toss_object_by_count(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    Object *piece;

    if (found < 0) {
        state_1_by_work_j(o);
        return;
    }
    piece = &g.objects[found];
    object_start_at_place(stage5_toss_kind(o->work_i), slot, (unsigned)found);
    piece->work_d = o->work_i;
    piece->facing_left = o->facing_left;
    piece->work_f = (uint8_t)slot;
    if (o->work_j == 0) {
        piece->vx_hi = 0xF8;
    } else {
        piece->vx_hi = 0xEE;
        piece->facing_left ^= 0x01u;
    }
    o->substate++;
}

/*
 * @routine 093C:273 BySubstate093CBA73
 * WHAT IT DOES: Goes to the substate's handler (the table at $BA85): 0 chooses the next move, 1 tosses an object, 2 animates to the
 * next step, 3 takes the phase timer to state 1.
 * WAITS: no.
 */
static void by_substate_state_3(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage5_choose_next_move_when_facing_away(slot); break;
    case 1: toss_object_by_count(slot); break;
    case 2: stage5_animate_then_next_step(slot); break;
    case 3: stage5_phase_timer_to_state_1(slot); break;
    default: break;                             /* the table has four handlers: a later substate is never reached */
    }
}

/*
 * @routine 093C:02F ItemMarkThenByState093C
 * WHAT IT DOES: Tests contact with the player (a box $14 by $20), lets a hit enter state 4 and asks the mark: touched by it the
 * object ends here; else probes from below, sets the hit box's X offset from the frame and goes to the state's handler (the table
 * at $B853): 0 starts a group and throws, 1 counts both pairs, 2 animates to state 1, 3 goes by its substates, 4 animates, numbers
 * the group and leaves.
 * WAITS: no.
 */
void stage5_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, MARK_WIDTH, MARK_HEIGHT);
    stage5_enter_state_four_on_flag(slot);
    if (stage5_touches_player_mark(slot))
        return;
    probe_from_below(slot);
    stage5_set_hitbox_dx_from_frame(slot);
    switch (o->state) {
    case 0: stage5_start_group_then_throw(slot); break;
    case 1: stage5_count_both_pairs(slot); break;
    case 2: stage5_animate_then_state_1(slot); break;
    case 3: by_substate_state_3(slot); break;
    case 4: stage5_animate_then_number_group_and_leave(slot); break;
    default: break;                             /* the table has five handlers: a later state is never reached */
    }
}

/* ---- kind $28 ---- */

/*
 * @routine 093C:4DF TableThenFollow093C
 * WHAT IT DOES: Goes to the state's handler (the table at $BCF7): 0 starts sideways and spawns, 1 counts down with a sound to the
 * next state, 2 animates the hit box and expires; then follows the parent's Y and leaves.
 * WAITS: no.
 */
void stage5_kind_28(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage5_start_sideways_and_spawn_29b(slot); break;
    case 1: stage5_countdown_sound_then_next_state(slot); break;
    case 2: stage5_animate_hitbox_then_expire(slot); break;
    default: break;                             /* the table has three handlers: a later state is never reached */
    }
    stage5_follow_parent_y_and_leave(slot);
}

/* ---- kind $2A ---- */

/*
 * @routine 093C:65D ScatterSix093C
 * WHAT IT DOES: Starts up to six kind $2B pieces in free slots from $30, each with the table's wait, pick and speeds; with no free
 * slot the rest are not started.
 * WAITS: no.
 */
static void scatter_six(unsigned slot)
{
    uint8_t piece;

    for (piece = 0; piece < STAGE5_SCATTER_PIECES; piece++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Object *to;

        if (found < 0)
            return;
        to = &g.objects[found];
        object_start_at_place(PIECE_KIND, slot, (unsigned)found);
        to->work_d = stage5_scatter_byte(piece, 0);
        to->work_e = stage5_scatter_byte(piece, 1);
        to->vx_hi = stage5_scatter_byte(piece, 2);
        to->vy_hi = stage5_scatter_byte(piece, 3);
    }
}

/*
 * @routine 093C:638 BurstWhenHit093C
 * WHAT IT DOES: A hit outside state 6 sounds $93, scatters six pieces and goes to state 6 without a hit box.
 * WAITS: no.
 */
static void burst_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == STATE_BURST || (o->hit_status & 0x80u) == 0)
        return;
    sound_play(SOUND_BURST);
    scatter_six(slot);
    o->hitbox_on = 0;
    restart_animation(o);
    o->state = STATE_BURST;
}

/*
 * @routine 093C:781 SpringAway093C
 * WHAT IT DOES: As the stage 4 bat's spring away with this stage's speeds: keeps the facing in work_k, picks a row from the
 * distance to the player (work_i), takes its speeds, turns both back, halves them, waits $0C, restarts the animation and goes to the
 * next substate.
 * WAITS: no.
 */
static void spring_away(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_k = o->facing_left;
    o->work_i = (uint8_t)(object_player_distance_sum(slot, false) & 0x0Fu);
    stage5_pick_speed_and_turn_c(slot);
    object_negate_velocity_x(slot);
    object_negate_velocity_y(slot);
    halve_velocity(o);
    o->work_d = 0x0C;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093C:767 BySubstate093CBF67
 * WHAT IT DOES: Goes to the substate's handler (the table at $BF79): 0 springs away, 1 animates and moves, then sets up at random,
 * 2 chases and rises, 3 hovers near the top.
 * WAITS: no.
 */
static void by_substate_state_4(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: spring_away(slot); break;
    case 1: stage5_animate_move_then_set_up_at_random(slot); break;
    case 2: stage5_chase_and_rise(slot); break;
    case 3: stage5_hover_near_top(slot); break;
    default: break;                             /* the table has four handlers: a later substate is never reached */
    }
}

/*
 * @routine 093C:612 CountHitThenByState093C
 * WHAT IT DOES: Counts work_h, bursts when hit and goes to the state's handler (the table at $BE2A): 0 loads the record, 1 starts
 * the charge when the player is near, 2 picks the state by the player's distance, 3 turns on a random beat, 4 goes by its substates,
 * 5 waits to state 2, 6 becomes the $9C kind at the list's end.
 * WAITS: no.
 */
void stage5_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_h++;
    burst_when_hit(slot);
    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: stage5_start_charge_when_player_near(slot); break;
    case 2: stage5_pick_state_by_player_distance_b(slot); break;
    case 3: stage5_turn_on_random_beat_walk_b(slot); break;
    case 4: by_substate_state_4(slot); break;
    case 5: stage5_wait_then_state_2b(slot); break;
    case 6: stage5_become_type_9c_at_list_end(slot); break;
    default: break;                             /* the table has seven handlers: a later state is never reached */
    }
}
