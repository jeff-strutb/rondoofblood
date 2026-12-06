/*
 * stage5_b2.c: zStage 5's kinds $2B (the piece that orbits), $2C (the walker that slashes and hops) and $2E (the one that grabs)
 * and the routines they and the stage's other kinds share (the record's stage05_objects_b.c, the routines tagged 093D and
 * 093E, runs C016 to C8C8).
 *
 * The kinds' own bytes are named in object/stage5_views.h.
 */
#include "audio/audio.h"
#include "data/stage5_b2_tables.h"
#include "object/object.h"
#include "object/stage5_b2.h"
#include "object/stage5_views.h"

#define PROBE_HEIGHT 6u                 /* the height of the probes every handler here asks with */
#define STATE_HIT 6u                    /* kind $2C: the state a hit sends it to (it hops) */
#define STATE_NEAR 3u
#define STATE_FAR 2u
#define STATE_CLEAR_AHEAD 5u            /* kind $2C: ground ahead, it goes on to its attack */
#define STATE_NO_GROUND 4u              /* no ground or a wall ahead */
#define STATE_GRAB 8u                   /* kind $2E */
#define STATE_STRUCK 9u
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
#define SPEED_CLAMP 0x0200              /* two pixels a frame (8.8) */
#define THROW_SPEED 0x0300              /* three pixels a frame (8.8) */
#define ORBIT_START_ANGLE 0x40u
#define ORBIT_SPEED 0x0100u             /* a pixel a frame (8.8) */
#define KIND_DEBRIS_A 0x9Bu
#define KIND_DEBRIS_B 0x9Cu
#define GRAB_ACROSS 0x3Cu               /* how near an object must be to be grabbed */
#define GRAB_DOWN 0x30u
#define NEAR_RANGE 0x4Cu                /* kind $2C goes to its attack within this far */
#define FAR_RANGE 0x6Cu
#define FIRST_BOX_FRAME 0x59u           /* kind $2E's frames from this one have a hit box */
#define SOUND_SLASH 0x46u
#define SOUND_LAND 0x02u
#define SLOT_FIRST_OBJECT 0x01u         /* the slots a grabber looks through: 1 to 15 */
#define SLOT_END_OBJECT 0x10u

/* The list entries of the word tables the shared steppers read (by the record's byte offset, halved). */
#define LIST_FACING_CHASE 2u            /* StepFramesFacingPlayerC's offset 4 */
#define LIST_FACING_BECOME 4u           /* and offset 8 */
#define LIST_WALK_NEAR 0u               /* WalkWhileFrameChangesB's offset 0 */
#define LIST_WALK_FAR 1u                /* and offset 2 */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- the speeds ---- */

/*
 * @routine 093D:0C0 ClampSpeedXToTwo093D
 * WHAT IT DOES: Keeps the X speed within -2 and 2 pixels a frame.
 * WAITS: no.
 */
static void clamp_speed_x_to_two(Object *o)
{
    if (o->vx < -SPEED_CLAMP)
        o->vx = -SPEED_CLAMP;
    else if (o->vx >= SPEED_CLAMP)
        o->vx = SPEED_CLAMP;
}

/*
 * @routine 093D:0E5 ThrowUpward093D
 * WHAT IT DOES: Unless already rising at -2 or faster, rises at -3 pixels a frame.
 * WAITS: no.
 */
static void throw_upward(Object *o)
{
    if (o->vy < 0 && o->vy >= -SPEED_CLAMP)
        return;
    o->vy = -THROW_SPEED;
}

/*
 * @routine 093D:055 ChaseAndRise093D
 * WHAT IT DOES: Moves, pulls its X speed toward the player (kept within 2) and eases its Y speed up by $10. While it is still
 * falling (Y speed not negative) it steps its list facing the player and shows frame $20 when it moves away from the player; once
 * rising it is thrown upward, steps its list, sounds, and when it is above its rise height (on the first screen) goes to
 * the next substate.
 * WAITS: no.
 */
void stage5_chase_and_rise(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned side;

    object_apply_velocity(slot);
    side = object_side_of_player(slot) & 0x01u;
    o->vx = (int16_t)(o->vx + stage5_b2_pull(side));
    clamp_speed_x_to_two(o);
    o->vy = (int16_t)(o->vy - 0x0010);
    if (o->vy >= 0) {
        (void)stage5_step_frames_facing_player(slot, LIST_FACING_CHASE);
        if ((unsigned)(o->vx < 0) != side)
            o->frame = 0x20;
        return;
    }
    throw_upward(o);
    (void)stage5_step_frames_facing_player(slot, LIST_FACING_CHASE);
    stage5_sound_every_fourth_frame(slot);
    if (object_px_y(o) >= PAGE || object_px_y_in_screen(o) >= COUNTER_RISE_HEIGHT(o))
        return;
    o->substate++;
}

/*
 * @routine 093D:102 HoverNearTop093D
 * WHAT IT DOES: Steps its list facing the player, sounds and moves. On the first screen: high up, goes to state 5; otherwise every
 * other count halves both speeds, and once the Y speed has died away (0 or -1) goes to state 5.
 * WAITS: no.
 */
void stage5_hover_near_top(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)stage5_step_frames_facing_player(slot, LIST_FACING_CHASE);
    stage5_sound_every_fourth_frame(slot);
    object_apply_velocity(slot);
    if (object_px_y(o) >= PAGE)
        return;
    if (object_px_y_in_screen(o) >= 0x10u) {
        if (FRAME_COUNT(o) & 0x01u)
            return;
        object_halve_velocity(&g.objects[slot]);
        if (o->vy != 0 && o->vy != -1)
            return;
    }
    o->state = 5;
    o->substate = 0;
}

/*
 * @routine 093D:1AF BecomeType9CAtListEnd093D
 * WHAT IT DOES: Steps its list facing the player and becomes kind $9C (state 0) when the list ends.
 * WAITS: no.
 */
void stage5_become_type_9c_at_list_end(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage5_step_frames_facing_player(slot, LIST_FACING_BECOME) != FRAME_LIST_ENDED)
        return;
    o->kind = KIND_DEBRIS_B;
    o->state = 0;
}

/* ---- kind $2B: the piece that orbits ---- */

/*
 * @routine 093D:1DE CountdownThenState4_093D
 * WHAT IT DOES: Counts its count out and goes to state 4.
 * WAITS: no.
 */
static void countdown_then_state_4(Object *o)
{
    if (--ORBIT_COUNT(o) == 0)
        o->state = 4;
}

/*
 * @routine 093D:1E9 LoadRecordStartAngle40_093D
 * WHAT IT DOES: Loads the record, moves, and starts the angle at $40.
 * WAITS: no.
 */
static void load_record_start_angle(unsigned slot)
{
    (void)object_load_record(slot);
    object_apply_velocity(slot);
    ORBIT_ANGLE(&g.objects[slot]) = ORBIT_START_ANGLE;
}

/*
 * @routine 093D:1F5 CountdownNextState093D
 * WHAT IT DOES: Counts its wait out and goes to the next state.
 * WAITS: no.
 */
static void countdown_next_state(Object *o)
{
    if (--ORBIT_WAIT(o) == 0)
        o->state++;
}

/*
 * @routine 093D:1FE OrbitStepBack093D
 * WHAT IT DOES: Moves along the angle at 1 pixel a frame and turns the angle back by 4; at $E0 starts again at $40 and goes on a
 * state.
 * WAITS: no.
 */
static void orbit_step_back(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_velocity_from_angle(o, ORBIT_ANGLE(o), ORBIT_SPEED);
    object_apply_velocity(slot);
    ORBIT_ANGLE(o) = (uint8_t)(ORBIT_ANGLE(o) - 4u);
    if (ORBIT_ANGLE(o) != 0xE0)
        return;
    ORBIT_ANGLE(o) = ORBIT_START_ANGLE;
    o->state++;
}

/*
 * @routine 093D:223 OrbitStepForward093D
 * WHAT IT DOES: Moves along the angle at 1 pixel a frame and turns the angle on by 4; at $A0 starts again at $40 and goes back a
 * state.
 * WAITS: no.
 */
static void orbit_step_forward(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_velocity_from_angle(o, ORBIT_ANGLE(o), ORBIT_SPEED);
    object_apply_velocity(slot);
    ORBIT_ANGLE(o) = (uint8_t)(ORBIT_ANGLE(o) + 4u);
    if (ORBIT_ANGLE(o) != 0xA0)
        return;
    ORBIT_ANGLE(o) = ORBIT_START_ANGLE;
    o->state--;
}

/*
 * @routine 093D:248 ChangeToType9B_093D
 * WHAT IT DOES: Becomes kind $9B (state 0).
 * WAITS: no.
 */
static void change_to_type_9b(Object *o)
{
    o->kind = KIND_DEBRIS_A;
    o->state = 0;
}

/*
 * @routine 093D:1BF CountThenByState093D1BF
 * WHAT IT DOES: Counts its count out to state 4 and goes to the state's handler: 0 loads the record and starts the angle at $40, 1
 * counts its wait out and goes on, 2 orbits back, 3 orbits forward, 4 becomes kind $9B. (The table has five handlers; state 4 is
 * the last, a later state is never reached.)
 * WAITS: no.
 */
void stage5_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    countdown_then_state_4(o);
    switch (o->state) {
    case 0: load_record_start_angle(slot); break;
    case 1: countdown_next_state(o); break;
    case 2: orbit_step_back(slot); break;
    case 3: orbit_step_forward(slot); break;
    case 4: change_to_type_9b(o); break;
    default: break;
    }
}

/* ---- kind $2C: the walker ---- */

/*
 * @routine 093D:29B DamageToState6_093D
 * WHAT IT DOES: With its slash ended and not yet in state 6, a hit that does damage sends it to state 6.
 * WAITS: no.
 */
static void damage_to_state_6(Object *o)
{
    if (WALKER_SLASH_ENDED(o) == 0 || o->state >= STATE_HIT)
        return;
    if (hit_damage(OVERLAY_SECTOR_0939, o->damage_row, o->hit_taken) == 0)
        return;
    o->state = STATE_HIT;
    o->substate = 0;
}

/* The landing test every walker state uses: moves and falls, stops at the front column's floor; true when it landed. */
static bool lands(unsigned slot)
{
    return (object_stop_on_landing(slot, PROBE_HEIGHT, true, true) & PROBE_FLOOR) != 0;
}

/*
 * @routine 093D:316 NextStateOnFrontLanding093D
 * WHAT IT DOES: Goes to the next state on landing at the front column.
 * WAITS: no.
 */
static void next_state_on_front_landing(unsigned slot)
{
    if (lands(slot))
        g.objects[slot].state++;
}

/*
 * @routine 093D:3B3 CheckGroundAhead093D
 * WHAT IT DOES: Without solid ground under all three floor columns, or with a wall ahead on the side it faces (its side), goes to
 * state 4 with its animation restarted; otherwise counts its wait down and at zero goes to state 5.
 * WAITS: no.
 */
static void check_ground_ahead(Object *o, unsigned slot)
{
    unsigned column;

    (void)object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
    if (g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & 0x01u) {
        (void)object_probe_terrain(PROBE_WALL | PROBE_WALL_PUSH, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
        column = (unsigned)(WALKER_SIDE(o) << 1) & 0x03u;
        if (((g.tile_hit[column] | g.tile_hit[column + 1u]) & 0x02u) == 0) {
            if (--WALKER_WAIT(o) != 0)
                return;
            restart_animation(o);
            o->state = STATE_CLEAR_AHEAD;
            o->substate = 0;
            return;
        }
    }
    restart_animation(o);
    o->state = STATE_NO_GROUND;
    o->substate = 0;
}

/*
 * @routine 093D:321 WalkNearOrAttack093D
 * WHAT IT DOES: Walks (list 0), keeps its facing as its side, goes to state 3 within $4C of the player, and checks the ground ahead.
 * WAITS: no.
 */
static void walk_near_or_attack(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage5_walk_while_frame_changes(slot, LIST_WALK_NEAR);
    WALKER_SIDE(o) = o->facing_left;
    if (object_distance_x(slot).distance < NEAR_RANGE)
        o->state = STATE_NEAR;
    check_ground_ahead(o, slot);
}

/*
 * @routine 093D:404 WalkFarOrRetreat093D
 * WHAT IT DOES: Walks (list 1), keeps its facing reversed as its side, goes back to state 2 from $6C away from the player, and checks
 * the ground ahead.
 * WAITS: no.
 */
static void walk_far_or_retreat(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage5_walk_while_frame_changes(slot, LIST_WALK_FAR);
    WALKER_SIDE(o) = (uint8_t)(o->facing_left ^ 0x01u);
    if (object_distance_x(slot).distance >= FAR_RANGE)
        o->state = STATE_FAR;
    check_ground_ahead(o, slot);
}

/*
 * @routine 093D:467 LandThenFrame39_093D
 * WHAT IT DOES: On landing at the front column: frame $39, a wait of $0C (the hop wait), next substate.
 * WAITS: no.
 */
static void land_then_frame_39(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!lands(slot))
        return;
    WALKER_HOP_WAIT(o) = 0x0C;
    o->frame = 0x39;
    o->substate++;
}

/*
 * @routine 093D:47C CountThenState2_093D
 * WHAT IT DOES: Counts the hop wait out and goes to state 2 with its animation restarted.
 * WAITS: no.
 */
static void count_then_state_2(Object *o)
{
    if (--WALKER_HOP_WAIT(o) != 0)
        return;
    restart_animation(o);
    o->state = STATE_FAR;
}

/*
 * @routine 093D:420 BySubstate093DC420
 * WHAT IT DOES: Goes to the substate's handler: 0 launches the hop, 1 counts its wait out, 2 lands, 3 counts out to state 2.
 * WAITS: no.
 */
static void state_4_by_substate(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0: stage5_launch_hop_by_side(slot); break;
    case 1: stage5_countdown_next_step_b(slot); break;
    case 2: land_then_frame_39(slot); break;
    case 3: count_then_state_2(o); break;
    default: break;                             /* the table has four handlers: a later substate is never reached */
    }
}

/*
 * @routine 093D:36E MoveTurningAtWalls093D
 * WHAT IT DOES: Moves along X. With no floor ahead (the floor lookup's column 1 going left, 2 going right) or a wall ahead (the
 * wall lookup's two columns on that side), turns back and moves again. True when it went on, false when it turned.
 * WAITS: no.
 */
static bool move_turning_at_walls(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned ahead;

    object_apply_velocity_x(slot);
    (void)object_probe_terrain(PROBE_FLOOR, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
    ahead = (unsigned)(o->vx >= 0);                     /* 0 going left, 1 going right */
    if (g.tile_hit[ahead + 1u] & 0x01u) {
        (void)object_probe_terrain(PROBE_WALL, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
        ahead = (unsigned)(o->vx >= 0) << 1;
        if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & 0x02u) == 0)
            return true;
    }
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    return false;
}

/*
 * @routine 093D:4D2 SlashAlongList093D
 * WHAT IT DOES: Steps the slash's list; at its end sets its slash-ended flag and goes to state 3. On a new frame, frame $2B sounds $46; it moves
 * at the frame's X speed (by its side) and, unless it turned back, throws its shot.
 * WAITS: no.
 */
static void slash_along_list(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step;

    WALKER_SLASH_ENDED(o) = 0;
    step = object_play_list(slot, stage5_b2_slash_list());
    if (step == FRAME_LIST_ENDED) {
        WALKER_SLASH_ENDED(o) = 0x01;
        o->state = STATE_NEAR;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->frame == 0x2B)
        sound_play(SOUND_SLASH);
    /* LIVE: the fraction is what this walker's last X speed left: a leap's speed (the shared leap table has fractions $40 and $C0, turned
       about for a side) or the hop's */
    object_set_vx_whole(o, stage5_b2_slash_speed(WALKER_SIDE(o)));      /* the whole part only: the fraction is what the leap table left (live) */
    if (move_turning_at_walls(slot))
        stage5_spawn_shot_from_frame(slot);
}

/*
 * @routine 093D:595 LandThenWait093DC595
 * WHAT IT DOES: Steps its list; on landing at the front column: sound 2, a wait of $18 (the hop wait), frame $39, next substate.
 * WAITS: no.
 */
static void land_then_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_b2_land_list());
    if (!lands(slot))
        return;
    sound_play(SOUND_LAND);
    WALKER_HOP_WAIT(o) = 0x18;
    o->frame = 0x39;
    o->substate++;
}

/*
 * @routine 093D:48D BySubstate093DC48D
 * WHAT IT DOES: Goes to the substate's handler: 0 picks the next phase at random, 1 slashes along its list, 2 leaps away, 3
 * animates then goes on, 4 lands and waits, 5 counts out to state 3.
 * WAITS: no.
 */
static void state_5_by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage5_next_phase_at_random(slot); break;
    case 1: slash_along_list(slot); break;
    case 2: stage5_leap_away_from_player_table(slot); break;
    case 3: stage5_animate_then_next_step_b(slot); break;
    case 4: land_then_wait(slot); break;
    case 5: stage5_countdown_stop_then_state3(slot); break;
    default: break;                             /* the table has six handlers: a later substate is never reached */
    }
}

/*
 * @routine 093D:606 LandThenState3_093D
 * WHAT IT DOES: On landing at the front column, state 3 with its animation restarted.
 * WAITS: no.
 */
static void land_then_state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!lands(slot))
        return;
    restart_animation(o);
    o->state = STATE_NEAR;
}

/*
 * @routine 093D:5D4 HopAtPlayer093D
 * WHAT IT DOES: The state a hit sends it to. Substate 0 hops with an X speed of 3 by the player's side (the table's sign makes it
 * the way the player is not: away from him), rising at 3, with frame $36; later it lands (state 3).
 * WAITS: no.
 */
static void hop_at_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate != 0) {
        land_then_state_3(slot);
        return;
    }
    o->vx = (int16_t)stage5_b2_hop_speed(object_side_of_player(slot) & 0x01u);
    o->vy = -THROW_SPEED;
    o->frame = 0x36;
    o->substate++;
}

/*
 * @routine 093D:251 ChecksThenByState093D251
 * WHAT IT DOES: Counts the frames, faces the player in some states, takes damage into state 6, enters state 7 on the flag, sets its
 * hit box from its frame, then goes to the state's handler: 0 starts and makes a neighbour, 1 lands, 2 walks near, 3 walks far,
 * 4 and 5 by substate, 6 hops, 7 bursts into eight pieces.
 * WAITS: no.
 */
void stage5_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    FRAME_COUNT(o)++;
    stage5_face_the_player_in_some_states(slot);
    damage_to_state_6(o);
    stage5_enter_state7_on_flag_or_y_sign_change(slot);
    stage5_set_hitbox_from_frame_rows_indirect(slot);
    switch (o->state) {
    case 0: stage5_start_and_make_neighbour(slot); break;
    case 1: next_state_on_front_landing(slot); break;
    case 2: walk_near_or_attack(slot); break;
    case 3: walk_far_or_retreat(slot); break;
    case 4: state_4_by_substate(slot); break;
    case 5: state_5_by_substate(slot); break;
    case 6: hop_at_player(slot); break;
    case 7: stage5_burst_into_eight_pieces(slot); break;
    default: break;                             /* the table has eight handlers: a later state is never reached */
    }
}

/* ---- kind $2E: the one that grabs ---- */

/*
 * @routine 093D:7FC FacePlayerInSomeStates093D
 * WHAT IT DOES: Faces the player in the states the table marks.
 * WAITS: no.
 */
static void face_player_in_some_states(Object *o, unsigned slot)
{
    if (stage5_b2_faces_player(o->state) == 0)
        return;
    o->facing_left = object_side_of_player(slot) & 0x01u;
}

static uint8_t distance_between(uint8_t a, uint8_t b)
{
    return (uint8_t)(a < b ? b - a : a - b);
}

/*
 * @routine 093E:04C FindNearby093E
 * WHAT IT DOES: Looks through the slots 1 to 15 for an object on the first screen whose hit box centre (its X offset turned by its
 * facing) is within $3C across and its Y within $30 down of this one's position; keeps its slot as the one it grabbed and answers true, else false.
 * WAITS: no.
 */
static bool find_nearby(Object *o)
{
    for (unsigned other = SLOT_FIRST_OBJECT; other < SLOT_END_OBJECT; other++) {
        const Object *t = &g.objects[other];
        uint8_t offset, centre;

        if (t->kind == 0 || (object_px_x(t) | object_px_y(t)) >= PAGE)
            continue;
        offset = t->facing_left ? (uint8_t)(0u - t->hitbox_dx) : t->hitbox_dx;
        centre = (uint8_t)(object_px_x_in_screen(t) + offset);
        if (distance_between(centre, object_px_x_in_screen(o)) >= GRAB_ACROSS)
            continue;
        if (distance_between(object_px_y_in_screen(t), object_px_y_in_screen(o)) >= GRAB_DOWN)
            continue;
        PALE_HELD_SLOT(o) = (uint8_t)other;
        return true;
    }
    return false;
}

/*
 * @routine 093E:017 GrabWhenStruckOrIdle093E
 * WHAT IT DOES: With five hits taken, or in a state the table marks while on the first screen: once an object to grab is near,
 * goes to state 8 with its animation restarted.
 * WAITS: no.
 */
static void grab_when_struck_or_idle(Object *o)
{
    if (o->hit_taken < 0x05u) {
        if (stage5_b2_grabs(o->state) == 0 || (object_px_x(o) | object_px_y(o)) >= PAGE)
            return;
    }
    if (!find_nearby(o))
        return;
    restart_animation(o);
    o->state = STATE_GRAB;
    o->substate = 0;
}

/*
 * @routine 093E:09C State9WhenHit093E
 * WHAT IT DOES: Under state 9, a hit (bit 7 of its hit status) goes to state 9 with no hit box.
 * WAITS: no.
 */
static void state_9_when_hit(Object *o)
{
    if (o->state >= STATE_STRUCK || (o->hit_status & 0x80u) == 0)
        return;
    o->hitbox_on = 0;
    restart_animation(o);
    o->state = STATE_STRUCK;
    o->substate = 0;
}

/*
 * @routine 093E:0BC SetHitBoxByFrame093E
 * WHAT IT DOES: From frame $59 the hit box the frame's row names (offsets and half size); below it no size.
 * WAITS: no.
 */
static void set_hit_box_by_frame(Object *o)
{
    uint8_t row;

    if (o->frame < FIRST_BOX_FRAME) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    row = (uint8_t)(stage5_b2_hitbox_row((uint8_t)(o->frame - FIRST_BOX_FRAME)) << 2);
    o->hitbox_dx = stage5_b2_hitbox_byte(row, 0);
    o->hitbox_dy = stage5_b2_hitbox_byte(row, 1);
    o->hitbox_half_w = stage5_b2_hitbox_byte(row, 2);
    o->hitbox_half_h = stage5_b2_hitbox_byte(row, 3);
}

/*
 * @routine 093D:7C7 ChecksThenByState093D7C7
 * WHAT IT DOES: Counts the frames, faces the player in some states, grabs an object that is near, goes to state 9 when hit, sets its
 * hit box from its frame, then goes to the state's handler (states 0 to 9, all in the stage's other files).
 * WAITS: no.
 */
void stage5_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    PALE_FRAMES(o)++;
    face_player_in_some_states(o, slot);
    grab_when_struck_or_idle(o);
    state_9_when_hit(o);
    set_hit_box_by_frame(o);
    switch (o->state) {
    case 0: stage5_load_pale_enemy(slot); break;
    case 1: stage5_wake_when_near(slot); break;
    case 2: stage5_step_then_next(slot); break;
    case 3: stage5_choose_by_distance(slot); break;
    case 4: stage5_pick_wait_then_move(slot); break;
    case 5: stage5_aim_near_player(slot); break;
    case 6: stage5_drift_to_player(slot); break;
    case 7: stage5_state7_by_substate(slot); break;
    case 8: stage5_state8_by_substate(slot); break;
    case 9: stage5_die_with_sparks(slot); break;
    default: break;                             /* the table has ten handlers: a later state is never reached */
    }
}
