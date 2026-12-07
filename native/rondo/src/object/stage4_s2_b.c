/*
 * stage4_s2_b.c: stage 4's thrower, kind $25 (the record's stage04_objects_b.c, runs BA91 to BE4E): it holds a kind $27 object in the
 * slot below in its hand and throws it, throws kind $26 shots, walks, dashes, and burns away when hit.
 *
 * The kind's own bytes are named by use below; start_arg (the number, 0 to 2) picks its table rows.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_s2_tables.h"
#include "object/object.h"
#include "object/stage4_s2.h"

#define STATE_LOAD 0u
#define STATE_LAND 1u
#define STATE_WALK_NEAR 2u
#define STATE_WALK_AWAY 3u
#define STATE_ATTACK 4u
#define STATE_BURN 5u
#define HELD_KIND 0x27u
#define SHOT_KIND 0x26u
#define SPARK_KIND 0x9Cu
#define SHOT_FIRST 0x30u                /* FindFreeSlotFrom30: slots $30 to $3F */
#define SHOT_END 0x40u
#define HEIGHT_LAND 6u
#define NEAR_DISTANCE 0x4Eu
#define FAR_DISTANCE 0x64u
#define LEVEL_DISTANCE 0x18u
#define FLIP_MASK_WALK 0x06u
#define THROW_STEP 5u

/* Kind $25's own state (the shot's number is stage4_s2.h's). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames to its next attack; burning, frames to its end (and to the sparks) */
    uint8_t unused;
    uint8_t way;                        /* the way it walks: its facing, or the other (indexes the speed table) */
    uint8_t ticks;                      /* frames it has run, counted up always */
    uint8_t bounces;                    /* burning: the bounces taken, 0 to 6 (indexes the table of bounce speeds) */
    uint8_t moves;                      /* the moves it has chosen: its low bits pick the wait and the move */
} Stage4Thrower;
OBJECT_OWN_FITS(Stage4Thrower);
#define THROWER_WAIT(o) (OBJECT_OWN(Stage4Thrower, o)->wait)
#define THROWER_WAY(o) (OBJECT_OWN(Stage4Thrower, o)->way)
#define THROWER_TICKS(o) (OBJECT_OWN(Stage4Thrower, o)->ticks)
#define THROWER_BOUNCES(o) (OBJECT_OWN(Stage4Thrower, o)->bounces)
#define THROWER_MOVES(o) (OBJECT_OWN(Stage4Thrower, o)->moves)

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 07DC:2E3 FacePlayerInSomeStates07DB
 * WHAT IT DOES: Faces the player in the states the table marks.
 * WAITS: no.
 */
static void face_player_in_some_states(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage4_thrower_faces(o->state) != 0)
        o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 07DC:2FA DropThrownAndRecoil07DB
 * WHAT IT DOES: A hit outside state 5 drops the object below and sends this one up and back for $40 frames in state 5.
 * WAITS: no.
 */
static void drop_thrown_and_recoil(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == STATE_BURN || (o->hit_status & 0x80u) == 0)
        return;
    o->hitbox_on = 0;
    object_clear(slot - 1u);
    restart_animation(o);
    o->vx = 0;
    o->vy = (int16_t)0xFE40;
    THROWER_WAIT(o) = 0x40;
    o->state = STATE_BURN;
}

/*
 * @routine 07DC:362 LoadThrowerWithObject07DB
 * WHAT IT DOES: Loads the record facing the player with a wait of $40 and starts the kind $27 object it holds in the slot below;
 * number 2 draws behind (attribute $87).
 * WAITS: no.
 */
static void load_thrower_with_object(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    o->facing_left = object_left_of_player(slot);
    THROWER_WAIT(o) = 0x40;
    object_clear(slot - 1u);
    object_start_at_place(HELD_KIND, slot, slot - 1u);
    if (o->start_arg == 0x02)
        o->sprite_attr = 0x87;
}

/*
 * @routine 07DC:3B0 StepAndWalk07DB
 * WHAT IT DOES: Steps the walking list and walks the way THROWER_WAY says, turning back at walls.
 * WAITS: no.
 */
static void step_and_walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    (void)object_play_list(slot, stage4_thrower_walk_list());
    speed = stage4_thrower_walk_speed(THROWER_WAY(o));
    o->vx = (int16_t)speed;
    (void)stage4_bounce_off_walls_high(slot, FLIP_MASK_WALK);
}

/*
 * @routine 07DC:3E5 AttackWhenWaitOver07DB
 * WHAT IT DOES: While THROWER_WAIT counts, false. At zero picks the next wait from the table by number and THROWER_MOVES, starts state 4 and
 * returns true.
 * WAITS: no.
 */
static bool attack_when_wait_over(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (THROWER_WAIT(o) != 0) {
        THROWER_WAIT(o)--;
        return false;
    }
    THROWER_WAIT(o) = stage4_thrower_wait(o->start_arg, THROWER_MOVES(o) & 0x07u);
    restart_animation(o);
    o->state = STATE_ATTACK;
    o->substate = 0;
    return true;
}

/*
 * @routine 07DC:395 WalkUntilNear07DB
 * WHAT IT DOES: Walks the way it faces; unless an attack starts, goes to state 3 within $4E.
 * WAITS: no.
 */
static void walk_until_near(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_and_walk(slot);
    THROWER_WAY(o) = o->facing_left;
    if (attack_when_wait_over(slot))
        return;
    if (object_distance_x(slot).distance >= NEAR_DISTANCE)
        return;
    o->state = STATE_WALK_AWAY;
}

/*
 * @routine 07DC:42E WalkAwayUntilFar07DB
 * WHAT IT DOES: Walks away from the way it faces; unless an attack starts, goes to state 2 from $64 away.
 * WAITS: no.
 */
static void walk_away_until_far(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_and_walk(slot);
    THROWER_WAY(o) = (uint8_t)(o->facing_left ^ 0x01u);
    if (attack_when_wait_over(slot))
        return;
    if (object_distance_x(slot).distance < FAR_DISTANCE)
        return;
    o->state = STATE_WALK_NEAR;
}

/*
 * @routine 07DC:467 ChooseNextMove07DB
 * WHAT IT DOES: Off the first screen, state 3. With the player within $18 in height, takes the substate from the table by number and
 * count; further, every fourth count goes to substate 3, else state 3.
 * WAITS: no.
 */
static void choose_next_move(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) < 0x100) {
        if (object_distance_y(slot).distance < LEVEL_DISTANCE) {
            o->substate = stage4_thrower_move(o->start_arg, THROWER_MOVES(o) & 0x0Fu);
            THROWER_MOVES(o)++;
            return;
        }
        THROWER_MOVES(o)++;
        if ((THROWER_MOVES(o) & 0x03u) == 0) {
            o->substate = 0x03;
            return;
        }
    }
    o->state = STATE_WALK_AWAY;
}

/*
 * @routine 07DC:4E8 RestartInState3_07DB
 * WHAT IT DOES: State 3 from its start.
 * WAITS: no.
 */
static void restart_in_state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    restart_animation(o);
    o->state = STATE_WALK_AWAY;
    o->substate = 0;
}

/*
 * @routine 07DC:504 ThrowAtFrameFive07DB
 * WHAT IT DOES: At animation step 5, sound 6 and a kind $26 object with this facing, its SHOT_NUMBER the substate less one.
 * WAITS: no.
 */
static void throw_at_frame_five(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->anim_step != THROW_STEP)
        return;
    sound_play(0x06);
    found = object_find_free(SHOT_FIRST, SHOT_END);
    if (found < 0)
        return;
    object_start_at_place(SHOT_KIND, slot, (unsigned)found);
    g.objects[found].facing_left = o->facing_left;
    SHOT_NUMBER(&g.objects[found]) = (uint8_t)(o->substate - 1u);
}

/*
 * @routine 07DC:4D5 ThrowAlongList07DB4D5, 07DC:528 ThrowAlongList07DB528, 07DC:546 ThrowAlongList07DB546
 * WHAT IT DOES: Steps one of the three lists: at its end starts state 3; on a new frame throws.
 * WAITS: no.
 */
static void throw_along_list(unsigned slot, unsigned which)
{
    FrameStep step = object_play_list(slot, stage4_thrower_list(which));

    if (step == FRAME_LIST_ENDED)
        restart_in_state_3(slot);
    else if (step == FRAME_CHANGED)
        throw_at_frame_five(slot);
}

/*
 * @routine 07DC:568 DashAlongList07DB
 * WHAT IT DOES: Steps the dash list (state 3 at its end), moving the way it faces and, from step 2, turning back at walls.
 * WAITS: no.
 */
static void dash_along_list(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if (object_play_list(slot, stage4_thrower_dash_list()) == FRAME_LIST_ENDED) {
        restart_in_state_3(slot);
        return;
    }
    speed = stage4_thrower_dash_speed(o->facing_left);
    o->vx = (int16_t)speed;
    if (o->anim_step < 0x02)
        return;
    (void)stage4_bounce_off_walls_high(slot, FLIP_MASK_WALK);
}

/*
 * @routine 07DC:44B BySubstate07DABC4B
 * WHAT IT DOES: Goes to the attack's substate handler (the table has five).
 * WAITS: no.
 */
static void attack_by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: choose_next_move(slot); break;
    case 1: throw_along_list(slot, 0); break;
    case 2: throw_along_list(slot, 1); break;
    case 3: throw_along_list(slot, 2); break;
    case 4: dash_along_list(slot); break;
    /* The original's table has 5 entries (0 to 4), each named by a case above; a substate past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: attack_by_substate: substate %u is past its table of 5 entries\n", (unsigned)(g.objects[slot].substate));
        exit(1);
    }
}

/*
 * @routine 07DC:60C SparkByCount07DB
 * WHAT IT DOES: When THROWER_WAIT matches one of eight counts, starts a kind $9C spark with that row's speed, sound $15, and moves it once.
 * WAITS: no.
 */
static void spark_by_count(unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (uint8_t row = 0; row < 0x08; row++) {
        int found;
        Object *spark;
        Stage4Speed speed = stage4_thrower_spark_speed(row);

        if (THROWER_WAIT(o) != stage4_thrower_spark_time(row))
            continue;
        found = object_find_free(SHOT_FIRST, SHOT_END);
        if (found < 0)
            return;
        spark = &g.objects[found];
        object_start_at_place(SPARK_KIND, slot, (unsigned)found);
        object_sound_if_on_first_screen(0x15, (unsigned)found);
        spark->vx = speed.vx;           /* a slot just emptied: the fractions are zero */
        spark->vy = speed.vy;
        object_apply_velocity((unsigned)found);
        return;
    }
}

/*
 * @routine 07DC:5B5 BurningDebris07DB
 * WHAT IT DOES: Steps the burning list, counts out and clears; drips sparks; on landing at frame $1B bounces by the table, smaller
 * each time, six times.
 * WAITS: no.
 */
static void burning_debris(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    (void)object_play_list(slot, stage4_thrower_burning_list());
    if (--THROWER_WAIT(o) == 0) {
        object_clear(slot);
        return;
    }
    spark_by_count(slot);
    if ((object_stop_on_landing(slot, HEIGHT_LAND, true, false) & PROBE_FLOOR) == 0)
        return;
    if (o->frame != 0x1B)
        return;
    speed = stage4_thrower_bounce(THROWER_BOUNCES(o));
    o->vy = (int16_t)speed;
    if (THROWER_BOUNCES(o) != 0x06)
        THROWER_BOUNCES(o)++;
}

/*
 * @routine 07DC:344 ByState07DABB44
 * @routine 07DC:38A NextStateOnLanding07DC38A
 * WHAT IT DOES: Goes to the state's handler (the table has six).
 * WAITS: no.
 */
static void by_state(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case STATE_LOAD: load_thrower_with_object(slot); break;
    case STATE_LAND:
        if (object_stop_on_landing(slot, HEIGHT_LAND, true, false) & PROBE_FLOOR)
            o->state++;
        break;
    case STATE_WALK_NEAR: walk_until_near(slot); break;
    case STATE_WALK_AWAY: walk_away_until_far(slot); break;
    case STATE_ATTACK: attack_by_substate(slot); break;
    case STATE_BURN: burning_debris(slot); break;
    /* The original's table has 6 entries (0 to 5), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: by_state: state %u is past its table of 6 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 07DC:291 ThrowFromHandAndMove07DB
 * @routine 07DC:332 SetHitBoxByFrame12_07DB
 * WHAT IT DOES: Counts, faces the player in some states, handles a hit, sets the hit box and goes to the state's handler. While the
 * slot below holds kind $27 in a state under 2, places it at the hand with the speed the frame picks, mirrored by facing, and
 * moves it.
 * WAITS: no.
 */
void stage4_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *held = &g.objects[slot - 1u];
    Stage4Speed throw;

    THROWER_TICKS(o)++;
    face_player_in_some_states(slot);
    drop_thrown_and_recoil(slot);
    o->hitbox_half_w = (o->frame == 0x12) ? 0x13 : 0x08;
    by_state(slot);
    if (held->kind != HELD_KIND || held->state >= 0x02)
        return;
    object_copy_place(slot, slot - 1u);
    throw = stage4_thrower_throw_speed((uint8_t)(o->frame - 1u));
    held->facing_left = o->facing_left;
    /* whole speeds: the held object (kind $27) writes no speed in states 0 and 1, this routine's are its only ones, so its fractions are 0 */
    held->vx = (int16_t)(o->facing_left != 0 ? -throw.vx : throw.vx);
    held->vy = throw.vy;
    object_apply_velocity(slot - 1u);
}
