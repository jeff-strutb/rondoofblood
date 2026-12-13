/*
 * stage6_a3.c: zStage 6's kinds of sector 0A9E that the record's stage06_calls_c.c holds: the leaper's picks and fall, the walker
 * kind $2C's states, the leap of kind $2D, the shards of kind $2E and the knife thrower kind $30 with what it throws. Kinds $2C, $2D,
 * $2E and $30.
 *
 * The kinds' own bytes are named in object/stage6.h.
 */
#include "audio/audio.h"
#include "data/stage6_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage6.h"
#include "system/fault.h"

#define KIND_SHARD_PIECE 0x2Eu
#define KIND_FALLING_PIECE 0x9Bu
#define KIND_KNIFE_THROWER 0x30u
#define FREE_FIRST 0x30u
#define FREE_END 0x40u
#define PROBE_HEIGHT_LEAPER 6u
#define PROBE_HEIGHT_WALKER 8u
#define STATE_LANDED 3u
#define STATE_HIT 6u
#define STATE_HIT_SLOWED 4u
#define STATE_STAND 1u
#define STATE_PACK_LAST 4u              /* the knives below this state are numbered */
#define HIT_DEAD 0x80u
#define BOX_WIDTH 0x14u
#define BOX_HEIGHT 0x20u
#define SHARDS 6u
#define LEAP_LIFT (-0x1000)             /* the Y speed (8.8) that lifts it 16 pixels before it leaps */
#define LEAP_SPEED_Y ((int16_t)0xFB80)
#define LEAP_BAND_SHIFT 5u
#define FLY_GRAVITY 0x0024
#define THROW_SPEED_FORWARD (-0x0800)   /* 8.8 */
#define THROW_SPEED_BACK (-0x1200)
#define FRAME_STAND 0x80u
#define FRAME_STAND_BACK 0x83u
#define SLOW_MODE_SECOND 2u
#define SLOW_SKIP_FIRST_INDEX 0x18u     /* the skip tables are read from their entry $18 on, by the wave counter's low three bits */
#define CHANCE_MASK 0x07u
#define THROW_PICKS_MASK 0x0Fu
#define THROW_REPEATS_MASK 0x03u
#define THROW_PICK_REPEAT_ROWS 2u       /* a pick's row of the repeats table is four bytes: its pick shifted left by 2 */

/*
 * @routine 0A9E:03A PickWorkDByChance0A9E
 * WHAT IT DOES: Sets the leaper's action at random: 3 for two chances in eight, 2 for one, 1 for one, 0 for the other four.
 * WAITS: no.
 */
void stage6_pick_action_by_chance(unsigned slot)
{
    unsigned pick = object_player_distance_sum(slot) & CHANCE_MASK;

    if (pick < 2)
        stage6_pick_action_3(slot);
    else if (pick == 2)
        stage6_pick_action_2(slot);
    else if (pick == 3)
        stage6_pick_action_1(slot);
    else
        stage6_pick_action_none(slot);
}

/*
 * @routine 0A9E:04B ClearWorkD0A9E
 * WHAT IT DOES: Sets the leaper's action to 0.
 * WAITS: no.
 */
void stage6_pick_action_none(unsigned slot)
{
    LEAPER_ACTION(&g.objects[slot]) = 0;
}

/*
 * @routine 0A9E:04F PickWorkDByChanceAndFacing0A9E
 * WHAT IT DOES: Sets the leaper's action at random: 3, 2 or 0 for one chance in eight each; otherwise 1 when the object faces the
 * way the player faces, 0 when not.
 * WAITS: no.
 */
void stage6_pick_action_by_chance_and_facing(unsigned slot)
{
    unsigned pick = object_player_distance_sum(slot) & CHANCE_MASK;

    if (pick == 0) {
        stage6_pick_action_3(slot);
        return;
    }
    if (pick == 1) {
        stage6_pick_action_2(slot);
        return;
    }
    if (pick == 2 || (g.objects[slot].facing_left ^ the_player()->facing_left) != 0) {
        stage6_pick_action_none(slot);
        return;
    }
    stage6_pick_action_1(slot);
}

/*
 * @routine 0A9E:066 SetWorkD1_0A9E
 * WHAT IT DOES: Sets the leaper's action to 1.
 * WAITS: no.
 */
void stage6_pick_action_1(unsigned slot)
{
    LEAPER_ACTION(&g.objects[slot]) = 1;
}

/*
 * @routine 0A9E:06C SetWorkD2_0A9E
 * WHAT IT DOES: Sets the leaper's action to 2.
 * WAITS: no.
 */
void stage6_pick_action_2(unsigned slot)
{
    LEAPER_ACTION(&g.objects[slot]) = 2;
}

/*
 * @routine 0A9E:072 SetWorkD3_0A9E
 * WHAT IT DOES: Sets the leaper's action to 3.
 * WAITS: no.
 */
void stage6_pick_action_3(unsigned slot)
{
    LEAPER_ACTION(&g.objects[slot]) = 3;
}

/*
 * @routine 0A9E:0D5 FallFrameThenLand0A9E
 * WHAT IT DOES: Shows the frame of its Y speed's sign (the second while rising), falls with height 6, and on landing goes to state 3,
 * substate 0.
 * WAITS: no.
 */
void stage6_fall_frame_then_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = stage6_fall_frame(o->vy < 0);
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_LEAPER, true, false) & PROBE_FLOOR) != 0) {
        o->state = STATE_LANDED;
        o->substate = 0;
    }
}

/*
 * @routine 0A9E:0F5 HitCheckThenRunState0A9E
 * WHAT IT DOES: Goes to state 6 when hit, then runs the routine of the object's state (load and wait; land; approach until near; back
 * away until far; attack and spawn; run by substate; burst into pieces).
 * WAITS: no.
 */
void stage6_kind_2c(unsigned slot)
{
    stage6_state_6_when_hit_bit_7(slot);
    switch (g.objects[slot].state) {
    case 0: stage6_load_wait_and_clear_work(slot); break;
    case 1: stage6_kind_2c_land_then_state_on(slot); break;
    case 2: stage6_approach_until_near(slot); break;
    case 3: stage6_back_away_until_far(slot); break;
    case 4: stage6_attack_list_spawn_2d(slot); break;
    case 5: stage6_kind_2c_run_by_substate(slot); break;
    case 6: stage6_burst_into_six_kind_2e(slot); break;
    default: fault("stage6_kind_2c", "state", (unsigned)g.objects[slot].state, 7); break;
    }
}

/*
 * @routine 0A9E:118 State6WhenHitBit7_0A9E
 * WHAT IT DOES: Puts the object in state 6 when bit 7 of its hit status is set.
 * WAITS: no.
 */
void stage6_state_6_when_hit_bit_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) != 0)
        o->state = STATE_HIT;
}

/*
 * @routine 0A9E:134 LandThenStateOn0A9E
 * WHAT IT DOES: Falls with height 8 and on landing steps the state on.
 * WAITS: no.
 */
void stage6_kind_2c_land_then_state_on(unsigned slot)
{
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_WALKER, true, false) & PROBE_FLOOR) != 0)
        g.objects[slot].state++;
}

/*
 * @routine 0A9E:16E FacePlayerPlayList0A9E
 * WHAT IT DOES: Faces the player and plays the frame list `list` (0 to 3) chooses; returns what the step did.
 * WAITS: no.
 */
FrameStep stage6_face_player_play_list(unsigned slot, unsigned list)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage6_face_list(list));
}

/*
 * @routine 0A9E:2F9 LandThenSubstateOn0A9E
 * WHAT IT DOES: Falls with height 8 and on landing steps the substate on.
 * WAITS: no.
 */
void stage6_land_then_substate_on(unsigned slot)
{
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_WALKER, true, false) & PROBE_FLOOR) != 0)
        g.objects[slot].substate++;
}

/*
 * @routine 0A9E:31A BurstIntoSixKind2E0A9E
 * WHAT IT DOES: Starts up to six kind $2E objects (slots from $30) at the object's place with its facing, each with the pick, life
 * and X and Y speeds of its record, then removes the object.
 * WAITS: no.
 */
void stage6_burst_into_six_kind_2e(unsigned slot)
{
    unsigned number;

    for (number = 0; number < SHARDS; number++) {
        Stage6Shard shard;
        Object *piece;
        int to = object_find_free(FREE_FIRST, FREE_END);

        if (to < 0)
            break;
        object_start_at_place(KIND_SHARD_PIECE, slot, (unsigned)to);
        piece = &g.objects[to];
        piece->facing_left = g.objects[slot].facing_left;
        shard = stage6_burst_shard(number);
        SHARD_PICK(piece) = shard.pick;
        SHARD_LIFE(piece) = shard.life;
        piece->vx = shard.vx;
        piece->vy = shard.vy;
    }
    object_clear(slot);
}

/*
 * @routine 0A9E:395 LeapTowardPlayer0A9E
 * WHAT IT DOES: State 0 loads the record, lifts the object 16 pixels, and gives it a speed of $FB80 up and an X speed toward the
 * player that grows with the distance; later states fly with gravity.
 * WAITS: no.
 */
void stage6_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        stage6_kind_2d_fly_list_with_gravity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vy = LEAP_LIFT;      /* a fresh slot and nothing wrote its Y speed before: the fraction is 0 (the speed is replaced below) */
    object_apply_velocity_y(slot);
    o->vx = stage6_leap_speed(object_distance_x(slot).distance >> LEAP_BAND_SHIFT);
    o->vy = LEAP_SPEED_Y;
    if (object_left_of_player(slot) != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0A9E:3E0 FlyListWithGravity0A9E
 * WHAT IT DOES: Plays its list, adds $24 to the Y speed and moves.
 * WAITS: no.
 */
void stage6_kind_2d_fly_list_with_gravity(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_LEAP_FLY));
    o->vy = (int16_t)(o->vy + FLY_GRAVITY);
    object_apply_velocity(slot);
}

/*
 * @routine 0A9E:3FF FlyThenBecomeKind9B0A9E
 * WHAT IT DOES: State 0 loads the record and turns its X speed toward the player; later, while its life counts down, plays the list
 * its pick chooses and moves with gravity; on zero becomes kind $9B in state 0.
 * WAITS: no.
 */
void stage6_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_left_of_player(slot) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (--SHARD_LIFE(o) == 0) {
        o->kind = KIND_FALLING_PIECE;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, stage6_shard_list(SHARD_PICK(o)));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 0A9E:440 RunStateUnlessSlowed0A9E
 * WHAT IT DOES: Lets the player touch the object and starts its hit state; unless time is slowed this frame, hops, sets its hit box
 * and runs the routine of its state (start the thrower; count both waits; play the alternate list; run by substate; renumber the
 * pack).
 * WAITS: no.
 */
void stage6_kind_30(unsigned slot)
{
    (void)stage6_contact_box_14_by_20(slot);
    stage6_state_4_when_hit_bit_7(slot);
    if (stage6_skip_frame_when_slowed(slot))
        return;
    stage6_hop_and_settle(slot);
    /* In state 0 the original too sets the hit box by the frame first: the frame is still 0 (the slot was just started), which is the
     * byte index $80 of a table of 6 (SetHitboxByFrame, @routine 0A9E:51B, reads past the table), and the record that state 0 loads at its
     * first step (stage6_start_knife_thrower: LoadObjectRecord) sets the hit box on and its X offset again, so nothing of that read is kept. */
    if (g.objects[slot].state != 0)
        stage6_set_hitbox_by_frame(slot);
    switch (g.objects[slot].state) {
    case 0: stage6_start_knife_thrower(slot); break;
    case 1: stage6_count_both_waits(slot); break;
    case 2: stage6_play_alternate_list_then_state_1(slot); break;
    case 3: stage6_kind_30_run_by_substate(slot); break;
    case 4: stage6_renumber_kind_30_then_clear(slot); break;
    default: fault("stage6_kind_30", "state", (unsigned)g.objects[slot].state, 5); break;
    }
}

/*
 * @routine 0A9E:46E ContactBox14By20_0A9E
 * WHAT IT DOES: Tests the object's touch with the player with a $14 by $20 box; true when the player stands on it.
 * WAITS: no.
 */
bool stage6_contact_box_14_by_20(unsigned slot)
{
    return object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT);
}

/*
 * @routine 0A9E:479 State4WhenHitBit7_0A9E
 * WHAT IT DOES: Outside state 4, when bit 7 of its hit status is set, restarts the animation in state 4.
 * WAITS: no.
 */
void stage6_state_4_when_hit_bit_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == STATE_HIT_SLOWED)
        return;
    if ((o->hit_status & HIT_DEAD) == 0)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = STATE_HIT_SLOWED;
}

/*
 * @routine 0A9E:493 SkipFrameWhenSlowed0A9E
 * WHAT IT DOES: In states other than 0 and 4, while time is slowed (the time-slowing mode not 0), says whether to skip this frame by
 * the pattern of the mode (mode 2 has its own).
 * WAITS: no.
 */
bool stage6_skip_frame_when_slowed(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned mode = g.time_slow_mode;

    if (o->state == 0 || o->state == STATE_HIT_SLOWED || mode == 0)
        return false;
    return loop_slow_skip(OBJECT_TABLES_STAGE6, mode == SLOW_MODE_SECOND ? 2 : 1,
                          (uint8_t)((g.wave_counter & 0x07u) + SLOW_SKIP_FIRST_INDEX)) != 0;
}

/*
 * @routine 0A9E:64F PlayAlternateListThenState1_0A9E
 * WHAT IT DOES: Plays one of two lists by bit 0 of its round; when it ends, counts the round on and goes to state 1.
 * WAITS: no.
 */
void stage6_play_alternate_list_then_state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_alternate_list(THROWER_ROUND(o) & 0x01u)) == FRAME_LIST_ENDED) {
        THROWER_ROUND(o)++;
        o->state = 1;
    }
}

/*
 * @routine 0A9E:69E PickMoveAtRandom0A9E
 * WHAT IT DOES: Goes back to state 1 when the player is on the side away from its facing (as its round's bit 0 turns it); else
 * picks what it throws, then how often, takes the set of lists by its round's bit 0 and steps the substate on.
 * WAITS: no.
 */
void stage6_pick_move_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned away = (unsigned)(o->facing_left ^ THROWER_ROUND(o)) & 0x01u;

    if (object_left_of_player(slot) != away) {
        o->state = STATE_STAND;
        return;
    }
    THROWER_PICK(o) = stage6_throw_pick(next_random(&g.random) & THROW_PICKS_MASK);
    THROWER_REPEATS(o) = stage6_throw_repeats((unsigned)(THROWER_PICK(o) << THROW_PICK_REPEAT_ROWS) + (next_random(&g.random) & THROW_REPEATS_MASK));
    THROWER_SET(o) = stage6_throw_set(THROWER_ROUND(o) & 0x01u);
    o->substate++;
}

/*
 * @routine 0A9E:704 ThrowKindByWorkI0A9E
 * WHAT IT DOES: With a slot from $30, starts the kind its pick chooses there with the pick, the object's facing and the object's
 * slot, and an X speed of $F8, or $EE and the facing reversed when its set is not 0; steps the substate on. With none, stands in
 * state 1.
 * WAITS: no.
 */
void stage6_throw_picked_kind(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *thrown;
    int to = object_find_free(FREE_FIRST, FREE_END);

    if (to < 0) {
        stage6_stand_in_state_1(slot);
        return;
    }
    object_start_at_place(stage6_thrown_kind(THROWER_PICK(o)), slot, (unsigned)to);
    thrown = &g.objects[to];
    THROWN_PICK(thrown) = THROWER_PICK(o);
    thrown->facing_left = o->facing_left;
    THROWN_THROWER(thrown) = (uint8_t)slot;
    if (THROWER_SET(o) == 0) {
        thrown->vx = THROW_SPEED_FORWARD;      /* find_free emptied the slot: the fraction is 0 */
    } else {
        thrown->vx = THROW_SPEED_BACK;
        thrown->facing_left ^= 0x01u;
    }
    o->substate++;
}

/*
 * @routine 0A9E:749 PlayListByWorkIJ0A9E
 * WHAT IT DOES: Plays the list its pick and its set choose; when it ends, steps the substate on.
 * WAITS: no.
 */
void stage6_play_list_by_work_ij(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_throw_list(THROWER_PICK(o), THROWER_SET(o))) == FRAME_LIST_ENDED)
        o->substate++;
}

/*
 * @routine 0A9E:796 StandInState1_0A9E
 * WHAT IT DOES: Puts the object in state 1 with frame $80, or $83 when its set is not 0.
 * WAITS: no.
 */
void stage6_stand_in_state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->state = STATE_STAND;
    o->frame = THROWER_SET(o) != 0 ? FRAME_STAND_BACK : FRAME_STAND;
}

/*
 * @routine 0A9E:7AB RenumberKind30ThenClear0A9E
 * WHAT IT DOES: Plays one of two lists by bit 0 of its round; when it ends, numbers the kind $30 objects below state 4 in the slots
 * of its pack from 0 (their start argument) and gives each the first one's slot, then removes the object.
 * WAITS: no.
 */
void stage6_renumber_kind_30_then_clear(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t part, end, count = 0, first = 0;

    if (object_play_list(slot, stage6_group_list(THROWER_ROUND(o) & 0x01u)) != FRAME_LIST_ENDED)
        return;
    end = (uint8_t)(THROWER_LAST(o) + 1u);
    part = THROWER_FIRST(o);
    do {
        Object *p = &g.objects[part];

        if (p->kind == KIND_KNIFE_THROWER && p->state < STATE_PACK_LAST) {
            if (count == 0)
                first = part;                   /* the first one left leads the rest */
            p->start_arg = count;
            THROWER_FIRST(p) = first;
            count++;
        }
        part++;
    } while (part < end);
    object_clear(slot);
}
